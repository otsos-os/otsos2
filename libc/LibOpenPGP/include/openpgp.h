/* !DEFINES!

$define %type lopgp_key as owned trusted OpenPGP public key
$define %type lopgp_keyring as owned collection of trusted public keys
$define %type lopgp_result as verified signature identity and metadata
$define %func lopgp_keyring_parse as function with args data, size, keyring
$define %func lopgp_keyring_free as procedure with args keyring
$define %func lopgp_verify_detached as function with args
	keyring, data, signature, result
$define %func lopgp_verify_cleartext as function with args
	keyring, signed message, text, result
$define %func lopgp_free as procedure with args pointer
$define %func lopgp_error as function with args error

*/

/* !SPACE!

$space %export lopgp_key, lopgp_keyring, lopgp_result
$space %export lopgp_keyring_parse, lopgp_keyring_free
$space %export lopgp_verify_detached, lopgp_verify_cleartext
$space %export lopgp_free, lopgp_error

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

#ifndef OPENPGP_H
#define OPENPGP_H

#include <stddef.h>
#include <stdint.h>

#define LOPGP_OK		0
#define LOPGP_EINVAL		-1
#define LOPGP_EFORMAT		-2
#define LOPGP_EUNSUPPORTED	-3
#define LOPGP_ENOMEM		-4
#define LOPGP_EVERIFY		-5
#define LOPGP_ENOKEY		-6
#define LOPGP_EOVERFLOW		-7

#define LOPGP_FINGERPRINT_MAX	32

struct lopgp_key {
	uint8_t *modulus;
	uint8_t *exponent;
	size_t modulus_size;
	size_t exponent_size;
	uint8_t fingerprint[LOPGP_FINGERPRINT_MAX];
	uint8_t key_id[8];
	size_t fingerprint_size;
	uint32_t created;
	uint8_t algorithm;
	uint8_t subkey;
};

struct lopgp_keyring {
	struct lopgp_key *keys;
	size_t count;
	size_t capacity;
};

struct lopgp_result {
	uint8_t fingerprint[LOPGP_FINGERPRINT_MAX];
	uint8_t key_id[8];
	size_t fingerprint_size;
	uint32_t signature_created;
	uint32_t signature_expires;
	uint8_t public_key_algorithm;
	uint8_t hash_algorithm;
};

int	lopgp_keyring_parse(const void *data, size_t size,
	    struct lopgp_keyring *keyring);
void	lopgp_keyring_free(struct lopgp_keyring *keyring);
int	lopgp_verify_detached(const struct lopgp_keyring *keyring,
	    const void *data, size_t size, const void *signature,
	    size_t signature_size, struct lopgp_result *result);
int	lopgp_verify_cleartext(const struct lopgp_keyring *keyring,
	    const void *message, size_t size, uint8_t **text, size_t *text_size,
	    struct lopgp_result *result);
void	lopgp_free(void *pointer);
const char *lopgp_error(int error);

#endif
