/* !DEFINES!

$define %type game_t as opaque drawing canvas
$define %type game_key as physical keyboard usages
$define %type game_action as simulation step result
$define %type game_input as current controls and single step impulses
$define %type game_app as window settings and game callbacks
$define %func gameRun as function with args const struct game_app *, void *
$define %func gameFPS as function with args const game_t *
$define %func gameRandom as function with args uint32_t
$define %func gameBox as procedure with args game_t *, int, int, int, int,
	int, uint32_t
$define %func gameLine as procedure with args game_t *, int, int, int, int,
	uint32_t
$define %func gameDisk as procedure with args game_t *, int, int, int, uint32_t
$define %func gameText as procedure with args game_t *, int, int, int,
	uint32_t, const char *
$define %func gameCenter as procedure with args game_t *, int, int, int,
	uint32_t, const char *
$define %func gameFrame as procedure with args game_t *, uint32_t,
	const char *, const char *, const char *
$define %func gameBanner as procedure with args game_t *, uint32_t,
	const char *, const char *
$define %func gameLoad as function with args const char *, void *, size_t
$define %func gameSave as function with args const char *, const void *, size_t

*/

/* !SPACE!

$space %export game_t, game_key, game_action, game_input, game_app
$space %export gameRun, gameFPS, gameRandom, gameBox, gameLine, gameDisk
$space %export gameText, gameCenter, gameFrame, gameBanner, gameLoad, gameSave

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

#ifndef LIBGAME_H
#define LIBGAME_H

#include <stddef.h>
#include <stdint.h>

#define GAME_API	__attribute__((visibility("default")))
#define GAME_STEP_MS	20
#define GAME_LEFT	1U
#define GAME_RIGHT	2U
#define GAME_INK	0xff0b1120U
#define GAME_PANEL	0xff19253bU
#define GAME_EDGE	0xff33455eU
#define GAME_TEXT	0xfff2f7fdU
#define GAME_MUTED	0xffa5bad4U
#define GAME_MINT	0xff58ebbfU
#define GAME_BLUE	0xff78baffU
#define GAME_GOLD	0xffffcf67U
#define GAME_RED	0xffff737fU
typedef struct game game_t;

enum game_key {
	GAME_KEY_A = 0x04,
	GAME_KEY_D = 0x07,
	GAME_KEY_F = 0x09,
	GAME_KEY_P = 0x13,
	GAME_KEY_R = 0x15,
	GAME_KEY_S = 0x16,
	GAME_KEY_W = 0x1a,
	GAME_KEY_Z = 0x1d,
	GAME_KEY_1 = 0x1e,
	GAME_KEY_2 = 0x1f,
	GAME_KEY_3 = 0x20,
	GAME_KEY_ENTER = 0x28,
	GAME_KEY_ESC = 0x29,
	GAME_KEY_SPACE = 0x2c,
	GAME_KEY_RIGHT = 0x4f,
	GAME_KEY_LEFT = 0x50,
	GAME_KEY_DOWN = 0x51,
	GAME_KEY_UP = 0x52
};

enum game_action {
	GAME_QUIT = -1,
	GAME_IDLE,
	GAME_REDRAW
};

struct game_input {
	uint8_t		down[256], pressed[256];
	int		x, y, click_x, click_y;
	uint32_t	buttons, clicked;
};

struct game_app {
	const char	*title;
	int		width, height;
	int		(*step)(void *, const struct game_input *);
	int		(*draw)(game_t *, void *);
};

GAME_API int	gameRun(const struct game_app *app, void *state);
GAME_API unsigned gameFPS(const game_t *g);
GAME_API uint32_t gameRandom(uint32_t limit);

GAME_API void	gameBox(game_t *g, int x, int y, int w, int h, int radius,
		    uint32_t color);
GAME_API void	gameLine(game_t *g, int x1, int y1, int x2, int y2,
		    uint32_t color);
GAME_API void	gameDisk(game_t *g, int x, int y, int radius, uint32_t color);
GAME_API void	gameText(game_t *g, int x, int y, int size, uint32_t color,
		    const char *text);
GAME_API void	gameCenter(game_t *g, int x, int y, int size, uint32_t color,
		    const char *text);
GAME_API void	gameFrame(game_t *g, uint32_t accent, const char *title,
		    const char *status, const char *help);
GAME_API void	gameBanner(game_t *g, uint32_t accent, const char *title,
		    const char *hint);
GAME_API int	gameLoad(const char *id, void *data, size_t size);
GAME_API int	gameSave(const char *id, const void *data, size_t size);

#endif
