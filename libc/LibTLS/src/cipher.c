/* !DEFINES!

$define %type tls_suite as TLS 1.3 cipher suite description
$define %type tls_record_keys as traffic keys and sequence for one direction
$define %func aead_seal as function with args aead, key, key length, nonce, aad, aad length, plaintext, plaintext length, ciphertext, tag
$define %func aead_open as function with args aead, key, key length, nonce, aad, aad length, ciphertext, ciphertext length, tag, plaintext
$define %func record_limit as function with args uint16_t
$define %func record_nonce as procedure with args keys, sequence, uint8_t *
$define %func tls_suite_count as function with args void
$define %func tls_suite_at as function with args size_t
$define %func tls_suite_find as function with args uint16_t
$define %func tls_record_keys_init as function with args tls_record_keys *, const tls_suite *, const uint8_t *
$define %func tls_record_keys_wipe as procedure with args tls_record_keys *
$define %func tls_record_aad as procedure with args uint8_t *, uint8_t, size_t
$define %func tls_record_seal as function with args keys, opaque type, plaintext, plaintext length, ciphertext, tag
$define %func tls_record_open as function with args keys, opaque type, ciphertext, ciphertext length, tag, plaintext
$define %func record12_aad as procedure with args keys, type, fragment length, uint8_t *
$define %func record12_nonce as procedure with args keys, explicit, uint8_t *
$define %func tls_record12_keys_init as procedure with args keys, const tls_suite_t *, key, iv
$define %func tls_record12_wipe as procedure with args keys
$define %func tls_record12_seal as function with args keys, type, plaintext, plaintext length, out, out length
$define %func tls_record12_open as function with args keys, type, fragment, fragment length, plaintext

*/

/* !SPACE!

$space %internal aead_seal, aead_open, record_limit, record_nonce
$space %internal record12_aad, record12_nonce
$space %export tls_suite_count, tls_suite_at, tls_suite_find
$space %export tls_record_keys_init, tls_record_keys_wipe
$space %export tls_record_aad, tls_record_seal, tls_record_open
$space %export tls_record12_keys_init, tls_record12_wipe
$space %export tls_record12_seal, tls_record12_open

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
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Record protection for TLS 1.3 (RFC 8446 section 5.2 and 5.3):
 *
 *   - the AEAD key and the static IV come from the traffic secret through
 *     HKDF-Expand-Label with the labels "key" and "iv";
 *   - each record nonce is the static IV with the 64 bit record sequence
 *     number exclusive-ored into the low end;
 *   - the additional data is the five byte record header, and its length
 *     field counts the ciphertext plus the tag.
 *
 * The suites are listed in preference order.  ChaCha20-Poly1305 comes
 * first because the AES in LibCrypto is a byte oriented implementation
 * with no use of AES-NI, which makes ChaCha20 the faster of the two on
 * this system.
 */

#include "libtls_int.h"

#include <libcrypto.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * The table is ordered by preference and the TLS 1.3 suites come first, so
 * a server that can do both negotiates the newer version, exactly as a
 * browser offering both does.  iv_len is the length of the static IV: the
 * twelve bytes every TLS 1.3 suite takes, four bytes of AES-GCM salt plus
 * eight on the wire under TLS 1.2, or the full twelve bytes a TLS 1.2
 * ChaCha20-Poly1305 record exclusive-ors its sequence number with.
 */
