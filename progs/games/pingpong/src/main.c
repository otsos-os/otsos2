/* !DEFINES!

$define %type match as paddle centers, moving ball and match score
$define %func clamp as function with args int, int, int
$define %func serve as procedure with args struct match *, int
$define %func reset as procedure with args struct match *, int
$define %func paddles as procedure with args struct match *,
	const struct game_input *
$define %func hit as procedure with args struct match *, int
$define %func step as function with args void *, const struct game_input *
$define %func draw as function with args game_t *, void *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal match, clamp, serve, reset, paddles, hit, step, draw, app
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

#define TOP		56
#define BOTTOM		416
#define MIDDLE		236
#define PADDLE_HALF	36
#define BALL		7
#define GOAL		7

struct match {
	int	pad[2], motion[2], score[2];
	int	x, y, vx, vy, rally;
	int	trail_x[6], trail_y[6];
	int	duel, delay, winner;
};

static int
clamp(int n, int low, int high)
{
	return (n < low ? low : n > high ? high : n);
}

static void
serve(struct match *m, int direction)
{
	int	i;

	m->x = 320;
	m->y = MIDDLE;
	m->vx = direction * 7;
	m->vy = gameRandom(2) ? 4 : -4;
	m->rally = 0;
	m->delay = 45;
	for (i = 0; i < 6; i++) {
		m->trail_x[i] = m->x;
		m->trail_y[i] = m->y;
	}
}

static void
reset(struct match *m, int duel)
{
	memset(m, 0, sizeof(*m));
	m->pad[0] = m->pad[1] = MIDDLE;
	m->duel = duel;
	serve(m, 1);
	m->delay = -1;
}

static void
paddles(struct match *m, const struct game_input *in)
{
	int	move[2], arrows, target, i, old;

	arrows = in->down[GAME_KEY_DOWN] - in->down[GAME_KEY_UP];
	move[0] = 9 * (in->down[GAME_KEY_S] - in->down[GAME_KEY_W]);
	if (m->duel) {
		move[1] = arrows * 9;
	} else {
		if (arrows) {
			move[0] = arrows * 9;
		}
		target = m->vx > 0 && m->x > 230 ? m->y : MIDDLE;
		move[1] = clamp(target - m->pad[1], -5, 5);
	}
	for (i = 0; i < 2; i++) {
		old = m->pad[i];
		m->pad[i] = clamp(old + move[i], TOP + PADDLE_HALF,
		    BOTTOM - PADDLE_HALF);
		m->motion[i] = m->pad[i] - old;
	}
}

static void
hit(struct match *m, int side)
{
	int	delta, speed;

	delta = m->y - m->pad[side];
	if (delta < -PADDLE_HALF - BALL || delta > PADDLE_HALF + BALL) {
		return;
	}
	m->rally++;
	speed = clamp(7 + m->rally / 2, 7, 15);
	m->vx = side ? -speed : speed;
	m->vy = clamp(delta / 4 + m->motion[side] / 3, -11, 11);
	if (!m->vy) {
		m->vy = gameRandom(2) ? -2 : 2;
	}
	m->x = 2 * (side ? 592 : 48) - m->x;
}

static int
step(void *state, const struct game_input *in)
{
	struct match	*m;
	int		start, old_x, point, i;

	m = state;
	start = in->pressed[GAME_KEY_SPACE] || in->pressed[GAME_KEY_ENTER];
	if (in->pressed[GAME_KEY_ESC]) {
		return (GAME_QUIT);
	}
	if (in->pressed[GAME_KEY_1] || in->pressed[GAME_KEY_2]) {
		reset(m, in->pressed[GAME_KEY_2]);
		return (GAME_REDRAW);
	}
	if (in->pressed[GAME_KEY_R] || (m->winner && start)) {
		reset(m, m->duel);
		m->delay = 25;
		return (GAME_REDRAW);
	}
	if (m->winner || (m->delay < 0 && !start)) {
		return (GAME_IDLE);
	}
	paddles(m, in);
	if (m->delay && !start) {
		m->delay--;
		return (GAME_REDRAW);
	}
	m->delay = 0;
	for (i = 5; i > 0; i--) {
		m->trail_x[i] = m->trail_x[i - 1];
		m->trail_y[i] = m->trail_y[i - 1];
	}
	m->trail_x[0] = old_x = m->x;
	m->trail_y[0] = m->y;
	m->x += m->vx;
	m->y += m->vy;
	if (m->y < TOP + BALL || m->y > BOTTOM - BALL) {
		m->y = 2 * (m->vy < 0 ? TOP + BALL : BOTTOM - BALL) - m->y;
		m->vy = -m->vy;
	}
	if (old_x > 48 && m->x <= 48) {
		hit(m, 0);
	} else if (old_x < 592 && m->x >= 592) {
		hit(m, 1);
	}
	if (m->x < 18 || m->x > 622) {
		point = m->x < 18;
		if (++m->score[point] == GOAL) {
			m->winner = point + 1;
		} else {
			serve(m, point ? -1 : 1);
		}
	}
	return (GAME_REDRAW);
}

static int
draw(game_t *g, void *state)
{
	char			text[64];
	const struct match	*m;
	const char		*title;
	uint32_t		color;
	int			i, x;

	m = state;
	snprintf(text, sizeof(text), "%s     /     First to 7    ·    Rally %d",
	    m->duel ? "Two players" : "Player vs CPU", m->rally);
	gameFrame(g, GAME_MINT, "Pingpong", text,
	    "W / S    Left       Up / Down    Right or solo       P    Pause"
	    "       R    Reset       Esc    Quit");
	gameBox(g, 16, TOP - 2, 608, 364, 14, GAME_EDGE);
	gameBox(g, 18, TOP, 604, 360, 12, 0xff102238U);
	for (i = 0; i < 18; i++) {
		gameBox(g, 319, TOP + 5 + i * 20, 2, 10, 1, GAME_EDGE);
	}
	for (i = 0; i < 2; i++) {
		color = i ? GAME_RED : GAME_MINT;
		x = i ? 599 : 31;
		gameBox(g, x - 4, m->pad[i] - 40, 18, 80, 8,
		    i ? 0x35ff737fU : 0x3558ebbfU);
		gameBox(g, x, m->pad[i] - 36, 10, 72, 5, color);
		snprintf(text, sizeof(text), "%d", m->score[i]);
		gameCenter(g, i ? 376 : 264, 110, 52, color, text);
	}
	for (i = 5; i >= 0; i--) {
		gameDisk(g, m->trail_x[i], m->trail_y[i], 6 - i,
		    0x70ffcf67U);
	}
	gameDisk(g, m->x, m->y, BALL, GAME_GOLD);
	gameDisk(g, m->x - 2, m->y - 2, 3, GAME_TEXT);
	if (m->delay < 0) {
		gameBanner(g, GAME_MINT, m->duel ? "Local duel" : "Solo",
		    "1   Solo      2   Duel      Space   Serve");
	} else if (m->winner) {
		title = m->winner == 1 ? "Left wins" : "Right wins";
		if (!m->duel) {
			title = m->winner == 1 ? "You win" : "CPU wins";
		}
		gameBanner(g, GAME_GOLD, title, "Space   Rematch");
	}
	return (0);
}

static const struct game_app app = {
	"Pingpong", 640, 464, step, draw
};

int
main(int argc, char **argv, char **envp)
{
	struct match	m;

	(void)argc;
	(void)argv;
	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	reset(&m, 0);
	return (gameRun(&app, &m));
}
