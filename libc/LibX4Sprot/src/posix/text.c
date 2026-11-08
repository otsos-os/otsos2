/* !DEFINES!

$define %func core_text as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, const void *text, int count, int wide, int
	image
$define %func XDrawString as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, const char *text, int count
$define %func XDrawString16 as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, const XChar2b *text, int count
$define %func XDrawImageString as function with args Display *display,
	Drawable drawable, GC gc, int x, int y, const char *text, int count
$define %func XDrawImageString16 as function with args Display *display,
	Drawable drawable, GC gc, int x, int y, const XChar2b *text, int count
$define %func XDrawText as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, XTextItem *items, int count
$define %func XDrawText16 as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, XTextItem16 *items, int count

*/

/* !SPACE!

$space %internal core_text
$space %export XDrawString, XDrawString16, XDrawImageString,
	XDrawImageString16, XDrawText, XDrawText16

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

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int
core_text(Display *display, Drawable drawable, GC gc, int x, int y,
    const void *text, int count, int wide, int image)
{
	XFontStruct *font;
	xPolyTextReq *poly;
	xImageTextReq *opaque;
	x4_xdrawable_t *resource;
	unsigned char *body;
	const unsigned char *source;
	size_t unit, payload, offset, batch, used;
	int64_t pen;
	int result;

	if (count < 0 || (count != 0 && text == NULL) || gc == NULL ||
	    ((x4_gc_t *)gc)->owner != display) {
		return (0);
	}
	if (count == 0) {
		return (1);
	}
	unit = wide ? 2 : 1;
	source = text;
	font = NULL;
	XLockDisplay(display);
	if (image && count > 255) {
		font = XQueryFont(display, gc->gid);
		if (font == NULL) {
			XUnlockDisplay(display);
			return (0);
		}
	}
	result = 1;
	pen = x;
	offset = 0;
	do {
		batch = (size_t)count - offset;
		if (image && batch > 255) {
			batch = 255;
		}
		payload = batch * unit + (!image ? ((batch + 253) / 254) * 2 : 0);
		if (payload > (size_t)display->max_request_size * 4 - sizeof(*poly)) {
			(void)x4XError((x4_display_t *)display, drawable, BadLength);
			result = 0;
			break;
		}
		if (image) {
			opaque = _XGetRequest(display, wide ? X_ImageText16 : X_ImageText8,
			    sizeof(*opaque));
			if (opaque == NULL) {
				result = 0;
				break;
			}
			opaque->nChars = (BYTE)batch;
			opaque->drawable = (CARD32)drawable;
			opaque->gc = (CARD32)gc->gid;
			opaque->x = (INT16)pen;
			opaque->y = (INT16)y;
			opaque->length += (CARD16)((payload + 3) / 4);
			if (x4WireData(display, source + offset * unit, payload) != 0) {
				result = 0;
				break;
			}
		} else {
			body = malloc(payload);
			if (body == NULL) {
				result = 0;
				break;
			}
			used = 0;
			while (offset < (size_t)count) {
				batch = (size_t)count - offset;
				if (batch > 254) {
					batch = 254;
				}
				body[used++] = (unsigned char)batch;
				body[used++] = 0;
				memcpy(body + used, source + offset * unit, batch * unit);
				used += batch * unit;
				offset += batch;
			}
			poly = _XGetRequest(display, wide ? X_PolyText16 : X_PolyText8,
			    sizeof(*poly));
			if (poly == NULL) {
				free(body);
				result = 0;
				break;
			}
			poly->drawable = (CARD32)drawable;
			poly->gc = (CARD32)gc->gid;
			poly->x = (INT16)pen;
			poly->y = (INT16)y;
			poly->length += (CARD16)((payload + 3) / 4);
			result = x4WireData(display, body, used) == 0;
			free(body);
			if (!result) {
				break;
			}
		}
		_XFlush(display);
		x4WireDrain(display);
		if (font != NULL) {
			pen += wide ? XTextWidth16(font,
			    (const XChar2b *)(source + offset * unit), (int)batch) :
			    XTextWidth(font, (const char *)source + offset, (int)batch);
		}
		if (image) {
			offset += batch;
		}
	} while (offset < (size_t)count);
	resource = x4FindDrawable((x4_display_t *)display, drawable);
	if (resource != NULL && result) {
		resource->dirty = 1;
	}
	if (font != NULL) {
		(void)XFreeFontInfo(NULL, font, 1);
	}
	XUnlockDisplay(display);
	return (result);
}
int
XDrawString(Display *display, Drawable drawable, GC gc, int x, int y,
    const char *text, int count)
{
	return (core_text(display, drawable, gc, x, y, text, count, 0, 0));
}

int
XDrawString16(Display *display, Drawable drawable, GC gc, int x, int y,
    const XChar2b *text, int count)
{
	return (core_text(display, drawable, gc, x, y, text, count, 1, 0));
}

int
XDrawImageString(Display *display, Drawable drawable, GC gc, int x, int y,
    const char *text, int count)
{
	return (core_text(display, drawable, gc, x, y, text, count, 0, 1));
}

int
XDrawImageString16(Display *display, Drawable drawable, GC gc, int x, int y,
    const XChar2b *text, int count)
{
	return (core_text(display, drawable, gc, x, y, text, count, 1, 1));
}

int
XDrawText(Display *display, Drawable drawable, GC gc, int x, int y,
    XTextItem *items, int count)
{
	XFontStruct *font;
	int index, result;

	result = 1;
	XLockDisplay(display);
	for (index = 0; index < count; index++) {
		if (items[index].font != None) {
			(void)XSetFont(display, gc, items[index].font);
		}
		x += items[index].delta;
		if (!XDrawString(display, drawable, gc, x, y, items[index].chars,
		    items[index].nchars)) {
			result = 0;
			break;
		}
		font = XQueryFont(display, gc->gid);
		if (font == NULL) {
			result = 0;
			break;
		}
		x += XTextWidth(font, items[index].chars, items[index].nchars);
		(void)XFreeFontInfo(NULL, font, 1);
	}
	XUnlockDisplay(display);
	return (result);
}

int
XDrawText16(Display *display, Drawable drawable, GC gc, int x, int y,
    XTextItem16 *items, int count)
{
	XFontStruct *font;
	int index, result;

	result = 1;
	XLockDisplay(display);
	for (index = 0; index < count; index++) {
		if (items[index].font != None) {
			(void)XSetFont(display, gc, items[index].font);
		}
		x += items[index].delta;
		if (!XDrawString16(display, drawable, gc, x, y, items[index].chars,
		    items[index].nchars)) {
			result = 0;
			break;
		}
		font = XQueryFont(display, gc->gid);
		if (font == NULL) {
			result = 0;
			break;
		}
		x += XTextWidth16(font, items[index].chars, items[index].nchars);
		(void)XFreeFontInfo(NULL, font, 1);
	}
	XUnlockDisplay(display);
	return (result);
}
