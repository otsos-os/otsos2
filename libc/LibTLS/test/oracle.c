/* !DEFINES!

$define %func put_hex as procedure with args label, data, length
$define %func rand_bytes as procedure with args buffer, length
$define %func mode_gcm as function with args count
$define %func dump_bn as procedure with args label, number
$define %func mode_ecdh as function with args count
$define %func sign_vector as function with args key, digest name, pss, message, message length, signature, signature length
$define %func emit_sig as procedure with args name, code, key, message, message length, signature, signature length
$define %func mode_sig as function with args count
$define %func mode_gcmopen as function with args key, nonce, additional data, ciphertext, tag
$define %func hex2bin as function with args hex, out, limit
$define %func main as function with args arguments, argument vector

*/

/* !SPACE!

$space %internal put_hex, rand_bytes, mode_gcm, dump_bn, mode_ecdh
$space %internal sign_vector, emit_sig, mode_sig, mode_gcmopen, hex2bin
$space %export main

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
 * OpenSSL oracle: writes the vector files the host tests check against.
 *
 * This is a test tool, not part of otsos.  It uses OpenSSL 3 to produce
 * expected results for AES-GCM, ECDH on P-256, P-384 and X25519, and for
 * RSA, ECDSA and Ed25519 signatures, so the otsos implementations are
 * compared against an independent one instead of against themselves.
 *
 * usage: oracle gcm|ecdh|sig [count]
 */

#include <openssl/bn.h>
#include <openssl/core_names.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/rsa.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t
hex2bin(const char *hex, unsigned char *out, size_t limit)
{
	size_t	i, n;

	if (hex == NULL) {
		return (0);
	}
	n = strlen(hex) / 2;
	if (strlen(hex) % 2 != 0 || n > limit) {
		return (0);
	}
	for (i = 0; i < n; i++) {
		unsigned int	byte;

		if (sscanf(hex + 2 * i, "%2x", &byte) != 1) {
			return (0);
		}
		out[i] = (unsigned char)byte;
	}
	return (n);
}

static void
put_hex(const char *label, const unsigned char *p, size_t len)
{
	size_t	i;

	printf("%s=", label);
	for (i = 0; i < len; i++) {
		printf("%02x", p[i]);
	}
	printf("\n");
}

static void
rand_bytes(unsigned char *p, size_t len)
{
	if (len > 0 && RAND_bytes(p, (int)len) != 1) {
		fprintf(stderr, "RAND_bytes failed\n");
		exit(1);
	}
}

