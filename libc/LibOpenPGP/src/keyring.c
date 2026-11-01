/* !DEFINES!

$define %type lopgp_keyring as owned collection of trusted public keys
$define %func keyring_reserve as function with args keyring, count
$define %func keyring_rsa as function with args keyring, packet, subkey
$define %func keyring_packets as function with args keyring, data, size
$define %func lopgp_keyring_parse as function with args data, size, keyring
$define %func lopgp_keyring_free as procedure with args keyring

*/

/* !SPACE!

$space %internal keyring_reserve, keyring_rsa, keyring_packets
$space %export lopgp_keyring_parse, lopgp_keyring_free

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

#include <libcrypto.h>
#include <stdlib.h>
#include <string.h>

static int
keyring_reserve(struct lopgp_keyring *keyring, size_t count)
{
	struct lopgp_key *keys;
	size_t capacity, bytes;

	if (count <= keyring->capacity) {
		return (LOPGP_OK);
	}
	capacity = keyring->capacity == 0 ? 8 : keyring->capacity;
	while (capacity < count) {
		if (capacity > SIZE_MAX / 2) {
			capacity = count;
			break;
		}
		capacity *= 2;
	}
	if (capacity > SIZE_MAX / sizeof(*keys)) {
		return (LOPGP_EOVERFLOW);
	}
	bytes = capacity * sizeof(*keys);
	keys = realloc(keyring->keys, bytes);
	if (keys == NULL) {
		return (LOPGP_ENOMEM);
	}
	memset(keys + keyring->capacity, 0,
	    (capacity - keyring->capacity) * sizeof(*keys));
	keyring->keys = keys;
	keyring->capacity = capacity;
	return (LOPGP_OK);
}

static int
keyring_rsa(struct lopgp_keyring *keyring,
    const struct lopgp_packet *packet, int subkey)
{
	struct lopgp_slice modulus, exponent;
	struct lopgp_key *key;
	lc_sha1_ctx hash;
	const uint8_t *cursor;
	uint8_t prefix[3];
	size_t remaining;
	int ret;

	if (packet->size < 6 || packet->size > UINT16_MAX ||
	    packet->data[0] != 4) {
		return (LOPGP_EUNSUPPORTED);
	}
	if (packet->data[5] != 1 && packet->data[5] != 2 &&
	    packet->data[5] != 3) {
		return (LOPGP_EUNSUPPORTED);
	}
	cursor = packet->data + 6;
	remaining = packet->size - 6;
	ret = lopgp_mpi(&cursor, &remaining, &modulus);
	if (ret == LOPGP_OK) {
		ret = lopgp_mpi(&cursor, &remaining, &exponent);
	}
	if (ret != LOPGP_OK || remaining != 0 ||
	    modulus.size > LC_BN_MAX_BYTES) {
		return (ret == LOPGP_OK ? LOPGP_EFORMAT : ret);
	}
	ret = keyring_reserve(keyring, keyring->count + 1);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	key = &keyring->keys[keyring->count];
	key->modulus = malloc(modulus.size);
	key->exponent = malloc(exponent.size);
	if (key->modulus == NULL || key->exponent == NULL) {
		free(key->modulus);
		free(key->exponent);
		memset(key, 0, sizeof(*key));
		return (LOPGP_ENOMEM);
	}
	memcpy(key->modulus, modulus.data, modulus.size);
	memcpy(key->exponent, exponent.data, exponent.size);
	key->modulus_size = modulus.size;
	key->exponent_size = exponent.size;
	key->created = lopgp_be32(packet->data + 1);
	key->algorithm = packet->data[5];
	key->subkey = (uint8_t)(subkey != 0);
	prefix[0] = 0x99;
	prefix[1] = (uint8_t)(packet->size >> 8);
	prefix[2] = (uint8_t)packet->size;
	lc_sha1_init(&hash);
	lc_sha1_update(&hash, prefix, sizeof(prefix));
	lc_sha1_update(&hash, packet->data, packet->size);
	lc_sha1_final(&hash, key->fingerprint);
	key->fingerprint_size = LC_SHA1_DIGEST_SIZE;
	memcpy(key->key_id,
	    key->fingerprint + LC_SHA1_DIGEST_SIZE - sizeof(key->key_id),
	    sizeof(key->key_id));
	keyring->count++;
	return (LOPGP_OK);
}

static int
keyring_packets(struct lopgp_keyring *keyring, const void *data, size_t size)
{
	struct lopgp_packet packet;
	struct lopgp_reader reader;
	int ret;

	reader.data = data;
	reader.size = size;
	reader.offset = 0;
	for (;;) {
		ret = lopgp_packet_next(&reader, &packet);
		if (ret == 1) {
			return (LOPGP_OK);
		}
		if (ret != LOPGP_OK) {
			return (ret);
		}
		if (packet.tag == 6 || packet.tag == 14) {
			ret = keyring_rsa(keyring, &packet, packet.tag == 14);
			if (ret == LOPGP_EUNSUPPORTED) {
				ret = LOPGP_OK;
			}
		}
		lopgp_packet_release(&packet);
		if (ret != LOPGP_OK) {
			return (ret);
		}
	}
}

int
lopgp_keyring_parse(const void *data, size_t size,
    struct lopgp_keyring *keyring)
{
	const uint8_t *bytes;
	uint8_t *decoded;
	size_t consumed, decoded_size, offset;
	int armored, ret;

	if (data == NULL || keyring == NULL) {
		return (LOPGP_EINVAL);
	}
	memset(keyring, 0, sizeof(*keyring));
	bytes = data;
	decoded = NULL;
	decoded_size = 0;
	offset = 0;
	while (offset < size && (bytes[offset] == ' ' ||
	    bytes[offset] == '\t' || bytes[offset] == '\r' ||
	    bytes[offset] == '\n')) {
		offset++;
	}
	armored = size - offset >= 15 &&
	    memcmp(bytes + offset, "-----BEGIN PGP ", 15) == 0;
	if (!armored) {
		ret = keyring_packets(keyring, data, size);
		if (ret != LOPGP_OK) {
			goto fail;
		}
	} else {
		while (offset < size) {
			while (offset < size && (bytes[offset] == ' ' ||
			    bytes[offset] == '\t' || bytes[offset] == '\r' ||
			    bytes[offset] == '\n')) {
				offset++;
			}
			if (offset == size) {
				break;
			}
			ret = lopgp_armor_decode(bytes + offset, size - offset,
			    "PUBLIC KEY BLOCK", &decoded, &decoded_size,
			    &consumed);
			if (ret != LOPGP_OK) {
				goto fail;
			}
			ret = keyring_packets(keyring, decoded, decoded_size);
			free(decoded);
			decoded = NULL;
			decoded_size = 0;
			if (ret != LOPGP_OK) {
				goto fail;
			}
			offset += consumed;
		}
	}
	if (keyring->count == 0) {
		lopgp_keyring_free(keyring);
		return (LOPGP_EUNSUPPORTED);
	}
	return (LOPGP_OK);

fail:
	free(decoded);
	lopgp_keyring_free(keyring);
	return (ret);
}

void
lopgp_keyring_free(struct lopgp_keyring *keyring)
{
	size_t i;

	if (keyring == NULL) {
		return;
	}
	for (i = 0; i < keyring->count; i++) {
		free(keyring->keys[i].modulus);
		free(keyring->keys[i].exponent);
	}
	free(keyring->keys);
	memset(keyring, 0, sizeof(*keyring));
}
