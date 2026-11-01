/* !DEFINES!

$define %type tls_rsa_key as RSA public key
$define %func rsa_public_op as function with args key, in, out
$define %func rsa_modulus_bits as function with args key
$define %func pkcs1_prefix as function with args hash, out length
$define %func mgf1 as function with args hash, seed, seed length, mask, mask length
$define %func tls_rsa_verify_pkcs1 as function with args key, hash, hash value, hash length, sig, sig length
$define %func tls_rsa_verify_pss as function with args key, hash, hash value, hash length, sig, sig length, salt length

*/

/* !SPACE!

$space %internal rsa_public_op, rsa_modulus_bits, pkcs1_prefix, mgf1
$space %export tls_rsa_verify_pkcs1, tls_rsa_verify_pss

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
 * RSA signature verification, RFC 8017: RSASSA-PKCS1-v1_5 (section 8.2.2)
 * and RSASSA-PSS with a salt as long as the hash (section 9.1.2), which is
 * the length TLS 1.3 fixes for the handshake; certificate signatures may
 * ask for another length, so it is a parameter (RFC 4055 section 3.1).
 *
 * Only public operations are implemented, because a TLS client only ever
 * verifies.  The public exponent is applied with the library's own big
 * integer arithmetic, which is not limited to 2048 bit moduli the way the
 * LibCrypto bignum is.
 */

#include "libtls_int.h"
#include "mp_int.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * DigestInfo prefixes: SEQUENCE { SEQUENCE { OID, NULL }, OCTET STRING }.
 * The parameters are required to be present and NULL for these hashes, so
 * the strict encoding is the only one accepted.
 */
static const uint8_t	g_prefix_sha256[] = {
	0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
	0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20
};

static const uint8_t	g_prefix_sha384[] = {
	0x30, 0x41, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
	0x65, 0x03, 0x04, 0x02, 0x02, 0x05, 0x00, 0x04, 0x30
};

static const uint8_t	g_prefix_sha512[] = {
	0x30, 0x51, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
	0x65, 0x03, 0x04, 0x02, 0x03, 0x05, 0x00, 0x04, 0x40
};

static const uint8_t *
pkcs1_prefix(uint16_t hash, size_t *out_len)
{
	switch (hash) {
	case TLS_HASH_SHA256:
		*out_len = sizeof(g_prefix_sha256);
		return (g_prefix_sha256);
	case TLS_HASH_SHA384:
		*out_len = sizeof(g_prefix_sha384);
		return (g_prefix_sha384);
	case TLS_HASH_SHA512:
		*out_len = sizeof(g_prefix_sha512);
		return (g_prefix_sha512);
	default:
		*out_len = 0;
		return (NULL);
	}
}

/*
 * Bit length of the modulus, which PSS needs: its encoded message is
 * emBits = modBits - 1 bits long, so a modulus whose bit length is one
 * more than a multiple of eight yields one byte less than the modulus
 * length.
 */
static int
rsa_modulus_bits(const tls_rsa_key_t *key)
{
	uint8_t	top;
	size_t	i;
	int	bits;

	for (i = 0; i < key->modulus_len; i++) {
		if (key->modulus[i] != 0) {
			break;
		}
	}
	if (i == key->modulus_len) {
		return (0);
	}
	top = key->modulus[i];
	bits = 0;
	while (top != 0) {
		top >>= 1;
		bits++;
	}
	return ((int)(key->modulus_len - i - 1) * 8 + bits);
}

/*
 * EM = signature^exponent mod modulus, written with the modulus length.
 * The signature must be numerically smaller than the modulus: a value at
 * or above it is not a valid signature and is rejected here rather than
 * reduced, which would accept a second encoding of the same value.
 */
