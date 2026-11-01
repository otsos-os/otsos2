/* !DEFINES!
$define %func swm_surface_role_is_child as function with args uint32_t
$define %func swm_surface_role_is_window as function with args uint32_t
$define %func swm_surface_role_is_panel as function with args uint32_t
$define %func swm_surface_role_is_desktop as function with args uint32_t
$define %func swm_surface_alloc as function with args swm_state_t *
$define %func swm_surface_free as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_surface_drop_all as procedure with args swm_state_t *
$define %func swm_surface_find as function with args swm_state_t *, uint32_t
$define %func surface_layer as function with args swm_state_t *, swm_surface_t *
$define %func surface_z_gt as function with args swm_state_t *, swm_surface_t *,
	swm_surface_t *
$define %func sort_surfaces_by_z as procedure with args swm_state_t *,
	swm_surface_t **, int
$define %func surface_tree_is_visible as function with args swm_state_t *,
	swm_surface_t *, int
$define %func swm_surface_is_visible as function with args swm_state_t *,
	swm_surface_t *
$define %func swm_surface_z_order as function with args swm_state_t *, size_t *
$define %func swm_surface_raise as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_surface_raise_tree as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_surface_effective_rect as procedure with args swm_state_t *,
	const swm_surface_t *, int32_t *, int32_t *, int32_t *, int32_t *
$define %func swm_surface_maximize_target as procedure with args swm_state_t *,
	int32_t *, int32_t *
$define %func swm_surface_outer_rect as procedure with args swm_state_t *, const
	swm_surface_t *, int32_t *, int32_t *, int32_t *, int32_t *
$define %func swm_surface_titlebar_button_rects as procedure with args
	swm_state_t *, const swm_surface_t *, int32_t *, int32_t *, int32_t *, int32_t
	*
$define %func swm_surface_local_coords as procedure with args swm_state_t *,
	swm_surface_t *, int32_t, int32_t, int32_t *, int32_t *
$define %func swm_surface_topmost_window as function with args swm_state_t *
$define %func swm_surface_topmost_popup as function with args swm_state_t *
*/
/* !SPACE!
$space %export swm_surface_role_is_child
$space %export swm_surface_role_is_window
$space %export swm_surface_role_is_panel
$space %export swm_surface_role_is_desktop
$space %export swm_surface_alloc
$space %export swm_surface_free
$space %export swm_surface_drop_all
$space %export swm_surface_find
$space %internal surface_layer
$space %internal surface_z_gt
$space %internal sort_surfaces_by_z
$space %internal surface_tree_is_visible
$space %export swm_surface_is_visible
$space %export swm_surface_z_order
$space %export swm_surface_raise
$space %export swm_surface_raise_tree
$space %export swm_surface_effective_rect
$space %export swm_surface_maximize_target
$space %export swm_surface_outer_rect
$space %export swm_surface_titlebar_button_rects
$space %export swm_surface_local_coords
$space %export swm_surface_topmost_window
$space %export swm_surface_topmost_popup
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

#include "surface.h"

#include "../buffer/buffer.h"
#include "../protocol/protocol.h"
#include "../render/render.h"
#include "../window/window.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

int
swm_surface_role_is_child(uint32_t role)
{
	return (role == SPROT_SURFACE_ROLE_POPUP ||
	    role == SPROT_SURFACE_ROLE_SUBSURFACE);
}

int
swm_surface_role_is_window(uint32_t role)
{
	return (role == SPROT_SURFACE_ROLE_TOPLEVEL);
}

int
swm_surface_role_is_panel(uint32_t role)
{
	return (role == SPROT_SURFACE_ROLE_PANEL);
}

int
swm_surface_role_is_desktop(uint32_t role)
{
	return (role == SPROT_SURFACE_ROLE_DESKTOP);
}

swm_surface_t *
swm_surface_alloc(swm_state_t *swm)
{
	swm_surface_t **grown;
	swm_surface_t *surface;
	size_t capacity;

	if (swm == NULL) {
		return (NULL);
	}
	if (swm->surface_count == swm->surface_capacity) {
		capacity = swm->surface_capacity == 0
		    ? SWM_SURFACE_CHUNK
		    : swm->surface_capacity * 2;
		grown = realloc(swm->surfaces, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (NULL);
		}
		swm->surfaces = grown;
		swm->surface_capacity = capacity;
	}
	surface = calloc(1, sizeof(*surface));
	if (surface == NULL) {
		return (NULL);
	}
	surface->in_use = 1;
	surface->window.min_width = 64;
	surface->window.min_height = 48;
	surface->focus_state = UINT32_MAX;
	swm->surfaces[swm->surface_count++] = surface;
	return (surface);
}

void
swm_surface_free(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *child;
	uint32_t surface_id;
	int i, was_window;

	if (swm == NULL || surface == NULL || !surface->in_use) {
		return;
	}
	surface_id = surface->id;
	was_window = swm_surface_role_is_window(surface->role);

	/*
	 * The surface is about to leave the list, so this is the last moment at
	 * which the screen rectangle it occupied can be worked out.  Damaging it
	 * here is what lets a closed window be repaired by recompositing its
	 * rectangle instead of the whole screen.
	 */
	swm_damage_surface(swm, surface);

	/* Child destruction compacts the table; restart after each removal. */
	for (;;) {
		child = NULL;
		for (i = 0; i < (int)swm->surface_count; i++) {
			if (swm->surfaces[i] != surface &&
			    swm_window_parent(swm, swm->surfaces[i]) ==
				surface) {
				child = swm->surfaces[i];
				break;
			}
		}
		if (child == NULL) {
			break;
		}
		swm_surface_free(swm, child);
	}
	swm_window_forget(swm, surface);
	swm_protocol_surface_destroyed(swm, surface->owner, surface_id);
	if (swm->grab_surface == surface) {
		swm->grab_surface = NULL;
		swm->interaction = SWM_INTERACT_NONE;
	}
	if (swm->button_grab_surface == surface) {
		swm->button_grab_surface = NULL;
	}
	if (swm->chrome_surface == surface) {
		swm->chrome_surface = NULL;
		swm->chrome_button = 0;
	}
	if (swm->hovered_surface == surface) {
		swm->hovered_surface = NULL;
	}
	if (swm->shell_surface == surface) {
		swm->shell_surface = NULL;
	}
	if (was_window) {
		swm_protocol_shell_removed(swm, surface_id);
	}
	swm_buffer_destroy(surface->buffer);
	swm_buffer_destroy(surface->pending_buffer);
	if (surface->owner != NULL) {
		for (i = 0; i < surface->owner->surface_count; i++) {
			if (surface->owner->surfaces[i] == surface) {
				surface->owner->surfaces[i] =
				    surface->owner->surfaces
					[surface->owner->surface_count - 1];
				surface->owner->surface_count--;
				break;
			}
		}
	}
	for (i = 0; i < (int)swm->surface_count; i++) {
		if (swm->surfaces[i] == surface) {
			swm->surface_count--;
			swm->surfaces[i] = swm->surfaces[swm->surface_count];
			swm->surfaces[swm->surface_count] = NULL;
			break;
		}
	}
	surface->in_use = 0;
	free(surface);
	swm_protocol_shell_changed(swm);
}

