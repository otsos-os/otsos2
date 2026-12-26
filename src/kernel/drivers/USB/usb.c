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
$define %func usb_address as function with args usb_device_t *
$define %func usb_enumerate_port as function with args usb_device_t *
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
$define %func usb_wait_expired as function with args u64, u32 *
$define %func usb_now_ms as function with args void
$define %func usb_control_transfer_actual as function with args usb_device_t *,
    const usb_setup_t *, void *, u32 *, u32
$define %func usb_controller_failed as procedure with args usb_controller_t *
$define %func usb_controller_port_retry as procedure with args
    usb_controller_t *, u8
$define %func usb_port_step as procedure with args usb_controller_t *, u8
$define %func usb_service_identify as procedure with args driver_t *, device_t
$define %func usb_service_attach as function with args device_t
$define %func usb_defer_reprobe as procedure with args void
$define %func usb_reprobe_task as procedure with args void *
$define %func usb_device_remove as function with args usb_device_t *

*/

/* !SPACE!

$space %internal usb_parse_configuration, usb_address, usb_enumerate_port
$space %export usb_controller_init, usb_controller_scan, usb_controller_fini
$space %export usb_control_transfer, usb_bulk_transfer, usb_interrupt_submit
$space %export usb_cancel, usb_bulk_submit
$space %export usb_set_interface
$space %export usb_interface_get
$space %export usb_controller_count, usb_controller_get, usb_device_string
$space %export usb_now_ms, usb_control_transfer_actual
$space %export usb_controller_failed
$space %export usb_controller_port_retry, usb_wait_expired
$space %internal usb_service_identify, usb_service_attach, usb_port_step
$space %internal usb_defer_reprobe, usb_reprobe_task
$space %internal usb_device_remove

*/

#include <kernel/drivers/USB/usb.h>
#include <kernel/time.h>
#include <kernel/mm/kmem.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define	USB_PORT_DEBOUNCE_MS	100
#define	USB_PORT_RECOVERY_MS	10
#define	USB_PORT_FAIL_LIMIT	5