static int
rsa_public_op(const tls_rsa_key_t *key, const uint8_t *in, uint8_t *out)
{
	tls_mont_t	ctx;
	tls_mp_t	n, e, m, c;
	int		ret;

	if (key == NULL || in == NULL || out == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (key->modulus_len == 0 ||
	    key->modulus_len > TLS_RSA_MAX_MODULUS ||
	    (key->exponent & 1) == 0) {
		return (TLS_ERR_UNSUPPORTED);
	}
	if (tls_mp_from_bytes(&n, key->modulus, key->modulus_len) != 0 ||
	    tls_mont_init(&ctx, &n) != 0 ||
	    tls_mp_from_bytes(&c, in, key->modulus_len) != 0) {
		tls_mont_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mp_cmp(&c, &n) >= 0) {
		tls_mont_wipe(&ctx);
		return (TLS_ERR_CERT);
	}
	tls_mp_set_u32(&e, key->exponent);
	if (tls_mont_to(&ctx, &m, &c) != 0 ||
	    tls_mont_exp(&ctx, &m, &m, &e) != 0 ||
	    tls_mont_from(&ctx, &m, &m) != 0 ||
	    tls_mp_to_bytes(&m, out, key->modulus_len) != 0) {
		ret = TLS_ERR_CRYPTO;
	} else {
		ret = TLS_OK;
	}
	tls_mp_wipe(&n);
	tls_mp_wipe(&e);
	tls_mp_wipe(&m);
	tls_mp_wipe(&c);
	tls_mont_wipe(&ctx);
	return (ret);
}

/*
 * MGF1 (RFC 8017 appendix B.2.1): the mask is the hash of the seed
 * followed by a four byte big-endian counter, repeated until enough bytes
 * are produced.
 */
static int
mgf1(uint16_t hash, const uint8_t *seed, size_t seed_len, uint8_t *mask,
    size_t mask_len)
{
	const tls_hash_ops_t	*ops;
	tls_hash_state_t	state;
	uint8_t			digest[LC_SHA512_DIGEST_SIZE];
	size_t			done, n;
	uint32_t		counter;

	ops = tls_hash_ops(hash);
	if (ops == NULL || seed == NULL || mask == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	if (mask_len > 0 && seed_len > (size_t)1 << 30) {
		return (TLS_ERR_INVAL);
	}
	done = 0;
	counter = 0;
	while (done < mask_len) {
		uint8_t	be[4];

		be[0] = (uint8_t)(counter >> 24);
		be[1] = (uint8_t)(counter >> 16);
		be[2] = (uint8_t)(counter >> 8);
		be[3] = (uint8_t)counter;
		ops->init(&state);
		ops->update(&state, seed, seed_len);
		ops->update(&state, be, sizeof(be));
		ops->final(&state, digest);
		n = mask_len - done;
		if (n > ops->digest_len) {
			n = ops->digest_len;
		}
		memcpy(mask + done, digest, n);
		done += n;
		counter++;
	}
	lc_wipe(digest, sizeof(digest));
	lc_wipe(&state, sizeof(state));
	return (TLS_OK);
}

int
tls_rsa_verify_pkcs1(const tls_rsa_key_t *key, uint16_t hash,
    const uint8_t *hash_value, size_t hash_len, const uint8_t *sig,
    size_t sig_len)
{
	uint8_t		em[TLS_RSA_MAX_MODULUS];
	const uint8_t	*prefix;
	size_t		prefix_len, expected, k, ps_len;
	int		ret;

	if (key == NULL || hash_value == NULL || sig == NULL) {
		return (TLS_ERR_INVAL);
	}
	prefix = pkcs1_prefix(hash, &prefix_len);
	if (prefix == NULL || hash_len != tls_hash_len(hash)) {
		return (TLS_ERR_UNSUPPORTED);
	}
	k = key->modulus_len;
	expected = prefix_len + hash_len;
	if (sig_len != k || k < expected + 11) {
		return (TLS_ERR_CERT);
	}
	ret = rsa_public_op(key, sig, em);
	if (ret != TLS_OK) {
		return (ret);
	}
	/* EM = 0x00 || 0x01 || 0xff... || 0x00 || DigestInfo */
	if (em[0] != 0x00 || em[1] != 0x01) {
		return (TLS_ERR_CERT);
	}
	ps_len = 0;
	while (2 + ps_len < k && em[2 + ps_len] == 0xff) {
		ps_len++;
	}
	if (ps_len < 8 || 2 + ps_len >= k || em[2 + ps_len] != 0x00) {
		return (TLS_ERR_CERT);
	}
	if (k - (2 + ps_len + 1) != expected) {
		return (TLS_ERR_CERT);
	}
	if (lc_memeq(em + 2 + ps_len + 1, prefix, prefix_len) != 1 ||
	    lc_memeq(em + 2 + ps_len + 1 + prefix_len, hash_value,
	    hash_len) != 1) {
		return (TLS_ERR_CERT);
	}
	return (TLS_OK);
}

int
tls_rsa_verify_pss(const tls_rsa_key_t *key, uint16_t hash,
    const uint8_t *hash_value, size_t hash_len, const uint8_t *sig,
    size_t sig_len, size_t salt_len)
{
	uint8_t		em[TLS_RSA_MAX_MODULUS];
	uint8_t		dbmask[TLS_RSA_MAX_MODULUS];
	uint8_t		hprime[LC_SHA512_DIGEST_SIZE];
	uint8_t		mprime[8 + LC_SHA512_DIGEST_SIZE + LC_SHA512_DIGEST_SIZE];
	const tls_hash_ops_t	*ops;
	tls_hash_state_t	state;
	uint8_t		*db;
	uint8_t		*pe;
	const uint8_t	*salt, *h;
	size_t		k, em_len, db_len, h_len, ps_len, i, lead;
	int		mod_bits, em_bits, unused_bits, ret;

	if (key == NULL || hash_value == NULL || sig == NULL) {
		return (TLS_ERR_INVAL);
	}
	ops = tls_hash_ops(hash);
	if (ops == NULL || hash_len != ops->digest_len) {
		return (TLS_ERR_UNSUPPORTED);
	}
	h_len = ops->digest_len;
	k = key->modulus_len;
	if (sig_len != k) {
		return (TLS_ERR_CERT);
	}
	/*
	 * emBits = modBits - 1, and emLen = ceil(emBits / 8).  For the
	 * usual moduli this equals the modulus length; for a modulus whose
	 * bit length is one more than a multiple of eight it is one byte
	 * shorter, and the leading byte of the k byte result must be zero.
	 */
	mod_bits = rsa_modulus_bits(key);
	em_bits = mod_bits - 1;
	em_len = (size_t)(em_bits + 7) / 8;
	unused_bits = (int)(8 * em_len) - em_bits;
	if (em_len > sizeof(em) || em_len > k ||
	    salt_len > LC_SHA512_DIGEST_SIZE ||
	    em_len < h_len + salt_len + 2) {
		return (TLS_ERR_UNSUPPORTED);
	}
	ret = rsa_public_op(key, sig, em);
	if (ret != TLS_OK) {
		return (ret);
	}
	lead = k - em_len;
	for (i = 0; i < lead; i++) {
		if (em[i] != 0x00) {
			return (TLS_ERR_CERT);
		}
	}
	pe = em + lead;
	if (pe[em_len - 1] != 0xbc) {
		return (TLS_ERR_CERT);
	}
	db_len = em_len - h_len - 1;
	db = pe;
	h = pe + db_len;
	if (unused_bits > 0) {
		if ((db[0] & (uint8_t)(0xff << (8 - unused_bits))) != 0) {
			return (TLS_ERR_CERT);
		}
	}
	if (mgf1(hash, h, h_len, dbmask, db_len) != TLS_OK) {
		return (TLS_ERR_CRYPTO);
	}
	for (i = 0; i < db_len; i++) {
		db[i] ^= dbmask[i];
	}
	if (unused_bits > 0) {
		db[0] &= (uint8_t)(0xff >> unused_bits);
	}
	/* DB = 0x00... || 0x01 || salt */
	if (db_len < salt_len + 1) {
		return (TLS_ERR_CERT);
	}
	ps_len = db_len - salt_len - 1;
	for (i = 0; i < ps_len; i++) {
		if (db[i] != 0x00) {
			return (TLS_ERR_CERT);
		}
	}
	if (db[ps_len] != 0x01) {
		return (TLS_ERR_CERT);
	}
	salt = db + ps_len + 1;
	/* H' = Hash(0x00 x 8 || mHash || salt) */
	memset(mprime, 0, 8);
	memcpy(mprime + 8, hash_value, h_len);
	memcpy(mprime + 8 + h_len, salt, salt_len);
	ops->init(&state);
	ops->update(&state, mprime, 8 + h_len + salt_len);
	ops->final(&state, hprime);
	ret = lc_memeq(hprime, h, h_len) == 1 ? TLS_OK : TLS_ERR_CERT;

	lc_wipe(dbmask, sizeof(dbmask));
	lc_wipe(hprime, sizeof(hprime));
	lc_wipe(mprime, sizeof(mprime));
	lc_wipe(&state, sizeof(state));
	lc_wipe(em, sizeof(em));
	return (ret);
}
