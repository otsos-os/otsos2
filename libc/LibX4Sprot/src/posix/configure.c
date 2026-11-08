/* !DEFINES!

$define %func XChangeWindowAttributes as function with args Display *public,
	Window id, unsigned long mask, XSetWindowAttributes *attributes
$define %func XSetWindowBackground as function with args Display *display,
	Window window, unsigned long pixel
$define %func XSetWindowBorder as function with args Display *display, Window
	window, unsigned long pixel
$define %func XConfigureWindow as function with args Display *public, Window
	id, unsigned mask, XWindowChanges *change
$define %func XMoveWindow as function with args Display *display, Window
	window, int x, int y
$define %func XMoveResizeWindow as function with args Display *display, Window
	window, int x, int y, unsigned width, unsigned height
$define %func XRaiseWindow as function with args Display *display, Window
	window
$define %func XLowerWindow as function with args Display *display, Window
	window
$define %func XMapRaised as function with args Display *display, Window window
$define %func XMapSubwindows as function with args Display *public, Window
	parent
$define %func XUnmapSubwindows as function with args Display *public, Window
	parent
$define %func XWithdrawWindow as function with args Display *display, Window
	window, int screen
$define %func XIconifyWindow as function with args Display *display, Window
	window, int screen
$define %func XQueryTree as function with args Display *display, Window
	window, Window *root, Window *parent, Window **children, unsigned int *count
$define %func window_origin as function with args x4_display_t *display,
	Window id, int64_t *x, int64_t *y
$define %func XTranslateCoordinates as function with args Display *public,
	Window source, Window destination, int x, int y, int *result_x, int
	*result_y, Window *child
$define %func XQueryPointer as function with args Display *public, Window
	window, Window *root, Window *child, int *root_x, int *root_y, int *x, int
	*y, unsigned int *mask
$define %func XGetInputFocus as function with args Display *public, Window
	*window, int *revert
$define %func XSetInputFocus as function with args Display *display, Window
	window, int revert, Time time
$define %func XKillClient as function with args Display *display, XID resource
$define %func XParseGeometry as function with args const char *text, int *x,
	int *y, unsigned int *width, unsigned int *height
$define %func XWMGeometry as function with args Display *display, int screen,
	const char *user, const char *fallback, unsigned border, XSizeHints *hints,
	int *x, int *y, int *width, int *height, int *gravity

*/

