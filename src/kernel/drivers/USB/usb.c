/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

$define %type usb_desc_header_t as packed USB descriptor header
$define %type usb_device_desc_t as packed USB device descriptor
$define %type usb_config_desc_t as packed USB configuration descriptor
$define %type usb_interface_desc_t as packed USB interface descriptor
$define %type usb_endpoint_desc_t as packed USB endpoint descriptor

$define %func usb_parse_configuration as function with args usb_device_t *, const u8 *, u16
$define %func usb_enumerate_port as function with args usb_controller_t *, u8, u8
$define %func usb_controller_init as function with args usb_controller_t *, ops, void *, device_t, u8
$define %func usb_controller_scan as procedure with args usb_controller_t *
$define %func usb_controller_fini as function with args usb_controller_t *
$define %func usb_control_transfer as function with args usb_device_t *, setup, void *, u16, u32
$define %func usb_bulk_transfer as function with args usb_device_t *, endpoint, void *, u32 *, u32
$define %func usb_cancel as function with args usb_device_t *, usb_endpoint_t *
$define %func usb_bulk_submit as function with args usb_device_t *, endpoint, void *, u32, callback, void *
$define %func usb_interrupt_submit as function with args usb_device_t *, endpoint, void *, u32, callback, void *
$define %func usb_set_interface as function with args usb_device_t *, u8, u8
$define %func usb_interface_get as function with args device_t
$define %func usb_controller_count as function with args void
$define %func usb_controller_get as function with args u32
$define %func usb_device_string as function with args usb_device_t *, u8,
	char *, u32
$define %func usb_log_printf as function with args const char *, ...
$define %func usb_log_flush as procedure with args void
$define %func usb_logflush_identify as procedure with args driver_t *, device_t
$define %func usb_logflush_attach as function with args device_t
$define %func usb_defer_reprobe as procedure with args void
$define %func usb_reprobe_task as procedure with args void *
$define %func usb_reprobe_init as function with args device_t
$define %func usb_log_flush_now as procedure with args void

$define %func usb_device_remove as function with args usb_controller_t *, usb_device_t *

*/

/* !SPACE!

$space %internal usb_parse_configuration, usb_enumerate_port
$space %export usb_controller_init, usb_controller_scan, usb_controller_fini
$space %export usb_control_transfer, usb_bulk_transfer, usb_interrupt_submit
$space %export usb_cancel, usb_bulk_submit
$space %export usb_set_interface
$space %export usb_interface_get
$space %export usb_controller_count, usb_controller_get, usb_device_string
$space %export usb_log_printf, usb_log_flush
$space %internal usb_logflush_identify, usb_logflush_attach
$space %internal usb_defer_reprobe, usb_reprobe_task, usb_reprobe_init
$space %internal usb_log_flush_now
$space %internal usb_device_remove

*/

#include <kernel/drivers/USB/usb.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/mm/kmem.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define	USB_LOG_PATH		"/log.txt"
#define	USB_LOG_SIZE		32768
#define	USB_PORT_RETRY_PASSES	100
#define	USB_PORT_FAIL_LIMIT	5

static char		usb_log_buf[USB_LOG_SIZE];
static u32		usb_log_len;
static volatile int	usb_reprobe_pending;
static volatile int	usb_log_dirty;
static void		*usb_reprobe_cookie;
static usb_controller_t *usb_controllers;
static u32 usb_next_controller_id = 1;
static u64 usb_next_device_id = 1;

u32
usb_controller_count(void)
{
	usb_controller_t *controller;
	u32 count;

	count = 0;
	for (controller = usb_controllers; controller != NULL;
	    controller = controller->next) {
		count++;
	}
	return (count);
}

usb_controller_t *
usb_controller_get(u32 index)
{
	usb_controller_t *controller;

	controller = usb_controllers;
	while (controller != NULL && index-- != 0) {
		controller = controller->next;
	}
	return (controller);
}

