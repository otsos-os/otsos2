/* !DEFINES!

$define %func gc_transmit as function with args Display *display, GC gc,
	Drawable drawable, unsigned long mask, int create
$define %func XCreateGC as function with args Display *public, Drawable
	drawable, unsigned long mask, XGCValues *values
$define %func XChangeGC as function with args Display *public, GC value,
	unsigned long mask, XGCValues *values
$define %func XFreeGC as function with args Display *public, GC gc
$define %func XGetGCValues as function with args Display *public, GC value,
	unsigned long mask, XGCValues *values
$define %func XGContextFromGC as function with args GC gc
$define %func XSetClipOrigin as function with args Display *display, GC gc,
	int x, int y
$define %func XSetTSOrigin as function with args Display *display, GC gc, int
	x, int y
$define %func XSetClipRectangles as function with args Display *display, GC
	gc, int x, int y, XRectangle *rectangles, int count, int ordering
$define %func XSetRegion as function with args Display *display, GC gc, Region
	region
$define %func x4DrawableGC as function with args x4_display_t *display,
	Drawable drawable, GC value
$define %func XSetForeground as function with args Display *, GC, unsigned
	long
$define %func XSetBackground as function with args Display *, GC, unsigned
	long
$define %func XSetFunction as function with args Display *, GC, int
$define %func XSetPlaneMask as function with args Display *, GC, unsigned long
$define %func XSetArcMode as function with args Display *, GC, int
$define %func XSetFillRule as function with args Display *, GC, int
$define %func XSetFillStyle as function with args Display *, GC, int
$define %func XSetFont as function with args Display *, GC, Font
$define %func XSetGraphicsExposures as function with args Display *, GC, Bool
$define %func XSetSubwindowMode as function with args Display *, GC, int
$define %func XSetTile as function with args Display *, GC, Pixmap
$define %func XSetStipple as function with args Display *, GC, Pixmap
$define %func XSetClipMask as function with args Display *, GC, Pixmap

*/

