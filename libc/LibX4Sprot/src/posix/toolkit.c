/* !DEFINES!

$define %type x4_event_match_t as queued event selection criteria
$define %type x4_context_t as Display-owned resource context association
$define %func event_match as function with args Display *display, XEvent
	*result, Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data, int
	remove, int block
$define %func XIfEvent as function with args Display *display, XEvent *event,
	Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data
$define %func XPeekIfEvent as function with args Display *display, XEvent
	*event, Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data
$define %func XCheckIfEvent as function with args Display *display, XEvent
	*event, Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data
$define %func event_mask as function with args const XEvent *event
$define %func criteria_match as function with args Display *display, XEvent
	*event, XPointer pointer
$define %func XWindowEvent as function with args Display *display, Window
	window, long mask, XEvent *event
$define %func XMaskEvent as function with args Display *display, long mask,
	XEvent *event
$define %func XCheckWindowEvent as function with args Display *display, Window
	window, long mask, XEvent *event
$define %func XCheckMaskEvent as function with args Display *display, long
	mask, XEvent *event
$define %func XCheckTypedEvent as function with args Display *display, int
	type, XEvent *event
$define %func XCheckTypedWindowEvent as function with args Display *display,
	Window window, int type, XEvent *event
$define %func XSaveContext as function with args Display *display, XID
	resource, XContext context, const char *value
$define %func XFindContext as function with args Display *display, XID
	resource, XContext context, XPointer *value
$define %func XDeleteContext as function with args Display *display, XID
	resource, XContext context
$define %func _XFreeContextDB as procedure with args Display *display
$define %func XListDepths as function with args Display *display, int screen,
	int *count
$define %func XGetVisualInfo as function with args Display *display, long
	mask, XVisualInfo *pattern, int *count
$define %func XMatchVisualInfo as function with args Display *display, int
	screen, int depth, int class, XVisualInfo *info
$define %func XScreenNumberOfScreen as function with args Screen *screen
$define %func XDisplayKeycodes as function with args Display *display, int
	*minimum, int *maximum
$define %func XDisplayName as function with args const char *name
$define %func _XGetBitsPerPixel as function with args Display *display, int
	depth
$define %func _XGetScanlinePad as function with args Display *display, int
	depth
$define %func _XInitImageFuncPtrs as procedure with args XImage *image

*/

