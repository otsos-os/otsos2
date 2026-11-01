/* !DEFINES!

$define %type rapi_drm_state_t as owned scanout buffers and pinned saved planes
$define %type rapi_display_t as normal rendering lease
$define %type rapi_emergency_t as allocation free EVR rendering lease

$define %func display_result as function with args int result
$define %func raw_result as function with args int result
$define %func raw_surface as function with args rapi_surface_t *out, const
	evr_surface_t *surface
$define %func raw_damage as procedure with args const rapi_damage_t *damage,
	evr_damage_t *out
$define %func display_saved_drop as procedure with args rapi_drm_state_t *state
$define %func display_snapshot as function with args rapi_drm_state_t *state
$define %func display_build as function with args rapi_display_t *display,
	rapi_drm_state_t *state
$define %func display_detach as function with args rapi_drm_state_t *state
$define %func display_buffer_drop as function with args rapi_drm_state_t *state
$define %func rapi_display_open as function with args rapi_display_t *display
$define %func rapi_display_refresh as function with args rapi_display_t *display
$define %func rapi_display_present as function with args rapi_display_t *display
$define %func display_restore as function with args rapi_drm_state_t *state
$define %func rapi_display_release as function with args rapi_display_t *display
$define %func rapi_emergency_begin as function with args rapi_emergency_t
	*emergency
$define %func rapi_emergency_end as function with args rapi_emergency_t
	*emergency

*/

