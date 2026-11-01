/* !DEFINES!

$define %func sysfs_network_iface as function with args identity
$define %func sysfs_network_show as function with args identity, attr, buffer, size
$define %func sysfs_network_store as function with args identity, attr, text, size
$define %func sysfs_build_network as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_network
$space %internal sysfs_network_iface, sysfs_network_show, sysfs_network_store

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
#include <kernel/net/net.h>
#include <kernel/api/errno.h>
#include <mm/kmem.h>

enum { NET_ADDRESS, NET_BROADCAST, NET_ADDRLEN, NET_MTU,
	NET_INDEX, NET_TYPE, NET_FLAGS, NET_CARRIER, NET_OPERSTATE, NET_UEVENT,
	NET_RX_PACKETS, NET_TX_PACKETS, NET_RX_DROP, NET_TX_DROP };

static net_iface_t *
sysfs_network_iface(u64 identity)
{
	net_iface_t *iface;
	int i;

	for (i = 0; i < net_iface_count(); i++) {
		iface = net_iface_get(i);
		if (iface != NULL && iface->id == identity) {
			return (iface);
		}
	}
	return (NULL);
}

static int
sysfs_network_show(u64 identity, u32 attr, char *buf, size_t size)
{
	net_iface_t *iface;
	netdev_t *dev;
	u32 flags;
	int up, loopback;

	iface = sysfs_network_iface(identity);
	if (iface == NULL || iface->ndev == NULL) {
		return (-API_ERR_NODEV);
	}
	dev = iface->ndev;
	loopback = (iface->flags & NET_IFF_LOOPBACK) != 0;
	up = (iface->flags & NET_IFF_RUNNING) != 0;
	if (dev->ops != NULL && dev->ops->is_link_up != NULL) {
		up = dev->ops->is_link_up(dev) > 0;
	}
	flags = 0;
	if (iface->flags & NET_IFF_UP) {
		flags |= 1;
	}
	if (dev->flags & NETDEV_F_BROADCAST) {
		flags |= 2;
	}
	if (loopback) {
		flags |= 8;
	}
	if (iface->flags & NET_IFF_RUNNING) {
		flags |= 0x40;
	}
	if (dev->flags & NETDEV_F_PROMISC) {
		flags |= 0x100;
	}
	switch (attr) {
	case NET_ADDRESS:
		return (sysfs_format(buf, size, "%02x:%02x:%02x:%02x:%02x:%02x\n",
		    dev->mac[0], dev->mac[1], dev->mac[2],
		    dev->mac[3], dev->mac[4], dev->mac[5]));
	case NET_BROADCAST:
		return (sysfs_format(buf, size, "%s\n", loopback ?
		    "00:00:00:00:00:00" : "ff:ff:ff:ff:ff:ff"));
	case NET_ADDRLEN:
		return (sysfs_format(buf, size, "6\n"));
	case NET_MTU:
		return (sysfs_format(buf, size, "%u\n", dev->mtu));
	case NET_INDEX:
		return (sysfs_format(buf, size, "%u\n", iface->id));
	case NET_TYPE:
		return (sysfs_format(buf, size, "%u\n", loopback ? 772 : 1));
	case NET_FLAGS:
		return (sysfs_format(buf, size, "0x%x\n", flags));
	case NET_CARRIER:
		return (sysfs_format(buf, size, "%u\n", up));
	case NET_OPERSTATE:
		return (sysfs_format(buf, size, "%s\n",
		    loopback ? "unknown" : (up ? "up" : "down")));
	case NET_UEVENT:
		return (sysfs_format(buf, size, "INTERFACE=%s\nIFINDEX=%u\n",
		    iface->name, iface->id));
	case NET_RX_PACKETS:
		return (sysfs_format(buf, size, "%llu\n", dev->rx_completed));
	case NET_TX_PACKETS:
		return (sysfs_format(buf, size, "%llu\n", dev->tx_completed));
	case NET_RX_DROP:
		return (sysfs_format(buf, size, "%llu\n", dev->rx_dropped));
	case NET_TX_DROP:
		return (sysfs_format(buf, size, "%llu\n", dev->tx_dropped));
	default:
		return (-API_ERR_BAD_VALUE);
	}
}

static int
sysfs_network_store(u64 identity, u32 attr, const char *buf, size_t size)
{
	net_iface_t *iface;
	u64 mtu;
	size_t i;

	(void)attr;
	iface = sysfs_network_iface(identity);
	if (iface == NULL) {
		return (-API_ERR_NODEV);
	}
	mtu = 0;
	for (i = 0; i < size && buf[i] >= '0' && buf[i] <= '9'; i++) {
		mtu = mtu * 10 + buf[i] - '0';
		if (mtu > 65535) {
			return (-API_ERR_BAD_VALUE);
		}
	}
	if (i == 0 || (i != size && !(i + 1 == size && buf[i] == '\n'))) {
		return (-API_ERR_BAD_VALUE);
	}
	return (net_iface_set_mtu(iface, (u32)mtu) == 0 ?
	    0 : -API_ERR_BAD_VALUE);
}

#define ATTR(name, id) { name, id, 0444, sysfs_network_show, NULL }
static const sysfs_attribute_t network_attributes[] = {
	ATTR("address", NET_ADDRESS), ATTR("broadcast", NET_BROADCAST),
	ATTR("addr_len", NET_ADDRLEN),
	{ "mtu", NET_MTU, 0644, sysfs_network_show, sysfs_network_store },
	ATTR("ifindex", NET_INDEX),
	ATTR("iflink", NET_INDEX), ATTR("type", NET_TYPE),
	ATTR("flags", NET_FLAGS), ATTR("carrier", NET_CARRIER),
	ATTR("operstate", NET_OPERSTATE), ATTR("uevent", NET_UEVENT)
};
static const sysfs_attribute_t network_statistics[] = {
	ATTR("rx_packets", NET_RX_PACKETS), ATTR("tx_packets", NET_TX_PACKETS),
	ATTR("rx_dropped", NET_RX_DROP), ATTR("tx_dropped", NET_TX_DROP)
};

void
sysfs_build_network(sysfs_catalog_t *catalog)
{
	net_iface_t *iface;
	char *storage, *path, *link, *owner;
	int i, physical;

	storage = kmem_alloc(3 * VFS_PATH_MAX);
	if (storage == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	path = storage;
	link = path + VFS_PATH_MAX;
	owner = link + VFS_PATH_MAX;
	sysfs_directory(catalog, "/class/net", 0);
	for (i = 0; i < net_iface_count() && catalog->error == 0; i++) {
		iface = net_iface_get(i);
		if (iface == NULL || iface->ndev == NULL) {
			continue;
		}
		physical = sysfs_hardware_path(iface->ndev->dev, owner, VFS_PATH_MAX) >= 0;
		if (physical) {
			sysfs_format_path(catalog, path, "%s/net/%s", owner, iface->name);
		} else {
			sysfs_format_path(catalog, path, "/devices/virtual/net/%s", iface->name);
		}
		sysfs_directory(catalog, path, iface->id);
		sysfs_attributes(catalog, path, iface->id, network_attributes,
		    SYSFS_COUNT(network_attributes));
		sysfs_format_path(catalog, link, "%s/statistics", path);
		sysfs_attributes(catalog, link, iface->id, network_statistics,
		    SYSFS_COUNT(network_statistics));
		sysfs_format_path(catalog, link, "/class/net/%s", iface->name);
		sysfs_symlink(catalog, link, path);
		sysfs_format_path(catalog, link, "%s/subsystem", path);
		sysfs_symlink(catalog, link, "/class/net");
		if (physical) {
			sysfs_format_path(catalog, link, "%s/device", path);
			sysfs_symlink(catalog, link, owner);
		}
	}
	kmem_free(storage);
}

