/* !DEFINES!

$define %type struct libg_clip_state as fields rect, valid
$define %type libg_clip_state_t as struct libg_clip_state
$define %func libg_clip_push as function with args libg_context_t *, libg_rect_t
$define %func libg_clip_pop as procedure with args libg_context_t *,
	libg_clip_state_t
$define %func libg_fill_for_state as function with args const libg_elem_t *,
	uint32_t, uint32_t, uint32_t
$define %func libg_text_color as function with args const libg_elem_t *
$define %func libg_paint_button as procedure with args libg_elem_t *
$define %func libg_field_prefix as function with args libg_elem_t *, size_t, int
$define %func libg_paint_field as procedure with args libg_elem_t *, int
$define %func libg_elem_text_px as function with args const libg_elem_t *
$define %func libg_paint_check as procedure with args libg_elem_t *, int
$define %func libg_paint_toggle as procedure with args libg_elem_t *
$define %func libg_paint_slider as procedure with args libg_elem_t *
$define %func libg_paint_progress as procedure with args libg_elem_t *
$define %func libg_paint_scrollbar as procedure with args libg_elem_t *
$define %func libg_list_hover as function with args const libg_elem_t *
$define %func libg_paint_list_text as procedure with args libg_elem_t *,
	libg_rect_t, int
$define %func libg_paint_list as procedure with args libg_elem_t *
$define %func libg_paint_tabs as procedure with args libg_elem_t *
$define %func libg_paint_card as procedure with args libg_elem_t *
$define %func libg_elem_paint_key as function with args const libg_elem_t *
$define %func libg_elem_scan as procedure with args libg_elem_t *
$define %func libg_elem_paint_self as procedure with args libg_elem_t *
$define %func libg_elem_paint_pass as procedure with args libg_elem_t *
$define %func libg_elem_paint as procedure with args libg_elem_t *
$define %func libg_elem_hit as function with args libg_elem_t *, int32_t,
	int32_t

*/

