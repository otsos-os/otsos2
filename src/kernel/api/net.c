/* !DEFINES!

$define %func api_net_scope_begin as function with args io_request_t *,
	int, entity_id_t *
$define %func api_net_bind_body as function with args int, const struct api_net_addr
	*
$define %func api_net_connect_body as function with args int, const struct
	api_net_addr *
$define %func api_net_listen_body as function with args int, int
$define %func api_net_accept_body as function with args int, struct api_net_addr *,
	u32
$define %func api_net_send_body as function with args int, const struct api_net_msg *
$define %func api_net_recv_body as function with args int, struct api_net_msg *
$define %func api_net_ctl_body as function with args int, int, void *

$define %func api_net_get_endpoint as function with args int, u32,
	net_endpoint_t **
$define %func api_net_install_endpoint as function with args net_endpoint_t *
$define %func api_net_from_user_addr as function with args const struct
	api_net_addr *, net_endpoint_addr_t *
$define %func api_net_to_user_addr as function with args struct api_net_addr *,
	const net_endpoint_addr_t *
$define %func api_net_iface_to_user as function with args struct api_net_iface *
$define %func api_net_state_value as function with args u32
$define %func api_net_state_to_user as function with args struct api_net_state
	*, net_endpoint_t *
$define %func api_net_ctl_privileged as function with args int
$define %func api_net_open as function with args int, int, u32
$define %func api_net_bind as function with args int, const struct api_net_addr
	*
$define %func api_net_connect as function with args int, const struct
	api_net_addr *
$define %func api_net_listen as function with args int, int
$define %func api_net_accept as function with args int, struct api_net_addr *,
	u32
$define %func api_net_send as function with args int, const struct api_net_msg *
$define %func api_net_recv as function with args int, struct api_net_msg *
$define %func api_net_ctl as function with args int, int, void *

*/

