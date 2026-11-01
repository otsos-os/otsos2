/* !DEFINES!

$define %func section_hash as function with args directory
$define %func section_hmac as function with args directory
$define %func section_hkdf as function with args directory
$define %func section_prf as function with args directory
$define %func section_label as function with args directory
$define %func section_gcm as function with args directory
$define %func section_record as procedure with args nothing
$define %func section_suite as procedure with args nothing
$define %func tls_test_crypto as function with args directory

*/

/* !SPACE!

$space %internal section_hash, section_hmac, section_hkdf
$space %internal section_prf, section_label, section_gcm, section_record
$space %internal section_suite
$space %export tls_test_crypto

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
 * Primitive tests: hashes, HMAC, HKDF, the TLS label encoding, AES-GCM and
 * the record layer.
 *
 * The expected values come from two independent implementations: the
 * Python standard library for the hashes and HKDF, and OpenSSL for GCM.
 * Nothing here is compared against the code under test itself.
 */

#include "test.h"
#include "testutil.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_BUF		4096
#define HASH_BUFS		3

/*
 * A first line of every vector file names the files it holds, so a missing
 * or empty file is reported as such instead of silently testing nothing.
 */
static int
section_hash(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	uint8_t		msg[MAX_BUF], want[64], got[64];
	size_t		msg_len, want_len, got_len;
	int		n, bad;

	snprintf(path, sizeof(path), "%s/%s", directory, "hash.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		const char	*kind = vec_get(&b, "kind");

		msg_len = vec_hex(&b, "msg", msg, sizeof(msg));
		want_len = vec_hex(&b, "digest", want, sizeof(want));
		got_len = 0;
		if (kind != NULL && strcmp(kind, "sha256") == 0) {
			lc_sha256(msg, msg_len, got);
			got_len = 32;
		} else if (kind != NULL && strcmp(kind, "sha384") == 0) {
			lc_sha384(msg, msg_len, got);
			got_len = 48;
		} else if (kind != NULL && strcmp(kind, "sha512") == 0) {
			lc_sha512(msg, msg_len, got);
			got_len = 64;
		}
		if (got_len == 0 || want_len != got_len ||
		    memcmp(got, want, got_len) != 0) {
			bad++;
		}
		n++;
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0, "every hash vector matches");
	printf("  (%d hash vectors)\n", n);
	return (0);
}

