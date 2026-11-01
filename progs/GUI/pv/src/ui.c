/* !DEFINES!

$define %func pv_ui_draw as procedure with args pv_app *
$define %func pv_ui_invalidate as procedure with args pv_app *
$define %func pv_ui_hot_id as function with args const pv_app *
$define %func pv_ui_clip_rect as procedure with args const pv_app *, rect
$define %func pv_ui_bar_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_file_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_menu_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_open_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_file_dialog_open as procedure with args pv_app *
$define %func pv_file_dialog_tick as procedure with args pv_app *
$define %func pv_ui_content_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_fit_rect as procedure with args const pv_app *, libg_rect_t *, int32_t, int32_t

*/

/* !SPACE!

$space %export pv_ui_draw, pv_ui_bar_rect, pv_ui_file_rect, pv_ui_menu_rect
$space %export pv_ui_open_rect, pv_ui_content_rect
$space %export pv_file_dialog_open, pv_file_dialog_tick
$space %export pv_ui_fit_rect, pv_ui_invalidate, pv_ui_hot_id
$space %internal pv_ui_draw_bar, pv_ui_draw_menu
$space %internal pv_ui_draw_base, pv_ui_draw_photo, pv_ui_draw_message
$space %internal pv_ui_draw_centered
$space %internal pv_ui_clip_rect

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

static void
pv_ui_clip_rect(const pv_app_t *app, libg_rect_t *rect)
{
	if (app == NULL) {
		memset(rect, 0, sizeof(*rect));
		return;
	}
	if (rect->x > (int32_t)app->width) {
		rect->x = (int32_t)app->width;
	}
	if (rect->y > (int32_t)app->height) {
		rect->y = (int32_t)app->height;
	}
	if (rect->width > (int32_t)app->width - rect->x) {
		rect->width = (int32_t)app->width - rect->x;
	}
	if (rect->height > (int32_t)app->height - rect->y) {
		rect->height = (int32_t)app->height - rect->y;
	}
	if (rect->width < 0) {
		rect->width = 0;
	}
	if (rect->height < 0) {
		rect->height = 0;
	}
}

void
pv_ui_bar_rect(const pv_app_t *app, libg_rect_t *out)
{
	if (out == NULL) {
		return;
	}
	out->x = 0;
	out->y = 0;
	out->width = app != NULL ? (int32_t)app->width : 0;
	out->height = PV_BAR_H;
	pv_ui_clip_rect(app, out);
}

void
pv_ui_file_rect(const pv_app_t *app, libg_rect_t *out)
{
	if (out == NULL) {
		return;
	}
	out->x = 4;
	out->y = 1;
	out->width = PV_FILE_BTN_W;
	out->height = PV_BAR_H - 2;
	pv_ui_clip_rect(app, out);
}

void
pv_ui_menu_rect(const pv_app_t *app, libg_rect_t *out)
{
	if (out == NULL) {
		return;
	}
	out->x = 4;
	out->y = PV_BAR_H - 1;
	out->width = PV_MENU_W;
	out->height = PV_MENU_PAD * 2 + PV_MENU_ITEM_H;
	pv_ui_clip_rect(app, out);
}

void
pv_ui_open_rect(const pv_app_t *app, libg_rect_t *out)
{
	libg_rect_t	menu;

	if (out == NULL) {
		return;
	}
	pv_ui_menu_rect(app, &menu);
	out->x = menu.x + PV_MENU_PAD;
	out->y = menu.y + PV_MENU_PAD;
	out->width = menu.width - 2 * PV_MENU_PAD;
	out->height = menu.height - 2 * PV_MENU_PAD;
	pv_ui_clip_rect(app, out);
}

void
pv_ui_content_rect(const pv_app_t *app, libg_rect_t *out)
{
	if (out == NULL) {
		return;
	}
	out->x = 0;
	out->y = PV_BAR_H;
	out->width = app != NULL ? (int32_t)app->width : 0;
	out->height = app != NULL ? (int32_t)app->height - PV_BAR_H : 0;
	pv_ui_clip_rect(app, out);
}


void
pv_ui_fit_rect(const pv_app_t *app, libg_rect_t *out, int32_t src_w,
    int32_t src_h)
{
	libg_rect_t	area;
	int32_t		avail_w, avail_h;

	if (out == NULL) {
		return;
	}
	pv_ui_content_rect(app, &area);
	area.x += PV_VIEW_PAD;
	area.y += PV_VIEW_PAD;
	area.width -= 2 * PV_VIEW_PAD;
	area.height -= 2 * PV_VIEW_PAD;
	if (area.width < 1 || area.height < 1 || src_w <= 0 || src_h <= 0) {
		memset(out, 0, sizeof(*out));
		return;
	}
	avail_w = area.width;
	avail_h = area.height;
	if ((int64_t)src_w * avail_h > (int64_t)src_h * avail_w) {
		out->width = avail_w;
		out->height = (int32_t)((int64_t)src_h * avail_w / src_w);
	} else {
		out->height = avail_h;
		out->width = (int32_t)((int64_t)src_w * avail_h / src_h);
	}
	if (out->width < 1) {
		out->width = 1;
	}
	if (out->height < 1) {
		out->height = 1;
	}
	out->x = area.x + (area.width - out->width) / 2;
	out->y = area.y + (area.height - out->height) / 2;
}

static void
pv_ui_draw_centered(libg_context_t *ctx, const libg_rect_t *area,
    const char *text, uint32_t color)
{
	int32_t	text_w, text_h, x, y;

	libgMeasureText(ctx, text, libgFontSize(ctx), &text_w, &text_h);
	x = area->x + (area->width - text_w) / 2;
	y = area->y + (area->height - text_h) / 2;
	if (x < area->x) {
		x = area->x;
	}
	if (y < area->y) {
		y = area->y;
	}
	libgText(ctx, x, y, text, color);
}

static void
pv_ui_draw_message(pv_app_t *app, const char *text, uint32_t color)
{
	libg_rect_t	area;

	pv_ui_content_rect(app, &area);
	libgSetClip(app->ui, area);
	pv_ui_draw_centered(app->ui, &area, text, color);
	libgClearClip(app->ui);
}

static void
pv_ui_draw_photo(pv_app_t *app)
{
	libg_rect_t	fit;

	if (app->raster != NULL) {
		pv_ui_fit_rect(app, &fit, libgImageWidth(app->raster),
		    libgImageHeight(app->raster));
		if (fit.width > 0 && fit.height > 0) {
			libgImageDrawScaled(app->ui, app->raster, fit);
		}
		return;
	}
	if (app->vector != NULL) {

		pv_ui_content_rect(app, &fit);
		fit.x += PV_VIEW_PAD;
		fit.y += PV_VIEW_PAD;
		fit.width -= 2 * PV_VIEW_PAD;
		fit.height -= 2 * PV_VIEW_PAD;
		if (fit.width > 0 && fit.height > 0) {
			libgSvgDoc(app->ui, app->vector, fit);
		}
	}
}

static void
pv_ui_draw_base(pv_app_t *app)
{
	libg_rect_t	area, bar, edge;

	pv_ui_bar_rect(app, &bar);
	libgFillRect(app->ui, bar, PV_COLOR_BAR);
	edge.x = 0;
	edge.y = PV_BAR_H - 1;
	edge.width = bar.width;
	edge.height = 1;
	libgFillRect(app->ui, edge, PV_COLOR_BAR_EDGE);

	pv_ui_content_rect(app, &area);
	libgFillRect(app->ui, area, PV_COLOR_BG);
	switch (app->view) {
	case PV_VIEW_IMAGE:
		pv_ui_draw_photo(app);
		break;
	case PV_VIEW_ERROR:
		pv_ui_draw_message(app, app->message, PV_COLOR_TEXT);
		break;
	default:
		pv_ui_draw_message(app, "open a photo by File/open",
		    PV_COLOR_TEXT);
		break;
	}
}


static void
pv_ui_draw_bar(pv_app_t *app)
{
	libg_rect_t	file;
	uint32_t	state;

	pv_ui_file_rect(app, &file);
	state = libgButton(app->ui, PV_ID_FILE, file, "File");

	if ((state & LIBG_WIDGET_CLICKED) != 0) {
		app->menu_open = !app->menu_open;

		if (!app->menu_open) {
			pv_ui_invalidate(app);
		}
		app->dirty = 1;
	}
}

static void
pv_ui_draw_menu(pv_app_t *app)
{
	libg_rect_t	menu, item;
	uint32_t	state;

	if (!app->menu_open) {
		return;
	}
	pv_ui_menu_rect(app, &menu);
	libgFillRoundRect(app->ui, menu, 6, PV_COLOR_MENU);
	libgStrokeRoundRect(app->ui, menu, 6, PV_COLOR_MENU_EDGE);

	pv_ui_open_rect(app, &item);
	state = libgButton(app->ui, PV_ID_OPEN, item, "Open");
	if ((state & LIBG_WIDGET_CLICKED) != 0) {
		app->menu_open = 0;
		pv_file_dialog_open(app);
	}
}

void
pv_file_dialog_open(pv_app_t *app)
{
	desktop_file_options_t options;

	if (app->file_dialog != NULL) {
		return;
	}
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Open image";
	options.initial_path =
	    app->source_path[0] != '\0' ? app->source_path : "/";
	options.patterns = "*.png;*.jpg;*.jpeg;*.svg";
	options.filter_name = "Images";
	if (desktopFileDialogOpen(app->surface, &options, &app->file_dialog) !=
	    0) {
		snprintf(app->message, sizeof(app->message),
		    "Cannot open file dialog: %s", strerror(errno));
		app->view = PV_VIEW_ERROR;
	} else {
		libgSetWindowState(app->ui, 0, 0);
		app->mouse_buttons = 0;
	}
	app->menu_open = 0;
	pv_ui_invalidate(app);
}

void
pv_file_dialog_tick(pv_app_t *app)
{
	char path[PV_PATH_MAX];
	int result, error;

	if (app->file_dialog == NULL) {
		return;
	}
	if (desktopFileDialogNeedsPaint(app->file_dialog)) {
		(void)desktopFileDialogDraw(app->file_dialog);
	}
	result = desktopFileDialogPoll(app->file_dialog, path, sizeof(path));
	if (result == DESKTOP_FILE_PENDING) {
		return;
	}
	error = errno;
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	libgSetWindowState(app->ui, 0, 1);
	app->mouse_buttons = 0;
	libgMousePosition(app->ui, &app->mouse_x, &app->mouse_y, NULL);
	if (result == DESKTOP_FILE_ACCEPTED) {
		pv_image_show(app, path);
	} else if (result < 0) {
		snprintf(app->message, sizeof(app->message),
		    "File selection: %s", strerror(error));
		app->view = PV_VIEW_ERROR;
	}
	pv_ui_invalidate(app);
}

void
pv_ui_invalidate(pv_app_t *app)
{
	if (app == NULL) {
		return;
	}
	app->base_dirty = 1;
	app->dirty = 1;
}

int
pv_ui_hot_id(const pv_app_t *app)
{
	libg_rect_t	rect;

	if (app == NULL) {
		return (0);
	}
	pv_ui_file_rect(app, &rect);
	if (app->mouse_x >= rect.x && app->mouse_x < rect.x + rect.width &&
	    app->mouse_y >= rect.y && app->mouse_y < rect.y + rect.height) {
		return (PV_HOT_FILE);
	}
	if (app->menu_open) {
		pv_ui_open_rect(app, &rect);
		if (app->mouse_x >= rect.x &&
		    app->mouse_x < rect.x + rect.width &&
		    app->mouse_y >= rect.y &&
		    app->mouse_y < rect.y + rect.height) {
			return (PV_HOT_OPEN);
		}
	}
	return (0);
}

void
pv_ui_draw(pv_app_t *app)
{
	if (app == NULL || app->ui == NULL) {
		return;
	}

	app->dirty = 0;

	(void)libgBeginOverlay(app->ui);
	if (app->base_dirty) {
		pv_ui_draw_base(app);
		app->base_dirty = 0;
	}
	pv_ui_draw_bar(app);
	pv_ui_draw_menu(app);
	(void)libgPresent(app->ui);
}
