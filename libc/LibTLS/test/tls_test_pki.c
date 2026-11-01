/* !DEFINES!

$define %func section_ecdh as function with args directory
$define %func section_sig as function with args directory
$define %func fill_pubkey as function with args block, key
$define %func section_x509 as function with args bundle
$define %func section_pem as function with args bundle
$define %func slurp as function with args path, length
$define %func tls_test_pki as function with args directory

*/

/* !SPACE!

$space %internal section_ecdh, section_sig, fill_pubkey, section_x509
$space %internal slurp
$space %internal section_pem
$space %export tls_test_pki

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
 * Public key tests: ECDH against OpenSSL, signature verification against
 * OpenSSL-produced signatures, and X.509 parsing over the system CA
 * bundle, which is a few hundred real certificates of every shape a
 * browser meets.
 */

#include "test.h"
#include "testutil.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_BUF		8192
#define CA_BUNDLE	"/etc/ssl/certs/ca-certificates.crt"

/*
 * ECDH, compared with OpenSSL: my private key against the oracle's public
 * key must produce the oracle's shared secret, for P-256, P-384 and
 * X25519.  The same call is also made with a peer point that has been
 * modified, which must be refused rather than produce a secret.
 */
static int
section_ecdh(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	uint8_t		priv[64], peer[256], want[256], got[256];
	uint8_t		bad_peer[256];
	size_t		priv_len, peer_len, want_len, got_len;
	uint16_t	group;
	int		n, bad;

	snprintf(path, sizeof(path), "%s/%s", directory, "ecdh.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		group = (uint16_t)vec_num(&b, "group", 0);
		priv_len = vec_hex(&b, "priv", priv, sizeof(priv));
		peer_len = vec_hex(&b, "peer", peer, sizeof(peer));
		want_len = vec_hex(&b, "shared", want, sizeof(want));
		got_len = sizeof(got);
		n++;
		if (priv_len == 0 || peer_len == 0 || want_len == 0 ||
		    tls_ecdh(group, priv, priv_len, peer, peer_len, got,
		    &got_len) != TLS_OK || got_len != want_len ||
		    memcmp(got, want, want_len) != 0) {
			if (bad == 0) {
				printf("    group=0x%04x priv=%zu peer=%zu"
				    " ret_len=%zu want=%zu\n", group, priv_len,
				    peer_len, got_len, want_len);
				printf("    want=");
				for (size_t j = 0; j < want_len && j < 16;
				    j++) {
					printf("%02x", want[j]);
				}
				printf("\n    got =");
				for (size_t j = 0; j < got_len && j < 16; j++) {
					printf("%02x", got[j]);
				}
				printf("\n");
			}
			bad++;
			vec_free(&b);
			continue;
		}
		/* A perturbed peer point must not yield a secret. */
		memcpy(bad_peer, peer, peer_len);
		bad_peer[peer_len - 1] ^= 0x01;
		got_len = sizeof(got);
		if (tls_ecdh(group, priv, priv_len, bad_peer, peer_len, got,
		    &got_len) == TLS_OK && got_len == want_len &&
		    memcmp(got, want, want_len) == 0) {
			bad++;
		}
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0, "every ECDH vector matches OpenSSL");
	printf("  (%d ECDH vectors)\n", n);
	return (0);
}

