/* !DEFINES!
$define %func desktopItemImageLoad as procedure with args item
$define %func desktopItemIconDraw as procedure with args context, item, rect
$define %func desktopItemDraw as procedure with args context, item, rect
$define %func desktopItemsLayout as procedure with args items, count, width,
	height
$define %func desktopCellOccupied as function with args items, count, x, y,
	exclude
$define %func desktopFindFreeCell as procedure with args items, count, width,
	height, exclude, x, y
$define %func desktopViewRect as function with args view, width, x, y, w, h
$define %func desktopBackgroundDraw as procedure with args context, appearance,
	image, rect
$define %func desktopPanelStats as function with args desktop_panel_stats_t *,
    uint64_t
$define %func desktopPanelStyle as procedure with args style
$define %func desktopPanelRect as function with args width, control, rect
$define %func desktop_panel_text as procedure with args context, rect, text,
	color, pixels
$define %func desktopPanelBackground as procedure with args context, rect
$define %func desktopPanelLabels as procedure with args context, rect, width,
	clock, stats
$define %func desktopPanelPreview as procedure with args context, rect, width,
	clock, stats
*/
/* !SPACE!
$space %internal desktop_panel_text
$space %export desktopItemImageLoad, desktopItemIconDraw, desktopItemDraw
$space %export desktopItemsLayout, desktopCellOccupied, desktopFindFreeCell
$space %export desktopViewRect, desktopBackgroundDraw, desktopPanelStyle
$space %export desktopPanelStats
$space %export desktopPanelRect, desktopPanelBackground, desktopPanelLabels
$space %export desktopPanelPreview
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

#include <desktop_view.h>
#include <native.h>
#include <stdio.h>
#include <string.h>

void
desktopItemImageLoad(desktop_item_t *item)
{
	libgImageFree(item->image);
	item->image = NULL;
	if (item->program.icon[0] != '\0') {
		(void)libgImageLoadFile(item->program.icon, &item->image);
	}
}

void
desktopItemIconDraw(libg_context_t *ctx, const desktop_item_t *item,
		    libg_rect_t rect)
{
	int32_t radius;

	if (item->image != NULL) {
		libgImageDrawScaled(ctx, item->image, rect);
		return;
	}
	radius = rect.width >= 32 ? 8 : 4;
	libgFillRoundRect(ctx, rect, radius, 0xff0078d4U);
	libgStrokeRoundRect(ctx, rect, radius, 0xff60cdffU);
}

libg_rect_t
desktopViewRect(libg_rect_t view, uint32_t width, int32_t x, int32_t y,
		int32_t w, int32_t h)
{
	libg_rect_t rect;

	if (width == 0) {
		return ((libg_rect_t){0, 0, 0, 0});
	}
	rect.x = view.x + (int32_t)((int64_t)x * view.width / width);
	rect.y = view.y + (int32_t)((int64_t)y * view.width / width);
	rect.width = (int32_t)((int64_t)(x + w) * view.width / width) -
	    (rect.x - view.x);
	rect.height = (int32_t)((int64_t)(y + h) * view.width / width) -
	    (rect.y - view.y);
	return (rect);
}

void
desktopItemDraw(libg_context_t *ctx, const desktop_item_t *item,
		libg_rect_t cell)
{
	libg_rect_t icon, badge;
	char label[DESKTOP_NAME_CAP];
	size_t length;
	int32_t px, tw, th, tx, ty, pad, radius;

	if (cell.width <= 0 || cell.height <= 0) {
		return;
	}
	radius = 6 * cell.width / DESKTOP_CELL_W;
	if (item->selected || item->hovered) {
		libgFillRoundRect(ctx, cell, radius,
		    item->selected ? 0x400078d4U : 0x28ffffffU);
		libgStrokeRoundRect(ctx, cell, radius,
		    item->selected ? 0x8060cdffU : 0x40ffffffU);
	}
	icon = desktopViewRect(cell, DESKTOP_CELL_W,
	    (DESKTOP_CELL_W - DESKTOP_ICON_W) / 2, 6,
	    DESKTOP_ICON_W, DESKTOP_ICON_H);
	desktopItemIconDraw(ctx, item, icon);
	px = libgFontSize(ctx) * cell.width / DESKTOP_CELL_W;
	if (px < 1) {
		px = 1;
	}
	pad = 4 * cell.width / DESKTOP_CELL_W;
	snprintf(label, sizeof(label), "%s", item->program.name);
	length = strlen(label);
	do {
		libgMeasureText(ctx, label, px, &tw, &th);
		if (tw <= cell.width - 2 * pad || length == 0) {
			break;
		}
		length--;
		while (length > 0 &&
		    ((uint8_t)label[length] & 0xc0U) == 0x80U) {
			length--;
		}
		label[length] = '\0';
	} while (1);
	tx = cell.x + (cell.width - tw) / 2;
	ty = cell.y + cell.height - th - radius;
	badge = (libg_rect_t){tx - pad, ty - pad / 2,
	    tw + 2 * pad, th + pad};
	libgFillRoundRect(ctx, badge, pad, 0xb0121418U);
	libgTextPx(ctx, tx, ty, label, 0xffffffffU, px);
}

int
desktopCellOccupied(const desktop_item_t *items, size_t count, int32_t x,
		    int32_t y, size_t exclude)
{
	size_t i;

	for (i = 0; i < count; i++) {
		if (i != exclude && items[i].x == x && items[i].y == y) {
			return (1);
		}
	}
	return (0);
}

void
desktopFindFreeCell(const desktop_item_t *items, size_t count, uint32_t width,
		    uint32_t height, size_t exclude, int32_t *x, int32_t *y)
{
	int32_t gx, gy;

	for (gx = DESKTOP_GRID_X; gx + DESKTOP_CELL_W <= (int32_t)width;
	    gx += DESKTOP_STEP_X) {
		for (gy = DESKTOP_GRID_Y;
		    gy + DESKTOP_CELL_H <= (int32_t)height;
		    gy += DESKTOP_STEP_Y) {
			if (!desktopCellOccupied(items, count, gx, gy,
			    exclude)) {
				*x = gx;
				*y = gy;
				return;
			}
		}
	}
	*x = DESKTOP_GRID_X;
	*y = DESKTOP_GRID_Y;
}

void
desktopItemsLayout(desktop_item_t *items, size_t count, uint32_t width,
		   uint32_t height)
{
	char key[80];
	uint32_t x, y;
	size_t i;
	int reg;

	for (i = 0; i < count; i++) {
		items[i].custom_pos = 0;
		items[i].x = items[i].y = 0;
		snprintf(key, sizeof(key), "layout.%s", items[i].program.id);
		reg = regOpen("desktop", key, API_REG_OPEN_READ, 1);
		if (reg < 0) {
			continue;
		}
		if (regGetU32(reg, "X", &x) == 0 &&
		    regGetU32(reg, "Y", &y) == 0 && x < width && y < height) {
			items[i].x = (int32_t)x;
			items[i].y = (int32_t)y;
			items[i].custom_pos = 1;
		}
		(void)regClose(reg);
	}
	for (i = 0; i < count; i++) {
		if (!items[i].custom_pos || desktopCellOccupied(items, count,
		    items[i].x, items[i].y, i)) {
			desktopFindFreeCell(items, count, width, height, i,
			    &items[i].x, &items[i].y);
			items[i].custom_pos = 1;
		}
	}
}

void
desktopBackgroundDraw(libg_context_t *ctx,
		      const desktop_appearance_t *appearance,
		      const libg_image_t *image, libg_rect_t rect)
{
	libgFillRect(ctx, rect, 0xff000000U | appearance->color);
	libgImageDrawCover(ctx, image, rect);
}

int
desktopPanelStats(desktop_panel_stats_t *stats, uint64_t now_ms)
{
	struct api_cpu_stats cpu;
	struct api_meminfo memory;
	char text[40];
	uint64_t used, percent;
	char load[8], ram[8];
	int usage;

	if (stats->text[0] && now_ms - stats->last_ms < 500) {
		return (0);
	}
	stats->last_ms = now_ms;
	usage = -1;
	if (sysCpuStats(&cpu, NULL, 0) == 0 && cpu.online_count) {
		if (stats->online == cpu.online_count &&
		    stats->flags == cpu.flags) {
			usage = sysCpuUsage(&stats->previous, &cpu.total);
		}
		stats->previous = cpu.total;
		stats->online = cpu.online_count;
		stats->flags = cpu.flags;
	} else {
		stats->online = 0;
	}
	if (usage >= 0) {
		snprintf(load, sizeof(load), "%d%%", (usage + 50) / 100);
	} else {
		strcpy(load, "--");
	}
	if (sysMemInfo(&memory) == 0 && memory.ram_total_kb) {
		used = memory.ram_total_kb > memory.ram_free_kb ?
		    memory.ram_total_kb - memory.ram_free_kb : 0;
		percent = (used * 100 + memory.ram_total_kb / 2) /
		    memory.ram_total_kb;
		snprintf(ram, sizeof(ram), "%u%%", (unsigned)percent);
	} else {
		strcpy(ram, "--");
	}
	snprintf(text, sizeof(text), "CPU %s RAM %s", load, ram);
	if (strcmp(text, stats->text) == 0) {
		return (0);
	}
	strcpy(stats->text, text);
	return (1);
}

void
desktopPanelStyle(libg_style_t *style)
{
	libgDefaultStyle(style);
	style->background = 0xff202020U;
	style->control = 0xff2e2e2eU;
	style->control_hot = 0xff323232U;
	style->control_active = 0xff0078d4U;
	style->text = 0xffffffffU;
	style->text_muted = 0xffc5c5c5U;
	style->accent = 0xff60cdffU;
}

int
desktopPanelRect(uint32_t width, int control, libg_rect_t *rect)
{
	int32_t right, stats;

	*rect = (libg_rect_t){0, 4, 0, DESKTOP_PANEL_H - 8};
	right = (int32_t)width - 54 - 4;
	stats = right - 60 - 16 >= 184 + 160 ? 184 : 0;
	switch (control) {
	case DESKTOP_PANEL_MENU:
		rect->x = 4;
		rect->width = 60;
		break;
	case DESKTOP_PANEL_CLOCK:
		rect->x = right;
		rect->width = 54;
		break;
	case DESKTOP_PANEL_STATS:
		rect->x = right - stats - 4;
		rect->width = stats;
		break;
	case DESKTOP_PANEL_TASKS:
		rect->x = 68;
		rect->width = right - (stats != 0 ? stats + 4 : 0) - 4 - 68;
		break;
	default:
		return (0);
	}
	return (rect->width > 0);
}

static void
desktop_panel_text(libg_context_t *ctx, libg_rect_t rect, const char *text,
		   uint32_t color, int32_t pixels)
{
	int32_t tw, th;

	libgMeasureText(ctx, text, pixels, &tw, &th);
	libgTextPx(ctx, rect.x + (rect.width - tw) / 2,
	    rect.y + (rect.height - th) / 2, text, color, pixels);
}

void
desktopPanelBackground(libg_context_t *ctx, libg_rect_t rect)
{
	libgFillRect(ctx, rect, 0xff202020U);
	libgFillRect(ctx, (libg_rect_t){rect.x, rect.y, rect.width, 1},
	    0xff3f3f3fU);
}

void
desktopPanelLabels(libg_context_t *ctx, libg_rect_t rect, uint32_t width,
		   const char *clock, const char *stats)
{
	libg_rect_t control;
	int32_t pixels;

	pixels = (int32_t)((int64_t)libgFontSize(ctx) * rect.width / width);
	if (pixels < 1) {
		pixels = 1;
	}
	if (desktopPanelRect(width, DESKTOP_PANEL_STATS, &control)) {
		control = desktopViewRect(rect, width, control.x, control.y,
		    control.width, control.height);
		desktop_panel_text(ctx, control, stats, 0xffffffffU, pixels);
	}
	if (desktopPanelRect(width, DESKTOP_PANEL_CLOCK, &control)) {
		control = desktopViewRect(rect, width, control.x, control.y,
		    control.width, control.height);
		desktop_panel_text(ctx, control, clock, 0xff60cdffU, pixels);
	}
}

void
desktopPanelPreview(libg_context_t *ctx, libg_rect_t rect, uint32_t width,
		    const char *clock, const char *stats)
{
	libg_style_t style;
	libg_theme_t theme;
	libg_rect_t control;
	int32_t pixels, radius;

	desktopPanelBackground(ctx, rect);
	desktopPanelStyle(&style);
	libgGetTheme(ctx, &theme);
	(void)desktopPanelRect(width, DESKTOP_PANEL_MENU, &control);
	control = desktopViewRect(rect, width, control.x, control.y,
	    control.width, control.height);
	pixels = (int32_t)((int64_t)libgFontSize(ctx) * rect.width / width);
	radius = (int32_t)((int64_t)theme.corner_control * rect.width / width);
	libgFillRoundRect(ctx, control, radius, style.control);
	libgStrokeRoundRect(ctx, control, radius, theme.stroke);
	desktop_panel_text(ctx, control, "MENU", style.text,
	    pixels > 0 ? pixels : 1);
	desktopPanelLabels(ctx, rect, width, clock, stats);
}
