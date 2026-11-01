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

/* !DEFINES!

$define %type uint32_t as 32 bit unsigned
$define %type int32_t as 32 bit signed
$define %type libg_rect as pixel rectangle
$define %type rg_layout as per frame pixel geometry of every hit region
$define %type rg_state as regedit gui global state

$define %func rg_clip_text as procedure with args out, size, text, cells
$define %func rg_text_at as procedure with args ctx, rect, text, color, cells
$define %func rg_draw_header as procedure with args rg_state *, layout
$define %func rg_draw_crumbs as procedure with args rg_state *, layout
$define %func rg_draw_toolbar as procedure with args rg_state *, layout
$define %func rg_draw_columns as procedure with args rg_state *, layout
$define %func rg_draw_bar as procedure with args ctx, style, rect, off, rows, count
$define %func rg_draw_button as procedure with args rg_state *, layout, int
$define %func rg_draw_crumb as procedure with args rg_state *, int
$define %func rg_draw_keys_cut as procedure with args rg_state *, layout, clip
$define %func rg_draw_values_cut as procedure with args rg_state *, layout, clip
$define %func rg_draw_key_row as procedure with args rg_state *, layout, slot
$define %func rg_draw_value_row as procedure with args rg_state *, layout, slot
$define %func rg_draw_keys as procedure with args rg_state *, layout
$define %func rg_draw_values as procedure with args rg_state *, layout
$define %func rg_draw_choice as procedure with args rg_state *, layout, int
$define %func rg_draw_dlg_button as procedure with args rg_state *, layout, int
$define %func rg_draw_element as procedure with args rg_state *, layout, zone, index
$define %func rg_draw_hot as procedure with args rg_state *
$define %func rg_draw_status as procedure with args rg_state *, layout
$define %func rg_draw_field as procedure with args rg_state *, layout
$define %func rg_draw_dialog as procedure with args rg_state *, layout
$define %func rg_draw_help as procedure with args rg_state *
$define %func rg_draw as procedure with args rg_state *

*/

/* !SPACE!

$space %internal rg_clip_text, rg_text_at, rg_draw_header, rg_draw_crumbs
$space %internal rg_draw_toolbar, rg_draw_columns, rg_draw_bar, rg_draw_keys
$space %internal rg_draw_values, rg_draw_status, rg_draw_field
$space %internal rg_draw_dialog, rg_draw_help
$space %internal rg_draw_button, rg_draw_crumb, rg_draw_keys_cut
$space %internal rg_draw_values_cut, rg_draw_key_row, rg_draw_value_row
$space %internal rg_draw_choice, rg_draw_dlg_button, rg_draw_element
$space %export rg_draw, rg_draw_hot

*/

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "gui.h"

/* Row insets: text baseline offset inside a row. */
#define RG_TEXT_DY		((RG_ROW_H - RG_GLYPH_H) / 2)

/* Locked rows and the selection bar are drawn from these, not from style. */
#define RG_COL_ROW_ALT		0xff1b1f24U
#define RG_COL_SEL		0xff1f5f74U
#define RG_COL_SEL_BLUR		0xff2a3038U
#define RG_COL_HOVER		0xff262c34U
#define RG_COL_SHADE		0xff0b0d10U
#define RG_COL_BAR		0xff394250U

#define RG_HELP_LINES		14

static const char	*rg_help_text[RG_HELP_LINES] = {
	"Registry Editor",
	"",
	"Enter / double click   open key, edit value",
	"Backspace / Left       leave key",
	"Tab / Left / Right     switch pane",
	"Up Down PgUp PgDn      move selection",
	"Home / End             first / last row",
	"Delete                 delete key or value",
	"F2 / Ctrl+N            new value",
	"F3 / Ctrl+A            new key",
	"F4 / Ctrl+G            go to path",
	"Ctrl+S                 notify a consumer",
	"F5 / Ctrl+R            reload",
	"F1 close this  F11 fullscreen  Ctrl+Q quit"
};

/*
 * Copy at most `cells` glyphs of text, ending with ".." when it did not fit.
 * Truncating in the copy rather than clipping in the blit keeps every column
 * boundary honest: a name can never bleed into the column next to it.
 */
