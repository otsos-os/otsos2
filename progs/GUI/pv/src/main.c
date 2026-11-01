/* !DEFINES!

$define %type FILE as buffered diagnostics over an entity I/O handle

$define %func pv_present as function with args void *userdata, const struct
	srapi_region *region
$define %func pv_ui_create as function with args pv_app_t *app
$define %func pv_window_open as function with args pv_app_t *app
$define %func pv_window_resize as procedure with args pv_app_t *app, uint32_t
	width, uint32_t height
$define %func pv_window_close as procedure with args pv_app_t *app
$define %func pv_app_init as procedure with args pv_app_t *app
$define %func main as start with args int argc, char **argv, char **envp

*/

/* !SPACE!

$space %internal pv_present
$space %internal pv_ui_create
$space %export pv_window_open
$space %export pv_window_resize
$space %export pv_window_close
$space %internal pv_app_init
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
 * 3. Neither the name of the otsos team nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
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

#include "pv.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static int
pv_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t	*surface;

	surface = (sprot_surface_t *)userdata;
	if (surface == NULL) {
		return (-1);
	}
	if (region != NULL) {
		if (sprot_damage(surface, (int32_t)region->x,
			    (int32_t)region->y, region->width,
			    region->height) != 0) {
			return (-1);
		}
	} else if (sprot_damage(surface, 0, 0, sprot_surface_width(surface),
			   sprot_surface_height(surface)) != 0) {
		return (-1);
	}
	return (sprot_commit(surface));
}

static int
pv_ui_create(pv_app_t *app)
{
	libg_style_t	style;

	if (app->ui != NULL) {
		libgDestroy(app->ui);
		app->ui = NULL;
	}
	libgDefaultStyle(&style);
	style.background = PV_COLOR_BG;
	style.panel = PV_COLOR_MENU;
	style.panel_border = PV_COLOR_MENU_EDGE;
	style.text = PV_COLOR_TEXT;
	style.text_muted = PV_COLOR_MUTED;
	style.field = PV_COLOR_FIELD;
	style.field_focus = PV_COLOR_FIELD_FOCUS;
	style.accent = PV_COLOR_ACCENT;
	if (libgCreateForTarget(sprot_surface_pixels(app->surface), app->width,
		    app->height, sprot_surface_stride(app->surface), pv_present,
		    app->surface, &style, &app->ui) != LIBG_OK ||
		app->ui == NULL) {
		app->ui = NULL;
		return (-1);
	}
	return (0);
}

int
pv_window_open(pv_app_t *app)
{
	sprot_window_options_t options;

	if (app == NULL) {
		errno = EINVAL;
		return (-1);
	}
	app->width = PV_DEF_W;
	app->height = PV_DEF_H;
	app->conn = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (app->conn == NULL) {
		fputs("pv: cannot connect to the swm service\n", stderr);
		return (-1);
	}
	app->surface = sprot_create_surface(app->conn, app->width, app->height);
	if (app->surface == NULL) {
		fputs("pv: cannot create surface\n", stderr);
		return (-1);
	}
	if (sprot_surface_id(app->surface) == 0) {
		fputs("pv: surface was never acknowledged\n", stderr);
		return (-1);
	}
	sprot_window_options_init(&options);
	options.min_width = 240;
	options.min_height = 160;
	if (sprot_set_role(app->surface, SPROT_SURFACE_ROLE_TOPLEVEL, 0,
		    PV_POS_X, PV_POS_Y) != 0 ||
		sprot_set_window_options(app->surface, &options) != 0 ||
		sprot_set_title(app->surface, PV_TITLE) != 0 ||
		sprot_set_visible(app->surface, 1) != 0) {
		fputs("pv: cannot configure the window\n", stderr);
		return (-1);
	}
	if (pv_ui_create(app) != 0) {
		fputs("pv: LibG initialization failed\n", stderr);
		return (-1);
	}
	app->dirty = 1;
	return (0);
}

void
pv_window_resize(pv_app_t *app, uint32_t width, uint32_t height)
{
	void *pixels;

	if (app == NULL || width == 0 || height == 0) {
		return;
	}
	pixels = sprot_surface_pixels(app->surface);
	if (sprot_resize_surface(app->surface, width, height) != 0) {
		return;
	}
	if (width == app->width && height == app->height &&
		pixels == sprot_surface_pixels(app->surface)) {
		app->dirty = 1;
		return;
	}
	if (libgResizeTarget(app->ui, sprot_surface_pixels(app->surface), width,
		    height, sprot_surface_stride(app->surface)) != LIBG_OK) {
		app->running = 0;
		return;
	}
	app->width = width;
	app->height = height;
	libgMousePosition(app->ui, &app->mouse_x, &app->mouse_y,
		&app->mouse_buttons);
	app->hot_id = PV_HOT_NONE;
	pv_ui_invalidate(app);
}

void
pv_window_close(pv_app_t *app)
{
	if (app == NULL) {
		return;
	}
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	pv_image_free(app);
	if (app->ui != NULL) {
		libgDestroy(app->ui);
		app->ui = NULL;
	}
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
pv_app_init(pv_app_t *app)
{
	memset(app, 0, sizeof(*app));
	app->running = 1;
	app->dirty = 1;
	app->base_dirty = 1;
	app->view = PV_VIEW_EMPTY;
	app->source = PV_SOURCE_NONE;
}

int
main(int argc, char **argv, char **envp)
{
	pv_app_t	app;
	sprot_event_t	event;
	int		ret;

	(void)envp;
	personality(0);
	pv_app_init(&app);
	if (pv_window_open(&app) != 0) {
		pv_window_close(&app);
		return (1);
	}

	if (argc > 1 && argv[1] != NULL && argv[1][0] != '\0') {
		pv_image_show(&app, argv[1]);
	}
	while (app.running) {
		ret = sprot_poll_event(app.conn, &event,
			app.dirty || desktopFileDialogNeedsPaint(
					     app.file_dialog)
				? 0
				: PV_POLL_MS);
		if (ret < 0) {
			break;
		}
		if (ret > 0) {
			pv_input_event(&app, &event);
		}
		pv_file_dialog_tick(&app);
		if (app.dirty) {
			pv_ui_draw(&app);
		}
	}
	pv_window_close(&app);
	return (0);
}
