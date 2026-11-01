/* !DEFINES!

$define %type rapi_edit_t as caller owned UTF8 edit buffer and selection
$define %type rapi_log_view_t as bounded copied log and scroll anchor
$define %type rapi_event_t as driver independent input event

$define %func rapi_theme_default as function with args void
$define %func bytes_wipe as procedure with args char *bytes, u32 start, u32 end
$define %func edit_valid as function with args const rapi_edit_t *edit
$define %func rapi_edit_init as function with args rapi_edit_t *edit, char
	*bytes, u32 capacity
$define %func rapi_edit_set as function with args rapi_edit_t *edit, const char
	*text, u32 length
$define %func rapi_edit_clear as procedure with args rapi_edit_t *edit
$define %func text_lines as function with args const char *text, u32 length
$define %func rapi_log_init as function with args rapi_log_view_t *log, char
	*bytes, u32 capacity
$define %func rapi_log_append as function with args rapi_log_view_t *log, const
	char *text, u32 length
$define %func rapi_log_clear as procedure with args rapi_log_view_t *log
$define %func focus_allowed as function with args const rapi_ui_t *ui, u32 node
$define %func rapi_ui_focus as function with args rapi_ui_t *ui, u32 node
$define %func focus_cycle as procedure with args rapi_ui_t *ui, int backwards
$define %func rapi_ui_modal as function with args rapi_ui_t *ui, u32 node
$define %func hit_node as function with args const rapi_ui_t *ui, u32 index, s32
	x, s32 y
$define %func rapi_ui_hit as function with args const rapi_ui_t *ui, s32 x, s32
	y
$define %func widget_inner as function with args const rapi_ui_t *ui, const
	rapi_node_t *node
$define %func widget_style as procedure with args const rapi_ui_t *ui, u32
	index, rapi_text_style_t *style
$define %func edit_next as function with args const rapi_edit_t *edit, u32
	position
$define %func edit_previous as function with args const rapi_edit_t *edit, u32
	position
$define %func edit_columns as function with args const rapi_edit_t *edit, u32
	start, u32 end
$define %func draw_edit as procedure with args rapi_ui_t *ui, u32 index,
	rapi_canvas_t *canvas
$define %func log_inner as function with args const rapi_ui_t *ui, const
	rapi_node_t *node
$define %func log_rows as function with args const rapi_ui_t *ui, const
	rapi_node_t *node, u32 *visible
$define %func log_seek as function with args const rapi_log_view_t *log, u32
	line, u32 columns
$define %func log_row_at as function with args const rapi_log_view_t *log, u32
	offset, u32 columns
$define %func draw_scrollbar as procedure with args rapi_canvas_t *canvas,
	rapi_box_t bounds, u32 first, u32 total, u32 visible, const rapi_theme_t
	*theme, int horizontal
$define %func draw_log as procedure with args rapi_ui_t *ui, u32 index,
	rapi_canvas_t *canvas
$define %func draw_node as procedure with args rapi_ui_t *ui, u32 index,
	rapi_canvas_t *canvas
$define %func draw_tree as procedure with args rapi_ui_t *ui, u32 index,
	rapi_canvas_t *canvas, int modal
$define %func rapi_ui_draw as procedure with args rapi_ui_t *ui, rapi_canvas_t
	*canvas
$define %func action_set as procedure with args const rapi_ui_t *ui,
	rapi_action_t *action, u32 kind, u32 index
$define %func node_activate as procedure with args rapi_ui_t *ui, u32 index,
	rapi_action_t *action
$define %func edit_delete as procedure with args rapi_edit_t *edit, u32 start,
	u32 end
$define %func codepoint_encode as function with args u32 codepoint, char
	bytes[4]
$define %func edit_insert as function with args rapi_edit_t *edit, u32 codepoint
$define %func edit_key as function with args rapi_edit_t *edit, const
	rapi_event_t *event
$define %func log_scroll as procedure with args rapi_ui_t *ui, u32 index, s64
	movement, int endpoint
$define %func scroll_move as procedure with args rapi_ui_t *ui, u32 index, s64
	movement, int endpoint
$define %func scroll_target as function with args const rapi_ui_t *ui, u32 index
$define %func default_action as procedure with args rapi_ui_t *ui, rapi_action_t
	*action, int cancel
$define %func pointer_edit as procedure with args rapi_ui_t *ui, u32 index,
	const rapi_event_t *event, int dragging
$define %func rapi_ui_dispatch as function with args rapi_ui_t *ui, const
	rapi_event_t *event, rapi_action_t *action

*/

