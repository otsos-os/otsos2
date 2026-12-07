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

/* !DEFINES!

$define %type ipc_endpoint_t as IPC endpoint state
$define %type ipc_service_t as named IPC service state
$define %type ipc_message_t as queued message owning capability escrow
$define %type process_t as process control block
$define %type ipc_waiter_t as timed IPC call waiter

$define %func ipc_message_release_handles as procedure with args ipc_message_t
	*message
$define %func ipc_endpoint_pin as function with args ipc_endpoint_t *endpoint
$define %func ipc_name_valid as function with args const char *name
$define %func ipc_service_find as function with args const char *name
$define %func ipc_endpoint_alloc as function with args int role
$define %func ipc_endpoint_free as procedure with args ipc_endpoint_t *endpoint
$define %func ipc_service_access as function with args ipc_service_t *service,
	process_t *proc
$define %func ipc_service_client as function with args ipc_service_t *service,
	u64 peer
$define %func ipc_queue_push as function with args ipc_endpoint_t *endpoint,
	const ipc_message_t *message, u32 flags, io_request_t *request
$define %func ipc_queue_pop as function with args ipc_endpoint_t *endpoint,
	ipc_message_t *message, u64 reply_to, u32 flags, io_request_t *request
$define %func ipc_queue_wait as function with args ipc_endpoint_t *endpoint, u64
	reply_to, io_request_t *request
$define %func ipc_queue_unpop as procedure with args ipc_endpoint_t *endpoint,
	const ipc_message_t *message
$define %func ipc_message_build as function with args ipc_endpoint_t *endpoint,
	ipc_message_t *out, const struct api_ipc_message *message, const void
	*payload
$define %func ipc_message_copyout as function with args const ipc_message_t
	*source, struct api_ipc_message *message, void *payload
$define %func ipc_endpoint_target as function with args ipc_endpoint_t
	*endpoint, const ipc_message_t *message
$define %func ipc_message_deliver as function with args ipc_endpoint_t
	*endpoint, ipc_message_t *queued, struct api_ipc_message *message, void
	*payload
$define %func ipc_endpoint_target_pin as function with args ipc_endpoint_t
	*endpoint, const ipc_message_t *message
$define %func ipc_waiter_alloc as function with args ipc_endpoint_t *endpoint,
	u64 deadline
$define %func ipc_waiter_release as procedure with args ipc_waiter_t *waiter
$define %type ipc_call_state_t as one active synchronous correlation record
$define %func ipc_call_find as function with args ipc_endpoint_t *, u64
$define %func ipc_call_begin as function with args ipc_endpoint_t *,
	ipc_call_state_t *
$define %func ipc_call_end as procedure with args ipc_endpoint_t *,
	ipc_call_state_t *, int
$define %func ipc_init as procedure with args void
$define %func ipc_service_create as function with args const char *name, u32
	flags, u32 mode, int *error
$define %func ipc_service_connect as function with args const char *name, u32
	flags, int *error
$define %func ipc_endpoint_retain as procedure with args ipc_endpoint_t
	*endpoint
$define %func ipc_service_client_detach_locked as function with args
	ipc_endpoint_t *endpoint
$define %func ipc_service_client_detach as procedure with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_discard as procedure with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_disconnect as procedure with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_opened as function with args ipc_endpoint_t *endpoint
$define %func ipc_endpoint_closed as procedure with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_release as procedure with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_send_body as function with args ipc_endpoint_t
	*endpoint, const struct api_ipc_message *message, const void *payload,
	io_request_t *frame
$define %func ipc_endpoint_recv_body as function with args ipc_endpoint_t
	*endpoint, struct api_ipc_message *message, void *payload, u32 flags,
	io_request_t *frame
$define %func ipc_endpoint_call_body as function with args ipc_endpoint_t
	*endpoint, const struct api_ipc_message *request, const void
	*request_payload, struct api_ipc_message *reply, void *reply_payload,
	s64 timeout_ms, io_request_t *frame
$define %func ipc_operation_begin as function with args ipc_endpoint_t
	*endpoint, io_request_t *frame, u32 operation
$define %func ipc_operation_end as function with args ipc_endpoint_t *endpoint,
	io_request_t *frame, int result
$define %func ipc_endpoint_send as function with args ipc_endpoint_t *endpoint,
	const struct api_ipc_message *message, const void *payload
$define %func ipc_endpoint_recv as function with args ipc_endpoint_t *endpoint,
	struct api_ipc_message *message, void *payload, u32 flags
$define %func ipc_endpoint_call as function with args ipc_endpoint_t *endpoint,
	const struct api_ipc_message *request, const void *request_payload,
	struct api_ipc_message *reply, void *reply_payload, s64 timeout_ms
$define %func ipc_endpoint_ctl as function with args ipc_endpoint_t *endpoint,
	u32 op, void *arg
$define %func ipc_endpoint_readable as function with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_writable as function with args ipc_endpoint_t
	*endpoint
$define %func ipc_endpoint_hup as function with args ipc_endpoint_t *endpoint
$define %func ipc_endpoint_pending as function with args ipc_endpoint_t
	*endpoint
$define %func ipc_service_peer_list as function with args ipc_endpoint_t
	*endpoint, u64 *peers, u32 max_peers, u32 *count
$define %func ipc_timer_tick as procedure with args void

*/

