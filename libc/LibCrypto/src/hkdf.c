/* !DEFINES!

$define %type uint8_t as 8 bit unsigned
$define %type size_t as object size
$define %type hkdf_mac_ctx as union holding either HMAC context
$define %type hkdf_hash as hash operations HKDF needs
$define %func hkdf_mac_sha256_init as procedure with args void *, const void *, size_t
$define %func hkdf_mac_sha256_update as procedure with args void *, const void *, size_t
$define %func hkdf_mac_sha256_final as procedure with args void *, uint8_t *
$define %func hkdf_mac_sha384_init as procedure with args void *, const void *, size_t
$define %func hkdf_mac_sha384_update as procedure with args void *, const void *, size_t
$define %func hkdf_mac_sha384_final as procedure with args void *, uint8_t *
$define %func hkdf_mac_sha512_init as procedure with args void *, const void *, size_t
$define %func hkdf_mac_sha512_update as procedure with args void *, const void *, size_t
$define %func hkdf_mac_sha512_final as procedure with args void *, uint8_t *
$define %func hkdf_extract as function with args hash, prk, salt, salt length, ikm, ikm length
$define %func hkdf_expand as function with args hash, out, out length, prk, info, info length
$define %func lc_hkdf_sha256_extract as function with args prk, salt, salt length, ikm, ikm length
$define %func lc_hkdf_sha256_expand as function with args out, out length, prk, info, info length
$define %func lc_hkdf_sha256 as function with args out, out length, ikm, ikm length, salt, salt length, info, info length
$define %func lc_hkdf_sha384_extract as function with args prk, salt, salt length, ikm, ikm length
$define %func lc_hkdf_sha384_expand as function with args out, out length, prk, info, info length
$define %func lc_hkdf_sha384 as function with args out, out length, ikm, ikm length, salt, salt length, info, info length
$define %func lc_hkdf_sha512_extract as function with args prk, salt, salt length, ikm, ikm length
$define %func lc_hkdf_sha512_expand as function with args out, out length, prk, info, info length
$define %func lc_hkdf_sha512 as function with args out, out length, ikm, ikm length, salt, salt length, info, info length

*/

/* !SPACE!

$space %internal hkdf_mac_sha256_init, hkdf_mac_sha256_update
$space %internal hkdf_mac_sha256_final
$space %internal hkdf_mac_sha384_init, hkdf_mac_sha384_update
$space %internal hkdf_mac_sha384_final
$space %internal hkdf_mac_sha512_init, hkdf_mac_sha512_update
$space %internal hkdf_mac_sha512_final
$space %internal hkdf_extract, hkdf_expand
$space %export lc_hkdf_sha256_extract, lc_hkdf_sha256_expand
$space %export lc_hkdf_sha256
$space %export lc_hkdf_sha384_extract, lc_hkdf_sha384_expand
$space %export lc_hkdf_sha384
$space %export lc_hkdf_sha512_extract, lc_hkdf_sha512_expand
$space %export lc_hkdf_sha512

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
 * HKDF (RFC 5869) over SHA-256, SHA-384 and SHA-512.  Extract and Expand
 * are written once against a small table of hash operations; the exported
 * names only bind a hash to that table, because the callers in TLS need
 * all three and duplicating the loops three times would be three places
 * for the same bug to hide.
 */

#include <libcrypto.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef union hkdf_mac_ctx {
	lc_hmac_sha256_ctx	sha256;
	lc_hmac_sha512_ctx	sha512;
} hkdf_mac_ctx;

typedef struct hkdf_hash {
	size_t	digest_len;
	void	(*init)(void *ctx, const void *key, size_t key_len);
	void	(*update)(void *ctx, const void *data, size_t len);
	void	(*final)(void *ctx, uint8_t *mac);
} hkdf_hash;

static void
hkdf_mac_sha256_init(void *ctx, const void *key, size_t key_len)
{
	lc_hmac_sha256_init((lc_hmac_sha256_ctx *)ctx, key, key_len);
}

static void
hkdf_mac_sha256_update(void *ctx, const void *data, size_t len)
{
	lc_hmac_sha256_update((lc_hmac_sha256_ctx *)ctx, data, len);
}

