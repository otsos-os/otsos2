/* !DEFINES!

$define %func tls12_derive as function with args hash, const tls_suite_t *, premaster, premaster length, client random, server random, session hash, session hash length, master, tx, rx
$define %func tls12_keys_from_master as function with args hash, const tls_suite_t *, master, client random, server random, tx, rx
$define %func tls12_ske_verify as function with args cert, ske, client random, server random

*/

/* !SPACE!

$space %export tls12_derive, tls12_keys_from_master, tls12_ske_verify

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
 * TLS 1.2 handshake helpers: the secrets and the one signature the server
 * has to prove it owns the certificate.
 *
 * The master secret and the key block come out of the PRF (RFC 5246
 * section 8.1); with the extended master secret extension the session hash
 * takes the place of the two randoms (RFC 7627 section 3), which is the
 * derivation this client insists on.  The key block is then cut up as
 * client_write_key, server_write_key, client_write_IV and server_write_IV,
 * which for the AEAD suites here means a sixteen or thirty-two byte key
 * and, for AES-GCM, a four byte salt.
 */

#include "messages_int.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

int
tls12_derive(uint16_t hash, const tls_suite_t *suite,
    const uint8_t *premaster, size_t premaster_len,
    const uint8_t *client_random, const uint8_t *server_random,
    const uint8_t *session_hash, size_t session_hash_len, uint8_t *master,
    tls_record12_keys_t *tx, tls_record12_keys_t *rx)
{
	uint8_t	block[2 * LC_AES_MAX_KEY_SIZE +
	    2 * LC_CHACHA20_POLY1305_NONCE_SIZE];
	size_t	key_len, iv_len, block_len;
	int	ret;

	if (suite == NULL || premaster == NULL || master == NULL ||
	    tx == NULL || rx == NULL) {
		return (TLS_ERR_INVAL);
	}
	key_len = suite->key_len;
	iv_len = suite->iv_len;
	block_len = 2 * key_len + 2 * iv_len;
	if (block_len > sizeof(block)) {
		return (TLS_ERR_UNSUPPORTED);
	}
	ret = tls12_master_secret(hash, master, premaster, premaster_len,
	    client_random, server_random, session_hash, session_hash_len);
	if (ret == TLS_OK) {
		ret = tls12_key_block(hash, block, block_len, master,
		    client_random, server_random);
	}
	if (ret != TLS_OK) {
		lc_wipe(block, sizeof(block));
		return (ret);
	}
	tls_record12_keys_init(tx, suite, block, block + 2 * key_len);
	tls_record12_keys_init(rx, suite, block + key_len,
	    block + 2 * key_len + iv_len);
	lc_wipe(block, sizeof(block));
	return (TLS_OK);
}

/*
 * A resumed TLS 1.2 handshake reuses the master secret of the session it
 * resumes, but not its keys: those are cut from the same key block recipe
 * over the two randoms of this connection, so an attacker who recorded
 * the old traffic learns nothing about the new one (RFC 5246 section
 * 8.1).  Only this half of the derivation is left to do.
 */
int
tls12_keys_from_master(uint16_t hash, const tls_suite_t *suite,
    const uint8_t *master, const uint8_t *client_random,
    const uint8_t *server_random, tls_record12_keys_t *tx,
    tls_record12_keys_t *rx)
{
	uint8_t	block[2 * LC_AES_MAX_KEY_SIZE +
	    2 * LC_CHACHA20_POLY1305_NONCE_SIZE];
	size_t	key_len, iv_len, block_len;
	int	ret;

	if (suite == NULL || master == NULL || client_random == NULL ||
	    server_random == NULL || tx == NULL || rx == NULL) {
		return (TLS_ERR_INVAL);
	}
	key_len = suite->key_len;
	iv_len = suite->iv_len;
	block_len = 2 * key_len + 2 * iv_len;
	if (block_len > sizeof(block)) {
		return (TLS_ERR_UNSUPPORTED);
	}
	ret = tls12_key_block(hash, block, block_len, master, client_random,
	    server_random);
	if (ret != TLS_OK) {
		lc_wipe(block, sizeof(block));
		return (ret);
	}
	tls_record12_keys_init(tx, suite, block, block + 2 * key_len);
	tls_record12_keys_init(rx, suite, block + key_len,
	    block + 2 * key_len + iv_len);
	lc_wipe(block, sizeof(block));
	return (TLS_OK);
}

/*
 * The ServerKeyExchange signature (RFC 8422 section 5.4) covers the client
 * random, the server random and the parameters exactly as they arrived.
 * The key is the one from the certificate, and the scheme pair has already
 * been turned into a TLS 1.3 style code by the parser.
 */
int
tls12_ske_verify(const tls_x509_cert_t *cert, const tls12_ske_t *ske,
    const uint8_t client_random[32], const uint8_t server_random[32])
{
	uint8_t	signed_input[64 + 4 + 2 * TLS_EC_POINT_MAX];

	if (cert == NULL || ske == NULL || client_random == NULL ||
	    server_random == NULL || ske->signed_bytes == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (sizeof(signed_input) < 64 + ske->signed_len) {
		return (TLS_ERR_INVAL);
	}
	memcpy(signed_input, client_random, 32);
	memcpy(signed_input + 32, server_random, 32);
	memcpy(signed_input + 64, ske->signed_bytes, ske->signed_len);
	return (tls_signature_verify(ske->scheme, &cert->key, signed_input,
	    64 + ske->signed_len, ske->sig, ske->sig_len));
}
