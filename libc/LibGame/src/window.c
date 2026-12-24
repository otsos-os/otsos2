/* !DEFINES!

$define %type game_window as Sprot host of a fixed size canvas
$define %func fit_canvas as procedure with args struct game_window *
$define %func game_open as function with args struct game_window *,
	const struct game_app *
$define %func game_close as procedure with args struct game_window *
$define %func pointer_move as procedure with args struct game_window *,
	int, int
$define %func handle_event as function with args struct game_window *,
	const sprot_event_t *
$define %func game_poll as function with args struct game_window *, int
$define %func game_present as function with args struct game_window *

*/

/* !SPACE!

$space %internal fit_canvas, pointer_move, handle_event
$space %internal game_open, game_close, game_poll, game_present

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

#include <errno.h>
#include <stdlib.h>
#include <string.h>

static void
fit_canvas(struct game_window *win)
{
	libg_rect_t	*view;
	game_t		*g;
	uint32_t	*pixels;
	int		w, h, stride, x, y;

	g = &win->canvas;
	view = &win->view;
	w = sprot_surface_width(win->surface);
	h = sprot_surface_height(win->surface);
	view->width = w;
	view->height = (int64_t)w * g->height / g->width;
	if (view->height > h) {
		view->width = (int64_t)h * g->width / g->height;
		view->height = h;
	}
	if (view->width < 1) {
		view->width = 1;
	}
	if (view->height < 1) {
		view->height = 1;
	}
	view->x = (w - view->width) / 2;
	view->y = (h - view->height) / 2;
	pixels = sprot_surface_pixels(win->surface);
	stride = sprot_surface_stride(win->surface) / sizeof(*pixels);
	for (y = 0; y < h; y++) {
		for (x = 0; x < w; x++) {
			pixels[y * stride + x] = GAME_INK;
		}
	}
	win->input.x = win->input.y = -1;
	win->input.buttons = win->input.clicked = 0;
	win->waiting = win->request = 0;
	win->dirty = 1;
}

int
game_open(struct game_window *win, const struct game_app *app)
{
	sprot_window_options_t	options;
	game_t			*g;
	uint32_t		w, h, dw, dh;

	win->conn = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (!win->conn) {
		return (-1);
	}
	g = &win->canvas;
	g->width = app->width;
	g->height = app->height;
	g->pixels = calloc((size_t)g->width * g->height, sizeof(*g->pixels));
	if (!g->pixels || libgCreateForTarget(g->pixels, g->width, g->height,
	    g->width * sizeof(*g->pixels), NULL, NULL, NULL, &g->ui)) {
		return (-1);
	}
	dw = sprot_display_width(win->conn);
	dh = sprot_display_height(win->conn);
	w = g->width;
	h = g->height;
	if (dw > 40 && w > dw - 40) {
		w = dw - 40;
	}
	if (dh > 100 && h > dh - 100) {
		h = dh - 100;
	}
	win->surface = sprot_create_surface(win->conn, w, h);
	if (!win->surface) {
		return (-1);
	}
	sprot_window_options_init(&options);
	options.min_width = w < 320 ? w : 320;
	options.min_height = h < 180 ? h : 180;
	if (sprot_set_role(win->surface, SPROT_SURFACE_ROLE_TOPLEVEL, 0,
	    dw > w ? (dw - w) / 2 : 0, dh > h ? (dh - h) / 2 : 0) ||
	    sprot_set_window_options(win->surface, &options) ||
	    sprot_set_title(win->surface, app->title) ||
	    sprot_set_visible(win->surface, 1)) {
		return (-1);
	}
	win->focused = 1;
	fit_canvas(win);
	return (0);
}

void
game_close(struct game_window *win)
{
	libgDestroy(win->canvas.ui);
	free(win->canvas.pixels);
	sprot_disconnect(win->conn);
}

static void
pointer_move(struct game_window *win, int x, int y)
{
	const libg_rect_t	*r;

	r = &win->view;
	if (!libgRectContains(*r, x, y)) {
		win->input.x = win->input.y = -1;
		return;
	}
	win->input.x = (int64_t)(x - r->x) * win->canvas.width / r->width;
	win->input.y = (int64_t)(y - r->y) * win->canvas.height / r->height;
}

static int
handle_event(struct game_window *win, const sprot_event_t *event)
{
	struct game_input	*in;
	uint32_t		key, button, w, h;
	int			changed;

	if (event->kind == SPROT_EVENT_DISCONNECT ||
	    event->kind == SPROT_EVENT_ERROR) {
		return (-1);
	}
	if (event->object_id != sprot_surface_id(win->surface)) {
		return (0);
	}
	in = &win->input;
	switch (event->kind) {
	case SPROT_EVENT_SURFACE_CLOSE:
	case SPROT_EVENT_SURFACE_DESTROYED:
		win->closed = 1;
		break;
	case SPROT_EVENT_SURFACE_FRAME:
		if (event->serial == win->serial) {
			win->waiting = 0;
		}
		break;
	case SPROT_EVENT_SURFACE_CONFIGURE:
		w = event->u.configure.width;
		h = event->u.configure.height;
		if (w && h) {
			changed = w != sprot_surface_width(win->surface) ||
			    h != sprot_surface_height(win->surface);
			if (sprot_resize_surface(win->surface, w, h)) {
				return (-1);
			}
			if (changed) {
				fit_canvas(win);
			}
		}
		break;
	case SPROT_EVENT_SURFACE_FOCUS:
		win->focused = (event->u.focus.state &
		    SPROT_SURFACE_STATE_FOCUSED) != 0;
		if (!win->focused) {
			memset(in, 0, sizeof(*in));
			in->x = in->y = -1;
		}
		win->dirty = 1;
		break;
	case SPROT_EVENT_KEY:
		key = event->u.key.scancode;
		if (!win->focused || key >= sizeof(in->down)) {
			break;
		}
		if (event->u.key.state == SPROT_KEY_STATE_PRESSED) {
			if (!in->down[key]) {
				in->pressed[key] = 1;
			}
			in->down[key] = 1;
		} else {
			in->down[key] = 0;
		}
		break;
	case SPROT_EVENT_POINTER_ENTER:
	case SPROT_EVENT_POINTER_MOTION:
		pointer_move(win, event->u.pointer_motion.x,
		    event->u.pointer_motion.y);
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		in->x = in->y = -1;
		in->buttons = 0;
		break;
	case SPROT_EVENT_POINTER_BUTTON:
		button = event->u.pointer_button.button;
		if (event->u.pointer_button.state ==
		    SPROT_BUTTON_STATE_PRESSED) {
			in->clicked |= button;
			in->buttons |= button;
			in->click_x = in->x;
			in->click_y = in->y;
		} else {
			in->buttons &= ~button;
		}
		break;
	default:
		break;
	}
	return (0);
}

int
game_poll(struct game_window *win, int timeout)
{
	sprot_event_t	event;
	int		i, rc;

	for (i = 0; i < 32 && !win->closed; i++) {
		rc = sprot_poll_event(win->conn, &event, i ? 0 : timeout);
		if (rc <= 0) {
			return (rc);
		}
		if (handle_event(win, &event)) {
			return (-1);
		}
	}
	return (0);
}

int
game_present(struct game_window *win)
{
	const libg_rect_t	*r;
	game_t			*g;
	uint32_t		*dst;
	int			pitch;

	if (!win->request) {
		r = &win->view;
		g = &win->canvas;
		pitch = sprot_surface_stride(win->surface) / sizeof(*dst);
		dst = sprot_surface_pixels(win->surface);
		game_scale(dst + r->y * pitch + r->x, pitch, r->width,
		    r->height, g->pixels, g->width, g->height);
		if (sprot_damage(win->surface, 0, 0,
		    sprot_surface_width(win->surface),
		    sprot_surface_height(win->surface)) ||
		    sprot_commit(win->surface)) {
			return (errno == EAGAIN || errno == EBUSY ? 0 : -1);
		}
		g->frames++;
		win->dirty = 0;
		win->request = 1;
	}
	if (sprot_request_frame_serial(win->surface, &win->serial)) {
		return (errno == EAGAIN || errno == EBUSY ? 0 : -1);
	}
	win->request = 0;
	win->waiting = 1;
	return (0);
}
