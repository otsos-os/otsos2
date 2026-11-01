/* !DEFINES!
$define %type lc_md5_ctx as streaming MD5 file checksum state
$define %func md5_rotl as function with args word, count
$define %func md5_transform as procedure with args context, block
$define %func lc_md5_init as procedure with args context
$define %func lc_md5_update as procedure with args context, data, length
$define %func lc_md5_final as procedure with args context, digest
$define %func lc_md5 as procedure with args data, length, digest
*/
/* !SPACE!
$space %internal md5_rotl, md5_transform
$space %export lc_md5_init, lc_md5_update, lc_md5_final, lc_md5
*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#include <libcrypto.h>
#include <string.h>

static const uint32_t md5_constants[64] = {
	0xd76aa478U, 0xe8c7b756U, 0x242070dbU, 0xc1bdceeeU,
	0xf57c0fafU, 0x4787c62aU, 0xa8304613U, 0xfd469501U,
	0x698098d8U, 0x8b44f7afU, 0xffff5bb1U, 0x895cd7beU,
	0x6b901122U, 0xfd987193U, 0xa679438eU, 0x49b40821U,
	0xf61e2562U, 0xc040b340U, 0x265e5a51U, 0xe9b6c7aaU,
	0xd62f105dU, 0x02441453U, 0xd8a1e681U, 0xe7d3fbc8U,
	0x21e1cde6U, 0xc33707d6U, 0xf4d50d87U, 0x455a14edU,
	0xa9e3e905U, 0xfcefa3f8U, 0x676f02d9U, 0x8d2a4c8aU,
	0xfffa3942U, 0x8771f681U, 0x6d9d6122U, 0xfde5380cU,
	0xa4beea44U, 0x4bdecfa9U, 0xf6bb4b60U, 0xbebfbc70U,
	0x289b7ec6U, 0xeaa127faU, 0xd4ef3085U, 0x04881d05U,
	0xd9d4d039U, 0xe6db99e5U, 0x1fa27cf8U, 0xc4ac5665U,
	0xf4292244U, 0x432aff97U, 0xab9423a7U, 0xfc93a039U,
	0x655b59c3U, 0x8f0ccc92U, 0xffeff47dU, 0x85845dd1U,
	0x6fa87e4fU, 0xfe2ce6e0U, 0xa3014314U, 0x4e0811a1U,
	0xf7537e82U, 0xbd3af235U, 0x2ad7d2bbU, 0xeb86d391U
};

static const uint8_t md5_shifts[64] = {
	7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
	5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
	4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
	6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

static uint32_t
md5_rotl(uint32_t word, uint32_t count)
{
	return ((word << count) | (word >> (32 - count)));
}

static void
md5_transform(lc_md5_ctx *ctx, const uint8_t *block)
{
	uint32_t words[16];
	uint32_t a, b, c, d, f, next, index, i;

	for (i = 0; i < 16; i++) {
		words[i] = (uint32_t)block[i * 4] |
		    ((uint32_t)block[i * 4 + 1] << 8) |
		    ((uint32_t)block[i * 4 + 2] << 16) |
		    ((uint32_t)block[i * 4 + 3] << 24);
	}
	a = ctx->state[0];
	b = ctx->state[1];
	c = ctx->state[2];
	d = ctx->state[3];
	for (i = 0; i < 64; i++) {
		if (i < 16) {
			f = (b & c) | (~b & d);
			index = i;
		} else if (i < 32) {
			f = (d & b) | (~d & c);
			index = (5 * i + 1) % 16;
		} else if (i < 48) {
			f = b ^ c ^ d;
			index = (3 * i + 5) % 16;
		} else {
			f = c ^ (b | ~d);
			index = (7 * i) % 16;
		}
		next = b +
		    md5_rotl(
			a + f + md5_constants[i] + words[index], md5_shifts[i]);
		a = d;
		d = c;
		c = b;
		b = next;
	}
	ctx->state[0] += a;
	ctx->state[1] += b;
	ctx->state[2] += c;
	ctx->state[3] += d;
	lc_wipe(words, sizeof(words));
}

void
lc_md5_init(lc_md5_ctx *ctx)
{
	if (ctx == NULL) {
		return;
	}
	memset(ctx, 0, sizeof(*ctx));
	ctx->state[0] = 0x67452301U;
	ctx->state[1] = 0xefcdab89U;
	ctx->state[2] = 0x98badcfeU;
	ctx->state[3] = 0x10325476U;
}

void
lc_md5_update(lc_md5_ctx *ctx, const void *data, size_t length)
{
	const uint8_t *bytes;
	size_t take;

	if (ctx == NULL || (data == NULL && length != 0)) {
		return;
	}
	bytes = data;
	ctx->bitlen += (uint64_t)length * 8;
	while (length != 0) {
		if (ctx->datalen == 0 && length >= LC_MD5_BLOCK_SIZE) {
			md5_transform(ctx, bytes);
			take = LC_MD5_BLOCK_SIZE;
		} else {
			take = LC_MD5_BLOCK_SIZE - ctx->datalen;
			if (take > length) {
				take = length;
			}
			memcpy(ctx->data + ctx->datalen, bytes, take);
			ctx->datalen += take;
			if (ctx->datalen == LC_MD5_BLOCK_SIZE) {
				md5_transform(ctx, ctx->data);
				ctx->datalen = 0;
			}
		}
		bytes += take;
		length -= take;
	}
}

void
lc_md5_final(lc_md5_ctx *ctx, uint8_t digest[LC_MD5_DIGEST_SIZE])
{
	uint64_t bits;
	uint32_t i;

	if (ctx == NULL || digest == NULL) {
		return;
	}
	bits = ctx->bitlen;
	i = ctx->datalen;
	ctx->data[i++] = 0x80;
	if (i > LC_MD5_BLOCK_SIZE - 8) {
		memset(ctx->data + i, 0, LC_MD5_BLOCK_SIZE - i);
		md5_transform(ctx, ctx->data);
		i = 0;
	}
	memset(ctx->data + i, 0, LC_MD5_BLOCK_SIZE - 8 - i);
	for (i = 0; i < 8; i++) {
		ctx->data[LC_MD5_BLOCK_SIZE - 8 + i] =
		    (uint8_t)(bits >> (8 * i));
	}
	md5_transform(ctx, ctx->data);
	for (i = 0; i < LC_MD5_DIGEST_SIZE; i++) {
		digest[i] = (uint8_t)(ctx->state[i / 4] >> (8 * (i % 4)));
	}
	lc_wipe(ctx, sizeof(*ctx));
}

void
lc_md5(const void *data, size_t length, uint8_t digest[LC_MD5_DIGEST_SIZE])
{
	lc_md5_ctx ctx;

	lc_md5_init(&ctx);
	lc_md5_update(&ctx, data, length);
	lc_md5_final(&ctx, digest);
}
