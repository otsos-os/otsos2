/* !DEFINES!

$define %func libg_elem_layout_dirty as procedure with args libg_elem_t *
$define %func libg_elem_available as function with args const libg_elem_t *
$define %func libg_elem_descendant as function with args const libg_elem_t *,
	const libg_elem_t *
$define %func libg_elem_forget as procedure with args libg_elem_t *
$define %func libgElemCreate as function with args libg_context_t *, int
$define %func libgElemDestroy as procedure with args libg_elem_t *
$define %func libgElemAddChild as procedure with args libg_elem_t *, libg_elem_t
	*
$define %func libgElemSetName as procedure with args libg_elem_t *, const char *
$define %func libgElemFind as function with args libg_elem_t *, const char *
$define %func libgElemTrySetText as function with args libg_elem_t *, const char
	*
$define %func libgElemSetText as procedure with args libg_elem_t *, const char *
$define %func libgElemText as function with args const libg_elem_t *
$define %func libgElemSetMargin as procedure with args libg_elem_t *,
	libg_thickness_t
$define %func libgElemSetPadding as procedure with args libg_elem_t *,
	libg_thickness_t
$define %func libgElemSetSize as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libgElemSetMinSize as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libgElemSetAlign as procedure with args libg_elem_t *, int, int
$define %func libgElemSetVisible as procedure with args libg_elem_t *, int
$define %func libgElemSetEnabled as procedure with args libg_elem_t *, int
$define %func libgElemEnabled as function with args const libg_elem_t *
$define %func libgElemVisible as function with args const libg_elem_t *
$define %func libgElemFocus as function with args libg_elem_t *
$define %func libgHostFocus as function with args const libg_context_t *
$define %func libgElemOnClick as procedure with args libg_elem_t *,
	libg_click_fn, void *
$define %func libgCanvasOnPaint as procedure with args libg_elem_t *,
	libg_paint_fn, void *
$define %func libgElemOnChange as procedure with args libg_elem_t *,
	libg_click_fn, void *
$define %func libgElemOnSubmit as procedure with args libg_elem_t *,
	libg_click_fn, void *
$define %func libg_elem_event as procedure with args libg_elem_t *, int
$define %func libgTextBoxSetReadOnly as procedure with args libg_elem_t *, int
$define %func libgTextBoxSetMaxLength as procedure with args libg_elem_t *,
	size_t
$define %func libgTextBoxSelectAll as procedure with args libg_elem_t *
$define %func libgTextSetTone as procedure with args libg_elem_t *, int
$define %func libgElemSetSource as function with args libg_elem_t *, const char
	*
$define %func libgGridSetColumnSize as function with args libg_elem_t *, int,
	int32_t
$define %func libgGridSetRowSize as function with args libg_elem_t *, int,
	int32_t
$define %func libgElemBounds as function with args const libg_elem_t *
$define %func libgStackSetOrient as procedure with args libg_elem_t *, int
$define %func libgStackSetSpacing as procedure with args libg_elem_t *, int32_t
$define %func libgGridSetColumns as procedure with args libg_elem_t *, int
$define %func libgGridSetRows as procedure with args libg_elem_t *, int
$define %func libgGridPlace as procedure with args libg_elem_t *, int, int
$define %func libgDockSetSide as procedure with args libg_elem_t *, int
$define %func libgButtonSetStyle as procedure with args libg_elem_t *, int
$define %func libgSliderSetRange as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libgSliderValue as function with args const libg_elem_t *
$define %func libgSliderSetValue as procedure with args libg_elem_t *, int32_t
$define %func libgToggleChecked as function with args const libg_elem_t *
$define %func libgToggleSet as procedure with args libg_elem_t *, int
$define %func libgProgressSet as procedure with args libg_elem_t *, int32_t
$define %func libgHostSetRoot as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libgHostRoot as function with args const libg_context_t *
$define %func libg_elem_clear_state as procedure with args libg_elem_t *
$define %func libgHostLayout as procedure with args libg_context_t *
$define %func libgHostTick as procedure with args libg_context_t *

*/

