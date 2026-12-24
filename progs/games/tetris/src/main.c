/* !DEFINES!

$define %type shape as three by three occupancy pattern and tint
$define %type puzzle as playfield, shuffled piece bag and active piece
$define %func occupied as function with args int, int, int, int
$define %func fits as function with args const struct puzzle *, int, int, int
$define %func take as function with args struct puzzle *
$define %func spawn as procedure with args struct puzzle *
$define %func reset as procedure with args struct puzzle *
$define %func rotate as function with args struct puzzle *, int
$define %func landing as function with args const struct puzzle *
$define %func clear_rows as function with args struct puzzle *
$define %func settle as procedure with args struct puzzle *
$define %func lock_piece as procedure with args struct puzzle *
$define %func step as function with args void *, const struct game_input *
$define %func block as procedure with args game_t *, int, int, int, int
$define %func draw as function with args game_t *, void *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal shape, puzzle, occupied, fits, take, spawn, reset, rotate
$space %internal landing, clear_rows, settle, lock_piece, step, block, draw
$space %internal shapes, offsets, app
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

#include <libgame.h>
#include <native.h>
#include <stdio.h>
#include <string.h>

#define COLS	12
#define ROWS	18
#define LEFT	200
#define TOP	56
#define TILE	20

struct shape {
	const char	*pattern;
	uint32_t	color;
};

static const struct shape shapes[] = {
	{ "..." "###" "...", GAME_GOLD },
	{ ".#." ".##" "...", GAME_MINT },
	{ ".#." "###" "...", 0xffff9174U },
	{ "##." ".##" "...", 0xff74cdffU },
	{ "#.." "###" "...", 0xffb49bffU },
	{ ".#." "###" ".#.", 0xffff84bdU },
	{ "#.#" "###" "...", 0xff99dc71U },
	{ "#.." "##." ".##", 0xff62a7ffU },
	{ ".#." ".#." "###", 0xffffb453U },
	{ "##." "###" "...", 0xff57dabdU }
};

#define PIECES	(sizeof(shapes) / sizeof(shapes[0]))

struct puzzle {
	uint8_t		field[ROWS][COLS];
	int		bag[PIECES];
	int		left, active, next, x, y, rotation;
	int		fall, contact, repeat, direction, lost;
	unsigned	score, rows, chain;
};

static int
occupied(int piece, int rotation, int x, int y)
{
	const char	*p;

	p = shapes[piece].pattern;
	switch (rotation) {
	case 1:
		return (p[(2 - x) * 3 + y] == '#');
	case 2:
		return (p[(2 - y) * 3 + 2 - x] == '#');
	case 3:
		return (p[x * 3 + 2 - y] == '#');
	default:
		return (p[y * 3 + x] == '#');
	}
}

static int
fits(const struct puzzle *p, int x, int y, int rotation)
{
	int	i, j;

	for (j = 0; j < 3; j++) {
		for (i = 0; i < 3; i++) {
			if (!occupied(p->active, rotation, i, j)) {
				continue;
			}
			if (x + i < 0 || x + i >= COLS || y + j < 0 ||
			    y + j >= ROWS || p->field[y + j][x + i]) {
				return (0);
			}
		}
	}
	return (1);
}

static int
take(struct puzzle *p)
{
	int	i, piece;

	if (!p->left) {
		p->left = PIECES;
		for (i = 0; i < p->left; i++) {
			p->bag[i] = i;
		}
	}
	i = gameRandom(p->left);
	piece = p->bag[i];
	p->bag[i] = p->bag[--p->left];
	return (piece);
}

static void
spawn(struct puzzle *p)
{
	p->active = p->next;
	p->next = take(p);
	p->x = COLS / 2 - 1;
	p->y = p->rotation = 0;
	p->fall = p->contact = p->repeat = p->direction = 0;
	p->lost = !fits(p, p->x, p->y, 0);
}

static void
reset(struct puzzle *p)
{
	memset(p, 0, sizeof(*p));
	p->next = take(p);
	spawn(p);
}

static const int offsets[] = { 0, -1, 1, -2, 2 };

static int
rotate(struct puzzle *p, int turn)
{
	int	i, x, rotation;

	rotation = (p->rotation + turn + 4) % 4;
	for (i = 0; i < 5; i++) {
		x = p->x + offsets[i];
		if (fits(p, x, p->y, rotation)) {
			p->x = x;
			p->rotation = rotation;
			return (1);
		}
	}
	return (0);
}

static int
landing(const struct puzzle *p)
{
	int	y;

	y = p->y;
	while (fits(p, p->x, y + 1, p->rotation)) {
		y++;
	}
	return (y);
}

static int
clear_rows(struct puzzle *p)
{
	int	x, y, full;

	full = 0;
	for (y = 0; y < ROWS; y++) {
		for (x = 0; x < COLS && p->field[y][x]; x++) {
			/* Scan to the first gap. */
		}
		if (x == COLS) {
			memset(p->field[y], 0, sizeof(p->field[y]));
			full++;
		}
	}
	return (full);
}

