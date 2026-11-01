/* !DEFINES!

$define %type tls_mp as fixed capacity big unsigned integer
$define %type tls_mont as Montgomery arithmetic context for one modulus
$define %func mp_trim as procedure with args tls_mp *
$define %func mp_mul_raw as procedure with args out, a, a limbs, b, b limbs
$define %func mp_mod_dbl as procedure with args a, const tls_mp *
$define %func mp_cond_sub as procedure with args r, const tls_mp *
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

$space %internal mp_trim, mp_mul_raw, mp_mod_dbl, mp_cond_sub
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
 * SUBSTITUTE GOODS OR SERVICES; LOSS, USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Big unsigned integers and Montgomery arithmetic.
 *
 * LibCrypto already has a bignum, but it is capped at LC_BN_LIMBS of 32
 * bit limbs (2176 bits), which cannot hold an RSA-4096 modulus, and it is
 * shared with the ssh code.  This module is 64 bit limbs with the modulus
 * limb count driving every loop, so a 256 bit curve multiplies 4 limbs and
 * RSA-4096 multiplies 64, out of the same fixed capacity.
 *
 * Montgomery form is used for every modular multiplication: values live as
 * a*R mod m with R = 2^(64n), multiplication is CIOS style with a single
 * conditional subtraction at the end, and tls_mont_to / tls_mont_from
 * convert at the boundaries.
 */

#include "mp_int.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define MP_ACC_LIMBS	(2 * TLS_MP_LIMBS + 1)

static void
mp_trim(tls_mp_t *a)
{
	while (a->used > 0 && a->limb[a->used - 1] == 0) {
		a->used--;
	}
}

static void
mp_mul_raw(uint64_t *out, const uint64_t *a, size_t a_limbs,
    const uint64_t *b, size_t b_limbs)
{
	unsigned __int128	acc;
	uint64_t		carry;
	size_t			i, j, k;

	memset(out, 0, sizeof(uint64_t) * (a_limbs + b_limbs));
	for (i = 0; i < a_limbs; i++) {
		carry = 0;
		for (j = 0; j < b_limbs; j++) {
			acc = (unsigned __int128)a[i] * b[j] +
			    out[i + j] + carry;
			out[i + j] = (uint64_t)acc;
			carry = (uint64_t)(acc >> 64);
		}
		k = i + b_limbs;
		while (carry != 0 && k < a_limbs + b_limbs) {
			acc = (unsigned __int128)out[k] + carry;
			out[k] = (uint64_t)acc;
			carry = (uint64_t)(acc >> 64);
			k++;
		}
	}
}

/* a = 2a mod m, with a < m on entry. */
static int
mp_mod_dbl(tls_mp_t *a, const tls_mp_t *mod)
{
	uint64_t	carry, low;
	size_t		i;

	carry = 0;
	for (i = 0; i < mod->used; i++) {
		low = a->limb[i] >> 63;
		a->limb[i] = (a->limb[i] << 1) | carry;
		carry = low;
	}
	a->used = mod->used;
	if (carry != 0) {
		if (a->used >= TLS_MP_LIMBS) {
			return (-1);
		}
		a->limb[a->used] = carry;
		a->used++;
	}
	mp_trim(a);
	if (tls_mp_cmp(a, mod) >= 0) {
		(void)tls_mp_sub(a, a, mod);
	}
	return (0);
}

/* r = r - m if r >= m.  r is assumed to be smaller than 2m. */
static void
mp_cond_sub(tls_mp_t *r, const tls_mp_t *mod)
{
	if (tls_mp_cmp(r, mod) >= 0) {
		(void)tls_mp_sub(r, r, mod);
	}
}

void
tls_mp_zero(tls_mp_t *a)
{
	if (a != NULL) {
		memset(a, 0, sizeof(*a));
	}
}

void
tls_mp_copy(tls_mp_t *dst, const tls_mp_t *src)
{
	if (dst == NULL || src == NULL) {
		return;
	}
	memcpy(dst, src, sizeof(*dst));
}

void
tls_mp_wipe(tls_mp_t *a)
{
	if (a != NULL) {
		memset(a, 0, sizeof(*a));
	}
}

void
tls_mp_set_u32(tls_mp_t *a, uint32_t value)
{
	if (a == NULL) {
		return;
	}
	memset(a, 0, sizeof(*a));
	a->limb[0] = value;
	a->used = value != 0 ? 1 : 0;
}

int
tls_mp_is_zero(const tls_mp_t *a)
{
	if (a == NULL) {
		return (1);
	}
	return (a->used == 0 ? 1 : 0);
}

