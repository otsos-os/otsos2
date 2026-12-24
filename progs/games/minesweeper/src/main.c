/* !DEFINES!

$define %type layout as field dimensions, mine count and tile size
$define %type board as mine layout, cursor and round progress
$define %func reset as procedure with args struct board *, int
$define %func index_at as function with args const struct board *, int, int
$define %func pointer_cell as function with args const struct board *, int, int
$define %func neighbors as function with args const struct board *, int,
	int *
$define %func plant as procedure with args struct board *, int
$define %func reveal as procedure with args struct board *, int
$define %func open_cell as procedure with args struct board *, int
$define %func flag as procedure with args struct board *, int
$define %func step as function with args void *, const struct game_input *
$define %func draw_tile as procedure with args game_t *, const struct board *,
	int
$define %func draw as function with args game_t *, void *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal layout, board, levels, reset, index_at, pointer_cell
$space %internal neighbors, plant, reveal, open_cell, flag, step
$space %internal number_color, draw_tile, draw, app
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

#define MAX_CELLS	(24 * 14)
#define MINE		1
#define OPEN		2
#define FLAG		4

struct layout {
	int	cols, rows, mines, tile;
};

struct board {
	uint8_t		cells[MAX_CELLS], counts[MAX_CELLS];
	struct layout	layout;
	int		level, left, top, total, cursor, hover;
	int		started, flags, remaining, exploded;
	unsigned	ticks;
};

static const struct layout levels[] = {
	{ 10, 10, 12, 36 }, { 16, 12, 32, 30 }, { 24, 14, 65, 25 }
};

static void
reset(struct board *b, int level)
{
	const struct layout	*l;

	memset(b, 0, sizeof(*b));
	b->level = level;
	b->layout = levels[level];
	l = &b->layout;
	b->total = l->cols * l->rows;
	b->remaining = b->total - l->mines;
	b->left = 320 - l->cols * l->tile / 2;
	b->top = 236 - l->rows * l->tile / 2;
	b->cursor = l->rows / 2 * l->cols + l->cols / 2;
	b->exploded = b->hover = -1;
}

static int
index_at(const struct board *b, int x, int y)
{
	if (x < 0 || x >= b->layout.cols || y < 0 || y >= b->layout.rows) {
		return (-1);
	}
	return (y * b->layout.cols + x);
}

static int
pointer_cell(const struct board *b, int x, int y)
{
	if (x < b->left || y < b->top) {
		return (-1);
	}
	return (index_at(b, (x - b->left) / b->layout.tile,
	    (y - b->top) / b->layout.tile));
}

static int
neighbors(const struct board *b, int cell, int *out)
{
	int	x, y, dx, dy, i, n;

	x = cell % b->layout.cols;
	y = cell / b->layout.cols;
	n = 0;
	for (dy = -1; dy <= 1; dy++) {
		for (dx = -1; dx <= 1; dx++) {
			i = index_at(b, x + dx, y + dy);
			if (i >= 0 && i != cell) {
				out[n++] = i;
			}
		}
	}
	return (n);
}

static void
plant(struct board *b, int first)
{
	int	near[8];
	int	x, y, dx, dy, i, j, n, available, left;

	x = first % b->layout.cols;
	y = first / b->layout.cols;
	available = b->total - neighbors(b, first, near) - 1;
	left = b->layout.mines;
	for (i = 0; i < b->total && left; i++) {
		dx = i % b->layout.cols - x;
		dy = i / b->layout.cols - y;
		if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
			continue;
		}
		if ((int)gameRandom(available--) >= left) {
			continue;
		}
		left--;
		b->cells[i] |= MINE;
		n = neighbors(b, i, near);
		for (j = 0; j < n; j++) {
			b->counts[near[j]]++;
		}
	}
	b->started = 1;
}

static void
reveal(struct board *b, int cell)
{
	int	queue[MAX_CELLS], near[8];
	int	head, end, i, n;

	if (b->cells[cell] & (FLAG | OPEN)) {
		return;
	}
	if (b->cells[cell] & MINE) {
		b->exploded = cell;
		return;
	}
	head = end = 0;
	b->cells[cell] |= OPEN;
	queue[end++] = cell;
	while (head < end) {
		cell = queue[head++];
		b->remaining--;
		if (b->counts[cell]) {
			continue;
		}
		n = neighbors(b, cell, near);
		for (i = 0; i < n; i++) {
			if (!(b->cells[near[i]] & (OPEN | FLAG))) {
				b->cells[near[i]] |= OPEN;
				queue[end++] = near[i];
			}
		}
	}
}

static void
open_cell(struct board *b, int cell)
{
	int	near[8];
	int	i, n, flags;

	if (b->cells[cell] & FLAG) {
		return;
	}
	if (!b->started) {
		plant(b, cell);
	}
	if (!(b->cells[cell] & OPEN)) {
		reveal(b, cell);
		return;
	}
	n = neighbors(b, cell, near);
	flags = 0;
	for (i = 0; i < n; i++) {
		flags += (b->cells[near[i]] & FLAG) != 0;
	}
	if (flags == b->counts[cell]) {
		for (i = 0; i < n && b->exploded < 0; i++) {
			reveal(b, near[i]);
		}
	}
}

static void
flag(struct board *b, int cell)
{
	if (!(b->cells[cell] & OPEN)) {
		b->cells[cell] ^= FLAG;
		b->flags += b->cells[cell] & FLAG ? 1 : -1;
	}
}

static int
step(void *state, const struct game_input *in)
{
	struct board	*b;
	const uint8_t	*key;
	int		i, x, y, cell, dirty;

	b = state;
	key = in->pressed;
	if (key[GAME_KEY_ESC]) {
		return (GAME_QUIT);
	}
	for (i = 0; i < 3; i++) {
		if (key[GAME_KEY_1 + i]) {
			reset(b, i);
			return (GAME_REDRAW);
		}
	}
	if (key[GAME_KEY_R]) {
		reset(b, b->level);
		return (GAME_REDRAW);
	}
	if (!b->remaining || b->exploded >= 0) {
		return (GAME_IDLE);
	}
	dirty = b->started && ++b->ticks % (1000 / GAME_STEP_MS) == 0;
	cell = pointer_cell(b, in->x, in->y);
	if (cell != b->hover) {
		b->hover = cell;
		if (cell >= 0) {
			b->cursor = cell;
			dirty = 1;
		}
	}
	x = b->cursor % b->layout.cols;
	y = b->cursor / b->layout.cols;
	x += key[GAME_KEY_RIGHT] - key[GAME_KEY_LEFT];
	y += key[GAME_KEY_DOWN] - key[GAME_KEY_UP];
	cell = index_at(b, x, y);
	if (cell >= 0 && cell != b->cursor) {
		b->cursor = cell;
		dirty = 1;
	}
	cell = pointer_cell(b, in->click_x, in->click_y);
	if (in->clicked && cell >= 0) {
		b->cursor = cell;
	}
	if (key[GAME_KEY_F] || (cell >= 0 && (in->clicked & GAME_RIGHT))) {
		flag(b, b->cursor);
		dirty = 1;
	} else if (key[GAME_KEY_SPACE] || key[GAME_KEY_ENTER] ||
	    (cell >= 0 && (in->clicked & GAME_LEFT))) {
		open_cell(b, b->cursor);
		dirty = 1;
	}
	return (dirty ? GAME_REDRAW : GAME_IDLE);
}

static const uint32_t number_color[] = {
	GAME_INK, GAME_BLUE, GAME_MINT, GAME_GOLD, 0xffc29dffU,
	GAME_RED, 0xff67ebfaU, 0xfffd99c7U, GAME_TEXT
};

static void
draw_tile(game_t *g, const struct board *b, int i)
{
	uint32_t	back;
	int		x, y, size, cell, number;
	char		label[2];

	size = b->layout.tile;
	x = b->left + i % b->layout.cols * size;
	y = b->top + i / b->layout.cols * size;
	cell = b->cells[i];
	number = b->counts[i];
	back = cell & OPEN ? 0xff101d2eU : 0xff30445dU;
	if (i == b->cursor && b->exploded < 0 && b->remaining) {
		gameBox(g, x, y, size, size, 5, GAME_BLUE);
		back = 0xff1b3755U;
	}
	if (i == b->exploded) {
		back = GAME_RED;
	}
	gameBox(g, x + 2, y + 2, size - 4, size - 4, 4, back);
	x += size / 2;
	y += size / 2;
	if ((cell & MINE) && b->exploded >= 0 && !(cell & FLAG)) {
		gameDisk(g, x, y, 6, GAME_INK);
		gameLine(g, x - 8, y, x + 8, y, GAME_INK);
		gameLine(g, x, y - 8, x, y + 8, GAME_INK);
		gameDisk(g, x - 2, y - 2, 1, GAME_TEXT);
	} else if ((cell & FLAG) || (!b->remaining && (cell & MINE))) {
		gameBox(g, x - 5, y - 7, 2, 15, 1, GAME_TEXT);
		gameBox(g, x - 3, y - 7, 10, 7, 2, GAME_GOLD);
		gameBox(g, x - 7, y + 6, 8, 2, 1, GAME_TEXT);
		if (b->exploded >= 0 && !(cell & MINE)) {
			gameLine(g, x - 8, y - 8, x + 8, y + 8, GAME_RED);
			gameLine(g, x + 8, y - 8, x - 8, y + 8, GAME_RED);
		}
	} else if ((cell & OPEN) && number) {
		label[0] = '0' + number;
		label[1] = '\0';
		gameCenter(g, x, y, 18, number_color[number], label);
	}
}

static int
draw(game_t *g, void *state)
{
	char			status[80];
	const struct board	*b;
	const char		*help;
	uint32_t		accent;
	int			i;

	b = state;
	accent = GAME_BLUE;
	help = "1-3   Size    Click / Space   Open    RMB / F   Flag"
	    "    P   Pause    R   Reset    Esc   Quit";
	snprintf(status, sizeof(status), "Mines %d     /     Flags %d"
	    "     /     %u s", b->layout.mines, b->flags,
	    b->ticks / (1000 / GAME_STEP_MS));
	if (b->exploded >= 0 || !b->remaining) {
		accent = b->exploded >= 0 ? GAME_RED : GAME_MINT;
		help = b->exploded >= 0 ? "Mine hit     /     R   Try again" :
		    "Field cleared     /     R   Play again";
	}
	gameFrame(g, accent, "Minesweeper", status, help);
	for (i = 0; i < b->total; i++) {
		draw_tile(g, b, i);
	}
	return (0);
}

static const struct game_app app = {
	"Minesweeper", 640, 464, step, draw
};

int
main(int argc, char **argv, char **envp)
{
	struct board	b;

	(void)argc;
	(void)argv;
	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	reset(&b, 1);
	return (gameRun(&app, &b));
}
