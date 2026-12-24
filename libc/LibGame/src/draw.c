/* !DEFINES!

$define %type game_t as logical ARGB drawing target
$define %func game_scale as procedure with args uint32_t *, int, int, int,
	const uint32_t *, int, int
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

*/

/* !SPACE!

$space %internal game_scale
$space %export gameBox, gameLine, gameDisk, gameText, gameCenter
$space %export gameFrame, gameBanner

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

#include <string.h>

void
game_scale(uint32_t *dst, int pitch, int width, int height,
    const uint32_t *src, int sw, int sh)
{
	const uint32_t	*row;
	uint32_t	*out;
	int		x, y, sx, sy, last, step, rem, error;

	last = -1;
	step = sw / width;
	rem = sw % width;
	for (y = 0; y < height; y++) {
		sy = (int64_t)y * sh / height;
		row = src + sy * sw;
		out = dst + y * pitch;
		if (sy == last) {
			memcpy(out, out - pitch, width * sizeof(*out));
		} else if (sw == width) {
			memcpy(out, row, width * sizeof(*out));
		} else {
			sx = error = 0;
			for (x = 0; x < width; x++) {
				out[x] = row[sx];
				sx += step;
				error += rem;
				if (error >= width) {
					sx++;
					error -= width;
				}
			}
		}
		last = sy;
	}
}

void
gameBox(game_t *g, int x, int y, int w, int h, int radius, uint32_t color)
{
	libg_rect_t	r;

	r.x = x;
	r.y = y;
	r.width = w;
	r.height = h;
	libgFillRoundRect(g->ui, r, radius, color);
}

void
gameLine(game_t *g, int x1, int y1, int x2, int y2, uint32_t color)
{
	libgLine(g->ui, x1, y1, x2, y2, color);
}

void
gameDisk(game_t *g, int x, int y, int radius, uint32_t color)
{
	libgFillCircle(g->ui, x, y, radius, color);
}

void
gameText(game_t *g, int x, int y, int size, uint32_t color, const char *text)
{
	libgTextPx(g->ui, x, y, text, color, size);
}

void
gameCenter(game_t *g, int x, int y, int size, uint32_t color, const char *text)
{
	int	w, h;

	libgMeasureText(g->ui, text, size, &w, &h);
	gameText(g, x - w / 2, y - h / 2, size, color, text);
}

void
gameFrame(game_t *g, uint32_t accent, const char *title, const char *status,
    const char *help)
{
	int	w, h;

	gameBox(g, 18, 17, 5, 22, 2, accent);
	gameText(g, 33, 12, 23, GAME_TEXT, title);
	libgMeasureText(g->ui, status, 16, &w, &h);
	gameText(g, g->width - w - 20, 28 - h / 2, 16, accent, status);
	gameLine(g, 18, g->height - 40, g->width - 19, g->height - 40,
	    GAME_EDGE);
	gameCenter(g, g->width / 2, g->height - 21, 14, GAME_MUTED, help);
}

void
gameBanner(game_t *g, uint32_t accent, const char *title, const char *hint)
{
	int	x, y;

	x = g->width / 2;
	y = g->height / 2;
	gameBox(g, 0, 0, g->width, g->height, 0, 0x82040a16U);
	gameBox(g, x - 176, y - 57, 352, 114, 16, GAME_PANEL);
	gameBox(g, x - 23, y - 47, 46, 4, 2, accent);
	gameCenter(g, x, y - 14, 27, GAME_TEXT, title);
	gameCenter(g, x, y + 24, 16, accent, hint);
}
