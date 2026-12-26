/* !DEFINES!

$define %type view as camera and frame submission state
$define %func offset as function with args struct point, float, float, float
$define %func road_point as function with args const struct view *, float
$define %func vertex as function with args struct point, uint32_t, float
$define %func plane as function with args const struct view *, struct point, int
$define %func clip as function with args const struct view *, int,
	const struct point *, int, struct point *
$define %func face as procedure with args struct view *, const struct point *,
	int, uint32_t, float
$define %func triangle as procedure with args struct view *, struct point,
	struct point, struct point, uint32_t, float
$define %func quad as procedure with args struct view *, struct point,
	struct point, struct point, struct point, uint32_t, float
$define %func sky_point as function with args const struct view *, float,
	float, float
$define %func draw_sky as procedure with args struct view *
$define %func camera as procedure with args struct view *, const struct race *
$define %func vehicles as procedure with args struct view *, const struct race *
$define %func race_render as function with args game_t *, struct race *

*/

/* !SPACE!

$space %internal offset, road_point, vertex, plane, clip, face, triangle, quad
$space %internal sky_point, sun_width
$space %internal draw_sky, camera, vehicles, race_render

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

#define FIXED(n)	((int32_t)((n) * SRAPI_FIXED_ONE))
#define PLANES		5
#define MAX_POINTS	(4 + PLANES)

struct point
offset(struct point p, float x, float y, float z)
{
	p.x += x;
	p.y += y;
	p.z += z;
	return (p);
}

struct point
road_point(const struct view *v, float ahead)
{
	struct point	p;

	p.x = road_center(v->at + ahead) - v->center - ahead * v->slope;
	p.y = road_height(v->at + ahead) - v->height - ahead * v->grade;
	p.z = TRAIL + ahead;
	return (p);
}

static struct game_vertex
vertex(struct point p, uint32_t color, float light)
{
	struct game_vertex	out;

	out.x = FIXED(p.x);
	out.y = FIXED(p.y);
	out.z = FIXED(p.z);
	out.w = FIXED(light);
	out.color = color;
	return (out);
}

static float
plane(const struct view *v, struct point p, int side)
{
	switch (side) {
	case 0:
		return (p.z - 1.0f);
	case 1:
		return (1.02f * p.z + v->lens_x * p.x);
	case 2:
		return (1.02f * p.z - v->lens_x * p.x);
	case 3:
		return ((1.02f + v->horizon) * p.z + v->lens_y * p.y);
	default:
		return ((1.02f - v->horizon) * p.z - v->lens_y * p.y);
	}
}

static int
clip(const struct view *v, int side, const struct point *in, int count,
    struct point *out)
{
	struct point	a, b;
	float		da, db, t;
	int		i, n;

	n = 0;
	a = in[count - 1];
	da = plane(v, a, side);
	for (i = 0; i < count; i++) {
		b = in[i];
		db = plane(v, b, side);
		if ((da < 0 && db > 0) || (da > 0 && db < 0)) {
			if (n == MAX_POINTS) {
				return (0);
			}
			t = da / (da - db);
			out[n++] = offset(a, (b.x - a.x) * t,
			    (b.y - a.y) * t, (b.z - a.z) * t);
		}
		if (db >= 0) {
			if (n == MAX_POINTS) {
				return (0);
			}
			out[n++] = b;
		}
		a = b;
		da = db;
	}
	return (n);
}

static void
face(struct view *v, const struct point *p, int n, uint32_t color, float light)
{
	struct point		poly[2][MAX_POINTS];
	struct game_vertex	*out;
	int			side, i;

	for (side = 0; side < PLANES; side++) {
		n = clip(v, side, p, n, poly[side % 2]);
		if (n < 3) {
			return;
		}
		p = poly[side % 2];
	}
	out = gameSceneReserve(v->scene, (n - 2) * 3);
	if (!out) {
		return;
	}
	for (i = 1; i + 1 < n; i++) {
		*out++ = vertex(p[0], color, light);
		*out++ = vertex(p[i], color, light);
		*out++ = vertex(p[i + 1], color, light);
	}
	v->triangles += n - 2;
}

void
triangle(struct view *v, struct point a, struct point b, struct point c,
    uint32_t color, float light)
{
	struct point	p[3];

	p[0] = a;
	p[1] = b;
	p[2] = c;
	face(v, p, 3, color, light);
}

void
quad(struct view *v, struct point a, struct point b, struct point c,
    struct point d, uint32_t color, float light)
{
	struct point	p[4];

	p[0] = a;
	p[1] = b;
	p[2] = c;
	p[3] = d;
	face(v, p, 4, color, light);
}

static struct point
sky_point(const struct view *v, float x, float y, float z)
{
	struct point	p;

	p.x = x * z / v->lens_x;
	p.y = (y - v->horizon) * z / v->lens_y;
	p.z = z;
	return (p);
}

static const float sun_width[] = {
	0.0f, 0.49f, 0.66f, 0.78f, 0.87f, 0.93f, 0.97f, 0.99f, 1.0f
};

static void
draw_sky(struct view *v)
{
	struct point		tl, tr, br, bl;
	struct game_vertex	*out;
	float			sun, y, a, b, gap;
	uint32_t		color;
	int			i;

	sun = 0.32f - v->slope * 0.8f;
	for (i = 0; i < 16; i++) {
		y = 0.74f - i * 0.029f;
		a = sun_width[i < 8 ? i : 16 - i] * 0.13f;
		b = sun_width[i < 8 ? i + 1 : 15 - i] * 0.13f;
		gap = i < 8 ? 0 : (i - 7) * 0.0016f;
		tl = sky_point(v, sun - a, y, 220);
		tr = sky_point(v, sun + a, y, 220);
		br = sky_point(v, sun + b, y - 0.029f + gap, 220);
		bl = sky_point(v, sun - b, y - 0.029f + gap, 220);
		color = i < 8 ? 0xffffecadU : 0xffffc178U;
		if (i == 0) {
			triangle(v, tl, br, bl, color, -1);
		} else if (i == 15) {
			triangle(v, tl, tr, br, color, -1);
		} else {
			quad(v, tl, tr, br, bl, color, -1);
		}
	}
	out = gameSceneReserve(v->scene, 6);
	if (!out) {
		return;
	}
	out[0] = vertex(sky_point(v, -1.02f, 1.02f, 260),
	    0xff523e91U, -1);
	out[1] = vertex(sky_point(v, 1.02f, 1.02f, 260),
	    0xff523e91U, -1);
	out[2] = vertex(sky_point(v, 1.02f, 0.19f, 260),
	    0xffffa37dU, -1);
	out[3] = out[0];
	out[4] = out[2];
	out[5] = vertex(sky_point(v, -1.02f, 0.19f, 260),
	    0xffffa37dU, -1);
	v->triangles += 2;
}

static void
camera(struct view *v, const struct race *race)
{
	const struct run	*r;
	float			at;
	int			garage;

	r = &race->run;
	garage = race->phase == GARAGE;
	at = garage ? 72.0f : race_position(r);
	v->scene = race->scene;
	v->triangles = 0;
	v->at = at;
	v->center = road_center(at) + (garage ? 0 : r->x * 0.82f);
	v->height = road_height(at) + (garage ? 2.25f : 3.15f);
	v->slope = (road_center(at + 1) - road_center(at - 1)) * 0.5f;
	v->grade = (road_height(at + 1) - road_height(at - 1)) * 0.5f;
	v->lens_x = garage ? 1.55f : 1.25f - r->speed * 0.0018f;
	if (!garage && r->boost) {
		v->lens_x -= 0.08f;
	}
	v->lens_y = v->lens_x * WIDTH / HEIGHT;
	v->horizon = garage ? 0.27f : 0.23f;
}

static void
vehicles(struct view *v, const struct race *race)
{
	struct point		p;
	const struct run	*r;
	const struct traffic	*bot;
	const struct police	*cop;
	float			at, turn;
	int			i, model, siren;

	r = &race->run;
	model = race->profile.model;
	if (race->phase == GARAGE) {
		p = offset(road_point(v, -1.4f), 2.05f, 0, 0);
		draw_car(v, p, model, -0.34f, 0, CAR_PLAYER);
		return;
	}
	p = offset(road_point(v, 0), r->x, 0, 0);
	draw_car(v, p, model, r->lateral * 0.009f, r->boost, CAR_PLAYER);
	for (i = 0; i < TRAFFIC; i++) {
		bot = &r->traffic[i];
		if (bot->ahead < -8 || bot->ahead > 180 ||
		    bot->x < -10 || bot->x > 10) {
			continue;
		}
		at = v->at + bot->ahead;
		turn = (road_center(at + 1) - road_center(at - 1)) * 0.5f;
		turn = (turn - v->slope) * 0.5f + bot->hit * 0.15f;
		p = offset(road_point(v, bot->ahead), bot->x, 0, 0);
		draw_car(v, p, bot->model, turn, 0, CAR_TRAFFIC);
	}
	for (i = 0; i < POLICE; i++) {
		cop = &r->police[i];
		if (!cop->active || cop->ahead < -8 || cop->ahead > 180 ||
		    cop->x < -12 || cop->x > 12) {
			continue;
		}
		at = v->at + cop->ahead;
		turn = (road_center(at + 1) - road_center(at - 1)) * 0.5f;
		turn = (turn - v->slope) * 0.5f + cop->lateral * 0.012f;
		if (cop->spin) {
			turn += cop->spin * 0.35f;
		}
		siren = ((r->siren_tick / 8) + i) & 1;
		p = offset(road_point(v, cop->ahead), cop->x, 0, 0);
		draw_car(v, p, cop->model, turn, siren, CAR_POLICE);
	}
}

int
race_render(game_t *g, struct race *race)
{
	struct view	v;
	int32_t		push[UNIFORMS];
	int		boost;

	camera(&v, race);
	vehicles(&v, race);
	draw_track(&v);
	draw_sky(&v);
	race->triangles = v.triangles;
	boost = race->phase == DRIVING && race->run.boost;
	push[LENS_X] = FIXED(v.lens_x);
	push[LENS_Y] = FIXED(v.lens_y);
	push[HORIZON] = FIXED(v.horizon);
	push[FOG_R] = FIXED(0.98f);
	push[FOG_G] = FIXED(0.63f);
	push[FOG_B] = FIXED(0.49f);
	push[EXPOSURE] = boost ? FIXED(1.15f) : FIXED(1.02f);
	push[VIGNETTE] = boost ? FIXED(0.38f) : FIXED(0.14f);
	return (gameSceneDraw(v.scene, g, 0xfffba27eU, push, UNIFORMS));
}
