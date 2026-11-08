/* !DEFINES!

$define %type x4_cursor as retained native preset or SHM bitmap cursor
$define %func cursor_find as function with args x4_peer_t *peer, uint32_t id
$define %func cursor_release as procedure with args x4_cursor_t *cursor
$define %func cursor_destroy as procedure with args x4_cursor_t *cursor
$define %func cursor_palette as procedure with args x4_cursor_t *cursor
$define %func x4CursorApply as procedure with args x4_peer_t *peer, uint32_t
	id
$define %func cursor_create as function with args x4_peer_t *peer, const
	x4_packet_t *request
$define %func x4CursorsDispatch as function with args x4_peer_t *peer, const
	x4_packet_t *request, x4_packet_t *reply
$define %func x4CursorWindowClose as procedure with args x4_drawable_t *window
$define %func x4CursorsClose as procedure with args x4_peer_t *peer

*/

/* !SPACE!

$space %internal cursor_find, cursor_release, cursor_palette, cursor_create
$space %internal cursor_destroy
$space %export x4CursorApply, x4CursorsDispatch, x4CursorWindowClose,
	x4CursorsClose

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

#include "daemon.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct x4_cursor {
	struct x4_cursor *next;
	x4_peer_t *peer;
	unsigned char *pattern;
	uint32_t *pixels;
	size_t bytes;
	uint32_t id, type, width, height, foreground, background, references;
	int32_t hotspot_x, hotspot_y;
	int memory, named;
};

static x4_cursor_t *
cursor_find(x4_peer_t *peer, uint32_t id)
{
	x4_cursor_t *cursor;

	for (cursor = peer->cursors; cursor != NULL; cursor = cursor->next) {
		if (cursor->id == id && cursor->named) {
			return (cursor);
		}
	}
	return (NULL);
}

static void
cursor_destroy(x4_cursor_t *cursor)
{
	if (cursor->pixels != NULL) {
		(void)memUnmap(cursor->pixels, cursor->bytes);
	}
	if (cursor->memory >= 0) {
		(void)shmCtl(cursor->memory, SHM_CTL_RMID, NULL);
		(void)shmClose(cursor->memory);
	}
	free(cursor->pattern);
	free(cursor);
}

static void
cursor_release(x4_cursor_t *cursor)
{
	x4_cursor_t **link;

	if (cursor == NULL || --cursor->references != 0) {
		return;
	}
	for (link = &cursor->peer->cursors; *link != NULL; link = &(*link)->next) {
		if (*link == cursor) {
			*link = cursor->next;
			break;
		}
	}
	cursor_destroy(cursor);
}

static void
cursor_palette(x4_cursor_t *cursor)
{
	size_t pixel, count;

	count = (size_t)cursor->width * cursor->height;
	for (pixel = 0; pixel < count; pixel++) {
		cursor->pixels[pixel] = !(cursor->pattern[pixel] & 2) ? 0 :
		    0xff000000u | (cursor->pattern[pixel] & 1 ?
		    cursor->foreground : cursor->background);
	}
}

void
x4CursorApply(x4_peer_t *peer, uint32_t id)
{
	x4_drawable_t *window, *ancestor;
	x4_cursor_t *cursor;

	window = x4DrawableFind(peer, id);
	if (window == NULL || window->surface == NULL) {
		return;
	}
	ancestor = window;
	cursor = NULL;
	while (ancestor != NULL) {
		if (ancestor->cursor != NULL) {
			cursor = ancestor->cursor;
			break;
		}
		if (ancestor->parent == 0xfffffffeu || ancestor->parent == ancestor->id) {
			break;
		}
		ancestor = x4DrawableFind(peer, ancestor->parent);
	}
	if (cursor == NULL || cursor->type < 3) {
		(void)sprot_set_cursor(window->surface, cursor != NULL ?
		    cursor->type : SPROT_CURSOR_ARROW);
	} else {
		(void)sprot_set_cursor_image(window->surface, cursor->memory,
		    cursor->width, cursor->height, cursor->width * 4u,
		    (uint32_t)cursor->bytes, cursor->hotspot_x, cursor->hotspot_y, 1);
	}
}

static int
cursor_create(x4_peer_t *peer, const x4_packet_t *request)
{
	x4_cursor_info_t info;
	x4_cursor_t *cursor;
	x4_drawable_t *source, *mask;
	uint32_t *source_row, *mask_row;
	uint32_t row, column;
	int result;

	if (request->length != X4_PACKET_HEADER + sizeof(info) ||
	    request->object == 0 || cursor_find(peer, request->object) != NULL) {
		return (EINVAL);
	}
	memcpy(&info, request->data, sizeof(info));
	if (info.type > 3) {
		return (EINVAL);
	}
	cursor = calloc(1, sizeof(*cursor));
	if (cursor == NULL) {
		return (ENOMEM);
	}
	cursor->memory = -1;
	cursor->peer = peer;
	cursor->references = 1;
	cursor->id = request->object;
	cursor->type = info.type;
	cursor->foreground = info.foreground;
	cursor->background = info.background;
	cursor->hotspot_x = info.hotspot_x;
	cursor->hotspot_y = info.hotspot_y;
	cursor->next = peer->cursors;
	peer->cursors = cursor;
	if (info.type == 3) {
		source = x4DrawableFind(peer, info.source);
		mask = info.mask != 0 ? x4DrawableFind(peer, info.mask) : NULL;
		if (source == NULL || source->depth != 1 ||
		    (info.mask != 0 && (mask == NULL || mask->depth != 1 ||
		    mask->width != source->width || mask->height != source->height)) ||
		    source->width > 256 || source->height > 256 ||
		    info.hotspot_x < 0 || info.hotspot_y < 0 ||
		    (uint32_t)info.hotspot_x >= source->width ||
		    (uint32_t)info.hotspot_y >= source->height) {
			cursor_release(cursor);
			return (EINVAL);
		}
		cursor->width = source->width;
		cursor->height = source->height;
		cursor->bytes = (size_t)source->width * source->height * 4u;
		cursor->pattern = malloc(cursor->bytes / 4);
		result = shmGet(0, cursor->bytes, SHM_CREAT | 0600, &cursor->memory);
		if (cursor->pattern == NULL || result != 0) {
			cursor_release(cursor);
			return (ENOMEM);
		}
		cursor->pixels = shmMap(cursor->memory, NULL, cursor->bytes,
		    API_MAP_READ | API_MAP_WRITE, API_MAP_SHARED);
		if (cursor->pixels == NULL) {
			cursor_release(cursor);
			return (ENOMEM);
		}
		(void)shmCtl(cursor->memory, SHM_CTL_RMID, NULL);
		for (row = 0; row < source->height; row++) {
			source_row = (uint32_t *)((unsigned char *)source->pixels +
			    (size_t)row * source->stride);
			mask_row = mask != NULL ? (uint32_t *)((unsigned char *)mask->pixels +
			    (size_t)row * mask->stride) : NULL;
			for (column = 0; column < source->width; column++) {
				cursor->pattern[(size_t)row * source->width + column] =
				    (unsigned char)((source_row[column] & 1) |
				    (mask_row == NULL || (mask_row[column] & 1) ? 2 : 0));
			}
		}
		cursor_palette(cursor);
	}
	cursor->named = 1;
	return (0);
}

int
x4CursorsDispatch(x4_peer_t *peer, const x4_packet_t *request,
    x4_packet_t *reply)
{
	x4_cursor_t *cursor, *previous;
	x4_drawable_t *window;
	uint32_t values[2];
	size_t length;

	if (request->opcode < X4_OP_CURSOR_CREATE ||
	    request->opcode > X4_OP_CURSOR_COLOR) {
		return (0);
	}
	if (request->opcode == X4_OP_CURSOR_CREATE) {
		reply->status = cursor_create(peer, request);
		return (1);
	}
	length = request->length - X4_PACKET_HEADER;
	if (request->opcode == X4_OP_CURSOR_BIND) {
		if (length != sizeof(uint32_t)) {
			reply->status = EINVAL;
			return (1);
		}
		memcpy(values, request->data, length);
		window = x4DrawableFind(peer, request->object);
		cursor = values[0] != 0 ? cursor_find(peer, values[0]) : NULL;
		if (window == NULL || window->window_class == 0 ||
		    (values[0] != 0 && cursor == NULL)) {
			reply->status = ENOENT;
			return (1);
		}
		previous = window->cursor;
		if (cursor != NULL && cursor->references == UINT32_MAX) {
			reply->status = ENOMEM;
			return (1);
		}
		if (cursor != NULL) {
			cursor->references++;
		}
		window->cursor = cursor;
		cursor_release(previous);
		if (peer->hover != 0) {
			x4CursorApply(peer, peer->hover);
		}
		return (1);
	}
	cursor = cursor_find(peer, request->object);
	if (cursor == NULL) {
		reply->status = ENOENT;
		return (1);
	}
	if (request->opcode == X4_OP_CURSOR_FREE) {
		if (length != 0) {
			reply->status = EINVAL;
		} else {
			cursor->named = 0;
			cursor_release(cursor);
		}
		return (1);
	}
	if (length != sizeof(values)) {
		reply->status = EINVAL;
		return (1);
	}
	memcpy(values, request->data, sizeof(values));
	cursor->foreground = values[0];
	cursor->background = values[1];
	if (cursor->type == 3) {
		cursor_palette(cursor);
		x4CursorApply(peer, peer->hover);
	}
	return (1);
}

void
x4CursorWindowClose(x4_drawable_t *window)
{
	cursor_release(window->cursor);
	window->cursor = NULL;
}

void
x4CursorsClose(x4_peer_t *peer)
{
	x4_cursor_t *cursor;

	while (peer->cursors != NULL) {
		cursor = peer->cursors;
		peer->cursors = cursor->next;
		cursor_destroy(cursor);
	}
}