/* !SPACE!

$space %internal api_net_scope_begin
$space %internal api_net_bind_body
$space %internal api_net_connect_body
$space %internal api_net_listen_body
$space %internal api_net_accept_body
$space %internal api_net_send_body
$space %internal api_net_recv_body
$space %internal api_net_ctl_body

$space %internal api_net_get_endpoint
$space %internal api_net_install_endpoint
$space %internal api_net_from_user_addr
$space %internal api_net_to_user_addr
$space %internal api_net_iface_to_user
$space %internal api_net_state_value
$space %internal api_net_state_to_user
$space %internal api_net_ctl_privileged
$space %export api_net_open
$space %export api_net_bind
$space %export api_net_connect
$space %export api_net_listen
$space %export api_net_accept
$space %export api_net_send
$space %export api_net_recv
$space %export api_net_ctl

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

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/entity/entity.h>
#include <kernel/io/io.h>
#include <kernel/net/endpoint.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

static int
api_net_scope_begin(io_request_t *frame, int handle, entity_id_t *id)
{
	u32 access;
	int error;

	(void)io_request_init(frame, IO_OP_CONTROL, NULL, 0, 0, -1);
	error = io_request_begin(frame);
	if (error != 0) {
		return (error);
	}
	error = entity_handle_pin(process_current(), handle, id, &access);
	if (error != 0) {
		io_request_end(frame);
	}
	return (error);
}

static int
api_net_get_endpoint(int handle, u32 required, net_endpoint_t **out_ep)
{
	process_t *proc;
	entity_id_t id;
	u32 access;
	int ret;
	u16 arch;

	if (!out_ep) {
		return (-API_ERR_BAD_ADDR);
	}
	*out_ep = NULL;
	proc = process_current();
	ret = entity_handle_lookup(proc, handle, &id, &access);
	if (ret != 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	if ((access & required) != required) {
		return (-API_ERR_ACCESS);
	}
	arch = entity_arch(id);
	if (arch != ENTITY_ARCH_NET) {
		return (-API_ERR_BAD_HANDLE);
	}
	*out_ep = (net_endpoint_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (!*out_ep) {
		return (-API_ERR_BAD_HANDLE);
	}
	return (0);
}

static int
api_net_install_endpoint(net_endpoint_t *ep)
{
	entity_id_t id;
	int handle;

	if (!ep) {
		return (-API_ERR_BAD_HANDLE);
	}
	id = entity_io_create_raw(ENTITY_ARCH_NET, 0);
	if (id == 0) {
		return (-API_ERR_NO_MEMORY);
	}
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, ep);
	handle = entity_io_attach(id, ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE);
	if (handle < 0) {
		entity_destroy(id);
		return (handle);
	}
	return (handle);
}

static int
api_net_from_user_addr(const struct api_net_addr *uaddr,
		       net_endpoint_addr_t *addr)
{
	struct api_net_addr tmp;

	if (!uaddr || !addr) {
		return (-API_ERR_BAD_ADDR);
	}
	if (!is_user_address(uaddr, sizeof(*uaddr)) ||
	    !user_range_fault_in(uaddr, sizeof(*uaddr), 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uaddr, &tmp, sizeof(tmp)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (tmp.family != API_NET_ADDR_IP4) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (tmp.port > 65535) {
		return (-API_ERR_BAD_VALUE);
	}
	if (tmp.ifindex > 0x7FFFFFFFu) {
		return (-API_ERR_BAD_VALUE);
	}
	addr->ip = tmp.ip;
	addr->port = (u16)tmp.port;
	addr->family = NET_ENDPOINT_ADDR_IP4;
	addr->ifindex =
	    tmp.ifindex == 0 ? NET_ENDPOINT_IF_AUTO : (int)tmp.ifindex - 1;
	return (0);
}

static int
api_net_to_user_addr(struct api_net_addr *uaddr,
		     const net_endpoint_addr_t *addr)
{
	struct api_net_addr tmp;

	if (!uaddr || !addr) {
		return (-API_ERR_BAD_ADDR);
	}
	if (!is_user_address(uaddr, sizeof(*uaddr)) ||
	    !user_range_fault_in(uaddr, sizeof(*uaddr), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	tmp.family = API_NET_ADDR_IP4;
	tmp.port = addr->port;
	tmp.ip = addr->ip;
	tmp.ifindex = addr->ifindex == NET_ENDPOINT_IF_AUTO
			  ? 0
			  : (u32)(addr->ifindex + 1);
	if (copyout(&tmp, uaddr, sizeof(tmp)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
api_net_iface_to_user(struct api_net_iface *uiface)
{
	struct api_net_iface tmp;
	net_iface_t *iface, *fallback;
	netdev_t *ndev;
	int i, count;

	if (!uiface || !is_user_address(uiface, sizeof(*uiface)) ||
	    !user_range_fault_in(uiface, sizeof(*uiface), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uiface, &tmp, sizeof(tmp)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (tmp.ifindex > 0x7FFFFFFFu) {
		return (-API_ERR_BAD_VALUE);
	}
	iface = NULL;
	if (tmp.ifindex != 0) {
		iface = net_iface_get((int)tmp.ifindex - 1);
		if (!iface) {
			return (-API_ERR_NO_DEVICE);
		}
	} else {
		fallback = NULL;
		count = net_iface_count();
		for (i = 0; i < count; i++) {
			iface = net_iface_get(i);
			if (iface != NULL &&
			    (iface->flags & NET_IFF_LOOPBACK) == 0 &&
			    fallback == NULL) {
				fallback = iface;
			}
			if (iface && (iface->flags & NET_IFF_UP) &&
			    !(iface->flags & NET_IFF_LOOPBACK)) {
				break;
			}
			iface = NULL;
		}
		if (!iface) {
			iface = fallback;
		}
		if (!iface && count > 0) {
			iface = net_iface_get(0);
		}
		if (!iface) {
			return (-API_ERR_NO_DEVICE);
		}
	}
	ndev = iface->ndev;
	memset(&tmp, 0, sizeof(tmp));
	tmp.ifindex = (u32)iface->index + 1;
	tmp.flags = (u32)iface->flags;
	tmp.ip = iface->ip_addr;
	tmp.netmask = iface->netmask;
	tmp.gateway = iface->gw_addr;
	tmp.mtu = ndev ? ndev->mtu : 0;
	if (ndev) {
		memcpy(tmp.mac, ndev->mac, sizeof(tmp.mac));
		memcpy(tmp.device, ndev->name, sizeof(tmp.device) - 1);
	}
	memcpy(tmp.name, iface->name, sizeof(tmp.name) - 1);
	if (copyout(&tmp, uiface, sizeof(tmp)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

/*
 * NET_ENDPOINT_STATE_* is the net layer's own enumeration; this is the only
 * place that knows both.  A state the net layer grows but this table does not
 * surfaces as CLOSED, which fails closed rather than reporting a connection
 * that is not there.
 */