int
tls_mp_cmp(const tls_mp_t *a, const tls_mp_t *b)
{
	size_t	i;

	if (a == NULL || b == NULL) {
		return (0);
	}
	if (a->used != b->used) {
		return (a->used < b->used ? -1 : 1);
	}
	for (i = a->used; i > 0; i--) {
		if (a->limb[i - 1] != b->limb[i - 1]) {
			return (a->limb[i - 1] < b->limb[i - 1] ? -1 : 1);
		}
	}
	return (0);
}

int
tls_mp_cmp_u32(const tls_mp_t *a, uint32_t value)
{
	if (a == NULL) {
		return (value == 0 ? 0 : -1);
	}
	if (a->used == 0) {
		return (value == 0 ? 0 : -1);
	}
	if (a->used > 1) {
		return (1);
	}
	if (a->limb[0] == value) {
		return (0);
	}
	return (a->limb[0] < value ? -1 : 1);
}

int
tls_mp_bitlen(const tls_mp_t *a)
{
	uint64_t	top;
	int		bits;

	if (a == NULL || a->used == 0) {
		return (0);
	}
	top = a->limb[a->used - 1];
	bits = 0;
	while (top != 0) {
		top >>= 1;
		bits++;
	}
	return ((int)(a->used - 1) * 64 + bits);
}

int
tls_mp_from_bytes(tls_mp_t *a, const void *buf, size_t len)
{
	const uint8_t	*p;
	size_t		i, index, shift;

	if (a == NULL || (buf == NULL && len != 0)) {
		return (-1);
	}
	p = (const uint8_t *)buf;
	while (len > 0 && p[0] == 0) {
		p++;
		len--;
	}
	if (len > TLS_MP_MAX_BYTES) {
		return (-1);
	}
	memset(a, 0, sizeof(*a));
	for (i = 0; i < len; i++) {
		index = (len - 1 - i) / 8;
		shift = ((len - 1 - i) % 8) * 8;
		a->limb[index] |= (uint64_t)p[i] << shift;
	}
	a->used = (len + 7) / 8;
	mp_trim(a);
	return (0);
}

int
tls_mp_to_bytes(const tls_mp_t *a, void *buf, size_t len)
{
	uint8_t	*p;
	size_t	i, need;

	if (a == NULL || buf == NULL) {
		return (-1);
	}
	need = a->used * 8;
	if (len < need) {
		return (-1);
	}
	p = (uint8_t *)buf;
	memset(p, 0, len);
	for (i = 0; i < a->used; i++) {
		size_t	base = len - (i + 1) * 8;
		uint64_t	limb = a->limb[i];
		int	j;

		for (j = 0; j < 8; j++) {
			p[base + (size_t)j] =
			    (uint8_t)(limb >> (56 - j * 8));
		}
	}
	return (0);
}

int
tls_mp_add(tls_mp_t *r, const tls_mp_t *a, const tls_mp_t *b)
{
	unsigned __int128	acc;
	uint64_t		carry;
	size_t			i, n;

	if (r == NULL || a == NULL || b == NULL) {
		return (-1);
	}
	n = a->used > b->used ? a->used : b->used;
	carry = 0;
	for (i = 0; i < n; i++) {
		acc = (unsigned __int128)(i < a->used ? a->limb[i] : 0) +
		    (i < b->used ? b->limb[i] : 0) + carry;
		r->limb[i] = (uint64_t)acc;
		carry = (uint64_t)(acc >> 64);
	}
	r->used = n;
	if (carry != 0) {
		if (n >= TLS_MP_LIMBS) {
			return (-1);
		}
		r->limb[n] = carry;
		r->used = n + 1;
	}
	mp_trim(r);
	return (0);
}

int
tls_mp_sub(tls_mp_t *r, const tls_mp_t *a, const tls_mp_t *b)
{
	unsigned __int128	acc;
	uint64_t		borrow;
	size_t			i, n;

	if (r == NULL || a == NULL || b == NULL) {
		return (-1);
	}
	if (tls_mp_cmp(a, b) < 0) {
		return (-1);
	}
	n = a->used;
	borrow = 0;
	for (i = 0; i < n; i++) {
		uint64_t	sub = i < b->used ? b->limb[i] : 0;
		acc = (unsigned __int128)a->limb[i] - sub - borrow;
		r->limb[i] = (uint64_t)acc;
		borrow = (acc >> 64) != 0 ? 1 : 0;
	}
	r->used = n;
	mp_trim(r);
	return (0);
}

void
tls_mp_rshift1(tls_mp_t *r, const tls_mp_t *a)
{
	size_t	i;
	uint64_t carry;

	if (r == NULL || a == NULL) {
		return;
	}
	carry = 0;
	for (i = a->used; i > 0; i--) {
		uint64_t	limb = a->limb[i - 1];
		r->limb[i - 1] = (limb >> 1) | (carry << 63);
		carry = limb & 1;
	}
	r->used = a->used;
	mp_trim(r);
}

