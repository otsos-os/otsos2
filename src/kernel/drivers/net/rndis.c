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

$define %type rndis_state_t as USB Remote NDIS network interface state
$define %type rndis_tx_t as owned buffer for one queued USB network packet
$define %func rndis_stop as function with args rndis_state_t *
$define %func rndis_rx_submit as function with args rndis_state_t *
$define %func rndis_tx_kick as procedure with args rndis_state_t *
$define %func rndis_tx_complete as procedure with args
    usb_device_t *, void *, u32, int, void *
$define %type rndis_phase_t as the current RNDIS control exchange
$define %func rndis_send as function with args rndis_state_t *
$define %func rndis_receive as function with args rndis_state_t *
$define %func rndis_publish as function with args rndis_state_t *
$define %func rndis_media as procedure with args rndis_state_t *, int
$define %func rndis_notify as procedure with args
    usb_device_t *, void *, u32, int, void *
$define %func rndis_service as procedure with args void *
$define %func rndis_find_data_interface as function with args usb_interface_t *
$define %func rndis_probe as function with args device_t
$define %func rndis_attach as function with args device_t
$define %func rndis_detach as function with args device_t

*/

/* !SPACE!

$space %internal rndis_send, rndis_receive, rndis_publish, rndis_media
$space %internal rndis_notify, rndis_service, rndis_find_data_interface
$space %internal rndis_rx_complete, rndis_transmit, rndis_poll, rndis_link
$space %internal rndis_tx_kick, rndis_tx_complete, rndis_rx_submit
$space %internal rndis_probe, rndis_attach, rndis_detach
$space %internal rndis_buffers_free, rndis_stop

*/

#include <kernel/drivers/USB/usb.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/mm/kmem.h>
#include <kernel/net/net.h>
#include <kernel/net/netdev/netdev.h>
#include <kernel/sync/sync.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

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
#define	RNDIS_TX_BUFFER_SIZE		2048
#define	RNDIS_TX_QUEUE_SIZE		32
#define	RNDIS_LOCK_LEVEL		77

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

typedef struct {
	u8			buffer[RNDIS_TX_BUFFER_SIZE];
	u32			length;
} rndis_tx_t;

typedef enum {
	RNDIS_INIT,
	RNDIS_MAC,
	RNDIS_FILTER,
	RNDIS_MEDIA,
	RNDIS_ONLINE,
	RNDIS_FAILED
} rndis_phase_t;

typedef struct {
	void			*poll_cookie;
	usb_endpoint_t		*notify;
	u64			next;
	u64			deadline;
	u64			notify_after;
	rndis_phase_t		phase;
	u32			expected;
	u8			failures;
	u8			carrier;
	u8			registered;
	u8			data_selected;
	u8			notify_active;
	u8			ready;
	u8			notification[8];
	u8			response[1024];
	usb_interface_t		*control;
	usb_interface_t		*data;
	usb_endpoint_t		*bulk_in;
	usb_endpoint_t		*bulk_out;
	u8			*rx_buffer;
	rndis_tx_t		*tx_queue;
	spin_t			tx_lock;
	u32			tx_head;
	u32			tx_count;
	u32			request_id;
	u8			tx_active;
	u8			tx_kicking;
	u8			running;
	u8			rx_active;
	netdev_t		ndev;
	net_iface_t		iface;
} rndis_state_t;

static int	rndis_probe(device_t dev);
static int	rndis_attach(device_t dev);
static int	rndis_detach(device_t dev);
static int	rndis_rx_submit(rndis_state_t *state);
static void	rndis_rx_complete(usb_device_t *usb, void *buffer, u32 length,
		    int status, void *arg);
static void	rndis_tx_kick(rndis_state_t *state);
static void	rndis_tx_complete(usb_device_t *usb, void *buffer, u32 length,
		    int status, void *arg);
static int	rndis_transmit(netdev_t *ndev, const u8 *frame, u16 length);
static int	rndis_poll(netdev_t *ndev);
static int	rndis_link(netdev_t *ndev);

static netdev_ops_t rndis_netdev_ops = {
	.name		= "rndis",
	.transmit	= rndis_transmit,
	.poll		= rndis_poll,
	.is_link_up	= rndis_link,
};

static void
rndis_notify(usb_device_t *usb, void *buf, u32 length, int status, void *arg)
{
	rndis_state_t	*state;

	(void)usb;
	state = arg;
	state->notify_active = 0;
	if (status == 0 && length >= 8 && buf == state->notification &&
	    ((state->notification[0] == 0xa1 && state->notification[1] == 1) ||
	    (state->notification[0] == 1 && state->notification[1] == 0))) {
		state->ready = 1;
	}
}

