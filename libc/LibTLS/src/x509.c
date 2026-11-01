/* !DEFINES!

$define %type tls_x509_cert as parsed X.509 certificate
$define %func oid_is as function with args value, value length, want, want length
$define %func int_u32 as function with args elem, out
$define %func content_u32 as function with args elem, out
$define %func hash_oid_scheme as function with args oid, oid length, hash
$define %func pss_params as function with args elem, hash, salt length
$define %func sig_scheme as function with args alg, oid, oid length
$define %func parse_rsa_key as function with args raw, raw length, key
$define %func parse_ec_key as function with args params, raw, raw length, key
$define %func parse_spki as function with args spki, key
$define %func parse_basic_constraints as function with args value, value length, cert
$define %func parse_key_usage as function with args value, value length, cert
$define %func parse_eku as function with args value, value length, cert
$define %func parse_san as function with args value, value length, cert
$define %func parse_extensions as function with args cursor, cert
$define %func tls_x509_parse as function with args der, der length, cert
$define %func tls_x509_valid_at as function with args cert, now
$define %func dns_match as function with args pattern, host
$define %func tls_x509_check_host as function with args cert, host
$define %func x509_name_eq as function with args a, a length, b, b length
$define %func tls_x509_verify_signed_by as function with args cert, issuer

*/

/* !SPACE!

$space %internal oid_is, int_u32, content_u32, hash_oid_scheme, pss_params
$space %internal sig_scheme, parse_rsa_key, parse_ec_key, parse_spki
$space %internal parse_basic_constraints, parse_key_usage, parse_eku
$space %internal parse_san, parse_extensions, dns_match
$space %internal x509_name_eq, x509_tolower
$space %export tls_x509_parse, tls_x509_valid_at, tls_x509_check_host
$space %export tls_x509_verify_signed_by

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
 * X.509 certificate parsing (RFC 5280) plus the checks that concern a
 * single certificate: validity period, host name, and whether one
 * certificate signed another.  Chain building against a trust store lives
 * in trust.c.
 *
 * The parser is a reader, not an owner: every byte range it reports points
 * into the caller's DER buffer.  That is deliberate, because a certificate
 * signature is computed over the exact encoded TBSCertificate, and
 * re-encoding a parsed structure to check a signature is how "valid for a
 * different document" bugs get introduced.
 *
 * Three deliberate refusals, stated rather than silent:
 *   - a critical extension that is not understood invalidates the
 *     certificate, as RFC 5280 section 4.2 requires;
 *   - SHA-1 signature algorithms are not mapped to any scheme, so a chain
 *     that uses them fails as unsupported instead of verifying;
 *   - an RSA modulus below 2048 bits is refused, which is what every
 *     current browser does.
 */

#include "asn1_int.h"
#include "libtls_int.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define OID_LEN(name)	(sizeof(name))

#define X509_MIN_RSA_BITS	2048
#define X509_MIN_RSA_BYTES	(X509_MIN_RSA_BITS / 8)

static const uint8_t	g_oid_rsa_enc[] = {
	0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01
};
static const uint8_t	g_oid_rsa_pss[] = {
	0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0a
};
static const uint8_t	g_oid_ec_pubkey[] = {
	0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01
};
static const uint8_t	g_oid_ed25519[] = {
	0x2b, 0x65, 0x70
};
static const uint8_t	g_oid_secp256r1[] = {
	0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07
};
static const uint8_t	g_oid_secp384r1[] = {
	0x2b, 0x81, 0x04, 0x00, 0x22
};
static const uint8_t	g_oid_ecdsa_sha256[] = {
	0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x02
};
static const uint8_t	g_oid_ecdsa_sha384[] = {
	0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x03
};
static const uint8_t	g_oid_rsa_sha256[] = {
	0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0b
};
static const uint8_t	g_oid_rsa_sha384[] = {
	0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0c
};
static const uint8_t	g_oid_rsa_sha512[] = {
	0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0d
};
static const uint8_t	g_oid_sha256[] = {
	0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01
};
static const uint8_t	g_oid_sha384[] = {
	0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x02
};
static const uint8_t	g_oid_sha512[] = {
	0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x03
};
static const uint8_t	g_oid_basic_constraints[] = {
	0x55, 0x1d, 0x13
};
static const uint8_t	g_oid_key_usage[] = {
	0x55, 0x1d, 0x0f
};
static const uint8_t	g_oid_ext_key_usage[] = {
	0x55, 0x1d, 0x25
};
static const uint8_t	g_oid_san[] = {
	0x55, 0x1d, 0x11
};
static const uint8_t	g_oid_eku_server_auth[] = {
	0x2b, 0x06, 0x01, 0x05, 0x05, 0x07, 0x03, 0x01
};
static const uint8_t	g_oid_eku_any[] = {
	0x55, 0x1d, 0x25, 0x00
};

static int
oid_is(const uint8_t *value, size_t value_len, const uint8_t *want,
    size_t want_len)
{
	if (value == NULL || value_len != want_len) {
		return (0);
	}
	return (memcmp(value, want, want_len) == 0 ? 1 : 0);
}

/* A whole INTEGER that fits in 32 bits. */
static int
int_u32(const tls_der_elem_t *elem, uint32_t *out)
{
	const uint8_t	*value;
	size_t		len, i;
	uint32_t	result;

	if (tls_der_integer(elem, &value, &len) != 0 || len > 4) {
		return (-1);
	}
	result = 0;
	for (i = 0; i < len; i++) {
		result = (result << 8) | value[i];
	}
	*out = result;
	return (0);
}

