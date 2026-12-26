/* !DEFINES!

$define %type cdc_t as Ethernet function descriptors and link notifications
$define %type cdc_ncm_t as Ethernet function with negotiated NCM framing
$define %func cdc_descriptors as function with args usb_interface_t *, cdc_t *
$define %func cdc_probe as function with args device_t, u8
$define %func ecm_probe as function with args device_t
$define %func ncm_probe as function with args device_t
$define %func cdc_request as function with args usbnet_t *, u8, u8, u16,
    void *, u16
$define %func cdc_address as function with args usbnet_t *, u8
$define %func cdc_negotiate as function with args usbnet_t *, cdc_ncm_t *
$define %func cdc_service as function with args usbnet_t *, u64
$define %func cdc_restart as procedure with args usbnet_t *
$define %func cdc_notify as procedure with args usbnet_t *, const u8 *, u32
$define %func cdc_receive as procedure with args usbnet_t *, const u8 *, u32
$define %func cdc_encode as function with args usbnet_t *, u32
$define %func ecm_attach as function with args device_t
$define %func ncm_attach as function with args device_t

*/

/* !SPACE!

$space %internal cdc_descriptors, cdc_probe, ecm_probe, ncm_probe
$space %internal cdc_request, cdc_address, cdc_negotiate, cdc_service
$space %internal cdc_restart, cdc_notify, cdc_receive, cdc_encode
$space %internal ecm_attach, ncm_attach

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/drivers/net/cdc_ncm.h>
#include <mlibc/stdio.h>

#define	CDC_ECM			0x06
#define	CDC_NCM			0x0d
#define	CDC_ETHERNET_DESC	0x0f
#define	CDC_NCM_DESC		0x1a
#define	CDC_CAP_FILTER		0x01
#define	CDC_CAP_ADDRESS		0x02
#define	CDC_CAP_DATAGRAM	0x08
#define	CDC_CAP_CRC		0x10
#define	CDC_SET_FILTER		0x43
#define	CDC_GET_PARAMETERS	0x80
#define	CDC_GET_ADDRESS		0x81
#define	CDC_SET_FORMAT		0x84
#define	CDC_SET_INPUT_SIZE	0x86
#define	CDC_SET_DATAGRAM	0x88
#define	CDC_SET_CRC		0x8a
#define	CDC_FILTER_DIRECTED	0x04
#define	CDC_FILTER_BROADCAST	0x08
#define	CDC_FILTER_ALLMULTI	0x02
#define	CDC_NETWORK_CONNECTION	0x00
#define	CDC_SPEED_CHANGE	0x2a

typedef struct {
	u32	downstream, upstream;
	u8	address, caps, speed_pending;
} cdc_t;

typedef struct {
	cdc_t	ether;
	ncm_t	ntb;
} cdc_ncm_t;

static int
cdc_descriptors(usb_interface_t *control, cdc_t *cdc)
{
	usb_device_t	*usb;
	const u8	*p;
	u32		pos, size;
	u16		segment;
	u8		ncm;

	usb = control->device;
	pos = control->descriptor_offset;
	if (pos >= usb->config_length) {
		return (-1);
	}
	pos += usb->config_descriptor[pos];
	segment = 0;
	ncm = 0;
	while (pos < usb->config_length) {
		p = usb->config_descriptor + pos;
		size = p[0];
		if (size < 2 || size > usb->config_length - pos) {
			return (-1);
		}
		if (p[1] == USB_DESC_INTERFACE || p[1] == 0x0b) {
			break;
		}
		pos += size;
		if (p[1] != 0x24 || size < 3) {
			continue;
		}
		if (p[2] == CDC_ETHERNET_DESC) {
			if (size < 13 || segment) {
				return (-1);
			}
			cdc->address = p[3];
			segment = p[8] | (p[9] << 8);
			if (segment < ETHERNET_FRAME_MAX) {
				return (-1);
			}
		} else if (p[2] == CDC_NCM_DESC) {
			if (size < 6 || ncm || p[4] != 1) {
				return (-1);
			}
			ncm = 1;
			cdc->caps = p[5];
		}
	}
	if (!segment || ncm != (control->subclass == CDC_NCM)) {
		return (-1);
	}
	if (!ncm) {
		cdc->caps = CDC_CAP_FILTER;
	}
	return (cdc->address || (cdc->caps & CDC_CAP_ADDRESS) ? 0 : -1);
}

static int
cdc_probe(device_t dev, u8 subclass)
{
	cdc_t		cdc;
	usb_interface_t	*control, *data, *idle;
	u8		i;

	control = usb_interface_get(dev);
	if (!control || control->alternate || !control->device ||
	    control->class_code != USB_CLASS_COMM ||
	    control->subclass != subclass || !control->has_union ||
	    control->data_number == control->number) {
		return (-1);
	}
	data = usbnet_data(control);
	if (!data || !data->alternate || data->subclass ||
	    data->protocol != (subclass == CDC_NCM) ||
	    cdc_descriptors(control, &cdc)) {
		return (-1);
	}
	for (i = 0; i < control->device->interface_count; i++) {
		idle = &control->device->interfaces[i];
		if (idle->number == data->number && !idle->alternate &&
		    idle->class_code == USB_CLASS_DATA &&
		    !idle->endpoint_count) {
			return (100);
		}
	}
	return (-1);
}

static int
ecm_probe(device_t dev)
{
	return (cdc_probe(dev, CDC_ECM));
}

static int
ncm_probe(device_t dev)
{
	return (cdc_probe(dev, CDC_NCM));
}

static int
cdc_request(usbnet_t *net, u8 direction, u8 request, u16 value,
    void *data, u16 length)
{
	usb_setup_t	setup;

	setup.bmRequestType = direction | USB_REQ_TYPE_CLASS |
	    USB_RECIP_INTERFACE;
	setup.bRequest = request;
	setup.wValue = value;
	setup.wIndex = net->control->number;
	setup.wLength = length;
	if (usb_control_transfer(net->control->device, &setup, data,
	    length, 1000)) {
		printk("cdc: %s request 0x%x failed\n", net->ndev.name,
		    request);
		return (-1);
	}
	return (0);
}

static int
cdc_address(usbnet_t *net, u8 index)
{
	char	str[16];
	u8	*mac;
	u8	i, ch;

	mac = net->ndev.mac;
	if (usb_device_string(net->control->device, index, str,
	    sizeof(str)) != 12) {
		return (-1);
	}
	for (i = 0; i < 12; i++) {
		ch = str[i];
		if (ch >= '0' && ch <= '9') {
			ch -= '0';
		} else if ((ch | 32) >= 'a' && (ch | 32) <= 'f') {
			ch = (ch | 32) - 'a' + 10;
		} else {
			return (-1);
		}
		if (i & 1) {
			mac[i / 2] |= ch;
		} else {
			mac[i / 2] = ch << 4;
		}
	}
	return (0);
}

static int
cdc_negotiate(usbnet_t *net, cdc_ncm_t *state)
{
	ncm_params_t	params;
	ncm_t		*ntb;
	u16		segment;
	u8		caps;

	ntb = &state->ntb;
	caps = state->ether.caps;
	if (cdc_request(net, USB_DIR_IN, CDC_GET_PARAMETERS, 0, &params,
	    sizeof(params))) {
		return (-1);
	}
	if (ncm_configure(ntb, &params, net->capacity)) {
		printk("cdc: %s invalid NTB len=%u formats=%x "
		    "in=%u/%u/%u/%u out=%u/%u/%u/%u limit=%u\n",
		    net->ndev.name, params.length, params.formats,
		    params.in_max, params.in_divisor, params.in_remainder,
		    params.in_alignment, params.out_max, params.out_divisor,
		    params.out_remainder, params.out_alignment, net->capacity);
		return (-1);
	}
	if ((params.formats & 2) && cdc_request(net, USB_DIR_OUT,
	    CDC_SET_FORMAT, ntb->wide, NULL, 0)) {
		return (-1);
	}
	if ((caps & CDC_CAP_CRC) && cdc_request(net, USB_DIR_OUT,
	    CDC_SET_CRC, 0, NULL, 0)) {
		return (-1);
	}
	segment = ETHERNET_FRAME_MAX;
	if ((caps & CDC_CAP_DATAGRAM) && cdc_request(net, USB_DIR_OUT,
	    CDC_SET_DATAGRAM, 0, &segment, sizeof(segment))) {
		return (-1);
	}
	net->rx_size = ntb->rx_max;
	if (net->rx_size == params.in_max) {
		return (0);
	}
	return (cdc_request(net, USB_DIR_OUT, CDC_SET_INPUT_SIZE, 0,
	    &net->rx_size, sizeof(net->rx_size)));
}

static int
cdc_service(usbnet_t *net, u64 now)
{
	cdc_t	*cdc;
	u16	filter;

	(void)now;
	if (net->running) {
		return (0);
	}
	cdc = net->protocol;
	if (!net->notify || !net->notify_active) {
		printk("cdc: %s notification endpoint unavailable\n",
		    net->ndev.name);
		return (-1);
	}
	if (usbnet_select(net, 0) || cdc_descriptors(net->control, cdc)) {
		printk("cdc: %s cannot prepare idle interface\n",
		    net->ndev.name);
		return (-1);
	}
	if (net->control->subclass == CDC_NCM &&
	    cdc_negotiate(net, net->protocol)) {
		return (-1);
	}
	if (cdc->caps & CDC_CAP_ADDRESS) {
		if (cdc_request(net, USB_DIR_IN, CDC_GET_ADDRESS, 0,
		    net->ndev.mac, sizeof(net->ndev.mac))) {
			return (-1);
		}
	} else if (cdc_address(net, cdc->address)) {
		printk("cdc: %s invalid MAC string descriptor %u\n",
		    net->ndev.name, cdc->address);
		return (-1);
	}
	filter = CDC_FILTER_DIRECTED | CDC_FILTER_BROADCAST |
	    CDC_FILTER_ALLMULTI;
	if ((cdc->caps & CDC_CAP_FILTER) && cdc_request(net, USB_DIR_OUT,
	    CDC_SET_FILTER, filter, NULL, 0)) {
		return (-1);
	}
	if (usbnet_select(net, net->data->alternate)) {
		printk("cdc: %s cannot activate interface %u alt %u\n",
		    net->ndev.name, net->data->number, net->data->alternate);
		return (-1);
	}
	if (usbnet_publish(net)) {
		printk("cdc: %s cannot publish interface, RX size %u\n",
		    net->ndev.name, net->rx_size);
		return (-1);
	}
	return (0);
}

static void
cdc_restart(usbnet_t *net)
{
	memset(net->protocol, 0, net->ops->private_size);
}

static void
cdc_notify(usbnet_t *net, const u8 *buf, u32 length)
{
	usb_setup_t	header;
	cdc_t		*cdc;

	cdc = net->protocol;
	if (length < sizeof(header)) {
		cdc->speed_pending = 0;
		return;
	}
	if (cdc->speed_pending) {
		cdc->speed_pending = 0;
		if (length != 8) {
			return;
		}
	} else {
		memcpy(&header, buf, sizeof(header));
		if (header.bmRequestType != 0xa1 ||
		    header.wIndex != net->control->number) {
			return;
		}
		length -= sizeof(header);
		buf += sizeof(header);
		if (header.bRequest == CDC_NETWORK_CONNECTION &&
		    !header.wLength && !length && header.wValue <= 1) {
			if (net->carrier != header.wValue) {
				printk("cdc: %s link %s\n", net->ndev.name,
				    header.wValue ? "up" : "down");
			}
			usbnet_media(net, header.wValue);
			return;
		}
		if (header.bRequest != CDC_SPEED_CHANGE ||
		    header.wLength != 8) {
			return;
		}
		if (!length) {
			cdc->speed_pending = 1;
			return;
		}
		if (length != 8) {
			return;
		}
	}
	memcpy(&cdc->downstream, buf, 4);
	memcpy(&cdc->upstream, buf + 4, 4);
}

static void
cdc_receive(usbnet_t *net, const u8 *buf, u32 length)
{
	cdc_ncm_t	*state;

	if (net->control->subclass == CDC_ECM) {
		usbnet_deliver(net, buf, length);
		return;
	}
	state = net->protocol;
	if (ncm_decode(&state->ntb, net, buf, length)) {
		net->ndev.rx_dropped++;
	}
}

static u32
cdc_encode(usbnet_t *net, u32 count)
{
	usbnet_frame_t	*frame;
	cdc_ncm_t	*state;

	if (net->control->subclass == CDC_NCM) {
		state = net->protocol;
		return (ncm_encode(&state->ntb, net, count));
	}
	frame = &net->queue[net->tx_head];
	memcpy(net->tx, frame->data, frame->length);
	net->tx_length = frame->length;
	net->tx_zlp = !(frame->length % net->bulk_out->max_packet_size);
	return (1);
}

static const usbnet_ops_t ecm_ops = {
	.name = "ecm",
	.private_size = sizeof(cdc_t),
	.buffer_size = 2048,
	.service = cdc_service,
	.restart = cdc_restart,
	.notify = cdc_notify,
	.receive = cdc_receive,
	.encode = cdc_encode,
};

static const usbnet_ops_t ncm_ops = {
	.name = "ncm",
	.private_size = sizeof(cdc_ncm_t),
	.buffer_size = NCM_BUFFER_SIZE,
	.service = cdc_service,
	.restart = cdc_restart,
	.notify = cdc_notify,
	.receive = cdc_receive,
	.encode = cdc_encode,
};

static int
ecm_attach(device_t dev)
{
	return (usbnet_attach(dev, &ecm_ops));
}

static int
ncm_attach(device_t dev)
{
	return (usbnet_attach(dev, &ncm_ops));
}

static devclass_t ecm_devclass = {
	.name = "cdc_ecm",
	.maxunit = USB_MAX_DEVICES,
};

static devclass_t ncm_devclass = {
	.name = "cdc_ncm",
	.maxunit = USB_MAX_DEVICES,
};

static driver_t ecm_driver = {
	.name = "cdc_ecm",
	.probe = ecm_probe,
	.attach = ecm_attach,
	.detach = usbnet_detach,
};

static driver_t ncm_driver = {
	.name = "cdc_ncm",
	.probe = ncm_probe,
	.attach = ncm_attach,
	.detach = usbnet_detach,
};

DRIVER_MODULE(cdc_ecm, usb, ecm_driver, ecm_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_MIDDLE);
DRIVER_MODULE(cdc_ncm, usb, ncm_driver, ncm_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_MIDDLE);
