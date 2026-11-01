/* !DEFINES!

$define %type tls_hash_state as union of every hash state TLS uses
$define %type tls_transcript as running handshake transcript hash
$define %type tls_hash_ops as hash operations the key schedule needs
$define %func hash_sha256_init as procedure with args tls_hash_state *
$define %func hash_sha256_update as procedure with args tls_hash_state *, const void *, size_t
$define %func hash_sha256_final as procedure with args tls_hash_state *, uint8_t *
$define %func hash_sha384_init as procedure with args tls_hash_state *
$define %func hash_sha384_update as procedure with args tls_hash_state *, const void *, size_t
$define %func hash_sha384_final as procedure with args tls_hash_state *, uint8_t *
$define %func hkdf_sha256_extract as function with args prk, salt, salt length, ikm, ikm length
$define %func hkdf_sha256_expand as function with args out, out length, prk, info, info length
$define %func hkdf_sha384_extract as function with args prk, salt, salt length, ikm, ikm length
$define %func hkdf_sha384_expand as function with args out, out length, prk, info, info length
$define %func hkdf_sha512_extract as function with args prk, salt, salt length, ikm, ikm length
$define %func hkdf_sha512_expand as function with args out, out length, prk, info, info length
$define %func tls_hash_ops as function with args uint16_t
$define %func tls_hash_len as function with args uint16_t
$define %func tls_transcript_init as procedure with args tls_transcript *, uint16_t
$define %func tls_transcript_update as procedure with args tls_transcript *, const void *, size_t
$define %func tls_transcript_hash as function with args const tls_transcript *, uint8_t *
$define %func tls_hkdf_expand_label as function with args hash, out, out length, secret, label, context, context length
$define %func tls_derive_secret as function with args hash, out, secret, label, transcript hash

*/

/* !SPACE!

$space %internal hash_sha256_init, hash_sha256_update, hash_sha256_final
$space %internal hash_sha384_init, hash_sha384_update, hash_sha384_final
$space %internal hkdf_sha256_extract, hkdf_sha256_expand
$space %internal hkdf_sha384_extract, hkdf_sha384_expand
$space %internal hkdf_sha512_extract, hkdf_sha512_expand
$space %internal tls_hash_ops
$space %export tls_hash_len
$space %export tls_transcript_init, tls_transcript_update
$space %export tls_transcript_hash
$space %export tls_hkdf_expand_label, tls_derive_secret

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
 * Hash plumbing shared by the whole library: the transcript, the labelled
 * HKDF expansion of RFC 8446 section 7.1, and Derive-Secret, which is just
 * HKDF-Expand-Label with the current transcript hash as the context and
 * Hash.length as the output length.
 */

#include "libtls_int.h"

#include <libcrypto.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void
hash_sha256_init(tls_hash_state_t *state)
{
	lc_sha256_init(&state->sha256);
}

static void
hash_sha256_update(tls_hash_state_t *state, const void *data, size_t len)
{
	lc_sha256_update(&state->sha256, data, len);
}

static void
hash_sha256_final(tls_hash_state_t *state, uint8_t *out)
{
	lc_sha256_final(&state->sha256, out);
}

static void
hash_sha384_init(tls_hash_state_t *state)
{
	lc_sha384_init(&state->sha384);
}

static void
hash_sha384_update(tls_hash_state_t *state, const void *data, size_t len)
{
	lc_sha384_update(&state->sha384, data, len);
}

static void
hash_sha384_final(tls_hash_state_t *state, uint8_t *out)
{
	lc_sha384_final(&state->sha384, out);
}

static void
hash_sha512_init(tls_hash_state_t *state)
{
	lc_sha512_init(&state->sha512);
}

static void
hash_sha512_update(tls_hash_state_t *state, const void *data, size_t len)
{
	lc_sha512_update(&state->sha512, data, len);
}

static void
hash_sha512_final(tls_hash_state_t *state, uint8_t *out)
{
	lc_sha512_final(&state->sha512, out);
}

static int
hkdf_sha512_extract(uint8_t *prk, const void *salt, size_t salt_len,
    const void *ikm, size_t ikm_len)
{
	return (lc_hkdf_sha512_extract(prk, salt, salt_len, ikm, ikm_len));
}

static int
hkdf_sha512_expand(uint8_t *out, size_t out_len, const uint8_t *prk,
    const void *info, size_t info_len)
{
	return (lc_hkdf_sha512_expand(out, out_len, prk, info, info_len));
}

static int
hkdf_sha256_extract(uint8_t *prk, const void *salt, size_t salt_len,
    const void *ikm, size_t ikm_len)
{
	return (lc_hkdf_sha256_extract(prk, salt, salt_len, ikm, ikm_len));
}

static int
hkdf_sha256_expand(uint8_t *out, size_t out_len, const uint8_t *prk,
    const void *info, size_t info_len)
{
	return (lc_hkdf_sha256_expand(out, out_len, prk, info, info_len));
}

static int
hkdf_sha384_extract(uint8_t *prk, const void *salt, size_t salt_len,
    const void *ikm, size_t ikm_len)
{
	return (lc_hkdf_sha384_extract(prk, salt, salt_len, ikm, ikm_len));
}

static int
hkdf_sha384_expand(uint8_t *out, size_t out_len, const uint8_t *prk,
    const void *info, size_t info_len)
{
	return (lc_hkdf_sha384_expand(out, out_len, prk, info, info_len));
}