static void
hkdf_mac_sha256_final(void *ctx, uint8_t *mac)
{
	lc_hmac_sha256_final((lc_hmac_sha256_ctx *)ctx, mac);
}

static void
hkdf_mac_sha384_init(void *ctx, const void *key, size_t key_len)
{
	lc_hmac_sha384_init((lc_hmac_sha384_ctx *)ctx, key, key_len);
}

static void
hkdf_mac_sha384_update(void *ctx, const void *data, size_t len)
{
	lc_hmac_sha384_update((lc_hmac_sha384_ctx *)ctx, data, len);
}

static void
hkdf_mac_sha384_final(void *ctx, uint8_t *mac)
{
	lc_hmac_sha384_final((lc_hmac_sha384_ctx *)ctx, mac);
}

static void
hkdf_mac_sha512_init(void *ctx, const void *key, size_t key_len)
{
	lc_hmac_sha512_init((lc_hmac_sha512_ctx *)ctx, key, key_len);
}

static void
hkdf_mac_sha512_update(void *ctx, const void *data, size_t len)
{
	lc_hmac_sha512_update((lc_hmac_sha512_ctx *)ctx, data, len);
}

static void
hkdf_mac_sha512_final(void *ctx, uint8_t *mac)
{
	lc_hmac_sha512_final((lc_hmac_sha512_ctx *)ctx, mac);
}

static const hkdf_hash	g_hkdf_sha256 = {
	LC_SHA256_DIGEST_SIZE,
	hkdf_mac_sha256_init,
	hkdf_mac_sha256_update,
	hkdf_mac_sha256_final
};

static const hkdf_hash	g_hkdf_sha384 = {
	LC_SHA384_DIGEST_SIZE,
	hkdf_mac_sha384_init,
	hkdf_mac_sha384_update,
	hkdf_mac_sha384_final
};

static const hkdf_hash	g_hkdf_sha512 = {
	LC_SHA512_DIGEST_SIZE,
	hkdf_mac_sha512_init,
	hkdf_mac_sha512_update,
	hkdf_mac_sha512_final
};

/*
 * HKDF-Extract: PRK = HMAC(salt, IKM).  An absent salt is the same as a
 * salt of digest_len zero bytes, which is what the RFC specifies.
 */
static int
hkdf_extract(const hkdf_hash *hash, uint8_t *prk, const void *salt,
    size_t salt_len, const void *ikm, size_t ikm_len)
{
	hkdf_mac_ctx	ctx;
	uint8_t		zeros[LC_SHA512_DIGEST_SIZE];

	if (hash == NULL || prk == NULL || (ikm == NULL && ikm_len != 0)) {
		return (-1);
	}
	memset(zeros, 0, sizeof(zeros));
	if (salt == NULL || salt_len == 0) {
		hash->init(&ctx, zeros, hash->digest_len);
	} else {
		hash->init(&ctx, salt, salt_len);
	}
	hash->update(&ctx, ikm, ikm_len);
	hash->final(&ctx, prk);

	lc_wipe(&ctx, sizeof(ctx));
	lc_wipe(zeros, sizeof(zeros));
	return (0);
}

/*
 * HKDF-Expand: T(0) is empty and T(n) = HMAC(PRK, T(n-1) || info || n),
 * with n a single byte counting from one.  The RFC caps the output at 255
 * hash lengths, and the limit is enforced rather than silently truncated.
 */
static int
hkdf_expand(const hkdf_hash *hash, uint8_t *out, size_t out_len,
    const uint8_t *prk, const void *info, size_t info_len)
{
	hkdf_mac_ctx	ctx;
	uint8_t		t[LC_SHA512_DIGEST_SIZE];
	uint8_t		counter;
	size_t		done, n;
	int		first;

	if (hash == NULL || prk == NULL || (out == NULL && out_len != 0)) {
		return (-1);
	}
	if (info == NULL && info_len != 0) {
		return (-1);
	}
	if (out_len > (size_t)255 * hash->digest_len) {
		return (-1);
	}

	done = 0;
	counter = 1;
	first = 1;
	memset(t, 0, sizeof(t));
	while (done < out_len) {
		hash->init(&ctx, prk, hash->digest_len);
		if (!first) {
			hash->update(&ctx, t, hash->digest_len);
		}
		if (info_len != 0) {
			hash->update(&ctx, info, info_len);
		}
		hash->update(&ctx, &counter, 1);
		hash->final(&ctx, t);

		n = out_len - done;
		if (n > hash->digest_len) {
			n = hash->digest_len;
		}
		memcpy(out + done, t, n);
		done += n;
		first = 0;
		counter++;
	}

	lc_wipe(t, sizeof(t));
	lc_wipe(&ctx, sizeof(ctx));
	return (0);
}