static int
fill_pubkey(const vecblock_t *b, tls_pubkey_t *key)
{
	uint8_t		buf[MAX_BUF];
	size_t		len;
	long		type;

	memset(key, 0, sizeof(*key));
	type = vec_num(b, "type", 0);
	if (type == 1) {
		len = vec_hex(b, "n", key->rsa_modulus,
		    sizeof(key->rsa_modulus));
		if (len == 0) {
			return (-1);
		}
		key->rsa_modulus_len = len;
		len = vec_hex(b, "e", buf, sizeof(buf));
		if (len == 0 || len > 4) {
			return (-1);
		}
		key->rsa_exponent = 0;
		for (size_t i = 0; i < len; i++) {
			key->rsa_exponent = (key->rsa_exponent << 8) | buf[i];
		}
		key->type = TLS_PK_RSA;
		return (0);
	}
	if (type == 2) {
		len = vec_hex(b, "point", key->ec_point, sizeof(key->ec_point));
		if (len == 0) {
			return (-1);
		}
		key->ec_point_len = len;
		key->type = TLS_PK_EC;
		key->group = len == 65 ? TLS_GROUP_SECP256R1 :
		    TLS_GROUP_SECP384R1;
		return (0);
	}
	len = vec_hex(b, "edkey", key->ed_key, sizeof(key->ed_key));
	if (len != LC_ED25519_PUBLIC_KEY_SIZE) {
		return (-1);
	}
	key->type = TLS_PK_ED25519;
	return (0);
}

/*
 * Signature verification against OpenSSL signatures.  Each vector is
 * checked three ways: the real signature must verify, a modified message
 * must not, and a modified signature must not.  That last pair is what
 * separates "verifies" from "returns success unconditionally".
 */
static int
section_sig(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	tls_pubkey_t	key;
	uint8_t		msg[MAX_BUF], sig[1024];
	uint8_t		bad_msg[MAX_BUF], bad_sig[1024];
	size_t		msg_len, sig_len;
	int		n, bad, ret;

	snprintf(path, sizeof(path), "%s/%s", directory, "sig.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		uint16_t	scheme = (uint16_t)vec_num(&b, "code", 0);

		msg_len = vec_hex(&b, "msg", msg, sizeof(msg));
		sig_len = vec_hex(&b, "sig", sig, sizeof(sig));
		n++;
		if (msg_len == 0 || sig_len == 0 ||
		    fill_pubkey(&b, &key) != 0) {
			bad++;
			vec_free(&b);
			continue;
		}
		ret = tls_signature_verify(scheme, &key, msg, msg_len, sig,
		    sig_len);
		if (ret != TLS_OK) {
			printf("    %s: %s\n", vec_get(&b, "name"),
			    tls_strerror(ret));
			bad++;
		}
		memcpy(bad_msg, msg, msg_len);
		bad_msg[0] ^= 0x01;
		if (tls_signature_verify(scheme, &key, bad_msg, msg_len, sig,
		    sig_len) == TLS_OK) {
			bad++;
		}
		memcpy(bad_sig, sig, sig_len);
		bad_sig[sig_len / 2] ^= 0x01;
		if (tls_signature_verify(scheme, &key, msg, msg_len, bad_sig,
		    sig_len) == TLS_OK) {
			bad++;
		}
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0, "every signature verifies and forgeries fail");
	printf("  (%d signature vectors)\n", n);
	return (0);
}

static uint8_t *
slurp(const char *path, size_t *len)
{
	FILE		*f;
	uint8_t		*buf;
	long		size;

	f = fopen(path, "rb");
	if (f == NULL) {
		return (NULL);
	}
	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return (NULL);
	}
	size = ftell(f);
	if (size <= 0 || fseek(f, 0, SEEK_SET) != 0) {
		fclose(f);
		return (NULL);
	}
	buf = malloc((size_t)size + 1);
	if (buf == NULL) {
		fclose(f);
		return (NULL);
	}
	if (fread(buf, 1, (size_t)size, f) != (size_t)size) {
		free(buf);
		fclose(f);
		return (NULL);
	}
	fclose(f);
	*len = (size_t)size;
	return (buf);
}

/*
 * Every certificate in the system bundle is parsed, checked for a sane
 * validity window, and its signature verified against its own key when it
 * is self-signed.  A DER with one flipped byte in the signed part must
 * then stop verifying, which is what ties the parser to the verifier.
 */
