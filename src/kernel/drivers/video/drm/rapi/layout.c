/* !DEFINES!

$define %type rapi_ui_t as caller owned widget tree and input state
$define %type rapi_node_t as widget content and layout constraints

$define %func rapi_node_init as procedure with args rapi_node_t *node, u32 kind,
	u32 id, u32 parent
$define %func rapi_node_descends as function with args const rapi_ui_t *ui, u32
	node, u32 ancestor
$define %func rapi_node_active as function with args const rapi_ui_t *ui, u32
	node
$define %func rapi_ui_validate as function with args const rapi_ui_t *ui
$define %func rapi_ui_init as function with args rapi_ui_t *ui, rapi_node_t
	*nodes, u32 count, u32 root, const rapi_theme_t *theme
$define %func layout_bound as function with args u64 value, u32 minimum, u32
	maximum
$define %func node_visible as function with args const rapi_ui_t *ui, u32 index
$define %func layout_measure as procedure with args rapi_ui_t *ui, u32 index,
	u32 available_width
$define %func layout_cross as function with args u32 desired, u32 available, u32
	fixed, u32 align, u32 minimum, u32 maximum
$define %func layout_arrange as procedure with args rapi_ui_t *ui, u32 index,
	rapi_box_t bounds, rapi_box_t parent_clip
$define %func rapi_ui_layout as function with args rapi_ui_t *ui, rapi_box_t
	bounds

*/

