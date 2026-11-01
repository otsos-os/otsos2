/* !DEFINES!

$define %type uint8_t as 8 bit unsigned
$define %type uint64_t as 64 bit unsigned
$define %type size_t as object size
$define %func gcm_store64_be as procedure with args uint8_t *, uint64_t
$define %func gcm_mul as procedure with args z, x, y
$define %func gcm_ghash as procedure with args y, h, aad, aad length, text, text length
$define %func gcm_inc32 as procedure with args uint8_t *
$define %func lc_aes_gcm_seal as function with args key, key length, iv, iv length, aad, aad length, plaintext, plaintext length, ciphertext, tag
$define %func lc_aes_gcm_open as function with args key, key length, iv, iv length, aad, aad length, ciphertext, ciphertext length, tag, plaintext

*/

/* !SPACE!

$space %internal gcm_store64_be, gcm_mul, gcm_ghash, gcm_inc32
$space %export lc_aes_gcm_seal, lc_aes_gcm_open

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
 * AES-GCM (NIST SP 800-38D).  The mode is AEAD: the caller supplies the
 * initialisation vector, the additional authenticated data and the
 * plaintext, and gets back ciphertext plus a 16 byte tag.  Opening checks
 * the tag before it writes any plaintext, so a caller can never observe
 * unauthenticated data.
 *
 * GHASH works in GF(2^128) with the bit ordering of the standard: bit 0 of
 * the block is the most significant bit of the first byte, and the
 * reduction polynomial is R = 11100001 || 0^120.
 */

#include <libcrypto.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define GCM_BLOCK_SIZE	16

/* NIST caps a single invocation at 2^39 - 256 bits of plaintext. */
#define GCM_MAX_PLAINTEXT	(((size_t)1 << 36) - 32)

static void
gcm_store64_be(uint8_t *dst, uint64_t value)
{
	int	i;

	for (i = 0; i < 8; i++) {
		dst[i] = (uint8_t)(value >> (56 - i * 8));
	}
}

/*
 * z = x * y in GF(2^128).  z may alias x and y.  The algorithm is
 * "Multiplication in GF(2^128)" from SP 800-38D: walk the bits of x from
 * the most significant, accumulate y, and shift y right one step at a
 * time, folding in R whenever the bit shifted out was set.
 */
static void
gcm_mul(uint8_t *z, const uint8_t *x, const uint8_t *y)
{
	uint8_t	v[GCM_BLOCK_SIZE];
	uint8_t	acc[GCM_BLOCK_SIZE];
	uint8_t	carry, next;
	int	i, bit;

	memset(acc, 0, sizeof(acc));
	memcpy(v, y, sizeof(v));

	for (i = 0; i < 128; i++) {
		if ((x[i / 8] & (uint8_t)(0x80 >> (i % 8))) != 0) {
			for (bit = 0; bit < GCM_BLOCK_SIZE; bit++) {
				acc[bit] ^= v[bit];
			}
		}
		carry = 0;
		for (bit = 0; bit < GCM_BLOCK_SIZE; bit++) {
			next = (uint8_t)(v[bit] & 0x01);
			v[bit] = (uint8_t)((v[bit] >> 1) | (carry << 7));
			carry = next;
		}
		if (carry != 0) {
			v[0] ^= 0xe1;
		}
	}

	memcpy(z, acc, sizeof(acc));
	lc_wipe(v, sizeof(v));
	lc_wipe(acc, sizeof(acc));
}

/*
 * Fold a byte range into y with GHASH: each 16 byte block is padded with
 * zeros, exclusive-ored into the accumulator and multiplied by h.  A range
 * of zero length contributes no blocks at all, which is what the standard
 * requires for an empty additional data field.
 */
static void
gcm_fold(uint8_t y[GCM_BLOCK_SIZE], const uint8_t h[GCM_BLOCK_SIZE],
    const uint8_t *data, size_t len)
{
	uint8_t	block[GCM_BLOCK_SIZE];
	uint8_t	tmp[GCM_BLOCK_SIZE];
	size_t	off, n, i;

	for (off = 0; off < len; off += GCM_BLOCK_SIZE) {
		n = len - off;
		if (n > GCM_BLOCK_SIZE) {
			n = GCM_BLOCK_SIZE;
		}
		memset(block, 0, sizeof(block));
		memcpy(block, data + off, n);
		for (i = 0; i < GCM_BLOCK_SIZE; i++) {
			tmp[i] = (uint8_t)(y[i] ^ block[i]);
		}
		gcm_mul(y, tmp, h);
	}
	lc_wipe(block, sizeof(block));
	lc_wipe(tmp, sizeof(tmp));
}

