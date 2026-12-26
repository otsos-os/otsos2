/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

$define %type rndis_state_t as pending Remote NDIS command state
$define %type rndis_phase_t as current RNDIS control exchange
$define %func rndis_send as function with args usbnet_t *
$define %func rndis_receive as function with args usbnet_t *
$define %func rndis_publish as function with args usbnet_t *
$define %func rndis_notify as procedure with args usbnet_t *, const u8 *, u32
$define %func rndis_service as function with args usbnet_t *, u64
$define %func rndis_restart as procedure with args usbnet_t *
$define %func rndis_decode as procedure with args usbnet_t *, const u8 *, u32
$define %func rndis_encode as function with args usbnet_t *, u32
$define %func rndis_is_standard_interface as function with args
    usb_interface_t *
$define %func rndis_has_standard_interface as function with args usb_device_t *
$define %func rndis_probe as function with args device_t
$define %func rndis_attach as function with args device_t

*/

/* !SPACE!

$space %internal rndis_send, rndis_receive, rndis_publish, rndis_notify
$space %internal rndis_service, rndis_restart, rndis_decode, rndis_encode
$space %internal rndis_is_standard_interface, rndis_has_standard_interface
$space %internal rndis_probe, rndis_attach

*/

#include <kernel/drivers/net/usbnet.h>
#include <mlibc/stdio.h>

#define	RNDIS_REQ_SEND_COMMAND		0
#define	RNDIS_REQ_GET_RESPONSE		1
#define	RNDIS_MSG_PACKET		0x00000001
#define	RNDIS_MSG_INITIALIZE		0x00000002
#define	RNDIS_MSG_QUERY		0x00000004
#define	RNDIS_MSG_SET			0x00000005
#define	RNDIS_MSG_HALT			0x00000003
#define	RNDIS_MSG_INDICATE_STATUS	0x00000007
#define	RNDIS_MSG_KEEPALIVE		0x00000008
#define	RNDIS_OID_MEDIA			0x00010114
#define	RNDIS_MEDIA_CONNECT		0x4001000b
#define	RNDIS_MEDIA_DISCONNECT		0x4001000c
#define	RNDIS_KEEPALIVE_MS		5000
#define	RNDIS_STATUS_UNSUPPORTED	0xc00000bbU
#define	RNDIS_STATUS_SUCCESS		0x00000000
#define	RNDIS_OID_CURRENT_ADDRESS	0x01010102
#define	RNDIS_OID_PACKET_FILTER	0x0001010E
#define	RNDIS_PACKET_FILTER		0x0000000F
#define	RNDIS_RX_BUFFER_SIZE		2048

typedef struct {
	u32	type;
	u32	length;
	u32	request_id;
	u32	major;
	u32	minor;
	u32	max_transfer;
} __attribute__((packed)) rndis_initialize_t;

typedef struct {
	u32	type;
	u32	length;
	u32	request_id;
	u32	status;
	u32	major;
	u32	minor;
	u32	flags;
	u32	medium;
	u32	max_packets;
	u32	max_transfer;
	u32	alignment;
	u32	af_offset;
	u32	af_size;
} __attribute__((packed)) rndis_init_complete_t;

typedef struct {
	u32	type;
	u32	length;
	u32	request_id;
	u32	oid;
	u32	info_length;
	u32	info_offset;
	u32	reserved;
} __attribute__((packed)) rndis_query_t;

typedef struct {
	u32	type;
	u32	length;
	u32	request_id;
	u32	status;
	u32	info_length;
	u32	info_offset;
} __attribute__((packed)) rndis_query_complete_t;

typedef struct {
	u32	type;
	u32	length;
	u32	request_id;
	u32	oid;
	u32	info_length;
	u32	info_offset;
	u32	reserved;
} __attribute__((packed)) rndis_set_t;

_Static_assert(sizeof(rndis_query_t) == 28, "RNDIS QUERY header");
_Static_assert(sizeof(rndis_set_t) == 28, "RNDIS SET header");

