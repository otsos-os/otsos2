/* !DEFINES!

$define %type tar_attributes as owned PAX path and metadata overrides
$define %func tar_number as function with args bytes, size, base, number
$define %func tar_signed as function with args bytes, size, number
$define %func tar_time as function with args bytes, size, seconds, nanoseconds
$define %func tar_text as function with args bytes, size
$define %func tar_attrs_free as procedure with args attributes
$define %func tar_pax as function with args data, size, attributes
$define %type la_tar_parser as incremental tar metadata and payload state
$define %func tar_header as function with args parser
$define %func tar_complete as function with args parser
$define %func tar_advance as function with args parser
$define %func la_tar_create as function with args callback, argument, parser
$define %func la_tar_feed as function with args parser, data, size
$define %func la_tar_finish as function with args parser
$define %func la_tar_free as procedure with args parser
$define %func la_tar_walk as function with args read, context, callback, arg

*/

/* !SPACE!

$space %internal tar_number, tar_text, tar_attrs_free, tar_pax
$space %internal tar_signed
$space %internal tar_header, tar_complete, tar_advance
$space %internal tar_time
$space %export la_tar_walk, la_tar_create, la_tar_feed, la_tar_finish
$space %export la_tar_free

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <archive_stream.h>
#include <stdlib.h>
#include <string.h>

struct tar_attributes {
	char *path;
	char *link;
	uint64_t size, uid, gid;
	int64_t mtime;
	uint32_t mtime_nsec;
	unsigned int flags;
};

enum tar_phase { TAR_HEADER, TAR_PAYLOAD, TAR_PADDING, TAR_TRAILER };

struct la_tar_parser {
	uint8_t header[512];
	struct la_tar_entry entry;
	struct tar_attributes local, global;
	la_tar_callback callback;
	void *argument;
	char *path, *link, *extension;
	uint64_t remaining;
	size_t used, extension_used, padding;
	enum tar_phase phase;
	unsigned int zeros;
	int pending, error;
};

static int
tar_number(const char *data, size_t size, unsigned int base, uint64_t *number)
{
	uint64_t value;
	size_t i;
	unsigned int byte;

	value = 0;
	i = 0;
	if (size > 0 && ((unsigned char)data[0] & 0x80) != 0) {
		if (((unsigned char)data[0] & 0x40) != 0) {
			return (LA_INF_UNSUPPORTED);
		}
		value = (unsigned char)data[0] & 0x3F;
		for (i = 1; i < size; i++) {
			if (value > UINT64_MAX / 256) {
				return (LA_INF_CORRUPT);
			}
			value = value * 256 + (unsigned char)data[i];
		}
		*number = value;
		return (LA_INF_OK);
	}
	while (i < size && data[i] == ' ') {
		i++;
	}
	while (i < size && data[i] >= '0' && data[i] < (int)('0' + base)) {
		byte = (unsigned int)(data[i++] - '0');
		if (value > (UINT64_MAX - byte) / base) {
			return (LA_INF_CORRUPT);
		}
		value = value * base + byte;
	}
	while (i < size && (data[i] == 0 || data[i] == ' ')) {
		i++;
	}
	if (i != size) {
		return (LA_INF_CORRUPT);
	}
	*number = value;
	return (LA_INF_OK);
}

static char *
tar_text(const char *data, size_t size)
{
	char *text;
	size_t length;

	length = 0;
	while (length < size && data[length] != 0) {
		length++;
	}
	text = malloc(length + 1);
	if (text != NULL) {
		memcpy(text, data, length);
		text[length] = 0;
	}
	return (text);
}

static int
tar_signed(const char *data, size_t size, int64_t *number)
{
	uint64_t value;
	size_t i;
	int ret;

	if (size != 0 && ((unsigned char)data[0] & 0xC0) == 0xC0) {
		/* Complement the signed base-256 value without its marker. */
		value = (unsigned char)~data[0] & 0x7F;
		for (i = 1; i < size; i++) {
			if (value > (uint64_t)INT64_MAX / 256) {
				return (LA_INF_CORRUPT);
			}
			value = value * 256 + (unsigned char)~data[i];
		}
		if (value > INT64_MAX) {
			return (LA_INF_CORRUPT);
		}
		*number = -(int64_t)value - 1;
		return (LA_INF_OK);
	}
	ret = tar_number(data, size, 8, &value);
	if (ret != LA_INF_OK || value > INT64_MAX) {
		return (ret != LA_INF_OK ? ret : LA_INF_CORRUPT);
	}
	*number = (int64_t)value;
	return (LA_INF_OK);
}

