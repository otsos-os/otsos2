/* !DEFINES!

$define %type gzip_reader as bounded compressed stream and output checksum
$define %func gzip_byte as function with args reader, byte
$define %func gzip_read as function with args context, buffer, size
$define %func gzip_write as function with args context, bytes, size
$define %func gzip_le32 as function with args bytes
$define %func la_gzip_stream as function with args
	read, context, size, write, arg

*/

/* !SPACE!

$space %internal gzip_byte, gzip_read, gzip_write, gzip_le32
$space %export la_gzip_stream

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

struct gzip_reader {
	la_read_fn read;
	la_write_fn write;
	void *context;
	void *argument;
	uint64_t remaining;
	uint64_t produced;
	uint32_t crc;
	uint32_t header_crc;
	int error;
};

static int
gzip_byte(struct gzip_reader *reader, uint8_t *byte)
{
	long got;

	if (reader->remaining == 0) {
		return (LA_INF_CORRUPT);
	}
	got = reader->read(reader->context, byte, 1);
	if (got != 1) {
		return (got < 0 ? LA_INF_IO : LA_INF_CORRUPT);
	}
	reader->remaining--;
	reader->header_crc = la_crc32_update(reader->header_crc, byte, 1);
	return (LA_INF_OK);
}

/* The DEFLATE reader cannot consume the gzip trailer. */
static long
gzip_read(void *context, void *buffer, size_t size)
{
	struct gzip_reader *reader;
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
		reader->error = got < 0 ? LA_INF_IO : LA_INF_CORRUPT;
		return (-1);
	}
	reader->remaining -= (uint64_t)got;
	return (got);
}

static int
gzip_write(void *context, const void *data, size_t size)
{
	struct gzip_reader *reader;
	int ret;

	reader = context;
	if (size > UINT64_MAX - reader->produced) {
		reader->error = LA_INF_OVERFLOW;
		return (-1);
	}
	ret = reader->write(reader->argument, data, size);
	if (ret != 0) {
		reader->error = ret;
		return (-1);
	}
	reader->produced += size;
	reader->crc = la_crc32_update(reader->crc, data, size);
	return (0);
}

static uint32_t
gzip_le32(const uint8_t *bytes)
{
	return ((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
		((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24));
}

/* Decode one byte-bounded gzip member, including its header and trailer. */
int
la_gzip_stream(la_read_fn read, void *context, uint64_t compressed_size,
	       la_write_fn write, void *argument)
{
	struct gzip_reader reader;
	uint8_t header[10];
	uint8_t trailer[8];
	la_inflate_t *inflate;
	void *window;
	uint64_t produced;
	size_t i, extra;
	uint32_t crc;
	int ret;
	uint8_t check[2];
	uint8_t byte;

	if (read == NULL || write == NULL || compressed_size < 18) {
		return (LA_INF_INVAL);
	}
	memset(&reader, 0, sizeof(reader));
	reader.read = read;
	reader.context = context;
	reader.write = write;
	reader.argument = argument;
	reader.remaining = compressed_size;
	reader.header_crc = 0xFFFFFFFFU;
	reader.crc = 0xFFFFFFFFU;
	for (i = 0; i < sizeof(header); i++) {
		ret = gzip_byte(&reader, &header[i]);
		if (ret != LA_INF_OK) {
			return (ret);
		}
	}
	if (header[0] != 0x1F || header[1] != 0x8B || header[2] != 8 ||
	    (header[3] & 0xE0) != 0) {
		return (LA_INF_CORRUPT);
	}
	if ((header[3] & 4) != 0) {
		ret = gzip_byte(&reader, &check[0]);
		if (ret == LA_INF_OK) {
			ret = gzip_byte(&reader, &check[1]);
		}
		if (ret != LA_INF_OK) {
			return (ret);
		}
		extra = (size_t)check[0] | ((size_t)check[1] << 8);
		for (i = 0; i < extra; i++) {
			ret = gzip_byte(&reader, &byte);
			if (ret != LA_INF_OK) {
				return (ret);
			}
		}
	}
	for (i = 8; i <= 16; i *= 2) {
		if ((header[3] & i) != 0) {
			do {
				ret = gzip_byte(&reader, &byte);
				if (ret != LA_INF_OK) {
					return (ret);
				}
			} while (byte != 0);
		}
	}
	if ((header[3] & 2) != 0) {
		crc = reader.header_crc ^ 0xFFFFFFFFU;
		ret = gzip_byte(&reader, &check[0]);
		if (ret == LA_INF_OK) {
			ret = gzip_byte(&reader, &check[1]);
		}
		if (ret != LA_INF_OK ||
		    ((crc & 0xFFFF) !=
		     ((uint32_t)check[0] | ((uint32_t)check[1] << 8)))) {
			return (ret == LA_INF_IO ? ret : LA_INF_CORRUPT);
		}
	}
	if (reader.remaining <= 8) {
		return (LA_INF_CORRUPT);
	}
	reader.remaining -= 8;
	inflate = malloc(sizeof(*inflate));
	window = malloc(LA_INF_WINDOW);
	if (inflate == NULL || window == NULL) {
		free(inflate);
		free(window);
		return (LA_INF_NOMEM);
	}
	ret = la_inflate_stream(inflate, window, LA_INF_WINDOW, gzip_read,
				&reader, gzip_write, &reader, &produced);
	if (reader.error != 0) {
		ret = reader.error;
	}
	if (ret == LA_INF_OK &&
	    (reader.remaining != 0 || inflate->in_pos != inflate->in_len)) {
		ret = LA_INF_CORRUPT;
	}
	free(inflate);
	free(window);
	if (ret != LA_INF_OK) {
		return (ret);
	}
	reader.remaining = 8;
	for (i = 0; i < sizeof(trailer); i++) {
		ret = gzip_byte(&reader, &trailer[i]);
		if (ret != LA_INF_OK) {
			return (ret);
		}
	}
	if (gzip_le32(trailer) != (reader.crc ^ 0xFFFFFFFFU) ||
	    gzip_le32(trailer + 4) != (uint32_t)reader.produced) {
		return (LA_INF_CORRUPT);
	}
	return (LA_INF_OK);
}
