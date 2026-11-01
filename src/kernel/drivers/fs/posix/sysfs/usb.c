/* !DEFINES!

$define %func sysfs_usb_device as function with args identity
$define %func sysfs_usb_show as function with args identity, attr, buffer, size
$define %func sysfs_usb_descriptors as function with args identity, buffer,
	count, offset
$define %func sysfs_usb_interface_show as function with args identity, attr,
	buffer, size
$define %func sysfs_usb_endpoint_show as function with args identity, attr,
	buffer, size
$define %func sysfs_build_usb as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_usb
$space %internal sysfs_usb_device, sysfs_usb_show, sysfs_usb_descriptors
$space %internal sysfs_usb_interface_show, sysfs_usb_endpoint_show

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
#include <kernel/drivers/USB/usb.h>
#include <kernel/api/errno.h>
#include <mm/kmem.h>

enum { USB_VENDOR, USB_PRODUCT, USB_REVISION, USB_VERSION, USB_CLASS,
	USB_SUBCLASS, USB_PROTOCOL, USB_PACKET_SIZE, USB_CONFIG_COUNT,
	USB_CONFIG, USB_IFACE_COUNT, USB_ATTRIBUTES, USB_POWER, USB_SPEED,
	USB_BUS, USB_DEVNUM, USB_MAXCHILD, USB_MANUFACTURER, USB_PRODUCT_NAME,
	USB_SERIAL, USB_UEVENT, USB_IF_NUMBER, USB_IF_ALT, USB_IF_CLASS,
	USB_IF_SUBCLASS, USB_IF_PROTOCOL, USB_IF_ENDPOINTS, USB_IF_ALIAS,
	USB_EP_ADDRESS, USB_EP_ATTR, USB_EP_PACKET, USB_EP_INTERVAL,
	USB_EP_TYPE, USB_EP_DIRECTION };

static usb_device_t *
sysfs_usb_device(u64 identity)
{
	usb_controller_t *controller;
	u32 i, port;

	for (i = 0; i < usb_controller_count(); i++) {
		controller = usb_controller_get(i);
		for (port = 0; port < controller->port_count; port++) {
			if (controller->ports[port] != NULL &&
			    controller->ports[port]->id == (identity >> 32)) {
				return (controller->ports[port]);
			}
		}
	}
	return (NULL);
}

static int
sysfs_usb_show(u64 identity, u32 attr, char *buf, size_t size)
{
	usb_device_t *dev;
	usb_controller_t *controller;
	char text[768];
	u32 i, value;
	int length;

	if (attr == USB_MAXCHILD || (attr == USB_BUS && identity <= 0xffffffffULL)) {
		for (i = 0; i < usb_controller_count(); i++) {
			controller = usb_controller_get(i);
			if (controller->id == identity) {
				return (sysfs_format(buf, size, "%u\n",
				    attr == USB_MAXCHILD ? controller->port_count : controller->id));
			}
		}
		return (-API_ERR_NODEV);
	}
	dev = sysfs_usb_device(identity);
	if (dev == NULL) {
		return (-API_ERR_NODEV);
	}
	value = 0;
	switch (attr) {
	case USB_VENDOR:
		return (sysfs_format(buf, size, "%04x\n", dev->vendor_id));
	case USB_PRODUCT:
		return (sysfs_format(buf, size, "%04x\n", dev->product_id));
	case USB_REVISION:
		return (sysfs_format(buf, size, "%04x\n",
		    dev->descriptor[12] | ((u16)dev->descriptor[13] << 8)));
	case USB_VERSION:
		return (sysfs_format(buf, size, "%2x.%02x\n",
		    dev->descriptor[3], dev->descriptor[2]));
	case USB_CLASS:
		value = dev->device_class;
		break;
	case USB_SUBCLASS:
		value = dev->device_subclass;
		break;
	case USB_PROTOCOL:
		value = dev->device_protocol;
		break;
	case USB_PACKET_SIZE:
		value = dev->descriptor[7];
		break;
	case USB_CONFIG_COUNT:
		value = dev->descriptor[17];
		break;
	case USB_CONFIG:
		return (sysfs_format(buf, size, "%u\n", dev->configuration));
	case USB_IFACE_COUNT:
		return (sysfs_format(buf, size, "%u\n", dev->interface_count));
	case USB_ATTRIBUTES:
		value = dev->config_descriptor[7];
		break;
	case USB_POWER:
		return (sysfs_format(buf, size, "%umA\n",
		    dev->config_descriptor[8] * (dev->speed >= USB_SPEED_SUPER ? 8 : 2)));
	case USB_SPEED:
		return (sysfs_format(buf, size, "%s\n", dev->speed == USB_SPEED_LOW ?
		    "1.5" : (dev->speed == USB_SPEED_FULL ? "12" :
		    (dev->speed == USB_SPEED_HIGH ? "480" : "5000"))));
	case USB_BUS:
		return (sysfs_format(buf, size, "%u\n", dev->controller->id));
	case USB_DEVNUM:
		return (sysfs_format(buf, size, "%u\n", dev->address));
	case USB_MANUFACTURER:
	case USB_PRODUCT_NAME:
	case USB_SERIAL:
		length = usb_device_string(dev,
		    dev->descriptor[attr == USB_MANUFACTURER ? 14 :
		    (attr == USB_PRODUCT_NAME ? 15 : 16)], text, sizeof(text));
		return (length < 0 ? -API_ERR_IO : sysfs_format(buf, size, "%s\n", text));
	case USB_UEVENT:
		return (sysfs_format(buf, size,
		    "DEVTYPE=usb_device\nPRODUCT=%x/%x/%x\nTYPE=%u/%u/%u\n"
		    "BUSNUM=%03u\nDEVNUM=%03u\n",
		    dev->vendor_id, dev->product_id,
		    dev->descriptor[12] | ((u16)dev->descriptor[13] << 8),
		    dev->device_class, dev->device_subclass, dev->device_protocol,
		    dev->controller->id, dev->address));
	default:
		return (-API_ERR_BAD_VALUE);
	}
	return (sysfs_format(buf, size, "%02x\n", value));
}

static int
sysfs_usb_descriptors(u64 identity, void *buf, u64 count, u64 offset)
{
	usb_device_t *dev;
	u8 *bytes;
	u64 length, i;

	dev = sysfs_usb_device(identity);
	if (dev == NULL) {
		return (-API_ERR_NODEV);
	}
	length = sizeof(dev->descriptor) + dev->config_length;
	if (offset >= length) {
		return (0);
	}
	if (count > length - offset) {
		count = length - offset;
	}
	bytes = buf;
	for (i = 0; i < count; i++) {
		bytes[i] = offset + i < sizeof(dev->descriptor) ?
		    dev->descriptor[offset + i] :
		    dev->config_descriptor[offset + i - sizeof(dev->descriptor)];
	}
	return ((int)count);
}

static int
sysfs_usb_interface_show(u64 identity, u32 attr, char *buf, size_t size)
{
	usb_device_t *dev;
	usb_interface_t *iface;
	u32 number, value;

	iface = NULL;
	dev = sysfs_usb_device(identity);
	if (dev != NULL) {
		for (number = 0; number < dev->interface_count; number++) {
			if (dev->interfaces[number].number + 1 == ((identity >> 16) & 0xffff)) {
				iface = &dev->interfaces[number];
				break;
			}
		}
	}
	if (iface == NULL) {
		return (-API_ERR_NODEV);
	}
	switch (attr) {
	case USB_IF_NUMBER:
		value = iface->number;
		break;
	case USB_IF_ALT:
		return (sysfs_format(buf, size, "%u\n", iface->alternate));
	case USB_IF_CLASS:
		value = iface->class_code;
		break;
	case USB_IF_SUBCLASS:
		value = iface->subclass;
		break;
	case USB_IF_PROTOCOL:
		value = iface->protocol;
		break;
	case USB_IF_ENDPOINTS:
		value = iface->endpoint_count;
		break;
	case USB_IF_ALIAS:
		return (sysfs_format(buf, size,
		    "usb:v%04Xp%04Xd%04Xdc%02Xdsc%02Xdp%02Xic%02Xisc%02Xip%02Xin%02X\n",
		    dev->vendor_id, dev->product_id,
		    dev->descriptor[12] | ((u16)dev->descriptor[13] << 8),
		    dev->device_class, dev->device_subclass, dev->device_protocol,
		    iface->class_code, iface->subclass, iface->protocol, iface->number));
	default:
		return (-API_ERR_BAD_VALUE);
	}
	return (sysfs_format(buf, size, "%02x\n", value));
}

static int
sysfs_usb_endpoint_show(u64 identity, u32 attr, char *buf, size_t size)
{
	usb_device_t *dev;
	usb_endpoint_t *endpoint;
	u32 iface, ep;

	endpoint = NULL;
	dev = sysfs_usb_device(identity);
	if (dev != NULL) {
		for (iface = 0; iface < dev->interface_count; iface++) {
			if (dev->interfaces[iface].number + 1 != ((identity >> 16) & 0xffff)) {
				continue;
			}
			for (ep = 0; ep < dev->interfaces[iface].endpoint_count; ep++) {
				if (dev->interfaces[iface].endpoints[ep].address + 1 ==
				    (identity & 0xffff)) {
					endpoint = &dev->interfaces[iface].endpoints[ep];
					break;
				}
			}
		}
	}
	if (endpoint == NULL) {
		return (-API_ERR_NODEV);
	}
	switch (attr) {
	case USB_EP_ADDRESS:
		return (sysfs_format(buf, size, "%02x\n", endpoint->address));
	case USB_EP_ATTR:
		return (sysfs_format(buf, size, "%02x\n", endpoint->attributes));
	case USB_EP_PACKET:
		return (sysfs_format(buf, size, "%04x\n", endpoint->max_packet_size));
	case USB_EP_INTERVAL:
		return (sysfs_format(buf, size, "%02x\n", endpoint->interval));
	case USB_EP_DIRECTION:
		return (sysfs_format(buf, size, "%s\n",
		    endpoint->address & 0x80 ? "in" : "out"));
	case USB_EP_TYPE:
		return (sysfs_format(buf, size, "%s\n",
		    (endpoint->attributes & 3) == 0 ? "Control" :
		    ((endpoint->attributes & 3) == 1 ? "Isochronous" :
		    ((endpoint->attributes & 3) == 2 ? "Bulk" : "Interrupt"))));
	default:
		return (-API_ERR_BAD_VALUE);
	}
}

#define ATTR(name, id) { name, id, 0444, sysfs_usb_show, NULL }
static const sysfs_attribute_t root_attributes[] = {
	ATTR("busnum", USB_BUS), ATTR("maxchild", USB_MAXCHILD)
};
static const sysfs_attribute_t device_attributes[] = {
	ATTR("idVendor", USB_VENDOR), ATTR("idProduct", USB_PRODUCT),
	ATTR("bcdDevice", USB_REVISION), ATTR("version", USB_VERSION),
	ATTR("bDeviceClass", USB_CLASS), ATTR("bDeviceSubClass", USB_SUBCLASS),
	ATTR("bDeviceProtocol", USB_PROTOCOL),
	ATTR("bMaxPacketSize0", USB_PACKET_SIZE),
	ATTR("bNumConfigurations", USB_CONFIG_COUNT),
	ATTR("bNumInterfaces", USB_IFACE_COUNT),
	ATTR("bConfigurationValue", USB_CONFIG), ATTR("bmAttributes", USB_ATTRIBUTES),
	ATTR("bMaxPower", USB_POWER), ATTR("speed", USB_SPEED),
	ATTR("busnum", USB_BUS), ATTR("devnum", USB_DEVNUM), ATTR("uevent", USB_UEVENT)
};
static const sysfs_attribute_t string_attributes[] = {
	ATTR("manufacturer", USB_MANUFACTURER), ATTR("product", USB_PRODUCT_NAME),
	ATTR("serial", USB_SERIAL)
};
#define IFATTR(name, id) { name, id, 0444, sysfs_usb_interface_show, NULL }
static const sysfs_attribute_t interface_attributes[] = {
	IFATTR("bInterfaceNumber", USB_IF_NUMBER),
	IFATTR("bAlternateSetting", USB_IF_ALT),
	IFATTR("bInterfaceClass", USB_IF_CLASS),
	IFATTR("bInterfaceSubClass", USB_IF_SUBCLASS),
	IFATTR("bInterfaceProtocol", USB_IF_PROTOCOL),
	IFATTR("bNumEndpoints", USB_IF_ENDPOINTS),
	IFATTR("modalias", USB_IF_ALIAS)
};
#define EPATTR(name, id) { name, id, 0444, sysfs_usb_endpoint_show, NULL }
static const sysfs_attribute_t endpoint_attributes[] = {
	EPATTR("bEndpointAddress", USB_EP_ADDRESS),
	EPATTR("bmAttributes", USB_EP_ATTR),
	EPATTR("wMaxPacketSize", USB_EP_PACKET), EPATTR("bInterval", USB_EP_INTERVAL),
	EPATTR("type", USB_EP_TYPE), EPATTR("direction", USB_EP_DIRECTION)
};

void
sysfs_build_usb(sysfs_catalog_t *catalog)
{
	usb_controller_t *controller;
	usb_device_t *dev;
	usb_interface_t *iface;
	usb_endpoint_t *endpoint;
	char *storage, *root, *path, *link, *ifpath;
	u64 device_key, interface_key;
	u32 i, port, number, ep, string;

	storage = kmem_alloc(4 * VFS_PATH_MAX);
	if (storage == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	root = storage;
	path = root + VFS_PATH_MAX;
	link = path + VFS_PATH_MAX;
	ifpath = link + VFS_PATH_MAX;
	sysfs_directory(catalog, "/bus/usb/devices", 0);
	sysfs_directory(catalog, "/bus/usb/drivers", 0);
	for (i = 0; i < usb_controller_count() && catalog->error == 0; i++) {
		controller = usb_controller_get(i);
		if (sysfs_hardware_path(controller->bus_device, root, VFS_PATH_MAX) < 0) {
			continue;
		}
		sysfs_format_path(catalog, path, "%s/usb%u", root, controller->id);
		strcpy(root, path);
		sysfs_directory(catalog, root, controller->id);
		sysfs_attributes(catalog, root, controller->id, root_attributes,
		    SYSFS_COUNT(root_attributes));
		sysfs_format_path(catalog, link, "/bus/usb/devices/usb%u", controller->id);
		sysfs_symlink(catalog, link, root);
		sysfs_format_path(catalog, link, "%s/subsystem", root);
		sysfs_symlink(catalog, link, "/bus/usb");
		for (port = 0; port < controller->port_count; port++) {
			dev = controller->ports[port];
			if (dev == NULL || dev->config_descriptor == NULL) {
				continue;
			}
			sysfs_format_path(catalog, path, "%s/%u-%u", root,
			    controller->id, dev->port);
			device_key = dev->id << 32;
			sysfs_directory(catalog, path, device_key);
			sysfs_attributes(catalog, path, device_key, device_attributes,
			    SYSFS_COUNT(device_attributes));
			for (string = 0; string < 3; string++) {
				if (dev->descriptor[14 + string] != 0) {
					sysfs_attributes(catalog, path, device_key,
					    &string_attributes[string], 1);
				}
			}
			sysfs_format_path(catalog, link, "%s/descriptors", path);
			sysfs_binary(catalog, link, device_key,
			    sizeof(dev->descriptor) + dev->config_length,
			    0444, sysfs_usb_descriptors);
			sysfs_format_path(catalog, link, "/bus/usb/devices/%u-%u",
			    controller->id, dev->port);
			sysfs_symlink(catalog, link, path);
			sysfs_format_path(catalog, link, "%s/subsystem", path);
			sysfs_symlink(catalog, link, "/bus/usb");
			for (number = 0; number < dev->interface_count; number++) {
				iface = &dev->interfaces[number];
				sysfs_format_path(catalog, ifpath, "%s/%u-%u:%u.%u",
				    path, controller->id, dev->port, dev->configuration, iface->number);
				interface_key = device_key | ((u64)(iface->number + 1) << 16);
				sysfs_directory(catalog, ifpath, interface_key);
				sysfs_attributes(catalog, ifpath, interface_key, interface_attributes,
				    SYSFS_COUNT(interface_attributes));
				sysfs_format_path(catalog, link, "/bus/usb/devices/%u-%u:%u.%u",
				    controller->id, dev->port, dev->configuration, iface->number);
				sysfs_symlink(catalog, link, ifpath);
				sysfs_format_path(catalog, link, "%s/subsystem", ifpath);
				sysfs_symlink(catalog, link, "/bus/usb");
				for (ep = 0; ep < iface->endpoint_count; ep++) {
					endpoint = &iface->endpoints[ep];
					sysfs_format_path(catalog, link, "%s/ep_%02x",
					    ifpath, endpoint->address);
					sysfs_directory(catalog, link, interface_key | (endpoint->address + 1));
					sysfs_attributes(catalog, link,
					    interface_key | (endpoint->address + 1), endpoint_attributes,
					    SYSFS_COUNT(endpoint_attributes));
				}
			}
		}
	}
	kmem_free(storage);
}

