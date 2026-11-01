/* !DEFINES!

$define %func libg_elem_content as function with args const libg_elem_t *
$define %func libg_place_child as procedure with args libg_elem_t *, libg_rect_t
$define %func libg_measure_leaf as procedure with args libg_elem_t *
$define %func libg_measure_panel as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libg_layout_commands as procedure with args element, box, arrange
$define %func libg_grid_count as function with args const libg_elem_t *, int
$define %func libg_grid_tracks as procedure with args libg_elem_t *, int,
	int32_t, int32_t *
$define %func libg_measure_grid as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libg_elem_measure as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libg_arrange_stack as procedure with args libg_elem_t *,
	libg_rect_t
$define %func libg_arrange_grid as procedure with args libg_elem_t *,
	libg_rect_t
$define %func libg_arrange_dock as procedure with args libg_elem_t *,
	libg_rect_t
$define %func libg_elem_scroll_limit as function with args const libg_elem_t *
$define %func libg_elem_scroll_geometry as procedure with args libg_elem_t *
$define %func libg_arrange_scroll as procedure with args libg_elem_t *,
	libg_rect_t
$define %func libg_elem_arrange as procedure with args libg_elem_t *,
	libg_rect_t

*/

/* !SPACE!

$space %export libg_elem_content
$space %internal libg_place_child
$space %internal libg_measure_leaf
$space %internal libg_measure_panel
$space %internal libg_layout_commands
$space %internal libg_grid_count
$space %internal libg_grid_tracks
$space %internal libg_measure_grid
$space %export libg_elem_measure
$space %internal libg_arrange_stack
$space %internal libg_arrange_grid
$space %internal libg_arrange_dock
$space %export libg_elem_scroll_limit
$space %export libg_elem_scroll_geometry
$space %internal libg_arrange_scroll
$space %export libg_elem_arrange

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
#include <string.h>

#include "libg_int.h"

#define LIBG_MEASURE_UNBOUNDED (INT32_MAX / 4)

libg_rect_t
libg_elem_content(const libg_elem_t *elem)
{
	libg_rect_t rect;

	rect = elem->arranged;
	rect.x += elem->padding.left;
	rect.y += elem->padding.top;
	rect.width -= elem->padding.left + elem->padding.right;
	rect.height -= elem->padding.top + elem->padding.bottom;
	if (rect.width < 0) {
		rect.width = 0;
	}
	if (rect.height < 0) {
		rect.height = 0;
	}
	return (rect);
}

static void
libg_place_child(libg_elem_t *child, libg_rect_t slot)
{
	libg_rect_t rect;
	int32_t width, height;

	width = slot.width - child->margin.left - child->margin.right;
	height = slot.height - child->margin.top - child->margin.bottom;
	if (width < 0) {
		width = 0;
	}
	if (height < 0) {
		height = 0;
	}
	rect = slot;
	rect.x += child->margin.left;
	rect.y += child->margin.top;
	rect.width = width;
	rect.height = height;
	if (child->req_w >= 0 || child->halign != LIBG_ALIGN_STRETCH) {
		rect.width =
		    child->desired_w < width ? child->desired_w : width;
	}
	if (child->req_h >= 0 || child->valign != LIBG_ALIGN_STRETCH) {
		rect.height =
		    child->desired_h < height ? child->desired_h : height;
	}
	if (child->halign == LIBG_ALIGN_CENTER) {
		rect.x += (width - rect.width) / 2;
	} else if (child->halign == LIBG_ALIGN_END) {
		rect.x += width - rect.width;
	}
	if (child->valign == LIBG_ALIGN_CENTER) {
		rect.y += (height - rect.height) / 2;
	} else if (child->valign == LIBG_ALIGN_END) {
		rect.y += height - rect.height;
	}
	libg_elem_arrange(child, rect);
}

static void
libg_measure_leaf(libg_elem_t *elem)
{
	int64_t content_height;
	int32_t width, height, row_height;
	int i, detailed;

	row_height = libgLineBoxHeight(elem->ctx, 0, 8);
	if (row_height < elem->ctx->theme.control_height) {
		row_height = elem->ctx->theme.control_height;
	}
	elem->desired_w = 120;
	elem->desired_h = row_height;
	if (elem->kind == LIBG_KIND_TEXT || elem->kind == LIBG_KIND_BUTTON ||
	    elem->kind == LIBG_KIND_CHECK || elem->kind == LIBG_KIND_RADIO ||
	    elem->kind == LIBG_KIND_TOGGLE) {
		libgMeasureText(elem->ctx, elem->text, libg_elem_text_px(elem),
				&width, &height);
		/* Element padding is added once by libg_elem_measure(). */
		elem->desired_w = width;
		if (elem->kind == LIBG_KIND_TOGGLE) {
			elem->desired_w += 52;
		} else if (elem->kind == LIBG_KIND_CHECK ||
			   elem->kind == LIBG_KIND_RADIO) {
			elem->desired_w += 28;
		}
		if (elem->kind == LIBG_KIND_TEXT) {
			elem->desired_h = height;
		}
	}
	if (elem->kind == LIBG_KIND_LIST || elem->kind == LIBG_KIND_COMBO) {
		detailed = 0;
		for (i = 0; i < elem->item_count; i++) {
			if (elem->items[i].detail[0] != '\0') {
				detailed = 1;
				break;
			}
		}
		elem->row_height = row_height + 8;
		if (detailed) {
			elem->row_height = libgLineBoxHeight(elem->ctx, 0, 0) +
			    libgLineBoxHeight(elem->ctx,
				libgTypeSize(LIBG_TYPE_CAPTION), 0) +
			    LIBG_LIST_DETAIL_SPACING +
			    elem->ctx->theme.pad_button_y * 2;
		}
		content_height = (int64_t)elem->item_count * elem->row_height;
		elem->content_h = content_height > INT32_MAX - 8
				      ? INT32_MAX - 8
				      : (int32_t)content_height;
		elem->desired_w = 240;
		elem->desired_h = elem->content_h > 0 ? elem->content_h : 48;
		elem->desired_h += 8;
	}
	if (elem->kind == LIBG_KIND_SEPARATOR) {
		elem->desired_w = 1;
		elem->desired_h = 1;
	}
}