/* !SPACE!

$space %internal ipc_message_release_handles
$space %internal ipc_endpoint_pin
$space %internal ipc_name_valid
$space %internal ipc_service_find
$space %internal ipc_endpoint_alloc
$space %internal ipc_endpoint_free
$space %internal ipc_service_access
$space %internal ipc_service_client
$space %internal ipc_queue_push
$space %internal ipc_queue_pop
$space %internal ipc_queue_wait
$space %internal ipc_queue_unpop
$space %internal ipc_message_build
$space %internal ipc_message_copyout
$space %internal ipc_endpoint_target
$space %internal ipc_message_deliver
$space %internal ipc_endpoint_target_pin
$space %internal ipc_waiter_alloc
$space %internal ipc_waiter_release
$space %internal ipc_call_find, ipc_call_begin, ipc_call_end
$space %export ipc_init
$space %export ipc_service_create
$space %export ipc_service_connect
$space %export ipc_endpoint_retain
$space %internal ipc_service_client_detach_locked
$space %internal ipc_service_client_detach
$space %internal ipc_endpoint_discard
$space %internal ipc_endpoint_disconnect
$space %export ipc_endpoint_opened
$space %export ipc_endpoint_closed
$space %export ipc_endpoint_release
$space %internal ipc_endpoint_send_body
$space %internal ipc_endpoint_recv_body
$space %internal ipc_endpoint_call_body
$space %internal ipc_operation_begin
$space %internal ipc_operation_end
$space %export ipc_endpoint_send
$space %export ipc_endpoint_recv
$space %export ipc_endpoint_call
$space %export ipc_endpoint_ctl
$space %export ipc_endpoint_readable
$space %export ipc_endpoint_writable
$space %export ipc_endpoint_hup
$space %export ipc_endpoint_pending
$space %export ipc_service_peer_list
$space %export ipc_timer_tick

*/

#include <kernel/ipc/ipc.h>
#include <kernel/event/event.h>
#include <kernel/io/io.h>
#include <kernel/drivers/timer.h>
#include <kernel/process.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

/* Call ids occupy a separate, kernel-assigned correlation space. */
#define IPC_CALL_ID (1ULL << 63)
#define IPC_PUSH_DISCARDED 1

typedef struct ipc_call_state {
	struct ipc_call_state *next;
	u64 id;
	int reply_queued;
} ipc_call_state_t;

typedef struct ipc_waiter {
	int			used;
	int			expired;
	ipc_endpoint_t		*endpoint;
	u64			deadline;
} ipc_waiter_t;

static ipc_service_t	ipc_services[IPC_MAX_SERVICES];
static ipc_waiter_t	ipc_waiters[IPC_MAX_WAITERS];

static void
ipc_message_release_handles(ipc_message_t *message);
static int
ipc_endpoint_pin(ipc_endpoint_t *endpoint);
static ipc_call_state_t *
ipc_call_find(ipc_endpoint_t *endpoint, u64 id);

static int
ipc_name_valid(const char *name)
{
	u32	i;
	char	ch;

	if (!name || name[0] == '\0') {
		return (0);
	}
	for (i = 0; i < IPC_NAME_MAX; i++) {
		ch = name[i];
		if (ch == '\0') {
			return (i > 0);
		}
		if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
			(ch >= '0' && ch <= '9') || ch == '.' || ch == '_' ||
			ch == '-' || ch == '/') {
			continue;
		}
		return (0);
	}
	return (0);
}

static ipc_service_t *
ipc_service_find(const char *name)
{
	int	i;

	for (i = 0; i < IPC_MAX_SERVICES; i++) {
		if (ipc_services[i].used &&
			strcmp(ipc_services[i].name, name) == 0) {
			return (&ipc_services[i]);
		}
	}
	return (NULL);
}

static ipc_endpoint_t *
ipc_endpoint_alloc(int role)
{
	ipc_endpoint_t	*endpoint;

	endpoint = kmem_alloc(sizeof(*endpoint));
	if (!endpoint) {
		return (NULL);
	}
	memset(endpoint, 0, sizeof(*endpoint));
	endpoint->used = 1;
	endpoint->refcount = 1;
	endpoint->role = role;
	endpoint->next_id = 1;
	endpoint->next_call_id = 1;
	event_source_init(&endpoint->source);
	return (endpoint);
}

static void
ipc_endpoint_free(ipc_endpoint_t *endpoint)
{
	u32	i;

	if (!endpoint) {
		return;
	}
	for (i = 0; i < endpoint->queue_count; i++) {
		u32	index;

		index = (endpoint->queue_head + i) % IPC_QUEUE_MESSAGES;
		ipc_message_release_handles(&endpoint->queue[index]);
	}
	event_source_destroy(&endpoint->source);
	memset(endpoint, 0, sizeof(*endpoint));
	kmem_free(endpoint);
}

static int
ipc_service_access(ipc_service_t *service, process_t *proc)
{
	u32	bits;

	if (!service || !proc) {
		return (0);
	}
	if (proc_has_privilege(proc) || proc->euid == 0) {
		return (1);
	}
	if (proc->euid == service->owner_uid) {
		bits = (service->mode >> 6) & 7;
	} else if (proc->egid == service->owner_gid) {
		bits = (service->mode >> 3) & 7;
	} else {
		bits = service->mode & 7;
	}
	return ((bits & 6) == 6);
}

static ipc_endpoint_t *
ipc_service_client(ipc_service_t *service, u64 peer)
{
	int	i;

	if (!service || peer == 0) {
		return (NULL);
	}
	for (i = 0; i < IPC_MAX_SESSIONS; i++) {
		if (service->clients[i] &&
			service->clients[i]->peer_id == peer &&
			!service->clients[i]->closed) {
			return (service->clients[i]);
		}
	}
	return (NULL);
}