/* !SPACE!

$space %export rapi_node_init
$space %internal rapi_node_descends
$space %internal rapi_node_active
$space %internal rapi_ui_validate
$space %export rapi_ui_init
$space %internal layout_bound
$space %internal node_visible
$space %internal layout_measure
$space %internal layout_cross
$space %internal layout_arrange
$space %export rapi_ui_layout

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

void
rapi_node_init(rapi_node_t *node, u32 kind, u32 id, u32 parent)
{
	if (node == NULL) {
		return;
	}
	memset(node, 0, sizeof(*node));
	node->kind = kind;
	node->id = id;
	node->parent = parent;
	node->flags = RAPI_NODE_VISIBLE | RAPI_NODE_ENABLED;
	node->layout.align = RAPI_ALIGN_STRETCH;
	if (kind == RAPI_NODE_PANEL || kind == RAPI_NODE_DIALOG ||
		kind == RAPI_NODE_SCROLL) {
		node->layout.axis = RAPI_LAYOUT_COLUMN;
		node->layout.padding = 12;
		node->layout.gap = 8;
	}
	if (kind == RAPI_NODE_BUTTON || kind == RAPI_NODE_EDIT ||
		kind == RAPI_NODE_PASSWORD || kind == RAPI_NODE_CHECK ||
		kind == RAPI_NODE_LOG || kind == RAPI_NODE_SCROLL) {
		node->flags |= RAPI_NODE_FOCUSABLE;
	}
	if (kind == RAPI_NODE_PASSWORD) {
		node->flags |= RAPI_NODE_SECRET;
	}
	node->maximum = 100;
}

int
rapi_node_descends(const rapi_ui_t *ui, u32 node, u32 ancestor)
{
	u32 depth;

	if (ui == NULL || ui->nodes == NULL || ancestor >= ui->count) {
		return (0);
	}
	for (depth = 0; depth < RAPI_MAX_DEPTH && node < ui->count; depth++) {
		if (node == ancestor) {
			return (1);
		}
		node = ui->nodes[node].parent;
	}
	return (0);
}

int
rapi_node_active(const rapi_ui_t *ui, u32 node)
{
	u32 depth;

	if (ui == NULL || ui->nodes == NULL || node >= ui->count) {
		return (0);
	}
	for (depth = 0; depth < RAPI_MAX_DEPTH && node < ui->count; depth++) {
		if ((ui->nodes[node].flags &
			    (RAPI_NODE_VISIBLE | RAPI_NODE_ENABLED)) !=
			(RAPI_NODE_VISIBLE | RAPI_NODE_ENABLED)) {
			return (0);
		}
		node = ui->nodes[node].parent;
	}
	return (node == RAPI_NONE);
}

int
rapi_ui_validate(const rapi_ui_t *ui)
{
	const rapi_node_t *nodes;
	u64 span;
	u32 i, current, depth;

	if (ui == NULL || ui->nodes == NULL || ui->count == 0 ||
		ui->root >= ui->count || ui->theme == NULL ||
		rapi_font_validate(ui->font, ui->theme->font_scale) !=
			RAPI_OK ||
		ui->theme->padding > 0x7FFFFFFFU ||
		ui->theme->gap > 0x7FFFFFFFU) {
		return (RAPI_ERR_INVAL);
	}
	nodes = ui->nodes;
	span = (u64)ui->count * sizeof(*nodes);
	if (span - 1 > ~0ULL - (u64)nodes ||
		nodes[ui->root].parent != RAPI_NONE) {
		return (RAPI_ERR_INVAL);
	}
	for (i = 0; i < ui->count; i++) {
		if (nodes[i].kind > RAPI_NODE_DIALOG ||
			nodes[i].layout.axis > RAPI_LAYOUT_OVERLAY ||
			(nodes[i].kind == RAPI_NODE_SCROLL &&
				nodes[i].layout.axis == RAPI_LAYOUT_OVERLAY) ||
			nodes[i].layout.align > RAPI_ALIGN_STRETCH ||
			nodes[i].layout.min_width > 0x7FFFFFFFU ||
			nodes[i].layout.min_height > 0x7FFFFFFFU ||
			nodes[i].layout.padding > 0x7FFFFFFFU ||
			nodes[i].layout.gap > 0x7FFFFFFFU ||
			(nodes[i].layout.max_width != 0 &&
				nodes[i].layout.min_width >
					nodes[i].layout.max_width) ||
			(nodes[i].layout.max_height != 0 &&
				nodes[i].layout.min_height >
					nodes[i].layout.max_height)) {
			return (RAPI_ERR_INVAL);
		}
		current = i;
		for (depth = 0; depth < RAPI_MAX_DEPTH; depth++) {
			if (current == ui->root) {
				break;
			}
			if (current >= ui->count) {
				return (RAPI_ERR_INVAL);
			}
			current = nodes[current].parent;
		}
		if (current != ui->root || depth == RAPI_MAX_DEPTH) {
			return (RAPI_ERR_INVAL);
		}
	}
	return (RAPI_OK);
}

int
rapi_ui_init(rapi_ui_t *ui, rapi_node_t *nodes, u32 count, u32 root,
	const rapi_theme_t *theme)
{
	rapi_ui_t candidate;
	u32 i;
	int rc;

	if (ui == NULL) {
		return (RAPI_ERR_INVAL);
	}
	memset(&candidate, 0, sizeof(candidate));
	candidate.nodes = nodes;
	candidate.theme = theme != NULL ? theme : rapi_theme_default();
	candidate.font = rapi_font_default();
	candidate.count = count;
	candidate.root = root;
	candidate.focus = RAPI_NONE;
	candidate.hover = RAPI_NONE;
	candidate.pressed = RAPI_NONE;
	candidate.modal = RAPI_NONE;
	candidate.saved_focus = RAPI_NONE;
	candidate.dirty = 1;
	rc = rapi_ui_validate(&candidate);
	if (rc != RAPI_OK) {
		return (rc);
	}
	*ui = candidate;
	for (i = 0; i < count; i++) {
		if ((nodes[i].flags & RAPI_NODE_FOCUSABLE) != 0 &&
			rapi_node_active(ui, i)) {
			ui->focus = i;
			break;
		}
	}
	return (RAPI_OK);
}

static u32
layout_bound(u64 value, u32 minimum, u32 maximum)
{
	if (value < minimum) {
		value = minimum;
	}
	if (maximum != 0 && value > maximum) {
		value = maximum;
	}
	return (value > 0x7FFFFFFFU ? 0x7FFFFFFFU : (u32)value);
}

static int
node_visible(const rapi_ui_t *ui, u32 index)
{
	u32 depth;

	for (depth = 0; depth < RAPI_MAX_DEPTH && index < ui->count; depth++) {
		if ((ui->nodes[index].flags & RAPI_NODE_VISIBLE) == 0) {
			return (0);
		}
		index = ui->nodes[index].parent;
	}
	return (index == RAPI_NONE);
}

static void
layout_measure(rapi_ui_t *ui, u32 index, u32 available_width)
{
	rapi_text_style_t style;
	rapi_text_metrics_t metrics;
	rapi_node_t *node, *child;
	u64 width, height, child_width, child_height;
	u32 i, children, pad, glyph_height;

	node = &ui->nodes[index];
	width = 0;
	height = 0;
	children = 0;
	pad = node->layout.padding;
	glyph_height = ui->font->height * ui->theme->font_scale;
	memset(&style, 0, sizeof(style));
	style.font = ui->font;
	style.scale = ui->theme->font_scale;
	if (available_width > (u64)pad * 2) {
		available_width -= pad * 2;
	} else {
		available_width = 1;
	}
	if ((node->flags & RAPI_NODE_WRAP) != 0) {
		style.flags = RAPI_TEXT_WRAP;
	}
	if (node->text != NULL &&
		rapi_text_measure(node->text, node->text_length, &style,
			available_width, &metrics) == RAPI_OK) {
		width = metrics.width;
		height = metrics.height;
	}
	switch (node->kind) {
	case RAPI_NODE_BUTTON:
		width += (u64)ui->theme->padding * 2;
		height = (u64)glyph_height + (u64)ui->theme->padding * 2;
		if (width < 80) {
			width = 80;
		}
		break;
	case RAPI_NODE_EDIT:
	case RAPI_NODE_PASSWORD:
		width = (u64)ui->font->width * ui->theme->font_scale * 20 +
			(u64)ui->theme->padding * 2;
		height = (u64)glyph_height + (u64)ui->theme->padding * 2;
		break;
	case RAPI_NODE_CHECK:
		width += glyph_height + ui->theme->gap;
		if (height < glyph_height) {
			height = glyph_height;
		}
		break;
	case RAPI_NODE_PROGRESS:
		width = 120;
		height = 12;
		break;
	case RAPI_NODE_LOG:
		width = 320;
		height = (u64)glyph_height * 8 + (u64)ui->theme->padding * 2;
		break;
	default:
		break;
	}
	for (i = 0; i < ui->count; i++) {
		child = &ui->nodes[i];
		if (child->parent != index) {
			continue;
		}
		layout_measure(ui, i, available_width);
		if (!node_visible(ui, i)) {
			continue;
		}
		child_width = child->content_width;
		child_height = child->content_height;
		if (node->layout.axis == RAPI_LAYOUT_ROW) {
			width += child_width;
			if (child_height > height) {
				height = child_height;
			}
		} else if (node->layout.axis == RAPI_LAYOUT_COLUMN) {
			height += child_height;
			if (child_width > width) {
				width = child_width;
			}
		} else {
			if (child_width > width) {
				width = child_width;
			}
			if (child_height > height) {
				height = child_height;
			}
		}
		children++;
	}
	if (children > 1) {
		if (node->layout.axis == RAPI_LAYOUT_ROW) {
			width += (u64)(children - 1) * node->layout.gap;
		} else if (node->layout.axis == RAPI_LAYOUT_COLUMN) {
			height += (u64)(children - 1) * node->layout.gap;
		}
	}
	width += (u64)pad * 2;
	height += (u64)pad * 2;
	if (node->layout.width != 0) {
		width = node->layout.width;
	}
	if (node->layout.height != 0) {
		height = node->layout.height;
	}
	node->content_width = layout_bound(width, node->layout.min_width,
		node->layout.max_width);
	node->content_height = layout_bound(height, node->layout.min_height,
		node->layout.max_height);
}

static u32
layout_cross(u32 desired, u32 available, u32 fixed, u32 align, u32 minimum,
	u32 maximum)
{
	if (align == RAPI_ALIGN_STRETCH && fixed == 0) {
		desired = available;
	} else if (desired > available) {
		desired = available;
	}
	return (layout_bound(desired, minimum, maximum));
}

static void
layout_arrange(rapi_ui_t *ui, u32 index, rapi_box_t bounds,
	rapi_box_t parent_clip)
{
	rapi_box_t inner, child_bounds, clip;
	rapi_node_t *node, *child;
	u64 total, flex, extra, main_size, cross_size, content_main;
	s64 cursor, cross_offset;
	u32 i, count, axis, available, natural, cross_available;
	int scroll;

	node = &ui->nodes[index];
	node->bounds = bounds;
	(void)rapi_box_intersect(bounds, parent_clip, &node->clip);
	inner = rapi_box_inset(bounds, node->layout.padding);
	(void)rapi_box_intersect(inner, node->clip, &clip);
	axis = node->layout.axis;
	scroll = node->kind == RAPI_NODE_SCROLL;
	available = axis == RAPI_LAYOUT_ROW ? inner.width : inner.height;
	cross_available = axis == RAPI_LAYOUT_ROW ? inner.height : inner.width;
	total = 0;
	flex = 0;
	count = 0;
	for (i = 0; i < ui->count; i++) {
		child = &ui->nodes[i];
		if (child->parent != index || !node_visible(ui, i)) {
			continue;
		}
		total += axis == RAPI_LAYOUT_ROW ? child->content_width
						 : child->content_height;
		flex += child->layout.flex;
		count++;
	}
	if (count > 1) {
		total += (u64)(count - 1) * node->layout.gap;
	}
	extra = total < available ? available - total : 0;
	if (scroll) {
		/* Reserve scrollbar space outside child content. */
		if (total > available) {
			if (axis == RAPI_LAYOUT_ROW) {
				inner.height =
					inner.height > 8 ? inner.height - 8 : 0;
				cross_available = inner.height;
			} else {
				inner.width =
					inner.width > 8 ? inner.width - 8 : 0;
				cross_available = inner.width;
			}
			(void)rapi_box_intersect(inner, node->clip, &clip);
		}
		content_main = total > available ? total : available;
		node->content_width = axis == RAPI_LAYOUT_ROW
					      ? layout_bound(content_main, 0, 0)
					      : inner.width;
		node->content_height =
			axis == RAPI_LAYOUT_ROW
				? inner.height
				: layout_bound(content_main, 0, 0);
		if (node->scroll_x < 0) {
			node->scroll_x = 0;
		}
		if (node->scroll_y < 0) {
			node->scroll_y = 0;
		}
		if ((u32)node->scroll_x > node->content_width - inner.width) {
			node->scroll_x =
				(s32)(node->content_width - inner.width);
		}
		if ((u32)node->scroll_y > node->content_height - inner.height) {
			node->scroll_y =
				(s32)(node->content_height - inner.height);
		}
	}
	cursor = axis == RAPI_LAYOUT_ROW ? inner.x : inner.y;
	if (scroll) {
		cursor -= axis == RAPI_LAYOUT_ROW ? node->scroll_x
						  : node->scroll_y;
	}
	for (i = 0; i < ui->count; i++) {
		child = &ui->nodes[i];
		if (child->parent != index) {
			continue;
		}
		if (!node_visible(ui, i)) {
			memset(&child->bounds, 0, sizeof(child->bounds));
			memset(&child->clip, 0, sizeof(child->clip));
			continue;
		}
		child_bounds = inner;
		if (axis == RAPI_LAYOUT_ROW || axis == RAPI_LAYOUT_COLUMN) {
			natural = axis == RAPI_LAYOUT_ROW
					  ? child->content_width
					  : child->content_height;
			main_size = natural;
			if (flex != 0 && child->layout.flex != 0) {
				main_size += extra * child->layout.flex / flex;
			}
			if (!scroll && main_size > available) {
				main_size = available;
			}
			main_size = layout_bound(main_size,
				axis == RAPI_LAYOUT_ROW
					? child->layout.min_width
					: child->layout.min_height,
				axis == RAPI_LAYOUT_ROW
					? child->layout.max_width
					: child->layout.max_height);
			cross_size = layout_cross(
				axis == RAPI_LAYOUT_ROW ? child->content_height
							: child->content_width,
				cross_available,
				axis == RAPI_LAYOUT_ROW ? child->layout.height
							: child->layout.width,
				child->layout.align,
				axis == RAPI_LAYOUT_ROW
					? child->layout.min_height
					: child->layout.min_width,
				axis == RAPI_LAYOUT_ROW
					? child->layout.max_height
					: child->layout.max_width);
			cross_offset = 0;
			if (child->layout.align == RAPI_ALIGN_CENTER) {
				cross_offset = ((s64)cross_available -
						       (s64)cross_size) /
					       2;
			} else if (child->layout.align == RAPI_ALIGN_END) {
				cross_offset =
					(s64)cross_available - (s64)cross_size;
			}
			if (axis == RAPI_LAYOUT_ROW) {
				child_bounds.x = rapi_position(cursor);
				child_bounds.y = rapi_position(
					(s64)child_bounds.y + cross_offset);
				child_bounds.width = (u32)main_size;
				child_bounds.height = (u32)cross_size;
			} else {
				child_bounds.y = rapi_position(cursor);
				child_bounds.x = rapi_position(
					(s64)child_bounds.x + cross_offset);
				child_bounds.height = (u32)main_size;
				child_bounds.width = (u32)cross_size;
			}
			cursor = rapi_position(
				cursor + (s64)main_size + node->layout.gap);
			if (!scroll) {
				available =
					main_size >= available
						? 0
						: available - (u32)main_size;
				available =
					node->layout.gap >= available
						? 0
						: available - node->layout.gap;
			}
		} else {
			child_bounds.width = layout_cross(child->content_width,
				inner.width, child->layout.width,
				child->layout.flex != 0 ? RAPI_ALIGN_STRETCH
							: child->layout.align,
				child->layout.min_width,
				child->layout.max_width);
			child_bounds.height = layout_cross(
				child->content_height, inner.height,
				child->layout.height,
				child->layout.flex != 0 ? RAPI_ALIGN_STRETCH
							: child->layout.align,
				child->layout.min_height,
				child->layout.max_height);
			if (child->layout.align == RAPI_ALIGN_CENTER) {
				child_bounds.x = rapi_position(
					(s64)child_bounds.x +
					((s64)inner.width -
						child_bounds.width) /
						2);
				child_bounds.y = rapi_position(
					(s64)child_bounds.y +
					((s64)inner.height -
						child_bounds.height) /
						2);
			} else if (child->layout.align == RAPI_ALIGN_END) {
				child_bounds.x = rapi_position(
					(s64)child_bounds.x + inner.width -
					child_bounds.width);
				child_bounds.y = rapi_position(
					(s64)child_bounds.y + inner.height -
					child_bounds.height);
			}
		}
		layout_arrange(ui, i, child_bounds, clip);
	}
}

int
rapi_ui_layout(rapi_ui_t *ui, rapi_box_t bounds)
{
	if (rapi_ui_validate(ui) != RAPI_OK || bounds.x < 0 || bounds.y < 0 ||
		(u64)(u32)bounds.x + bounds.width > 0x7FFFFFFFU ||
		(u64)(u32)bounds.y + bounds.height > 0x7FFFFFFFU) {
		return (RAPI_ERR_INVAL);
	}
	ui->bounds = bounds;
	layout_measure(ui, ui->root, bounds.width);
	layout_arrange(ui, ui->root, bounds, bounds);
	ui->dirty = 1;
	return (RAPI_OK);
}
