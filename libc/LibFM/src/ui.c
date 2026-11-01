/* !DEFINES!

$define %type fm_tool_def as toolbar button geometry and label

$define %func fm_ui_draw as function with args fm_app *
$define %func fm_ui_draw_picker as procedure with args fm_app *
$define %func fm_ui_draw_field as procedure with args app, rect, text, focus
$define %func fm_ui_list_top as function with args void
$define %func fm_ui_list_height as function with args const fm_app *
$define %func fm_ui_sidebar_top as function with args void
$define %func fm_ui_sidebar_width as function with args const fm_app *
$define %func fm_ui_tool_at as function with args const fm_app *, int32_t,
    int32_t
$define %func fm_ui_dir_at as function with args const fm_app *, int32_t,
    int32_t
$define %func fm_ui_header_at as function with args const fm_app *, int32_t,
    int32_t
$define %func fm_ui_menu_item_at as function with args const fm_app *, int32_t,
    int32_t
$define %func fm_ui_dialog_button_at as function with args const fm_app *,
    int32_t, int32_t
$define %func fm_ui_scrollbar_rect as procedure with args const fm_app *,
    libg_rect_t *
$define %func fm_ui_scrollbar_thumb as function with args const fm_app *,
    int32_t *

*/

/* !SPACE!

$space %export fm_ui_draw, fm_ui_list_top, fm_ui_list_height
$space %export fm_ui_sidebar_top, fm_ui_tool_at, fm_ui_dir_at
$space %export fm_ui_sidebar_width
$space %export fm_ui_header_at, fm_ui_menu_item_at, fm_ui_dialog_button_at
$space %export fm_ui_scrollbar_rect, fm_ui_scrollbar_thumb
$space %internal fm_ui_tool_rect, fm_ui_columns, fm_ui_dialog_rect
$space %internal fm_ui_dialog_button_rect, fm_ui_text_clipped, fm_ui_draw_icon
$space %internal fm_ui_draw_toolbar, fm_ui_draw_pathbar, fm_ui_draw_sidebar
$space %internal fm_ui_draw_header, fm_ui_draw_rows, fm_ui_draw_scrollbar
$space %internal fm_ui_draw_status, fm_ui_draw_menu, fm_ui_draw_dialog
$space %internal fm_ui_draw_picker, fm_ui_draw_field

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
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "fm_internal.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

typedef struct fm_tool_def {
	int tool;
	const char *label;
	int32_t width;
} fm_tool_def_t;

static const fm_tool_def_t fm_tool_defs[] = { { FM_TOOL_BACK, "<", 34 },
	{ FM_TOOL_FORWARD, ">", 34 }, { FM_TOOL_UP, "^", 34 },
	{ FM_TOOL_NEW_DIR, "New folder", 108 } };

static const char *fm_menu_labels[FM_MENU_ITEMS] = { "Open", "Rename...",
	"Delete", "New folder" };

int32_t
fm_ui_list_top(void)
{
	return (FM_TOOLBAR_H + FM_PATHBAR_H + FM_HEADER_H);
}

int32_t
fm_ui_sidebar_top(void)
{
	return (FM_TOOLBAR_H + FM_PATHBAR_H);
}

int32_t
fm_ui_sidebar_width(const fm_app_t *app)
{
	return (app->width >= 640 ? FM_SIDEBAR_W : 0);
}

int32_t
fm_ui_list_height(const fm_app_t *app)
{
	int32_t height;

	if (app == NULL) {
		return (0);
	}
	height = (int32_t)app->height - fm_ui_list_top() - FM_STATUS_H;
	if (app->picker_mode != FM_VIEW_BROWSE) {
		height -= FM_PICKER_H;
	}
	if (height < 0) {
		height = 0;
	}
	return (height);
}

static int
fm_ui_tool_rect(const fm_app_t *app, int tool, libg_rect_t *out)
{
	int32_t x;
	size_t i;

	(void)app;
	x = FM_SIDEBAR_PAD;
	for (i = 0; i < sizeof(fm_tool_defs) / sizeof(fm_tool_defs[0]); i++) {
		if (fm_tool_defs[i].tool == tool) {
			if (out != NULL) {
				out->x = x;
				out->y = 4;
				out->width = fm_tool_defs[i].width;
				out->height = FM_TOOLBAR_H - 8;
			}
			return (0);
		}
		x += fm_tool_defs[i].width + 4;
	}
	return (-1);
}

static void
fm_ui_columns(const fm_app_t *app, int32_t *name_x, int32_t *size_x,
    int32_t *type_x, int32_t *time_x, int32_t *right)
{
	int32_t list_x, list_w;

	list_x = fm_ui_sidebar_width(app);
	list_w = (int32_t)app->width - list_x - FM_SCROLLBAR_W;
	if (list_w < 0) {
		list_w = 0;
	}
	if (name_x != NULL) {
		*name_x = list_x + FM_ICON_W + 2 * FM_ICON_GAP;
	}
	if (size_x != NULL) {
		*size_x = list_x + list_w * (list_w < 360 ? 74 : 52) / 100;
	}
	if (type_x != NULL) {
		*type_x = list_x +
		    (list_w < 360 ? list_w : list_w * 68 / 100);
	}
	if (time_x != NULL) {
		*time_x = list_x +
		    (list_w < 520 ? list_w : list_w * 83 / 100);
	}
	if (right != NULL) {
		*right = list_x + list_w;
	}
}

static void
fm_ui_dialog_rect(const fm_app_t *app, libg_rect_t *out)
{
	int32_t width, height;

	width = app->width > 24 ? (int32_t)app->width - 24 :
	    (int32_t)app->width;
	height = app->height > 24 ? (int32_t)app->height - 24 :
	    (int32_t)app->height;
	out->width = width < FM_DIALOG_W ? width : FM_DIALOG_W;
	out->height = height < FM_DIALOG_H ? height : FM_DIALOG_H;
	out->x = ((int32_t)app->width - out->width) / 2;
	out->y = ((int32_t)app->height - out->height) / 2;
}

static void
fm_ui_dialog_button_rect(const fm_app_t *app, int accept, libg_rect_t *out)
{
	libg_rect_t box;

	fm_ui_dialog_rect(app, &box);
	out->y = box.y + box.height - 12 - FM_DIALOG_BTN_H;
	out->width = box.width > 32 ? (box.width - 32) / 2 : 0;
	if (out->width > FM_DIALOG_BTN_W) {
		out->width = FM_DIALOG_BTN_W;
	}
	out->height = FM_DIALOG_BTN_H;
	if (accept != 0) {
		out->x = box.x + box.width - 12 - 2 * out->width - 8;
	} else {
		out->x = box.x + box.width - 12 - out->width;
	}
}

void
fm_ui_scrollbar_rect(const fm_app_t *app, libg_rect_t *out)
{
	out->x = (int32_t)app->width - FM_SCROLLBAR_W;
	out->y = fm_ui_list_top();
	out->width = FM_SCROLLBAR_W;
	out->height = fm_ui_list_height(app);
}

int
fm_ui_scrollbar_thumb(const fm_app_t *app, int32_t *out_y)
{
	int32_t content, visible, thumb, track, maximum;

	if (app == NULL || app->row_h <= 0) {
		return (0);
	}
	visible = fm_ui_list_height(app);
	if (visible <= 0) {
		return (0);
	}
	content = (int32_t)app->entry_count * app->row_h;
	if (content <= visible) {
		return (0);
	}
	thumb = (int32_t)((int64_t)visible * visible / content);
	if (thumb < FM_SCROLL_THUMB_MIN) {
		thumb = FM_SCROLL_THUMB_MIN;
	}
	if (thumb > visible) {
		thumb = visible;
	}
	track = visible - thumb;
	maximum = content - visible;
	if (out_y != NULL) {
		*out_y = fm_ui_list_top() +
		    (track > 0 && maximum > 0 ?
			(int32_t)((int64_t)app->scroll_y * track / maximum) :
			0);
	}
	return (thumb);
}

static void
fm_ui_text_clipped(libg_context_t *ctx, int32_t x, int32_t y, const char *text,
    uint32_t color, libg_rect_t clip)
{
	if (text == NULL || clip.width <= 0 || clip.height <= 0) {
		return;
	}
	libgSetClip(ctx, clip);
	libgText(ctx, x, y, text, color);
	libgClearClip(ctx);
}

static void
fm_ui_draw_icon(libg_context_t *ctx, int32_t x, int32_t y, fm_icon_kind_t kind)
{
	libg_rect_t rect;
	uint32_t body, edge;

	switch (kind) {
	case FM_ICON_FOLDER:
		body = FM_COLOR_FOLDER;
		edge = FM_COLOR_FOLDER_EDGE;
		break;
	case FM_ICON_EXEC:
		body = FM_COLOR_EXEC;
		edge = FM_COLOR_EXEC;
		break;
	case FM_ICON_IMAGE:
		body = FM_COLOR_IMAGE;
		edge = FM_COLOR_IMAGE;
		break;
	case FM_ICON_AUDIO:
		body = FM_COLOR_AUDIO;
		edge = FM_COLOR_AUDIO;
		break;
	case FM_ICON_ARCHIVE:
		body = FM_COLOR_ARCHIVE;
		edge = FM_COLOR_ARCHIVE;
		break;
	case FM_ICON_TEXT:
		body = FM_COLOR_FILE;
		edge = FM_COLOR_ACCENT;
		break;
	case FM_ICON_FILE:
	default:
		body = FM_COLOR_FILE;
		edge = FM_COLOR_FILE_EDGE;
		break;
	}
	if (kind == FM_ICON_FOLDER) {
		rect.x = x + 1;
		rect.y = y + 1;
		rect.width = FM_ICON_W / 2;
		rect.height = 5;
		libgFillRoundRect(ctx, rect, 1, edge);
		rect.x = x;
		rect.y = y + 4;
		rect.width = FM_ICON_W;
		rect.height = FM_ICON_H - 4;
		libgFillRoundRect(ctx, rect, 2, body);
		return;
	}
	rect.x = x + 2;
	rect.y = y + 1;
	rect.width = FM_ICON_W - 4;
	rect.height = FM_ICON_H - 2;
	libgFillRoundRect(ctx, rect, 2, body);
	libgLine(ctx, x + FM_ICON_W - 6, y + 1, x + FM_ICON_W - 2, y + 5, edge);
	libgLine(ctx, x + FM_ICON_W - 6, y + 1, x + FM_ICON_W - 6, y + 5, edge);
	libgLine(ctx, x + FM_ICON_W - 6, y + 5, x + FM_ICON_W - 2, y + 5, edge);
}

static void
fm_ui_draw_toolbar(fm_app_t *app)
{
	const fm_tool_def_t *def;
	libg_rect_t rect, bar;
	int32_t text_w, text_h;
	int hot, enabled;
	uint32_t fill, border, text_color;
	size_t i;

	bar.x = 0;
	bar.y = 0;
	bar.width = (int32_t)app->width;
	bar.height = FM_TOOLBAR_H;
	libgFillRect(app->ui, bar, FM_COLOR_TOOLBAR);
	libgLine(app->ui, 0, FM_TOOLBAR_H - 1, (int32_t)app->width - 1,
	    FM_TOOLBAR_H - 1, FM_COLOR_BORDER);
	for (i = 0; i < sizeof(fm_tool_defs) / sizeof(fm_tool_defs[0]); i++) {
		def = &fm_tool_defs[i];
		(void)fm_ui_tool_rect(app, def->tool, &rect);
		enabled = 1;
		if (def->tool == FM_TOOL_BACK && app->history_pos <= 0) {
			enabled = 0;
		}
		if (def->tool == FM_TOOL_FORWARD &&
		    app->history_pos + 1 >= app->history_count) {
			enabled = 0;
		}
		hot = enabled && app->mouse_x >= rect.x &&
		    app->mouse_x < rect.x + rect.width &&
		    app->mouse_y >= rect.y &&
		    app->mouse_y < rect.y + rect.height;
		fill = FM_COLOR_PANEL;
		border = FM_COLOR_BORDER;
		text_color = enabled ? FM_COLOR_TEXT : FM_COLOR_MUTED;
		if (hot) {
			fill = FM_COLOR_HOVER;
			border = FM_COLOR_ACCENT;
		}
		libgFillRoundRect(app->ui, rect, 4, fill);
		libgStrokeRoundRect(app->ui, rect, 4, border);
		libgMeasureText(app->ui, def->label, libgFontSize(app->ui),
		    &text_w, &text_h);
		libgText(app->ui, rect.x + (rect.width - text_w) / 2,
		    rect.y + (rect.height - text_h) / 2, def->label,
		    text_color);
	}
	rect = (libg_rect_t){ 250, 0, (int32_t)app->width - 258, FM_TOOLBAR_H };
	fm_ui_text_clipped(app->ui, rect.x, (FM_TOOLBAR_H - text_h) / 2,
	    app->picker_title, FM_COLOR_TEXT, rect);
}

static void
fm_ui_draw_field(fm_app_t *app, libg_rect_t rect, const char *text, int focus)
{
	libg_rect_t clip;
	int32_t text_w, text_h, x;

	libgFillRoundRect(app->ui, rect, 4, FM_COLOR_BG);
	libgStrokeRoundRect(
	    app->ui, rect, 4, focus ? FM_COLOR_ACCENT : FM_COLOR_BORDER);
	clip = rect;
	clip.x += 8;
	clip.width -= 16;
	libgMeasureText(app->ui, text, libgFontSize(app->ui), &text_w, &text_h);
	x = clip.x;
	if (focus && text_w > clip.width) {
		x -= text_w - clip.width;
	}
	if (focus && app->picker_select_all && text[0] != '\0') {
		libgFillRect(app->ui, clip, FM_COLOR_SELECT);
	}
	fm_ui_text_clipped(app->ui, x, rect.y + (rect.height - text_h) / 2,
	    text, FM_COLOR_TEXT, clip);
	if (focus && !app->picker_select_all && clip.width > 0) {
		x += text_w;
		if (x >= clip.x + clip.width) {
			x = clip.x + clip.width - 1;
		}
		libgLine(app->ui, x, rect.y + 6, x, rect.y + rect.height - 6,
		    FM_COLOR_ACCENT);
	}
}

static void
fm_ui_draw_pathbar(fm_app_t *app)
{
	libg_rect_t rect, clip;
	int32_t text_h;

	rect.x = 0;
	rect.y = FM_TOOLBAR_H;
	rect.width = (int32_t)app->width;
	rect.height = FM_PATHBAR_H;
	libgFillRect(app->ui, rect, FM_COLOR_PANEL);
	libgLine(app->ui, 0, FM_TOOLBAR_H + FM_PATHBAR_H - 1,
	    (int32_t)app->width - 1, FM_TOOLBAR_H + FM_PATHBAR_H - 1,
	    FM_COLOR_BORDER);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	clip.x = 8;
	clip.y = FM_TOOLBAR_H;
	clip.width = (int32_t)app->width - 16;
	clip.height = FM_PATHBAR_H;
	if (app->picker_focus == 2) {
		fm_ui_draw_field(app, clip, app->picker_location, 1);
	} else {
		fm_ui_text_clipped(app->ui, 8,
		    FM_TOOLBAR_H + (FM_PATHBAR_H - text_h) / 2, app->cwd,
		    FM_COLOR_TEXT, clip);
	}
}

static void
fm_ui_draw_sidebar(fm_app_t *app)
{
	const fm_dirref_t *dir;
	libg_rect_t rect, clip;
	int32_t top, bottom, text_h, sidebar;
	int i, hot;

	sidebar = fm_ui_sidebar_width(app);
	if (sidebar == 0) {
		return;
	}
	top = fm_ui_sidebar_top();
	bottom = fm_ui_list_top() + fm_ui_list_height(app);
	rect.x = 0;
	rect.y = top;
	rect.width = sidebar;
	rect.height = bottom - top;
	libgFillRect(app->ui, rect, FM_COLOR_PANEL);
	libgLine(app->ui, sidebar - 1, top, sidebar - 1, bottom - 1,
	    FM_COLOR_BORDER);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	for (i = 0; i < app->dir_count; i++) {
		dir = &app->dirs[i];
		rect.x = FM_SIDEBAR_PAD;
		rect.y = top + FM_SIDEBAR_PAD + i * FM_SIDEBAR_ROW_H;
		rect.width = sidebar - 2 * FM_SIDEBAR_PAD;
		rect.height = FM_SIDEBAR_ROW_H - 2;
		if (rect.y + rect.height > bottom) {
			break;
		}
		hot = app->mouse_x >= rect.x &&
		    app->mouse_x < rect.x + rect.width &&
		    app->mouse_y >= rect.y &&
		    app->mouse_y < rect.y + rect.height;
		if (hot) {
			libgFillRoundRect(app->ui, rect, 4, FM_COLOR_HOVER);
		}
		if (strcmp(dir->path, app->cwd) == 0) {
			libgFillRoundRect(app->ui, rect, 4, FM_COLOR_SELECT);
		}
		clip = rect;
		clip.x += 8;
		clip.width -= 12;
		fm_ui_text_clipped(app->ui, rect.x + 8,
		    rect.y + (rect.height - text_h) / 2, dir->name,
		    FM_COLOR_TEXT, clip);
	}
}

static void
fm_ui_draw_header(fm_app_t *app)
{
	libg_rect_t rect, clip;
	char label[64];
	int32_t name_x, size_x, type_x, time_x, right, text_h;
	const char *mark;

	rect.x = fm_ui_sidebar_width(app);
	rect.y = fm_ui_list_top() - FM_HEADER_H;
	rect.width = (int32_t)app->width - rect.x;
	rect.height = FM_HEADER_H;
	libgFillRect(app->ui, rect, FM_COLOR_TOOLBAR);
	libgLine(app->ui, rect.x, fm_ui_list_top() - 1,
	    (int32_t)app->width - 1, fm_ui_list_top() - 1, FM_COLOR_BORDER);
	fm_ui_columns(app, &name_x, &size_x, &type_x, &time_x, &right);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	mark = app->sort_desc != 0 ? " v" : " ^";
	(void)snprintf(label, sizeof(label), "Name%s",
	    app->sort_key == FM_SORT_NAME ? mark : "");
	clip = rect;
	clip.x = name_x;
	clip.width = size_x - name_x - 8;
	fm_ui_text_clipped(app->ui, name_x, rect.y + (rect.height - text_h) / 2,
	    label, FM_COLOR_MUTED, clip);
	(void)snprintf(label, sizeof(label), "Size%s",
	    app->sort_key == FM_SORT_SIZE ? mark : "");
	clip.x = size_x;
	clip.width = type_x - size_x - 8;
	fm_ui_text_clipped(app->ui, size_x, rect.y + (rect.height - text_h) / 2,
	    label, FM_COLOR_MUTED, clip);
	(void)snprintf(label, sizeof(label), "Type%s",
	    app->sort_key == FM_SORT_TYPE ? mark : "");
	clip.x = type_x;
	clip.width = time_x - type_x - 8;
	fm_ui_text_clipped(app->ui, type_x, rect.y + (rect.height - text_h) / 2,
	    label, FM_COLOR_MUTED, clip);
	(void)snprintf(label, sizeof(label), "Modified%s",
	    app->sort_key == FM_SORT_TIME ? mark : "");
	clip.x = time_x;
	clip.width = right - time_x;
	fm_ui_text_clipped(app->ui, time_x, rect.y + (rect.height - text_h) / 2,
	    label, FM_COLOR_MUTED, clip);
}

static void
fm_ui_draw_rows(fm_app_t *app)
{
	const fm_entry_t *entry;
	libg_rect_t row, clip, area;
	char size_text[24];
	char time_text[32];
	int32_t name_x, size_x, type_x, time_x, right;
	int32_t list_x, list_w, top, height, offset, text_h;
	int i, index, first;

	list_x = fm_ui_sidebar_width(app);
	list_w = (int32_t)app->width - list_x - FM_SCROLLBAR_W;
	top = fm_ui_list_top();
	height = fm_ui_list_height(app);
	if (list_w <= 0 || height <= 0) {
		return;
	}
	fm_ui_columns(app, &name_x, &size_x, &type_x, &time_x, &right);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	first = app->scroll_y / app->row_h;
	offset = app->scroll_y % app->row_h;
	area.x = list_x;
	area.y = top;
	area.width = list_w;
	area.height = height;
	for (i = 0; i * app->row_h < height + app->row_h; i++) {
		index = first + i;
		if (index >= app->entry_count) {
			break;
		}
		libgSetClip(app->ui, area);
		entry = &app->entries[index];
		row.x = list_x;
		row.y = top + i * app->row_h - offset;
		row.width = list_w;
		row.height = app->row_h;
		if (index == app->selected) {
			libgFillRect(app->ui, row, FM_COLOR_SELECT);
		} else if (index == app->hovered) {
			libgFillRect(app->ui, row, FM_COLOR_HOVER);
		} else if ((index & 1) != 0) {
			libgFillRect(app->ui, row, FM_COLOR_ROW_ALT);
		}
		fm_ui_draw_icon(app->ui, list_x + FM_ICON_GAP,
		    row.y + (row.height - FM_ICON_H) / 2, fm_icon_kind(entry));
		clip = row;
		if (clip.y < area.y) {
			clip.height -= area.y - clip.y;
			clip.y = area.y;
		}
		if (clip.y + clip.height > area.y + area.height) {
			clip.height = area.y + area.height - clip.y;
		}
		clip.x = name_x;
		clip.width = size_x - name_x - 8;
		if (clip.width < 0) {
			clip.width = 0;
		}
		fm_ui_text_clipped(app->ui, name_x,
		    row.y + (row.height - text_h) / 2, entry->name,
		    FM_COLOR_TEXT, clip);
		if (entry->type == API_FS_TYPE_DIR) {
			(void)snprintf(size_text, sizeof(size_text), "--");
		} else {
			fm_format_size(
			    size_text, sizeof(size_text), entry->size);
		}
		clip.x = size_x;
		clip.width = type_x - size_x - 8;
		if (clip.width < 0) {
			clip.width = 0;
		}
		fm_ui_text_clipped(app->ui, size_x,
		    row.y + (row.height - text_h) / 2, size_text,
		    FM_COLOR_MUTED, clip);
		clip.x = type_x;
		clip.width = time_x - type_x - 8;
		if (clip.width < 0) {
			clip.width = 0;
		}
		fm_ui_text_clipped(app->ui, type_x,
		    row.y + (row.height - text_h) / 2, fm_type_label(entry),
		    FM_COLOR_MUTED, clip);
		fm_format_time(
		    time_text, sizeof(time_text), entry->mtime, app->tz_offset);
		clip.x = time_x;
		clip.width = right - time_x;
		if (clip.width < 0) {
			clip.width = 0;
		}
		fm_ui_text_clipped(app->ui, time_x,
		    row.y + (row.height - text_h) / 2, time_text,
		    FM_COLOR_MUTED, clip);
	}
	libgClearClip(app->ui);
	if (app->entry_count == 0) {
		fm_ui_text_clipped(app->ui, list_x + FM_ICON_GAP, top + 12,
		    "This folder is empty", FM_COLOR_MUTED, area);
	}
}

static void
fm_ui_draw_scrollbar(fm_app_t *app)
{
	libg_rect_t rect;
	int32_t thumb, thumb_y;
	uint32_t color;

	thumb = fm_ui_scrollbar_thumb(app, &thumb_y);
	if (thumb <= 0) {
		return;
	}
	fm_ui_scrollbar_rect(app, &rect);
	libgFillRect(app->ui, rect, FM_COLOR_PANEL);
	rect.y = thumb_y;
	rect.height = thumb;
	color = app->scroll_drag != 0 ? FM_COLOR_ACCENT : FM_COLOR_BORDER;
	libgFillRoundRect(app->ui, rect, FM_SCROLLBAR_W / 2 - 1, color);
}

static void
fm_ui_draw_status(fm_app_t *app)
{
	libg_rect_t rect, clip;
	int32_t top, text_h;

	top = (int32_t)app->height - FM_STATUS_H;
	rect.x = 0;
	rect.y = top;
	rect.width = (int32_t)app->width;
	rect.height = FM_STATUS_H;
	libgFillRect(app->ui, rect, FM_COLOR_TOOLBAR);
	libgLine(
	    app->ui, 0, top, (int32_t)app->width - 1, top, FM_COLOR_BORDER);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	clip = rect;
	clip.x = 8;
	clip.width = (int32_t)app->width - 16;
	fm_ui_text_clipped(app->ui, 8, top + (FM_STATUS_H - text_h) / 2,
	    app->status, FM_COLOR_MUTED, clip);
}

static void
fm_ui_draw_menu(fm_app_t *app)
{
	libg_rect_t rect, clip;
	int32_t height, text_h, x, y;
	int i, hot;

	if (!app->menu_open) {
		return;
	}
	height = FM_MENU_ITEMS * FM_MENU_ITEM_H + 8;
	x = app->menu_x;
	y = app->menu_y;
	if (x + FM_MENU_W > (int32_t)app->width - 4) {
		x = (int32_t)app->width - FM_MENU_W - 4;
	}
	if (y + height > (int32_t)app->height - 4) {
		y = (int32_t)app->height - height - 4;
	}
	if (x < 4) {
		x = 4;
	}
	if (y < 4) {
		y = 4;
	}
	rect.x = x;
	rect.y = y;
	rect.width = FM_MENU_W;
	rect.height = height;
	libgFillRoundRect(app->ui, rect, 6, FM_COLOR_PANEL);
	libgStrokeRoundRect(app->ui, rect, 6, FM_COLOR_BORDER);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	for (i = 0; i < FM_MENU_ITEMS; i++) {
		rect.x = x + 4;
		rect.y = y + 4 + i * FM_MENU_ITEM_H;
		rect.width = FM_MENU_W - 8;
		rect.height = FM_MENU_ITEM_H - 2;
		hot = app->mouse_x >= rect.x &&
		    app->mouse_x < rect.x + rect.width &&
		    app->mouse_y >= rect.y &&
		    app->mouse_y < rect.y + rect.height;
		if (hot) {
			libgFillRoundRect(app->ui, rect, 4, FM_COLOR_HOVER);
		}
		clip = rect;
		clip.x += 8;
		clip.width -= 12;
		fm_ui_text_clipped(app->ui, rect.x + 8,
		    rect.y + (rect.height - text_h) / 2, fm_menu_labels[i],
		    i == FM_MENU_DELETE ? FM_COLOR_DANGER : FM_COLOR_TEXT,
		    clip);
	}
}

static void
fm_ui_draw_dialog(fm_app_t *app)
{
	libg_rect_t box, rect, clip, full;
	const char *accept_label;
	int32_t text_h, text_w;
	int hot;

	if (app->prompt == FM_PROMPT_NONE) {
		return;
	}
	full.x = 0;
	full.y = 0;
	full.width = (int32_t)app->width;
	full.height = (int32_t)app->height;
	libgFillRect(app->ui, full, FM_COLOR_SHADE);
	fm_ui_dialog_rect(app, &box);
	libgFillRoundRect(app->ui, box, 8, FM_COLOR_PANEL);
	libgStrokeRoundRect(app->ui, box, 8, FM_COLOR_BORDER);
	text_h = libgLineBoxHeight(app->ui, libgFontSize(app->ui), 0);
	clip = box;
	clip.x += 16;
	clip.width -= 32;
	fm_ui_text_clipped(app->ui, box.x + 16, box.y + 14, app->prompt_title,
	    FM_COLOR_TEXT, clip);
	fm_ui_text_clipped(app->ui, box.x + 16, box.y + 40, app->prompt_hint,
	    FM_COLOR_MUTED, clip);
	if (app->prompt == FM_PROMPT_NAME) {
		rect.x = box.x + 16;
		rect.y = box.y + 68;
		rect.width = box.width - 32;
		rect.height = FM_FIELD_H;
		libgFillRoundRect(app->ui, rect, 4, FM_COLOR_BG);
		libgStrokeRoundRect(app->ui, rect, 4, FM_COLOR_ACCENT);
		clip = rect;
		clip.x += 8;
		clip.width -= 16;
		fm_ui_text_clipped(app->ui, rect.x + 8,
		    rect.y + (rect.height - text_h) / 2, app->prompt_buf,
		    FM_COLOR_TEXT, clip);
		libgMeasureText(app->ui, app->prompt_buf, libgFontSize(app->ui),
		    &text_w, &text_h);
		if (rect.x + 8 + text_w < rect.x + rect.width - 6) {
			rect.x += 8 + text_w + 1;
			rect.y += 6;
			rect.width = 2;
			rect.height = FM_FIELD_H - 12;
			libgFillRect(app->ui, rect, FM_COLOR_ACCENT);
		}
	}
	accept_label = "Create";
	if (app->prompt == FM_PROMPT_DELETE) {
		accept_label = "Delete";
	} else if (app->prompt == FM_PROMPT_REPLACE) {
		accept_label = "Replace";
	} else if (app->prompt_rename != 0) {
		accept_label = "Rename";
	}
	fm_ui_dialog_button_rect(app, 1, &rect);
	hot = app->mouse_x >= rect.x && app->mouse_x < rect.x + rect.width &&
	    app->mouse_y >= rect.y && app->mouse_y < rect.y + rect.height;
	{
		uint32_t fill;

		fill = app->prompt == FM_PROMPT_DELETE ? FM_COLOR_DANGER
						       : FM_COLOR_SELECT;
		if (hot) {
			fill = libgBlendColor(fill, 0xffffffffU, 40);
		}
		libgFillRoundRect(app->ui, rect, 4, fill);
	}
	libgMeasureText(
	    app->ui, accept_label, libgFontSize(app->ui), &text_w, &text_h);
	libgText(app->ui, rect.x + (rect.width - text_w) / 2,
	    rect.y + (rect.height - text_h) / 2, accept_label, FM_COLOR_TEXT);
	fm_ui_dialog_button_rect(app, 0, &rect);
	hot = app->mouse_x >= rect.x && app->mouse_x < rect.x + rect.width &&
	    app->mouse_y >= rect.y && app->mouse_y < rect.y + rect.height;
	libgFillRoundRect(app->ui, rect, 4, hot ? FM_COLOR_HOVER : FM_COLOR_BG);
	libgStrokeRoundRect(app->ui, rect, 4, FM_COLOR_BORDER);
	libgMeasureText(
	    app->ui, "Cancel", libgFontSize(app->ui), &text_w, &text_h);
	libgText(app->ui, rect.x + (rect.width - text_w) / 2,
	    rect.y + (rect.height - text_h) / 2, "Cancel", FM_COLOR_TEXT);
}

static void
fm_ui_draw_picker(fm_app_t *app)
{
	libg_rect_t rect, clip;
	const char *text;
	int32_t top, text_w, text_h;
	int part, hot, focus;

	if (app->picker_mode == FM_VIEW_BROWSE) {
		return;
	}
	top = (int32_t)app->height - FM_STATUS_H - FM_PICKER_H;
	rect = (libg_rect_t){ 0, top, (int32_t)app->width, FM_PICKER_H };
	libgFillRect(app->ui, rect, FM_COLOR_PANEL);
	libgLine(
	    app->ui, 0, top, (int32_t)app->width - 1, top, FM_COLOR_BORDER);
	libgText(app->ui, 8, top + 14,
	    app->picker_mode == FM_VIEW_DIRECTORY ? "Folder:" : "File name:",
	    FM_COLOR_MUTED);
	fm_picker_rect(app, FM_PICKER_NAME, &rect);
	text = app->picker_name;
	if (app->picker_mode == FM_VIEW_DIRECTORY) {
		text = app->selected >= 0 ? app->entries[app->selected].name
					  : app->cwd;
	}
	fm_ui_draw_field(app, rect, text, app->picker_focus == 1);
	for (part = FM_PICKER_ACCEPT; part <= FM_PICKER_FILTER; part++) {
		if (part == FM_PICKER_FILTER &&
		    (app->picker_patterns[0] == '\0' ||
			app->picker_mode == FM_VIEW_DIRECTORY)) {
			continue;
		}
		fm_picker_rect(app, part, &rect);
		hot = libgRectContains(rect, app->mouse_x, app->mouse_y);
		focus = app->picker_focus == part + 1;
		libgFillRoundRect(app->ui, rect, 4,
		    hot ? FM_COLOR_HOVER
			: (part == FM_PICKER_ACCEPT ? FM_COLOR_SELECT
						    : FM_COLOR_BG));
		libgStrokeRoundRect(app->ui, rect, 4,
		    focus || hot ? FM_COLOR_ACCENT : FM_COLOR_BORDER);
		if (part == FM_PICKER_ACCEPT) {
			text = app->picker_mode == FM_VIEW_SAVE
			    ? "Save"
			    : (app->picker_mode == FM_VIEW_DIRECTORY ? "Choose"
								     : "Open");
		} else if (part == FM_PICKER_CANCEL) {
			text = "Cancel";
		} else {
			text = app->picker_all
			    ? "All files (*)"
			    : (app->picker_filter[0] != '\0'
				      ? app->picker_filter
				      : app->picker_patterns);
		}
		libgMeasureText(
		    app->ui, text, libgFontSize(app->ui), &text_w, &text_h);
		clip = rect;
		clip.x += 8;
		clip.width -= 16;
		fm_ui_text_clipped(app->ui,
		    part == FM_PICKER_FILTER
			? clip.x
			: rect.x + (rect.width - text_w) / 2,
		    rect.y + (rect.height - text_h) / 2, text, FM_COLOR_TEXT,
		    clip);
	}
}

int
fm_ui_draw(fm_app_t *app)
{
	int ret;

	if (app == NULL || app->ui == NULL) {
		errno = EINVAL;
		return (-1);
	}
	libgInvalidateAll(app->ui);
	(void)libgBegin(app->ui, FM_COLOR_BG);
	fm_ui_draw_toolbar(app);
	fm_ui_draw_pathbar(app);
	fm_ui_draw_sidebar(app);
	fm_ui_draw_header(app);
	fm_ui_draw_rows(app);
	fm_ui_draw_scrollbar(app);
	fm_ui_draw_picker(app);
	fm_ui_draw_status(app);
	fm_ui_draw_menu(app);
	fm_ui_draw_dialog(app);
	ret = libgPresent(app->ui);
	if (ret != LIBG_OK) {
		errno = EIO;
		return (-1);
	}
	libgValidate(app->ui);
	app->dirty = 0;
	return (0);
}

int
fm_ui_tool_at(const fm_app_t *app, int32_t x, int32_t y)
{
	libg_rect_t rect;
	size_t i;

	for (i = 0; i < sizeof(fm_tool_defs) / sizeof(fm_tool_defs[0]); i++) {
		if (fm_ui_tool_rect(app, fm_tool_defs[i].tool, &rect) != 0) {
			continue;
		}
		if (x >= rect.x && x < rect.x + rect.width && y >= rect.y &&
		    y < rect.y + rect.height) {
			return (fm_tool_defs[i].tool);
		}
	}
	return (FM_TOOL_NONE);
}

int
fm_ui_dir_at(const fm_app_t *app, int32_t x, int32_t y)
{
	int32_t top, bottom, row_y;
	int i;

	if (app == NULL) {
		return (-1);
	}
	top = fm_ui_sidebar_top();
	bottom = fm_ui_list_top() + fm_ui_list_height(app);
	if (x < FM_SIDEBAR_PAD ||
	    x >= fm_ui_sidebar_width(app) - FM_SIDEBAR_PAD) {
		return (-1);
	}
	for (i = 0; i < app->dir_count; i++) {
		row_y = top + FM_SIDEBAR_PAD + i * FM_SIDEBAR_ROW_H;
		if (row_y + FM_SIDEBAR_ROW_H - 2 > bottom) {
			break;
		}
		if (y >= row_y && y < row_y + FM_SIDEBAR_ROW_H - 2) {
			return (i);
		}
	}
	return (-1);
}

int
fm_ui_header_at(const fm_app_t *app, int32_t x, int32_t y)
{
	int32_t name_x, size_x, type_x, time_x, right, top;

	if (app == NULL) {
		return (-1);
	}
	top = fm_ui_list_top() - FM_HEADER_H;
	if (y < top || y >= top + FM_HEADER_H ||
	    x < fm_ui_sidebar_width(app)) {
		return (-1);
	}
	fm_ui_columns(app, &name_x, &size_x, &type_x, &time_x, &right);
	if (x < size_x) {
		return (FM_SORT_NAME);
	}
	if (x < type_x) {
		return (FM_SORT_SIZE);
	}
	if (x < time_x) {
		return (FM_SORT_TYPE);
	}
	if (x < right) {
		return (FM_SORT_TIME);
	}
	return (-1);
}

int
fm_ui_menu_item_at(const fm_app_t *app, int32_t x, int32_t y)
{
	int32_t height, mx, my;
	int index;

	if (app == NULL || !app->menu_open) {
		return (-1);
	}
	height = FM_MENU_ITEMS * FM_MENU_ITEM_H + 8;
	mx = app->menu_x;
	my = app->menu_y;
	if (mx + FM_MENU_W > (int32_t)app->width - 4) {
		mx = (int32_t)app->width - FM_MENU_W - 4;
	}
	if (my + height > (int32_t)app->height - 4) {
		my = (int32_t)app->height - height - 4;
	}
	if (mx < 4) {
		mx = 4;
	}
	if (my < 4) {
		my = 4;
	}
	if (x < mx || x >= mx + FM_MENU_W || y < my + 4 ||
	    y >= my + 4 + FM_MENU_ITEMS * FM_MENU_ITEM_H) {
		return (-1);
	}
	index = (y - my - 4) / FM_MENU_ITEM_H;
	if (index < 0 || index >= FM_MENU_ITEMS) {
		return (-1);
	}
	return (index);
}

int
fm_ui_dialog_button_at(const fm_app_t *app, int32_t x, int32_t y)
{
	libg_rect_t rect;

	if (app == NULL || app->prompt == FM_PROMPT_NONE) {
		return (-1);
	}
	fm_ui_dialog_button_rect(app, 1, &rect);
	if (x >= rect.x && x < rect.x + rect.width && y >= rect.y &&
	    y < rect.y + rect.height) {
		return (1);
	}
	fm_ui_dialog_button_rect(app, 0, &rect);
	if (x >= rect.x && x < rect.x + rect.width && y >= rect.y &&
	    y < rect.y + rect.height) {
		return (0);
	}
	return (-1);
}
