/* !DEFINES!

$define %func libg_list_copy as function with args const char *
$define %func libg_list_free as procedure with args libg_list_row_t *, size_t
$define %func libgListClear as procedure with args libg_elem_t *
$define %func libgListSetRows as function with args libg_elem_t *, const
	libg_list_row_t *, size_t
$define %func libgListAdd as procedure with args libg_elem_t *, const char *
$define %func libgListCount as function with args const libg_elem_t *
$define %func libgListText as function with args const libg_elem_t *, size_t
$define %func libgListSelected as function with args const libg_elem_t *
$define %func libgListSelect as procedure with args libg_elem_t *, int
$define %func libgListSetReorderable as function with args libg_elem_t *, int
$define %func libgListOnReorder as function with args libg_elem_t *,
	libg_click_fn, void *
$define %func libgListReorderIndices as function with args const libg_elem_t *,
	int *, int *
$define %func libg_list_drag_press as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_list_drag_input as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_list_drag_release as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libgTabsSelect as procedure with args libg_elem_t *, int
$define %func libgTabsSelected as function with args const libg_elem_t *
$define %func libg_tabs_hit as function with args const libg_elem_t *, int32_t,
	int32_t

$define %func libg_list_motion_retarget as procedure with args libg_elem_t *
$define %func libg_list_animate_tree as function with args libg_elem_t *,
	uint64_t
$define %func libg_list_row_at as function with args const libg_elem_t *,
	int32_t

*/

/* !SPACE!

$space %internal libg_list_motion_retarget
$space %export libg_list_animate_tree, libg_list_row_at
$space %internal libg_list_copy
$space %internal libg_list_free
$space %export libgListClear
$space %export libgListSetRows
$space %export libgListAdd
$space %export libgListCount
$space %export libgListText
$space %export libgListSelected
$space %export libgListSelect
$space %export libgListSetReorderable, libgListOnReorder
$space %export libgListReorderIndices
$space %export libg_list_drag_press, libg_list_drag_input
$space %export libg_list_drag_release
$space %export libgTabsSelect
$space %export libgTabsSelected
$space %export libg_tabs_hit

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
#include <limits.h>
#include <native.h>
#include <stdlib.h>
#include <string.h>

#include "libg_int.h"

#define LIBG_LIST_MOTION_MS 160u

static char *
libg_list_copy(const char *text)
{
	char *copy;
	size_t size;

	size = strlen(text != NULL ? text : "") + 1;
	copy = malloc(size);
	if (copy != NULL) {
		memcpy(copy, text != NULL ? text : "", size);
	}
	return (copy);
}

static void
libg_list_free(libg_list_row_t *rows, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++) {
		free((void *)rows[i].text);
		free((void *)rows[i].detail);
	}
	free(rows);
}

void
libgListClear(libg_elem_t *elem)
{
	if (elem == NULL) {
		return;
	}
	if (elem->list_drag != NULL) {
		if (elem->ctx->host_active == elem) {
			elem->ctx->host_active = NULL;
			elem->ctx->drag_grab = LIBG_DRAG_NONE;
		}
		free(elem->list_drag->positions);
		elem->list_drag->positions = NULL;
		elem->list_drag->origins = NULL;
		elem->list_drag->targets = NULL;
		elem->list_drag->motion_count = 0;
		elem->list_drag->animating = 0;
		elem->list_drag->source = -1;
		elem->list_drag->insertion = -1;
		elem->list_drag->dragging = 0;
		elem->list_drag->from = elem->list_drag->to = -1;
	}
	libg_list_free(elem->items, elem->item_count);
	elem->items = NULL;
	elem->item_count = 0;
	elem->selected = -1;
	elem->scroll = 0;
	elem->list_model = NULL;
	libg_elem_layout_dirty(elem);
}

int
libgListSetRows(libg_elem_t *elem, const libg_list_row_t *rows, size_t count)
{
	libg_list_row_t *copy;
	size_t i;
	int selected;

	if (elem == NULL || (count != 0 && rows == NULL) ||
	    count > INT_MAX / LIBG_CONTROL_HEIGHT) {
		return (LIBG_ERR_INVAL);
	}
	/* Keep motion and selection when the model publishes identical rows. */
	if (count == (size_t)elem->item_count) {
		for (i = 0; i < count; i++) {
			if (strcmp(elem->items[i].text,
			    rows[i].text != NULL ? rows[i].text : "") != 0 ||
			    strcmp(elem->items[i].detail, rows[i].detail != NULL
				? rows[i].detail : "") != 0) {
				break;
			}
		}
		if (i == count) {
			return (LIBG_OK);
		}
	}
	copy = count != 0 ? calloc(count, sizeof(*copy)) : NULL;
	if (count != 0 && copy == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	for (i = 0; i < count; i++) {
		copy[i].text = libg_list_copy(rows[i].text);
		copy[i].detail = libg_list_copy(rows[i].detail);
		if (copy[i].text == NULL || copy[i].detail == NULL) {
			libg_list_free(copy, count);
			return (LIBG_ERR_NOMEM);
		}
	}
	selected = elem->selected;
	libgListClear(elem);
	elem->items = copy;
	elem->item_count = (int)count;
	elem->selected = selected < (int)count ? selected : -1;
	libg_elem_layout_dirty(elem);
	return (LIBG_OK);
}

