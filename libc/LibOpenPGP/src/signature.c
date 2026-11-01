/* !DEFINES!

$define %type openpgp_signature as parsed version four signature packet
$define %type openpgp_hash as supported streaming digest state
$define %func signature_subpacket_length as function with args
	data, size, length, header
$define %func signature_subpackets as function with args
	signature, data, size, hashed
$define %func signature_parse as function with args packet, signature
$define %func signature_key as function with args signature, key
$define %func hash_init as function with args hash, algorithm
$define %func hash_update as procedure with args hash, data, size
$define %func hash_final as function with args hash, digest, size
$define %func hash_text as procedure with args hash, data, size
$define %func signature_digest as function with args
	signature, data, size, digest
$define %func signature_rsa as function with args key, signature, digest
$define %func signature_verify as function with args keyring, data, signature
$define %func verify_packets as function with args
	keyring, data, signatures, type
$define %func clear_line as function with args input, offset, line, newline
$define %func clear_message as function with args message, text, signature
$define %func lopgp_verify_detached as function with args
	keyring, data, signature, result
$define %func lopgp_verify_cleartext as function with args
	keyring, message, text, result

*/

/* !SPACE!

$space %internal signature_subpacket_length, signature_subpackets
$space %internal signature_parse, signature_key
$space %internal hash_init, hash_update, hash_final, hash_text
$space %internal signature_digest, signature_rsa, signature_verify
$space %internal verify_packets, clear_line, clear_message
$space %export lopgp_verify_detached, lopgp_verify_cleartext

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

struct openpgp_signature {
	struct lopgp_slice mpi;
	const uint8_t *hash_head;
	size_t hash_head_size;
	uint8_t issuer_fingerprint[LOPGP_FINGERPRINT_MAX];
	uint8_t issuer_key_id[8];
	size_t issuer_fingerprint_size;
	uint32_t created;
	uint32_t expires;
	uint8_t type;
	uint8_t public_key_algorithm;
	uint8_t hash_algorithm;
	uint8_t hash_left[2];
	int has_key_id;
};

struct openpgp_hash {
	union {
		lc_sha1_ctx sha1;
		lc_sha256_ctx sha256;
		lc_sha384_ctx sha384;
		lc_sha512_ctx sha512;
	} state;
	uint8_t algorithm;
};

static const uint8_t g_sha1_prefix[] = {
	0x30, 0x21, 0x30, 0x09, 0x06, 0x05, 0x2b, 0x0e, 0x03, 0x02,
	0x1a, 0x05, 0x00, 0x04, 0x14
};

static const uint8_t g_sha256_prefix[] = {
	0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
	0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20
};

static const uint8_t g_sha384_prefix[] = {
	0x30, 0x41, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
	0x65, 0x03, 0x04, 0x02, 0x02, 0x05, 0x00, 0x04, 0x30
};

static const uint8_t g_sha512_prefix[] = {
	0x30, 0x51, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
	0x65, 0x03, 0x04, 0x02, 0x03, 0x05, 0x00, 0x04, 0x40
};

static int
signature_subpacket_length(const uint8_t *data, size_t size, size_t *length,
    size_t *header)
{
	unsigned int first;

	if (size == 0) {
		return (LOPGP_EFORMAT);
	}
	first = data[0];
	if (first < 192) {
		*length = first;
		*header = 1;
	} else if (first < 255) {
		if (size < 2) {
			return (LOPGP_EFORMAT);
		}
		*length = ((size_t)(first - 192) << 8) + data[1] + 192;
		*header = 2;
	} else {
		if (size < 5) {
			return (LOPGP_EFORMAT);
		}
		*length = lopgp_be32(data + 1);
		*header = 5;
	}
	if (*length == 0 || *header > size || *length > size - *header) {
		return (LOPGP_EFORMAT);
	}
	return (LOPGP_OK);
}

static int
signature_subpackets(struct openpgp_signature *signature,
    const uint8_t *data, size_t size, int hashed)
{
	const uint8_t *body;
	size_t length, header;
	unsigned int type;
	int critical, known, ret;

	while (size != 0) {
		ret = signature_subpacket_length(data, size, &length, &header);
		if (ret != LOPGP_OK) {
			return (ret);
		}
		body = data + header;
		type = body[0] & 0x7f;
		critical = (body[0] & 0x80) != 0;
		known = type >= 2 && type <= 39;
		if (critical && !known) {
			return (LOPGP_EUNSUPPORTED);
		}
		if (type == 2 && length == 5 && hashed) {
			signature->created = lopgp_be32(body + 1);
		} else if (type == 3 && length == 5 && hashed) {
			signature->expires = lopgp_be32(body + 1);
		} else if (type == 16 && length == 9) {
			memcpy(signature->issuer_key_id, body + 1, 8);
			signature->has_key_id = 1;
		} else if (type == 33 && length >= 2 && body[1] == 4 &&
		    length == 22) {
			memcpy(signature->issuer_fingerprint, body + 2, 20);
			signature->issuer_fingerprint_size = 20;
		}
		data += header + length;
		size -= header + length;
	}
	return (LOPGP_OK);
}

static int
signature_parse(const struct lopgp_packet *packet,
    struct openpgp_signature *signature)
{
	struct lopgp_slice mpi;
	const uint8_t *cursor, *unhashed;
	size_t remaining, hashed_size, unhashed_size;
	int ret;

	if (packet->tag != 2 || packet->size < 12 || packet->data[0] != 4) {
		return (LOPGP_EFORMAT);
	}
	memset(signature, 0, sizeof(*signature));
	signature->type = packet->data[1];
	signature->public_key_algorithm = packet->data[2];
	signature->hash_algorithm = packet->data[3];
	hashed_size = lopgp_be16(packet->data + 4);
	if (hashed_size > packet->size - 6) {
		return (LOPGP_EFORMAT);
	}
	signature->hash_head = packet->data;
	signature->hash_head_size = 6 + hashed_size;
	ret = signature_subpackets(signature, packet->data + 6, hashed_size, 1);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	cursor = packet->data + 6 + hashed_size;
	remaining = packet->size - 6 - hashed_size;
	if (remaining < 2) {
		return (LOPGP_EFORMAT);
	}
	unhashed_size = lopgp_be16(cursor);
	cursor += 2;
	remaining -= 2;
	if (unhashed_size > remaining) {
		return (LOPGP_EFORMAT);
	}
	unhashed = cursor;
	cursor += unhashed_size;
	remaining -= unhashed_size;
	ret = signature_subpackets(signature, unhashed, unhashed_size, 0);
	if (ret != LOPGP_OK || remaining < 2) {
		return (ret == LOPGP_OK ? LOPGP_EFORMAT : ret);
	}
	signature->hash_left[0] = cursor[0];
	signature->hash_left[1] = cursor[1];
	cursor += 2;
	remaining -= 2;
	if (signature->public_key_algorithm != 1 &&
	    signature->public_key_algorithm != 2 &&
	    signature->public_key_algorithm != 3) {
		return (LOPGP_EUNSUPPORTED);
	}
	ret = lopgp_mpi(&cursor, &remaining, &mpi);
	if (ret != LOPGP_OK || remaining != 0) {
		return (ret == LOPGP_OK ? LOPGP_EFORMAT : ret);
	}
	signature->mpi = mpi;
	return (LOPGP_OK);
}

static int
signature_key(const struct openpgp_signature *signature,
    const struct lopgp_key *key)
{
	if (signature->issuer_fingerprint_size != 0) {
		return (key->fingerprint_size ==
		    signature->issuer_fingerprint_size &&
		    lc_memeq(key->fingerprint, signature->issuer_fingerprint,
		    key->fingerprint_size) == 1);
	}
	if (signature->has_key_id) {
		return (lc_memeq(key->key_id, signature->issuer_key_id,
		    8) == 1);
	}
	return (1);
}

static int
hash_init(struct openpgp_hash *hash, uint8_t algorithm)
{
	memset(hash, 0, sizeof(*hash));
	hash->algorithm = algorithm;
	switch (algorithm) {
	case 2:
		lc_sha1_init(&hash->state.sha1);
		break;
	case 8:
		lc_sha256_init(&hash->state.sha256);
		break;
	case 9:
		lc_sha384_init(&hash->state.sha384);
		break;
	case 10:
		lc_sha512_init(&hash->state.sha512);
		break;
	default:
		return (LOPGP_EUNSUPPORTED);
	}
	return (LOPGP_OK);
}

static void
hash_update(struct openpgp_hash *hash, const void *data, size_t size)
{
	switch (hash->algorithm) {
	case 2:
		lc_sha1_update(&hash->state.sha1, data, size);
		break;
	case 8:
		lc_sha256_update(&hash->state.sha256, data, size);
		break;
	case 9:
		lc_sha384_update(&hash->state.sha384, data, size);
		break;
	case 10:
		lc_sha512_update(&hash->state.sha512, data, size);
		break;
	}
}

static int
hash_final(struct openpgp_hash *hash, uint8_t *digest, size_t *size)
{
	switch (hash->algorithm) {
	case 2:
		lc_sha1_final(&hash->state.sha1, digest);
		*size = LC_SHA1_DIGEST_SIZE;
		break;
	case 8:
		lc_sha256_final(&hash->state.sha256, digest);
		*size = LC_SHA256_DIGEST_SIZE;
		break;
	case 9:
		lc_sha384_final(&hash->state.sha384, digest);
		*size = LC_SHA384_DIGEST_SIZE;
		break;
	case 10:
		lc_sha512_final(&hash->state.sha512, digest);
		*size = LC_SHA512_DIGEST_SIZE;
		break;
	default:
		return (LOPGP_EUNSUPPORTED);
	}
	return (LOPGP_OK);
}

static void
hash_text(struct openpgp_hash *hash, const uint8_t *data, size_t size)
{
	static const uint8_t crlf[2] = { '\r', '\n' };
	size_t begin, i;

	begin = 0;
	for (i = 0; i < size; i++) {
		if (data[i] != '\r' && data[i] != '\n') {
			continue;
		}
		hash_update(hash, data + begin, i - begin);
		hash_update(hash, crlf, sizeof(crlf));
		if (data[i] == '\r' && i + 1 < size && data[i + 1] == '\n') {
			i++;
		}
		begin = i + 1;
	}
	if (begin < size) {
		hash_update(hash, data + begin, size - begin);
	}
}

static int
signature_digest(const struct openpgp_signature *signature,
    const uint8_t *data, size_t size, uint8_t *digest, size_t *digest_size)
{
	struct openpgp_hash hash;
	uint8_t trailer[6];
	int ret;

	ret = hash_init(&hash, signature->hash_algorithm);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	if (signature->type == 1) {
		hash_text(&hash, data, size);
	} else {
		hash_update(&hash, data, size);
	}
	hash_update(&hash, signature->hash_head, signature->hash_head_size);
	trailer[0] = 4;
	trailer[1] = 0xff;
	trailer[2] = (uint8_t)(signature->hash_head_size >> 24);
	trailer[3] = (uint8_t)(signature->hash_head_size >> 16);
	trailer[4] = (uint8_t)(signature->hash_head_size >> 8);
	trailer[5] = (uint8_t)signature->hash_head_size;
	hash_update(&hash, trailer, sizeof(trailer));
	return (hash_final(&hash, digest, digest_size));
}

static int
signature_rsa(const struct lopgp_key *key,
    const struct openpgp_signature *signature, const uint8_t *digest,
    size_t digest_size)
{
	uint8_t encoded[LC_BN_MAX_BYTES];
	uint8_t recovered[LC_BN_MAX_BYTES];
	const uint8_t *prefix;
	size_t prefix_size, padding, expected;
	int ret;

	if (key->modulus_size > sizeof(encoded) ||
	    signature->mpi.size > key->modulus_size) {
		return (LOPGP_EUNSUPPORTED);
	}
	switch (signature->hash_algorithm) {
	case 2:
		prefix = g_sha1_prefix;
		prefix_size = sizeof(g_sha1_prefix);
		break;
	case 8:
		prefix = g_sha256_prefix;
		prefix_size = sizeof(g_sha256_prefix);
		break;
	case 9:
		prefix = g_sha384_prefix;
		prefix_size = sizeof(g_sha384_prefix);
		break;
	case 10:
		prefix = g_sha512_prefix;
		prefix_size = sizeof(g_sha512_prefix);
		break;
	default:
		return (LOPGP_EUNSUPPORTED);
	}
	expected = prefix_size + digest_size;
	if (key->modulus_size < expected + 11) {
		return (LOPGP_EVERIFY);
	}
	memset(encoded, 0, key->modulus_size);
	memcpy(encoded + key->modulus_size - signature->mpi.size,
	    signature->mpi.data, signature->mpi.size);
	ret = lc_rsa_public(key->modulus, key->modulus_size, key->exponent,
	    key->exponent_size, encoded, recovered, key->modulus_size);
	if (ret != 0 || recovered[0] != 0 || recovered[1] != 1) {
		return (LOPGP_EVERIFY);
	}
	padding = 2;
	while (padding < key->modulus_size && recovered[padding] == 0xff) {
		padding++;
	}
	if (padding < 10 || padding >= key->modulus_size ||
	    recovered[padding] != 0 ||
	    key->modulus_size - padding - 1 != expected) {
		return (LOPGP_EVERIFY);
	}
	padding++;
	if (lc_memeq(recovered + padding, prefix, prefix_size) != 1 ||
	    lc_memeq(recovered + padding + prefix_size, digest,
	    digest_size) != 1) {
		return (LOPGP_EVERIFY);
	}
	return (LOPGP_OK);
}

static int
signature_verify(const struct lopgp_keyring *keyring, const uint8_t *data,
    size_t size, const struct openpgp_signature *signature,
    struct lopgp_result *result)
{
	uint8_t digest[LC_SHA512_DIGEST_SIZE];
	size_t digest_size, i;
	int matched, ret;

	ret = signature_digest(signature, data, size, digest, &digest_size);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	if (digest[0] != signature->hash_left[0] ||
	    digest[1] != signature->hash_left[1]) {
		return (LOPGP_EVERIFY);
	}
	matched = 0;
	for (i = 0; i < keyring->count; i++) {
		if (!signature_key(signature, &keyring->keys[i])) {
			continue;
		}
		matched = 1;
		ret = signature_rsa(&keyring->keys[i], signature, digest,
		    digest_size);
		if (ret == LOPGP_OK) {
			memset(result, 0, sizeof(*result));
			memcpy(result->fingerprint,
			    keyring->keys[i].fingerprint,
			    keyring->keys[i].fingerprint_size);
			memcpy(result->key_id, keyring->keys[i].key_id, 8);
			result->fingerprint_size =
			    keyring->keys[i].fingerprint_size;
			result->signature_created = signature->created;
			result->signature_expires = signature->expires;
			result->public_key_algorithm =
			    signature->public_key_algorithm;
			result->hash_algorithm = signature->hash_algorithm;
			return (LOPGP_OK);
		}
	}
	return (matched ? LOPGP_EVERIFY : LOPGP_ENOKEY);
}

static int
verify_packets(const struct lopgp_keyring *keyring, const uint8_t *data,
    size_t size, const uint8_t *packets, size_t packets_size,
    uint8_t expected_type, struct lopgp_result *result)
{
	struct openpgp_signature signature;
	struct lopgp_packet packet;
	struct lopgp_reader reader;
	int best, saw, ret;

	reader.data = packets;
	reader.size = packets_size;
	reader.offset = 0;
	best = LOPGP_EUNSUPPORTED;
	saw = 0;
	for (;;) {
		ret = lopgp_packet_next(&reader, &packet);
		if (ret == 1) {
			break;
		}
		if (ret != LOPGP_OK) {
			return (ret);
		}
		if (packet.tag != 2) {
			lopgp_packet_release(&packet);
			return (LOPGP_EFORMAT);
		}
		ret = signature_parse(&packet, &signature);
		if (ret == LOPGP_OK && signature.type != expected_type) {
			ret = LOPGP_EUNSUPPORTED;
		}
		if (ret == LOPGP_OK) {
			saw = 1;
			ret = signature_verify(keyring, data, size, &signature,
			    result);
		}
		lopgp_packet_release(&packet);
		if (ret == LOPGP_OK) {
			return (LOPGP_OK);
		}
		if (ret == LOPGP_EVERIFY || ret == LOPGP_ENOKEY) {
			best = ret;
		} else if (best == LOPGP_EUNSUPPORTED &&
		    ret != LOPGP_EUNSUPPORTED) {
			best = ret;
		}
	}
	return (saw ? best : LOPGP_EUNSUPPORTED);
}

static int
clear_line(struct lopgp_slice input, size_t *offset,
    struct lopgp_slice *line, int *newline)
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
	*newline = end < input.size;
	*offset = *newline ? end + 1 : end;
	if (end > begin && input.data[end - 1] == '\r') {
		end--;
	}
	line->data = input.data + begin;
	line->size = end - begin;
	return (LOPGP_OK);
}

static int
clear_message(const void *message, size_t size, uint8_t **text,
    size_t *text_size, struct lopgp_slice *signature)
{
	static const char begin[] = "-----BEGIN PGP SIGNED MESSAGE-----";
	static const char sig[] = "-----BEGIN PGP SIGNATURE-----";
	struct lopgp_slice input, line;
	uint8_t *output;
	size_t offset, used, line_start;
	int has_hash, headers, newline, ret;

	input.data = message;
	input.size = size;
	offset = 0;
	ret = clear_line(input, &offset, &line, &newline);
	if (ret != LOPGP_OK || line.size != sizeof(begin) - 1 ||
	    memcmp(line.data, begin, sizeof(begin) - 1) != 0 || !newline) {
		return (LOPGP_EFORMAT);
	}
	has_hash = 0;
	headers = 1;
	while (headers && (ret = clear_line(input, &offset, &line,
	    &newline)) == LOPGP_OK) {
		if (line.size == 0) {
			headers = 0;
		} else if (line.size > 6 &&
		    memcmp(line.data, "Hash: ", 6) == 0) {
			has_hash = 1;
		} else {
			return (LOPGP_EFORMAT);
		}
	}
	if (headers || !has_hash) {
		return (LOPGP_EFORMAT);
	}
	output = malloc(size == 0 ? 1 : size);
	if (output == NULL) {
		return (LOPGP_ENOMEM);
	}
	used = 0;
	for (;;) {
		line_start = offset;
		ret = clear_line(input, &offset, &line, &newline);
		if (ret != LOPGP_OK) {
			free(output);
			return (LOPGP_EFORMAT);
		}
		if (line.size == sizeof(sig) - 1 &&
		    memcmp(line.data, sig, sizeof(sig) - 1) == 0) {
			signature->data = input.data + line_start;
			signature->size = input.size - line_start;
			break;
		}
		if (line.size != 0 && line.data[0] == '-') {
			if (line.size < 2 || line.data[1] != ' ') {
				free(output);
				return (LOPGP_EFORMAT);
			}
			line.data += 2;
			line.size -= 2;
		}
		memcpy(output + used, line.data, line.size);
		used += line.size;
		if (newline) {
			output[used++] = '\n';
		}
	}
	*text = output;
	*text_size = used;
	return (LOPGP_OK);
}

int
lopgp_verify_detached(const struct lopgp_keyring *keyring, const void *data,
    size_t size, const void *signature, size_t signature_size,
    struct lopgp_result *result)
{
	uint8_t *decoded;
	size_t consumed, decoded_size;
	int armored, ret;

	if (keyring == NULL || data == NULL || signature == NULL ||
	    result == NULL) {
		return (LOPGP_EINVAL);
	}
	decoded = NULL;
	decoded_size = 0;
	armored = signature_size >= 15 &&
	    memcmp(signature, "-----BEGIN PGP ", 15) == 0;
	if (armored) {
		ret = lopgp_armor_decode(signature, signature_size, "SIGNATURE",
		    &decoded, &decoded_size, &consumed);
		if (ret != LOPGP_OK) {
			return (ret);
		}
		signature = decoded;
		signature_size = decoded_size;
	}
	ret = verify_packets(keyring, data, size, signature, signature_size, 0,
	    result);
	free(decoded);
	return (ret);
}

int
lopgp_verify_cleartext(const struct lopgp_keyring *keyring,
    const void *message, size_t size, uint8_t **text, size_t *text_size,
    struct lopgp_result *result)
{
	struct lopgp_slice signature;
	uint8_t *decoded, *plain;
	size_t consumed, decoded_size, plain_size;
	int ret;

	if (keyring == NULL || message == NULL || text == NULL ||
	    text_size == NULL || result == NULL) {
		return (LOPGP_EINVAL);
	}
	*text = NULL;
	*text_size = 0;
	ret = clear_message(message, size, &plain, &plain_size, &signature);
	if (ret != LOPGP_OK) {
		return (ret);
	}
	decoded = NULL;
	decoded_size = 0;
	ret = lopgp_armor_decode(signature.data, signature.size, "SIGNATURE",
	    &decoded, &decoded_size, &consumed);
	if (ret == LOPGP_OK) {
		ret = verify_packets(keyring, plain,
		    plain_size != 0 && plain[plain_size - 1] == '\n' ?
		    plain_size - 1 : plain_size, decoded,
		    decoded_size, 1, result);
	}
	free(decoded);
	if (ret != LOPGP_OK) {
		free(plain);
		return (ret);
	}
	*text = plain;
	*text_size = plain_size;
	return (LOPGP_OK);
}
