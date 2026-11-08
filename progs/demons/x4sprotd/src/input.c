/* !DEFINES!

$define %func x4InputDispatch as function with args x4_peer_t *peer, const
	x4_packet_t *request, x4_packet_t *reply
$define %func x4InputClose as procedure with args x4_peer_t *peer

*/

/* !SPACE!

$space %export x4InputDispatch, x4InputClose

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

int
x4InputDispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply)
{
	x4_keymap_info_t info;
	uint32_t range[2];
	size_t symbols;

	if (request->opcode != X4_OP_KEYMAP_REFRESH &&
	    request->opcode != X4_OP_KEYMAP_READ) {
		return (0);
	}
	if (request->opcode == X4_OP_KEYMAP_REFRESH) {
		if (request->length != X4_PACKET_HEADER) {
			reply->status = EINVAL;
			return (1);
		}
		if (peer->keymap == NULL) {
			peer->keymap = calloc(1, sizeof(*peer->keymap));
		}
		if (peer->keymap == NULL) {
			reply->status = ENOMEM;
			return (1);
		}
		if (sprot_keymap_snapshot(peer->sprot, peer->keymap) != 0) {
			reply->status = errno;
			return (1);
		}
		info.generation = peer->keymap->generation;
		info.first = 0;
		info.count = SPROT_KEYMAP_KEYS;
		memcpy(reply->data, &info, sizeof(info));
		reply->length += sizeof(info);
		return (1);
	}
	if (peer->keymap == NULL || request->length !=
	    X4_PACKET_HEADER + sizeof(range)) {
		reply->status = EINVAL;
		return (1);
	}
	memcpy(range, request->data, sizeof(range));
	if (range[0] > SPROT_KEYMAP_KEYS || range[1] > 128 ||
	    range[1] > SPROT_KEYMAP_KEYS - range[0]) {
		reply->status = EINVAL;
		return (1);
	}
	info.generation = peer->keymap->generation;
	info.first = range[0];
	info.count = range[1];
	symbols = (size_t)range[1] * sizeof(peer->keymap->symbols[0]);
	memcpy(reply->data, &info, sizeof(info));
	memcpy(reply->data + sizeof(info), &peer->keymap->symbols[range[0]],
	    symbols);
	memcpy(reply->data + sizeof(info) + symbols,
	    &peer->keymap->flags[range[0]], range[1]);
	reply->length += (uint32_t)(sizeof(info) + symbols + range[1]);
	return (1);
}

void
x4InputClose(x4_peer_t *peer)
{
	free(peer->keymap);
	peer->keymap = NULL;
}
