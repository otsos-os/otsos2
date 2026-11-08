/* !DEFINES!

$define %type x4_drawable_t as window or pixmap backing and LibG drawing target
$define %type x4_peer_t as process-pinned client mappings and pending response
$define %type x4_daemon_t as user-owned discovery mapping and native event loop
$define %func x4Dispatch as procedure with args x4_peer_t *, const x4_packet_t
	*,
	x4_packet_t *
$define %func x4DrawablesClose as procedure with args x4_peer_t *
$define %func x4AtomsDispatch as function with args const x4_packet_t *,
	x4_packet_t *
$define %func x4AtomsClose as procedure with args void
$define %func x4WindowConfigure as function with args x4_peer_t *, uint32_t,
	uint32_t, uint32_t
$define %func x4SurfaceObject as function with args x4_peer_t *, uint32_t
$define %func x4DrawableFind as function with args x4_peer_t *, uint32_t
$define %func x4CopyDispatch as function with args x4_peer_t *,
	const x4_packet_t *, x4_packet_t *
$define %func x4DrawableRetire as procedure with args x4_peer_t *, uint32_t
$define %func x4X11Dispatch as function with args x4_peer_t *,
	const x4_packet_t *, x4_packet_t *
$define %func x4X11NextEvent as function with args x4_peer_t *, x4_packet_t *
$define %func x4X11HasEvents as function with args const x4_peer_t *
$define %func x4X11Close as procedure with args x4_peer_t *
$define %func x4X11GlobalClose as procedure with args void
$define %func x4X11DropWindow as procedure with args uint32_t
$define %func x4GraphicsDispatch as function with args x4_peer_t *,
	const unsigned char *, size_t, uint32_t *
$define %func x4GraphicsClose as procedure with args x4_peer_t *
$define %func x4InputDispatch as function with args x4_peer_t *,
	const x4_packet_t *, x4_packet_t *
$define %func x4InputClose as procedure with args x4_peer_t *
$define %type x4_font_t as retained native font face
$define %func x4FontsDispatch as function with args x4_peer_t *,
	const x4_packet_t *, x4_packet_t *
$define %func x4FontAcquire as function with args x4_peer_t *, uint32_t
$define %func x4FontInformation as function with args const x4_font_t *
$define %func x4FontRelease as procedure with args x4_font_t *
$define %func x4FontMetrics as function with args x4_font_t *, uint32_t,
	x4_char_info_t *
$define %func x4FontDraw as function with args x4_font_t *, libg_context_t *,
	int32_t, int32_t, uint32_t, uint32_t
$define %func x4GraphicsFont as function with args x4_peer_t *, uint32_t
$define %func x4FontsClose as procedure with args x4_peer_t *

*/

/* !SPACE!

$space %export x4Dispatch, x4DrawablesClose
$space %export x4AtomsDispatch, x4AtomsClose
$space %export x4WindowConfigure
$space %export x4SurfaceObject, x4DrawableFind, x4CopyDispatch
$space %export x4DrawableRetire
$space %export x4X11Dispatch, x4X11NextEvent, x4X11Close
$space %export x4X11HasEvents
$space %export x4X11GlobalClose, x4X11DropWindow
$space %export x4GraphicsDispatch, x4GraphicsClose
$space %export x4InputDispatch, x4InputClose
$space %export x4FontsDispatch, x4FontAcquire, x4FontRelease, x4FontMetrics
$space %export x4FontDraw, x4FontsClose, x4GraphicsFont
$space %export x4FontInformation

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

#ifndef X4SPROT_DAEMON_H
#define X4SPROT_DAEMON_H

#include <x4sprot/protocol.h>
#include <libg.h>
#include <native.h>
#include <sprot/client.h>

typedef struct x4_font x4_font_t;
typedef struct x4_cursor x4_cursor_t;

typedef struct x4_drawable {
	struct x4_drawable *next;
	sprot_surface_t *surface;
	libg_context_t *graphics;
	libg_context_t *frame;
	void *pixels;
	uint32_t id, width, height, stride, depth;
	uint32_t border, border_color, background, window_class, gravity;
	uint32_t parent;
	x4_cursor_t *cursor;
	int32_t x, y;
} x4_drawable_t;

typedef struct x4_peer {
	x4_packet_t pending;
	x4_channel_t *channel;
	sprot_connection_t *sprot;
	x4_drawable_t *drawables;
	struct x4_daemon *daemon;
	struct x4_x11 *x11;
	struct x4_graphics *graphics;
	sprot_keymap_t *keymap;
	x4_font_t *fonts;
	x4_cursor_t *cursors;
	uint32_t hover;
	uint32_t pid;
	int memory, process, has_pending;
} x4_peer_t;

typedef struct x4_daemon {
	x4_peer_t peers[X4_CLIENT_SLOTS];
	x4_directory_t *directory;
	uint32_t uid;
	int memory, queue;
} x4_daemon_t;

void
x4Dispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply);
void
x4DrawablesClose(x4_peer_t *peer);
int
x4AtomsDispatch(const x4_packet_t *request, x4_packet_t *reply);
void
x4AtomsClose(void);
int
x4WindowConfigure(x4_peer_t *peer, uint32_t id, uint32_t width,
    uint32_t height);
uint32_t
x4SurfaceObject(x4_peer_t *peer, uint32_t native_id);
x4_drawable_t *
x4DrawableFind(x4_peer_t *peer, uint32_t id);
int
x4CopyDispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply);
void
x4DrawableRetire(x4_peer_t *peer, uint32_t id);
int
x4X11Dispatch(x4_peer_t *peer, const x4_packet_t *request,
    x4_packet_t *reply);
int
x4X11NextEvent(x4_peer_t *peer, x4_packet_t *packet);
int
x4X11HasEvents(const x4_peer_t *peer);
void
x4X11Close(x4_peer_t *peer);
void
x4X11GlobalClose(void);
void
x4X11DropWindow(uint32_t id);
int
x4GraphicsDispatch(x4_peer_t *peer, const unsigned char *bytes,
    size_t length, uint32_t *resource);
void
x4GraphicsClose(x4_peer_t *peer);
int
x4InputDispatch(x4_peer_t *peer, const x4_packet_t *request,
    x4_packet_t *reply);
void
x4InputClose(x4_peer_t *peer);
int
x4FontsDispatch(x4_peer_t *peer, const x4_packet_t *request,
    x4_packet_t *reply);
x4_font_t *
x4FontAcquire(x4_peer_t *peer, uint32_t id);
const x4_font_info_t *
x4FontInformation(const x4_font_t *font);
void
x4FontRelease(x4_font_t *font);
int
x4FontMetrics(x4_font_t *font, uint32_t codepoint, x4_char_info_t *metrics);
int
x4FontDraw(x4_font_t *font, libg_context_t *graphics, int32_t x, int32_t y,
    uint32_t codepoint, uint32_t color);
x4_font_t *
x4GraphicsFont(x4_peer_t *peer, uint32_t id);
void
x4FontsClose(x4_peer_t *peer);
int
x4CursorsDispatch(x4_peer_t *peer, const x4_packet_t *request,
    x4_packet_t *reply);
void
x4CursorApply(x4_peer_t *peer, uint32_t window);
void
x4CursorWindowClose(x4_drawable_t *window);
void
x4CursorsClose(x4_peer_t *peer);

#endif