static int
tar_time(const char *data, size_t size, int64_t *seconds, uint32_t *nanoseconds)
{
	uint64_t whole;
	size_t i, begin, digits;
	uint32_t fraction;
	int ret, negative;

	i = 0;
	negative = size != 0 && data[0] == '-';
	if (negative) {
		i++;
	}
	begin = i;
	while (i < size && data[i] >= '0' && data[i] <= '9') {
		i++;
	}
	ret = tar_number(data + begin, i - begin, 10, &whole);
	if (ret != LA_INF_OK || i == begin || whole > INT64_MAX) {
		return (LA_INF_CORRUPT);
	}
	fraction = 0;
	digits = 0;
	if (i < size && data[i] == '.') {
		i++;
		begin = i;
		while (i < size && data[i] >= '0' && data[i] <= '9') {
			if (digits < 9) {
				fraction =
				    fraction * 10 + (uint32_t)(data[i] - '0');
				digits++;
			}
			i++;
		}
		if (i == begin) {
			return (LA_INF_CORRUPT);
		}
	}
	if (i != size) {
		return (LA_INF_CORRUPT);
	}
	while (digits++ < 9) {
		fraction *= 10;
	}
	*seconds = negative ? -(int64_t)whole : (int64_t)whole;
	if (negative && fraction != 0) {
		(*seconds)--;
		fraction = 1000000000U - fraction;
	}
	*nanoseconds = fraction;
	return (LA_INF_OK);
}

static void
tar_attrs_free(struct tar_attributes *attrs)
{
	free(attrs->path);
	free(attrs->link);
	memset(attrs, 0, sizeof(*attrs));
}

static int
tar_pax(const char *data, size_t size, struct tar_attributes *attrs)
{
	char *value, **target;
	uint64_t length, number;
	size_t offset, space, equal, end, value_size;
	unsigned int bit;
	int ret;

	offset = 0;
	while (offset < size) {
		space = offset;
		while (space < size && data[space] >= '0' &&
		       data[space] <= '9') {
			space++;
		}
		ret = tar_number(data + offset, space - offset, 10, &length);
		if (ret != LA_INF_OK || space == offset || space == size ||
		    data[space] != ' ' || length > size - offset ||
		    length <= space - offset + 3) {
			return (LA_INF_CORRUPT);
		}
		end = offset + (size_t)length;
		if (data[end - 1] != '\n') {
			return (LA_INF_CORRUPT);
		}
		equal = space + 1;
		while (equal < end - 1 && data[equal] != '=') {
			equal++;
		}
		if (equal == space + 1 || equal == end - 1) {
			return (LA_INF_CORRUPT);
		}
		value_size = end - equal - 2;
		target = NULL;
		bit = 0;
		if (equal - space - 1 == 4 &&
		    memcmp(data + space + 1, "path", 4) == 0) {
			target = &attrs->path;
		} else if (equal - space - 1 == 8 &&
			   memcmp(data + space + 1, "linkpath", 8) == 0) {
			target = &attrs->link;
		} else if (equal - space - 1 == 4 &&
			   memcmp(data + space + 1, "size", 4) == 0) {
			bit = 1;
		} else if (equal - space - 1 == 3 &&
			   memcmp(data + space + 1, "uid", 3) == 0) {
			bit = 2;
		} else if (equal - space - 1 == 3 &&
			   memcmp(data + space + 1, "gid", 3) == 0) {
			bit = 4;
		} else if (equal - space - 1 == 5 &&
			   memcmp(data + space + 1, "mtime", 5) == 0) {
			bit = 8;
		} else if (equal - space - 1 >= 10 &&
			   memcmp(data + space + 1, "GNU.sparse", 10) == 0) {
			return (LA_INF_UNSUPPORTED);
		}
		if (target != NULL) {
			if (value_size == 0) {
				free(*target);
				*target = NULL;
				offset = end;
				continue;
			}
			if (memchr(data + equal + 1, 0, value_size) != NULL) {
				return (LA_INF_CORRUPT);
			}
			value = tar_text(data + equal + 1, value_size);
			if (value == NULL) {
				return (LA_INF_NOMEM);
			}
			free(*target);
			*target = value;
		} else if (bit == 8) {
			ret = tar_time(data + equal + 1, value_size,
				       &attrs->mtime, &attrs->mtime_nsec);
			if (ret != LA_INF_OK) {
				return (ret);
			}
			attrs->flags |= bit;
		} else if (bit != 0) {
			ret = tar_number(data + equal + 1, value_size, 10,
					 &number);
			if (ret != LA_INF_OK || value_size == 0) {
				return (LA_INF_CORRUPT);
			}
			if (bit == 1) {
				attrs->size = number;
			} else if (bit == 2) {
				attrs->uid = number;
			} else {
				attrs->gid = number;
			}
			attrs->flags |= bit;
		}
		offset = end;
	}
	return (LA_INF_OK);
}

