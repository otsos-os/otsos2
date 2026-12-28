/* !DEFINES!

$define %func io_vnode_accepts_uio as function with args entity_id_t
$define %func io_legacy_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func io_legacy_submit as function with args entity_id_t id,
	io_request_t *request
$define %func io_net_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func io_net_submit as function with args entity_id_t id, io_request_t
	*request
$define %func io_net_closed as procedure with args entity_id_t id, u32 access
$define %func io_ipc_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func io_ipc_submit as function with args entity_id_t id, io_request_t
	*request
$define %func io_ipc_opened as function with args entity_id_t id, u32 access
$define %func io_ipc_closed as procedure with args entity_id_t id, u32 access
$define %func io_builtin_init as procedure with args void

*/

/* !SPACE!

$space %internal io_vnode_accepts_uio, io_legacy_poll
$space %internal io_legacy_submit
$space %internal io_net_poll
$space %internal io_net_submit
$space %internal io_net_closed
$space %internal io_ipc_poll
$space %internal io_ipc_submit
$space %internal io_ipc_opened
$space %internal io_ipc_closed
$space %export io_builtin_init

*/

/*
 * BSD 2-Clause License
 *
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
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/event/event.h>
#include <kernel/futex_io.h>
#include <kernel/io/io.h>
#include <kernel/io/pipe.h>
#include <kernel/ipc/ipc.h>
#include <kernel/net/endpoint.h>
#include <mlibc/mlibc.h>

static int
io_vnode_accepts_uio(entity_id_t id)
{
	vnode_t	*vn;

	vn = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	return (vn != NULL && (vn->flags & VNODE_F_UIO) != 0);
}

static u32
io_legacy_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	vnode_t *vn;
	u32 events;

	if (entity_arch(id) == ENTITY_ARCH_NB_INTERFACE) {
		if (info != NULL) {
			info->extent = entity_size(id);
		}
		return (EVENT_INVALID);
	}
	vn = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (vn == NULL) {
		return (EVENT_ERR | EVENT_HUP);
	}
	/* Preserve the existing offset-addressed framebuffer vnode contract. */
	if (info != NULL && vn->type != VREG && vn->type != VDIR &&
	    vn->type != VBLK &&
	    strcmp(vn->name, "fb0") != 0) {
		info->capabilities &= ~IO_CAP_SEEK;
	}
	if (info != NULL) {
		info->extent = vn->size;
		if ((vn->flags & VNODE_F_ATOMIC_WRITE) != 0) {
			info->capabilities |= IO_CAP_ATOMIC;
		}
	}
	events = vnode_poll(vn, watch);
	return (events);
}