int
usb_device_string(usb_device_t *dev, u8 index, char *buf, u32 size)
{
	usb_setup_t setup;
	u8 descriptor[256];
	u32 position, output, codepoint, low, bytes;

	if (dev == NULL || index == 0 || buf == NULL || size == 0) {
		return (-1);
	}
	memset(&setup, 0, sizeof(setup));
	memset(descriptor, 0, sizeof(descriptor));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_STANDARD | USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_GET_DESCRIPTOR;
	setup.wValue = 3U << 8;
	setup.wLength = 4;
	if (usb_control_transfer(dev, &setup, descriptor, 4, 1000) != 0 ||
	    descriptor[0] < 4 || descriptor[1] != 3) {
		return (-1);
	}
	setup.wIndex = descriptor[2] | ((u16)descriptor[3] << 8);
	setup.wValue |= index;
	setup.wLength = 255;
	memset(descriptor, 0, sizeof(descriptor));
	if (usb_control_transfer(dev, &setup, descriptor, 255, 1000) != 0 ||
	    descriptor[0] < 2 || descriptor[1] != 3 || (descriptor[0] & 1)) {
		return (-1);
	}
	output = 0;
	for (position = 2; position + 1 < descriptor[0]; position += 2) {
		codepoint = descriptor[position] | ((u32)descriptor[position + 1] << 8);
		if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
			if (position + 3 >= descriptor[0]) {
				return (-1);
			}
			low = descriptor[position + 2] | ((u32)descriptor[position + 3] << 8);
			if (low < 0xdc00 || low > 0xdfff) {
				return (-1);
			}
			codepoint = 0x10000 + ((codepoint - 0xd800) << 10) + low - 0xdc00;
			position += 2;
		} else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
			return (-1);
		}
		bytes = codepoint < 0x80 ? 1 : (codepoint < 0x800 ? 2 :
		    (codepoint < 0x10000 ? 3 : 4));
		if (output + bytes >= size) {
			return (-1);
		}
		if (bytes == 1) {
			buf[output++] = codepoint;
		} else {
			buf[output++] = (bytes == 2 ? 0xc0 : (bytes == 3 ? 0xe0 : 0xf0)) |
			    (codepoint >> (6 * (bytes - 1)));
			while (--bytes != 0) {
				buf[output++] = 0x80 | ((codepoint >> (6 * (bytes - 1))) & 0x3f);
			}
		}
	}
	buf[output] = '\0';
	return ((int)output);
}

static void	usb_defer_reprobe(void);
static void	usb_reprobe_task(void *arg);
static int	usb_reprobe_init(device_t dev);
static void	usb_log_flush_now(void);

int
usb_log_printf(const char *fmt, ...)
{
	__builtin_va_list	args;
	char			line[256];
	int			n;

	__builtin_va_start(args, fmt);
	vsnprintf(line, sizeof(line), fmt, args);
	__builtin_va_end(args);
	printk("%s", line);
	n = (int)strlen(line);
	if (n > 0 && usb_log_len + (u32)n < USB_LOG_SIZE) {
		memcpy(usb_log_buf + usb_log_len, line, (u32)n);
		usb_log_len += (u32)n;
	}
	return (0);
}

void
usb_log_flush(void)
{
	if (usb_log_len == 0) {
		return;
	}

	__atomic_store_n(&usb_log_dirty, 1, __ATOMIC_RELEASE);
}

static void
usb_log_flush_now(void)
{
	if (usb_log_len == 0) {
		return;
	}
	(void)vfs_write_file(USB_LOG_PATH, (const u8 *)usb_log_buf,
	    usb_log_len);
}

typedef struct {
	u8	length;
	u8	type;
} __attribute__((packed)) usb_desc_header_t;

typedef struct {
	u8	length;
	u8	type;
	u16	bcd_usb;
	u8	device_class;
	u8	device_subclass;
	u8	device_protocol;
	u8	max_packet_size0;
	u16	vendor_id;
	u16	product_id;
	u16	bcd_device;
	u8	manufacturer;
	u8	product;
	u8	serial;
	u8	configuration_count;
} __attribute__((packed)) usb_device_desc_t;

typedef struct {
	u8	length;
	u8	type;
	u16	total_length;
	u8	interface_count;
	u8	configuration_value;
	u8	configuration;
	u8	attributes;
	u8	max_power;
} __attribute__((packed)) usb_config_desc_t;

typedef struct {
	u8	length;
	u8	type;
	u8	interface_number;
	u8	alternate_setting;
	u8	endpoint_count;
	u8	interface_class;
	u8	interface_subclass;
	u8	interface_protocol;
	u8	interface;
} __attribute__((packed)) usb_interface_desc_t;

