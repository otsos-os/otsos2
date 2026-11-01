/* !DEFINES!

$define %type tls_key_schedule as TLS 1.3 key schedule state
$define %func ks_empty_hash as function with args hash, uint8_t *
$define %func ks_extract as function with args hash, prk, salt, salt length, ikm, ikm length
$define %func ks_traffic as function with args ks, secret, label, uint8_t *
$define %func tls_ks_init as procedure with args tls_key_schedule *, uint16_t
$define %func tls_ks_update as procedure with args tls_key_schedule *, const void *, size_t
$define %func tls_ks_hash as function with args const tls_key_schedule *, uint8_t *
$define %func tls_ks_early as function with args tls_key_schedule *, const void *, size_t
$define %func tls_ks_handshake as function with args tls_key_schedule *, const void *, size_t
$define %func tls_ks_master as function with args tls_key_schedule *
$define %func tls_ks_handshake_traffic as function with args const tls_key_schedule *, const char *, uint8_t *
$define %func tls_ks_application_traffic as function with args const tls_key_schedule *, const char *, uint8_t *
$define %func tls_ks_wipe as procedure with args tls_key_schedule *

*/

/* !SPACE!

$space %internal ks_empty_hash, ks_extract, ks_traffic
$space %export tls_ks_init, tls_ks_update, tls_ks_hash
$space %export tls_ks_early, tls_ks_handshake, tls_ks_master
$space %export tls_ks_handshake_traffic, tls_ks_application_traffic
$space %export tls_ks_wipe

*/

/*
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
 * SUBSTITUTE GOODS OR SERVICES; LOSS, USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * TLS 1.3 key schedule, RFC 8446 section 7.1.
 *
 *           0
 *           |
 *   PSK ->  HKDF-Extract = Early Secret
 *           |
 *           +-----> Derive-Secret(., "ext binder" | "res binder", "")
 *           +-----> Derive-Secret(., "c e traffic", ClientHello)
 *           |
 *     Derive-Secret(., "derived", "")
 *           |
 * (EC)DHE -> HKDF-Extract = Handshake Secret
 *           |
 *           +-----> Derive-Secret(., "c hs traffic", ClientHello..ServerHello)
 *           +-----> Derive-Secret(., "s hs traffic", ClientHello..ServerHello)
 *           |
 *     Derive-Secret(., "derived", "")
 *           |
 *      0 -> HKDF-Extract = Master Secret
 *           |
 *           +-----> Derive-Secret(., "c ap traffic", CH..server Fin)
 *           +-----> Derive-Secret(., "s ap traffic", CH..server Fin)
 *           +-----> Derive-Secret(., "exp master", CH..server Fin)
 *           +-----> Derive-Secret(., "res master", CH..client Fin)
 *
 * Every "derived" step is taken over the hash of the empty message, which
 * is why ks_empty_hash exists: it is the transcript of "no messages yet",
 * not of the messages exchanged so far.
 */

#include "libtls_int.h"

#include <libcrypto.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int
ks_empty_hash(uint16_t hash, uint8_t *out)
{
	tls_transcript_t	transcript;
	int			ret;

	tls_transcript_init(&transcript, hash);
	ret = tls_transcript_hash(&transcript, out);
	lc_wipe(&transcript, sizeof(transcript));
	return (ret);
}

