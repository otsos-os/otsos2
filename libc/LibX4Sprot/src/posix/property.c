/* !DEFINES!

$define %func XChangeProperty as function with args Display *display, Window
	window, Atom property, Atom type, int format, int mode, const unsigned char
	*data, int count
$define %func XGetWindowProperty as function with args Display *display,
	Window window, Atom property, long offset, long length, Bool delete, Atom
	requested_type, Atom *actual_type, int *actual_format, unsigned long *items,
	unsigned long *after, unsigned char **result
$define %func XDeleteProperty as function with args Display *display, Window
	window, Atom property
$define %func XListProperties as function with args Display *display, Window
	window, int *count
$define %func XGetSelectionOwner as function with args Display *display, Atom
	selection
$define %func XSetSelectionOwner as function with args Display *display, Atom
	selection, Window owner, Time time
$define %func XConvertSelection as function with args Display *display, Atom
	selection, Atom target, Atom property, Window requestor, Time time
$define %func XSendEvent as function with args Display *display, Window
	destination, Bool propagate, long mask, XEvent *event
$define %func XInternAtoms as function with args Display *display, char
	**names, int count, Bool only_exists, Atom *atoms
$define %func XGetAtomNames as function with args Display *display, Atom
	*atoms, int count, char **names
$define %func XSetTextProperty as procedure with args Display *display, Window
	window, XTextProperty *property, Atom atom
$define %func XGetTextProperty as function with args Display *display, Window
	window, XTextProperty *property, Atom atom
$define %func XSetWMName as procedure with args Display *display, Window
	window, XTextProperty *property
$define %func XSetWMIconName as procedure with args Display *display, Window
	window, XTextProperty *property
$define %func XGetWMName as function with args Display *display, Window
	window, XTextProperty *property
$define %func XGetWMIconName as function with args Display *display, Window
	window, XTextProperty *property
$define %func XFetchName as function with args Display *display, Window
	window, char **name
$define %func XSetIconName as function with args Display *display, Window
	window, const char *name
$define %func XGetIconName as function with args Display *display, Window
	window, char **name
$define %func XGetWMProtocols as function with args Display *display, Window
	window, Atom **protocols, int *count
$define %func XSetTransientForHint as function with args Display *display,
	Window window, Window parent
$define %func XGetTransientForHint as function with args Display *display,
	Window window, Window *parent
$define %func XSetCommand as function with args Display *display, Window
	window, char **argv, int argc
$define %func XAllocSizeHints as function with args void
$define %func XAllocWMHints as function with args void
$define %func XAllocClassHint as function with args void
$define %func XAllocStandardColormap as function with args void
$define %func XSetWMNormalHints as procedure with args Display *display,
	Window window, XSizeHints *hints
$define %func XGetWMNormalHints as function with args Display *display, Window
	window, XSizeHints *hints, long *supplied
$define %func XSetWMHints as function with args Display *display, Window
	window, XWMHints *hints
$define %func XGetWMHints as function with args Display *display, Window
	window
$define %func XSetClassHint as function with args Display *display, Window
	window, XClassHint *hint
$define %func XGetClassHint as function with args Display *display, Window
	window, XClassHint *hint
$define %func XResourceManagerString as function with args Display *display
$define %func XGetRGBColormaps as function with args Display *, Window,
	XStandardColormap **, int *, Atom
$define %func XSetRGBColormaps as procedure with args Display *, Window,
	XStandardColormap *, int, Atom
$define %func XScreenResourceString as function with args Screen *screen
$define %func XSetWMProperties as procedure with args Display *display, Window
	window, XTextProperty *name, XTextProperty *icon, char **argv, int argc,
	XSizeHints *normal, XWMHints *wm, XClassHint *class

*/

