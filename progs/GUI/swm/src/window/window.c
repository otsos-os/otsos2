/* !DEFINES!
$define %func swm_window_parent as function with args swm_state_t *, const
	swm_surface_t *
$define %func swm_window_root as function with args swm_state_t *, swm_surface_t
	*
$define %func swm_window_contains as function with args swm_state_t *, const
	swm_surface_t *, swm_surface_t *
$define %func window_ancestor as function with args swm_state_t *, swm_surface_t
	*
$define %func window_modal as function with args swm_state_t *, swm_surface_t *
$define %func swm_window_target as function with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_blocked as function with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_focused as function with args swm_state_t *
$define %func swm_window_keyboard as function with args swm_state_t *
$define %func swm_window_configure as procedure with args swm_state_t *,
	swm_surface_t *, uint32_t, uint32_t, uint32_t
$define %func window_damage_family as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_activate as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_minimize as procedure with args swm_state_t *,
	swm_surface_t *, int
$define %func swm_window_close as procedure with args swm_state_t *,
	swm_surface_t *
$define %func window_state as function with args swm_state_t *, swm_surface_t *
$define %func swm_window_end_interaction as procedure with args swm_state_t *
$define %func swm_window_sync as procedure with args swm_state_t *
$define %func swm_window_validate_parent as function with args swm_state_t *,
	swm_surface_t *, swm_surface_t *
$define %func swm_window_keep_reachable as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_set_options as function with args swm_state_t *,
	swm_surface_t *, const sprot_window_options_t *
$define %func swm_window_forget as procedure with args swm_state_t *,
	swm_surface_t *
*/
/* !SPACE!
$space %export swm_window_parent
$space %export swm_window_root
$space %export swm_window_contains
$space %internal window_ancestor
$space %internal window_modal
$space %export swm_window_target
$space %export swm_window_blocked
$space %export swm_window_focused
$space %export swm_window_keyboard
$space %export swm_window_configure
$space %internal window_damage_family
$space %export swm_window_activate
$space %export swm_window_minimize
$space %export swm_window_close
$space %internal window_state
$space %export swm_window_end_interaction
$space %export swm_window_sync
$space %export swm_window_validate_parent
$space %export swm_window_keep_reachable
$space %export swm_window_set_options
$space %export swm_window_forget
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

#include "window.h"

#include "../protocol/protocol.h"
#include "../render/render.h"
#include "../surface/surface.h"

#include <errno.h>
#include <string.h>

static uint32_t
window_state(swm_state_t *swm, swm_surface_t *surface);

swm_surface_t *
swm_window_parent(swm_state_t *swm, const swm_surface_t *surface)
{
	if (surface == NULL) {
		return (NULL);
	}
	return (swm_surface_find(swm,
	    swm_surface_role_is_child(surface->role)
		? surface->parent_id
		: surface->window.owner_id));
}

swm_surface_t *
swm_window_root(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *parent;
	int depth;

	for (depth = 0; surface != NULL && depth < SWM_MAX_TREE_DEPTH;
	    depth++) {
		parent = swm_window_parent(swm, surface);
		if (parent == NULL) {
			return (surface);
		}
		surface = parent;
	}
	return (NULL);
}

int
swm_window_contains(
    swm_state_t *swm, const swm_surface_t *ancestor, swm_surface_t *surface)
{
	int depth;

	for (depth = 0; surface != NULL && depth < SWM_MAX_TREE_DEPTH;
	    depth++) {
		if (surface == ancestor) {
			return (1);
		}
		surface = swm_window_parent(swm, surface);
	}
	return (0);
}

static swm_surface_t *
window_ancestor(swm_state_t *swm, swm_surface_t *surface)
{
	int depth;

	for (depth = 0; surface != NULL && depth < SWM_MAX_TREE_DEPTH;
	    depth++) {
		if (!swm_surface_role_is_child(surface->role)) {
			return (swm_surface_role_is_window(surface->role)
				? surface
				: NULL);
		}
		surface = swm_window_parent(swm, surface);
	}
	return (NULL);
}

static swm_surface_t *
window_modal(swm_state_t *swm, swm_surface_t *root)
{
	swm_surface_t *surface, *modal;
	size_t i;

	modal = NULL;
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if ((surface->window.flags & SPROT_WINDOW_MODAL) == 0 ||
		    !swm_surface_is_visible(swm, surface) ||
		    swm_window_root(swm, surface) != root) {
			continue;
		}
		if (modal == NULL ||
		    surface->modal_order > modal->modal_order) {
			modal = surface;
		}
	}
	return (modal);
}

swm_surface_t *
swm_window_target(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *root, *modal;

	surface = window_ancestor(swm, surface);
	if (surface == NULL) {
		return (NULL);
	}
	root = swm_window_root(swm, surface);
	modal = window_modal(swm, root);
	return (modal != NULL && !swm_window_contains(swm, modal, surface)
		? modal
		: surface);
}

int
swm_window_blocked(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *window;

	window = window_ancestor(swm, surface);
	return (window != NULL && swm_window_target(swm, window) != window);
}

swm_surface_t *
swm_window_focused(swm_state_t *swm)
{
	return (swm != NULL ? swm->focused_surface : NULL);
}

swm_surface_t *
swm_window_keyboard(swm_state_t *swm)
{
	if (swm->keyboard_popup != NULL &&
	    swm_surface_is_visible(swm, swm->keyboard_popup)) {
		return (swm->keyboard_popup);
	}
	return (swm->focused_surface);
}

void
swm_window_configure(swm_state_t *swm, swm_surface_t *surface, uint32_t width,
    uint32_t height, uint32_t state)
{
	if (surface == NULL) {
		return;
	}
	surface->configure.width = width;
	surface->configure.height = height;
	state &= SPROT_SURFACE_STATE_MAXIMIZED |
	    SPROT_SURFACE_STATE_FULLSCREEN;
	state |= window_state(swm, surface);
	surface->configure.state = state;
	surface->configure.serial = (uint32_t)++swm->next_z;
	surface->configure_pending = 1;
	surface->geometry_width = width;
	surface->geometry_height = height;
}

static void
window_damage_family(swm_state_t *swm, swm_surface_t *root)
{
	size_t i;

	for (i = 0; i < swm->surface_count; i++) {
		if (swm_window_root(swm, swm->surfaces[i]) == root) {
			swm_damage_surface(swm, swm->surfaces[i]);
		}
	}
}

void
swm_window_activate(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *path[SWM_MAX_TREE_DEPTH];
	swm_surface_t *root, *old, *popup, *ancestor;
	int depth;

	if (swm == NULL || surface == NULL) {
		return;
	}
	if (surface->role == SPROT_SURFACE_ROLE_POPUP &&
	    swm_surface_is_visible(swm, surface) &&
	    !swm_window_blocked(swm, surface)) {
		popup = surface;
		ancestor = window_ancestor(swm, surface);
		if (ancestor != NULL) {
			swm_window_activate(swm, ancestor);
		}
		swm->keyboard_popup = popup;
		swm_protocol_shell_changed(swm);
		return;
	}
	root = swm_window_root(swm, surface);
	if (root == NULL || !swm_surface_role_is_window(root->role)) {
		return;
	}
	root->minimized = 0;
	surface = swm_window_target(swm, surface);
	if (surface == NULL || !swm_surface_is_visible(swm, surface)) {
		return;
	}
	old = swm_window_root(swm, swm->focused_surface);
	window_damage_family(swm, old);
	depth = 0;
	ancestor = surface;
	while (ancestor != NULL && depth < SWM_MAX_TREE_DEPTH) {
		path[depth++] = ancestor;
		ancestor = swm_window_parent(swm, ancestor);
	}
	while (depth > 0) {
		path[--depth]->z = ++swm->next_z;
	}
	swm->focused_surface = surface;
	swm->keyboard_popup = NULL;
	window_damage_family(swm, root);
	swm_protocol_shell_changed(swm);
}

void
swm_window_minimize(swm_state_t *swm, swm_surface_t *surface, int value)
{
	swm_surface_t *root;

	root = swm_window_root(swm, surface);
	if (root == NULL || !swm_surface_role_is_window(root->role)) {
		return;
	}
	window_damage_family(swm, root);
	root->minimized = value != 0;
	swm_protocol_shell_changed(swm);
}

void
swm_window_close(swm_state_t *swm, swm_surface_t *surface)
{
	if (surface == NULL) {
		return;
	}
	if (surface->role != SPROT_SURFACE_ROLE_POPUP) {
		surface = swm_window_target(swm, surface);
	}
	if (surface != NULL && surface->owner != NULL) {
		surface->close_pending = 1;
	}
}

static uint32_t
window_state(swm_state_t *swm, swm_surface_t *surface)
{
	swm_surface_t *root;
	uint32_t state;

	root = swm_window_root(swm, surface);
	state = root != NULL && root->minimized ? SPROT_SURFACE_STATE_MINIMIZED
						: SPROT_SURFACE_STATE_NORMAL;
	if (surface->maximized) {
		state |= SPROT_SURFACE_STATE_MAXIMIZED;
	}
	if (surface->fullscreen) {
		state |= SPROT_SURFACE_STATE_FULLSCREEN;
	}
	if ((surface == swm->focused_surface && swm->keyboard_popup == NULL) ||
	    surface == swm->keyboard_popup) {
		state |= SPROT_SURFACE_STATE_FOCUSED;
	}
	if (swm_window_blocked(swm, surface)) {
		state |= SPROT_SURFACE_STATE_BLOCKED;
	}
	if (swm->interaction == SWM_INTERACT_RESIZE &&
	    swm->grab_surface == surface) {
		state |= SPROT_SURFACE_STATE_RESIZING;
	}
	return (state);
}

void
swm_window_end_interaction(swm_state_t *swm)
{
	swm_surface_t *surface;
	uint32_t width, height;
	int resizing;

	surface = swm->grab_surface;
	resizing = swm->interaction == SWM_INTERACT_RESIZE;
	swm->grab_surface = NULL;
	swm->interaction = SWM_INTERACT_NONE;
	if (!resizing || surface == NULL || surface->owner == NULL) {
		return;
	}
	/* The last requested geometry may not have been committed yet. */
	width = surface->geometry_width != 0 ? surface->geometry_width
	    : surface->width;
	height = surface->geometry_height != 0 ? surface->geometry_height
	    : surface->height;
	swm_window_configure(swm, surface, width, height,
	    window_state(swm, surface));
}

