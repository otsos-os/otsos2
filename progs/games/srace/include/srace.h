/* !DEFINES!

$define %type car as model proportions and handling
$define %type traffic as one moving car relative to the player
$define %type police as one pursuit cruiser chasing and ramming the player
$define %type run as live simulation of an endless drive
$define %type profile as selected model and distance records
$define %type phase as current game screen
$define %type race as application state
$define %func race_load as procedure with args struct race *
$define %func race_save as procedure with args struct race *
$define %func race_start as procedure with args struct race *
$define %func race_drive as procedure with args struct race *,
	const struct game_input *
$define %func race_metres as function with args const struct run *
$define %func race_position as function with args const struct run *
$define %func road_center as function with args float
$define %func road_height as function with args float
$define %func race_shaders as function with args void
$define %func race_render as function with args game_t *, struct race *
$define %func race_hud as procedure with args game_t *, const struct race *

*/

/* !SPACE!

$space %internal car, traffic, police, run, profile, phase, race, race_cars
$space %internal race_load, race_save, race_start, race_drive, race_metres
$space %internal race_position, road_center, road_height, race_shaders
$space %internal race_render, race_hud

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

#ifndef SRACE_H
#define SRACE_H

#include <game_scene.h>

#define WIDTH		768
#define HEIGHT		432
#define MODELS		3
#define TRAFFIC		7
#define POLICE		2
#define ROAD_HALF	7.0f
#define COURSE		1536
#define GARAGE_X	24
#define GARAGE_Y	202
#define CHOICE_W	86
#define START_Y		334

enum phase {
	GARAGE,
	DRIVING,
	WRECKED
};

struct car {
	const char	*name, *type;
	uint32_t	paint, trim;
	float		top, acceleration, steering;
	float		width, height, length, cabin;
	int		armor;
};

struct traffic {
	float	x, ahead;
	int	model, passed, hit;
};

struct police {
	float	x, ahead, speed, lateral;
	int	active, cooldown, spin, hp, model;
};

struct run {
	struct traffic	traffic[TRAFFIC];
	struct police	police[POLICE];
	uint64_t	millimetres;
	float		x, lateral, speed, charge, recharge;
	int		armor, flash, boost, countdown, scrape;
	int		siren_tick, takedown_flash;
	unsigned	passes, takedowns;
};

struct profile {
	uint32_t	tag, model, best[MODELS];
};

struct race {
	struct run	run;
	struct profile	profile;
	game_scene_t	*scene;
	enum phase	phase;
	unsigned	triangles;
	int		modified, save_error;
};

extern const struct car race_cars[MODELS];

void		race_load(struct race *race);
void		race_save(struct race *race);
void		race_start(struct race *race);
void		race_drive(struct race *race, const struct game_input *in);
uint32_t	race_metres(const struct run *run);
float		race_position(const struct run *run);
float		road_center(float at);
float		road_height(float at);
game_scene_t	*race_shaders(void);
int		race_render(game_t *g, struct race *race);
void		race_hud(game_t *g, const struct race *race);

#endif