static void
rg_clip_text(char *out, size_t size, const char *text, int cells)
{
	size_t	len;

	if (size == 0) {
		return;
	}
	out[0] = '\0';
	if (!text || cells <= 0) {
		return;
	}
	if ((size_t)cells > size - 1) {
		cells = (int)(size - 1);
	}
	len = strnlen(text, size);
	if (len <= (size_t)cells) {
		memcpy(out, text, len);
		out[len] = '\0';
		return;
	}
	if (cells <= 2) {
		memcpy(out, "..", (size_t)cells);
		out[cells] = '\0';
		return;
	}
	memcpy(out, text, (size_t)cells - 2);
	out[cells - 2] = '.';
	out[cells - 1] = '.';
	out[cells] = '\0';
}

static void
rg_text_at(libg_context_t *ctx, libg_rect_t rect, const char *text,
    uint32_t color, int cells)
{
	char	buf[RG_STATUS_MAX];

	rg_clip_text(buf, sizeof(buf), text, cells);
	if (buf[0] == '\0') {
		return;
	}
	libgTextPx(ctx, rect.x, rect.y + (rect.height - RG_GLYPH_H) / 2,
	    buf, color, libgFontSize(ctx));
}

static void
rg_draw_header(rg_state_t *st, const rg_layout_t *lay)
{
	char		text[RE_PATH_MAX + 32];
	char		path[RE_PATH_MAX];
	libg_rect_t	rect;
	int32_t		w;

	libgFillRect(st->ui, lay->header, st->style.panel);
	libgLine(st->ui, lay->header.x, lay->header.y + lay->header.height - 1,
	    lay->header.x + lay->header.width,
	    lay->header.y + lay->header.height - 1, st->style.panel_border);

	rect = lay->header;
	rect.x += RG_PAD;
	rect.width -= 2 * RG_PAD;
	if (re_path_text(&st->path, path, sizeof(path)) != 0) {
		snprintf(path, sizeof(path), "(hives)");
	}
	snprintf(text, sizeof(text), "%s  %s", RG_TITLE, path);
	rg_text_at(st->ui, rect, text, st->style.text,
	    rect.width / RG_GLYPH_W);

	snprintf(text, sizeof(text), "%u keys  %u values",
	    st->path.hive[0] == '\0' ? st->hives.count : st->keys.count,
	    st->values.count);
	w = (int32_t)strlen(text) * RG_GLYPH_W;
	if (w < rect.width / 2) {
		rect.x = lay->header.x + lay->header.width - RG_PAD - w;
		rect.width = w;
		rg_text_at(st->ui, rect, text, st->style.text_muted,
		    rect.width / RG_GLYPH_W);
	}
}

static void
rg_draw_crumb(rg_state_t *st, int index)
{
	const rg_crumb_t	*crumb;
	libg_rect_t		rect;
	uint32_t		color;
	int			hot, last;

	if (index < 0 || index >= st->crumb_count) {
		return;
	}
	crumb = &st->crumbs[index];
	if (crumb->rect.width <= 0) {
		return;
	}
	last = rg_crumb_last(st);
	hot = st->hot_zone == RG_HOT_CRUMB && st->hot_index == index;
	if (index == last) {
		libgFillRoundRect(st->ui, crumb->rect, 4, st->style.control_active);
	} else if (hot) {
		libgFillRoundRect(st->ui, crumb->rect, 4, st->style.control_hot);
	} else {
		libgFillRoundRect(st->ui, crumb->rect, 4, st->style.control);
	}
	color = index == last ? st->style.text :
	    (hot ? st->style.accent_hot : st->style.text_muted);
	rect = crumb->rect;
	rect.x += (crumb->rect.width -
	    (int32_t)strlen(crumb->label) * RG_GLYPH_W) / 2;
	rg_text_at(st->ui, rect, crumb->label, color,
	    (int)strlen(crumb->label));
}

static void
rg_draw_crumbs(rg_state_t *st, const rg_layout_t *lay)
{
	const rg_crumb_t	*crumb;
	libg_rect_t		rect;
	int			i, last;

	libgFillRect(st->ui, lay->crumbs, st->style.background);
	last = rg_crumb_last(st);
	for (i = 0; i < st->crumb_count; i++) {
		crumb = &st->crumbs[i];
		if (crumb->rect.width <= 0) {
			continue;
		}
		rg_draw_crumb(st, i);
		if (i != last) {
			rect = crumb->rect;
			rect.x = crumb->rect.x + crumb->rect.width + 2;
			rect.width = RG_GLYPH_W;
			rg_text_at(st->ui, rect, ">", st->style.panel_border,
			    1);
		}
	}
}