static int
ks_extract(uint16_t hash, uint8_t *prk, const void *salt, size_t salt_len,
    const void *ikm, size_t ikm_len)
{
	const tls_hash_ops_t	*ops;
	int			ret;

	ops = tls_hash_ops(hash);
	if (ops == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	ret = ops->extract(prk, salt, salt_len, ikm, ikm_len);
	if (ret != 0) {
		return (TLS_ERR_CRYPTO);
	}
	return (TLS_OK);
}

static int
ks_traffic(const tls_key_schedule_t *ks, const uint8_t *secret,
    const char *label, uint8_t *out)
{
	uint8_t	hashval[LC_SHA512_DIGEST_SIZE];
	int	ret;

	if (ks == NULL || secret == NULL || label == NULL || out == NULL) {
		return (TLS_ERR_INVAL);
	}
	ret = tls_ks_hash(ks, hashval);
	if (ret == TLS_OK) {
		ret = tls_derive_secret(ks->hash, out, secret, label,
		    hashval);
	}
	lc_wipe(hashval, sizeof(hashval));
	return (ret);
}

void
tls_ks_init(tls_key_schedule_t *ks, uint16_t hash)
{
	if (ks == NULL) {
		return;
	}
	memset(ks, 0, sizeof(*ks));
	ks->hash = hash;
	tls_transcript_init(&ks->transcript, hash);
}

void
tls_ks_update(tls_key_schedule_t *ks, const void *data, size_t len)
{
	if (ks == NULL) {
		return;
	}
	tls_transcript_update(&ks->transcript, data, len);
}

int
tls_ks_hash(const tls_key_schedule_t *ks, uint8_t *out)
{
	if (ks == NULL) {
		return (TLS_ERR_INVAL);
	}
	return (tls_transcript_hash(&ks->transcript, out));
}

/*
 * Early Secret = HKDF-Extract(0, PSK).  With no PSK the input keying
 * material is Hash.length zero bytes, which is the value RFC 8446 assigns
 * to an absent pre-shared key.
 */
int
tls_ks_early(tls_key_schedule_t *ks, const void *psk, size_t psk_len)
{
	uint8_t	zeros[LC_SHA512_DIGEST_SIZE];
	size_t	len;
	int	ret;

	if (ks == NULL || (psk == NULL && psk_len != 0)) {
		return (TLS_ERR_INVAL);
	}
	len = tls_hash_len(ks->hash);
	if (len == 0) {
		return (TLS_ERR_UNSUPPORTED);
	}
	memset(zeros, 0, sizeof(zeros));
	if (psk == NULL) {
		ret = ks_extract(ks->hash, ks->early, NULL, 0, zeros, len);
	} else {
		ret = ks_extract(ks->hash, ks->early, NULL, 0, psk, psk_len);
	}
	lc_wipe(zeros, sizeof(zeros));
	return (ret);
}

/*
 * Handshake Secret = HKDF-Extract(Derive-Secret(Early, "derived", ""),
 * (EC)DHE shared secret).
 */
int
tls_ks_handshake(tls_key_schedule_t *ks, const void *shared,
    size_t shared_len)
{
	uint8_t	empty[LC_SHA512_DIGEST_SIZE];
	uint8_t	derived[TLS_SECRET_MAX];
	size_t	len;
	int	ret;

	if (ks == NULL || (shared == NULL && shared_len != 0)) {
		return (TLS_ERR_INVAL);
	}
	len = tls_hash_len(ks->hash);
	if (len == 0) {
		return (TLS_ERR_UNSUPPORTED);
	}
	ret = ks_empty_hash(ks->hash, empty);
	if (ret == TLS_OK) {
		ret = tls_derive_secret(ks->hash, derived, ks->early,
		    "derived", empty);
	}
	if (ret == TLS_OK) {
		ret = ks_extract(ks->hash, ks->handshake, derived, len,
		    shared, shared_len);
	}
	lc_wipe(empty, sizeof(empty));
	lc_wipe(derived, sizeof(derived));
	return (ret);
}

/*
 * Master Secret = HKDF-Extract(Derive-Secret(Handshake, "derived", ""),
 * 0), where the input keying material is Hash.length zero bytes.
 */
int
tls_ks_master(tls_key_schedule_t *ks)
{
	uint8_t	empty[LC_SHA512_DIGEST_SIZE];
	uint8_t	derived[TLS_SECRET_MAX];
	uint8_t	zeros[LC_SHA512_DIGEST_SIZE];
	size_t	len;
	int	ret;

	if (ks == NULL) {
		return (TLS_ERR_INVAL);
	}
	len = tls_hash_len(ks->hash);
	if (len == 0) {
		return (TLS_ERR_UNSUPPORTED);
	}
	memset(zeros, 0, sizeof(zeros));
	ret = ks_empty_hash(ks->hash, empty);
	if (ret == TLS_OK) {
		ret = tls_derive_secret(ks->hash, derived, ks->handshake,
		    "derived", empty);
	}
	if (ret == TLS_OK) {
		ret = ks_extract(ks->hash, ks->master, derived, len, zeros,
		    len);
	}
	lc_wipe(empty, sizeof(empty));
	lc_wipe(derived, sizeof(derived));
	lc_wipe(zeros, sizeof(zeros));
	return (ret);
}

int
tls_ks_handshake_traffic(const tls_key_schedule_t *ks, const char *label,
    uint8_t *out)
{
	if (ks == NULL) {
		return (TLS_ERR_INVAL);
	}
	return (ks_traffic(ks, ks->handshake, label, out));
}

int
tls_ks_application_traffic(const tls_key_schedule_t *ks, const char *label,
    uint8_t *out)
{
	if (ks == NULL) {
		return (TLS_ERR_INVAL);
	}
	return (ks_traffic(ks, ks->master, label, out));
}

void
tls_ks_wipe(tls_key_schedule_t *ks)
{
	if (ks != NULL) {
		lc_wipe(ks, sizeof(*ks));
	}
}
