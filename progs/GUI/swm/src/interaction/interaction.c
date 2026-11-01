/* !DEFINES!
$define %type enum swm_hit_region as content, chrome controls and resize edge
	hit
$define %func clamp_pointer as function with args int64_t, uint32_t
$define %func hit_test as function with args swm_state_t *, int32_t, int32_t,
	swm_surface_t **
$define %func window_ancestor as function with args swm_state_t *, swm_surface_t
	*
$define %func send_close_to as procedure with args swm_state_t *, swm_surface_t
	*
$define %func send_configure_to as procedure with args swm_state_t *,
	swm_surface_t *, uint32_t
$define %func swm_surface_toggle_fullscreen as procedure with args swm_state_t
	*, swm_surface_t *
$define %func toggle_maximize as procedure with args swm_state_t *,
	swm_surface_t *
$define %func send_pointer_button as procedure with args swm_state_t *,
	swm_surface_t *, uint32_t, uint32_t
$define %func send_pointer_position as procedure with args swm_state_t *,
	swm_surface_t *
$define %func resize_motion as procedure with args swm_state_t *
$define %func begin_move as procedure with args swm_state_t *, swm_surface_t *
$define %func cycle_window as procedure with args swm_state_t *, int
$define %func swm_interaction_forward_input as procedure with args swm_state_t
	*, const struct srapi_input_event *
*/
/* !SPACE!
$space %internal clamp_pointer
$space %internal hit_test
$space %internal window_ancestor
$space %internal send_close_to
$space %internal send_configure_to
$space %export swm_surface_toggle_fullscreen
$space %internal toggle_maximize
$space %internal send_pointer_button
$space %internal send_pointer_position
$space %internal resize_motion
$space %internal begin_move
$space %internal cycle_window
$space %export swm_interaction_forward_input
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

#include "interaction.h"

#include "../protocol/protocol.h"
#include "../keyboard/keyboard.h"
#include "../surface/surface.h"
#include "../window/window.h"
#include "../render/render.h"

#include <string.h>

#define SWM_KEY_TAB 0x2b
#define SWM_KEY_F4 0x3d

enum swm_hit_region {
	SWM_HIT_NONE = 0,
	SWM_HIT_CONTENT,
	SWM_HIT_TITLEBAR,
	SWM_HIT_BTN_MIN,
	SWM_HIT_BTN_MAX,
	SWM_HIT_BTN_CLOSE,
	SWM_HIT_RESIZE = 16
};

static int32_t
clamp_pointer(int64_t value, uint32_t limit)
{
	if (value < 0 || limit == 0) {
		return (0);
	}
	if ((uint64_t)value >= limit) {
		return ((int32_t)limit - 1);
	}
	return ((int32_t)value);
}

static enum swm_hit_region
hit_test(swm_state_t *swm, int32_t x, int32_t y, swm_surface_t **out)
{
	swm_surface_t **list;
	swm_surface_t *surface;
	int32_t ox, oy, ow, oh;
	int32_t ex, ey, ew, eh;
	int32_t min_x, max_x, close_x, button_y;
	uint32_t edges;
	size_t i, count;

	*out = NULL;
	list = swm_surface_z_order(swm, &count);
	for (i = count; i > 0; i--) {
		surface = list[i - 1];
		swm_surface_outer_rect(swm, surface, &ox, &oy, &ow, &oh);
		if (x < ox || x >= ox + ow || y < oy || y >= oy + oh) {
			continue;
		}
		swm_surface_effective_rect(swm, surface, &ex, &ey, &ew, &eh);
		*out = surface;
		if (swm_surface_role_is_window(surface->role) &&
		    !surface->maximized && !surface->fullscreen) {
			edges = 0;
			if (x < ox + 5) {
				edges |= 1u;
			} else if (x >= ox + ow - 5) {
				edges |= 2u;
			}
			if (y < oy + 5) {
				edges |= 4u;
			} else if (y >= oy + oh - 5) {
				edges |= 8u;
			}
			if (edges != 0) {
				return ((enum swm_hit_region)(
				    SWM_HIT_RESIZE | edges));
			}
		}
		if (x >= ex && x < ex + ew && y >= ey && y < ey + eh) {
			return (SWM_HIT_CONTENT);
		}
		if (swm_surface_role_is_child(surface->role) ||
		    swm_surface_role_is_panel(surface->role) ||
		    swm_surface_role_is_desktop(surface->role)) {
			return (SWM_HIT_CONTENT);
		}
		swm_surface_titlebar_button_rects(
		    swm, surface, &min_x, &max_x, &close_x, &button_y);
		if (y >= button_y && y < button_y + SWM_BTN_SIZE) {
			if (x >= close_x && x < close_x + SWM_BTN_SIZE) {
				return (SWM_HIT_BTN_CLOSE);
			}
			if ((surface->window.flags & SPROT_WINDOW_DIALOG) ==
				0 &&
			    x >= max_x && x < max_x + SWM_BTN_SIZE) {
				return (SWM_HIT_BTN_MAX);
			}
			if ((surface->window.flags & SPROT_WINDOW_DIALOG) ==
				0 &&
			    x >= min_x && x < min_x + SWM_BTN_SIZE) {
				return (SWM_HIT_BTN_MIN);
			}
		}
		return (SWM_HIT_TITLEBAR);
	}
	return (SWM_HIT_NONE);
}

static swm_surface_t *
window_ancestor(swm_state_t *swm, swm_surface_t *surface)
{
	int depth;

	for (depth = 0; surface != NULL && depth < SWM_MAX_TREE_DEPTH;
	    depth++) {
		if (!swm_surface_role_is_child(surface->role)) {
			return (surface);
		}
		surface = swm_surface_find(swm, surface->parent_id);
	}
	return (NULL);
}

static void
send_close_to(swm_state_t *swm, swm_surface_t *surface)
{
	swm_window_close(swm, surface);
}

static void
send_configure_to(swm_state_t *swm, swm_surface_t *surface, uint32_t state)
{
	int32_t width, height;

	if (surface == NULL || surface->owner == NULL) {
		return;
	}
	if (surface->fullscreen) {
		width = (int32_t)swm->display_w;
		height = (int32_t)swm->display_h;
	} else if (surface->maximized) {
		swm_surface_maximize_target(swm, &width, &height);
	} else if (surface->saved_width > 0 && surface->saved_height > 0) {
		width = (int32_t)surface->saved_width;
		height = (int32_t)surface->saved_height;
	} else {
		width = (int32_t)surface->width;
		height = (int32_t)surface->height;
	}
	if (width <= 0) {
		width = (int32_t)surface->width;
	}
	if (height <= 0) {
		height = (int32_t)surface->height;
	}
	swm_window_configure(
	    swm, surface, (uint32_t)width, (uint32_t)height, state);
}

void
swm_surface_toggle_fullscreen(swm_state_t *swm, swm_surface_t *surface)
{
	uint32_t state;

	if (surface == NULL || !swm_surface_role_is_window(surface->role) ||
	    (surface->window.flags & SPROT_WINDOW_DIALOG) != 0 ||
	    swm_window_blocked(swm, surface)) {
		return;
	}
	if (!surface->fullscreen) {
		if (!surface->maximized) {
			surface->saved_pos_x = surface->pos_x;
			surface->saved_pos_y = surface->pos_y;
			surface->saved_width = surface->width;
			surface->saved_height = surface->height;
		}
		surface->fullscreen = 1;
	} else {
		surface->fullscreen = 0;
		if (!surface->maximized) {
			surface->pos_x = surface->saved_pos_x;
			surface->pos_y = surface->saved_pos_y;
		}
	}
	state = SPROT_SURFACE_STATE_FOCUSED;
	if (surface->fullscreen) {
		state |= SPROT_SURFACE_STATE_FULLSCREEN;
	} else if (surface->maximized) {
		state |= SPROT_SURFACE_STATE_MAXIMIZED;
	}
	send_configure_to(swm, surface, state);
	/*
	 * The surface's own rectangle changed, which the paint records pick up
	 * on their own: the old rectangle and the new one both need repair, and
	 * both are exactly what those records describe.
	 */
	swm_protocol_shell_changed(swm);
}

