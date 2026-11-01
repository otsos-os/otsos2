/* !DEFINES!

$define %type tls_pubkey as TLS public key
$define %func sign_message as function with args hash, message, message length, digest, digest length
$define %func rsa_scheme_hash as function with args uint16_t
$define %func pubkey_to_rsa as function with args key, out
$define %func signature_verify as function with args scheme, key, message, message length, sig, sig length, strict
$define %func tls_signature_verify as function with args scheme, key, message, message length, sig, sig length
$define %func tls_signature_verify_cert as function with args scheme, key, message, message length, sig, sig length

*/

/* !SPACE!

$space %internal sign_message, rsa_scheme_hash, pubkey_to_rsa
$space %internal signature_verify
$space %export tls_signature_verify, tls_signature_verify_cert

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
 * Signature scheme dispatch (RFC 8446 section 4.2.3).
 *
 * The scheme decides both the key type and the hash, and the key type is
 * checked against the scheme rather than trusted: an ECDSA scheme with an
 * RSA key is a certificate the peer has no right to present, and the mixed
 * cases are where implementations historically go wrong.
 *
 * The scheme is also what decides whether the message is hashed before
 * verification (every scheme here except Ed25519, which hashes internally
 * as part of its own construction).
 *
 * Note that the RSASSA-PKCS1-v1_5 schemes are accepted here because they
 * are legal for signatures on certificates; the TLS 1.3 handshake must not
 * offer them in CertificateVerify, and that restriction belongs to the
 * handshake layer, not to this one.
 */

