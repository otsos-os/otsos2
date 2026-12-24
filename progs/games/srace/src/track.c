/* !DEFINES!

$define %type view as local coordinates of the visible highway
$define %func wave as function with args float, float
$define %func road_center as function with args float
$define %func road_height as function with args float
$define %func strip as procedure with args struct view *, struct point,
	struct point, float, float, float, uint32_t
$define %func rail as procedure with args struct view *, struct point,
	struct point, int, int
$define %func tower as procedure with args struct view *, struct point, int
$define %func palm as procedure with args struct view *, struct point, int
$define %func gate as procedure with args struct view *, struct point
$define %func draw_track as procedure with args struct view *

*/

/* !SPACE!

$space %internal wave, road_center, road_height, strip, rail, tower, palm
$space %internal gate, draw_track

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

#define SECTION		6
#define SECTIONS	(COURSE / SECTION)

static float
wave(float at, float period)
{
	float	t;

	t = at / period;
	t -= (int)t;
	if (t < 0) {
		t += 1;
	}
	t = t > 0.5f ? 2 - 2 * t : 2 * t;
	return (2 * t * t * (3 - 2 * t) - 1);
}

float
road_center(float at)
{
	return (13 * wave(at, 384) + 2.5f * wave(at + 48, 192) +
	    24 * wave(at + 180, COURSE));
}

float
road_height(float at)
{
	return (1.6f * wave(at + 64, 256) + 3 * wave(at, 768));
}

static void
strip(struct view *v, struct point a, struct point b, float x0, float x1,
    float h, uint32_t color)
{
	quad(v, offset(a, x0, h, 0), offset(a, x1, h, 0),
	    offset(b, x1, h, 0), offset(b, x0, h, 0), color, 1);
}

static void
rail(struct view *v, struct point a, struct point b, int side, int index)
{
	struct point	p, q;
	float		x;
	uint32_t	color;

	x = side * ROAD_HALF;
	color = index % 2 ? 0xfff97171U : 0xffffdfadU;
	strip(v, a, b, x - side * 0.2f, x + side * 0.5f, 0.01f, color);
	p = offset(a, x + side * 0.5f, 0, 0);
	q = offset(b, x + side * 0.5f, 0, 0);
	quad(v, p, q, offset(q, 0, 0.72f, 0), offset(p, 0, 0.72f, 0),
	    0xff414467U, 0.82f);
	quad(v, offset(p, 0, 0.72f, 0), offset(q, 0, 0.72f, 0),
	    offset(q, 0, 0.85f, 0), offset(p, 0, 0.85f, 0),
	    index % 4 ? 0xff71dbeaU : 0xfff9ce83U, 1);
	if (index % 2) {
		return;
	}
	quad(v, q, offset(q, side * 0.18f, 0, 0),
	    offset(q, side * 0.18f, 1.35f, 0), offset(q, 0, 1.35f, 0),
	    0xff222c4cU, 1);
	quad(v, offset(q, -0.16f, 1.35f, 0), offset(q, 0.16f, 1.35f, 0),
	    offset(q, 0.16f, 1.54f, 0), offset(q, -0.16f, 1.54f, 0),
	    0xffffedbaU, 1.2f);
}

static void
tower(struct view *v, struct point base, int index)
{
	struct point	p, q, a, b;
	float		h, x, y;
	uint32_t	windows;

	h = 7 + (index * 13 % 17);
	x = -13 - index % 8;
	p = offset(base, x, -1, 0);
	q = offset(p, 0, 0, 8);
	a = offset(p, 0, h, 0);
	b = offset(q, 0, h, 0);
	quad(v, p, q, b, a, 0xff4e476eU, 1);
	quad(v, p, a, offset(a, -8, 0, 0), offset(p, -8, 0, 0),
	    0xff302e56U, 1);
	windows = index % 4 ? 0xff68c2ceU : 0xffffbe72U;
	for (y = 4; y < h - 1; y += 3) {
		quad(v, offset(p, 0.04f, y, 0.6f), offset(q, 0.04f, y, -1),
		    offset(q, 0.04f, y + 0.4f, -1),
		    offset(p, 0.04f, y + 0.4f, 0.6f), windows, 1);
	}
	quad(v, offset(a, -7, 0, -0.06f), offset(a, -1, 0, -0.06f),
	    offset(a, -1, -0.5f, -0.06f), offset(a, -7, -0.5f, -0.06f),
	    0xffff86abU, 1);
}

static void
palm(struct view *v, struct point base, int index)
{
	struct point	p, top, tip;
	float		side, h;
	int		i;

	h = 5.5f + index % 3;
	p = offset(base, 11, -1, 0);
	top = offset(p, -0.8f, h, 0);
	quad(v, p, offset(p, 0.38f, 0, 0), offset(top, 0.2f, 0, 0),
	    top, 0xff342b4cU, 1);
	for (i = 0; i < 4; i++) {
		side = i % 2 ? -1 : 1;
		tip = offset(top, side * (i < 2 ? 3.5f : 2.1f),
		    i < 2 ? -1.2f : 1.5f, 0);
		quad(v, top, offset(tip, -side, 0.6f, 0), tip,
		    offset(top, side, -0.35f, 0),
		    i < 2 ? 0xff153b48U : 0xff26585bU, 1);
	}
}

static void
gate(struct view *v, struct point p)
{
	struct point	a, b;
	float		x;
	int		i;

	for (i = -1; i <= 1; i += 2) {
		a = offset(p, i * 7.25f, 0, 0);
		b = offset(p, i * 7.65f, 0, 0);
		quad(v, a, b, offset(b, 0, 6, 0), offset(a, 0, 6, 0),
		    0xff253053U, 1);
	}
	a = offset(p, -7.65f, 4.7f, 0);
	b = offset(p, 7.65f, 4.7f, 0);
	quad(v, a, b, offset(b, 0, 1.3f, 0), offset(a, 0, 1.3f, 0),
	    0xff182344U, 1);
	for (i = 0; i < 4; i++) {
		x = (i - 1.5f) * 3.5f;
		a = offset(p, x, 5, -0.08f);
		b = offset(a, 0, 0.35f, 0);
		quad(v, a, b, offset(b, -0.8f, 0.38f, 0),
		    offset(a, -0.8f, 0.38f, 0), GAME_MINT, 1.15f);
		quad(v, a, b, offset(b, 0.8f, 0.38f, 0),
		    offset(a, 0.8f, 0.38f, 0), GAME_MINT, 1.15f);
	}
}

void
draw_track(struct view *v)
{
	struct point	a, b;
	float		ahead, lane;
	int		section, index, i, j;

	section = (int)v->at / SECTION;
	ahead = section * SECTION - v->at;
	a = road_point(v, -7);
	for (i = 0; i <= 31; i++) {
		index = (section + i) % SECTIONS;
		b = road_point(v, ahead + i * SECTION);
		if (index % 2) {
			for (j = -1; j <= 1; j++) {
				lane = j * 3.5f;
				strip(v, a, b, lane - 0.07f, lane + 0.07f,
				    0.025f, 0xffe3dedaU);
			}
		}
		rail(v, a, b, -1, index);
		rail(v, a, b, 1, index);
		strip(v, a, b, -ROAD_HALF, ROAD_HALF, 0,
		    index % 2 ? 0xff333449U : 0xff36374dU);
		strip(v, a, b, -70, -7.5f, 0, 0xff65536bU);
		strip(v, a, b, 7.5f, 85, -0.3f,
		    index % 3 ? 0xff416881U : 0xff537b92U);
		if (index % 3 == 0) {
			tower(v, b, index);
		}
		if (index % 4 == 1) {
			palm(v, b, index);
		}
		if (index % 16 == 8) {
			gate(v, b);
		}
		a = b;
	}
}