static int
mode_gcm(int count)
{
	unsigned char	 key[32], iv[32], aad[64], pt[256], ct[256], tag[16];
	unsigned char	 back[256];
	EVP_CIPHER_CTX	*ctx;
	const EVP_CIPHER *cipher;
	int		 keylen, ivlen, aadlen, ptlen, outl, tmpl;
	int		 i, ret, ok;

	for (i = 0; i < count; i++) {
		keylen = (i % 3 == 0) ? 16 : (i % 3 == 1) ? 24 : 32;
		ivlen = 1 + (int)(random() % 16);
		aadlen = (int)(random() % 65);
		ptlen = (int)(random() % 129);
		rand_bytes(key, (size_t)keylen);
		rand_bytes(iv, (size_t)ivlen);
		rand_bytes(aad, (size_t)aadlen);
		rand_bytes(pt, (size_t)ptlen);
		cipher = keylen == 16 ? EVP_aes_128_gcm() :
		    keylen == 24 ? EVP_aes_192_gcm() : EVP_aes_256_gcm();
		memset(ct, 0, sizeof(ct));
		ctx = EVP_CIPHER_CTX_new();
		ok = EVP_EncryptInit_ex(ctx, cipher, NULL, NULL, NULL) == 1 &&
		    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, ivlen,
		    NULL) == 1 &&
		    EVP_EncryptInit_ex(ctx, NULL, NULL, key, iv) == 1;
		outl = 0;
		if (ok && aadlen > 0) {
			ok = EVP_EncryptUpdate(ctx, NULL, &outl, aad, aadlen)
			    == 1;
		}
		if (ok && ptlen > 0) {
			ok = EVP_EncryptUpdate(ctx, ct, &outl, pt, ptlen) == 1;
		}
		if (!ok || EVP_EncryptFinal_ex(ctx, ct + outl, &tmpl) != 1 ||
		    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16,
		    tag) != 1) {
			fprintf(stderr, "gcm encrypt failed\n");
			return (1);
		}
		EVP_CIPHER_CTX_free(ctx);

		ctx = EVP_CIPHER_CTX_new();
		ok = EVP_DecryptInit_ex(ctx, cipher, NULL, NULL, NULL) == 1 &&
		    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, ivlen,
		    NULL) == 1 &&
		    EVP_DecryptInit_ex(ctx, NULL, NULL, key, iv) == 1;
		outl = 0;
		if (ok && aadlen > 0) {
			ok = EVP_DecryptUpdate(ctx, NULL, &outl, aad, aadlen)
			    == 1;
		}
		if (ok && ptlen > 0) {
			ok = EVP_DecryptUpdate(ctx, back, &outl, ct, ptlen)
			    == 1;
		}
		if (ok) {
			(void)EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16,
			    tag);
		}
		ret = ok ? EVP_DecryptFinal_ex(ctx, back + outl, &tmpl) : 0;
		EVP_CIPHER_CTX_free(ctx);
		if (ret != 1 || memcmp(back, pt, (size_t)ptlen) != 0) {
			fprintf(stderr, "gcm round trip failed\n");
			return (1);
		}
		printf("gcm keylen=%d ivlen=%d aadlen=%d ptlen=%d\n", keylen,
		    ivlen, aadlen, ptlen);
		put_hex("key", key, (size_t)keylen);
		put_hex("iv", iv, (size_t)ivlen);
		put_hex("aad", aad, (size_t)aadlen);
		put_hex("pt", pt, (size_t)ptlen);
		put_hex("ct", ct, (size_t)ptlen);
		put_hex("tag", tag, 16);
		printf("\n");
	}
	return (0);
}

static void
dump_bn(const char *label, const BIGNUM *bn)
{
	unsigned char	buf[512];
	int		len;

	len = BN_bn2binpad(bn, buf, BN_num_bytes(bn));
	if (len < 0) {
		fprintf(stderr, "bn encode failed\n");
		exit(1);
	}
	put_hex(label, buf, (size_t)len);
}