static void
rndis_media(rndis_state_t *state, int up)
{
	state->carrier = up;
	if (state->running && up) {
		state->ndev.flags |= NETDEV_F_RUNNING;
		state->iface.flags |= NET_IFF_RUNNING;
	} else {
		state->ndev.flags &= ~NETDEV_F_RUNNING;
		state->iface.flags &= ~NET_IFF_RUNNING;
	}
}

static int
rndis_send(rndis_state_t *state)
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
	usb_setup_t	setup;
	u32		type, size;

	memset(&command, 0, sizeof(command));
	switch (state->phase) {
	case RNDIS_INIT:
		if (!state->data_selected && state->data->alternate != 0) {
			if (usb_set_interface(state->control->device,
			    state->data->number, state->data->alternate) != 0) {
				return (-1);
			}
			state->data_selected = 1;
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
	setup.wIndex = state->control->number;
	setup.wLength = size;
	if (usb_control_transfer(state->control->device, &setup, &command,
	    size, 250) != 0) {
		return (-1);
	}
	state->expected = type | 0x80000000U;
	state->next = usb_now_ms() + 20;
	state->deadline = state->next + 1000;
	return (0);
}

static int
rndis_publish(rndis_state_t *state)
{
	if (rndis_rx_submit(state) != 0) {
		return (-1);
	}
	if (!state->registered) {
		if (netdev_register(&state->ndev) != 0) {
			return (-1);
		}
		if (net_iface_register(&state->iface, &state->ndev) != 0) {
			netdev_unregister(&state->ndev);
			return (-1);
		}
		state->registered = 1;
	}
	state->running = 1;
	rndis_media(state, state->carrier);
	state->phase = RNDIS_ONLINE;
	state->failures = 0;
	state->next = usb_now_ms() + RNDIS_KEEPALIVE_MS;
	return (0);
}

/* A notification can describe a media indication or an older command.
 * Only the matching completion advances the current exchange. */
static int
rndis_receive(rndis_state_t *state)
{
	rndis_query_complete_t	*query;
	rndis_init_complete_t	*init;
	rndis_set_complete_t	*reply;
	usb_setup_t		setup;
	u32			actual, offset, media, needed;
	int			error;

	actual = sizeof(state->response);
	memset(&setup, 0, sizeof(setup));
	setup.bmRequestType = USB_DIR_IN | USB_REQ_TYPE_CLASS |
	    USB_RECIP_INTERFACE;
	setup.bRequest = RNDIS_REQ_GET_RESPONSE;
	setup.wIndex = state->control->number;
	setup.wLength = actual;
	state->ready = 0;
	error = usb_control_transfer_actual(state->control->device, &setup,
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
			rndis_media(state, reply->request_id ==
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
			return (rndis_publish(state));
		}
		return (-1);
	}
	switch (state->phase) {
	case RNDIS_INIT:
		init = (rndis_init_complete_t *)reply;
		if (reply->length < sizeof(*init) || init->medium != 0) {
			return (-1);
		}
		state->carrier = 1;
		state->phase = RNDIS_MAC;
		break;
	case RNDIS_MAC:
	case RNDIS_MEDIA:
		query = (rndis_query_complete_t *)reply;
		needed = state->phase == RNDIS_MAC ?
		    sizeof(state->ndev.mac) : sizeof(media);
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
			memcpy(state->ndev.mac, state->response + offset,
			    needed);
			state->phase = RNDIS_FILTER;
		} else {
			memcpy(&media, state->response + offset, needed);
			state->carrier = media == 0;
			return (rndis_publish(state));
		}
		break;
	case RNDIS_FILTER:
		state->phase = RNDIS_MEDIA;
		break;
	case RNDIS_ONLINE:
		state->failures = 0;
		state->next = usb_now_ms() + RNDIS_KEEPALIVE_MS;
		break;
	default:
		return (-1);
	}
	return (0);
}

