/* !DEFINES!

$define %type x4_after_fn as Display request completion callback
$define %func XGrabPointer as function with args Display *display, Window
	window, Bool owner, unsigned int mask, int pointer_mode, int keyboard_mode,
	Window confine, Cursor cursor, Time time
$define %func XGrabKeyboard as function with args Display *display, Window
	window, Bool owner, int pointer_mode, int keyboard_mode, Time time
$define %func XGrabButton as function with args Display *display, unsigned int
	button, unsigned int modifiers, Window window, Bool owner, unsigned int mask,
	int pointer_mode, int keyboard_mode, Window confine, Cursor cursor
$define %func XGrabKey as function with args Display *display, int key,
	unsigned int modifiers, Window window, Bool owner, int pointer_mode, int
	keyboard_mode
$define %func XUngrabPointer as function with args Display *display, Time time
$define %func XUngrabKeyboard as function with args Display *display, Time
	time
$define %func XUngrabButton as function with args Display *display, unsigned
	int button, unsigned int modifiers, Window window
$define %func XUngrabKey as function with args Display *display, int key,
	unsigned int modifiers, Window window
$define %func XGrabServer as function with args Display *display
$define %func XUngrabServer as function with args Display *display
$define %func XSetCloseDownMode as function with args Display *display, int
	mode
$define %func XBell as function with args Display *display, int percent
$define %func XCreateColormap as function with args Display *display, Window
	window, Visual *visual, int allocation
$define %func XFreeColormap as function with args Display *display, Colormap
	colormap
$define %func XCreateFontSet as function with args Display *display, const
	char *names, char ***missing, int *count, char **default_string
$define %func XFreeFontSet as procedure with args Display *display, XFontSet
	set
$define %func XAddConnectionWatch as function with args Display *display,
	XConnectionWatchProc callback, XPointer data
$define %func XRemoveConnectionWatch as procedure with args Display *display,
	XConnectionWatchProc callback, XPointer data
$define %func XProcessInternalConnection as procedure with args Display
	*display, int descriptor
$define %func XInternalConnectionNumbers as function with args Display
	*display, int **descriptors, int *count
$define %func XShapeQueryExtension as function with args Display *display, int
	*events, int *errors
$define %func XShapeCombineMask as procedure with args Display *display,
	Window destination, int kind, int x, int y, Pixmap source, int operation
$define %func synchronous_request as function with args Display *display
$define %func XSynchronize as function with args Display *display, Bool
	enabled
$define %func XSetAfterFunction as function with args Display *display,
	x4_after_fn callback
$define %func x4AfterRequest as procedure with args Display *public

*/

/* !SPACE!

$space %internal synchronous_request, x4AfterRequest
$space %export XGrabPointer, XGrabKeyboard, XGrabButton, XGrabKey,
	XUngrabPointer, XUngrabKeyboard, XUngrabButton, XUngrabKey, XGrabServer,
	XUngrabServer, XSetCloseDownMode, XBell, XCreateColormap, XFreeColormap,
	XCreateFontSet, XFreeFontSet, XAddConnectionWatch, XRemoveConnectionWatch,
	XProcessInternalConnection, XInternalConnectionNumbers,
	XShapeQueryExtension, XShapeCombineMask, XSynchronize, XSetAfterFunction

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

#include <X11/extensions/shape.h>
#include <X11/extensions/Xext.h>
#include <xcb/xcb.h>
#include <stdlib.h>

/* Sprot has no application grabs, external IME connection, mutable
 * colormap, cursor glyph font or XCB connection. These entry points
 * expose the permitted unavailable-feature fallback. */

int
XGrabPointer(Display *display, Window window, Bool owner, unsigned int mask,
    int pointer_mode, int keyboard_mode, Window confine, Cursor cursor,
    Time time)
{
	(void)display; (void)window; (void)owner; (void)mask;
	(void)pointer_mode; (void)keyboard_mode; (void)confine; (void)cursor;
	(void)time;
	return (GrabNotViewable);
}

int
XGrabKeyboard(Display *display, Window window, Bool owner, int pointer_mode,
    int keyboard_mode, Time time)
{
	(void)display; (void)window; (void)owner;
	(void)pointer_mode; (void)keyboard_mode; (void)time;
	return (GrabNotViewable);
}

