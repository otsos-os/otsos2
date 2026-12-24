/* !DEFINES!

$define %type snake as circular body, occupancy map and turn queue
$define %func place_food as procedure with args struct snake *
$define %func reset as procedure with args struct snake *
$define %func turn as procedure with args struct snake *, int
$define %func advance as procedure with args struct snake *
$define %func step as function with args void *, const struct game_input *
$define %func draw as function with args game_t *, void *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal snake, dx, dy, arrows, wasd, place_food, reset, turn
$space %internal advance, step, draw, app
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

#define COLS	30
#define ROWS	18
#define CELLS	(COLS * ROWS)
#define BONUS	38

struct snake {
	int	body[CELLS];
	uint8_t	used[CELLS];
	int	head, length, dir, queue[2], queued;
	int	food, gold, score, delay, ticks;
	int	running, lost;
};

static const int dx[] = { 1, 0, -1, 0 };
static const int dy[] = { 0, 1, 0, -1 };
static const int arrows[] = {
	GAME_KEY_RIGHT, GAME_KEY_DOWN, GAME_KEY_LEFT, GAME_KEY_UP
};
static const int wasd[] = { GAME_KEY_D, GAME_KEY_S, GAME_KEY_A, GAME_KEY_W };

static void
place_food(struct snake *s)
{
	int	i, free_index;

	s->food = -1;
	if (s->length == CELLS) {
		return;
	}
	free_index = gameRandom(CELLS - s->length);
	for (i = 0; i < CELLS; i++) {
		if (!s->used[i] && free_index-- == 0) {
			s->food = i;
			break;
		}
	}
	s->gold = (s->length - 4) % 5 == 4 ? BONUS : 0;
}

static void
reset(struct snake *s)
{
	int	i;

	memset(s, 0, sizeof(*s));
	s->length = 4;
	s->delay = 8;
	for (i = 0; i < s->length; i++) {
		s->body[i] = COLS * (ROWS / 2) + COLS / 2 - i;
		s->used[s->body[i]] = 1;
	}
	place_food(s);
}

static void
turn(struct snake *s, int dir)
{
	int	last;

	last = s->queued ? s->queue[s->queued - 1] : s->dir;
	if (dir == (last + 2) % 4) {
		return;
	}
	s->running = 1;
	if (last != dir && s->queued < 2) {
		s->queue[s->queued++] = dir;
	}
}

static void
advance(struct snake *s)
{
	int	x, y, next, tail;

	if (s->queued) {
		s->dir = s->queue[0];
		s->queue[0] = s->queue[1];
		s->queued--;
	}
	x = s->body[s->head] % COLS + dx[s->dir];
	y = s->body[s->head] / COLS + dy[s->dir];
	next = y * COLS + x;
	tail = s->body[(s->head + s->length - 1) % CELLS];
	if (x < 0 || x >= COLS || y < 0 || y >= ROWS ||
	    (s->used[next] && next != tail)) {
		s->lost = 1;
		return;
	}
	s->head = (s->head + CELLS - 1) % CELLS;
	s->body[s->head] = next;
	if (next == s->food) {
		s->length++;
		s->score += s->gold ? 30 : 10;
		if ((s->length - 4) % 5 == 0 && s->delay > 3) {
			s->delay--;
		}
		s->used[next] = 1;
		place_food(s);
	} else {
		s->used[tail] = 0;
		s->used[next] = 1;
		if (s->gold) {
			s->gold--;
		}
	}
}

static int
step(void *state, const struct game_input *in)
{
	struct snake	*s;
	int		i, start;

	s = state;
	if (in->pressed[GAME_KEY_ESC]) {
		return (GAME_QUIT);
	}
	start = in->pressed[GAME_KEY_SPACE] || in->pressed[GAME_KEY_ENTER];
	if (in->pressed[GAME_KEY_R] ||
	    (start && (s->lost || s->length == CELLS))) {
		reset(s);
		return (GAME_REDRAW);
	}
	if (s->lost || s->length == CELLS) {
		return (GAME_IDLE);
	}
	for (i = 0; i < 4; i++) {
		if (in->pressed[arrows[i]] || in->pressed[wasd[i]]) {
			turn(s, i);
		}
	}
	if (start) {
		s->running = 1;
	}
	if (!s->running || ++s->ticks < s->delay) {
		return (GAME_IDLE);
	}
	s->ticks = 0;
	advance(s);
	return (GAME_REDRAW);
}

static int
draw(game_t *g, void *state)
{
	char			status[72];
	const struct snake	*s;
	uint32_t		color;
	int			i, cell, x, y, vx, vy;

	s = state;
	snprintf(status, sizeof(status), "Length %d     /     Score %d",
	    s->length, s->score);
	gameFrame(g, GAME_MINT, "Snake", status,
	    "Arrows or WASD    Steer       Gold fruit    +30       P    Pause"
	    "       R    Reset       Esc    Quit");
	gameBox(g, 18, 54, 604, 364, 8, GAME_EDGE);
	gameBox(g, 20, 56, 600, 360, 6, 0xff0f2630U);
	for (i = 0; i < CELLS; i++) {
		gameBox(g, 29 + i % COLS * 20, 65 + i / COLS * 20,
		    2, 2, 0, 0xff285052U);
	}
	if (s->food >= 0) {
		x = 30 + s->food % COLS * 20;
		y = 66 + s->food / COLS * 20;
		color = s->gold ? GAME_GOLD : GAME_RED;
		gameDisk(g, x, y + 1, 7, color);
		gameDisk(g, x - 2, y - 1, 2, GAME_TEXT);
		gameLine(g, x, y - 6, x + 4, y - 9, GAME_MINT);
		if (s->gold) {
			gameBox(g, 20, 49, 600 * s->gold / BONUS, 3, 1,
			    GAME_GOLD);
		}
	}
	for (i = s->length - 1; i >= 0; i--) {
		cell = s->body[(s->head + i) % CELLS];
		x = 30 + cell % COLS * 20;
		y = 66 + cell / COLS * 20;
		color = i % 3 == 0 ? 0xff28be9cU : 0xff39d9aaU;
		if (i == 0) {
			color = GAME_MINT;
		}
		gameBox(g, x - 9, y - 9, 18, 18, 5, color);
	}
	vx = dx[s->dir];
	vy = dy[s->dir];
	gameDisk(g, x + 4 * (vx + vy), y + 4 * (vy - vx), 2, GAME_INK);
	gameDisk(g, x + 4 * (vx - vy), y + 4 * (vy + vx), 2, GAME_INK);
	if (s->lost || s->length == CELLS) {
		gameBanner(g, s->lost ? GAME_RED : GAME_GOLD,
		    s->lost ? "Collision" : "Garden filled", "Space   Retry");
	} else if (!s->running) {
		gameBox(g, 198, 319, 244, 38, 12, GAME_PANEL);
		gameCenter(g, 320, 338, 16, GAME_MINT,
		    "Space or steer to start");
	}
	return (0);
}

static const struct game_app app = {
	"Snake", 640, 464, step, draw
};

int
main(int argc, char **argv, char **envp)
{
	struct snake	s;

	(void)argc;
	(void)argv;
	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	reset(&s);
	return (gameRun(&app, &s));
}