static u32
api_net_state_value(u32 state)
{
	switch (state) {
	case NET_ENDPOINT_STATE_LISTEN:
		return (API_NET_STATE_LISTEN);
	case NET_ENDPOINT_STATE_CONNECTING:
		return (API_NET_STATE_CONNECTING);
	case NET_ENDPOINT_STATE_CONNECTED:
		return (API_NET_STATE_CONNECTED);
	case NET_ENDPOINT_STATE_PEER_CLOSED:
		return (API_NET_STATE_PEER_CLOSED);
	case NET_ENDPOINT_STATE_CLOSING:
		return (API_NET_STATE_CLOSING);
	case NET_ENDPOINT_STATE_CLOSED:
	default:
		return (API_NET_STATE_CLOSED);
	}
}

/*
 * Snapshot of connection progress plus the latched error.  Filled into a local
 * first and copied out once: net_endpoint_get_state clears the error as a side
 * effect, so a fault partway through a field-by-field copy would lose it.
 */
static int
api_net_state_to_user(struct api_net_state *ustate, net_endpoint_t *ep)
{
	struct api_net_state tmp;
	u32 state, error;
	int ret;

	if (!ustate || !is_user_address(ustate, sizeof(*ustate)) ||
	    !user_range_fault_in(ustate, sizeof(*ustate), 1)) {
		return (-API_ERR_BAD_ADDR);
	}

	state = NET_ENDPOINT_STATE_CLOSED;
	error = 0;
	ret = net_endpoint_get_state(ep, &state, &error);
	if (ret != 0) {
		return (ret);
	}

	memset(&tmp, 0, sizeof(tmp));
	tmp.state = api_net_state_value(state);
	tmp.error = error;
	tmp.readable = net_endpoint_readable(ep) ? 1u : 0u;
	tmp.writable = net_endpoint_writable(ep) ? 1u : 0u;
	if (copyout(&tmp, ustate, sizeof(tmp)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
api_net_ctl_privileged(int op)
{
	return (op >= API_NET_CTL_PRIV_BASE);
}

int
api_net_open(int proto, int mode, u32 flags)
{
	net_endpoint_t *ep;
	int handle, kproto, kmode;

	if (!((proto == API_NET_PROTO_UDP && mode == API_NET_MODE_DGRAM) ||
	      (proto == API_NET_PROTO_ICMP && mode == API_NET_MODE_DGRAM) ||
	      (proto == API_NET_PROTO_TCP && mode == API_NET_MODE_STREAM))) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (flags & ~API_NET_OPEN_NONBLOCK) {
		return (-API_ERR_BAD_VALUE);
	}
	kproto = NET_ENDPOINT_PROTO_UDP;
	kmode = NET_ENDPOINT_MODE_DGRAM;
	if (proto == API_NET_PROTO_ICMP) {
		kproto = NET_ENDPOINT_PROTO_ICMP;
	}
	if (proto == API_NET_PROTO_TCP) {
		kproto = NET_ENDPOINT_PROTO_TCP;
		kmode = NET_ENDPOINT_MODE_STREAM;
	}
	ep = net_endpoint_open(kproto, kmode, flags);
	if (!ep) {
		return (-API_ERR_NO_MEMORY);
	}
	handle = api_net_install_endpoint(ep);
	if (handle < 0) {
		net_endpoint_close(ep);
		return (handle);
	}
	return (handle);
}

static int
api_net_bind_body(int handle, const struct api_net_addr *uaddr)
{
	net_endpoint_t *ep;
	net_endpoint_addr_t addr;
	int ret;

	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_WRITE, &ep);
	if (ret != 0) {
		return (ret);
	}
	ret = api_net_from_user_addr(uaddr, &addr);
	if (ret != 0) {
		return (ret);
	}
	return (net_endpoint_bind(ep, &addr));
}

static int
api_net_connect_body(int handle, const struct api_net_addr *uaddr)
{
	net_endpoint_t *ep;
	net_endpoint_addr_t addr;
	int ret;

	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_WRITE, &ep);
	if (ret != 0) {
		return (ret);
	}
	ret = api_net_from_user_addr(uaddr, &addr);
	if (ret != 0) {
		return (ret);
	}
	return (net_endpoint_connect(ep, &addr));
}

static int
api_net_listen_body(int handle, int backlog)
{
	net_endpoint_t *ep;
	int ret;

	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_WRITE, &ep);
	if (ret != 0) {
		return (ret);
	}
	return (net_endpoint_listen(ep, backlog));
}

