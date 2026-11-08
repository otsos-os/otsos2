/* !DEFINES!

$define %func cursor_open as function with args Display *display, const
	x4_cursor_info_t *info
$define %func XCreateFontCursor as function with args Display *display,
	unsigned int shape
$define %func XCreatePixmapCursor as function with args Display *display,
	Pixmap source, Pixmap mask, XColor *foreground, XColor *background, unsigned
	int x, unsigned int y
$define %func XDefineCursor as function with args Display *display, Window
	window, Cursor cursor
$define %func XUndefineCursor as function with args Display *display, Window
	window
$define %func XFreeCursor as function with args Display *display, Cursor
	cursor
$define %func XRecolorCursor as function with args Display *display, Cursor
	cursor, XColor *foreground, XColor *background
$define %func XCreateGlyphCursor as function with args Display *display, Font
	source, Font mask, unsigned int glyph, unsigned int mask_glyph, const XColor
	*foreground, const XColor *background

*/

/* !SPACE!

$space %internal cursor_open
$space %export XCreateFontCursor, XCreatePixmapCursor, XDefineCursor,
	XUndefineCursor, XFreeCursor, XRecolorCursor, XCreateGlyphCursor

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

#include <X11/cursorfont.h>
#include <string.h>

static Cursor
cursor_open(Display *display, const x4_cursor_info_t *info)
{
	Cursor cursor;

	XLockDisplay(display);
	cursor = _XAllocID(display);
	if (cursor == None || x4Rpc((x4_display_t *)display, X4_OP_CURSOR_CREATE,
	    (uint32_t)cursor, info, sizeof(*info), NULL) != 0) {
		cursor = None;
	}
	XUnlockDisplay(display);
	return (cursor);
}

Cursor
XCreateFontCursor(Display *display, unsigned int shape)
{
	x4_cursor_info_t info;

	if (shape >= XC_num_glyphs) {
		(void)x4XError((x4_display_t *)display, shape, BadValue);
		return (None);
	}
	memset(&info, 0, sizeof(info));
	info.type = shape == XC_xterm ? 1 :
	    shape == XC_hand1 || shape == XC_hand2 ? 2 : 0;
	/* Native presets cover arrow, text and hand. Other glyph shapes
	 * use the native arrow fallback until cursor fonts are supported. */
	return (cursor_open(display, &info));
}

Cursor
XCreatePixmapCursor(Display *display, Pixmap source, Pixmap mask,
    XColor *foreground, XColor *background, unsigned int x, unsigned int y)
{
	x4_cursor_info_t info;

	if (foreground == NULL || background == NULL || x > INT32_MAX ||
	    y > INT32_MAX) {
		return (None);
	}
	memset(&info, 0, sizeof(info));
	info.type = 3;
	info.source = (uint32_t)source;
	info.mask = (uint32_t)mask;
	info.foreground = ((uint32_t)(foreground->red >> 8) << 16) |
	    ((uint32_t)(foreground->green >> 8) << 8) | (foreground->blue >> 8);
	info.background = ((uint32_t)(background->red >> 8) << 16) |
	    ((uint32_t)(background->green >> 8) << 8) | (background->blue >> 8);
	info.hotspot_x = (int32_t)x;
	info.hotspot_y = (int32_t)y;
	return (cursor_open(display, &info));
}

int
XDefineCursor(Display *display, Window window, Cursor cursor)
{
	uint32_t id;
	x4_xdrawable_t *drawable;
	int result;

	id = (uint32_t)cursor;
	XLockDisplay(display);
	result = x4Rpc((x4_display_t *)display, X4_OP_CURSOR_BIND,
	    (uint32_t)window, &id, sizeof(id), NULL) == 0;
	drawable = x4FindWindow((x4_display_t *)display, window);
	if (drawable != NULL && result) {
		drawable->attributes.cursor = cursor;
	}
	XUnlockDisplay(display);
	return (result);
}

int
XUndefineCursor(Display *display, Window window)
{
	return (XDefineCursor(display, window, None));
}

int
XFreeCursor(Display *display, Cursor cursor)
{
	return (x4Rpc((x4_display_t *)display, X4_OP_CURSOR_FREE, (uint32_t)cursor,
	    NULL, 0, NULL) == 0);
}

int
XRecolorCursor(Display *display, Cursor cursor, XColor *foreground,
    XColor *background)
{
	uint32_t colors[2];

	colors[0] = ((uint32_t)(foreground->red >> 8) << 16) |
	    ((uint32_t)(foreground->green >> 8) << 8) | (foreground->blue >> 8);
	colors[1] = ((uint32_t)(background->red >> 8) << 16) |
	    ((uint32_t)(background->green >> 8) << 8) | (background->blue >> 8);
	return (x4Rpc((x4_display_t *)display, X4_OP_CURSOR_COLOR, (uint32_t)cursor,
	    colors, sizeof(colors), NULL) == 0);
}

Cursor
XCreateGlyphCursor(Display *display, Font source, Font mask, unsigned int glyph,
    unsigned int mask_glyph, const XColor *foreground, const XColor *background)
{
	(void)display;
	(void)source;
	(void)mask;
	(void)glyph;
	(void)mask_glyph;
	(void)foreground;
	(void)background;
	/* Native cursor glyph fonts have no public representation yet. */
	return (None);
}
