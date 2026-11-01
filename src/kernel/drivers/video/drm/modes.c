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

/* !DEFINES!

$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type drm_mode_t as one display timing
$define %type drm_connector_t as KMS connector with mode list
$define %type drm_driver_t as DRM driver vtable

$define %func drm_mode_pick_default as function with args drm_connector_t *conn
$define %func drm_mode_publish as procedure with args u32 width, u32 height
$define %func drm_mode_release_planes as procedure with args void
$define %func drm_modes_reset as procedure with args void
$define %func drm_modes_probe as function with args void
$define %func drm_mode_capable as function with args void
$define %func drm_mode_get_list as function with args drm_mode_t *modes, u32
	max_modes, u32 *count
$define %func drm_mode_current as function with args void
$define %func drm_mode_preferred as function with args void
$define %func drm_mode_set as function with args u32 width, u32 height
$define %func drm_mode_generation as function with args void
$define %func drm_config_init as procedure with args void
$define %func drm_config_update as function with args u32 flags

*/

/* !SPACE!

$space %internal drm_mode_pick_default
$space %internal drm_mode_publish
$space %internal drm_mode_release_planes
$space %export drm_modes_reset
$space %export drm_modes_probe
$space %export drm_mode_capable
$space %export drm_mode_get_list
$space %export drm_mode_current
$space %export drm_mode_preferred
$space %export drm_mode_set
$space %export drm_mode_generation
$space %export drm_config_init
$space %export drm_config_update

*/

#include <drm/drm.h>
#include <drm/kms/atomic.h>
#include <drm/kms/connector.h>
#include <drm/kms/crtc.h>
#include <drm/kms/plane.h>
#include <drm/kms/property.h>
#include <kernel/cm/cm.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

/*
 * When neither the driver nor a monitor states a preference, the system
 * adopts the largest mode that fits this bound.  It is a policy default for
 * displays without an EDID preferred timing, not a hardware limit: a driver
 * may report larger modes and userspace may select them.
 */
#define	DRM_MODE_AUTO_MAX_W	1920
#define	DRM_MODE_AUTO_MAX_H	1080

#define	DRM_MODE_MIN_W		320
#define	DRM_MODE_MIN_H		200

static u32		g_mode_generation;
static drm_mode_t	g_mode_current;

/*
 * Pick the mode an auto-resizing system should use: a preferred timing when
 * one was flagged (EDID detailed timing or driver preference), otherwise the
 * largest mode inside the auto bound, otherwise the largest mode overall.
 */
static int
drm_mode_pick_default(drm_connector_t *conn)
{
	u64	area, best_area, huge_area;
	u32	i;
	int	pref, best, huge;

	pref = -1;
	for (i = 0; i < conn->mode_count; i++) {
		if ((conn->modes[i].flags & DRM_MODE_F_PREFERRED) != 0) {
			return ((int)i);
		}
	}

	best = -1;
	huge = -1;
	best_area = 0;
	huge_area = 0;
	for (i = 0; i < conn->mode_count; i++) {
		area = (u64)conn->modes[i].width * (u64)conn->modes[i].height;
		if (area > huge_area) {
			huge_area = area;
			huge = (int)i;
		}
		if (conn->modes[i].width <= DRM_MODE_AUTO_MAX_W &&
			conn->modes[i].height <= DRM_MODE_AUTO_MAX_H &&
			area > best_area) {
			best_area = area;
			best = (int)i;
		}
	}
	pref = best >= 0 ? best : huge;
	return (pref);
}

static void
drm_mode_publish(u32 width, u32 height)
{
	memset(&g_mode_current, 0, sizeof(g_mode_current));
	g_mode_current.width = width;
	g_mode_current.height = height;
	g_mode_current.flags = DRM_MODE_F_CURRENT;
}

/*
 * A mode change invalidates every framebuffer bound to the display: a plane
 * framebuffer must match the CRTC mode.  Unbind the primary and cursor
 * planes so their owners can release them and bind framebuffers of the new
 * size; the driver has already re-armed the scanout with an empty buffer.
 */
