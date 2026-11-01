/* !DEFINES!

$define %type tls_trust_store as owned list of trusted root certificates
$define %func trust_cert_trusted as function with args store, cert, der, der length
$define %func tls_trust_store_new as function with args void
$define %func tls_trust_store_free as procedure with args store
$define %func tls_trust_store_add_der as function with args store, der, der length
$define %func tls_trust_store_add_pem as function with args store, pem, pem length
$define %func tls_trust_store_verify as function with args store, chain, count, host, now

*/

/* !SPACE!

$space %internal trust_cert_trusted
$space %export tls_trust_store_new, tls_trust_store_free
$space %export tls_trust_store_count
$space %export tls_trust_store_add_der, tls_trust_store_add_pem
$space %export tls_trust_store_verify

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
 * Trust store and chain verification.
 *
 * A chain arrives as the leaf first and any intermediates after it, in the
 * order the peer sent them.  Verification walks the signatures from the
 * leaf towards the root, checks each certificate's validity at the given
 * moment, enforces the path length constraint of each issuer, and finally
 * requires that the last element is either a byte-for-byte copy of a
 * trusted root or is signed by one.
 *
 * Trust is by exact certificate, not by name: a root matches only if the
 * caller stored that root.  A name match alone would let anyone mint a
 * self-signed certificate called "ISRG Root X1".
 *
 * A bundle may legitimately contain certificates this implementation
 * cannot use (old algorithms, small keys); those are skipped rather than
 * failing the whole bundle, and only a bundle that yields no usable root
 * at all is an error.
 */

#include <libtls.h>


#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define TRUST_DER_MAX		8192
#define TRUST_CHUNK		16

struct tls_trust_store {
	uint8_t	**ders;
	size_t	*der_lens;
	size_t	count;
	size_t	capacity;
};

/*
 * True when der is one of the stored roots, byte for byte.  The parsed
 * form is not kept, so a root is parsed on demand: a handshake touches at
 * most a handful of roots, and the alternative is holding a parsed
 * certificate per root for the whole life of the store.
 */
static int
trust_cert_trusted(tls_trust_store_t *store, const uint8_t *der,
    size_t der_len)
{
	size_t	i;

	if (store == NULL || der == NULL) {
		return (0);
	}
	for (i = 0; i < store->count; i++) {
		if (store->der_lens[i] == der_len &&
		    memcmp(store->ders[i], der, der_len) == 0) {
			return (1);
		}
	}
	return (0);
}

tls_trust_store_t *
tls_trust_store_new(void)
{
	return (calloc(1, sizeof(tls_trust_store_t)));
}

size_t
tls_trust_store_count(const tls_trust_store_t *store)
{
	return (store != NULL ? store->count : 0);
}

void
tls_trust_store_free(tls_trust_store_t *store)
{
	size_t	i;

	if (store == NULL) {
		return;
	}
	for (i = 0; i < store->count; i++) {
		free(store->ders[i]);
	}
	free(store->ders);
	free(store->der_lens);
	free(store);
}

int
tls_trust_store_add_der(tls_trust_store_t *store, const uint8_t *der,
    size_t der_len)
{
	tls_x509_cert_t	cert;
	uint8_t		**grown;
	uint8_t		*copy;
	size_t		*glens;
	size_t		capacity;

	if (store == NULL || der == NULL || der_len == 0) {
		return (TLS_ERR_INVAL);
	}
	if (tls_x509_parse(der, der_len, &cert) != TLS_OK) {
		return (TLS_ERR_CERT);
	}
	if (cert.is_ca != 1) {
		return (TLS_ERR_CERT);
	}
	if (store->count == store->capacity) {
		capacity = store->capacity == 0 ? TRUST_CHUNK :
		    store->capacity * 2;
		grown = realloc(store->ders, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (TLS_ERR_NOMEM);
		}
		store->ders = grown;
		glens = realloc(store->der_lens, capacity * sizeof(*glens));
		if (glens == NULL) {
			return (TLS_ERR_NOMEM);
		}
		store->der_lens = glens;
		store->capacity = capacity;
	}
	copy = malloc(der_len);
	if (copy == NULL) {
		return (TLS_ERR_NOMEM);
	}
	memcpy(copy, der, der_len);
	store->ders[store->count] = copy;
	store->der_lens[store->count] = der_len;
	store->count++;
	return (TLS_OK);
}