typedef struct {
	u8	length;
	u8	type;
	u8	endpoint_address;
	u8	attributes;
	u16	max_packet_size;
	u8	interval;
} __attribute__((packed)) usb_endpoint_desc_t;

static int
usb_parse_configuration(usb_device_t *dev, const u8 *buffer, u16 length)
{
	const usb_desc_header_t	*header;
	const usb_interface_desc_t	*interface;
	const usb_endpoint_desc_t	*endpoint;
	usb_interface_t		*current;
	u16				offset;

	if (dev == NULL || buffer == NULL || length < sizeof(usb_config_desc_t)) {
		return (-1);
	}
	dev->interface_count = 0;
	current = NULL;
	for (offset = 0; offset + sizeof(*header) <= length;) {
		header = (const usb_desc_header_t *)(buffer + offset);
		if (header->length < sizeof(*header) ||
		    header->length > length - offset) {
			return (-1);
		}
		if (header->type == USB_DESC_INTERFACE &&
		    header->length >= sizeof(*interface) &&
		    dev->interface_count < USB_MAX_INTERFACES) {
			interface = (const usb_interface_desc_t *)header;
			current = &dev->interfaces[dev->interface_count++];
			memset(current, 0, sizeof(*current));
			current->number = interface->interface_number;
			current->alternate = interface->alternate_setting;
			current->class_code = interface->interface_class;
			current->subclass = interface->interface_subclass;
			current->protocol = interface->interface_protocol;
			current->device = dev;
		} else if (header->type == USB_DESC_ENDPOINT && current != NULL &&
		    header->length >= sizeof(*endpoint) &&
		    current->endpoint_count < USB_MAX_ENDPOINTS) {
			endpoint = (const usb_endpoint_desc_t *)header;
			current->endpoints[current->endpoint_count].address =
			    endpoint->endpoint_address;
			current->endpoints[current->endpoint_count].attributes =
			    endpoint->attributes;
			current->endpoints[current->endpoint_count].max_packet_size =
			    endpoint->max_packet_size;
			current->endpoints[current->endpoint_count].interval =
			    endpoint->interval;
			current->endpoint_count++;
		}
		offset += header->length;
	}
	return (dev->interface_count == 0 ? -1 : 0);
}

static int
usb_bus_attach(device_t dev)
{
	(void)dev;
	return (0);
}

static devclass_t usb_bus_devclass = {
	.name		= "usb",
	.maxunit	= USB_MAX_DEVICES,
};

static driver_t usb_bus_driver = {
	.name		= "usb",
	.identify	= NULL,
	.probe		= NULL,
	.attach		= usb_bus_attach,
};

static driver_t usb_bus_ehci_driver = {
	.name		= "usb",
	.identify	= NULL,
	.probe		= NULL,
	.attach		= usb_bus_attach,
};

static driver_t usb_bus_ohci_driver = {
	.name		= "usb",
	.identify	= NULL,
	.probe		= NULL,
	.attach		= usb_bus_attach,
};

DRIVER_MODULE(usb_bus, xhci, usb_bus_driver, usb_bus_devclass,
    NEWBUS_PASS_STORAGE, NEWBUS_ORDER_MIDDLE);

DRIVER_MODULE(usb_bus_ehci, ehci, usb_bus_ehci_driver, usb_bus_devclass,
    NEWBUS_PASS_STORAGE, NEWBUS_ORDER_MIDDLE);

DRIVER_MODULE(usb_bus_ohci, ohci, usb_bus_ohci_driver, usb_bus_devclass,
	NEWBUS_PASS_STORAGE, NEWBUS_ORDER_MIDDLE);

static int
usb_ivars_belongs(device_t child, usb_device_t *dev)
{
	void	*ivars;
	u64	p, start, end;

	if (child == NULL || dev == NULL) {
		return (0);
	}
	ivars = device_get_ivars(child);
	if (ivars == NULL) {
		return (0);
	}
	p = (u64)ivars;
	start = (u64)dev->interfaces;
	end = start + sizeof(dev->interfaces);
	return (p >= start && p < end);
}