static int
ipc_queue_push(ipc_endpoint_t *endpoint, const ipc_message_t *message,
	u32 flags, io_request_t *request)
{
	ipc_call_state_t *call;
	int nonblock, error;

	nonblock = (flags & IPC_MSG_NONBLOCK) != 0 ||
		   (endpoint->flags & IPC_OPEN_NONBLOCK) != 0;
	for (;;) {
		event_lock();
		error = io_request_check(request);
		if (error == 0 && endpoint->closed) {
			error = -API_ERR_PIPE_CLOSED;
		}
		call = NULL;
		if ((message->reply_to & IPC_CALL_ID) != 0) {
			call = ipc_call_find(endpoint, message->reply_to);
			if (call == NULL || call->reply_queued) {
				event_unlock();
				return (IPC_PUSH_DISCARDED);
			}
		}
		/* Reserve a reply slot while input events remain queued. */
		if (error == 0 && (flags & IPC_MSG_EVENT) != 0 && nonblock &&
			endpoint->queue_count + endpoint->queue_reserved >=
				IPC_QUEUE_MESSAGES - 1) {
			error = -API_ERR_RETRY;
		}
		if (error != 0) {
			event_unlock();
			return (error);
		}
		if (endpoint->queue_count + endpoint->queue_reserved <
			IPC_QUEUE_MESSAGES) {
			break;
		}
		if (nonblock) {
			event_unlock();
			return (-API_ERR_RETRY);
		}
		error = io_request_sleep(request, endpoint, NULL);
		if (error != 0) {
			return (error);
		}
	}
	if (call != NULL) {
		call->reply_queued = 1;
	}
	endpoint->queue[endpoint->queue_tail] = *message;
	endpoint->queue_tail = (endpoint->queue_tail + 1) % IPC_QUEUE_MESSAGES;
	endpoint->queue_count++;
	endpoint->queue_bytes += message->length;
	event_unlock();
	proc_wakeup(endpoint);
	event_notify_ipc_change(endpoint);
	return (0);
}

static int
ipc_queue_pop(ipc_endpoint_t *endpoint, ipc_message_t *message, u64 reply_to,
	u32 flags, io_request_t *request)
{
	u32	count, i, slot, next;
	int found, nonblock, error;

	nonblock = (flags & IPC_MSG_NONBLOCK) != 0 ||
		   (endpoint->flags & IPC_OPEN_NONBLOCK) != 0;
	for (;;) {
		event_lock();
		error = io_request_check(request);
		if (error != 0) {
			event_unlock();
			return (error);
		}
		found = 0;
		count = endpoint->queue_count;
		for (i = 0; i < count; i++) {
			slot = (endpoint->queue_head + i) % IPC_QUEUE_MESSAGES;
			if (reply_to != 0 &&
				endpoint->queue[slot].reply_to != reply_to) {
				continue;
			}
			*message = endpoint->queue[slot];
			found = 1;
			break;
		}
		if (found) {
			if (i == 0) {
				endpoint->queue_head =
					(endpoint->queue_head + 1) %
					IPC_QUEUE_MESSAGES;
			} else {
				for (; i + 1 < count; i++) {
					slot = (endpoint->queue_head + i) %
					       IPC_QUEUE_MESSAGES;
					next = (slot + 1) % IPC_QUEUE_MESSAGES;
					endpoint->queue[slot] =
						endpoint->queue[next];
				}
				endpoint->queue_tail =
					(endpoint->queue_tail +
						IPC_QUEUE_MESSAGES - 1) %
					IPC_QUEUE_MESSAGES;
			}
			endpoint->queue_count--;
			endpoint->queue_reserved++;
			if (endpoint->queue_bytes >= message->length) {
				endpoint->queue_bytes -= message->length;
			} else {
				endpoint->queue_bytes = 0;
			}
			event_unlock();
			proc_wakeup(endpoint);
			event_notify_ipc_change(endpoint);
			return (0);
		}
		if (endpoint->closed) {
			event_unlock();
			return (-API_ERR_PIPE_CLOSED);
		}
		if (nonblock) {
			event_unlock();
			return (-API_ERR_RETRY);
		}
		error = io_request_sleep(request, endpoint, NULL);
		if (error != 0) {
			return (error);
		}
	}
}

static int
ipc_queue_wait(ipc_endpoint_t *endpoint, u64 reply_to, io_request_t *request)
{
	u32 i, slot;

	event_lock();
	for (i = 0; i < endpoint->queue_count; i++) {
		slot = (endpoint->queue_head + i) % IPC_QUEUE_MESSAGES;
		if (endpoint->queue[slot].reply_to == reply_to) {
			event_unlock();
			return (0);
		}
	}
	if (endpoint->closed) {
		event_unlock();
		return (-API_ERR_PIPE_CLOSED);
	}
	return (io_request_sleep(request, endpoint, NULL));
}

static void
ipc_queue_unpop(ipc_endpoint_t *endpoint, const ipc_message_t *message)
{
	endpoint->queue_head = (endpoint->queue_head + IPC_QUEUE_MESSAGES - 1) %
			       IPC_QUEUE_MESSAGES;
	endpoint->queue[endpoint->queue_head] = *message;
	endpoint->queue_count++;
	endpoint->queue_bytes += message->length;
}

static void
ipc_message_release_handles(ipc_message_t *message)
{
	entity_id_t id;
	u32 access;
	u32	i;

	if (!message) {
		return;
	}
	for (i = 0; i < message->handle_count; i++) {
		if (message->handles[i].id != 0) {
			id = message->handles[i].id;
			access = message->handles[i].access;
			message->handles[i].id = 0;
			message->handles[i].access = 0;
			io_handle_closed(id, access);
			entity_release(id);
		}
	}
	message->handle_count = 0;
}

static int
ipc_message_build(ipc_endpoint_t *endpoint, ipc_message_t *out,
	const struct api_ipc_message *message, const void *payload)
{
	process_t	*proc;
	entity_id_t	id;
	u32		access, i;
	int		ret;

	if (!endpoint || !out || !message ||
		message->length > IPC_MAX_PAYLOAD ||
		message->handle_count > IPC_MAX_HANDLES) {
		return (message != NULL &&
					message->handle_count > IPC_MAX_HANDLES
				? -API_ERR_TOO_BIG
				: -API_ERR_INVAL);
	}
	if ((message->id & IPC_CALL_ID) != 0) {
		return (-API_ERR_INVAL);
	}
	if (message->length > 0 && !payload) {
		return (-API_ERR_BAD_ADDR);
	}
	memset(out, 0, sizeof(*out));
	out->id = message->id != 0 ? message->id : endpoint->next_id++;
	if (endpoint->next_id >= IPC_CALL_ID) {
		endpoint->next_id = 1;
	}
	out->reply_to = message->reply_to;
	out->peer = endpoint->role == IPC_ENDPOINT_CLIENT ? endpoint->peer_id
							  : message->peer;
	out->opcode = message->opcode;
	out->flags = message->flags;
	out->length = message->length;
	proc = process_current();
	if (proc) {
		out->cred.pid = proc->pid;
		out->cred.uid = proc_has_privilege(proc) ? 0 : proc->euid;
		out->cred.gid = proc_has_privilege(proc) ? 0 : proc->egid;
	}
	if (out->length > 0) {
		memcpy(out->data, payload, out->length);
	}
	for (i = 0; i < message->handle_count; i++) {
		if (!proc) {
			ipc_message_release_handles(out);
			return (-API_ERR_BAD_HANDLE);
		}
		ret = entity_handle_pin(proc, message->handles[i], &id,
			&access);
		if (ret != 0) {
			ipc_message_release_handles(out);
			return (ret);
		}
		ret = io_handle_opened(id, access);
		if (ret != 0) {
			entity_release(id);
			ipc_message_release_handles(out);
			return (ret);
		}
		out->handles[i].id = id;
		out->handles[i].access = access;
		out->handle_count++;
	}
	return (0);
}