typedef struct {
	u32	type;
	u32	length;
	u32	request_id;
	u32	status;
} __attribute__((packed)) rndis_set_complete_t;


typedef struct {
	u32	type;
	u32	length;
	u32	data_offset;
	u32	data_length;
	u32	oob_offset;
	u32	oob_length;
	u32	oob_count;
	u32	ppi_offset;
	u32	ppi_length;
	u32	vc_handle;
	u32	reserved;
} __attribute__((packed)) rndis_packet_t;

typedef enum {
	RNDIS_INIT,
	RNDIS_MAC,
	RNDIS_FILTER,
	RNDIS_MEDIA,
	RNDIS_ONLINE
} rndis_phase_t;

typedef struct {
	u64		next, deadline;
	rndis_phase_t	phase;
	u32		request_id, expected;
	u8		ready;
	u8		response[1024];
} rndis_state_t;

static void
rndis_notify(usbnet_t *net, const u8 *buf, u32 length)
{
	rndis_state_t	*state;

	state = net->protocol;
	if (length >= 8 && ((buf[0] == 0xa1 && buf[1] == 1) ||
	    (buf[0] == 1 && buf[1] == 0))) {
		state->ready = 1;
	}
}

static int
rndis_send(usbnet_t *net)
{
	union {
		rndis_initialize_t	init;
		rndis_query_t		query;
		struct {
			rndis_set_t	set;
			u32		filter;
		} filter;
		u32	words[3];
	} command;
	rndis_state_t	*state;
	usb_setup_t	setup;
	u32		type, size;

	state = net->protocol;
	memset(&command, 0, sizeof(command));
	switch (state->phase) {
	case RNDIS_INIT:
		if (usbnet_select(net, net->data->alternate) != 0) {
			return (-1);
		}
		type = RNDIS_MSG_INITIALIZE;
		size = sizeof(command.init);
		command.init.major = 1;
		command.init.max_transfer = RNDIS_RX_BUFFER_SIZE;
		break;
	case RNDIS_MAC:
	case RNDIS_MEDIA:
		type = RNDIS_MSG_QUERY;
		size = sizeof(command.query);
		/* No input buffer. Both its length and offset stay zero. */
		command.query.oid = state->phase == RNDIS_MAC ?
		    RNDIS_OID_CURRENT_ADDRESS : RNDIS_OID_MEDIA;
		break;
	case RNDIS_FILTER:
		type = RNDIS_MSG_SET;
		size = sizeof(command.filter);
		command.filter.set.oid = RNDIS_OID_PACKET_FILTER;
		command.filter.set.info_length = sizeof(u32);
		command.filter.set.info_offset = sizeof(rndis_set_t) - 8;
		command.filter.filter = RNDIS_PACKET_FILTER;
		break;
	case RNDIS_ONLINE:
		type = RNDIS_MSG_KEEPALIVE;
		size = sizeof(command.words);
		break;
	default:
		return (-1);
	}
	command.words[0] = type;
	command.words[1] = size;
	command.words[2] = ++state->request_id;
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_REQ_TYPE_CLASS | USB_RECIP_INTERFACE;
	setup.bRequest = RNDIS_REQ_SEND_COMMAND;
	setup.wIndex = net->control->number;
	setup.wLength = size;
	if (usb_control_transfer(net->control->device, &setup, &command,
	    size, 250) != 0) {
		return (-1);
	}
	state->expected = type | 0x80000000U;
	state->next = usb_now_ms() + 20;
	state->deadline = state->next + 1000;
	return (0);
}

static int
rndis_publish(usbnet_t *net)
{
	rndis_state_t	*state;

	state = net->protocol;
	if (usbnet_publish(net) != 0) {
		return (-1);
	}
	state->phase = RNDIS_ONLINE;
	state->next = usb_now_ms() + RNDIS_KEEPALIVE_MS;
	return (0);
}

/* A notification can describe a media indication or an older command.
 * Only the matching completion advances the current exchange. */