/*
 * An integer that arrives with an implicit context tag, where the tag
 * byte carries the field number instead of the INTEGER tag.  The content
 * is read directly.
 */
static int
content_u32(const tls_der_elem_t *elem, uint32_t *out)
{
	const uint8_t	*value;
	size_t		len, i;
	uint32_t	result;

	if (elem == NULL || out == NULL || elem->constructed) {
		return (-1);
	}
	value = elem->body;
	len = elem->body_len;
	if (len == 0 || len > 5) {
		return (-1);
	}
	if (len == 5) {
		if (value[0] != 0) {
			return (-1);
		}
		value++;
		len--;
	}
	if (len > 1 && value[0] == 0x00 && (value[1] & 0x80) == 0) {
		return (-1);		/* not the minimal encoding */
	}
	result = 0;
	for (i = 0; i < len; i++) {
		result = (result << 8) | value[i];
	}
	*out = result;
	return (0);
}

static int
hash_oid_scheme(const uint8_t *oid, size_t oid_len, uint16_t *hash)
{
	if (oid_is(oid, oid_len, g_oid_sha256, OID_LEN(g_oid_sha256))) {
		*hash = TLS_HASH_SHA256;
		return (1);
	}
	if (oid_is(oid, oid_len, g_oid_sha384, OID_LEN(g_oid_sha384))) {
		*hash = TLS_HASH_SHA384;
		return (1);
	}
	if (oid_is(oid, oid_len, g_oid_sha512, OID_LEN(g_oid_sha512))) {
		*hash = TLS_HASH_SHA512;
		return (1);
	}
	return (0);
}

/*
 * RSASSA-PSS-params (RFC 4055 section 3.1).  Only the two fields that
 * change a verification result are read: the hash and the salt length.
 * Their defaults are SHA-1 and 20, so an absent field is read as the
 * default and then fails the hash mapping, which is the correct outcome
 * for a certificate signed with SHA-1.
 */
static int
pss_params(const tls_der_elem_t *elem, uint16_t *hash, size_t *salt_len)
{
	tls_der_cursor_t	outer, inner;
	tls_der_elem_t		wrapper, field, alg, oid;
	const uint8_t		*oid_value;
	size_t			oid_value_len;

	*hash = 0;
	*salt_len = 20;
	if (elem == NULL || elem->start == NULL) {
		return (-1);
	}
	outer.p = elem->start;
	outer.len = (size_t)(elem->next - elem->start);
	if (tls_der_next(&outer, &wrapper) != 0 || outer.len != 0 ||
	    !wrapper.constructed ||
	    tls_der_expect(&wrapper, TLS_DER_SEQUENCE) != 0 ||
	    tls_der_seq(&wrapper, &outer) != 0) {
		return (-1);
	}
	while (outer.len > 0) {
		if (tls_der_next(&outer, &field) != 0) {
			return (-1);
		}
		if (field.cls != TLS_DER_CLASS_CONTEXT) {
			continue;
		}
		if (field.tag == 0) {
			inner.p = field.body;
			inner.len = field.body_len;
			if (tls_der_next(&inner, &alg) != 0 ||
			    !alg.constructed ||
			    tls_der_seq(&alg, &inner) != 0 ||
			    tls_der_next(&inner, &oid) != 0 ||
			    tls_der_oid(&oid, &oid_value,
			    &oid_value_len) != 0) {
				return (-1);
			}
			if (hash_oid_scheme(oid_value, oid_value_len,
			    hash) == 0) {
				return (-1);
			}
		} else if (field.tag == 2) {
			uint32_t	value;

			if (content_u32(&field, &value) != 0) {
				return (-1);
			}
			*salt_len = value;
		}
	}
	return (*hash == 0 ? -1 : 0);
}

/*
 * signatureAlgorithm -> TLS signature scheme, with the algorithm OID
 * handed back so that the copy inside the TBSCertificate can be compared
 * with the one outside it, as RFC 5280 requires.
 *
 * ecdsa-with-SHA512 is deliberately not mapped: TLS 1.3 pairs it with
 * P-521, which this library does not implement, so accepting it as if it
 * were P-384 would be wrong.
 */
