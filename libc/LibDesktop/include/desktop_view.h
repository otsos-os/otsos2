/* !DEFINES!
$define %type desktop_panel_stats_t as panel sampling state and display text
$define %type desktop_item_t as desktop program, image, position and input state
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
$define %func desktopPanelBackground as procedure with args context, rect
$define %func desktopPanelLabels as procedure with args context, rect, width,
	clock, stats
$define %func desktopPanelPreview as procedure with args context, rect, width,
	clock, stats
*/
/* !SPACE!
$space %export desktop_item_t, desktopItemImageLoad, desktopItemIconDraw
$space %export desktopItemDraw, desktopItemsLayout, desktopCellOccupied
$space %export desktopFindFreeCell, desktopViewRect, desktopBackgroundDraw
$space %export desktopPanelStyle, desktopPanelRect, desktopPanelBackground
$space %export desktop_panel_stats_t, desktopPanelStats
$space %export desktopPanelLabels, desktopPanelPreview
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

#ifndef DESKTOP_VIEW_H
#define DESKTOP_VIEW_H

#include <desktop_appearance.h>
#include <libg.h>
#include <native.h>

typedef struct desktop_panel_stats {
	struct api_cpu_counters previous;
	uint64_t last_ms;
	uint32_t online, flags;
	char text[40];
} desktop_panel_stats_t;

#define DESKTOP_ICON_W 48
#define DESKTOP_ICON_H 48
#define DESKTOP_CELL_W 76
#define DESKTOP_CELL_H 84
#define DESKTOP_GRID_X 24
#define DESKTOP_GRID_Y 24
#define DESKTOP_STEP_X (DESKTOP_CELL_W + 16)
#define DESKTOP_STEP_Y (DESKTOP_CELL_H + 16)
#define DESKTOP_PANEL_H 32
#define DESKTOP_PANEL_MENU 0
#define DESKTOP_PANEL_STATS 1
#define DESKTOP_PANEL_CLOCK 2
#define DESKTOP_PANEL_TASKS 3

typedef struct desktop_item {
	desktop_record_t program;
	libg_image_t *image;
	uint64_t last_click_ms;
	int32_t x, y;
	int custom_pos, selected, hovered, clicks;
} desktop_item_t;

void
desktopItemImageLoad(desktop_item_t *item);
void
desktopItemIconDraw(libg_context_t *ctx, const desktop_item_t *item,
		    libg_rect_t rect);
void
desktopItemDraw(libg_context_t *ctx, const desktop_item_t *item,
		libg_rect_t cell);
void
desktopItemsLayout(desktop_item_t *items, size_t count, uint32_t width,
		   uint32_t height);
int
desktopCellOccupied(const desktop_item_t *items, size_t count, int32_t x,
		    int32_t y, size_t exclude);
void
desktopFindFreeCell(const desktop_item_t *items, size_t count, uint32_t width,
		    uint32_t height, size_t exclude, int32_t *x, int32_t *y);
libg_rect_t
desktopViewRect(libg_rect_t view, uint32_t width, int32_t x, int32_t y,
		int32_t w, int32_t h);
void
desktopBackgroundDraw(libg_context_t *ctx,
		      const desktop_appearance_t *appearance,
		      const libg_image_t *image, libg_rect_t rect);
int
desktopPanelStats(desktop_panel_stats_t *stats, uint64_t now_ms);
void
desktopPanelStyle(libg_style_t *style);
int
desktopPanelRect(uint32_t width, int control, libg_rect_t *rect);
void
desktopPanelBackground(libg_context_t *ctx, libg_rect_t rect);
void
desktopPanelLabels(libg_context_t *ctx, libg_rect_t rect, uint32_t width,
		   const char *clock, const char *stats);
void
desktopPanelPreview(libg_context_t *ctx, libg_rect_t rect, uint32_t width,
		    const char *clock, const char *stats);

#endif
