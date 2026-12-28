/* !DEFINES!

$define %type li_image_t as captured desktop in ARGB8888
$define %func expand_pixels as procedure with args li_image_t *, uint32_t
$define %func capture as function with args li_image_t *
$define %func open_shot as function with args char *, size_t
$define %func main as start with args void

*/

/* !SPACE!

$space %internal expand_pixels, capture, open_shot
$space %export main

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

#include <errno.h>
#include <libimage.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>

#define SHOT_DIR "/usr/share/screenshots"

static void
expand_pixels(li_image_t *image, uint32_t bpp)
{
	const uint8_t *src;
	size_t i;
	uint32_t pixel, red, green, blue;

	for (i = (size_t)image->width * image->height; i > 0; i--) {
		src = (const uint8_t *)image->pixels + (i - 1) * (bpp / 8);
		if (bpp == 24) {
			red = src[2];
			green = src[1];
			blue = src[0];
		} else {
			pixel = src[0] | (src[1] << 8);
			red = (pixel >> 11) * 255 / 31;
			green = ((pixel >> 5) & 63) * 255 / 63;
			blue = (pixel & 31) * 255 / 31;
		}
		image->pixels[i - 1] = (red << 16) | (green << 8) | blue;
	}
}

static int
capture(li_image_t *image)
{
	struct api_drm_info mode;
	struct api_drm_capture request;

	if (drmInfo(&mode) != 0 || !mode.available || !mode.width ||
	    !mode.height || mode.width > LI_MAX_DIM ||
	    mode.height > LI_MAX_DIM ||
	    mode.width * mode.height > LI_MAX_PIXELS ||
	    (mode.bpp != 16 && mode.bpp != 24 && mode.bpp != 32)) {
		fprintf(stderr, "sshot: unsupported or missing display\n");
		return (-1);
	}
	image->width = mode.width;
	image->height = mode.height;
	image->pitch = mode.width * sizeof(*image->pixels);
	image->format = LI_FORMAT_UNKNOWN;
	image->has_alpha = 0;
	image->pixels = malloc((size_t)image->pitch * image->height);
	if (!image->pixels) {
		fprintf(stderr, "sshot: out of memory\n");
		return (-1);
	}
	request.pixels = image->pixels;
	request.width = mode.width;
	request.height = mode.height;
	request.bpp = mode.bpp;
	request.generation = mode.generation;
	if (drmCapture(&request) != 0) {
		fprintf(stderr, "sshot: capture failed: %s\n", strerror(errno));
		free(image->pixels);
		return (-1);
	}
	if (mode.bpp != 32) {
		expand_pixels(image, mode.bpp);
	}
	return (0);
}

static int
open_shot(char *path, size_t size)
{
	struct api_timeinfo now;
	unsigned long long seconds;
	unsigned index;
	int handle, length;

	if (dataDir(API_DATA_DIR_MKDIR, SHOT_DIR, NULL) != 0 &&
	    errno != EEXIST) {
		return (-1);
	}
	seconds = sysTimeInfo(&now) == 0 ? now.wall_sec : 0;
	for (index = 1; index != 0; index++) {
		length = snprintf(path, size, SHOT_DIR "/sshot-%llu-%u.png",
		    seconds, index);
		if (length < 0 || (size_t)length >= size) {
			errno = EINVAL;
			return (-1);
		}
		handle = dataOpen(path, API_OPEN_WRITE | API_OPEN_CREATE |
		    API_OPEN_EXCL);
		if (handle >= 0 || errno != EEXIST) {
			return (handle);
		}
	}
	return (-1);
}

int
main(void)
{
	char path[96];
	li_image_t image;
	int handle, result;

	if (capture(&image) != 0) {
		return (1);
	}
	handle = open_shot(path, sizeof(path));
	if (handle < 0) {
		fprintf(stderr, "sshot: " SHOT_DIR ": %s\n", strerror(errno));
		free(image.pixels);
		return (1);
	}
	result = li_png_write(handle, &image);
	free(image.pixels);
	if (dataClose(handle) != 0 || result != LI_OK) {
		(void)fsUnlink(path);
		fprintf(stderr, "sshot: cannot save %s\n", path);
		return (1);
	}
	printf("%s\n", path);
	return (0);
}