static void
toggle_maximize(swm_state_t *swm, swm_surface_t *surface)
{
	if (surface == NULL) {
		return;
	}
	if (surface->fullscreen) {
		swm_surface_toggle_fullscreen(swm, surface);
		return;
	}
	if (!surface->maximized) {
		surface->saved_pos_x = surface->pos_x;
		surface->saved_pos_y = surface->pos_y;
		surface->saved_width = surface->width;
		surface->saved_height = surface->height;
		surface->maximized = 1;
	} else {
		surface->maximized = 0;
		surface->pos_x = surface->saved_pos_x;
		surface->pos_y = surface->saved_pos_y;
	}
	send_configure_to(swm, surface,
	    surface->maximized
		? SPROT_SURFACE_STATE_MAXIMIZED | SPROT_SURFACE_STATE_FOCUSED
		: SPROT_SURFACE_STATE_FOCUSED);
	swm_protocol_shell_changed(swm);
}

static void
send_pointer_button(
    swm_state_t *swm, swm_surface_t *surface, uint32_t button, uint32_t state)
{
	sprot_body_pointer_button_t body;

	if (surface == NULL || surface->owner == NULL ||
	    !swm_surface_is_visible(swm, surface) ||
	    swm_window_blocked(swm, surface)) {
		return;
	}
	body.button = button;
	body.state = state;
	(void)swm_protocol_send_event(swm, surface->owner->peer,
	    SPROT_EVT_POINTER_BUTTON, surface->id, 0, &body, sizeof(body));
}

