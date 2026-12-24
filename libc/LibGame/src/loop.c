/* !DEFINES!

$define %type game_app as callbacks for one fixed step simulation
$define %func clock_ms as function with args uint64_t *
$define %func gameRandom as function with args uint32_t
$define %func gameFPS as function with args const game_t *
$define %func simulate as procedure with args struct game_window *,
	const struct game_app *, void *
$define %func paint as function with args struct game_window *,
	const struct game_app *, void *
$define %func run_loop as function with args struct game_window *,
	const struct game_app *, void *
$define %func gameRun as function with args const struct game_app *, void *

*/

/* !SPACE!

$space %internal clock_ms, simulate, paint, run_loop
$space %export gameRandom, gameRun, gameFPS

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

#include "game_internal.h"

#include <native.h>
#include <stdio.h>
#include <string.h>

static int
clock_ms(uint64_t *ms)
{
	struct api_timeinfo	time;

	if (sysTimeInfo(&time) != 0) {
		return (-1);
	}
	*ms = time.uptime_sec * 1000 + time.uptime_nsec / 1000000;
	return (0);
}

unsigned
gameFPS(const game_t *g)
{
	return (g->fps);
}

uint32_t
gameRandom(uint32_t limit)
{
	static uint32_t	seed;

	if (!seed) {
		if (sysRandom(&seed, sizeof(seed)) < 0 || !seed) {
			seed = (uint32_t)procGetpid() | 1U;
		}
	}
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return ((uint64_t)seed * limit >> 32);
}

static void
simulate(struct game_window *win, const struct game_app *app, void *state)
{
	struct game_input	*in;
	int			action;

	in = &win->input;
	if (in->pressed[GAME_KEY_P]) {
		win->paused = !win->paused;
		win->dirty = 1;
	} else if (win->paused) {
		if (in->pressed[GAME_KEY_ESC]) {
			win->closed = 1;
		}
	} else if (win->focused) {
		action = app->step(state, in);
		if (action == GAME_QUIT) {
			win->closed = 1;
		} else if (action == GAME_REDRAW) {
			win->dirty = 1;
		}
	}
	memset(in->pressed, 0, sizeof(in->pressed));
	in->clicked = 0;
}

static int
paint(struct game_window *win, const struct game_app *app, void *state)
{
	game_t	*g;

	if (win->waiting || (!win->dirty && !win->request)) {
		return (0);
	}
	if (win->request) {
		return (game_present(win));
	}
	g = &win->canvas;
	libgInvalidateAll(g->ui);
	if (libgBegin(g->ui, GAME_INK) || app->draw(g, state)) {
		return (-1);
	}
	if (win->paused || !win->focused) {
		gameBanner(g, GAME_MINT, "Paused", win->paused ?
		    "P   Resume     Esc   Quit" : "Return to resume");
	}
	if (libgPresent(g->ui) != LIBG_OK) {
		return (-1);
	}
	return (game_present(win));
}

static int
run_loop(struct game_window *win, const struct game_app *app, void *state)
{
	uint64_t	next, now, sample;
	int		timeout;

	if (clock_ms(&next)) {
		return (-1);
	}
	sample = next;
	next += GAME_STEP_MS;
	while (!win->closed) {
		if (paint(win, app, state) || clock_ms(&now)) {
			return (-1);
		}
		timeout = now < next ? (int)(next - now) : 0;
		if ((!win->focused || win->paused) && !win->request &&
		    !win->dirty) {
			timeout = -1;
		}
		if (game_poll(win, timeout) || clock_ms(&now)) {
			return (-1);
		}
		if (now - sample >= 1000) {
			win->canvas.fps = win->canvas.frames * 1000ULL /
			    (now - sample);
			win->canvas.frames = 0;
			sample = now;
		}
		if (timeout < 0) {
			next = now;
		} else if (now > next + 4 * GAME_STEP_MS) {
			next = now - 4 * GAME_STEP_MS;
		}
		while (now >= next && !win->closed) {
			simulate(win, app, state);
			next += GAME_STEP_MS;
		}
	}
	return (0);
}

int
gameRun(const struct game_app *app, void *state)
{
	struct game_window	win;
	int			result;

	if (!app || !app->title || !app->step || !app->draw ||
	    app->width < 1 || app->width > INT16_MAX ||
	    app->height < 1 || app->height > INT16_MAX) {
		return (1);
	}
	memset(&win, 0, sizeof(win));
	result = game_open(&win, app);
	if (result == 0) {
		result = run_loop(&win, app, state);
	}
	if (result != 0) {
		fprintf(stderr, "%s failed to open or draw its window\n",
		    app->title);
	}
	game_close(&win);
	return (result != 0);
}
