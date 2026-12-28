/* !DEFINES!

$define %type pm_file as application-owned file and borrowed package source
$define %func file_read as function with args context, offset, buffer, size
$define %func pm_file_open as function with args path, file
$define %func pm_file_close as function with args file
$define %func pm_file_read_all as function with args path, data, size

*/

/* !SPACE!

$space %internal file_read
$space %export pm_file_open, pm_file_close
$space %export pm_file_read_all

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

#include <pm_file.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static long
file_read(void *context, uint64_t offset, void *buffer, size_t size)
{
	struct pm_file *file;
	size_t got;

	file = context;
	if (offset > LONG_MAX || size > LONG_MAX) {
		return (-1);
	}
	if (file->offset != offset) {
		if (fseek(file->stream, (long)offset, SEEK_SET) != 0) {
			return (-1);
		}
		file->offset = offset;
	}
	got = fread(buffer, 1, size, file->stream);
	if (ferror(file->stream) || got > UINT64_MAX - file->offset) {
		return (-1);
	}
	file->offset += got;
	return ((long)got);
}

int
pm_file_open(const char *path, struct pm_file *file)
{
	long length;
	int error;

	if (path == NULL || file == NULL) {
		return (PKG_EINVAL);
	}
	memset(file, 0, sizeof(*file));
	file->stream = fopen(path, "rb");
	if (file->stream == NULL) {
		return (errno == ENOENT ? PKG_ENOTFOUND : PKG_EIO);
	}
	length = -1;
	if (fseek(file->stream, 0, SEEK_END) == 0) {
		length = ftell(file->stream);
	}
	if (length < 0 || fseek(file->stream, 0, SEEK_SET) != 0) {
		error = errno;
		pm_file_close(file);
		errno = error;
		return (PKG_EIO);
	}
	file->source.read = file_read;
	file->source.context = file;
	file->source.size = (uint64_t)length;
	return (PKG_OK);
}

int
pm_file_close(struct pm_file *file)
{
	int ret;

	if (file == NULL) {
		return (PKG_EINVAL);
	}
	ret = PKG_OK;
	if (file->stream != NULL && fclose(file->stream) != 0) {
		ret = PKG_EIO;
	}
	memset(file, 0, sizeof(*file));
	return (ret);
}

int
pm_file_read_all(const char *path, char **data, size_t *size)
{
	struct pm_file file;
	char *buffer;
	size_t offset, length, chunk;
	long got;
	int ret, closed, error;

	if (data == NULL || size == NULL) {
		return (PKG_EINVAL);
	}
	*data = NULL;
	*size = 0;
	ret = pm_file_open(path, &file);
	if (ret == PKG_EIO) {
		fprintf(stderr, "%s: open or seek: %s\n", path,
		    strerror(errno));
	}
	if (ret != PKG_OK) {
		return (ret);
	}
	buffer = NULL;
	if (file.source.size >= SIZE_MAX) {
		ret = PKG_EOVERFLOW;
	} else {
		length = (size_t)file.source.size;
		buffer = malloc(length + 1);
		if (buffer == NULL) {
			ret = PKG_ENOMEM;
		} else {
			offset = 0;
			while (offset < length) {
				chunk = length - offset;
				if (chunk > INT_MAX) {
					chunk = INT_MAX;
				}
				got = file.source.read(&file, offset,
				    buffer + offset, chunk);
				if (got <= 0 || (size_t)got > chunk) {
					error = errno;
					fprintf(stderr, "%s: read at %zu: %s\n",
					    path, offset, got == 0 ?
					    "unexpected EOF" : strerror(error));
					ret = PKG_EIO;
					break;
				}
				offset += (size_t)got;
			}
			buffer[length] = 0;
		}
	}
	closed = pm_file_close(&file);
	if (closed == PKG_EIO) {
		fprintf(stderr, "%s: close: %s\n", path, strerror(errno));
	}
	if (ret == PKG_OK) {
		ret = closed;
	}
	if (ret != PKG_OK) {
		free(buffer);
		return (ret);
	}
	*data = buffer;
	*size = length;
	return (PKG_OK);
}