/* !SPACE!

$space %export rapi_theme_default
$space %internal bytes_wipe
$space %internal edit_valid
$space %export rapi_edit_init
$space %export rapi_edit_set
$space %export rapi_edit_clear
$space %internal text_lines
$space %export rapi_log_init
$space %export rapi_log_append
$space %export rapi_log_clear
$space %internal focus_allowed
$space %export rapi_ui_focus
$space %internal focus_cycle
$space %export rapi_ui_modal
$space %internal hit_node
$space %export rapi_ui_hit
$space %internal widget_inner
$space %internal widget_style
$space %internal edit_next
$space %internal edit_previous
$space %internal edit_columns
$space %internal draw_edit
$space %internal log_inner
$space %internal log_rows
$space %internal log_seek
$space %internal log_row_at
$space %internal draw_scrollbar
$space %internal draw_log
$space %internal draw_node
$space %internal draw_tree
$space %export rapi_ui_draw
$space %internal action_set
$space %internal node_activate
$space %internal edit_delete
$space %internal codepoint_encode
$space %internal edit_insert
$space %internal edit_key
$space %internal log_scroll
$space %internal scroll_move
$space %internal scroll_target
$space %internal default_action
$space %internal pointer_edit
$space %export rapi_ui_dispatch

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

#include <drm/rapi/internal.h>
#include <mlibc/mlibc.h>

static const rapi_theme_t default_theme = {.background = 0xFF000000U,
	.panel = 0xFF070707U,
	.text = 0xFFE0E0E0U,
	.muted = 0xFF8A8A8AU,
	.border = 0xFF2B2B2BU,
	.accent = 0xFFDDDDDDU,
	.pressed = 0xFF252525U,
	.danger = 0xFFCF6767U,
	.padding = 8,
	.gap = 8,
	.font_scale = 1};

const rapi_theme_t *
rapi_theme_default(void)
{
	return (&default_theme);
}

static void
bytes_wipe(char *bytes, u32 start, u32 end)
{
	volatile char *destination;
	u32 i;

	destination = bytes;
	for (i = start; i < end; i++) {
		destination[i] = 0;
	}
}

static int
edit_valid(const rapi_edit_t *edit)
{
	return (edit != NULL && edit->bytes != NULL && edit->capacity >= 2 &&
		edit->capacity - 1 <= ~0ULL - (u64)edit->bytes &&
		edit->length < edit->capacity && edit->cursor <= edit->length &&
		edit->anchor <= edit->length && edit->view <= edit->length);
}

int
rapi_edit_init(rapi_edit_t *edit, char *bytes, u32 capacity)
{
	if (edit == NULL || bytes == NULL || capacity < 2 ||
		capacity - 1 > ~0ULL - (u64)bytes) {
		return (RAPI_ERR_INVAL);
	}
	memset(edit, 0, sizeof(*edit));
	edit->bytes = bytes;
	edit->capacity = capacity;
	bytes_wipe(bytes, 0, capacity);
	return (RAPI_OK);
}

int
rapi_edit_set(rapi_edit_t *edit, const char *text, u32 length)
{
	u32 position, consumed, codepoint;

	if (!edit_valid(edit) || (text == NULL && length != 0) ||
		(length != 0 && length - 1 > ~0ULL - (u64)text) ||
		length >= edit->capacity) {
		return (RAPI_ERR_INVAL);
	}
	for (position = 0; position < length; position += consumed) {
		codepoint = rapi_utf8_decode(text + position, length - position,
			&consumed);
		if (codepoint < 32 || codepoint == 127 ||
			(codepoint == 0xFFFD && consumed == 1)) {
			return (RAPI_ERR_INVAL);
		}
	}
	if (length != 0) {
		memmove(edit->bytes, text, length);
	}
	bytes_wipe(edit->bytes, length, edit->capacity);
	edit->length = length;
	edit->cursor = length;
	edit->anchor = length;
	edit->view = 0;
	return (RAPI_OK);
}

void
rapi_edit_clear(rapi_edit_t *edit)
{
	if (edit == NULL || edit->bytes == NULL) {
		return;
	}
	bytes_wipe(edit->bytes, 0, edit->capacity);
	edit->length = 0;
	edit->cursor = 0;
	edit->anchor = 0;
	edit->view = 0;
}

static u32
text_lines(const char *text, u32 length)
{
	u32 count, i;

	count = 1;
	for (i = 0; i < length; i++) {
		if (text[i] == '\n' && count != 0xFFFFFFFFU) {
			count++;
		}
	}
	return (count);
}

int
rapi_log_init(rapi_log_view_t *log, char *bytes, u32 capacity)
{
	if (log == NULL || bytes == NULL || capacity < 2 ||
		capacity - 1 > ~0ULL - (u64)bytes) {
		return (RAPI_ERR_INVAL);
	}
	memset(log, 0, sizeof(*log));
	log->bytes = bytes;
	log->capacity = capacity;
	log->line_count = 1;
	log->follow = 1;
	bytes[0] = '\0';
	return (RAPI_OK);
}

int
rapi_log_append(rapi_log_view_t *log, const char *text, u32 length)
{
	u64 input_start, input_end, storage_start, storage_end, needed;
	u32 drop, position, skipped;

	if (log == NULL || log->bytes == NULL || log->capacity < 2 ||
		log->length >= log->capacity || (text == NULL && length != 0)) {
		return (RAPI_ERR_INVAL);
	}
	if (length == 0) {
		return (RAPI_OK);
	}
	input_start = (u64)text;
	if (length - 1 > ~0ULL - input_start) {
		return (RAPI_ERR_INVAL);
	}
	input_end = input_start + length - 1;
	storage_start = (u64)log->bytes;
	if (log->capacity - 1 > ~0ULL - storage_start) {
		return (RAPI_ERR_INVAL);
	}
	storage_end = storage_start + log->capacity - 1;
	if (input_start <= storage_end && storage_start <= input_end) {
		return (RAPI_ERR_INVAL);
	}
	skipped = 0;
	if (length >= log->capacity) {
		skipped = length - log->capacity + 1;
		for (position = skipped; position < length; position++) {
			if (text[position] == '\n' && position + 1 < length) {
				skipped = position + 1;
				break;
			}
		}
		while (skipped < length && ((u8)text[skipped] & 0xC0) == 0x80) {
			skipped++;
		}
		text += skipped;
		length -= skipped;
	}
	needed = (u64)log->length + length;
	drop = needed >= log->capacity ? (u32)(needed - log->capacity + 1) : 0;
	if (drop != 0) {
		for (position = 0; position < log->length; position++) {
			if (log->bytes[position] == '\n') {
				if (position + 1 >= drop) {
					drop = position + 1;
					break;
				}
			}
		}
		if (position == log->length) {
			drop = log->length;
		}
		memmove(log->bytes, log->bytes + drop, log->length - drop);
		log->length -= drop;
		log->view_offset =
			drop > log->view_offset ? 0 : log->view_offset - drop;
		log->wrap_columns = 0;
	}
	memcpy(log->bytes + log->length, text, length);
	log->length += length;
	log->bytes[log->length] = '\0';
	log->line_count = text_lines(log->bytes, log->length);
	needed = (u64)log->dropped + drop + skipped;
	log->dropped = needed > 0xFFFFFFFFU ? 0xFFFFFFFFU : (u32)needed;
	return (RAPI_CHANGED);
}

void
rapi_log_clear(rapi_log_view_t *log)
{
	if (log == NULL || log->bytes == NULL || log->capacity == 0) {
		return;
	}
	log->bytes[0] = '\0';
	log->length = 0;
	log->first_line = 0;
	log->view_offset = 0;
	log->wrap_columns = 0;
	log->line_count = 1;
	log->dropped = 0;
	log->follow = 1;
}

static int
focus_allowed(const rapi_ui_t *ui, u32 node)
{
	return (node < ui->count && rapi_node_active(ui, node) &&
		(ui->nodes[node].flags & RAPI_NODE_FOCUSABLE) != 0 &&
		(ui->modal == RAPI_NONE ||
			rapi_node_descends(ui, node, ui->modal)));
}

int
rapi_ui_focus(rapi_ui_t *ui, u32 node)
{
	if (rapi_ui_validate(ui) != RAPI_OK || !focus_allowed(ui, node)) {
		return (RAPI_ERR_INVAL);
	}
	if (ui->focus != node) {
		ui->focus = node;
		ui->dirty = 1;
	}
	return (RAPI_OK);
}

static void
focus_cycle(rapi_ui_t *ui, int backwards)
{
	u32 i, node;

	node = ui->focus < ui->count ? ui->focus
				     : (backwards ? 0 : ui->count - 1);
	for (i = 0; i < ui->count; i++) {
		if (backwards) {
			node = node == 0 ? ui->count - 1 : node - 1;
		} else {
			node = node + 1 == ui->count ? 0 : node + 1;
		}
		if (focus_allowed(ui, node)) {
			(void)rapi_ui_focus(ui, node);
			return;
		}
	}
	ui->focus = RAPI_NONE;
}

int
rapi_ui_modal(rapi_ui_t *ui, u32 node)
{
	u32 i;

	if (rapi_ui_validate(ui) != RAPI_OK) {
		return (RAPI_ERR_INVAL);
	}
	if (node == RAPI_NONE) {
		ui->modal = RAPI_NONE;
		if (focus_allowed(ui, ui->saved_focus)) {
			ui->focus = ui->saved_focus;
		} else {
			ui->focus = RAPI_NONE;
			focus_cycle(ui, 0);
		}
		ui->saved_focus = RAPI_NONE;
	} else {
		if (node >= ui->count || !rapi_node_active(ui, node) ||
			!rapi_node_descends(ui, node, ui->root)) {
			return (RAPI_ERR_INVAL);
		}
		if (ui->modal == RAPI_NONE) {
			ui->saved_focus = ui->focus;
		}
		ui->modal = node;
		ui->focus = RAPI_NONE;
		for (i = 0; i < ui->count; i++) {
			if (focus_allowed(ui, i)) {
				ui->focus = i;
				break;
			}
		}
	}
	ui->hover = RAPI_NONE;
	ui->pressed = RAPI_NONE;
	ui->dirty = 1;
	return (RAPI_OK);
}

static u32
hit_node(const rapi_ui_t *ui, u32 index, s32 x, s32 y)
{
	u32 best, child, i;

	if (!rapi_node_active(ui, index) ||
		!rapi_box_contains(ui->nodes[index].clip, x, y)) {
		return (RAPI_NONE);
	}
	best = focus_allowed(ui, index) ? index : RAPI_NONE;
	for (i = 0; i < ui->count; i++) {
		if (ui->nodes[i].parent != index) {
			continue;
		}
		child = hit_node(ui, i, x, y);
		if (child != RAPI_NONE) {
			best = child;
		}
	}
	return (best);
}

u32
rapi_ui_hit(const rapi_ui_t *ui, s32 x, s32 y)
{
	if (rapi_ui_validate(ui) != RAPI_OK) {
		return (RAPI_NONE);
	}
	return (hit_node(ui, ui->modal < ui->count ? ui->modal : ui->root, x,
		y));
}

static rapi_box_t
widget_inner(const rapi_ui_t *ui, const rapi_node_t *node)
{
	return (rapi_box_inset(node->bounds, ui->theme->padding));
}

static void
widget_style(const rapi_ui_t *ui, u32 index, rapi_text_style_t *style)
{
	memset(style, 0, sizeof(*style));
	style->font = ui->font;
	style->scale = ui->theme->font_scale;
	style->foreground = rapi_node_active(ui, index) ? ui->theme->text
							: ui->theme->muted;
	style->background = ui->theme->background;
	if ((ui->nodes[index].flags & RAPI_NODE_WRAP) != 0) {
		style->flags |= RAPI_TEXT_WRAP;
	}
}

static u32
edit_next(const rapi_edit_t *edit, u32 position)
{
	u32 consumed;

	if (position >= edit->length) {
		return (edit->length);
	}
	(void)rapi_utf8_decode(edit->bytes + position, edit->length - position,
		&consumed);
	return (position + consumed);
}

static u32
edit_previous(const rapi_edit_t *edit, u32 position)
{
	if (position == 0) {
		return (0);
	}
	position--;
	while (position != 0 && ((u8)edit->bytes[position] & 0xC0) == 0x80) {
		position--;
	}
	return (position);
}

static u32
edit_columns(const rapi_edit_t *edit, u32 start, u32 end)
{
	u32 count;

	count = 0;
	while (start < end && start < edit->length) {
		start = edit_next(edit, start);
		count++;
	}
	return (count);
}

static void
draw_edit(rapi_ui_t *ui, u32 index, rapi_canvas_t *canvas)
{
	rapi_text_style_t style;
	rapi_box_t inner, selection, caret;
	rapi_node_t *node;
	rapi_edit_t *edit;
	u32 columns, glyph_width, glyph_height;
	u32 start, end, left, right, cursor;

	node = &ui->nodes[index];
	edit = node->edit;
	rapi_draw_fill(canvas, node->bounds, ui->theme->background);
	rapi_draw_frame(canvas, node->bounds, 1,
		ui->focus == index ? ui->theme->accent : ui->theme->border);
	if (!edit_valid(edit)) {
		return;
	}
	inner = widget_inner(ui, node);
	glyph_width = ui->font->width * ui->theme->font_scale;
	glyph_height = ui->font->height * ui->theme->font_scale;
	columns = inner.width / glyph_width;
	if (columns == 0) {
		return;
	}
	if (edit->cursor < edit->view) {
		edit->view = edit->cursor;
	}
	while (edit_columns(edit, edit->view, edit->cursor) >= columns &&
		edit->view < edit->cursor) {
		edit->view = edit_next(edit, edit->view);
	}
	if (inner.height > glyph_height) {
		inner.y = rapi_position(
			(s64)inner.y + (inner.height - glyph_height) / 2);
	}
	inner.height =
		inner.height < glyph_height ? inner.height : glyph_height;
	start = edit->cursor < edit->anchor ? edit->cursor : edit->anchor;
	end = edit->cursor > edit->anchor ? edit->cursor : edit->anchor;
	if (start < edit->view) {
		start = edit->view;
	}
	if (end > start && ui->focus == index) {
		left = edit_columns(edit, edit->view, start);
		right = edit_columns(edit, edit->view, end);
		if (left < columns) {
			if (right > columns) {
				right = columns;
			}
			selection = inner;
			selection.x = rapi_position(
				(s64)selection.x + (s64)left * glyph_width);
			selection.width = (right - left) * glyph_width;
			rapi_draw_fill(canvas, selection, ui->theme->pressed);
		}
	}
	widget_style(ui, index, &style);
	style.flags &= ~RAPI_TEXT_WRAP;
	if (node->kind == RAPI_NODE_PASSWORD ||
		(node->flags & RAPI_NODE_SECRET) != 0) {
		style.flags |= RAPI_TEXT_SECRET;
	}
	rapi_draw_text(canvas, inner, edit->bytes + edit->view,
		edit->length - edit->view, &style);
	if (ui->focus == index) {
		cursor = edit_columns(edit, edit->view, edit->cursor);
		if (cursor < columns) {
			caret = inner;
			caret.x = rapi_position(
				(s64)caret.x + (s64)cursor * glyph_width);
			caret.width = 1;
			rapi_draw_fill(canvas, caret, ui->theme->accent);
		}
	}
}

static rapi_box_t
log_inner(const rapi_ui_t *ui, const rapi_node_t *node)
{
	rapi_box_t inner;

	inner = widget_inner(ui, node);
	if (inner.width > 8) {
		inner.width -= 8;
	}
	return (inner);
}

static u32
log_rows(const rapi_ui_t *ui, const rapi_node_t *node, u32 *visible)
{
	rapi_text_style_t style;
	rapi_text_metrics_t metrics;
	rapi_box_t inner;
	u32 rows, glyph_height;

	inner = log_inner(ui, node);
	glyph_height = ui->font->height * ui->theme->font_scale;
	*visible = inner.height / glyph_height;
	if (*visible == 0) {
		*visible = 1;
	}
	rows = 1;
	memset(&style, 0, sizeof(style));
	style.font = ui->font;
	style.scale = ui->theme->font_scale;
	style.flags = RAPI_TEXT_WRAP;
	if (node->log != NULL && node->log->bytes != NULL &&
		node->log->length < node->log->capacity &&
		rapi_text_measure(node->log->bytes, node->log->length, &style,
			inner.width, &metrics) == RAPI_OK) {
		rows = metrics.lines;
	}
	return (rows);
}

static u32
log_seek(const rapi_log_view_t *log, u32 line, u32 columns)
{
	u32 position, consumed, used, current;

	position = 0;
	current = 0;
	if (columns == 0) {
		columns = 1;
	}
	while (position < log->length && current < line) {
		(void)rapi_text_line(log->bytes + position,
			log->length - position, columns, RAPI_TEXT_WRAP,
			&consumed, &used);
		if (consumed == 0) {
			break;
		}
		position += consumed;
		current++;
	}
	return (position);
}

static u32
log_row_at(const rapi_log_view_t *log, u32 offset, u32 columns)
{
	u32 position, consumed, used, row;

	position = 0;
	row = 0;
	while (position < log->length) {
		(void)rapi_text_line(log->bytes + position,
			log->length - position, columns, RAPI_TEXT_WRAP,
			&consumed, &used);
		if (consumed == 0 || offset < position + consumed ||
			(position + consumed == log->length &&
				log->bytes[log->length - 1] != '\n')) {
			break;
		}
		position += consumed;
		row++;
	}
	return (row);
}

static void
draw_scrollbar(rapi_canvas_t *canvas, rapi_box_t bounds, u32 first, u32 total,
	u32 visible, const rapi_theme_t *theme, int horizontal)
{
	rapi_box_t track, thumb;
	u32 extent, size, maximum, offset;

	if (bounds.width == 0 || bounds.height == 0 || total <= visible ||
		(horizontal ? bounds.height < 4 : bounds.width < 4)) {
		return;
	}
	track = bounds;
	if (horizontal) {
		track.y = rapi_position((s64)track.y + track.height - 4);
		track.height = 4;
	} else {
		track.x = rapi_position((s64)track.x + track.width - 4);
		track.width = 4;
	}
	rapi_draw_fill(canvas, track, theme->border);
	extent = horizontal ? track.width : track.height;
	size = (u32)((u64)extent * visible / total);
	if (size < 8) {
		size = extent < 8 ? extent : 8;
	}
	maximum = total - visible;
	if (first > maximum) {
		first = maximum;
	}
	offset = (u32)((u64)(extent - size) * first / maximum);
	thumb = track;
	if (horizontal) {
		thumb.x = rapi_position((s64)thumb.x + offset);
		thumb.width = size;
	} else {
		thumb.y = rapi_position((s64)thumb.y + offset);
		thumb.height = size;
	}
	rapi_draw_fill(canvas, thumb, theme->muted);
}

static void
draw_log(rapi_ui_t *ui, u32 index, rapi_canvas_t *canvas)
{
	rapi_text_style_t style;
	rapi_box_t inner;
	rapi_node_t *node;
	rapi_log_view_t *log;
	u32 rows, visible, maximum, offset, columns;

	node = &ui->nodes[index];
	log = node->log;
	rapi_draw_fill(canvas, node->bounds, ui->theme->background);
	rapi_draw_frame(canvas, node->bounds, 1,
		ui->focus == index ? ui->theme->accent : ui->theme->border);
	if (log == NULL || log->bytes == NULL || log->length >= log->capacity) {
		return;
	}
	inner = log_inner(ui, node);
	rows = log_rows(ui, node, &visible);
	maximum = rows > visible ? rows - visible : 0;
	columns = inner.width / (ui->font->width * ui->theme->font_scale);
	if (columns == 0) {
		columns = 1;
	}
	if (!log->follow && log->wrap_columns != columns) {
		log->first_line = log_row_at(log, log->view_offset, columns);
	}
	if (log->follow || log->first_line > maximum) {
		log->first_line = maximum;
	}
	offset = log_seek(log, log->first_line, columns);
	log->view_offset = offset;
	log->wrap_columns = columns;
	widget_style(ui, index, &style);
	style.flags |= RAPI_TEXT_WRAP;
	rapi_draw_text(canvas, inner, log->bytes + offset, log->length - offset,
		&style);
	draw_scrollbar(canvas, widget_inner(ui, node), log->first_line, rows,
		visible, ui->theme, 0);
}

static void
draw_node(rapi_ui_t *ui, u32 index, rapi_canvas_t *canvas)
{
	rapi_text_style_t style;
	rapi_box_t box, inner, indicator;
	rapi_node_t *node;
	u32 color, glyph_height, filled;

	node = &ui->nodes[index];
	widget_style(ui, index, &style);
	box = node->bounds;
	glyph_height = ui->font->height * ui->theme->font_scale;
	switch (node->kind) {
	case RAPI_NODE_PANEL:
		rapi_draw_fill(canvas, box,
			index == ui->root ? ui->theme->background
					  : ui->theme->panel);
		break;
	case RAPI_NODE_DIALOG:
		rapi_draw_fill(canvas, box, ui->theme->background);
		rapi_draw_frame(canvas, box, 1, ui->theme->border);
		break;
	case RAPI_NODE_BUTTON:
		color = ui->pressed == index || ui->hover == index
				? ui->theme->pressed
				: ui->theme->panel;
		rapi_draw_fill(canvas, box, color);
		rapi_draw_frame(canvas, box, 1,
			ui->focus == index ? ui->theme->accent
					   : ui->theme->border);
		inner = widget_inner(ui, node);
		if (inner.height > glyph_height) {
			inner.y = rapi_position(
				(s64)inner.y +
				(inner.height - glyph_height) / 2);
		}
		style.flags |= RAPI_TEXT_CENTER;
		rapi_draw_text(canvas, inner, node->text, node->text_length,
			&style);
		break;
	case RAPI_NODE_EDIT:
	case RAPI_NODE_PASSWORD:
		draw_edit(ui, index, canvas);
		break;
	case RAPI_NODE_CHECK:
		indicator = box;
		indicator.width =
			glyph_height < box.width ? glyph_height : box.width;
		indicator.height =
			glyph_height < box.height ? glyph_height : box.height;
		rapi_draw_fill(canvas, indicator, ui->theme->background);
		rapi_draw_frame(canvas, indicator, 1,
			ui->focus == index ? ui->theme->accent
					   : ui->theme->border);
		if ((node->flags & RAPI_NODE_CHECKED) != 0 &&
			indicator.width >= 8 && indicator.height >= 8) {
			rapi_draw_line(canvas,
				rapi_position((s64)indicator.x + 3),
				rapi_position((s64)indicator.y +
					      indicator.height / 2),
				rapi_position(
					(s64)indicator.x + indicator.width / 2),
				rapi_position((s64)indicator.y +
					      indicator.height - 4),
				style.foreground);
			rapi_draw_line(canvas,
				rapi_position(
					(s64)indicator.x + indicator.width / 2),
				rapi_position((s64)indicator.y +
					      indicator.height - 4),
				rapi_position(
					(s64)indicator.x + indicator.width - 3),
				rapi_position((s64)indicator.y + 3),
				style.foreground);
		}
		inner = box;
		filled = indicator.width + ui->theme->gap;
		if (filled < inner.width) {
			inner.x = rapi_position((s64)inner.x + filled);
			inner.width -= filled;
			rapi_draw_text(canvas, inner, node->text,
				node->text_length, &style);
		}
		break;
	case RAPI_NODE_PROGRESS:
		rapi_draw_fill(canvas, box, ui->theme->panel);
		rapi_draw_frame(canvas, box, 1, ui->theme->border);
		if (box.width > 2 && box.height > 2 && node->maximum != 0) {
			inner = box;
			inner.x = rapi_position((s64)inner.x + 1);
			inner.y = rapi_position((s64)inner.y + 1);
			inner.width -= 2;
			inner.height -= 2;
			filled = node->value < node->maximum ? node->value
							     : node->maximum;
			inner.width = (u32)((u64)inner.width * filled /
					    node->maximum);
			rapi_draw_fill(canvas, inner, ui->theme->muted);
		}
		break;
	case RAPI_NODE_LOG:
		draw_log(ui, index, canvas);
		break;
	case RAPI_NODE_SCROLL:
		rapi_draw_fill(canvas, box, ui->theme->background);
		rapi_draw_frame(canvas, box, 1,
			ui->focus == index ? ui->theme->accent
					   : ui->theme->border);
		break;
	default:
		rapi_draw_text(canvas, box, node->text, node->text_length,
			&style);
		break;
	}
}

static void
draw_tree(rapi_ui_t *ui, u32 index, rapi_canvas_t *canvas, int modal)
{
	rapi_canvas_t local;
	rapi_box_t inner;
	u32 i;

	if ((ui->nodes[index].flags & RAPI_NODE_VISIBLE) == 0 ||
		(!modal && index == ui->modal)) {
		return;
	}
	local = *canvas;
	if (!rapi_box_intersect(canvas->clip, ui->nodes[index].clip,
		    &local.clip)) {
		return;
	}
	draw_node(ui, index, &local);
	for (i = 0; i < ui->count; i++) {
		if (ui->nodes[i].parent == index) {
			draw_tree(ui, i, &local, modal);
		}
	}
	if (ui->nodes[index].kind == RAPI_NODE_SCROLL) {
		inner = rapi_box_inset(ui->nodes[index].bounds,
			ui->nodes[index].layout.padding);
		if (ui->nodes[index].layout.axis == RAPI_LAYOUT_ROW) {
			draw_scrollbar(&local, inner,
				(u32)ui->nodes[index].scroll_x,
				ui->nodes[index].content_width, inner.width,
				ui->theme, 1);
		} else {
			draw_scrollbar(&local, inner,
				(u32)ui->nodes[index].scroll_y,
				ui->nodes[index].content_height, inner.height,
				ui->theme, 0);
		}
	}
}

void
rapi_ui_draw(rapi_ui_t *ui, rapi_canvas_t *canvas)
{
	if (rapi_ui_validate(ui) != RAPI_OK || canvas == NULL ||
		canvas->surface == NULL) {
		return;
	}
	draw_tree(ui, ui->root, canvas, 0);
	if (ui->modal < ui->count) {
		draw_tree(ui, ui->modal, canvas, 1);
	}
	ui->dirty = 0;
}

static void
action_set(const rapi_ui_t *ui, rapi_action_t *action, u32 kind, u32 index)
{
	action->kind = kind;
	action->node = index;
	action->id = index < ui->count ? ui->nodes[index].id : 0;
}

static void
node_activate(rapi_ui_t *ui, u32 index, rapi_action_t *action)
{
	rapi_node_t *node;
	u32 kind;

	if (!focus_allowed(ui, index)) {
		return;
	}
	node = &ui->nodes[index];
	kind = RAPI_ACTION_ACTIVATE;
	if (node->kind == RAPI_NODE_CHECK) {
		node->flags ^= RAPI_NODE_CHECKED;
		kind = RAPI_ACTION_CHANGE;
	} else if ((node->flags & RAPI_NODE_CANCEL) != 0) {
		kind = RAPI_ACTION_CANCEL;
	} else if ((node->flags & RAPI_NODE_DEFAULT) != 0) {
		kind = RAPI_ACTION_SUBMIT;
	}
	action_set(ui, action, kind, index);
	ui->dirty = 1;
}

static void
edit_delete(rapi_edit_t *edit, u32 start, u32 end)
{
	u32 old_length;

	if (end <= start || end > edit->length) {
		return;
	}
	old_length = edit->length;
	memmove(edit->bytes + start, edit->bytes + end, edit->length - end + 1);
	edit->length -= end - start;
	bytes_wipe(edit->bytes, edit->length, old_length + 1);
	edit->cursor = start;
	edit->anchor = start;
	if (edit->view > start) {
		edit->view = start;
	}
}

static u32
codepoint_encode(u32 codepoint, char bytes[4])
{
	if (codepoint < 32 || codepoint == 127 || codepoint > 0x10FFFF ||
		(codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
		return (0);
	}
	if (codepoint < 0x80) {
		bytes[0] = (char)codepoint;
		return (1);
	}
	if (codepoint < 0x800) {
		bytes[0] = (char)(0xC0 | (codepoint >> 6));
		bytes[1] = (char)(0x80 | (codepoint & 0x3F));
		return (2);
	}
	if (codepoint < 0x10000) {
		bytes[0] = (char)(0xE0 | (codepoint >> 12));
		bytes[1] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
		bytes[2] = (char)(0x80 | (codepoint & 0x3F));
		return (3);
	}
	bytes[0] = (char)(0xF0 | (codepoint >> 18));
	bytes[1] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
	bytes[2] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
	bytes[3] = (char)(0x80 | (codepoint & 0x3F));
	return (4);
}

static int
edit_insert(rapi_edit_t *edit, u32 codepoint)
{
	u32 start, end, length;
	char bytes[4];

	length = codepoint_encode(codepoint, bytes);
	if (length == 0) {
		return (RAPI_OK);
	}
	start = edit->cursor < edit->anchor ? edit->cursor : edit->anchor;
	end = edit->cursor > edit->anchor ? edit->cursor : edit->anchor;
	if ((u64)edit->length - (end - start) + length >= edit->capacity) {
		bytes_wipe(bytes, 0, sizeof(bytes));
		return (RAPI_ERR_RANGE);
	}
	edit_delete(edit, start, end);
	memmove(edit->bytes + edit->cursor + length, edit->bytes + edit->cursor,
		edit->length - edit->cursor + 1);
	memcpy(edit->bytes + edit->cursor, bytes, length);
	edit->length += length;
	edit->cursor += length;
	edit->anchor = edit->cursor;
	bytes_wipe(bytes, 0, sizeof(bytes));
	return (RAPI_CHANGED);
}

static int
edit_key(rapi_edit_t *edit, const rapi_event_t *event)
{
	u32 start, end, position;
	int shift;

	shift = (event->modifiers & RAPI_MOD_SHIFT) != 0;
	start = edit->cursor < edit->anchor ? edit->cursor : edit->anchor;
	end = edit->cursor > edit->anchor ? edit->cursor : edit->anchor;
	if ((event->modifiers & RAPI_MOD_CTRL) != 0) {
		if (event->key == 'a' || event->key == 'A') {
			edit->anchor = 0;
			edit->cursor = edit->length;
			return (RAPI_CHANGED);
		}
		if (event->key == 'u' || event->key == 'U') {
			rapi_edit_clear(edit);
			return (RAPI_CHANGED);
		}
		if (event->key == 'w' || event->key == 'W') {
			if (start == end) {
				while (start != 0 &&
					edit->bytes[start - 1] == ' ') {
					start = edit_previous(edit, start);
				}
				while (start != 0 &&
					edit->bytes[start - 1] != ' ') {
					start = edit_previous(edit, start);
				}
			}
			edit_delete(edit, start, end);
			return (RAPI_CHANGED);
		}
	}
	position = edit->cursor;
	switch (event->key) {
	case RAPI_KEY_BACKSPACE:
		if (start == end) {
			start = edit_previous(edit, start);
		}
		edit_delete(edit, start, end);
		return (RAPI_CHANGED);
	case RAPI_KEY_DELETE:
		if (start == end) {
			end = edit_next(edit, end);
		}
		edit_delete(edit, start, end);
		return (RAPI_CHANGED);
	case RAPI_KEY_LEFT:
		position = !shift && start != end
				   ? start
				   : edit_previous(edit, position);
		break;
	case RAPI_KEY_RIGHT:
		position = !shift && start != end ? end
						  : edit_next(edit, position);
		break;
	case RAPI_KEY_HOME:
		position = 0;
		break;
	case RAPI_KEY_END:
		position = edit->length;
		break;
	default:
		return (RAPI_OK);
	}
	edit->cursor = position;
	if (!shift) {
		edit->anchor = position;
	}
	return (RAPI_CHANGED);
}

static void
log_scroll(rapi_ui_t *ui, u32 index, s64 movement, int endpoint)
{
	rapi_box_t inner;
	rapi_node_t *node;
	rapi_log_view_t *log;
	s64 position;
	u32 rows, visible, maximum, columns;

	node = &ui->nodes[index];
	log = node->log;
	if (log == NULL || log->bytes == NULL || log->length >= log->capacity) {
		return;
	}
	rows = log_rows(ui, node, &visible);
	maximum = rows > visible ? rows - visible : 0;
	inner = log_inner(ui, node);
	columns = inner.width / (ui->font->width * ui->theme->font_scale);
	if (columns == 0) {
		columns = 1;
	}
	if (!log->follow && log->wrap_columns != columns) {
		log->first_line = log_row_at(log, log->view_offset, columns);
	}
	position = log->follow ? maximum : log->first_line;
	if (endpoint < 0) {
		position = 0;
	} else if (endpoint > 0) {
		position = maximum;
	} else {
		position += movement;
	}
	if (position < 0) {
		position = 0;
	}
	if (position > maximum) {
		position = maximum;
	}
	log->first_line = (u32)position;
	log->view_offset = log_seek(log, log->first_line, columns);
	log->wrap_columns = columns;
	log->follow = position == maximum;
	ui->dirty = 1;
}

static void
scroll_move(rapi_ui_t *ui, u32 index, s64 movement, int endpoint)
{
	rapi_node_t *node;
	s64 position, limit;
	u32 unit;

	node = &ui->nodes[index];
	if (node->kind == RAPI_NODE_LOG) {
		log_scroll(ui, index, movement, endpoint);
		return;
	}
	position = node->layout.axis == RAPI_LAYOUT_ROW ? node->scroll_x
							: node->scroll_y;
	if (endpoint < 0) {
		position = 0;
	} else if (endpoint > 0) {
		position = 0x7FFFFFFF;
	} else {
		unit = (node->layout.axis == RAPI_LAYOUT_ROW
				       ? ui->font->width
				       : ui->font->height) *
		       ui->theme->font_scale;
		limit = 0x7FFFFFFFLL / unit;
		if (movement < -limit) {
			movement = -limit;
		} else if (movement > limit) {
			movement = limit;
		}
		position += movement * unit;
	}
	if (position < 0) {
		position = 0;
	}
	if (position > 0x7FFFFFFF) {
		position = 0x7FFFFFFF;
	}
	if (node->layout.axis == RAPI_LAYOUT_ROW) {
		node->scroll_x = (s32)position;
	} else {
		node->scroll_y = (s32)position;
	}
	(void)rapi_ui_layout(ui, ui->bounds);
}

static u32
scroll_target(const rapi_ui_t *ui, u32 index)
{
	u32 depth;

	for (depth = 0; depth < RAPI_MAX_DEPTH && index < ui->count; depth++) {
		if (ui->nodes[index].kind == RAPI_NODE_LOG ||
			ui->nodes[index].kind == RAPI_NODE_SCROLL) {
			return (index);
		}
		index = ui->nodes[index].parent;
	}
	return (RAPI_NONE);
}

static void
default_action(rapi_ui_t *ui, rapi_action_t *action, int cancel)
{
	u32 i, flag;

	flag = cancel ? RAPI_NODE_CANCEL : RAPI_NODE_DEFAULT;
	for (i = 0; i < ui->count; i++) {
		if (focus_allowed(ui, i) && (ui->nodes[i].flags & flag) != 0) {
			node_activate(ui, i, action);
			return;
		}
	}
	action_set(ui, action, cancel ? RAPI_ACTION_CANCEL : RAPI_ACTION_SUBMIT,
		ui->focus);
}

static void
pointer_edit(rapi_ui_t *ui, u32 index, const rapi_event_t *event, int dragging)
{
	rapi_box_t inner;
	rapi_edit_t *edit;
	s64 column;
	u32 position;

	edit = ui->nodes[index].edit;
	if (!edit_valid(edit)) {
		return;
	}
	inner = widget_inner(ui, &ui->nodes[index]);
	if (dragging && event->x < inner.x) {
		edit->view = edit_previous(edit, edit->view);
	} else if (dragging && (s64)event->x >= (s64)inner.x + inner.width) {
		edit->view = edit_next(edit, edit->view);
	}
	column = ((s64)event->x - inner.x) /
		 (ui->font->width * ui->theme->font_scale);
	if (column < 0) {
		column = 0;
	}
	position = edit->view;
	while (column > 0 && position < edit->length) {
		position = edit_next(edit, position);
		column--;
	}
	edit->cursor = position;
	if (!dragging && (event->modifiers & RAPI_MOD_SHIFT) == 0) {
		edit->anchor = position;
	}
	ui->dirty = 1;
}

int
rapi_ui_dispatch(rapi_ui_t *ui, const rapi_event_t *event,
	rapi_action_t *action)
{
	rapi_box_t viewport;
	rapi_node_t *node;
	u32 index, target, visible, rows;
	int rc;

	if (rapi_ui_validate(ui) != RAPI_OK || event == NULL ||
		action == NULL) {
		return (RAPI_ERR_INVAL);
	}
	memset(action, 0, sizeof(*action));
	action->node = RAPI_NONE;
	if (!focus_allowed(ui, ui->focus)) {
		ui->focus = RAPI_NONE;
		focus_cycle(ui, 0);
	}
	if (event->kind == RAPI_EVENT_CANCEL) {
		default_action(ui, action, 1);
		return (RAPI_CHANGED);
	}
	if (event->kind == RAPI_EVENT_POINTER ||
		event->kind == RAPI_EVENT_WHEEL) {
		index = rapi_ui_hit(ui, event->x, event->y);
		if (event->kind == RAPI_EVENT_WHEEL) {
			target = scroll_target(ui, index);
			if (target < ui->count) {
				scroll_move(ui, target, -(s64)event->wheel * 3,
					0);
				return (RAPI_CHANGED);
			}
			return (RAPI_OK);
		}
		if (ui->hover != index) {
			ui->hover = index;
			ui->dirty = 1;
		}
		if ((event->buttons & RAPI_BUTTON_LEFT) != 0) {
			if ((ui->pointer_buttons & RAPI_BUTTON_LEFT) == 0 &&
				index < ui->count) {
				ui->pressed = index;
				(void)rapi_ui_focus(ui, index);
				if (ui->nodes[index].kind == RAPI_NODE_EDIT ||
					ui->nodes[index].kind ==
						RAPI_NODE_PASSWORD) {
					pointer_edit(ui, index, event, 0);
				}
			} else if (ui->pressed < ui->count &&
				   focus_allowed(ui, ui->pressed) &&
				   (ui->nodes[ui->pressed].kind ==
						   RAPI_NODE_EDIT ||
					   ui->nodes[ui->pressed].kind ==
						   RAPI_NODE_PASSWORD)) {
				pointer_edit(ui, ui->pressed, event, 1);
			}
		} else if (ui->pressed != RAPI_NONE) {
			target = ui->pressed;
			if (target < ui->count && focus_allowed(ui, target) &&
				(ui->nodes[target].kind == RAPI_NODE_EDIT ||
					ui->nodes[target].kind ==
						RAPI_NODE_PASSWORD)) {
				pointer_edit(ui, target, event, 1);
			}
			ui->pressed = RAPI_NONE;
			ui->dirty = 1;
			if (target == index && index < ui->count &&
				(ui->nodes[index].kind == RAPI_NODE_BUTTON ||
					ui->nodes[index].kind ==
						RAPI_NODE_CHECK)) {
				node_activate(ui, index, action);
			}
		}
		ui->pointer_buttons = event->buttons;
		return (ui->dirty ? RAPI_CHANGED : RAPI_OK);
	}
	if (event->kind == RAPI_EVENT_KEY && event->down == 0) {
		return (RAPI_OK);
	}
	if (event->kind == RAPI_EVENT_KEY && event->key == RAPI_KEY_TAB) {
		focus_cycle(ui, (event->modifiers & RAPI_MOD_SHIFT) != 0);
		return (RAPI_CHANGED);
	}
	if (event->kind == RAPI_EVENT_KEY && event->key == RAPI_KEY_ESCAPE) {
		default_action(ui, action, 1);
		return (RAPI_CHANGED);
	}
	index = ui->focus;
	if (index >= ui->count) {
		return (RAPI_OK);
	}
	node = &ui->nodes[index];
	if (event->kind == RAPI_EVENT_KEY && event->key == RAPI_KEY_ENTER) {
		if (node->kind == RAPI_NODE_BUTTON ||
			node->kind == RAPI_NODE_CHECK) {
			node_activate(ui, index, action);
		} else {
			default_action(ui, action, 0);
		}
		return (RAPI_CHANGED);
	}
	if ((node->kind == RAPI_NODE_BUTTON || node->kind == RAPI_NODE_CHECK) &&
		event->kind == RAPI_EVENT_KEY && event->key == RAPI_KEY_SPACE) {
		node_activate(ui, index, action);
		return (RAPI_CHANGED);
	}
	if (node->kind == RAPI_NODE_EDIT || node->kind == RAPI_NODE_PASSWORD) {
		if (!edit_valid(node->edit)) {
			return (RAPI_ERR_INVAL);
		}
		if (event->kind == RAPI_EVENT_TEXT &&
			(event->modifiers & (RAPI_MOD_CTRL | RAPI_MOD_ALT)) ==
				0) {
			rc = edit_insert(node->edit, event->text);
		} else if (event->kind == RAPI_EVENT_KEY) {
			rc = edit_key(node->edit, event);
		} else {
			return (RAPI_OK);
		}
		if (rc == RAPI_CHANGED) {
			ui->dirty = 1;
			action_set(ui, action, RAPI_ACTION_CHANGE, index);
		}
		return (rc);
	}
	target = scroll_target(ui, index);
	if (event->kind == RAPI_EVENT_KEY && target < ui->count) {
		viewport = rapi_box_inset(ui->nodes[target].bounds,
			ui->nodes[target].layout.padding);
		if (ui->nodes[target].layout.axis == RAPI_LAYOUT_ROW) {
			visible = viewport.width /
				  (ui->font->width * ui->theme->font_scale);
		} else {
			visible = viewport.height /
				  (ui->font->height * ui->theme->font_scale);
		}
		if (ui->nodes[target].kind == RAPI_NODE_LOG) {
			rows = log_rows(ui, &ui->nodes[target], &visible);
			(void)rows;
		}
		if (visible == 0) {
			visible = 1;
		}
		switch (event->key) {
		case RAPI_KEY_LEFT:
		case RAPI_KEY_RIGHT:
			if (ui->nodes[target].layout.axis != RAPI_LAYOUT_ROW) {
				return (RAPI_OK);
			}
			scroll_move(ui, target,
				event->key == RAPI_KEY_LEFT ? -1 : 1, 0);
			break;
		case RAPI_KEY_UP:
			scroll_move(ui, target, -1, 0);
			break;
		case RAPI_KEY_DOWN:
			scroll_move(ui, target, 1, 0);
			break;
		case RAPI_KEY_PAGE_UP:
			scroll_move(ui, target, -(s64)visible, 0);
			break;
		case RAPI_KEY_PAGE_DOWN:
			scroll_move(ui, target, visible, 0);
			break;
		case RAPI_KEY_HOME:
			scroll_move(ui, target, 0, -1);
			break;
		case RAPI_KEY_END:
			scroll_move(ui, target, 0, 1);
			break;
		default:
			return (RAPI_OK);
		}
		return (RAPI_CHANGED);
	}
	return (RAPI_OK);
}