static void
libg_measure_panel(libg_elem_t *elem, int32_t width, int32_t height)
{
	libg_elem_t *child;
	int32_t cw, ch, sum, max_width, max_height;
	int count;

	sum = 0;
	max_width = 0;
	max_height = 0;
	count = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		cw = width - child->margin.left - child->margin.right;
		ch = height == LIBG_MEASURE_UNBOUNDED ? height :
		    height - child->margin.top - child->margin.bottom;
		libg_elem_measure(child, cw > 0 ? cw : 0, ch > 0 ? ch : 0);
		cw =
		    child->desired_w + child->margin.left + child->margin.right;
		ch =
		    child->desired_h + child->margin.top + child->margin.bottom;
		if (cw > max_width) {
			max_width = cw;
		}
		if (ch > max_height) {
			max_height = ch;
		}
		sum += elem->orient == LIBG_ORIENT_HORIZONTAL ? cw : ch;
		count++;
	}
	if (elem->kind == LIBG_KIND_STACK || elem->kind == LIBG_KIND_CMDBAR) {
		if (count > 1) {
			sum += (count - 1) * elem->spacing;
		}
		if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
			max_width = sum;
		} else {
			max_height = sum;
		}
	}
	elem->desired_w = max_width;
	elem->desired_h = max_height;
}

static int
libg_grid_count(const libg_elem_t *elem, int horizontal)
{
	int count;

	count = horizontal ? elem->ncol : elem->nrow;
	return (libg_clamp_i32(count, 1, LIBG_GRID_MAX));
}