static void
send_pointer_position(swm_state_t *swm, swm_surface_t *surface)
{
	sprot_body_pointer_motion_t motion;

	if (surface == NULL || surface->owner == NULL ||
	    !swm_surface_is_visible(swm, surface) ||
	    swm_window_blocked(swm, surface)) {
		return;
	}
	swm_surface_local_coords(
	    swm, surface, swm->mouse_x, swm->mouse_y, &motion.x, &motion.y);
	(void)swm_protocol_send_event_nb(swm, surface->owner->peer,
	    SPROT_EVT_POINTER_MOTION, surface->id, 0, &motion, sizeof(motion));
}

static void
resize_motion(swm_state_t *swm)
{
	swm_surface_t *surface;
	int64_t dx, dy, width, height;
	uint32_t min_width, min_height, max_width, max_height;

	surface = swm->grab_surface;
	dx = (int64_t)swm->mouse_x - swm->resize_mouse_x;
	dy = (int64_t)swm->mouse_y - swm->resize_mouse_y;
	width = swm->resize_rect.w;
	height = swm->resize_rect.h;
	if (swm->resize_edges & 1u) {
		width -= dx;
	} else if (swm->resize_edges & 2u) {
		width += dx;
	}
	if (swm->resize_edges & 4u) {
		height -= dy;
	} else if (swm->resize_edges & 8u) {
		height += dy;
	}
	min_width = surface->window.min_width;
	min_height = surface->window.min_height;
	max_width = surface->window.max_width != 0 ? surface->window.max_width
						   : swm->display_w * 2u;
	max_height = surface->window.max_height != 0
	    ? surface->window.max_height
	    : swm->display_h * 2u;
	if (max_width > swm->display_w * 2u) {
		max_width = swm->display_w * 2u;
	}
	if (max_height > swm->display_h * 2u) {
		max_height = swm->display_h * 2u;
	}
	if (width < min_width) {
		width = min_width;
	} else if (width > max_width) {
		width = max_width;
	}
	if (height < min_height) {
		height = min_height;
	} else if (height > max_height) {
		height = max_height;
	}
	swm_damage_surface(swm, surface);
	if (swm->resize_edges & 1u) {
		surface->pos_x =
		    swm->resize_rect.x + swm->resize_rect.w - width;
	}
	if (swm->resize_edges & 4u) {
		surface->pos_y =
		    swm->resize_rect.y + swm->resize_rect.h - height;
	}
	surface->saved_width = (uint32_t)width;
	surface->saved_height = (uint32_t)height;
	swm_window_configure(swm, surface, (uint32_t)width, (uint32_t)height,
	    SPROT_SURFACE_STATE_FOCUSED);
	swm_protocol_shell_changed(swm);
}

