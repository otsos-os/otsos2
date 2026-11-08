/* !DEFINES!

$define %func vector_request as function with args Display *display, Drawable
	drawable, GC gc, CARD8 opcode, const void *items, int count, size_t stride,
	int mode, int shape
$define %func XFillRectangles as function with args Display *display, Drawable
	drawable, GC gc, XRectangle *rectangles, int count
$define %func XDrawRectangles as function with args Display *display, Drawable
	drawable, GC gc, XRectangle *rectangles, int count
$define %func XDrawRectangle as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, unsigned width, unsigned height
$define %func XDrawPoints as function with args Display *display, Drawable
	drawable, GC gc, XPoint *points, int count, int mode
$define %func XDrawPoint as function with args Display *display, Drawable
	drawable, GC gc, int x, int y
$define %func XDrawLines as function with args Display *display, Drawable
	drawable, GC gc, XPoint *points, int count, int mode
$define %func XDrawSegments as function with args Display *display, Drawable
	drawable, GC gc, XSegment *segments, int count
$define %func XFillPolygon as function with args Display *display, Drawable
	drawable, GC gc, XPoint *points, int count, int shape, int mode
$define %func XDrawArcs as function with args Display *display, Drawable
	drawable, GC gc, XArc *arcs, int count
$define %func XFillArcs as function with args Display *display, Drawable
	drawable, GC gc, XArc *arcs, int count
$define %func arc_init as function with args XArc *arc, int x, int y, unsigned
	width, unsigned height, int angle1, int angle2
$define %func XDrawArc as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, unsigned width, unsigned height, int angle1,
	int angle2
$define %func XFillArc as function with args Display *display, Drawable
	drawable, GC gc, int x, int y, unsigned width, unsigned height, int angle1,
	int angle2
$define %func XClearArea as function with args Display *display, Window
	window, int x, int y, unsigned width, unsigned height, Bool exposures

*/