static void
settle(struct puzzle *p)
{
	int	x, y, write;

	for (x = 0; x < COLS; x++) {
		write = ROWS - 1;
		for (y = ROWS - 1; y >= 0; y--) {
			if (p->field[y][x]) {
				p->field[write--][x] = p->field[y][x];
			}
		}
		while (write >= 0) {
			p->field[write--][x] = 0;
		}
	}
}

static void
lock_piece(struct puzzle *p)
{
	int	i, j, full;

	for (j = 0; j < 3; j++) {
		for (i = 0; i < 3; i++) {
			if (occupied(p->active, p->rotation, i, j)) {
				p->field[p->y + j][p->x + i] = p->active + 1;
			}
		}
	}
	p->chain = 0;
	while ((full = clear_rows(p)) != 0) {
		p->chain++;
		p->rows += full;
		p->score += 100U * full * full * p->chain;
		settle(p);
	}
	spawn(p);
}

static int
step(void *state, const struct game_input *in)
{
	struct puzzle	*p;
	const uint8_t	*key;
	int		dir, speed, dirty;

	p = state;
	key = in->pressed;
	if (key[GAME_KEY_ESC]) {
		return (GAME_QUIT);
	}
	if (key[GAME_KEY_R] || (p->lost && key[GAME_KEY_SPACE])) {
		reset(p);
		return (GAME_REDRAW);
	}
	if (p->lost) {
		return (GAME_IDLE);
	}
	dirty = 0;
	if (key[GAME_KEY_UP] || key[GAME_KEY_Z]) {
		dirty = rotate(p, key[GAME_KEY_UP] ? 1 : -1);
	}
	dir = (key[GAME_KEY_RIGHT] || in->down[GAME_KEY_RIGHT]) -
	    (key[GAME_KEY_LEFT] || in->down[GAME_KEY_LEFT]);
	if (dir != p->direction || key[GAME_KEY_RIGHT] || key[GAME_KEY_LEFT]) {
		p->direction = dir;
		p->repeat = 0;
	}
	if (dir && (p->repeat == 0 ||
	    (p->repeat >= 8 && p->repeat % 2 == 0))) {
		if (fits(p, p->x + dir, p->y, p->rotation)) {
			p->x += dir;
			dirty = 1;
		}
	}
	p->repeat++;
	if (key[GAME_KEY_SPACE]) {
		p->y = landing(p);
		lock_piece(p);
		return (GAME_REDRAW);
	}
	speed = p->rows < 48 ? 30 - 3 * (int)(p->rows / 6) : 6;
	if (in->down[GAME_KEY_DOWN] || key[GAME_KEY_DOWN]) {
		speed = 2;
	}
	if (!fits(p, p->x, p->y + 1, p->rotation)) {
		if (++p->contact >= 14) {
			lock_piece(p);
			return (GAME_REDRAW);
		}
	} else {
		p->contact = 0;
		if (++p->fall >= speed) {
			p->fall = 0;
			p->y++;
			dirty = 1;
		}
	}
	return (dirty ? GAME_REDRAW : GAME_IDLE);
}

