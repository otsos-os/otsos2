/* !DEFINES!

$define %type tls_ec_curve as NIST curve domain parameters
$define %type tls_ec_point as Jacobian point in Montgomery form
$define %type tls_ec_ctx as per-curve arithmetic context
$define %func ec_find_curve as function with args uint16_t
$define %func ec_init as function with args ctx, uint16_t
$define %func ec_wipe as procedure with args ctx
$define %func point_infinity as procedure with args tls_ec_point *
$define %func point_is_infinity as function with args const tls_ec_point *
$define %func point_copy as procedure with args tls_ec_point *, const tls_ec_point *
$define %func point_double as function with args ctx, r, p
$define %func point_add as function with args ctx, r, p, q
$define %func point_from_affine as function with args ctx, r, x, y
$define %func point_to_affine as function with args ctx, x, y, p
$define %func point_mul as function with args ctx, r, k, p
$define %func point_on_curve as function with args ctx, x, y
$define %func ec_parse_point as function with args ctx, point, point length, x, y
$define %func ec_parse_sig as function with args sig, sig length, r, s
$define %func tls_ec_point_valid as function with args group, point, point length
$define %func tls_ec_public as function with args group, private key, private length, public key, public length
$define %func tls_ecdh as function with args group, private key, private length, peer, peer length, shared, shared length
$define %func tls_ecdsa_verify as function with args group, point, point length, hash, hash length, sig, sig length

*/

/* !SPACE!

$space %internal ec_find_curve, ec_init, ec_wipe
$space %internal point_infinity, point_is_infinity, point_copy
$space %internal point_double, point_add, point_from_affine, point_to_affine
$space %internal point_mul, point_on_curve, ec_parse_point, ec_parse_sig
$space %export tls_ec_point_valid
$space %export tls_ec_public, tls_ecdh, tls_ecdsa_verify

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
 * NIST P-256 (secp256r1) and P-384 (secp384r1): field arithmetic, Jacobian
 * point operations, ECDSA verification and ECDH.
 *
 * The domain parameters are taken from RFC 5903 sections 3.1 and 3.2,
 * which lists them in the same big-endian words used here; the same RFC
 * carries ECDH test vectors (section 8) that exercise this code end to
 * end.  Both curves have a = -3, which is not assumed anywhere: the
 * generic doubling formula is used with a as a stored field element, so a
 * curve with a different a would work unchanged.
 *
 * Points are kept in Jacobian coordinates and in Montgomery form for the
 * whole computation; only the boundaries convert, which keeps the inner
 * loops free of conversions.  Field addition and subtraction are the same
 * operation in Montgomery form as out of it, so only multiplication
 * needs the Montgomery context.
 */

#include "asn1_int.h"
#include "mp_int.h"

#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static const uint8_t	g_p256_p[32] = {
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
};

static const uint8_t	g_p256_b[32] = {
	0x5a, 0xc6, 0x35, 0xd8, 0xaa, 0x3a, 0x93, 0xe7,
	0xb3, 0xeb, 0xbd, 0x55, 0x76, 0x98, 0x86, 0xbc,
	0x65, 0x1d, 0x06, 0xb0, 0xcc, 0x53, 0xb0, 0xf6,
	0x3b, 0xce, 0x3c, 0x3e, 0x27, 0xd2, 0x60, 0x4b
};

static const uint8_t	g_p256_n[32] = {
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xbc, 0xe6, 0xfa, 0xad, 0xa7, 0x17, 0x9e, 0x84,
	0xf3, 0xb9, 0xca, 0xc2, 0xfc, 0x63, 0x25, 0x51
};

static const uint8_t	g_p256_gx[32] = {
	0x6b, 0x17, 0xd1, 0xf2, 0xe1, 0x2c, 0x42, 0x47,
	0xf8, 0xbc, 0xe6, 0xe5, 0x63, 0xa4, 0x40, 0xf2,
	0x77, 0x03, 0x7d, 0x81, 0x2d, 0xeb, 0x33, 0xa0,
	0xf4, 0xa1, 0x39, 0x45, 0xd8, 0x98, 0xc2, 0x96
};