static int
rndis_receive(usbnet_t *net)
{
	rndis_query_complete_t	*query;
	rndis_init_complete_t	*init;
	rndis_set_complete_t	*reply;
	rndis_state_t		*state;
	usb_setup_t		setup;
	u32			actual, offset, media, needed;
	int			error;

	state = net->protocol;
	actual = sizeof(state->response);
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_CLASS |
	    USB_RECIP_INTERFACE;
	setup.bRequest = RNDIS_REQ_GET_RESPONSE;
	setup.wIndex = net->control->number;
	setup.wLength = actual;
	state->ready = 0;
	error = usb_control_transfer_actual(net->control->device, &setup,
	    state->response, &actual, 250);
	if (state->expected != 0) {
		state->next = usb_now_ms() + 25;
	}
	if (error != 0) {
		/* A late notification can cause an empty GET to stall. */
		return (0);
	}
	if (actual <= 1) {
		return (0);
	}
	reply = (rndis_set_complete_t *)state->response;
	if (actual < sizeof(*reply) || reply->length < sizeof(*reply) ||
	    reply->length > actual) {
		return (-1);
	}
	if (reply->type == RNDIS_MSG_INDICATE_STATUS) {
		/* Indications carry NDIS status at offset eight. */
		if (reply->request_id == RNDIS_MEDIA_CONNECT ||
		    reply->request_id == RNDIS_MEDIA_DISCONNECT) {
			usbnet_media(net, reply->request_id ==
			    RNDIS_MEDIA_CONNECT);
		}
		return (0);
	}
	if (!state->expected || reply->type != state->expected ||
	    reply->request_id != state->request_id) {
		return (0);
	}
	state->expected = 0;
	state->next = 0;
	if (reply->status != RNDIS_STATUS_SUCCESS) {
		if (state->phase == RNDIS_MEDIA &&
		    reply->status == RNDIS_STATUS_UNSUPPORTED) {
			/* Rely on indications when media queries are absent. */
			return (rndis_publish(net));
		}
		return (-1);
	}
	switch (state->phase) {
	case RNDIS_INIT:
		init = (rndis_init_complete_t *)reply;
		if (reply->length < sizeof(*init) || init->medium != 0) {
			return (-1);
		}
		net->carrier = 1;
		state->phase = RNDIS_MAC;
		break;
	case RNDIS_MAC:
	case RNDIS_MEDIA:
		query = (rndis_query_complete_t *)reply;
		needed = state->phase == RNDIS_MAC ?
		    sizeof(net->ndev.mac) : sizeof(media);
		if (reply->length < sizeof(*query) ||
		    query->info_offset < sizeof(*query) - 8 ||
		    query->info_offset > reply->length - 8) {
			return (-1);
		}
		offset = 8 + query->info_offset;
		if (query->info_length < needed ||
		    query->info_length > reply->length - offset) {
			return (-1);
		}
		if (state->phase == RNDIS_MAC) {
			memcpy(net->ndev.mac, state->response + offset,
			    needed);
			state->phase = RNDIS_FILTER;
		} else {
			memcpy(&media, state->response + offset, needed);
			net->carrier = media == 0;
			return (rndis_publish(net));
		}
		break;
	case RNDIS_FILTER:
		state->phase = RNDIS_MEDIA;
		break;
	case RNDIS_ONLINE:
		state->next = usb_now_ms() + RNDIS_KEEPALIVE_MS;
		break;
	default:
		return (-1);
	}
	return (0);
}

static void
rndis_restart(usbnet_t *net)
{
	rndis_state_t	*state;

	state = net->protocol;
	state->phase = RNDIS_INIT;
	state->expected = 0;
	state->ready = 0;
	state->next = 0;
}

static int
rndis_service(usbnet_t *net, u64 now)
{
	rndis_state_t	*state;
	int		error;

	state = net->protocol;
	if (state->expected && now >= state->deadline) {
		error = -1;
	} else if (!state->expected && now >= state->next) {
		error = rndis_send(net);
	} else if (state->ready || (state->expected && now >= state->next)) {
		error = rndis_receive(net);
	} else {
		return (0);
	}
	if (error) {
		printk("rndis: %s phase %u failed, request %u\n",
		    net->ndev.name, state->phase, state->request_id);
	}
	return (error);
}

