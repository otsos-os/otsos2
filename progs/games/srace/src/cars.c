/* !DEFINES!

$define %type body as car frame and model dimensions
$define %type ring as four corners of a horizontal body section
$define %func local as function with args const struct body *,
	float, float, float
$define %func section as function with args const struct body *,
	float, float, float, float
$define %func skin as procedure with args struct view *, struct ring,
	struct ring, uint32_t
$define %func lid as procedure with args struct view *, struct ring, uint32_t
$define %func rear as procedure with args const struct body *, float,
	float, float, float, float, uint32_t
$define %func wheel as procedure with args const struct body *, int, int
$define %func lightbar as procedure with args const struct body *, float, int
$define %func details as procedure with args const struct body *, int, int, int
$define %func draw_car as procedure with args struct view *, struct point,
	int, float, int, int

*/

/* !SPACE!

$space %internal body, ring, race_cars, local, section, skin, lid
$space %internal rear, rim, wheel, lightbar, details, draw_car

*/

/*
 * BSD 2-Clause License
 *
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

#include "view.h"

const struct car race_cars[MODELS] = {
	{ "Kite S", "Roadster", 0xffff5065U, 0xffffeed6U,
	    61, 14, 10.5f, 1.86f, 1.32f, 4.15f, 0.63f, 3 },
	{ "Manta GT", "Sport", 0xffffbc39U, 0xff30223fU,
	    74, 11, 8.7f, 2.04f, 1.16f, 4.64f, 0.54f, 2 },
	{ "Brink 4", "Utility", 0xff49cdf2U, 0xff162c52U,
	    55, 12, 7.9f, 2.10f, 1.78f, 4.48f, 0.86f, 4 }
};

struct body {
	struct point		base;
	const struct car	*car;
	struct view		*view;
	float			sine, cosine;
};

struct ring {
	struct point	bl, br, fr, fl;
};

static struct point
local(const struct body *b, float x, float y, float z)
{
	x *= b->car->width * 0.5f;
	y *= b->car->height;
	z *= b->car->length * 0.5f;
	return (offset(b->base, x * b->cosine + z * b->sine, y,
	    z * b->cosine - x * b->sine));
}

static struct ring
section(const struct body *b, float width, float y, float back, float front)
{
	struct ring	r;

	r.bl = local(b, -width, y, back);
	r.br = local(b, width, y, back);
	r.fr = local(b, width, y, front);
	r.fl = local(b, -width, y, front);
	return (r);
}

static void
skin(struct view *v, struct ring a, struct ring b, uint32_t color)
{
	quad(v, a.bl, a.br, b.br, b.bl, color, 0.82f);
	quad(v, a.br, a.fr, b.fr, b.br, color, 0.97f);
	quad(v, a.fl, a.bl, b.bl, b.fl, color, 0.62f);
	quad(v, a.fr, a.fl, b.fl, b.fr, color, 0.7f);
}

static void
lid(struct view *v, struct ring r, uint32_t color)
{
	quad(v, r.bl, r.br, r.fr, r.fl, color, 1.10f);
}

static void
rear(const struct body *b, float x0, float x1, float y0, float y1, float z,
    uint32_t color)
{
	quad(b->view, local(b, x0, y0, z), local(b, x1, y0, z),
	    local(b, x1, y1, z), local(b, x0, y1, z), color, 1);
}

static const float rim[9][2] = {
	{ 0, 1 }, { 0.71f, 0.71f }, { 1, 0 }, { 0.71f, -0.71f },
	{ 0, -1 }, { -0.71f, -0.71f }, { -1, 0 }, { -0.71f, 0.71f },
	{ 0, 1 }
};

static void
wheel(const struct body *b, int side, int axle)
{
	struct point	a, c, d, e, center;
	float		x, y, z, ry, rz, hub;
	int		i;

	x = side * 1.03f;
	z = axle * 0.65f;
	ry = 0.34f / b->car->height;
	rz = 0.68f / b->car->length;
	center = local(b, x, ry, z);
	for (i = 0; i < 8; i++) {
		y = (1 + rim[i][1]) * ry;
		a = local(b, x, y, z + rim[i][0] * rz);
		c = local(b, side * 0.74f, y, z + rim[i][0] * rz);
		y = (1 + rim[i + 1][1]) * ry;
		d = local(b, side * 0.74f, y, z + rim[i + 1][0] * rz);
		e = local(b, x, y, z + rim[i + 1][0] * rz);
		quad(b->view, a, c, d, e, 0xff171523U, 1);
		triangle(b->view, a, e, center, 0xff201e30U, 1);
	}
	hub = side * 1.04f;
	quad(b->view, local(b, hub, ry * 1.66f, z),
	    local(b, hub, ry, z + rz * 0.66f),
	    local(b, hub, ry * 0.34f, z),
	    local(b, hub, ry, z - rz * 0.66f), 0xffa9a5b7U, 1);
}

static void
lightbar(const struct body *b, float cabin, int siren)
{
	struct ring	base, top;
	struct view	*v;
	uint32_t	left, right;
	float		z0, z1;

	v = b->view;
	z0 = 0.08f - cabin * 0.45f;
	z1 = z0 + 0.16f;
	left = siren ? 0xffff233dU : 0xff4a1020U;
	right = siren ? 0xff10234aU : 0xff2b8effU;
	base = section(b, 0.56f, 1.01f, z0, z1);
	top = section(b, 0.54f, 1.13f, z0 + 0.01f, z1 - 0.01f);
	skin(v, base, top, 0xff1b2234U);
	quad(v, local(b, -0.54f, 1.13f, z0), local(b, -0.05f, 1.13f, z0),
	    local(b, -0.05f, 1.13f, z1), local(b, -0.54f, 1.13f, z1),
	    left, 1.45f);
	quad(v, local(b, 0.05f, 1.13f, z0), local(b, 0.54f, 1.13f, z0),
	    local(b, 0.54f, 1.13f, z1), local(b, 0.05f, 1.13f, z1),
	    right, 1.45f);
	rear(b, -0.54f, -0.05f, 1.02f, 1.13f, z0, left);
	rear(b, 0.05f, 0.54f, 1.02f, 1.13f, z0, right);
}

static void
details(const struct body *b, int model, int boost, int style)
{
	struct view	*v;
	float		x;
	int		s;

	v = b->view;
	rear(b, -0.95f, 0.95f, 0.30f, 0.52f, -1.01f, 0xff261a34U);
	rear(b, -0.16f, 0.16f, 0.24f, 0.35f, -1.03f, 0xffede3daU);
	for (s = -1; s <= 1; s += 2) {
		rear(b, s * 0.37f, s * 0.9f, 0.36f, 0.48f, -1.025f,
		    0xffff2748U);
		rear(b, s * 0.51f, s * 0.86f, 0.41f, 0.46f, -1.04f,
		    0xffffc3a1U);
		rear(b, s * 0.48f, s * 0.72f, 0.15f, 0.25f, -1.02f,
		    0xff101426U);
		if (boost && style == CAR_PLAYER) {
			x = s * 0.59f;
			quad(v, local(b, x - 0.13f, 0.21f, -1.03f),
			    local(b, x + 0.13f, 0.21f, -1.03f),
			    local(b, x + 0.04f, 0.17f, -1.48f),
			    local(b, x - 0.04f, 0.17f, -1.48f),
			    0xff47dcffU, 1.3f);
		}
		if (model == 1 && style != CAR_POLICE) {
			rear(b, s * 0.50f, s * 0.57f, 0.57f, 0.74f,
			    -0.91f, 0xff1a233aU);
		}
	}
	if (style == CAR_POLICE) {
		rear(b, -0.78f, 0.78f, 0.18f, 0.29f, -1.04f, 0xff3b4661U);
	} else if (model == 1) {
		lid(v, section(b, 1.04f, 0.74f, -1.02f, -0.84f),
		    b->car->trim);
	} else if (model == 2) {
		rear(b, -0.6f, 0.6f, 0.58f, 0.63f, -0.94f, b->car->trim);
	}
}

void
draw_car(struct view *v, struct point base, int model, float turn, int fx,
    int style)
{
	struct ring	under, skirt, deck, glass, roof;
	struct body	b;
	const struct car *car;
	uint32_t	paint, roof_paint, stripe;
	float		cabin;
	int		side;

	car = &race_cars[model];
	b.view = v;
	b.base = base;
	b.car = car;
	b.sine = 2 * turn / (1 + turn * turn);
	b.cosine = (1 - turn * turn) / (1 + turn * turn);
	if (style == CAR_POLICE) {
		paint = 0xff141b2eU;
		roof_paint = 0xfff2f6ffU;
		stripe = 0xff2b8effU;
	} else if (style == CAR_PLAYER) {
		paint = car->paint;
		roof_paint = paint;
		stripe = car->trim;
	} else {
		paint = 0xff9f98c6U;
		roof_paint = paint;
		stripe = car->trim;
	}
	cabin = car->cabin;
	lid(v, section(&b, 1.10f, 0.035f, -1.04f, 1.04f), 0xff15162aU);
	under = section(&b, 0.91f, 0.11f, -0.96f, 0.96f);
	skirt = section(&b, 1, 0.25f, -1, 1);
	deck = section(&b, 0.94f, 0.57f, -0.94f, 0.97f);
	skin(v, under, skirt, 0xff242136U);
	skin(v, skirt, deck, paint);
	lid(v, deck, style == CAR_POLICE ? roof_paint : paint);
	glass = section(&b, 0.86f, 0.57f, -cabin, 0.62f);
	roof = section(&b, 0.70f, 1, 0.24f - cabin, 0.22f);
	skin(v, glass, roof, 0xff26304fU);
	lid(v, roof, roof_paint);
	if (style == CAR_POLICE && base.z < 95) {
		lightbar(&b, cabin, fx);
	}
	if (base.z > 46) {
		return;
	}
	if (style != CAR_POLICE) {
		lid(v, section(&b, 0.15f, 1.01f, 0.24f - cabin, 0.22f),
		    stripe);
	}
	details(&b, model, fx, style);
	if (base.z < 25) {
		for (side = -1; side <= 1; side += 2) {
			wheel(&b, side, -1);
			wheel(&b, side, 1);
		}
	}
}