static int
ipc_message_copyout(const ipc_message_t *source,
	struct api_ipc_message *message, void *payload)
{
	int	installed[IPC_MAX_HANDLES];
	process_t	*proc;
	u32	copy_len;
	u32	i;
	int	ret;

	if (!source || !message) {
		return (-API_ERR_INVAL);
	}
	copy_len = source->length;
	if (copy_len > message->capacity) {
		if ((message->flags & IPC_MSG_TRUNC) == 0) {
			return (-API_ERR_TOO_BIG);
		}
		copy_len = message->capacity;
	}
	if (copy_len > 0 && !payload) {
		return (-API_ERR_BAD_ADDR);
	}
	if (source->handle_count > message->handle_capacity) {
		return (-API_ERR_TOO_BIG);
	}
	if (source->handle_count > 0 && !process_current()) {
		return (-API_ERR_BAD_HANDLE);
	}
	memset(installed, 0, sizeof(installed));
	proc = process_current();
	for (i = 0; i < source->handle_count; i++) {
		ret = entity_handle_alloc(proc, source->handles[i].id,
			source->handles[i].access);
		if (ret < 0) {
			while (i > 0) {
				i--;
				if (installed[i] != 0) {
					(void)entity_handle_free(proc,
						installed[i]);
				}
			}
			return (ret);
		}
		installed[i] = ret;
	}
	message->id = source->id;
	message->reply_to = source->reply_to;
	message->peer = source->peer;
	message->opcode = source->opcode;
	message->flags = source->flags;
	message->length = source->length;
	message->cred = source->cred;
	message->handle_count = source->handle_count;
	for (i = 0; i < source->handle_count; i++) {
		message->handles[i] = installed[i];
	}
	if (copy_len > 0) {
		memcpy(payload, source->data, copy_len);
	}
	return ((int)copy_len);
}

static ipc_endpoint_t *
ipc_endpoint_target(ipc_endpoint_t *endpoint, const ipc_message_t *message)
{
	if (endpoint->role == IPC_ENDPOINT_CLIENT) {
		return (endpoint->service->server);
	}
	return (ipc_service_client(endpoint->service, message->peer));
}

static int
ipc_message_deliver(ipc_endpoint_t *endpoint, ipc_message_t *queued,
	struct api_ipc_message *message, void *payload)
{
	int ret, restored;

	ret = ipc_message_copyout(queued, message, payload);
	event_lock();
	if (endpoint->queue_reserved != 0) {
		endpoint->queue_reserved--;
	}
	restored = ret == -API_ERR_TOO_BIG &&
		   __atomic_load_n(&endpoint->retired, __ATOMIC_ACQUIRE) == 0;
	if (restored) {
		ipc_queue_unpop(endpoint, queued);
	}
	event_unlock();
	proc_wakeup(endpoint);
	event_notify_ipc_change(endpoint);
	if (!restored) {
		ipc_message_release_handles(queued);
	}
	return (ret);
}

static ipc_endpoint_t *
ipc_endpoint_target_pin(ipc_endpoint_t *endpoint, const ipc_message_t *message)
{
	ipc_endpoint_t *target;

	event_lock();
	target = endpoint->service != NULL
			 ? ipc_endpoint_target(endpoint, message)
			 : NULL;
	if (target != NULL && (target->closed || !ipc_endpoint_pin(target))) {
		target = NULL;
	}
	event_unlock();
	return (target);
}

static ipc_waiter_t *
ipc_waiter_alloc(ipc_endpoint_t *endpoint, u64 deadline)
{
	int	i;

	event_lock();
	for (i = 0; i < IPC_MAX_WAITERS; i++) {
		if (!ipc_waiters[i].used) {
			memset(&ipc_waiters[i], 0, sizeof(ipc_waiters[i]));
			ipc_waiters[i].used = 1;
			ipc_waiters[i].endpoint = endpoint;
			ipc_waiters[i].deadline = deadline;
			event_unlock();
			return (&ipc_waiters[i]);
		}
	}
	event_unlock();
	return (NULL);
}

static void
ipc_waiter_release(ipc_waiter_t *waiter)
{
	if (waiter) {
		event_lock();
		memset(waiter, 0, sizeof(*waiter));
		event_unlock();
	}
}

static ipc_call_state_t *
ipc_call_find(ipc_endpoint_t *endpoint, u64 id)
{
	ipc_call_state_t *call;

	for (call = endpoint->calls; call != NULL; call = call->next) {
		if (call->id == id) {
			return (call);
		}
	}
	return (NULL);
}

static int
ipc_call_begin(ipc_endpoint_t *endpoint, ipc_call_state_t *call)
{
	event_lock();
	if (endpoint->next_call_id >= IPC_CALL_ID) {
		event_unlock();
		return (-API_ERR_BUSY);
	}
	call->id = IPC_CALL_ID | endpoint->next_call_id++;
	call->reply_queued = 0;
	call->next = endpoint->calls;
	endpoint->calls = call;
	event_unlock();
	return (0);
}