/* !SPACE!

$space %internal gc_transmit, x4DrawableGC
$space %export XCreateGC, XChangeGC, XFreeGC, XGetGCValues, XGContextFromGC,
	XSetClipOrigin, XSetTSOrigin, XSetClipRectangles, XSetRegion, XSetForeground,
	XSetBackground, XSetFunction, XSetPlaneMask, XSetArcMode, XSetFillRule,
	XSetFillStyle, XSetFont, XSetGraphicsExposures, XSetSubwindowMode, XSetTile,
	XSetStipple, XSetClipMask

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
#include <X11/Xregion.h>

#include <stdlib.h>
#include <string.h>

#define X4_GC_MASK 0x7ffffful
#define GC_FIELDS(F) \
	F(GCFunction, function) F(GCPlaneMask, plane_mask) \
	F(GCForeground, foreground) F(GCBackground, background) \
	F(GCLineWidth, line_width) F(GCLineStyle, line_style) \
	F(GCCapStyle, cap_style) F(GCJoinStyle, join_style) \
	F(GCFillStyle, fill_style) F(GCFillRule, fill_rule) \
	F(GCTile, tile) F(GCStipple, stipple) \
	F(GCTileStipXOrigin, ts_x_origin) F(GCTileStipYOrigin, ts_y_origin) \
	F(GCFont, font) F(GCSubwindowMode, subwindow_mode) \
	F(GCGraphicsExposures, graphics_exposures) \
	F(GCClipXOrigin, clip_x_origin) F(GCClipYOrigin, clip_y_origin) \
	F(GCClipMask, clip_mask) F(GCDashOffset, dash_offset) \
	F(GCDashList, dashes) F(GCArcMode, arc_mode)

static int
gc_transmit(Display *display, GC gc, Drawable drawable, unsigned long mask,
    int create)
{
	xCreateGCReq *creation;
	xChangeGCReq *change;
	uint32_t packed[23];
	size_t count;

	count = 0;
#define PACK_FIELD(flag, member) \
	if (mask & flag) { packed[count++] = (uint32_t)gc->values.member; }
	GC_FIELDS(PACK_FIELD)
#undef PACK_FIELD
	if (create) {
		creation = _XGetRequest(display, X_CreateGC, sizeof(*creation));
		if (creation == NULL) {
			return (0);
		}
		creation->gc = (CARD32)gc->gid;
		creation->drawable = (CARD32)drawable;
		creation->mask = (CARD32)mask;
		creation->length += (CARD16)count;
	} else {
		change = _XGetRequest(display, X_ChangeGC, sizeof(*change));
		if (change == NULL) {
			return (0);
		}
		change->gc = (CARD32)gc->gid;
		change->mask = (CARD32)mask;
		change->length += (CARD16)count;
	}
	if (x4WireData(display, packed, count * sizeof(*packed)) != 0) {
		return (0);
	}
	_XFlush(display);
	x4WireDrain(display);
	return (1);
}

GC
XCreateGC(Display *public, Drawable drawable, unsigned long mask,
    XGCValues *values)
{
	x4_gc_t *gc;
	x4_display_t *display;
	x4_xdrawable_t *resource;
	_XExtension *extension;
	unsigned int depth;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	resource = x4FindDrawable(display, drawable);
	depth = drawable == display->screen.root ? 24 :
	    resource != NULL ? resource->depth : 0;
	if (depth == 0) {
		XUnlockDisplay(public);
		(void)x4XError(display, drawable, BadDrawable);
		return (NULL);
	}
	gc = calloc(1, sizeof(*gc));
	if (gc == NULL) {
		XUnlockDisplay(public);
		return (NULL);
	}
	gc->public.gid = _XAllocID(public);
	gc->owner = public;
	gc->depth = depth;
	gc->public.values.function = GXcopy;
	gc->public.values.plane_mask = AllPlanes;
	gc->public.values.background = 1;
	gc->public.values.cap_style = CapButt;
	gc->public.values.graphics_exposures = True;
	gc->public.values.dashes = 4;
	gc->public.values.arc_mode = ArcPieSlice;
	if (gc->public.gid == None ||
	    (mask != 0 && !XChangeGC(public, (GC)gc, mask, values)) ||
	    !gc_transmit(public, (GC)gc, drawable, mask, 1)) {
		free(gc);
		XUnlockDisplay(public);
		return (NULL);
	}
	gc->registered = 1;
	gc->next = display->gcs;
	display->gcs = gc;
	for (extension = public->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->create_GC != NULL) {
			(void)extension->create_GC(public, (GC)gc, &extension->codes);
		}
	}
	XUnlockDisplay(public);
	return ((GC)gc);
}

int
XChangeGC(Display *public, GC value, unsigned long mask, XGCValues *values)
{
	x4_gc_t *gc;
	XGCValues update;
	int result;

	gc = (x4_gc_t *)value;
	if (gc == NULL || gc->owner != public || (mask & ~X4_GC_MASK) != 0 ||
	    (mask != 0 && values == NULL)) {
		(void)x4XError((x4_display_t *)public, gc != NULL ?
		    gc->public.gid : 0, BadValue);
		return (0);
	}
	XLockDisplay(public);
	update = gc->public.values;
#define ASSIGN_FIELD(flag, member) \
	if (mask & flag) { update.member = values->member; }
	GC_FIELDS(ASSIGN_FIELD)
#undef ASSIGN_FIELD
	if (update.function < GXclear || update.function > GXset ||
	    update.line_width < 0 || update.line_width > 65535 ||
	    update.line_style < LineSolid || update.line_style > LineDoubleDash ||
	    update.cap_style < CapNotLast || update.cap_style > CapProjecting ||
	    update.join_style < JoinMiter || update.join_style > JoinBevel ||
	    update.fill_style < FillSolid || update.fill_style > FillOpaqueStippled ||
	    update.fill_rule < EvenOddRule || update.fill_rule > WindingRule ||
	    update.subwindow_mode < ClipByChildren ||
	    update.subwindow_mode > IncludeInferiors ||
	    update.arc_mode < ArcChord || update.arc_mode > ArcPieSlice) {
		XUnlockDisplay(public);
		(void)x4XError((x4_display_t *)public, value->gid, BadValue);
		return (0);
	}
	gc->public.values = update;
	result = !gc->registered || gc_transmit(public, value, 0, mask, 0);
	XUnlockDisplay(public);
	return (result);
}

int
XFreeGC(Display *public, GC gc)
{
	x4_display_t *display;
	x4_gc_t **link;
	xResourceReq *request;
	_XExtension *extension;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	for (link = &display->gcs; *link != NULL; link = &(*link)->next) {
		if ((GC)*link == gc) {
			break;
		}
	}
	if (*link == NULL) {
		XUnlockDisplay(public);
		(void)x4XError(display, 0, BadGC);
		return (0);
	}
	for (extension = public->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->free_GC != NULL) {
			(void)extension->free_GC(public, gc, &extension->codes);
		}
	}
	request = !display->dead ?
	    _XGetRequest(public, X_FreeGC, sizeof(*request)) : NULL;
	if (request != NULL) {
		request->id = (CARD32)gc->gid;
		_XFlush(public);
		x4WireDrain(public);
	}
	*link = (*link)->next;
	(void)_XFreeExtData(gc->ext_data);
	free(gc);
	XUnlockDisplay(public);
	return (1);
}

Status
XGetGCValues(Display *public, GC value, unsigned long mask, XGCValues *values)
{
	if (value == NULL || ((x4_gc_t *)value)->owner != public ||
	    values == NULL ||
	    (mask & ~(X4_GC_MASK & ~(GCClipMask | GCDashList))) != 0) {
		return (0);
	}
	XLockDisplay(public);
#define READ_FIELD(flag, member) \
	if (mask & flag) { values->member = value->values.member; }
	GC_FIELDS(READ_FIELD)
#undef READ_FIELD
	XUnlockDisplay(public);
	return (1);
}

GContext
XGContextFromGC(GC gc)
{
	return (gc->gid);
}

#define GC_SETTER(name, flag, member, type) \
int \
name(Display *display, GC gc, type input) \
{ \
	XGCValues values; \
	values.member = input; \
	return (XChangeGC(display, gc, flag, &values)); \
}

GC_SETTER(XSetForeground, GCForeground, foreground, unsigned long)
GC_SETTER(XSetBackground, GCBackground, background, unsigned long)
GC_SETTER(XSetFunction, GCFunction, function, int)
GC_SETTER(XSetPlaneMask, GCPlaneMask, plane_mask, unsigned long)
GC_SETTER(XSetArcMode, GCArcMode, arc_mode, int)
GC_SETTER(XSetFillRule, GCFillRule, fill_rule, int)
GC_SETTER(XSetFillStyle, GCFillStyle, fill_style, int)
GC_SETTER(XSetFont, GCFont, font, Font)
GC_SETTER(XSetGraphicsExposures, GCGraphicsExposures, graphics_exposures, Bool)
GC_SETTER(XSetSubwindowMode, GCSubwindowMode, subwindow_mode, int)
GC_SETTER(XSetTile, GCTile, tile, Pixmap)
GC_SETTER(XSetStipple, GCStipple, stipple, Pixmap)
GC_SETTER(XSetClipMask, GCClipMask, clip_mask, Pixmap)

int
XSetLineAttributes(Display *display, GC gc, unsigned int width, int line_style,
    int cap_style, int join_style)
{
	XGCValues values;

	values.line_width = (int)width;
	values.line_style = line_style;
	values.cap_style = cap_style;
	values.join_style = join_style;
	return (XChangeGC(display, gc, GCLineWidth | GCLineStyle | GCCapStyle |
	    GCJoinStyle, &values));
}

int
XSetClipOrigin(Display *display, GC gc, int x, int y)
{
	XGCValues values;

	values.clip_x_origin = x;
	values.clip_y_origin = y;
	return (XChangeGC(display, gc, GCClipXOrigin | GCClipYOrigin, &values));
}

int
XSetTSOrigin(Display *display, GC gc, int x, int y)
{
	XGCValues values;

	values.ts_x_origin = x;
	values.ts_y_origin = y;
	return (XChangeGC(display, gc, GCTileStipXOrigin | GCTileStipYOrigin,
	    &values));
}

int
XSetClipRectangles(Display *display, GC gc, int x, int y,
    XRectangle *rectangles, int count, int ordering)
{
	xSetClipRectanglesReq *request;
	size_t length;

	if (count < 0 || (count != 0 && rectangles == NULL) ||
	    ordering < Unsorted || ordering > YXBanded) {
		return (0);
	}
	length = (size_t)count * sizeof(*rectangles);
	if (length > (size_t)display->max_request_size * 4 - sizeof(*request)) {
		(void)x4XError((x4_display_t *)display, gc->gid, BadLength);
		return (0);
	}
	XLockDisplay(display);
	request = _XGetRequest(display, X_SetClipRectangles, sizeof(*request));
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->gc = (CARD32)gc->gid;
	request->ordering = (CARD8)ordering;
	request->xOrigin = (INT16)x;
	request->yOrigin = (INT16)y;
	request->length += (CARD16)(length / 4);
	if (x4WireData(display, rectangles, length) != 0) {
		XUnlockDisplay(display);
		return (0);
	}
	_XFlush(display);
	x4WireDrain(display);
	gc->rects = True;
	gc->values.clip_x_origin = x;
	gc->values.clip_y_origin = y;
	gc->values.clip_mask = None;
	XUnlockDisplay(display);
	return (1);
}

int
XSetRegion(Display *display, GC gc, Region region)
{
	XRectangle *rectangles;
	long index;
	int result;

	if (region->numRects > INT32_MAX) {
		return (0);
	}
	rectangles = calloc(region->numRects != 0 ? (size_t)region->numRects : 1,
	    sizeof(*rectangles));
	if (rectangles == NULL) {
		return (0);
	}
	for (index = 0; index < region->numRects; index++) {
		rectangles[index].x = region->rects[index].x1;
		rectangles[index].y = region->rects[index].y1;
		rectangles[index].width = (unsigned short)(region->rects[index].x2 -
		    region->rects[index].x1);
		rectangles[index].height = (unsigned short)(region->rects[index].y2 -
		    region->rects[index].y1);
	}
	result = XSetClipRectangles(display, gc, 0, 0, rectangles,
	    (int)region->numRects, YXBanded);
	free(rectangles);
	return (result);
}

int
x4DrawableGC(x4_display_t *display, Drawable drawable, GC value)
{
	x4_gc_t *gc;
	x4_xdrawable_t *resource;
	unsigned int depth;

	gc = (x4_gc_t *)value;
	if (gc == NULL || gc->owner != &display->public) {
		(void)x4XError(display, drawable, BadGC);
		return (0);
	}
	resource = x4FindDrawable(display, drawable);
	depth = resource != NULL && !resource->destroyed ? resource->depth : 0;
	if (depth == 0 || depth != gc->depth) {
		(void)x4XError(display, drawable, depth == 0 ? BadDrawable : BadMatch);
		return (0);
	}
	if (value->values.function != GXcopy ||
	    (value->values.plane_mask & ((1ul << depth) - 1)) !=
	    ((1ul << depth) - 1) || value->rects || value->values.clip_mask != None) {
		(void)x4XError(display, drawable, BadImplementation);
		return (0);
	}
	return (1);
}
