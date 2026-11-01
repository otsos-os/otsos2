/* !DEFINES!

$define %func fm_path_normalize as function with args char *, size_t
$define %func fm_path_join as function with args char *, size_t, const char *,
    const char *
$define %func fm_path_parent as function with args char *, size_t, const char *
$define %func fm_path_base as function with args const char *
$define %func fm_path_ext_eq as function with args const char *, const char *

*/

/* !SPACE!

$space %export fm_path_normalize, fm_path_join, fm_path_parent
$space %export fm_path_base, fm_path_ext_eq

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "fm_internal.h"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int
fm_path_normalize(char *path, size_t capacity)
{
	size_t length, read_pos, write_pos, start, part;

	if (path == NULL || capacity < 2) {
		errno = EINVAL;
		return (-1);
	}
	length = strnlen(path, capacity);
	if (length == capacity || (path[0] != '/' && length + 1 >= capacity)) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	if (path[0] != '/') {
		memmove(path + 1, path, length + 1);
		path[0] = '/';
	}
	read_pos = write_pos = 1;
	while (path[read_pos] != '\0') {
		while (path[read_pos] == '/') {
			read_pos++;
		}
		start = read_pos;
		while (path[read_pos] != '\0' && path[read_pos] != '/') {
			read_pos++;
		}
		part = read_pos - start;
		if (part == 0 || (part == 1 && path[start] == '.')) {
			continue;
		}
		if (part == 2 && path[start] == '.' && path[start + 1] == '.') {
			while (write_pos > 1 && path[write_pos - 1] != '/') {
				write_pos--;
			}
			if (write_pos > 1) {
				write_pos--;
			}
			continue;
		}
		if (write_pos > 1) {
			path[write_pos] = '/';
			write_pos++;
		}
		memmove(path + write_pos, path + start, part);
		write_pos += part;
	}
	path[write_pos] = '\0';
	return (0);
}

int
fm_path_join(char *out, size_t cap, const char *dir, const char *name)
{
	size_t dirlen;
	int n;

	if (out == NULL || cap == 0 || dir == NULL || name == NULL) {
		errno = EINVAL;
		return (-1);
	}
	while (name[0] == '/') {
		name++;
	}
	dirlen = strlen(dir);
	if (dirlen == 0 || (dirlen == 1 && dir[0] == '/')) {
		n = snprintf(out, cap, "/%s", name);
	} else {
		n = snprintf(out, cap, "%s/%s", dir, name);
	}
	if (n < 0 || (size_t)n >= cap) {
		out[0] = '\0';
		errno = ENAMETOOLONG;
		return (-1);
	}
	return (0);
}

int
fm_path_parent(char *out, size_t cap, const char *path)
{
	size_t len;
	size_t pos;

	if (out == NULL || cap < 2 || path == NULL) {
		errno = EINVAL;
		return (-1);
	}
	len = strlen(path);
	while (len > 1 && path[len - 1] == '/') {
		len--;
	}
	pos = len;
	while (pos > 0 && path[pos - 1] != '/') {
		pos--;
	}
	while (pos > 1 && path[pos - 1] == '/') {
		pos--;
	}
	if (pos == 0) {
		pos = 1;
	}
	if (pos >= cap) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	memmove(out, path, pos);
	out[pos] = '\0';
	if (out[0] == '\0') {
		out[0] = '/';
		out[1] = '\0';
	}
	return (0);
}

const char *
fm_path_base(const char *path)
{
	const char *base;
	size_t len;

	if (path == NULL) {
		return ("");
	}
	len = strlen(path);
	while (len > 1 && path[len - 1] == '/') {
		len--;
	}
	base = path;
	while (len > 1) {
		if (path[len - 1] == '/') {
			base = path + len;
			break;
		}
		len--;
	}
	return (base);
}

int
fm_path_ext_eq(const char *name, const char *ext)
{
	size_t namelen;
	size_t extlen;

	if (name == NULL || ext == NULL || ext[0] == '\0') {
		return (0);
	}
	namelen = strlen(name);
	extlen = strlen(ext);
	if (namelen <= extlen) {
		return (0);
	}
	if (name[namelen - extlen - 1] != '.') {
		return (0);
	}
	return (strcasecmp(name + namelen - extlen, ext) == 0);
}