static void
ipc_call_end(ipc_endpoint_t *endpoint, ipc_call_state_t *call, int result)
{
	ipc_message_t discarded;
	ipc_call_state_t **link;
	u32 i, slot, next;
	int found;

	if (call->id == 0) {
		return;
	}
	found = 0;
	event_lock();
	for (link = &endpoint->calls; *link != NULL;
	    link = &(*link)->next) {
		if (*link == call) {
			*link = call->next;
			break;
		}
	}
	/* A reply racing cancellation must not survive the canceled call. */
	if (result < 0 && result != -API_ERR_TOO_BIG) {
		for (i = 0; i < endpoint->queue_count; i++) {
			slot = (endpoint->queue_head + i) % IPC_QUEUE_MESSAGES;
			if (endpoint->queue[slot].reply_to != call->id) {
				continue;
			}
			discarded = endpoint->queue[slot];
			for (; i + 1 < endpoint->queue_count; i++) {
				next = (slot + 1) % IPC_QUEUE_MESSAGES;
				endpoint->queue[slot] = endpoint->queue[next];
				slot = next;
			}
			endpoint->queue_tail = (endpoint->queue_tail +
			    IPC_QUEUE_MESSAGES - 1) % IPC_QUEUE_MESSAGES;
			endpoint->queue_count--;
			endpoint->queue_bytes -= discarded.length;
			found = 1;
			break;
		}
	}
	event_unlock();
	if (found) {
		ipc_message_release_handles(&discarded);
		proc_wakeup(endpoint);
		event_notify_ipc_change(endpoint);
	}
}

void
ipc_init(void)
{
	memset(ipc_services, 0, sizeof(ipc_services));
	memset(ipc_waiters, 0, sizeof(ipc_waiters));
	printk("[IPC] initialized: %d services, %d sessions/service\n",
		IPC_MAX_SERVICES, IPC_MAX_SESSIONS);
}

ipc_endpoint_t *
ipc_service_create(const char *name, u32 flags, u32 mode, int *error)
{
	ipc_endpoint_t	*endpoint;
	ipc_service_t	*service;
	process_t	*proc;
	int		i;

	if (error) {
		*error = API_ERR_INVAL;
	}
	if (!ipc_name_valid(name)) {
		return (NULL);
	}
	if (ipc_service_find(name)) {
		if (error) {
			*error = API_ERR_EXISTS;
		}
		return (NULL);
	}
	service = NULL;
	for (i = 0; i < IPC_MAX_SERVICES; i++) {
		if (!ipc_services[i].used) {
			service = &ipc_services[i];
			break;
		}
	}
	if (!service) {
		if (error) {
			*error = API_ERR_NO_SPACE;
		}
		return (NULL);
	}
	endpoint = ipc_endpoint_alloc(IPC_ENDPOINT_SERVER);
	if (!endpoint) {
		if (error) {
			*error = API_ERR_NO_MEMORY;
		}
		return (NULL);
	}
	proc = process_current();
	memset(service, 0, sizeof(*service));
	service->used = 1;
	strncpy(service->name, name, sizeof(service->name) - 1);
	service->owner_pid = proc ? proc->pid : 0;
	service->owner_uid = proc ? proc->euid : 0;
	service->owner_gid = proc ? proc->egid : 0;
	service->mode = mode & 0777;
	service->flags = flags;
	service->next_peer_id = 1;
	service->server = endpoint;
	endpoint->service = service;
	endpoint->flags = flags;
	if (error) {
		*error = 0;
	}
	return (endpoint);
}

ipc_endpoint_t *
ipc_service_connect(const char *name, u32 flags, int *error)
{
	ipc_endpoint_t	*endpoint;
	ipc_service_t	*service;
	process_t	*proc;
	int		i;

	if (error) {
		*error = API_ERR_NOT_FOUND;
	}
	if (!ipc_name_valid(name)) {
		if (error) {
			*error = API_ERR_INVAL;
		}
		return (NULL);
	}
	service = ipc_service_find(name);
	if (!service || !service->server || service->server->closed) {
		return (NULL);
	}
	proc = process_current();
	if (!ipc_service_access(service, proc)) {
		if (error) {
			*error = API_ERR_ACCESS;
		}
		return (NULL);
	}
	for (i = 0; i < IPC_MAX_SESSIONS; i++) {
		if (!service->clients[i]) {
			break;
		}
	}
	if (i == IPC_MAX_SESSIONS) {
		if (error) {
			*error = API_ERR_BUSY;
		}
		return (NULL);
	}
	endpoint = ipc_endpoint_alloc(IPC_ENDPOINT_CLIENT);
	if (!endpoint) {
		if (error) {
			*error = API_ERR_NO_MEMORY;
		}
		return (NULL);
	}
	endpoint->service = service;
	endpoint->flags = flags;
	endpoint->peer_id = service->next_peer_id++;
	if (service->next_peer_id == 0) {
		service->next_peer_id = 1;
	}
	service->clients[i] = endpoint;
	service->client_count++;
	service->server->peer_generation++;
	event_notify_ipc_change(service->server);
	if (error) {
		*error = 0;
	}
	return (endpoint);
}

static int
ipc_endpoint_pin(ipc_endpoint_t *endpoint)
{
	int references;

	if (endpoint == NULL || !endpoint->used) {
		return (0);
	}
	references = __atomic_load_n(&endpoint->refcount, __ATOMIC_ACQUIRE);
	while (references > 0 && references < 0x7FFFFFFF) {
		if (__atomic_compare_exchange_n(&endpoint->refcount,
			    &references, references + 1, 0, __ATOMIC_ACQ_REL,
			    __ATOMIC_ACQUIRE)) {
			return (1);
		}
	}
	return (0);
}

void
ipc_endpoint_retain(ipc_endpoint_t *endpoint)
{
	(void)ipc_endpoint_pin(endpoint);
}

