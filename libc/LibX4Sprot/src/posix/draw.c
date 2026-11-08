/* !DEFINES!

$define %func XFillRectangle as function with args Display *, Drawable, GC,
	int, int, unsigned int, unsigned int
$define %func XDrawLine as function with args Display *, Drawable, GC, int,
	int, int, int
$define %func XClearWindow as function with args Display *, Window

*/

/* !SPACE!

$space %export XFillRectangle
$space %export XDrawLine
$space %export XClearWindow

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

int
XFillRectangle(Display *public, Drawable drawable, GC value, int x, int y,
    unsigned int width, unsigned int height)
{
	XRectangle rectangle;

	rectangle.x = (short)x;
	rectangle.y = (short)y;
	rectangle.width = (unsigned short)width;
	rectangle.height = (unsigned short)height;
	return (XFillRectangles(public, drawable, value, &rectangle, 1));
}

int
XDrawLine(Display *public, Drawable drawable, GC value, int x1, int y1,
    int x2, int y2)
{
	XPoint points[2];

	points[0].x = (short)x1;
	points[0].y = (short)y1;
	points[1].x = (short)x2;
	points[1].y = (short)y2;
	return (XDrawLines(public, drawable, value, points, 2, CoordModeOrigin));
}


int
XClearWindow(Display *public, Window id)
{
	return (XClearArea(public, id, 0, 0, 0, 0, False));
}
