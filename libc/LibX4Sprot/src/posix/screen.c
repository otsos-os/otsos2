/* !DEFINES!

$define %func XDefaultScreen as function with args Display *display
$define %func XScreenCount as function with args Display *display
$define %func XRootWindow as function with args Display *display, int screen
$define %func XDefaultRootWindow as function with args Display *display
$define %func XDefaultVisual as function with args Display *display, int screen
$define %func XDefaultGC as function with args Display *display, int screen
$define %func XDefaultDepth as function with args Display *display, int screen
$define %func XDefaultColormap as function with args Display *display, int
	screen
$define %func XBlackPixel as function with args Display *display, int screen
$define %func XWhitePixel as function with args Display *display, int screen
$define %func XDisplayWidth as function with args Display *display, int screen
$define %func XDisplayHeight as function with args Display *display, int screen
$define %func XDisplayWidthMM as function with args Display *display, int screen
$define %func XDisplayHeightMM as function with args Display *display, int
	screen
$define %func XScreenOfDisplay as function with args Display *display, int
	screen
$define %func XDefaultScreenOfDisplay as function with args Display *display
$define %func XDisplayOfScreen as function with args Screen *screen
$define %func XRootWindowOfScreen as function with args Screen *screen
$define %func XDefaultVisualOfScreen as function with args Screen *screen
$define %func XDefaultGCOfScreen as function with args Screen *screen
$define %func XDefaultDepthOfScreen as function with args Screen *screen
$define %func XDefaultColormapOfScreen as function with args Screen *screen
$define %func XBlackPixelOfScreen as function with args Screen *screen
$define %func XWhitePixelOfScreen as function with args Screen *screen
$define %func XWidthOfScreen as function with args Screen *screen
$define %func XHeightOfScreen as function with args Screen *screen
$define %func XWidthMMOfScreen as function with args Screen *screen
$define %func XHeightMMOfScreen as function with args Screen *screen
$define %func XVisualIDFromVisual as function with args Visual *visual
$define %func XDisplayString as function with args Display *display
$define %func XServerVendor as function with args Display *display
$define %func XVendorRelease as function with args Display *display
$define %func XProtocolVersion as function with args Display *display
$define %func XProtocolRevision as function with args Display *display
$define %func XImageByteOrder as function with args Display *display
$define %func XBitmapBitOrder as function with args Display *display
$define %func XBitmapUnit as function with args Display *display
$define %func XBitmapPad as function with args Display *display
$define %func XMaxRequestSize as function with args Display *display
$define %func XNextRequest as function with args Display *display
$define %func XLastKnownRequestProcessed as function with args Display *display

*/