static ipc_endpoint_t *
ipc_service_client_detach_locked(ipc_endpoint_t *endpoint)
{
	ipc_service_t	*service;
	ipc_endpoint_t *server;
	int		i;

	service = endpoint->service;
	if (!service) {
		return (NULL);
	}
	for (i = 0; i < IPC_MAX_SESSIONS; i++) {
		if (service->clients[i] == endpoint) {
			service->clients[i] = NULL;
			if (service->client_count > 0) {
				service->client_count--;
			}
			break;
		}
	}
	endpoint->service = NULL;
	server = service->server;
	if (server != NULL && ipc_endpoint_pin(server)) {
		server->peer_generation++;
	} else {
		server = NULL;
	}
	return (server);
}

static void
ipc_service_client_detach(ipc_endpoint_t *endpoint)
{
	ipc_endpoint_t *server;

	event_lock();
	server = ipc_service_client_detach_locked(endpoint);
	event_unlock();
	if (server != NULL) {
		event_notify_ipc_change(server);
		ipc_endpoint_release(server);
	}
}

static void
ipc_endpoint_discard(ipc_endpoint_t *endpoint)
{
	ipc_message_t message;
	u32 slot;

	for (;;) {
		event_lock();
		if (endpoint->queue_count == 0) {
			event_unlock();
			break;
		}
		slot = endpoint->queue_head;
		message = endpoint->queue[slot];
		memset(&endpoint->queue[slot], 0, sizeof(message));
		endpoint->queue_head = (slot + 1) % IPC_QUEUE_MESSAGES;
		endpoint->queue_count--;
		endpoint->queue_bytes -= message.length;
		event_unlock();
		ipc_message_release_handles(&message);
	}
	proc_wakeup(endpoint);
	event_notify_ipc_change(endpoint);
}

static void
ipc_endpoint_disconnect(ipc_endpoint_t *endpoint)
{
	ipc_endpoint_t *clients[IPC_MAX_SESSIONS], *server;
	ipc_service_t *service;
	int i;

	memset(clients, 0, sizeof(clients));
	server = NULL;
	event_lock();
	__atomic_store_n(&endpoint->retired, 1, __ATOMIC_RELEASE);
	endpoint->closed = 1;
	service = endpoint->service;
	if (service != NULL && endpoint->role == IPC_ENDPOINT_SERVER) {
		service->server = NULL;
		service->used = 0;
		for (i = 0; i < IPC_MAX_SESSIONS; i++) {
			clients[i] = service->clients[i];
			if (clients[i] == NULL) {
				continue;
			}
			if (!ipc_endpoint_pin(clients[i])) {
				clients[i] = NULL;
				service->clients[i] = NULL;
				continue;
			}
			clients[i]->closed = 1;
			clients[i]->service = NULL;
			service->clients[i] = NULL;
		}
		service->client_count = 0;
		endpoint->service = NULL;
	} else if (service != NULL) {
		server = ipc_service_client_detach_locked(endpoint);
	}
	event_unlock();
	if (server != NULL) {
		event_notify_ipc_change(server);
		ipc_endpoint_release(server);
	}
	for (i = 0; i < IPC_MAX_SESSIONS; i++) {
		if (clients[i] != NULL) {
			proc_wakeup(clients[i]);
			event_notify_ipc_change(clients[i]);
			ipc_endpoint_release(clients[i]);
		}
	}
	ipc_endpoint_discard(endpoint);
}

int
ipc_endpoint_opened(ipc_endpoint_t *endpoint)
{
	int error;

	if (endpoint == NULL || !endpoint->used) {
		return (-API_ERR_BAD_HANDLE);
	}
	error = 0;
	event_lock();
	if (__atomic_load_n(&endpoint->retired, __ATOMIC_ACQUIRE) != 0) {
		error = -API_ERR_BAD_HANDLE;
	} else if (endpoint->opens == 0xFFFFFFFFU) {
		error = -API_ERR_TOO_BIG;
	} else {
		endpoint->opens++;
	}
	event_unlock();
	return (error);
}

void
ipc_endpoint_closed(ipc_endpoint_t *endpoint)
{
	int final;

	if (endpoint == NULL) {
		return;
	}
	final = 0;
	event_lock();
	if (endpoint->opens != 0 && --endpoint->opens == 0) {
		final = 1;
		__atomic_store_n(&endpoint->retired, 1, __ATOMIC_RELEASE);
	}
	event_unlock();
	if (final) {
		io_closed_notify(&endpoint->retired);
		ipc_endpoint_disconnect(endpoint);
	}
}

void
ipc_endpoint_release(ipc_endpoint_t *endpoint)
{
	if (!endpoint || !endpoint->used) {
		return;
	}
	if (__atomic_sub_fetch(&endpoint->refcount, 1, __ATOMIC_ACQ_REL) > 0) {
		return;
	}
	ipc_endpoint_disconnect(endpoint);
	event_ipc_watch_release(endpoint);
	ipc_endpoint_free(endpoint);
}

static int
ipc_endpoint_send_body(ipc_endpoint_t *endpoint,
	const struct api_ipc_message *message, const void *payload,
	io_request_t *frame)
{
	ipc_message_t	queued;
	ipc_endpoint_t	*target;
	int		ret;

	if (!endpoint || endpoint->closed || !endpoint->service) {
		return (-API_ERR_PIPE_CLOSED);
	}
	ret = ipc_message_build(endpoint, &queued, message, payload);
	if (ret != 0) {
		return (ret);
	}
	target = ipc_endpoint_target_pin(endpoint, &queued);
	if (!target) {
		ipc_message_release_handles(&queued);
		return (-API_ERR_NOT_FOUND);
	}
	ret = ipc_queue_push(target, &queued, message->flags, frame);
	if (ret != 0) {
		ipc_message_release_handles(&queued);
	}
	ipc_endpoint_release(target);
	return (ret == IPC_PUSH_DISCARDED ? 0 : ret);
}

