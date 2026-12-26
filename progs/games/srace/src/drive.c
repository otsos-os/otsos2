/* !DEFINES!

$define %type run as distance, driving dynamics and moving traffic
$define %func limit as function with args float, float, float
$define %func race_metres as function with args const struct run *
$define %func race_position as function with args const struct run *
$define %func place as procedure with args struct traffic *, float, float
$define %func race_start as procedure with args struct race *
$define %func accelerate as procedure with args struct run *,
	const struct car *, const struct game_input *
$define %func steer as procedure with args struct run *, const struct car *,
	const struct game_input *
$define %func traffic_step as procedure with args struct run *,
	const struct car *, struct traffic *, float
$define %func police_spawn as procedure with args struct run *,
	struct police *, int
$define %func police_takedown as procedure with args struct run *,
	struct police *, int
$define %func police_collide as procedure with args struct run *,
	const struct car *, struct police *
$define %func police_step as procedure with args struct run *,
	const struct car *, struct police *, int
$define %func race_drive as procedure with args struct race *,
	const struct game_input *

*/

/* !SPACE!

$space %internal limit, race_metres, race_position, place, race_start
$space %internal accelerate, steer, traffic_step, police_spawn
$space %internal police_takedown, police_collide, police_step, race_drive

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

#include "srace.h"

#include <string.h>

#define DT		(GAME_STEP_MS / 1000.0f)
#define SPACING		32.0f
#define REAR		(-14.0f)
#define LOOP		(TRAFFIC * SPACING)
#define BOOST_DRAIN	0.8f
#define POLICE_FIRST_M	180U
#define POLICE_SECOND_M	650U
#define POLICE_OUTRUN	(-46.0f)
#define POLICE_FAR	120.0f

static float
limit(float value, float low, float high)
{
	return (value < low ? low : value > high ? high : value);
}

uint32_t
race_metres(const struct run *run)
{
	uint64_t	m;

	m = run->millimetres / 1000;
	return (m > UINT32_MAX ? UINT32_MAX : (uint32_t)m);
}

float
race_position(const struct run *run)
{
	return ((run->millimetres % (COURSE * 1000)) * 0.001f);
}

static void
place(struct traffic *bot, float ahead, float player)
{
	int	lane;

	lane = gameRandom(4);
	if (ahead < 0) {
		lane = (player < 0 ? 2 : 0) + lane % 2;
	}
	bot->x = (lane - 1.5f) * 3.5f;
	bot->ahead = ahead;
	bot->model = gameRandom(MODELS);
	bot->hit = 0;
	bot->passed = ahead < 0;
}

void
race_start(struct race *race)
{
	struct run	*r;
	int		i;

	race_save(race);
	r = &race->run;
	memset(r, 0, sizeof(*r));
	r->x = -1.75f;
	r->charge = 100.0f;
	r->armor = race_cars[race->profile.model].armor;
	r->countdown = 75;
	for (i = 0; i < TRAFFIC; i++) {
		place(&r->traffic[i], REAR + SPACING * i, r->x);
	}
	for (i = 0; i < POLICE; i++) {
		r->police[i].active = 0;
		r->police[i].cooldown = 0;
		r->police[i].model = i % 2;
	}
	race->phase = DRIVING;
}

static void
accelerate(struct run *r, const struct car *car, const struct game_input *in)
{
	float	top, acceleration;
	int	brake;

	brake = in->down[GAME_KEY_DOWN] || in->down[GAME_KEY_S];
	r->boost = in->down[GAME_KEY_SPACE] &&
	    r->charge >= BOOST_DRAIN && !brake;
	top = car->top;
	acceleration = car->acceleration;
	if (r->boost) {
		top += 18.0f;
		acceleration += 18.0f;
		r->charge -= BOOST_DRAIN;
	}
	if (brake) {
		r->speed -= 28.0f * DT;
	} else if (r->boost || in->down[GAME_KEY_UP] || in->down[GAME_KEY_W]) {
		r->speed += limit(top - r->speed, 0, acceleration * DT);
	} else {
		r->speed -= 4.0f * DT;
	}
	if (r->speed > top) {
		r->speed -= limit(r->speed - top, 0.0f, 12.0f * DT);
	}
	if (r->speed < 0.0f) {
		r->speed = 0.0f;
	}
}

static void
steer(struct run *r, const struct car *car, const struct game_input *in)
{
	float	at, bend, target, edge;
	int	dir;

	dir = (in->down[GAME_KEY_RIGHT] || in->down[GAME_KEY_D]) -
	    (in->down[GAME_KEY_LEFT] || in->down[GAME_KEY_A]);
	at = race_position(r);
	bend = (road_center(at + 4) - 2 * road_center(at) +
	    road_center(at - 4)) / 16;
	target = dir * car->steering * limit(r->speed / 24, 0, 1);
	target -= bend * r->speed * r->speed * 0.075f;
	r->lateral += (target - r->lateral) * 0.18f;
	r->x += r->lateral * DT;
	edge = ROAD_HALF - car->width * 0.5f;
	r->scrape = r->x < -edge || r->x > edge;
	if (r->scrape) {
		r->x = limit(r->x, -edge, edge);
		r->lateral *= -0.25f;
		r->speed *= 0.966f;
	}
}

static void
traffic_step(struct run *r, const struct car *car, struct traffic *bot,
    float delta)
{
	const struct car	*other;
	float			gap, length, width;

	bot->ahead -= delta;
	if (bot->ahead < REAR) {
		place(bot, bot->ahead + LOOP, r->x);
	} else if (bot->ahead >= REAR + LOOP) {
		place(bot, bot->ahead - LOOP, r->x);
	}
	if (bot->hit) {
		bot->x += bot->hit * 0.24f;
		return;
	}
	if (bot->ahead > 8) {
		bot->passed = 0;
	}
	if (bot->passed || delta <= 0) {
		return;
	}
	other = &race_cars[bot->model];
	gap = bot->x - r->x;
	if (gap < 0) {
		gap = -gap;
	}
	width = (car->width + other->width) * 0.5f;
	length = (car->length + other->length) * 0.5f;
	if (bot->ahead < length && bot->ahead > -length &&
	    gap < width && !r->flash) {
		bot->hit = bot->x >= r->x ? 1 : -1;
		r->lateral = -5.0f * bot->hit;
		r->speed *= 0.40f;
		r->flash = 40;
		r->armor--;
	} else if (bot->ahead <= -length) {
		bot->passed = 1;
		r->passes++;
		r->recharge = limit(r->recharge + (gap < width + 0.75f ?
		    30.0f : 12.0f), 0, 100);
	}
}

static void
police_spawn(struct run *r, struct police *cop, int index)
{
	float	side;

	side = (r->x < 0.0f) ? 1.0f : -1.0f;
	if (index > 0) {
		side = -side;
	}
	cop->x = limit(r->x + side * 3.4f, -(ROAD_HALF - 1.4f),
	    ROAD_HALF - 1.4f);
	cop->ahead = -16.0f - index * 8.0f;
	cop->speed = limit(r->speed + 12.0f, 38.0f, 78.0f);
	cop->lateral = 0.0f;
	cop->active = 1;
	cop->spin = 0;
	cop->hp = 2;
	cop->model = index == 0 ? 1 : 0;
}

static void
police_takedown(struct run *r, struct police *cop, int dir)
{
	cop->spin = dir;
	cop->lateral = dir * 13.0f;
	cop->speed *= 0.55f;
	r->takedowns++;
	r->takedown_flash = 60;
	r->recharge = limit(r->recharge + 45.0f, 0.0f, 100.0f);
}

static void
police_collide(struct run *r, const struct car *car, struct police *cop)
{
	const struct car	*other;
	float			dx, gap, width, length, push;
	int			side, ram;

	other = &race_cars[cop->model];
	dx = cop->x - r->x;
	gap = dx < 0.0f ? -dx : dx;
	width = (car->width + other->width) * 0.5f;
	length = (car->length + other->length) * 0.5f;
	if (cop->ahead >= length || cop->ahead <= -length || gap >= width) {
		return;
	}
	side = dx >= 0.0f ? 1 : -1;
	push = side * r->lateral;
	ram = push > 3.0f || (r->boost && gap > width * 0.35f) ||
	    (cop->ahead < -0.5f && push > 1.8f);
	if (ram) {
		cop->x = r->x + side * (width + 0.15f);
		cop->lateral = side * (r->boost ? 14.5f : 11.0f);
		cop->speed *= 0.80f;
		r->lateral = -side * 2.2f;
		cop->hp -= r->boost ? 2 : 1;
		if (cop->hp <= 0) {
			police_takedown(r, cop, side);
		}
		return;
	}
	cop->x = r->x + side * (width + 0.12f);
	cop->lateral = side * 4.5f;
	cop->ahead += 1.2f;
	if (!r->flash) {
		r->lateral = -side * 8.0f;
		r->speed *= 0.62f;
		r->flash = 36;
		r->armor--;
	}
}

static void
police_step(struct run *r, const struct car *car, struct police *cop, int index)
{
	const struct car	*other;
	const struct traffic	*bot;
	float			target_speed, target_x, flank, edge, dx, dz;
	uint32_t		unlock;
	int			i, wall_dir;

	unlock = index == 0 ? POLICE_FIRST_M : POLICE_SECOND_M;
	if (!cop->active) {
		if (cop->cooldown > 0) {
			cop->cooldown--;
			return;
		}
		if (race_metres(r) >= unlock && r->speed > 18.0f) {
			police_spawn(r, cop, index);
		}
		return;
	}

	other = &race_cars[cop->model];
	edge = ROAD_HALF - other->width * 0.5f;

	if (cop->spin) {
		cop->speed *= 0.94f;
		cop->ahead += (cop->speed - r->speed) * DT;
		cop->x += cop->lateral * DT;
		if (cop->ahead < REAR - 6.0f || cop->x < -12.0f ||
		    cop->x > 12.0f) {
			cop->active = 0;
			cop->cooldown = 260;
		}
		return;
	}

	if (cop->ahead < -1.5f) {
		target_speed = limit(r->speed + 13.0f, 36.0f, 80.0f);
	} else if (cop->ahead < 6.5f) {
		target_speed = limit(r->speed + 3.0f, 32.0f, 74.0f);
	} else {
		target_speed = limit(r->speed - 4.0f, 28.0f, 68.0f);
	}
	cop->speed += limit(target_speed - cop->speed, -24.0f * DT,
	    22.0f * DT);
	cop->ahead += (cop->speed - r->speed) * DT;

	if (cop->ahead < POLICE_OUTRUN || cop->ahead > POLICE_FAR) {
		cop->active = 0;
		cop->cooldown = 180;
		return;
	}

	flank = (r->x < 0.0f ? 2.7f : -2.7f) * (index == 0 ? 1.0f : -1.0f);
	if (cop->ahead >= -1.5f && cop->ahead <= 9.0f) {
		/* Pull across the player's nose to cut them off. */
		target_x = r->x;
	} else {
		target_x = limit(r->x + flank, -edge, edge);
	}
	for (i = 0; i < TRAFFIC; i++) {
		bot = &r->traffic[i];
		if (bot->hit) {
			continue;
		}
		dz = bot->ahead - cop->ahead;
		if (dz > -3.0f && dz < 18.0f) {
			dx = cop->x - bot->x;
			if (dx > -2.6f && dx < 2.6f) {
				target_x = bot->x + (dx >= 0.0f ? 3.0f : -3.0f);
				target_x = limit(target_x, -edge, edge);
			}
		}
	}

	cop->lateral += (limit((target_x - cop->x) * 4.2f, -9.5f, 9.5f) -
	    cop->lateral) * 0.14f;
	cop->x += cop->lateral * DT;

	if (cop->x < -edge || cop->x > edge) {
		wall_dir = cop->x > edge ? 1 : -1;
		if (cop->hp <= 1 && wall_dir * cop->lateral > 7.5f) {
			police_takedown(r, cop, -wall_dir);
			return;
		}
		cop->x = limit(cop->x, -edge, edge);
		cop->lateral *= -0.35f;
		cop->speed *= 0.90f;
	}
	police_collide(r, car, cop);
}

