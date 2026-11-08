/* !DEFINES!

$define %func copy_events as procedure with args x4_display_t *, Drawable,
	const x4_copy_result_t *, unsigned long, int
$define %func copy_drawable as function with args Display *, Drawable,
	Drawable, GC, int, int, unsigned int, unsigned int, int, int,
	unsigned long, int
$define %func XCopyArea as function with args Display *, Drawable, Drawable,
	GC, int, int, unsigned int, unsigned int, int, int
$define %func XCopyPlane as function with args Display *, Drawable, Drawable,
	GC, int, int, unsigned int, unsigned int, int, int, unsigned long

*/

/* !SPACE!

$space %internal copy_events, copy_drawable
$space %export XCopyArea, XCopyPlane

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
#include <string.h>

static void
copy_events(x4_display_t *display, Drawable destination,
    const x4_copy_result_t *copy, unsigned long serial, int opcode)
{
	XEvent event;
	x4_copy_result_t missing[4];
	int64_t left, top, right, bottom, copied_right, copied_bottom;
	unsigned int count, index;

	count = 0;
	left = copy->requested_x;
	top = copy->requested_y;
	right = left + copy->requested_width;
	bottom = top + copy->requested_height;
	copied_right = (int64_t)copy->x + copy->width;
	copied_bottom = (int64_t)copy->y + copy->height;
	memset(missing, 0, sizeof(missing));
	if (copy->requested_width != 0 && copy->requested_height != 0) {
		if (copy->width == 0 || copy->height == 0) {
			missing[0].x = copy->requested_x;
			missing[0].y = copy->requested_y;
			missing[0].width = copy->requested_width;
			missing[0].height = copy->requested_height;
			count = 1;
		} else {
			if (copy->y > top) {
				missing[count].x = (int32_t)left;
				missing[count].y = (int32_t)top;
				missing[count].width = copy->requested_width;
				missing[count++].height = (uint32_t)(copy->y - top);
			}
			if (copied_bottom < bottom) {
				missing[count].x = (int32_t)left;
				missing[count].y = (int32_t)copied_bottom;
				missing[count].width = copy->requested_width;
				missing[count++].height =
				    (uint32_t)(bottom - copied_bottom);
			}
			if (copy->x > left) {
				missing[count].x = (int32_t)left;
				missing[count].y = copy->y;
				missing[count].width = (uint32_t)(copy->x - left);
				missing[count++].height = copy->height;
			}
			if (copied_right < right) {
				missing[count].x = (int32_t)copied_right;
				missing[count].y = copy->y;
				missing[count].width = (uint32_t)(right - copied_right);
				missing[count++].height = copy->height;
			}
		}
	}
	(void)pthread_mutex_lock(&display->state);
	if (count == 0) {
		memset(&event, 0, sizeof(event));
		event.type = NoExpose;
		event.xnoexpose.display = &display->public;
		event.xnoexpose.drawable = destination;
		event.xnoexpose.serial = serial;
		event.xnoexpose.major_code = opcode;
		(void)x4QueueEvent(display, &event);
	}
	for (index = 0; index < count; index++) {
		memset(&event, 0, sizeof(event));
		event.type = GraphicsExpose;
		event.xgraphicsexpose.display = &display->public;
		event.xgraphicsexpose.drawable = destination;
		event.xgraphicsexpose.serial = serial;
		event.xgraphicsexpose.major_code = opcode;
		event.xgraphicsexpose.x = missing[index].x;
		event.xgraphicsexpose.y = missing[index].y;
		event.xgraphicsexpose.width = (int)missing[index].width;
		event.xgraphicsexpose.height = (int)missing[index].height;
		event.xgraphicsexpose.count = (int)(count - index - 1);
		(void)x4QueueEvent(display, &event);
	}
	(void)pthread_mutex_unlock(&display->state);
}

static int
copy_drawable(Display *public, Drawable source, Drawable destination,
    GC value, int source_x, int source_y, unsigned int width,
    unsigned int height, int destination_x, int destination_y,
    unsigned long plane, int plane_copy)
{
	x4_packet_t reply;
	x4_copy_t request;
	x4_copy_result_t copied;
	x4_display_t *display;
	x4_xdrawable_t *src, *dst;
	x4_gc_t *gc;
	unsigned int source_depth;
	int result;

	display = (x4_display_t *)public;
	gc = (x4_gc_t *)value;
	XLockDisplay(public);
	if (!x4DrawableGC(display, destination, value)) {
		XUnlockDisplay(public);
		return (0);
	}
	(void)pthread_mutex_lock(&display->state);
	src = x4FindDrawable(display, source);
	dst = x4FindDrawable(display, destination);
	source_depth = src != NULL && !src->destroyed ? src->depth : 0;
	(void)pthread_mutex_unlock(&display->state);
	if (source_depth == 0 || dst == NULL ||
	    (!plane_copy && source_depth != gc->depth) ||
	    (plane_copy && (plane == 0 || plane > UINT32_MAX ||
	    (plane & (plane - 1)) != 0 || plane >= (1ul << source_depth)))) {
		XUnlockDisplay(public);
		(void)x4XError(display, source,
		    source_depth == 0 ? BadDrawable : BadMatch);
		return (0);
	}
	memset(&request, 0, sizeof(request));
	request.source = (uint32_t)source;
	request.width = (unsigned short)width;
	request.height = (unsigned short)height;
	request.source_x = (short)source_x;
	request.source_y = (short)source_y;
	request.destination_x = (short)destination_x;
	request.destination_y = (short)destination_y;
	request.plane = (uint32_t)plane;
	request.foreground = (uint32_t)gc->public.values.foreground;
	request.background = (uint32_t)gc->public.values.background;
	result = x4Rpc(display, plane_copy ? X4_OP_COPY_PLANE : X4_OP_COPY_AREA,
	    (uint32_t)destination, &request, sizeof(request), &reply);
	if (result == 0 &&
	    reply.length != X4_PACKET_HEADER + sizeof(copied)) {
		result = -1;
	}
	if (result == 0) {
		memcpy(&copied, reply.data, sizeof(copied));
		(void)pthread_mutex_lock(&display->state);
		dst = x4FindDrawable(display, destination);
		if (dst != NULL && copied.width != 0 && copied.height != 0) {
			dst->dirty = 1;
		}
		(void)pthread_mutex_unlock(&display->state);
		if (gc->public.values.graphics_exposures) {
			copy_events(display, destination, &copied, reply.serial,
			    plane_copy ? 63 : 62);
		}
	}
	XUnlockDisplay(public);
	return (result == 0);
}

int
XCopyArea(Display *public, Drawable source, Drawable destination, GC gc,
    int source_x, int source_y, unsigned int width, unsigned int height,
    int destination_x, int destination_y)
{
	return (copy_drawable(public, source, destination, gc, source_x,
	    source_y, width, height, destination_x, destination_y, 0, 0));
}

int
XCopyPlane(Display *public, Drawable source, Drawable destination, GC gc,
    int source_x, int source_y, unsigned int width, unsigned int height,
    int destination_x, int destination_y, unsigned long plane)
{
	return (copy_drawable(public, source, destination, gc, source_x,
	    source_y, width, height, destination_x, destination_y, plane, 1));
}
