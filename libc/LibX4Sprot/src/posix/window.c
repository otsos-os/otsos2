/* !DEFINES!

$define %func XCreateSimpleWindow as function with args Display *, Window,
	int, int, unsigned int, unsigned int, unsigned int, unsigned long,
	unsigned long
$define %func XCreateWindow as function with args Display *, Window, int, int,
	unsigned int, unsigned int, unsigned int, int, unsigned int, Visual *,
	unsigned long, XSetWindowAttributes *
$define %func XDestroyWindow as function with args Display *, Window
$define %func XMapWindow as function with args Display *, Window
$define %func XUnmapWindow as function with args Display *, Window
$define %func XSelectInput as function with args Display *, Window, long
$define %func XResizeWindow as function with args Display *, Window,
	unsigned int, unsigned int
$define %func XStoreName as function with args Display *, Window, const char *
$define %func XSetWMProtocols as function with args Display *, Window, Atom *,
	int
$define %func XGetWindowAttributes as function with args Display *, Window,
	XWindowAttributes *
$define %func XFlush as function with args Display *
$define %func XSync as function with args Display *, Bool
$define %func x4StructureEvent as procedure with args x4_display_t *,
	x4_xdrawable_t *, XEvent *

*/

/* !SPACE!

$space %export XCreateSimpleWindow
$space %export XCreateWindow
$space %export XDestroyWindow
$space %export XMapWindow
$space %export XUnmapWindow
$space %export XSelectInput
$space %export XResizeWindow
$space %export XStoreName
$space %export XSetWMProtocols
$space %export XGetWindowAttributes
$space %export XFlush
$space %export XSync
$space %internal x4StructureEvent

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
#include <X11/Xatom.h>
#include <sprot/sprot.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void
x4StructureEvent(x4_display_t *display, x4_xdrawable_t *drawable,
    XEvent *event)
{
	x4_xdrawable_t *parent;
	long parent_mask;

	if (drawable->mask & StructureNotifyMask) {
		event->xany.window = drawable->id;
		(void)x4QueueEvent(display, event);
	}
	parent = x4FindWindow(display, drawable->parent);
	parent_mask = drawable->parent == display->screen.root ?
	    display->root_mask : parent != NULL ? parent->mask : 0;
	if (parent_mask & SubstructureNotifyMask) {
		event->xany.window = drawable->parent;
		(void)x4QueueEvent(display, event);
	}
}

Window
XCreateSimpleWindow(Display *public, Window parent, int x, int y,
    unsigned int width, unsigned int height, unsigned int border_width,
    unsigned long border, unsigned long background)
{
	XSetWindowAttributes attributes;

	memset(&attributes, 0, sizeof(attributes));
	attributes.background_pixel = background;
	attributes.border_pixel = border;
	return (XCreateWindow(public, parent, x, y, width, height, border_width,
	    CopyFromParent, InputOutput, CopyFromParent,
	    CWBackPixel | CWBorderPixel, &attributes));
}

Window
XCreateWindow(Display *public, Window parent, int x, int y,
    unsigned int width, unsigned int height, unsigned int border_width,
    int depth, unsigned int class, Visual *visual, unsigned long mask,
    XSetWindowAttributes *attributes)
{
	x4_packet_t reply;
	x4_window_info_t creation;
	x4_rect_t rectangle;
	xError error;
	x4_display_t *display;
	x4_xdrawable_t *window, **link;
	uint32_t role[4], operation;
	int result, linked, saved_errno;

	display = (x4_display_t *)public;
	if (width == 0 || height == 0 || width > 65535 || height > 65535 ||
	    border_width > 65535 || (depth != CopyFromParent && depth != 24) ||
	    (class != CopyFromParent && class != InputOutput && class != InputOnly) ||
	    (visual != CopyFromParent && visual != &display->visual) ||
	    (mask & ~0x7ffful) != 0 ||
	    (class == InputOnly && (border_width != 0 || depth != 0)) ||
	    (mask != 0 && attributes == NULL)) {
		(void)x4XError(display, parent, BadImplementation);
		return (None);
	}
	(void)pthread_mutex_lock(&display->requests);
	_XFlush(public);
	(void)pthread_mutex_lock(&display->state);
	result = parent == display->screen.root ||
	    x4FindWindow(display, parent) != NULL;
	(void)pthread_mutex_unlock(&display->state);
	if (!result) {
		(void)pthread_mutex_unlock(&display->requests);
		(void)x4XError(display, parent, BadWindow);
		return (None);
	}
	window = calloc(1, sizeof(*window));
	if (window == NULL) {
		(void)x4XRequestError(display, parent, BadAlloc, X_CreateWindow);
		(void)pthread_mutex_unlock(&display->requests);
		return (None);
	}
	linked = 0;
	memset(&creation, 0, sizeof(creation));
	creation.width = width;
	creation.height = height;
	creation.border_width = border_width;
	creation.border_color = mask & CWBorderPixel ? attributes->border_pixel : 0;
	creation.background = mask & CWBackPixel ? attributes->background_pixel : 0;
	creation.window_class = class == InputOnly ? InputOnly : InputOutput;
	operation = X4_OP_CREATE;
	result = x4Rpc(display, operation, 0, &creation, sizeof(creation), &reply);
	if (result == 0) {
		window->id = reply.object;
		window->parent = parent;
		window->x = (short)x;
		window->y = (short)y;
		window->width = width;
		window->height = height;
		window->depth = creation.window_class == InputOnly ? 0 : 24;
		window->border = border_width;
		window->window_class = creation.window_class;
		window->border_color = creation.border_color;
		window->background = mask & CWBackPixel ?
		    attributes->background_pixel : 0;
		window->mask = mask & CWEventMask ? attributes->event_mask : 0;
		window->attributes.win_gravity = NorthWestGravity;
		window->attributes.backing_planes = AllPlanes;
		window->attributes.colormap = display->screen.cmap;
#define WINDOW_ATTRIBUTE(flag, field) \
	if (mask & flag) { window->attributes.field = attributes->field; }
		WINDOW_ATTRIBUTE(CWBackPixmap, background_pixmap)
		WINDOW_ATTRIBUTE(CWBackPixel, background_pixel)
		WINDOW_ATTRIBUTE(CWBorderPixmap, border_pixmap)
		WINDOW_ATTRIBUTE(CWBorderPixel, border_pixel)
		WINDOW_ATTRIBUTE(CWBitGravity, bit_gravity)
		WINDOW_ATTRIBUTE(CWWinGravity, win_gravity)
		WINDOW_ATTRIBUTE(CWBackingStore, backing_store)
		WINDOW_ATTRIBUTE(CWBackingPlanes, backing_planes)
		WINDOW_ATTRIBUTE(CWBackingPixel, backing_pixel)
		WINDOW_ATTRIBUTE(CWSaveUnder, save_under)
		WINDOW_ATTRIBUTE(CWEventMask, event_mask)
		WINDOW_ATTRIBUTE(CWDontPropagate, do_not_propagate_mask)
		WINDOW_ATTRIBUTE(CWOverrideRedirect, override_redirect)
		WINDOW_ATTRIBUTE(CWColormap, colormap)
		WINDOW_ATTRIBUTE(CWCursor, cursor)
#undef WINDOW_ATTRIBUTE
		(void)pthread_mutex_lock(&display->state);
		window->next = display->drawables;
		display->drawables = window;
		linked = 1;
		(void)pthread_mutex_unlock(&display->state);
		role[0] = parent == display->screen.root ?
		    SPROT_SURFACE_ROLE_TOPLEVEL : SPROT_SURFACE_ROLE_SUBSURFACE;
		role[1] = parent == display->screen.root ? 0 : (uint32_t)parent;
		role[2] = (uint32_t)window->x;
		role[3] = (uint32_t)window->y;
		operation = X4_OP_ROLE;
		result = x4Rpc(display, operation, (uint32_t)window->id,
		    role, sizeof(role), NULL);
	}
	if (result == 0 && window->window_class != InputOnly && (mask & CWBackPixel)) {
		memset(&rectangle, 0, sizeof(rectangle));
		rectangle.width = window->width;
		rectangle.height = window->height;
		rectangle.color = 0xff000000u | (uint32_t)window->background;
		operation = X4_OP_FILL_RECT;
		result = x4Rpc(display, operation, (uint32_t)window->id,
		    &rectangle, sizeof(rectangle), NULL);
		window->dirty = 1;
	}
	if (result != 0) {
		saved_errno = errno;
		memset(&error, 0, sizeof(error));
		error.sequenceNumber = (CARD16)public->request;
		error.majorCode = X_CreateWindow;
		error.resourceID = (CARD32)parent;
		error.errorCode = saved_errno == ENOMEM ? BadAlloc :
		    saved_errno == ENOENT ? BadWindow :
		    saved_errno == EINVAL ? BadMatch : BadImplementation;
		if (window->id != None) {
			(void)x4Rpc(display, X4_OP_DESTROY, (uint32_t)window->id,
			    NULL, 0, NULL);
		}
		if (linked) {
			(void)pthread_mutex_lock(&display->state);
			for (link = &display->drawables; *link != window;
			    link = &(*link)->next) {
			}
			*link = window->next;
			(void)pthread_mutex_unlock(&display->state);
		}
		free(window);
		(void)fprintf(stderr, "LibX4Sprot: XCreateWindow parent=%#lx "
		    "size=%ux%u border=%u native request=%u: %s\n", parent,
		    width, height, border_width, operation, strerror(saved_errno));
		(void)_XError(public, &error);
		(void)pthread_mutex_unlock(&display->requests);
		errno = saved_errno;
		return (None);
	}
	(void)pthread_mutex_unlock(&display->requests);
	(void)XSelectInput(public, window->id, window->mask);
	if (mask & CWBitGravity) {
		uint32_t style[4];

		style[0] = 4;
		style[1] = style[2] = 0;
		style[3] = (uint32_t)attributes->bit_gravity;
		(void)x4Rpc(display, X4_OP_WINDOW_STYLE, (uint32_t)window->id,
		    style, sizeof(style), NULL);
	}
	if (mask & CWCursor) {
		(void)XDefineCursor(public, window->id, attributes->cursor);
	}
	return (window->id);
}

int
XDestroyWindow(Display *public, Window id)
{
	XEvent event;
	x4_display_t *display;
	x4_xdrawable_t *window, **link;
	Window child;
	int valid;

	display = (x4_display_t *)public;
	(void)pthread_mutex_lock(&display->requests);
	(void)pthread_mutex_lock(&display->state);
	window = x4FindDrawable(display, id);
	valid = window != NULL && !window->pixmap;
	(void)pthread_mutex_unlock(&display->state);
	if (!valid) {
		(void)pthread_mutex_unlock(&display->requests);
		(void)x4XError(display, id, BadWindow);
		return (0);
	}
	for (;;) {
		child = None;
		(void)pthread_mutex_lock(&display->state);
		for (window = display->drawables; window != NULL;
		    window = window->next) {
			if (window->parent == id && !window->destroyed &&
			    !window->pixmap) {
				child = window->id;
				break;
			}
		}
		(void)pthread_mutex_unlock(&display->state);
		if (child == None) {
			break;
		}
		if (!XDestroyWindow(public, child)) {
			(void)pthread_mutex_unlock(&display->requests);
			return (0);
		}
	}
	if (x4Rpc(display, X4_OP_DESTROY, (uint32_t)id, NULL, 0, NULL) != 0) {
		(void)pthread_mutex_unlock(&display->requests);
		return (0);
	}
	(void)pthread_mutex_lock(&display->state);
	for (link = &display->drawables; *link != NULL; link = &(*link)->next) {
		if ((*link)->id == id) {
			window = *link;
			if (!window->destroyed) {
				memset(&event, 0, sizeof(event));
				event.type = DestroyNotify;
				event.xdestroywindow.display = public;
				event.xdestroywindow.window = id;
				event.xdestroywindow.serial = public->last_request_read;
				x4StructureEvent(display, window, &event);
			}
			*link = window->next;
			free(window);
			break;
		}
	}
	(void)pthread_mutex_unlock(&display->state);
	(void)pthread_mutex_unlock(&display->requests);
	return (1);
}

int
XMapWindow(Display *public, Window id)
{
	XEvent event;
	x4_display_t *display;
	x4_xdrawable_t *window;
	uint32_t visible;
	int result;

	display = (x4_display_t *)public;
	visible = 1;
	(void)pthread_mutex_lock(&display->requests);
	result = x4Rpc(display, X4_OP_PRESENT, (uint32_t)id, NULL, 0, NULL);
	if (result == 0) {
		result = x4Rpc(display, X4_OP_VISIBLE, (uint32_t)id,
		    &visible, sizeof(visible), NULL);
	}
	(void)pthread_mutex_lock(&display->state);
	window = x4FindWindow(display, id);
	if (result == 0 && window != NULL && !window->mapped) {
		window->mapped = 1;
		window->dirty = 0;
		memset(&event, 0, sizeof(event));
		event.xany.display = public;
		event.xany.window = id;
		event.xany.serial = public->last_request_read;
		event.type = MapNotify;
		event.xmap.event = id;
		event.xmap.window = id;
		x4StructureEvent(display, window, &event);
		if (window->mask & ExposureMask) {
			memset(&event, 0, sizeof(event));
			event.type = Expose;
			event.xexpose.display = public;
			event.xexpose.window = id;
			event.xexpose.serial = public->last_request_read;
			event.xexpose.width = (int)window->width;
			event.xexpose.height = (int)window->height;
			(void)x4QueueEvent(display, &event);
		}
	}
	(void)pthread_mutex_unlock(&display->state);
	(void)pthread_mutex_unlock(&display->requests);
	return (result == 0);
}

int
XUnmapWindow(Display *public, Window id)
{
	XEvent event;
	x4_display_t *display;
	x4_xdrawable_t *window;
	uint32_t visible;
	int result;

	display = (x4_display_t *)public;
	visible = 0;
	(void)pthread_mutex_lock(&display->requests);
	result = x4Rpc(display, X4_OP_VISIBLE, (uint32_t)id, &visible,
	    sizeof(visible), NULL);
	(void)pthread_mutex_lock(&display->state);
	window = x4FindWindow(display, id);
	if (result == 0 && window != NULL && window->mapped) {
		window->mapped = 0;
		memset(&event, 0, sizeof(event));
		event.type = UnmapNotify;
		event.xunmap.display = public;
		event.xunmap.window = event.xunmap.event = id;
		event.xunmap.serial = public->last_request_read;
		x4StructureEvent(display, window, &event);
	}
	(void)pthread_mutex_unlock(&display->state);
	(void)pthread_mutex_unlock(&display->requests);
	return (result == 0);
}

int
XSelectInput(Display *public, Window id, long mask)
{
	xChangeWindowAttributesReq *request;
	x4_display_t *display;
	x4_xdrawable_t *window;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	(void)pthread_mutex_lock(&display->state);
	window = x4FindWindow(display, id);
	if (window != NULL) {
		window->mask = mask;
	} else if (id == display->screen.root) {
		display->root_mask = mask;
	}
	(void)pthread_mutex_unlock(&display->state);
	if (window != NULL || id == display->screen.root) {
		request = _XGetRequest(public, X_ChangeWindowAttributes,
		    sizeof(*request) + sizeof(uint32_t));
		if (request != NULL) {
			request->window = (CARD32)id;
			request->valueMask = CWEventMask;
			((CARD32 *)(request + 1))[0] = (CARD32)mask;
			_XFlush(public);
			x4WireDrain(public);
		}
	}
	XUnlockDisplay(public);
	if (window == NULL && id != display->screen.root) {
		(void)x4XError(display, id, BadWindow);
	}
	return (window != NULL || id == display->screen.root);
}

int
XResizeWindow(Display *public, Window id, unsigned int width,
    unsigned int height)
{
	uint32_t size[2];

	size[0] = width;
	size[1] = height;
	return (x4Rpc((x4_display_t *)public, X4_OP_RESIZE, (uint32_t)id,
	    size, sizeof(size), NULL) == 0);
}

int
XStoreName(Display *public, Window id, const char *name)
{
	(void)XChangeProperty(public, id, XA_WM_NAME, XA_STRING, 8,
	    PropModeReplace, (const unsigned char *)name, (int)strlen(name));
	return (x4Rpc((x4_display_t *)public, X4_OP_TITLE, (uint32_t)id,
	    name, strlen(name), NULL) == 0);
}

Status
XSetWMProtocols(Display *public, Window id, Atom *protocols, int count)
{
	x4_display_t *display;
	x4_xdrawable_t *window;
	int index;

	display = (x4_display_t *)public;
	if (count < 0 || (count != 0 && protocols == NULL)) {
		return (0);
	}
	XLockDisplay(public);
	(void)pthread_mutex_lock(&display->state);
	window = x4FindWindow(display, id);
	if (window != NULL) {
		window->delete_protocol = 0;
		for (index = 0; index < count; index++) {
			window->delete_protocol |= protocols[index] ==
			    display->wm_delete;
		}
	}
	(void)pthread_mutex_unlock(&display->state);
	if (window != NULL) {
		(void)XChangeProperty(public, id, display->wm_protocols, XA_ATOM,
		    32, PropModeReplace, (const unsigned char *)protocols, count);
	}
	XUnlockDisplay(public);
	return (window != NULL);
}

Status
XGetWindowAttributes(Display *public, Window id, XWindowAttributes *result)
{
	x4_display_t *display;
	x4_xdrawable_t *window;

	display = (x4_display_t *)public;
	memset(result, 0, sizeof(*result));
	(void)pthread_mutex_lock(&display->state);
	window = x4FindWindow(display, id);
	if (window == NULL && id != display->screen.root) {
		(void)pthread_mutex_unlock(&display->state);
		return (0);
	}
	result->x = window != NULL ? window->x : 0;
	result->y = window != NULL ? window->y : 0;
	result->width = window != NULL ? (int)window->width : display->screen.width;
	result->height = window != NULL ?
	    (int)window->height : display->screen.height;
	result->border_width = window != NULL ? (int)window->border : 0;
	result->depth = window != NULL ? (int)window->depth : 24;
	result->visual = window != NULL && window->window_class == InputOnly ?
	    NULL : &display->visual;
	result->root = display->screen.root;
	result->class = window != NULL ? (int)window->window_class : InputOutput;
	result->bit_gravity = window != NULL ? window->attributes.bit_gravity : 0;
	result->win_gravity = window != NULL ? window->attributes.win_gravity : 0;
	result->backing_store = NotUseful;
	result->colormap = display->screen.cmap;
	result->map_installed = True;
	result->map_state = window == NULL || window->mapped ?
	    IsViewable : IsUnmapped;
	result->your_event_mask = window != NULL ? window->mask : display->root_mask;
	result->all_event_masks = result->your_event_mask;
	result->screen = &display->screen;
	(void)pthread_mutex_unlock(&display->state);
	return (1);
}

int
XFlush(Display *public)
{
	x4_display_t *display;
	x4_xdrawable_t *window;
	int dirty, result;

	display = (x4_display_t *)public;
	result = 1;
	(void)pthread_mutex_lock(&display->requests);
	_XFlush(public);
	x4WireDrain(public);
	for (window = display->drawables; window != NULL; window = window->next) {
		(void)pthread_mutex_lock(&display->state);
		dirty = window->dirty && !window->destroyed;
		(void)pthread_mutex_unlock(&display->state);
		if (dirty && x4Rpc(display, X4_OP_PRESENT, (uint32_t)window->id,
		    NULL, 0, NULL) != 0) {
			result = 0;
			break;
		}
		if (dirty) {
			(void)pthread_mutex_lock(&display->state);
			window->dirty = 0;
			(void)pthread_mutex_unlock(&display->state);
		}
	}
	(void)pthread_mutex_unlock(&display->requests);
	return (result);
}

int
XSync(Display *public, Bool discard)
{
	x4_packet_t reply;
	x4_display_t *display;
	x4_xevent_t *entry;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	if (!XFlush(public) ||
	    x4Rpc(display, X4_OP_INFO, 0, NULL, 0, &reply) != 0) {
		XUnlockDisplay(public);
		return (0);
	}
	(void)x4PumpEvents(display);
	if (discard) {
		(void)pthread_mutex_lock(&display->state);
		while (public->head != NULL) {
			entry = public->head;
			public->head = entry->next;
			free(entry);
		}
		public->tail = NULL;
		public->qlen = 0;
		(void)pthread_mutex_unlock(&display->state);
	}
	XUnlockDisplay(public);
	return (1);
}