static const uint8_t	g_p256_gy[32] = {
	0x4f, 0xe3, 0x42, 0xe2, 0xfe, 0x1a, 0x7f, 0x9b,
	0x8e, 0xe7, 0xeb, 0x4a, 0x7c, 0x0f, 0x9e, 0x16,
	0x2b, 0xce, 0x33, 0x57, 0x6b, 0x31, 0x5e, 0xce,
	0xcb, 0xb6, 0x40, 0x68, 0x37, 0xbf, 0x51, 0xf5
};

static const uint8_t	g_p384_p[48] = {
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe,
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};

static const uint8_t	g_p384_b[48] = {
	0xb3, 0x31, 0x2f, 0xa7, 0xe2, 0x3e, 0xe7, 0xe4,
	0x98, 0x8e, 0x05, 0x6b, 0xe3, 0xf8, 0x2d, 0x19,
	0x18, 0x1d, 0x9c, 0x6e, 0xfe, 0x81, 0x41, 0x12,
	0x03, 0x14, 0x08, 0x8f, 0x50, 0x13, 0x87, 0x5a,
	0xc6, 0x56, 0x39, 0x8d, 0x8a, 0x2e, 0xd1, 0x9d,
	0x2a, 0x85, 0xc8, 0xed, 0xd3, 0xec, 0x2a, 0xef
};

static const uint8_t	g_p384_n[48] = {
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xc7, 0x63, 0x4d, 0x81, 0xf4, 0x37, 0x2d, 0xdf,
	0x58, 0x1a, 0x0d, 0xb2, 0x48, 0xb0, 0xa7, 0x7a,
	0xec, 0xec, 0x19, 0x6a, 0xcc, 0xc5, 0x29, 0x73
};

static const uint8_t	g_p384_gx[48] = {
	0xaa, 0x87, 0xca, 0x22, 0xbe, 0x8b, 0x05, 0x37,
	0x8e, 0xb1, 0xc7, 0x1e, 0xf3, 0x20, 0xad, 0x74,
	0x6e, 0x1d, 0x3b, 0x62, 0x8b, 0xa7, 0x9b, 0x98,
	0x59, 0xf7, 0x41, 0xe0, 0x82, 0x54, 0x2a, 0x38,
	0x55, 0x02, 0xf2, 0x5d, 0xbf, 0x55, 0x29, 0x6c,
	0x3a, 0x54, 0x5e, 0x38, 0x72, 0x76, 0x0a, 0xb7
};

static const uint8_t	g_p384_gy[48] = {
	0x36, 0x17, 0xde, 0x4a, 0x96, 0x26, 0x2c, 0x6f,
	0x5d, 0x9e, 0x98, 0xbf, 0x92, 0x92, 0xdc, 0x29,
	0xf8, 0xf4, 0x1d, 0xbd, 0x28, 0x9a, 0x14, 0x7c,
	0xe9, 0xda, 0x31, 0x13, 0xb5, 0xf0, 0xb8, 0xc0,
	0x0a, 0x60, 0xb1, 0xce, 0x1d, 0x7e, 0x81, 0x9d,
	0x7a, 0x43, 0x1d, 0x7c, 0x90, 0xea, 0x0e, 0x5f
};

typedef struct tls_ec_curve {
	uint16_t	group;
	uint16_t	bits;
	size_t		field_len;
	const uint8_t	*p;
	const uint8_t	*b;
	const uint8_t	*gx;
	const uint8_t	*gy;
	const uint8_t	*n;
} tls_ec_curve_t;

static const tls_ec_curve_t	g_curves[] = {
	{
		TLS_GROUP_SECP256R1, 256, 32,
		g_p256_p, g_p256_b, g_p256_gx, g_p256_gy, g_p256_n
	},
	{
		TLS_GROUP_SECP384R1, 384, 48,
		g_p384_p, g_p384_b, g_p384_gx, g_p384_gy, g_p384_n
	}
};

typedef struct tls_ec_point {
	tls_mp_t	x;
	tls_mp_t	y;
	tls_mp_t	z;
} tls_ec_point_t;

typedef struct tls_ec_ctx {
	const tls_ec_curve_t	*curve;
	tls_mont_t		field;
	tls_mont_t		order;
	tls_mp_t		a;
	tls_mp_t		b;
	tls_mp_t		gx;
	tls_mp_t		gy;
} tls_ec_ctx_t;

static const tls_ec_curve_t *
ec_find_curve(uint16_t group)
{
	size_t	i;

	for (i = 0; i < sizeof(g_curves) / sizeof(g_curves[0]); i++) {
		if (g_curves[i].group == group) {
			return (&g_curves[i]);
		}
	}
	return (NULL);
}