static void
libg_layout_commands(libg_elem_t *elem, libg_rect_t box, int arrange)
{
	libg_rect_t slot;
	libg_elem_t *child;
	int32_t x, y, width, height, row_height, used;

	x = y = row_height = used = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		if (!arrange) {
			width = box.width - child->margin.left -
			    child->margin.right;
			height = box.height == LIBG_MEASURE_UNBOUNDED ?
			    box.height : box.height - child->margin.top -
			    child->margin.bottom;
			libg_elem_measure(child, width > 0 ? width : 0,
			    height > 0 ? height : 0);
		}
		width = child->desired_w + child->margin.left +
		    child->margin.right;
		height = child->desired_h + child->margin.top +
		    child->margin.bottom;
		width = libg_clamp_i32(width, 0, box.width);
		if (x != 0 && width > box.width - x - elem->spacing) {
			y += row_height + elem->spacing;
			x = row_height = 0;
		}
		if (x != 0) {
			x += elem->spacing;
		}
		slot = (libg_rect_t){ box.x + x, box.y + y, width, height };
		if (arrange) {
			libg_place_child(child, slot);
		}
		x += width;
		if (x > used) {
			used = x;
		}
		if (height > row_height) {
			row_height = height;
		}
	}
	if (!arrange) {
		elem->desired_w = used;
		elem->desired_h = y + row_height;
	}
}

static void
libg_grid_tracks(libg_elem_t *elem, int horizontal, int32_t available,
		 int32_t *sizes)
{
	libg_elem_t *child;
	const int32_t *definitions;
	int64_t fixed;
	int32_t size, remaining;
	int count, i, index, stars;

	count = libg_grid_count(elem, horizontal);
	definitions = horizontal ? elem->col_sizes : elem->row_sizes;
	memset(sizes, 0, LIBG_GRID_MAX * sizeof(*sizes));
	for (i = 0; i < count; i++) {
		if (definitions[i] >= 0) {
			sizes[i] = definitions[i];
		}
	}
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		index = horizontal ? child->col : child->row;
		index = libg_clamp_i32(index, 0, count - 1);
		if (definitions[index] != LIBG_SIZE_AUTO &&
		    !(available == LIBG_MEASURE_UNBOUNDED &&
			definitions[index] == LIBG_SIZE_STAR)) {
			continue;
		}
		size = horizontal ? child->desired_w + child->margin.left +
					child->margin.right
				  : child->desired_h + child->margin.top +
					child->margin.bottom;
		if (size > sizes[index]) {
			sizes[index] = size;
		}
	}
	/* Star tracks have their content height inside a ScrollViewer. */
	if (available == LIBG_MEASURE_UNBOUNDED) {
		return;
	}
	fixed = 0;
	stars = 0;
	for (i = 0; i < count; i++) {
		fixed += sizes[i];
		if (definitions[i] == LIBG_SIZE_STAR) {
			stars++;
		}
	}
	available -= (count - 1) * elem->spacing;
	if (available < 0) {
		available = 0;
	}
	if (fixed > available) {
		for (i = 0; i < count; i++) {
			sizes[i] =
			    (int32_t)((int64_t)sizes[i] * available / fixed);
		}
		return;
	}
	remaining = available - (int32_t)fixed;
	for (i = 0; i < count; i++) {
		if (definitions[i] == LIBG_SIZE_STAR && stars > 0) {
			sizes[i] = remaining / stars;
			remaining -= sizes[i];
			stars--;
		}
	}
}

static void
libg_measure_grid(libg_elem_t *elem, int32_t width, int32_t height)
{
	int32_t cols[16], rows[16];
	libg_elem_t *child;
	int32_t available;
	int count, i, col;

	for (child = elem->first; child != NULL; child = child->next) {
		if (child->visible) {
			available = width - child->margin.left -
			    child->margin.right;
			libg_elem_measure(child,
			    available > 0 ? available : 0, height);
		}
	}
	libg_grid_tracks(elem, 1, width, cols);
	/* Wrapping controls must measure inside their assigned column. */
	for (child = elem->first; child != NULL; child = child->next) {
		if (child->visible) {
			col = libg_clamp_i32(child->col, 0,
			    libg_grid_count(elem, 1) - 1);
			available = cols[col] - child->margin.left -
			    child->margin.right;
			if (cols[col] != width) {
				libg_elem_measure(child,
				    available > 0 ? available : 0, height);
			}
		}
	}
	libg_grid_tracks(elem, 0, height, rows);
	elem->desired_w = 0;
	elem->desired_h = 0;
	count = libg_grid_count(elem, 1);
	for (i = 0; i < count; i++) {
		elem->desired_w += cols[i];
	}
	elem->desired_w += (count - 1) * elem->spacing;
	count = libg_grid_count(elem, 0);
	for (i = 0; i < count; i++) {
		elem->desired_h += rows[i];
	}
	elem->desired_h += (count - 1) * elem->spacing;
}

