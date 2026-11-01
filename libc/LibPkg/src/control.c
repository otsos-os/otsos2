/* !DEFINES!

$define %type pkg_slice as borrowed bounded text
$define %func control_line as function with args data, size, offset, end, next
$define %func control_name_equal as function with args name, text
$define %func pkg_control_init as procedure with args cursor, data, size
$define %func pkg_control_next as function with args cursor, paragraph
$define %func pkg_field_next as function with args paragraph, offset, field
$define %func pkg_field_get as function with args paragraph, name, field
$define %func pkg_field_text as function with args field, text
$define %func pkg_field_text_write as function with args
	field, buffer, capacity, written
$define %func pkg_slice_equal as function with args slice, text
$define %func pkg_slice_copy as function with args slice, text
$define %func pkg_strerror as function with args error

*/

/* !SPACE!

$space %internal control_line, control_name_equal
$space %export pkg_control_init, pkg_control_next, pkg_field_next
$space %export pkg_field_get, pkg_field_text, pkg_field_text_write
$space %export pkg_slice_equal, pkg_slice_copy
$space %export pkg_strerror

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

#include <pkg.h>
#include <stdlib.h>
#include <string.h>

static int
control_line(const char *data, size_t size, size_t offset, size_t *end,
	     size_t *next)
{
	size_t i;

	i = offset;
	while (i < size && data[i] != '\n') {
		if (data[i] == 0 || (data[i] == '\r' &&
				     (i + 1 == size || data[i + 1] != '\n'))) {
			return (PKG_EFORMAT);
		}
		i++;
	}
	*next = i < size ? i + 1 : i;
	*end = i > offset && data[i - 1] == '\r' ? i - 1 : i;
	return (PKG_OK);
}

static int
control_name_equal(struct pkg_slice name, const char *text)
{
	size_t i;
	unsigned char a, b;

	if (strlen(text) != name.size) {
		return (0);
	}
	for (i = 0; i < name.size; i++) {
		a = name.data[i];
		b = text[i];
		if (a >= 'A' && a <= 'Z') {
			a += 'a' - 'A';
		}
		if (b >= 'A' && b <= 'Z') {
			b += 'a' - 'A';
		}
		if (a != b) {
			return (0);
		}
	}
	return (1);
}

void
pkg_control_init(struct pkg_control *cursor, const void *data, size_t size)
{
	cursor->data = data;
	cursor->size = size;
	cursor->offset = 0;
	cursor->line = 1;
}

int
pkg_control_next(struct pkg_control *cursor, struct pkg_slice *paragraph)
{
	size_t begin, end, next;
	int ret;

	if (cursor == NULL || paragraph == NULL ||
	    (cursor->data == NULL && cursor->size != 0)) {
		return (PKG_EINVAL);
	}
	begin = cursor->offset;
	while (cursor->offset < cursor->size) {
		ret = control_line(cursor->data, cursor->size, cursor->offset,
				   &end, &next);
		if (ret != PKG_OK) {
			return (ret);
		}
		if (end == cursor->offset) {
			if (cursor->offset > begin) {
				paragraph->data = cursor->data + begin;
				paragraph->size = cursor->offset - begin;
				cursor->offset = next;
				cursor->line++;
				return (PKG_ITEM);
			}
			begin = next;
		}
		cursor->offset = next;
		cursor->line++;
	}
	if (cursor->offset > begin) {
		paragraph->data = cursor->data + begin;
		paragraph->size = cursor->offset - begin;
		return (PKG_ITEM);
	}
	return (PKG_DONE);
}

int
pkg_field_next(struct pkg_slice paragraph, size_t *offset,
	       struct pkg_field *field)
{
	size_t begin, colon, end, next, value_end, i;
	int ret;
	unsigned char c;

	if (offset == NULL || field == NULL || paragraph.data == NULL ||
	    *offset > paragraph.size) {
		return (PKG_EINVAL);
	}
	if (*offset == paragraph.size) {
		return (PKG_DONE);
	}
	begin = *offset;
	ret = control_line(paragraph.data, paragraph.size, begin, &end, &next);
	if (ret != PKG_OK || end == begin) {
		return (PKG_EFORMAT);
	}
	colon = begin;
	while (colon < end && paragraph.data[colon] != ':') {
		c = paragraph.data[colon];
		if (c < 33 || c > 126 || c == ':' ||
		    (colon == begin && (c == '#' || c == '-'))) {
			return (PKG_EFORMAT);
		}
		colon++;
	}
	if (colon == begin || colon == end) {
		return (PKG_EFORMAT);
	}
	field->name.data = paragraph.data + begin;
	field->name.size = colon - begin;
	begin = colon + 1;
	while (begin < end && (paragraph.data[begin] == ' ' ||
			       paragraph.data[begin] == '\t')) {
		begin++;
	}
	value_end = end;
	while (next < paragraph.size &&
	       (paragraph.data[next] == ' ' || paragraph.data[next] == '\t')) {
		i = next;
		ret = control_line(paragraph.data, paragraph.size, i, &end,
				   &next);
		if (ret != PKG_OK) {
			return (ret);
		}
		value_end = end;
	}
	field->value.data = paragraph.data + begin;
	field->value.size = value_end - begin;
	*offset = next;
	return (PKG_ITEM);
}

/* Lookup scans the complete paragraph, rejecting ambiguous duplicate fields. */
int
pkg_field_get(struct pkg_slice paragraph, const char *name,
	      struct pkg_field *field)
{
	struct pkg_field current;
	size_t offset;
	int ret, found;