static uint16_t
sig_scheme(const tls_der_elem_t *alg, const uint8_t **oid_out,
    size_t *oid_len_out)
{
	tls_der_cursor_t	cursor;
	tls_der_elem_t		oid, param;
	const uint8_t		*value;
	size_t			len, salt_len;
	uint16_t		hash;

	*oid_out = NULL;
	*oid_len_out = 0;
	if (tls_der_seq(alg, &cursor) != 0 ||
	    tls_der_next(&cursor, &oid) != 0 ||
	    tls_der_oid(&oid, &value, &len) != 0) {
		return (0);
	}
	*oid_out = value;
	*oid_len_out = len;
	if (oid_is(value, len, g_oid_ecdsa_sha256,
	    OID_LEN(g_oid_ecdsa_sha256))) {
		return (TLS_SIG_ECDSA_SECP256R1_SHA256);
	}
	if (oid_is(value, len, g_oid_ecdsa_sha384,
	    OID_LEN(g_oid_ecdsa_sha384))) {
		return (TLS_SIG_ECDSA_SECP384R1_SHA384);
	}
	if (oid_is(value, len, g_oid_ed25519, OID_LEN(g_oid_ed25519))) {
		return (TLS_SIG_ED25519);
	}
	if (oid_is(value, len, g_oid_rsa_sha256, OID_LEN(g_oid_rsa_sha256))) {
		return (TLS_SIG_RSA_PKCS1_SHA256);
	}
	if (oid_is(value, len, g_oid_rsa_sha384, OID_LEN(g_oid_rsa_sha384))) {
		return (TLS_SIG_RSA_PKCS1_SHA384);
	}
	if (oid_is(value, len, g_oid_rsa_sha512, OID_LEN(g_oid_rsa_sha512))) {
		return (TLS_SIG_RSA_PKCS1_SHA512);
	}
	if (oid_is(value, len, g_oid_rsa_pss, OID_LEN(g_oid_rsa_pss))) {
		if (tls_der_next(&cursor, &param) != 0 ||
		    pss_params(&param, &hash, &salt_len) != 0) {
			return (0);
		}
		/*
		 * tls_signature_verify passes the hash length as the PSS
		 * salt length, so a certificate that asks for a different
		 * salt length is refused here instead of being verified
		 * against the wrong length.
		 */
		if (salt_len != tls_hash_len(hash)) {
			return (0);
		}
		if (hash == TLS_HASH_SHA256) {
			return (TLS_SIG_RSA_PSS_RSAE_SHA256);
		}
		if (hash == TLS_HASH_SHA384) {
			return (TLS_SIG_RSA_PSS_RSAE_SHA384);
		}
		if (hash == TLS_HASH_SHA512) {
			return (TLS_SIG_RSA_PSS_RSAE_SHA512);
		}
	}
	return (0);
}

/* RSAPublicKey ::= SEQUENCE { modulus INTEGER, publicExponent INTEGER } */
static int
parse_rsa_key(const uint8_t *raw, size_t raw_len, tls_pubkey_t *key)
{
	tls_der_cursor_t	cursor, inner;
	tls_der_elem_t		seq, modulus, exponent;
	const uint8_t		*value;
	size_t			len;
	uint32_t		exp;

	cursor.p = raw;
	cursor.len = raw_len;
	if (tls_der_next(&cursor, &seq) != 0 || cursor.len != 0 ||
	    !seq.constructed || tls_der_expect(&seq, TLS_DER_SEQUENCE) != 0 ||
	    tls_der_seq(&seq, &inner) != 0 ||
	    tls_der_next(&inner, &modulus) != 0 ||
	    tls_der_next(&inner, &exponent) != 0 || inner.len != 0) {
		return (TLS_ERR_CERT);
	}
	if (tls_der_integer(&modulus, &value, &len) != 0 ||
	    len < X509_MIN_RSA_BYTES || len > TLS_RSA_MAX_MODULUS) {
		return (TLS_ERR_CERT);
	}
	if (int_u32(&exponent, &exp) != 0 || exp < 3 || (exp & 1) == 0) {
		return (TLS_ERR_CERT);
	}
	memcpy(key->rsa_modulus, value, len);
	key->rsa_modulus_len = len;
	key->rsa_exponent = exp;
	key->type = TLS_PK_RSA;
	key->bits = (uint16_t)(len * 8);
	return (TLS_OK);
}

/* The point is the BIT STRING content, in uncompressed form. */
static int
parse_ec_key(const tls_der_elem_t *params, const uint8_t *raw,
    size_t raw_len, tls_pubkey_t *key)
{
	const uint8_t	*oid;
	size_t		oid_len;
	uint16_t	group;
	size_t		field_len;

	if (tls_der_oid(params, &oid, &oid_len) != 0) {
		return (TLS_ERR_CERT);
	}
	if (oid_is(oid, oid_len, g_oid_secp256r1, OID_LEN(g_oid_secp256r1))) {
		group = TLS_GROUP_SECP256R1;
		field_len = 32;
	} else if (oid_is(oid, oid_len, g_oid_secp384r1,
	    OID_LEN(g_oid_secp384r1))) {
		group = TLS_GROUP_SECP384R1;
		field_len = 48;
	} else {
		return (TLS_ERR_UNSUPPORTED);
	}
	if (raw_len != 1 + 2 * field_len ||
	    raw_len > sizeof(key->ec_point)) {
		return (TLS_ERR_CERT);
	}
	if (tls_ec_point_valid(group, raw, raw_len) != TLS_OK) {
		return (TLS_ERR_CERT);
	}
	memcpy(key->ec_point, raw, raw_len);
	key->ec_point_len = raw_len;
	key->group = group;
	key->type = TLS_PK_EC;
	key->bits = (uint16_t)(field_len * 8);
	return (TLS_OK);
}