#include "libtls_int.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int
sign_message(uint16_t hash, const void *message, size_t message_len,
    uint8_t *digest, size_t *digest_len)
{
	const tls_hash_ops_t	*ops;
	tls_hash_state_t	state;

	ops = tls_hash_ops(hash);
	if (ops == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	ops->init(&state);
	ops->update(&state, message, message_len);
	ops->final(&state, digest);
	*digest_len = ops->digest_len;
	lc_wipe(&state, sizeof(state));
	return (TLS_OK);
}

static uint16_t
rsa_scheme_hash(uint16_t scheme)
{
	switch (scheme) {
	case TLS_SIG_RSA_PKCS1_SHA256:
	case TLS_SIG_RSA_PSS_RSAE_SHA256:
	case TLS_SIG_RSA_PSS_PSS_SHA256:
		return (TLS_HASH_SHA256);
	case TLS_SIG_RSA_PKCS1_SHA384:
	case TLS_SIG_RSA_PSS_RSAE_SHA384:
	case TLS_SIG_RSA_PSS_PSS_SHA384:
		return (TLS_HASH_SHA384);
	case TLS_SIG_RSA_PKCS1_SHA512:
	case TLS_SIG_RSA_PSS_RSAE_SHA512:
	case TLS_SIG_RSA_PSS_PSS_SHA512:
		return (TLS_HASH_SHA512);
	default:
		return (0);
	}
}

static int
pubkey_to_rsa(const tls_pubkey_t *key, tls_rsa_key_t *out)
{
	if (key->type != TLS_PK_RSA || key->rsa_modulus_len == 0 ||
	    key->rsa_modulus_len > TLS_RSA_MAX_MODULUS ||
	    key->rsa_exponent == 0) {
		return (TLS_ERR_CERT);
	}
	memset(out, 0, sizeof(*out));
	memcpy(out->modulus, key->rsa_modulus, key->rsa_modulus_len);
	out->modulus_len = key->rsa_modulus_len;
	out->exponent = key->rsa_exponent;
	return (TLS_OK);
}

static int
signature_verify(uint16_t scheme, const tls_pubkey_t *key,
    const void *message, size_t message_len, const void *sig,
    size_t sig_len, int strict)
{
	tls_rsa_key_t	rsa;
	uint8_t		digest[LC_SHA512_DIGEST_SIZE];
	uint16_t	hash;
	size_t		digest_len;
	int		ret;

	if (key == NULL || sig == NULL ||
	    (message == NULL && message_len != 0)) {
		return (TLS_ERR_INVAL);
	}
	digest_len = 0;
	switch (scheme) {
	case TLS_SIG_ECDSA_SECP256R1_SHA256:
	case TLS_SIG_ECDSA_SECP384R1_SHA384:
		hash = scheme == TLS_SIG_ECDSA_SECP256R1_SHA256 ?
		    TLS_HASH_SHA256 : TLS_HASH_SHA384;
		if (key->type != TLS_PK_EC ||
		    (strict && key->group != (hash == TLS_HASH_SHA256 ?
		    TLS_GROUP_SECP256R1 : TLS_GROUP_SECP384R1)) ||
		    (!strict && key->group != TLS_GROUP_SECP256R1 &&
		    key->group != TLS_GROUP_SECP384R1)) {
			return (TLS_ERR_CERT);
		}
		ret = sign_message(hash, message, message_len, digest,
		    &digest_len);
		if (ret != TLS_OK) {
			return (ret);
		}
		return (tls_ecdsa_verify(key->group, key->ec_point,
		    key->ec_point_len, digest, digest_len, sig, sig_len));
	case TLS_SIG_RSA_PKCS1_SHA256:
	case TLS_SIG_RSA_PKCS1_SHA384:
	case TLS_SIG_RSA_PKCS1_SHA512:
	case TLS_SIG_RSA_PSS_RSAE_SHA256:
	case TLS_SIG_RSA_PSS_RSAE_SHA384:
	case TLS_SIG_RSA_PSS_RSAE_SHA512:
	case TLS_SIG_RSA_PSS_PSS_SHA256:
	case TLS_SIG_RSA_PSS_PSS_SHA384:
	case TLS_SIG_RSA_PSS_PSS_SHA512:
		hash = rsa_scheme_hash(scheme);
		ret = pubkey_to_rsa(key, &rsa);
		if (ret != TLS_OK) {
			return (ret);
		}
		ret = sign_message(hash, message, message_len, digest,
		    &digest_len);
		if (ret != TLS_OK) {
			return (ret);
		}
		if (scheme == TLS_SIG_RSA_PKCS1_SHA256 ||
		    scheme == TLS_SIG_RSA_PKCS1_SHA384 ||
		    scheme == TLS_SIG_RSA_PKCS1_SHA512) {
			ret = tls_rsa_verify_pkcs1(&rsa, hash, digest,
			    digest_len, sig, sig_len);
		} else {
			/*
			 * TLS 1.3 requires the PSS salt to be as long
			 * as the hash (RFC 8446 section 4.2.3).
			 */
			ret = tls_rsa_verify_pss(&rsa, hash, digest,
			    digest_len, sig, sig_len, digest_len);
		}
		lc_wipe(&rsa, sizeof(rsa));
		return (ret);
	case TLS_SIG_ED25519:
		if (key->type != TLS_PK_ED25519) {
			return (TLS_ERR_CERT);
		}
		if (sig_len != LC_ED25519_SIGNATURE_SIZE) {
			return (TLS_ERR_CERT);
		}
		return (lc_ed25519_verify(key->ed_key, message, message_len,
		    (const uint8_t *)sig) == 0 ? TLS_OK : TLS_ERR_CERT);
	default:
		return (TLS_ERR_UNSUPPORTED);
	}
}

int
tls_signature_verify(uint16_t scheme, const tls_pubkey_t *key,
    const void *message, size_t message_len, const void *sig,
    size_t sig_len)
{
	return (signature_verify(scheme, key, message, message_len, sig,
	    sig_len, 1));
}

int
tls_signature_verify_cert(uint16_t scheme, const tls_pubkey_t *key,
    const void *message, size_t message_len, const void *sig,
    size_t sig_len)
{
	return (signature_verify(scheme, key, message, message_len, sig,
	    sig_len, 0));
}
