/* !DEFINES!

$define %func integer_compare as function with args const void *left, const
	void *right
$define %func region_contains as function with args Region region, int x, int
	y
$define %func region_append as function with args Region region, int x1, int
	y1, int x2, int y2
$define %func region_extents as function with args Region region
$define %func region_operation as function with args Region left, Region
	right, Region destination, int operation
$define %func XCreateRegion as function with args void
$define %func XDestroyRegion as function with args Region region
$define %func XUnionRegion as function with args Region left, Region right,
	Region destination
$define %func XIntersectRegion as function with args Region left, Region
	right, Region destination
$define %func XSubtractRegion as function with args Region left, Region right,
	Region destination
$define %func XXorRegion as function with args Region left, Region right,
	Region destination
$define %func XUnionRectWithRegion as function with args XRectangle
	*rectangle, Region source, Region destination
$define %func XEmptyRegion as function with args Region region
$define %func XEqualRegion as function with args Region left, Region right
$define %func XPointInRegion as function with args Region region, int x, int y
$define %func XRectInRegion as function with args Region region, int x, int y,
	unsigned width, unsigned height
$define %func XClipBox as function with args Region region, XRectangle
	*rectangle
$define %func XOffsetRegion as function with args Region region, int dx, int
	dy
$define %func XShrinkRegion as function with args Region region, int dx, int
	dy

*/

