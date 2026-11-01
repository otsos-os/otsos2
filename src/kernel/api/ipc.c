/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type ipc_endpoint as native IPC endpoint state
$define %type api_ipc_message as native IPC message descriptor
$define %type api_ipc_call as native IPC call descriptor

$define %func ipc_copy_name as function with args const char *user, char *name
$define %func ipc_handle_alloc as function with args ipc_endpoint_t *endpoint,
	u32 flags
$define %func ipc_handle_get as function with args int handle
$define %func ipc_api_begin as function with args io_request_t *frame
$define %func ipc_reply_drop as procedure with args struct api_ipc_message
	*message
$define %func ipc_reply_copy as function with args struct api_ipc_message
	*message, const void *payload, u32 bytes, void *user_header, u32
	header_size
$define %func api_ipc_create as function with args const char *uname, u32 flags,
	u32 mode
$define %func api_ipc_connect as function with args const char *uname, u32 flags
$define %func api_ipc_send as function with args int handle, const struct
	api_ipc_message *umessage
$define %func api_ipc_recv as function with args int handle, struct
	api_ipc_message *umessage, u32 flags
$define %func api_ipc_call as function with args int handle, struct api_ipc_call
	*ucall
$define %func api_ipc_ctl as function with args int handle, u32 op, void *uarg

*/

/* !SPACE!

$space %internal ipc_copy_name
$space %internal ipc_handle_alloc
$space %internal ipc_handle_get
$space %internal ipc_api_begin
$space %internal ipc_reply_drop
$space %internal ipc_reply_copy
$space %export api_ipc_create
$space %export api_ipc_connect
$space %export api_ipc_send
$space %export api_ipc_recv
$space %export api_ipc_call
$space %export api_ipc_ctl

*/

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/entity/entity.h>
#include <kernel/ipc/ipc.h>
#include <kernel/io/io.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

