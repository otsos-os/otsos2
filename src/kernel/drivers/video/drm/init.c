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
#include <drm/fbdev.h>
#include <drm/init.h>
#include <evr/evr.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/multiboot.h>
#include <kernel/multiboot2.h>
#include <mlibc/mlibc.h>

static drm_fbdev_boot_t g_boot;
static int g_boot_ready;

const void *
drm_fbdev_get_boot_info(void)
{
	return (g_boot_ready ? &g_boot : NULL);
}

static const drm_driver_t *
boot_select_driver(const drm_fbdev_boot_t *boot, const char *preferred)
{
	const drm_driver_t *driver;

	if (preferred != NULL && preferred[0] != '\0') {
		return (drm_driver_select(boot, preferred));
	}
	driver = drm_driver_get_fbdev();
	if (driver != NULL &&
		(driver->probe == NULL || driver->probe(boot) == 0)) {
		return (driver);
	}
	return (drm_driver_select(boot, NULL));
}

static int
boot_init_common(const char *preferred)
{
	evr_surface_t surface;
	const drm_driver_t *driver;
	const drm_fbdev_boot_t *boot;

	/* Firmware discovery and channel masks come from the validated raw source. */
	boot = NULL;
	g_boot_ready = 0;
	if (evr_surface_info(&surface) == EVR_OK) {
		memset(&g_boot, 0, sizeof(g_boot));
		g_boot.hw_address = surface.physical;
		g_boot.pitch = surface.pitch;
		g_boot.width = surface.width;
		g_boot.height = surface.height;
		g_boot.bpp = surface.bpp;
		g_boot_ready = 1;
		boot = &g_boot;
	}
	driver = boot_select_driver(boot, preferred);
	if (driver == NULL) {
		return (DRM_ERR_NODEV);
	}
	return (drm_init(driver, boot));
}

int
drm_boot_init_mb2(multiboot2_info_t *info, const char *preferred)
{
	const newbus_bootinfo_t *boot;

	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->magic != MULTIBOOT2_BOOTLOADER_MAGIC ||
		boot->mb2 != info || info == NULL) {
		return (DRM_ERR_INVAL);
	}
	return (boot_init_common(preferred));
}

int
drm_boot_init_mb1(multiboot_info_t *info, const char *preferred)
{
	const newbus_bootinfo_t *boot;

	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->magic != MULTIBOOT_BOOTLOADER_MAGIC ||
		boot->mb1 != info || info == NULL) {
		return (DRM_ERR_INVAL);
	}
	return (boot_init_common(preferred));
}

static void
drm_boot_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "drm_boot", 0) == NULL) {
		device_add_child(parent, "drm_boot", 0);
	}
}

static int
drm_boot_probe(device_t device)
{
	const newbus_bootinfo_t *boot;

	(void)device;
	boot = newbus_get_bootinfo();
	if (boot == NULL) {
		return (-1);
	}
	return ((boot->magic == MULTIBOOT2_BOOTLOADER_MAGIC &&
			boot->mb2 != NULL) ||
				(boot->magic == MULTIBOOT_BOOTLOADER_MAGIC &&
					boot->mb1 != NULL)
			? 0
			: -1);
}

static int
drm_boot_attach(device_t device)
{
	const newbus_bootinfo_t *boot;

	(void)device;
	boot = newbus_get_bootinfo();
	if (boot == NULL) {
		return (-1);
	}
	if (boot->magic == MULTIBOOT2_BOOTLOADER_MAGIC) {
		return (drm_boot_init_mb2((multiboot2_info_t *)boot->mb2,
			NULL));
	}
	if (boot->magic == MULTIBOOT_BOOTLOADER_MAGIC) {
		return (drm_boot_init_mb1((multiboot_info_t *)boot->mb1, NULL));
	}
	return (-1);
}

static devclass_t drm_boot_devclass = {.name = "drm", .maxunit = 1};

static driver_t drm_boot_driver = {.name = "drm_boot",
	.identify = drm_boot_identify,
	.probe = drm_boot_probe,
	.attach = drm_boot_attach};

FIRMWARE_DRIVER_MODULE(drm_boot, drm_boot_driver, drm_boot_devclass,
	NEWBUS_PASS_DISPLAY, NEWBUS_ORDER_LATE);