/* !SPACE!

$space %internal display_result
$space %internal raw_result
$space %internal raw_surface
$space %internal raw_damage
$space %internal display_saved_drop
$space %internal display_snapshot
$space %internal display_build
$space %internal display_detach
$space %internal display_buffer_drop
$space %export rapi_display_open
$space %export rapi_display_refresh
$space %export rapi_display_present
$space %internal display_restore
$space %export rapi_display_release
$space %export rapi_emergency_begin
$space %export rapi_emergency_end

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

#include <drm/auth.h>
#include <drm/drm.h>
#include <drm/gem.h>
#include <drm/kms/atomic.h>
#include <drm/kms/crtc.h>
#include <drm/kms/framebuffer.h>
#include <drm/kms/plane.h>
#include <drm/kms/property.h>
#include <evr/evr.h>
#include <drm/rapi/rapi.h>
#include <mlibc/mlibc.h>

_Static_assert(sizeof(evr_lease_t) <= 96, "RAPI early lease storage");

typedef struct rapi_drm_state {
	u64 primary_props[DRM_KMS_MAX_PROPS];
	u64 cursor_props[DRM_KMS_MAX_PROPS];
	const drm_driver_t *driver, *saved_driver;
	drm_framebuffer_t *framebuffer, *saved_primary, *saved_cursor;
	u64 owner;
	drm_handle_t gem;
	drm_id_t primary, cursor, saved_primary_id, saved_cursor_id;
	u32 generation, saved_generation, restore, presented;
} rapi_drm_state_t;

static int
display_result(int result)
{
	switch (result) {
	case DRM_OK:
		return (RAPI_OK);
	case DRM_ERR_NOMEM:
		return (RAPI_ERR_NOMEM);
	case DRM_ERR_BUSY:
		return (RAPI_ERR_BUSY);
	case DRM_ERR_NODEV:
		return (RAPI_ERR_NODEV);
	case DRM_ERR_RANGE:
		return (RAPI_ERR_RANGE);
	default:
		return (RAPI_ERR_PRESENT);
	}
}

static int
raw_result(int result)
{
	switch (result) {
	case EVR_OK:
		return (RAPI_OK);
	case EVR_ERR_BUSY:
		return (RAPI_ERR_BUSY);
	case EVR_ERR_STALE:
		return (RAPI_ERR_STALE);
	case EVR_ERR_NOT_VISIBLE:
	case EVR_ERR_NODEV:
		return (RAPI_ERR_NODEV);
	case EVR_ERR_INVAL:
		return (RAPI_ERR_INVAL);
	default:
		return (RAPI_ERR_PRESENT);
	}
}

static int
raw_surface(rapi_surface_t *out, const evr_surface_t *surface)
{
	rapi_format_t format;
	int rc;

	rc = rapi_format_init(&format, surface->bpp, surface->red_mask,
		surface->green_mask, surface->blue_mask, 0);
	if (rc != RAPI_OK) {
		return (rc);
	}
	return (rapi_surface_init(out, surface->pixels, surface->size,
		surface->width, surface->height, surface->pitch, &format));
}

static void
raw_damage(const rapi_damage_t *damage, evr_damage_t *out)
{
	memset(out, 0, sizeof(*out));
	if (damage->valid) {
		out->x = (u32)damage->bounds.x;
		out->y = (u32)damage->bounds.y;
		out->width = damage->bounds.width;
		out->height = damage->bounds.height;
	}
}

static void
display_saved_drop(rapi_drm_state_t *state)
{
	drm_framebuffer_unref(state->saved_primary);
	drm_framebuffer_unref(state->saved_cursor);
	state->saved_primary = NULL;
	state->saved_cursor = NULL;
	state->restore = 0;
}

static int
display_snapshot(rapi_drm_state_t *state)
{
	drm_plane_t *primary, *cursor;

	primary = drm_plane_get_primary();
	cursor = drm_plane_get_cursor();
	if (primary == NULL || primary->id == DRM_ID_NONE) {
		return (RAPI_ERR_NODEV);
	}
	state->primary = primary->id;
	state->cursor = cursor != NULL ? cursor->id : DRM_ID_NONE;
	memcpy(state->primary_props, primary->props,
		sizeof(state->primary_props));
	if (primary->fb_id != DRM_ID_NONE) {
		state->saved_primary = drm_framebuffer_ref(primary->fb_id);
		if (state->saved_primary == NULL) {
			return (RAPI_ERR_STALE);
		}
	}
	state->saved_primary_id = primary->fb_id;
	state->saved_cursor_id = DRM_ID_NONE;
	if (cursor != NULL && cursor->id != DRM_ID_NONE) {
		memcpy(state->cursor_props, cursor->props,
			sizeof(state->cursor_props));
		state->saved_cursor_id = cursor->fb_id;
		if (cursor->fb_id != DRM_ID_NONE) {
			state->saved_cursor =
				drm_framebuffer_ref(cursor->fb_id);
			if (state->saved_cursor == NULL) {
				display_saved_drop(state);
				return (RAPI_ERR_STALE);
			}
		}
	}
	state->saved_driver = drm_driver_get_selected();
	state->saved_generation = drm_mode_generation();
	state->restore = 1;
	return (RAPI_OK);
}

static int
display_build(rapi_display_t *display, rapi_drm_state_t *state)
{
	evr_surface_t boot;
	rapi_format_t format;
	drm_gem_buffer_t *buffer;
	drm_id_t framebuffer;
	u32 width, height, pitch, generation;
	int rc;
	u8 bpp;

	if (!drm_is_ready() || !drm_display_is_visible()) {
		return (RAPI_ERR_NODEV);
	}
	generation = drm_mode_generation();
	width = drm_crtc_get_width();
	height = drm_crtc_get_height();
	bpp = drm_crtc_get_bpp();
	rc = rapi_format_default(&format, bpp, 0);
	if (rc != RAPI_OK || width == 0 || height == 0 || width > 0x7FFFFFFFU ||
		height > 0x7FFFFFFFU || (u64)width * (bpp / 8) > 0xFFFFFFFFU) {
		return (RAPI_ERR_RANGE);
	}
	state->driver = drm_driver_get_selected();
	if (state->driver == NULL) {
		return (RAPI_ERR_NODEV);
	}
	if ((state->driver->flags & DRM_DRIVER_F_BOOT_FB) != 0 &&
		evr_surface_info(&boot) == EVR_OK && boot.width == width &&
		boot.height == height && boot.bpp == bpp) {
		rc = rapi_format_init(&format, bpp, boot.red_mask,
			boot.green_mask, boot.blue_mask, 0);
		if (rc != RAPI_OK) {
			return (rc);
		}
	}
	pitch = width * (bpp / 8);
	state->gem = drm_gem_create((u64)pitch * height);
	if (state->gem == 0) {
		return (RAPI_ERR_NOMEM);
	}
	buffer = drm_gem_lookup(state->gem);
	if (buffer == NULL) {
		(void)drm_gem_close(state->gem);
		state->gem = 0;
		return (RAPI_ERR_STALE);
	}
	framebuffer =
		drm_framebuffer_create(state->gem, width, height, pitch, bpp);
	if (framebuffer == DRM_ID_NONE) {
		(void)drm_gem_close(state->gem);
		state->gem = 0;
		return (RAPI_ERR_NOMEM);
	}
	state->framebuffer = drm_framebuffer_ref(framebuffer);
	if (state->framebuffer == NULL) {
		(void)drm_framebuffer_destroy(framebuffer);
		(void)drm_gem_close(state->gem);
		state->gem = 0;
		return (RAPI_ERR_STALE);
	}
	rc = rapi_surface_init(&display->surface, buffer->data, buffer->size,
		width, height, pitch, &format);
	if (rc != RAPI_OK) {
		return (rc);
	}
	state->generation = generation;
	state->presented = 0;
	display->generation = generation;
	rapi_damage_reset(&display->damage);
	if (generation != drm_mode_generation() ||
		state->driver != drm_driver_get_selected()) {
		return (RAPI_ERR_STALE);
	}
	return (RAPI_OK);
}

static int
display_detach(rapi_drm_state_t *state)
{
	drm_kms_state_t kms;
	drm_id_t id;
	u32 i;
	int rc, changed;

	if (state->framebuffer == NULL ||
		state->framebuffer->id == DRM_ID_NONE) {
		return (RAPI_OK);
	}
	id = state->framebuffer->id;
	if (drm_framebuffer_get(id) != state->framebuffer) {
		return (RAPI_ERR_STALE);
	}
	rc = drm_kms_state_load_current(&kms);
	if (rc != DRM_OK) {
		return (display_result(rc));
	}
	changed = 0;
	for (i = 0; i < kms.plane_count; i++) {
		if ((drm_id_t)kms.plane_props[i][DRM_PROP_PLANE_FB_ID] == id) {
			kms.plane_props[i][DRM_PROP_PLANE_FB_ID] = DRM_ID_NONE;
			changed = 1;
		}
	}
	if (!changed) {
		return (RAPI_OK);
	}
	return (display_result(drm_kms_state_commit(&kms, 0)));
}

static int
display_buffer_drop(rapi_drm_state_t *state)
{
	drm_framebuffer_t *framebuffer;
	drm_id_t id;
	int rc;

	framebuffer = state->framebuffer;
	if (framebuffer != NULL) {
		id = framebuffer->id;
		drm_framebuffer_unref(framebuffer);
		state->framebuffer = NULL;
		if (id != DRM_ID_NONE &&
			drm_framebuffer_get(id) == framebuffer) {
			rc = drm_framebuffer_destroy(id);
			if (rc != DRM_OK) {
				state->framebuffer = drm_framebuffer_ref(id);
				return (display_result(rc));
			}
		}
	}
	if (state->gem != 0) {
		(void)drm_gem_close(state->gem);
		state->gem = 0;
	}
	return (RAPI_OK);
}

int
rapi_display_open(rapi_display_t *display)
{
	evr_lease_t lease;
	rapi_drm_state_t *state;
	u64 owner;
	int rc;

	if (display == NULL || display->backend != RAPI_BACKEND_NONE ||
		display->private != NULL) {
		return (RAPI_ERR_INVAL);
	}
	if (!drm_is_ready()) {
		rc = evr_acquire(&lease, 0);
		if (rc != EVR_OK) {
			return (raw_result(rc));
		}
		rc = raw_surface(&display->surface, &lease.surface);
		if (rc != RAPI_OK) {
			evr_release(&lease);
			return (rc);
		}
		memcpy(display->early_state, &lease, sizeof(lease));
		display->backend = RAPI_BACKEND_EVR;
		display->generation = 0;
		rapi_damage_reset(&display->damage);
		return (RAPI_OK);
	}
	owner = drm_auth_identity();
	rc = drm_auth_kernel_acquire(owner);
	if (rc != DRM_OK) {
		return (display_result(rc));
	}
	state = kmem_alloc(sizeof(*state));
	if (state == NULL) {
		(void)drm_auth_kernel_release(owner);
		return (RAPI_ERR_NOMEM);
	}
	memset(state, 0, sizeof(*state));
	state->owner = owner;
	rc = display_snapshot(state);
	if (rc == RAPI_OK) {
		rc = display_build(display, state);
	}
	if (rc != RAPI_OK) {
		(void)display_buffer_drop(state);
		display_saved_drop(state);
		(void)drm_auth_kernel_release(owner);
		kmem_free(state);
		memset(display, 0, sizeof(*display));
		return (rc);
	}
	display->private = state;
	display->backend = RAPI_BACKEND_DRM;
	evr_handoff();
	return (RAPI_OK);
}

int
rapi_display_refresh(rapi_display_t *display)
{
	evr_lease_t lease;
	rapi_drm_state_t *state;
	int rc;

	if (display == NULL || display->backend == RAPI_BACKEND_NONE) {
		return (RAPI_ERR_INVAL);
	}
	if (display->backend == RAPI_BACKEND_EVR) {
		if (!drm_is_ready()) {
			return (evr_is_active() ? RAPI_OK : RAPI_ERR_STALE);
		}
		memcpy(&lease, display->early_state, sizeof(lease));
		evr_release(&lease);
		memset(display, 0, sizeof(*display));
		rc = rapi_display_open(display);
		return (rc == RAPI_OK ? RAPI_CHANGED : rc);
	}
	state = display->private;
	if (state == NULL || !drm_auth_kernel_is_owner(state->owner)) {
		return (RAPI_ERR_STALE);
	}
	if (state->generation == drm_mode_generation() &&
		state->driver == drm_driver_get_selected() &&
		state->framebuffer != NULL &&
		drm_framebuffer_get(state->framebuffer->id) ==
			state->framebuffer) {
		return (RAPI_OK);
	}
	rc = display_detach(state);
	if (rc != RAPI_OK) {
		return (rc);
	}
	rc = display_buffer_drop(state);
	if (rc != RAPI_OK) {
		return (rc);
	}
	display_saved_drop(state);
	memset(&display->surface, 0, sizeof(display->surface));
	rapi_damage_reset(&display->damage);
	rc = display_snapshot(state);
	if (rc == RAPI_OK) {
		rc = display_build(display, state);
	}
	return (rc == RAPI_OK ? RAPI_CHANGED : rc);
}

int
rapi_display_present(rapi_display_t *display)
{
	drm_kms_state_t kms;
	evr_lease_t lease;
	evr_damage_t damage;
	rapi_drm_state_t *state;
	drm_plane_t *primary, *cursor;
	drm_crtc_t *crtc;
	u32 index;
	int rc;

	if (display == NULL || display->backend == RAPI_BACKEND_NONE) {
		return (RAPI_ERR_INVAL);
	}
	if (display->backend == RAPI_BACKEND_EVR) {
		memcpy(&lease, display->early_state, sizeof(lease));
		raw_damage(&display->damage, &damage);
		rc = raw_result(evr_present(&lease, &damage));
		if (rc == RAPI_OK) {
			rapi_damage_reset(&display->damage);
		}
		return (rc);
	}
	state = display->private;
	if (state == NULL || !drm_auth_kernel_is_owner(state->owner) ||
		state->generation != drm_mode_generation() ||
		state->driver != drm_driver_get_selected() ||
		state->framebuffer == NULL ||
		drm_framebuffer_get(state->framebuffer->id) !=
			state->framebuffer) {
		return (RAPI_ERR_STALE);
	}
	if (!drm_display_is_visible()) {
		return (RAPI_ERR_NODEV);
	}
	primary = drm_plane_get_primary();
	cursor = drm_plane_get_cursor();
	crtc = drm_crtc_get_primary();
	if (primary == NULL || crtc == NULL || primary->id != state->primary ||
		crtc->id == DRM_ID_NONE) {
		return (RAPI_ERR_STALE);
	}
	if (state->presented && !display->damage.valid &&
		primary->fb_id == state->framebuffer->id) {
		return (RAPI_OK);
	}
	rc = drm_kms_state_load_current(&kms);
	if (rc != DRM_OK) {
		return (display_result(rc));
	}
	index = primary->index;
	kms.plane_props[index][DRM_PROP_PLANE_FB_ID] = state->framebuffer->id;
	kms.plane_props[index][DRM_PROP_PLANE_CRTC_ID] = crtc->id;
	kms.plane_props[index][DRM_PROP_PLANE_SRC_X] = 0;
	kms.plane_props[index][DRM_PROP_PLANE_SRC_Y] = 0;
	kms.plane_props[index][DRM_PROP_PLANE_CRTC_X] = 0;
	kms.plane_props[index][DRM_PROP_PLANE_CRTC_Y] = 0;
	kms.plane_props[index][DRM_PROP_PLANE_SRC_W] = display->surface.width;
	kms.plane_props[index][DRM_PROP_PLANE_SRC_H] = display->surface.height;
	kms.plane_props[index][DRM_PROP_PLANE_CRTC_W] = display->surface.width;
	kms.plane_props[index][DRM_PROP_PLANE_CRTC_H] = display->surface.height;
	if (!state->presented || primary->fb_id != state->framebuffer->id) {
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_X] = 0;
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_Y] = 0;
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_W] =
			display->surface.width;
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_H] =
			display->surface.height;
	} else {
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_X] =
			(u32)display->damage.bounds.x;
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_Y] =
			(u32)display->damage.bounds.y;
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_W] =
			display->damage.bounds.width;
		kms.plane_props[index][DRM_PROP_PLANE_DIRTY_H] =
			display->damage.bounds.height;
	}
	if (cursor != NULL && cursor->id != DRM_ID_NONE) {
		kms.plane_props[cursor->index][DRM_PROP_PLANE_FB_ID] =
			DRM_ID_NONE;
	}
	rc = drm_kms_state_validate(&kms);
	if (rc == DRM_OK) {
		rc = drm_kms_state_commit(&kms, 0);
	}
	if (rc != DRM_OK) {
		return (display_result(rc));
	}
	state->presented = 1;
	rapi_damage_reset(&display->damage);
	return (RAPI_OK);
}

static int
display_restore(rapi_drm_state_t *state)
{
	drm_kms_state_t kms;
	drm_plane_t *primary, *cursor;
	drm_id_t id;
	int rc, valid, changed;

	if (!drm_is_ready()) {
		return (RAPI_ERR_NODEV);
	}
	primary = drm_plane_get_primary();
	cursor = drm_plane_get_cursor();
	rc = drm_kms_state_load_current(&kms);
	if (rc != DRM_OK) {
		return (display_result(rc));
	}
	valid = state->restore &&
		state->saved_generation == drm_mode_generation() &&
		state->saved_driver == drm_driver_get_selected();
	changed = 0;
	id = state->framebuffer != NULL ? state->framebuffer->id : DRM_ID_NONE;
	if (primary != NULL && id != DRM_ID_NONE && primary->fb_id == id &&
		drm_framebuffer_get(id) == state->framebuffer) {
		if (valid && primary->id == state->primary &&
			(state->saved_primary_id == DRM_ID_NONE ||
				drm_framebuffer_get(state->saved_primary_id) ==
					state->saved_primary)) {
			memcpy(kms.plane_props[primary->index],
				state->primary_props,
				sizeof(state->primary_props));
		} else {
			kms.plane_props[primary->index][DRM_PROP_PLANE_FB_ID] =
				DRM_ID_NONE;
		}
		changed = 1;
	}
	if (state->presented && valid && cursor != NULL &&
		cursor->id == state->cursor && cursor->fb_id == DRM_ID_NONE &&
		(state->saved_cursor_id == DRM_ID_NONE ||
			drm_framebuffer_get(state->saved_cursor_id) ==
				state->saved_cursor)) {
		memcpy(kms.plane_props[cursor->index], state->cursor_props,
			sizeof(state->cursor_props));
		changed = 1;
	}
	if (changed) {
		rc = drm_kms_state_validate(&kms);
		if (rc == DRM_OK) {
			rc = drm_kms_state_commit(&kms, 0);
		}
		if (rc != DRM_OK) {
			return (display_result(rc));
		}
	}
	/* Detach current bindings before releasing the GUI's references. */
	return (display_detach(state));
}