static int
parse_spki(const tls_der_elem_t *spki, tls_pubkey_t *key)
{
	tls_der_cursor_t	outer, algcur;
	tls_der_elem_t		alg, oid, param, bits;
	const uint8_t		*oid_value, *raw;
	size_t			oid_len, raw_len;
	int			has_param;

	if (tls_der_seq(spki, &outer) != 0 ||
	    tls_der_next(&outer, &alg) != 0 ||
	    tls_der_next(&outer, &bits) != 0 || outer.len != 0) {
		return (TLS_ERR_CERT);
	}
	if (!alg.constructed || tls_der_seq(&alg, &algcur) != 0 ||
	    tls_der_next(&algcur, &oid) != 0 ||
	    tls_der_oid(&oid, &oid_value, &oid_len) != 0) {
		return (TLS_ERR_CERT);
	}
	has_param = tls_der_next(&algcur, &param) == 0;
	if (tls_der_bits(&bits, &raw, &raw_len) != 0) {
		return (TLS_ERR_CERT);
	}
	if (oid_is(oid_value, oid_len, g_oid_rsa_enc,
	    OID_LEN(g_oid_rsa_enc))) {
		return (parse_rsa_key(raw, raw_len, key));
	}
	if (oid_is(oid_value, oid_len, g_oid_ec_pubkey,
	    OID_LEN(g_oid_ec_pubkey))) {
		if (!has_param) {
			return (TLS_ERR_CERT);
		}
		return (parse_ec_key(&param, raw, raw_len, key));
	}
	if (oid_is(oid_value, oid_len, g_oid_ed25519,
	    OID_LEN(g_oid_ed25519))) {
		if (raw_len != LC_ED25519_PUBLIC_KEY_SIZE) {
			return (TLS_ERR_CERT);
		}
		memcpy(key->ed_key, raw, raw_len);
		key->type = TLS_PK_ED25519;
		key->bits = 256;
		return (TLS_OK);
	}
	return (TLS_ERR_UNSUPPORTED);
}

static int
parse_basic_constraints(const uint8_t *value, size_t value_len,
    tls_x509_cert_t *cert)
{
	tls_der_cursor_t	outer, inner;
	tls_der_elem_t		seq, field;
	uint32_t		path_len;

	outer.p = value;
	outer.len = value_len;
	if (tls_der_next(&outer, &seq) != 0 || outer.len != 0 ||
	    !seq.constructed || tls_der_expect(&seq, TLS_DER_SEQUENCE) != 0 ||
	    tls_der_seq(&seq, &inner) != 0) {
		return (TLS_ERR_CERT);
	}
	while (inner.len > 0) {
		if (tls_der_next(&inner, &field) != 0) {
			return (TLS_ERR_CERT);
		}
		if (field.tag == TLS_DER_BOOLEAN &&
		    field.cls == TLS_DER_CLASS_UNIVERSAL) {
			if (tls_der_bool(&field, &cert->is_ca) != 0) {
				return (TLS_ERR_CERT);
			}
		} else if (field.tag == TLS_DER_INTEGER &&
		    field.cls == TLS_DER_CLASS_UNIVERSAL) {
			if (int_u32(&field, &path_len) != 0) {
				return (TLS_ERR_CERT);
			}
			if (path_len > 1024) {
				return (TLS_ERR_CERT);
			}
			cert->path_len = (int)path_len;
		} else {
			return (TLS_ERR_CERT);
		}
	}
	return (TLS_OK);
}

static int
parse_key_usage(const uint8_t *value, size_t value_len,
    tls_x509_cert_t *cert)
{
	tls_der_cursor_t	cursor;
	tls_der_elem_t		bits;
	const uint8_t		*raw;
	size_t			raw_len;
	int			unused;

	cursor.p = value;
	cursor.len = value_len;
	if (tls_der_next(&cursor, &bits) != 0 || cursor.len != 0 ||
	    tls_der_bits_raw(&bits, &raw, &raw_len, &unused) != 0 ||
	    raw_len == 0) {
		return (TLS_ERR_CERT);
	}
	cert->key_usage = 0;
	if ((raw[0] & 0x80) != 0) {
		cert->key_usage |= TLS_KU_DIGITAL_SIGNATURE;	/* bit 0 */
	}
	if ((raw[0] & 0x20) != 0) {
		cert->key_usage |= TLS_KU_KEY_ENCIPHERMENT;	/* bit 2 */
	}
	if ((raw[0] & 0x04) != 0) {
		cert->key_usage |= TLS_KU_KEY_CERT_SIGN;	/* bit 5 */
	}
	if ((raw[0] & 0x02) != 0) {
		cert->key_usage |= TLS_KU_CRL_SIGN;		/* bit 6 */
	}
	return (TLS_OK);
}

static int
parse_eku(const uint8_t *value, size_t value_len, tls_x509_cert_t *cert)
{
	tls_der_cursor_t	outer, inner;
	tls_der_elem_t		seq, oid;
	const uint8_t		*oid_value;
	size_t			oid_len;

	outer.p = value;
	outer.len = value_len;
	if (tls_der_next(&outer, &seq) != 0 || outer.len != 0 ||
	    !seq.constructed || tls_der_expect(&seq, TLS_DER_SEQUENCE) != 0 ||
	    tls_der_seq(&seq, &inner) != 0) {
		return (TLS_ERR_CERT);
	}
	cert->eku_present = 1;
	while (inner.len > 0) {
		if (tls_der_next(&inner, &oid) != 0 ||
		    tls_der_oid(&oid, &oid_value, &oid_len) != 0) {
			return (TLS_ERR_CERT);
		}
		if (oid_is(oid_value, oid_len, g_oid_eku_server_auth,
		    OID_LEN(g_oid_eku_server_auth)) ||
		    oid_is(oid_value, oid_len, g_oid_eku_any,
		    OID_LEN(g_oid_eku_any))) {
			cert->eku_server_auth = 1;
		}
	}
	return (TLS_OK);
}