void
libgListAdd(libg_elem_t *elem, const char *text)
{
	libg_list_row_t *rows;
	char *copy, *detail;
	size_t count;

	if (elem == NULL || text == NULL ||
	    elem->item_count >= INT_MAX / LIBG_CONTROL_HEIGHT) {
		return;
	}
	copy = libg_list_copy(text);
	detail = libg_list_copy("");
	if (copy == NULL || detail == NULL) {
		free(copy);
		free(detail);
		return;
	}
	count = (size_t)elem->item_count + 1;
	rows = realloc(elem->items, count * sizeof(*rows));
	if (rows == NULL) {
		free(copy);
		free(detail);
		return;
	}
	rows[elem->item_count].text = copy;
	rows[elem->item_count].detail = detail;
	elem->items = rows;
	elem->item_count++;
	libg_elem_layout_dirty(elem);
}

size_t
libgListCount(const libg_elem_t *elem)
{
	return (elem != NULL ? (size_t)elem->item_count : 0);
}

const char *
libgListText(const libg_elem_t *elem, size_t index)
{
	if (elem == NULL || index >= (size_t)elem->item_count) {
		return ("");
	}
	return (elem->items[index].text);
}

int
libgListSelected(const libg_elem_t *elem)
{
	return (elem != NULL ? elem->selected : -1);
}

void
libgListSelect(libg_elem_t *elem, int index)
{
	int64_t top, bottom;

	if (elem == NULL) {
		return;
	}
	elem->selected = index >= 0 && index < elem->item_count ? index : -1;
	if (elem->selected >= 0 && elem->row_height > 0) {
		top = (int64_t)elem->selected * elem->row_height;
		bottom = top + elem->row_height;
		if (bottom > elem->content_h) {
			bottom = elem->content_h;
		}
		if (top > bottom) {
			top = bottom;
		}
		if (top < elem->scroll) {
			elem->scroll = (int32_t)top;
		} else if (bottom >
			   (int64_t)elem->scroll + elem->viewport.height) {
			elem->scroll =
			    (int32_t)(bottom - elem->viewport.height);
		}
		elem->scroll = libg_clamp_i32(elem->scroll, 0,
					      libg_elem_scroll_limit(elem));
	}
	libgInvalidateRect(elem->ctx, elem->arranged);
}

int
libgListSetReorderable(libg_elem_t *elem, int enabled)
{
	libg_list_drag_t *drag;

	if (elem == NULL || elem->kind != LIBG_KIND_LIST) {
		return (LIBG_ERR_INVAL);
	}
	if (!enabled) {
		if (elem->list_drag == NULL) {
			return (LIBG_OK);
		}
		if (elem->ctx->host_active == elem) {
			elem->ctx->host_active = NULL;
			elem->ctx->drag_grab = LIBG_DRAG_NONE;
		}
		free(elem->list_drag->positions);
		free(elem->list_drag);
		elem->list_drag = NULL;
	} else if (elem->list_drag == NULL) {
		drag = calloc(1, sizeof(*drag));
		if (drag == NULL) {
			return (LIBG_ERR_NOMEM);
		}
		drag->source = drag->insertion = -1;
		drag->from = drag->to = -1;
		elem->list_drag = drag;
	}
	libgInvalidateRect(elem->ctx, elem->arranged);
	return (LIBG_OK);
}

int
libgListOnReorder(libg_elem_t *elem, libg_click_fn fn, void *userdata)
{
	int result;

	result = libgListSetReorderable(elem, 1);
	if (result != LIBG_OK) {
		return (result);
	}
	elem->list_drag->handler = fn;
	elem->list_drag->userdata = userdata;
	return (LIBG_OK);
}