static void
block(game_t *g, int x, int y, int piece, int ghost)
{
	uint32_t	color;

	color = shapes[piece].color;
	if (ghost) {
		gameBox(g, x + 1, y + 1, 18, 18, 5, color);
		gameBox(g, x + 2, y + 2, 16, 16, 4, GAME_PANEL);
	} else {
		gameBox(g, x + 1, y + 1, 18, 18, 5, color);
		gameBox(g, x + 4, y + 3, 12, 3, 1, 0x80ffffffU);
		gameBox(g, x + 4, y + 15, 12, 3, 1, 0x37001226U);
	}
}

static int
draw(game_t *g, void *state)
{
	char			label[64];
	const struct puzzle	*p;
	int			x, y, px, py, shadow, next;

	p = state;
	snprintf(label, sizeof(label), "Rows %u     /     Score %u",
	    p->rows, p->score);
	gameFrame(g, GAME_GOLD, "Cascade", label,
	    "Left / Right    Move       Down    Fall       Space    Drop"
	    "       P    Pause       R    Reset       Esc    Quit");
	gameBox(g, LEFT - 4, TOP - 4, 248, 368, 8, GAME_EDGE);
	gameBox(g, LEFT, TOP, 240, 360, 4, 0xff111c31U);
	for (y = 0; y < ROWS; y++) {
		for (x = 0; x < COLS; x++) {
			px = LEFT + x * TILE;
			py = TOP + y * TILE;
			if (p->field[y][x]) {
				block(g, px, py, p->field[y][x] - 1, 0);
			} else {
				gameBox(g, px + 9, py + 9, 2, 2, 0, GAME_EDGE);
			}
		}
	}
	gameBox(g, 28, 74, 138, 134, 14, GAME_PANEL);
	gameCenter(g, 97, 100, 15, GAME_MUTED, "NEXT");
	next = p->next;
	shadow = landing(p);
	for (y = 0; y < 3; y++) {
		for (x = 0; x < 3; x++) {
			if (occupied(next, 0, x, y)) {
				block(g, 67 + x * TILE, 126 + y * TILE,
				    next, 0);
			}
			if (p->lost ||
			    !occupied(p->active, p->rotation, x, y)) {
				continue;
			}
			px = LEFT + (p->x + x) * TILE;
			py = TOP + (shadow + y) * TILE;
			block(g, px, py, p->active, 1);
			py = TOP + (p->y + y) * TILE;
			block(g, px, py, p->active, 0);
		}
	}
	gameCenter(g, 97, 254, 15, GAME_MUTED, "CHAIN");
	snprintf(label, sizeof(label), "x%u", p->chain);
	gameCenter(g, 97, 292, 34, GAME_GOLD, label);
	gameText(g, 467, 85, 15, GAME_GOLD, "ROTATE");
	gameText(g, 467, 112, 16, GAME_TEXT, "Up    Clockwise");
	gameText(g, 467, 137, 16, GAME_TEXT, "Z      Reverse");
	gameText(g, 467, 224, 15, GAME_GOLD, "CHAIN BONUS");
	gameText(g, 467, 253, 15, GAME_MUTED, "Clear a row to");
	gameText(g, 467, 275, 15, GAME_MUTED, "release the tiles.");
	gameText(g, 467, 307, 15, GAME_MUTED, "Each extra wave");
	gameText(g, 467, 329, 15, GAME_MUTED, "multiplies points.");
	if (p->lost) {
		gameBanner(g, GAME_GOLD, "Stack full", "Space   Try again");
	}
	return (0);
}

static const struct game_app app = {
	"Cascade", 640, 464, step, draw
};

int
main(int argc, char **argv, char **envp)
{
	struct puzzle	p;

	(void)argc;
	(void)argv;
	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	reset(&p);
	return (gameRun(&app, &p));
}