static void
rg_draw_button(rg_state_t *st, const rg_layout_t *lay, int index)
{
	libg_rect_t	rect;
	const char	*label;
	uint32_t	fill, color;
	int		hot, off;

	if (index < 0 || index >= RG_BTN_COUNT ||
	    lay->buttons[index].width <= 0) {
		return;
	}
	label = rg_button_label(index);
	off = 0;
	if (st->path.hive[0] == '\0' &&
	    (index == RG_BTN_UP || index == RG_BTN_NEW_KEY ||
	    index == RG_BTN_NEW_VALUE || index == RG_BTN_DELETE)) {
		off = 1;
	}
	hot = st->hot_zone == RG_HOT_BUTTON && st->hot_index == index;
	fill = st->style.control;
	if (hot) {
		fill = (st->buttons & SRAPI_MOUSE_LEFT) != 0 ?
		    st->style.control_active : st->style.control_hot;
	}
	libgFillRoundRect(st->ui, lay->buttons[index], 4, fill);
	libgStrokeRoundRect(st->ui, lay->buttons[index], 4,
	    hot ? st->style.accent : st->style.panel_border);
	color = off ? st->style.panel_border : st->style.text;
	if (index == RG_BTN_DELETE && !off) {
		color = hot ? st->style.danger : st->style.text;
	}
	rect = lay->buttons[index];
	rect.x += (rect.width - (int32_t)strlen(label) * RG_GLYPH_W) / 2;
	rg_text_at(st->ui, rect, label, color, (int)strlen(label));
}

static void
rg_draw_toolbar(rg_state_t *st, const rg_layout_t *lay)
{
	int	i;

	libgFillRect(st->ui, lay->toolbar, st->style.panel);
	libgLine(st->ui, lay->toolbar.x,
	    lay->toolbar.y + lay->toolbar.height - 1,
	    lay->toolbar.x + lay->toolbar.width,
	    lay->toolbar.y + lay->toolbar.height - 1, st->style.panel_border);

	for (i = 0; i < RG_BTN_COUNT; i++) {
		rg_draw_button(st, lay, i);
	}
}

static void
rg_draw_columns(rg_state_t *st, const rg_layout_t *lay)
{
	libg_rect_t	rect;

	libgFillRect(st->ui, lay->columns, st->style.background);
	libgLine(st->ui, lay->columns.x,
	    lay->columns.y + lay->columns.height - 1,
	    lay->columns.x + lay->columns.width,
	    lay->columns.y + lay->columns.height - 1, st->style.panel_border);

	rect = lay->columns;
	rect.x = lay->keys.x + RG_GUTTER;
	rect.width = lay->keys.width - RG_GUTTER;
	rg_text_at(st->ui, rect,
	    st->path.hive[0] == '\0' ? "Hive" : "Key",
	    st->style.text_muted, rect.width / RG_GLYPH_W);

	rect.x = lay->values.x + RG_GUTTER;
	rect.width = lay->name_w - RG_GUTTER;
	rg_text_at(st->ui, rect, "Name", st->style.text_muted,
	    rect.width / RG_GLYPH_W);

	rect.x = lay->values.x + lay->name_w;
	rect.width = lay->type_w;
	rg_text_at(st->ui, rect, "Type", st->style.text_muted,
	    rect.width / RG_GLYPH_W);

	rect.x = lay->values.x + lay->name_w + lay->type_w;
	rect.width = lay->data_w;
	rg_text_at(st->ui, rect, "Data", st->style.text_muted,
	    rect.width / RG_GLYPH_W);
}

static void
rg_draw_bar(libg_context_t *ctx, const libg_style_t *style, libg_rect_t rect,
    int off, int rows, int count)
{
	libg_rect_t	thumb;
	int32_t		h, y;

	libgFillRect(ctx, rect, style->field);
	if (count <= rows || count <= 0 || rect.height <= 0) {
		return;
	}
	h = rect.height * rows / count;
	if (h < RG_ROW_H / 2) {
		h = RG_ROW_H / 2;
	}
	if (h > rect.height) {
		h = rect.height;
	}
	y = rect.height - h > 0 ?
	    (int32_t)(((int64_t)off * (rect.height - h)) / (count - rows)) : 0;
	thumb = rect;
	thumb.x += 2;
	thumb.width -= 4;
	thumb.y += y;
	thumb.height = h;
	if (thumb.width < 1) {
		thumb.width = 1;
	}
	libgFillRect(ctx, thumb, RG_COL_BAR);
}