int
libgListReorderIndices(const libg_elem_t *elem, int *from, int *to)
{
	if (elem == NULL || elem->list_drag == NULL || from == NULL ||
	    to == NULL || elem->list_drag->from < 0) {
		return (LIBG_ERR_INVAL);
	}
	*from = elem->list_drag->from;
	*to = elem->list_drag->to;
	return (LIBG_OK);
}

static void
libg_list_motion_retarget(libg_elem_t *elem)
{
	libg_list_drag_t *drag;
	float target;
	int i, to, slot, changed;

	drag = elem->list_drag;
	if (drag == NULL || drag->positions == NULL) {
		return;
	}
	to = drag->insertion;
	if (to > drag->source) {
		to--;
	}
	changed = 0;
	for (i = 0; i < elem->item_count; i++) {
		slot = i;
		if (drag->dragging && to >= 0) {
			if (i > drag->source && i <= to) {
				slot--;
			} else if (i < drag->source && i >= to) {
				slot++;
			}
		}
		target = (float)((int64_t)slot * elem->row_height);
		if (drag->targets[i] != target) {
			drag->targets[i] = target;
			changed = 1;
		}
	}
	for (i = 0; !changed && !drag->dragging &&
	    i < elem->item_count; i++) {
		changed |= drag->positions[i] != drag->targets[i];
	}
	if (changed) {
		memcpy(drag->origins, drag->positions,
		    drag->motion_count * sizeof(*drag->origins));
		drag->motion_ms = drag->tick_ms;
		drag->animating = 1;
	}
}

int
libg_list_row_at(const libg_elem_t *elem, int32_t y)
{
	const libg_list_drag_t *drag;
	int64_t position;
	float top;
	int i;

	if (elem->row_height <= 0) {
		return (-1);
	}
	position = (int64_t)y - elem->viewport.y + elem->scroll;
	drag = elem->list_drag;
	if (drag != NULL && drag->positions != NULL) {
		for (i = 0; i < elem->item_count; i++) {
			top = drag->positions[i];
			if (position >= top &&
			    position < top + elem->row_height) {
				return (i);
			}
		}
		return (-1);
	}
	i = (int)(position / elem->row_height);
	return (position >= 0 && i < elem->item_count ? i : -1);
}

int
libg_list_animate_tree(libg_elem_t *elem, uint64_t now)
{
	libg_elem_t *child;
	libg_list_drag_t *drag;
	uint64_t elapsed;
	float phase, ease, position, lower, upper;
	int i, active, changed;

	if (elem == NULL || !elem->visible) {
		return (0);
	}
	drag = elem->list_drag;
	active = changed = 0;
	if (drag != NULL && drag->positions != NULL) {
		drag->tick_ms = now;
		if (drag->motion_height != elem->row_height) {
			for (i = 0; i < elem->item_count; i++) {
				position = (float)((int64_t)i *
				    elem->row_height);
				drag->positions[i] = position;
				drag->origins[i] = drag->targets[i] = position;
			}
			drag->motion_height = elem->row_height;
			drag->animating = 0;
			if (drag->dragging) {
				elem->ctx->host_active = NULL;
			}
		}
		if (drag->dragging && (elem->ctx->host_active != elem ||
		    !libg_elem_available(elem))) {
			/* Return rows to their slots after losing capture. */
			drag->dragging = 0;
			drag->source = drag->insertion = -1;
			libg_list_motion_retarget(elem);
		}
		if (drag->animating) {
			elapsed = now >= drag->motion_ms
			    ? now - drag->motion_ms : 0;
			phase = elapsed >= LIBG_LIST_MOTION_MS ? 1.0f :
			    (float)elapsed / LIBG_LIST_MOTION_MS;
			ease = 1.0f - (1.0f - phase) * (1.0f - phase) *
			    (1.0f - phase);
			for (i = 0; i < elem->item_count; i++) {
				if (drag->dragging && i == drag->source) {
					continue;
				}
				position = drag->origins[i] +
				    (drag->targets[i] -
					drag->origins[i]) * ease;
				changed |= (int32_t)position !=
				    (int32_t)drag->positions[i];
				drag->positions[i] = position;
			}
			drag->animating = phase < 1.0f;
		}
		if (drag->dragging && drag->source >= 0) {
			position = (float)((int64_t)elem->ctx->mouse_y -
			    drag->offset - elem->viewport.y + elem->scroll);
			lower = (float)elem->scroll;
			upper = lower;
			if (elem->viewport.height > elem->row_height) {
				upper += elem->viewport.height -
				    elem->row_height;
			}
			position = position < lower ? lower : position > upper
			    ? upper : position;
			changed |= position != drag->positions[drag->source];
			drag->positions[drag->source] = position;
		}
		active = drag->animating || drag->dragging;
		if (changed) {
			libgInvalidateRect(elem->ctx, elem->arranged);
		}
	}
	for (child = elem->first; child != NULL; child = child->next) {
		active |= libg_list_animate_tree(child, now);
	}
	return (active);
}