static int
mode_ecdh(int count)
{
	static const char	*groups[] = { "P-256", "P-384", "X25519" };
	static const int	 groupids[] = { 0x0017, 0x0018, 0x001d };
	EVP_PKEY	*a, *b;
	EVP_PKEY_CTX	*ctx;
	unsigned char	 peer[256], shared[256], mypub[256], privbytes[80];
	size_t		 peerlen, sharedlen, publen, privlen;
	BIGNUM		*priv;
	int		 i, g;

	for (i = 0; i < count; i++) {
		g = i % 3;
		if (g == 2) {
			a = EVP_PKEY_Q_keygen(NULL, NULL, "X25519");
			b = EVP_PKEY_Q_keygen(NULL, NULL, "X25519");
		} else {
			a = EVP_PKEY_Q_keygen(NULL, NULL, "EC", groups[g]);
			b = EVP_PKEY_Q_keygen(NULL, NULL, "EC", groups[g]);
		}
		if (a == NULL || b == NULL) {
			fprintf(stderr, "keygen %s failed\n", groups[g]);
			return (1);
		}
		ctx = EVP_PKEY_CTX_new(a, NULL);
		if (ctx == NULL || EVP_PKEY_derive_init(ctx) != 1 ||
		    EVP_PKEY_derive_set_peer(ctx, b) != 1) {
			fprintf(stderr, "derive init failed\n");
			return (1);
		}
		sharedlen = sizeof(shared);
		if (EVP_PKEY_derive(ctx, shared, &sharedlen) != 1) {
			fprintf(stderr, "derive failed\n");
			return (1);
		}
		EVP_PKEY_CTX_free(ctx);
		printf("ecdh group=0x%04x\n", groupids[g]);
		/*
		 * X25519 keys are raw byte strings, so they are read with
		 * the raw accessors; the NIST curves keep the scalar in a
		 * BIGNUM and are padded to the field width.
		 */
		if (EVP_PKEY_is_a(a, "X25519")) {
			privlen = sizeof(privbytes);
			if (EVP_PKEY_get_raw_private_key(a, privbytes,
			    &privlen) != 1) {
				fprintf(stderr, "x25519 priv failed\n");
				return (1);
			}
		} else {
			priv = NULL;
			if (EVP_PKEY_get_bn_param(a, OSSL_PKEY_PARAM_PRIV_KEY,
			    &priv) != 1) {
				fprintf(stderr, "ec priv failed\n");
				return (1);
			}
			privlen = (size_t)g == 0 ? 32 : 48;
			if (BN_bn2binpad(priv, privbytes,
			    (int)privlen) != (int)privlen) {
				fprintf(stderr, "ec priv encode failed\n");
				return (1);
			}
			BN_free(priv);
		}
		put_hex("priv", privbytes, privlen);
		publen = 0;
		if (EVP_PKEY_get_octet_string_param(a,
		    OSSL_PKEY_PARAM_PUB_KEY, mypub, sizeof(mypub),
		    &publen) != 1) {
			fprintf(stderr, "own pub failed\n");
			return (1);
		}
		put_hex("pub", mypub, publen);
		peerlen = 0;
		if (EVP_PKEY_get_octet_string_param(b,
		    OSSL_PKEY_PARAM_PUB_KEY, peer, sizeof(peer),
		    &peerlen) != 1) {
			fprintf(stderr, "peer pub failed\n");
			return (1);
		}
		put_hex("peer", peer, peerlen);
		put_hex("shared", shared, sharedlen);
		printf("\n");
		EVP_PKEY_free(a);
		EVP_PKEY_free(b);
	}
	return (0);
}

static int
sign_vector(EVP_PKEY *pkey, const char *mdname, int pss,
    const unsigned char *msg, size_t msglen, unsigned char *sig,
    size_t *siglen)
{
	EVP_MD_CTX	*mctx;
	EVP_PKEY_CTX	*pctx = NULL;
	int		 ok;

	mctx = EVP_MD_CTX_new();
	ok = EVP_DigestSignInit(mctx, &pctx,
	    mdname == NULL ? NULL : EVP_get_digestbyname(mdname), NULL,
	    pkey) == 1;
	if (ok && pss) {
		ok = EVP_PKEY_CTX_set_rsa_padding(pctx,
		    RSA_PKCS1_PSS_PADDING) == 1 &&
		    EVP_PKEY_CTX_set_rsa_pss_saltlen(pctx,
		    RSA_PSS_SALTLEN_DIGEST) == 1;
	}
	if (ok) {
		ok = EVP_DigestSign(mctx, sig, siglen, msg, msglen) == 1;
	}
	EVP_MD_CTX_free(mctx);
	return (ok ? 0 : -1);
}