/* !SPACE!

$space %internal integer_compare, region_contains, region_append,
	region_extents, region_operation
$space %export XCreateRegion, XDestroyRegion, XUnionRegion, XIntersectRegion,
	XSubtractRegion, XXorRegion, XUnionRectWithRegion, XEmptyRegion,
	XEqualRegion, XPointInRegion, XRectInRegion, XClipBox, XOffsetRegion,
	XShrinkRegion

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

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int
integer_compare(const void *left, const void *right)
{
	int a, b;

	a = *(const int *)left;
	b = *(const int *)right;
	return ((a > b) - (a < b));
}

static int
region_contains(Region region, int x, int y)
{
	long index;
	BOX *box;

	for (index = 0; index < region->numRects; index++) {
		box = &region->rects[index];
		if (x >= box->x1 && x < box->x2 && y >= box->y1 && y < box->y2) {
			return (1);
		}
	}
	return (0);
}

static int
region_append(Region region, int x1, int y1, int x2, int y2)
{
	BOX *grown, *box;
	long capacity;

	if (x1 >= x2 || y1 >= y2) {
		return (1);
	}
	if (region->numRects == region->size) {
		if (region->size > LONG_MAX / 2 ||
		    (unsigned long)region->size > SIZE_MAX / (2 * sizeof(BOX))) {
			return (0);
		}
		capacity = region->size != 0 ? region->size * 2 : 16;
		grown = realloc(region->rects, (size_t)capacity * sizeof(*grown));
		if (grown == NULL) {
			return (0);
		}
		region->rects = grown;
		region->size = capacity;
	}
	box = &region->rects[region->numRects++];
	box->x1 = (short)x1;
	box->x2 = (short)x2;
	box->y1 = (short)y1;
	box->y2 = (short)y2;
	return (1);
}

static void
region_extents(Region region)
{
	BOX *box;
	long index;

	memset(&region->extents, 0, sizeof(region->extents));
	if (region->numRects == 0) {
		return;
	}
	region->extents = region->rects[0];
	for (index = 1; index < region->numRects; index++) {
		box = &region->rects[index];
		if (box->x1 < region->extents.x1) {
			region->extents.x1 = box->x1;
		}
		if (box->x2 > region->extents.x2) {
			region->extents.x2 = box->x2;
		}
		if (box->y1 < region->extents.y1) {
			region->extents.y1 = box->y1;
		}
		if (box->y2 > region->extents.y2) {
			region->extents.y2 = box->y2;
		}
	}
}

static int
region_operation(Region left, Region right, Region destination, int operation)
{
	struct _XRegion output;
	Region inputs[2];
	int *xs, *ys;
	BOX *box;
	size_t total, nx, ny, i, j, input, unique;
	long rect, band, previous, previous_count, current_count;
	int inside_left, inside_right, inside, start, same, y1, y2;

	memset(&output, 0, sizeof(output));
	inputs[0] = left;
	inputs[1] = right;
	total = (size_t)left->numRects + (size_t)right->numRects;
	if (total > SIZE_MAX / (2 * sizeof(int))) {
		return (0);
	}
	xs = malloc((total != 0 ? total * 2 : 1) * sizeof(*xs));
	ys = malloc((total != 0 ? total * 2 : 1) * sizeof(*ys));
	if (xs == NULL || ys == NULL) {
		free(xs);
		free(ys);
		return (0);
	}
	ny = 0;
	for (input = 0; input < 2; input++) {
		for (rect = 0; rect < inputs[input]->numRects; rect++) {
			box = &inputs[input]->rects[rect];
			ys[ny++] = box->y1;
			ys[ny++] = box->y2;
		}
	}
	qsort(ys, ny, sizeof(*ys), integer_compare);
	unique = 0;
	for (i = 0; i < ny; i++) {
		if (unique == 0 || ys[i] != ys[unique - 1]) {
			ys[unique++] = ys[i];
		}
	}
	ny = unique;
	previous = previous_count = 0;
	for (i = 1; i < ny; i++) {
		y1 = ys[i - 1];
		y2 = ys[i];
		nx = 0;
		for (input = 0; input < 2; input++) {
			for (rect = 0; rect < inputs[input]->numRects; rect++) {
				box = &inputs[input]->rects[rect];
				if (box->y1 <= y1 && box->y2 >= y2) {
					xs[nx++] = box->x1;
					xs[nx++] = box->x2;
				}
			}
		}
		qsort(xs, nx, sizeof(*xs), integer_compare);
		unique = 0;
		for (j = 0; j < nx; j++) {
			if (unique == 0 || xs[j] != xs[unique - 1]) {
				xs[unique++] = xs[j];
			}
		}
		nx = unique;
		band = output.numRects;
		start = INT_MIN;
		for (j = 1; j < nx; j++) {
			inside_left = region_contains(left, xs[j - 1], y1);
			inside_right = region_contains(right, xs[j - 1], y1);
			inside = operation == 0 ? inside_left || inside_right :
			    operation == 1 ? inside_left && inside_right :
			    operation == 2 ? inside_left && !inside_right :
			    inside_left != inside_right;
			if (inside && start == INT_MIN) {
				start = xs[j - 1];
			}
			if (!inside && start != INT_MIN) {
				if (!region_append(&output, start, y1, xs[j - 1], y2)) {
					goto failed;
				}
				start = INT_MIN;
			}
		}
		if (start != INT_MIN &&
		    !region_append(&output, start, y1, xs[nx - 1], y2)) {
			goto failed;
		}
		current_count = output.numRects - band;
		same = current_count != 0 && current_count == previous_count;
		for (rect = 0; same && rect < current_count; rect++) {
			same = output.rects[previous + rect].x1 ==
			    output.rects[band + rect].x1 &&
			    output.rects[previous + rect].x2 ==
			    output.rects[band + rect].x2 &&
			    output.rects[previous + rect].y2 == y1;
		}
		if (same) {
			for (rect = 0; rect < current_count; rect++) {
				output.rects[previous + rect].y2 = (short)y2;
			}
			output.numRects = band;
		} else {
			previous = band;
			previous_count = current_count;
		}
	}
	free(xs);
	free(ys);
	region_extents(&output);
	free(destination->rects);
	*destination = output;
	return (1);

failed:
	free(xs);
	free(ys);
	free(output.rects);
	return (0);
}

Region
XCreateRegion(void)
{
	return (calloc(1, sizeof(struct _XRegion)));
}

int
XDestroyRegion(Region region)
{
	free(region->rects);
	free(region);
	return (1);
}

int
XUnionRegion(Region left, Region right, Region destination)
{
	return (region_operation(left, right, destination, 0));
}

int
XIntersectRegion(Region left, Region right, Region destination)
{
	return (region_operation(left, right, destination, 1));
}

int
XSubtractRegion(Region left, Region right, Region destination)
{
	return (region_operation(left, right, destination, 2));
}

int
XXorRegion(Region left, Region right, Region destination)
{
	return (region_operation(left, right, destination, 3));
}

int
XUnionRectWithRegion(XRectangle *rectangle, Region source, Region destination)
{
	struct _XRegion temporary;
	BOX box;
	int x2, y2;

	memset(&temporary, 0, sizeof(temporary));
	x2 = rectangle->x + rectangle->width;
	y2 = rectangle->y + rectangle->height;
	box.x1 = rectangle->x;
	box.y1 = rectangle->y;
	box.x2 = (short)(x2 > SHRT_MAX ? SHRT_MAX : x2);
	box.y2 = (short)(y2 > SHRT_MAX ? SHRT_MAX : y2);
	temporary.rects = &box;
	temporary.numRects = box.x1 < box.x2 && box.y1 < box.y2 ? 1 : 0;
	return (XUnionRegion(source, &temporary, destination));
}

int
XEmptyRegion(Region region)
{
	return (region->numRects == 0);
}

int
XEqualRegion(Region left, Region right)
{
	return (left->numRects == right->numRects &&
	    (left->numRects == 0 || memcmp(left->rects, right->rects,
	    (size_t)left->numRects * sizeof(BOX)) == 0));
}

int
XPointInRegion(Region region, int x, int y)
{
	return (region_contains(region, x, y));
}

int
XRectInRegion(Region region, int x, int y, unsigned width, unsigned height)
{
	BOX *box;
	long index;
	int64_t left, top, right, bottom;
	uint64_t area;

	area = 0;
	for (index = 0; index < region->numRects; index++) {
		box = &region->rects[index];
		left = x > box->x1 ? x : box->x1;
		top = y > box->y1 ? y : box->y1;
		right = (int64_t)x + width < box->x2 ?
		    (int64_t)x + width : box->x2;
		bottom = (int64_t)y + height < box->y2 ?
		    (int64_t)y + height : box->y2;
		if (left < right && top < bottom) {
			area += (uint64_t)(right - left) * (uint64_t)(bottom - top);
		}
	}
	return (area == 0 ? RectangleOut :
	    area == (uint64_t)width * height ? RectangleIn : RectanglePart);
}

int
XClipBox(Region region, XRectangle *rectangle)
{
	rectangle->x = region->extents.x1;
	rectangle->y = region->extents.y1;
	rectangle->width = (unsigned short)(region->extents.x2 - region->extents.x1);
	rectangle->height = (unsigned short)(region->extents.y2 - region->extents.y1);
	return (1);
}

int
XOffsetRegion(Region region, int dx, int dy)
{
	BOX *box;
	long index;
	int64_t x1, x2, y1, y2;

	for (index = 0; index < region->numRects; index++) {
		box = &region->rects[index];
		x1 = (int64_t)box->x1 + dx;
		x2 = (int64_t)box->x2 + dx;
		y1 = (int64_t)box->y1 + dy;
		y2 = (int64_t)box->y2 + dy;
		box->x1 = (short)(x1 < SHRT_MIN ? SHRT_MIN :
		    x1 > SHRT_MAX ? SHRT_MAX : x1);
		box->x2 = (short)(x2 < SHRT_MIN ? SHRT_MIN :
		    x2 > SHRT_MAX ? SHRT_MAX : x2);
		box->y1 = (short)(y1 < SHRT_MIN ? SHRT_MIN :
		    y1 > SHRT_MAX ? SHRT_MAX : y1);
		box->y2 = (short)(y2 < SHRT_MIN ? SHRT_MIN :
		    y2 > SHRT_MAX ? SHRT_MAX : y2);
	}
	/* Canonicalize after clipping shifted coordinates to the Region ABI. */
	return (XUnionRegion(region, region, region));
}