void
libg_elem_measure(libg_elem_t *elem, int32_t avail_w, int32_t avail_h)
{
	int32_t width, height, side;

	if (elem == NULL || !elem->visible) {
		return;
	}
	width = elem->req_w >= 0 && elem->req_w < avail_w ? elem->req_w :
	    avail_w;
	height = elem->req_h >= 0 && elem->req_h < avail_h ? elem->req_h :
	    avail_h;
	width -= elem->padding.left + elem->padding.right;
	height -= elem->padding.top + elem->padding.bottom;
	if (width < 0) {
		width = 0;
	}
	if (height < 0) {
		height = 0;
	}
	side = 0;
	if (elem->kind == LIBG_KIND_TABS) {
		side = elem->tab_width + 16;
		if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
			height -= LIBG_CONTROL_HEIGHT + 20;
		} else {
			width -= side;
		}
	}
	if (width < 0) {
		width = 0;
	}
	if (height < 0) {
		height = 0;
	}
	/* A vertical ScrollViewer measures content at its natural height. */
	if (elem->kind == LIBG_KIND_SCROLL ||
	    (elem->req_h < 0 && avail_h == LIBG_MEASURE_UNBOUNDED)) {
		height = LIBG_MEASURE_UNBOUNDED;
	}
	if (elem->kind == LIBG_KIND_CMDBAR) {
		libg_layout_commands(elem,
		    (libg_rect_t){ 0, 0, width, height }, 0);
	} else if (elem->kind == LIBG_KIND_GRID) {
		libg_measure_grid(elem, width, height);
	} else if (elem->first != NULL || elem->kind == LIBG_KIND_STACK ||
		   elem->kind == LIBG_KIND_DOCK ||
		   elem->kind == LIBG_KIND_WINDOW ||
		   elem->kind == LIBG_KIND_BORDER ||
		   elem->kind == LIBG_KIND_SCROLL ||
		   elem->kind == LIBG_KIND_TABS ||
		   elem->kind == LIBG_KIND_TAB) {
		libg_measure_panel(elem, width, height);
		if (elem->kind == LIBG_KIND_TABS) {
			if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
				elem->desired_h += LIBG_CONTROL_HEIGHT + 20;
			} else {
				elem->desired_w += side;
			}
		}
	} else {
		libg_measure_leaf(elem);
	}
	elem->desired_w += elem->padding.left + elem->padding.right;
	elem->desired_h += elem->padding.top + elem->padding.bottom;
	if (elem->req_w >= 0) {
		elem->desired_w = elem->req_w;
	}
	if (elem->req_h >= 0) {
		elem->desired_h = elem->req_h;
	}
	if (elem->desired_w < elem->min_w) {
		elem->desired_w = elem->min_w;
	}
	if (elem->desired_h < elem->min_h) {
		elem->desired_h = elem->min_h;
	}
}