void
swm_surface_drop_all(swm_state_t *swm)
{
	if (swm == NULL) {
		return;
	}
	while (swm->surface_count > 0) {
		swm_surface_free(swm, swm->surfaces[swm->surface_count - 1]);
	}
	free(swm->surfaces);
	swm->surfaces = NULL;
	swm->surface_capacity = 0;
	free(swm->z_order);
	swm->z_order = NULL;
	swm->z_capacity = 0;
}

swm_surface_t *
swm_surface_find(swm_state_t *swm, uint32_t id)
{
	int i;

	if (swm == NULL) {
		return (NULL);
	}
	for (i = 0; i < (int)swm->surface_count; i++) {
		if (swm->surfaces[i]->id == id) {
			return (swm->surfaces[i]);
		}
	}
	return (NULL);
}

static int
surface_layer(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *root;

	root = swm_window_root(swm, surface);
	if (root == NULL) {
		return (0);
	}
	if (root->role == SPROT_SURFACE_ROLE_PANEL) {
		return (surface == root ? 2 : 4);
	}
	if (root->role == SPROT_SURFACE_ROLE_DESKTOP) {
		return (0);
	}
	if (root->fullscreen &&
	    swm_window_root(swm, swm_window_focused(swm)) == root) {
		return (3);
	}
	return (1);
}