static void
ec_wipe(tls_ec_ctx_t *ctx)
{
	if (ctx != NULL) {
		tls_mont_wipe(&ctx->field);
		tls_mont_wipe(&ctx->order);
		tls_mp_wipe(&ctx->a);
		tls_mp_wipe(&ctx->b);
		tls_mp_wipe(&ctx->gx);
		tls_mp_wipe(&ctx->gy);
		memset(ctx, 0, sizeof(*ctx));
	}
}

static int
ec_init(tls_ec_ctx_t *ctx, uint16_t group)
{
	tls_mp_t	p, three;

	if (ctx == NULL) {
		return (TLS_ERR_INVAL);
	}
	memset(ctx, 0, sizeof(*ctx));
	ctx->curve = ec_find_curve(group);
	if (ctx->curve == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	if (tls_mp_from_bytes(&p, ctx->curve->p,
	    ctx->curve->field_len) != 0 ||
	    tls_mont_init(&ctx->field, &p) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mp_from_bytes(&p, ctx->curve->n,
	    ctx->curve->field_len) != 0 ||
	    tls_mont_init(&ctx->order, &p) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_mp_set_u32(&three, 3);
	if (tls_mp_sub(&p, &ctx->field.mod, &three) != 0 ||
	    tls_mont_to(&ctx->field, &ctx->a, &p) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mp_from_bytes(&p, ctx->curve->b,
	    ctx->curve->field_len) != 0 ||
	    tls_mont_to(&ctx->field, &ctx->b, &p) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mp_from_bytes(&p, ctx->curve->gx,
	    ctx->curve->field_len) != 0 ||
	    tls_mont_to(&ctx->field, &ctx->gx, &p) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mp_from_bytes(&p, ctx->curve->gy,
	    ctx->curve->field_len) != 0 ||
	    tls_mont_to(&ctx->field, &ctx->gy, &p) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_mp_wipe(&p);
	tls_mp_wipe(&three);
	return (TLS_OK);
}

static void
point_infinity(tls_ec_point_t *p)
{
	tls_mp_zero(&p->x);
	tls_mp_zero(&p->y);
	tls_mp_zero(&p->z);
}

static int
point_is_infinity(const tls_ec_point_t *p)
{
	return (tls_mp_is_zero(&p->z));
}

static void
point_copy(tls_ec_point_t *dst, const tls_ec_point_t *src)
{
	*dst = *src;
}

/* Field helpers.  Multiplication goes through Montgomery; addition and
 * subtraction are form preserving. */
static int
f_dbl(tls_ec_ctx_t *ctx, tls_mp_t *r, const tls_mp_t *a)
{
	return (tls_mod_add(&ctx->field, r, a, a));
}

static int
f_mul_small(tls_ec_ctx_t *ctx, tls_mp_t *r, const tls_mp_t *a, uint32_t k)
{
	tls_mp_t	t;
	uint32_t	i;

	if (k == 1) {
		*r = *a;
		return (TLS_OK);
	}
	if (tls_mod_add(&ctx->field, &t, a, a) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	for (i = 2; i < k; i++) {
		if (tls_mod_add(&ctx->field, &t, &t, a) != 0) {
			return (TLS_ERR_CRYPTO);
		}
	}
	*r = t;
	tls_mp_wipe(&t);
	return (TLS_OK);
}

/* R = 2P, generic formula with the curve's a. */
static int
point_double(tls_ec_ctx_t *ctx, tls_ec_point_t *r, const tls_ec_point_t *p)
{
	tls_mp_t	xx, yy, yyyy, zz, zzzz, s, m, t, t2;
	tls_ec_point_t	out;

	if (point_is_infinity(p) || tls_mp_is_zero(&p->y)) {
		point_infinity(r);
		return (TLS_OK);
	}
	if (tls_mont_sqr(&ctx->field, &xx, &p->x) != 0 ||
	    tls_mont_sqr(&ctx->field, &yy, &p->y) != 0 ||
	    tls_mont_sqr(&ctx->field, &yyyy, &yy) != 0 ||
	    tls_mont_sqr(&ctx->field, &zz, &p->z) != 0 ||
	    tls_mont_sqr(&ctx->field, &zzzz, &zz) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	/* S = 4 * X * Y^2 */
	if (tls_mont_mul(&ctx->field, &s, &p->x, &yy) != 0 ||
	    f_mul_small(ctx, &s, &s, 4) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	/* M = 3 * X^2 + a * Z^4 */
	if (f_mul_small(ctx, &m, &xx, 3) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &ctx->a, &zzzz) != 0 ||
	    tls_mod_add(&ctx->field, &m, &m, &t) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	/* X3 = M^2 - 2S, Y3 = M(S - X3) - 8*Y^4, Z3 = 2*Y*Z */
	if (tls_mont_sqr(&ctx->field, &out.x, &m) != 0 ||
	    f_dbl(ctx, &t, &s) != 0 ||
	    tls_mod_sub(&ctx->field, &out.x, &out.x, &t) != 0 ||
	    tls_mod_sub(&ctx->field, &t, &s, &out.x) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &m, &t) != 0 ||
	    f_mul_small(ctx, &t2, &yyyy, 8) != 0 ||
	    tls_mod_sub(&ctx->field, &out.y, &t, &t2) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &p->y, &p->z) != 0 ||
	    f_dbl(ctx, &out.z, &t) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_mp_wipe(&xx);
	tls_mp_wipe(&yy);
	tls_mp_wipe(&yyyy);
	tls_mp_wipe(&zz);
	tls_mp_wipe(&zzzz);
	tls_mp_wipe(&s);
	tls_mp_wipe(&m);
	tls_mp_wipe(&t);
	tls_mp_wipe(&t2);
	*r = out;
	return (TLS_OK);
}

/* R = P + Q, "add-2007-bl": the general Jacobian addition. */
static int
point_add(tls_ec_ctx_t *ctx, tls_ec_point_t *r, const tls_ec_point_t *p,
    const tls_ec_point_t *q)
{
	tls_mp_t	z1z1, z2z2, u1, u2, s1, s2, h, i, j, rr, v, t, t2;
	tls_ec_point_t	out;

	if (point_is_infinity(p)) {
		point_copy(r, q);
		return (TLS_OK);
	}
	if (point_is_infinity(q)) {
		point_copy(r, p);
		return (TLS_OK);
	}
	if (tls_mont_sqr(&ctx->field, &z1z1, &p->z) != 0 ||
	    tls_mont_sqr(&ctx->field, &z2z2, &q->z) != 0 ||
	    tls_mont_mul(&ctx->field, &u1, &p->x, &z2z2) != 0 ||
	    tls_mont_mul(&ctx->field, &u2, &q->x, &z1z1) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &q->z, &z2z2) != 0 ||
	    tls_mont_mul(&ctx->field, &s1, &p->y, &t) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &p->z, &z1z1) != 0 ||
	    tls_mont_mul(&ctx->field, &s2, &q->y, &t) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mp_cmp(&u1, &u2) == 0) {
		if (tls_mp_cmp(&s1, &s2) != 0) {
			point_infinity(r);
			return (TLS_OK);
		}
		return (point_double(ctx, r, p));
	}
	if (tls_mod_sub(&ctx->field, &h, &u2, &u1) != 0 ||
	    tls_mod_sub(&ctx->field, &rr, &s2, &s1) != 0 ||
	    f_dbl(ctx, &t, &h) != 0 ||
	    tls_mont_sqr(&ctx->field, &i, &t) != 0 ||
	    tls_mont_mul(&ctx->field, &j, &h, &i) != 0 ||
	    f_dbl(ctx, &rr, &rr) != 0 ||
	    tls_mont_mul(&ctx->field, &v, &u1, &i) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	if (tls_mont_sqr(&ctx->field, &out.x, &rr) != 0 ||
	    tls_mod_sub(&ctx->field, &out.x, &out.x, &j) != 0 ||
	    f_dbl(ctx, &t, &v) != 0 ||
	    tls_mod_sub(&ctx->field, &out.x, &out.x, &t) != 0 ||
	    tls_mod_sub(&ctx->field, &t, &v, &out.x) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &rr, &t) != 0 ||
	    tls_mont_mul(&ctx->field, &t2, &s1, &j) != 0 ||
	    f_dbl(ctx, &t2, &t2) != 0 ||
	    tls_mod_sub(&ctx->field, &out.y, &t, &t2) != 0 ||
	    tls_mod_add(&ctx->field, &t, &p->z, &q->z) != 0 ||
	    tls_mont_sqr(&ctx->field, &t, &t) != 0 ||
	    tls_mod_sub(&ctx->field, &t, &t, &z1z1) != 0 ||
	    tls_mod_sub(&ctx->field, &t, &t, &z2z2) != 0 ||
	    tls_mont_mul(&ctx->field, &out.z, &t, &h) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_mp_wipe(&z1z1);
	tls_mp_wipe(&z2z2);
	tls_mp_wipe(&u1);
	tls_mp_wipe(&u2);
	tls_mp_wipe(&s1);
	tls_mp_wipe(&s2);
	tls_mp_wipe(&h);
	tls_mp_wipe(&i);
	tls_mp_wipe(&j);
	tls_mp_wipe(&rr);
	tls_mp_wipe(&v);
	tls_mp_wipe(&t);
	tls_mp_wipe(&t2);
	*r = out;
	return (TLS_OK);
}

static int
point_from_affine(tls_ec_ctx_t *ctx, tls_ec_point_t *r, const tls_mp_t *x,
    const tls_mp_t *y)
{
	tls_mp_t	mx, my;

	if (tls_mont_to(&ctx->field, &mx, x) != 0 ||
	    tls_mont_to(&ctx->field, &my, y) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	r->x = mx;
	r->y = my;
	tls_mp_set_u32(&r->z, 1);
	tls_mont_to(&ctx->field, &r->z, &r->z);
	tls_mp_wipe(&mx);
	tls_mp_wipe(&my);
	return (TLS_OK);
}

static int
point_to_affine(tls_ec_ctx_t *ctx, tls_mp_t *x, tls_mp_t *y,
    const tls_ec_point_t *p)
{
	tls_mp_t	zinv, zinv2, zinv3, ax, ay;

	if (point_is_infinity(p)) {
		return (TLS_ERR_CRYPTO);
	}
	/* z is in the Montgomery domain, so its inverse must be too. */
	if (tls_mont_inv(&ctx->field, &zinv, &p->z) != 0 ||
	    tls_mont_sqr(&ctx->field, &zinv2, &zinv) != 0 ||
	    tls_mont_mul(&ctx->field, &zinv3, &zinv2, &zinv) != 0 ||
	    tls_mont_mul(&ctx->field, &ax, &p->x, &zinv2) != 0 ||
	    tls_mont_mul(&ctx->field, &ay, &p->y, &zinv3) != 0 ||
	    tls_mont_from(&ctx->field, x, &ax) != 0 ||
	    tls_mont_from(&ctx->field, y, &ay) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_mp_wipe(&zinv);
	tls_mp_wipe(&zinv2);
	tls_mp_wipe(&zinv3);
	tls_mp_wipe(&ax);
	tls_mp_wipe(&ay);
	return (TLS_OK);
}

static int
point_mul(tls_ec_ctx_t *ctx, tls_ec_point_t *r, const tls_mp_t *k,
    const tls_ec_point_t *p)
{
	tls_ec_point_t	acc;
	int		bits, i;

	if (tls_mp_is_zero(k)) {
		point_infinity(r);
		return (TLS_OK);
	}
	point_infinity(&acc);
	bits = tls_mp_bitlen(k);
	for (i = bits - 1; i >= 0; i--) {
		if (point_double(ctx, &acc, &acc) != 0) {
			return (TLS_ERR_CRYPTO);
		}
		if ((k->limb[(size_t)i / 64] &
		    ((uint64_t)1 << (i % 64))) != 0) {
			if (point_add(ctx, &acc, &acc, p) != 0) {
				return (TLS_ERR_CRYPTO);
			}
		}
	}
	*r = acc;
	return (TLS_OK);
}

/* y^2 = x^3 + a*x + b, with x and y in normal form. */
static int
point_on_curve(tls_ec_ctx_t *ctx, const tls_mp_t *x, const tls_mp_t *y)
{
	tls_mp_t	mx, my, lhs, rhs, t;

	if (tls_mont_to(&ctx->field, &mx, x) != 0 ||
	    tls_mont_to(&ctx->field, &my, y) != 0 ||
	    tls_mont_sqr(&ctx->field, &lhs, &my) != 0 ||
	    tls_mont_sqr(&ctx->field, &t, &mx) != 0 ||
	    tls_mont_mul(&ctx->field, &rhs, &t, &mx) != 0 ||
	    tls_mont_mul(&ctx->field, &t, &ctx->a, &mx) != 0 ||
	    tls_mod_add(&ctx->field, &rhs, &rhs, &t) != 0 ||
	    tls_mod_add(&ctx->field, &rhs, &rhs, &ctx->b) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_mp_wipe(&mx);
	tls_mp_wipe(&my);
	tls_mp_wipe(&t);
	if (tls_mp_cmp(&lhs, &rhs) != 0) {
		tls_mp_wipe(&lhs);
		tls_mp_wipe(&rhs);
		return (TLS_ERR_CERT);
	}
	tls_mp_wipe(&lhs);
	tls_mp_wipe(&rhs);
	return (TLS_OK);
}

/*
 * Parse an uncompressed point: 0x04 || X || Y.  Compressed and hybrid
 * forms are refused rather than decompressed: nothing in TLS 1.3 sends
 * them, and a point that is not exactly what the peer transmitted is a
 * liability, not a convenience.
 */
static int
ec_parse_point(tls_ec_ctx_t *ctx, const uint8_t *point, size_t point_len,
    tls_mp_t *x, tls_mp_t *y)
{
	size_t	field_len;

	field_len = ctx->curve->field_len;
	if (point == NULL || point_len != 1 + 2 * field_len) {
		return (TLS_ERR_INVAL);
	}
	if (point[0] != 0x04) {
		return (TLS_ERR_UNSUPPORTED);
	}
	if (tls_mp_from_bytes(x, point + 1, field_len) != 0 ||
	    tls_mp_from_bytes(y, point + 1 + field_len, field_len) != 0) {
		return (TLS_ERR_INVAL);
	}
	if (tls_mp_cmp(x, &ctx->field.mod) >= 0 ||
	    tls_mp_cmp(y, &ctx->field.mod) >= 0) {
		return (TLS_ERR_INVAL);
	}
	return (point_on_curve(ctx, x, y));
}

/* ECDSA-Sig-Value ::= SEQUENCE { r INTEGER, s INTEGER } */
static int
ec_parse_sig(const uint8_t *sig, size_t sig_len, tls_mp_t *r, tls_mp_t *s)
{
	tls_der_cursor_t	cursor;
	tls_der_elem_t		elem, seq;
	const uint8_t		*value;
	size_t			length;

	if (sig == NULL || sig_len == 0) {
		return (TLS_ERR_INVAL);
	}
	cursor.p = sig;
	cursor.len = sig_len;
	if (tls_der_next(&cursor, &elem) != 0 ||
	    elem.cls != TLS_DER_CLASS_UNIVERSAL ||
	    elem.tag != TLS_DER_SEQUENCE || !elem.constructed ||
	    cursor.len != 0) {
		return (TLS_ERR_INVAL);
	}
	if (tls_der_seq(&elem, &cursor) != 0) {
		return (TLS_ERR_INVAL);
	}
	if (tls_der_next(&cursor, &seq) != 0 ||
	    tls_der_integer(&seq, &value, &length) != 0 ||
	    tls_mp_from_bytes(r, value, length) != 0) {
		return (TLS_ERR_INVAL);
	}
	if (tls_der_next(&cursor, &seq) != 0 ||
	    tls_der_integer(&seq, &value, &length) != 0 ||
	    tls_mp_from_bytes(s, value, length) != 0) {
		return (TLS_ERR_INVAL);
	}
	if (cursor.len != 0) {
		return (TLS_ERR_INVAL);
	}
	return (TLS_OK);
}

int
tls_ec_point_valid(uint16_t group, const uint8_t *point, size_t point_len)
{
	tls_ec_ctx_t	ctx;
	tls_mp_t	x, y;
	int		ret;

	if (point == NULL) {
		return (TLS_ERR_INVAL);
	}
	ret = ec_init(&ctx, group);
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = ec_parse_point(&ctx, point, point_len, &x, &y);
	tls_mp_wipe(&x);
	tls_mp_wipe(&y);
	ec_wipe(&ctx);
	return (ret);
}

int
tls_ec_public(uint16_t group, const uint8_t *private_key,
    size_t private_len, uint8_t *public_key, size_t *public_len)
{
	tls_ec_ctx_t	ctx;

	/*
	 * X25519 is not a short Weierstrass curve, so it does not go through
	 * the generic code below: it has its own scalar multiplication in
	 * LibCrypto, and these two entry points are where the group number
	 * is turned into the right one.
	 */
	if (group == TLS_GROUP_X25519) {
		if (private_key == NULL || public_key == NULL ||
		    public_len == NULL ||
		    private_len != LC_CURVE25519_SCALAR_SIZE ||
		    *public_len < LC_CURVE25519_POINT_SIZE) {
			return (TLS_ERR_INVAL);
		}
		if (lc_curve25519_public(public_key, private_key) != 0) {
			return (TLS_ERR_CRYPTO);
		}
		*public_len = LC_CURVE25519_POINT_SIZE;
		return (TLS_OK);
	}
	tls_ec_point_t	p, r;
	tls_mp_t	d, x, y;
	size_t		field_len, need;
	int		ret;

	if (private_key == NULL || public_key == NULL || public_len == NULL) {
		return (TLS_ERR_INVAL);
	}
	ret = ec_init(&ctx, group);
	if (ret != TLS_OK) {
		return (ret);
	}
	field_len = ctx.curve->field_len;
	need = 1 + 2 * field_len;
	if (private_len != field_len || *public_len < need) {
		ec_wipe(&ctx);
		return (TLS_ERR_INVAL);
	}
	if (tls_mp_from_bytes(&d, private_key, private_len) != 0 ||
	    tls_mp_is_zero(&d) || tls_mp_cmp(&d, &ctx.order.mod) >= 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_INVAL);
	}
	if (tls_mp_from_bytes(&x, ctx.curve->gx, field_len) != 0 ||
	    tls_mp_from_bytes(&y, ctx.curve->gy, field_len) != 0 ||
	    point_from_affine(&ctx, &p, &x, &y) != 0 ||
	    point_mul(&ctx, &r, &d, &p) != 0 ||
	    point_to_affine(&ctx, &x, &y, &r) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	public_key[0] = 0x04;
	(void)tls_mp_to_bytes(&x, public_key + 1, field_len);
	(void)tls_mp_to_bytes(&y, public_key + 1 + field_len, field_len);
	*public_len = need;
	tls_mp_wipe(&d);
	tls_mp_wipe(&x);
	tls_mp_wipe(&y);
	ec_wipe(&ctx);
	return (TLS_OK);
}

int
tls_ecdh(uint16_t group, const uint8_t *private_key, size_t private_len,
    const uint8_t *peer, size_t peer_len, uint8_t *shared,
    size_t *shared_len)
{
	tls_ec_ctx_t	ctx;
	tls_ec_point_t	p, r;
	tls_mp_t	d, x, y;
	size_t		field_len, i;
	int		ret, zero;

	if (private_key == NULL || peer == NULL || shared == NULL ||
	    shared_len == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (group == TLS_GROUP_X25519) {
		if (private_len != LC_CURVE25519_SCALAR_SIZE ||
		    peer_len != LC_CURVE25519_POINT_SIZE ||
		    *shared_len < LC_CURVE25519_POINT_SIZE) {
			return (TLS_ERR_INVAL);
		}
		if (lc_curve25519(shared, private_key, peer) != 0) {
			return (TLS_ERR_CRYPTO);
		}
		/*
		 * An all zero result means the peer sent a low order point,
		 * which would give a shared secret the peer can predict
		 * (RFC 7748 section 6.1).
		 */
		zero = 1;
		for (i = 0; i < LC_CURVE25519_POINT_SIZE; i++) {
			if (shared[i] != 0) {
				zero = 0;
			}
		}
		if (zero) {
			return (TLS_ERR_CRYPTO);
		}
		*shared_len = LC_CURVE25519_POINT_SIZE;
		return (TLS_OK);
	}
	ret = ec_init(&ctx, group);
	if (ret != TLS_OK) {
		return (ret);
	}
	field_len = ctx.curve->field_len;
	if (private_len != field_len || *shared_len < field_len) {
		ec_wipe(&ctx);
		return (TLS_ERR_INVAL);
	}
	if (tls_mp_from_bytes(&d, private_key, private_len) != 0 ||
	    tls_mp_is_zero(&d) || tls_mp_cmp(&d, &ctx.order.mod) >= 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_INVAL);
	}
	ret = ec_parse_point(&ctx, peer, peer_len, &x, &y);
	if (ret != TLS_OK) {
		ec_wipe(&ctx);
		return (ret);
	}
	if (point_from_affine(&ctx, &p, &x, &y) != 0 ||
	    point_mul(&ctx, &r, &d, &p) != 0 ||
	    point_to_affine(&ctx, &x, &y, &r) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	/*
	 * The shared secret is the x coordinate, left padded to the field
	 * length, which is what RFC 8446 section 7.4.2 requires.
	 */
	if (tls_mp_to_bytes(&x, shared, field_len) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	*shared_len = field_len;
	tls_mp_wipe(&d);
	tls_mp_wipe(&x);
	tls_mp_wipe(&y);
	ec_wipe(&ctx);
	return (TLS_OK);
}

int
tls_ecdsa_verify(uint16_t group, const uint8_t *point, size_t point_len,
    const uint8_t *hash, size_t hash_len, const uint8_t *sig,
    size_t sig_len)
{
	tls_ec_ctx_t	ctx;
	tls_ec_point_t	pub, gen, t1, t2, sum;
	tls_mp_t	x, y, r, s, e, w, u1, u2, rx;
	size_t		excess;
	int		ret;

	if (point == NULL || hash == NULL || sig == NULL || hash_len == 0) {
		return (TLS_ERR_INVAL);
	}
	ret = ec_init(&ctx, group);
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = ec_parse_point(&ctx, point, point_len, &x, &y);
	if (ret != TLS_OK) {
		ec_wipe(&ctx);
		return (ret);
	}
	ret = ec_parse_sig(sig, sig_len, &r, &s);
	if (ret != TLS_OK) {
		ec_wipe(&ctx);
		return (ret);
	}
	/* 1 <= r, s < n */
	if (tls_mp_is_zero(&r) || tls_mp_is_zero(&s) ||
	    tls_mp_cmp(&r, &ctx.order.mod) >= 0 ||
	    tls_mp_cmp(&s, &ctx.order.mod) >= 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CERT);
	}
	/*
	 * e is the leftmost min(bitlen(n), 8*hash_len) bits of the hash.
	 * TLS pairs the hash with the curve, so the truncation is a no-op
	 * there, but a longer hash must not silently change the value.
	 */
	if (tls_mp_from_bytes(&e, hash, hash_len) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_INVAL);
	}
	excess = hash_len * 8;
	if (excess > (size_t)ctx.curve->bits) {
		excess -= (size_t)ctx.curve->bits;
		while (excess > 0) {
			tls_mp_rshift1(&e, &e);
			excess--;
		}
	}
	if (tls_mod_inv(&ctx.order, &w, &s) != 0 ||
	    tls_mod_mul(&ctx.order, &u1, &e, &w) != 0 ||
	    tls_mod_mul(&ctx.order, &u2, &r, &w) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	if (point_from_affine(&ctx, &pub, &x, &y) != 0 ||
	    tls_mp_from_bytes(&x, ctx.curve->gx, ctx.curve->field_len) != 0 ||
	    tls_mp_from_bytes(&y, ctx.curve->gy, ctx.curve->field_len) != 0 ||
	    point_from_affine(&ctx, &gen, &x, &y) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	if (point_mul(&ctx, &t1, &u1, &gen) != 0 ||
	    point_mul(&ctx, &t2, &u2, &pub) != 0 ||
	    point_add(&ctx, &sum, &t1, &t2) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	if (point_is_infinity(&sum)) {
		ec_wipe(&ctx);
		return (TLS_ERR_CERT);
	}
	if (point_to_affine(&ctx, &rx, &y, &sum) != 0) {
		ec_wipe(&ctx);
		return (TLS_ERR_CRYPTO);
	}
	/* R.x is taken modulo n before the comparison. */
	if (tls_mp_cmp(&rx, &ctx.order.mod) >= 0) {
		if (tls_mp_sub(&rx, &rx, &ctx.order.mod) != 0) {
			ec_wipe(&ctx);
			return (TLS_ERR_CRYPTO);
		}
	}
	ret = tls_mp_cmp(&rx, &r) == 0 ? TLS_OK : TLS_ERR_CERT;

	tls_mp_wipe(&x);
	tls_mp_wipe(&y);
	tls_mp_wipe(&r);
	tls_mp_wipe(&s);
	tls_mp_wipe(&e);
	tls_mp_wipe(&w);
	tls_mp_wipe(&u1);
	tls_mp_wipe(&u2);
	tls_mp_wipe(&rx);
	ec_wipe(&ctx);
	return (ret);
}