static void
rg_draw_keys_cut(rg_state_t *st, const rg_layout_t *lay,
    const libg_rect_t *clip)
{
	libg_rect_t	row;

	if (st->keys.truncated == 0 || st->path.hive[0] == '\0') {
		return;
	}
	row = lay->keys;
	row.x += RG_GUTTER;
	row.y += lay->keys.height - RG_ROW_H;
	row.height = RG_ROW_H;
	if (clip != NULL && (clip->y >= row.y + row.height ||
	    clip->y + clip->height <= row.y)) {
		return;
	}
	libgFillRect(st->ui, row, st->style.panel);
	rg_text_at(st->ui, row, "list truncated", st->style.danger,
	    row.width / RG_GLYPH_W);
}

static void
rg_draw_key_row(rg_state_t *st, const rg_layout_t *lay, int slot)
{
	libg_rect_t	row, text;
	const char	*name;
	uint32_t	color;
	int		index, count, locked, focus, sel;

	if (slot < 0 || slot >= lay->rows) {
		return;
	}
	count = rg_row_count(st, RG_FOCUS_KEYS);
	index = st->key_off + slot;
	if (index >= count) {
		return;
	}
	row = rg_row_rect(lay->keys, slot);
	if (row.y + row.height > lay->keys.y + lay->keys.height) {
		return;
	}
	focus = st->focus == RG_FOCUS_KEYS;
	sel = st->key_sel;
	locked = 0;
	if (st->path.hive[0] == '\0') {
		name = st->hives.items[index].name;
		locked = st->hives.items[index].access == RE_ACCESS_NONE;
	} else {
		name = st->keys.items[index].name;
	}
	if (index == sel) {
		libgFillRect(st->ui, row, focus ? RG_COL_SEL :
		    RG_COL_SEL_BLUR);
	} else if (st->hot_zone == RG_HOT_KEY_ROW && st->hot_index == slot) {
		libgFillRect(st->ui, row, RG_COL_HOVER);
	} else if ((index & 1) != 0) {
		libgFillRect(st->ui, row, RG_COL_ROW_ALT);
	} else {
		libgFillRect(st->ui, row, st->style.background);
	}
	color = locked ? st->style.panel_border : st->style.text;
	if (index == sel && focus) {
		color = st->style.text;
	}
	text = row;
	text.x += RG_GUTTER;
	text.width -= 2 * RG_GUTTER;
	rg_text_at(st->ui, text, name, color, text.width / RG_GLYPH_W);
	if (locked) {
		text.x = row.x + row.width - RG_GUTTER - RG_GLYPH_W;
		text.width = RG_GLYPH_W;
		rg_text_at(st->ui, text, "-", st->style.danger, 1);
	}
	rg_draw_keys_cut(st, lay, &row);
}

static void
rg_draw_keys(rg_state_t *st, const rg_layout_t *lay)
{
	libg_rect_t	row;
	int		i, count;

	libgFillRect(st->ui, lay->keys, st->style.background);
	count = rg_row_count(st, RG_FOCUS_KEYS);

	for (i = 0; i < lay->rows; i++) {
		if (st->key_off + i >= count) {
			break;
		}
		row = rg_row_rect(lay->keys, i);
		if (row.y + row.height > lay->keys.y + lay->keys.height) {
			break;
		}
		rg_draw_key_row(st, lay, i);
	}

	if (count == 0) {
		row = lay->keys;
		row.x += RG_GUTTER;
		row.height = RG_ROW_H;
		rg_text_at(st->ui, row,
		    st->loaded ? "(no subkeys)" : "(unavailable)",
		    st->style.text_muted, row.width / RG_GLYPH_W);
	}
	rg_draw_keys_cut(st, lay, NULL);
	rg_draw_bar(st->ui, &st->style, lay->keys_bar, st->key_off, lay->rows,
	    count);
	libgLine(st->ui, lay->values.x - RG_SCROLL_W, lay->keys.y,
	    lay->values.x - RG_SCROLL_W, lay->keys.y + lay->keys.height,
	    st->style.panel_border);
}

