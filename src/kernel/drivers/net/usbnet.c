/* !DEFINES!

$define %func usbnet_data as function with args usb_interface_t *
$define %func usbnet_attach as function with args device_t, const usbnet_ops_t *
$define %func usbnet_detach as function with args device_t
$define %func usbnet_select as function with args usbnet_t *, u8
$define %func usbnet_publish as function with args usbnet_t *
$define %func usbnet_media as procedure with args usbnet_t *, int
$define %func usbnet_deliver as procedure with args usbnet_t *, const u8 *, u32
$define %func usbnet_transmit as function with args netdev_t *, const u8 *, u16
$define %func usbnet_poll as function with args netdev_t *
$define %func usbnet_link as function with args netdev_t *
$define %func usbnet_kick as procedure with args usbnet_t *
$define %func usbnet_finish as procedure with args usbnet_t *, int
$define %func usbnet_tx_done as procedure with args
    usb_device_t *, void *, u32, int, void *
$define %func usbnet_rx_done as procedure with args
    usb_device_t *, void *, u32, int, void *
$define %func usbnet_notify as procedure with args
    usb_device_t *, void *, u32, int, void *
$define %func usbnet_arm as function with args usbnet_t *
$define %func usbnet_stop as function with args usbnet_t *
$define %func usbnet_service as procedure with args void *
$define %func usbnet_free as procedure with args usbnet_t *

*/

