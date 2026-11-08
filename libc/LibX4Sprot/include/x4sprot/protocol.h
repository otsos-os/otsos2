/* !DEFINES!

$define %type x4_ring_t as single-producer shared-memory packet queue
$define %type x4_packet_t as bounded pointer-free command, reply or event
$define %type x4_offer_t as client connection publication and lifecycle
$define %type x4_directory_t as per-user daemon discovery and wake word
$define %type x4_channel_t as paired request and response queues
$define %type x4_rect_t as signed drawable rectangle
$define %type x4_line_t as signed endpoints and packed drawing color
$define %type x4_display_info_t as native output dimensions and pixel format
$define %type x4_keymap_info_t as native keyboard generation and key range
$define %type x4_char_info_t as glyph pixel bearings, advance and vertical bounds
$define %type x4_font_info_t as native font size and legacy character range
$define %type x4_window_info_t as content geometry, border and window class
$define %type x4_copy_t as paired drawable regions and optional plane colors
$define %type x4_copy_result_t as the copied destination region
$define %func x4DirectoryKey as function with args uint32_t
$define %func x4RingWrite as function with args x4_ring_t *, const x4_packet_t *
$define %func x4RingRead as function with args x4_ring_t *, x4_packet_t *
$define %func x4RingSpace as function with args const x4_ring_t *

*/

/* !SPACE!

$space %export x4DirectoryKey, x4RingWrite, x4RingRead, x4RingSpace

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

#ifndef X4SPROT_PROTOCOL_H
#define X4SPROT_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#define X4_PROTOCOL_MAGIC 0x58345350u
#define X4_PROTOCOL_VERSION 1u
#define X4_CLIENT_SLOTS 32u
#define X4_RING_BYTES 65536u
#define X4_PACKET_BYTES 4096u

#define X4_SLOT_FREE 0u
#define X4_SLOT_CLAIMED 1u
#define X4_SLOT_OFFERED 2u
#define X4_SLOT_CONNECTED 3u
#define X4_SLOT_CLOSING 4u
#define X4_SLOT_FAILED 5u

#define X4_PACKET_REQUEST 1u
#define X4_PACKET_REPLY 2u
#define X4_PACKET_EVENT 3u

#define X4_OP_INFO 1u
#define X4_OP_CREATE 2u
#define X4_OP_DESTROY 3u
#define X4_OP_VISIBLE 4u
#define X4_OP_TITLE 5u
#define X4_OP_RESIZE 6u
#define X4_OP_FILL_RECT 7u
#define X4_OP_LINE 8u
#define X4_OP_TEXT 9u
#define X4_OP_PRESENT 10u
#define X4_OP_ROLE 11u
#define X4_OP_IMAGE_ROW 12u
#define X4_OP_ATOM_INTERN 13u
#define X4_OP_ATOM_NAME 14u
#define X4_OP_IMAGE_READ_ROW 15u
#define X4_OP_PIXMAP_CREATE 16u
#define X4_OP_COPY_AREA 17u
#define X4_OP_COPY_PLANE 18u
#define X4_OP_X11_CHUNK 19u
#define X4_OP_X11_READ 20u
#define X4_OP_X11_EVENT 21u
#define X4_OP_KEYMAP_REFRESH 22u
#define X4_OP_KEYMAP_READ 23u
#define X4_OP_FONT_OPEN 24u
#define X4_OP_FONT_CLOSE 25u
#define X4_OP_FONT_INFO 26u
#define X4_OP_FONT_METRICS 27u
#define X4_OP_WINDOW_STYLE 28u
#define X4_OP_ACTIVATE 29u
#define X4_OP_CURSOR_SET 30u
#define X4_OP_CURSOR_CREATE 31u
#define X4_OP_CURSOR_BIND 32u
#define X4_OP_CURSOR_FREE 33u
#define X4_OP_CURSOR_COLOR 34u
#define X4_OP_EVENT 0x4000u

typedef struct {
	uint32_t read, write;
	uint32_t changed, reserved;
	unsigned char bytes[X4_RING_BYTES];
} x4_ring_t;

typedef struct {
	uint32_t length, opcode, kind, object;
	uint64_t serial;
	int32_t status;
	uint32_t reserved;
	unsigned char data[X4_PACKET_BYTES];
} x4_packet_t;

#define X4_PACKET_HEADER offsetof(x4_packet_t, data)

typedef struct {
	union {
		struct {
			uint32_t state, pid;
		};
		uint64_t owner;
	};
	uint32_t key, error;
	uint64_t cookie;
} x4_offer_t;

typedef struct {
	uint32_t magic, version, size, uid;
	uint32_t server_pid, changed;
	uint64_t server_entity;
	uint32_t ready, reserved;
	x4_offer_t offers[X4_CLIENT_SLOTS];
} x4_directory_t;

typedef struct {
	uint32_t magic, version, size, reserved;
	uint64_t cookie;
	x4_ring_t requests, responses;
} x4_channel_t;

typedef struct {
	int32_t x, y;
	uint32_t width, height, color;
} x4_rect_t;

typedef struct {
	int32_t x1, y1, x2, y2;
	uint32_t color;
} x4_line_t;

typedef struct {
	uint32_t width, height, format, reserved;
} x4_display_info_t;

typedef struct {
	uint64_t generation;
	uint32_t first, count;
} x4_keymap_info_t;

typedef struct {
	int32_t left, right, width, ascent, descent;
} x4_char_info_t;

typedef struct {
	x4_char_info_t minimum, maximum;
	uint32_t id, first, last, default_char;
	int32_t size, ascent, descent, all_exist;
} x4_font_info_t;

typedef struct {
	uint32_t width, height, border_width, border_color, background, window_class;
} x4_window_info_t;

typedef struct {
	uint32_t source, mask, type, foreground, background;
	int32_t hotspot_x, hotspot_y;
} x4_cursor_info_t;

typedef struct {
	uint32_t source, width, height, plane;
	int32_t source_x, source_y, destination_x, destination_y;
	uint32_t foreground, background;
} x4_copy_t;

typedef struct {
	int32_t x, y;
	uint32_t width, height;
	int32_t requested_x, requested_y;
	uint32_t requested_width, requested_height;
} x4_copy_result_t;

_Static_assert((X4_RING_BYTES & (X4_RING_BYTES - 1)) == 0,
    "ring capacity must be a power of two");
_Static_assert(sizeof(x4_packet_t) <= X4_RING_BYTES,
    "one packet must fit in the ring");
_Static_assert(X4_PACKET_HEADER == 32, "packet header ABI");

uint32_t
x4DirectoryKey(uint32_t uid);
int
x4RingWrite(x4_ring_t *ring, const x4_packet_t *packet);
int
x4RingRead(x4_ring_t *ring, x4_packet_t *packet);
uint32_t
x4RingSpace(const x4_ring_t *ring);

#endif