static void
rg_draw_values_cut(rg_state_t *st, const rg_layout_t *lay,
    const libg_rect_t *clip)
{
	libg_rect_t	row;

	if (st->values.truncated == 0) {
		return;
	}
	row = lay->values;
	row.x += RG_GUTTER;
	row.y += lay->values.height - RG_ROW_H;
	row.height = RG_ROW_H;
	if (clip != NULL && (clip->y >= row.y + row.height ||
	    clip->y + clip->height <= row.y)) {
		return;
	}
	libgFillRect(st->ui, row, st->style.panel);
	rg_text_at(st->ui, row, "list truncated", st->style.danger,
	    row.width / RG_GLYPH_W);
}

static void
rg_draw_value_row(rg_state_t *st, const rg_layout_t *lay, int slot)
{
	const re_value_t	*item;
	libg_rect_t		row, text;
	uint32_t		color;
	int			index, count, focus, sel;

	if (slot < 0 || slot >= lay->rows) {
		return;
	}
	count = (int)st->values.count;
	index = st->value_off + slot;
	if (index >= count) {
		return;
	}
	row = rg_row_rect(lay->values, slot);
	if (row.y + row.height > lay->values.y + lay->values.height) {
		return;
	}
	focus = st->focus == RG_FOCUS_VALUES;
	sel = st->value_sel;
	item = &st->values.items[index];
	if (index == sel) {
		libgFillRect(st->ui, row, focus ? RG_COL_SEL :
		    RG_COL_SEL_BLUR);
	} else if (st->hot_zone == RG_HOT_VALUE_ROW &&
	    st->hot_index == slot) {
		libgFillRect(st->ui, row, RG_COL_HOVER);
	} else if ((index & 1) != 0) {
		libgFillRect(st->ui, row, RG_COL_ROW_ALT);
	} else {
		libgFillRect(st->ui, row, st->style.background);
	}

	text = row;
	text.x = lay->values.x + RG_GUTTER;
	text.width = lay->name_w - RG_GUTTER;
	rg_text_at(st->ui, text, item->name, st->style.text,
	    text.width / RG_GLYPH_W);

	text.x = lay->values.x + lay->name_w;
	text.width = lay->type_w;
	rg_text_at(st->ui, text, re_type_name(item->type), st->style.accent,
	    text.width / RG_GLYPH_W);

	text.x = lay->values.x + lay->name_w + lay->type_w;
	text.width = lay->data_w;
	color = item->readable != 0 ? st->style.text_muted : st->style.danger;
	rg_text_at(st->ui, text,
	    item->readable != 0 ? item->preview : "(denied)", color,
	    text.width / RG_GLYPH_W);
	rg_draw_values_cut(st, lay, &row);
}

static void
rg_draw_values(rg_state_t *st, const rg_layout_t *lay)
{
	libg_rect_t	row;
	int		i, count;

	libgFillRect(st->ui, lay->values, st->style.background);
	count = (int)st->values.count;

	for (i = 0; i < lay->rows; i++) {
		if (st->value_off + i >= count) {
			break;
		}
		row = rg_row_rect(lay->values, i);
		if (row.y + row.height > lay->values.y + lay->values.height) {
			break;
		}
		rg_draw_value_row(st, lay, i);
	}

	if (count == 0) {
		row = lay->values;
		row.x += RG_GUTTER;
		row.height = RG_ROW_H;
		rg_text_at(st->ui, row,
		    st->path.hive[0] == '\0' ? "(select a hive)" :
		    "(no values)", st->style.text_muted,
		    row.width / RG_GLYPH_W);
	}
	rg_draw_values_cut(st, lay, NULL);
	rg_draw_bar(st->ui, &st->style, lay->values_bar, st->value_off,
	    lay->rows, count);
}

static void
rg_draw_status(rg_state_t *st, const rg_layout_t *lay)
{
	libg_rect_t	rect;
	const char	*hint;
	int32_t		w;

	libgFillRect(st->ui, lay->status, st->style.panel);
	libgLine(st->ui, lay->status.x, lay->status.y, lay->status.x +
	    lay->status.width, lay->status.y, st->style.panel_border);

	rect = lay->status;
	rect.x += RG_PAD;
	rect.width -= 2 * RG_PAD;
	if (st->status[0] != '\0') {
		rg_text_at(st->ui, rect, st->status, st->style.text,
		    rect.width / RG_GLYPH_W);
		return;
	}
	hint = st->focus == RG_FOCUS_VALUES ?
	    "Enter edit  Del delete  Tab keys  F1 help" :
	    "Enter open  Bksp up  Tab values  F1 help";
	w = (int32_t)strlen(hint) * RG_GLYPH_W;
	if (w <= rect.width) {
		rect.x = lay->status.x + lay->status.width - RG_PAD - w;
	}
	rg_text_at(st->ui, rect, hint, st->style.text_muted,
	    rect.width / RG_GLYPH_W);
}

