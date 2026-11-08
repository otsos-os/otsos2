/* !DEFINES!

$define %type x4_xdrawable_t as client window metadata and selected events
$define %type x4_xevent_t as one queued Xlib event
$define %type x4_gc_t as ABI-compatible Xlib GC and owned metadata
$define %type x4_display_t as complete Xlib Display and SHM connection
$define %type x4_wire_reply_t as owned extension reply and read cursor
$define %func x4WireInit as function with args x4_display_t *
$define %func x4WireClose as procedure with args x4_display_t *
$define %func x4WireExchange as function with args x4_display_t *,
	const void *, size_t, unsigned long, x4_wire_reply_t **
$define %func x4XcbInit as function with args x4_display_t *
$define %func x4XcbClose as procedure with args x4_display_t *
$define %func x4XcbWireEvent as function with args x4_display_t *,
	const void *, size_t
$define %func x4XcbNativeEvent as function with args x4_display_t *,
	const XEvent *
$define %func x4XcbHasEvents as function with args x4_display_t *
$define %func x4XRequestError as function with args x4_display_t *, XID,
	int, int
$define %func x4WireData as function with args Display *, const void *, size_t
$define %func x4WireDrain as procedure with args Display *
$define %func _XFreeContextDB as procedure with args Display *
$define %func x4Rpc as function with args x4_display_t *, uint32_t, uint32_t,
	const void *, size_t, x4_packet_t *
$define %func x4FindWindow as function with args x4_display_t *, Window
$define %func x4FindDrawable as function with args x4_display_t *, Drawable
$define %func x4QueueEvent as function with args x4_display_t *, const XEvent *
$define %func x4XError as function with args x4_display_t *, XID, int
$define %func x4DrawableGC as function with args x4_display_t *, Drawable, GC
$define %func x4StructureEvent as procedure with args x4_display_t *,
	x4_xdrawable_t *, XEvent *
$define %func x4WakeDisplay as procedure with args x4_display_t *
$define %func x4PumpEvents as function with args x4_display_t *

*/

/* !SPACE!

$space %internal x4Rpc, x4FindWindow, x4QueueEvent, x4XError
$space %internal x4FindDrawable
$space %internal x4DrawableGC
$space %internal x4StructureEvent
$space %internal x4WakeDisplay, x4PumpEvents
$space %internal x4WireInit, x4WireClose
$space %internal x4WireExchange
$space %internal x4XcbInit, x4XcbClose, x4XcbWireEvent, x4XcbNativeEvent
$space %internal x4XcbHasEvents, x4XRequestError
$space %internal x4WireData, x4WireDrain
$space %internal _XFreeContextDB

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

#ifndef X4SPROT_XLIB_INTERNAL_H
#define X4SPROT_XLIB_INTERNAL_H

#include <X11/Xlibint.h>
#include <X11/Xresource.h>
#include <X11/Xutil.h>
#include <x4sprot/client.h>
#include <pthread.h>
#include <keymap.h>

typedef struct x4_xdrawable {
	struct x4_xdrawable *next;
	Window id, parent;
	unsigned int width, height;
	unsigned int border, window_class;
	unsigned int depth;
	int x, y, mapped, dirty, delete_protocol, pixmap, destroyed;
	unsigned long background;
	unsigned long border_color;
	XSetWindowAttributes attributes;
	long mask;
} x4_xdrawable_t;

typedef _XQEvent x4_xevent_t;

typedef struct x4_gc {
	struct _XGC public;
	struct x4_gc *next;
	Display *owner;
	unsigned int depth;
	int registered;
} x4_gc_t;

typedef struct x4_wire_reply {
	struct x4_wire_reply *next;
	unsigned char *bytes;
	size_t length, offset;
	unsigned long serial;
} x4_wire_reply_t;

typedef struct {
	Display public;
	Screen screen;
	Visual visual;
	Depth depths[2];
	ScreenFormat formats[2];
	x4_connection_t *connection;
	struct xcb_connection_t *xcb;
	x4_xdrawable_t *drawables;
	x4_gc_t *gcs;
	pthread_mutex_t requests, state;
	Atom wm_protocols, wm_delete;
	Window pointer_window, focus_window;
	int pointer_x, pointer_y;
	unsigned int pointer_buttons;
	int synchronizing;
	keymap_t native_keys;
	uint64_t keymap_generation;
	x4_wire_reply_t *wire_head, *wire_tail, *wire_read;
	uint64_t rpc_serial;
	unsigned long wire_first;
	long root_mask;
	uint32_t creator_pid;
	int dead, wire_flushing;
} x4_display_t;

int
x4WireInit(x4_display_t *display);
int
x4WireExchange(x4_display_t *display, const void *bytes, size_t length,
    unsigned long serial, x4_wire_reply_t **reply);
int
x4XcbInit(x4_display_t *display);
void
x4XcbClose(x4_display_t *display);
int
x4XcbWireEvent(x4_display_t *display, const void *bytes, size_t length);
int
x4XcbNativeEvent(x4_display_t *display, const XEvent *event);
int
x4XcbHasEvents(x4_display_t *display);
void
x4WireClose(x4_display_t *display);
int
x4WireData(Display *display, const void *bytes, size_t length);
void
x4WireDrain(Display *display);
void
_XFreeContextDB(Display *display);
void
x4AfterRequest(Display *display);

int
x4Rpc(x4_display_t *display, uint32_t opcode, uint32_t object,
    const void *body, size_t length, x4_packet_t *reply);
x4_xdrawable_t *
x4FindWindow(x4_display_t *display, Window id);
x4_xdrawable_t *
x4FindDrawable(x4_display_t *display, Drawable id);
int
x4QueueEvent(x4_display_t *display, const XEvent *event);
int
x4XError(x4_display_t *display, XID object, int code);
int
x4XRequestError(x4_display_t *display, XID value, int code, int request);
int
x4DrawableGC(x4_display_t *display, Drawable drawable, GC value);
void
x4StructureEvent(x4_display_t *display, x4_xdrawable_t *drawable,
    XEvent *event);
void
x4WakeDisplay(x4_display_t *display);
int
x4PumpEvents(x4_display_t *display);

#endif
