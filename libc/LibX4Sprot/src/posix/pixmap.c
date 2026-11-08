/* !DEFINES!

$define %func XCreatePixmap as function with args Display *, Drawable,
	unsigned int, unsigned int, unsigned int
$define %func XFreePixmap as function with args Display *, Pixmap
$define %func bitmap_create as function with args Display *, Drawable,
	const char *, unsigned int, unsigned int, unsigned long, unsigned long,
	unsigned int
$define %func XCreateBitmapFromData as function with args Display *, Drawable,
	const char *, unsigned int, unsigned int
$define %func XCreatePixmapFromBitmapData as function with args Display *,
	Drawable, char *, unsigned int, unsigned int, unsigned long,
	unsigned long, unsigned int
$define %func XGetGeometry as function with args Display *, Drawable,
	Window *, int *, int *, unsigned int *, unsigned int *, unsigned int *,
	unsigned int *
$define %func XListPixmapFormats as function with args Display *, int *

*/

/* !SPACE!

$space %internal bitmap_create
$space %export XCreatePixmap, XFreePixmap, XCreateBitmapFromData
$space %export XCreatePixmapFromBitmapData, XGetGeometry, XListPixmapFormats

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

#include "xlib_internal.h"
#include <stdlib.h>
#include <string.h>

Pixmap
XCreatePixmap(Display *public, Drawable reference, unsigned int width,
    unsigned int height, unsigned int depth)
{
	x4_packet_t reply;
	x4_display_t *display;
	x4_xdrawable_t *drawable;
	uint32_t values[3];
	int valid;

	display = (x4_display_t *)public;
	if (width == 0 || height == 0 || width > 65535 || height > 65535) {
		(void)x4XRequestError(display, width == 0 || width > 65535 ?
		    width : height, BadValue, X_CreatePixmap);
		return (None);
	}
	if (depth != 1 && depth != 24) {
		(void)x4XRequestError(display, depth, BadValue, X_CreatePixmap);
		return (None);
	}
	XLockDisplay(public);
	(void)pthread_mutex_lock(&display->state);
	valid = reference == display->screen.root ||
	    (x4FindDrawable(display, reference) != NULL &&
	    !x4FindDrawable(display, reference)->destroyed);
	(void)pthread_mutex_unlock(&display->state);
	if (!valid) {
		XUnlockDisplay(public);
		(void)x4XRequestError(display, reference, BadDrawable, X_CreatePixmap);
		return (None);
	}
	drawable = calloc(1, sizeof(*drawable));
	if (drawable == NULL) {
		XUnlockDisplay(public);
		return (None);
	}
	values[0] = width;
	values[1] = height;
	values[2] = depth;
	if (x4Rpc(display, X4_OP_PIXMAP_CREATE, 0, values, sizeof(values),
	    &reply) != 0) {
		free(drawable);
		XUnlockDisplay(public);
		return (None);
	}
	drawable->id = reply.object;
	drawable->width = width;
	drawable->height = height;
	drawable->depth = depth;
	drawable->pixmap = 1;
	(void)pthread_mutex_lock(&display->state);
	drawable->next = display->drawables;
	display->drawables = drawable;
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(public);
	return ((Pixmap)drawable->id);
}

int
XFreePixmap(Display *public, Pixmap id)
{
	x4_display_t *display;
	x4_xdrawable_t *drawable, **link;
	int valid;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	(void)pthread_mutex_lock(&display->state);
	drawable = x4FindDrawable(display, id);
	valid = drawable != NULL && drawable->pixmap;
	(void)pthread_mutex_unlock(&display->state);
	if (!valid) {
		XUnlockDisplay(public);
		(void)x4XRequestError(display, id, BadPixmap, X_FreePixmap);
		return (0);
	}
	if (x4Rpc(display, X4_OP_DESTROY, (uint32_t)id, NULL, 0, NULL) != 0) {
		XUnlockDisplay(public);
		return (0);
	}
	(void)pthread_mutex_lock(&display->state);
	for (link = &display->drawables; *link != drawable;
	    link = &(*link)->next) {
	}
	*link = drawable->next;
	free(drawable);
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(public);
	return (1);
}

static Pixmap
bitmap_create(Display *public, Drawable reference, const char *data,
    unsigned int width, unsigned int height, unsigned long foreground,
    unsigned long background, unsigned int depth)
{
	unsigned char body[X4_PACKET_BYTES];
	x4_display_t *display;
	uint32_t values[3], pixel;
	size_t stride, offset;
	Pixmap pixmap;
	unsigned int x, y, count, index, bit;
	int result;

	display = (x4_display_t *)public;
	if (data == NULL) {
		return (None);
	}
	XLockDisplay(public);
	pixmap = XCreatePixmap(public, reference, width, height, depth);
	if (pixmap == None) {
		XUnlockDisplay(public);
		return (None);
	}
	stride = ((size_t)width + 7) / 8;
	result = 1;
	for (y = 0; y < height && result; y++) {
		for (x = 0; x < width && result; x += count) {
			count = width - x;
			if (count > (sizeof(body) - sizeof(values)) /
			    sizeof(pixel)) {
				count = (sizeof(body) - sizeof(values)) /
				    sizeof(pixel);
			}
			values[0] = x;
			values[1] = y;
			values[2] = count;
			memcpy(body, values, sizeof(values));
			for (index = 0; index < count; index++) {
				offset = (size_t)y * stride + (x + index) / 8;
				bit = (unsigned char)data[offset] >>
				    ((x + index) & 7);
				pixel = 0xff000000u | (uint32_t)(
				    bit & 1 ? foreground : background);
				memcpy(body + sizeof(values) +
				    (size_t)index * sizeof(pixel), &pixel,
				    sizeof(pixel));
			}
			result = x4Rpc(display, X4_OP_IMAGE_ROW, (uint32_t)pixmap,
			    body, sizeof(values) + (size_t)count * sizeof(pixel),
			    NULL) == 0;
		}
	}
	if (!result) {
		(void)XFreePixmap(public, pixmap);
		pixmap = None;
	}
	XUnlockDisplay(public);
	return (pixmap);
}

Pixmap
XCreateBitmapFromData(Display *public, Drawable reference, const char *data,
    unsigned int width, unsigned int height)
{
	return (bitmap_create(public, reference, data, width, height, 1, 0, 1));
}

Pixmap
XCreatePixmapFromBitmapData(Display *public, Drawable reference, char *data,
    unsigned int width, unsigned int height, unsigned long foreground,
    unsigned long background, unsigned int depth)
{
	return (bitmap_create(public, reference, data, width, height,
	    foreground, background, depth));
}


Status
XGetGeometry(Display *public, Drawable id, Window *root, int *x, int *y,
    unsigned int *width, unsigned int *height, unsigned int *border,
    unsigned int *depth)
{
	xGetGeometryReply reply;
	xResourceReq *request;
	int result;

	XLockDisplay(public);
	request = _XGetRequest(public, X_GetGeometry, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(public);
		return (0);
	}
	request->id = (CARD32)id;
	result = _XReply(public, (xReply *)&reply, 0, True);
	if (result) {
		*root = reply.root;
		*x = reply.x;
		*y = reply.y;
		*width = reply.width;
		*height = reply.height;
		*border = reply.borderWidth;
		*depth = reply.depth;
	}
	XUnlockDisplay(public);
	return (result);
}

XPixmapFormatValues *
XListPixmapFormats(Display *public, int *count)
{
	XPixmapFormatValues *formats;
	int index;

	formats = calloc((size_t)public->nformats, sizeof(*formats));
	if (formats == NULL) {
		*count = 0;
		return (NULL);
	}
	for (index = 0; index < public->nformats; index++) {
		formats[index].depth = public->pixmap_format[index].depth;
		formats[index].bits_per_pixel =
		    public->pixmap_format[index].bits_per_pixel;
		formats[index].scanline_pad =
		    public->pixmap_format[index].scanline_pad;
	}
	*count = public->nformats;
	return (formats);
}