static const tls_suite_t	g_suites[] = {
	{
		TLS_SUITE_CHACHA20_POLY1305_SHA256,
		"TLS_CHACHA20_POLY1305_SHA256",
		TLS_VERSION_1_3,
		TLS_AEAD_CHACHA20_POLY1305,
		TLS_HASH_SHA256,
		32, 12, 16, 32
	},
	{
		TLS_SUITE_AES_128_GCM_SHA256,
		"TLS_AES_128_GCM_SHA256",
		TLS_VERSION_1_3,
		TLS_AEAD_AES_128_GCM,
		TLS_HASH_SHA256,
		16, 12, 16, 32
	},
	{
		TLS_SUITE_AES_256_GCM_SHA384,
		"TLS_AES_256_GCM_SHA384",
		TLS_VERSION_1_3,
		TLS_AEAD_AES_256_GCM,
		TLS_HASH_SHA384,
		32, 12, 16, 48
	},
	{
		TLS_SUITE_ECDHE_ECDSA_CHACHA20_POLY1305_SHA256,
		"TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256",
		TLS_VERSION_1_2,
		TLS_AEAD_CHACHA20_POLY1305,
		TLS_HASH_SHA256,
		32, 12, 16, 32
	},
	{
		TLS_SUITE_ECDHE_RSA_CHACHA20_POLY1305_SHA256,
		"TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256",
		TLS_VERSION_1_2,
		TLS_AEAD_CHACHA20_POLY1305,
		TLS_HASH_SHA256,
		32, 12, 16, 32
	},
	{
		TLS_SUITE_ECDHE_ECDSA_AES_128_GCM_SHA256,
		"TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256",
		TLS_VERSION_1_2,
		TLS_AEAD_AES_128_GCM,
		TLS_HASH_SHA256,
		16, 4, 16, 32
	},
	{
		TLS_SUITE_ECDHE_RSA_AES_128_GCM_SHA256,
		"TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256",
		TLS_VERSION_1_2,
		TLS_AEAD_AES_128_GCM,
		TLS_HASH_SHA256,
		16, 4, 16, 32
	},
	{
		TLS_SUITE_ECDHE_ECDSA_AES_256_GCM_SHA384,
		"TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384",
		TLS_VERSION_1_2,
		TLS_AEAD_AES_256_GCM,
		TLS_HASH_SHA384,
		32, 4, 16, 48
	},
	{
		TLS_SUITE_ECDHE_RSA_AES_256_GCM_SHA384,
		"TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384",
		TLS_VERSION_1_2,
		TLS_AEAD_AES_256_GCM,
		TLS_HASH_SHA384,
		32, 4, 16, 48
	}
};

static int
aead_seal(uint16_t aead, const uint8_t *key, size_t key_len,
    const uint8_t *nonce, const void *aad, size_t aad_len,
    const void *plaintext, size_t plaintext_len, void *ciphertext,
    uint8_t *tag)
{
	int	ret;

	switch (aead) {
	case TLS_AEAD_AES_128_GCM:
	case TLS_AEAD_AES_256_GCM:
		ret = lc_aes_gcm_seal(key, (uint32_t)key_len, nonce,
		    LC_CHACHA20_POLY1305_NONCE_SIZE, aad, aad_len, plaintext,
		    plaintext_len, ciphertext, tag);
		break;
	case TLS_AEAD_CHACHA20_POLY1305:
		ret = lc_chacha20_poly1305_seal(key, nonce, aad, aad_len,
		    plaintext, plaintext_len, ciphertext, tag);
		break;
	default:
		return (TLS_ERR_UNSUPPORTED);
	}
	if (ret != 0) {
		return (TLS_ERR_CRYPTO);
	}
	return (TLS_OK);
}

static int
aead_open(uint16_t aead, const uint8_t *key, size_t key_len,
    const uint8_t *nonce, const void *aad, size_t aad_len,
    const void *ciphertext, size_t ciphertext_len, const uint8_t *tag,
    void *plaintext)
{
	int	ret;

	switch (aead) {
	case TLS_AEAD_AES_128_GCM:
	case TLS_AEAD_AES_256_GCM:
		ret = lc_aes_gcm_open(key, (uint32_t)key_len, nonce,
		    LC_CHACHA20_POLY1305_NONCE_SIZE, aad, aad_len, ciphertext,
		    ciphertext_len, tag, plaintext);
		break;
	case TLS_AEAD_CHACHA20_POLY1305:
		ret = lc_chacha20_poly1305_open(key, nonce, aad, aad_len,
		    ciphertext, ciphertext_len, tag, plaintext);
		break;
	default:
		return (TLS_ERR_UNSUPPORTED);
	}
	if (ret != 0) {
		return (TLS_ERR_AUTH);
	}
	return (TLS_OK);
}

/*
 * Confidentiality limits from RFC 8446 section 5.5.  AES-GCM may protect
 * at most 2^24.5 records under one key; the value is rounded down so the
 * comparison stays in integers.  ChaCha20-Poly1305 has no limit a session
 * can reach, so an unreachable bound is used to keep the check uniform.
 */
static uint64_t
record_limit(uint16_t aead)
{
	if (aead == TLS_AEAD_AES_128_GCM || aead == TLS_AEAD_AES_256_GCM) {
		return ((uint64_t)1 << 24);
	}
	return ((uint64_t)1 << 62);
}

static void
record_nonce(const tls_record_keys_t *keys, uint64_t sequence,
    uint8_t *nonce)
{
	int	i;

	memcpy(nonce, keys->iv, keys->iv_len);
	for (i = 0; i < 8; i++) {
		nonce[keys->iv_len - 1 - i] ^=
		    (uint8_t)(sequence >> (i * 8));
	}
}