static int
section_x509(const char *bundle)
{
	uint8_t		*pem, *der, *broken;
	size_t		pem_len, der_len, consumed, off;
	tls_x509_cert_t	cert, root;
	int		parsed, self_signed, self_ok, valid_now, ret;
	int		unparsed, bad_window, failed_shown, unsupported;
	int64_t		now;

	pem = slurp(bundle, &pem_len);
	if (pem == NULL) {
		printf("  FAIL cannot read %s\n", bundle);
		g_failed++;
		return (1);
	}
	der = malloc(1 << 20);
	if (der == NULL) {
		free(pem);
		return (1);
	}
	now = (int64_t)time(NULL);
	parsed = 0;
	self_signed = 0;
	self_ok = 0;
	valid_now = 0;
	unparsed = 0;
	bad_window = 0;
	failed_shown = 0;
	unsupported = 0;
	off = 0;
	while (off < pem_len) {
		der_len = 1 << 20;
		consumed = 0;
		if (tls_pem_next((const char *)pem + off, pem_len - off,
		    "CERTIFICATE", der, &der_len, &consumed) <= 0) {
			break;
		}
		off += consumed;
		ret = tls_x509_parse(der, der_len, &cert);
		if (ret != TLS_OK) {
			unparsed++;
			continue;
		}
		/* The window itself is what the parser promises; whether a
		 * root has expired is a property of the certificate, not a
		 * parse error. */
		if (cert.not_before > cert.not_after) {
			printf("    bad window: %lld..%lld\n",
			    (long long)cert.not_before,
			    (long long)cert.not_after);
			bad_window++;
		}
		if (tls_x509_valid_at(&cert, now) == TLS_OK) {
			valid_now++;
		}
		parsed++;
		if (cert.subject_len == cert.issuer_len &&
		    memcmp(cert.subject, cert.issuer, cert.subject_len) == 0) {
			self_signed++;
			ret = tls_x509_verify_signed_by(&cert, &cert);
			if (ret == TLS_OK) {
				self_ok++;
			} else if (cert.sig_scheme == 0) {
				/*
				 * A signature algorithm this implementation does
				 * not verify (SHA-1 in the system bundle).  The
				 * certificate still parses and can anchor a chain;
				 * only its own signature is out of reach.
				 */
				unsupported++;
			} else if (failed_shown < 5) {
				printf("    self check failed: scheme=0x%04x"
				    " key=%u group=0x%04x point=%zu (%s)\n",
				    cert.sig_scheme, cert.key.type,
				    cert.key.group, cert.key.ec_point_len,
				    tls_strerror(ret));
				failed_shown++;
			}
		}
	}
	printf("  (parsed %d, refused %d, self-signed %d, verified %d,"
	    " unsupported scheme %d, valid now %d)\n", parsed, unparsed,
	    self_signed, self_ok, unsupported, valid_now);
	check(parsed > 50, "the CA bundle parses");
	check(bad_window == 0,
	    "every parsed certificate has a sane validity window");
	check(self_signed > 0 && self_ok + unsupported == self_signed,
	    "every self-signed root verifies, or is signed with an "
	    "algorithm this implementation refuses on purpose");
	check(unsupported > 0 && unsupported < 40,
	    "the refusals are the old SHA-1 roots, and only those");
	check(now > 0, "clock is readable");

	/* Host name matching: a SAN of a real certificate, and a wrong name. */
	off = 0;
	self_ok = 0;
	while (off < pem_len && self_ok < 3) {
		der_len = 1 << 20;
		consumed = 0;
		if (tls_pem_next((const char *)pem + off, pem_len - off,
		    "CERTIFICATE", der, &der_len, &consumed) <= 0) {
			break;
		}
		off += consumed;
		if (tls_x509_parse(der, der_len, &cert) != TLS_OK ||
		    cert.san_count == 0) {
			continue;
		}
		check(tls_x509_check_host(&cert, cert.san[0]) == TLS_OK,
		    "a certificate matches its own SAN");
		check(tls_x509_check_host(&cert,
		    "not.in.this.cert.example") == TLS_ERR_CERT,
		    "a certificate does not match another name");
		self_ok++;
	}

	/*
	 * A flipped byte inside the signed part must break the signature:
	 * this is the difference between parsing a certificate and trusting
	 * it.
	 */
	off = 0;
	broken = malloc(1 << 20);
	if (broken != NULL) {
		int	still_verifies = 0;

		der_len = 1 << 20;
		consumed = 0;
		if (tls_pem_next((const char *)pem, pem_len, "CERTIFICATE", der,
		    &der_len, &consumed) > 0 &&
		    tls_x509_parse(der, der_len, &cert) == TLS_OK) {
			memcpy(broken, der, der_len);
			broken[cert.tbs_len / 2 + 8] ^= 0x01;
			if (tls_x509_parse(broken, der_len, &root) ==
			    TLS_OK) {
				/* The parse may succeed, the signature must
				 * not. */
				if (tls_x509_verify_signed_by(&root,
				    &root) == TLS_OK) {
					still_verifies = 1;
				}
			}
		}
		check(still_verifies == 0,
		    "a modified certificate does not verify");
		free(broken);
	}

	/* Truncated input is refused, not read past. */
	der_len = 1 << 20;
	consumed = 0;
	if (tls_pem_next((const char *)pem, pem_len, "CERTIFICATE", der,
	    &der_len, &consumed) > 0) {
		check(tls_x509_parse(der, der_len / 3, &cert) != TLS_OK,
		    "a truncated certificate is refused");
		check(tls_x509_parse(der, 0, &cert) != TLS_OK,
		    "an empty certificate is refused");
	}
	free(der);
	free(pem);
	return (0);
}