static int
tar_header(struct la_tar_parser *parser)
{
	struct la_tar_entry *entry;
	const uint8_t *header;
	uint64_t checksum, sum, number;
	size_t i, length, prefix;
	int ret;

	header = parser->header;
	entry = &parser->entry;
	sum = 0;
	for (i = 0; i < 512; i++) {
		sum += header[i];
	}
	if (sum == 0) {
		if (++parser->zeros == 2) {
			if (parser->pending) {
				return (LA_INF_CORRUPT);
			}
			parser->phase = TAR_TRAILER;
		}
		return (LA_INF_OK);
	}
	if (parser->zeros != 0) {
		return (LA_INF_CORRUPT);
	}
	ret = tar_number((const char *)header + 148, 8, 8, &checksum);
	for (i = 148; i < 156; i++) {
		sum = sum - header[i] + ' ';
	}
	if (ret != LA_INF_OK || checksum != sum) {
		return (LA_INF_CORRUPT);
	}
	memset(entry, 0, sizeof(*entry));
	entry->type = header[156] == 0 ? '0' : header[156];
	ret = tar_number((const char *)header + 124, 12, 8, &entry->size);
	if (ret != LA_INF_OK) {
		return (ret);
	}
	if (entry->type == 'x' || entry->type == 'g' || entry->type == 'L' ||
	    entry->type == 'K') {
		if (entry->size >= SIZE_MAX) {
			return (LA_INF_OVERFLOW);
		}
		parser->extension = calloc((size_t)entry->size + 1, 1);
		if (parser->extension == NULL) {
			return (LA_INF_NOMEM);
		}
		parser->extension_used = 0;
		parser->remaining = entry->size;
		parser->padding = (size_t)((512 - (entry->size & 511)) & 511);
		parser->phase = TAR_PAYLOAD;
		return (LA_INF_OK);
	}
	if (entry->type < '0' || entry->type > '7') {
		return (LA_INF_UNSUPPORTED);
	}
	length = 0;
	while (length < 100 && header[length] != 0) {
		length++;
	}
	prefix = 0;
	if (memcmp(header + 257, "ustar\0", 6) == 0) {
		while (prefix < 155 && header[345 + prefix] != 0) {
			prefix++;
		}
	}
	parser->path = calloc(prefix + length + 2, 1);
	parser->link = tar_text((char *)header + 157, 100);
	if (parser->path == NULL || parser->link == NULL) {
		ret = LA_INF_NOMEM;
		return (ret);
	}
	if (prefix != 0) {
		memcpy(parser->path, header + 345, prefix);
		parser->path[prefix++] = '/';
	}
	memcpy(parser->path + prefix, header, length);
	entry->path = parser->local.path != NULL    ? parser->local.path
		      : parser->global.path != NULL ? parser->global.path
						    : parser->path;
	entry->link = parser->local.link != NULL    ? parser->local.link
		      : parser->global.link != NULL ? parser->global.link
						    : parser->link;
	ret = tar_number((char *)header + 100, 8, 8, &number);
	if (ret != LA_INF_OK || number > 07777) {
		ret = LA_INF_CORRUPT;
		return (ret);
	}
	entry->mode = (uint32_t)number;
	ret = tar_number((char *)header + 108, 8, 8, &number);
	if ((parser->global.flags & 2) != 0) {
		number = parser->global.uid;
	}
	if ((parser->local.flags & 2) != 0) {
		number = parser->local.uid;
	}
	if (ret != LA_INF_OK || number > UINT32_MAX) {
		ret = LA_INF_CORRUPT;
		return (ret);
	}
	entry->uid = (uint32_t)number;
	ret = tar_number((char *)header + 116, 8, 8, &number);
	if ((parser->global.flags & 4) != 0) {
		number = parser->global.gid;
	}
	if ((parser->local.flags & 4) != 0) {
		number = parser->local.gid;
	}
	if (ret != LA_INF_OK || number > UINT32_MAX) {
		ret = LA_INF_CORRUPT;
		return (ret);
	}
	entry->gid = (uint32_t)number;
	ret = tar_signed((const char *)header + 136, 12, &entry->mtime);
	if (ret != LA_INF_OK) {
		return (ret);
	}
	if ((parser->global.flags & 8) != 0) {
		entry->mtime = parser->global.mtime;
		entry->mtime_nsec = parser->global.mtime_nsec;
	}
	if ((parser->local.flags & 8) != 0) {
		entry->mtime = parser->local.mtime;
		entry->mtime_nsec = parser->local.mtime_nsec;
	}
	if (entry->type == '3' || entry->type == '4') {
		ret = tar_number((char *)header + 329, 8, 8, &number);
		if (ret != LA_INF_OK || number > UINT32_MAX) {
			ret = LA_INF_CORRUPT;
			return (ret);
		}
		entry->device_major = (uint32_t)number;
		ret = tar_number((char *)header + 337, 8, 8, &number);
		if (ret != LA_INF_OK || number > UINT32_MAX) {
			ret = LA_INF_CORRUPT;
			return (ret);
		}
		entry->device_minor = (uint32_t)number;
	}
	if ((parser->global.flags & 1) != 0) {
		entry->size = parser->global.size;
	}
	if ((parser->local.flags & 1) != 0) {
		entry->size = parser->local.size;
	}
	parser->remaining = entry->size;
	parser->padding = (size_t)((512 - (entry->size & 511)) & 511);
	parser->phase = TAR_PAYLOAD;
	return (parser->callback == NULL
		    ? LA_INF_OK
		    : parser->callback(parser->argument, entry, LA_TAR_BEGIN,
				       NULL, 0));
}