/* !SPACE!

$space %internal libg_clip_push
$space %internal libg_clip_pop
$space %internal libg_fill_for_state
$space %internal libg_text_color
$space %internal libg_paint_button
$space %internal libg_field_prefix
$space %internal libg_paint_field
$space %export libg_elem_text_px
$space %internal libg_paint_check
$space %internal libg_paint_toggle
$space %internal libg_paint_slider
$space %internal libg_paint_progress
$space %internal libg_paint_scrollbar
$space %internal libg_list_hover
$space %internal libg_paint_list_text
$space %internal libg_paint_list
$space %internal libg_paint_tabs
$space %internal libg_paint_card
$space %internal libg_elem_paint_key
$space %export libg_elem_scan
$space %internal libg_elem_paint_self
$space %internal libg_elem_paint_pass
$space %export libg_elem_paint
$space %export libg_elem_hit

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

#include <libg.h>
#include <string.h>

#include "libg_int.h"

typedef struct libg_clip_state {
	libg_rect_t rect;
	int valid;
} libg_clip_state_t;

static libg_clip_state_t
libg_clip_push(libg_context_t *ctx, libg_rect_t rect)
{
	libg_clip_state_t saved;
	int32_t right, bottom;

	saved.valid = ctx->clip_valid;
	saved.rect = (libg_rect_t){ctx->clip_x0, ctx->clip_y0,
				   ctx->clip_x1 - ctx->clip_x0,
				   ctx->clip_y1 - ctx->clip_y0};
	if (saved.valid) {
		right = rect.x + rect.width;
		bottom = rect.y + rect.height;
		if (right > ctx->clip_x1) {
			right = ctx->clip_x1;
		}
		if (bottom > ctx->clip_y1) {
			bottom = ctx->clip_y1;
		}
		if (rect.x < ctx->clip_x0) {
			rect.x = ctx->clip_x0;
		}
		if (rect.y < ctx->clip_y0) {
			rect.y = ctx->clip_y0;
		}
		rect.width = right > rect.x ? right - rect.x : 0;
		rect.height = bottom > rect.y ? bottom - rect.y : 0;
	}
	libgSetClip(ctx, rect);
	return (saved);
}

static void
libg_clip_pop(libg_context_t *ctx, libg_clip_state_t saved)
{
	if (saved.valid) {
		libgSetClip(ctx, saved.rect);
	} else {
		libgClearClip(ctx);
	}
}

static uint32_t
libg_fill_for_state(const libg_elem_t *elem, uint32_t idle, uint32_t hot,
		    uint32_t pressed)
{
	if (!libg_elem_available(elem)) {
		return (elem->ctx->theme.control_disabled);
	}
	if (elem->ctx->host_active == elem) {
		return (pressed);
	}
	return ((elem->state & LIBG_WIDGET_HOT) != 0 ? hot : idle);
}

static uint32_t
libg_text_color(const libg_elem_t *elem)
{
	const libg_theme_t *theme;

	theme = &elem->ctx->theme;
	if (!libg_elem_available(elem)) {
		return (theme->text_disabled);
	}
	switch (elem->tone) {
	case LIBG_TONE_SECONDARY:
		return (theme->text_secondary);
	case LIBG_TONE_ACCENT:
		return (theme->accent);
	case LIBG_TONE_SUCCESS:
		return (theme->success);
	case LIBG_TONE_DANGER:
		return (theme->danger);
	default:
		return (elem->style == LIBG_TYPE_CAPTION ? theme->text_secondary
							 : theme->text);
	}
}

static void
libg_paint_button(libg_elem_t *elem)
{
	libg_rect_t rect;
	const libg_theme_t *theme;
	uint32_t fill, stroke, text;
	int32_t width, height;

	theme = &elem->ctx->theme;
	rect = elem->arranged;
	stroke = theme->stroke;
	text = libg_text_color(elem);
	if (elem->style == LIBG_BUTTON_ACCENT) {
		fill = libg_fill_for_state(elem, theme->accent, theme->focus,
					   theme->control_pressed);
		if (libg_elem_available(elem)) {
			text = theme->accent_text;
		}
	} else if (elem->style == LIBG_BUTTON_SUBTLE) {
		fill = libg_fill_for_state(elem, 0, theme->control_hot,
					   theme->control_pressed);
		stroke = 0;
	} else {
		fill = libg_fill_for_state(elem, theme->control,
					   theme->control_hot,
					   theme->control_pressed);
	}
	libgFillRoundRect(elem->ctx, rect, theme->corner_control, fill);
	if (stroke != 0) {
		libgStrokeRoundRect(elem->ctx, rect, theme->corner_control,
				    stroke);
	}
	libgMeasureText(elem->ctx, elem->text, 0, &width, &height);
	libgText(elem->ctx, rect.x + (rect.width - width) / 2,
		 rect.y + (rect.height - height) / 2, elem->text, text);
	if (elem->ctx->host_focus == elem && libg_elem_available(elem)) {
		libgFocusRing(elem->ctx, rect, theme->corner_control);
	}
}

static int32_t
libg_field_prefix(libg_elem_t *elem, size_t length, int mask)
{
	char prefix[4096];
	size_t pos, count, bytes;
	int32_t width, height;

	if (!mask) {
		memcpy(prefix, elem->text, length);
		prefix[length] = '\0';
	} else {
		pos = 0;
		count = 0;
		while (pos < length) {
			bytes = libgUtf8Decode(elem->text + pos, NULL);
			pos += bytes != 0 ? bytes : 1;
			prefix[count++] = '*';
		}
		prefix[count] = '\0';
	}
	libgMeasureText(elem->ctx, prefix, 0, &width, &height);
	return (width);
}

static void
libg_paint_field(libg_elem_t *elem, int mask)
{
	char dots[4096];
	libg_clip_state_t clip;
	libg_rect_t rect, inner, selection, caret;
	const libg_theme_t *theme;
	const char *shown;
	size_t len, pos, count, bytes;
	uint32_t fill, stroke, color;
	int32_t left, right, width, height, caret_x;
	int focused, enabled;

	theme = &elem->ctx->theme;
	rect = elem->arranged;
	enabled = libg_elem_available(elem);
	focused = elem->ctx->host_focus == elem && enabled &&
	    elem->ctx->window_active;
	fill = enabled ? theme->layer : theme->control_disabled;
	stroke = focused ? theme->accent : theme->stroke;
	color = enabled ? theme->text : theme->text_disabled;
	libgFillRoundRect(elem->ctx, rect, theme->corner_control, fill);
	libgStrokeRoundRect(elem->ctx, rect, theme->corner_control, stroke);
	inner = rect;
	inner.x += 10;
	inner.width -= 20;
	if (inner.width <= 0) {
		return;
	}
	caret_x = libg_field_prefix(elem, elem->caret, mask);
	if (focused) {
		if (caret_x - elem->text_scroll > inner.width - 4) {
			elem->text_scroll = caret_x - inner.width + 4;
		} else if (caret_x < elem->text_scroll) {
			elem->text_scroll = caret_x;
		}
	}
	clip = libg_clip_push(elem->ctx, inner);
	shown = elem->text;
	len = strlen(elem->text);
	if (mask) {
		count = 0;
		for (pos = 0; pos < len; pos += bytes != 0 ? bytes : 1) {
			bytes = libgUtf8Decode(elem->text + pos, NULL);
			dots[count++] = '*';
		}
		dots[count] = '\0';
		shown = dots;
	}
	if (focused && elem->anchor != elem->caret) {
		left = libg_field_prefix(elem, elem->anchor, mask);
		right = caret_x;
		if (left > right) {
			width = left;
			left = right;
			right = width;
		}
		selection = inner;
		selection.x += left - elem->text_scroll;
		selection.width = right - left;
		selection.y += 5;
		selection.height -= 10;
		libgFillRoundRect(
		    elem->ctx, selection, 2,
		    libgBlendColor(theme->layer, theme->accent, 96));
	}
	if (len == 0 && elem->placeholder[0] != '\0' && !focused) {
		shown = elem->placeholder;
		color = enabled ? theme->text_secondary : theme->text_disabled;
	}
	libgMeasureText(elem->ctx, shown, 0, &width, &height);
	libgText(elem->ctx, inner.x - elem->text_scroll,
		 rect.y + (rect.height - height) / 2, shown, color);
	if (focused) {
		caret = (libg_rect_t){inner.x + caret_x - elem->text_scroll,
				      rect.y + 7, 1, rect.height - 14};
		libgFillRect(elem->ctx, caret, theme->focus);
	}
	libg_clip_pop(elem->ctx, clip);
}

int32_t
libg_elem_text_px(const libg_elem_t *elem)
{
	if (elem->kind == LIBG_KIND_TEXT &&
	    (elem->style == LIBG_TYPE_TITLE ||
	     elem->style == LIBG_TYPE_SUBTITLE ||
	     elem->style == LIBG_TYPE_CAPTION)) {
		return (libgTypeSize(elem->style));
	}
	return (0);
}

static void
libg_paint_check(libg_elem_t *elem, int radio)
{
	libg_rect_t rect, box, text;
	const libg_theme_t *theme;
	uint32_t accent, stroke;

	theme = &elem->ctx->theme;
	rect = elem->arranged;
	box = (libg_rect_t){rect.x, rect.y + (rect.height - 18) / 2, 18, 18};
	accent =
	    libg_elem_available(elem) ? theme->accent : theme->control_disabled;
	stroke =
	    libg_elem_available(elem) ? theme->stroke : theme->text_disabled;
	if (radio) {
		libgStrokeCircle(elem->ctx, box.x + 9, box.y + 9, 8, stroke);
		if (elem->checked) {
			libgFillCircle(elem->ctx, box.x + 9, box.y + 9, 5,
				       accent);
		}
	} else if (elem->checked) {
		libgFillRoundRect(elem->ctx, box, 4, accent);
		libgLine(elem->ctx, box.x + 4, box.y + 9, box.x + 8, box.y + 13,
			 theme->accent_text);
		libgLine(elem->ctx, box.x + 8, box.y + 13, box.x + 14,
			 box.y + 5, theme->accent_text);
	} else {
		libgStrokeRoundRect(elem->ctx, box, 4, stroke);
	}
	text = rect;
	text.x += 28;
	text.width -= 28;
	libgTextInRect(elem->ctx, text, elem->text, libg_text_color(elem), 0);
}

static void
libg_paint_toggle(libg_elem_t *elem)
{
	libg_rect_t rect, track, text;
	const libg_theme_t *theme;
	uint32_t fill, knob;
	int32_t knob_x;

	theme = &elem->ctx->theme;
	rect = elem->arranged;
	track = (libg_rect_t){rect.x, rect.y + (rect.height - 22) / 2, 42, 22};
	fill = libg_elem_available(elem)
		   ? (elem->checked ? theme->accent : theme->control)
		   : theme->control_disabled;
	knob = libg_elem_available(elem)
		   ? (elem->checked ? theme->accent_text : theme->text)
		   : theme->text_disabled;
	libgFillRoundRect(elem->ctx, track, 11, fill);
	if (!elem->checked) {
		libgStrokeRoundRect(elem->ctx, track, 11, theme->stroke);
	}
	knob_x = track.x + (elem->checked ? 31 : 11);
	libgFillCircle(elem->ctx, knob_x, track.y + 11, 7, knob);
	text = rect;
	text.x += 52;
	text.width -= 52;
	libgTextInRect(elem->ctx, text, elem->text, libg_text_color(elem), 0);
}

static void
libg_paint_slider(libg_elem_t *elem)
{
	libg_rect_t rect, track, fill;
	const libg_theme_t *theme;
	int64_t range, position;

	theme = &elem->ctx->theme;
	rect = elem->arranged;
	range = (int64_t)elem->vmax - elem->vmin;
	if (range <= 0) {
		range = 1;
	}
	position = (int64_t)(elem->value - elem->vmin) *
		   (rect.width > 12 ? rect.width - 12 : 0) / range;
	track =
	    (libg_rect_t){rect.x, rect.y + rect.height / 2 - 2, rect.width, 4};
	fill = track;
	fill.width = (int32_t)position + 6;
	libgFillRoundRect(elem->ctx, track, 2, theme->control);
	libgFillRoundRect(elem->ctx, fill, 2, theme->accent);
	libgFillCircle(elem->ctx, rect.x + (int32_t)position + 6,
		       rect.y + rect.height / 2, 7, libg_text_color(elem));
}

static void
libg_paint_progress(libg_elem_t *elem)
{
	libg_rect_t rect, fill;

	rect = elem->arranged;
	rect.y += (rect.height - 4) / 2;
	rect.height = 4;
	fill = rect;
	fill.width = (int32_t)((int64_t)rect.width *
			       libg_clamp_i32(elem->value, 0, 100) / 100);
	libgFillRoundRect(elem->ctx, rect, 2, elem->ctx->theme.control);
	libgFillRoundRect(elem->ctx, fill, 2, elem->ctx->theme.accent);
}

static void
libg_paint_scrollbar(libg_elem_t *elem)
{
	if (elem->thumb.height > 0) {
		libgFillRoundRect(elem->ctx, elem->thumb, 3,
				  elem->ctx->host_active == elem
				      ? elem->ctx->theme.accent
				      : elem->ctx->theme.stroke);
	}
}

static int
libg_list_hover(const libg_elem_t *elem)
{
	if (!libg_elem_available(elem) ||
	    !libg_rect_contains(elem->viewport, elem->ctx->mouse_x,
		elem->ctx->mouse_y)) {
		return (-1);
	}
	return (libg_list_row_at(elem, elem->ctx->mouse_y));
}

static void
libg_paint_list_text(libg_elem_t *elem, libg_rect_t row, int index)
{
	libg_rect_t text, grip;
	const libg_theme_t *theme;
	int32_t title_height, detail_height, detail_size;
	int i;

	theme = &elem->ctx->theme;
	text = row;
	text.x += elem->list_drag != NULL ? 24 : 12;
	text.width -= elem->list_drag != NULL ? 36 : 24;
	if (elem->list_drag != NULL) {
		grip.x = row.x + 10;
		grip.y = row.y + row.height / 2 - 4;
		grip.width = 6;
		grip.height = 1;
		for (i = 0; i < 3; i++) {
			libgFillRect(elem->ctx, grip, theme->text_secondary);
			grip.y += 4;
		}
	}
	if (elem->items[index].detail[0] != '\0') {
		detail_size = libgTypeSize(LIBG_TYPE_CAPTION);
		title_height = libgLineBoxHeight(elem->ctx, 0, 0);
		detail_height = libgLineBoxHeight(elem->ctx, detail_size, 0);
		text.y += (row.height - title_height - detail_height -
		    LIBG_LIST_DETAIL_SPACING) / 2;
		text.height = title_height;
		libgTextInRect(elem->ctx, text, elem->items[index].text,
		    libg_text_color(elem), 0);
		text.y += title_height + LIBG_LIST_DETAIL_SPACING;
		text.height = detail_height;
		libgTextInRect(elem->ctx, text, elem->items[index].detail,
		    theme->text_secondary, detail_size);
	} else {
		libgTextInRect(elem->ctx, text, elem->items[index].text,
		    libg_text_color(elem), 0);
	}
}

static void
libg_paint_list(libg_elem_t *elem)
{
	libg_clip_state_t clip;
	libg_rect_t rect, row, text, marker;
	const libg_theme_t *theme;
	libg_list_drag_t *drag;
	int64_t top, bottom;
	int32_t height;
	int i, hovered;

	theme = &elem->ctx->theme;
	rect = elem->arranged;
	libgFillRoundRect(elem->ctx, rect, theme->corner_overlay, theme->card);
	libgStrokeRoundRect(elem->ctx, rect, theme->corner_overlay,
			    theme->stroke);
	clip = libg_clip_push(elem->ctx, elem->viewport);
	height = elem->row_height;
	if (height <= 0) {
		libg_clip_pop(elem->ctx, clip);
		return;
	}
	drag = elem->list_drag;
	hovered = libg_list_hover(elem);
	for (i = 0; i < elem->item_count; i++) {
		if (drag != NULL && drag->dragging && i == drag->source) {
			continue;
		}
		row = elem->viewport;
		top = drag != NULL && drag->positions != NULL ?
		    (int64_t)drag->positions[i] : (int64_t)i * height;
		top += elem->viewport.y - elem->scroll;
		if (top + height < elem->viewport.y ||
		    top >= (int64_t)elem->viewport.y + elem->viewport.height) {
			continue;
		}
		row.y = (int32_t)top;
		row.height = height - 2;
		if (i == elem->selected) {
			libgFillRoundRect(
			    elem->ctx, row, 5,
			    libgBlendColor(theme->card, theme->accent, 48));
			marker = (libg_rect_t){row.x + 2, row.y + 8, 3,
					       row.height - 16};
			libgFillRoundRect(elem->ctx, marker, 1, theme->accent);
		} else if (i == hovered && libg_elem_available(elem)) {
			libgFillRoundRect(elem->ctx, row, 5,
					  theme->control_hot);
		}
		libg_paint_list_text(elem, row, i);
	}
	if (elem->item_count == 0) {
		text = elem->viewport;
		text.x += 12;
		libgTextInRect(elem->ctx, text,
			       elem->placeholder[0] != '\0' ? elem->placeholder
							    : "No items",
			       theme->text_secondary, 0);
	}
	drag = elem->list_drag;
	if (drag != NULL && elem->ctx->host_active == elem &&
	    drag->dragging && drag->source >= 0 &&
	    drag->source < elem->item_count) {
		row = elem->viewport;
		row.height = height - 2;
		top = (int64_t)elem->ctx->mouse_y - drag->offset;
		bottom = (int64_t)row.y + (elem->viewport.height > height
		    ? elem->viewport.height - height : 0);
		row.y = (int32_t)(top < row.y ? row.y : top > bottom
		    ? bottom : top);
		libgFillRoundRect(elem->ctx, row, 5, theme->control_pressed);
		libgStrokeRoundRect(elem->ctx, row, 5, theme->accent);
		libg_paint_list_text(elem, row, drag->source);

	}
	libg_clip_pop(elem->ctx, clip);
	libg_paint_scrollbar(elem);
	if (elem->ctx->host_focus == elem && libg_elem_available(elem)) {
		libgFocusRing(elem->ctx, rect, theme->corner_overlay);
	}
}

static void
libg_paint_tabs(libg_elem_t *elem)
{
	libg_rect_t box, sidebar, row, text, marker;
	libg_elem_t *child;
	const libg_theme_t *theme;
	int i, hot;

	theme = &elem->ctx->theme;
	box = libg_elem_content(elem);
	sidebar = box;
	libgFillRect(elem->ctx, elem->arranged, theme->layer);
	if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
		sidebar.height = LIBG_CONTROL_HEIGHT + 12;
	} else {
		sidebar.width = elem->tab_width;
	}
	libgFillRoundRect(elem->ctx, sidebar, 8, theme->card);
	hot = libg_tabs_hit(elem, elem->ctx->mouse_x, elem->ctx->mouse_y);
	i = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		row = sidebar;
		row.height = LIBG_CONTROL_HEIGHT + 8;
		if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
			row.x += i * elem->tab_width;
			row.width = elem->tab_width;
		} else {
			row.x += 6;
			row.width -= 12;
			row.y += 8 + i * (LIBG_CONTROL_HEIGHT + 12);
		}
		if (i == elem->selected) {
			libgFillRoundRect(
			    elem->ctx, row, 6,
			    libgBlendColor(theme->card, theme->accent, 40));
			marker = (libg_rect_t){row.x + 2, row.y + 10, 3,
					       row.height - 20};
			libgFillRoundRect(elem->ctx, marker, 1, theme->accent);
		} else if (i == hot) {
			libgFillRoundRect(elem->ctx, row, 6,
					  theme->control_hot);
		}
		text = row;
		text.x += 16;
		text.width -= 24;
		libgTextInRect(elem->ctx, text, child->text, theme->text, 0);
		i++;
	}
}

static void
libg_paint_card(libg_elem_t *elem)
{
	const libg_theme_t *theme;

	theme = &elem->ctx->theme;
	if (elem->kind == LIBG_KIND_WINDOW) {
		libgFillRect(elem->ctx, elem->arranged, theme->layer);
	} else if (elem->kind == LIBG_KIND_SEPARATOR) {
		libgFillRect(elem->ctx, elem->arranged, theme->stroke);
	} else {
		libgFillRoundRect(elem->ctx, elem->arranged,
				  theme->corner_overlay, theme->card);
		libgStrokeRoundRect(elem->ctx, elem->arranged,
				    theme->corner_overlay, theme->card_stroke);
	}
}

static uint32_t
libg_elem_paint_key(const libg_elem_t *elem)
{
	const char *text;
	uint32_t key;
	int i;

	key = 2166136261U;
#define LIBG_KEY(value) (key = (key ^ (uint32_t)(value)) * 16777619U)
	LIBG_KEY(elem->kind);
	LIBG_KEY(elem->kind == LIBG_KIND_BUTTON
		     ? elem->state & LIBG_WIDGET_HOT : 0);
	LIBG_KEY(elem->ctx->host_active == elem);
	LIBG_KEY(elem->ctx->host_focus == elem);
	LIBG_KEY(elem->ctx->window_active);
	if (elem->kind == LIBG_KIND_LIST || elem->kind == LIBG_KIND_COMBO) {
		LIBG_KEY(libg_list_hover(elem));
	} else if (elem->kind == LIBG_KIND_TABS) {
		LIBG_KEY(libg_tabs_hit(elem, elem->ctx->mouse_x,
				       elem->ctx->mouse_y));
	}
	LIBG_KEY(elem->style);
	LIBG_KEY(elem->tone);
	LIBG_KEY(libg_elem_available(elem));
	LIBG_KEY(elem->checked);
	LIBG_KEY(elem->selected);
	LIBG_KEY(elem->value);
	LIBG_KEY(elem->vmin);
	LIBG_KEY(elem->vmax);
	LIBG_KEY(elem->scroll);
	LIBG_KEY(elem->item_count);
	LIBG_KEY(elem->list_drag != NULL);
	if (elem->list_drag != NULL && elem->ctx->host_active == elem &&
	    elem->list_drag->dragging) {
		LIBG_KEY(elem->list_drag->source);
		LIBG_KEY(elem->list_drag->insertion);
		LIBG_KEY(elem->list_drag->last_y);
	}
	LIBG_KEY(elem->caret);
	LIBG_KEY(elem->anchor);
	LIBG_KEY(elem->arranged.x);
	LIBG_KEY(elem->arranged.y);
	LIBG_KEY(elem->arranged.width);
	LIBG_KEY(elem->arranged.height);
	LIBG_KEY(elem->ctx->theme_generation);
	for (text = elem->text; *text != '\0'; text++) {
		LIBG_KEY((uint8_t)*text);
	}
	for (i = 0; i < elem->item_count; i++) {
		for (text = elem->items[i].text; *text != '\0'; text++) {
			LIBG_KEY((uint8_t)*text);
		}
		for (text = elem->items[i].detail; *text != '\0'; text++) {
			LIBG_KEY((uint8_t)*text);
		}
		LIBG_KEY(0x1f);
	}
#undef LIBG_KEY
	return (key);
}

void
libg_elem_scan(libg_elem_t *elem)
{
	libg_elem_t *child;
	uint32_t key;

	if (elem == NULL) {
		return;
	}
	if (!elem->visible) {
		if (elem->painted) {
			libgInvalidateRect(elem->ctx, elem->arranged);
		}
		elem->painted = 0;
		return;
	}
	key = libg_elem_paint_key(elem);
	if (!elem->painted || key != elem->paint_key) {
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
	elem->paint_key = key;
	elem->painted = 1;
	for (child = elem->first; child != NULL; child = child->next) {
		libg_elem_scan(child);
	}
}

static void
libg_elem_paint_self(libg_elem_t *elem)
{
	switch (elem->kind) {
	case LIBG_KIND_CANVAS:
		if (elem->onpaint != NULL) {
			elem->onpaint(elem, elem->ctx, elem->paint_userdata);
		}
		break;
	case LIBG_KIND_BUTTON:
		libg_paint_button(elem);
		break;
	case LIBG_KIND_TEXTBOX:
	case LIBG_KIND_PASSWORD:
		libg_paint_field(elem, elem->kind == LIBG_KIND_PASSWORD);
		break;
	case LIBG_KIND_TEXT:
		libgTextPx(elem->ctx, elem->arranged.x, elem->arranged.y,
			   elem->text, libg_text_color(elem),
			   libg_elem_text_px(elem));
		break;
	case LIBG_KIND_CHECK:
	case LIBG_KIND_RADIO:
		libg_paint_check(elem, elem->kind == LIBG_KIND_RADIO);
		break;
	case LIBG_KIND_TOGGLE:
		libg_paint_toggle(elem);
		break;
	case LIBG_KIND_SLIDER:
		libg_paint_slider(elem);
		break;
	case LIBG_KIND_PROGRESS:
		libg_paint_progress(elem);
		break;
	case LIBG_KIND_LIST:
	case LIBG_KIND_COMBO:
		libg_paint_list(elem);
		break;
	case LIBG_KIND_TABS:
		libg_paint_tabs(elem);
		break;
	case LIBG_KIND_SCROLL:
		libg_paint_scrollbar(elem);
		break;
	case LIBG_KIND_IMAGE:
		if (elem->image != NULL) {
			libgImageDrawScaled(elem->ctx, elem->image,
					    elem->arranged);
		}
		break;
	case LIBG_KIND_WINDOW:
	case LIBG_KIND_BORDER:
	case LIBG_KIND_DIALOG:
	case LIBG_KIND_FLYOUT:
	case LIBG_KIND_TOOLTIP:
	case LIBG_KIND_INFOBAR:
	case LIBG_KIND_TITLEBAR:
	case LIBG_KIND_CMDBAR:
	case LIBG_KIND_NAV:
	case LIBG_KIND_SEPARATOR:
		libg_paint_card(elem);
		break;
	default:
		break;
	}
}

static void
libg_elem_paint_pass(libg_elem_t *elem)
{
	libg_clip_state_t clip, viewport_clip;
	libg_elem_t *child;

	clip = libg_clip_push(elem->ctx, elem->arranged);
	if (elem->ctx->clip_x0 >= elem->ctx->clip_x1 ||
	    elem->ctx->clip_y0 >= elem->ctx->clip_y1) {
		libg_clip_pop(elem->ctx, clip);
		return;
	}
	libg_elem_paint_self(elem);
	viewport_clip.valid = 0;
	if (elem->kind == LIBG_KIND_SCROLL) {
		viewport_clip = libg_clip_push(elem->ctx, elem->viewport);
	}
	for (child = elem->first; child != NULL; child = child->next) {
		if (child->visible) {
			libg_elem_paint_pass(child);
		}
	}
	if (elem->kind == LIBG_KIND_SCROLL) {
		libg_clip_pop(elem->ctx, viewport_clip);
	}
	libg_clip_pop(elem->ctx, clip);
}

void
libg_elem_paint(libg_elem_t *elem)
{
	libg_clip_state_t clip;
	libg_rect_t damage;

	if (elem == NULL || !elem->visible) {
		return;
	}
	libg_elem_scan(elem);
	damage = libgInvalidRect(elem->ctx);
	if (damage.width <= 0 || damage.height <= 0) {
		return;
	}
	/* Restore every layer in the damage, including unchanged children. */
	clip = libg_clip_push(elem->ctx, damage);
	libg_elem_paint_pass(elem);
	libg_clip_pop(elem->ctx, clip);
}