static void
emit_sig(const char *name, int code, EVP_PKEY *pkey,
    const unsigned char *msg, size_t msglen, const unsigned char *sig,
    size_t siglen)
{
	BIGNUM		*bn = NULL;
	unsigned char	 buf[1024];
	size_t		 len;
	char		 group[64];
	int		 type;

	type = EVP_PKEY_is_a(pkey, "RSA") ? 1 :
	    EVP_PKEY_is_a(pkey, "EC") ? 2 : 3;
	printf("sig name=%s code=0x%04x type=%d\n", name, code, type);
	if (type == 1) {
		/*
		 * get_bn_param allocates only when the pointer it is given
		 * is NULL, so it is set here and freed after each call.
		 */
		if (EVP_PKEY_get_bn_param(pkey, OSSL_PKEY_PARAM_RSA_N,
		    &bn) != 1) {
			fprintf(stderr, "rsa n failed\n");
			exit(1);
		}
		dump_bn("n", bn);
		BN_free(bn);
		bn = NULL;
		if (EVP_PKEY_get_bn_param(pkey, OSSL_PKEY_PARAM_RSA_E,
		    &bn) != 1) {
			fprintf(stderr, "rsa e failed\n");
			exit(1);
		}
		dump_bn("e", bn);
		BN_free(bn);
		bn = NULL;
	} else if (type == 2) {
		len = 0;
		if (EVP_PKEY_get_octet_string_param(pkey,
		    OSSL_PKEY_PARAM_PUB_KEY, buf, sizeof(buf), &len) != 1) {
			fprintf(stderr, "ec pub failed\n");
			exit(1);
		}
		put_hex("point", buf, len);
		if (EVP_PKEY_get_utf8_string_param(pkey,
		    OSSL_PKEY_PARAM_GROUP_NAME, group, sizeof(group),
		    NULL) != 1) {
			fprintf(stderr, "ec group failed\n");
			exit(1);
		}
		printf("group=%s\n", group);
	} else {
		len = 0;
		if (EVP_PKEY_get_octet_string_param(pkey,
		    OSSL_PKEY_PARAM_PUB_KEY, buf, sizeof(buf), &len) != 1) {
			fprintf(stderr, "ed pub failed\n");
			exit(1);
		}
		put_hex("edkey", buf, len);
	}
	put_hex("msg", msg, msglen);
	put_hex("sig", sig, siglen);
	printf("\n");
}

static int
mode_sig(int count)
{
	EVP_PKEY	*pkey;
	unsigned char	 msg[64], sig[1024];
	size_t		 siglen;
	const char	*mdname, *name;
	int		 i, code, pss, kind;

	for (i = 0; i < count; i++) {
		kind = i % 9;
		mdname = NULL;
		pss = 0;
		code = 0;
		name = "";
		rand_bytes(msg, sizeof(msg));
		switch (kind) {
		case 0:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL, "RSA",
			    (size_t)2048);
			mdname = "SHA256";
			code = 0x0401;
			name = "rsa_pkcs1_sha256";
			break;
		case 1:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL,
			    "RSA", (size_t)2048);
			mdname = "SHA384";
			code = 0x0501;
			name = "rsa_pkcs1_sha384";
			break;
		case 2:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL,
			    "RSA", (size_t)2048);
			mdname = "SHA512";
			code = 0x0601;
			name = "rsa_pkcs1_sha512";
			break;
		case 3:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL,
			    "RSA", (size_t)2048);
			mdname = "SHA256";
			code = 0x0804;
			pss = 1;
			name = "rsa_pss_sha256";
			break;
		case 4:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL,
			    "RSA", (size_t)2048);
			mdname = "SHA384";
			code = 0x0805;
			pss = 1;
			name = "rsa_pss_sha384";
			break;
		case 5:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL, "RSA",
			    (size_t)3072);
			mdname = "SHA512";
			code = 0x0806;
			pss = 1;
			name = "rsa_pss_sha512";
			break;
		case 6:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL, "EC", "P-256");
			mdname = "SHA256";
			code = 0x0403;
			name = "ecdsa_p256_sha256";
			break;
		case 7:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL, "EC", "P-384");
			mdname = "SHA384";
			code = 0x0503;
			name = "ecdsa_p384_sha384";
			break;
		default:
			pkey = EVP_PKEY_Q_keygen(NULL, NULL, "ED25519");
			code = 0x0807;
			name = "ed25519";
			break;
		}
		if (pkey == NULL) {
			fprintf(stderr, "keygen failed for %s\n", name);
			return (1);
		}
		siglen = sizeof(sig);
		if (sign_vector(pkey, mdname, pss, msg, sizeof(msg), sig,
		    &siglen) != 0) {
			fprintf(stderr, "sign failed for %s\n", name);
			return (1);
		}
		emit_sig(name, code, pkey, msg, sizeof(msg), sig, siglen);
		EVP_PKEY_free(pkey);
	}
	return (0);
}

