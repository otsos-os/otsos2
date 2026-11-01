/* !DEFINES!

$define %func sysfs_topology as function with args void
$define %func sysfs_pci_for_device as function with args device
$define %func sysfs_hardware_path as function with args device, buffer, size
$define %func sysfs_pci_show as function with args identity, selector, buffer, size
$define %func sysfs_pci_config as function with args identity, buffer, count, offset
$define %func sysfs_pci_driver as function with args PCI device
$define %func sysfs_build_devices as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_topology, sysfs_hardware_path, sysfs_build_devices
$space %internal sysfs_pci_for_device, sysfs_pci_show, sysfs_pci_config
$space %internal sysfs_pci_driver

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
#include <kernel/pci/pci.h>
#include <kernel/drivers/disk/disk.h>
#include <kernel/drivers/firmware/firmware.h>
#include <kernel/drivers/USB/usb.h>
#include <kernel/net/net.h>
#include <kernel/smp/smp.h>
#include <mm/vm/vm_phys.h>
#include <kernel/api/errno.h>
#include <drm/fbdev.h>
#include <mm/kmem.h>

static pci_device_t *
sysfs_pci_for_device(device_t dev)
{
	pci_device_t *pci;
	int i;

	for (i = 0; i < pci_device_count(); i++) {
		pci = pci_get_device(i);
		if (pci != NULL && pci->nb_device == dev) {
			return (pci);
		}
	}
	return (NULL);
}

int
sysfs_hardware_path(device_t dev, char *buf, size_t size)
{
	pci_device_t *pci;

	while (dev != NULL) {
		pci = sysfs_pci_for_device(dev);
		if (pci != NULL) {
			return (sysfs_format(buf, size,
			    "/devices/pci0000:00/0000:%02x:%02x.%x",
			    pci->bus, pci->slot, pci->function));
		}
		dev = device_get_parent(dev);
	}
	return (-API_ERR_NOT_FOUND);
}

u64
sysfs_topology(void)
{
	net_iface_t *iface;
	disk_t *disk;
	device_t dev;
	vm_phys_seg_t segment;
	usb_controller_t *controller;
	u64 signature;
	int i;

	signature = 14695981039346656037ULL;
	for (i = 0; i < newbus_device_count_get(); i++) {
		dev = newbus_device_get(i);
		if (dev != NULL) {
			signature = signature * 1099511628211ULL ^
			    (u64)dev ^ (u64)dev->ivars ^ (u64)dev->driver ^
			    (u64)dev->state ^ (u64)dev->parent;
		}
	}
	for (i = 0; i < net_iface_count(); i++) {
		iface = net_iface_get(i);
		signature = signature * 1099511628211ULL ^
		    (u64)iface ^ (u64)iface->ndev ^ iface->id;
	}
	for (i = 0; i < disk_count(); i++) {
		disk = disk_get(i);
		signature = signature * 1099511628211ULL ^
		    (u64)disk ^ (u64)disk->parent ^ disk->flags ^ disk->id;
	}
	for (i = 0; i < SMP_MAX_CPUS; i++) {
		signature = signature * 1099511628211ULL ^
		    smp_cpu_map[i].present ^ (smp_cpu_map[i].online << 8);
	}
	for (i = 0; vm_phys_segment_get(i, &segment) == 0; i++) {
		signature = signature * 1099511628211ULL ^ segment.start ^ segment.end;
	}
	for (i = 0; i < (int)usb_controller_count(); i++) {
		u32 port;

		controller = usb_controller_get(i);
		signature = signature * 1099511628211ULL ^ (u64)controller ^ controller->id;
		for (port = 0; port < controller->port_count; port++) {
			signature = signature * 1099511628211ULL ^ (u64)controller->ports[port];
			if (controller->ports[port] != NULL) {
				signature ^= controller->ports[port]->id;
			}
		}
	}
	signature ^= (u64)fw_desc() ^ (u64)pci_device_count() ^
	    ((u64)drm_fbdev_is_ready() << 48) ^
	    ((u64)drm_mode_generation() << 16);
	return (signature);
}

enum {
	PCI_VENDOR_ID, PCI_DEVICE_ID, PCI_SUBVENDOR_ID, PCI_SUBDEVICE_ID,
	PCI_CLASS_ID, PCI_REVISION, PCI_IRQ, PCI_MODALIAS, PCI_UEVENT, PCI_RESOURCE
};

static int
sysfs_pci_show(u64 identity, u32 selector, char *buf, size_t size)
{
	pci_device_t *pci;
	resource_t *resource;
	u64 start, end, flags;
	size_t used;
	int i, j, length;
	u32 class;

	pci = NULL;
	for (i = 0; i < pci_device_count(); i++) {
		if ((u64)pci_get_device(i) == identity) {
			pci = pci_get_device(i);
			break;
		}
	}
	if (pci == NULL) {
		return (-API_ERR_NODEV);
	}
	class = (pci->class_code << 16) | (pci->subclass << 8) | pci->prog_if;
	switch (selector) {
	case PCI_VENDOR_ID:
		return (sysfs_format(buf, size, "0x%04x\n", pci->vendor_id));
	case PCI_DEVICE_ID:
		return (sysfs_format(buf, size, "0x%04x\n", pci->device_id));
	case PCI_SUBVENDOR_ID:
		return (sysfs_format(buf, size, "0x%04x\n", pci->subsystem_vendor_id));
	case PCI_SUBDEVICE_ID:
		return (sysfs_format(buf, size, "0x%04x\n", pci->subsystem_id));
	case PCI_CLASS_ID:
		return (sysfs_format(buf, size, "0x%06x\n", class));
	case PCI_REVISION:
		return (sysfs_format(buf, size, "0x%02x\n", pci->revision_id));
	case PCI_IRQ:
		return (sysfs_format(buf, size, "%u\n", pci->irq_line));
	case PCI_MODALIAS:
		return (sysfs_format(buf, size,
		    "pci:v%08Xd%08Xsv%08Xsd%08Xbc%02Xsc%02Xi%02X\n",
		    pci->vendor_id, pci->device_id, pci->subsystem_vendor_id,
		    pci->subsystem_id, pci->class_code, pci->subclass, pci->prog_if));
	case PCI_UEVENT:
		return (sysfs_format(buf, size,
		    "PCI_CLASS=%06X\nPCI_ID=%04X:%04X\nPCI_SUBSYS_ID=%04X:%04X\n"
		    "PCI_SLOT_NAME=0000:%02x:%02x.%x\n"
		    "MODALIAS=pci:v%08Xd%08Xsv%08Xsd%08Xbc%02Xsc%02Xi%02X\n",
		    class, pci->vendor_id, pci->device_id,
		    pci->subsystem_vendor_id, pci->subsystem_id,
		    pci->bus, pci->slot, pci->function,
		    pci->vendor_id, pci->device_id, pci->subsystem_vendor_id,
		    pci->subsystem_id, pci->class_code, pci->subclass, pci->prog_if));
	case PCI_RESOURCE:
		used = 0;
		for (i = 0; i < 7; i++) {
			start = end = flags = 0;
			if (pci->nb_device != NULL) {
				for (j = 0; j < pci->nb_device->resource_count; j++) {
					resource = &pci->nb_device->resources[j];
					if (resource->rid == i && resource->count != 0 &&
					    (resource->type == SYS_RES_MEMORY ||
					    resource->type == SYS_RES_IOPORT)) {
						start = resource->start;
						end = start + resource->count - 1;
						flags = resource->type == SYS_RES_MEMORY ?
						    0x200 : 0x100;
						break;
					}
				}
			}
			length = sysfs_format(buf + used, size - used,
			    "0x%016llx 0x%016llx 0x%016llx\n", start, end, flags);
			if (length < 0) {
				return (length);
			}
			used += length;
		}
		return ((int)used);
	default:
		return (-API_ERR_BAD_VALUE);
	}
}

static int
sysfs_pci_config(u64 identity, void *buf, u64 count, u64 offset)
{
	pci_device_t *pci;
	u8 *bytes;
	u64 i;
	int index;

	pci = NULL;
	for (index = 0; index < pci_device_count(); index++) {
		if ((u64)pci_get_device(index) == identity) {
			pci = pci_get_device(index);
			break;
		}
	}
	if (pci == NULL) {
		return (-API_ERR_NODEV);
	}
	if (offset >= 256) {
		return (0);
	}
	if (count > 256 - offset) {
		count = 256 - offset;
	}
	bytes = buf;
	for (i = 0; i < count; i++) {
		bytes[i] = pci_cfg_read8(pci->bus, pci->slot, pci->function, offset + i);
	}
	return ((int)count);
}

/* Linux binding names for the transports this kernel actually implements. */
static const char *
sysfs_pci_driver(pci_device_t *pci)
{
	device_t dev;

	dev = pci->nb_device;
	if (dev == NULL || dev->state != DS_ATTACHED) {
		return (NULL);
	}
	if (pci->vendor_id == 0x1af4) {
		return ("virtio-pci");
	}
	if (pci->class_code == 1 && pci->subclass == 8 && pci->prog_if == 2) {
		return ("nvme");
	}
	if (pci->class_code == 12 && pci->subclass == 3 && pci->prog_if == 0x30) {
		return ("xhci_hcd");
	}
	return (NULL);
}

