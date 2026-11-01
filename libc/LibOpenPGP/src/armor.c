/* !DEFINES!

$define %type armor_output as growable decoded armor body
$define %func armor_line as function with args input, offset, line
$define %func armor_boundary as function with args line, begin, label
$define %func armor_value as function with args character
$define %func armor_crc24 as function with args crc, byte
$define %func armor_emit as function with args output, quartet
$define %func lopgp_armor_decode as function with args
	input, label, output, consumed bytes

*/

/* !SPACE!

$space %internal armor_line, armor_boundary, armor_value, armor_crc24
$space %internal armor_emit, lopgp_armor_decode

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

struct armor_output {
	uint8_t *data;
	size_t size;
	size_t capacity;
	uint32_t crc;
};

static int
armor_line(struct lopgp_slice input, size_t *offset,
    struct lopgp_slice *line)
{
	size_t begin, end;

	if (*offset >= input.size) {
		return (1);
	}
	begin = *offset;
	end = begin;
	while (end < input.size && input.data[end] != '\n') {
		end++;
	}
	*offset = end < input.size ? end + 1 : end;
	if (end > begin && input.data[end - 1] == '\r') {
		end--;
	}
	line->data = input.data + begin;
	line->size = end - begin;
	return (LOPGP_OK);
}

static int
armor_boundary(struct lopgp_slice line, int begin, const char *label)
{
	const char *prefix;
	size_t prefix_size, label_size, need;

	prefix = begin ? "-----BEGIN PGP " : "-----END PGP ";
	prefix_size = strlen(prefix);
	label_size = strlen(label);
	if (lopgp_add(prefix_size, label_size, &need) != LOPGP_OK ||
	    lopgp_add(need, 5, &need) != LOPGP_OK || line.size != need) {
		return (0);
	}
	return (memcmp(line.data, prefix, prefix_size) == 0 &&
	    memcmp(line.data + prefix_size, label, label_size) == 0 &&
	    memcmp(line.data + prefix_size + label_size, "-----", 5) == 0);
}

static int
armor_value(uint8_t byte)
{
	if (byte >= 'A' && byte <= 'Z') {
		return ((int)(byte - 'A'));
	}
	if (byte >= 'a' && byte <= 'z') {
		return ((int)(byte - 'a') + 26);
	}
	if (byte >= '0' && byte <= '9') {
		return ((int)(byte - '0') + 52);
	}
	if (byte == '+') {
		return (62);
	}
	if (byte == '/') {
		return (63);
	}
	return (-1);
}

static uint32_t
armor_crc24(uint32_t crc, uint8_t byte)
{
	int bit;

	crc ^= (uint32_t)byte << 16;
	for (bit = 0; bit < 8; bit++) {
		crc <<= 1;
		if ((crc & 0x1000000) != 0) {
			crc ^= 0x1864cfb;
		}
	}
	return (crc & 0xffffff);
}

static int
armor_emit(struct armor_output *output, const uint8_t quartet[4])
{
	uint8_t bytes[3];
	uint8_t *next;
	size_t count, need, grown, i;
	int ret;

	if (quartet[0] > 63 || quartet[1] > 63 || quartet[2] > 64 ||
	    quartet[3] > 64 || (quartet[2] == 64 && quartet[3] != 64)) {
		return (LOPGP_EFORMAT);
	}
	count = quartet[2] == 64 ? 1 : quartet[3] == 64 ? 2 : 3;
	bytes[0] = (uint8_t)(quartet[0] << 2 | quartet[1] >> 4);
	bytes[1] = (uint8_t)(quartet[1] << 4 | quartet[2] >> 2);
	bytes[2] = (uint8_t)(quartet[2] << 6 | quartet[3]);
	ret = lopgp_add(output->size, count, &need);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	if (need > output->capacity) {
		grown = output->capacity == 0 ? 256 : output->capacity;
		while (grown < need) {
			if (grown > SIZE_MAX / 2) {
				grown = need;
				break;
			}
			grown *= 2;
		}
		next = realloc(output->data, grown);
		if (next == NULL) {
			return (LOPGP_ENOMEM);
		}
		output->data = next;
		output->capacity = grown;
	}
	memcpy(output->data + output->size, bytes, count);
	output->size = need;
	for (i = 0; i < count; i++) {
		output->crc = armor_crc24(output->crc, bytes[i]);
	}
	return (LOPGP_OK);
}

int
lopgp_armor_decode(const void *input, size_t input_size, const char *label,
    uint8_t **output, size_t *output_size, size_t *consumed)
{
	struct armor_output decoded;
	struct lopgp_slice source, line;
	uint8_t quartet[4], crc_bytes[3];
	size_t offset, i, used;
	uint32_t expected_crc;
	int value, headers, ended, padded, have_crc, ret;

	if (input == NULL || label == NULL || output == NULL ||
	    output_size == NULL || consumed == NULL) {
		return (LOPGP_EINVAL);
	}
	*output = NULL;
	*output_size = 0;
	*consumed = 0;
	memset(&decoded, 0, sizeof(decoded));
	decoded.crc = 0xb704ce;
	source.data = input;
	source.size = input_size;
	offset = 0;
	used = 0;
	headers = 1;
	ended = 0;
	padded = 0;
	have_crc = 0;
	expected_crc = 0;
	ret = armor_line(source, &offset, &line);
	if (ret != LOPGP_OK || !armor_boundary(line, 1, label)) {
		return (LOPGP_EFORMAT);
	}
	while ((ret = armor_line(source, &offset, &line)) == LOPGP_OK) {
		if (headers) {
			if (line.size == 0) {
				headers = 0;
			} else if (memchr(line.data, ':', line.size) == NULL) {
				ret = LOPGP_EFORMAT;
				goto fail;
			}
			continue;
		}
		if (armor_boundary(line, 0, label)) {
			ended = 1;
			break;
		}
		if (line.size == 5 && line.data[0] == '=') {
			if (have_crc || used != 0) {
				ret = LOPGP_EFORMAT;
				goto fail;
			}
			for (i = 0; i < 4; i++) {
				value = armor_value(line.data[i + 1]);
				if (value < 0) {
					ret = LOPGP_EFORMAT;
					goto fail;
				}
				quartet[i] = (uint8_t)value;
			}
			crc_bytes[0] = (uint8_t)(quartet[0] << 2 |
			    quartet[1] >> 4);
			crc_bytes[1] = (uint8_t)(quartet[1] << 4 |
			    quartet[2] >> 2);
			crc_bytes[2] = (uint8_t)(quartet[2] << 6 |
			    quartet[3]);
			expected_crc = (uint32_t)crc_bytes[0] << 16 |
			    (uint32_t)crc_bytes[1] << 8 | crc_bytes[2];
			have_crc = 1;
			continue;
		}
		if (have_crc || padded) {
			ret = LOPGP_EFORMAT;
			goto fail;
		}
		for (i = 0; i < line.size; i++) {
			if (line.data[i] == '=') {
				value = 64;
			} else {
				value = armor_value(line.data[i]);
			}
			if (value < 0) {
				ret = LOPGP_EFORMAT;
				goto fail;
			}
			quartet[used++] = (uint8_t)value;
			if (used == 4) {
				ret = armor_emit(&decoded, quartet);
				if (ret != LOPGP_OK) {
					goto fail;
				}
				padded = quartet[2] == 64 || quartet[3] == 64;
				used = 0;
			}
		}
	}
	if (ret != LOPGP_OK && ret != 1) {
		goto fail;
	}
	if (headers || !ended || used != 0 || decoded.size == 0 ||
	    (have_crc && expected_crc != decoded.crc)) {
		ret = LOPGP_EFORMAT;
		goto fail;
	}
	*output = decoded.data;
	*output_size = decoded.size;
	*consumed = offset;
	return (LOPGP_OK);

fail:
	free(decoded.data);
	return (ret == 1 ? LOPGP_EFORMAT : ret);
}