static volatile int	usb_reprobe_pending;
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
	u8		descriptor[256];
	usb_setup_t	setup;
	u32		position, output, codepoint, low, bytes, actual;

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
	actual = 255;
	if (usb_control_transfer_actual(dev, &setup, descriptor, &actual,
	    1000) != 0 || descriptor[0] > actual ||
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

u64
usb_now_ms(void)
{
	struct timespec	ts;

	nanouptime(&ts);
	return ((u64)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

int
usb_wait_expired(u64 deadline, u32 *spins)
{
	/* Early boot and tick-only clocks can stall with IRQs masked. */
	if (++*spins >= 10000000U) {
		return (1);
	}
	return ((*spins & 63) == 0 && usb_now_ms() >= deadline);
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
	usb_endpoint_t		*ep;
	u16				offset;
	u8				first, count;

	first = 0;
	count = 0;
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
		if (header->type == 0x0b && header->length >= 8) {
			first = buffer[offset + 2];
			count = buffer[offset + 3];
			current = NULL;
		} else if (header->type == USB_DESC_INTERFACE) {
			if (header->length < sizeof(*interface) ||
			    dev->interface_count >= USB_MAX_INTERFACES) {
				return (-1);
			}
			interface = (const usb_interface_desc_t *)header;
			current = &dev->interfaces[dev->interface_count++];
			memset(current, 0, sizeof(*current));
			current->descriptor_offset = offset;
			current->number = interface->interface_number;
			current->alternate = interface->alternate_setting;
			current->class_code = interface->interface_class;
			current->subclass = interface->interface_subclass;
			current->protocol = interface->interface_protocol;
			current->device = dev;
			if (current->number >= first &&
			    current->number - first < count) {
				current->function_first = first;
				current->function_count = count;
			}
		} else if (header->type == 0x24 && current != NULL &&
		    header->length >= 5 && buffer[offset + 2] == 6 &&
		    buffer[offset + 3] == current->number) {
			/* CDC Union functional descriptor. */
			current->has_union = 1;
			current->data_number = buffer[offset + 4];
		} else if (header->type == USB_DESC_ENDPOINT) {
			if (current == NULL ||
			    header->length < sizeof(*endpoint) ||
			    current->endpoint_count >= USB_MAX_ENDPOINTS) {
				return (-1);
			}
			endpoint = (const usb_endpoint_desc_t *)header;
			if (!(endpoint->endpoint_address & 15) ||
			    (endpoint->endpoint_address & 0x70)) {
				return (-1);
			}
			ep = &current->endpoints[current->endpoint_count];
			ep->address = endpoint->endpoint_address;
			ep->attributes = endpoint->attributes;
			ep->max_packet_size = endpoint->max_packet_size;
			ep->interval = endpoint->interval;
			current->endpoint_count++;
		}
		offset += header->length;
	}
	return (offset == length && dev->interface_count ? 0 : -1);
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
usb_address(usb_device_t *dev)
{
	usb_controller_t	*bus;
	usb_setup_t		setup;

	bus = dev->controller;
	if (bus->ops->address_device != NULL) {
		return (bus->ops->address_device(bus->priv, dev));
	}
	/* Root ports have unique, stable numbers in the USB address range. */
	memset(&setup, 0, sizeof(setup));
	setup.bRequest = USB_REQ_SET_ADDRESS;
	setup.wValue = dev->port;
	if (usb_control_transfer(dev, &setup, NULL, 0, 1000) != 0) {
		return (-1);
	}
	dev->address = dev->port;
	return (0);
}

static int
usb_enumerate_port(usb_device_t *dev)
{
	usb_device_desc_t	device_desc;
	usb_config_desc_t	config;
	usb_setup_t		setup;
	usb_controller_t	*controller;
	u8			*config_data;
	device_t		child;
	int			index;
	u16			total_length;
	u8			port, speed;

	controller = dev->controller;
	port = dev->port;
	speed = dev->speed;
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_GET_DESCRIPTOR;
	setup.wValue = USB_DESC_DEVICE << 8;
	setup.wLength = 8;
	if (usb_control_transfer(dev, &setup, &device_desc,
	    8, 1000) != 0) {
		printk("usb: port %u: get device descriptor failed\n",
		    port);
		return (-1);
	}
	if (device_desc.length < 8 || device_desc.type != USB_DESC_DEVICE) {
		printk("usb: port %u: bad short device descriptor "
		    "len=%u type=%u\n", port, device_desc.length,
		    device_desc.type);
		return (-1);
	}
	dev->max_packet_size0 = device_desc.max_packet_size0;
	if (speed >= USB_SPEED_SUPER && dev->max_packet_size0 == 9) {
		dev->max_packet_size0 = 512;
	} else if (!((speed == USB_SPEED_LOW && dev->max_packet_size0 == 8) ||
	    (speed == USB_SPEED_HIGH && dev->max_packet_size0 == 64) ||
	    (speed == USB_SPEED_FULL && (dev->max_packet_size0 == 8 ||
	    dev->max_packet_size0 == 16 || dev->max_packet_size0 == 32 ||
	    dev->max_packet_size0 == 64)))) {
		printk("usb: port %u: bad ep0 max packet size %u\n",
		    port, dev->max_packet_size0);
		return (-1);
	}
	if (controller->ops->update_ep0(controller->priv, dev) != 0) {
		printk("usb: port %u: update ep0 failed\n", port);
		return (-1);
	}
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_GET_DESCRIPTOR;
	setup.wValue = USB_DESC_DEVICE << 8;
	setup.wLength = sizeof(device_desc);
	if (usb_control_transfer(dev, &setup, &device_desc,
	    sizeof(device_desc), 1000) != 0) {
		printk("usb: port %u: get full device descriptor "
		    "failed\n", port);
		return (-1);
	}
	if (device_desc.length != sizeof(usb_device_desc_t) ||
	    device_desc.type != USB_DESC_DEVICE) {
		printk("usb: port %u: bad device descriptor "
		    "len=%u type=%u\n", port, device_desc.length,
		    device_desc.type);
		return (-1);
	}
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
		printk("usb: port %u: get config header failed "
		    "(total=%u)\n", port, config.total_length);
		return (-1);
	}
	total_length = config.total_length;
	config_data = kmem_alloc(total_length);
	if (config_data == NULL) {
		return (-1);
	}
	dev->config_descriptor = config_data;
	setup.wLength = total_length;
	if (usb_control_transfer(dev, &setup, config_data, total_length,
	    1000) != 0 || usb_parse_configuration(dev, config_data,
	    total_length) != 0) {
		printk("usb: port %u: get/parse configuration "
		    "failed\n", port);
		return (-1);
	}
	printk("usb: port %u: dev %04x:%04x speed=%u\n", port,
	    dev->vendor_id, dev->product_id, dev->speed);
	dev->configuration = config.configuration_value;
	setup.bmRequestType = USB_DIR_OUT | USB_REQ_TYPE_STANDARD |
	    USB_RECIP_DEVICE;
	setup.bRequest = USB_REQ_SET_CONFIGURATION;
	setup.wValue = dev->configuration;
	setup.wLength = 0;
	if (usb_control_transfer(dev, &setup, NULL, 0, 1000) != 0) {
		printk("usb: port %u: set configuration failed\n", port);
		return (-1);
	}
	if (controller->ops->configure_device(controller->priv, dev) != 0) {
		printk("usb: port %u: configure endpoints failed\n",
		    port);
		return (-1);
	}
	for (index = 0; index < dev->interface_count; index++) {
		child = device_add_child(controller->bus_device, "usbif", -1);
		if (child == NULL) {
			return (-1);
		}
		device_set_ivars(child, &dev->interfaces[index]);
	}
	controller->ports[port - 1] = dev;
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
	    ops->port_reset == NULL || ops->port_finish == NULL ||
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
	controller->changes = ~0U >> (32 - port_count);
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

static void
usb_port_step(usb_controller_t *bus, u8 port)
{
	usb_port_t	*p;
	usb_device_t	*old, *dev;
	u64		now;
	u32		bit;
	int		connected, changed;
	u8		speed;

	bit = 1U << (port - 1);
	p = &bus->port[port - 1];
	now = usb_now_ms();
	changed = (bus->changes & bit) != 0;
	if (!changed && now < p->deadline) {
		return;
	}
	bus->changes &= ~bit;
	bus->pending &= ~bit;
	speed = 0;
	connected = bus->ops->port_connected(bus->priv, port, &speed);
	if (changed || !connected) {
		if (bus->addressing == port) {
			bus->addressing = 0;
		}
		if (p->enumerating != NULL) {
			if (usb_device_remove(p->enumerating) != 0) {
				bus->changes |= bit;
				return;
			}
			p->enumerating = NULL;
		}
		old = bus->ports[port - 1];
		if (old != NULL) {
			if (usb_device_remove(old) != 0) {
				bus->changes |= bit;
				return;
			}
			bus->ports[port - 1] = NULL;
		}
		p->failures = 0;
		if (!connected) {
			p->phase = USB_PORT_IDLE;
			return;
		}
		p->phase = USB_PORT_DEBOUNCE;
		p->deadline = usb_now_ms() + USB_PORT_DEBOUNCE_MS;
		bus->pending |= bit;
		return;
	}

	switch (p->phase) {
	case USB_PORT_DEBOUNCE:
	case USB_PORT_RETRY:
		/* Only one device may use address zero on this bus. */
		if (bus->addressing && bus->addressing != port) {
			bus->pending |= bit;
			return;
		}
		bus->addressing = port;
		if (bus->ops->port_reset(bus->priv, port) == 0) {
			p->phase = USB_PORT_RESET;
			p->deadline = usb_now_ms() + bus->ops->reset_ms;
			bus->pending |= bit;
			return;
		}
		break;
	case USB_PORT_RESET:
		if (bus->ops->port_finish(bus->priv, port) == 0) {
			p->phase = USB_PORT_RECOVERY;
			p->deadline = usb_now_ms() + USB_PORT_RECOVERY_MS;
			bus->pending |= bit;
			return;
		}
		break;
	case USB_PORT_RECOVERY:
		dev = kmem_calloc(1, sizeof(*dev));
		if (dev == NULL) {
			break;
		}
		dev->controller = bus;
		dev->port = port;
		dev->speed = speed;
		dev->max_packet_size0 = speed >= USB_SPEED_SUPER ? 512 :
		    (speed == USB_SPEED_HIGH ? 64 : 8);
		if (usb_address(dev) != 0) {
			kmem_free(dev);
			break;
		}
		bus->addressing = 0;
		p->enumerating = dev;
		p->phase = USB_PORT_ADDRESSED;
		/* SET_ADDRESS needs 2 ms recovery plus clock rounding. */
		p->deadline = usb_now_ms() + 3;
		bus->pending |= bit;
		return;
	case USB_PORT_ADDRESSED:
		dev = p->enumerating;
		if (usb_enumerate_port(dev) == 0) {
			p->enumerating = NULL;
			p->phase = USB_PORT_ACTIVE;
			p->failures = 0;
			return;
		}
		if (usb_device_remove(dev) != 0) {
			bus->changes |= bit;
			return;
		}
		p->enumerating = NULL;
		break;
	default:
		return;
	}
	if (bus->addressing == port) {
		bus->addressing = 0;
	}
	if (++p->failures >= USB_PORT_FAIL_LIMIT) {
		p->phase = USB_PORT_FAILED;
		printk("usb: port %u: enumeration retries exhausted\n", port);
		return;
	}
	p->phase = USB_PORT_RETRY;
	p->deadline = usb_now_ms() + (100U << (p->failures - 1));
	bus->pending |= bit;
}

void
usb_controller_scan(usb_controller_t *bus)
{
	u32	work;
	u8	port;

	if (bus == NULL) {
		return;
	}
	work = bus->changes | bus->pending;
	for (port = 1; work != 0; port++, work >>= 1) {
		if (work & 1) {
			usb_port_step(bus, port);
		}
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
		if (controller->port[port].enumerating != NULL) {
			error = usb_device_remove(
			    controller->port[port].enumerating);
			if (error != 0) {
				return (error);
			}
			controller->port[port].enumerating = NULL;
		}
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
usb_controller_failed(usb_controller_t *controller)
{
	u8	port;

	for (port = 1; port <= controller->port_count; port++) {
		usb_controller_port_retry(controller, port);
	}
}

void
usb_controller_port_retry(usb_controller_t *controller, u8 port)
{
	if (controller == NULL || port == 0 || port > controller->port_count) {
		return;
	}
	controller->changes |= 1U << (port - 1);
}

int
usb_control_transfer_actual(usb_device_t *dev, const usb_setup_t *setup,
    void *data, u32 *length, u32 timeout)
{
	if (dev == NULL || dev->controller == NULL || dev->disconnecting ||
	    setup == NULL || length == NULL || setup->wLength != *length ||
	    (*length != 0 && data == NULL)) {
		return (-1);
	}
	return (dev->controller->ops->control(dev->controller->priv, dev,
	    setup, data, length, timeout));
}

int
usb_control_transfer(usb_device_t *dev, const usb_setup_t *setup,
    void *data, u16 length, u32 timeout)
{
	u32	actual;

	actual = length;
	if (usb_control_transfer_actual(dev, setup, data, &actual,
	    timeout) != 0) {
		return (-1);
	}
	return (actual == length ? 0 : -1);
}

int
usb_set_interface(usb_device_t *dev, u8 interface_number, u8 alternate)
{
	usb_setup_t	setup;
	u8		index, i;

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
	/* SET_INTERFACE resets the selected endpoints to DATA0. */
	for (i = 0; i < dev->interfaces[index].endpoint_count; i++) {
		dev->interfaces[index].endpoints[i].toggle = 0;
	}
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
	    ep == NULL || complete == NULL ||
	    (length ? data == NULL : (ep->address & USB_DIR_IN) != 0) ||
	    length > dev->controller->ops->max_bulk_size ||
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
	usb_controller_t	*bus;

	(void)arg;
	for (bus = usb_controllers; bus != NULL; bus = bus->next) {
		if (bus->changes || bus->pending) {
			usb_controller_scan(bus);
		}
	}
	if (__atomic_exchange_n(&usb_reprobe_pending, 0,
	    __ATOMIC_ACQ_REL) != 0) {
		newbus_reprobe();
	}
}

static void
usb_service_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "usb_service", 0) == NULL) {
		device_add_child(parent, "usb_service", 0);
	}
}

static int
usb_service_attach(device_t dev)
{
	return (bus_setup_poll(dev, NB_POLL_TIMER, usb_reprobe_task,
	    NULL, &usb_reprobe_cookie));
}

static devclass_t usb_service_devclass = {
	.name		= "usb_service",
	.maxunit	= 1,
};

static driver_t usb_service_driver = {
	.name		= "usb_service",
	.identify	= usb_service_identify,
	.attach		= usb_service_attach,
};

PSEUDO_DRIVER_MODULE(usb_service, usb_service_driver, usb_service_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_LAST);