static int
surface_z_gt(swm_state_t *swm, swm_surface_t *a, swm_surface_t *b)
{
	swm_surface_t *path_a[SWM_MAX_TREE_DEPTH];
	swm_surface_t *path_b[SWM_MAX_TREE_DEPTH];
	int la, lb, na, nb;

	la = surface_layer(swm, a);
	lb = surface_layer(swm, b);
	if (la != lb) {
		return (la > lb);
	}
	na = nb = 0;
	while (a != NULL && na < SWM_MAX_TREE_DEPTH) {
		path_a[na++] = a;
		a = swm_window_parent(swm, a);
	}
	while (b != NULL && nb < SWM_MAX_TREE_DEPTH) {
		path_b[nb++] = b;
		b = swm_window_parent(swm, b);
	}
	/* Compare sibling branches, keeping descendants above their owner. */
	while (na > 0 && nb > 0) {
		a = path_a[--na];
		b = path_b[--nb];
		if (a != b) {
			return (a->z > b->z);
		}
	}
	return (na > nb);
}

static void
sort_surfaces_by_z(swm_state_t *swm, swm_surface_t **list, int count)
{
	swm_surface_t *surface;
	int i, j;

	for (i = 1; i < count; i++) {
		surface = list[i];
		j = i - 1;
		while (j >= 0 && surface_z_gt(swm, list[j], surface)) {
			list[j + 1] = list[j];
			j--;
		}
		list[j + 1] = surface;
	}
}

static int
surface_tree_is_visible(swm_state_t *swm, swm_surface_t *surface, int depth)
{
	if (surface == NULL || !surface->in_use || !surface->committed ||
	    !surface->visible || surface->minimized) {
		return (0);
	}
	if (!swm_surface_role_is_child(surface->role) &&
	    surface->window.owner_id == 0) {
		return (1);
	}
	if (depth >= SWM_MAX_TREE_DEPTH) {
		return (0);
	}
	return (surface_tree_is_visible(
	    swm, swm_window_parent(swm, surface), depth + 1));
}

int
swm_surface_is_visible(swm_state_t *swm, swm_surface_t *surface)
{
	return (surface_tree_is_visible(swm, surface, 0));
}

swm_surface_t **
swm_surface_z_order(swm_state_t *swm, size_t *count)
{
	swm_surface_t **grown;
	size_t capacity, i, live;

	if (count != NULL) {
		*count = 0;
	}
	if (swm == NULL) {
		return (NULL);
	}
	live = 0;
	for (i = 0; i < swm->surface_count; i++) {
		if (surface_tree_is_visible(swm, swm->surfaces[i], 0)) {
			live++;
		}
	}
	if (live > swm->z_capacity) {
		capacity =
		    swm->z_capacity == 0 ? SWM_SURFACE_CHUNK : swm->z_capacity;
		while (capacity < live) {
			capacity *= 2;
		}
		grown = realloc(swm->z_order, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (NULL);
		}
		swm->z_order = grown;
		swm->z_capacity = capacity;
	}
	live = 0;
	for (i = 0; i < swm->surface_count; i++) {
		if (surface_tree_is_visible(swm, swm->surfaces[i], 0)) {
			swm->z_order[live++] = swm->surfaces[i];
		}
	}
	sort_surfaces_by_z(swm, swm->z_order, (int)live);
	if (count != NULL) {
		*count = live;
	}
	return (swm->z_order);
}

void
swm_surface_raise(swm_state_t *swm, swm_surface_t *surface)
{
	swm_window_activate(swm, surface);
}

void
swm_surface_raise_tree(swm_state_t *swm, swm_surface_t *surface)
{
	swm_window_activate(swm, surface);
}

void
swm_surface_effective_rect(swm_state_t *swm, const swm_surface_t *surface,
    int32_t *x, int32_t *y, int32_t *width, int32_t *height)
{
	swm_surface_t *parent;
	int32_t parent_x, parent_y, parent_width, parent_height;

	if (surface->fullscreen) {
		*x = 0;
		*y = 0;
		*width = (int32_t)swm->display_w;
		*height = (int32_t)swm->display_h;
		return;
	}
	if (swm_surface_role_is_child(surface->role) ||
	    swm_surface_role_is_panel(surface->role) ||
	    swm_surface_role_is_desktop(surface->role)) {
		parent = swm_surface_find(swm, surface->parent_id);
		if (parent != NULL) {
			swm_surface_effective_rect(swm, parent, &parent_x,
			    &parent_y, &parent_width, &parent_height);
			*x = parent_x + surface->rel_x;
			*y = parent_y + surface->rel_y;
		} else {
			*x = surface->pos_x;
			*y = surface->pos_y;
		}
		*width = (int32_t)surface->width;
		*height = (int32_t)surface->height;
		return;
	}
	*x = surface->maximized ? SWM_BORDER : surface->pos_x;
	*y = surface->maximized ? SWM_TITLEBAR_H + SWM_BORDER : surface->pos_y;
	*width =
	    (int32_t)(surface->geometry_width != 0 ? surface->geometry_width
						   : surface->width);
	*height =
	    (int32_t)(surface->geometry_height != 0 ? surface->geometry_height
						    : surface->height);
}