size_t
tls_suite_count(void)
{
	return (sizeof(g_suites) / sizeof(g_suites[0]));
}

const tls_suite_t *
tls_suite_at(size_t index)
{
	if (index >= tls_suite_count()) {
		return (NULL);
	}
	return (&g_suites[index]);
}

const tls_suite_t *
tls_suite_find(uint16_t id)
{
	size_t	i;

	for (i = 0; i < tls_suite_count(); i++) {
		if (g_suites[i].id == id) {
			return (&g_suites[i]);
		}
	}
	return (NULL);
}

int
tls_record_keys_init(tls_record_keys_t *keys, const tls_suite_t *suite,
    const uint8_t *secret)
{
	int	ret;

	if (keys == NULL || suite == NULL || secret == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (suite->key_len > LC_AES_MAX_KEY_SIZE ||
	    suite->iv_len > LC_CHACHA20_POLY1305_NONCE_SIZE ||
	    suite->tag_len > TLS_AEAD_TAG_MAX) {
		return (TLS_ERR_UNSUPPORTED);
	}
	memset(keys, 0, sizeof(*keys));
	keys->suite = suite->id;
	keys->aead = suite->aead;
	keys->hash = suite->hash;
	keys->key_len = suite->key_len;
	keys->iv_len = suite->iv_len;
	keys->tag_len = suite->tag_len;

	ret = tls_hkdf_expand_label(suite->hash, keys->key, suite->key_len,
	    secret, "key", NULL, 0);
	if (ret == TLS_OK) {
		ret = tls_hkdf_expand_label(suite->hash, keys->iv,
		    suite->iv_len, secret, "iv", NULL, 0);
	}
	if (ret != TLS_OK) {
		tls_record_keys_wipe(keys);
	}
	return (ret);
}

void
tls_record_keys_wipe(tls_record_keys_t *keys)
{
	if (keys != NULL) {
		lc_wipe(keys, sizeof(*keys));
	}
}

void
tls_record_aad(uint8_t aad[TLS_RECORD_AAD_SIZE], uint8_t opaque_type,
    size_t ciphertext_len)
{
	aad[0] = opaque_type;
	aad[1] = (uint8_t)(TLS_LEGACY_VERSION >> 8);
	aad[2] = (uint8_t)TLS_LEGACY_VERSION;
	aad[3] = (uint8_t)(ciphertext_len >> 8);
	aad[4] = (uint8_t)ciphertext_len;
}

int
tls_record_seal(tls_record_keys_t *keys, uint8_t opaque_type,
    const void *plaintext, size_t plaintext_len, void *ciphertext,
    uint8_t tag[TLS_AEAD_TAG_MAX])
{
	uint8_t	nonce[LC_CHACHA20_POLY1305_NONCE_SIZE];
	uint8_t	aad[TLS_RECORD_AAD_SIZE];
	int	ret;

	if (keys == NULL || tag == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (plaintext_len > TLS_MAX_PLAINTEXT) {
		return (TLS_ERR_INVAL);
	}
	if (plaintext_len != 0 &&
	    (plaintext == NULL || ciphertext == NULL)) {
		return (TLS_ERR_INVAL);
	}
	if (keys->sequence >= record_limit(keys->aead)) {
		return (TLS_ERR_RECORD_LIMIT);
	}
	tls_record_aad(aad, opaque_type, plaintext_len + keys->tag_len);
	record_nonce(keys, keys->sequence, nonce);
	ret = aead_seal(keys->aead, keys->key, keys->key_len, nonce,
	    aad, sizeof(aad), plaintext, plaintext_len, ciphertext, tag);
	lc_wipe(nonce, sizeof(nonce));
	if (ret != TLS_OK) {
		return (ret);
	}
	keys->sequence++;
	return (TLS_OK);
}

int
tls_record_open(tls_record_keys_t *keys, uint8_t opaque_type,
    const void *ciphertext, size_t ciphertext_len,
    const uint8_t tag[TLS_AEAD_TAG_MAX], void *plaintext)
{
	uint8_t	nonce[LC_CHACHA20_POLY1305_NONCE_SIZE];
	uint8_t	aad[TLS_RECORD_AAD_SIZE];
	int	ret;

	if (keys == NULL || tag == NULL) {
		return (TLS_ERR_INVAL);
	}
	/*
	 * The AEAD input of a TLS 1.3 record is the content, the inner
	 * content type and any padding, and the record it arrives in is
	 * capped at 2^14 + 256 bytes including the tag.  Bounding the input
	 * by the plaintext limit instead -- 2^14 -- refuses a record that is
	 * exactly full, which is what a large response is made of: a 188 KB
	 * download dies on its first 16 KB record, and the caller sees a
	 * short body with no explanation beyond "invalid argument".
	 */
	if (ciphertext_len > TLS_MAX_CIPHERTEXT - TLS_AEAD_TAG_MAX) {
		return (TLS_ERR_PROTO);
	}
	if (ciphertext_len != 0 &&
	    (ciphertext == NULL || plaintext == NULL)) {
		return (TLS_ERR_INVAL);
	}
	if (keys->sequence >= record_limit(keys->aead)) {
		return (TLS_ERR_RECORD_LIMIT);
	}
	tls_record_aad(aad, opaque_type, ciphertext_len + keys->tag_len);
	record_nonce(keys, keys->sequence, nonce);
	ret = aead_open(keys->aead, keys->key, keys->key_len, nonce,
	    aad, sizeof(aad), ciphertext, ciphertext_len, tag, plaintext);
	lc_wipe(nonce, sizeof(nonce));
	if (ret != TLS_OK) {
		return (ret);
	}
	keys->sequence++;
	return (TLS_OK);
}

/*
 * TLS 1.2 record protection (RFC 5246 section 6.2.3.3).
 *
 * Two things differ from TLS 1.3.  The additional data is the record
 * header preceded by the eight byte sequence number, which is what binds
 * a record to its position in the stream and is why the caller cannot
 * reorder or drop records unnoticed; its length field is the length of the
 * *plaintext* fragment, not of the protected record, where TLS 1.3 uses
 * the length of the ciphertext.  And the nonce is not an XOR of the
 * sequence into a static IV: AES-GCM sends eight explicit bytes in front of
 * the ciphertext, while ChaCha20-Poly1305 uses the sequence number itself,
 * left padded with zeros (RFC 5288 section 3, RFC 7905 section 2).
 */
static void
record12_aad(const tls_record12_keys_t *keys, uint8_t type, size_t frag_len,
    uint8_t aad[TLS_RECORD12_AAD_SIZE])
{
	int	i;

	for (i = 0; i < 8; i++) {
		aad[i] = (uint8_t)(keys->sequence >> ((7 - i) * 8));
	}
	aad[8] = type;
	aad[9] = (uint8_t)(TLS_VERSION_1_2 >> 8);
	aad[10] = (uint8_t)TLS_VERSION_1_2;
	aad[11] = (uint8_t)(frag_len >> 8);
	aad[12] = (uint8_t)frag_len;
}

static void
record12_nonce(const tls_record12_keys_t *keys, const uint8_t *explicit,
    uint8_t *nonce)
{
	int	i;

	if (keys->aead == TLS_AEAD_CHACHA20_POLY1305) {
		/*
		 * The static IV with the sequence number exclusive-ored
		 * into its low end, which is the same construction TLS 1.3
		 * uses and the reason a ChaCha20-Poly1305 record carries
		 * no explicit nonce (RFC 7905 section 2).  The four zero
		 * bytes the RFC pads the sequence number with on the left
		 * are simply the untouched high half of the IV.
		 */
		memcpy(nonce, keys->iv, keys->iv_len);
		for (i = 0; i < 8; i++) {
			nonce[keys->iv_len - 1 - i] ^=
			    (uint8_t)(keys->sequence >> (i * 8));
		}
		return;
	}
	if (keys->iv_len != 4) {
		memset(nonce, 0, LC_CHACHA20_POLY1305_NONCE_SIZE);
		return;
	}
	memcpy(nonce, keys->iv, 4);
	memcpy(nonce + 4, explicit, TLS_RECORD12_EXPLICIT_SIZE);
}

void
tls_record12_keys_init(tls_record12_keys_t *keys, const tls_suite_t *suite,
    const uint8_t *key, const uint8_t *iv)
{
	if (keys == NULL || suite == NULL || key == NULL) {
		return;
	}
	memset(keys, 0, sizeof(*keys));
	keys->suite = suite->id;
	keys->aead = suite->aead;
	keys->hash = suite->hash;
	keys->key_len = suite->key_len;
	keys->iv_len = suite->iv_len;
	keys->tag_len = suite->tag_len;
	if (suite->key_len > sizeof(keys->key) ||
	    suite->iv_len > sizeof(keys->iv)) {
		return;
	}
	memcpy(keys->key, key, suite->key_len);
	if (iv != NULL && suite->iv_len > 0) {
		memcpy(keys->iv, iv, suite->iv_len);
	}
}

void
tls_record12_wipe(tls_record12_keys_t *keys)
{
	if (keys != NULL) {
		lc_wipe(keys, sizeof(*keys));
	}
}

int
tls_record12_seal(tls_record12_keys_t *keys, uint8_t type,
    const void *plaintext, size_t plaintext_len, void *out, size_t *out_len)
{
	uint8_t	nonce[LC_CHACHA20_POLY1305_NONCE_SIZE];
	uint8_t	explicit[TLS_RECORD12_EXPLICIT_SIZE];
	uint8_t	aad[TLS_RECORD12_AAD_SIZE];
	uint8_t	tag[TLS_AEAD_TAG_MAX];
	uint8_t	*cipher;
	size_t	frag_len, header;
	int	i, ret;

	if (keys == NULL || out == NULL || out_len == NULL ||
	    plaintext_len > TLS_MAX_PLAINTEXT ||
	    (plaintext_len != 0 && plaintext == NULL)) {
		return (TLS_ERR_INVAL);
	}
	header = (keys->aead == TLS_AEAD_CHACHA20_POLY1305) ? 0 :
	    TLS_RECORD12_EXPLICIT_SIZE;
	frag_len = header + plaintext_len + keys->tag_len;
	if (frag_len > TLS_MAX_CIPHERTEXT || *out_len < frag_len) {
		return (TLS_ERR_INVAL);
	}
	if (keys->sequence >= record_limit(keys->aead)) {
		return (TLS_ERR_RECORD_LIMIT);
	}
	/*
	 * The explicit nonce is the sequence number.  RFC 5288 allows any
	 * value as long as it never repeats under one key, and using the
	 * sequence number makes it trivially unique without extra state.
	 */
	for (i = 0; i < TLS_RECORD12_EXPLICIT_SIZE; i++) {
		explicit[i] = (uint8_t)(keys->sequence >>
		    ((TLS_RECORD12_EXPLICIT_SIZE - 1 - i) * 8));
	}
	record12_aad(keys, type, plaintext_len, aad);
	record12_nonce(keys, explicit, nonce);
	cipher = (uint8_t *)out + header;
	ret = aead_seal(keys->aead, keys->key, keys->key_len, nonce, aad,
	    sizeof(aad), plaintext, plaintext_len, cipher, tag);
	lc_wipe(nonce, sizeof(nonce));
	if (ret != TLS_OK) {
		return (ret);
	}
	if (header > 0) {
		memcpy(out, explicit, header);
	}
	memcpy(cipher + plaintext_len, tag, keys->tag_len);
	*out_len = frag_len;
	keys->sequence++;
	return (TLS_OK);
}

int
tls_record12_open(tls_record12_keys_t *keys, uint8_t type,
    const void *fragment, size_t fragment_len, void *plaintext)
{
	const uint8_t	*frag;
	uint8_t		nonce[LC_CHACHA20_POLY1305_NONCE_SIZE];
	uint8_t		explicit[TLS_RECORD12_EXPLICIT_SIZE];
	uint8_t		aad[TLS_RECORD12_AAD_SIZE];
	size_t		header, ct_len;
	int		ret;

	if (keys == NULL || fragment == NULL) {
		return (TLS_ERR_INVAL);
	}
	header = (keys->aead == TLS_AEAD_CHACHA20_POLY1305) ? 0 :
	    TLS_RECORD12_EXPLICIT_SIZE;
	if (fragment_len < header + keys->tag_len ||
	    fragment_len > TLS_MAX_CIPHERTEXT) {
		return (TLS_ERR_PROTO);
	}
	if (keys->sequence >= record_limit(keys->aead)) {
		return (TLS_ERR_RECORD_LIMIT);
	}
	frag = fragment;
	if (header > 0) {
		memcpy(explicit, frag, header);
	} else {
		memset(explicit, 0, sizeof(explicit));
	}
	ct_len = fragment_len - header - keys->tag_len;
	if (plaintext == NULL && ct_len != 0) {
		return (TLS_ERR_INVAL);
	}
	record12_aad(keys, type, ct_len, aad);
	record12_nonce(keys, explicit, nonce);
	ret = aead_open(keys->aead, keys->key, keys->key_len, nonce, aad,
	    sizeof(aad), frag + header, ct_len, frag + header + ct_len,
	    plaintext);
	lc_wipe(nonce, sizeof(nonce));
	if (ret != TLS_OK) {
		return (ret);
	}
	keys->sequence++;
	return ((int)ct_len);
}
