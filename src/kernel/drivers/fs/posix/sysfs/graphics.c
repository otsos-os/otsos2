/* !DEFINES!

$define %func sysfs_fb_show as function with args identity, attr, buffer, size
$define %func sysfs_connector_show as function with args identity, attr,
	buffer, size
$define %func sysfs_build_graphics as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_graphics
$space %internal sysfs_fb_show, sysfs_connector_show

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

#include <kernel/drivers/fs/posix/sysfs/internal.h>
#include <kernel/drivers/firmware/firmware.h>
#include <kernel/pci/pci.h>
#include <drm/fbdev.h>
#include <drm/kms/connector.h>
#include <kernel/api/errno.h>
#include <mm/kmem.h>

enum { FB_NAME, FB_BPP, FB_STRIDE, FB_VIRTUAL, FB_MODE, FB_PAN, FB_BLANK,
	FB_STATE, FB_DEV, FB_UEVENT, CONN_STATUS, CONN_ENABLED, CONN_MODES };

static int
sysfs_fb_show(u64 identity, u32 attr, char *buf, size_t size)
{
	drm_fbdev_info_t info;

	(void)identity;
	if (drm_fbdev_get_info(&info) != 0) {
		return (-API_ERR_NODEV);
	}
	switch (attr) {
	case FB_NAME:
		return (sysfs_format(buf, size, "otsos2-fb\n"));
	case FB_BPP:
		return (sysfs_format(buf, size, "%u\n", info.bpp));
	case FB_STRIDE:
		return (sysfs_format(buf, size, "%u\n", info.pitch));
	case FB_VIRTUAL:
		return (sysfs_format(buf, size, "%u,%u\n", info.width, info.height));
	case FB_MODE:
		return (sysfs_format(buf, size, "U:%ux%up-0\n", info.width, info.height));
	case FB_PAN:
		return (sysfs_format(buf, size, "%u,%u\n", info.xoffset, info.yoffset));
	case FB_BLANK:
		return (sysfs_format(buf, size, "%u\n", info.blank));
	case FB_STATE:
		return (sysfs_format(buf, size, "0\n"));
	case FB_DEV:
		return (sysfs_format(buf, size, "29:0\n"));
	case FB_UEVENT:
		return (sysfs_format(buf, size, "MAJOR=29\nMINOR=0\nDEVNAME=fb0\n"));
	default:
		return (-API_ERR_BAD_VALUE);
	}
}

static int
sysfs_connector_show(u64 identity, u32 attr, char *buf, size_t size)
{
	drm_connector_t *conn;
	const drm_mode_t *mode;
	size_t used;
	u32 i;
	int length;

	conn = drm_connector_get_primary();
	if (conn == NULL || (u64)conn != identity) {
		return (-API_ERR_NODEV);
	}
	if (attr == CONN_STATUS) {
		return (sysfs_format(buf, size, "%s\n",
		    conn->connected ? "connected" : "disconnected"));
	}
	if (attr == CONN_ENABLED) {
		return (sysfs_format(buf, size, "%s\n",
		    conn->crtc != NULL && conn->crtc->active ? "enabled" : "disabled"));
	}
	used = 0;
	for (i = 0; i < drm_connector_mode_count(conn); i++) {
		mode = drm_connector_mode(conn, i);
		if (mode == NULL) {
			continue;
		}
		length = sysfs_format(buf + used, size - used, "%ux%u\n",
		    mode->width, mode->height);
		if (length < 0) {
			return (length);
		}
		used += length;
	}
	return ((int)used);
}

#define FBATTR(name, id) { name, id, 0444, sysfs_fb_show, NULL }
static const sysfs_attribute_t fb_attributes[] = {
	FBATTR("name", FB_NAME), FBATTR("bits_per_pixel", FB_BPP),
	FBATTR("stride", FB_STRIDE), FBATTR("virtual_size", FB_VIRTUAL),
	FBATTR("mode", FB_MODE), FBATTR("modes", FB_MODE), FBATTR("pan", FB_PAN),
	FBATTR("blank", FB_BLANK), FBATTR("state", FB_STATE),
	FBATTR("dev", FB_DEV), FBATTR("uevent", FB_UEVENT)
};
#define CONNATTR(name, id) { name, id, 0444, sysfs_connector_show, NULL }
static const sysfs_attribute_t connector_attributes[] = {
	CONNATTR("status", CONN_STATUS), CONNATTR("enabled", CONN_ENABLED),
	CONNATTR("modes", CONN_MODES)
};

void
sysfs_build_graphics(sysfs_catalog_t *catalog)
{
	const fw_desc_t *fw;
	drm_connector_t *conn;
	pci_device_t *pci;
	const char *platform, *driver, *connector;
	char *storage, *path, *link, *owner;
	int i, physical;

	if (!drm_fbdev_is_ready() && !drm_is_ready()) {
		return;
	}
	storage = kmem_alloc(3 * VFS_PATH_MAX);
	if (storage == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	path = storage;
	link = path + VFS_PATH_MAX;
	owner = link + VFS_PATH_MAX;
	if (drm_fbdev_is_ready()) {
		fw = fw_desc();
		platform = fw != NULL && fw->origin == FW_ORIGIN_UEFI ?
		    "efi-framebuffer.0" : "vesa-framebuffer.0";
		driver = fw != NULL && fw->origin == FW_ORIGIN_UEFI ?
		    "efi-framebuffer" : "vesa-framebuffer";
		sysfs_format_path(catalog, owner, "/devices/platform/%s", platform);
		sysfs_directory(catalog, owner, 0);
		sysfs_directory(catalog, "/bus/platform/devices", 0);
		sysfs_format_path(catalog, link, "/bus/platform/devices/%s", platform);
		sysfs_symlink(catalog, link, owner);
		sysfs_format_path(catalog, link, "%s/subsystem", owner);
		sysfs_symlink(catalog, link, "/bus/platform");
		sysfs_format_path(catalog, path, "/bus/platform/drivers/%s", driver);
		sysfs_directory(catalog, path, 0);
		sysfs_format_path(catalog, link, "%s/driver", owner);
		sysfs_symlink(catalog, link, path);
		sysfs_format_path(catalog, path, "%s/graphics/fb0", owner);
		sysfs_directory(catalog, path, 0);
		sysfs_attributes(catalog, path, 0, fb_attributes, SYSFS_COUNT(fb_attributes));
		sysfs_directory(catalog, "/class/graphics", 0);
		sysfs_symlink(catalog, "/class/graphics/fb0", path);
		sysfs_symlink(catalog, "/dev/char/29:0", path);
		sysfs_format_path(catalog, link, "%s/device", path);
		sysfs_symlink(catalog, link, owner);
		sysfs_format_path(catalog, link, "%s/subsystem", path);
		sysfs_symlink(catalog, link, "/class/graphics");
	}
	conn = drm_is_ready() ? drm_connector_get_primary() : NULL;
	if (conn != NULL) {
		physical = 0;
		for (i = 0; i < pci_device_count(); i++) {
			pci = pci_get_device(i);
			if (pci->vendor_id == 0x1af4 && pci->device_id == 0x1050 &&
			    pci->nb_device != NULL && pci->nb_device->state == DS_ATTACHED) {
				physical = sysfs_hardware_path(pci->nb_device, owner,
				    VFS_PATH_MAX) >= 0;
				break;
			}
		}
		if (!physical) {
			sysfs_format_path(catalog, owner, "/devices/platform/simple-framebuffer.0");
			sysfs_directory(catalog, owner, 0);
		}
		sysfs_format_path(catalog, path, "%s/drm/card0", owner);
		sysfs_directory(catalog, path, 0);
		sysfs_directory(catalog, "/class/drm", 0);
		sysfs_symlink(catalog, "/class/drm/card0", path);
		sysfs_format_path(catalog, link, "%s/device", path);
		sysfs_symlink(catalog, link, owner);
		sysfs_format_path(catalog, link, "%s/subsystem", path);
		sysfs_symlink(catalog, link, "/class/drm");
		connector = physical ? "Virtual-1" : "Unknown-1";
		sysfs_format_path(catalog, link, "%s/card0-%s", path, connector);
		sysfs_directory(catalog, link, (u64)conn);
		sysfs_attributes(catalog, link, (u64)conn, connector_attributes,
		    SYSFS_COUNT(connector_attributes));
		sysfs_format_path(catalog, owner, "%s/subsystem", link);
		sysfs_symlink(catalog, owner, "/class/drm");
		sysfs_format_path(catalog, owner, "/class/drm/card0-%s", connector);
		sysfs_symlink(catalog, owner, link);
	}
	kmem_free(storage);
}

