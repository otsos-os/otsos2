/* !DEFINES!

$define %type tls_mp as fixed capacity big unsigned integer
$define %type tls_mont as Montgomery arithmetic context for one modulus
$define %func tls_mp_zero as procedure with args tls_mp *
$define %func tls_mp_copy as procedure with args tls_mp *, const tls_mp *
$define %func tls_mp_wipe as procedure with args tls_mp *
$define %func tls_mp_set_u32 as procedure with args tls_mp *, uint32_t
$define %func tls_mp_is_zero as function with args const tls_mp *
$define %func tls_mp_cmp as function with args const tls_mp *, const tls_mp *
$define %func tls_mp_cmp_u32 as function with args const tls_mp *, uint32_t
$define %func tls_mp_bitlen as function with args const tls_mp *
$define %func tls_mp_from_bytes as function with args tls_mp *, const void *, size_t
$define %func tls_mp_to_bytes as function with args const tls_mp *, void *, size_t
$define %func tls_mp_add as function with args tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mp_sub as function with args tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mp_rshift1 as procedure with args tls_mp *, const tls_mp *
$define %func tls_mont_init as function with args tls_mont *, const tls_mp *
$define %func tls_mont_mul as function with args tls_mont *, tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mont_sqr as function with args tls_mont *, tls_mp *, const tls_mp *
$define %func tls_mont_to as function with args tls_mont *, tls_mp *, const tls_mp *
$define %func tls_mont_from as function with args tls_mont *, tls_mp *, const tls_mp *
$define %func tls_mont_exp as function with args tls_mont *, tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mont_inv as function with args tls_mont *, tls_mp *, const tls_mp *
$define %func tls_mont_wipe as procedure with args tls_mont *
$define %func tls_mod_add as function with args tls_mont *, tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mod_sub as function with args tls_mont *, tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mod_mul as function with args tls_mont *, tls_mp *, const tls_mp *, const tls_mp *
$define %func tls_mod_inv as function with args tls_mont *, tls_mp *, const tls_mp *
$define %func tls_mod_mul_u32 as function with args tls_mont *, tls_mp *, const tls_mp *, uint32_t

*/

/* !SPACE!

$space %export tls_mp_zero, tls_mp_copy, tls_mp_wipe, tls_mp_set_u32
$space %export tls_mp_is_zero, tls_mp_cmp, tls_mp_cmp_u32, tls_mp_bitlen
$space %export tls_mp_from_bytes, tls_mp_to_bytes
$space %export tls_mp_add, tls_mp_sub, tls_mp_rshift1
$space %export tls_mont_init, tls_mont_mul, tls_mont_sqr, tls_mont_to
$space %export tls_mont_from, tls_mont_exp, tls_mont_inv, tls_mont_wipe
$space %export tls_mod_add, tls_mod_sub, tls_mod_mul, tls_mod_inv
$space %export tls_mod_mul_u32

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

#ifndef LIBTLS_MP_INT_H
#define LIBTLS_MP_INT_H

#include <stddef.h>
#include <stdint.h>

/*
 * Fixed capacity arithmetic, 80 limbs of 64 bits: RSA-4096 needs 64 limbs
 * and the two NIST curves need 4 and 6, so one type serves both without
 * heap allocation.  The loops run over the limb count of the active
 * modulus rather than the capacity, which keeps P-256 at 4-limb
 * multiplications.
 */
#define TLS_MP_LIMBS	80
#define TLS_MP_MAX_BYTES (TLS_MP_LIMBS * 8)

typedef struct tls_mp {
	uint64_t	limb[TLS_MP_LIMBS];
	size_t		used;
} tls_mp_t;

/*
 * Montgomery context: the modulus, its limb count, the factor that makes
 * reduction a multiplication (n0inv = -mod^-1 mod 2^64), and R and R^2
 * where R = 2^(64*limbs).
 */
typedef struct tls_mont {
	tls_mp_t	mod;
	tls_mp_t	r2;
	tls_mp_t	one;
	uint64_t	n0inv;
	size_t		limbs;
} tls_mont_t;

void	tls_mp_zero(tls_mp_t *a);
void	tls_mp_copy(tls_mp_t *dst, const tls_mp_t *src);
void	tls_mp_wipe(tls_mp_t *a);
void	tls_mp_set_u32(tls_mp_t *a, uint32_t value);
int	tls_mp_is_zero(const tls_mp_t *a);
int	tls_mp_cmp(const tls_mp_t *a, const tls_mp_t *b);
int	tls_mp_cmp_u32(const tls_mp_t *a, uint32_t value);
int	tls_mp_bitlen(const tls_mp_t *a);
int	tls_mp_from_bytes(tls_mp_t *a, const void *buf, size_t len);
int	tls_mp_to_bytes(const tls_mp_t *a, void *buf, size_t len);
int	tls_mp_add(tls_mp_t *r, const tls_mp_t *a, const tls_mp_t *b);
int	tls_mp_sub(tls_mp_t *r, const tls_mp_t *a, const tls_mp_t *b);
void	tls_mp_rshift1(tls_mp_t *r, const tls_mp_t *a);

int	tls_mont_init(tls_mont_t *ctx, const tls_mp_t *mod);
int	tls_mont_mul(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
	    const tls_mp_t *b);
int	tls_mont_sqr(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a);
int	tls_mont_to(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a);
int	tls_mont_from(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a);
int	tls_mont_exp(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *base,
	    const tls_mp_t *exp);
int	tls_mont_inv(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a);
void	tls_mont_wipe(tls_mont_t *ctx);

int	tls_mod_add(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
	    const tls_mp_t *b);
int	tls_mod_sub(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
	    const tls_mp_t *b);
int	tls_mod_mul(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
	    const tls_mp_t *b);
int	tls_mod_inv(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a);
int	tls_mod_mul_u32(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
	    uint32_t value);

#endif
