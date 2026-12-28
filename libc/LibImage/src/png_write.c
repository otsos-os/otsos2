/* !DEFINES!

$define %type li_image_t as ARGB8888 raster with byte pitch
$define %func put32 as procedure with args uint8_t *, uint32_t
$define %func chunk as function with args int, const char *, const void *,
    size_t
$define %func write_idat as function with args void *, const void *, size_t
$define %func filter_rows as procedure with args const li_image_t *, uint8_t *
$define %func li_png_write as function with args int, const li_image_t *

*/

/* !SPACE!

$space %internal put32, chunk, write_idat, filter_rows
$space %export li_png_write

*/

/*
 * BSD 2-Clause License
 *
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
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <libarchive.h>
#include <libimage.h>
#include <native.h>
#include <stdlib.h>
#include <string.h>

static void
put32(uint8_t *p, uint32_t value)
{
	p[0] = value >> 24;
	p[1] = value >> 16;
	p[2] = value >> 8;
	p[3] = value;
}

static int
chunk(int handle, const char *type, const void *data, size_t len)
{
	struct api_io_vector vectors[3];
	uint8_t header[8], trailer[4];
	ssize_t written;
	size_t done;
	uint32_t crc, index;

	put32(header, len);
	memcpy(header + 4, type, 4);
	crc = la_crc32_update(0xffffffffu, type, 4);
	if (len != 0) {
		crc = la_crc32_update(crc, data, len);
	}
	put32(trailer, crc ^ 0xffffffffu);
	vectors[0].buffer = (uintptr_t)header;
	vectors[0].length = sizeof(header);
	vectors[1].buffer = (uintptr_t)data;
	vectors[1].length = len;
	vectors[2].buffer = (uintptr_t)trailer;
	vectors[2].length = sizeof(trailer);
	index = 0;
	while (index < 3) {
		written = ioWritev(handle, vectors + index, 3 - index, 0);
		if (written <= 0) {
			return (LI_ERR_IO);
		}
		done = (size_t)written;
		while (index < 3 && done >= vectors[index].length) {
			done -= vectors[index].length;
			index++;
		}
		if (index < 3) {
			vectors[index].buffer += done;
			vectors[index].length -= done;
		}
	}
	return (LI_OK);
}

static int
write_idat(void *arg, const void *data, size_t len)
{
	return (chunk(*(int *)arg, "IDAT", data, len));
}

/* PNG Sub stores differences from the same channel of the left pixel. */
static void
filter_rows(const li_image_t *img, uint8_t *dst)
{
	const uint32_t *row;
	uint32_t x, y, pixel, left;

	for (y = 0; y < img->height; y++) {
		row = img->pixels + (size_t)y * (img->pitch / 4);
		*dst++ = 1;
		left = 0;
		for (x = 0; x < img->width; x++) {
			pixel = row[x];
			*dst++ = (pixel >> 16) - (left >> 16);
			*dst++ = (pixel >> 8) - (left >> 8);
			*dst++ = pixel - left;
			if (img->has_alpha) {
				*dst++ = (pixel >> 24) - (left >> 24);
			}
			left = pixel;
		}
	}
}

int
li_png_write(int handle, const li_image_t *img)
{
	static const uint8_t signature[] = {
		137, 80, 78, 71, 13, 10, 26, 10
	};
	uint8_t header[13];
	uint8_t *raw;
	size_t size;
	int result;

	if (handle < 0 || !img || !img->pixels || !img->width ||
	    !img->height || img->pitch % 4 || img->pitch / 4 < img->width) {
		return (LI_ERR_INVAL);
	}
	if (img->width > LI_MAX_DIM || img->height > LI_MAX_DIM ||
	    img->width * img->height > LI_MAX_PIXELS) {
		return (LI_ERR_TOO_LARGE);
	}
	size = (1 + img->width * (img->has_alpha ? 4 : 3)) * img->height;
	raw = malloc(size);
	if (!raw) {
		return (LI_ERR_NOMEM);
	}
	filter_rows(img, raw);
	put32(header, img->width);
	put32(header + 4, img->height);
	header[8] = 8;
	header[9] = img->has_alpha ? 6 : 2;
	memset(header + 10, 0, 3);
	if (dataWriteFull(handle, signature, sizeof(signature)) ||
	    chunk(handle, "IHDR", header, sizeof(header))) {
		free(raw);
		return (LI_ERR_IO);
	}
	result = la_zlib_deflate(raw, size, write_idat, &handle);
	free(raw);
	if (result != LA_INF_OK) {
		return (result == LA_INF_NOMEM ? LI_ERR_NOMEM : LI_ERR_IO);
	}
	return (chunk(handle, "IEND", NULL, 0));
}