static void
drm_mode_release_planes(void)
{
	drm_atomic_req_t	 reqs[2];
	drm_plane_t		*primary;
	drm_plane_t		*cursor;
	u32			 n;

	n = 0;
	primary = drm_plane_get_primary();
	if (primary != NULL &&
		primary->props[DRM_PROP_PLANE_FB_ID] != DRM_ID_NONE) {
		reqs[n].obj_id = primary->id;
		reqs[n].prop_id = DRM_PROP_PLANE_FB_ID;
		reqs[n].value = DRM_ID_NONE;
		n++;
	}
	cursor = drm_plane_get_cursor();
	if (cursor != NULL &&
		cursor->props[DRM_PROP_PLANE_FB_ID] != DRM_ID_NONE) {
		reqs[n].obj_id = cursor->id;
		reqs[n].prop_id = DRM_PROP_PLANE_FB_ID;
		reqs[n].value = DRM_ID_NONE;
		n++;
	}
	if (n > 0) {
		(void)drm_atomic_commit(reqs, n, 0);
	}
}

/*
 * Rebuild the primary connector's mode list from the active driver.  The
 * live CRTC geometry is always added so that "current" exists even for a
 * driver that reports no modes of its own (the firmware framebuffer).
 */
void
drm_modes_reset(void)
{
	drm_connector_t	*conn;

	conn = drm_connector_get_primary();
	if (conn != NULL) {
		drm_connector_clear_modes(conn);
	}
	memset(&g_mode_current, 0, sizeof(g_mode_current));
	(void)__atomic_add_fetch(&g_mode_generation, 1, __ATOMIC_RELEASE);
}

int
drm_modes_probe(void)
{
	drm_mode_t	 list[DRM_KMS_MAX_MODES];
	drm_mode_t	 current;
	const drm_driver_t	*drv;
	drm_connector_t	*conn;
	u32		 count, i, cur_w, cur_h;
	int		 pref;

	conn = drm_connector_get_primary();
	if (conn == NULL) {
		return (DRM_ERR_NODEV);
	}
	drv = drm_driver_get_selected();
	drm_connector_clear_modes(conn);

	count = 0;
	if (drv != NULL && drv->get_modes != NULL) {
		memset(list, 0, sizeof(list));
		if (drv->get_modes(list, DRM_KMS_MAX_MODES, &count) != DRM_OK) {
			count = 0;
		}
		if (count > DRM_KMS_MAX_MODES) {
			count = DRM_KMS_MAX_MODES;
		}
		for (i = 0; i < count; i++) {
			(void)drm_connector_add_mode(conn, &list[i]);
		}
	}

	cur_w = drm_crtc_get_width();
	cur_h = drm_crtc_get_height();
	if (cur_w >= DRM_MODE_MIN_W && cur_h >= DRM_MODE_MIN_H) {
		memset(&current, 0, sizeof(current));
		current.width = cur_w;
		current.height = cur_h;
		current.flags = DRM_MODE_F_CURRENT;
		(void)drm_connector_add_mode(conn, &current);
	}

	if (conn->mode_count == 0) {
		drivers_log("[DRM] no display modes available\n");
		return (DRM_ERR_NODEV);
	}

	pref = drm_mode_pick_default(conn);
	if (pref >= 0) {
		drm_connector_set_preferred(conn, (u32)pref);
	}
	drm_connector_set_current_mode(conn, cur_w, cur_h);
	drm_mode_publish(cur_w, cur_h);

	if (conn->preferred_mode < conn->mode_count) {
		drivers_log("[DRM] modes: %u reported, preferred %ux%u, "
			    "current %ux%u\n",
			conn->mode_count,
			conn->modes[conn->preferred_mode].width,
			conn->modes[conn->preferred_mode].height, cur_w, cur_h);
	} else {
		drivers_log("[DRM] modes: %u reported, no preference, "
			    "current %ux%u\n",
			conn->mode_count, cur_w, cur_h);
	}
	return (DRM_OK);
}

int
drm_mode_capable(void)
{
	const drm_driver_t	*drv;

	drv = drm_driver_get_selected();
	if (drv == NULL || drv->set_mode == NULL) {
		return (0);
	}
	return ((drv->flags & DRM_DRIVER_F_MODESET) != 0);
}

int
drm_mode_get_list(drm_mode_t *modes, u32 max_modes, u32 *count)
{
	drm_connector_t	*conn;
	u32		 limit, i;

	if (modes == NULL || count == NULL) {
		return (DRM_ERR_INVAL);
	}
	*count = 0;
	conn = drm_connector_get_primary();
	if (conn == NULL) {
		return (DRM_ERR_NODEV);
	}
	limit = conn->mode_count < max_modes ? conn->mode_count : max_modes;
	for (i = 0; i < limit; i++) {
		modes[i] = conn->modes[i];
	}
	*count = limit;
	return (DRM_OK);
}