/*
 * Decrypt one AES-GCM record with OpenSSL's own implementation, given the
 * key, nonce, additional data, ciphertext and tag.  This is how the TLS
 * 1.2 record framing is checked against an independent implementation
 * rather than against the code that produced it.
 */
static int
mode_gcmopen(const char *key_hex, const char *nonce_hex, const char *aad_hex,
    const char *ct_hex, const char *tag_hex)
{
	unsigned char	key[32], nonce[16], aad[64], ct[1024], tag[16];
	unsigned char	pt[1024];
	size_t		key_len, nonce_len, aad_len, ct_len, tag_len;
	EVP_CIPHER_CTX	*ctx;
	int		outl, tmpl, ok;

	key_len = hex2bin(key_hex, key, sizeof(key));
	nonce_len = hex2bin(nonce_hex, nonce, sizeof(nonce));
	aad_len = hex2bin(aad_hex, aad, sizeof(aad));
	ct_len = hex2bin(ct_hex, ct, sizeof(ct));
	tag_len = hex2bin(tag_hex, tag, sizeof(tag));
	if (key_len == 0 || nonce_len == 0 || tag_len != 16) {
		fprintf(stderr, "bad arguments\n");
		return (1);
	}
	ctx = EVP_CIPHER_CTX_new();
	ok = EVP_DecryptInit_ex(ctx, key_len == 16 ? EVP_aes_128_gcm() :
	    EVP_aes_256_gcm(), NULL, NULL, NULL) == 1 &&
	    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, (int)nonce_len,
	    NULL) == 1 &&
	    EVP_DecryptInit_ex(ctx, NULL, NULL, key, nonce) == 1;
	outl = 0;
	if (ok && aad_len > 0) {
		ok = EVP_DecryptUpdate(ctx, NULL, &outl, aad, (int)aad_len)
		    == 1;
	}
	if (ok && ct_len > 0) {
		ok = EVP_DecryptUpdate(ctx, pt, &outl, ct, (int)ct_len) == 1;
	}
	if (ok) {
		(void)EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, tag);
	}
	tmpl = ok ? EVP_DecryptFinal_ex(ctx, pt + outl, &tmpl) : 0;
	EVP_CIPHER_CTX_free(ctx);
	if (tmpl != 1) {
		printf("AUTH FAIL\n");
		return (2);
	}
	printf("AUTH OK pt=");
	for (int i = 0; i < outl; i++) {
		printf("%02x", pt[i]);
	}
	printf("\n");
	return (0);
}

int
main(int argc, char **argv)
{
	int	count;

	if (argc < 2) {
		fprintf(stderr, "usage: oracle gcm|ecdh|sig [count]\n");
		return (1);
	}
	count = argc > 2 ? atoi(argv[2]) : 8;
	if (strcmp(argv[1], "gcm") == 0) {
		return (mode_gcm(count));
	}
	if (strcmp(argv[1], "ecdh") == 0) {
		return (mode_ecdh(count));
	}
	if (strcmp(argv[1], "sig") == 0) {
		return (mode_sig(count));
	}
	if (strcmp(argv[1], "gcmopen") == 0 && argc == 7) {
		return (mode_gcmopen(argv[2], argv[3], argv[4], argv[5],
		    argv[6]));
	}
	fprintf(stderr, "unknown mode\n");
	return (1);
}