static int
parse_san(const uint8_t *value, size_t value_len, tls_x509_cert_t *cert)
{
	tls_der_cursor_t	outer, inner;
	tls_der_elem_t		seq, name;
	size_t			i;

	outer.p = value;
	outer.len = value_len;
	if (tls_der_next(&outer, &seq) != 0 || outer.len != 0 ||
	    !seq.constructed || tls_der_expect(&seq, TLS_DER_SEQUENCE) != 0 ||
	    tls_der_seq(&seq, &inner) != 0) {
		return (TLS_ERR_CERT);
	}
	while (inner.len > 0) {
		if (tls_der_next(&inner, &name) != 0) {
			return (TLS_ERR_CERT);
		}
		/* dNSName is [2] IMPLICIT IA5String: context, primitive. */
		if (name.cls != TLS_DER_CLASS_CONTEXT || name.tag != 2 ||
		    name.constructed) {
			continue;
		}
		if (name.body_len == 0 ||
		    name.body_len >= TLS_X509_DNS_MAX) {
			return (TLS_ERR_CERT);
		}
		if (cert->san_count >= TLS_X509_SAN_MAX) {
			continue;
		}
		for (i = 0; i < name.body_len; i++) {
			if (name.body[i] < 0x21 || name.body[i] > 0x7e) {
				return (TLS_ERR_CERT);
			}
		}
		memcpy(cert->san[cert->san_count], name.body, name.body_len);
		cert->san[cert->san_count][name.body_len] = '\0';
		cert->san_count++;
	}
	return (TLS_OK);
}