int
tls_mont_init(tls_mont_t *ctx, const tls_mp_t *mod)
{
	tls_mp_t	value;
	uint64_t	inv;
	size_t		i;

	if (ctx == NULL || mod == NULL || mod->used == 0) {
		return (-1);
	}
	if ((mod->limb[0] & 1) == 0) {
		return (-1);		/* Montgomery needs an odd modulus */
	}
	if (mod->used > TLS_MP_LIMBS) {
		return (-1);
	}
	memset(ctx, 0, sizeof(*ctx));
	ctx->mod = *mod;
	ctx->limbs = mod->used;

	/* Newton iteration for mod^-1 mod 2^64, then negate it. */
	inv = 1;
	for (i = 0; i < 6; i++) {
		inv = inv * (2 - mod->limb[0] * inv);
	}
	ctx->n0inv = (uint64_t)(0 - inv);

	/*
	 * R mod m and R^2 mod m, where R = 2^(64 * limbs), by doubling.
	 * Doing it this way avoids a general division, which is the one
	 * operation this module deliberately does not implement.
	 */
	tls_mp_set_u32(&value, 1);
	for (i = 0; i < 64 * ctx->limbs; i++) {
		if (mp_mod_dbl(&value, &ctx->mod) != 0) {
			return (-1);
		}
	}
	ctx->one = value;
	for (i = 0; i < 64 * ctx->limbs; i++) {
		if (mp_mod_dbl(&value, &ctx->mod) != 0) {
			return (-1);
		}
	}
	ctx->r2 = value;
	tls_mp_wipe(&value);
	return (0);
}

int
tls_mont_mul(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
    const tls_mp_t *b)
{
	uint64_t	t[MP_ACC_LIMBS];
	uint64_t	carry;
	unsigned __int128 acc;
	tls_mp_t	result;
	size_t		n, i, j, k;

	if (ctx == NULL || r == NULL || a == NULL || b == NULL) {
		return (-1);
	}
	if (a->used > ctx->limbs || b->used > ctx->limbs) {
		return (-1);
	}
	n = ctx->limbs;
	memset(t, 0, sizeof(t));
	mp_mul_raw(t, a->limb, a->used, b->limb, b->used);

	for (i = 0; i < n; i++) {
		uint64_t	u = t[i] * ctx->n0inv;

		carry = 0;
		for (j = 0; j < n; j++) {
			acc = (unsigned __int128)u * ctx->mod.limb[j] +
			    t[i + j] + carry;
			t[i + j] = (uint64_t)acc;
			carry = (uint64_t)(acc >> 64);
		}
		k = i + n;
		while (carry != 0 && k < MP_ACC_LIMBS) {
			acc = (unsigned __int128)t[k] + carry;
			t[k] = (uint64_t)acc;
			carry = (uint64_t)(acc >> 64);
			k++;
		}
	}

	memset(&result, 0, sizeof(result));
	for (i = 0; i <= n; i++) {
		result.limb[i] = t[n + i];
	}
	result.used = n + 1;
	mp_trim(&result);
	mp_cond_sub(&result, &ctx->mod);
	mp_cond_sub(&result, &ctx->mod);

	*r = result;
	tls_mp_wipe(&result);
	memset(t, 0, sizeof(t));
	return (0);
}

int
tls_mont_sqr(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a)
{
	return (tls_mont_mul(ctx, r, a, a));
}

int
tls_mont_to(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a)
{
	if (ctx == NULL) {
		return (-1);
	}
	return (tls_mont_mul(ctx, r, a, &ctx->r2));
}

int
tls_mont_from(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a)
{
	tls_mp_t	one;

	if (ctx == NULL) {
		return (-1);
	}
	tls_mp_set_u32(&one, 1);
	return (tls_mont_mul(ctx, r, a, &one));
}

int
tls_mont_exp(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *base,
    const tls_mp_t *exp)
{
	tls_mp_t	acc;
	int		bits, i;

	if (ctx == NULL || r == NULL || base == NULL || exp == NULL) {
		return (-1);
	}
	if (base->used > ctx->limbs) {
		return (-1);
	}
	acc = ctx->one;
	bits = tls_mp_bitlen(exp);
	for (i = bits - 1; i >= 0; i--) {
		if (tls_mont_sqr(ctx, &acc, &acc) != 0) {
			tls_mp_wipe(&acc);
			return (-1);
		}
		if ((exp->limb[(size_t)i / 64] &
		    ((uint64_t)1 << (i % 64))) != 0) {
			if (tls_mont_mul(ctx, &acc, &acc, base) != 0) {
				tls_mp_wipe(&acc);
				return (-1);
			}
		}
	}
	*r = acc;
	tls_mp_wipe(&acc);
	return (0);
}