void
swm_surface_maximize_target(swm_state_t *swm, int32_t *width, int32_t *height)
{
	int32_t workspace_height;

	workspace_height = (int32_t)swm->display_h;
	if (swm->shell_surface != NULL &&
	    swm->shell_surface->height < swm->display_h) {
		workspace_height -= (int32_t)swm->shell_surface->height;
	}
	*width = (int32_t)swm->display_w - 2 * SWM_BORDER;
	*height = workspace_height - SWM_TITLEBAR_H - 2 * SWM_BORDER;
	if (*width < 1) {
		*width = 1;
	}
	if (*height < 1) {
		*height = 1;
	}
}

void
swm_surface_outer_rect(swm_state_t *swm, const swm_surface_t *surface,
    int32_t *x, int32_t *y, int32_t *width, int32_t *height)
{
	int32_t ex, ey, ew, eh;

	swm_surface_effective_rect(swm, surface, &ex, &ey, &ew, &eh);
	if (surface->fullscreen || swm_surface_role_is_child(surface->role) ||
	    swm_surface_role_is_panel(surface->role) ||
	    swm_surface_role_is_desktop(surface->role)) {
		*x = ex;
		*y = ey;
		*width = ew;
		*height = eh;
		return;
	}
	*x = ex - SWM_BORDER;
	*y = ey - SWM_TITLEBAR_H - SWM_BORDER;
	*width = ew + 2 * SWM_BORDER;
	*height = eh + SWM_TITLEBAR_H + 2 * SWM_BORDER;
}

void
swm_surface_titlebar_button_rects(swm_state_t *swm,
    const swm_surface_t *surface, int32_t *min_x, int32_t *max_x,
    int32_t *close_x, int32_t *button_y)
{
	int32_t outer_x, outer_y, outer_width, outer_height, right;

	swm_surface_outer_rect(
	    swm, surface, &outer_x, &outer_y, &outer_width, &outer_height);
	right = outer_x + outer_width - SWM_BORDER;
	*close_x = right - 4 - SWM_BTN_SIZE;
	*max_x = *close_x - 4 - SWM_BTN_SIZE;
	*min_x = *max_x - 4 - SWM_BTN_SIZE;
	*button_y = outer_y + SWM_BORDER + (SWM_TITLEBAR_H - SWM_BTN_SIZE) / 2;
}

void
swm_surface_local_coords(swm_state_t *swm, swm_surface_t *surface,
    int32_t mouse_x, int32_t mouse_y, int32_t *local_x, int32_t *local_y)
{
	int32_t ex, ey, ew, eh;

	swm_surface_effective_rect(swm, surface, &ex, &ey, &ew, &eh);
	*local_x = (int32_t)(((int64_t)(mouse_x - ex) * surface->width) /
	    (ew > 0 ? ew : 1));
	*local_y = (int32_t)(((int64_t)(mouse_y - ey) * surface->height) /
	    (eh > 0 ? eh : 1));
}

swm_surface_t *
swm_surface_topmost_window(swm_state_t *swm)
{
	swm_surface_t *surface, *best;
	int i;

	best = NULL;
	if (swm == NULL) {
		return (NULL);
	}
	for (i = 0; i < (int)swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!surface_tree_is_visible(swm, surface, 0) ||
		    !swm_surface_role_is_window(surface->role)) {
			continue;
		}
		if (best == NULL || surface_z_gt(swm, surface, best)) {
			best = surface;
		}
	}
	return (best);
}

swm_surface_t *
swm_surface_topmost_popup(swm_state_t *swm)
{
	swm_surface_t *surface, *best;
	int i;

	best = NULL;
	if (swm == NULL) {
		return (NULL);
	}
	for (i = 0; i < (int)swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!surface_tree_is_visible(swm, surface, 0) ||
		    surface->role != SPROT_SURFACE_ROLE_POPUP) {
			continue;
		}
		if (best == NULL || surface_z_gt(swm, surface, best)) {
			best = surface;
		}
	}
	return (best);
}