#define ATTR(name, id) { name, id, 0444, sysfs_pci_show, NULL }
static const sysfs_attribute_t pci_attributes[] = {
	ATTR("vendor", PCI_VENDOR_ID), ATTR("device", PCI_DEVICE_ID),
	ATTR("subsystem_vendor", PCI_SUBVENDOR_ID),
	ATTR("subsystem_device", PCI_SUBDEVICE_ID), ATTR("class", PCI_CLASS_ID),
	ATTR("revision", PCI_REVISION), ATTR("irq", PCI_IRQ),
	ATTR("modalias", PCI_MODALIAS), ATTR("uevent", PCI_UEVENT),
	ATTR("resource", PCI_RESOURCE)
};

void
sysfs_build_devices(sysfs_catalog_t *catalog)
{
	pci_device_t *pci;
	const char *driver;
	char *storage, *path, *link, *target;
	int i;

	storage = kmem_alloc(3 * VFS_PATH_MAX);
	if (storage == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	path = storage;
	link = path + VFS_PATH_MAX;
	target = link + VFS_PATH_MAX;
	sysfs_directory(catalog, "/bus/pci/devices", 0);
	sysfs_directory(catalog, "/bus/pci/drivers", 0);
	if (pci_device_count() != 0) {
		sysfs_directory(catalog, "/devices/pci0000:00", 0);
	}
	for (i = 0; i < pci_device_count() && catalog->error == 0; i++) {
		pci = pci_get_device(i);
		if (pci == NULL) {
			continue;
		}
		sysfs_format_path(catalog, path,
		    "/devices/pci0000:00/0000:%02x:%02x.%x",
		    pci->bus, pci->slot, pci->function);
		sysfs_directory(catalog, path, (u64)pci);
		sysfs_attributes(catalog, path, (u64)pci, pci_attributes,
		    SYSFS_COUNT(pci_attributes));
		sysfs_format_path(catalog, link, "%s/config", path);
		sysfs_binary(catalog, link, (u64)pci, 256, 0400, sysfs_pci_config);
		sysfs_format_path(catalog, link,
		    "/bus/pci/devices/0000:%02x:%02x.%x",
		    pci->bus, pci->slot, pci->function);
		sysfs_symlink(catalog, link, path);
		sysfs_format_path(catalog, link, "%s/subsystem", path);
		sysfs_symlink(catalog, link, "/bus/pci");
		driver = sysfs_pci_driver(pci);
		if (driver != NULL) {
			sysfs_format_path(catalog, target, "/bus/pci/drivers/%s", driver);
			sysfs_directory(catalog, target, 0);
			sysfs_format_path(catalog, link, "%s/driver", path);
			sysfs_symlink(catalog, link, target);
			sysfs_format_path(catalog, link, "%s/0000:%02x:%02x.%x",
			    target, pci->bus, pci->slot, pci->function);
			sysfs_symlink(catalog, link, path);
		}
	}
	kmem_free(storage);
}

