/* !DEFINES!

$define %func libgKeyCharacter as function with args uint32_t, uint32_t
$define %func libgResetInput as procedure with args libg_context_t *
$define %func libg_focusable as function with args const libg_elem_t *
$define %func libg_focus_search as procedure with args libg_elem_t *,
	libg_elem_t *, libg_elem_t **, libg_elem_t **, libg_elem_t **,
	libg_elem_t **, int *
$define %func libg_focus_step as procedure with args libg_context_t *, int
$define %func libg_field_next as function with args const char *, size_t
$define %func libg_field_at as function with args libg_elem_t *, int32_t
$define %func libg_field_replace as function with args libg_elem_t *, const char
	*, size_t
$define %func libg_field_input as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_click_element as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_selection_key as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_scroll_input as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_scrollbar_press as function with args libg_context_t *,
	libg_elem_t *, int32_t, int32_t
$define %func libg_elem_input as procedure with args libg_context_t *

*/

/* !SPACE!

$space %export libgKeyCharacter
$space %export libgResetInput
$space %internal libg_focusable
$space %internal libg_focus_search
$space %internal libg_focus_step
$space %internal libg_field_next
$space %internal libg_field_at
$space %internal libg_field_replace
$space %internal libg_field_input
$space %internal libg_click_element
$space %internal libg_selection_key
$space %internal libg_scroll_input
$space %internal libg_scrollbar_press
$space %export libg_elem_input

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
#include <stdlib.h>
#include <string.h>

#include "libg_int.h"

#define LIBG_KEY_A 0x04
#define LIBG_KEY_ENTER 0x28
#define LIBG_KEY_TAB 0x2b
#define LIBG_KEY_HOME 0x4a
#define LIBG_KEY_PAGEUP 0x4b
#define LIBG_KEY_DELETE 0x4c
#define LIBG_KEY_END 0x4d
#define LIBG_KEY_PAGEDOWN 0x4e
#define LIBG_KEY_RIGHT 0x4f
#define LIBG_KEY_LEFT 0x50
#define LIBG_KEY_DOWN 0x51
#define LIBG_KEY_UP 0x52

uint32_t
libgKeyCharacter(uint32_t usage, uint32_t modifiers)
{
	static const struct {
		uint32_t usage;
		char plain, shifted;
	} punctuation[] = {
	    {0x2c, ' ', ' '}, {0x2d, '-', '_'},	 {0x2e, '=', '+'},
	    {0x2f, '[', '{'}, {0x30, ']', '}'},	 {0x31, '\\', '|'},
	    {0x33, ';', ':'}, {0x34, '\'', '"'}, {0x35, '`', '~'},
	    {0x36, ',', '<'}, {0x37, '.', '>'},	 {0x38, '/', '?'},
	    {0x54, '/', '/'}, {0x55, '*', '*'},	 {0x56, '-', '-'},
	    {0x57, '+', '+'}, {0x63, '.', '.'}};
	static const char plain[] = "1234567890";
	static const char shifted[] = "!@#$%^&*()";
	size_t i;
	int shift;

	if ((modifiers & (SRAPI_MOD_CTRL | SRAPI_MOD_ALT | SRAPI_MOD_SUPER)) !=
	    0) {
		return (0);
	}
	shift = (modifiers & (SRAPI_MOD_LSHIFT | SRAPI_MOD_RSHIFT)) != 0;
	if (usage >= 0x04 && usage <= 0x1d) {
		return ((shift ? 'A' : 'a') + usage - 0x04);
	}
	if (usage >= 0x1e && usage <= 0x27) {
		return ((uint32_t)(shift ? shifted[usage - 0x1e]
					 : plain[usage - 0x1e]));
	}
	for (i = 0; i < sizeof(punctuation) / sizeof(punctuation[0]); i++) {
		if (punctuation[i].usage == usage) {
			return ((uint32_t)(unsigned char)(shift ? punctuation[i]
								      .shifted
								: punctuation[i]
								      .plain));
		}
	}
	if (usage >= 0x59 && usage <= 0x61) {
		return ('1' + usage - 0x59);
	}
	if (usage == 0x62) {
		return ('0');
	}
	return (0);
}

void
libgResetInput(libg_context_t *ctx)
{
	if (ctx != NULL) {
		ctx->mouse_pressed = 0;
		ctx->mouse_released = 0;
		ctx->text_count = 0;
		ctx->text_input[0] = '\0';
		ctx->backspace_count = 0;
		ctx->submit_pressed = 0;
		ctx->key_pressed = 0;
		ctx->wheel_y = 0;
	}
}

static int
libg_focusable(const libg_elem_t *elem)
{
	if (!libg_elem_available(elem)) {
		return (0);
	}
	switch (elem->kind) {
	case LIBG_KIND_BUTTON:
	case LIBG_KIND_TEXTBOX:
	case LIBG_KIND_PASSWORD:
	case LIBG_KIND_CHECK:
	case LIBG_KIND_TOGGLE:
	case LIBG_KIND_RADIO:
	case LIBG_KIND_SLIDER:
	case LIBG_KIND_LIST:
	case LIBG_KIND_TABS:
		return (1);
	default:
		return (0);
	}
}

static void
libg_focus_search(libg_elem_t *elem, libg_elem_t *focus, libg_elem_t **first,
		  libg_elem_t **last, libg_elem_t **next,
		  libg_elem_t **previous, int *seen)
{
	libg_elem_t *child;

	if (elem == NULL || !libg_elem_available(elem)) {
		return;
	}
	if (libg_focusable(elem)) {
		if (*first == NULL) {
			*first = elem;
		}
		if (elem == focus) {
			*previous = *last;
			*seen = 1;
		} else if (*seen && *next == NULL) {
			*next = elem;
		}
		*last = elem;
	}
	for (child = elem->first; child != NULL; child = child->next) {
		libg_focus_search(child, focus, first, last, next, previous,
				  seen);
	}
}

static void
libg_focus_step(libg_context_t *ctx, int reverse)
{
	libg_elem_t *first, *last, *next, *previous, *parent, *focus;
	int32_t offset;
	int seen;

	first = NULL;
	last = NULL;
	next = NULL;
	previous = NULL;
	seen = 0;
	libg_focus_search(ctx->host_root, ctx->host_focus, &first, &last, &next,
			  &previous, &seen);
	focus = reverse ? (previous != NULL ? previous : last)
			: (next != NULL ? next : first);
	if (focus == NULL) {
		return;
	}
	(void)libgElemFocus(focus);
	for (parent = focus->parent; parent != NULL; parent = parent->parent) {
		if (parent->kind == LIBG_KIND_SCROLL) {
			offset = focus->arranged.y - parent->viewport.y;
			if (offset < 0) {
				parent->scroll += offset;
			} else if (offset + focus->arranged.height >
				   parent->viewport.height) {
				parent->scroll += offset +
						  focus->arranged.height -
						  parent->viewport.height;
			}
			libg_elem_layout_dirty(parent);
		}
	}
}

static size_t
libg_field_next(const char *text, size_t pos)
{
	size_t bytes;

	bytes = libgUtf8Decode(text + pos, NULL);
	return (text[pos] != '\0' ? pos + (bytes != 0 ? bytes : 1) : pos);
}

static size_t
libg_field_at(libg_elem_t *elem, int32_t x)
{
	char glyph[8];
	size_t pos, next, len;
	int32_t width, advance, previous;

	len = strlen(elem->text);
	pos = 0;
	previous = 0;
	width = 0;
	x -= elem->arranged.x + 10 - elem->text_scroll;
	while (pos < len) {
		next = libg_field_next(elem->text, pos);
		memcpy(glyph, elem->text + pos, next - pos);
		glyph[next - pos] = '\0';
		libgMeasureText(elem->ctx, glyph, 0, &advance, NULL);
		width += advance;
		if (x < (previous + width) / 2) {
			break;
		}
		previous = width;
		pos = next;
	}
	return (pos);
}

static int
libg_field_replace(libg_elem_t *elem, const char *insert, size_t length)
{
	char *text;
	size_t first, last, old_length, new_length, position;
	int result;

	first = elem->caret < elem->anchor ? elem->caret : elem->anchor;
	last = elem->caret > elem->anchor ? elem->caret : elem->anchor;
	old_length = strlen(elem->text);
	new_length = old_length - (last - first) + length;
	if (new_length > elem->max_length) {
		return (0);
	}
	text = malloc(new_length + 1);
	if (text == NULL) {
		return (0);
	}
	memcpy(text, elem->text, first);
	if (length != 0) {
		memcpy(text + first, insert, length);
	}
	memcpy(text + first + length, elem->text + last, old_length - last + 1);
	position = first + length;
	result = libgElemTrySetText(elem, text);
	free(text);
	if (result != LIBG_OK) {
		return (0);
	}
	elem->caret = position;
	elem->anchor = position;
	return (1);
}

static void
libg_field_input(libg_context_t *ctx, libg_elem_t *elem)
{
	size_t len, old_caret;
	uint32_t i, key;
	int changed, shift, control;

	len = strlen(elem->text);
	old_caret = elem->caret;
	key = ctx->key_pressed;
	shift = (ctx->key_mods & (SRAPI_MOD_LSHIFT | SRAPI_MOD_RSHIFT)) != 0;
	control = (ctx->key_mods & SRAPI_MOD_CTRL) != 0;
	changed = 0;
	if (key == LIBG_KEY_A && control) {
		libgTextBoxSelectAll(elem);
		return;
	}
	if (key == LIBG_KEY_HOME) {
		elem->caret = 0;
	} else if (key == LIBG_KEY_END) {
		elem->caret = len;
	} else if (key == LIBG_KEY_LEFT) {
		elem->caret = libgUtf8Prev(elem->text, elem->caret);
	} else if (key == LIBG_KEY_RIGHT) {
		elem->caret = libg_field_next(elem->text, elem->caret);
	}
	if (elem->caret != old_caret && !shift) {
		elem->anchor = elem->caret;
	}
	if (!elem->readonly) {
		for (i = 0; i < ctx->backspace_count; i++) {
			if (elem->caret == elem->anchor) {
				elem->anchor =
				    libgUtf8Prev(elem->text, elem->caret);
			}
			changed |= libg_field_replace(elem, NULL, 0);
		}
		if (key == LIBG_KEY_DELETE) {
			if (elem->caret == elem->anchor) {
				elem->anchor =
				    libg_field_next(elem->text, elem->caret);
			}
			changed |= libg_field_replace(elem, NULL, 0);
		}
		if (ctx->text_count != 0) {
			changed |= libg_field_replace(elem, ctx->text_input,
						      ctx->text_count);
		}
	}
	if (changed) {
		libg_elem_binding_write(elem, LIBG_PROP_TEXT);
		elem->state |= LIBG_WIDGET_CHANGED;
		libg_elem_event(elem, LIBG_EVENT_CHANGE);
	}
	if (ctx->submit_pressed) {
		elem->state |= LIBG_WIDGET_SUBMIT;
		libg_elem_event(elem, LIBG_EVENT_SUBMIT);
	}
	if (elem->caret != old_caret) {
		libgInvalidateRect(ctx, elem->arranged);
	}
}

static void
libg_click_element(libg_context_t *ctx, libg_elem_t *elem)
{
	libg_elem_t *child;
	int selected, old;

	if (!libg_elem_available(elem)) {
		return;
	}
	elem->state |= LIBG_WIDGET_CLICKED;
	if (elem->kind == LIBG_KIND_CHECK || elem->kind == LIBG_KIND_TOGGLE ||
	    elem->kind == LIBG_KIND_RADIO) {
		if (elem->kind == LIBG_KIND_RADIO && elem->parent != NULL) {
			for (child = elem->parent->first; child != NULL;
			     child = child->next) {
				if (child->kind == LIBG_KIND_RADIO &&
				    child != elem) {
					libgToggleSet(child, 0);
					libg_elem_binding_write(
					    child, LIBG_PROP_CHECKED);
				}
			}
			libgToggleSet(elem, 1);
		} else {
			libgToggleSet(elem, !elem->checked);
		}
		libg_elem_binding_write(elem, LIBG_PROP_CHECKED);
		libg_elem_event(elem, LIBG_EVENT_CHANGE);
	}
	if (elem->kind == LIBG_KIND_LIST && elem->row_height > 0 &&
	    libg_rect_contains(elem->viewport, ctx->mouse_x, ctx->mouse_y)) {
		old = elem->selected;
		selected = libg_list_row_at(elem, ctx->mouse_y);
		libgListSelect(elem, selected);
		libg_elem_binding_write(elem, LIBG_PROP_SELECTED);
		if (old != elem->selected) {
			libg_elem_event(elem, LIBG_EVENT_CHANGE);
		}
	}
	if (elem->kind == LIBG_KIND_TABS) {
		selected = libg_tabs_hit(elem, ctx->mouse_x, ctx->mouse_y);
		if (selected >= 0) {
			libgTabsSelect(elem, selected);
			libg_elem_binding_write(elem, LIBG_PROP_SELECTED);
			libg_elem_event(elem, LIBG_EVENT_CHANGE);
		}
	}
	libg_elem_event(elem, LIBG_EVENT_CLICK);
}

static void
libg_selection_key(libg_context_t *ctx, libg_elem_t *elem)
{
	libg_elem_t *child;
	int selected, count, step;

	count = elem->item_count;
	if (elem->kind == LIBG_KIND_TABS) {
		count = 0;
		for (child = elem->first; child != NULL; child = child->next) {
			count++;
		}
	}
	if (count == 0) {
		return;
	}
	selected = elem->selected >= 0 ? elem->selected : 0;
	step =
	    elem->row_height > 0 ? elem->viewport.height / elem->row_height : 1;
	if (step < 1) {
		step = 1;
	}
	switch (ctx->key_pressed) {
	case LIBG_KEY_UP:
	case LIBG_KEY_LEFT:
		selected--;
		break;
	case LIBG_KEY_DOWN:
	case LIBG_KEY_RIGHT:
		selected++;
		break;
	case LIBG_KEY_HOME:
		selected = 0;
		break;
	case LIBG_KEY_END:
		selected = count - 1;
		break;
	case LIBG_KEY_PAGEUP:
		selected = step > selected ? 0 : selected - step;
		break;
	case LIBG_KEY_PAGEDOWN:
		selected =
		    step > count - 1 - selected ? count - 1 : selected + step;
		break;
	default:
		return;
	}
	selected = libg_clamp_i32(selected, 0, count - 1);
	if (elem->selected == selected) {
		return;
	}
	if (elem->kind == LIBG_KIND_TABS) {
		libgTabsSelect(elem, selected);
	} else {
		libgListSelect(elem, selected);
	}
	libg_elem_binding_write(elem, LIBG_PROP_SELECTED);
	libg_elem_event(elem, LIBG_EVENT_CHANGE);
}

static void
libg_scroll_input(libg_context_t *ctx, libg_elem_t *elem)
{
	int64_t position, scroll;
	int32_t travel, limit, old;

	limit = libg_elem_scroll_limit(elem);
	old = elem->scroll;
	scroll = old;
	if (ctx->wheel_y != 0) {
		scroll -= (int64_t)ctx->wheel_y * 40;
		ctx->wheel_y = 0;
	}
	if (ctx->host_active == elem && ctx->drag_grab != LIBG_DRAG_NONE &&
	    (ctx->mouse_buttons & LIBG_MOUSE_LEFT) != 0) {
		travel = elem->viewport.height - elem->thumb.height;
		position =
		    (int64_t)ctx->mouse_y - elem->viewport.y - ctx->drag_grab;
		if (travel > 0) {
			scroll = position * limit / travel;
		}
	}
	elem->scroll = (int32_t)(scroll < 0	  ? 0
				 : scroll > limit ? limit
						  : scroll);
	if (old != elem->scroll) {
		if (elem->kind == LIBG_KIND_SCROLL) {
			libg_elem_layout_dirty(elem);
		} else {
			libg_elem_scroll_geometry(elem);
			libgInvalidateRect(ctx, elem->arranged);
		}
	}
}

static int
libg_scrollbar_press(libg_context_t *ctx, libg_elem_t *elem,
    int32_t x, int32_t y)
{
	libg_rect_t bar;

	if (elem->thumb.height == 0) {
		return (0);
	}
	bar = elem->thumb;
	bar.y = elem->viewport.y;
	bar.height = elem->viewport.height;
	bar.x -= 3;
	bar.width += 6;
	if (!libg_rect_contains(bar, x, y)) {
		return (0);
	}
	ctx->host_active = elem;
	ctx->drag_grab =
	    libg_rect_contains(elem->thumb, x, y)
		? y - elem->thumb.y
		: elem->thumb.height / 2;
	libg_scroll_input(ctx, elem);
	return (1);
}

void
libg_elem_input(libg_context_t *ctx)
{
	libg_elem_t *hit, *active, *focus, *view, *pressed, *pressed_view;
	int32_t value;
	int dragged, clicked;

	hit = libg_elem_hit(ctx->host_root, ctx->mouse_x, ctx->mouse_y);
	ctx->host_hot = hit;
	if (hit != NULL) {
		hit->state |= LIBG_WIDGET_HOT;
	}
	if (ctx->host_focus != NULL && !libg_elem_available(ctx->host_focus)) {
		ctx->host_focus = NULL;
	}
	if (ctx->key_pressed == LIBG_KEY_TAB) {
		libg_focus_step(ctx, (ctx->key_mods & (SRAPI_MOD_LSHIFT |
						       SRAPI_MOD_RSHIFT)) != 0);
	}
	view = hit;
	while (view != NULL && view->kind != LIBG_KIND_LIST &&
	       view->kind != LIBG_KIND_SCROLL) {
		view = view->parent;
	}
	if (view != NULL && ctx->wheel_y != 0) {
		libg_scroll_input(ctx, view);
	}
	dragged = 0;
	if (ctx->mouse_pressed) {
		pressed = libg_elem_hit(ctx->host_root, ctx->mouse_press_x,
		    ctx->mouse_press_y);
		pressed_view = pressed;
		while (pressed_view != NULL &&
		    pressed_view->kind != LIBG_KIND_LIST &&
		    pressed_view->kind != LIBG_KIND_SCROLL) {
			pressed_view = pressed_view->parent;
		}
		ctx->host_active = pressed;
		ctx->drag_grab = LIBG_DRAG_NONE;
		if (pressed != NULL && libg_focusable(pressed)) {
			(void)libgElemFocus(pressed);
		} else {
			ctx->host_focus = NULL;
		}
		if (pressed_view != NULL) {
			dragged = libg_scrollbar_press(ctx, pressed_view,
			    ctx->mouse_press_x, ctx->mouse_press_y);
		}
		if (!dragged && pressed != NULL) {
			if (pressed->kind == LIBG_KIND_LIST) {
				libg_list_drag_press(ctx, pressed);
			} else if (pressed->kind == LIBG_KIND_TEXTBOX ||
			    pressed->kind == LIBG_KIND_PASSWORD) {
				pressed->caret = libg_field_at(pressed,
				    ctx->mouse_press_x);
				pressed->anchor = pressed->caret;
			}
		}
	}
	active = ctx->host_active;
	if (active != NULL && libg_elem_available(active)) {
		active->state |= LIBG_WIDGET_ACTIVE;
		if (active->kind == LIBG_KIND_SCROLL ||
		    active->kind == LIBG_KIND_LIST) {
			libg_scroll_input(ctx, active);
			if (active->kind == LIBG_KIND_LIST &&
			    ctx->drag_grab == LIBG_DRAG_NONE) {
				libg_list_drag_input(ctx, active);
				if (ctx->host_active != active) {
					return;
				}
			}
		}
		if ((ctx->mouse_buttons & LIBG_MOUSE_LEFT) != 0) {
			if (active->kind == LIBG_KIND_SLIDER &&
			    active->arranged.width > 0) {
				value =
				    active->vmin +
				    (int32_t)((int64_t)(ctx->mouse_x -
							active->arranged.x) *
					      (active->vmax - active->vmin) /
					      active->arranged.width);
				value = libg_clamp_i32(value, active->vmin,
						       active->vmax);
				if (value != active->value) {
					active->value = value;
					libg_elem_binding_write(
					    active, LIBG_PROP_VALUE);
					libg_elem_event(active,
							LIBG_EVENT_CHANGE);
				}
			} else if (!ctx->mouse_pressed &&
				   (active->kind == LIBG_KIND_TEXTBOX ||
				    active->kind == LIBG_KIND_PASSWORD)) {
				active->caret =
				    libg_field_at(active, ctx->mouse_x);
			}
		}
		if (ctx->mouse_released) {
			dragged = active->list_drag != NULL &&
			    active->list_drag->source >= 0 &&
			    active->list_drag->dragging;
			clicked = hit == active &&
			    ctx->drag_grab == LIBG_DRAG_NONE;
			ctx->host_active = NULL;
			ctx->drag_grab = LIBG_DRAG_NONE;
			if (dragged) {
				libg_list_drag_release(ctx, active);
			} else {
				if (active->list_drag != NULL) {
					active->list_drag->source = -1;
					active->list_drag->insertion = -1;
					active->list_drag->dragging = 0;
				}
				if (clicked) {
					libg_click_element(ctx, active);
				}
			}
		}
	}
	focus = ctx->host_focus;
	if (focus != NULL && libg_elem_available(focus)) {
		focus->state |= LIBG_WIDGET_ACTIVE;
		if (focus->kind == LIBG_KIND_TEXTBOX ||
		    focus->kind == LIBG_KIND_PASSWORD) {
			libg_field_input(ctx, focus);
		} else if (focus->kind == LIBG_KIND_LIST ||
			   focus->kind == LIBG_KIND_TABS) {
			libg_selection_key(ctx, focus);
		} else if (ctx->submit_pressed || ctx->key_pressed == 0x2c) {
			libg_click_element(ctx, focus);
		}
	}
}