static void
rndis_decode(usbnet_t *net, const u8 *buf, u32 length)
{
	const rndis_packet_t	*packet;
	u32			offset, size;

	while (length >= sizeof(*packet)) {
		packet = (const rndis_packet_t *)buf;
		size = packet->length;
		if (packet->type != RNDIS_MSG_PACKET ||
		    size < sizeof(*packet) || size > length ||
		    packet->data_offset < sizeof(*packet) - 8 ||
		    packet->data_offset > size - 8) {
			net->ndev.rx_dropped++;
			return;
		}
		offset = 8 + packet->data_offset;
		if (packet->data_length > size - offset) {
			net->ndev.rx_dropped++;
			return;
		}
		usbnet_deliver(net, buf + offset, packet->data_length);
		buf += size;
		length -= size;
	}
}

static u32
rndis_encode(usbnet_t *net, u32 count)
{
	usbnet_frame_t	*frame;
	rndis_packet_t	*packet;

	(void)count;
	frame = &net->queue[net->tx_head];
	packet = (rndis_packet_t *)net->tx;
	memset(packet, 0, sizeof(*packet));
	packet->type = RNDIS_MSG_PACKET;
	packet->length = sizeof(*packet) + frame->length;
	packet->data_offset = sizeof(*packet) - 8;
	packet->data_length = frame->length;
	memcpy(net->tx + sizeof(*packet), frame->data, frame->length);
	net->tx_length = packet->length;
	if (!(net->tx_length % net->bulk_out->max_packet_size)) {
		net->tx[net->tx_length++] = 0;
	}
	return (1);
}

static int
rndis_is_standard_interface(usb_interface_t *interface)
{
	if (interface == NULL) {
		return (0);
	}
	return ((interface->class_code == 0xE0 &&
	    interface->subclass == 1 && interface->protocol == 3) ||
	    (interface->class_code == USB_CLASS_COMM &&
	    interface->subclass == 2 && interface->protocol == 0xFF));
}

static int
rndis_has_standard_interface(usb_device_t *usb)
{
	usb_interface_t	*interface;
	u8		index;

	if (usb == NULL) {
		return (0);
	}
	for (index = 0; index < usb->interface_count; index++) {
		interface = &usb->interfaces[index];
		if (rndis_is_standard_interface(interface)) {
			return (1);
		}
	}
	return (0);
}

static int
rndis_probe(device_t dev)
{
	usb_interface_t	*interface;
	usb_device_t	*usb;
	int		standard;

	interface = usb_interface_get(dev);
	if (interface == NULL) {
		return (-1);
	}
	usb = interface->device;
	standard = rndis_is_standard_interface(interface);
	if (interface->alternate || !usb || (!standard &&
	    !(interface->class_code == 0xff && interface->has_union &&
	    !rndis_has_standard_interface(usb))) ||
	    usbnet_data(interface) == NULL) {
		return (-1);
	}
	return (100);
}

static const usbnet_ops_t rndis_ops = {
	.name = "rndis",
	.private_size = sizeof(rndis_state_t),
	.buffer_size = RNDIS_RX_BUFFER_SIZE,
	.service = rndis_service,
	.restart = rndis_restart,
	.notify = rndis_notify,
	.receive = rndis_decode,
	.encode = rndis_encode,
};

static int
rndis_attach(device_t dev)
{
	return (usbnet_attach(dev, &rndis_ops));
}

static devclass_t rndis_devclass = {
	.name		= "rndis",
	.maxunit	= USB_MAX_DEVICES,
};

static driver_t rndis_driver = {
	.name		= "rndis",
	.identify	= NULL,
	.probe		= rndis_probe,
	.attach		= rndis_attach,
	.detach		= usbnet_detach,
};

DRIVER_MODULE(rndis, usb, rndis_driver, rndis_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_MIDDLE);