static int
parse_extensions(tls_der_cursor_t *cursor, tls_x509_cert_t *cert)
{
	tls_der_cursor_t	outer;
	tls_der_elem_t		ext, field, oid, value_elem;
	const uint8_t		*oid_value, *value;
	size_t			oid_len, value_len;
	int			critical, ret;

	while (cursor->len > 0) {
		if (tls_der_next(cursor, &ext) != 0 || !ext.constructed ||
		    tls_der_expect(&ext, TLS_DER_SEQUENCE) != 0) {
			return (TLS_ERR_CERT);
		}
		outer.p = ext.body;
		outer.len = ext.body_len;
		if (tls_der_next(&outer, &oid) != 0 ||
		    tls_der_oid(&oid, &oid_value, &oid_len) != 0 ||
		    tls_der_next(&outer, &field) != 0) {
			return (TLS_ERR_CERT);
		}
		critical = 0;
		if (field.cls == TLS_DER_CLASS_UNIVERSAL &&
		    field.tag == TLS_DER_BOOLEAN) {
			if (tls_der_bool(&field, &critical) != 0 ||
			    tls_der_next(&outer, &value_elem) != 0) {
				return (TLS_ERR_CERT);
			}
		} else {
			value_elem = field;
		}
		if (outer.len != 0 ||
		    tls_der_octets(&value_elem, &value, &value_len) != 0) {
			return (TLS_ERR_CERT);
		}
		if (oid_is(oid_value, oid_len, g_oid_basic_constraints,
		    OID_LEN(g_oid_basic_constraints))) {
			ret = parse_basic_constraints(value, value_len, cert);
		} else if (oid_is(oid_value, oid_len, g_oid_key_usage,
		    OID_LEN(g_oid_key_usage))) {
			ret = parse_key_usage(value, value_len, cert);
		} else if (oid_is(oid_value, oid_len, g_oid_ext_key_usage,
		    OID_LEN(g_oid_ext_key_usage))) {
			ret = parse_eku(value, value_len, cert);
		} else if (oid_is(oid_value, oid_len, g_oid_san,
		    OID_LEN(g_oid_san))) {
			ret = parse_san(value, value_len, cert);
		} else if (critical) {
			return (TLS_ERR_CERT);
		} else {
			continue;	/* a non-critical extension we do not use */
		}
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	return (TLS_OK);
}

int
tls_x509_parse(const uint8_t *der, size_t der_len, tls_x509_cert_t *cert)
{
	tls_der_cursor_t	outer, body, tbs_cur, validity, ext_outer;
	tls_der_elem_t		outer_elem, tbs, tbs_first, serial, sig_alg;
	tls_der_elem_t		sig_bits, inner_alg, elem, validity_seq;
	tls_der_elem_t		issuer, subject, spki, opt, ext_seq;
	const uint8_t		*outer_oid, *inner_oid, *serial_value;
	const uint8_t		*sig;
	size_t			outer_oid_len, inner_oid_len;
	size_t			serial_len, sig_len;
	uint32_t		version;
	int			has_version;

	if (der == NULL || cert == NULL || der_len == 0) {
		return (TLS_ERR_INVAL);
	}
	memset(cert, 0, sizeof(*cert));
	cert->path_len = -1;
	outer.p = der;
	outer.len = der_len;
	if (tls_der_next(&outer, &outer_elem) != 0 || outer.len != 0 ||
	    !outer_elem.constructed ||
	    tls_der_expect(&outer_elem, TLS_DER_SEQUENCE) != 0) {
		return (TLS_ERR_CERT);
	}
	body.p = outer_elem.body;
	body.len = outer_elem.body_len;
	if (tls_der_next(&body, &tbs) != 0 ||
	    tls_der_next(&body, &sig_alg) != 0 ||
	    tls_der_next(&body, &sig_bits) != 0 || body.len != 0) {
		return (TLS_ERR_CERT);
	}
	cert->der = der;
	cert->der_len = der_len;
	cert->tbs = tbs.start;
	cert->tbs_len = (size_t)(tbs.next - tbs.start);
	cert->sig_scheme = sig_scheme(&sig_alg, &outer_oid,
	    &outer_oid_len);
	if (tls_der_bits(&sig_bits, &sig, &sig_len) != 0) {
		return (TLS_ERR_CERT);
	}
	cert->sig = sig;
	cert->sig_len = sig_len;

	if (!tbs.constructed || tls_der_seq(&tbs, &tbs_cur) != 0 ||
	    tls_der_next(&tbs_cur, &tbs_first) != 0) {
		return (TLS_ERR_CERT);
	}
	has_version = 0;
	if (tbs_first.cls == TLS_DER_CLASS_CONTEXT && tbs_first.tag == 0) {
		tls_der_cursor_t	vcursor;
		tls_der_elem_t		velem;

		has_version = 1;
		vcursor.p = tbs_first.body;
		vcursor.len = tbs_first.body_len;
		if (tls_der_next(&vcursor, &velem) != 0 ||
		    vcursor.len != 0 || int_u32(&velem, &version) != 0 ||
		    version != 2) {	/* only v3 has extensions */
			return (TLS_ERR_CERT);
		}
		if (tls_der_next(&tbs_cur, &serial) != 0) {
			return (TLS_ERR_CERT);
		}
	} else {
		serial = tbs_first;
	}
	/* CertificateSerialNumber: positive, at most 20 octets. */
	if (tls_der_integer(&serial, &serial_value, &serial_len) != 0 ||
	    serial_len == 0 || serial_len > sizeof(cert->serial)) {
		return (TLS_ERR_CERT);
	}
	memcpy(cert->serial, serial_value, serial_len);
	cert->serial_len = serial_len;

	/*
	 * The inner signature algorithm is the same field as the outer one
	 * and RFC 5280 requires them to agree.  An algorithm this
	 * implementation cannot verify -- SHA-1, for instance -- is not a
	 * parse error: the scheme is left at zero, the certificate can
	 * still serve as a trust anchor, and any signature that actually
	 * has to be checked with it fails at verification time instead.
	 * Every system bundle has old roots signed that way, and refusing
	 * them here would make the roots unusable for the chains they
	 * still anchor.  sig_scheme fills in the OID whatever it maps.
	 */
	if (tls_der_next(&tbs_cur, &inner_alg) != 0) {
		return (TLS_ERR_CERT);
	}
	(void)sig_scheme(&inner_alg, &inner_oid, &inner_oid_len);
	if (inner_oid_len == 0 ||
	    !oid_is(inner_oid, inner_oid_len, outer_oid, outer_oid_len)) {
		return (TLS_ERR_CERT);
	}
	if (tls_der_next(&tbs_cur, &issuer) != 0 ||
	    tls_der_next(&tbs_cur, &validity_seq) != 0 ||
	    tls_der_next(&tbs_cur, &subject) != 0 ||
	    tls_der_next(&tbs_cur, &spki) != 0) {
		return (TLS_ERR_CERT);
	}
	cert->issuer = issuer.start;
	cert->issuer_len = (size_t)(issuer.next - issuer.start);
	cert->subject = subject.start;
	cert->subject_len = (size_t)(subject.next - subject.start);

	if (!validity_seq.constructed ||
	    tls_der_seq(&validity_seq, &validity) != 0 ||
	    tls_der_next(&validity, &elem) != 0 ||
	    tls_der_time(&elem, &cert->not_before) != 0 ||
	    tls_der_next(&validity, &elem) != 0 ||
	    tls_der_time(&elem, &cert->not_after) != 0 ||
	    validity.len != 0 ||
	    cert->not_after < cert->not_before) {
		return (TLS_ERR_CERT);
	}
	if (parse_spki(&spki, &cert->key) != TLS_OK) {
		return (TLS_ERR_CERT);
	}
	while (tbs_cur.len > 0) {
		if (tls_der_next(&tbs_cur, &opt) != 0) {
			return (TLS_ERR_CERT);
		}
		if (opt.cls != TLS_DER_CLASS_CONTEXT) {
			return (TLS_ERR_CERT);
		}
		if (opt.tag == 1 || opt.tag == 2) {
			continue;	/* unique identifiers, unused */
		}
		if (opt.tag != 3) {
			return (TLS_ERR_CERT);
		}
		if (!has_version) {
			return (TLS_ERR_CERT);
		}
		ext_outer.p = opt.body;
		ext_outer.len = opt.body_len;
		if (tls_der_next(&ext_outer, &ext_seq) != 0 ||
		    !ext_seq.constructed ||
		    tls_der_expect(&ext_seq, TLS_DER_SEQUENCE) != 0) {
			return (TLS_ERR_CERT);
		}
		outer.p = ext_seq.body;
		outer.len = ext_seq.body_len;
		if (parse_extensions(&outer, cert) != TLS_OK) {
			return (TLS_ERR_CERT);
		}
	}
	return (TLS_OK);
}

int
tls_x509_valid_at(const tls_x509_cert_t *cert, int64_t now)
{
	if (cert == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (now < cert->not_before) {
		return (TLS_ERR_CERT);
	}
	if (now > cert->not_after) {
		return (TLS_ERR_CERT);
	}
	return (TLS_OK);
}

static int
ascii_lower(int c)
{
	if (c >= 'A' && c <= 'Z') {
		return (c - 'A' + 'a');
	}
	return (c);
}

static int
str_eq_ci(const char *a, size_t a_len, const char *b, size_t b_len)
{
	size_t	i;

	if (a_len != b_len) {
		return (0);
	}
	for (i = 0; i < a_len; i++) {
		if (ascii_lower((unsigned char)a[i]) !=
		    ascii_lower((unsigned char)b[i])) {
			return (0);
		}
	}
	return (1);
}

/*
 * Wildcard matching per RFC 6125 section 6.4.3: the wildcard may stand
 * for exactly one label, it must be the leftmost label, and the pattern
 * must not contain it anywhere else.  "*.example.com" matches
 * "www.example.com" and not "a.b.example.com".
 */
static int
dns_match(const char *pattern, const char *host)
{
	size_t	pattern_len, host_len, rest_len;
	const char	*dot;

	pattern_len = strlen(pattern);
	host_len = strlen(host);
	if (pattern_len == 0 || host_len == 0) {
		return (0);
	}
	if (pattern[0] != '*') {
		return (str_eq_ci(pattern, pattern_len, host, host_len));
	}
	if (pattern_len < 3 || pattern[1] != '.') {
		return (0);
	}
	dot = strchr(host, '.');
	if (dot == NULL || dot == host) {
		return (0);
	}
	rest_len = pattern_len - 1;		/* skip the '*' */
	return (str_eq_ci(pattern + 1, rest_len, dot, host_len -
	    (size_t)(dot - host)));
}

int
tls_x509_check_host(const tls_x509_cert_t *cert, const char *host)
{
	int	i;

	if (cert == NULL || host == NULL || host[0] == '\0') {
		return (TLS_ERR_INVAL);
	}
	/*
	 * No subjectAltName means no match: the common name fallback was
	 * removed from every browser and RFC 6125 deprecates it, so a
	 * certificate without SAN simply does not identify a host here.
	 */
	if (cert->san_count == 0) {
		return (TLS_ERR_CERT);
	}
	for (i = 0; i < cert->san_count; i++) {
		if (dns_match(cert->san[i], host) != 0) {
			return (TLS_OK);
		}
	}
	return (TLS_ERR_CERT);
}

/*
 * Two X.500 names are the same name when they hold the same attributes with
 * the same values, not when their DER happens to be byte for byte identical.
 * RFC 5280 section 7.1 requires the comparison to be done on the parsed
 * form: a PrintableString and a UTF8String with the same text are the same
 * value, the order of the attributes inside one RDN carries no meaning, and
 * the encoding a CA chose for its own name says nothing about the name.
 *
 * Comparing the raw bytes instead rejects chains that are perfectly valid,
 * and does it selectively, which is what makes the symptom so confusing:
 * Google's intermediate names its issuer with one encoding and the root in
 * the trust store holds the same name in another, so the anchor is never
 * found, while a CA that happened to encode both sides identically works.
 *
 * String values are compared case-insensitively with runs of spaces
 * collapsed, which is the LDAP string matching rule RFC 5280 refers to for
 * the attributes that use it; values of any other type must be byte equal.
 * The name only decides whether two certificates belong together -- the
 * signature is what proves it -- so a comparison that is slightly generous
 * with case cannot make a chain verify that otherwise would not.
 */
#define X509_NAME_MAX_AVA	64
/* Longest attribute value compared as text; CA names are far shorter. */
#define X509_NAME_VALUE_MAX	256

static int
x509_tolower(int c)
{
	return ((c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c);
}

/* Tag of an ASN.1 string type we know how to compare as text. */
static int
name_is_string(uint32_t tag)
{
	switch (tag) {
	case TLS_DER_UTF8_STRING:
	case TLS_DER_PRINTABLE_STRING:
	case TLS_DER_IA5_STRING:
	case 18:			/* NumericString */
	case 20:			/* TeletexString */
	case 26:			/* VisibleString */
	case 27:			/* GeneralString */
		return (1);
	default:
		return (0);
	}
}

/*
 * Copies a string value into a plain byte buffer, decoding the two wide
 * encodings.  A value too long for the buffer is refused rather than
 * truncated: a truncated name could compare equal to a different one.
 */
static int
name_value_bytes(const tls_der_elem_t *elem, uint8_t *out, size_t cap,
    size_t *out_len)
{
	size_t	i, n;

	if (elem->tag == 30 || elem->tag == 28) {
		/* BMPString is UTF-16BE, UniversalString is UTF-32BE. */
		size_t	unit = (elem->tag == 30) ? 2 : 4;

		if (elem->body_len % unit != 0) {
			return (-1);
		}
		n = 0;
		for (i = 0; i + unit <= elem->body_len; i += unit) {
			uint32_t	cp;

			if (unit == 2) {
				cp = ((uint32_t)elem->body[i] << 8) |
				    elem->body[i + 1];
			} else {
				cp = ((uint32_t)elem->body[i] << 24) |
				    ((uint32_t)elem->body[i + 1] << 16) |
				    ((uint32_t)elem->body[i + 2] << 8) |
				    elem->body[i + 3];
			}
			/*
			 * Only the ASCII range is folded; anything wider is
			 * carried through as its low byte, which keeps two
			 * equal wide strings equal.
			 */
			if (n + 1 >= cap) {
				return (-1);
			}
			out[n++] = (uint8_t)(cp & 0x7f);
		}
		*out_len = n;
		return (0);
	}
	if (elem->body_len >= cap) {
		return (-1);
	}
	memcpy(out, elem->body, elem->body_len);
	*out_len = elem->body_len;
	return (0);
}

static int
name_text_eq(const tls_der_elem_t *a, const tls_der_elem_t *b)
{
	uint8_t	ab[X509_NAME_VALUE_MAX];
	uint8_t	bb[X509_NAME_VALUE_MAX];
	size_t	an, bn, ai, bi;

	an = sizeof(ab);
	bn = sizeof(bb);
	if (name_value_bytes(a, ab, an, &an) != 0 ||
	    name_value_bytes(b, bb, bn, &bn) != 0) {
		return (0);
	}
	/*
	 * Leading and trailing spaces are insignificant and a run of them
	 * counts as one, which is what caseIgnoreMatch says.
	 */
	ai = 0;
	bi = 0;
	for (;;) {
		while (ai < an && ab[ai] == ' ') {
			ai++;
		}
		while (bi < bn && bb[bi] == ' ') {
			bi++;
		}
		if (ai == an || bi == bn) {
			return (ai == an && bi == bn);
		}
		if (ab[ai] == ' ' || bb[bi] == ' ') {
			continue;	/* collapse: both sides are at a run */
		}
		if (x509_tolower(ab[ai]) != x509_tolower(bb[bi])) {
			return (0);
		}
		ai++;
		bi++;
	}
}

/* One AttributeTypeAndValue against another: same OID, equal value. */
static int
name_ava_eq(const tls_der_elem_t *a, const tls_der_elem_t *b)
{
	tls_der_cursor_t	ca, cb;
	tls_der_elem_t		oa, va, ob, vb;

	if (tls_der_seq(a, &ca) != 0 || tls_der_seq(b, &cb) != 0) {
		return (0);
	}
	if (tls_der_next(&ca, &oa) != 0 || tls_der_next(&ca, &va) != 0 ||
	    tls_der_next(&cb, &ob) != 0 || tls_der_next(&cb, &vb) != 0) {
		return (0);
	}
	if (oa.tag != TLS_DER_OID || ob.tag != TLS_DER_OID ||
	    oa.body_len != ob.body_len ||
	    memcmp(oa.body, ob.body, oa.body_len) != 0) {
		return (0);
	}
	if (va.body_len == vb.body_len && va.tag == vb.tag &&
	    memcmp(va.body, vb.body, va.body_len) == 0) {
		return (1);
	}
	if (name_is_string(va.tag) && name_is_string(vb.tag)) {
		return (name_text_eq(&va, &vb));
	}
	return (0);
}

/*
 * One RDN against another.  A RelativeDistinguishedName is a SET, so its
 * attributes have no order: every attribute on one side has to have a
 * partner on the other, and neither side may have one left over.
 */
static int
name_rdn_eq(const tls_der_elem_t *a, const tls_der_elem_t *b)
{
	tls_der_elem_t	ae[X509_NAME_MAX_AVA];
	tls_der_elem_t	be[X509_NAME_MAX_AVA];
	tls_der_cursor_t	ca, cb;
	size_t		an, bn, i, j;
	uint64_t	used;

	an = 0;
	bn = 0;
	if (tls_der_seq(a, &ca) != 0 || tls_der_seq(b, &cb) != 0) {
		return (0);
	}
	while (an < X509_NAME_MAX_AVA && tls_der_next(&ca, &ae[an]) == 0) {
		an++;
	}
	while (bn < X509_NAME_MAX_AVA && tls_der_next(&cb, &be[bn]) == 0) {
		bn++;
	}
	if (an != bn || an == 0) {
		return (0);
	}
	used = 0;
	for (i = 0; i < an; i++) {
		for (j = 0; j < bn; j++) {
			if ((used & ((uint64_t)1 << j)) == 0 &&
			    name_ava_eq(&ae[i], &be[j])) {
				used |= (uint64_t)1 << j;
				break;
			}
		}
		if (j == bn) {
			return (0);
		}
	}
	return (1);
}

int
x509_name_eq(const uint8_t *a, size_t a_len, const uint8_t *b, size_t b_len)
{
	tls_der_cursor_t	ca, cb;
	tls_der_elem_t		ea, eb, ra, rb;

	if (a == NULL || b == NULL) {
		return (0);
	}
	if (a_len == b_len && memcmp(a, b, a_len) == 0) {
		return (1);		/* the common case, byte for byte */
	}
	/* Both are an RDNSequence: a SEQUENCE of SET OF AttributeTypeAndValue. */
	ca.p = a;
	ca.len = a_len;
	cb.p = b;
	cb.len = b_len;
	if (tls_der_next(&ca, &ea) != 0 || tls_der_seq(&ea, &ca) != 0 ||
	    tls_der_next(&cb, &eb) != 0 || tls_der_seq(&eb, &cb) != 0) {
		return (0);
	}
	for (;;) {
		int	ha, hb;

		ha = (tls_der_next(&ca, &ra) == 0);
		hb = (tls_der_next(&cb, &rb) == 0);
		if (!ha || !hb) {
			return (ha == hb);
		}
		if (ra.tag != TLS_DER_SET || rb.tag != TLS_DER_SET ||
		    name_rdn_eq(&ra, &rb) == 0) {
			return (0);
		}
	}
}

int
tls_x509_verify_signed_by(const tls_x509_cert_t *cert,
    const tls_x509_cert_t *issuer)
{
	if (cert == NULL || issuer == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (x509_name_eq(cert->issuer, cert->issuer_len, issuer->subject,
	    issuer->subject_len) == 0) {
		return (TLS_ERR_CERT);
	}
	if (issuer->is_ca != 1) {
		return (TLS_ERR_CERT);
	}
	if (issuer->key_usage != 0 &&
	    (issuer->key_usage & TLS_KU_KEY_CERT_SIGN) == 0) {
		return (TLS_ERR_CERT);
	}
	if (cert->sig_scheme == 0) {
		return (TLS_ERR_UNSUPPORTED);
	}
	return (tls_signature_verify_cert(cert->sig_scheme, &issuer->key,
	    cert->tbs, cert->tbs_len, cert->sig, cert->sig_len));
}