static void
rg_draw_field(rg_state_t *st, const rg_layout_t *lay)
{
	char		buf[RE_TEXT_MAX];
	libg_rect_t	rect, inner, bar, caret_r;
	int32_t		cx, avail, prefix;
	int		len, caret, view, n;
	size_t		step;

	rect = lay->dlg_field;
	libgFillRoundRect(st->ui, rect, 4, st->style.field_focus);
	libgStrokeRoundRect(st->ui, rect, 4, st->style.accent);

	bar.x = rect.x + 6;
	bar.y = rect.y + rect.height - 3;
	bar.width = rect.width - 12;
	bar.height = 2;
	libgFillRect(st->ui, bar, st->style.accent);

	inner = rect;
	inner.x += RG_GUTTER;
	inner.y += 2;
	inner.width -= 2 * RG_GUTTER;
	inner.height -= 4;
	avail = inner.width;
	if (avail < 1) {
		avail = 1;
	}

	len = (int)strnlen(st->dialog.text, sizeof(st->dialog.text) - 1);
	caret = st->dialog.caret;
	if (caret > len) {
		caret = len;
	}
	if (caret < 0) {
		caret = 0;
	}
	view = st->dialog.view;
	if (view > caret) {
		view = caret;
	}
	if (view < 0) {
		view = 0;
	}
	while (view > 0 && (st->dialog.text[view] & 0xC0) == 0x80) {
		view--;
	}


	while (view < caret) {
		n = caret - view;
		if (n >= (int)sizeof(buf)) {
			n = (int)sizeof(buf) - 1;
		}
		memcpy(buf, st->dialog.text + view, (size_t)n);
		buf[n] = '\0';
		prefix = 0;
		cx = 0;
		libgMeasureText(st->ui, buf, libgFontSize(st->ui), &prefix,
		    &cx);
		if (prefix <= avail) {
			break;
		}
		step = libgUtf8Decode(st->dialog.text + view, NULL);
		if (step == 0) {
			step = 1;
		}
		view += (int)step;
		if (view > caret) {
			view = caret;
		}
	}
	st->dialog.view = view;
	st->dialog.caret = caret;

	n = caret - view;
	if (n < 0) {
		n = 0;
	}
	if (n >= (int)sizeof(buf)) {
		n = (int)sizeof(buf) - 1;
	}
	memcpy(buf, st->dialog.text + view, (size_t)n);
	buf[n] = '\0';
	prefix = 0;
	cx = 0;
	libgMeasureText(st->ui, buf, libgFontSize(st->ui), &prefix, &cx);

	libgSetClip(st->ui, inner);
	libgTextPx(st->ui, inner.x,
	    inner.y + (inner.height - RG_GLYPH_H) / 2,
	    st->dialog.text + view, st->style.text, libgFontSize(st->ui));
	libgClearClip(st->ui);

	caret_r.x = inner.x + prefix;
	caret_r.y = inner.y + (inner.height - RG_GLYPH_H) / 2;
	caret_r.width = 2;
	caret_r.height = RG_GLYPH_H;
	if (caret_r.x + caret_r.width > inner.x + inner.width) {
		caret_r.x = inner.x + inner.width - caret_r.width;
	}
	if (caret_r.x < inner.x) {
		caret_r.x = inner.x;
	}
	libgFillRect(st->ui, caret_r, st->style.accent_hot);
}

static void
rg_draw_choice(rg_state_t *st, const rg_layout_t *lay, int index)
{
	libg_rect_t	rect;
	int		count;

	count = rg_choice_count(st->dialog.choice_kind);
	if (index < 0 || index >= count) {
		return;
	}
	rect = rg_row_rect(lay->dlg_field, index);
	if (rect.y + rect.height >
	    lay->dlg_field.y + lay->dlg_field.height) {
		return;
	}
	if (index == st->dialog.choice) {
		libgFillRect(st->ui, rect, RG_COL_SEL);
	} else if (st->hot_zone == RG_HOT_CHOICE &&
	    st->hot_index == index) {
		libgFillRect(st->ui, rect, RG_COL_HOVER);
	} else {
		libgFillRect(st->ui, rect, st->style.field);
	}
	rect.x += RG_GUTTER;
	rect.width -= 2 * RG_GUTTER;
	rg_text_at(st->ui, rect,
	    rg_choice_item(st->dialog.choice_kind, index), st->style.text,
	    rect.width / RG_GLYPH_W);
}