static const tls_hash_ops_t	g_hash_sha256 = {
	LC_SHA256_DIGEST_SIZE,
	hash_sha256_init,
	hash_sha256_update,
	hash_sha256_final,
	hkdf_sha256_extract,
	hkdf_sha256_expand
};

static const tls_hash_ops_t	g_hash_sha384 = {
	LC_SHA384_DIGEST_SIZE,
	hash_sha384_init,
	hash_sha384_update,
	hash_sha384_final,
	hkdf_sha384_extract,
	hkdf_sha384_expand
};

static const tls_hash_ops_t	g_hash_sha512 = {
	LC_SHA512_DIGEST_SIZE,
	hash_sha512_init,
	hash_sha512_update,
	hash_sha512_final,
	hkdf_sha512_extract,
	hkdf_sha512_expand
};

const tls_hash_ops_t *
tls_hash_ops(uint16_t hash)
{
	if (hash == TLS_HASH_SHA256) {
		return (&g_hash_sha256);
	}
	if (hash == TLS_HASH_SHA384) {
		return (&g_hash_sha384);
	}
	if (hash == TLS_HASH_SHA512) {
		return (&g_hash_sha512);
	}
	return (NULL);
}

size_t
tls_hash_len(uint16_t hash)
{
	const tls_hash_ops_t	*ops;

	ops = tls_hash_ops(hash);
	if (ops == NULL) {
		return (0);
	}
	return (ops->digest_len);
}

void
tls_transcript_init(tls_transcript_t *transcript, uint16_t hash)
{
	const tls_hash_ops_t	*ops;

	if (transcript == NULL) {
		return;
	}
	memset(transcript, 0, sizeof(*transcript));
	transcript->hash = hash;
	ops = tls_hash_ops(hash);
	if (ops != NULL) {
		ops->init(&transcript->state);
	}
}

void
tls_transcript_update(tls_transcript_t *transcript, const void *data,
    size_t len)
{
	const tls_hash_ops_t	*ops;

	if (transcript == NULL) {
		return;
	}
	ops = tls_hash_ops(transcript->hash);
	if (ops != NULL) {
		ops->update(&transcript->state, data, len);
	}
}

/*
 * The running transcript must survive a snapshot, because the key
 * schedule reads the hash at several points while handshake messages keep
 * arriving.  The state is copied and the copy is finalised.
 */
int
tls_transcript_hash(const tls_transcript_t *transcript, uint8_t *out)
{
	const tls_hash_ops_t	*ops;
	tls_hash_state_t	copy;

	if (transcript == NULL || out == NULL) {
		return (TLS_ERR_INVAL);
	}
	ops = tls_hash_ops(transcript->hash);
	if (ops == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	copy = transcript->state;
	ops->final(&copy, out);
	lc_wipe(&copy, sizeof(copy));
	return (TLS_OK);
}

/*
 * HKDF-Expand-Label (RFC 8446 section 7.1).  The info parameter is the
 * HkdfLabel structure, serialised exactly as the RFC draws it: a two byte
 * output length, a length prefixed label carrying the "tls13 " prefix,
 * and a length prefixed context.  The length field is two bytes wide,
 * which is why the output of a single expansion cannot exceed 65535.
 */
int
tls_hkdf_expand_label(uint16_t hash, uint8_t *out, size_t out_len,
    const uint8_t *secret, const char *label, const void *context,
    size_t context_len)
{
	const tls_hash_ops_t	*ops;
	uint8_t			info[TLS_HKDF_INFO_MAX];
	size_t			label_len, off;
	int			ret;

	if (out == NULL || secret == NULL || label == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (context == NULL && context_len != 0) {
		return (TLS_ERR_INVAL);
	}
	if (out_len == 0 || out_len > 65535) {
		return (TLS_ERR_INVAL);
	}
	ops = tls_hash_ops(hash);
	if (ops == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	label_len = strlen(label);
	if (label_len > TLS_HKDF_LABEL_MAX || context_len > 255) {
		return (TLS_ERR_INVAL);
	}

	off = 0;
	info[off] = (uint8_t)(out_len >> 8);
	info[off + 1] = (uint8_t)out_len;
	off += 2;
	info[off] = (uint8_t)(6 + label_len);
	off += 1;
	memcpy(info + off, "tls13 ", 6);
	off += 6;
	memcpy(info + off, label, label_len);
	off += label_len;
	info[off] = (uint8_t)context_len;
	off += 1;
	if (context_len != 0) {
		memcpy(info + off, context, context_len);
		off += context_len;
	}

	ret = ops->expand(out, out_len, secret, info, off);
	lc_wipe(info, sizeof(info));
	if (ret != 0) {
		return (TLS_ERR_CRYPTO);
	}
	return (TLS_OK);
}

/*
 * Derive-Secret(Secret, Label, Messages) from RFC 8446 section 7.1, with
 * the caller passing Transcript-Hash(Messages) rather than the messages
 * themselves.  The output is always Hash.length bytes.
 */
int
tls_derive_secret(uint16_t hash, uint8_t *out, const uint8_t *secret,
    const char *label, const void *transcript_hash)
{
	size_t	len;

	len = tls_hash_len(hash);
	if (len == 0 || out == NULL || secret == NULL || label == NULL ||
	    transcript_hash == NULL) {
		return (TLS_ERR_INVAL);
	}
	return (tls_hkdf_expand_label(hash, out, len, secret, label,
	    transcript_hash, len));
}
