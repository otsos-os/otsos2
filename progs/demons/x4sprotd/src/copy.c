/* !DEFINES!

$define %func clip_pair as function with args int64_t *, int64_t *,
	int64_t *, uint32_t, uint32_t
$define %func x4CopyDispatch as function with args x4_peer_t *,
	const x4_packet_t *, x4_packet_t *

*/

/* !SPACE!

$space %internal clip_pair
$space %export x4CopyDispatch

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
#include <string.h>

static int
clip_pair(int64_t *source, int64_t *destination, int64_t *length,
    uint32_t source_limit, uint32_t destination_limit)
{
	if (*source < 0) {
		*destination -= *source;
		*length += *source;
		*source = 0;
	}
	if (*destination < 0) {
		*source -= *destination;
		*length += *destination;
		*destination = 0;
	}
	if (*source >= source_limit || *destination >= destination_limit ||
	    *length <= 0) {
		*length = 0;
		return (0);
	}
	if (*length > (int64_t)source_limit - *source) {
		*length = (int64_t)source_limit - *source;
	}
	if (*length > (int64_t)destination_limit - *destination) {
		*length = (int64_t)destination_limit - *destination;
	}
	return (*length > 0);
}

int
x4CopyDispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply)
{
	x4_copy_t copy;
	x4_copy_result_t copied;
	x4_drawable_t *source, *destination;
	uint32_t *source_row, *destination_row;
	int64_t sx, sy, dx, dy, width, height;
	int64_t requested_x, requested_y, requested_width, requested_height;
	int64_t origin_x, origin_y;
	uint32_t row, column, actual_row, actual_column, pixel, mask;
	int reverse_rows, reverse_columns, plane;

	if (request->opcode != X4_OP_COPY_AREA &&
	    request->opcode != X4_OP_COPY_PLANE) {
		return (0);
	}
	if (request->length != X4_PACKET_HEADER + sizeof(copy)) {
		reply->status = EINVAL;
		return (1);
	}
	memcpy(&copy, request->data, sizeof(copy));
	source = x4DrawableFind(peer, copy.source);
	destination = x4DrawableFind(peer, request->object);
	plane = request->opcode == X4_OP_COPY_PLANE;
	if (source == NULL || destination == NULL) {
		reply->status = ENOENT;
		return (1);
	}
	if (source->depth == 0 || destination->depth == 0) {
		reply->status = EINVAL;
		return (1);
	}
	if ((!plane && source->depth != destination->depth) ||
	    (plane && (copy.plane == 0 ||
	    (copy.plane & (copy.plane - 1)) != 0 ||
	    copy.plane >= (1u << source->depth)))) {
		reply->status = EINVAL;
		return (1);
	}
	sx = copy.source_x;
	sy = copy.source_y;
	dx = copy.destination_x;
	dy = copy.destination_y;
	width = copy.width;
	height = copy.height;
	memset(&copied, 0, sizeof(copied));
	origin_x = origin_y = 0;
	requested_x = copy.destination_x;
	requested_y = copy.destination_y;
	requested_width = copy.width;
	requested_height = copy.height;
	if (clip_pair(&origin_x, &requested_x, &requested_width,
	    copy.width, destination->width) &&
	    clip_pair(&origin_y, &requested_y, &requested_height,
	    copy.height, destination->height)) {
		copied.requested_x = (int32_t)requested_x;
		copied.requested_y = (int32_t)requested_y;
		copied.requested_width = (uint32_t)requested_width;
		copied.requested_height = (uint32_t)requested_height;
	}
	if (clip_pair(&sx, &dx, &width, source->width, destination->width) &&
	    clip_pair(&sy, &dy, &height, source->height, destination->height)) {
		copied.x = (int32_t)dx;
		copied.y = (int32_t)dy;
		copied.width = (uint32_t)width;
		copied.height = (uint32_t)height;
		reverse_rows = source == destination && dy > sy;
		reverse_columns = source == destination && dx > sx;
		mask = destination->depth == 1 ? 1u : 0xffffffu;
		for (row = 0; row < copied.height; row++) {
			actual_row = reverse_rows ? copied.height - row - 1 : row;
			source_row = (uint32_t *)((unsigned char *)source->pixels +
			    ((size_t)sy + actual_row) * source->stride) + sx;
			destination_row = (uint32_t *)(
			    (unsigned char *)destination->pixels +
			    ((size_t)dy + actual_row) * destination->stride) + dx;
			if (!plane) {
				memmove(destination_row, source_row,
				    (size_t)copied.width * sizeof(uint32_t));
				for (column = 0; column < copied.width; column++) {
					destination_row[column] = 0xff000000u |
					    (destination_row[column] & mask);
				}
				continue;
			}
			for (column = 0; column < copied.width; column++) {
				actual_column = reverse_columns ?
				    copied.width - column - 1 : column;
				pixel = source_row[actual_column] & copy.plane ?
				    copy.foreground : copy.background;
				destination_row[actual_column] =
				    0xff000000u | (pixel & mask);
			}
		}
		if (destination->surface != NULL &&
		    sprot_damage(destination->surface,
		    copied.x + (int32_t)destination->border,
		    copied.y + (int32_t)destination->border,
		    copied.width, copied.height) != 0) {
			reply->status = EIO;
			return (1);
		}
	}
	memcpy(reply->data, &copied, sizeof(copied));
	reply->length += sizeof(copied);
	return (1);
}
