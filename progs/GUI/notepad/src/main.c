/* !DEFINES!

$define %type FILE as buffered diagnostics over an entity I/O handle

$define %func np_now_ms as function with args void
$define %func np_window_open as function with args np_app_t *app
$define %func np_window_resize as procedure with args np_app_t *app, uint32_t
	width, uint32_t height
$define %func np_window_close as procedure with args np_app_t *app
$define %func np_app_init as procedure with args np_app_t *app
$define %func main as start with args int argc, char **argv, char **envp

*/

/* !SPACE!

$space %export np_now_ms
$space %export np_window_open
$space %export np_window_resize
$space %export np_window_close
$space %internal np_app_init
$space %export main

*/

/*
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

/*
 * The window and the loop.
 *
 * Consume queued input before painting, letting the editor and widgets act
 * on each event in order.  A bounded burst leaves time for drawing and the
 * caret timer even while more input is arriving.
 * A frame is only drawn when something asked for one.
 */

#include "notepad.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint64_t
np_now_ms(void)
{
	struct api_timeinfo ti;

	memset(&ti, 0, sizeof(ti));
	if (sysTimeInfo(&ti) != 0) {
		return (0);
	}
	return (ti.uptime_sec * 1000u + ti.uptime_nsec / 1000000u);
}

int
np_window_open(np_app_t *app)
{
	sprot_window_options_t options;

	app->width = NP_DEF_W;
	app->height = NP_DEF_H;
	app->conn = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (app->conn == NULL) {
		fputs("notepad: cannot connect to the swm service\n", stderr);
		return (-1);
	}
	app->surface = sprot_create_surface(app->conn, app->width, app->height);
	if (app->surface == NULL) {
		fputs("notepad: cannot create a surface\n", stderr);
		return (-1);
	}
	if (sprot_surface_id(app->surface) == 0) {
		fputs("notepad: surface was never acknowledged\n", stderr);
		return (-1);
	}
	sprot_window_options_init(&options);
	options.min_width = 320;
	options.min_height = 240;
	if (sprot_set_role(app->surface, SPROT_SURFACE_ROLE_TOPLEVEL, 0,
		    NP_POS_X, NP_POS_Y) != 0 ||
		sprot_set_window_options(app->surface, &options) != 0 ||
		sprot_set_title(app->surface, NP_TITLE) != 0 ||
		sprot_set_visible(app->surface, 1) != 0) {
		fputs("notepad: cannot configure the window\n", stderr);
		return (-1);
	}
	if (np_ui_create(app) != 0) {
		fputs("notepad: LibG initialization failed\n", stderr);
		return (-1);
	}
	if (np_ui_init(app) != 0) {
		fputs("notepad: cannot load " NP_UI_XML "\n", stderr);
		return (-1);
	}
	return (0);
}

void
np_window_resize(np_app_t *app, uint32_t width, uint32_t height)
{
	void *pixels;
	size_t anchor;
	int32_t row, offset;

	if (width == 0 || height == 0) {
		return;
	}
	anchor = 0;
	offset = 0;
	if (app->lay.nrows > 0 && app->lay.line_h > 0) {
		row = app->scroll_y / app->lay.line_h;
		if (row < 0) {
			row = 0;
		}
		if (row >= app->lay.nrows) {
			row = app->lay.nrows - 1;
		}
		anchor = app->lay.rows[row].off;
		offset = app->scroll_y % app->lay.line_h;
	}
	pixels = sprot_surface_pixels(app->surface);
	if (sprot_resize_surface(app->surface, width, height) != 0) {
		return;
	}
	if (width != app->width || height != app->height ||
		pixels != sprot_surface_pixels(app->surface)) {
		if (libgResizeTarget(app->ui,
			    sprot_surface_pixels(app->surface), width, height,
			    sprot_surface_stride(app->surface)) != LIBG_OK) {
			app->running = 0;
			return;
		}
		app->width = width;
		app->height = height;
		libgHostLayout(app->ui);
		libgMousePosition(app->ui, &app->mouse_x, &app->mouse_y,
			&app->mouse_buttons);
		app->drag_sel = app->drag_scroll = 0;
	}
	if (libgElemBounds(app->canvas).width != app->lay.canvas_w) {
		np_layout_build(app);
		app->scroll_y =
			np_layout_row_of(&app->lay, anchor) * app->lay.line_h +
			offset;
	}
	np_view_clamp(app);
	np_file_refresh(app);
	app->dirty = 1;
}

void
np_window_close(np_app_t *app)
{
	np_ui_free(app);
	np_layout_free(&app->lay);
	np_doc_free(&app->doc);
	if (app->surface != NULL) {
		sprot_destroy_surface(app->surface);
		app->surface = NULL;
	}
	if (app->conn != NULL) {
		sprot_disconnect(app->conn);
		app->conn = NULL;
	}
}

static void
np_app_init(np_app_t *app)
{
	memset(app, 0, sizeof(*app));
	app->running = 1;
	app->dirty = 1;
	app->focus = NP_FOCUS_EDITOR;
	app->font_px = 16;
	app->wrap_on = 1;
	app->caret_on = 1;
}

int
main(int argc, char **argv, char **envp)
{
	np_app_t *app;
	sprot_event_t event;
	int ret, burst;

	(void)envp;
	personality(0);
	/*
	 * The app is one heap allocation: it holds the undo history, and a
	 * document buffer sized for the largest file a notepad will open is
	 * too large a stack frame to be reasonable.
	 */
	app = calloc(1, sizeof(*app));
	if (app == NULL) {
		fputs("notepad: out of memory\n", stderr);
		return (1);
	}
	np_app_init(app);
	if (np_doc_init(&app->doc, NP_TEXT_MAX) != 0) {
		fputs("notepad: out of memory for the document\n", stderr);
		free(app);
		return (1);
	}
	if (np_window_open(app) != 0) {
		np_window_close(app);
		free(app);
		return (1);
	}
	if (argc > 1 && argv[1] != NULL && argv[1][0] != '\0') {
		np_file_open(app, argv[1]);
	} else {
		np_ui_note(app, "New file - Ctrl+S saves, Ctrl+O opens");
	}
	/* Opening a file builds its rows; a new or failed open still needs them. */
	if (app->lay.nrows == 0) {
		np_layout_build(app);
	}
	np_file_refresh(app);
	app->dirty = 1;

	while (app->running) {
		for (burst = 0; burst < NP_EVENT_BURST && app->running;
		    burst++) {
			ret = sprot_poll_event(app->conn, &event,
			    burst != 0 || app->dirty ||
			    desktopFileDialogNeedsPaint(app->file_dialog) ?
			    0 : NP_POLL_MS);
			if (ret <= 0) {
				break;
			}
			np_input_event(app, &event);
			/* Consume each impulse before another press or release. */
			libgHostProcessInput(app->ui);
		}
		if (ret < 0 || !app->running) {
			break;
		}
		np_ui_tick(app);
		if (app->dirty) {
			app->dirty = 0;
			np_ui_draw(app);
		}
	}
	np_window_close(app);
	free(app);
	return (0);
}
