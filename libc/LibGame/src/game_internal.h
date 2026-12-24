/* !DEFINES!

$define %type game as logical ARGB drawing target
$define %type game_window as Sprot presentation and input state
$define %func game_open as function with args struct game_window *,
	const struct game_app *
$define %func game_close as procedure with args struct game_window *
$define %func game_poll as function with args struct game_window *, int
$define %func game_present as function with args struct game_window *
$define %func game_scale as procedure with args uint32_t *, int, int, int,
	const uint32_t *, int, int

*/

/* !SPACE!

$space %internal game, game_window, game_open, game_close, game_poll
$space %internal game_present, game_scale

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

#ifndef GAME_INTERNAL_H
#define GAME_INTERNAL_H

#include <libg.h>
#include <libgame.h>
#include <sprot/client.h>

struct game {
	libg_context_t	*ui;
	uint32_t	*pixels;
	int		width, height;
	unsigned	fps, frames;
};

struct game_window {
	game_t			canvas;
	struct game_input	input;
	libg_rect_t		view;
	sprot_connection_t	*conn;
	sprot_surface_t		*surface;
	uint32_t		serial;
	int			focused, paused, closed;
	int			dirty, waiting, request;
};

int	game_open(struct game_window *win, const struct game_app *app);
void	game_close(struct game_window *win);
int	game_poll(struct game_window *win, int timeout);
int	game_present(struct game_window *win);
void	game_scale(uint32_t *dst, int pitch, int width, int height,
	    const uint32_t *src, int sw, int sh);

#endif