static s64
io_legacy_submit(entity_id_t id, io_request_t *request)
{
	struct api_io_info info;
	const entity_io_ops_t *ops;
	vnode_t *vn;
	u64 current, extent;
	s64 result, displacement;
	s32 flags;
	int error;

	ops = entity_arch_io_get(entity_arch(id));
	if (ops == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (request->operation == IO_OP_QUERY) {
		if (request->buffer == NULL || request->count < sizeof(info)) {
			return (-API_ERR_BAD_VALUE);
		}
		(void)io_poll(id, NULL, &info);
		if (ops->stat != NULL && (info.capabilities & IO_CAP_SEEK)) {
			error = ops->stat(id, &extent);
			if (error != 0) {
				return (error);
			}
			info.extent = extent;
		}
		memcpy(request->buffer, &info, sizeof(info));
		return (0);
	}
	/* Legacy callbacks have no deadline/nonblocking/atomic contract. */
	vn = NULL;
	if (entity_arch(id) == ENTITY_ARCH_FILE ||
	    entity_arch(id) == ENTITY_ARCH_VNODE) {
		vn = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	}
	if (request->deadline != 0 || (request->flags & IO_F_NONBLOCK) != 0 ||
	    ((request->flags & IO_F_ATOMIC) != 0 &&
	    (vn == NULL || (vn->flags & VNODE_F_ATOMIC_WRITE) == 0 ||
	    request->operation != IO_OP_WRITE))) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (request->count > 0x7FFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	switch (request->operation) {
	case IO_OP_READ:
		if (request->uio != NULL) {
			return (vnode_uio(vn, request->uio, VNODE_READ,
			    &request->offset));
		}
		return (ops->read != NULL
				? ops->read(id, request->buffer, request->count,
					  request->offset)
				: -API_ERR_NOT_SUPPORTED);
	case IO_OP_WRITE:
		if (entity_arch(id) == ENTITY_ARCH_FILE ||
			entity_arch(id) == ENTITY_ARCH_VNODE) {
			flags = 0;
			error = entity_io_i32(id, ENTITY_IO_I32_FLAGS, &flags);
			if (error != 0) {
				return (error);
			}
			if (request->uio != NULL) {
				return (vnode_uio(vn, request->uio,
				    (flags & API_OPEN_APPEND) ? VNODE_APPEND :
				    VNODE_WRITE, &request->offset));
			}
			if ((flags & API_OPEN_APPEND) != 0 &&
			    ops->append != NULL) {
				return (ops->append(id, request->buffer,
				    request->count, &request->offset));
			}
		}
		return (ops->write != NULL
				? ops->write(id, request->buffer,
					  request->count, request->offset)
				: -API_ERR_NOT_SUPPORTED);
	case IO_OP_SEEK:
		displacement = (s64)request->offset;
		if (ops->seek != NULL) {
			error = ops->seek(id, displacement,
				(int)request->command, &result);
			return (error != 0 ? error : result);
		}
		current = 0;
		if (request->command == API_SEEK_CUR) {
			(void)entity_get_data(id, ENTITY_IO_DATA_OFFSET,
				&current);
		} else if (request->command == API_SEEK_END) {
			if (ops->stat == NULL || ops->stat(id, &extent) != 0) {
				return (-API_ERR_NOT_SEEKABLE);
			}
			current = extent;
		} else if (request->command != API_SEEK_SET) {
			return (-API_ERR_BAD_VALUE);
		}
		if (current > 0x7FFFFFFFFFFFFFFFULL ||
			(displacement >= 0 &&
				(u64)displacement >
					0x7FFFFFFFFFFFFFFFULL - current) ||
			(displacement < 0 &&
				(u64)(-(displacement + 1)) + 1 > current)) {
			return (-API_ERR_BAD_VALUE);
		}
		return ((s64)current + displacement);
	default:
		return (-API_ERR_NOT_SUPPORTED);
	}
}

static u32
io_net_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	net_endpoint_t *endpoint;
	u32 events, state, error;

	endpoint = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (endpoint == NULL) {
		return (EVENT_ERR | EVENT_HUP);
	}
	if (watch != NULL &&
		event_watch_attach(watch,
			net_endpoint_event_source(endpoint)) != 0) {
		return (EVENT_INVALID);
	}
	events = net_endpoint_readable(endpoint) ? EVENT_READ : 0;
	if (net_endpoint_writable(endpoint)) {
		events |= EVENT_WRITE;
	}
	(void)net_endpoint_get_state(endpoint, &state, &error);
	if (error != 0) {
		events |= EVENT_ERR;
	}
	if (state == NET_ENDPOINT_STATE_PEER_CLOSED) {
		events |= EVENT_READ_HUP;
	} else if (state == NET_ENDPOINT_STATE_CLOSED) {
		events |= EVENT_HUP;
	}
	if (info != NULL) {
		info->readable = net_endpoint_pending_bytes(endpoint);
		info->writable = net_endpoint_write_space(endpoint);
	}
	return (events);
}

static s64
io_net_submit(entity_id_t id, io_request_t *request)
{
	struct api_io_info info;
	net_endpoint_t *endpoint;
	u32 flags;
	int result, error;

	endpoint = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (endpoint == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (request->operation == IO_OP_QUERY) {
		if (request->buffer == NULL || request->count < sizeof(info)) {
			return (-API_ERR_BAD_VALUE);
		}
		(void)io_poll(id, NULL, &info);
		memcpy(request->buffer, &info, sizeof(info));
		return (0);
	}
	if ((request->flags & IO_F_ATOMIC) != 0) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (request->operation != IO_OP_READ &&
		request->operation != IO_OP_WRITE) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (request->count > 0x7FFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	for (;;) {
		event_lock();
		flags = 0;
		if (request->operation == IO_OP_READ) {
			result = net_endpoint_recv(endpoint, request->buffer,
				(u32)request->count, NULL,
				NET_ENDPOINT_MSG_NONBLOCK, &flags);
		} else {
			result = net_endpoint_send(endpoint, request->buffer,
				(u32)request->count, NULL,
				NET_ENDPOINT_MSG_NONBLOCK);
		}
		if (result != -API_ERR_RETRY) {
			event_unlock();
			return (result);
		}
		error = io_request_sleep(request, endpoint, NULL);
		if (error != 0) {
			return (error);
		}
	}
}

static const io_provider_t io_file_provider = {
	.capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_SEEK |
			IO_CAP_CONTROL | IO_CAP_POLL,
	.accepts_uio = io_vnode_accepts_uio,
	.submit = io_legacy_submit,
	.poll = io_legacy_poll,
};

static const io_provider_t io_vnode_provider = {
	.capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_SEEK |
			IO_CAP_CONTROL | IO_CAP_POLL,
	.accepts_uio = io_vnode_accepts_uio,
	.submit = io_legacy_submit,
	.poll = io_legacy_poll,
};

static const io_provider_t io_newbus_provider = {
	.capabilities =
		IO_CAP_READ | IO_CAP_WRITE | IO_CAP_SEEK | IO_CAP_CONTROL,
	.submit = io_legacy_submit,
	.poll = io_legacy_poll,
};

static void
io_net_closed(entity_id_t id, u32 access)
{
	net_endpoint_t *endpoint;

	(void)access;
	endpoint = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (endpoint != NULL) {
		event_source_notify(net_endpoint_event_source(endpoint),
			EVENT_ALL);
		proc_wakeup(endpoint);
	}
}

static const io_provider_t io_net_provider = {
	.capabilities =
		IO_CAP_READ | IO_CAP_WRITE | IO_CAP_POLL | IO_CAP_STREAM,
	.submit = io_net_submit,
	.poll = io_net_poll,
	.closed = io_net_closed,
};

static u32
io_ipc_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	ipc_endpoint_t *endpoint;
	u32 events;

	endpoint = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (endpoint == NULL) {
		return (EVENT_ERR | EVENT_HUP);
	}
	if (watch != NULL &&
		event_watch_attach(watch, &endpoint->source) != 0) {
		return (EVENT_INVALID);
	}
	events = ipc_endpoint_readable(endpoint) ? EVENT_READ : 0;
	if (ipc_endpoint_writable(endpoint)) {
		events |= EVENT_WRITE;
	}
	if (ipc_endpoint_hup(endpoint)) {
		events |= EVENT_HUP;
	}
	if (info != NULL) {
		info->readable = endpoint->queue_bytes;
		info->writable =
			(events & EVENT_WRITE) != 0 ? IPC_MAX_PAYLOAD : 0;
	}
	return (events);
}

static s64
io_ipc_submit(entity_id_t id, io_request_t *request)
{
	struct api_io_info info;

	if (request->operation != IO_OP_QUERY) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (request->buffer == NULL || request->count < sizeof(info)) {
		return (-API_ERR_BAD_VALUE);
	}
	(void)io_poll(id, NULL, &info);
	memcpy(request->buffer, &info, sizeof(info));
	return (0);
}

static int
io_ipc_opened(entity_id_t id, u32 access)
{
	(void)access;
	return (ipc_endpoint_opened(entity_io_ptr(id, ENTITY_IO_PTR_BACKING)));
}

static void
io_ipc_closed(entity_id_t id, u32 access)
{
	(void)access;
	ipc_endpoint_closed(entity_io_ptr(id, ENTITY_IO_PTR_BACKING));
}

static const io_provider_t io_ipc_provider = {
	.capabilities = IO_CAP_POLL,
	.submit = io_ipc_submit,
	.poll = io_ipc_poll,
	.opened = io_ipc_opened,
	.closed = io_ipc_closed,
};

void
io_builtin_init(void)
{
	futex_io_init();
	(void)io_provider_register(ENTITY_ARCH_FILE, &io_file_provider);
	(void)io_provider_register(ENTITY_ARCH_VNODE, &io_vnode_provider);
	(void)io_provider_register(ENTITY_ARCH_NB_INTERFACE,
		&io_newbus_provider);
	(void)io_provider_register(ENTITY_ARCH_NET, &io_net_provider);
	(void)io_provider_register(ENTITY_ARCH_IPC, &io_ipc_provider);
	io_pipe_init();
}