/* Do not carry pending packets across a new INITIALIZE exchange. */
static int
rndis_stop(rndis_state_t *state)
{
	usb_device_t	*usb;

	usb = state->control->device;
	state->running = 0;
	rndis_media(state, 0);
	if ((state->notify_active && usb_cancel(usb, state->notify) != 0) ||
	    (state->rx_active && usb_cancel(usb, state->bulk_in) != 0) ||
	    (state->tx_active && usb_cancel(usb, state->bulk_out) != 0)) {
		return (-1);
	}
	state->notify_active = 0;
	state->rx_active = 0;
	state->ready = 0;
	state->expected = 0;
	spin_lock(&state->tx_lock);
	state->ndev.tx_dropped += state->tx_count;
	state->tx_active = 0;
	state->tx_head = 0;
	state->tx_count = 0;
	spin_unlock(&state->tx_lock);
	return (0);
}

static void
rndis_service(void *arg)
{
	rndis_state_t	*state;
	usb_device_t	*usb;
	u64		now;
	int		error;

	state = arg;
	usb = state->control->device;
	if (usb->disconnecting || state->phase == RNDIS_FAILED ||
	    !net_is_initialized()) {
		return;
	}
	now = usb_now_ms();
	if (!state->expected && state->phase != RNDIS_ONLINE &&
	    now < state->next) {
		return;
	}
	if (state->notify != NULL && !state->notify_active &&
	    now >= state->notify_after) {
		state->notify_active = 1;
		if (usb_interrupt_submit(usb, state->notify,
		    state->notification, sizeof(state->notification),
		    rndis_notify, state) != 0) {
			state->notify_active = 0;
		}
		state->notify_after = now + 10;
	}
	if (state->expected && now >= state->deadline) {
		error = -1;
	} else if (!state->expected && now >= state->next) {
		error = rndis_send(state);
	} else if (state->ready || (state->expected && now >= state->next)) {
		error = rndis_receive(state);
	} else {
		return;
	}
	if (error == 0) {
		return;
	}
	printk("rndis: %s phase %u failed, request %u\n",
	    state->ndev.name, state->phase, state->request_id);
	if (rndis_stop(state) != 0 || ++state->failures >= 5) {
		state->phase = RNDIS_FAILED;
		return;
	}
	state->phase = RNDIS_INIT;
	state->next = usb_now_ms() + (100U << (state->failures - 1));
}

static void
rndis_buffers_free(rndis_state_t *state)
{
	if (state->rx_buffer != NULL) {
		kmem_free(state->rx_buffer);
		state->rx_buffer = NULL;
	}
	if (state->tx_queue != NULL) {
		kmem_free(state->tx_queue);
		state->tx_queue = NULL;
	}
}

static void
rndis_tx_kick(rndis_state_t *state)
{
	rndis_tx_t	*tx;
	u32		budget;
	int		status;

	spin_lock(&state->tx_lock);
	if (state->tx_kicking) {
		spin_unlock(&state->tx_lock);
		return;
	}
	state->tx_kicking = 1;
	for (budget = 0; budget < RNDIS_TX_QUEUE_SIZE; budget++) {
		if (!state->running || !state->carrier || state->tx_active ||
		    state->tx_count == 0) {
			break;
		}
		tx = &state->tx_queue[state->tx_head];
		state->tx_active = 1;
		spin_unlock(&state->tx_lock);

		status = usb_bulk_submit(state->control->device,
		    state->bulk_out, tx->buffer, tx->length,
		    rndis_tx_complete, state);
		spin_lock(&state->tx_lock);
		if (status != 0) {
			state->tx_active = 0;
			break;
		}
	}
	state->tx_kicking = 0;
	spin_unlock(&state->tx_lock);
}

static void
rndis_tx_complete(usb_device_t *usb, void *buffer, u32 length, int status,
    void *arg)
{
	rndis_state_t	*state;
	rndis_tx_t	*tx;

	(void)usb;
	state = arg;
	spin_lock(&state->tx_lock);
	if (!state->tx_active || state->tx_count == 0) {
		spin_unlock(&state->tx_lock);
		return;
	}
	tx = &state->tx_queue[state->tx_head];
	if (buffer != tx->buffer) {
		spin_unlock(&state->tx_lock);
		return;
	}
	if (status == 0 && length == tx->length) {
		state->ndev.tx_completed++;
	} else {
		state->ndev.tx_dropped++;
	}
	state->tx_active = 0;
	state->tx_head = (state->tx_head + 1) % RNDIS_TX_QUEUE_SIZE;
	state->tx_count--;
	spin_unlock(&state->tx_lock);
	rndis_tx_kick(state);
}

