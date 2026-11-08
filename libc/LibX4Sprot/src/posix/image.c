/* !DEFINES!

$define %func XInitImage as function with args XImage *
$define %func XCreateImage as function with args Display *, Visual *,
	unsigned int, int, int, char *, unsigned int, unsigned int, int, int
$define %func XDestroyImage as function with args XImage *
$define %func XGetPixel as function with args XImage *, int, int
$define %func XPutPixel as function with args XImage *, int, int, unsigned long
$define %func XSubImage as function with args XImage *, int, int,
	unsigned int, unsigned int
$define %func XAddPixel as function with args XImage *, long
$define %func XPutImage as function with args Display *, Drawable, GC,
	XImage *, int, int, int, int, unsigned int, unsigned int
$define %func XGetImage as function with args Display *, Drawable, int, int,
	unsigned int, unsigned int, unsigned long, int

*/

/* !SPACE!

$space %export XInitImage, XCreateImage, XDestroyImage, XGetPixel, XPutPixel
$space %export XSubImage, XAddPixel, XPutImage, XGetImage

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
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#define XUTIL_DEFINE_FUNCTIONS
#include "xlib_internal.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#undef XDestroyImage
#undef XGetPixel
#undef XPutPixel
#undef XSubImage
#undef XAddPixel

Status
XInitImage(XImage *image)
{
	uint64_t minimum;

	if (image == NULL || image->byte_order != LSBFirst ||
	    image->width < 0 || image->height < 0 || image->xoffset < 0 ||
	    image->bytes_per_line < 0) {
		return (0);
	}
	if (image->depth == 24 && image->format == ZPixmap &&
	    image->bits_per_pixel == 32 && image->xoffset == 0) {
		minimum = (uint64_t)image->width * sizeof(uint32_t);
	} else if (image->depth == 1 && image->bits_per_pixel == 1 &&
	    image->bitmap_bit_order == LSBFirst &&
	    (image->format == XYBitmap || image->format == XYPixmap ||
	    image->format == ZPixmap)) {
		minimum = ((uint64_t)image->width + image->xoffset + 7) / 8;
	} else {
		return (0);
	}
	if (minimum > (uint32_t)image->bytes_per_line) {
		return (0);
	}
	image->f.create_image = XCreateImage;
	image->f.destroy_image = XDestroyImage;
	image->f.get_pixel = XGetPixel;
	image->f.put_pixel = XPutPixel;
	image->f.sub_image = XSubImage;
	image->f.add_pixel = XAddPixel;
	return (1);
}

XImage *
XCreateImage(Display *display, Visual *visual, unsigned int depth, int format,
    int offset, char *data, unsigned int width, unsigned int height,
    int pad, int bytes_per_line)
{
	XImage *image;
	uint64_t bits, stride;

	(void)display;
	if (width > INT32_MAX || height > INT32_MAX || offset < 0 ||
	    (pad != 8 && pad != 16 && pad != 32) ||
	    (depth != 1 && depth != 24) ||
	    (depth == 24 && (format != ZPixmap || offset != 0)) ||
	    (depth == 1 && format != XYBitmap && format != XYPixmap &&
	    format != ZPixmap)) {
		return (NULL);
	}
	bits = depth == 1 ? (uint64_t)width + (uint32_t)offset :
	    (uint64_t)width * 32;
	stride = ((bits + (uint32_t)pad - 1) / (uint32_t)pad) *
	    ((uint32_t)pad / 8);
	if (stride > INT32_MAX) {
		return (NULL);
	}
	image = calloc(1, sizeof(*image));
	if (image == NULL) {
		return (NULL);
	}
	image->width = (int)width;
	image->height = (int)height;
	image->format = format;
	image->xoffset = offset;
	image->data = data;
	image->byte_order = LSBFirst;
	image->bitmap_unit = 32;
	image->bitmap_pad = pad;
	image->bitmap_bit_order = LSBFirst;
	image->depth = (int)depth;
	image->bits_per_pixel = depth == 1 ? 1 : 32;
	image->bytes_per_line = bytes_per_line != 0 ?
	    bytes_per_line : (int)stride;
	if (depth == 24) {
		image->red_mask = visual != NULL ? visual->red_mask : 0xff0000;
		image->green_mask = visual != NULL ? visual->green_mask : 0xff00;
		image->blue_mask = visual != NULL ? visual->blue_mask : 0xff;
	}
	if (!XInitImage(image)) {
		free(image);
		return (NULL);
	}
	return (image);
}

int
XDestroyImage(XImage *image)
{
	if (image != NULL) {
		free(image->data);
		free(image);
	}
	return (1);
}

unsigned long
XGetPixel(XImage *image, int x, int y)
{
	size_t position;
	uint32_t pixel;

	if (image->data == NULL || x < 0 || y < 0 ||
	    x >= image->width || y >= image->height) {
		return (0);
	}
	if (image->depth == 1) {
		position = (size_t)(unsigned int)x + (unsigned int)image->xoffset;
		return (((unsigned char)image->data[
		    (size_t)y * image->bytes_per_line + position / 8] >>
		    (position & 7)) & 1u);
	}
	memcpy(&pixel, image->data + (size_t)y * image->bytes_per_line +
	    (size_t)x * sizeof(pixel), sizeof(pixel));
	return (pixel & 0xffffff);
}

int
XPutPixel(XImage *image, int x, int y, unsigned long value)
{
	unsigned char *byte;
	size_t position;
	uint32_t pixel;

	if (image->data == NULL || x < 0 || y < 0 ||
	    x >= image->width || y >= image->height) {
		return (0);
	}
	if (image->depth == 1) {
		position = (size_t)(unsigned int)x + (unsigned int)image->xoffset;
		byte = (unsigned char *)image->data +
		    (size_t)y * image->bytes_per_line + position / 8;
		*byte = (unsigned char)((*byte & ~(1u << (position & 7))) |
		    ((value & 1ul) << (position & 7)));
		return (1);
	}
	pixel = (uint32_t)value & 0xffffff;
	memcpy(image->data + (size_t)y * image->bytes_per_line +
	    (size_t)x * sizeof(pixel), &pixel, sizeof(pixel));
	return (1);
}

XImage *
XSubImage(XImage *source, int x, int y, unsigned int width,
    unsigned int height)
{
	XImage *image;
	size_t size;
	unsigned int row, column;

	if (x < 0 || y < 0 || source->data == NULL ||
	    (uint64_t)(unsigned int)x + width > (unsigned int)source->width ||
	    (uint64_t)(unsigned int)y + height > (unsigned int)source->height) {
		return (NULL);
	}
	image = XCreateImage(NULL, NULL, (unsigned int)source->depth,
	    source->format, 0, NULL, width, height, source->bitmap_pad, 0);
	if (image == NULL) {
		return (NULL);
	}
	size = (size_t)image->bytes_per_line * height;
	image->data = calloc(1, size != 0 ? size : 1);
	if (image->data == NULL) {
		(void)XDestroyImage(image);
		return (NULL);
	}
	for (row = 0; row < height; row++) {
		if (source->depth == 1) {
			for (column = 0; column < width; column++) {
				(void)XPutPixel(image, (int)column, (int)row,
				    XGetPixel(source, x + (int)column, y + (int)row));
			}
			continue;
		}
		memcpy(image->data + (size_t)row * image->bytes_per_line,
		    source->data + ((size_t)y + row) * source->bytes_per_line +
		    (size_t)x * sizeof(uint32_t), (size_t)width * sizeof(uint32_t));
	}
	return (image);
}

int
XAddPixel(XImage *image, long value)
{
	int x, y;

	for (y = 0; y < image->height; y++) {
		for (x = 0; x < image->width; x++) {
			(void)XPutPixel(image, x, y, XGetPixel(image, x, y) + value);
		}
	}
	return (1);
}

int
XPutImage(Display *public, Drawable drawable, GC gc, XImage *image,
    int source_x, int source_y, int destination_x, int destination_y,
    unsigned int width, unsigned int height)
{
	unsigned char body[X4_PACKET_BYTES];
	x4_display_t *display;
	x4_xdrawable_t *window;
	x4_gc_t *values_gc;
	uint32_t values[3], pixel;
	unsigned int row, column, count, index;
	unsigned int destination_depth;
	int result;

	display = (x4_display_t *)public;
	if (image == NULL || image->data == NULL || !XInitImage(image) ||
	    source_x < 0 || source_y < 0 || destination_x < 0 ||
	    destination_y < 0 || (uint64_t)(unsigned int)source_x + width >
	    (unsigned int)image->width ||
	    (uint64_t)(unsigned int)source_y + height >
	    (unsigned int)image->height) {
		return (0);
	}
	XLockDisplay(public);
	if (!x4DrawableGC(display, drawable, gc)) {
		XUnlockDisplay(public);
		return (0);
	}
	values_gc = (x4_gc_t *)gc;
	destination_depth = values_gc->depth;
	if (image->format != XYBitmap &&
	    (unsigned int)image->depth != destination_depth) {
		XUnlockDisplay(public);
		(void)x4XError(display, drawable, BadMatch);
		return (0);
	}
	result = 1;
	for (row = 0; row < height && result; row++) {
		for (column = 0; column < width && result; column += count) {
			count = width - column;
			if (count > (sizeof(body) - sizeof(values)) /
			    sizeof(uint32_t)) {
				count = (sizeof(body) - sizeof(values)) /
				    sizeof(uint32_t);
			}
			values[0] = (uint32_t)destination_x + column;
			values[1] = (uint32_t)destination_y + row;
			values[2] = count;
			memcpy(body, values, sizeof(values));
			for (index = 0; index < count; index++) {
				pixel = (uint32_t)XGetPixel(image,
				    source_x + (int)(column + index),
				    source_y + (int)row);
				if (image->format == XYBitmap) {
					pixel = (uint32_t)(pixel != 0 ?
					    values_gc->public.values.foreground :
					    values_gc->public.values.background);
				}
				pixel |= 0xff000000u;
				memcpy(body + sizeof(values) +
				    (size_t)index * sizeof(pixel), &pixel,
				    sizeof(pixel));
			}
			result = x4Rpc(display, X4_OP_IMAGE_ROW, (uint32_t)drawable,
			    body, sizeof(values) + (size_t)count * sizeof(pixel),
			    NULL) == 0;
		}
	}
	(void)pthread_mutex_lock(&display->state);
	window = x4FindDrawable(display, drawable);
	if (window != NULL) {
		window->dirty = 1;
	}
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(public);
	return (result);
}

XImage *
XGetImage(Display *public, Drawable drawable, int x, int y,
    unsigned int width, unsigned int height, unsigned long plane_mask,
    int format)
{
	x4_packet_t reply;
	x4_display_t *display;
	x4_xdrawable_t *resource;
	XImage *image;
	uint32_t values[3], pixel;
	unsigned int row, column, count, index;
	unsigned int depth;

	display = (x4_display_t *)public;
	if ((format != ZPixmap && format != XYPixmap) || x < 0 || y < 0 ||
	    (uint64_t)(unsigned int)x + width > UINT32_MAX ||
	    (uint64_t)(unsigned int)y + height > UINT32_MAX) {
		return (NULL);
	}
	(void)pthread_mutex_lock(&display->state);
	resource = x4FindDrawable(display, drawable);
	depth = drawable == display->screen.root ? 24 :
	    resource != NULL && !resource->destroyed ? resource->depth : 0;
	(void)pthread_mutex_unlock(&display->state);
	if (depth == 0 || (format == XYPixmap && depth != 1)) {
		return (NULL);
	}
	image = XCreateImage(public, &display->visual, depth, format, 0, NULL,
	    width, height, 32, 0);
	if (image == NULL) {
		return (NULL);
	}
	image->data = calloc(height != 0 ? height : 1,
	    image->bytes_per_line != 0 ? (size_t)image->bytes_per_line : 1);
	if (image->data == NULL) {
		(void)XDestroyImage(image);
		return (NULL);
	}
	XLockDisplay(public);
	for (row = 0; row < height; row++) {
		for (column = 0; column < width; column += count) {
			count = width - column;
			if (count > X4_PACKET_BYTES / sizeof(uint32_t)) {
				count = X4_PACKET_BYTES / sizeof(uint32_t);
			}
			values[0] = (uint32_t)x + column;
			values[1] = (uint32_t)y + row;
			values[2] = count;
			if (x4Rpc(display, X4_OP_IMAGE_READ_ROW, (uint32_t)drawable,
			    values, sizeof(values), &reply) != 0 ||
			    reply.length != X4_PACKET_HEADER +
			    count * sizeof(uint32_t)) {
				XUnlockDisplay(public);
				(void)XDestroyImage(image);
				return (NULL);
			}
			for (index = 0; index < count; index++) {
				memcpy(&pixel, reply.data +
				    (size_t)index * sizeof(pixel), sizeof(pixel));
				(void)XPutPixel(image, (int)(column + index), (int)row,
				    pixel & plane_mask);
			}
		}
	}
	XUnlockDisplay(public);
	return (image);
}
