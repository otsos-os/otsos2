/* !DEFINES!

$define %type race as garage and driving display state
$define %func stat_bar as procedure with args game_t *, const char *,
	int, float, uint32_t
$define %func draw_garage as procedure with args game_t *, const struct race *
$define %func draw_drive as procedure with args game_t *, const struct race *
$define %func race_hud as procedure with args game_t *, const struct race *

*/

/* !SPACE!

$space %internal stat_bar, draw_garage, draw_drive, race_hud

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

#include <stdio.h>

static void
stat_bar(game_t *g, const char *label, int y, float fraction, uint32_t color)
{
	gameText(g, GARAGE_X, y, 14, GAME_MUTED, label);
	gameBox(g, 120, y + 6, 156, 6, 3, GAME_EDGE);
	gameBox(g, 120, y + 6, (int)(156 * fraction), 6, 3, color);
}

static void
draw_garage(game_t *g, const struct race *race)
{
	char			text[80];
	const struct car	*car;
	uint32_t		i, model, color;
	int			x;

	model = race->profile.model;
	car = &race_cars[model];
	gameBox(g, 10, 10, 284, 412, 17, 0xf0091021U);
	gameText(g, GARAGE_X, 25, 14, GAME_MINT, "SUNSET BAY   /   ENDLESS");
	gameText(g, GARAGE_X, 46, 35, GAME_TEXT, "Simple Race");
	gameBox(g, GARAGE_X, 101, 252, 1, 0, GAME_EDGE);
	gameText(g, GARAGE_X, 114, 25, car->paint, car->name);
	snprintf(text, sizeof(text), "%s    /    %d km/h    /    %d hull",
	    car->type, (int)(car->top * 3.6f), car->armor);
	gameText(g, GARAGE_X, 150, 15, GAME_TEXT, text);
	snprintf(text, sizeof(text), "Personal best    %u m",
	    race->profile.best[model]);
	gameText(g, GARAGE_X, 173, 14, GAME_MUTED, text);
	for (i = 0; i < MODELS; i++) {
		x = GARAGE_X + i * CHOICE_W;
		color = race_cars[i].paint;
		gameBox(g, x, GARAGE_Y, CHOICE_W - 6, 36, 9,
		    i == model ? color : GAME_PANEL);
		snprintf(text, sizeof(text), "%u", i + 1);
		gameCenter(g, x + 40, GARAGE_Y + 18, 17,
		    i == model ? GAME_INK : color, text);
	}
	stat_bar(g, "Top speed", 251, car->top / 74, car->paint);
	stat_bar(g, "Acceleration", 275, car->acceleration / 14, car->paint);
	stat_bar(g, "Steering", 299, car->steering / 10.5f, car->paint);
	gameBox(g, GARAGE_X, START_Y, 252, 42, 10, GAME_MINT);
	gameCenter(g, 150, START_Y + 21, 18, GAME_INK, "Drive     /     Enter");
	gameCenter(g, 150, 398, 14, GAME_MUTED, "1 - 3   Car     Esc   Quit");
	gameBox(g, 404, 17, 344, 56, 12, 0xcb0b1120U);
	gameCenter(g, 576, 34, 15, GAME_TEXT,
	    "Pass traffic or ram police for boost");
	gameCenter(g, 576, 56, 14, GAME_MUTED,
	    "Steer hard to cut off cruisers   /   1 km repairs");
}

static void
draw_drive(game_t *g, const struct race *race)
{
	char			text[96];
	const struct run	*r;
	const struct car	*car;
	const struct police	*cop;
	uint32_t		siren;
	int			i, chasing, left_warn, right_warn;

	r = &race->run;
	car = &race_cars[race->profile.model];
	chasing = 0;
	left_warn = 0;
	right_warn = 0;
	for (i = 0; i < POLICE; i++) {
		cop = &r->police[i];
		if (!cop->active || cop->spin) {
			continue;
		}
		chasing++;
		if (cop->ahead > -18.0f && cop->ahead < 10.0f) {
			if (cop->x < r->x) {
				left_warn = 1;
			} else {
				right_warn = 1;
			}
		}
	}
	if (r->flash > 28) {
		gameBox(g, 0, 0, WIDTH, HEIGHT, 0, 0x48ff4266U);
	}
	if (r->scrape) {
		gameBox(g, r->x < 0 ? 0 : WIDTH - 8, 0, 8, HEIGHT, 0,
		    GAME_GOLD);
	}
	gameBox(g, 16, 14, 214, 58, 12, 0xdf0b1120U);
	snprintf(text, sizeof(text), "%u m", race_metres(r));
	gameText(g, 29, 17, 22, GAME_TEXT, text);
	snprintf(text, sizeof(text), "Passed %u   /   Cops %u",
	    r->passes, r->takedowns);
	gameText(g, 30, 46, 14, GAME_MUTED, text);
	if (r->takedown_flash) {
		gameBox(g, 294, 14, 180, 32, 10, 0xeb0d1c2eU);
		gameCenter(g, WIDTH / 2, 30, 15, GAME_MINT,
		    "TAKEDOWN   +BOOST");
	} else if (chasing) {
		siren = ((r->siren_tick / 10) & 1) ? 0xffff2f4aU : 0xff2b8effU;
		gameBox(g, 304, 14, 160, 32, 10, 0xeb0b1120U);
		gameBox(g, 308, 18, 8, 24, 3, siren);
		gameBox(g, 452, 18, 8, 24, 3,
		    ((r->siren_tick / 10) & 1) ? 0xff2b8effU : 0xffff2f4aU);
		snprintf(text, sizeof(text), "%sPOLICE x%d%s",
		    left_warn ? "< " : "", chasing, right_warn ? " >" : "");
		gameCenter(g, WIDTH / 2, 30, 15, siren, text);
	}
	gameBox(g, 608, 14, 144, 58, 12, 0xdf0b1120U);
	gameText(g, 621, 21, 15, GAME_MINT, "srace");
	snprintf(text, sizeof(text), "%u triangles", race->triangles);
	gameText(g, 621, 45, 14, GAME_MUTED, text);
	gameBox(g, 16, 326, 184, 66, 12, 0xdf0b1120U);
	snprintf(text, sizeof(text), "%d km/h", (int)(r->speed * 3.6f));
	gameText(g, 30, 332, 21, GAME_TEXT, text);
	gameText(g, 30, 363, 13, GAME_BLUE, "Boost");
	gameBox(g, 80, 369, 105, 7, 3, GAME_EDGE);
	gameBox(g, 80, 369, (int)(1.05f * r->charge), 7, 3, GAME_BLUE);
	gameBox(g, 575, 326, 177, 66, 12, 0xdf0b1120U);
	gameText(g, 589, 334, 17, GAME_TEXT, car->name);
	for (i = 0; i < car->armor; i++) {
		gameBox(g, 590 + i * 37, 367, 32, 10, 3,
		    i < r->armor ? car->paint : GAME_EDGE);
	}
	gameBox(g, 0, HEIGHT - 30, WIDTH, 30, 0, 0xe80b1120U);
	gameCenter(g, WIDTH / 2, HEIGHT - 15, 14, GAME_TEXT,
	    "Arrows or WASD    Drive        Space    Boost        P    Pause"
	    "        R    Restart        Esc    Garage");
	if (race->phase == WRECKED) {
		snprintf(text, sizeof(text), "%u m    /    Enter   Retry"
		    "    /    Esc   Garage", race_metres(r));
		gameBanner(g, GAME_RED, "Drive over", text);
	} else if (r->countdown) {
		gameDisk(g, WIDTH / 2, 151, 38, GAME_INK);
		snprintf(text, sizeof(text), "%d", (r->countdown + 24) / 25);
		gameCenter(g, WIDTH / 2, 151, 43, GAME_MINT, text);
	} else if (!r->millimetres) {
		gameBox(g, 246, 130, 276, 38, 10, GAME_INK);
		gameCenter(g, WIDTH / 2, 149, 17, GAME_MINT,
		    "Hold Up or W to accelerate");
	}
}

void
race_hud(game_t *g, const struct race *race)
{
	if (race->phase == GARAGE) {
		draw_garage(g, race);
	} else {
		draw_drive(g, race);
	}
	if (race->save_error) {
		gameBox(g, 276, 82, 216, 30, 8, GAME_INK);
		gameCenter(g, WIDTH / 2, 97, 14, GAME_RED, "Profile not saved");
	}
}