static int
rndis_rx_submit(rndis_state_t *state)
{
	if (state->rx_active) {
		return (0);
	}
	state->rx_active = 1;
	if (usb_bulk_submit(state->control->device, state->bulk_in,
	    state->rx_buffer, RNDIS_RX_BUFFER_SIZE, rndis_rx_complete,
	    state) != 0) {
		state->rx_active = 0;
		return (-1);
	}
	return (0);
}

static void
rndis_rx_complete(usb_device_t *usb, void *buffer, u32 length, int status,
    void *arg)
{
	rndis_state_t	*state;
	rndis_packet_t	*packet;
	u32		offset, packet_length, data_offset;

	(void)usb;
	state = arg;
	if (!state->running) {
		state->rx_active = 0;
		return;
	}
	if (status == 0) {
		for (offset = 0; offset + sizeof(*packet) <= length;) {
			packet = (rndis_packet_t *)((u8 *)buffer + offset);
			packet_length = packet->length;
			if (packet->type != RNDIS_MSG_PACKET ||
			    packet_length < sizeof(*packet) ||
			    packet_length > length - offset) {
				break;
			}
			if (packet->data_offset < sizeof(*packet) - 8 ||
			    packet->data_offset > packet_length - 8) {
				state->ndev.rx_dropped++;
				break;
			}
			data_offset = 8 + packet->data_offset;
			if (packet->data_length <=
			    packet_length - data_offset &&
			    packet->data_length >= 14 &&
			    packet->data_length <= state->ndev.mtu + 14 &&
			    state->ndev.rx_handler != NULL) {
				state->ndev.rx_handler(&state->ndev,
				    (u8 *)packet + data_offset, packet->data_length);
				state->ndev.rx_delivered++;
			} else {
				state->ndev.rx_dropped++;
			}
			offset += packet_length;
		}
	}
	state->rx_active = 0;
	(void)rndis_rx_submit(state);
}

static int
rndis_transmit(netdev_t *ndev, const u8 *frame, u16 length)
{
	rndis_state_t	*state;
	rndis_packet_t	*packet;
	rndis_tx_t	*tx;
	u32		tail, transfer_length;

	if (ndev == NULL || frame == NULL || length < 60 ||
	    length > ndev->mtu + 14) {
		return (-1);
	}
	state = ndev->priv;
	if (state == NULL) {
		return (-1);
	}
	spin_lock(&state->tx_lock);
	if (!state->running || !state->carrier ||
	    state->tx_count == RNDIS_TX_QUEUE_SIZE ||
	    sizeof(*packet) + length + 1 > RNDIS_TX_BUFFER_SIZE) {
		ndev->tx_dropped++;
		spin_unlock(&state->tx_lock);
		return (-1);
	}
	tail = (state->tx_head + state->tx_count) % RNDIS_TX_QUEUE_SIZE;
	tx = &state->tx_queue[tail];
	packet = (rndis_packet_t *)tx->buffer;
	memset(packet, 0, sizeof(*packet));
	packet->type = RNDIS_MSG_PACKET;
	packet->length = sizeof(*packet) + length;
	packet->data_offset = sizeof(*packet) - 8;
	packet->data_length = length;
	memcpy(tx->buffer + sizeof(*packet), frame, length);
	transfer_length = packet->length;
	if (state->bulk_out->max_packet_size != 0 &&
	    transfer_length % state->bulk_out->max_packet_size == 0) {
		tx->buffer[transfer_length++] = 0;
	}
	tx->length = transfer_length;
	state->tx_count++;
	ndev->tx_submitted++;
	spin_unlock(&state->tx_lock);
	rndis_tx_kick(state);
	return (0);
}

static int
rndis_poll(netdev_t *ndev)
{
	rndis_state_t	*state;

	if (ndev == NULL || (state = ndev->priv) == NULL || !state->running) {
		return (-1);
	}
	rndis_tx_kick(state);
	return (rndis_rx_submit(state));
}

static int
rndis_link(netdev_t *ndev)
{
	rndis_state_t	*state;

	state = ndev == NULL ? NULL : ndev->priv;
	return (state != NULL && state->running && state->carrier);
}

