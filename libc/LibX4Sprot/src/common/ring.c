/* !DEFINES!

$define %func x4DirectoryKey as function with args uint32_t
$define %func ring_copy as procedure with args x4_ring_t *, uint32_t, void *,
	uint32_t, int
$define %func x4RingSpace as function with args const x4_ring_t *
$define %func x4RingWrite as function with args x4_ring_t *, const x4_packet_t *
$define %func x4RingRead as function with args x4_ring_t *, x4_packet_t *

*/

/* !SPACE!

$space %internal ring_copy
$space %export x4DirectoryKey, x4RingSpace, x4RingWrite, x4RingRead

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

#include <x4sprot/protocol.h>
#include <string.h>

uint32_t
x4DirectoryKey(uint32_t uid)
{
	return ((0x58340000u ^ uid) & 0x7fffffffu);
}

static void
ring_copy(x4_ring_t *ring, uint32_t index, void *data, uint32_t length,
    int write)
{
	unsigned char *buffer;
	uint32_t first, offset;

	buffer = data;
	offset = index & (X4_RING_BYTES - 1);
	first = X4_RING_BYTES - offset;
	if (first > length) {
		first = length;
	}
	if (write) {
		memcpy(ring->bytes + offset, buffer, first);
		memcpy(ring->bytes, buffer + first, length - first);
	} else {
		memcpy(buffer, ring->bytes + offset, first);
		memcpy(buffer + first, ring->bytes, length - first);
	}
}

uint32_t
x4RingSpace(const x4_ring_t *ring)
{
	uint32_t read, write, used;

	read = __atomic_load_n(&ring->read, __ATOMIC_ACQUIRE);
	write = __atomic_load_n(&ring->write, __ATOMIC_ACQUIRE);
	used = write - read;
	return (used <= X4_RING_BYTES ? X4_RING_BYTES - used : 0);
}

int
x4RingWrite(x4_ring_t *ring, const x4_packet_t *packet)
{
	uint32_t read, write, length;

	length = packet->length;
	if (length < X4_PACKET_HEADER || length > sizeof(*packet)) {
		return (-1);
	}
	read = __atomic_load_n(&ring->read, __ATOMIC_ACQUIRE);
	write = __atomic_load_n(&ring->write, __ATOMIC_RELAXED);
	if (write - read > X4_RING_BYTES) {
		return (-1);
	}
	if (length > X4_RING_BYTES - (write - read)) {
		return (0);
	}
	ring_copy(ring, write, (void *)packet, length, 1);
	__atomic_store_n(&ring->write, write + length, __ATOMIC_RELEASE);
	__atomic_fetch_add(&ring->changed, 1, __ATOMIC_RELEASE);
	return (1);
}
int
x4RingRead(x4_ring_t *ring, x4_packet_t *packet)
{
	uint32_t read, write, available, length;

	read = __atomic_load_n(&ring->read, __ATOMIC_RELAXED);
	write = __atomic_load_n(&ring->write, __ATOMIC_ACQUIRE);
	available = write - read;
	if (available > X4_RING_BYTES) {
		return (-1);
	}
	if (available == 0) {
		return (0);
	}
	if (available < X4_PACKET_HEADER) {
		return (-1);
	}
	ring_copy(ring, read, &length, sizeof(length), 0);
	if (length < X4_PACKET_HEADER || length > sizeof(*packet) ||
	    length > available) {
		return (-1);
	}
	ring_copy(ring, read, packet, length, 0);
	/* Validate again after the copy: the peer owns these bytes. */
	if (packet->length != length || packet->reserved != 0) {
		return (-1);
	}
	__atomic_store_n(&ring->read, read + length, __ATOMIC_RELEASE);
	__atomic_fetch_add(&ring->changed, 1, __ATOMIC_RELEASE);
	return (1);
}
