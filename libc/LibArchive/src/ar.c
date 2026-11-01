/* !DEFINES!

$define %type ar_reader as byte-bounded ar member reader
$define %func ar_read as function with args context, buffer, size
$define %func ar_full as function with args read, context, buffer, size
$define %func ar_decimal as function with args bytes, size, number
$define %func la_ar_walk as function with args read, context, callback, argument

*/

/* !SPACE!

$space %internal ar_read, ar_full, ar_decimal
$space %export la_ar_walk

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
#include <string.h>

struct ar_reader {
	la_read_fn read;
	void *context;
	uint64_t remaining;
};

static long
ar_read(void *context, void *buffer, size_t size)
{
	struct ar_reader *reader;
	long got;

	reader = context;
	if (size > reader->remaining) {
		size = (size_t)reader->remaining;
	}
	if (size == 0) {
		return (0);
	}
	got = reader->read(reader->context, buffer, size);
	if (got <= 0 || (size_t)got > size) {
		return (-1);
	}
	reader->remaining -= (uint64_t)got;
	return (got);
}

static int
ar_full(la_read_fn read, void *context, void *buffer, size_t size)
{
	unsigned char *bytes;
	size_t done;
	long got;

	bytes = buffer;
	done = 0;
	while (done < size) {
		got = read(context, bytes + done, size - done);
		if (got < 0 || (size_t)got > size - done) {
			return (LA_INF_IO);
		}
		if (got == 0) {
			return (done == 0 ? 1 : LA_INF_CORRUPT);
		}
		done += (size_t)got;
	}
	return (LA_INF_OK);
}

static int
ar_decimal(const char *text, size_t size, uint64_t *number)
{
	uint64_t value;
	size_t i;
	unsigned int digit;

	i = 0;
	value = 0;
	if (size == 0 || text[0] < '0' || text[0] > '9') {
		return (LA_INF_CORRUPT);
	}
	while (i < size && text[i] >= '0' && text[i] <= '9') {
		digit = (unsigned int)(text[i++] - '0');
		if (value > (UINT64_MAX - digit) / 10) {
			return (LA_INF_CORRUPT);
		}
		value = value * 10 + digit;
	}
	while (i < size && text[i] == ' ') {
		i++;
	}
	if (i != size) {
		return (LA_INF_CORRUPT);
	}
	*number = value;
	return (LA_INF_OK);
}

int
la_ar_walk(la_read_fn read, void *context, la_ar_callback callback,
	   void *argument)
{
	char skip[4096];
	char header[60];
	struct la_ar_entry entry;
	struct ar_reader member;
	char magic[8];
	uint64_t position;
	size_t length, chunk;
	int ret;

	if (read == NULL) {
		return (LA_INF_INVAL);
	}
	ret = ar_full(read, context, magic, sizeof(magic));
	if (ret != LA_INF_OK || memcmp(magic, "!<arch>\n", 8) != 0) {
		return (ret == LA_INF_IO ? ret : LA_INF_CORRUPT);
	}
	position = 8;
	for (;;) {
		ret = ar_full(read, context, header, sizeof(header));
		if (ret == 1) {
			return (LA_INF_OK);
		}
		if (ret != LA_INF_OK || header[58] != '`' ||
		    header[59] != '\n') {
			return (ret == LA_INF_IO ? ret : LA_INF_CORRUPT);
		}
		memset(&entry, 0, sizeof(entry));
		length = 16;
		while (length > 0 && header[length - 1] == ' ') {
			length--;
		}
		if (length > 0 && header[length - 1] == '/') {
			length--;
		}
		if (length == 0 || header[0] == '/' || header[0] == '#') {
			return (LA_INF_UNSUPPORTED);
		}
		memcpy(entry.name, header, length);
		ret = ar_decimal(header + 48, 10, &entry.size);
		if (ret != LA_INF_OK || position > UINT64_MAX - 61 ||
		    entry.size > UINT64_MAX - position - 60 - 1) {
			return (LA_INF_CORRUPT);
		}
		entry.offset = position + 60;
		member.read = read;
		member.context = context;
		member.remaining = entry.size;
		if (callback != NULL) {
			ret = callback(argument, &entry, ar_read, &member);
			if (ret != 0) {
				return (ret);
			}
		}
		while (member.remaining != 0) {
			chunk = member.remaining < sizeof(skip)
				    ? (size_t)member.remaining
				    : sizeof(skip);
			ret = ar_full(ar_read, &member, skip, chunk);
			if (ret != LA_INF_OK) {
				return (ret == 1 ? LA_INF_CORRUPT : ret);
			}
		}
		if ((entry.size & 1) != 0) {
			ret = ar_full(read, context, skip, 1);
			if (ret != LA_INF_OK || skip[0] != '\n') {
				return (ret == LA_INF_IO ? ret
							 : LA_INF_CORRUPT);
			}
		}
		position = entry.offset + entry.size + (entry.size & 1);
	}
}