/* !SPACE!

$space %export XChangeProperty, XGetWindowProperty, XDeleteProperty
$space %export XListProperties, XGetSelectionOwner, XSetSelectionOwner
$space %export XConvertSelection, XSendEvent, XInternAtoms, XGetAtomNames
$space %export XSetTextProperty, XGetTextProperty, XSetWMName, XSetWMIconName
$space %export XGetWMName, XGetWMIconName, XFetchName, XSetIconName,
	XGetIconName
$space %export XGetWMProtocols, XSetTransientForHint, XGetTransientForHint
$space %export XSetCommand, XAllocSizeHints, XAllocWMHints, XAllocClassHint
$space %export XAllocStandardColormap, XSetWMNormalHints, XGetWMNormalHints
$space %export XSetWMHints, XGetWMHints, XSetClassHint, XGetClassHint
$space %export XResourceManagerString, XScreenResourceString, XSetWMProperties
$space %export XGetRGBColormaps, XSetRGBColormaps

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
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int
XChangeProperty(Display *display, Window window, Atom property, Atom type,
    int format, int mode, const unsigned char *data, int count)
{
	xChangePropertyReq *request;
	size_t maximum, batch, offset, unit, wire_bytes;
	int remaining;

	if ((format != 8 && format != 16 && format != 32) || count < 0 ||
	    (count != 0 && data == NULL) ||
	    mode < PropModeReplace || mode > PropModeAppend) {
		(void)x4XError((x4_display_t *)display, window, BadValue);
		return (0);
	}
	unit = (size_t)format / 8;
	maximum = ((size_t)display->max_request_size * 4 -
	    sizeof(*request)) / unit;
	remaining = count;
	offset = 0;
	XLockDisplay(display);
	do {
		batch = (size_t)remaining;
		if (batch > maximum) {
			batch = maximum;
		}
		if (mode == PropModePrepend) {
			offset = (size_t)remaining - batch;
		}
		request = _XGetRequest(display, X_ChangeProperty, sizeof(*request));
		if (request == NULL) {
			XUnlockDisplay(display);
			return (0);
		}
		wire_bytes = batch * unit;
		request->length += (CARD16)((wire_bytes + 3) / 4);
		request->mode = (CARD8)mode;
		request->window = (CARD32)window;
		request->property = (CARD32)property;
		request->type = (CARD32)type;
		request->format = (CARD8)format;
		request->nUnits = (CARD32)batch;
		if (format == 32) {
			if (_XData32(display, (const long *)data + offset,
			    (unsigned)wire_bytes) != 0) {
				XUnlockDisplay(display);
				return (0);
			}
		} else if (wire_bytes != 0 && x4WireData(display,
		    data + offset * unit, wire_bytes) != 0) {
			XUnlockDisplay(display);
			return (0);
		}
		_XFlush(display);
		x4WireDrain(display);
		remaining -= (int)batch;
		if (mode != PropModePrepend) {
			offset += batch;
			mode = PropModeAppend;
		}
	} while (remaining > 0);
	XUnlockDisplay(display);
	return (1);
}

int
XGetWindowProperty(Display *display, Window window, Atom property,
    long offset, long length, Bool delete, Atom requested_type,
    Atom *actual_type, int *actual_format, unsigned long *items,
    unsigned long *after, unsigned char **result)
{
	xGetPropertyReply reply;
	xGetPropertyReq *request;
	unsigned char *allocation;
	size_t packed, expanded, remaining;

	*result = NULL;
	*actual_type = None;
	*actual_format = 0;
	*items = *after = 0;
	if (offset < 0 || length < 0 || (unsigned long)offset > UINT32_MAX ||
	    (unsigned long)length > UINT32_MAX) {
		return (BadValue);
	}
	XLockDisplay(display);
	request = _XGetRequest(display, X_GetProperty, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (BadAlloc);
	}
	request->window = (CARD32)window;
	request->property = (CARD32)property;
	request->type = (CARD32)requested_type;
	request->longOffset = (CARD32)offset;
	request->longLength = (CARD32)length;
	request->delete = delete != 0;
	if (!_XReply(display, (xReply *)&reply, 0, False)) {
		XUnlockDisplay(display);
		return (BadImplementation);
	}
	if (reply.format != 0 && reply.format != 8 &&
	    reply.format != 16 && reply.format != 32) {
		_XEatDataWords(display, reply.length);
		XUnlockDisplay(display);
		return (BadImplementation);
	}
	packed = (size_t)reply.nItems * (reply.format / 8);
	expanded = reply.format == 32 ? (size_t)reply.nItems * sizeof(long) :
	    packed;
	if (packed > (uint64_t)reply.length * 4 || expanded == SIZE_MAX) {
		_XEatDataWords(display, reply.length);
		XUnlockDisplay(display);
		return (BadImplementation);
	}
	allocation = calloc(1, expanded + 1);
	if (allocation == NULL) {
		_XEatDataWords(display, reply.length);
		XUnlockDisplay(display);
		return (BadAlloc);
	}
	if (reply.format == 32) {
		_XRead32(display, (long *)allocation, (long)packed);
	} else {
		(void)_XRead(display, (char *)allocation, (long)packed);
	}
	remaining = (size_t)reply.length * 4 - packed;
	if (remaining != 0) {
		_XEatData(display, remaining);
	}
	*actual_type = reply.propertyType;
	*actual_format = reply.format;
	*items = reply.nItems;
	*after = reply.bytesAfter;
	*result = allocation;
	XUnlockDisplay(display);
	return (Success);
}

int
XDeleteProperty(Display *display, Window window, Atom property)
{
	xDeletePropertyReq *request;

	XLockDisplay(display);
	request = _XGetRequest(display, X_DeleteProperty, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->window = (CARD32)window;
	request->property = (CARD32)property;
	_XFlush(display);
	x4WireDrain(display);
	XUnlockDisplay(display);
	return (1);
}

Atom *
XListProperties(Display *display, Window window, int *count)
{
	xListPropertiesReply reply;
	xResourceReq *request;
	Atom *atoms;

	*count = 0;
	XLockDisplay(display);
	request = _XGetRequest(display, X_ListProperties, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (NULL);
	}
	request->id = (CARD32)window;
	if (!_XReply(display, (xReply *)&reply, 0, False)) {
		XUnlockDisplay(display);
		return (NULL);
	}
	atoms = calloc(reply.nProperties != 0 ? reply.nProperties : 1,
	    sizeof(*atoms));
	if (atoms == NULL || reply.length != reply.nProperties) {
		free(atoms);
		_XEatDataWords(display, reply.length);
		XUnlockDisplay(display);
		return (NULL);
	}
	_XRead32(display, (long *)atoms, (long)reply.nProperties * 4);
	*count = reply.nProperties;
	XUnlockDisplay(display);
	return (atoms);
}

Window
XGetSelectionOwner(Display *display, Atom selection)
{
	xGetSelectionOwnerReply reply;
	xResourceReq *request;
	Window owner;

	owner = None;
	XLockDisplay(display);
	request = _XGetRequest(display, X_GetSelectionOwner, sizeof(*request));
	if (request != NULL) {
		request->id = (CARD32)selection;
		if (_XReply(display, (xReply *)&reply, 0, True)) {
			owner = reply.owner;
		}
	}
	XUnlockDisplay(display);
	return (owner);
}

int
XSetSelectionOwner(Display *display, Atom selection, Window owner, Time time)
{
	xSetSelectionOwnerReq *request;

	XLockDisplay(display);
	request = _XGetRequest(display, X_SetSelectionOwner, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->selection = (CARD32)selection;
	request->window = (CARD32)owner;
	request->time = (CARD32)time;
	_XFlush(display);
	x4WireDrain(display);
	XUnlockDisplay(display);
	return (1);
}

int
XConvertSelection(Display *display, Atom selection, Atom target, Atom property,
    Window requestor, Time time)
{
	xConvertSelectionReq *request;

	XLockDisplay(display);
	request = _XGetRequest(display, X_ConvertSelection, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->selection = (CARD32)selection;
	request->target = (CARD32)target;
	request->property = (CARD32)property;
	request->requestor = (CARD32)requestor;
	request->time = (CARD32)time;
	_XFlush(display);
	x4WireDrain(display);
	XUnlockDisplay(display);
	return (1);
}

Status
XSendEvent(Display *display, Window destination, Bool propagate, long mask,
    XEvent *event)
{
	xSendEventReq *request;
	xEvent wire;
	int type, converted;

	type = event->type & 0x7f;
	XLockDisplay(display);
	converted = display->wire_vec[type] != NULL ?
	    display->wire_vec[type](display, event, &wire) :
	    _XUnknownNativeEvent(display, event, &wire);
	if (!converted) {
		XUnlockDisplay(display);
		return (0);
	}
	request = _XGetRequest(display, X_SendEvent, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->destination = (CARD32)destination;
	request->propagate = propagate != 0;
	request->eventMask = (CARD32)mask;
	request->event = wire;
	_XFlush(display);
	x4WireDrain(display);
	XUnlockDisplay(display);
	return (1);
}

Status
XInternAtoms(Display *display, char **names, int count, Bool only_exists,
    Atom *atoms)
{
	int index, result;

	result = 1;
	for (index = 0; index < count; index++) {
		atoms[index] = XInternAtom(display, names[index], only_exists);
		if (atoms[index] == None) {
			result = 0;
		}
	}
	return (result);
}

Status
XGetAtomNames(Display *display, Atom *atoms, int count, char **names)
{
	int index, result;

	result = 1;
	for (index = 0; index < count; index++) {
		names[index] = XGetAtomName(display, atoms[index]);
		result &= names[index] != NULL;
	}
	return (result);
}

void
XSetTextProperty(Display *display, Window window, XTextProperty *property,
    Atom atom)
{
	if (property->nitems <= INT_MAX) {
		(void)XChangeProperty(display, window, atom, property->encoding,
		    property->format, PropModeReplace, property->value,
		    (int)property->nitems);
	}
}

Status
XGetTextProperty(Display *display, Window window, XTextProperty *property,
    Atom atom)
{
	unsigned long after;
	int status;

	memset(property, 0, sizeof(*property));
	status = XGetWindowProperty(display, window, atom, 0, 0x1fffffff,
	    False, AnyPropertyType, &property->encoding, &property->format,
	    &property->nitems, &after, &property->value);
	if (status != Success || property->encoding == None) {
		free(property->value);
		property->value = NULL;
		return (0);
	}
	return (1);
}

void
XSetWMName(Display *display, Window window, XTextProperty *property)
{
	if (property->format == 8 && property->encoding == XA_STRING) {
		char *title;

		title = malloc(property->nitems + 1);
		if (title != NULL) {
			memcpy(title, property->value, property->nitems);
			title[property->nitems] = 0;
			(void)XStoreName(display, window, title);
			free(title);
		}
	} else {
		XSetTextProperty(display, window, property, XA_WM_NAME);
	}
}

void
XSetWMIconName(Display *display, Window window, XTextProperty *property)
{
	XSetTextProperty(display, window, property, XA_WM_ICON_NAME);
}

Status
XGetWMName(Display *display, Window window, XTextProperty *property)
{
	return (XGetTextProperty(display, window, property, XA_WM_NAME));
}

Status
XGetWMIconName(Display *display, Window window, XTextProperty *property)
{
	return (XGetTextProperty(display, window, property, XA_WM_ICON_NAME));
}

Status
XFetchName(Display *display, Window window, char **name)
{
	XTextProperty property;

	*name = NULL;
	if (!XGetWMName(display, window, &property)) {
		return (0);
	}
	if (property.format != 8 || property.encoding != XA_STRING) {
		free(property.value);
		return (0);
	}
	*name = (char *)property.value;
	return (1);
}

int
XSetIconName(Display *display, Window window, const char *name)
{
	return (XChangeProperty(display, window, XA_WM_ICON_NAME, XA_STRING,
	    8, PropModeReplace, (const unsigned char *)name, (int)strlen(name)));
}

Status
XGetIconName(Display *display, Window window, char **name)
{
	XTextProperty property;

	*name = NULL;
	if (!XGetWMIconName(display, window, &property)) {
		return (0);
	}
	if (property.format != 8 || property.encoding != XA_STRING) {
		free(property.value);
		return (0);
	}
	*name = (char *)property.value;
	return (1);
}

Status
XGetWMProtocols(Display *display, Window window, Atom **protocols, int *count)
{
	unsigned char *data;
	unsigned long items, after;
	Atom actual;
	int format;

	*protocols = NULL;
	*count = 0;
	if (XGetWindowProperty(display, window,
	    XInternAtom(display, "WM_PROTOCOLS", False), 0, 0x1fffffff,
	    False, XA_ATOM, &actual, &format, &items, &after, &data) != Success) {
		return (0);
	}
	if (actual != XA_ATOM || format != 32 || items > INT_MAX) {
		free(data);
		return (0);
	}
	*protocols = (Atom *)data;
	*count = (int)items;
	return (1);
}

int
XSetTransientForHint(Display *display, Window window, Window parent)
{
	return (XChangeProperty(display, window, XA_WM_TRANSIENT_FOR, XA_WINDOW,
	    32, PropModeReplace, (const unsigned char *)&parent, 1));
}

Status
XGetTransientForHint(Display *display, Window window, Window *parent)
{
	unsigned char *data;
	unsigned long items, after;
	Atom actual;
	int format, result;

	if (XGetWindowProperty(display, window, XA_WM_TRANSIENT_FOR, 0, 1,
	    False, XA_WINDOW, &actual, &format, &items, &after, &data) != Success) {
		return (0);
	}
	result = actual == XA_WINDOW && format == 32 && items == 1;
	if (result) {
		*parent = *(Window *)data;
	}
	free(data);
	return (result);
}

int
XSetCommand(Display *display, Window window, char **argv, int argc)
{
	char *data;
	size_t length, offset;
	int index, result;

	length = 0;
	for (index = 0; index < argc; index++) {
		if (strlen(argv[index]) + 1 > INT_MAX - length) {
			return (0);
		}
		length += strlen(argv[index]) + 1;
	}
	data = malloc(length != 0 ? length : 1);
	if (data == NULL) {
		return (0);
	}
	offset = 0;
	for (index = 0; index < argc; index++) {
		memcpy(data + offset, argv[index], strlen(argv[index]) + 1);
		offset += strlen(argv[index]) + 1;
	}
	result = XChangeProperty(display, window, XA_WM_COMMAND, XA_STRING,
	    8, PropModeReplace, (const unsigned char *)data, (int)length);
	free(data);
	return (result);
}

XSizeHints *
XAllocSizeHints(void)
{
	return (calloc(1, sizeof(XSizeHints)));
}

XWMHints *
XAllocWMHints(void)
{
	return (calloc(1, sizeof(XWMHints)));
}

XClassHint *
XAllocClassHint(void)
{
	return (calloc(1, sizeof(XClassHint)));
}

XStandardColormap *
XAllocStandardColormap(void)
{
	return (calloc(1, sizeof(XStandardColormap)));
}

void
XSetWMNormalHints(Display *display, Window window, XSizeHints *hints)
{
	long values[18];

	values[0] = hints->flags;
	values[1] = hints->x;
	values[2] = hints->y;
	values[3] = hints->width;
	values[4] = hints->height;
	values[5] = hints->min_width;
	values[6] = hints->min_height;
	values[7] = hints->max_width;
	values[8] = hints->max_height;
	values[9] = hints->width_inc;
	values[10] = hints->height_inc;
	values[11] = hints->min_aspect.x;
	values[12] = hints->min_aspect.y;
	values[13] = hints->max_aspect.x;
	values[14] = hints->max_aspect.y;
	values[15] = hints->base_width;
	values[16] = hints->base_height;
	values[17] = hints->win_gravity;
	(void)XChangeProperty(display, window, XA_WM_NORMAL_HINTS, XA_WM_SIZE_HINTS,
	    32, PropModeReplace, (const unsigned char *)values, 18);
}

Status
XGetWMNormalHints(Display *display, Window window, XSizeHints *hints,
    long *supplied)
{
	unsigned char *data;
	long *values;
	unsigned long count, after;
	Atom actual;
	int format;

	*supplied = 0;
	if (XGetWindowProperty(display, window, XA_WM_NORMAL_HINTS, 0, 18,
	    False, XA_WM_SIZE_HINTS, &actual, &format, &count, &after,
	    &data) != Success) {
		return (0);
	}
	if (actual != XA_WM_SIZE_HINTS || format != 32 || count < 15) {
		free(data);
		return (0);
	}
	values = (long *)data;
	memset(hints, 0, sizeof(*hints));
	hints->flags = values[0];
	hints->x = (int)values[1];
	hints->y = (int)values[2];
	hints->width = (int)values[3];
	hints->height = (int)values[4];
	hints->min_width = (int)values[5];
	hints->min_height = (int)values[6];
	hints->max_width = (int)values[7];
	hints->max_height = (int)values[8];
	hints->width_inc = (int)values[9];
	hints->height_inc = (int)values[10];
	hints->min_aspect.x = (int)values[11];
	hints->min_aspect.y = (int)values[12];
	hints->max_aspect.x = (int)values[13];
	hints->max_aspect.y = (int)values[14];
	*supplied = USPosition | USSize | PPosition | PSize | PMinSize |
	    PMaxSize | PResizeInc | PAspect;
	if (count >= 18) {
		hints->base_width = (int)values[15];
		hints->base_height = (int)values[16];
		hints->win_gravity = (int)values[17];
		*supplied |= PBaseSize | PWinGravity;
	}
	hints->flags &= *supplied;
	free(data);
	return (1);
}

int
XSetWMHints(Display *display, Window window, XWMHints *hints)
{
	long values[9];

	values[0] = hints->flags;
	values[1] = hints->input;
	values[2] = hints->initial_state;
	values[3] = (long)hints->icon_pixmap;
	values[4] = (long)hints->icon_window;
	values[5] = hints->icon_x;
	values[6] = hints->icon_y;
	values[7] = (long)hints->icon_mask;
	values[8] = (long)hints->window_group;
	return (XChangeProperty(display, window, XA_WM_HINTS, XA_WM_HINTS,
	    32, PropModeReplace, (const unsigned char *)values, 9));
}

XWMHints *
XGetWMHints(Display *display, Window window)
{
	XWMHints *hints;
	unsigned char *data;
	long *values;
	unsigned long count, after;
	Atom actual;
	int format;

	if (XGetWindowProperty(display, window, XA_WM_HINTS, 0, 9, False,
	    XA_WM_HINTS, &actual, &format, &count, &after, &data) != Success) {
		return (NULL);
	}
	if (actual != XA_WM_HINTS || format != 32 || count < 8) {
		free(data);
		return (NULL);
	}
	hints = calloc(1, sizeof(*hints));
	if (hints != NULL) {
		values = (long *)data;
		hints->flags = values[0];
		hints->input = values[1] != 0;
		hints->initial_state = (int)values[2];
		hints->icon_pixmap = (Pixmap)values[3];
		hints->icon_window = (Window)values[4];
		hints->icon_x = (int)values[5];
		hints->icon_y = (int)values[6];
		hints->icon_mask = (Pixmap)values[7];
		if (count >= 9) {
			hints->window_group = (XID)values[8];
		} else {
			hints->flags &= ~WindowGroupHint;
		}
	}
	free(data);
	return (hints);
}

int
XSetClassHint(Display *display, Window window, XClassHint *hint)
{
	char *data;
	size_t name, class_length;
	int result;

	name = hint->res_name != NULL ? strlen(hint->res_name) : 0;
	class_length = hint->res_class != NULL ? strlen(hint->res_class) : 0;
	if (name > INT_MAX - 2u || class_length > INT_MAX - 2u - name) {
		return (0);
	}
	data = calloc(1, name + class_length + 2);
	if (data == NULL) {
		return (0);
	}
	if (name != 0) {
		memcpy(data, hint->res_name, name);
	}
	if (class_length != 0) {
		memcpy(data + name + 1, hint->res_class, class_length);
	}
	result = XChangeProperty(display, window, XA_WM_CLASS, XA_STRING, 8,
	    PropModeReplace, (const unsigned char *)data,
	    (int)(name + class_length + 2));
	free(data);
	return (result);
}

Status
XGetClassHint(Display *display, Window window, XClassHint *hint)
{
	unsigned char *data, *separator, *end;
	unsigned long count, after;
	Atom actual;
	int format;

	hint->res_name = hint->res_class = NULL;
	if (XGetWindowProperty(display, window, XA_WM_CLASS, 0, 0x1fffffff,
	    False, XA_STRING, &actual, &format, &count, &after,
	    &data) != Success) {
		return (0);
	}
	separator = count != 0 ? memchr(data, 0, count) : NULL;
	end = separator != NULL ? memchr(separator + 1, 0,
	    count - (size_t)(separator + 1 - data)) : NULL;
	if (actual != XA_STRING || format != 8 || separator == NULL ||
	    end == NULL) {
		free(data);
		return (0);
	}
	hint->res_name = strdup((char *)data);
	hint->res_class = strdup((char *)separator + 1);
	free(data);
	if (hint->res_name == NULL || hint->res_class == NULL) {
		free(hint->res_name);
		free(hint->res_class);
		hint->res_name = hint->res_class = NULL;
		return (0);
	}
	return (1);
}

char *
XResourceManagerString(Display *display)
{
	unsigned char *data;
	unsigned long count, after;
	Atom actual;
	int format;

	free(display->xdefaults);
	display->xdefaults = NULL;
	if (XGetWindowProperty(display, DefaultRootWindow(display),
	    XA_RESOURCE_MANAGER, 0, 0x1fffffff, False, XA_STRING, &actual,
	    &format, &count, &after, &data) == Success) {
		if (actual == XA_STRING && format == 8) {
			display->xdefaults = (char *)data;
		} else {
			free(data);
		}
	}
	return (display->xdefaults);
}

char *
XScreenResourceString(Screen *screen)
{
	XTextProperty property;

	if (!XGetTextProperty(screen->display, screen->root, &property,
	    XInternAtom(screen->display, "SCREEN_RESOURCES", False))) {
		return (NULL);
	}
	if (property.format != 8 || property.encoding != XA_STRING) {
		free(property.value);
		return (NULL);
	}
	return ((char *)property.value);
}


Status
XGetRGBColormaps(Display *display, Window window, XStandardColormap **maps,
    int *count, Atom property)
{
	XStandardColormap *result;
	unsigned char *data;
	unsigned long *values, items, after;
	Atom type;
	size_t index, stride, number;
	int format;

	*maps = NULL;
	*count = 0;
	if (XGetWindowProperty(display, window, property, 0, 0x1fffffff, False,
	    XA_RGB_COLOR_MAP, &type, &format, &items, &after, &data) != Success) {
		return (0);
	}
	if (type != XA_RGB_COLOR_MAP || format != 32 || items == 0 ||
	    (items % 10 != 0 && items % 8 != 0)) {
		free(data);
		return (0);
	}
	stride = items % 10 == 0 ? 10 : 8;
	number = items / stride;
	if (number > INT_MAX) {
		free(data);
		return (0);
	}
	result = calloc(number, sizeof(*result));
	if (result == NULL) {
		free(data);
		return (0);
	}
	values = (unsigned long *)data;
	for (index = 0; index < number; index++) {
		result[index].colormap = values[index * stride];
		result[index].red_max = values[index * stride + 1];
		result[index].red_mult = values[index * stride + 2];
		result[index].green_max = values[index * stride + 3];
		result[index].green_mult = values[index * stride + 4];
		result[index].blue_max = values[index * stride + 5];
		result[index].blue_mult = values[index * stride + 6];
		result[index].base_pixel = values[index * stride + 7];
		if (stride == 10) {
			result[index].visualid = values[index * stride + 8];
			result[index].killid = values[index * stride + 9];
		}
	}
	free(data);
	*maps = result;
	*count = (int)number;
	return (1);
}

void
XSetRGBColormaps(Display *display, Window window, XStandardColormap *maps,
    int count, Atom property)
{
	unsigned long *values;
	int index;

	if (count < 0 || count > INT_MAX / 10 || (count != 0 && maps == NULL)) {
		return;
	}
	values = calloc(count != 0 ? (size_t)count * 10 : 1, sizeof(*values));
	if (values == NULL) {
		return;
	}
	for (index = 0; index < count; index++) {
		values[index * 10] = maps[index].colormap;
		values[index * 10 + 1] = maps[index].red_max;
		values[index * 10 + 2] = maps[index].red_mult;
		values[index * 10 + 3] = maps[index].green_max;
		values[index * 10 + 4] = maps[index].green_mult;
		values[index * 10 + 5] = maps[index].blue_max;
		values[index * 10 + 6] = maps[index].blue_mult;
		values[index * 10 + 7] = maps[index].base_pixel;
		values[index * 10 + 8] = maps[index].visualid;
		values[index * 10 + 9] = maps[index].killid;
	}
	(void)XChangeProperty(display, window, property, XA_RGB_COLOR_MAP, 32,
	    PropModeReplace, (const unsigned char *)values, count * 10);
	free(values);
}

void
XSetWMProperties(Display *display, Window window, XTextProperty *name,
    XTextProperty *icon, char **argv, int argc, XSizeHints *normal,
    XWMHints *wm, XClassHint *class)
{
	char hostname[256];
	XTextProperty machine;

	if (name != NULL) {
		XSetWMName(display, window, name);
	}
	if (icon != NULL) {
		XSetWMIconName(display, window, icon);
	}
	if (argv != NULL) {
		(void)XSetCommand(display, window, argv, argc);
	}
	if (normal != NULL) {
		XSetWMNormalHints(display, window, normal);
	}
	if (wm != NULL) {
		(void)XSetWMHints(display, window, wm);
	}
	if (class != NULL) {
		(void)XSetClassHint(display, window, class);
	}
	if (gethostname(hostname, sizeof(hostname)) == 0) {
		hostname[sizeof(hostname) - 1] = 0;
		machine.value = (unsigned char *)hostname;
		machine.encoding = XA_STRING;
		machine.format = 8;
		machine.nitems = strlen(hostname);
		XSetTextProperty(display, window, &machine, XA_WM_CLIENT_MACHINE);
	}
}