/* !SPACE!

$space %export XDefaultScreen
$space %export XScreenCount
$space %export XRootWindow
$space %export XDefaultRootWindow
$space %export XDefaultVisual
$space %export XDefaultGC
$space %export XDefaultDepth
$space %export XDefaultColormap
$space %export XBlackPixel
$space %export XWhitePixel
$space %export XDisplayWidth
$space %export XDisplayHeight
$space %export XDisplayWidthMM
$space %export XDisplayHeightMM
$space %export XScreenOfDisplay
$space %export XDefaultScreenOfDisplay
$space %export XDisplayOfScreen
$space %export XRootWindowOfScreen
$space %export XDefaultVisualOfScreen
$space %export XDefaultGCOfScreen
$space %export XDefaultDepthOfScreen
$space %export XDefaultColormapOfScreen
$space %export XBlackPixelOfScreen
$space %export XWhitePixelOfScreen
$space %export XWidthOfScreen
$space %export XHeightOfScreen
$space %export XWidthMMOfScreen
$space %export XHeightMMOfScreen
$space %export XVisualIDFromVisual
$space %export XDisplayString
$space %export XServerVendor
$space %export XVendorRelease
$space %export XProtocolVersion
$space %export XProtocolRevision
$space %export XImageByteOrder
$space %export XBitmapBitOrder
$space %export XBitmapUnit
$space %export XBitmapPad
$space %export XMaxRequestSize
$space %export XNextRequest
$space %export XLastKnownRequestProcessed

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

int
XDefaultScreen(Display *display)
{
	return (display->default_screen);
}

int
XScreenCount(Display *display)
{
	return (display->nscreens);
}

Window
XRootWindow(Display *display, int screen)
{
	return (display->screens[screen].root);
}

Window
XDefaultRootWindow(Display *display)
{
	return (display->screens[display->default_screen].root);
}

Visual *
XDefaultVisual(Display *display, int screen)
{
	return (display->screens[screen].root_visual);
}

GC
XDefaultGC(Display *display, int screen)
{
	return (display->screens[screen].default_gc);
}

int
XDefaultDepth(Display *display, int screen)
{
	return (display->screens[screen].root_depth);
}

Colormap
XDefaultColormap(Display *display, int screen)
{
	return (display->screens[screen].cmap);
}

unsigned long
XBlackPixel(Display *display, int screen)
{
	return (display->screens[screen].black_pixel);
}

unsigned long
XWhitePixel(Display *display, int screen)
{
	return (display->screens[screen].white_pixel);
}

int
XDisplayWidth(Display *display, int screen)
{
	return (display->screens[screen].width);
}

int
XDisplayHeight(Display *display, int screen)
{
	return (display->screens[screen].height);
}

int
XDisplayWidthMM(Display *display, int screen)
{
	return (display->screens[screen].mwidth);
}

int
XDisplayHeightMM(Display *display, int screen)
{
	return (display->screens[screen].mheight);
}

Screen *
XScreenOfDisplay(Display *display, int screen)
{
	return (&display->screens[screen]);
}

Screen *
XDefaultScreenOfDisplay(Display *display)
{
	return (&display->screens[display->default_screen]);
}

Display *
XDisplayOfScreen(Screen *screen)
{
	return (screen->display);
}

Window
XRootWindowOfScreen(Screen *screen)
{
	return (screen->root);
}

Visual *
XDefaultVisualOfScreen(Screen *screen)
{
	return (screen->root_visual);
}

GC
XDefaultGCOfScreen(Screen *screen)
{
	return (screen->default_gc);
}

int
XDefaultDepthOfScreen(Screen *screen)
{
	return (screen->root_depth);
}

Colormap
XDefaultColormapOfScreen(Screen *screen)
{
	return (screen->cmap);
}

unsigned long
XBlackPixelOfScreen(Screen *screen)
{
	return (screen->black_pixel);
}

unsigned long
XWhitePixelOfScreen(Screen *screen)
{
	return (screen->white_pixel);
}

int
XWidthOfScreen(Screen *screen)
{
	return (screen->width);
}

int
XHeightOfScreen(Screen *screen)
{
	return (screen->height);
}

int
XWidthMMOfScreen(Screen *screen)
{
	return (screen->mwidth);
}

int
XHeightMMOfScreen(Screen *screen)
{
	return (screen->mheight);
}

VisualID
XVisualIDFromVisual(Visual *visual)
{
	return (visual->visualid);
}

char *
XDisplayString(Display *display)
{
	return (display->display_name);
}

char *
XServerVendor(Display *display)
{
	return (display->vendor);
}

int
XVendorRelease(Display *display)
{
	return (display->release);
}

int
XProtocolVersion(Display *display)
{
	return (display->proto_major_version);
}

int
XProtocolRevision(Display *display)
{
	return (display->proto_minor_version);
}

int
XImageByteOrder(Display *display)
{
	return (display->byte_order);
}

int
XBitmapBitOrder(Display *display)
{
	return (display->bitmap_bit_order);
}

int
XBitmapUnit(Display *display)
{
	return (display->bitmap_unit);
}

int
XBitmapPad(Display *display)
{
	return (display->bitmap_pad);
}

long
XMaxRequestSize(Display *display)
{
	return (display->max_request_size);
}

unsigned long
XNextRequest(Display *display)
{
	return (display->request + 1);
}

unsigned long
XLastKnownRequestProcessed(Display *display)
{
	return (display->last_request_read);
}