int
tls_trust_store_add_pem(tls_trust_store_t *store, const void *pem,
    size_t pem_len)
{
	const char	*cursor;
	uint8_t		*der;
	size_t		left, consumed, out_len;
	int		ret, added, last_error;

	if (store == NULL || pem == NULL || pem_len == 0) {
		return (TLS_ERR_INVAL);
	}
	der = malloc(TRUST_DER_MAX);
	if (der == NULL) {
		return (TLS_ERR_NOMEM);
	}
	cursor = (const char *)pem;
	left = pem_len;
	added = 0;
	last_error = TLS_ERR_CERT;
	while (left > 0) {
		consumed = 0;
		out_len = TRUST_DER_MAX;
		ret = tls_pem_next(cursor, left, "CERTIFICATE", der, &out_len,
		    &consumed);
		if (ret == 0) {
			break;
		}
		if (ret < 0) {
			last_error = ret;
			break;
		}
		if (consumed == 0 || consumed > left) {
			break;
		}
		ret = tls_trust_store_add_der(store, der, out_len);
		if (ret == TLS_OK) {
			added++;
		} else if (ret == TLS_ERR_NOMEM) {
			last_error = ret;
			break;
		} else {
			last_error = ret;	/* skip an unusable root */
		}
		cursor += consumed;
		left -= consumed;
	}
	free(der);
	if (added > 0) {
		return (TLS_OK);
	}
	return (last_error);
}

int
tls_trust_store_verify(tls_trust_store_t *store, const tls_x509_cert_t *chain,
    size_t count, const char *host, int64_t now)
{
	tls_x509_cert_t	root;
	const uint8_t	*root_der;
	size_t		root_len, i, below, anchor;
	int		ret;

	if (store == NULL || chain == NULL || count == 0 ||
	    count > TLS_X509_MAX_CHAIN || host == NULL) {
		return (TLS_ERR_INVAL);
	}
	/* Every certificate in the chain must be valid right now. */
	for (i = 0; i < count; i++) {
		ret = tls_x509_valid_at(&chain[i], now);
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	/*
	 * Each element is signed by the next one, and the issuer's path
	 * length must allow the intermediates that hang below it.
	 */
	for (i = 0; i + 1 < count; i++) {
		ret = tls_x509_verify_signed_by(&chain[i], &chain[i + 1]);
		if (ret != TLS_OK) {
			return (ret);
		}
		/*
		 * chain[i + 1] issued i + 1 certificates below it, of which
		 * the leaf is not an intermediate, so i of them count
		 * against its path length (RFC 5280 section 4.2.1.9).
		 */
		below = i;
		if (chain[i + 1].path_len >= 0 &&
		    below > (size_t)chain[i + 1].path_len) {
			return (TLS_ERR_CERT);
		}
	}

	ret = TLS_ERR_CERT;
	/*
	 * The anchor does not have to be the last certificate the peer sent.
	 *
	 * A CA that holds a cross-signed copy of its own root sends it, because
	 * that copy is what validates for clients which trust the other CA --
	 * Google's chain ends at a GTS Root R4 signed by GlobalSign, and its
	 * issuer is a CA a store built from Mozilla's list may not carry at
	 * all.  The self-signed form of that same root is usually in the store
	 * and is exactly the key that signed the certificate below it, so a
	 * verifier that can only anchor the last certificate rejects a chain
	 * that is perfectly good; every position is tried instead, deepest
	 * first, which is what RFC 5280 section 6.1 allows a path builder to
	 * do with the certificates it has.
	 */
	for (anchor = count; anchor > 0 && ret != TLS_OK; anchor--) {
		if (trust_cert_trusted(store, chain[anchor - 1].der,
		    chain[anchor - 1].der_len) == 1) {
			/* The peer sent a root this store already trusts. */
			ret = TLS_OK;
			break;
		}
		for (i = 0; i < store->count; i++) {
			root_der = store->ders[i];
			root_len = store->der_lens[i];
			if (tls_x509_parse(root_der, root_len, &root) !=
			    TLS_OK) {
				continue;
			}
			if (tls_x509_verify_signed_by(&chain[anchor - 1],
			    &root) != TLS_OK) {
				continue;
			}
			/*
			 * Everything except the leaf counts against the
			 * anchor's path length.
			 */
			below = (anchor >= 2) ? anchor - 2 : 0;
			if (root.path_len >= 0 &&
			    below > (size_t)root.path_len) {
				continue;
			}
			ret = TLS_OK;
			break;
		}
	}
	if (ret != TLS_OK) {
		return (ret);
	}
	/* The leaf must be allowed to be a TLS server. */
	if (chain[0].eku_present && chain[0].eku_server_auth == 0) {
		return (TLS_ERR_CERT);
	}
	if (chain[0].key_usage != 0 &&
	    (chain[0].key_usage & TLS_KU_DIGITAL_SIGNATURE) == 0) {
		return (TLS_ERR_CERT);
	}
	{
		int dbg = tls_x509_check_host(&chain[0], host);
		for (int j = 0; j < chain[0].san_count; j++) {
		}
		return (dbg);
	}
}