/* !SPACE!

$space %export usbnet_data, usbnet_attach, usbnet_detach, usbnet_select
$space %export usbnet_publish, usbnet_media, usbnet_deliver
$space %internal usbnet_transmit, usbnet_poll, usbnet_link, usbnet_kick
$space %internal usbnet_finish, usbnet_tx_done, usbnet_rx_done, usbnet_notify
$space %internal usbnet_arm, usbnet_stop, usbnet_service, usbnet_free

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

#include <kernel/drivers/net/usbnet.h>
#include <kernel/mm/kmem.h>
#include <mlibc/stdio.h>

static int	usbnet_arm(usbnet_t *net);
static void	usbnet_kick(usbnet_t *net);

usb_interface_t *
usbnet_data(usb_interface_t *control)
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

int
usbnet_select(usbnet_t *net, u8 alternate)
{
	if (net->alternate == alternate) {
		return (0);
	}
	if (net->rx_active || net->tx_active) {
		return (-1);
	}
	if (usb_set_interface(net->data->device, net->data->number,
	    alternate) != 0) {
		net->alternate = 0xff;
		return (-1);
	}
	net->alternate = alternate;
	return (0);
}

void
usbnet_media(usbnet_t *net, int up)
{
	spin_lock(&net->tx_lock);
	net->carrier = up;
	if (net->running && up) {
		net->ndev.flags |= NETDEV_F_RUNNING;
		net->iface.flags |= NET_IFF_RUNNING;
	} else {
		net->ndev.flags &= ~NETDEV_F_RUNNING;
		net->iface.flags &= ~NET_IFF_RUNNING;
	}
	spin_unlock(&net->tx_lock);
}

static int
usbnet_link(netdev_t *ndev)
{
	usbnet_t	*net;

	net = ndev->priv;
	return (net->running && net->carrier);
}

void
usbnet_deliver(usbnet_t *net, const u8 *frame, u32 length)
{
	netdev_t	*ndev;

	ndev = &net->ndev;
	ndev->rx_completed++;
	if (length < ETHERNET_HEADER_LEN ||
	    length > ndev->mtu + ETHERNET_HEADER_LEN || !ndev->rx_handler) {
		ndev->rx_dropped++;
		return;
	}
	ndev->rx_handler(ndev, frame, length);
	ndev->rx_delivered++;
}

static void
usbnet_rx_done(usb_device_t *usb, void *buf, u32 length, int status, void *arg)
{
	usbnet_t	*net;

	net = arg;
	if (net->running && !usb->disconnecting) {
		if (status || length > net->rx_size) {
			net->ndev.rx_dropped++;
		} else if (length) {
			net->ops->receive(net, buf, length);
		}
	}
	net->rx_active = 0;
	if (!status && net->running && !usb->disconnecting) {
		(void)usbnet_arm(net);
	}
}

static int
usbnet_arm(usbnet_t *net)
{
	if (net->rx_active) {
		return (0);
	}
	net->rx_active = 1;
	if (usb_bulk_submit(net->control->device, net->bulk_in, net->rx,
	    net->rx_size, usbnet_rx_done, net) != 0) {
		net->rx_active = 0;
		return (-1);
	}
	return (0);
}

static void
usbnet_finish(usbnet_t *net, int success)
{
	spin_lock(&net->tx_lock);
	if (success) {
		net->ndev.tx_completed += net->tx_batch;
	} else {
		net->ndev.tx_dropped += net->tx_batch;
	}
	net->tx_head = (net->tx_head + net->tx_batch) % USBNET_DEPTH;
	net->tx_count -= net->tx_batch;
	net->tx_batch = 0;
	net->tx_zlp = 0;
	net->tx_active = 0;
	spin_unlock(&net->tx_lock);
}

static void
usbnet_tx_done(usb_device_t *usb, void *buf, u32 length, int status, void *arg)
{
	usbnet_t	*net;

	net = arg;
	if (status || buf != net->tx || length != net->tx_length) {
		usbnet_finish(net, 0);
		return;
	}
	if (net->tx_zlp && length && net->running && !usb->disconnecting) {
		net->tx_length = 0;
		if (usb_bulk_submit(usb, net->bulk_out, net->tx, 0,
		    usbnet_tx_done, net) != 0) {
			spin_lock(&net->tx_lock);
			net->tx_active = 0;
			spin_unlock(&net->tx_lock);
		}
		return;
	}
	usbnet_finish(net, 1);
	if (!usb->disconnecting) {
		usbnet_kick(net);
	}
}

static void
usbnet_kick(usbnet_t *net)
{
	u32	count;

	spin_lock(&net->tx_lock);
	count = net->tx_count;
	if (!net->running || !net->carrier || net->tx_active || !count) {
		spin_unlock(&net->tx_lock);
		return;
	}
	net->tx_active = 1;
	spin_unlock(&net->tx_lock);

	if (net->tx_batch) {
		goto submit;
	}
	net->tx_length = 0;
	net->tx_zlp = 0;
	net->tx_batch = net->ops->encode(net, count);
	if (!net->tx_batch || net->tx_batch > count ||
	    !net->tx_length || net->tx_length > net->capacity) {
		net->tx_batch = 1;
		usbnet_finish(net, 0);
		return;
	}
submit:
	if (usb_bulk_submit(net->control->device, net->bulk_out, net->tx,
	    net->tx_length, usbnet_tx_done, net) != 0) {
		spin_lock(&net->tx_lock);
		net->tx_active = 0;
		spin_unlock(&net->tx_lock);
	}
}

static int
usbnet_transmit(netdev_t *ndev, const u8 *frame, u16 length)
{
	usbnet_frame_t	*entry;
	usbnet_t	*net;

	net = ndev->priv;
	spin_lock(&net->tx_lock);
	if (!frame || length < ETHERNET_HEADER_LEN ||
	    length > ndev->mtu + ETHERNET_HEADER_LEN ||
	    length > ETHERNET_FRAME_MAX || !net->running || !net->carrier ||
	    net->tx_count == USBNET_DEPTH) {
		ndev->tx_dropped++;
		spin_unlock(&net->tx_lock);
		return (-1);
	}
	entry = &net->queue[(net->tx_head + net->tx_count) % USBNET_DEPTH];
	memcpy(entry->data, frame, length);
	if (length < 60) {
		memset(entry->data + length, 0, 60 - length);
		length = 60;
	}
	entry->length = length;
	net->tx_count++;
	ndev->tx_submitted++;
	spin_unlock(&net->tx_lock);
	usbnet_kick(net);
	return (0);
}

static int
usbnet_poll(netdev_t *ndev)
{
	usbnet_t	*net;

	net = ndev->priv;
	if (!net->running || net->control->device->disconnecting) {
		return (-1);
	}
	usbnet_kick(net);
	return (usbnet_arm(net));
}

int
usbnet_publish(usbnet_t *net)
{
	u8	*mac;

	mac = net->ndev.mac;
	if ((mac[0] & 1) || !(mac[0] | mac[1] | mac[2] | mac[3] |
	    mac[4] | mac[5])) {
		printk("usbnet: %s invalid MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
		    net->ndev.name, mac[0], mac[1], mac[2], mac[3],
		    mac[4], mac[5]);
		return (-1);
	}
	if (!net->rx_size || net->rx_size > net->capacity) {
		printk("usbnet: %s invalid RX size %u, capacity %u\n",
		    net->ndev.name, net->rx_size, net->capacity);
		return (-1);
	}
	if (usbnet_arm(net) != 0) {
		printk("usbnet: %s bulk IN ep %02x submit failed, length %u\n",
		    net->ndev.name, net->bulk_in->address, net->rx_size);
		return (-1);
	}
	if (!net->registered) {
		if (netdev_register(&net->ndev) != 0) {
			printk("usbnet: %s netdev registration failed\n",
			    net->ndev.name);
			return (-1);
		}
		if (net_iface_register(&net->iface, &net->ndev) != 0) {
			printk("usbnet: %s interface registration failed\n",
			    net->ndev.name);
			netdev_unregister(&net->ndev);
			return (-1);
		}
		net->registered = 1;
	}
	net->running = 1;
	usbnet_media(net, net->carrier);
	net->failures = 0;
	return (0);
}

static void
usbnet_notify(usb_device_t *usb, void *buf, u32 length, int status, void *arg)
{
	usbnet_t	*net;

	net = arg;
	net->notify_active = 0;
	if (!status && !usb->disconnecting && length &&
	    length <= sizeof(net->notification)) {
		net->ops->notify(net, buf, length);
	}
}

static int
usbnet_stop(usbnet_t *net)
{
	usb_device_t	*usb;

	usb = net->control->device;
	net->running = 0;
	usbnet_media(net, 0);
	if ((net->notify_active && usb_cancel(usb, net->notify) != 0) ||
	    (net->rx_active && usb_cancel(usb, net->bulk_in) != 0) ||
	    (net->tx_active && usb_cancel(usb, net->bulk_out) != 0)) {
		return (-1);
	}
	net->notify_active = 0;
	net->rx_active = 0;
	spin_lock(&net->tx_lock);
	net->ndev.tx_dropped += net->tx_count;
	net->tx_active = 0;
	net->tx_zlp = 0;
	net->tx_batch = 0;
	net->tx_head = 0;
	net->tx_count = 0;
	spin_unlock(&net->tx_lock);
	return (0);
}

static void
usbnet_service(void *arg)
{
	usbnet_t	*net;
	usb_device_t	*usb;
	u64		now;
	u32		length;

	net = arg;
	usb = net->control->device;
	if (usb->disconnecting || net->stopped || !net_is_initialized()) {
		return;
	}
	now = usb_now_ms();
	if (now < net->retry_at) {
		return;
	}
	if (net->notify && !net->notify_active && now >= net->notify_after) {
		length = net->notify->max_packet_size & 0x7ff;
		if (length > sizeof(net->notification)) {
			length = sizeof(net->notification);
		}
		net->notify_active = 1;
		if (usb_interrupt_submit(usb, net->notify, net->notification,
		    length, usbnet_notify, net) != 0) {
			net->notify_active = 0;
			net->notify_after = now + 25;
		}
	}
	if (net->ops->service(net, now) == 0) {
		return;
	}
	printk("usbnet: %s negotiation failed, attempt %u\n",
	    net->ndev.name, net->failures + 1);
	if (usbnet_stop(net) != 0 || ++net->failures >= 5) {
		net->stopped = 1;
		return;
	}
	net->ops->restart(net);
	net->retry_at = usb_now_ms() + (100U << (net->failures - 1));
}

static void
usbnet_free(usbnet_t *net)
{
	kmem_free(net->rx);
	kmem_free(net->tx);
	kmem_free(net->queue);
	kmem_free(net->protocol);
	kmem_free(net);
}

int
usbnet_attach(device_t dev, const usbnet_ops_t *ops)
{
	usb_interface_t	*control, *data;
	usb_endpoint_t	*ep;
	usbnet_t	*net;
	u32		limit;
	u8		i;

	control = usb_interface_get(dev);
	if (!control || !(data = usbnet_data(control))) {
		return (-1);
	}
	net = kmem_calloc(1, sizeof(*net));
	if (!net) {
		return (-1);
	}
	net->control = control;
	net->data = data;
	net->ops = ops;
	for (i = 0; i < control->endpoint_count; i++) {
		ep = &control->endpoints[i];
		if ((ep->attributes & 3) == USB_ENDPOINT_XFER_INT &&
		    (ep->address & USB_DIR_IN)) {
			net->notify = ep;
			break;
		}
	}
	for (i = 0; i < data->endpoint_count; i++) {
		ep = &data->endpoints[i];
		if ((ep->attributes & 3) != USB_ENDPOINT_XFER_BULK) {
			continue;
		}
		if (!ep->max_packet_size || ep->max_packet_size > 1024 ||
		    ((ep->address & USB_DIR_IN) ?
		    net->bulk_in : net->bulk_out)) {
			goto fail;
		}
		if (ep->address & USB_DIR_IN) {
			net->bulk_in = ep;
		} else {
			net->bulk_out = ep;
		}
	}
	limit = control->device->controller->ops->max_bulk_size;
	net->capacity = limit < ops->buffer_size ? limit : ops->buffer_size;
	net->rx_size = net->capacity;
	net->protocol = kmem_calloc(1, ops->private_size);
	net->queue = kmem_calloc(USBNET_DEPTH, sizeof(*net->queue));
	net->rx = kmem_alloc(net->capacity);
	net->tx = kmem_alloc(net->capacity);
	if (!net->bulk_in || !net->bulk_out || !net->protocol ||
	    !net->queue || !net->rx || !net->tx) {
		goto fail;
	}
	spin_init(&net->tx_lock, "usbnet tx", 77);
	net->net_ops.name = ops->name;
	net->net_ops.transmit = usbnet_transmit;
	net->net_ops.poll = usbnet_poll;
	net->net_ops.is_link_up = usbnet_link;
	snprintf(net->ndev.name, sizeof(net->ndev.name), "%s%d",
	    ops->name, device_get_unit(dev));
	net->ndev.mtu = NETDEV_MTU_DEFAULT;
	net->ndev.flags = NETDEV_F_UP | NETDEV_F_BROADCAST;
	net->ndev.index = -1;
	net->ndev.priv = net;
	net->ndev.dev = dev;
	net->ndev.ops = &net->net_ops;
	snprintf(net->iface.name, sizeof(net->iface.name), "%s",
	    net->ndev.name);
	net->iface.flags = NET_IFF_UP;
	net->iface.index = -1;
	if (bus_setup_poll(dev, NB_POLL_TIMER, usbnet_service, net,
	    &net->poll_cookie) != 0) {
		goto fail;
	}
	device_set_softc(dev, net);
	return (0);
fail:
	usbnet_free(net);
	return (-1);
}

int
usbnet_detach(device_t dev)
{
	usbnet_t	*net;

	net = device_get_softc(dev);
	if (!net) {
		return (0);
	}
	net->stopped = 1;
	if (net->poll_cookie) {
		if (bus_teardown_poll(dev, net->poll_cookie) != 0) {
			return (-1);
		}
		net->poll_cookie = NULL;
	}
	if (usbnet_stop(net) != 0) {
		return (-1);
	}
	if (net->registered) {
		net_iface_unregister(&net->iface);
		netdev_unregister(&net->ndev);
	}
	if (!net->control->device->disconnecting && net->alternate) {
		(void)usbnet_select(net, 0);
	}
	device_set_softc(dev, NULL);
	usbnet_free(net);
	return (0);
}