static void
rg_draw_dlg_button(rg_state_t *st, const rg_layout_t *lay, int index)
{
	libg_rect_t	rect;
	const char	*label;
	uint32_t	color;
	int		hot;

	if (index < 0 || index > 1) {
		return;
	}
	rect = index == 0 ? lay->dlg_ok : lay->dlg_cancel;
	label = index == 0 ?
	    (st->dialog.kind == RG_DLG_CONFIRM ? "Yes" : "OK") :
	    (st->dialog.kind == RG_DLG_CONFIRM ? "No" : "Cancel");
	hot = st->hot_zone == (index == 0 ? RG_HOT_DLG_OK : RG_HOT_DLG_CANCEL);
	libgFillRoundRect(st->ui, rect, 4, hot ? st->style.control_hot :
	    st->style.control);
	color = st->style.text;
	if (index == 0) {
		libgStrokeRoundRect(st->ui, rect, 4,
		    st->dialog.kind == RG_DLG_CONFIRM ? st->style.danger :
		    st->style.accent);
		if (st->dialog.kind == RG_DLG_CONFIRM) {
			color = st->style.danger;
		}
	} else {
		libgStrokeRoundRect(st->ui, rect, 4, st->style.panel_border);
	}
	rect.x += (rect.width - (int32_t)strlen(label) * RG_GLYPH_W) / 2;
	rg_text_at(st->ui, rect, label, color, (int)strlen(label));
}

static void
rg_draw_dialog(rg_state_t *st, const rg_layout_t *lay)
{
	libg_rect_t	rect, shade;
	int		i, count;

	shade.x = 0;
	shade.y = 0;
	shade.width = (int32_t)st->width;
	shade.height = (int32_t)st->height;
	libgAcrylic(st->ui, shade, 0);

	libgElevation(st->ui, lay->dlg_frame, 8, 2);
	libgFillRoundRect(st->ui, lay->dlg_frame, 8, st->style.panel);
	libgStrokeRoundRect(st->ui, lay->dlg_frame, 8, st->style.accent);

	rect = lay->dlg_frame;
	rect.x += RG_PAD;
	rect.y += RG_PAD;
	rect.width -= 2 * RG_PAD;
	rect.height = RG_GLYPH_H;
	rg_text_at(st->ui, rect, st->dialog.title, st->style.text,
	    rect.width / RG_GLYPH_W);

	if (st->dialog.kind == RG_DLG_TEXT) {
		rg_draw_field(st, lay);
	} else if (st->dialog.kind == RG_DLG_CHOICE) {
		libgFillRoundRect(st->ui, lay->dlg_field, 4, st->style.field);
		libgStrokeRoundRect(st->ui, lay->dlg_field, 4,
		    st->style.panel_border);
		count = rg_choice_count(st->dialog.choice_kind);
		for (i = 0; i < count; i++) {
			rg_draw_choice(st, lay, i);
		}
	}

	rect = lay->dlg_frame;
	rect.x += RG_PAD;
	rect.width -= 2 * RG_PAD;
	rect.height = RG_GLYPH_H;
	if (st->dialog.kind == RG_DLG_CONFIRM) {
		rect.y = lay->dlg_frame.y + RG_PAD + RG_GLYPH_H + RG_PAD;
	} else {
		rect.y = lay->dlg_field.y + lay->dlg_field.height + 4;
	}
	if (st->dialog.kind == RG_DLG_CHOICE) {
		rg_text_at(st->ui, rect,
		    rg_choice_hint(st->dialog.choice_kind,
		    st->dialog.choice), st->style.text_muted,
		    rect.width / RG_GLYPH_W);
	} else {
		rg_text_at(st->ui, rect, st->dialog.hint,
		    st->style.text_muted, rect.width / RG_GLYPH_W);
	}

	for (i = 0; i < 2; i++) {
		rg_draw_dlg_button(st, lay, i);
	}
}