static int
api_net_accept_body(int handle, struct api_net_addr *uaddr, u32 flags)
{
	net_endpoint_t *ep, *child;
	net_endpoint_addr_t addr;
	int ret, child_handle;

	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE, &ep);
	if (ret != 0) {
		return (ret);
	}
	if (flags & ~API_NET_MSG_NONBLOCK) {
		return (-API_ERR_BAD_VALUE);
	}
	if (uaddr && (!is_user_address(uaddr, sizeof(*uaddr)) ||
		      !user_range_fault_in(uaddr, sizeof(*uaddr), 1))) {
		return (-API_ERR_BAD_ADDR);
	}
	child = NULL;
	ret = net_endpoint_accept(ep, &child, uaddr ? &addr : NULL, flags);
	if (ret != 0) {
		return (ret);
	}
	child_handle = api_net_install_endpoint(child);
	if (child_handle < 0) {
		net_endpoint_close(child);
		return (child_handle);
	}
	if (uaddr) {
		ret = api_net_to_user_addr(uaddr, &addr);
		if (ret != 0) {
			api_data_close(child_handle);
			return (ret);
		}
	}
	return (child_handle);
}

static int
api_net_send_body(int handle, const struct api_net_msg *umsg)
{
	struct api_net_msg msg;
	net_endpoint_t *ep;
	net_endpoint_addr_t addr;
	const net_endpoint_addr_t *addrp;
	u8 *buffer;
	int ret;

	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_WRITE, &ep);
	if (ret != 0) {
		return (ret);
	}
	if (!umsg || !is_user_address(umsg, sizeof(*umsg)) ||
	    !user_range_fault_in(umsg, sizeof(*umsg), 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(umsg, &msg, sizeof(msg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (msg.length != 0 &&
	    (!is_user_address(msg.data, msg.length) ||
	     !user_range_fault_in(msg.data, msg.length, 0))) {
		return (-API_ERR_BAD_ADDR);
	}
	addrp = NULL;
	if (msg.addr) {
		ret = api_net_from_user_addr(msg.addr, &addr);
		if (ret != 0) {
			return (ret);
		}
		addrp = &addr;
	}
	if (msg.length > 0x7fffffffU) {
		return (-API_ERR_TOO_BIG);
	}
	buffer = kmem_alloc(msg.length != 0 ? msg.length : 1);
	if (buffer == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	if (copyin(msg.data, buffer, msg.length) != 0) {
		kmem_free(buffer);
		return (-API_ERR_BAD_ADDR);
	}
	ret = net_endpoint_send(ep, buffer, msg.length, addrp, msg.flags);
	kmem_free(buffer);
	return (ret);
}

static int
api_net_recv_body(int handle, struct api_net_msg *umsg)
{
	struct api_net_msg msg;
	net_endpoint_t *ep;
	net_endpoint_addr_t addr;
	u8 *buffer;
	u32 out_flags;
	int ret;

	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_READ, &ep);
	if (ret != 0) {
		return (ret);
	}
	if (!umsg || !is_user_address(umsg, sizeof(*umsg)) ||
	    !user_range_fault_in(umsg, sizeof(*umsg), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(umsg, &msg, sizeof(msg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (msg.length != 0 &&
	    (!is_user_address(msg.data, msg.length) ||
	     !user_range_fault_in(msg.data, msg.length, 1))) {
		return (-API_ERR_BAD_ADDR);
	}
	if (msg.addr &&
	    (!is_user_address(msg.addr, sizeof(*msg.addr)) ||
	     !user_range_fault_in(msg.addr, sizeof(*msg.addr), 1))) {
		return (-API_ERR_BAD_ADDR);
	}
	if (msg.length > 0x7fffffffU) {
		return (-API_ERR_TOO_BIG);
	}
	buffer = kmem_alloc(msg.length != 0 ? msg.length : 1);
	if (buffer == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	out_flags = 0;
	ret = net_endpoint_recv(ep, buffer, msg.length,
	    msg.addr ? &addr : NULL, msg.flags, &out_flags);
	if (ret >= 0) {
		if ((u32)ret > msg.length ||
		    copyout(buffer, msg.data, (u32)ret) != 0) {
			ret = -API_ERR_BAD_ADDR;
		} else if (msg.addr != NULL &&
		    api_net_to_user_addr(msg.addr, &addr) != 0) {
			ret = -API_ERR_BAD_ADDR;
		} else {
			msg.flags = (msg.flags & API_NET_MSG_NONBLOCK) | out_flags;
			if (copyout(&msg, umsg, sizeof(msg)) != 0) {
				ret = -API_ERR_BAD_ADDR;
			}
		}
	}
	kmem_free(buffer);
	return (ret);
}

static int
api_net_ctl_body(int handle, int op, void *arg)
{
	net_endpoint_t *ep;
	net_endpoint_addr_t addr;
	int ret;

	if (api_net_ctl_privileged(op) &&
	    !proc_has_privilege(process_current())) {
		return (-API_ERR_PERM);
	}
	ret = api_net_get_endpoint(handle, ENTITY_ACCESS_READ, &ep);
	if (ret != 0) {
		return (ret);
	}
	switch (op) {
	case API_NET_CTL_GET_LOCAL:
		net_endpoint_get_local(ep, &addr);
		return (
		    api_net_to_user_addr((struct api_net_addr *)arg, &addr));
	case API_NET_CTL_GET_PEER:
		ret = net_endpoint_get_peer(ep, &addr);
		if (ret != 0) {
			return (ret);
		}
		return (
		    api_net_to_user_addr((struct api_net_addr *)arg, &addr));
	case API_NET_CTL_GET_IFACE:
		return (api_net_iface_to_user((struct api_net_iface *)arg));
	case API_NET_CTL_GET_STATE:
		return (api_net_state_to_user((struct api_net_state *)arg, ep));
	default:
		return (-API_ERR_NOT_SUPPORTED);
	}
}
int
api_net_bind(int handle, const struct api_net_addr *uaddr)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_bind_body(handle, uaddr);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}

int
api_net_connect(int handle, const struct api_net_addr *uaddr)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_connect_body(handle, uaddr);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}

int
api_net_listen(int handle, int backlog)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_listen_body(handle, backlog);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}

int
api_net_accept(int handle, struct api_net_addr *uaddr, u32 flags)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_accept_body(handle, uaddr, flags);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}

int
api_net_send(int handle, const struct api_net_msg *umsg)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_send_body(handle, umsg);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}

int
api_net_recv(int handle, struct api_net_msg *umsg)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_recv_body(handle, umsg);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}

int
api_net_ctl(int handle, int op, void *arg)
{
	io_request_t frame;
	entity_id_t id;
	int result;

	result = api_net_scope_begin(&frame, handle, &id);
	if (result != 0) {
		return (result);
	}
	result = api_net_ctl_body(handle, op, arg);
	entity_release(id);
	io_request_end(&frame);
	return (result);
}