/* !SPACE!

$space %internal window_origin
$space %export XChangeWindowAttributes, XSetWindowBackground,
	XSetWindowBorder, XConfigureWindow, XMoveWindow, XMoveResizeWindow,
	XRaiseWindow, XLowerWindow, XMapRaised, XMapSubwindows, XUnmapSubwindows,
	XWithdrawWindow, XIconifyWindow, XQueryTree, XTranslateCoordinates,
	XQueryPointer, XGetInputFocus, XSetInputFocus, XKillClient, XParseGeometry,
	XWMGeometry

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

int
XChangeWindowAttributes(Display *public, Window id, unsigned long mask,
    XSetWindowAttributes *attributes)
{
	x4_display_t *display;
	x4_xdrawable_t *window;
	uint32_t style[4];

	if ((mask != 0 && attributes == NULL) || (mask & ~0x7ffful) != 0) {
		return (0);
	}
	display = (x4_display_t *)public;
	XLockDisplay(public);
	window = x4FindWindow(display, id);
	if (window == NULL) {
		XUnlockDisplay(public);
		(void)x4XError(display, id, BadWindow);
		return (0);
	}
	memset(style, 0, sizeof(style));
	if (mask & CWBackPixel) {
		window->background = attributes->background_pixel;
		window->attributes.background_pixel = attributes->background_pixel;
		style[0] |= 1;
		style[1] = (uint32_t)attributes->background_pixel;
	}
	if (mask & CWBorderPixel) {
		window->border_color = attributes->border_pixel;
		window->attributes.border_pixel = attributes->border_pixel;
		style[0] |= 2;
		style[2] = (uint32_t)attributes->border_pixel;
	}
	if (mask & CWBitGravity) {
		window->attributes.bit_gravity = attributes->bit_gravity;
		style[0] |= 4;
		style[3] = (uint32_t)attributes->bit_gravity;
	}
	if (mask & CWEventMask) {
		(void)XSelectInput(public, id, attributes->event_mask);
	}
	if (mask & CWCursor) {
		(void)XDefineCursor(public, id, attributes->cursor);
	}
	if (style[0] != 0 && x4Rpc(display, X4_OP_WINDOW_STYLE, (uint32_t)id,
	    style, sizeof(style), NULL) != 0) {
		XUnlockDisplay(public);
		return (0);
	}
	XUnlockDisplay(public);
	return (1);
}

int
XSetWindowBackground(Display *display, Window window, unsigned long pixel)
{
	XSetWindowAttributes attributes;

	attributes.background_pixel = pixel;
	return (XChangeWindowAttributes(display, window, CWBackPixel, &attributes));
}

int
XSetWindowBorder(Display *display, Window window, unsigned long pixel)
{
	XSetWindowAttributes attributes;

	attributes.border_pixel = pixel;
	return (XChangeWindowAttributes(display, window, CWBorderPixel, &attributes));
}

int
XConfigureWindow(Display *public, Window id, unsigned mask,
    XWindowChanges *change)
{
	x4_display_t *display;
	x4_xdrawable_t *window;
	XEvent event;
	uint32_t role[4];
	unsigned int width, height;
	int result;

	display = (x4_display_t *)public;
	if (change == NULL || (mask & ~0x7fu) != 0) {
		return (0);
	}
	XLockDisplay(public);
	window = x4FindWindow(display, id);
	if (window == NULL) {
		XUnlockDisplay(public);
		return (0);
	}
	width = mask & CWWidth ? (unsigned int)change->width : window->width;
	height = mask & CWHeight ? (unsigned int)change->height : window->height;
	if (width == 0 || height == 0 || width > 65535 || height > 65535) {
		XUnlockDisplay(public);
		(void)x4XError(display, id, BadValue);
		return (0);
	}
	if ((mask & CWBorderWidth) &&
	    (unsigned)change->border_width != window->border) {
		XUnlockDisplay(public);
		(void)x4XError(display, id, BadImplementation);
		return (0);
	}
	result = 1;
	if (mask & (CWWidth | CWHeight)) {
		result = XResizeWindow(public, id, width, height);
		if (result) {
			window->width = width;
			window->height = height;
		}
	}
	if (result && (mask & (CWX | CWY))) {
		role[0] = window->parent == display->screen.root ? 0 : 2;
		role[1] = window->parent == display->screen.root ? 0 :
		    (uint32_t)window->parent;
		role[2] = (uint32_t)(mask & CWX ? change->x : window->x);
		role[3] = (uint32_t)(mask & CWY ? change->y : window->y);
		result = x4Rpc(display, X4_OP_ROLE, (uint32_t)id, role,
		    sizeof(role), NULL) == 0;
		if (result) {
			window->x = (int32_t)role[2];
			window->y = (int32_t)role[3];
		}
	}
	if (result) {
		memset(&event, 0, sizeof(event));
		event.xconfigure.type = ConfigureNotify;
		event.xconfigure.display = public;
		event.xconfigure.window = id;
		event.xconfigure.x = window->x;
		event.xconfigure.y = window->y;
		event.xconfigure.width = (int)window->width;
		event.xconfigure.height = (int)window->height;
		event.xconfigure.border_width = (int)window->border;
		(void)pthread_mutex_lock(&display->state);
		x4StructureEvent(display, window, &event);
		(void)pthread_mutex_unlock(&display->state);
	}
	XUnlockDisplay(public);
	return (result);
}

int
XMoveWindow(Display *display, Window window, int x, int y)
{
	XWindowChanges change;

	change.x = x;
	change.y = y;
	return (XConfigureWindow(display, window, CWX | CWY, &change));
}

int
XMoveResizeWindow(Display *display, Window window, int x, int y, unsigned width,
    unsigned height)
{
	XWindowChanges change;

	change.x = x;
	change.y = y;
	change.width = (int)width;
	change.height = (int)height;
	return (XConfigureWindow(display, window, CWX | CWY | CWWidth | CWHeight,
	    &change));
}

int
XRaiseWindow(Display *display, Window window)
{
	(void)display; (void)window;
	return (0);
}

int
XLowerWindow(Display *display, Window window)
{
	(void)display; (void)window;
	return (0);
}

int
XMapRaised(Display *display, Window window)
{
	return (XMapWindow(display, window));
}

int
XMapSubwindows(Display *public, Window parent)
{
	x4_xdrawable_t *window;
	int result;

	result = 1;
	XLockDisplay(public);
	for (window = ((x4_display_t *)public)->drawables; window != NULL;
	    window = window->next) {
		if (!window->pixmap && window->parent == parent) {
			result &= XMapWindow(public, window->id);
		}
	}
	XUnlockDisplay(public);
	return (result);
}

int
XUnmapSubwindows(Display *public, Window parent)
{
	x4_xdrawable_t *window;

	XLockDisplay(public);
	for (window = ((x4_display_t *)public)->drawables; window != NULL;
	    window = window->next) {
		if (!window->pixmap && window->parent == parent) {
			(void)XUnmapWindow(public, window->id);
		}
	}
	XUnlockDisplay(public);
	return (1);
}

Status
XWithdrawWindow(Display *display, Window window, int screen)
{
	(void)screen;
	return (XUnmapWindow(display, window));
}

Status
XIconifyWindow(Display *display, Window window, int screen)
{
	(void)screen;
	return (XUnmapWindow(display, window));
}

Status
XQueryTree(Display *display, Window window, Window *root, Window *parent,
    Window **children, unsigned int *count)
{
	xQueryTreeReply reply;
	xResourceReq *request;
	Window *array;

	*children = NULL;
	*count = 0;
	XLockDisplay(display);
	request = _XGetRequest(display, X_QueryTree, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->id = (CARD32)window;
	if (!_XReply(display, (xReply *)&reply, 0, False)) {
		XUnlockDisplay(display);
		return (0);
	}
	array = calloc(reply.nChildren != 0 ? reply.nChildren : 1, sizeof(*array));
	if (array == NULL || reply.length != reply.nChildren) {
		free(array);
		_XEatDataWords(display, reply.length);
		XUnlockDisplay(display);
		return (0);
	}
	_XRead32(display, (long *)array, (long)reply.nChildren * 4);
	*root = reply.root;
	*parent = reply.parent;
	*children = array;
	*count = reply.nChildren;
	XUnlockDisplay(display);
	return (1);
}

static Window
window_origin(x4_display_t *display, Window id, int64_t *x, int64_t *y)
{
	x4_xdrawable_t *window;

	*x = *y = 0;
	while (id != display->screen.root) {
		window = x4FindWindow(display, id);
		if (window == NULL) {
			return (None);
		}
		*x += window->x + (int64_t)window->border;
		*y += window->y + (int64_t)window->border;
		id = window->parent;
	}
	return (id);
}

Bool
XTranslateCoordinates(Display *public, Window source, Window destination,
    int x, int y, int *result_x, int *result_y, Window *child)
{
	x4_display_t *display;
	x4_xdrawable_t *window;
	int64_t sx, sy, dx, dy;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	if (window_origin(display, source, &sx, &sy) == None ||
	    window_origin(display, destination, &dx, &dy) == None) {
		XUnlockDisplay(public);
		return (False);
	}
	*result_x = (int)(sx + x - dx);
	*result_y = (int)(sy + y - dy);
	*child = None;
	for (window = display->drawables; window != NULL; window = window->next) {
		if (!window->pixmap && window->parent == destination && window->mapped &&
		    *result_x >= window->x && *result_y >= window->y &&
		    (int64_t)*result_x < window->x + (int64_t)window->width +
		    2 * window->border &&
		    (int64_t)*result_y < window->y + (int64_t)window->height +
		    2 * window->border) {
			*child = window->id;
			break;
		}
	}
	XUnlockDisplay(public);
	return (True);
}

Bool
XQueryPointer(Display *public, Window window, Window *root, Window *child,
    int *root_x, int *root_y, int *x, int *y, unsigned int *mask)
{
	x4_display_t *display;
	int64_t origin_x, origin_y;
	Window pointer;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	(void)x4PumpEvents(display);
	pointer = display->pointer_window;
	*root = display->screen.root;
	*child = None;
	*root_x = *root_y = *x = *y = 0;
	*mask = display->pointer_buttons;
	if (pointer == None || window_origin(display, pointer,
	    &origin_x, &origin_y) == None) {
		XUnlockDisplay(public);
		return (False);
	}
	*root_x = (int)(origin_x + display->pointer_x);
	*root_y = (int)(origin_y + display->pointer_y);
	if (!XTranslateCoordinates(public, pointer, window, display->pointer_x,
	    display->pointer_y, x, y, child)) {
		XUnlockDisplay(public);
		return (False);
	}
	XUnlockDisplay(public);
	return (True);
}

int
XGetInputFocus(Display *public, Window *window, int *revert)
{
	*window = ((x4_display_t *)public)->focus_window;
	*revert = RevertToNone;
	return (1);
}

int
XSetInputFocus(Display *display, Window window, int revert, Time time)
{
	(void)revert; (void)time;
	return (x4Rpc((x4_display_t *)display, X4_OP_ACTIVATE, (uint32_t)window,
	    NULL, 0, NULL) == 0);
}

int
XKillClient(Display *display, XID resource)
{
	(void)display; (void)resource;
	return (0);
}

int
XParseGeometry(const char *text, int *x, int *y, unsigned int *width,
    unsigned int *height)
{
	char *end;
	unsigned long value;
	int flags;

	flags = 0;
	if (text == NULL) {
		return (0);
	}
	if (*text == '=') {
		text++;
	}
	if (*text >= '0' && *text <= '9') {
		value = strtoul(text, &end, 10);
		if (value > UINT32_MAX) {
			return (0);
		}
		*width = (unsigned int)value;
		flags |= WidthValue;
		text = end;
	}
	if (*text == 'x' || *text == 'X') {
		text++;
		value = strtoul(text, &end, 10);
		if (end == text || value > UINT32_MAX) {
			return (0);
		}
		*height = (unsigned int)value;
		flags |= HeightValue;
		text = end;
	}
	if (*text == '+' || *text == '-') {
		if (*text == '-') {
			flags |= XNegative;
		}
		*x = (int)strtol(text, &end, 10);
		if (end == text + 1) {
			return (0);
		}
		text = end;
		flags |= XValue;
	}
	if (*text == '+' || *text == '-') {
		if (*text == '-') {
			flags |= YNegative;
		}
		*y = (int)strtol(text, &end, 10);
		if (end == text + 1) {
			return (0);
		}
		text = end;
		flags |= YValue;
	}
	return (*text == 0 ? flags : 0);
}

int
XWMGeometry(Display *display, int screen, const char *user,
    const char *fallback, unsigned border, XSizeHints *hints, int *x, int *y,
    int *width, int *height, int *gravity)
{
	unsigned w, h;
	int default_flags, flags, bx, by, dx, dy, inc_x, inc_y;

	w = h = 1;
	dx = dy = 0;
	default_flags = XParseGeometry(fallback, &dx, &dy, &w, &h);
	*x = dx;
	*y = dy;
	flags = XParseGeometry(user, x, y, &w, &h);
	bx = hints != NULL && (hints->flags & PBaseSize) ? hints->base_width :
	    hints != NULL && (hints->flags & PMinSize) ? hints->min_width : 0;
	by = hints != NULL && (hints->flags & PBaseSize) ? hints->base_height :
	    hints != NULL && (hints->flags & PMinSize) ? hints->min_height : 0;
	inc_x = hints != NULL && (hints->flags & PResizeInc) ? hints->width_inc : 1;
	inc_y = hints != NULL && (hints->flags & PResizeInc) ? hints->height_inc : 1;
	*width = bx + (int)w * inc_x;
	*height = by + (int)h * inc_y;
	if (!(flags & XValue)) {
		flags |= default_flags & (XValue | XNegative);
	}
	if (!(flags & YValue)) {
		flags |= default_flags & (YValue | YNegative);
	}
	if (flags & XNegative) {
		*x += DisplayWidth(display, screen) - *width - (int)border * 2;
	}
	if (flags & YNegative) {
		*y += DisplayHeight(display, screen) - *height - (int)border * 2;
	}
	*gravity = flags & YNegative ? (flags & XNegative ?
	    SouthEastGravity : SouthWestGravity) : flags & XNegative ?
	    NorthEastGravity : NorthWestGravity;
	return (flags);
}