static void
rg_draw_help(rg_state_t *st)
{
	libg_rect_t	rect, frame;
	int32_t		w, h;
	int		i;

	w = 46 * RG_GLYPH_W + 2 * RG_PAD;
	h = RG_HELP_LINES * (RG_GLYPH_H + 4) + 2 * RG_PAD;
	if (w > (int32_t)st->width - 2 * RG_PAD) {
		w = (int32_t)st->width - 2 * RG_PAD;
	}
	if (h > (int32_t)st->height - 2 * RG_PAD) {
		h = (int32_t)st->height - 2 * RG_PAD;
	}
	frame.x = ((int32_t)st->width - w) / 2;
	frame.y = ((int32_t)st->height - h) / 2;
	frame.width = w;
	frame.height = h;
	if (frame.x < 0) {
		frame.x = 0;
	}
	if (frame.y < 0) {
		frame.y = 0;
	}

	rect.x = 0;
	rect.y = 0;
	rect.width = (int32_t)st->width;
	rect.height = (int32_t)st->height;
	libgFillRect(st->ui, rect, RG_COL_SHADE);
	libgFillRect(st->ui, frame, st->style.panel);
	libgStrokeRect(st->ui, frame, st->style.accent);

	for (i = 0; i < RG_HELP_LINES; i++) {
		rect.x = frame.x + RG_PAD;
		rect.y = frame.y + RG_PAD + i * (RG_GLYPH_H + 4);
		rect.width = frame.width - 2 * RG_PAD;
		rect.height = RG_GLYPH_H;
		if (rect.y + rect.height > frame.y + frame.height) {
			break;
		}
		rg_text_at(st->ui, rect, rg_help_text[i],
		    i == 0 ? st->style.text : st->style.text_muted,
		    rect.width / RG_GLYPH_W);
	}
}

static void
rg_draw_element(rg_state_t *st, const rg_layout_t *lay, int zone, int index)
{
	switch (zone) {
	case RG_HOT_BUTTON:
		rg_draw_button(st, lay, index);
		break;
	case RG_HOT_CRUMB:
		rg_draw_crumb(st, index);
		break;
	case RG_HOT_KEY_ROW:
		rg_draw_key_row(st, lay, index);
		break;
	case RG_HOT_VALUE_ROW:
		rg_draw_value_row(st, lay, index);
		break;
	case RG_HOT_CHOICE:
		rg_draw_choice(st, lay, index);
		break;
	case RG_HOT_DLG_OK:
		rg_draw_dlg_button(st, lay, 0);
		break;
	case RG_HOT_DLG_CANCEL:
		rg_draw_dlg_button(st, lay, 1);
		break;
	default:
		break;
	}
}

void
rg_draw_hot(rg_state_t *st)
{
	rg_layout_t	lay;

	if (!st || !st->ui) {
		return;
	}
	rg_layout_compute(st, &lay);
	rg_clamp_view(st, &lay);
	if (libgBeginOverlay(st->ui) != LIBG_OK) {
		return;
	}
	(void)rg_hot_update(st, &lay);
	if (st->prev_hot_zone != st->hot_zone ||
	    st->prev_hot_index != st->hot_index) {
		rg_draw_element(st, &lay, st->prev_hot_zone,
		    st->prev_hot_index);
	}
	rg_draw_element(st, &lay, st->hot_zone, st->hot_index);
	st->prev_hot_zone = st->hot_zone;
	st->prev_hot_index = st->hot_index;
}

void
rg_draw(rg_state_t *st)
{
	rg_layout_t	lay;

	if (!st || !st->ui) {
		return;
	}
	rg_layout_compute(st, &lay);
	rg_clamp_view(st, &lay);
	if (libgBeginOverlay(st->ui) != LIBG_OK) {
		return;
	}
	(void)rg_hot_update(st, &lay);

	rg_draw_header(st, &lay);
	rg_draw_crumbs(st, &lay);
	rg_draw_toolbar(st, &lay);
	rg_draw_columns(st, &lay);
	rg_draw_keys(st, &lay);
	rg_draw_values(st, &lay);
	rg_draw_status(st, &lay);
	if (st->dialog.kind != RG_DLG_NONE) {
		rg_draw_dialog(st, &lay);
	}
	if (st->help) {
		rg_draw_help(st);
	}
	st->prev_hot_zone = st->hot_zone;
	st->prev_hot_index = st->hot_index;
}