/* !SPACE!

$space %internal event_match, event_mask, criteria_match
$space %export XIfEvent, XPeekIfEvent, XCheckIfEvent, XWindowEvent,
	XMaskEvent, XCheckWindowEvent, XCheckMaskEvent, XCheckTypedEvent,
	XCheckTypedWindowEvent, XSaveContext, XFindContext, XDeleteContext,
	_XFreeContextDB, XListDepths, XGetVisualInfo, XMatchVisualInfo,
	XScreenNumberOfScreen, XDisplayKeycodes, XDisplayName, _XGetBitsPerPixel,
	_XGetScanlinePad, _XInitImageFuncPtrs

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

static int
event_match(Display *display, XEvent *result,
    Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data,
    int remove, int block)
{
	x4_display_t *connection;
	_XQEvent *entry, *previous;
	uint32_t sequence;
	int found;

	connection = (x4_display_t *)display;
	for (;;) {
		sequence = x4InputSequence(connection->connection);
		XLockDisplay(display);
		(void)x4PumpEvents(connection);
		previous = NULL;
		found = 0;
		for (entry = display->head; entry != NULL; entry = entry->next) {
			if (predicate(display, &entry->event, data)) {
				*result = entry->event;
				if (remove) {
					_XDeq(display, previous, entry);
				}
				found = 1;
				break;
			}
			previous = entry;
		}
		if (!found && block) {
			(void)XFlush(display);
		}
		if (display->head != NULL) {
			x4WakeDisplay(connection);
		}
		XUnlockDisplay(display);
		if (found || !block) {
			return (found);
		}
		if (connection->dead ||
		    x4WaitInput(connection->connection, sequence) != 0) {
			(void)_XIOError(display);
			return (0);
		}
	}
}

int
XIfEvent(Display *display, XEvent *event,
    Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data)
{
	(void)event_match(display, event, predicate, data, 1, 1);
	return (0);
}

int
XPeekIfEvent(Display *display, XEvent *event,
    Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data)
{
	(void)event_match(display, event, predicate, data, 0, 1);
	return (0);
}

Bool
XCheckIfEvent(Display *display, XEvent *event,
    Bool (*predicate)(Display *, XEvent *, XPointer), XPointer data)
{
	return (event_match(display, event, predicate, data, 1, 0));
}

static long
event_mask(const XEvent *event)
{
	switch (event->type) {
	case KeyPress: return (KeyPressMask);
	case KeyRelease: return (KeyReleaseMask);
	case ButtonPress: return (ButtonPressMask);
	case ButtonRelease: return (ButtonReleaseMask);
	case EnterNotify: return (EnterWindowMask);
	case LeaveNotify: return (LeaveWindowMask);
	case FocusIn:
	case FocusOut: return (FocusChangeMask);
	case KeymapNotify: return (KeymapStateMask);
	case Expose:
	case GraphicsExpose:
	case NoExpose: return (ExposureMask);
	case VisibilityNotify: return (VisibilityChangeMask);
	case CreateNotify: return (SubstructureNotifyMask);
	case DestroyNotify:
	case MapNotify:
	case UnmapNotify:
	case ReparentNotify:
	case ConfigureNotify:
	case GravityNotify:
	case CirculateNotify: return (StructureNotifyMask | SubstructureNotifyMask);
	case MapRequest:
	case ConfigureRequest:
	case CirculateRequest: return (SubstructureRedirectMask);
	case ResizeRequest: return (ResizeRedirectMask);
	case PropertyNotify: return (PropertyChangeMask);
	case ColormapNotify: return (ColormapChangeMask);
	case MotionNotify:
		return (PointerMotionMask | PointerMotionHintMask |
		    (event->xmotion.state & (Button1Mask | Button2Mask | Button3Mask |
		    Button4Mask | Button5Mask) ? ButtonMotionMask : 0) |
		    (event->xmotion.state & Button1Mask ? Button1MotionMask : 0) |
		    (event->xmotion.state & Button2Mask ? Button2MotionMask : 0) |
		    (event->xmotion.state & Button3Mask ? Button3MotionMask : 0) |
		    (event->xmotion.state & Button4Mask ? Button4MotionMask : 0) |
		    (event->xmotion.state & Button5Mask ? Button5MotionMask : 0));
	default: return (0);
	}
}

typedef struct {
	Window window;
	long mask;
	int type, by_window, by_type;
} x4_event_match_t;

static Bool
criteria_match(Display *display, XEvent *event, XPointer pointer)
{
	x4_event_match_t *criteria;

	(void)display;
	criteria = (x4_event_match_t *)pointer;
	return ((!criteria->by_window || criteria->window == event->xany.window) &&
	    (criteria->by_type ? event->type == criteria->type :
	    (event_mask(event) & criteria->mask) != 0));
}

int
XWindowEvent(Display *display, Window window, long mask, XEvent *event)
{
	x4_event_match_t criteria;

	memset(&criteria, 0, sizeof(criteria));
	criteria.window = window;
	criteria.by_window = 1;
	criteria.mask = mask;
	return (XIfEvent(display, event, criteria_match, (XPointer)&criteria));
}

int
XMaskEvent(Display *display, long mask, XEvent *event)
{
	x4_event_match_t criteria;

	memset(&criteria, 0, sizeof(criteria));
	criteria.mask = mask;
	return (XIfEvent(display, event, criteria_match, (XPointer)&criteria));
}

Bool
XCheckWindowEvent(Display *display, Window window, long mask, XEvent *event)
{
	x4_event_match_t criteria;

	memset(&criteria, 0, sizeof(criteria));
	criteria.window = window;
	criteria.by_window = 1;
	criteria.mask = mask;
	return (XCheckIfEvent(display, event, criteria_match, (XPointer)&criteria));
}

Bool
XCheckMaskEvent(Display *display, long mask, XEvent *event)
{
	x4_event_match_t criteria;

	memset(&criteria, 0, sizeof(criteria));
	criteria.mask = mask;
	return (XCheckIfEvent(display, event, criteria_match, (XPointer)&criteria));
}

Bool
XCheckTypedEvent(Display *display, int type, XEvent *event)
{
	x4_event_match_t criteria;

	memset(&criteria, 0, sizeof(criteria));
	criteria.type = type;
	criteria.by_type = 1;
	return (XCheckIfEvent(display, event, criteria_match, (XPointer)&criteria));
}

Bool
XCheckTypedWindowEvent(Display *display, Window window, int type, XEvent *event)
{
	x4_event_match_t criteria;

	memset(&criteria, 0, sizeof(criteria));
	criteria.window = window;
	criteria.by_window = 1;
	criteria.type = type;
	criteria.by_type = 1;
	return (XCheckIfEvent(display, event, criteria_match, (XPointer)&criteria));
}

typedef struct x4_context {
	struct x4_context *next;
	XID resource;
	XContext context;
	XPointer value;
} x4_context_t;

int
XSaveContext(Display *display, XID resource, XContext context,
    const char *value)
{
	x4_context_t *entry;

	XLockDisplay(display);
	for (entry = (x4_context_t *)display->context_db; entry != NULL;
	    entry = entry->next) {
		if (entry->resource == resource && entry->context == context) {
			entry->value = (XPointer)value;
			XUnlockDisplay(display);
			return (XCSUCCESS);
		}
	}
	entry = calloc(1, sizeof(*entry));
	if (entry == NULL) {
		XUnlockDisplay(display);
		return (XCNOMEM);
	}
	entry->resource = resource;
	entry->context = context;
	entry->value = (XPointer)value;
	entry->next = (x4_context_t *)display->context_db;
	display->context_db = (struct _XContextDB *)entry;
	XUnlockDisplay(display);
	return (XCSUCCESS);
}

int
XFindContext(Display *display, XID resource, XContext context, XPointer *value)
{
	x4_context_t *entry;

	XLockDisplay(display);
	for (entry = (x4_context_t *)display->context_db; entry != NULL;
	    entry = entry->next) {
		if (entry->resource == resource && entry->context == context) {
			*value = entry->value;
			XUnlockDisplay(display);
			return (XCSUCCESS);
		}
	}
	XUnlockDisplay(display);
	return (XCNOENT);
}

int
XDeleteContext(Display *display, XID resource, XContext context)
{
	x4_context_t *entry, **link;

	XLockDisplay(display);
	for (link = (x4_context_t **)&display->context_db; *link != NULL;
	    link = &(*link)->next) {
		entry = *link;
		if (entry->resource == resource && entry->context == context) {
			*link = entry->next;
			free(entry);
			XUnlockDisplay(display);
			return (XCSUCCESS);
		}
	}
	XUnlockDisplay(display);
	return (XCNOENT);
}

void
_XFreeContextDB(Display *display)
{
	x4_context_t *entry;

	while (display->context_db != NULL) {
		entry = (x4_context_t *)display->context_db;
		display->context_db = (struct _XContextDB *)entry->next;
		free(entry);
	}
}

int *
XListDepths(Display *display, int screen, int *count)
{
	int *depths, index;

	*count = 0;
	if (screen < 0 || screen >= display->nscreens) {
		return (NULL);
	}
	depths = calloc((size_t)display->screens[screen].ndepths, sizeof(*depths));
	if (depths == NULL) {
		return (NULL);
	}
	for (index = 0; index < display->screens[screen].ndepths; index++) {
		depths[index] = display->screens[screen].depths[index].depth;
	}
	*count = display->screens[screen].ndepths;
	return (depths);
}

XVisualInfo *
XGetVisualInfo(Display *display, long mask, XVisualInfo *pattern, int *count)
{
	XVisualInfo *result, *grown;
	XVisualInfo value;
	Visual *visual;
	Screen *screen;
	int i, j, k, matched;

	*count = 0;
	result = NULL;
	for (i = 0; i < display->nscreens; i++) {
		screen = &display->screens[i];
		for (j = 0; j < screen->ndepths; j++) {
			for (k = 0; k < screen->depths[j].nvisuals; k++) {
				visual = &screen->depths[j].visuals[k];
				value.visual = visual;
				value.visualid = visual->visualid;
				value.screen = i;
				value.depth = screen->depths[j].depth;
				value.class = visual->class;
				value.red_mask = visual->red_mask;
				value.green_mask = visual->green_mask;
				value.blue_mask = visual->blue_mask;
				value.colormap_size = visual->map_entries;
				value.bits_per_rgb = visual->bits_per_rgb;
				matched = 1;
#define VISUAL_MATCH(flag, member) \
	if ((mask & flag) != 0 && value.member != pattern->member) { matched = 0; }
				VISUAL_MATCH(VisualIDMask, visualid)
				VISUAL_MATCH(VisualScreenMask, screen)
				VISUAL_MATCH(VisualDepthMask, depth)
				VISUAL_MATCH(VisualClassMask, class)
				VISUAL_MATCH(VisualRedMaskMask, red_mask)
				VISUAL_MATCH(VisualGreenMaskMask, green_mask)
				VISUAL_MATCH(VisualBlueMaskMask, blue_mask)
				VISUAL_MATCH(VisualColormapSizeMask, colormap_size)
				VISUAL_MATCH(VisualBitsPerRGBMask, bits_per_rgb)
#undef VISUAL_MATCH
				if (!matched) {
					continue;
				}
				grown = realloc(result, ((size_t)*count + 1) * sizeof(*grown));
				if (grown == NULL) {
					free(result);
					*count = 0;
					return (NULL);
				}
				result = grown;
				result[(*count)++] = value;
			}
		}
	}
	return (result);
}

Status
XMatchVisualInfo(Display *display, int screen, int depth, int class,
    XVisualInfo *info)
{
	XVisualInfo pattern, *matches;
	int count;

	memset(&pattern, 0, sizeof(pattern));
	pattern.screen = screen;
	pattern.depth = depth;
	pattern.class = class;
	matches = XGetVisualInfo(display, VisualScreenMask | VisualDepthMask |
	    VisualClassMask, &pattern, &count);
	if (count != 0) {
		*info = matches[0];
	}
	free(matches);
	return (count != 0);
}

int
XScreenNumberOfScreen(Screen *screen)
{
	int index;

	for (index = 0; index < screen->display->nscreens; index++) {
		if (&screen->display->screens[index] == screen) {
			return (index);
		}
	}
	return (-1);
}

int
XDisplayKeycodes(Display *display, int *minimum, int *maximum)
{
	*minimum = display->min_keycode;
	*maximum = display->max_keycode;
	return (1);
}

char *
XDisplayName(const char *name)
{
	char *environment;

	if (name != NULL && *name != 0) {
		return ((char *)name);
	}
	environment = getenv("DISPLAY");
	return (environment != NULL ? environment : "");
}

int
_XGetBitsPerPixel(Display *display, int depth)
{
	int index;

	for (index = 0; index < display->nformats; index++) {
		if (display->pixmap_format[index].depth == depth) {
			return (display->pixmap_format[index].bits_per_pixel);
		}
	}
	return (0);
}

int
_XGetScanlinePad(Display *display, int depth)
{
	int index;

	for (index = 0; index < display->nformats; index++) {
		if (display->pixmap_format[index].depth == depth) {
			return (display->pixmap_format[index].scanline_pad);
		}
	}
	return (0);
}

void
_XInitImageFuncPtrs(XImage *image)
{
	(void)XInitImage(image);
}
