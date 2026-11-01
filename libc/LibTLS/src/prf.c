/* !DEFINES!

$define %func prf_hmac as procedure with args hash, key, key length, data, data length, out
$define %func tls_prf as function with args hash, out, out length, secret, secret length, label, seed, seed length
$define %func tls12_master_secret as function with args hash, out, premaster, premaster length, client random, server random, session hash, session hash length
$define %func tls12_key_block as function with args hash, out, out length, master, client random, server random
$define %func tls12_verify_data as function with args hash, out, master, label, transcript hash

*/

/* !SPACE!

$space %internal prf_hmac
$space %export tls_prf, tls12_master_secret, tls12_key_block
$space %export tls12_verify_data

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
 * The TLS 1.2 pseudorandom function (RFC 5246 section 5).
 *
 * Every secret in TLS 1.2 comes out of one construction: P_hash, which is
 * HMAC iterated as A(0) = label || seed, A(i) = HMAC(secret, A(i-1)) and
 * output = HMAC(secret, A(1) || label || seed) || HMAC(secret, A(2) ||
 * label || seed) || ..., truncated to the requested length.  It is not
 * HKDF and it is not interchangeable with it: the two produce different
 * bytes from the same inputs, and using the TLS 1.3 schedule for a TLS 1.2
 * handshake yields a connection that fails at the first Finished.
 *
 * The hash follows the cipher suite, so this file only chooses between
 * HMAC-SHA256 and HMAC-SHA384; SHA-512 is never a TLS 1.2 PRF hash in the
 * suites this implementation offers.
 */

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define PRF_SEED_MAX	(64 + 128)

static void
prf_hmac(uint16_t hash, const uint8_t *key, size_t key_len,
    const void *data, size_t data_len, uint8_t *out)
{
	if (hash == TLS_HASH_SHA384 || hash == TLS_HASH_SHA512) {
		lc_hmac_sha384(key, key_len, data, data_len, out);
		return;
	}
	lc_hmac_sha256(key, key_len, data, data_len, out);
}

int
tls_prf(uint16_t hash, uint8_t *out, size_t out_len, const uint8_t *secret,
    size_t secret_len, const char *label, const void *seed, size_t seed_len)
{
	uint8_t	label_seed[PRF_SEED_MAX + 32];
	uint8_t	a[LC_SHA384_DIGEST_SIZE];
	uint8_t	block[LC_SHA384_DIGEST_SIZE];
	size_t	hash_len, label_len, used, take, i;
	const uint8_t	*seed_p;

	if (out == NULL || secret == NULL || label == NULL ||
	    (seed == NULL && seed_len != 0)) {
		return (TLS_ERR_INVAL);
	}
	if (out_len == 0) {
		return (TLS_OK);
	}
	hash_len = tls_hash_len(hash);
	if (hash_len == 0 || hash_len > LC_SHA384_DIGEST_SIZE) {
		return (TLS_ERR_UNSUPPORTED);
	}
	label_len = strlen(label);
	if (label_len + seed_len > sizeof(label_seed)) {
		return (TLS_ERR_INVAL);
	}
	memcpy(label_seed, label, label_len);
	if (seed_len > 0) {
		seed_p = seed;
		memcpy(label_seed + label_len, seed_p, seed_len);
	}

	/* A(1) = HMAC(secret, label || seed) */
	prf_hmac(hash, secret, secret_len, label_seed,
	    label_len + seed_len, a);
	used = 0;
	for (;;) {
		/*
		 * One block is HMAC(secret, A(i) || label || seed); the
		 * label and seed are written after A(i) into a scratch
		 * buffer because HMAC here is a one-shot call.
		 */
		uint8_t	inner[LC_SHA384_DIGEST_SIZE + PRF_SEED_MAX + 32];

		memcpy(inner, a, hash_len);
		memcpy(inner + hash_len, label_seed, label_len + seed_len);
		prf_hmac(hash, secret, secret_len, inner,
		    hash_len + label_len + seed_len, block);
		take = out_len - used;
		if (take > hash_len) {
			take = hash_len;
		}
		memcpy(out + used, block, take);
		used += take;
		if (used >= out_len) {
			break;
		}
		/* A(i+1) = HMAC(secret, A(i)) */
		prf_hmac(hash, secret, secret_len, a, hash_len, a);
	}
	for (i = 0; i < sizeof(a); i++) {
		a[i] = 0;
	}
	for (i = 0; i < sizeof(block); i++) {
		block[i] = 0;
	}
	return (TLS_OK);
}

/*
 * The master secret.  With the extended master secret extension (RFC 7627)
 * the session hash replaces the two randoms, which is what stops an
 * attacker who can splice a handshake from making both sides derive the
 * same key; a server that negotiates the extension never accepts the old
 * derivation, so when session_hash is non-NULL it is the only one tried.
 */
int
tls12_master_secret(uint16_t hash, uint8_t *out, const uint8_t *premaster,
    size_t premaster_len, const uint8_t client_random[32],
    const uint8_t server_random[32], const uint8_t *session_hash,
    size_t session_hash_len)
{
	uint8_t	seed[64];

	if (out == NULL || premaster == NULL || client_random == NULL ||
	    server_random == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (session_hash != NULL) {
		return (tls_prf(hash, out, 48, premaster, premaster_len,
		    "extended master secret", session_hash, session_hash_len));
	}
	memcpy(seed, client_random, 32);
	memcpy(seed + 32, server_random, 32);
	return (tls_prf(hash, out, 48, premaster, premaster_len,
	    "master secret", seed, sizeof(seed)));
}

/*
 * The key block is read from the front as client_write_key,
 * server_write_key, client_write_IV and server_write_IV; for the AEAD
 * suites offered here the IV is the four byte salt of RFC 5288 (or absent
 * for ChaCha20-Poly1305, which uses the sequence number as its nonce).
 */
int
tls12_key_block(uint16_t hash, uint8_t *out, size_t out_len,
    const uint8_t *master, const uint8_t client_random[32],
    const uint8_t server_random[32])
{
	uint8_t	seed[64];

	if (out == NULL || master == NULL || client_random == NULL ||
	    server_random == NULL) {
		return (TLS_ERR_INVAL);
	}
	memcpy(seed, server_random, 32);
	memcpy(seed + 32, client_random, 32);
	return (tls_prf(hash, out, out_len, master, 48, "key expansion",
	    seed, sizeof(seed)));
}

/*
 * Finished: verify_data = PRF(master_secret, "client finished" | "server
 * finished", Hash(handshake_messages))[0..12].  The transcript hash is
 * passed in already computed, because the caller knows exactly which
 * messages are in it.
 */
int
tls12_verify_data(uint16_t hash, uint8_t out[12], const uint8_t *master,
    const char *label, const uint8_t *transcript_hash)
{
	return (tls_prf(hash, out, 12, master, 48, label, transcript_hash,
	    tls_hash_len(hash)));
}
