/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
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

#include <drm/drm.h>
#include <drm/auth.h>
#include <drm/object.h>
#include <drm/init.h>
#include <drm/kms/atomic.h>
#include <drm/kms/connector.h>
#include <drm/kms/crtc.h>
#include <drm/kms/framebuffer.h>
#include <drm/kms/plane.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define DRM_REGISTERED_DRIVERS 8U

static const drm_driver_t *g_selected_driver;
static const drm_driver_t *g_known_drivers[DRM_REGISTERED_DRIVERS];
static const void *(*g_boot_info_provider)(void);
static u32 g_known_count;
static int g_ready;

int
drm_register_driver(const drm_driver_t *driver)
{
	u32 i;

	if (driver == NULL || driver->name == NULL || driver->init == NULL) {
		return (DRM_ERR_INVAL);
	}
	for (i = 0; i < g_known_count; i++) {
		if (g_known_drivers[i] == driver ||
			strcmp(g_known_drivers[i]->name, driver->name) == 0) {
			return (DRM_OK);
		}
	}
	if (g_known_count == DRM_REGISTERED_DRIVERS) {
		return (DRM_ERR_NOMEM);
	}
	g_known_drivers[g_known_count++] = driver;
	drivers_log("[DRM] registered driver '%s'\n", driver->name);
	return (DRM_OK);
}

int
drm_register_boot_info_provider(const void *(*provider)(void))
{
	if (provider == NULL) {
		return (DRM_ERR_INVAL);
	}
	g_boot_info_provider = provider;
	return (DRM_OK);
}

static const void *
drm_get_default_boot_info(void)
{
	return (g_boot_info_provider != NULL ? g_boot_info_provider() : NULL);
}

const drm_driver_t *
drm_driver_get_fbdev(void)
{
	u32 i;

	for (i = 0; i < g_known_count; i++) {
		if ((g_known_drivers[i]->flags & DRM_DRIVER_F_BOOT_FB) != 0) {
			return (g_known_drivers[i]);
		}
	}
	return (NULL);
}

u32
drm_driver_count(void)
{
	return (g_known_count);
}

const drm_driver_t *
drm_driver_get_by_index(u32 index)
{
	return (index < g_known_count ? g_known_drivers[index] : NULL);
}

int
drm_driver_get_selected_index(void)
{
	u32 i;

	for (i = 0; i < g_known_count; i++) {
		if (g_known_drivers[i] == g_selected_driver) {
			return ((int)i);
		}
	}
	return (-1);
}

u32
drm_driver_available_count(void)
{
	const drm_driver_t *driver;
	const void	*boot;
	u32		count, i;

	boot = drm_get_default_boot_info();
	count = 0;
	for (i = 0; i < g_known_count; i++) {
		driver = g_known_drivers[i];
		if (driver == g_selected_driver || driver->probe == NULL ||
			driver->probe(boot) == 0) {
			count++;
		}
	}
	return (count);
}

const drm_driver_t *
drm_driver_available_get(u32 index)
{
	const drm_driver_t *driver;
	const void	*boot;
	u32		count, i;

	boot = drm_get_default_boot_info();
	count = 0;
	for (i = 0; i < g_known_count; i++) {
		driver = g_known_drivers[i];
		if (driver != g_selected_driver && driver->probe != NULL &&
			driver->probe(boot) != 0) {
			continue;
		}
		if (count++ == index) {
			return (driver);
		}
	}
	return (NULL);
}

const drm_driver_t *
drm_driver_get_selected(void)
{
	return (g_selected_driver);
}

const char *
drm_driver_get_selected_name(void)
{
	return (g_selected_driver != NULL ? g_selected_driver->name : "none");
}

const drm_driver_t *
drm_driver_select(const void *boot, const char *preferred)
{
	const drm_driver_t *driver, *best;
	u32 i;

	best = NULL;
	for (i = 0; i < g_known_count; i++) {
		driver = g_known_drivers[i];
		if (preferred != NULL && preferred[0] != '\0' &&
			strcmp(driver->name, preferred) != 0) {
			continue;
		}
		if (driver->probe != NULL && driver->probe(boot) != 0) {
			continue;
		}
		if (best == NULL || driver->priority > best->priority) {
			best = driver;
		}
	}
	return (best);
}

int
drm_driver_switch_by_id(int id)
{
	const drm_driver_t *driver;
	const void *boot;

	if (id < 0 || (u32)id >= g_known_count) {
		return (DRM_ERR_NOENT);
	}
	driver = g_known_drivers[id];
	if (g_ready && driver == g_selected_driver) {
		return (DRM_OK);
	}
	boot = drm_get_default_boot_info();
	return (g_ready ? drm_reinit(driver, boot) : drm_init(driver, boot));
}

int
drm_is_ready(void)
{
	return (g_ready);
}

int
drm_display_is_visible(void)
{
	const drm_driver_t *driver;

	driver = g_selected_driver;
	return (g_ready && driver != NULL &&
		(driver->is_visible == NULL || driver->is_visible()));
}

const char *
drm_get_driver_name(void)
{
	return (drm_driver_get_selected_name());
}

int
drm_init(const drm_driver_t *driver, const void *boot)
{
	if (driver == NULL || driver->init == NULL) {
		return (DRM_ERR_INVAL);
	}
	if (g_ready) {
		return (DRM_ERR_BUSY);
	}
	if (driver->init(boot) != 0) {
		return (DRM_ERR_NODEV);
	}
	g_selected_driver = driver;
	drm_auth_init();
	(void)drm_kms_init();
	drm_modes_reset();
	g_ready = 1;
	(void)drm_modes_probe();
	drm_config_init();
	(void)drm_config_update(0);
	drivers_log("[DRM] ready, driver '%s'\n", driver->name);
	return (DRM_OK);
}

int
drm_reinit(const drm_driver_t *driver, const void *boot_info)
{
	const drm_driver_t *old_driver;
	const void *boot;

	if (driver == NULL || driver->init == NULL) {
		return (DRM_ERR_INVAL);
	}
	if (driver == g_selected_driver && g_ready) {
		return (DRM_OK);
	}
	old_driver = g_selected_driver;
	boot = boot_info != NULL ? boot_info : drm_get_default_boot_info();
	if (driver->init(boot) != 0) {
		return (DRM_ERR_NODEV);
	}
	g_ready = 0;
	drm_plane_reset_all();
	drm_crtc_reset_all();
	drm_connector_reset_all();
	drm_framebuffer_reset_all();
	drm_object_reset_all();
	if (old_driver != NULL && old_driver->shutdown != NULL) {
		old_driver->shutdown();
	}
	g_selected_driver = driver;
	/* Active kernel owner identities and retained FB pins survive replacement. */
	(void)drm_kms_init();
	drm_modes_reset();
	g_ready = 1;
	(void)drm_modes_probe();
	drm_config_init();
	(void)drm_config_update(0);
	drivers_log("[DRM] reinit complete, driver '%s'\n", driver->name);
	return (DRM_OK);
}
