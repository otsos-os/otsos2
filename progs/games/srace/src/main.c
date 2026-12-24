/* !DEFINES!

$define %type race as Simple Race application state
$define %func garage as function with args struct race *,
	const struct game_input *
$define %func step as function with args void *, const struct game_input *
$define %func draw as function with args game_t *, void *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal garage, step, draw, app
$space %export main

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

#include <native.h>
#include <stdio.h>
#include <string.h>

static int
garage(struct race *race, const struct game_input *in)
{
	const uint8_t	*key;
	uint32_t	model, i;
	int		x, y, start;

	key = in->pressed;
	if (key[GAME_KEY_ESC]) {
		return (GAME_QUIT);
	}
	model = race->profile.model;
	if (key[GAME_KEY_LEFT] || key[GAME_KEY_A]) {
		model = (model + MODELS - 1) % MODELS;
	}
	if (key[GAME_KEY_RIGHT] || key[GAME_KEY_D]) {
		model = (model + 1) % MODELS;
	}
	for (i = 0; i < MODELS; i++) {
		if (key[GAME_KEY_1 + i]) {
			model = i;
		}
	}
	x = in->click_x - GARAGE_X;
	y = in->click_y;
	start = key[GAME_KEY_ENTER] || key[GAME_KEY_SPACE];
	if ((in->clicked & GAME_LEFT) && x >= 0 && x < CHOICE_W * MODELS) {
		if (y >= GARAGE_Y && y < GARAGE_Y + 36) {
			model = x / CHOICE_W;
		}
		if (y >= START_Y && y < START_Y + 42) {
			start = 1;
		}
	}
	if (model != race->profile.model) {
		race->profile.model = model;
		race->modified = 1;
	} else if (!start) {
		return (GAME_IDLE);
	}
	if (start) {
		race_start(race);
	}
	return (GAME_REDRAW);
}

static int
step(void *state, const struct game_input *in)
{
	struct race	*r;

	r = state;
	if (r->phase == GARAGE) {
		return (garage(r, in));
	}
	if (in->pressed[GAME_KEY_ESC]) {
		race_save(r);
		r->phase = GARAGE;
		return (GAME_REDRAW);
	}
	if (in->pressed[GAME_KEY_R] || (r->phase == WRECKED &&
	    (in->pressed[GAME_KEY_ENTER] || in->pressed[GAME_KEY_SPACE]))) {
		race_start(r);
		return (GAME_REDRAW);
	}
	if (r->phase == WRECKED) {
		return (GAME_IDLE);
	}
	race_drive(r, in);
	return (r->run.countdown % 25 ? GAME_IDLE : GAME_REDRAW);
}

static int
draw(game_t *g, void *state)
{
	struct race	*r;

	r = state;
	if (race_render(g, r)) {
		return (-1);
	}
	race_hud(g, r);
	return (0);
}

static const struct game_app app = {
	"Simple Race", WIDTH, HEIGHT, step, draw
};

int
main(int argc, char **argv, char **envp)
{
	struct race	race;
	int		result;

	(void)argc;
	(void)argv;
	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	memset(&race, 0, sizeof(race));
	race.scene = race_shaders();
	if (!race.scene) {
		fputs("srace could not create the SRAPI scene\n", stderr);
		return (1);
	}
	race_load(&race);
	result = gameRun(&app, &race);
	race_save(&race);
	gameSceneDestroy(race.scene);
	return (result || race.save_error);
}