int
XShrinkRegion(Region region, int dx, int dy)
{
	struct _XRegion copy;
	Region shifted;
	unsigned int radius, covered, step, needed;
	int axis, amount, result, operation;

	shifted = XCreateRegion();
	if (shifted == NULL) {
		return (0);
	}
	memset(&copy, 0, sizeof(copy));
	if (!XUnionRegion(region, region, &copy)) {
		XDestroyRegion(shifted);
		return (0);
	}
	result = 1;
	for (axis = 0; axis < 2 && result; axis++) {
		amount = axis == 0 ? dx : dy;
		radius = (unsigned int)(amount < 0 ? -(int64_t)amount : amount);
		if (radius > 65535) {
			/* Erosion beyond the entire coordinate domain is empty. */
			if (amount > 0) {
				copy.numRects = 0;
				continue;
			}
			radius = 65535;
		}
		operation = amount >= 0 ? 1 : 0;
		covered = 0;
		needed = radius * 2;
		while (covered < needed && result) {
			step = covered + 1;
			if (step > needed - covered) {
				step = needed - covered;
			}
			result = XUnionRegion(&copy, &copy, shifted);
			if (result) {
				result = XOffsetRegion(shifted, axis == 0 ? (int)step : 0,
				    axis == 1 ? (int)step : 0);
			}
			if (result) {
				result = region_operation(&copy, shifted, &copy, operation);
			}
			covered += step;
		}
		if (result) {
			result = XOffsetRegion(&copy, axis == 0 ? -(int)radius : 0,
			    axis == 1 ? -(int)radius : 0);
		}
	}
	if (result) {
		free(region->rects);
		*region = copy;
	} else {
		free(copy.rects);
	}
	XDestroyRegion(shifted);
	return (result);
}
