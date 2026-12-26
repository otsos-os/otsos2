/* !DEFINES!

$define %type usbnet_t as USB Ethernet interface and transfer owner
$define %type usbnet_ops_t as protocol negotiation and framing callbacks
$define %type usbnet_frame_t as one queued Ethernet frame
$define %func usbnet_data as function with args usb_interface_t *
$define %func usbnet_attach as function with args device_t, const usbnet_ops_t *
$define %func usbnet_detach as function with args device_t
$define %func usbnet_select as function with args usbnet_t *, u8
$define %func usbnet_publish as function with args usbnet_t *
$define %func usbnet_media as procedure with args usbnet_t *, int
$define %func usbnet_deliver as procedure with args usbnet_t *, const u8 *, u32

*/

/* !SPACE!

$space %export usbnet_data, usbnet_attach, usbnet_detach, usbnet_select
$space %export usbnet_publish, usbnet_media, usbnet_deliver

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

#ifndef KERNEL_DRIVERS_NET_USBNET_H
#define KERNEL_DRIVERS_NET_USBNET_H

#include <kernel/drivers/USB/usb.h>
#include <kernel/net/net.h>
#include <kernel/net/netdev/netdev.h>
#include <kernel/net/ethernet.h>
#include <kernel/sync/sync.h>

#define	USBNET_DEPTH	32

typedef struct usbnet usbnet_t;

typedef struct {
	u16	length;
	u8	data[ETHERNET_FRAME_MAX];
} usbnet_frame_t;

typedef struct {
	const char	*name;
	u32		private_size;
	u32		buffer_size;
	int		(*service)(usbnet_t *, u64);
	void		(*restart)(usbnet_t *);
	void		(*notify)(usbnet_t *, const u8 *, u32);
	void		(*receive)(usbnet_t *, const u8 *, u32);
	/* Return frames consumed, set tx_length and optionally tx_zlp. */
	u32		(*encode)(usbnet_t *, u32);
} usbnet_ops_t;

struct usbnet {
	netdev_t		ndev;
	netdev_ops_t		net_ops;
	net_iface_t		iface;
	spin_t			tx_lock;
	const usbnet_ops_t	*ops;
	void			*protocol;
	void			*poll_cookie;
	usb_interface_t		*control, *data;
	usb_endpoint_t		*notify, *bulk_in, *bulk_out;
	usbnet_frame_t		*queue;
	u8			*rx, *tx;
	u64			retry_at, notify_after;
	u32			capacity, rx_size, tx_length;
	u32			tx_head, tx_count, tx_batch;
	u8			notification[16];
	u8			alternate, failures;
	u8			registered, running, carrier, stopped;
	u8			notify_active, rx_active, tx_active, tx_zlp;
};

usb_interface_t	*usbnet_data(usb_interface_t *control);
int	usbnet_attach(device_t dev, const usbnet_ops_t *ops);
int	usbnet_detach(device_t dev);
int	usbnet_select(usbnet_t *net, u8 alternate);
int	usbnet_publish(usbnet_t *net);
void	usbnet_media(usbnet_t *net, int up);
void	usbnet_deliver(usbnet_t *net, const u8 *frame, u32 length);

#endif