libg_elem_t *
libg_elem_hit(libg_elem_t *elem, int32_t x, int32_t y)
{
	libg_elem_t *child, *hit;
	int interactive;

	if (elem == NULL || !libg_elem_available(elem) ||
	    !libg_rect_contains(elem->arranged, x, y)) {
		return (NULL);
	}
	if (elem->kind != LIBG_KIND_SCROLL ||
	    libg_rect_contains(elem->viewport, x, y)) {
		for (child = elem->last; child != NULL; child = child->prev) {
			hit = libg_elem_hit(child, x, y);
			if (hit != NULL) {
				return (hit);
			}
		}
	}
	interactive =
	    elem->onclick != NULL || elem->handlers[LIBG_EVENT_CLICK] != NULL;
	switch (elem->kind) {
	case LIBG_KIND_BUTTON:
	case LIBG_KIND_TEXTBOX:
	case LIBG_KIND_PASSWORD:
	case LIBG_KIND_CHECK:
	case LIBG_KIND_TOGGLE:
	case LIBG_KIND_RADIO:
	case LIBG_KIND_SLIDER:
	case LIBG_KIND_LIST:
	case LIBG_KIND_SCROLL:
		interactive = 1;
		break;
	case LIBG_KIND_TABS:
		interactive = libg_tabs_hit(elem, x, y) >= 0;
		break;
	default:
		break;
	}
	return (interactive ? elem : NULL);
}