void
swm_window_sync(swm_state_t *swm)
{
	sprot_body_surface_focus_t body;
	swm_surface_t *surface, *target;
	size_t i;
	int mapped;

	if (swm->keyboard_popup != NULL &&
	    (!swm_surface_is_visible(swm, swm->keyboard_popup) ||
		swm_window_blocked(swm, swm->keyboard_popup))) {
		swm->keyboard_popup = NULL;
	}
	swm_protocol_flush_destroyed(swm);
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (surface->close_pending && surface->owner != NULL &&
		    swm_protocol_send_event_nb(swm, surface->owner->peer,
			SPROT_EVT_SURFACE_CLOSE, surface->id, 0, NULL,
			0) == 0) {
			surface->close_pending = 0;
		}
		if (surface->configure_pending && surface->owner != NULL &&
		    swm_protocol_send_event_nb(swm, surface->owner->peer,
			SPROT_EVT_SURFACE_CONFIGURE, surface->id,
			surface->configure.serial, &surface->configure,
			sizeof(surface->configure)) == 0) {
			surface->configure_pending = 0;
		}
		if (!swm_surface_role_is_window(surface->role)) {
			continue;
		}
		mapped = surface->visible && surface->committed;
		if (!mapped ||
		    (surface->window.flags & SPROT_WINDOW_MODAL) == 0) {
			surface->modal_order = 0;
		} else if (surface->modal_order == 0) {
			surface->modal_order = ++swm->next_modal_order;
		}
		if (mapped && !surface->mapped) {
			swm_window_activate(swm, surface);
		}
		surface->mapped = mapped;
	}
	if (swm->focused_surface == NULL ||
	    !swm_surface_role_is_window(swm->focused_surface->role) ||
	    !swm_surface_is_visible(swm, swm->focused_surface)) {
		swm->focused_surface = NULL;
		target = swm_surface_topmost_window(swm);
		if (target != NULL) {
			swm_window_activate(swm, target);
		}
	} else {
		target = swm_window_target(swm, swm->focused_surface);
		if (target != swm->focused_surface) {
			swm_window_activate(swm, target);
		}
	}
	if (swm->grab_surface != NULL &&
	    (!swm_surface_is_visible(swm, swm->grab_surface) ||
		swm_window_blocked(swm, swm->grab_surface))) {
		swm_window_end_interaction(swm);
	}
	if (swm->button_grab_surface != NULL &&
	    (!swm_surface_is_visible(swm, swm->button_grab_surface) ||
		swm_window_blocked(swm, swm->button_grab_surface))) {
		swm->button_grab_surface = NULL;
	}
	if (swm->chrome_surface != NULL &&
	    (!swm_surface_is_visible(swm, swm->chrome_surface) ||
		swm_window_blocked(swm, swm->chrome_surface))) {
		swm->chrome_surface = NULL;
		swm->chrome_button = 0;
	}
	if (swm->hovered_surface != NULL &&
	    (!swm_surface_is_visible(swm, swm->hovered_surface) ||
		swm_window_blocked(swm, swm->hovered_surface))) {
		(void)swm_protocol_send_event_nb(swm,
		    swm->hovered_surface->owner->peer, SPROT_EVT_POINTER_LEAVE,
		    swm->hovered_surface->id, 0, NULL, 0);
		swm->hovered_surface = NULL;
	}
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (surface->role == SPROT_SURFACE_ROLE_POPUP &&
		    surface->visible && swm_window_blocked(swm, surface)) {
			swm_damage_surface(swm, surface);
			surface->visible = 0;
			swm_window_close(swm, surface);
		}
		if ((!swm_surface_role_is_window(surface->role) &&
			surface->role != SPROT_SURFACE_ROLE_POPUP) ||
		    !surface->committed || surface->owner == NULL) {
			continue;
		}
		body.state = window_state(swm, surface);
		body.modifiers = swm->modifiers;
		if (body.state != surface->focus_state) {
			swm_damage_surface(swm, surface);
			swm_protocol_shell_changed(swm);
			if (swm_protocol_send_event_nb(swm,
				surface->owner->peer, SPROT_EVT_SURFACE_FOCUS,
				surface->id, 0, &body, sizeof(body)) == 0) {
				surface->focus_state = body.state;
			}
		}
	}
}

