/* !DEFINES!
$define %func customization_invalidate as procedure with args app
$define %func customization_color_fields as procedure with args app
$define %func customization_image as procedure with args app
$define %func customization_items as function with args app, width, height
$define %func customization_panel as procedure with args app
$define %func customization_paint as procedure with args element, context, app
$define %func settingsCustomizationLoad as procedure with args app
$define %func settingsCustomizationInit as procedure with args app
$define %func settingsCustomizationTick as procedure with args app
$define %func settingsCustomizationFree as procedure with args app
$define %func settingsCustomizationEdit as procedure with args element, app
$define %func settingsCustomizationColor as procedure with args element, app
$define %func settingsCustomizationHex as procedure with args element, app
$define %func settingsCustomizationSave as procedure with args element, app
$define %func settingsCustomizationClear as procedure with args element, app
$define %func settingsCustomizationReset as procedure with args element, app
*/
/* !SPACE!
$space %internal customization_invalidate, customization_color_fields
$space %internal customization_image, customization_items
$space %internal customization_panel, customization_paint
$space %export settingsCustomizationLoad, settingsCustomizationInit
$space %export settingsCustomizationTick, settingsCustomizationFree
$space %export settingsCustomizationEdit, settingsCustomizationColor
$space %export settingsCustomizationHex, settingsCustomizationSave
$space %export settingsCustomizationClear, settingsCustomizationReset
*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#include "settings.h"
#include <libg_window_sprot.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
customization_invalidate(settings_app_t *app)
{
	libg_elem_t *canvas;

	if (app->window != NULL) {
		canvas = libgElemFind(libgWindowRoot(app->window),
		    "DesktopPreview");
		libgInvalidateRect(libgWindowContext(app->window),
		    libgElemBounds(canvas));
	}
	app->background_can_apply = app->background_dirty &&
	    app->background_valid;
}

static void
customization_color_fields(settings_app_t *app)
{
	app->background_red = (int)(app->appearance.color >> 16);
	app->background_green = (int)((app->appearance.color >> 8) & 255U);
	app->background_blue = (int)(app->appearance.color & 255U);
	snprintf(app->background_hex, sizeof(app->background_hex), "#%06X",
	    app->appearance.color);
	app->background_valid = 1;
}

static void
customization_image(settings_app_t *app)
{
	libg_image_t *image;
	int result;

	result = LIBG_OK;
	if (strcmp(app->wallpaper_loaded, app->appearance.wallpaper) != 0) {
		image = NULL;
		if (app->appearance.wallpaper[0] != '\0') {
			result = libgImageLoadFile(app->appearance.wallpaper,
			    &image);
		}
		libgImageFree(app->wallpaper_preview);
		app->wallpaper_preview = image;
		snprintf(app->wallpaper_loaded, sizeof(app->wallpaper_loaded),
		    "%s", app->appearance.wallpaper);
	}
	if (app->appearance.wallpaper[0] == '\0') {
		snprintf(app->background_status, sizeof(app->background_status),
		    "Using the background color.");
	} else if (result != LIBG_OK || app->wallpaper_preview == NULL) {
		snprintf(app->background_status, sizeof(app->background_status),
		    "Image unavailable. Using the background color.");
	} else {
		snprintf(app->background_status, sizeof(app->background_status),
		    "Image fills the desktop, preserving its proportions.");
	}
	customization_invalidate(app);
}

static int
customization_items(settings_app_t *app, uint32_t width, uint32_t height)
{
	const desktop_store_t *store;
	desktop_item_t *items;
	size_t i, count, index;

	store = &app->editors[DESKTOP_STORE_PROGRAMS].store;
	if (app->preview_width == width && app->preview_height == height &&
	    app->preview_generation == store->generation) {
		return (0);
	}
	count = 0;
	for (i = 0; i < store->count; i++) {
		if (store->records[i].enabled &&
		    store->records[i].path[0] != '\0') {
			count++;
		}
	}
	items = count != 0 ? calloc(count, sizeof(*items)) : NULL;
	if (count != 0 && items == NULL) {
		return (-1);
	}
	index = 0;
	for (i = 0; i < store->count; i++) {
		if (store->records[i].enabled &&
		    store->records[i].path[0] != '\0') {
			items[index].program = store->records[i];
			desktopItemImageLoad(&items[index++]);
		}
	}
	desktopItemsLayout(items, count, width, height - DESKTOP_PANEL_H);
	for (i = 0; i < app->preview_count; i++) {
		libgImageFree(app->preview_items[i].image);
	}
	free(app->preview_items);
	app->preview_items = items;
	app->preview_count = count;
	app->preview_generation = store->generation;
	app->preview_width = width;
	app->preview_height = height;
	customization_invalidate(app);
	return (0);
}

static void
customization_panel(settings_app_t *app)
{
	struct api_timeinfo time;
	struct api_cpuinfo cpu;
	struct api_meminfo memory;
	char clock[8], stats[40];
	uint64_t seconds, used, percent;

	snprintf(clock, sizeof(clock), "--:--");
	if (sysTimeInfo(&time) == 0) {
		seconds = time.local_sec % 86400;
		snprintf(clock, sizeof(clock), "%02llu:%02llu",
		    (unsigned long long)(seconds / 3600),
		    (unsigned long long)((seconds / 60) % 60));
	}
	snprintf(stats, sizeof(stats), "CPU -- RAM --");
	if (sysCpuInfo(&cpu) == 0 && sysMemInfo(&memory) == 0 &&
	    memory.ram_total_kb != 0) {
		used = memory.ram_total_kb -
		    (memory.ram_free_kb > memory.ram_total_kb
			? memory.ram_total_kb : memory.ram_free_kb);
		percent = (used * 100 + memory.ram_total_kb / 2) /
		    memory.ram_total_kb;
		snprintf(stats, sizeof(stats), "CPU %u RAM %llu%%",
		    cpu.cpu_count,
		    (unsigned long long)percent);
	}
	if (strcmp(clock, app->preview_clock) != 0 ||
	    strcmp(stats, app->preview_stats) != 0) {
		memcpy(app->preview_clock, clock, sizeof(clock));
		memcpy(app->preview_stats, stats, sizeof(stats));
		customization_invalidate(app);
	}
}

static void
customization_paint(libg_elem_t *elem, libg_context_t *ctx, void *userdata)
{
	libg_theme_t theme;
	libg_rect_t bounds, view, rect, saved, clip;
	settings_app_t *app;
	size_t i;
	uint32_t width, height;
	int clipped;

	app = userdata;
	width = app->preview_width;
	height = app->preview_height;
	if (width == 0 || height <= DESKTOP_PANEL_H) {
		return;
	}
	bounds = libgElemBounds(elem);
	if (bounds.width <= 0 || bounds.height <= 0) {
		return;
	}
	libgGetTheme(ctx, &theme);
	libgFillRect(ctx, bounds, theme.layer);
	view = bounds;
	view.height = (int32_t)((uint64_t)(uint32_t)view.width * height /
	    width);
	if (view.height > bounds.height) {
		view.height = bounds.height;
		view.width = (int32_t)((uint64_t)(uint32_t)view.height * width /
		    height);
	}
	view.x += (bounds.width - view.width) / 2;
	view.y += (bounds.height - view.height) / 2;
	clipped = libgGetClip(ctx, &saved);
	clip.x = saved.x > view.x ? saved.x : view.x;
	clip.y = saved.y > view.y ? saved.y : view.y;
	clip.width = saved.x + saved.width < view.x + view.width
	    ? saved.x + saved.width : view.x + view.width;
	clip.height = saved.y + saved.height < view.y + view.height
	    ? saved.y + saved.height : view.y + view.height;
	clip.width = clip.width > clip.x ? clip.width - clip.x : 0;
	clip.height = clip.height > clip.y ? clip.height - clip.y : 0;
	libgSetClip(ctx, clip);
	rect = desktopViewRect(view, width, 0, 0, (int32_t)width,
	    (int32_t)height - DESKTOP_PANEL_H);
	desktopBackgroundDraw(ctx, &app->appearance, app->wallpaper_preview,
	    rect);
	for (i = 0; i < app->preview_count; i++) {
		rect = desktopViewRect(view, width, app->preview_items[i].x,
		    app->preview_items[i].y, DESKTOP_CELL_W, DESKTOP_CELL_H);
		desktopItemDraw(ctx, &app->preview_items[i], rect);
	}
	rect = desktopViewRect(view, width, 0,
	    (int32_t)height - DESKTOP_PANEL_H, (int32_t)width, DESKTOP_PANEL_H);
	desktopPanelPreview(ctx, rect, width, app->preview_clock,
	    app->preview_stats);
	if (clipped) {
		libgSetClip(ctx, saved);
	} else {
		libgClearClip(ctx);
	}
}

void
settingsCustomizationLoad(settings_app_t *app)
{
	desktopAppearanceDefault(&app->appearance);
	if (desktopAppearanceLoad(&app->appearance) != 0) {
		settingsError(app, "Cannot load desktop appearance");
	}
	customization_color_fields(app);
	customization_image(app);
}

void
settingsCustomizationInit(settings_app_t *app)
{
	libgCanvasOnPaint(libgElemFind(libgWindowRoot(app->window),
	    "DesktopPreview"), customization_paint, app);
}

void
settingsCustomizationTick(settings_app_t *app)
{
	desktop_appearance_t current;
	sprot_connection_t *connection;
	uint32_t width, height;

	if (app->page != SETTINGS_CUSTOMIZATION_PAGE) {
		return;
	}
	connection = libgWindowConnection(app->window);
	width = sprot_display_width(connection);
	height = sprot_display_height(connection);
	if (width != 0 && height > DESKTOP_PANEL_H &&
	    customization_items(app, width, height) != 0) {
		settingsError(app, "Cannot load desktop preview");
	}
	if (!app->background_dirty && desktopAppearanceLoad(&current) == 0 &&
	    (current.color != app->appearance.color ||
	    strcmp(current.wallpaper, app->appearance.wallpaper) != 0)) {
		app->appearance = current;
		customization_color_fields(app);
		customization_image(app);
	}
	customization_panel(app);
}

void
settingsCustomizationFree(settings_app_t *app)
{
	size_t i;

	for (i = 0; i < app->preview_count; i++) {
		libgImageFree(app->preview_items[i].image);
	}
	free(app->preview_items);
	libgImageFree(app->wallpaper_preview);
}

void
settingsCustomizationEdit(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->background_dirty = 1;
	customization_image(app);
	settingsNote(app,
	    "Preview updated. Click Apply to change the desktop.");
}

void
settingsCustomizationColor(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->appearance.color = ((uint32_t)app->background_red << 16) |
	    ((uint32_t)app->background_green << 8) |
	    (uint32_t)app->background_blue;
	customization_color_fields(app);
	settingsCustomizationEdit(NULL, app);
}

void
settingsCustomizationHex(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;
	const char *text;
	uint32_t color, digit;
	size_t i;

	(void)elem;
	app = userdata;
	text = app->background_hex;
	if (*text == '#') {
		text++;
	}
	app->background_valid = strlen(text) == 6;
	color = 0;
	for (i = 0; app->background_valid && i < 6; i++) {
		if (text[i] >= '0' && text[i] <= '9') {
			digit = (uint32_t)(text[i] - '0');
		} else if (text[i] >= 'a' && text[i] <= 'f') {
			digit = (uint32_t)(text[i] - 'a' + 10);
		} else if (text[i] >= 'A' && text[i] <= 'F') {
			digit = (uint32_t)(text[i] - 'A' + 10);
		} else {
			app->background_valid = 0;
			break;
		}
		color = (color << 4) | digit;
	}
	app->background_dirty = 1;
	if (app->background_valid) {
		app->appearance.color = color;
		app->background_red = (int)(color >> 16);
		app->background_green = (int)((color >> 8) & 255U);
		app->background_blue = (int)(color & 255U);
		settingsNote(app,
		    "Preview updated. Click Apply to change the desktop.");
	} else {
		settingsNote(app,
		    "Enter six hexadecimal digits, such as #181A20.");
	}
	customization_invalidate(app);
}

void
settingsCustomizationSave(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	if (!app->background_valid) {
		return;
	}
	if (desktopAppearanceSave(&app->appearance) != 0) {
		settingsError(app, "Cannot save desktop appearance");
		return;
	}
	app->background_dirty = 0;
	customization_invalidate(app);
	settingsNote(app, "Desktop appearance saved and applied.");
}

void
settingsCustomizationClear(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->appearance.wallpaper[0] = '\0';
	settingsCustomizationEdit(NULL, app);
}

void
settingsCustomizationReset(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	desktopAppearanceDefault(&app->appearance);
	customization_color_fields(app);
	settingsCustomizationEdit(NULL, app);
	settingsCustomizationSave(NULL, app);
}