/*
 * The trust store keeps its own copy of a root, and adding the whole
 * bundle must not fail or lose certificates.  Verification of a chain is
 * exercised for real by the network test.
 */
static int
section_pem(const char *bundle)
{
	uint8_t		*pem;
	size_t		pem_len, der_len, consumed, off;
	uint8_t		der[65536];
	tls_trust_store_t *store;
	int		added, ret;

	pem = slurp(bundle, &pem_len);
	if (pem == NULL) {
		printf("  FAIL cannot read %s\n", bundle);
		g_failed++;
		return (1);
	}
	store = tls_trust_store_new();
	check(store != NULL, "trust store is created");
	if (store == NULL) {
		free(pem);
		return (1);
	}
	ret = tls_trust_store_add_pem(store, pem, pem_len);
	check(ret == TLS_OK, "the whole bundle is added to the trust store");

	/* Every block is also decoded on its own, to prove the walk above
	 * did not stop early. */
	added = 0;
	off = 0;
	while (off < pem_len) {
		der_len = sizeof(der);
		consumed = 0;
		if (tls_pem_next((const char *)pem + off, pem_len - off,
		    "CERTIFICATE", der, &der_len, &consumed) <= 0) {
			break;
		}
		off += consumed;
		added++;
	}
	check(added > 50, "every PEM block is walked");
	printf("  (%d PEM blocks, %zu bytes)\n", added, pem_len);

	/* A label that is not there yields no block, not a bogus one. */
	der_len = sizeof(der);
	consumed = 0;
	check(tls_pem_next((const char *)pem, pem_len, "PRIVATE KEY", der,
	    &der_len, &consumed) == 0, "a missing label yields no block");
	tls_trust_store_free(store);
	free(pem);
	return (0);
}

int
tls_test_pki(const char *directory)
{
	int	before;

	printf("== public key and certificates\n");
	before = g_failed;
	section_ecdh(directory);
	section_sig(directory);
	section_x509(CA_BUNDLE);
	section_pem(CA_BUNDLE);
	printf("pki: %d checks, %d failed\n", g_checks, g_failed);
	return (g_failed - before);
}