int
swm_window_validate_parent(
    swm_state_t *swm, swm_surface_t *surface, swm_surface_t *parent)
{
	swm_surface_t *child, *ancestor;
	size_t i;
	int depth, relative;

	depth = 0;
	for (ancestor = parent; ancestor != NULL;
	    ancestor = swm_window_parent(swm, ancestor)) {
		if (ancestor == surface || ++depth >= SWM_MAX_TREE_DEPTH) {
			return (ELOOP);
		}
	}
	for (i = 0; i < swm->surface_count; i++) {
		child = swm->surfaces[i];
		if (!swm_window_contains(swm, surface, child)) {
			continue;
		}
		relative = 0;
		while (child != surface && child != NULL) {
			child = swm_window_parent(swm, child);
			relative++;
		}
		if (depth + relative >= SWM_MAX_TREE_DEPTH) {
			return (ELOOP);
		}
	}
	return (0);
}

void
swm_window_keep_reachable(swm_state_t *swm, swm_surface_t *surface)
{
	int32_t width, work_height, visible;

	if (!swm_surface_role_is_window(surface->role)) {
		return;
	}
	width = (int32_t)(surface->geometry_width != 0 ? surface->geometry_width
						       : surface->width);
	work_height = (int32_t)swm->display_h;
	if (swm->shell_surface != NULL &&
	    swm->shell_surface->height < swm->display_h) {
		work_height -= (int32_t)swm->shell_surface->height;
	}
	visible = width < 96 ? width : 96;
	if (surface->pos_x < visible - width + SWM_BORDER) {
		surface->pos_x = visible - width + SWM_BORDER;
	}
	if (surface->pos_x > (int32_t)swm->display_w - visible - SWM_BORDER) {
		surface->pos_x = (int32_t)swm->display_w - visible - SWM_BORDER;
	}
	if (surface->pos_y > work_height - SWM_BORDER) {
		surface->pos_y = work_height - SWM_BORDER;
	}
	if (surface->pos_y < SWM_TITLEBAR_H + SWM_BORDER) {
		surface->pos_y = SWM_TITLEBAR_H + SWM_BORDER;
	}
}