void
tls_mont_wipe(tls_mont_t *ctx)
{
	if (ctx != NULL) {
		memset(ctx, 0, sizeof(*ctx));
	}
}

/*
 * Invert a value that is already in the Montgomery domain: the input is
 * a*R and the result is a^-1*R, so that mont_mul of the two is one.  This
 * is not the same operation as tls_mod_inv, which takes and returns a
 * value in normal form; mixing the two silently produces a result that is
 * off by a factor of R and only shows up as a wrong point coordinate.
 */
int
tls_mont_inv(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a)
{
	tls_mp_t	exp, two;
	int		ret;

	if (ctx == NULL || r == NULL || a == NULL) {
		return (-1);
	}
	if (tls_mp_is_zero(a)) {
		return (-1);
	}
	tls_mp_set_u32(&two, 2);
	if (tls_mp_sub(&exp, &ctx->mod, &two) != 0) {
		tls_mp_wipe(&exp);
		return (-1);
	}
	ret = tls_mont_exp(ctx, r, a, &exp);
	tls_mp_wipe(&exp);
	return (ret);
}

int
tls_mod_add(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
    const tls_mp_t *b)
{
	tls_mp_t	sum;

	if (ctx == NULL || r == NULL || a == NULL || b == NULL) {
		return (-1);
	}
	if (a->used > ctx->limbs || b->used > ctx->limbs) {
		return (-1);
	}
	if (tls_mp_add(&sum, a, b) != 0) {
		return (-1);
	}
	mp_cond_sub(&sum, &ctx->mod);
	mp_cond_sub(&sum, &ctx->mod);
	*r = sum;
	return (0);
}

int
tls_mod_sub(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
    const tls_mp_t *b)
{
	tls_mp_t	tmp;

	if (ctx == NULL || r == NULL || a == NULL || b == NULL) {
		return (-1);
	}
	if (a->used > ctx->limbs || b->used > ctx->limbs) {
		return (-1);
	}
	if (tls_mp_cmp(a, b) >= 0) {
		if (tls_mp_sub(r, a, b) != 0) {
			return (-1);
		}
		return (0);
	}
	/* a - b + m, computed as (m - b) + a to stay below m. */
	if (tls_mp_sub(&tmp, &ctx->mod, b) != 0) {
		return (-1);
	}
	if (tls_mp_add(&tmp, &tmp, a) != 0) {
		return (-1);
	}
	mp_cond_sub(&tmp, &ctx->mod);
	*r = tmp;
	return (0);
}

int
tls_mod_mul(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
    const tls_mp_t *b)
{
	tls_mp_t	mont_a, mont_b, mont_r;

	if (ctx == NULL || r == NULL || a == NULL || b == NULL) {
		return (-1);
	}
	if (tls_mont_to(ctx, &mont_a, a) != 0 ||
	    tls_mont_to(ctx, &mont_b, b) != 0 ||
	    tls_mont_mul(ctx, &mont_r, &mont_a, &mont_b) != 0 ||
	    tls_mont_from(ctx, r, &mont_r) != 0) {
		return (-1);
	}
	tls_mp_wipe(&mont_a);
	tls_mp_wipe(&mont_b);
	tls_mp_wipe(&mont_r);
	return (0);
}

int
tls_mod_mul_u32(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a,
    uint32_t value)
{
	tls_mp_t	small;

	tls_mp_set_u32(&small, value);
	return (tls_mod_mul(ctx, r, a, &small));
}

/*
 * Modular inverse through Fermat: a^(m-2) mod m, which is correct when m
 * is prime.  Every modulus this module is used with (the NIST field
 * primes, the curve group orders and RSA moduli, where the inverse is not
 * taken) is prime, so no extended Euclid is needed.
 */
int
tls_mod_inv(tls_mont_t *ctx, tls_mp_t *r, const tls_mp_t *a)
{
	tls_mp_t	exp, two, mont_a, mont_r;
	int		ret;

	if (ctx == NULL || r == NULL || a == NULL) {
		return (-1);
	}
	if (tls_mp_is_zero(a)) {
		return (-1);
	}
	tls_mp_set_u32(&two, 2);
	if (tls_mp_sub(&exp, &ctx->mod, &two) != 0) {
		return (-1);
	}
	if (tls_mont_to(ctx, &mont_a, a) != 0 ||
	    tls_mont_exp(ctx, &mont_r, &mont_a, &exp) != 0 ||
	    tls_mont_from(ctx, r, &mont_r) != 0) {
		ret = -1;
	} else {
		ret = 0;
	}
	tls_mp_wipe(&exp);
	tls_mp_wipe(&mont_a);
	tls_mp_wipe(&mont_r);
	return (ret);
}