/* !SPACE!

$space %internal vector_request, arc_init
$space %export XFillRectangles, XDrawRectangles, XDrawRectangle, XDrawPoints,
	XDrawPoint, XDrawLines, XDrawSegments, XFillPolygon, XDrawArcs, XFillArcs,
	XDrawArc, XFillArc, XClearArea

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

_Static_assert(sizeof(XPoint) == sizeof(xPoint), "XPoint wire ABI");
_Static_assert(sizeof(XRectangle) == sizeof(xRectangle), "rectangle wire ABI");
_Static_assert(sizeof(XArc) == sizeof(xArc), "arc wire ABI");
_Static_assert(sizeof(XSegment) == sizeof(xSegment), "segment wire ABI");

static int
vector_request(Display *display, Drawable drawable, GC gc, CARD8 opcode,
    const void *items, int count, size_t stride, int mode, int shape)
{
	xPolyPointReq *request;
	xFillPolyReq *polygon;
	x4_xdrawable_t *resource;
	size_t length, header;

	if (count < 0 || (count != 0 && items == NULL) || gc == NULL ||
	    ((x4_gc_t *)gc)->owner != display) {
		return (0);
	}
	length = (size_t)count * stride;
	header = opcode == X_FillPoly ? sizeof(xFillPolyReq) : sizeof(*request);
	if (length > (size_t)display->max_request_size * 4 - header) {
		(void)x4XError((x4_display_t *)display, drawable, BadLength);
		return (0);
	}
	XLockDisplay(display);
	request = _XGetRequest(display, opcode, header);
	if (request == NULL) {
		XUnlockDisplay(display);
		return (0);
	}
	request->drawable = (CARD32)drawable;
	request->gc = (CARD32)gc->gid;
	request->length += (CARD16)(length / 4);
	if (opcode == X_FillPoly) {
		polygon = (xFillPolyReq *)request;
		polygon->coordMode = (BYTE)mode;
		polygon->shape = (BYTE)shape;
	} else if (opcode == X_PolyPoint || opcode == X_PolyLine) {
		request->coordMode = (BYTE)mode;
	}
	if (x4WireData(display, items, length) != 0) {
		XUnlockDisplay(display);
		return (0);
	}
	_XFlush(display);
	x4WireDrain(display);
	resource = x4FindDrawable((x4_display_t *)display, drawable);
	if (resource != NULL) {
		resource->dirty = 1;
	}
	XUnlockDisplay(display);
	return (1);
}

int
XFillRectangles(Display *display, Drawable drawable, GC gc,
    XRectangle *rectangles, int count)
{
	return (vector_request(display, drawable, gc, X_PolyFillRectangle,
	    rectangles, count, sizeof(*rectangles), 0, 0));
}

int
XDrawRectangles(Display *display, Drawable drawable, GC gc,
    XRectangle *rectangles, int count)
{
	return (vector_request(display, drawable, gc, X_PolyRectangle,
	    rectangles, count, sizeof(*rectangles), 0, 0));
}

int
XDrawRectangle(Display *display, Drawable drawable, GC gc, int x, int y,
    unsigned width, unsigned height)
{
	XRectangle rectangle;

	rectangle.x = (short)x;
	rectangle.y = (short)y;
	rectangle.width = (unsigned short)width;
	rectangle.height = (unsigned short)height;
	return (XDrawRectangles(display, drawable, gc, &rectangle, 1));
}

int
XDrawPoints(Display *display, Drawable drawable, GC gc, XPoint *points,
    int count, int mode)
{
	return (vector_request(display, drawable, gc, X_PolyPoint,
	    points, count, sizeof(*points), mode, 0));
}

int
XDrawPoint(Display *display, Drawable drawable, GC gc, int x, int y)
{
	XPoint point;

	point.x = (short)x;
	point.y = (short)y;
	return (XDrawPoints(display, drawable, gc, &point, 1, CoordModeOrigin));
}

int
XDrawLines(Display *display, Drawable drawable, GC gc, XPoint *points,
    int count, int mode)
{
	return (vector_request(display, drawable, gc, X_PolyLine,
	    points, count, sizeof(*points), mode, 0));
}

int
XDrawSegments(Display *display, Drawable drawable, GC gc, XSegment *segments,
    int count)
{
	return (vector_request(display, drawable, gc, X_PolySegment,
	    segments, count, sizeof(*segments), 0, 0));
}

int
XFillPolygon(Display *display, Drawable drawable, GC gc, XPoint *points,
    int count, int shape, int mode)
{
	return (vector_request(display, drawable, gc, X_FillPoly,
	    points, count, sizeof(*points), mode, shape));
}

int
XDrawArcs(Display *display, Drawable drawable, GC gc, XArc *arcs, int count)
{
	return (vector_request(display, drawable, gc, X_PolyArc,
	    arcs, count, sizeof(*arcs), 0, 0));
}

int
XFillArcs(Display *display, Drawable drawable, GC gc, XArc *arcs, int count)
{
	return (vector_request(display, drawable, gc, X_PolyFillArc,
	    arcs, count, sizeof(*arcs), 0, 0));
}

static void
arc_init(XArc *arc, int x, int y, unsigned width, unsigned height,
    int angle1, int angle2)
{
	arc->x = (short)x;
	arc->y = (short)y;
	arc->width = (unsigned short)width;
	arc->height = (unsigned short)height;
	arc->angle1 = (short)angle1;
	arc->angle2 = (short)angle2;
}

int
XDrawArc(Display *display, Drawable drawable, GC gc, int x, int y,
    unsigned width, unsigned height, int angle1, int angle2)
{
	XArc arc;

	arc_init(&arc, x, y, width, height, angle1, angle2);
	return (XDrawArcs(display, drawable, gc, &arc, 1));
}

int
XFillArc(Display *display, Drawable drawable, GC gc, int x, int y,
    unsigned width, unsigned height, int angle1, int angle2)
{
	XArc arc;

	arc_init(&arc, x, y, width, height, angle1, angle2);
	return (XFillArcs(display, drawable, gc, &arc, 1));
}

int
XClearArea(Display *display, Window window, int x, int y, unsigned width,
    unsigned height, Bool exposures)
{
	XGCValues values;
	XEvent event;
	x4_xdrawable_t *resource;
	GC gc;
	int result;

	XLockDisplay(display);
	resource = x4FindWindow((x4_display_t *)display, window);
	if (resource == NULL) {
		XUnlockDisplay(display);
		(void)x4XError((x4_display_t *)display, window, BadWindow);
		return (0);
	}
	x = (short)x;
	y = (short)y;
	width = width != 0 ? (unsigned short)width :
	    x >= 0 && (unsigned)x < resource->width ? resource->width - (unsigned)x :
	    resource->width;
	height = height != 0 ? (unsigned short)height :
	    y >= 0 && (unsigned)y < resource->height ? resource->height - (unsigned)y :
	    resource->height;
	values.foreground = resource->background;
	gc = XCreateGC(display, window, GCForeground, &values);
	result = gc != NULL ? XFillRectangle(display, window, gc, x, y,
	    width, height) : 0;
	if (gc != NULL) {
		(void)XFreeGC(display, gc);
	}
	if (result && exposures && (resource->mask & ExposureMask) != 0) {
		memset(&event, 0, sizeof(event));
		event.xexpose.type = Expose;
		event.xexpose.display = display;
		event.xexpose.window = window;
		event.xexpose.serial = display->request;
		event.xexpose.x = x;
		event.xexpose.y = y;
		event.xexpose.width = (int)width;
		event.xexpose.height = (int)height;
		(void)pthread_mutex_lock(&((x4_display_t *)display)->state);
		(void)x4QueueEvent((x4_display_t *)display, &event);
		(void)pthread_mutex_unlock(&((x4_display_t *)display)->state);
	}
	XUnlockDisplay(display);
	return (result);
}