static void
begin_move(swm_state_t *swm, swm_surface_t *surface)
{
	if (surface->maximized) {
		surface->maximized = 0;
		surface->pos_x =
		    swm->mouse_x - (int32_t)surface->saved_width / 2;
		surface->pos_y = swm->mouse_y + SWM_TITLEBAR_H / 2;
		send_configure_to(swm, surface, SPROT_SURFACE_STATE_FOCUSED);
	}
	swm->interaction = SWM_INTERACT_MOVE;
	swm->grab_surface = surface;
	swm->grab_offset_x = swm->mouse_x - surface->pos_x;
	swm->grab_offset_y = swm->mouse_y - surface->pos_y;
}

static void
cycle_window(swm_state_t *swm, int reverse)
{
	swm_surface_t *root, *surface, *best, *wrap;
	size_t i;

	root = swm_window_root(swm, swm_window_focused(swm));
	best = wrap = NULL;
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!swm_surface_role_is_window(surface->role) ||
		    surface->window.owner_id != 0 || !surface->committed ||
		    !surface->visible) {
			continue;
		}
		if (wrap == NULL ||
		    (reverse ? surface->id > wrap->id
			     : surface->id < wrap->id)) {
			wrap = surface;
		}
		if (root != NULL &&
		    (reverse ? surface->id >= root->id
			     : surface->id <= root->id)) {
			continue;
		}
		if (best == NULL ||
		    (reverse ? surface->id > best->id
			     : surface->id < best->id)) {
			best = surface;
		}
	}
	swm_window_activate(swm, best != NULL ? best : wrap);
}