static int
section_hmac(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	uint8_t		key[MAX_BUF], msg[MAX_BUF], want[64], got[64];
	size_t		key_len, msg_len;
	int		n, failures;

	snprintf(path, sizeof(path), "%s/%s", directory, "hmac.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	failures = g_failed;
	n = 0;
	while (vec_next(f, &b)) {
		const char	*kind = vec_get(&b, "kind");

		key_len = vec_hex(&b, "key", key, sizeof(key));
		msg_len = vec_hex(&b, "msg", msg, sizeof(msg));
		vec_hex(&b, "mac", want, sizeof(want));
		if (kind != NULL && strcmp(kind, "sha256") == 0) {
			lc_hmac_sha256(key, key_len, msg, msg_len, got);
		} else if (kind != NULL && strcmp(kind, "sha384") == 0) {
			lc_hmac_sha384(key, key_len, msg, msg_len, got);
		} else {
			lc_hmac_sha512(key, key_len, msg, msg_len, got);
		}
		if (kind != NULL && strcmp(kind, "sha256") == 0) {
			if (memcmp(got, want, 32) != 0) {
				failures++;
			}
		} else if (kind != NULL && strcmp(kind, "sha384") == 0) {
			if (memcmp(got, want, 48) != 0) {
				failures++;
			}
		} else if (memcmp(got, want, 64) != 0) {
			failures++;
		}
		n++;
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && failures == g_failed, "every HMAC vector matches");
	printf("  (%d HMAC vectors)\n", n);
	return (0);
}

static int
section_hkdf(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	uint8_t		ikm[MAX_BUF], salt[MAX_BUF], info[MAX_BUF];
	uint8_t		want[MAX_BUF], prk_want[64], prk[64], got[MAX_BUF];
	size_t		ikm_len, salt_len, info_len, len, want_len;
	int		n, bad;

	snprintf(path, sizeof(path), "%s/%s", directory, "hkdf.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		const char	*kind = vec_get(&b, "kind");
		int		sha256;

		sha256 = kind != NULL && strcmp(kind, "sha256") == 0;
		ikm_len = vec_hex(&b, "ikm", ikm, sizeof(ikm));
		salt_len = vec_hex(&b, "salt", salt, sizeof(salt));
		info_len = vec_hex(&b, "info", info, sizeof(info));
		len = (size_t)vec_num(&b, "len", 0);
		want_len = vec_hex(&b, "okm", want, sizeof(want));
		vec_hex(&b, "prk", prk_want, sizeof(prk_want));
		if (len != want_len || len > sizeof(got)) {
			bad++;
			vec_free(&b);
			continue;
		}
		if (kind != NULL && strcmp(kind, "sha384") == 0) {
			lc_hkdf_sha384_extract(prk, salt, salt_len, ikm,
			    ikm_len);
			lc_hkdf_sha384(got, len, ikm, ikm_len, salt, salt_len,
			    info, info_len);
		} else if (!sha256) {
			lc_hkdf_sha512_extract(prk, salt, salt_len, ikm,
			    ikm_len);
			lc_hkdf_sha512(got, len, ikm, ikm_len, salt, salt_len,
			    info, info_len);
		} else {
			lc_hkdf_sha256_extract(prk, salt, salt_len, ikm,
			    ikm_len);
			lc_hkdf_sha256(got, len, ikm, ikm_len, salt, salt_len,
			    info, info_len);
		}
		if (memcmp(prk, prk_want, sha256 ? 32 : 48) != 0 ||
		    memcmp(got, want, len) != 0) {
			bad++;
		}
		n++;
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0, "every HKDF vector matches (PRK and OKM)");
	printf("  (%d HKDF vectors)\n", n);
	return (0);
}

/*
 * The TLS 1.2 PRF, and the two secrets built from it.  It is checked
 * against the same construction written in Python, so a wrong label, a
 * wrong seed order (TLS 1.2 puts the server random first for the key
 * block and the client random first for the master secret) or a truncated
 * P_hash shows up here rather than in a handshake that fails obscurely.
 */
static int
section_prf(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	uint8_t		secret[128], seed[128], label[128], want[MAX_BUF];
	uint8_t		got[MAX_BUF], premaster[64], cr[32], sr[32];
	uint8_t		master[48], ems[48], session_hash[64];
	uint8_t		wmaster[48], wems[48], wblock[MAX_BUF];
	uint8_t		block[MAX_BUF];
	size_t		secret_len, seed_len, label_len, len, want_len;
	size_t		pm_len, sh_len, kb_len;
	uint16_t	hash;
	int		n, bad;

	snprintf(path, sizeof(path), "%s/%s", directory, "prf.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		const char	*kind = vec_get(&b, "kind");
		const char	*what = vec_get(&b, "what");

		hash = (kind != NULL && strcmp(kind, "sha384") == 0) ?
		    TLS_HASH_SHA384 : TLS_HASH_SHA256;
		n++;
		if (what != NULL && strcmp(what, "prf") == 0) {
			secret_len = vec_hex(&b, "secret", secret,
			    sizeof(secret));
			seed_len = vec_hex(&b, "seed", seed, sizeof(seed));
			label_len = vec_hex(&b, "label", label,
			    sizeof(label) - 1);
			len = (size_t)vec_num(&b, "len", 0);
			want_len = vec_hex(&b, "out", want, sizeof(want));
			if (label_len == 0 || len != want_len ||
			    len > sizeof(got)) {
				bad++;
				vec_free(&b);
				continue;
			}
			label[label_len] = '\0';
			if (tls_prf(hash, got, len, secret, secret_len,
			    (const char *)label, seed, seed_len) != TLS_OK ||
			    memcmp(got, want, len) != 0) {
				if (bad == 0) {
					size_t	j;

					printf("    prf kind=%s label=%s"
					    " secret=%zu seed=%zu len=%zu\n",
					    kind, label, secret_len,
					    seed_len, len);
					printf("    want=");
					for (j = 0; j < len && j < 16; j++) {
						printf("%02x", want[j]);
					}
					printf("\n    got =");
					for (j = 0; j < len && j < 16; j++) {
						printf("%02x", got[j]);
					}
					printf("\n");
				}
				bad++;
			}
			vec_free(&b);
			continue;
		}
		/* master secret and key block vectors */
		pm_len = vec_hex(&b, "premaster", premaster,
		    sizeof(premaster));
		vec_hex(&b, "cr", cr, sizeof(cr));
		vec_hex(&b, "sr", sr, sizeof(sr));
		vec_hex(&b, "master", wmaster, sizeof(wmaster));
		sh_len = vec_hex(&b, "session_hash", session_hash,
		    sizeof(session_hash));
		vec_hex(&b, "ems", wems, sizeof(wems));
		kb_len = (size_t)vec_num(&b, "kblen", 0);
		vec_hex(&b, "keyblock", wblock, sizeof(wblock));
		if (kb_len > sizeof(block) ||
		    tls12_master_secret(hash, master, premaster, pm_len, cr,
		    sr, NULL, 0) != TLS_OK ||
		    memcmp(master, wmaster, 48) != 0) {
			if (bad == 0) {
				printf("    master secret kind=%s pm=%zu\n",
				    kind, pm_len);
			}
			bad++;
		}
		if (tls12_master_secret(hash, ems, premaster, pm_len, cr, sr,
		    session_hash, sh_len) != TLS_OK ||
		    memcmp(ems, wems, 48) != 0) {
			if (bad == 0) {
				printf("    ems kind=%s pm=%zu sh=%zu\n", kind,
				    pm_len, sh_len);
			}
			bad++;
		}
		if (tls12_key_block(hash, block, kb_len, wmaster, cr, sr)
		    != TLS_OK || memcmp(block, wblock, kb_len) != 0) {
			if (bad == 0) {
				printf("    keyblock kind=%s kb_len=%zu\n",
				    kind, kb_len);
			}
			bad++;
		}
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0, "every TLS 1.2 PRF vector matches");
	printf("  (%d PRF vectors)\n", n);
	return (0);
}

/*
 * HkdfLabel is the one place where TLS builds a structure rather than
 * hashing bytes it was given, so it is checked against an independent
 * encoder: two length fields, a one byte label length, the "tls13 " prefix
 * and the context.
 */
static int
section_label(const char *directory)
{
	char		path[512], label[256];
	FILE		*f;
	vecblock_t	b;
	uint8_t		secret[64], context[256], want[MAX_BUF], got[MAX_BUF];
	size_t		context_len, len, want_len;
	int		n, bad;

	snprintf(path, sizeof(path), "%s/%s", directory, "label.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		const char	*kind = vec_get(&b, "kind");
		uint8_t		label_raw[128];
		size_t		label_len;
		uint16_t	hash;

		label_len = vec_hex(&b, "label", label_raw,
		    sizeof(label_raw) - 1);
		if (label_len == 0) {
			bad++;
			vec_free(&b);
			continue;
		}
		(void)memcpy(label, label_raw, label_len);
		label[label_len] = '\0';
		hash = kind != NULL && strcmp(kind, "sha384") == 0 ?
		    TLS_HASH_SHA384 : TLS_HASH_SHA256;
		vec_hex(&b, "secret", secret, sizeof(secret));
		context_len = vec_hex(&b, "context", context, sizeof(context));
		len = (size_t)vec_num(&b, "len", 0);
		want_len = vec_hex(&b, "out", want, sizeof(want));
		if (len != want_len || len > sizeof(got)) {
			bad++;
			vec_free(&b);
			continue;
		}
		if (tls_hkdf_expand_label(hash, got, len, secret, label,
		    context, context_len) != TLS_OK ||
		    memcmp(got, want, len) != 0) {
			if (bad == 0) {
				printf("    label=%s len=%zu ctx=%zu\n", label,
				    len, context_len);
				printf("    want=");
				for (size_t j = 0; j < len && j < 16; j++) {
					printf("%02x", want[j]);
				}
				printf("\n    got =");
				for (size_t j = 0; j < len && j < 16; j++) {
					printf("%02x", got[j]);
				}
				printf("\n");
			}
			bad++;
		}
		n++;
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0, "every HkdfLabel vector matches");
	printf("  (%d label vectors)\n", n);
	return (0);
}

static int
section_gcm(const char *directory)
{
	char		path[512];
	FILE		*f;
	vecblock_t	b;
	uint8_t		key[32], iv[32], aad[64], pt[MAX_BUF];
	uint8_t		want[256], tag[16], got[MAX_BUF], tag_got[16];
	uint8_t		back[MAX_BUF];
	size_t		key_len, iv_len, aad_len, pt_len, ct_len;
	int		n, bad, keylen;

	snprintf(path, sizeof(path), "%s/%s", directory, "gcm.txt");
	f = vec_open(path);
	if (f == NULL) {
		return (1);
	}
	n = 0;
	bad = 0;
	while (vec_next(f, &b)) {
		keylen = (int)vec_num(&b, "keylen", 0);
		key_len = vec_hex(&b, "key", key, sizeof(key));
		iv_len = vec_hex(&b, "iv", iv, sizeof(iv));
		aad_len = vec_hex(&b, "aad", aad, sizeof(aad));
		pt_len = vec_hex(&b, "pt", pt, sizeof(pt));
		ct_len = vec_hex(&b, "ct", want, sizeof(want));
		vec_hex(&b, "tag", tag, sizeof(tag));
		n++;
		if (key_len != (size_t)keylen || ct_len != pt_len ||
		    lc_aes_gcm_seal(key, (uint32_t)key_len, iv, iv_len, aad,
		    aad_len, pt, pt_len, got, tag_got) != 0 ||
		    memcmp(got, want, ct_len) != 0 ||
		    memcmp(tag_got, tag, 16) != 0) {
			if (bad == 0) {
				printf("    keylen=%d ivlen=%zu aadlen=%zu"
				    " ptlen=%zu ctlen=%zu\n", keylen, iv_len,
				    aad_len, pt_len, ct_len);
				printf("    ct  want=");
				for (size_t j = 0; j < ct_len && j < 16; j++) {
					printf("%02x", want[j]);
				}
				printf("\n    ct  got =");
				for (size_t j = 0; j < ct_len && j < 16; j++) {
					printf("%02x", got[j]);
				}
				printf("\n    tag want=");
				for (size_t j = 0; j < 16; j++) {
					printf("%02x", tag[j]);
				}
				printf("\n    tag got =");
				for (size_t j = 0; j < 16; j++) {
					printf("%02x", tag_got[j]);
				}
				printf("\n");
			}
			bad++;
			vec_free(&b);
			continue;
		}
		memset(back, 0, sizeof(back));
		if (lc_aes_gcm_open(key, (uint32_t)key_len, iv, iv_len, aad,
		    aad_len, want, ct_len, tag, back) != 0 ||
		    memcmp(back, pt, pt_len) != 0) {
			bad++;
		}
		/* A flipped tag bit, and a flipped ciphertext bit, must both
		 * be refused. */
		tag_got[0] ^= 0x01;
		if (lc_aes_gcm_open(key, (uint32_t)key_len, iv, iv_len, aad,
		    aad_len, want, ct_len, tag_got, back) == 0) {
			bad++;
		}
		if (ct_len > 0) {
			want[0] ^= 0x01;
			if (lc_aes_gcm_open(key, (uint32_t)key_len, iv, iv_len,
			    aad, aad_len, want, ct_len, tag, back) == 0) {
				bad++;
			}
		}
		vec_free(&b);
	}
	fclose(f);
	check(n > 0 && bad == 0,
	    "every AES-GCM vector matches, tampering refused");
	printf("  (%d GCM vectors)\n", n);
	return (0);
}

/*
 * The record layer is exercised on top of the GCM code: a sealed record
 * opens back to itself, the sequence number advances, and a record opened
 * under the wrong sequence number, type or key is refused.
 */
static void
section_record(void)
{
	tls_record_keys_t	keys, other;
	uint8_t			secret[32], secret2[32], plain[64], back[64];
	uint8_t			cipher[64 + 32], tag[16];
	const tls_suite_t	*suite;
	size_t			i;

	suite = tls_suite_find(0x1301);	/* TLS_AES_128_GCM_SHA256 */
	check(suite != NULL, "AES-128-GCM-SHA256 suite is known");
	if (suite == NULL) {
		return;
	}
	for (i = 0; i < sizeof(secret); i++) {
		secret[i] = (uint8_t)i;
		plain[i % sizeof(plain)] = (uint8_t)(i * 7);
	}
	memset(&keys, 0, sizeof(keys));
	check(tls_record_keys_init(&keys, suite, secret) == TLS_OK,
	    "record keys derive");
	check(tls_record_seal(&keys, TLS_CONTENT_APPLICATION_DATA, plain,
	    sizeof(plain), cipher, tag) == TLS_OK, "record seals");
	check(keys.sequence == 1, "sequence advances after sealing");
	/*
	 * The receiver starts at sequence zero, so the key set is re-derived
	 * rather than reused: reusing it would test the replay check by
	 * accident.
	 */
	check(tls_record_keys_init(&keys, suite, secret) == TLS_OK,
	    "receiver keys derive");
	check(tls_record_open(&keys, TLS_CONTENT_APPLICATION_DATA, cipher,
	    sizeof(plain), tag, back) == TLS_OK, "record opens");
	check(memcmp(back, plain, sizeof(plain)) == 0, "plaintext survives");
	/* The same ciphertext again is a different sequence number. */
	check(tls_record_open(&keys, TLS_CONTENT_APPLICATION_DATA, cipher,
	    sizeof(plain), tag, back) != TLS_OK, "replay is refused");
	check(tls_record_keys_init(&keys, suite, secret) == TLS_OK,
	    "keys re-derived");
	check(tls_record_open(&keys, TLS_CONTENT_HANDSHAKE, cipher,
	    sizeof(plain), tag, back) != TLS_OK, "wrong type is refused");
	check(tls_record_keys_init(&keys, suite, secret) == TLS_OK,
	    "keys re-derived again");
	tag[0] ^= 0x80;
	check(tls_record_open(&keys, TLS_CONTENT_APPLICATION_DATA, cipher,
	    sizeof(plain), tag, back) != TLS_OK, "wrong tag is refused");
	for (i = 0; i < sizeof(secret2); i++) {
		secret2[i] = (uint8_t)(i + 1);
	}
	check(tls_record_keys_init(&other, suite, secret2) == TLS_OK,
	    "second key set derives");
	check(tls_record_keys_init(&keys, suite, secret) == TLS_OK,
	    "first key set restored");
	check(tls_record_open(&other, TLS_CONTENT_APPLICATION_DATA, cipher,
	    sizeof(plain), tag, back) != TLS_OK, "wrong key is refused");
	tls_record_keys_wipe(&keys);
	tls_record_keys_wipe(&other);
}

/*
 * The suite table is data, but a wrong entry there breaks everything
 * above it, so every entry is checked for a shape the record layer can
 * use: a known AEAD, a known hash, and key and IV lengths that match.
 */
static void
section_suite(void)
{
	size_t			i, n;
	const tls_suite_t	*s;

	n = tls_suite_count();
	check(n >= 3, "suite table is populated");
	for (i = 0; i < n; i++) {
		s = tls_suite_at(i);
		if (s == NULL || tls_hash_len(s->hash) != s->hash_len ||
		    (s->key_len != 16 && s->key_len != 32) ||
		    s->hash_len != (s->hash == TLS_HASH_SHA256 ? 32 : 48) ||
		    tls_suite_find(s->id) != s) {
			check(0, "suite entry is consistent");
			return;
		}
	}
	check(1, "every suite entry is consistent and findable");
}

int
tls_test_crypto(const char *directory)
{
	int	before;

	printf("== primitives\n");
	before = g_failed;
	section_suite();
	section_hash(directory);
	section_hmac(directory);
	section_hkdf(directory);
	section_prf(directory);
	section_label(directory);
	section_gcm(directory);
	section_record();
	printf("primitives: %d checks, %d failed\n", g_checks, g_failed);
	return (g_failed - before);
}