static usb_interface_t *
rndis_find_data_interface(usb_interface_t *control)
{
	usb_interface_t	*iface, *match;
	usb_device_t	*usb;
	usb_endpoint_t	*ep;
	u8		i, j, directions;

	usb = control->device;
	match = NULL;
	for (i = 0; i < usb->interface_count; i++) {
		iface = &usb->interfaces[i];
		if (iface->class_code != USB_CLASS_DATA) {
			continue;
		}
		if (control->has_union) {
			if (iface->number != control->data_number) {
				continue;
			}
		} else if (control->function_count) {
			if (iface->function_count == 0 ||
			    iface->function_first != control->function_first) {
				continue;
			}
		} else if (iface->number != control->number + 1) {
			continue;
		}
		directions = 0;
		for (j = 0; j < iface->endpoint_count; j++) {
			ep = &iface->endpoints[j];
			if ((ep->attributes & 3) == USB_ENDPOINT_XFER_BULK) {
				directions |= (ep->address & USB_DIR_IN) ?
				    1 : 2;
			}
		}
		if (directions == 3) {
			if (match != NULL && match->number != iface->number) {
				return (NULL);
			}
			if (!match || !iface->alternate) {
				match = iface;
			}
		}
	}
	return (match);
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
	    rndis_find_data_interface(interface) == NULL) {
		return (-1);
	}
	return (100);
}

static int
rndis_attach(device_t dev)
{
	rndis_state_t	*state;
	usb_interface_t	*interface;
	usb_endpoint_t	*endpoint;
	u8		index;

	interface = usb_interface_get(dev);
	if (interface == NULL) {
		return (-1);
	}
	state = kmem_calloc(1, sizeof(*state));
	if (state == NULL) {
		return (-1);
	}
	spin_init(&state->tx_lock, "rndis tx", RNDIS_LOCK_LEVEL);
	state->control = interface;
	state->data = rndis_find_data_interface(interface);
	if (state->data == NULL) {
		printk("rndis: attach %s: no data interface found\n",
		    device_get_nameunit(dev));
		kmem_free(state);
		return (-1);
	}
	for (index = 0; index < interface->endpoint_count; index++) {
		endpoint = &interface->endpoints[index];
		if ((endpoint->attributes & 3) == USB_ENDPOINT_XFER_INT &&
		    (endpoint->address & USB_DIR_IN)) {
			state->notify = endpoint;
			break;
		}
	}
	for (index = 0; index < state->data->endpoint_count; index++) {
		endpoint = &state->data->endpoints[index];
		if ((endpoint->attributes & 3) != USB_ENDPOINT_XFER_BULK) {
			continue;
		}
		if (endpoint->address & USB_DIR_IN) {
			state->bulk_in = endpoint;
		} else {
			state->bulk_out = endpoint;
		}
	}
	state->rx_buffer = kmem_alloc(RNDIS_RX_BUFFER_SIZE);
	state->tx_queue = kmem_calloc(RNDIS_TX_QUEUE_SIZE,
	    sizeof(*state->tx_queue));
	if (state->bulk_in == NULL || state->bulk_out == NULL ||
	    state->rx_buffer == NULL || state->tx_queue == NULL) {
		rndis_buffers_free(state);
		kmem_free(state);
		return (-1);
	}
	snprintf(state->ndev.name, sizeof(state->ndev.name), "rndis%d",
	    device_get_unit(dev));
	state->ndev.mtu = NETDEV_MTU_DEFAULT;
	state->ndev.flags = NETDEV_F_UP | NETDEV_F_BROADCAST;
	state->ndev.index = -1;
	state->ndev.priv = state;
	state->ndev.ops = &rndis_netdev_ops;
	snprintf(state->iface.name, sizeof(state->iface.name), "rndis%d",
	    device_get_unit(dev));
	state->iface.flags = NET_IFF_UP;
	state->iface.index = -1;
	state->phase = RNDIS_INIT;
	if (bus_setup_poll(dev, NB_POLL_TIMER, rndis_service, state,
	    &state->poll_cookie) != 0) {
		rndis_buffers_free(state);
		kmem_free(state);
		return (-1);
	}
	device_set_softc(dev, state);
	return (0);
}

static int
rndis_detach(device_t dev)
{
	rndis_state_t	*state;

	state = device_get_softc(dev);
	if (state == NULL) {
		return (0);
	}
	if (state->poll_cookie != NULL) {
		if (bus_teardown_poll(dev, state->poll_cookie) != 0) {
			return (-1);
		}
		state->poll_cookie = NULL;
	}
	if (rndis_stop(state) != 0) {
		return (-1);
	}
	if (state->registered) {
		net_iface_unregister(&state->iface);
		netdev_unregister(&state->ndev);
	}
	rndis_buffers_free(state);
	device_set_softc(dev, NULL);
	kmem_free(state);
	return (0);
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
	.detach		= rndis_detach,
};

DRIVER_MODULE(rndis, usb, rndis_driver, rndis_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_MIDDLE);