static void
libg_arrange_stack(libg_elem_t *elem, libg_rect_t box)
{
	libg_rect_t slot;
	libg_elem_t *child;
	int32_t fixed, size, remaining, cursor;
	int count, stars, star, horizontal;

	horizontal = elem->orient == LIBG_ORIENT_HORIZONTAL;
	fixed = 0;
	count = 0;
	stars = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		star = (horizontal ? child->req_w : child->req_h) ==
		       LIBG_SIZE_STAR;
		if (star) {
			stars++;
		} else {
			fixed += horizontal
				     ? child->desired_w + child->margin.left +
					   child->margin.right
				     : child->desired_h + child->margin.top +
					   child->margin.bottom;
		}
		count++;
	}
	remaining = (horizontal ? box.width : box.height) - fixed;
	if (count > 1) {
		remaining -= (count - 1) * elem->spacing;
	}
	if (remaining < 0) {
		remaining = 0;
	}
	cursor = horizontal ? box.x : box.y;
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		star = (horizontal ? child->req_w : child->req_h) ==
		       LIBG_SIZE_STAR;
		size = horizontal ? child->desired_w + child->margin.left +
					child->margin.right
				  : child->desired_h + child->margin.top +
					child->margin.bottom;
		if (star && stars > 0) {
			size = remaining / stars;
			remaining -= size;
			stars--;
		}
		slot = box;
		if (horizontal) {
			slot.x = cursor;
			slot.width = size;
		} else {
			slot.y = cursor;
			slot.height = size;
		}
		libg_place_child(child, slot);
		cursor += size + elem->spacing;
	}
}

static void
libg_arrange_grid(libg_elem_t *elem, libg_rect_t box)
{
	int32_t cols[16], rows[16];
	libg_rect_t slot;
	libg_elem_t *child;
	int i, col, row;

	libg_grid_tracks(elem, 1, box.width, cols);
	libg_grid_tracks(elem, 0, box.height, rows);
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		col =
		    libg_clamp_i32(child->col, 0, libg_grid_count(elem, 1) - 1);
		row =
		    libg_clamp_i32(child->row, 0, libg_grid_count(elem, 0) - 1);
		slot = box;
		for (i = 0; i < col; i++) {
			slot.x += cols[i] + elem->spacing;
		}
		for (i = 0; i < row; i++) {
			slot.y += rows[i] + elem->spacing;
		}
		slot.width = cols[col];
		slot.height = rows[row];
		libg_place_child(child, slot);
	}
}

static void
libg_arrange_dock(libg_elem_t *elem, libg_rect_t box)
{
	libg_rect_t remain, slot;
	libg_elem_t *child;
	int32_t width, height;

	remain = box;
	for (child = elem->first; child != NULL; child = child->next) {
		if (!child->visible) {
			continue;
		}
		/* Modal content uses the whole panel. */
		if (child->kind == LIBG_KIND_DIALOG) {
			width = box.width - child->margin.left -
			    child->margin.right;
			height = box.height - child->margin.top -
			    child->margin.bottom;
			libg_elem_measure(child, width > 0 ? width : 0,
			    height > 0 ? height : 0);
			libg_place_child(child, box);
			continue;
		}
		/* Measure after preceding docks have taken their space. */
		width = remain.width - child->margin.left - child->margin.right;
		height = remain.height - child->margin.top -
		    child->margin.bottom;
		libg_elem_measure(child, width > 0 ? width : 0,
		    height > 0 ? height : 0);
		width =
		    child->desired_w + child->margin.left + child->margin.right;
		height =
		    child->desired_h + child->margin.top + child->margin.bottom;
		width = libg_clamp_i32(width, 0, remain.width);
		height = libg_clamp_i32(height, 0, remain.height);
		slot = remain;
		switch (child->dock) {
		case LIBG_DOCK_LEFT:
			slot.width = width;
			remain.x += width;
			remain.width -= width;
			break;
		case LIBG_DOCK_RIGHT:
			slot.x += remain.width - width;
			slot.width = width;
			remain.width -= width;
			break;
		case LIBG_DOCK_TOP:
			slot.height = height;
			remain.y += height;
			remain.height -= height;
			break;
		case LIBG_DOCK_BOTTOM:
			slot.y += remain.height - height;
			slot.height = height;
			remain.height -= height;
			break;
		default:
			break;
		}
		libg_place_child(child, slot);
	}
}

int32_t
libg_elem_scroll_limit(const libg_elem_t *elem)
{
	int32_t limit;

	limit = elem->content_h - elem->viewport.height;
	return (limit > 0 ? limit : 0);
}