static int
usb_enumerate_port(usb_controller_t *controller, u8 port, u8 speed)
{
	usb_config_desc_t	config;
	usb_device_desc_t	device_desc;
	usb_device_t		*dev;
	usb_setup_t		setup;
	u8				*config_data;
	u16				total_length;
	device_t			child;
	int				index;

	dev = kmem_calloc(1, sizeof(*dev));
	if (dev == NULL) {
		return (-1);
	}
	dev->controller = controller;
	dev->port = port;
	dev->speed = speed;
	dev->max_packet_size0 = 8;
	if (controller->ops->address_device(controller->priv, dev) != 0) {
		kmem_free(dev);
		return (-1);
	}
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_GET_DESCRIPTOR;
	setup.wValue = USB_DESC_DEVICE << 8;
	setup.wLength = 8;
	if (usb_control_transfer(dev, &setup, &device_desc,
	    8, 1000) != 0) {
		usb_log_printf("usb: port %u: get device descriptor failed\n",
		    port);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	if (device_desc.length < 8 || device_desc.type != USB_DESC_DEVICE) {
		usb_log_printf("usb: port %u: bad short device descriptor "
		    "len=%u type=%u\n", port, device_desc.length,
		    device_desc.type);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: dev8=%02x %02x %04x %02x %02x %02x "
	    "%02x\n", port, device_desc.length, device_desc.type,
	    device_desc.bcd_usb, device_desc.device_class,
	    device_desc.device_subclass, device_desc.device_protocol,
	    device_desc.max_packet_size0);
	if (dev->speed >= USB_SPEED_SUPER) {
		if (device_desc.max_packet_size0 > 11) {
			usb_log_printf("usb: port %u: bad super-speed ep0 "
			    "size %u\n", port, device_desc.max_packet_size0);
			(void)controller->ops->remove_device(controller->priv, dev);
			kmem_free(dev);
			return (-1);
		}
		dev->max_packet_size0 = 1U << device_desc.max_packet_size0;
	} else {
		dev->max_packet_size0 = device_desc.max_packet_size0;
	}
	if (dev->max_packet_size0 != 8 && dev->max_packet_size0 != 16 &&
	    dev->max_packet_size0 != 32 && dev->max_packet_size0 != 64) {
		usb_log_printf("usb: port %u: bad ep0 max packet size %u\n",
		    port, dev->max_packet_size0);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	if (controller->ops->update_ep0(controller->priv, dev) != 0) {
		usb_log_printf("usb: port %u: update ep0 failed\n", port);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: ep0 max=%u\n", port,
	    dev->max_packet_size0);
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_GET_DESCRIPTOR;
	setup.wValue = USB_DESC_DEVICE << 8;
	setup.wLength = sizeof(device_desc);
	if (usb_control_transfer(dev, &setup, &device_desc,
	    sizeof(device_desc), 1000) != 0) {
		usb_log_printf("usb: port %u: get full device descriptor "
		    "failed\n", port);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	if (device_desc.length != sizeof(usb_device_desc_t) ||
	    device_desc.type != USB_DESC_DEVICE) {
		usb_log_printf("usb: port %u: bad device descriptor "
		    "len=%u type=%u\n", port, device_desc.length,
		    device_desc.type);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: dev=%02x %02x %04x %02x %02x %02x "
	    "%02x %04x:%04x %04x\n", port, device_desc.length,
	    device_desc.type, device_desc.bcd_usb, device_desc.device_class,
	    device_desc.device_subclass, device_desc.device_protocol,
	    device_desc.max_packet_size0, device_desc.vendor_id,
	    device_desc.product_id, device_desc.bcd_device);
	dev->id = usb_next_device_id++;
	dev->vendor_id = device_desc.vendor_id;
	dev->product_id = device_desc.product_id;
	dev->device_class = device_desc.device_class;
	dev->device_subclass = device_desc.device_subclass;
	dev->device_protocol = device_desc.device_protocol;
	memcpy(dev->descriptor, &device_desc, sizeof(device_desc));
	memset(&config, 0, sizeof(config));
	setup.wValue = USB_DESC_CONFIGURATION << 8;
	setup.wLength = sizeof(config);
	if (usb_control_transfer(dev, &setup, &config, sizeof(config),
	    1000) != 0 || config.length != sizeof(usb_config_desc_t) ||
	    config.type != USB_DESC_CONFIGURATION ||
	    config.total_length < sizeof(config) ||
	    config.total_length > USB_MAX_CONFIG_SIZE) {
		usb_log_printf("usb: port %u: get config header failed "
		    "(total=%u)\n", port, config.total_length);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: cfg=%02x %02x %04x %02x %02x %02x "
	    "%02x\n", port, config.length, config.type, config.total_length,
	    config.interface_count, config.configuration_value,
	    config.configuration, config.attributes);
	total_length = config.total_length;
	config_data = kmem_alloc(total_length);
	if (config_data == NULL) {
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	setup.wLength = total_length;
	if (usb_control_transfer(dev, &setup, config_data, total_length,
	    1000) != 0 || usb_parse_configuration(dev, config_data,
	    total_length) != 0) {
		usb_log_printf("usb: port %u: get/parse configuration "
		    "failed\n", port);
		kmem_free(config_data);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: dev %04x:%04x speed=%u\n", port,
	    dev->vendor_id, dev->product_id, dev->speed);
	for (index = 0; index < dev->interface_count; index++) {
		usb_log_printf("usb:   iface %u alt %u class %02x/%02x/%02x "
		    "eps %u\n",
		    dev->interfaces[index].number,
		    dev->interfaces[index].alternate,
		    dev->interfaces[index].class_code,
		    dev->interfaces[index].subclass,
		    dev->interfaces[index].protocol,
		    dev->interfaces[index].endpoint_count);
	}
	dev->configuration = config.configuration_value;
	setup.bmRequestType = USB_DIR_OUT | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_SET_CONFIGURATION;
	setup.wValue = dev->configuration;
	setup.wLength = 0;
	if (usb_control_transfer(dev, &setup, NULL, 0, 1000) != 0) {
		usb_log_printf("usb: port %u: set configuration failed\n",
		    port);
		kmem_free(config_data);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: set config %u ok\n", port,
	    dev->configuration);
	if (controller->ops->configure_device(controller->priv, dev) != 0) {
		usb_log_printf("usb: port %u: configure endpoints failed\n",
		    port);
		kmem_free(config_data);
		(void)controller->ops->remove_device(controller->priv, dev);
		kmem_free(dev);
		return (-1);
	}
	usb_log_printf("usb: port %u: configure ok\n", port);
	for (index = 0; index < dev->interface_count; index++) {
		child = device_add_child(controller->bus_device, "usbif", -1);
		if (child != NULL) {
			device_set_ivars(child, &dev->interfaces[index]);
		}
	}
	controller->ports[port - 1] = dev;
	dev->config_descriptor = config_data;
	dev->config_length = total_length;
	usb_defer_reprobe();
	return (0);
}

int
usb_controller_init(usb_controller_t *controller,
    const usb_controller_ops_t *ops, void *priv, device_t bus_device,
    u8 port_count)
{
	if (controller == NULL || ops == NULL || ops->port_connected == NULL ||
	    ops->port_reset == NULL || ops->address_device == NULL ||
	    ops->update_ep0 == NULL || ops->configure_device == NULL ||
	    ops->remove_device == NULL || ops->cancel == NULL ||
	    ops->control == NULL ||
	    ops->bulk == NULL || ops->bulk_submit == NULL ||
	    ops->interrupt == NULL || bus_device == NULL ||
	    port_count == 0 || port_count > USB_MAX_PORTS) {
		return (-1);
	}
	memset(controller, 0, sizeof(*controller));
	controller->ops = ops;
	controller->priv = priv;
	controller->bus_device = bus_device;
	controller->port_count = port_count;
	controller->port_done = 0;
	controller->id = usb_next_controller_id++;
	controller->next = usb_controllers;
	usb_controllers = controller;
	return (0);
}

int
usb_cancel(usb_device_t *dev, usb_endpoint_t *ep)
{
	if (dev == NULL || dev->controller == NULL) {
		return (-1);
	}
	return (dev->controller->ops->cancel(dev->controller->priv, dev, ep));
}

/* The BKL serializes discovery, callbacks and class-driver teardown. */
static int
usb_device_remove(usb_device_t *dev)
{
	usb_controller_t *controller;
	device_t child, next;
	int error;

	controller = dev->controller;
	dev->disconnecting = 1;
	error = usb_cancel(dev, NULL);
	if (error != 0) {
		return (error);
	}
	for (child = device_get_child(controller->bus_device); child != NULL;
	    child = next) {
		next = device_get_next(child);
		if (!usb_ivars_belongs(child, dev)) {
			continue;
		}
		error = device_delete_child(controller->bus_device, child);
		if (error != 0) {
			return (error);
		}
	}
	error = controller->ops->remove_device(controller->priv, dev);
	if (error != 0) {
		return (error);
	}
	kmem_free(dev->config_descriptor);
	kmem_free(dev);
	return (0);
}

void
usb_controller_scan(usb_controller_t *controller)
{
	usb_device_t	*old;
	u32		mask;
	u8		port, speed, rescan;

	if (controller == NULL) {
		return;
	}
	for (port = 1; port <= controller->port_count; port++) {
		speed = 0;
		mask = 1U << (port - 1);
		rescan = (u8)((controller->rescan_mask & mask) != 0);
		controller->rescan_mask &= ~mask;
		if (controller->retry_ticks[port - 1] != 0 && !rescan) {
			controller->retry_ticks[port - 1]--;
			if (controller->retry_ticks[port - 1] == 0) {
				controller->port_done &= ~mask;
			}
			continue;
		}
		if (controller->ports[port - 1] != NULL) {
			if (!rescan &&
			    controller->ops->port_connected(controller->priv,
			    port, &speed) != 0) {
				continue;
			}
			old = controller->ports[port - 1];
			if (usb_device_remove(old) != 0) {
				controller->rescan_mask |= mask;
				continue;
			}
			controller->ports[port - 1] = NULL;
			usb_log_printf("usb: port %u: device "
			    "re-enumerating\n", port);
			controller->port_done &= ~mask;
			speed = 0;
		}
		if ((controller->port_done & mask) != 0 ||
		    controller->ops->port_connected(controller->priv, port,
		    &speed) == 0) {
			continue;
		}
		if (controller->ops->port_reset(controller->priv, port) == 0) {
			speed = 0;
			if (controller->ops->port_connected(controller->priv,
			    port, &speed) != 0 &&
			    usb_enumerate_port(controller, port, speed) == 0) {
				controller->port_done |= mask;
				controller->fail_count[port - 1] = 0;
			} else {
				controller->port_done |= mask;
				controller->fail_count[port - 1]++;
				if (controller->fail_count[port - 1] <
				    USB_PORT_FAIL_LIMIT) {
					controller->retry_ticks[port - 1] =
					    USB_PORT_RETRY_PASSES;
				}
			}
		} else {
			controller->port_done |= mask;
		}
		usb_log_flush();
	}
}

int
usb_controller_fini(usb_controller_t *controller)
{
	usb_controller_t **link;
	device_t child, next;
	u8 port;
	int error;

	if (controller == NULL) {
		return (0);
	}
	for (port = 0; port < controller->port_count; port++) {
		if (controller->ports[port] == NULL) {
			continue;
		}
		error = usb_device_remove(controller->ports[port]);
		if (error != 0) {
			return (error);
		}
		controller->ports[port] = NULL;
	}
	for (child = device_get_child(controller->bus_device); child != NULL;
	    child = next) {
		next = device_get_next(child);
		error = device_delete_child(controller->bus_device, child);
		if (error != 0) {
			return (error);
		}
	}
	link = &usb_controllers;
	while (*link != NULL && *link != controller) {
		link = &(*link)->next;
	}
	if (*link != NULL) {
		*link = controller->next;
	}
	controller->next = NULL;
	return (0);
}

void
usb_controller_port_retry(usb_controller_t *controller, u8 port)
{
	if (controller == NULL || port == 0 || port > controller->port_count) {
		return;
	}
	controller->port_done &= ~(1U << (port - 1));
	controller->rescan_mask |= 1U << (port - 1);
	controller->fail_count[port - 1] = 0;
	controller->retry_ticks[port - 1] = 0;
}

int
usb_control_transfer(usb_device_t *dev, const usb_setup_t *setup,
    void *data, u16 length, u32 timeout)
{
	if (dev == NULL || dev->controller == NULL || dev->disconnecting ||
	    setup == NULL ||
	    (length != 0 && data == NULL)) {
		return (-1);
	}
	return (dev->controller->ops->control(dev->controller->priv, dev,
	    setup, data, length, timeout));
}

int
usb_set_interface(usb_device_t *dev, u8 interface_number, u8 alternate)
{
	usb_setup_t	setup;
	u8		index;

	if (dev == NULL || dev->controller == NULL) {
		return (-1);
	}
	for (index = 0; index < dev->interface_count; index++) {
		if (dev->interfaces[index].number == interface_number &&
		    dev->interfaces[index].alternate == alternate) {
			break;
		}
	}
	if (index == dev->interface_count) {
		return (-1);
	}
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_OUT | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_INTERFACE;
	setup.bRequest = USB_REQ_SET_INTERFACE;
	setup.wValue = alternate;
	setup.wIndex = interface_number;
	if (usb_control_transfer(dev, &setup, NULL, 0, 1000) != 0) {
		return (-1);
	}
	if (dev->controller->ops->configure_interface != NULL) {
		if (dev->controller->ops->configure_interface(
		    dev->controller->priv, dev, interface_number,
		    alternate) != 0) {
			return (-1);
		}
	}
	usb_log_printf("usb: set interface %u alt %u ok\n", interface_number,
	    alternate);
	return (0);
}

int
usb_bulk_transfer(usb_device_t *dev, usb_endpoint_t *ep, void *data,
    u32 *length, u32 timeout)
{
	if (dev == NULL || dev->controller == NULL || dev->disconnecting ||
	    ep == NULL || data == NULL ||
	    length == NULL || (ep->attributes & 3) != USB_ENDPOINT_XFER_BULK) {
		return (-1);
	}
	return (dev->controller->ops->bulk(dev->controller->priv, dev, ep,
	    data, length, timeout));
}

int
usb_interrupt_submit(usb_device_t *dev, usb_endpoint_t *ep, void *data,
    u32 length, usb_complete_t complete, void *arg)
{
	if (dev == NULL || dev->controller == NULL || dev->disconnecting ||
	    ep == NULL || data == NULL ||
	    length == 0 || complete == NULL ||
	    (ep->attributes & 3) != USB_ENDPOINT_XFER_INT) {
		return (-1);
	}
	return (dev->controller->ops->interrupt(dev->controller->priv, dev, ep,
	    data, length, complete, arg));
}

int
usb_bulk_submit(usb_device_t *dev, usb_endpoint_t *ep, void *data,
    u32 length, usb_complete_t complete, void *arg)
{
	if (dev == NULL || dev->controller == NULL || dev->disconnecting ||
	    ep == NULL || data == NULL ||
	    length == 0 || complete == NULL ||
	    (ep->attributes & 3) != USB_ENDPOINT_XFER_BULK) {
		return (-1);
	}
	return (dev->controller->ops->bulk_submit(dev->controller->priv, dev,
	    ep, data, length, complete, arg));
}

usb_interface_t *
usb_interface_get(device_t dev)
{
	if (dev == NULL || strcmp(device_get_name(dev), "usbif") != 0) {
		return (NULL);
	}
	return ((usb_interface_t *)device_get_ivars(dev));
}

static void
usb_defer_reprobe(void)
{
	__atomic_store_n(&usb_reprobe_pending, 1, __ATOMIC_RELEASE);
}

static void
usb_reprobe_task(void *arg)
{
	(void)arg;
	if (__atomic_exchange_n(&usb_log_dirty, 0,
	    __ATOMIC_ACQ_REL) != 0) {
		usb_log_flush_now();
	}
	if (__atomic_exchange_n(&usb_reprobe_pending, 0,
	    __ATOMIC_ACQ_REL) != 0) {
		newbus_reprobe();
	}
}

static int
usb_reprobe_init(device_t dev)
{
	if (usb_reprobe_cookie != NULL) {
		return (0);
	}
	if (bus_setup_poll(dev, NB_POLL_TIMER, usb_reprobe_task,
	    NULL, &usb_reprobe_cookie) != 0) {
		return (-1);
	}
	return (0);
}

static void
usb_logflush_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "usb_logflush", 0) == NULL) {
		device_add_child(parent, "usb_logflush", 0);
	}
}

static int
usb_logflush_attach(device_t dev)
{
	usb_log_flush_now();
	if (usb_reprobe_init(dev) != 0) {
		drivers_log("[USB] deferred reprobe poll hook "
		    "registration failed\n");
		return (-1);
	}
	return (0);
}

static devclass_t usb_logflush_devclass = {
	.name		= "usb_logflush",
	.maxunit	= 1,
};

static driver_t usb_logflush_driver = {
	.name		= "usb_logflush",
	.identify	= usb_logflush_identify,
	.probe		= NULL,
	.attach		= usb_logflush_attach,
};

PSEUDO_DRIVER_MODULE(usb_logflush, usb_logflush_driver, usb_logflush_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_LAST);
