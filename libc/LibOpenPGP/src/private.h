/* !DEFINES!

$define %type lopgp_slice as borrowed bounded bytes
$define %type lopgp_packet as decoded OpenPGP packet body
$define %type lopgp_reader as bounded OpenPGP packet reader
$define %func lopgp_packet_next as function with args reader, packet
$define %func lopgp_packet_release as procedure with args packet
$define %func lopgp_armor_decode as function with args
	input, label, output, consumed bytes
$define %func lopgp_mpi as function with args cursor, remaining, bytes, size
$define %func lopgp_be16 as function with args bytes
$define %func lopgp_be32 as function with args bytes
$define %func lopgp_add as function with args left, right, result

*/

/* !SPACE!

$space %internal lopgp_slice, lopgp_packet, lopgp_reader
$space %internal lopgp_packet_next, lopgp_packet_release
$space %internal lopgp_armor_decode, lopgp_mpi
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

#ifndef LOPGP_PRIVATE_H
#define LOPGP_PRIVATE_H

#include <openpgp.h>

struct lopgp_slice {
	const uint8_t *data;
	size_t size;
};

struct lopgp_packet {
	const uint8_t *data;
	uint8_t *owned;
	size_t size;
	unsigned int tag;
};

struct lopgp_reader {
	const uint8_t *data;
	size_t size;
	size_t offset;
};

int	lopgp_packet_next(struct lopgp_reader *reader,
	    struct lopgp_packet *packet);
void	lopgp_packet_release(struct lopgp_packet *packet);
int	lopgp_armor_decode(const void *input, size_t input_size,
	    const char *label, uint8_t **output, size_t *output_size,
	    size_t *consumed);
int	lopgp_mpi(const uint8_t **cursor, size_t *remaining,
	    struct lopgp_slice *bytes);
uint16_t lopgp_be16(const uint8_t *bytes);
uint32_t lopgp_be32(const uint8_t *bytes);
int	lopgp_add(size_t left, size_t right, size_t *result);

#endif