static int
tar_complete(struct la_tar_parser *parser)
{
	int ret;

	ret = LA_INF_OK;
	if (parser->extension != NULL) {
		if (parser->entry.type == 'x' || parser->entry.type == 'g') {
			ret =
			    tar_pax(parser->extension, parser->extension_used,
				    parser->entry.type == 'g' ? &parser->global
							      : &parser->local);
			free(parser->extension);
		} else if (parser->entry.type == 'L') {
			free(parser->local.path);
			parser->local.path = parser->extension;
		} else {
			free(parser->local.link);
			parser->local.link = parser->extension;
		}
		parser->extension = NULL;
		if (parser->entry.type != 'g') {
			parser->pending = 1;
		}
	} else {
		if (parser->callback != NULL) {
			ret = parser->callback(parser->argument, &parser->entry,
					       LA_TAR_END, NULL, 0);
		}
		free(parser->path);
		free(parser->link);
		parser->path = NULL;
		parser->link = NULL;
		tar_attrs_free(&parser->local);
		parser->pending = 0;
	}
	parser->phase = TAR_HEADER;
	return (ret);
}

/* Empty files and aligned bodies complete even at a feed boundary. */
static int
tar_advance(struct la_tar_parser *parser)
{
	if (parser->phase == TAR_PAYLOAD && parser->remaining == 0) {
		parser->phase = TAR_PADDING;
	}
	if (parser->phase == TAR_PADDING && parser->padding == 0) {
		return (tar_complete(parser));
	}
	return (LA_INF_OK);
}