int
lc_hkdf_sha256_extract(uint8_t prk[LC_SHA256_DIGEST_SIZE], const void *salt,
    size_t salt_len, const void *ikm, size_t ikm_len)
{
	return (hkdf_extract(&g_hkdf_sha256, prk, salt, salt_len, ikm,
	    ikm_len));
}

int
lc_hkdf_sha256_expand(uint8_t *out, size_t out_len,
    const uint8_t prk[LC_SHA256_DIGEST_SIZE], const void *info,
    size_t info_len)
{
	return (hkdf_expand(&g_hkdf_sha256, out, out_len, prk, info,
	    info_len));
}

int
lc_hkdf_sha256(uint8_t *out, size_t out_len, const void *ikm, size_t ikm_len,
    const void *salt, size_t salt_len, const void *info, size_t info_len)
{
	uint8_t	prk[LC_SHA256_DIGEST_SIZE];
	int	ret;

	ret = hkdf_extract(&g_hkdf_sha256, prk, salt, salt_len, ikm,
	    ikm_len);
	if (ret == 0) {
		ret = hkdf_expand(&g_hkdf_sha256, out, out_len, prk, info,
		    info_len);
	}
	lc_wipe(prk, sizeof(prk));
	return (ret);
}

int
lc_hkdf_sha384_extract(uint8_t prk[LC_SHA384_DIGEST_SIZE], const void *salt,
    size_t salt_len, const void *ikm, size_t ikm_len)
{
	return (hkdf_extract(&g_hkdf_sha384, prk, salt, salt_len, ikm,
	    ikm_len));
}

int
lc_hkdf_sha384_expand(uint8_t *out, size_t out_len,
    const uint8_t prk[LC_SHA384_DIGEST_SIZE], const void *info,
    size_t info_len)
{
	return (hkdf_expand(&g_hkdf_sha384, out, out_len, prk, info,
	    info_len));
}

int
lc_hkdf_sha384(uint8_t *out, size_t out_len, const void *ikm, size_t ikm_len,
    const void *salt, size_t salt_len, const void *info, size_t info_len)
{
	uint8_t	prk[LC_SHA384_DIGEST_SIZE];
	int	ret;

	ret = hkdf_extract(&g_hkdf_sha384, prk, salt, salt_len, ikm,
	    ikm_len);
	if (ret == 0) {
		ret = hkdf_expand(&g_hkdf_sha384, out, out_len, prk, info,
		    info_len);
	}
	lc_wipe(prk, sizeof(prk));
	return (ret);
}

int
lc_hkdf_sha512_extract(uint8_t prk[LC_SHA512_DIGEST_SIZE], const void *salt,
    size_t salt_len, const void *ikm, size_t ikm_len)
{
	return (hkdf_extract(&g_hkdf_sha512, prk, salt, salt_len, ikm,
	    ikm_len));
}

int
lc_hkdf_sha512_expand(uint8_t *out, size_t out_len,
    const uint8_t prk[LC_SHA512_DIGEST_SIZE], const void *info,
    size_t info_len)
{
	return (hkdf_expand(&g_hkdf_sha512, out, out_len, prk, info,
	    info_len));
}

int
lc_hkdf_sha512(uint8_t *out, size_t out_len, const void *ikm, size_t ikm_len,
    const void *salt, size_t salt_len, const void *info, size_t info_len)
{
	uint8_t	prk[LC_SHA512_DIGEST_SIZE];
	int	ret;

	ret = hkdf_extract(&g_hkdf_sha512, prk, salt, salt_len, ikm,
	    ikm_len);
	if (ret == 0) {
		ret = hkdf_expand(&g_hkdf_sha512, out, out_len, prk, info,
		    info_len);
	}
	lc_wipe(prk, sizeof(prk));
	return (ret);
}