void
swm_interaction_forward_input(
    swm_state_t *swm, const struct srapi_input_event *event)
{
	swm_surface_t *surface, *popup, *focused;
	enum swm_hit_region region;
	sprot_body_pointer_motion_t motion;
	sprot_body_pointer_axis_t axis;
	sprot_body_key_t key;
	int64_t dx, dy;
	uint32_t old_buttons, changed, button, state;
	uint32_t chrome_button;
	int32_t local_x, local_y;
	int32_t ex, ey, ew, eh;

	if (swm == NULL || event == NULL) {
		return;
	}
	if (event->type == SRAPI_INPUT_MOUSE &&
	    (event->flags & SRAPI_MOUSE_ABSOLUTE) != 0) {
		/* Position in this report must be applied before button hit tests. */
		swm->mouse_x = clamp_pointer(event->x, swm->display_w);
		swm->mouse_y = clamp_pointer(event->y, swm->display_h);
		swm->input_have_raw = 0;
	} else if (event->type == SRAPI_INPUT_MOUSE &&
	    (event->flags & SRAPI_MOUSE_MOVE) != 0) {
		if (swm->input_have_raw) {
			dx = (int64_t)event->x - swm->input_raw_x;
			dy = (int64_t)event->y - swm->input_raw_y;
		} else {
			dx = event->dx;
			dy = event->dy;
			swm->input_have_raw = 1;
		}
		swm->input_raw_x = event->x;
		swm->input_raw_y = event->y;
		swm->mouse_x =
		    clamp_pointer((int64_t)swm->mouse_x + dx, swm->display_w);
		swm->mouse_y =
		    clamp_pointer((int64_t)swm->mouse_y + dy, swm->display_h);
	}
	if (event->type == SRAPI_INPUT_MOUSE &&
	    (event->flags & SRAPI_INPUT_DROPPED) != 0) {
		swm_window_end_interaction(swm);
		swm->chrome_surface = NULL;
		swm->chrome_button = 0;
		if (swm->button_grab_surface != NULL &&
		    swm->button_grab_surface->owner != NULL &&
		    swm->mouse_buttons != 0) {
			for (button = SRAPI_MOUSE_LEFT;
			    button <= SRAPI_MOUSE_X2; button <<= 1) {
				if ((swm->mouse_buttons & button) != 0) {
					send_pointer_button(swm,
					    swm->button_grab_surface, button,
					    SPROT_BUTTON_STATE_RELEASED);
				}
			}
		}
		swm->mouse_buttons = 0;
		swm->mouse_left_down = 0;
		swm->button_grab_surface = NULL;
	}
	if (event->type == SRAPI_INPUT_MOUSE &&
	    (event->flags & SRAPI_MOUSE_BUTTON) != 0) {
		old_buttons = swm->mouse_buttons;
		changed = old_buttons ^ event->buttons;
		swm->mouse_buttons = event->buttons;
		swm->mouse_left_down = (event->buttons & SRAPI_MOUSE_LEFT) != 0;

		if ((event->buttons & SRAPI_MOUSE_LEFT) == 0) {
			if (swm->interaction != SWM_INTERACT_NONE) {
				if (swm->interaction == SWM_INTERACT_RESIZE &&
				    swm->grab_surface != NULL) {
					resize_motion(swm);
				}
				swm_window_end_interaction(swm);
				return;
			}
		}
		popup = swm_surface_topmost_popup(swm);
		region = hit_test(swm, swm->mouse_x, swm->mouse_y, &surface);
		if (swm->button_grab_surface == NULL &&
		    (changed & event->buttons) != 0 && popup != NULL &&
		    !swm_window_contains(swm, popup, surface)) {
			swm_damage_surface(swm, popup);
			popup->visible = 0;
			if (swm->keyboard_popup == popup) {
				swm->keyboard_popup = NULL;
			}
			send_close_to(swm, popup);
		}
		if (swm_window_blocked(swm, surface)) {
			swm_window_activate(swm, surface);
			return;
		}
		if (surface != NULL && swm->button_grab_surface == NULL &&
		    (changed & event->buttons) != 0) {
			focused = window_ancestor(swm, surface);
			if (focused != NULL &&
			    !swm_surface_role_is_desktop(focused->role)) {
				swm_surface_raise_tree(swm, focused);
			}
		}
		if ((changed & SRAPI_MOUSE_LEFT) != 0 &&
		    (event->buttons & SRAPI_MOUSE_LEFT) == 0 &&
		    swm->chrome_surface != NULL) {
			chrome_button = swm->chrome_surface == surface
			    ? swm->chrome_button
			    : 0;
			swm->chrome_surface = NULL;
			swm->chrome_button = 0;
			if (chrome_button == (uint32_t)region) {
				if (region == SWM_HIT_BTN_CLOSE) {
					send_close_to(swm, surface);
				} else if (region == SWM_HIT_BTN_MIN) {
					swm_window_minimize(swm, surface, 1);
				} else if (region == SWM_HIT_BTN_MAX) {
					toggle_maximize(swm, surface);
				}
			}
			return;
		}
		if ((changed & event->buttons & SRAPI_MOUSE_LEFT) != 0 &&
		    swm->button_grab_surface == NULL &&
		    (region == SWM_HIT_BTN_CLOSE || region == SWM_HIT_BTN_MIN ||
			region == SWM_HIT_BTN_MAX)) {
			swm->chrome_surface = surface;
			swm->chrome_button = (uint32_t)region;
			return;
		}
		if ((int)region >= SWM_HIT_RESIZE &&
		    swm->button_grab_surface == NULL &&
		    (changed & event->buttons & SRAPI_MOUSE_LEFT) != 0) {
			swm_surface_effective_rect(
			    swm, surface, &ex, &ey, &ew, &eh);
			swm->interaction = SWM_INTERACT_RESIZE;
			swm->grab_surface = surface;
			swm->resize_mouse_x = swm->mouse_x;
			swm->resize_mouse_y = swm->mouse_y;
			swm->resize_rect.x = ex;
			swm->resize_rect.y = ey;
			swm->resize_rect.w = ew;
			swm->resize_rect.h = eh;
			swm->resize_edges = (uint32_t)region & 15u;
			resize_motion(swm);
			return;
		}
		if (region == SWM_HIT_TITLEBAR &&
		    swm->button_grab_surface == NULL &&
		    (changed & event->buttons & SRAPI_MOUSE_LEFT) != 0 &&
		    surface != NULL &&
		    !swm_surface_role_is_child(surface->role) &&
		    !swm_surface_role_is_panel(surface->role)) {
			begin_move(swm, surface);
			return;
		}
		if (region == SWM_HIT_CONTENT && surface != NULL &&
		    swm->button_grab_surface == NULL &&
		    (event->mods & SRAPI_MOD_ALT) != 0 &&
		    (changed & event->buttons & SRAPI_MOUSE_LEFT) != 0) {
			focused = window_ancestor(swm, surface);
			if (focused != NULL &&
			    swm_surface_role_is_window(focused->role)) {
				begin_move(swm, focused);
				return;
			}
		}
		for (button = SRAPI_MOUSE_LEFT; button <= SRAPI_MOUSE_X2;
		    button <<= 1) {
			swm_surface_t *target_surface;

			if ((changed & button) == 0) {
				continue;
			}
			state = (event->buttons & button) != 0
			    ? SPROT_BUTTON_STATE_PRESSED
			    : SPROT_BUTTON_STATE_RELEASED;
			if (state == SPROT_BUTTON_STATE_PRESSED) {
				target_surface =
				    swm->button_grab_surface != NULL
				    ? swm->button_grab_surface
				    : (region == SWM_HIT_CONTENT ? surface
								 : NULL);
				if (target_surface != NULL) {
					swm->button_grab_surface =
					    target_surface;
				}
			} else {
				target_surface = swm->button_grab_surface;
			}
			if (target_surface != NULL) {
				send_pointer_position(swm, target_surface);
				send_pointer_button(
				    swm, target_surface, button, state);
			}
		}
		if (event->buttons == 0) {
			swm->button_grab_surface = NULL;
		}
	}
	if (event->type == SRAPI_INPUT_MOUSE &&
	    (event->flags & SRAPI_MOUSE_MOVE) != 0) {
		if (swm->interaction == SWM_INTERACT_RESIZE &&
		    swm->grab_surface != NULL) {
			resize_motion(swm);
			return;
		}
		if (swm->interaction == SWM_INTERACT_MOVE &&
		    swm->grab_surface != NULL) {
			swm->grab_surface->pos_x =
			    swm->mouse_x - swm->grab_offset_x;
			swm->grab_surface->pos_y =
			    swm->mouse_y - swm->grab_offset_y;
			swm_window_keep_reachable(swm, swm->grab_surface);
			swm_protocol_shell_changed(swm);
			return;
		}
		if (swm->button_grab_surface != NULL &&
		    swm->button_grab_surface->owner != NULL) {
			surface = swm->button_grab_surface;
			swm_surface_local_coords(swm, surface, swm->mouse_x,
			    swm->mouse_y, &local_x, &local_y);
			motion.x = local_x;
			motion.y = local_y;
			(void)swm_protocol_send_event_nb(swm,
			    surface->owner->peer, SPROT_EVT_POINTER_MOTION,
			    surface->id, 0, &motion, sizeof(motion));
			return;
		}
		region = hit_test(swm, swm->mouse_x, swm->mouse_y, &surface);
		if (swm_window_blocked(swm, surface)) {
			surface = NULL;
			region = SWM_HIT_NONE;
		}
		if (region == SWM_HIT_CONTENT && surface != NULL &&
		    surface->owner != NULL) {
			swm_surface_local_coords(swm, surface, swm->mouse_x,
			    swm->mouse_y, &local_x, &local_y);
			motion.x = local_x;
			motion.y = local_y;
			(void)swm_protocol_send_event_nb(swm,
			    surface->owner->peer, SPROT_EVT_POINTER_MOTION,
			    surface->id, 0, &motion, sizeof(motion));
		}
		if (surface != swm->hovered_surface) {
			if (swm->hovered_surface != NULL &&
			    swm->hovered_surface->owner != NULL) {
				(void)swm_protocol_send_event_nb(swm,
				    swm->hovered_surface->owner->peer,
				    SPROT_EVT_POINTER_LEAVE,
				    swm->hovered_surface->id, 0, NULL, 0);
			}
			swm->hovered_surface =
			    region == SWM_HIT_CONTENT ? surface : NULL;
			if (swm->hovered_surface != NULL &&
			    swm->hovered_surface->owner != NULL) {
				(void)swm_protocol_send_event_nb(swm,
				    swm->hovered_surface->owner->peer,
				    SPROT_EVT_POINTER_ENTER,
				    swm->hovered_surface->id, 0, &motion,
				    sizeof(motion));
			}
		}
		return;
	}
	if (event->type == SRAPI_INPUT_MOUSE &&
	    (event->flags & SRAPI_MOUSE_WHEEL) != 0) {
		if (swm->hovered_surface != NULL &&
		    swm->hovered_surface->owner != NULL) {
			axis.dx = event->dx;
			axis.dy = event->dz != 0 ? event->dz : event->dy;
			(void)swm_protocol_send_event_nb(swm,
			    swm->hovered_surface->owner->peer,
			    SPROT_EVT_POINTER_AXIS, swm->hovered_surface->id, 0,
			    &axis, sizeof(axis));
		}
		return;
	}
	if (event->type != SRAPI_INPUT_KEYBOARD) {
		return;
	}
	swm->modifiers = event->mods;
	if (swm_keyboard_event(swm, event)) {
		return;
	}
	focused = swm_window_keyboard(swm);
	if (focused != NULL && focused->shortcuts_inhibited) {
		goto forward_key;
	}
	if ((event->flags & SRAPI_KEY_PRESS) != 0 &&
	    event->key == SRAPI_KEY_ESCAPE &&
	    (event->mods & SRAPI_MOD_CTRL) != 0 &&
	    (event->mods & SRAPI_MOD_ALT) != 0) {
		swm->should_quit = 1;
		return;
	}
	if (event->key == SRAPI_KEY_LSUPER || event->key == SRAPI_KEY_RSUPER) {
		if (swm->shell_client != NULL) {
			key.scancode = event->key;
			key.state = (event->flags & SRAPI_KEY_PRESS) != 0
			    ? SPROT_KEY_STATE_PRESSED
			    : SPROT_KEY_STATE_RELEASED;
			key.modifiers = event->mods;
			(void)swm_protocol_send_event_nb(swm,
			    swm->shell_client->peer, SPROT_EVT_KEY,
			    swm->shell_surface != NULL ? swm->shell_surface->id
						       : 0,
			    0, &key, sizeof(key));
			return;
		}
	}
	if ((event->flags & SRAPI_KEY_PRESS) != 0) {
		if (event->key == SWM_KEY_TAB &&
		    (event->mods & SRAPI_MOD_ALT) != 0) {
			cycle_window(swm,
			    (event->mods &
				(SRAPI_MOD_LSHIFT | SRAPI_MOD_RSHIFT)) != 0);
			return;
		}
		focused = swm_window_keyboard(swm);
		if (event->key == SWM_KEY_F4 &&
		    (event->mods & SRAPI_MOD_ALT) != 0) {
			swm_window_close(swm, focused);
			return;
		}
		if (event->key == SRAPI_KEY_ESCAPE &&
		    swm->keyboard_popup != NULL) {
			send_close_to(swm, swm->keyboard_popup);
			swm->keyboard_popup = NULL;
			return;
		}
	}
	if ((event->flags & SRAPI_KEY_PRESS) != 0 &&
	    (event->key == SRAPI_KEY_F11 ||
		(event->key == SRAPI_KEY_ENTER &&
		    (event->mods & SRAPI_MOD_ALT) != 0))) {
		focused = swm_window_keyboard(swm);
		if (focused != NULL &&
		    swm_surface_role_is_window(focused->role)) {
			swm_surface_toggle_fullscreen(swm, focused);
			return;
		}
	}
forward_key:
	focused = swm_window_keyboard(swm);
	if (focused != NULL && focused->owner != NULL) {
		key.scancode = event->key;
		key.state = (event->flags &
		    (SRAPI_KEY_PRESS | SRAPI_KEY_REPEAT)) != 0
		    ? SPROT_KEY_STATE_PRESSED
		    : SPROT_KEY_STATE_RELEASED;
		key.modifiers = event->mods;
		(void)swm_protocol_send_event(swm, focused->owner->peer,
		    SPROT_EVT_KEY, focused->id, 0, &key, sizeof(key));
		swm_keyboard_text(swm, focused, event);
	}
}