void
libg_list_drag_press(libg_context_t *ctx, libg_elem_t *elem)
{
	libg_list_drag_t *drag;
	float *motion;
	int64_t position;
	int i, source;

	drag = elem->list_drag;
	if (drag == NULL || elem->item_count < 2 || elem->row_height <= 0 ||
	    !libg_rect_contains(elem->viewport, ctx->mouse_press_x,
		ctx->mouse_press_y)) {
		return;
	}
	source = libg_list_row_at(elem, ctx->mouse_press_y);
	if (source < 0) {
		return;
	}
	if (drag->motion_count != (size_t)elem->item_count) {
		motion = calloc((size_t)elem->item_count, 3 * sizeof(*motion));
		if (motion == NULL) {
			return;
		}
		free(drag->positions);
		drag->positions = motion;
		drag->motion_count = (size_t)elem->item_count;
		drag->motion_height = elem->row_height;
		drag->origins = motion + elem->item_count;
		drag->targets = motion + elem->item_count * 2;
		for (i = 0; i < elem->item_count; i++) {
			drag->positions[i] =
			    (float)((int64_t)i * elem->row_height);
			drag->origins[i] = drag->positions[i];
			drag->targets[i] = drag->positions[i];
		}
	}
	position = (int64_t)ctx->mouse_press_y - elem->viewport.y +
	    elem->scroll;
	drag->source = source;
	drag->insertion = source;
	drag->dragging = 0;
	drag->offset = (int32_t)(position - drag->positions[source]);
	drag->press_x = ctx->mouse_press_x;
	drag->press_y = drag->last_y = ctx->mouse_press_y;
	drag->scroll_ms = 0;
}

void
libg_list_drag_input(libg_context_t *ctx, libg_elem_t *elem)
{
	struct api_timeinfo time;
	libg_list_drag_t *drag;
	int64_t dx, dy, position, scroll;
	uint64_t now;
	int32_t step, edge, limit;
	int insertion, changed;

	drag = elem->list_drag;
	if (drag == NULL || drag->source < 0 ||
	    drag->source >= elem->item_count || elem->row_height <= 0) {
		return;
	}
	if (ctx->key_pressed == 0x29) {
		drag->source = drag->insertion = -1;
		drag->dragging = 0;
		libg_list_motion_retarget(elem);
		ctx->host_active = NULL;
		libgInvalidateRect(ctx, elem->arranged);
		return;
	}
	changed = 0;
	dx = (int64_t)ctx->mouse_x - drag->press_x;
	dy = (int64_t)ctx->mouse_y - drag->press_y;
	if (!drag->dragging && (dx > 4 || dx < -4 || dy > 4 || dy < -4)) {
		drag->dragging = 1;
		changed = 1;
	}
	if (!drag->dragging) {
		return;
	}
	insertion = -1;
	if (ctx->mouse_x >= elem->viewport.x &&
	    (int64_t)ctx->mouse_x <
		(int64_t)elem->viewport.x + elem->viewport.width) {
		scroll = elem->scroll;
		edge = elem->viewport.height / 4;
		if (edge > 24) {
			edge = 24;
		}
		step = elem->row_height / 4;
		if (step < 1) {
			step = 1;
		}
		if ((ctx->mouse_buttons & LIBG_MOUSE_LEFT) != 0 &&
		    (ctx->mouse_y < elem->viewport.y + edge ||
			ctx->mouse_y >= elem->viewport.y +
			    elem->viewport.height - edge)) {
			memset(&time, 0, sizeof(time));
			if (sysTimeInfo(&time) == 0) {
				now = time.uptime_sec * 1000 +
				    time.uptime_nsec / 1000000;
				if (now - drag->scroll_ms >= 40) {
					if (ctx->mouse_y <
					    elem->viewport.y + edge) {
						scroll -= step;
					} else {
						scroll += step;
					}
					drag->scroll_ms = now;
				}
			}
		}
		limit = libg_elem_scroll_limit(elem);
		scroll = scroll < 0 ? 0 : scroll > limit ? limit : scroll;
		if (scroll != elem->scroll) {
			elem->scroll = (int32_t)scroll;
			libg_elem_scroll_geometry(elem);
			changed = 1;
		}
		position = (int64_t)ctx->mouse_y - elem->viewport.y +
		    elem->scroll + elem->row_height / 2;
		position = position / elem->row_height;
		insertion = position < 0 ? 0 : position > elem->item_count
		    ? elem->item_count : (int)position;
	}
	if (drag->insertion != insertion || drag->last_y != ctx->mouse_y) {
		drag->insertion = insertion;
		drag->last_y = ctx->mouse_y;
		changed = 1;
	}
	if (changed) {
		libg_list_motion_retarget(elem);
		libgInvalidateRect(ctx, elem->arranged);
	}
}

