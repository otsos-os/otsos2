/* !DEFINES!

$define %type point as camera space position in metres
$define %type view as road frame, projection and geometry destination
$define %type uniform as indices of SRAPI push constants
$define %func offset as function with args struct point, float, float, float
$define %func road_point as function with args const struct view *, float
$define %func triangle as procedure with args struct view *, struct point,
	struct point, struct point, uint32_t, float
$define %func quad as procedure with args struct view *, struct point,
	struct point, struct point, struct point, uint32_t, float
$define %func draw_car as procedure with args struct view *, struct point,
	int, float, int, int
$define %func draw_track as procedure with args struct view *

*/

/* !SPACE!

$space %internal point, view, uniform, offset, road_point, triangle, quad
$space %internal draw_car, draw_track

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

#ifndef SRACE_VIEW_H
#define SRACE_VIEW_H

#include "srace.h"

#define TRAIL		9.25f

enum car_style {
	CAR_TRAFFIC,
	CAR_PLAYER,
	CAR_POLICE
};

enum uniform {
	LENS_X, LENS_Y, HORIZON, FOG_R, FOG_G, FOG_B, EXPOSURE, VIGNETTE,
	UNIFORMS
};

struct point {
	float	x, y, z;
};

struct view {
	game_scene_t	*scene;
	float		at, center, height, slope, grade;
	float		lens_x, lens_y, horizon;
	unsigned	triangles;
};

struct point	offset(struct point p, float x, float y, float z);
struct point	road_point(const struct view *v, float ahead);
void		triangle(struct view *v, struct point a, struct point b,
		    struct point c, uint32_t color, float light);
void		quad(struct view *v, struct point a, struct point b,
		    struct point c, struct point d, uint32_t color,
		    float light);
void		draw_car(struct view *v, struct point base, int model,
		    float turn, int fx, int style);
void		draw_track(struct view *v);

#endif