int
swm_window_set_options(swm_state_t *swm, swm_surface_t *surface,
    const sprot_window_options_t *options)
{
	swm_surface_t *owner, *old_root;
	int32_t x, y, width, height, work_width, work_height;
	int result;

	if (!swm_surface_role_is_window(surface->role) ||
	    (options->flags & ~SPROT_WINDOW_FLAGS) != 0 ||
	    memchr(options->app_id, '\0', sizeof(options->app_id)) == NULL ||
	    options->min_width == 0 || options->min_height == 0 ||
	    options->min_width > swm->display_w * 2u ||
	    options->min_height > swm->display_h * 2u ||
	    (options->max_width != 0 &&
		options->min_width > options->max_width) ||
	    (options->max_height != 0 &&
		options->min_height > options->max_height) ||
	    options->max_width > swm->display_w * 2u ||
	    options->max_height > swm->display_h * 2u) {
		return (EINVAL);
	}
	owner = swm_surface_find(swm, options->owner_id);
	if (options->owner_id != 0 &&
	    (owner == NULL || !swm_surface_role_is_window(owner->role) ||
		owner->owner->pid != surface->owner->pid ||
		owner->owner->uid != surface->owner->uid ||
		owner->owner->gid != surface->owner->gid)) {
		return (EACCES);
	}
	if (owner == NULL &&
	    (options->flags &
		(SPROT_WINDOW_MODAL | SPROT_WINDOW_CENTER_OWNER)) != 0) {
		return (EINVAL);
	}
	result = swm_window_validate_parent(swm, surface, owner);
	if (result != 0) {
		return (result);
	}
	old_root = swm_window_root(swm, surface);
	window_damage_family(swm, old_root);
	if (surface->window.owner_id != options->owner_id ||
	    ((surface->window.flags ^ options->flags) & SPROT_WINDOW_MODAL)) {
		surface->modal_order = 0;
	}
	surface->window = *options;
	if ((options->flags & SPROT_WINDOW_CENTER_OWNER) != 0) {
		swm_surface_effective_rect(swm, owner, &x, &y, &width, &height);
		surface->pos_x = x + (width - (int32_t)surface->width) / 2;
		surface->pos_y = y + (height - (int32_t)surface->height) / 2;
		swm_surface_maximize_target(swm, &work_width, &work_height);
		if (surface->pos_x + (int32_t)surface->width > work_width) {
			surface->pos_x = work_width - (int32_t)surface->width;
		}
		if (surface->pos_y + (int32_t)surface->height > work_height) {
			surface->pos_y = work_height - (int32_t)surface->height;
		}
		if (surface->pos_x < SWM_BORDER) {
			surface->pos_x = SWM_BORDER;
		}
		if (surface->pos_y < SWM_TITLEBAR_H + SWM_BORDER) {
			surface->pos_y = SWM_TITLEBAR_H + SWM_BORDER;
		}
	}
	window_damage_family(swm, swm_window_root(swm, surface));
	swm_protocol_shell_changed(swm);
	return (0);
}

void
swm_window_forget(swm_state_t *swm, swm_surface_t *surface)
{
	if (swm->keyboard_popup == surface) {
		swm->keyboard_popup = NULL;
	}
	if (swm->focused_surface == surface) {
		swm->focused_surface = swm_window_parent(swm, surface);
	}
}