const drm_mode_t *
drm_mode_current(void)
{
	return (&g_mode_current);
}

const drm_mode_t *
drm_mode_preferred(void)
{
	return (drm_connector_preferred(drm_connector_get_primary()));
}

int
drm_mode_set(u32 width, u32 height)
{
	const drm_driver_t	*drv;
	drm_connector_t	*conn;
	int rc, index;

	if (!drm_is_ready()) {
		return (DRM_ERR_NODEV);
	}
	if (width < DRM_MODE_MIN_W || height < DRM_MODE_MIN_H) {
		drivers_log("[DRM] mode %ux%u out of range\n", width, height);
		return (DRM_ERR_RANGE);
	}
	conn = drm_connector_get_primary();
	drv = drm_driver_get_selected();
	if (conn == NULL || drv == NULL) {
		return (DRM_ERR_NODEV);
	}

	index = drm_connector_find_mode(conn, width, height);
	if (index < 0) {
		drivers_log("[DRM] mode %ux%u is not in the supported "
			    "list\n",
			width, height);
		return (DRM_ERR_RANGE);
	}

	if (drm_crtc_get_width() == width && drm_crtc_get_height() == height) {
		drm_connector_set_current_mode(conn, width, height);
		drm_mode_publish(width, height);
		return (DRM_OK);
	}

	if (!drm_mode_capable()) {
		drivers_log("[DRM] driver '%s' cannot change the display "
			    "mode\n",
			drv->name ? drv->name : "?");
		return (DRM_ERR_NODEV);
	}

	rc = drv->set_mode(width, height);
	if (rc != DRM_OK) {
		drivers_log("[DRM] mode %ux%u rejected by the driver\n", width,
			height);
		return (rc);
	}

	drm_crtc_sync_mode_geometry(width, height);
	drm_mode_release_planes();
	drm_connector_set_current_mode(conn, width, height);
	drm_mode_publish(width, height);
	(void)__atomic_add_fetch(&g_mode_generation, 1, __ATOMIC_RELEASE);
	drivers_log("[DRM] mode switched to %ux%u\n", width, height);

	return (DRM_OK);
}

u32
drm_mode_generation(void)
{
	return (__atomic_load_n(&g_mode_generation, __ATOMIC_ACQUIRE));
}

void
drm_config_init(void)
{
	(void)cm_register_consumer(CM_CONSUMER_DRM, "drm", drm_config_update);
}

/*
 * Registry policy:
 *
 *   SYSTEM\Drm.Screen\AutoResize  bool  (default true)
 *   SYSTEM\Drm.Screen\Width       u32   fallback width
 *   SYSTEM\Drm.Screen\Height      u32   fallback height
 *
 * AutoResize selects the connector's preferred mode (EDID native timing, or
 * the system default when the monitor states none).  With AutoResize off
 * the configured width/height is used; an unsupported size leaves the
 * current mode alone rather than guessing.
 */
int
drm_config_update(u32 flags)
{
	const drm_mode_t	*mode;
	u32			 width, height;
	int			 auto_resize, rc;

	(void)flags;
	if (!drm_is_ready()) {
		return (0);
	}
	auto_resize =
		cm_get_bool_default(0, "SYSTEM", "Drm.Screen", "AutoResize", 1);
	if (auto_resize) {
		mode = drm_mode_preferred();
		if (mode == NULL) {
			return (DRM_ERR_NODEV);
		}
		width = mode->width;
		height = mode->height;
	} else {
		width = cm_get_u32_default(0, "SYSTEM", "Drm.Screen", "Width",
			0);
		height = cm_get_u32_default(0, "SYSTEM", "Drm.Screen", "Height",
			0);
		if (width == 0 || height == 0) {
			drivers_log(
				"[DRM] Drm.Screen: AutoResize is off "
				"but Width/Height are unset, keeping %ux%u\n",
				drm_crtc_get_width(), drm_crtc_get_height());
			return (0);
		}
	}
	rc = drm_mode_set(width, height);
	return (rc);
}