static int
ipc_endpoint_recv_body(ipc_endpoint_t *endpoint,
	struct api_ipc_message *message, void *payload, u32 flags,
	io_request_t *frame)
{
	ipc_message_t	queued;
	int		ret;

	if (!endpoint || !message) {
		return (-API_ERR_INVAL);
	}
	ret = ipc_queue_pop(endpoint, &queued, 0, flags | message->flags,
		frame);
	if (ret != 0) {
		return (ret);
	}
	return (ipc_message_deliver(endpoint, &queued, message, payload));
}

static int
ipc_endpoint_call_body(ipc_endpoint_t *endpoint,
	const struct api_ipc_message *request, const void *request_payload,
	struct api_ipc_message *reply, void *reply_payload, s64 timeout_ms,
	io_request_t *frame, ipc_call_state_t *call)
{
	ipc_message_t	queued;
	ipc_message_t	out;
	io_request_t timed;
	ipc_waiter_t	*waiter;
	ipc_endpoint_t *target;
	u64 deadline, request_id;
	int		ret;

	if (!endpoint || endpoint->role != IPC_ENDPOINT_CLIENT ||
		endpoint->closed || endpoint->service == NULL ||
		endpoint->service->server == NULL || !request || !reply) {
		return (-API_ERR_INVAL);
	}
	ret = ipc_message_build(endpoint, &out, request, request_payload);
	if (ret != 0) {
		return (ret);
	}
	ret = ipc_call_begin(endpoint, call);
	if (ret != 0) {
		ipc_message_release_handles(&out);
		return (ret);
	}
	out.flags = (out.flags & ~(IPC_MSG_REPLY | IPC_MSG_EVENT)) |
	    IPC_MSG_REQUEST;
	request_id = out.id = call->id;
	target = ipc_endpoint_target_pin(endpoint, &out);
	if (target == NULL) {
		ipc_message_release_handles(&out);
		return (-API_ERR_PIPE_CLOSED);
	}
	ret = ipc_queue_push(target, &out, request->flags, frame);
	ipc_endpoint_release(target);
	if (ret != 0) {
		ipc_message_release_handles(&out);
		return (ret);
	}
	if (timeout_ms < 0) {
		ret = ipc_queue_pop(endpoint, &queued, request_id,
			reply->flags & ~IPC_MSG_NONBLOCK, frame);
		if (ret != 0) {
			return (ret);
		}
		return (ipc_message_deliver(endpoint, &queued, reply,
			reply_payload));
	}
	if (timeout_ms == 0) {
		ret = ipc_queue_pop(endpoint, &queued, request_id,
			reply->flags | IPC_MSG_NONBLOCK, frame);
		if (ret != 0) {
			return (ret);
		}
		return (ipc_message_deliver(endpoint, &queued, reply,
			reply_payload));
	}
	ret = io_request_init(&timed, IO_OP_READ, NULL, 0, 0, timeout_ms);
	if (ret != 0) {
		return (ret);
	}
	deadline = timed.deadline;
	frame->deadline = deadline;
	waiter = ipc_waiter_alloc(endpoint, deadline);
	if (!waiter) {
		return (-API_ERR_BUSY);
	}
	for (;;) {
		ret = ipc_queue_pop(endpoint, &queued, request_id,
			reply->flags | IPC_MSG_NONBLOCK, frame);
		if (ret == 0) {
			ipc_waiter_release(waiter);
			return (ipc_message_deliver(endpoint, &queued, reply,
				reply_payload));
		}
		if (ret != -API_ERR_RETRY) {
			ipc_waiter_release(waiter);
			return (ret);
		}
		if (__atomic_load_n(&waiter->expired, __ATOMIC_ACQUIRE) ||
			timer_get_ticks() >= deadline) {
			ipc_waiter_release(waiter);
			return (-API_ERR_TIMED_OUT);
		}
		ret = ipc_queue_wait(endpoint, request_id, frame);
		if (ret != 0) {
			ipc_waiter_release(waiter);
			return (ret);
		}
	}
}