/* !SPACE!

$space %export libg_elem_layout_dirty
$space %export libg_elem_available
$space %internal libg_elem_descendant
$space %export libg_elem_forget
$space %export libgElemCreate
$space %export libgElemDestroy
$space %export libgElemAddChild
$space %export libgElemSetName
$space %export libgElemFind
$space %export libgElemTrySetText
$space %export libgElemSetText
$space %export libgElemText
$space %export libgElemSetMargin
$space %export libgElemSetPadding
$space %export libgElemSetSize
$space %export libgElemSetMinSize
$space %export libgElemSetAlign
$space %export libgElemSetVisible
$space %export libgElemSetEnabled
$space %export libgElemEnabled
$space %export libgElemVisible
$space %export libgElemFocus
$space %export libgHostFocus
$space %export libgElemOnClick
$space %export libgCanvasOnPaint
$space %export libgElemOnChange
$space %export libgElemOnSubmit
$space %export libg_elem_event
$space %export libgTextBoxSetReadOnly
$space %export libgTextBoxSetMaxLength
$space %export libgTextBoxSelectAll
$space %export libgTextSetTone
$space %export libgElemSetSource
$space %export libgGridSetColumnSize
$space %export libgGridSetRowSize
$space %export libgElemBounds
$space %export libgStackSetOrient
$space %export libgStackSetSpacing
$space %export libgGridSetColumns
$space %export libgGridSetRows
$space %export libgGridPlace
$space %export libgDockSetSide
$space %export libgButtonSetStyle
$space %export libgSliderSetRange
$space %export libgSliderValue
$space %export libgSliderSetValue
$space %export libgToggleChecked
$space %export libgToggleSet
$space %export libgProgressSet
$space %export libgHostSetRoot
$space %export libgHostRoot
$space %export libg_elem_clear_state
$space %export libgHostLayout
$space %export libgHostTick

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

void
libg_elem_layout_dirty(libg_elem_t *elem)
{
	if (elem != NULL && elem->ctx != NULL) {
		elem->ctx->host_layout_dirty = 1;
		libgInvalidateAll(elem->ctx);
	}
}

int
libg_elem_available(const libg_elem_t *elem)
{
	if (elem == NULL) {
		return (0);
	}
	while (elem != NULL) {
		if (!elem->visible || !elem->enabled) {
			return (0);
		}
		elem = elem->parent;
	}
	return (1);
}

static int
libg_elem_descendant(const libg_elem_t *elem, const libg_elem_t *parent)
{
	while (elem != NULL) {
		if (elem == parent) {
			return (1);
		}
		elem = elem->parent;
	}
	return (0);
}

void
libg_elem_forget(libg_elem_t *elem)
{
	libg_context_t *ctx;

	ctx = elem->ctx;
	if (libg_elem_descendant(ctx->host_focus, elem)) {
		ctx->host_focus = NULL;
	}
	if (libg_elem_descendant(ctx->host_active, elem)) {
		ctx->host_active = NULL;
		ctx->drag_grab = LIBG_DRAG_NONE;
	}
	if (libg_elem_descendant(ctx->host_hot, elem)) {
		ctx->host_hot = NULL;
	}
}

libg_elem_t *
libgElemCreate(libg_context_t *ctx, int kind)
{
	libg_elem_t *elem;
	int i;

	if (ctx == NULL || kind < LIBG_KIND_WINDOW || kind > LIBG_KIND_TAB) {
		return (NULL);
	}
	elem = calloc(1, sizeof(*elem));
	if (elem == NULL) {
		return (NULL);
	}
	elem->text = calloc(1, 1);
	if (elem->text == NULL) {
		free(elem);
		return (NULL);
	}
	elem->ctx = ctx;
	elem->kind = kind;
	elem->text_capacity = 1;
	elem->max_length = LIBG_ELEM_TEXT_MAX - 1;
	elem->visible = 1;
	elem->enabled = 1;
	elem->req_w = LIBG_SIZE_AUTO;
	elem->req_h = LIBG_SIZE_AUTO;
	elem->halign = LIBG_ALIGN_STRETCH;
	elem->valign = LIBG_ALIGN_STRETCH;
	elem->orient = LIBG_ORIENT_VERTICAL;
	elem->spacing = ctx->theme.spacing;
	elem->vmax = 100;
	elem->selected = kind == LIBG_KIND_TABS ? 0 : -1;
	elem->tab_width = 184;
	for (i = 0; i < LIBG_GRID_MAX; i++) {
		elem->col_sizes[i] = LIBG_SIZE_STAR;
		elem->row_sizes[i] = LIBG_SIZE_AUTO;
	}
	if (kind >= LIBG_KIND_BUTTON && kind <= LIBG_KIND_PROGRESS &&
	    kind != LIBG_KIND_TEXT) {
		elem->req_h = ctx->theme.control_height;
		elem->padding.left = ctx->theme.pad_button_x;
		elem->padding.right = ctx->theme.pad_button_x;
		elem->padding.top = ctx->theme.pad_button_y;
		elem->padding.bottom = ctx->theme.pad_button_y;
	}
	if (kind == LIBG_KIND_WINDOW || kind == LIBG_KIND_BORDER ||
	    kind == LIBG_KIND_DIALOG) {
		elem->padding = (libg_thickness_t){16, 16, 16, 16};
	}
	if (kind == LIBG_KIND_TITLEBAR) {
		elem->req_h = 40;
	}
	return (elem);
}

void
libgElemDestroy(libg_elem_t *elem)
{
	libg_elem_t *child, *parent;

	if (elem == NULL) {
		return;
	}
	libg_elem_forget(elem);
	parent = elem->parent;
	if (parent != NULL) {
		if (elem->prev != NULL) {
			elem->prev->next = elem->next;
		} else {
			parent->first = elem->next;
		}
		if (elem->next != NULL) {
			elem->next->prev = elem->prev;
		} else {
			parent->last = elem->prev;
		}
		libg_elem_layout_dirty(parent);
	}
	if (elem->ctx->host_root == elem) {
		elem->ctx->host_root = NULL;
	}
	while (elem->first != NULL) {
		child = elem->first;
		libgElemDestroy(child);
	}
	libgListClear(elem);
	free(elem->list_drag);
	libgImageFree(elem->image);
	free(elem->source);
	free(elem->text);
	free(elem);
}

void
libgElemAddChild(libg_elem_t *parent, libg_elem_t *child)
{
	if (parent == NULL || child == NULL || child->parent != NULL ||
	    parent->ctx != child->ctx || libg_elem_descendant(parent, child)) {
		return;
	}
	child->parent = parent;
	child->prev = parent->last;
	if (parent->last == NULL) {
		parent->first = child;
	} else {
		parent->last->next = child;
	}
	parent->last = child;
	if (parent->kind == LIBG_KIND_TABS) {
		libgTabsSelect(parent, parent->selected);
	}
	libg_elem_layout_dirty(parent);
}

void
libgElemSetName(libg_elem_t *elem, const char *name)
{
	size_t len;

	if (elem == NULL || name == NULL) {
		return;
	}
	len = strlen(name);
	if (len < sizeof(elem->name)) {
		memcpy(elem->name, name, len + 1);
	}
}

libg_elem_t *
libgElemFind(libg_elem_t *root, const char *name)
{
	libg_elem_t *child, *hit;

	if (root == NULL || name == NULL || name[0] == '\0') {
		return (NULL);
	}
	if (strcmp(root->name, name) == 0) {
		return (root);
	}
	for (child = root->first; child != NULL; child = child->next) {
		hit = libgElemFind(child, name);
		if (hit != NULL) {
			return (hit);
		}
	}
	return (NULL);
}

int
libgElemTrySetText(libg_elem_t *elem, const char *text)
{
	char *copy;
	size_t len;

	if (elem == NULL || text == NULL) {
		return (LIBG_ERR_INVAL);
	}
	len = strlen(text);
	if (len > elem->max_length) {
		return (LIBG_ERR_INVAL);
	}
	if (strcmp(elem->text, text) == 0) {
		return (LIBG_OK);
	}
	if (len + 1 > elem->text_capacity) {
		copy = malloc(len + 1);
		if (copy == NULL) {
			return (LIBG_ERR_NOMEM);
		}
		memcpy(copy, text, len + 1);
		free(elem->text);
		elem->text = copy;
		elem->text_capacity = len + 1;
	} else {
		memmove(elem->text, text, len + 1);
	}
	elem->caret = len;
	elem->anchor = len;
	if (elem->kind == LIBG_KIND_TEXTBOX || elem->kind == LIBG_KIND_PASSWORD) {
		libgInvalidateRect(elem->ctx, elem->arranged);
	} else {
		libg_elem_layout_dirty(elem);
	}
	return (LIBG_OK);
}

void
libgElemSetText(libg_elem_t *elem, const char *text)
{
	(void)libgElemTrySetText(elem, text != NULL ? text : "");
}

const char *
libgElemText(const libg_elem_t *elem)
{
	return (elem != NULL ? elem->text : "");
}

void
libgElemSetMargin(libg_elem_t *elem, libg_thickness_t margin)
{
	if (elem != NULL) {
		elem->margin = margin;
		libg_elem_layout_dirty(elem);
	}
}

void
libgElemSetPadding(libg_elem_t *elem, libg_thickness_t padding)
{
	if (elem != NULL) {
		elem->padding = padding;
		libg_elem_layout_dirty(elem);
	}
}

void
libgElemSetSize(libg_elem_t *elem, int32_t width, int32_t height)
{
	if (elem != NULL && (elem->req_w != width || elem->req_h != height)) {
		elem->req_w = width;
		elem->req_h = height;
		libg_elem_layout_dirty(elem);
	}
}

void
libgElemSetMinSize(libg_elem_t *elem, int32_t width, int32_t height)
{
	if (elem != NULL) {
		elem->min_w = width > 0 ? width : 0;
		elem->min_h = height > 0 ? height : 0;
		libg_elem_layout_dirty(elem);
	}
}

void
libgElemSetAlign(libg_elem_t *elem, int halign, int valign)
{
	if (elem != NULL) {
		elem->halign = halign;
		elem->valign = valign;
		libg_elem_layout_dirty(elem);
	}
}

void
libgElemSetVisible(libg_elem_t *elem, int visible)
{
	if (elem != NULL && elem->visible != (visible != 0)) {
		elem->visible = visible != 0;
		if (!visible) {
			libg_elem_forget(elem);
		}
		libg_elem_layout_dirty(elem);
	}
}

void
libgElemSetEnabled(libg_elem_t *elem, int enabled)
{
	if (elem != NULL && elem->enabled != (enabled != 0)) {
		elem->enabled = enabled != 0;
		if (!enabled) {
			libg_elem_forget(elem);
		}
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

int
libgElemEnabled(const libg_elem_t *elem)
{
	return (libg_elem_available(elem));
}

int
libgElemVisible(const libg_elem_t *elem)
{
	if (elem == NULL) {
		return (0);
	}
	while (elem != NULL) {
		if (!elem->visible) {
			return (0);
		}
		elem = elem->parent;
	}
	return (1);
}

int
libgElemFocus(libg_elem_t *elem)
{
	if (!libg_elem_available(elem)) {
		return (LIBG_ERR_INVAL);
	}
	elem->ctx->host_focus = elem;
	libgInvalidateRect(elem->ctx, elem->arranged);
	return (LIBG_OK);
}

libg_elem_t *
libgHostFocus(const libg_context_t *ctx)
{
	return (ctx != NULL ? ctx->host_focus : NULL);
}

void
libgElemOnClick(libg_elem_t *elem, libg_click_fn fn, void *userdata)
{
	if (elem != NULL) {
		elem->onclick = fn;
		elem->userdata = userdata;
	}
}

void
libgCanvasOnPaint(libg_elem_t *elem, libg_paint_fn fn, void *userdata)
{
	if (elem != NULL && elem->kind == LIBG_KIND_CANVAS) {
		elem->onpaint = fn;
		elem->paint_userdata = userdata;
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

void
libgElemOnChange(libg_elem_t *elem, libg_click_fn fn, void *userdata)
{
	if (elem != NULL) {
		elem->handlers[LIBG_EVENT_CHANGE] = fn;
		elem->handler_data[LIBG_EVENT_CHANGE] = userdata;
	}
}

void
libgElemOnSubmit(libg_elem_t *elem, libg_click_fn fn, void *userdata)
{
	if (elem != NULL) {
		elem->handlers[LIBG_EVENT_SUBMIT] = fn;
		elem->handler_data[LIBG_EVENT_SUBMIT] = userdata;
	}
}

void
libg_elem_event(libg_elem_t *elem, int event)
{
	if (event == LIBG_EVENT_CLICK && elem->onclick != NULL) {
		elem->onclick(elem, elem->userdata);
	}
	if (elem->handlers[event] != NULL) {
		elem->handlers[event](elem, elem->handler_data[event]);
	}
}

void
libgTextBoxSetReadOnly(libg_elem_t *elem, int readonly)
{
	if (elem != NULL) {
		elem->readonly = readonly != 0;
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

void
libgTextBoxSetMaxLength(libg_elem_t *elem, size_t length)
{
	if (elem != NULL && length < LIBG_ELEM_TEXT_MAX) {
		elem->max_length = length;
	}
}

void
libgTextBoxSelectAll(libg_elem_t *elem)
{
	if (elem != NULL) {
		elem->anchor = 0;
		elem->caret = strlen(elem->text);
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

void
libgTextSetTone(libg_elem_t *elem, int tone)
{
	if (elem != NULL) {
		elem->tone = tone;
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

int
libgElemSetSource(libg_elem_t *elem, const char *path)
{
	libg_image_t *image;
	char *copy;
	size_t size;
	int result;

	if (elem == NULL || path == NULL) {
		return (LIBG_ERR_INVAL);
	}
	if (elem->source != NULL && strcmp(elem->source, path) == 0) {
		return (LIBG_OK);
	}
	size = strlen(path) + 1;
	copy = malloc(size);
	if (copy == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	memcpy(copy, path, size);
	image = NULL;
	result = path[0] != '\0' ? libgImageLoadFile(path, &image) : LIBG_OK;
	libgImageFree(elem->image);
	free(elem->source);
	elem->image = image;
	elem->source = copy;
	libgInvalidateRect(elem->ctx, elem->arranged);
	return (result);
}

int
libgGridSetColumnSize(libg_elem_t *elem, int index, int32_t size)
{
	if (elem == NULL || index < 0 || index >= LIBG_GRID_MAX ||
	    size < LIBG_SIZE_STAR) {
		return (LIBG_ERR_INVAL);
	}
	elem->col_sizes[index] = size;
	libg_elem_layout_dirty(elem);
	return (LIBG_OK);
}

int
libgGridSetRowSize(libg_elem_t *elem, int index, int32_t size)
{
	if (elem == NULL || index < 0 || index >= LIBG_GRID_MAX ||
	    size < LIBG_SIZE_STAR) {
		return (LIBG_ERR_INVAL);
	}
	elem->row_sizes[index] = size;
	libg_elem_layout_dirty(elem);
	return (LIBG_OK);
}

libg_rect_t
libgElemBounds(const libg_elem_t *elem)
{
	libg_rect_t rect;

	memset(&rect, 0, sizeof(rect));
	return (elem != NULL ? elem->arranged : rect);
}

void
libgStackSetOrient(libg_elem_t *elem, int orient)
{
	if (elem != NULL) {
		elem->orient = orient;
		libg_elem_layout_dirty(elem);
	}
}

void
libgStackSetSpacing(libg_elem_t *elem, int32_t spacing)
{
	if (elem != NULL) {
		elem->spacing = spacing >= 0 ? spacing : 0;
		libg_elem_layout_dirty(elem);
	}
}

void
libgGridSetColumns(libg_elem_t *elem, int count)
{
	if (elem != NULL && count > 0 && count <= LIBG_GRID_MAX) {
		elem->ncol = count;
		libg_elem_layout_dirty(elem);
	}
}

void
libgGridSetRows(libg_elem_t *elem, int count)
{
	if (elem != NULL && count > 0 && count <= LIBG_GRID_MAX) {
		elem->nrow = count;
		libg_elem_layout_dirty(elem);
	}
}

void
libgGridPlace(libg_elem_t *elem, int col, int row)
{
	if (elem != NULL) {
		elem->col = col;
		elem->row = row;
		libg_elem_layout_dirty(elem);
	}
}

void
libgDockSetSide(libg_elem_t *elem, int side)
{
	if (elem != NULL) {
		elem->dock = side;
		libg_elem_layout_dirty(elem);
	}
}

void
libgButtonSetStyle(libg_elem_t *elem, int style)
{
	if (elem != NULL) {
		elem->style = style;
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

void
libgSliderSetRange(libg_elem_t *elem, int32_t min, int32_t max)
{
	if (elem != NULL && max > min) {
		elem->vmin = min;
		elem->vmax = max;
		elem->value = libg_clamp_i32(elem->value, min, max);
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

int32_t
libgSliderValue(const libg_elem_t *elem)
{
	return (elem != NULL ? elem->value : 0);
}

void
libgSliderSetValue(libg_elem_t *elem, int32_t value)
{
	if (elem != NULL) {
		elem->value = libg_clamp_i32(value, elem->vmin, elem->vmax);
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

int
libgToggleChecked(const libg_elem_t *elem)
{
	return (elem != NULL ? elem->checked : 0);
}

void
libgToggleSet(libg_elem_t *elem, int checked)
{
	if (elem != NULL && elem->checked != (checked != 0)) {
		elem->checked = checked != 0;
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

void
libgProgressSet(libg_elem_t *elem, int32_t value)
{
	if (elem != NULL) {
		elem->value = libg_clamp_i32(value, 0, 100);
		libgInvalidateRect(elem->ctx, elem->arranged);
	}
}

void
libgHostSetRoot(libg_context_t *ctx, libg_elem_t *root)
{
	if (ctx != NULL && (root == NULL || root->ctx == ctx)) {
		ctx->host_root = root;
		ctx->host_layout_dirty = 1;
		ctx->host_hot = NULL;
		ctx->host_active = NULL;
		ctx->host_focus = NULL;
		libgInvalidateAll(ctx);
	}
}

libg_elem_t *
libgHostRoot(const libg_context_t *ctx)
{
	return (ctx != NULL ? ctx->host_root : NULL);
}

void
libg_elem_clear_state(libg_elem_t *elem)
{
	libg_elem_t *child;

	if (elem == NULL) {
		return;
	}
	elem->state = 0;
	for (child = elem->first; child != NULL; child = child->next) {
		libg_elem_clear_state(child);
	}
}

void
libgHostLayout(libg_context_t *ctx)
{
	libg_rect_t slot;

	if (ctx == NULL || ctx->host_root == NULL || !ctx->host_layout_dirty) {
		return;
	}
	libg_elem_measure(ctx->host_root, (int32_t)ctx->width,
			  (int32_t)ctx->height);
	slot = (libg_rect_t){0, 0, ctx->width, ctx->height};
	libg_elem_arrange(ctx->host_root, slot);
	ctx->host_layout_dirty = 0;
}

void
libgHostTick(libg_context_t *ctx)
{
	if (ctx == NULL || ctx->host_root == NULL) {
		return;
	}
	libgHostProcessInput(ctx);
	libg_elem_paint(ctx->host_root);
}