static void
gcm_ghash(uint8_t y[GCM_BLOCK_SIZE], const uint8_t h[GCM_BLOCK_SIZE],
    const uint8_t *aad, size_t aad_len, const uint8_t *text,
    size_t text_len)
{
	uint8_t	block[GCM_BLOCK_SIZE];
	uint8_t	tmp[GCM_BLOCK_SIZE];
	size_t	i;

	if (aad_len != 0) {
		gcm_fold(y, h, aad, aad_len);
	}
	if (text_len != 0) {
		gcm_fold(y, h, text, text_len);
	}

	memset(block, 0, sizeof(block));
	gcm_store64_be(block, (uint64_t)aad_len * 8);
	gcm_store64_be(block + 8, (uint64_t)text_len * 8);
	for (i = 0; i < GCM_BLOCK_SIZE; i++) {
		tmp[i] = (uint8_t)(y[i] ^ block[i]);
	}
	gcm_mul(y, tmp, h);

	lc_wipe(block, sizeof(block));
	lc_wipe(tmp, sizeof(tmp));
}

static void
gcm_inc32(uint8_t ctr[GCM_BLOCK_SIZE])
{
	int	i;

	for (i = GCM_BLOCK_SIZE - 1; i >= 12; i--) {
		ctr[i]++;
		if (ctr[i] != 0) {
			break;
		}
	}
}

/*
 * Build H = E(K, 0) and J0 from the initialisation vector.  A 96 bit IV is
 * used directly with a counter of one; any other length goes through
 * GHASH, which is the general rule and is kept because the API accepts
 * short and long IVs rather than only the TLS one.
 */
static int
gcm_setup(lc_aes_ctx *aes, uint8_t h[GCM_BLOCK_SIZE],
    uint8_t j0[GCM_BLOCK_SIZE], const void *key, uint32_t key_len,
    const uint8_t *iv, size_t iv_len)
{
	if (lc_aes_init(aes, key, key_len) != 0) {
		return (-1);
	}
	memset(h, 0, GCM_BLOCK_SIZE);
	lc_aes_encrypt_block(aes, h, h);

	if (iv_len == 12) {
		memcpy(j0, iv, 12);
		j0[12] = 0;
		j0[13] = 0;
		j0[14] = 0;
		j0[15] = 1;
	} else {
		memset(j0, 0, GCM_BLOCK_SIZE);
		gcm_ghash(j0, h, NULL, 0, iv, iv_len);
	}
	return (0);
}

static int
gcm_check(const void *key, uint32_t key_len, const void *iv, size_t iv_len,
    const void *aad, size_t aad_len, size_t text_len)
{
	if (key == NULL || iv == NULL) {
		return (-1);
	}
	if (key_len != 16 && key_len != 24 && key_len != 32) {
		return (-1);
	}
	if (iv_len == 0 || iv_len > LC_AES_GCM_IV_MAX_SIZE) {
		return (-1);
	}
	if (text_len > GCM_MAX_PLAINTEXT) {
		return (-1);
	}
	if (aad_len != 0 && aad == NULL) {
		return (-1);
	}
	return (0);
}