int
rapi_display_release(rapi_display_t *display)
{
	evr_lease_t lease;
	rapi_drm_state_t *state;
	int rc;

	if (display == NULL || display->backend == RAPI_BACKEND_NONE) {
		return (RAPI_ERR_INVAL);
	}
	if (display->backend == RAPI_BACKEND_EVR) {
		memcpy(&lease, display->early_state, sizeof(lease));
		evr_release(&lease);
		memset(display, 0, sizeof(*display));
		return (RAPI_OK);
	}
	state = display->private;
	if (state == NULL || !drm_auth_kernel_is_owner(state->owner)) {
		return (RAPI_ERR_STALE);
	}
	rc = display_restore(state);
	if (rc != RAPI_OK) {
		return (rc);
	}
	rc = display_buffer_drop(state);
	if (rc != RAPI_OK) {
		return (rc);
	}
	display_saved_drop(state);
	rc = drm_auth_kernel_release(state->owner);
	if (rc != DRM_OK) {
		return (display_result(rc));
	}
	kmem_free(state);
	memset(display, 0, sizeof(*display));
	return (RAPI_OK);
}

int
rapi_emergency_begin(rapi_emergency_t *emergency)
{
	evr_lease_t lease;
	int rc;

	if (emergency == NULL) {
		return (RAPI_ERR_INVAL);
	}
	memset(emergency, 0, sizeof(*emergency));
	rc = evr_acquire(&lease, EVR_ACQUIRE_EMERGENCY);
	if (rc != EVR_OK) {
		return (raw_result(rc));
	}
	rc = raw_surface(&emergency->surface, &lease.surface);
	if (rc != RAPI_OK) {
		return (rc);
	}
	emergency->backend = lease.backend;
	emergency->physical = lease.surface.physical;
	emergency->lease = lease.token;
	emergency->visible = lease.visible;
	return (RAPI_OK);
}

int
rapi_emergency_end(rapi_emergency_t *emergency)
{
	evr_lease_t lease;
	evr_damage_t damage;
	int rc;

	if (emergency == NULL || !emergency->visible) {
		return (RAPI_ERR_INVAL);
	}
	memset(&lease, 0, sizeof(lease));
	lease.surface.pixels = emergency->surface.pixels;
	lease.surface.size = emergency->surface.size;
	lease.surface.physical = emergency->physical;
	lease.surface.width = emergency->surface.width;
	lease.surface.height = emergency->surface.height;
	lease.surface.pitch = emergency->surface.pitch;
	lease.surface.bpp = emergency->surface.format.bpp;
	lease.surface.red_mask = emergency->surface.format.red_mask;
	lease.surface.green_mask = emergency->surface.format.green_mask;
	lease.surface.blue_mask = emergency->surface.format.blue_mask;
	lease.backend = emergency->backend;
	lease.token = emergency->lease;
	lease.emergency = 1;
	lease.visible = emergency->visible;
	raw_damage(&emergency->damage, &damage);
	rc = raw_result(evr_present(&lease, &damage));
	if (rc == RAPI_OK) {
		rapi_damage_reset(&emergency->damage);
	}
	return (rc);
}