void
libg_elem_scroll_geometry(libg_elem_t *elem)
{
	int32_t height, travel, limit;

	elem->thumb = elem->viewport;
	elem->thumb.width = 6;
	elem->thumb.x = elem->viewport.x + elem->viewport.width + 4;
	limit = libg_elem_scroll_limit(elem);
	elem->scroll = libg_clamp_i32(elem->scroll, 0, limit);
	if (limit == 0 || elem->viewport.height <= 0) {
		elem->thumb.height = 0;
		return;
	}
	height = (int32_t)((int64_t)elem->viewport.height *
			   elem->viewport.height / elem->content_h);
	height = libg_clamp_i32(height,
	    elem->viewport.height < 20 ? elem->viewport.height : 20,
	    elem->viewport.height);
	travel = elem->viewport.height - height;
	elem->thumb.y += (int32_t)((int64_t)travel * elem->scroll / limit);
	elem->thumb.height = height;
}

static void
libg_arrange_scroll(libg_elem_t *elem, libg_rect_t box)
{
	libg_rect_t slot;
	libg_elem_t *child;
	int32_t height;
	int pass;

	elem->viewport = box;
	for (pass = 0; pass < 2; pass++) {
		elem->content_h = 0;
		for (child = elem->first; child != NULL; child = child->next) {
			if (child->visible) {
				libg_elem_measure(child, elem->viewport.width,
				    LIBG_MEASURE_UNBOUNDED);
				height = child->desired_h + child->margin.top +
				    child->margin.bottom;
				if (height > elem->content_h) {
					elem->content_h = height;
				}
			}
		}
		if (pass != 0 || elem->content_h <= box.height) {
			break;
		}
		/* Reflow at the width left by the scrollbar. */
		elem->viewport.width = box.width > 14 ? box.width - 14 : 0;
	}
	libg_elem_scroll_geometry(elem);
	for (child = elem->first; child != NULL; child = child->next) {
		if (child->visible) {
			slot = elem->viewport;
			slot.y -= elem->scroll;
			slot.height = elem->content_h;
			libg_place_child(child, slot);
		}
	}
}

void
libg_elem_arrange(libg_elem_t *elem, libg_rect_t slot)
{
	libg_rect_t box;
	libg_elem_t *child;

	if (elem == NULL || !elem->visible) {
		return;
	}
	elem->arranged = slot;
	box = libg_elem_content(elem);
	if (elem->kind == LIBG_KIND_CMDBAR) {
		libg_layout_commands(elem, box, 1);
		return;
	}
	if (elem->kind == LIBG_KIND_STACK) {
		libg_arrange_stack(elem, box);
		return;
	}
	if (elem->kind == LIBG_KIND_GRID) {
		libg_arrange_grid(elem, box);
		return;
	}
	if (elem->kind == LIBG_KIND_DOCK || elem->kind == LIBG_KIND_NAV) {
		libg_arrange_dock(elem, box);
		return;
	}
	if (elem->kind == LIBG_KIND_SCROLL) {
		libg_arrange_scroll(elem, box);
		return;
	}
	if (elem->kind == LIBG_KIND_LIST || elem->kind == LIBG_KIND_COMBO) {
		elem->viewport = box;
		elem->viewport.x += 4;
		elem->viewport.y += 4;
		elem->viewport.width -= 8;
		elem->viewport.height -= 8;
		if (elem->content_h > elem->viewport.height) {
			elem->viewport.width -= 14;
		}
		if (elem->viewport.width < 0) {
			elem->viewport.width = 0;
		}
		if (elem->viewport.height < 0) {
			elem->viewport.height = 0;
		}
		libg_elem_scroll_geometry(elem);
		return;
	}
	if (elem->kind == LIBG_KIND_TABS) {
		if (elem->orient == LIBG_ORIENT_HORIZONTAL) {
			box.y += LIBG_CONTROL_HEIGHT + 20;
			box.height -= LIBG_CONTROL_HEIGHT + 20;
		} else {
			box.x += elem->tab_width + 16;
			box.width -= elem->tab_width + 16;
		}
		if (box.width < 0) {
			box.width = 0;
		}
		if (box.height < 0) {
			box.height = 0;
		}
	}
	for (child = elem->first; child != NULL; child = child->next) {
		if (child->visible) {
			libg_place_child(child, box);
		}
	}
}