void
libg_list_drag_release(libg_context_t *ctx, libg_elem_t *elem)
{
	libg_list_row_t row;
	libg_list_drag_t *drag;
	libg_click_fn handler;
	void *userdata;
	float position;
	int from, to, i;

	drag = elem->list_drag;
	from = drag->source;
	to = drag->insertion;
	if (from >= 0 && from < elem->item_count) {
		drag->positions[from] = (float)((int64_t)ctx->mouse_y -
		    drag->offset - elem->viewport.y + elem->scroll);
	}
	drag->source = drag->insertion = -1;
	drag->dragging = 0;
	libg_list_motion_retarget(elem);
	libgInvalidateRect(ctx, elem->arranged);
	if (!libg_rect_contains(elem->viewport, ctx->mouse_x, ctx->mouse_y) ||
	    from < 0 || from >= elem->item_count || to < 0 ||
	    to > elem->item_count) {
		return;
	}
	if (to > from) {
		to--;
	}
	if (from == to) {
		return;
	}
	position = drag->positions[from];
	if (from < to) {
		memmove(drag->positions + from, drag->positions + from + 1,
		    (size_t)(to - from) * sizeof(position));
	} else {
		memmove(drag->positions + to + 1, drag->positions + to,
		    (size_t)(from - to) * sizeof(position));
	}
	drag->positions[to] = position;
	for (i = 0; i < elem->item_count; i++) {
		drag->origins[i] = drag->positions[i];
		drag->targets[i] = (float)((int64_t)i * elem->row_height);
	}
	drag->motion_ms = drag->tick_ms;
	drag->animating = 1;
	row = elem->items[from];
	if (from < to) {
		memmove(elem->items + from, elem->items + from + 1,
		    (size_t)(to - from) * sizeof(row));
	} else {
		memmove(elem->items + to + 1, elem->items + to,
		    (size_t)(from - to) * sizeof(row));
	}
	elem->items[to] = row;
	drag->from = from;
	drag->to = to;
	libgListSelect(elem, to);
	libg_elem_binding_write(elem, LIBG_PROP_SELECTED);
	elem->state |= LIBG_WIDGET_REORDERED;
	handler = drag->handler;
	userdata = drag->userdata;
	if (handler != NULL) {
		handler(elem, userdata);
	}
}

void
libgTabsSelect(libg_elem_t *elem, int index)
{
	libg_elem_t *child;
	int count, i;

	if (elem == NULL || elem->kind != LIBG_KIND_TABS) {
		return;
	}
	count = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		count++;
	}
	index = index >= 0 && index < count ? index : 0;
	i = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		libgElemSetVisible(child, i == index);
		i++;
	}
	if (elem->selected != index) {
		elem->selected = index;
		libg_elem_layout_dirty(elem);
	}
}

int
libgTabsSelected(const libg_elem_t *elem)
{
	return (elem != NULL ? elem->selected : -1);
}

int
libg_tabs_hit(const libg_elem_t *elem, int32_t x, int32_t y)
{
	libg_rect_t rect;
	const libg_elem_t *child;
	int index, count;

	rect = libg_elem_content(elem);
	if (!libg_rect_contains(rect, x, y)) {
		return (-1);
	}
	if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
		if (y >= rect.y + LIBG_CONTROL_HEIGHT + 12) {
			return (-1);
		}
		index = (x - rect.x) / elem->tab_width;
	} else {
		if (x >= rect.x + elem->tab_width) {
			return (-1);
		}
		index = (y - rect.y - 8) / (LIBG_CONTROL_HEIGHT + 12);
		if (y < rect.y + 8) {
			return (-1);
		}
	}
	count = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		count++;
	}
	return (index < count ? index : -1);
}