	if (name == NULL || field == NULL) {
		return (PKG_EINVAL);
	}
	offset = 0;
	found = 0;
	while ((ret = pkg_field_next(paragraph, &offset, &current)) ==
	       PKG_ITEM) {
		if (control_name_equal(current.name, name)) {
			if (found) {
				return (PKG_EFORMAT);
			}
			*field = current;
			found = 1;
		}
	}
	return (ret < 0 ? ret : found ? PKG_ITEM : PKG_DONE);
}

int
pkg_field_text_write(const struct pkg_field *field, char *text,
    size_t capacity, size_t *written)
{
	size_t i, out, line_end;

	if (field == NULL || text == NULL || written == NULL ||
	    field->value.size == SIZE_MAX || capacity <= field->value.size) {
		return (PKG_EINVAL);
	}
	i = 0;
	out = 0;
	while (i < field->value.size) {
		line_end = i;
		while (line_end < field->value.size &&
		       field->value.data[line_end] != '\n') {
			line_end++;
		}
		if (line_end > i && field->value.data[line_end - 1] == '\r') {
			line_end--;
		}
		while (line_end > i &&
		       (field->value.data[line_end - 1] == ' ' ||
			field->value.data[line_end - 1] == '\t')) {
			line_end--;
		}
		/* A single dot is the Debian multiline empty-line encoding. */
		if (!(out > 0 && line_end == i + 1 &&
		      field->value.data[i] == '.')) {
			memcpy(text + out, field->value.data + i,
			       line_end - i);
			out += line_end - i;
		}
		while (i < field->value.size && field->value.data[i] != '\n') {
			i++;
		}
		if (i < field->value.size) {
			text[out++] = '\n';
			i++;
			if (i < field->value.size &&
			    (field->value.data[i] == ' ' ||
			     field->value.data[i] == '\t')) {
				i++;
			}
		}
	}
	text[out] = 0;
	*written = out;
	return (PKG_OK);
}

int
pkg_field_text(const struct pkg_field *field, char **text)
{
	char *result;
	size_t written;
	int ret;

	if (field == NULL || text == NULL || field->value.size == SIZE_MAX) {
		return (PKG_EINVAL);
	}
	*text = NULL;
	result = malloc(field->value.size + 1);
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	ret = pkg_field_text_write(field, result, field->value.size + 1,
	    &written);
	if (ret != PKG_OK) {
		free(result);
		return (ret);
	}
	*text = result;
	return (PKG_OK);
}

int
pkg_slice_equal(struct pkg_slice slice, const char *text)
{
	return (text != NULL && strlen(text) == slice.size &&
		memcmp(slice.data, text, slice.size) == 0);
}

int
pkg_slice_copy(struct pkg_slice slice, char **text)
{
	char *copy;

	if (text == NULL || slice.size == SIZE_MAX ||
	    (slice.data == NULL && slice.size != 0)) {
		return (PKG_EINVAL);
	}
	*text = NULL;
	copy = malloc(slice.size + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	if (slice.size != 0) {
		memcpy(copy, slice.data, slice.size);
	}
	copy[slice.size] = 0;
	*text = copy;
	return (PKG_OK);
}

const char *
pkg_strerror(int error)
{
	switch (error) {
	case PKG_OK:
		return ("success");
	case PKG_EINVAL:
		return ("invalid argument");
	case PKG_ENOMEM:
		return ("out of memory");
	case PKG_EFORMAT:
		return ("malformed package metadata");
	case PKG_EIO:
		return ("input/output error");
	case PKG_EUNSUPPORTED:
		return ("unsupported format or operation");
	case PKG_EVERIFY:
		return ("signature or checksum verification failed");
	case PKG_EDEPEND:
		return ("dependencies cannot be satisfied");
	case PKG_ECONFLICT:
		return ("package conflict");
	case PKG_EOVERFLOW:
		return ("size or integer overflow");
	case PKG_ENOTFOUND:
		return ("package not found");
	default:
		return ("unknown package error");
	}
}