int
la_tar_create(la_tar_callback callback, void *argument,
	      struct la_tar_parser **parser)
{
	struct la_tar_parser *created;

	if (parser == NULL) {
		return (LA_INF_INVAL);
	}
	*parser = NULL;
	created = calloc(1, sizeof(*created));
	if (created == NULL) {
		return (LA_INF_NOMEM);
	}
	created->callback = callback;
	created->argument = argument;
	created->phase = TAR_HEADER;
	*parser = created;
	return (LA_INF_OK);
}

int
la_tar_feed(struct la_tar_parser *parser, const void *data, size_t size)
{
	const uint8_t *bytes;
	size_t chunk, i;
	int ret;

	if (parser == NULL || (data == NULL && size != 0)) {
		return (LA_INF_INVAL);
	}
	if (parser->error != 0) {
		return (parser->error);
	}
	bytes = data;
	while (size != 0) {
		chunk = size;
		ret = LA_INF_OK;
		switch (parser->phase) {
		case TAR_HEADER:
			if (chunk > 512 - parser->used) {
				chunk = 512 - parser->used;
			}
			memcpy(parser->header + parser->used, bytes, chunk);
			parser->used += chunk;
			if (parser->used == 512) {
				parser->used = 0;
				ret = tar_header(parser);
			}
			break;
		case TAR_PAYLOAD:
			if (chunk > parser->remaining) {
				chunk = (size_t)parser->remaining;
			}
			if (parser->extension != NULL) {
				memcpy(parser->extension +
					   parser->extension_used,
				       bytes, chunk);
				parser->extension_used += chunk;
			} else if (parser->callback != NULL) {
				ret = parser->callback(
				    parser->argument, &parser->entry,
				    LA_TAR_DATA, bytes, chunk);
			}
			parser->remaining -= chunk;
			break;
		case TAR_PADDING:
			if (chunk > parser->padding) {
				chunk = parser->padding;
			}
			parser->padding -= chunk;
			break;
		case TAR_TRAILER:
			for (i = 0; i < chunk; i++) {
				if (bytes[i] != 0) {
					ret = LA_INF_CORRUPT;
					break;
				}
			}
			parser->used = (parser->used + (chunk & 511)) & 511;
			break;
		}
		if (ret == LA_INF_OK) {
			ret = tar_advance(parser);
		}
		if (ret != LA_INF_OK) {
			parser->error = ret;
			return (ret);
		}
		bytes += chunk;
		size -= chunk;
	}
	return (LA_INF_OK);
}

int
la_tar_finish(struct la_tar_parser *parser)
{
	if (parser == NULL) {
		return (LA_INF_INVAL);
	}
	if (parser->error != 0) {
		return (parser->error);
	}
	if (parser->phase != TAR_TRAILER || parser->used != 0) {
		parser->error = LA_INF_CORRUPT;
	}
	return (parser->error);
}

void
la_tar_free(struct la_tar_parser *parser)
{
	if (parser == NULL) {
		return;
	}
	free(parser->path);
	free(parser->link);
	free(parser->extension);
	tar_attrs_free(&parser->local);
	tar_attrs_free(&parser->global);
	free(parser);
}

int
la_tar_walk(la_read_fn read, void *context, la_tar_callback callback,
	    void *argument)
{
	uint8_t buffer[4096];
	struct la_tar_parser *parser;
	long got;
	int ret;

	if (read == NULL) {
		return (LA_INF_INVAL);
	}
	ret = la_tar_create(callback, argument, &parser);
	if (ret != LA_INF_OK) {
		return (ret);
	}
	while ((got = read(context, buffer, sizeof(buffer))) > 0) {
		if ((size_t)got > sizeof(buffer)) {
			ret = LA_INF_IO;
			break;
		}
		ret = la_tar_feed(parser, buffer, (size_t)got);
		if (ret != LA_INF_OK) {
			break;
		}
	}
	if (got < 0) {
		ret = LA_INF_IO;
	} else if (ret == LA_INF_OK) {
		ret = la_tar_finish(parser);
	}
	la_tar_free(parser);
	return (ret);
}