void
race_drive(struct race *race, const struct game_input *in)
{
	const struct car	*car;
	struct run		*r;
	float			delta, add, room;
	uint32_t		km;
	int			i;

	r = &race->run;
	car = &race_cars[race->profile.model];
	if (r->countdown) {
		r->countdown--;
		return;
	}
	r->siren_tick++;
	if (r->flash) {
		r->flash--;
	}
	if (r->takedown_flash) {
		r->takedown_flash--;
	}
	if (r->recharge > 0.0f && r->charge < 100.0f) {
		add = limit(r->recharge, 0.0f, BOOST_DRAIN);
		room = 100.0f - r->charge;
		if (add > room) {
			add = room;
		}
		r->charge += add;
		r->recharge -= add;
	}
	accelerate(r, car, in);
	steer(r, car, in);
	km = race_metres(r) / 1000;
	r->millimetres += (uint32_t)(r->speed * GAME_STEP_MS + 0.5f);
	if (race_metres(r) / 1000 > km && r->armor < car->armor) {
		r->armor++;
	}
	delta = (r->speed - 18.0f) * DT;
	for (i = 0; i < TRAFFIC; i++) {
		traffic_step(r, car, &r->traffic[i], delta);
	}
	for (i = 0; i < POLICE; i++) {
		police_step(r, car, &r->police[i], i);
	}
	if (r->armor <= 0) {
		r->armor = 0;
		race->phase = WRECKED;
		race_save(race);
	}
}