int
XGrabButton(Display *display, unsigned int button, unsigned int modifiers,
    Window window, Bool owner, unsigned int mask, int pointer_mode,
    int keyboard_mode, Window confine, Cursor cursor)
{
	(void)display; (void)button; (void)modifiers; (void)window; (void)owner;
	(void)mask; (void)pointer_mode; (void)keyboard_mode;
	(void)confine; (void)cursor;
	return (0);
}

int
XGrabKey(Display *display, int key, unsigned int modifiers, Window window,
    Bool owner, int pointer_mode, int keyboard_mode)
{
	(void)display; (void)key; (void)modifiers; (void)window; (void)owner;
	(void)pointer_mode; (void)keyboard_mode;
	return (0);
}

int
XUngrabPointer(Display *display, Time time)
{
	(void)display; (void)time;
	return (1);
}

int
XUngrabKeyboard(Display *display, Time time)
{
	(void)display; (void)time;
	return (1);
}

int
XUngrabButton(Display *display, unsigned int button, unsigned int modifiers,
    Window window)
{
	(void)display; (void)button; (void)modifiers; (void)window;
	return (1);
}

int
XUngrabKey(Display *display, int key, unsigned int modifiers, Window window)
{
	(void)display; (void)key; (void)modifiers; (void)window;
	return (1);
}

int
XGrabServer(Display *display)
{
	(void)display;
	return (0);
}

int
XUngrabServer(Display *display)
{
	(void)display;
	return (1);
}

int
XSetCloseDownMode(Display *display, int mode)
{
	(void)display; (void)mode;
	/* Native client resources are always released when the process exits. */
	return (1);
}

int
XBell(Display *display, int percent)
{
	(void)display; (void)percent;
	return (0);
}

Colormap
XCreateColormap(Display *display, Window window, Visual *visual, int allocation)
{
	(void)display; (void)window; (void)visual; (void)allocation;
	return (None);
}

int
XFreeColormap(Display *display, Colormap colormap)
{
	(void)display; (void)colormap;
	return (1);
}

XFontSet
XCreateFontSet(Display *display, const char *names, char ***missing,
    int *count, char **default_string)
{
	static char replacement[] = "?";

	(void)display; (void)names;
	*missing = NULL;
	*count = 0;
	*default_string = replacement;
	return (NULL);
}

void
XFreeFontSet(Display *display, XFontSet set)
{
	(void)display; (void)set;
}

Status
XAddConnectionWatch(Display *display, XConnectionWatchProc callback,
    XPointer data)
{
	(void)display; (void)callback; (void)data;
	return (0);
}

void
XRemoveConnectionWatch(Display *display, XConnectionWatchProc callback,
    XPointer data)
{
	(void)display; (void)callback; (void)data;
}

void
XProcessInternalConnection(Display *display, int descriptor)
{
	(void)display; (void)descriptor;
}

Status
XInternalConnectionNumbers(Display *display, int **descriptors, int *count)
{
	(void)display;
	*descriptors = NULL;
	*count = 0;
	return (1);
}

Bool
XShapeQueryExtension(Display *display, int *events, int *errors)
{
	int opcode;

	return (XQueryExtension(display, "SHAPE", &opcode, events, errors));
}

void
XShapeCombineMask(Display *display, Window destination, int kind, int x, int y,
    Pixmap source, int operation)
{
	(void)destination; (void)kind; (void)x; (void)y;
	(void)source; (void)operation;
	(void)XMissingExtension(display, "SHAPE");
}

static int
synchronous_request(Display *display)
{
	return (XSync(display, False));
}

typedef int (*x4_after_fn)(Display *);

x4_after_fn
XSynchronize(Display *display, Bool enabled)
{
	x4_after_fn previous;

	XLockDisplay(display);
	previous = display->synchandler;
	display->synchandler = enabled ? synchronous_request : NULL;
	XUnlockDisplay(display);
	return (previous);
}

x4_after_fn
XSetAfterFunction(Display *display, x4_after_fn callback)
{
	x4_after_fn previous;

	XLockDisplay(display);
	previous = display->synchandler;
	display->synchandler = callback;
	XUnlockDisplay(display);
	return (previous);
}

void
x4AfterRequest(Display *public)
{
	x4_display_t *display;

	display = (x4_display_t *)public;
	if (display->synchronizing || display->wire_flushing ||
	    public->synchandler == NULL) {
		return;
	}
	display->synchronizing = 1;
	(void)public->synchandler(public);
	display->synchronizing = 0;
}