static int
ipc_copy_name(const char *user, char *name)
{
	int	i;

	if (!user || !name || !is_user_address(user, 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	for (i = 0; i < IPC_NAME_MAX - 1; i++) {
		if (!is_user_address(user + i, 1)) {
			return (-API_ERR_BAD_ADDR);
		}
		name[i] = user[i];
		if (name[i] == '\0') {
			return (0);
		}
	}
	name[0] = '\0';
	return (-API_ERR_TOO_BIG);
}

static int
ipc_handle_alloc(ipc_endpoint_t *endpoint, u32 flags)
{
	entity_id_t	id;
	int		handle;

	if (!endpoint) {
		return (-API_ERR_BAD_HANDLE);
	}
	id = entity_io_create_raw(ENTITY_ARCH_IPC, 0);
	if (id == 0) {
		return (-API_ERR_NO_MEMORY);
	}
	/* The entity owns a separate backing reference from the constructor. */
	ipc_endpoint_retain(endpoint);
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, endpoint);
	handle = entity_io_attach(id, ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE);
	if (handle < 0) {
		entity_destroy(id);
		return (handle);
	}
	if (endpoint->role == IPC_ENDPOINT_SERVER && endpoint->service) {
		char	name[64];

		snprintf(name, sizeof(name), "/Entity/IPC/%s",
			endpoint->service->name);
		entity_ns_bind(name, id);
	}
	(void)flags;
	return (handle);
}

static ipc_endpoint_t *
ipc_handle_get(int handle)
{
	process_t	*proc;
	entity_id_t	id;
	ipc_endpoint_t	*endpoint;
	u32		access;
	int		ret;

	proc = process_current();
	ret = entity_handle_pin(proc, handle, &id, &access);
	if (ret != 0) {
		return (NULL);
	}
	if (entity_arch(id) != ENTITY_ARCH_IPC) {
		entity_release(id);
		return (NULL);
	}
	endpoint = (ipc_endpoint_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (!endpoint) {
		entity_release(id);
		return (NULL);
	}
	ipc_endpoint_retain(endpoint);
	entity_release(id);
	return (endpoint);
}

static int
ipc_api_begin(io_request_t *frame)
{
	int error;

	error = io_request_init(frame, IO_OP_CONTROL, NULL, 0, 0, -1);
	return (error != 0 ? error : io_request_begin(frame));
}

static void
ipc_reply_drop(struct api_ipc_message *message)
{
	u32 i;

	for (i = 0; i < message->handle_count; i++) {
		(void)entity_handle_free(process_current(),
			message->handles[i]);
	}
	message->handle_count = 0;
}

static int
ipc_reply_copy(struct api_ipc_message *message, const void *payload, u32 bytes,
	void *user_header, u32 header_size)
{
	if (!is_user_address(user_header, header_size) ||
		!user_range_fault_in(user_header, header_size, 1) ||
		(bytes != 0 && (!is_user_address(message->data, bytes) ||
				       !user_range_fault_in(message->data,
					       bytes, 1)))) {
		ipc_reply_drop(message);
		return (-API_ERR_BAD_ADDR);
	}
	if (bytes != 0) {
		memcpy(message->data, payload, bytes);
	}
	return (0);
}

int
api_ipc_create(const char *uname, u32 flags, u32 mode)
{
	char		name[IPC_NAME_MAX];
	ipc_endpoint_t	*endpoint;
	int		error, handle;

	if (!uname || !is_user_address(uname, 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	memset(name, 0, sizeof(name));
	if (ipc_copy_name(uname, name) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	endpoint = ipc_service_create(name, flags, mode, &error);
	if (!endpoint) {
		return (-error);
	}
	handle = ipc_handle_alloc(endpoint, flags);
	ipc_endpoint_release(endpoint);
	return (handle);
}

int
api_ipc_connect(const char *uname, u32 flags)
{
	char		name[IPC_NAME_MAX];
	ipc_endpoint_t	*endpoint;
	int		error, handle;

	if (!uname || !is_user_address(uname, 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	memset(name, 0, sizeof(name));
	if (ipc_copy_name(uname, name) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	endpoint = ipc_service_connect(name, flags, &error);
	if (!endpoint) {
		return (-error);
	}
	handle = ipc_handle_alloc(endpoint, flags);
	ipc_endpoint_release(endpoint);
	return (handle);
}

int
api_ipc_send(int handle, const struct api_ipc_message *umessage)
{
	io_request_t frame;
	struct api_ipc_message	message;
	ipc_endpoint_t		*endpoint;
	int			ret;

	ret = ipc_api_begin(&frame);
	if (ret != 0) {
		return (ret);
	}
	endpoint = ipc_handle_get(handle);
	if (!endpoint) {
		io_request_end(&frame);
		return (-API_ERR_BAD_HANDLE);
	}
	ret = -API_ERR_BAD_ADDR;
	if (!umessage || !is_user_address(umessage, sizeof(message)) ||
		!user_range_fault_in((void *)umessage, sizeof(message), 0)) {
		goto out;
	}
	memcpy(&message, umessage, sizeof(message));
	if (message.length > 0 &&
		(!is_user_address(message.data, message.length) ||
			!user_range_fault_in(message.data, message.length,
				0))) {
		goto out;
	}
	ret = ipc_endpoint_send(endpoint, &message, message.data);
out:
	ipc_endpoint_release(endpoint);
	io_request_end(&frame);
	return (ret);
}

int
api_ipc_recv(int handle, struct api_ipc_message *umessage, u32 flags)
{
	u8 payload[IPC_MAX_PAYLOAD];
	io_request_t frame;
	struct api_ipc_message	message;
	ipc_endpoint_t		*endpoint;
	int ret, error;

	ret = ipc_api_begin(&frame);
	if (ret != 0) {
		return (ret);
	}
	endpoint = ipc_handle_get(handle);
	if (!endpoint) {
		io_request_end(&frame);
		return (-API_ERR_BAD_HANDLE);
	}
	ret = -API_ERR_BAD_ADDR;
	if (!umessage || !is_user_address(umessage, sizeof(message)) ||
		!user_range_fault_in(umessage, sizeof(message), 1)) {
		goto out;
	}
	memcpy(&message, umessage, sizeof(message));
	if (message.capacity > IPC_MAX_PAYLOAD) {
		message.capacity = IPC_MAX_PAYLOAD;
	}
	if (message.handle_capacity > IPC_MAX_HANDLES) {
		message.handle_capacity = IPC_MAX_HANDLES;
	}
	if (message.capacity > 0 &&
		(!is_user_address(message.data, message.capacity) ||
			!user_range_fault_in(message.data, message.capacity,
				1))) {
		goto out;
	}
	ret = ipc_endpoint_recv(endpoint, &message, payload, flags);
	if (ret >= 0) {
		error = ipc_reply_copy(&message, payload, (u32)ret, umessage,
			sizeof(message));
		if (error == 0) {
			memcpy(umessage, &message, sizeof(message));
		} else {
			ret = error;
		}
	}
out:
	ipc_endpoint_release(endpoint);
	io_request_end(&frame);
	return (ret);
}

int
api_ipc_call(int handle, struct api_ipc_call *ucall)
{
	u8 payload[IPC_MAX_PAYLOAD];
	struct api_ipc_call	call;
	io_request_t frame;
	ipc_endpoint_t		*endpoint;
	int ret, error;

	ret = ipc_api_begin(&frame);
	if (ret != 0) {
		return (ret);
	}
	endpoint = ipc_handle_get(handle);
	if (!endpoint) {
		io_request_end(&frame);
		return (-API_ERR_BAD_HANDLE);
	}
	ret = -API_ERR_BAD_ADDR;
	if (!ucall || !is_user_address(ucall, sizeof(call)) ||
		!user_range_fault_in(ucall, sizeof(call), 1)) {
		goto out;
	}
	memcpy(&call, ucall, sizeof(call));
	if (call.request.length > IPC_MAX_PAYLOAD ||
		call.reply.capacity > IPC_MAX_PAYLOAD ||
		call.request.handle_count > IPC_MAX_HANDLES) {
		ret = -API_ERR_TOO_BIG;
		goto out;
	}
	if (call.reply.handle_capacity > IPC_MAX_HANDLES) {
		call.reply.handle_capacity = IPC_MAX_HANDLES;
	}
	if (call.request.length > 0 &&
		(!is_user_address(call.request.data, call.request.length) ||
			!user_range_fault_in(call.request.data,
				call.request.length, 0))) {
		goto out;
	}
	if (call.reply.capacity > 0 &&
		(!is_user_address(call.reply.data, call.reply.capacity) ||
			!user_range_fault_in(call.reply.data,
				call.reply.capacity, 1))) {
		goto out;
	}
	ret = ipc_endpoint_call(endpoint, &call.request, call.request.data,
		&call.reply, payload, call.timeout_ms);
	if (ret >= 0) {
		error = ipc_reply_copy(&call.reply, payload, (u32)ret, ucall,
			sizeof(call));
		if (error == 0) {
			memcpy(ucall, &call, sizeof(call));
		} else {
			ret = error;
		}
	}
out:
	ipc_endpoint_release(endpoint);
	io_request_end(&frame);
	return (ret);
}

int
api_ipc_ctl(int handle, u32 op, void *uarg)
{
	io_request_t frame;
	struct api_ipc_info	info;
	ipc_endpoint_t		*endpoint;
	u64			peer;
	u32			mode;
	int			ret;

	ret = ipc_api_begin(&frame);
	if (ret != 0) {
		return (ret);
	}
	endpoint = ipc_handle_get(handle);
	if (!endpoint) {
		io_request_end(&frame);
		return (-API_ERR_BAD_HANDLE);
	}
	ret = -API_ERR_NOT_SUPPORTED;
	switch (op) {
	case IPC_CTL_GET_INFO:
		if (!uarg || !is_user_address(uarg, sizeof(info)) ||
			!user_range_fault_in(uarg, sizeof(info), 1)) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		ret = ipc_endpoint_ctl(endpoint, op, &info);
		if (ret == 0) {
			memcpy(uarg, &info, sizeof(info));
		}
		break;
	case IPC_CTL_SET_MODE:
		if (!uarg || !is_user_address(uarg, sizeof(mode)) ||
			!user_range_fault_in(uarg, sizeof(mode), 0)) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		memcpy(&mode, uarg, sizeof(mode));
		ret = ipc_endpoint_ctl(endpoint, op, &mode);
		break;
	case IPC_CTL_DISCONNECT:
		ret = ipc_endpoint_ctl(endpoint, op, NULL);
		break;
	case IPC_CTL_DISCONNECT_PEER:
		if (!uarg || !is_user_address(uarg, sizeof(peer)) ||
			!user_range_fault_in(uarg, sizeof(peer), 0)) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		memcpy(&peer, uarg, sizeof(peer));
		ret = ipc_endpoint_ctl(endpoint, op, &peer);
		break;
	case IPC_CTL_PEER_LIST: {
		u64			list[IPC_MAX_SESSIONS];
		struct api_ipc_peers peers;
		u32			copy;
		int			err;

		if (!uarg || !is_user_address(uarg, sizeof(peers)) ||
			!user_range_fault_in(uarg, sizeof(peers), 1)) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		memcpy(&peers, uarg, sizeof(peers));
		if (peers.max_peers == 0 ||
			peers.max_peers > IPC_MAX_SESSIONS) {
			ret = -API_ERR_BAD_VALUE;
			break;
		}
		if (!peers.peers ||
			!is_user_address(peers.peers,
				(u64)peers.max_peers * sizeof(u64))) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		err = ipc_service_peer_list(endpoint, list, peers.max_peers,
			&peers.count);
		if (err != 0) {
			ret = err;
			break;
		}
		copy = peers.count < peers.max_peers ? peers.count
						     : peers.max_peers;
		if (copy > 0) {
			if (!user_range_fault_in(peers.peers,
				    (u64)copy * sizeof(u64), 1)) {
				ret = -API_ERR_BAD_ADDR;
				break;
			}
			memcpy(peers.peers, list, (u64)copy * sizeof(u64));
		}
		memcpy(uarg, &peers, sizeof(peers));
		ret = 0;
		break;
	}
	default:
		break;
	}
	ipc_endpoint_release(endpoint);
	io_request_end(&frame);
	return (ret);
}
