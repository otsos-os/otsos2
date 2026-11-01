/* !DEFINES!

$define %type lopgp_reader as bounded OpenPGP packet reader
$define %func packet_length as function with args reader, length, partial
$define %func packet_append as function with args buffer, size, capacity, data
$define %func lopgp_packet_next as function with args reader, packet
$define %func lopgp_packet_release as procedure with args packet
$define %func lopgp_mpi as function with args cursor, remaining, bytes, size
$define %func lopgp_be16 as function with args bytes
$define %func lopgp_be32 as function with args bytes
$define %func lopgp_add as function with args left, right, result

*/

/* !SPACE!

$space %internal packet_length, packet_append
$space %internal lopgp_packet_next, lopgp_packet_release, lopgp_mpi
$space %internal lopgp_be16, lopgp_be32, lopgp_add

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES.
 */

#include "private.h"

#include <stdlib.h>
#include <string.h>

int
lopgp_add(size_t left, size_t right, size_t *result)
{
	if (result == NULL || right > SIZE_MAX - left) {
		return (LOPGP_EOVERFLOW);
	}
	*result = left + right;
	return (LOPGP_OK);
}

uint16_t
lopgp_be16(const uint8_t *bytes)
{
	return ((uint16_t)((uint16_t)bytes[0] << 8) | bytes[1]);
}

uint32_t
lopgp_be32(const uint8_t *bytes)
{
	return ((uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 |
	    (uint32_t)bytes[2] << 8 | bytes[3]);
}

static int
packet_length(struct lopgp_reader *reader, size_t *length, int *partial)
{
	const uint8_t *data;
	unsigned int first;

	if (reader->offset >= reader->size) {
		return (LOPGP_EFORMAT);
	}
	data = reader->data;
	first = data[reader->offset++];
	*partial = 0;
	if (first < 192) {
		*length = first;
	} else if (first < 224) {
		if (reader->offset >= reader->size) {
			return (LOPGP_EFORMAT);
		}
		*length = ((size_t)(first - 192) << 8) +
		    data[reader->offset++] + 192;
	} else if (first < 255) {
		*length = (size_t)1 << (first & 0x1f);
		*partial = 1;
	} else {
		if (reader->size - reader->offset < 4) {
			return (LOPGP_EFORMAT);
		}
		*length = lopgp_be32(data + reader->offset);
		reader->offset += 4;
	}
	return (LOPGP_OK);
}

static int
packet_append(uint8_t **buffer, size_t *size, size_t *capacity,
    const void *data, size_t length)
{
	uint8_t *next;
	size_t need, grown;
	int ret;

	ret = lopgp_add(*size, length, &need);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	if (need > *capacity) {
		grown = *capacity == 0 ? 256 : *capacity;
		while (grown < need) {
			if (grown > SIZE_MAX / 2) {
				grown = need;
				break;
			}
			grown *= 2;
		}
		next = realloc(*buffer, grown);
		if (next == NULL) {
			return (LOPGP_ENOMEM);
		}
		*buffer = next;
		*capacity = grown;
	}
	memcpy(*buffer + *size, data, length);
	*size = need;
	return (LOPGP_OK);
}

int
lopgp_packet_next(struct lopgp_reader *reader, struct lopgp_packet *packet)
{
	uint8_t *joined;
	size_t length, total, capacity;
	unsigned int ctb, kind;
	int partial, ret;

	if (reader == NULL || packet == NULL || reader->offset > reader->size) {
		return (LOPGP_EINVAL);
	}
	memset(packet, 0, sizeof(*packet));
	if (reader->offset == reader->size) {
		return (1);
	}
	ctb = reader->data[reader->offset++];
	if ((ctb & 0x80) == 0) {
		return (LOPGP_EFORMAT);
	}
	if ((ctb & 0x40) != 0) {
		packet->tag = ctb & 0x3f;
		ret = packet_length(reader, &length, &partial);
		if (ret != LOPGP_OK) {
			return (ret);
		}
		if (!partial) {
			if (length > reader->size - reader->offset) {
				return (LOPGP_EFORMAT);
			}
			packet->data = reader->data + reader->offset;
			packet->size = length;
			reader->offset += length;
			return (LOPGP_OK);
		}
		joined = NULL;
		total = 0;
		capacity = 0;
		for (;;) {
			if (length > reader->size - reader->offset) {
				free(joined);
				return (LOPGP_EFORMAT);
			}
			ret = packet_append(&joined, &total, &capacity,
			    reader->data + reader->offset, length);
			if (ret != LOPGP_OK) {
				free(joined);
				return (ret);
			}
			reader->offset += length;
			if (!partial) {
				break;
			}
			ret = packet_length(reader, &length, &partial);
			if (ret != LOPGP_OK) {
				free(joined);
				return (ret);
			}
		}
		packet->data = joined;
		packet->owned = joined;
		packet->size = total;
		return (LOPGP_OK);
	}

	packet->tag = (ctb >> 2) & 0x0f;
	kind = ctb & 0x03;
	if (kind == 3) {
		length = reader->size - reader->offset;
	} else {
		kind = (unsigned int)1 << kind;
		if (reader->size - reader->offset < kind) {
			return (LOPGP_EFORMAT);
		}
		length = 0;
		while (kind-- != 0) {
			if (length > (SIZE_MAX >> 8)) {
				return (LOPGP_EOVERFLOW);
			}
			length = length << 8 | reader->data[reader->offset++];
		}
	}
	if (length > reader->size - reader->offset) {
		return (LOPGP_EFORMAT);
	}
	packet->data = reader->data + reader->offset;
	packet->size = length;
	reader->offset += length;
	return (LOPGP_OK);
}

void
lopgp_packet_release(struct lopgp_packet *packet)
{
	if (packet != NULL) {
		free(packet->owned);
		memset(packet, 0, sizeof(*packet));
	}
}

int
lopgp_mpi(const uint8_t **cursor, size_t *remaining,
    struct lopgp_slice *bytes)
{
	const uint8_t *data;
	size_t length;
	unsigned int bits, actual, top;

	if (cursor == NULL || *cursor == NULL || remaining == NULL ||
	    bytes == NULL || *remaining < 2) {
		return (LOPGP_EFORMAT);
	}
	data = *cursor;
	bits = lopgp_be16(data);
	length = ((size_t)bits + 7) / 8;
	if (bits == 0 || length > *remaining - 2) {
		return (LOPGP_EFORMAT);
	}
	data += 2;
	if (data[0] == 0) {
		return (LOPGP_EFORMAT);
	}
	top = data[0];
	actual = (unsigned int)((length - 1) * 8);
	while (top != 0) {
		actual++;
		top >>= 1;
	}
	if (actual != bits) {
		return (LOPGP_EFORMAT);
	}
	bytes->data = data;
	bytes->size = length;
	*cursor = data + length;
	*remaining -= length + 2;
	return (LOPGP_OK);
}