int
lc_aes_gcm_seal(const void *key, uint32_t key_len, const void *iv,
    size_t iv_len, const void *aad, size_t aad_len, const void *plaintext,
    size_t plaintext_len, void *ciphertext, uint8_t tag[LC_AES_GCM_TAG_SIZE])
{
	uint8_t		ker[GCM_BLOCK_SIZE];
	uint8_t		j0[GCM_BLOCK_SIZE];
	uint8_t		ctr[GCM_BLOCK_SIZE];
	uint8_t		ek[GCM_BLOCK_SIZE];
	uint8_t		y[GCM_BLOCK_SIZE];
	uint8_t		ks[GCM_BLOCK_SIZE];
	lc_aes_ctx	aes;
	const uint8_t	*pt;
	uint8_t		*ct;
	size_t		off, n, i;

	if (tag == NULL) {
		return (-1);
	}
	if (gcm_check(key, key_len, iv, iv_len, aad, aad_len,
	    plaintext_len) != 0) {
		return (-1);
	}
	if (plaintext_len != 0 && (plaintext == NULL || ciphertext == NULL)) {
		return (-1);
	}
	pt = (const uint8_t *)plaintext;
	ct = (uint8_t *)ciphertext;

	if (gcm_setup(&aes, ker, j0, key, key_len, (const uint8_t *)iv,
	    iv_len) != 0) {
		return (-1);
	}

	memcpy(ctr, j0, sizeof(ctr));
	for (off = 0; off < plaintext_len; off += GCM_BLOCK_SIZE) {
		gcm_inc32(ctr);
		lc_aes_encrypt_block(&aes, ctr, ks);
		n = plaintext_len - off;
		if (n > GCM_BLOCK_SIZE) {
			n = GCM_BLOCK_SIZE;
		}
		for (i = 0; i < n; i++) {
			ct[off + i] = (uint8_t)(pt[off + i] ^ ks[i]);
		}
	}

	memset(y, 0, sizeof(y));
	gcm_ghash(y, ker, (const uint8_t *)aad, aad_len, ct, plaintext_len);
	lc_aes_encrypt_block(&aes, j0, ek);
	for (i = 0; i < LC_AES_GCM_TAG_SIZE; i++) {
		tag[i] = (uint8_t)(ek[i] ^ y[i]);
	}

	lc_wipe(ks, sizeof(ks));
	lc_wipe(y, sizeof(y));
	lc_wipe(ek, sizeof(ek));
	lc_wipe(ctr, sizeof(ctr));
	lc_wipe(j0, sizeof(j0));
	lc_wipe(ker, sizeof(ker));
	lc_aes_wipe(&aes);
	return (0);
}

int
lc_aes_gcm_open(const void *key, uint32_t key_len, const void *iv,
    size_t iv_len, const void *aad, size_t aad_len, const void *ciphertext,
    size_t ciphertext_len, const uint8_t tag[LC_AES_GCM_TAG_SIZE],
    void *plaintext)
{
	uint8_t		ker[GCM_BLOCK_SIZE];
	uint8_t		j0[GCM_BLOCK_SIZE];
	uint8_t		ctr[GCM_BLOCK_SIZE];
	uint8_t		ek[GCM_BLOCK_SIZE];
	uint8_t		y[GCM_BLOCK_SIZE];
	uint8_t		expect[GCM_BLOCK_SIZE];
	uint8_t		ks[GCM_BLOCK_SIZE];
	lc_aes_ctx	aes;
	const uint8_t	*ct;
	uint8_t		*pt;
	size_t		off, n, i;
	int		ret;

	if (tag == NULL) {
		return (-1);
	}
	if (gcm_check(key, key_len, iv, iv_len, aad, aad_len,
	    ciphertext_len) != 0) {
		return (-1);
	}
	if (ciphertext_len != 0 &&
	    (ciphertext == NULL || plaintext == NULL)) {
		return (-1);
	}
	ct = (const uint8_t *)ciphertext;
	pt = (uint8_t *)plaintext;

	if (gcm_setup(&aes, ker, j0, key, key_len, (const uint8_t *)iv,
	    iv_len) != 0) {
		return (-1);
	}

	/*
	 * Authenticate before decrypting: the tag covers the ciphertext,
	 * so the check does not depend on any plaintext.
	 */
	memset(y, 0, sizeof(y));
	gcm_ghash(y, ker, (const uint8_t *)aad, aad_len, ct, ciphertext_len);
	lc_aes_encrypt_block(&aes, j0, ek);
	for (i = 0; i < GCM_BLOCK_SIZE; i++) {
		expect[i] = (uint8_t)(ek[i] ^ y[i]);
	}
	ret = lc_memeq(expect, tag, LC_AES_GCM_TAG_SIZE);
	if (ret != 1) {
		ret = -1;
	} else {
		ret = 0;
		memcpy(ctr, j0, sizeof(ctr));
		for (off = 0; off < ciphertext_len; off += GCM_BLOCK_SIZE) {
			gcm_inc32(ctr);
			lc_aes_encrypt_block(&aes, ctr, ks);
			n = ciphertext_len - off;
			if (n > GCM_BLOCK_SIZE) {
				n = GCM_BLOCK_SIZE;
			}
			for (i = 0; i < n; i++) {
				pt[off + i] = (uint8_t)(ct[off + i] ^ ks[i]);
			}
		}
	}

	lc_wipe(ks, sizeof(ks));
	lc_wipe(expect, sizeof(expect));
	lc_wipe(y, sizeof(y));
	lc_wipe(ek, sizeof(ek));
	lc_wipe(ctr, sizeof(ctr));
	lc_wipe(j0, sizeof(j0));
	lc_wipe(ker, sizeof(ker));
	lc_aes_wipe(&aes);
	return (ret);
}