static int
ipc_operation_begin(ipc_endpoint_t *endpoint, io_request_t *frame,
	u32 operation)
{
	int error;

	if (endpoint == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	error = io_request_init(frame, operation, NULL, 0, 0, -1);
	if (error != 0) {
		return (error);
	}
	frame->closed = &endpoint->retired;
	error = io_request_begin(frame);
	if (error != 0) {
		return (error);
	}
	if (!ipc_endpoint_pin(endpoint)) {
		io_request_end(frame);
		return (-API_ERR_BAD_HANDLE);
	}
	error = io_request_check(frame);
	if (error != 0) {
		ipc_endpoint_release(endpoint);
		io_request_end(frame);
	}
	return (error);
}

static int
ipc_operation_end(ipc_endpoint_t *endpoint, io_request_t *frame, int result)
{
	__atomic_store_n(&frame->closed, NULL, __ATOMIC_RELEASE);
	ipc_endpoint_release(endpoint);
	io_request_end(frame);
	return (result);
}

int
ipc_endpoint_send(ipc_endpoint_t *endpoint,
	const struct api_ipc_message *message, const void *payload)
{
	io_request_t frame;
	int ret;

	ret = ipc_operation_begin(endpoint, &frame, IO_OP_WRITE);
	if (ret != 0) {
		return (ret);
	}
	ret = ipc_endpoint_send_body(endpoint, message, payload, &frame);
	return (ipc_operation_end(endpoint, &frame, ret));
}

int
ipc_endpoint_recv(ipc_endpoint_t *endpoint, struct api_ipc_message *message,
	void *payload, u32 flags)
{
	io_request_t frame;
	int ret;

	ret = ipc_operation_begin(endpoint, &frame, IO_OP_READ);
	if (ret != 0) {
		return (ret);
	}
	ret = ipc_endpoint_recv_body(endpoint, message, payload, flags, &frame);
	return (ipc_operation_end(endpoint, &frame, ret));
}

int
ipc_endpoint_call(ipc_endpoint_t *endpoint,
	const struct api_ipc_message *request, const void *request_payload,
	struct api_ipc_message *reply, void *reply_payload, s64 timeout_ms)
{
	io_request_t frame;
	ipc_call_state_t call;
	int ret;

	memset(&call, 0, sizeof(call));
	ret = ipc_operation_begin(endpoint, &frame, IO_OP_CONTROL);
	if (ret != 0) {
		return (ret);
	}
	ret = ipc_endpoint_call_body(endpoint, request, request_payload, reply,
		reply_payload, timeout_ms, &frame, &call);
	ipc_call_end(endpoint, &call, ret);
	return (ipc_operation_end(endpoint, &frame, ret));
}

int
ipc_endpoint_ctl(ipc_endpoint_t *endpoint, u32 op, void *arg)
{
	struct api_ipc_info	*info;
	ipc_service_t		*service;
	ipc_endpoint_t		*client;
	process_t		*proc;

	if (!endpoint || !endpoint->used) {
		return (-API_ERR_BAD_HANDLE);
	}
	service = endpoint->service;
	switch (op) {
	case IPC_CTL_GET_INFO:
		info = (struct api_ipc_info *)arg;
		if (!info) {
			return (-API_ERR_BAD_ADDR);
		}
		memset(info, 0, sizeof(*info));
		info->state = ipc_endpoint_hup(endpoint) ? IPC_STATE_HUP : 0;
		if (ipc_endpoint_readable(endpoint)) {
			info->state |= IPC_STATE_READABLE;
		}
		if (ipc_endpoint_writable(endpoint)) {
			info->state |= IPC_STATE_WRITABLE;
		}
		info->state |= endpoint->role == IPC_ENDPOINT_SERVER
				       ? IPC_STATE_SERVER
				       : IPC_STATE_CLIENT;
		info->pending_messages = endpoint->queue_count;
		info->pending_bytes = endpoint->queue_bytes;
		info->peer = endpoint->peer_id;
		if (service) {
			info->mode = service->mode;
			info->owner_pid = service->owner_pid;
			info->owner_uid = service->owner_uid;
			info->owner_gid = service->owner_gid;
			info->peer_count = service->client_count;
			strncpy(info->name, service->name,
				sizeof(info->name) - 1);
		}
		return (0);
	case IPC_CTL_SET_MODE:
		proc = process_current();
		if (!service || endpoint->role != IPC_ENDPOINT_SERVER ||
			(!proc_has_privilege(proc) &&
				proc->euid != service->owner_uid)) {
			return (-API_ERR_PERM);
		}
		service->mode = *(u32 *)arg & 0777;
		return (0);
	case IPC_CTL_DISCONNECT:
		if (endpoint->role == IPC_ENDPOINT_CLIENT) {
			ipc_service_client_detach(endpoint);
		}
		event_lock();
		endpoint->closed = 1;
		event_unlock();
		proc_wakeup(endpoint);
		event_notify_ipc_change(endpoint);
		return (0);
	case IPC_CTL_DISCONNECT_PEER:
		if (endpoint->role != IPC_ENDPOINT_SERVER || !service || !arg) {
			return (-API_ERR_BAD_VALUE);
		}
		event_lock();
		client = ipc_service_client(service, *(u64 *)arg);
		if (client != NULL && !ipc_endpoint_pin(client)) {
			client = NULL;
		}
		event_unlock();
		if (!client) {
			return (-API_ERR_NOT_FOUND);
		}
		ipc_service_client_detach(client);
		event_lock();
		client->closed = 1;
		event_unlock();
		proc_wakeup(client);
		event_notify_ipc_change(client);
		ipc_endpoint_release(client);
		return (0);
	default:
		return (-API_ERR_NOT_SUPPORTED);
	}
}

int
ipc_endpoint_readable(ipc_endpoint_t *endpoint)
{
	return (endpoint && endpoint->queue_count > 0);
}

int
ipc_endpoint_writable(ipc_endpoint_t *endpoint)
{
	ipc_endpoint_t	*target;

	if (!endpoint || endpoint->closed || !endpoint->service) {
		return (0);
	}
	if (endpoint->role == IPC_ENDPOINT_CLIENT) {
		target = endpoint->service->server;
		return (target && !target->closed &&
			target->queue_count + target->queue_reserved <
				IPC_QUEUE_MESSAGES);
	}
	return (endpoint->service->client_count > 0);
}

int
ipc_endpoint_hup(ipc_endpoint_t *endpoint)
{
	return (!endpoint || endpoint->closed || !endpoint->service ||
		(endpoint->role == IPC_ENDPOINT_CLIENT &&
			!endpoint->service->server));
}

u32
ipc_endpoint_pending(ipc_endpoint_t *endpoint)
{
	return (endpoint ? endpoint->queue_count : 0);
}

int
ipc_service_peer_list(ipc_endpoint_t *endpoint, u64 *peers, u32 max_peers,
	u32 *count)
{
	ipc_service_t	*service;
	u32		 live;
	int		 i;

	if (!endpoint || !endpoint->used ||
		endpoint->role != IPC_ENDPOINT_SERVER) {
		return (-API_ERR_PERM);
	}
	if (!count) {
		return (-API_ERR_BAD_VALUE);
	}
	service = endpoint->service;
	if (!service) {
		return (-API_ERR_BAD_VALUE);
	}
	live = 0;
	for (i = 0; i < IPC_MAX_SESSIONS; i++) {
		if (!service->clients[i] || service->clients[i]->closed) {
			continue;
		}
		if (peers != NULL && live < max_peers) {
			peers[live] = service->clients[i]->peer_id;
		}
		live++;
	}
	*count = live;
	return (0);
}

void
ipc_timer_tick(void)
{
	u64	now;
	int	i;

	now = timer_get_ticks();
	event_lock();
	for (i = 0; i < IPC_MAX_WAITERS; i++) {
		if (!ipc_waiters[i].used || ipc_waiters[i].expired ||
			now < ipc_waiters[i].deadline) {
			continue;
		}
		__atomic_store_n(&ipc_waiters[i].expired, 1, __ATOMIC_RELEASE);
		proc_wakeup(ipc_waiters[i].endpoint);
	}
	event_unlock();
}
