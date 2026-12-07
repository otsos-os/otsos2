/* !DEFINES!

$define %type io_object_t as entity-owned opens and request-owned position

$define %func io_builtin_init as procedure with args void
$define %func io_init as procedure with args void
$define %func io_provider_register as function with args u16 arch, const
	io_provider_t *provider
$define %func io_provider_get as function with args u16 arch
$define %func io_object_get as function with args entity_id_t id
$define %func io_request_init as function with args io_request_t *request, u32
	operation, void *buffer, u64 count, u32 flags, s64 timeout_ms
$define %func io_request_check as function with args io_request_t *request
$define %func io_request_sleep as function with args io_request_t *request, void
	*channel, spin_t *interlock
$define %func io_request_cancel as procedure with args io_request_t *request
$define %func io_position_acquire as function with args io_object_t *object,
	io_request_t *request
$define %func io_position_release as procedure with args io_object_t *object,
	io_request_t *request
$define %func io_entity_request_body as function with args entity_id_t id,
	io_request_t *request
$define %func io_handle_request_body as function with args struct process *proc,
	int handle, io_request_t *request
$define %func io_position_transaction as function with args entity_id_t,
	io_request_t *, io_position_fn, void *
$define %func io_entity_request as function with args entity_id_t id,
	io_request_t *request
$define %func io_handle_request as function with args struct process *proc, int
	handle, io_request_t *request
$define %func io_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func io_handle_opened as function with args entity_id_t id, u32 access
$define %func io_handle_closed as procedure with args entity_id_t id, u32 access
$define %func io_entity_release as procedure with args entity_id_t id

*/

/* !SPACE!

$space %export io_builtin_init
$space %export io_init
$space %export io_provider_register
$space %export io_provider_get
$space %internal io_object_get
$space %export io_request_init
$space %export io_request_check
$space %export io_request_sleep
$space %export io_request_cancel
$space %internal io_position_acquire
$space %internal io_position_release
$space %internal io_entity_request_body
$space %internal io_handle_request_body
$space %export io_position_transaction, io_entity_request
$space %export io_handle_request
$space %export io_poll
$space %export io_handle_opened
$space %export io_handle_closed
$space %export io_entity_release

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
#include <kernel/apc.h>
#include <kernel/drivers/timer.h>
#include <kernel/event/event.h>
#include <kernel/io/io.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

#define IO_ENTITY_STATE_COLUMN 7

typedef struct io_object {
	spin_t position;
	io_request_t *position_owner;
	u32 opens, closed;
} io_object_t;

static const io_provider_t *io_providers[ENTITY_MAX_ARCHETYPES];
static spin_t io_provider_lock = SPIN_INITIALIZER("io_provider", LO_HANDLE);
static u32 io_initialized;

void
io_builtin_init(void);

void
io_init(void)
{
	/* Registry storage is BSS; early provider registration is preserved. */
	if (__atomic_exchange_n(&io_initialized, 1, __ATOMIC_ACQ_REL) == 0) {
		io_builtin_init();
	}
}

int
io_provider_register(u16 arch, const io_provider_t *provider)
{
	int error;

	if (arch == 0 || arch > ENTITY_ARCH_MAX || provider == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = 0;
	spin_lock(&io_provider_lock);
	if (io_providers[arch] != NULL && io_providers[arch] != provider) {
		error = -API_ERR_BUSY;
	} else {
		io_providers[arch] = provider;
	}
	spin_unlock(&io_provider_lock);
	return (error);
}

const io_provider_t *
io_provider_get(u16 arch)
{
	const io_provider_t *provider;

	if (arch == 0 || arch > ENTITY_ARCH_MAX) {
		return (NULL);
	}
	spin_lock(&io_provider_lock);
	provider = io_providers[arch];
	spin_unlock(&io_provider_lock);
	return (provider);
}

static io_object_t *
io_object_get(entity_id_t id)
{
	io_object_t *object;
	u64 previous;
	int error;

	object = entity_io_ptr(id, IO_ENTITY_STATE_COLUMN);
	if (object != NULL) {
		return (object);
	}
	object = kmem_alloc(sizeof(*object));
	if (object == NULL) {
		return (NULL);
	}
	spin_init(&object->position, "io_position", LO_BIO);
	object->position_owner = NULL;
	object->opens = object->closed = 0;
	error = entity_data_compare_exchange(id, IO_ENTITY_STATE_COLUMN, 0,
		(u64)object, &previous);
	if (error != 0 || previous != 0) {
		kmem_free(object);
		return (error == 0 ? (io_object_t *)previous : NULL);
	}
	return (object);
}

int
io_request_init(io_request_t *request, u32 operation, void *buffer, u64 count,
	u32 flags, s64 timeout_ms)
{
	u64 frequency, ticks, now;

	if (request == NULL || operation < IO_OP_READ ||
		operation > IO_OP_SEEK || (flags & ~IO_F_ALL) != 0 ||
		timeout_ms < -1) {
		return (-API_ERR_BAD_VALUE);
	}
	memset(request, 0, sizeof(*request));
	request->owner = process_current();
	request->thread = thread_current();
	request->operation = operation;
	request->buffer = buffer;
	request->count = count;
	request->flags = flags;
	if (timeout_ms == 0) {
		request->flags |= IO_F_NONBLOCK;
	} else if (timeout_ms > 0) {
		frequency = timer_get_frequency();
		if (!timer_is_initialized() || frequency == 0) {
			return (-API_ERR_NOT_SUPPORTED);
		}
		if ((u64)timeout_ms >
			(0xFFFFFFFFFFFFFFFFULL - 999) / frequency) {
			return (-API_ERR_TOO_BIG);
		}
		ticks = ((u64)timeout_ms * frequency + 999) / 1000;
		if (ticks == 0) {
			ticks = 1;
		}
		now = timer_get_ticks();
		if (ticks > 0xFFFFFFFFFFFFFFFFULL - now) {
			return (-API_ERR_TOO_BIG);
		}
		request->deadline = now + ticks;
	}
	return (0);
}

int
io_request_check(io_request_t *request)
{
	process_t *proc;
	const volatile u32 *closed, *provider_closed;

	if (request == NULL) {
		return (0);
	}
	if (__atomic_load_n(&request->cancelled, __ATOMIC_ACQUIRE) != 0) {
		return (-API_ERR_INTR);
	}
	closed = __atomic_load_n(&request->closed, __ATOMIC_ACQUIRE);
	provider_closed =
		__atomic_load_n(&request->provider_closed, __ATOMIC_ACQUIRE);
	if ((closed != NULL &&
		    __atomic_load_n(closed, __ATOMIC_ACQUIRE) != 0) ||
		(provider_closed != NULL && __atomic_load_n(provider_closed,
						    __ATOMIC_ACQUIRE) != 0)) {
		return (-API_ERR_BAD_HANDLE);
	}
	proc = request->owner;
	if (proc != NULL && __atomic_load_n(&proc->resources_closing,
				    __ATOMIC_ACQUIRE) != 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	if ((proc != NULL &&
		    (__atomic_load_n(&proc->sigpending, __ATOMIC_ACQUIRE) &
			    ~__atomic_load_n(&proc->sigmask,
				    __ATOMIC_ACQUIRE)) != 0) ||
		apc_interrupt_pending(request->thread)) {
		return (-API_ERR_INTR);
	}
	if (request->deadline != 0 && timer_get_ticks() >= request->deadline) {
		return (-API_ERR_TIMED_OUT);
	}
	return (0);
}

int
io_request_sleep(io_request_t *request, void *channel, spin_t *interlock)
{
	int error;

	/* NULL interlock means the caller owns event_lock. Both paths consume
	 * the interlock, including immediate errors. No polling wakeups.
	 */
	error = io_request_check(request);
	if (error == 0 && (request->flags & IO_F_NONBLOCK) != 0) {
		error = -API_ERR_RETRY;
	}
	if (error == 0 && request->thread == NULL) {
		error = -API_ERR_RETRY;
	}
	if (error != 0) {
		if (interlock != NULL) {
			spin_unlock(interlock);
		} else {
			event_unlock();
		}
		return (error);
	}
	__atomic_store_n(&request->wait_lock, interlock, __ATOMIC_RELEASE);
	__atomic_store_n(&request->wait_event, interlock == NULL,
		__ATOMIC_RELEASE);
	__atomic_store_n(&request->wait_channel, channel, __ATOMIC_RELEASE);
	request->thread->sleep_target_ticks = request->deadline;
	if (interlock != NULL) {
		error = proc_sleep_interruptible(channel, interlock,
			&request->cancelled);
	} else {
		error = event_sleep_interruptible(channel, &request->cancelled);
	}
	__atomic_store_n(&request->wait_channel, NULL, __ATOMIC_RELEASE);
	__atomic_store_n(&request->wait_lock, NULL, __ATOMIC_RELEASE);
	__atomic_store_n(&request->wait_event, 0, __ATOMIC_RELEASE);
	request->thread->sleep_target_ticks = 0;
	return (error != 0 ? error : io_request_check(request));
}

void
io_request_cancel(io_request_t *request)
{
	spin_t *lock;
	void *channel;
	u32 event_wait;

	/* The caller owns request lifetime and must synchronize destruction
	 * with cancellation. Only active waits publish a channel/interlock.
	 */
	__atomic_store_n(&request->cancelled, 1, __ATOMIC_RELEASE);
	lock = __atomic_load_n(&request->wait_lock, __ATOMIC_ACQUIRE);
	event_wait = __atomic_load_n(&request->wait_event, __ATOMIC_ACQUIRE);
	if (lock != NULL) {
		spin_lock(lock);
	} else if (event_wait != 0) {
		event_lock();
	} else {
		return;
	}
	channel = __atomic_load_n(&request->wait_channel, __ATOMIC_ACQUIRE);
	if (channel != NULL) {
		proc_wakeup(channel);
	}
	if (lock != NULL) {
		spin_unlock(lock);
	} else {
		event_unlock();
	}
}

static int
io_position_acquire(io_object_t *object, io_request_t *request)
{
	int error;

	for (;;) {
		spin_lock(&object->position);
		if (object->position_owner == NULL) {
			object->position_owner = request;
			spin_unlock(&object->position);
			return (0);
		}
		error = io_request_sleep(request, object, &object->position);
		if (error != 0) {
			return (error);
		}
	}
}

static void
io_position_release(io_object_t *object, io_request_t *request)
{
	spin_lock(&object->position);
	if (object->position_owner == request) {
		object->position_owner = NULL;
	}
	spin_unlock(&object->position);
	proc_wakeup(object);
}

/* Serialize compound operations that consume one open-description position. */
s64
io_position_transaction(entity_id_t id, io_request_t *request,
    io_position_fn operation, void *context)
{
	const volatile u32 *previous;
	io_object_t *object;
	u64 position;
	s64 result;
	int error;

	if (request == NULL || operation == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	error = entity_pin(id);
	if (error != 0) {
		io_request_end(request);
		return (error);
	}
	object = io_object_get(id);
	if (object == NULL) {
		entity_release(id);
		io_request_end(request);
		return (-API_ERR_NO_MEMORY);
	}
	previous = request->provider_closed;
	__atomic_store_n(&request->provider_closed, &object->closed,
	    __ATOMIC_RELEASE);
	error = io_position_acquire(object, request);
	result = error;
	if (error == 0) {
		error = io_request_check(request);
		if (error == 0) {
			error = entity_get_data(id, ENTITY_IO_DATA_OFFSET, &position);
		}
		result = error == 0 ? operation(context, &position, request) :
		    error;
		if (result >= 0) {
			(void)entity_set_data(id, ENTITY_IO_DATA_OFFSET, position);
		}
		io_position_release(object, request);
	}
	__atomic_store_n(&request->provider_closed, previous, __ATOMIC_RELEASE);
	entity_release(id);
	io_request_end(request);
	return (result);
}

static s64
io_entity_request_body(entity_id_t id, io_request_t *request)
{
	struct api_io_info info;
	const io_provider_t *provider;
	const volatile u32 *previous_closed;
	io_object_t *object;
	u64 position;
	s64 result;
	u32 capabilities;
	int error, positioned, acquired;

	if (request == NULL || (request->flags & ~IO_F_ALL) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	error = entity_pin(id);
	if (error != 0) {
		return (error);
	}
	provider = io_provider_get(entity_arch(id));
	if (provider == NULL || provider->submit == NULL) {
		entity_release(id);
		return (-API_ERR_NOT_SUPPORTED);
	}
	capabilities = provider->capabilities;
	if ((capabilities & IO_CAP_SEEK) != 0) {
		(void)io_poll(id, NULL, &info);
		capabilities = info.capabilities;
	}
	object = io_object_get(id);
	if (object == NULL) {
		entity_release(id);
		return (-API_ERR_NO_MEMORY);
	}
	request->entity = id;
	positioned = (request->flags & IO_F_OFFSET) != 0;
	if ((positioned || request->operation == IO_OP_SEEK) &&
		(capabilities & IO_CAP_SEEK) == 0) {
		entity_release(id);
		return (-API_ERR_NOT_SEEKABLE);
	}
	/* Nested requests may carry their outer provider's close word. */
	error = io_request_check(request);
	previous_closed =
		__atomic_load_n(&request->provider_closed, __ATOMIC_ACQUIRE);
	__atomic_store_n(&request->provider_closed, &object->closed,
		__ATOMIC_RELEASE);
	if (error == 0) {
		error = io_request_check(request);
	}
	acquired = 0;
	if (error == 0 && (capabilities & IO_CAP_SEEK) != 0 &&
		(request->operation == IO_OP_READ ||
			request->operation == IO_OP_WRITE ||
			request->operation == IO_OP_SEEK)) {
		error = io_position_acquire(object, request);
		if (error == 0) {
			acquired = 1;
			if (!positioned && request->operation != IO_OP_SEEK) {
				position = 0;
				error = entity_get_data(id,
					ENTITY_IO_DATA_OFFSET, &position);
				request->offset = position;
			}
		}
	}
	if (error == 0) {
		error = io_request_check(request);
	}
	result = error == 0 ? provider->submit(id, request) : error;
	if ((request->operation == IO_OP_READ ||
		    request->operation == IO_OP_WRITE) &&
		result > 0 && (u64)result > request->count) {
		result = -API_ERR_IO;
	}
	if (acquired) {
		if (result >= 0 && request->operation == IO_OP_SEEK) {
			(void)entity_set_data(id, ENTITY_IO_DATA_OFFSET,
				(u64)result);
		} else if (result > 0 && !positioned) {
			(void)entity_set_data(id, ENTITY_IO_DATA_OFFSET,
				request->offset + (u64)result);
		}
		io_position_release(object, request);
	}
	request->result = result;
	__atomic_store_n(&request->provider_closed, previous_closed,
		__ATOMIC_RELEASE);
	entity_release(id);
	return (result);
}

static s64
io_handle_request_body(struct process *proc, int handle, io_request_t *request)
{
	entity_id_t id;
	s64 result;
	u32 access, required;
	int error;

	error = entity_handle_pin(proc, handle, &id, &access);
	if (error != 0) {
		return (error);
	}
	required = request->operation == IO_OP_READ    ? ENTITY_ACCESS_READ
		   : request->operation == IO_OP_WRITE ? ENTITY_ACCESS_WRITE
						       : 0;
	if ((required & ~access) != 0) {
		entity_release(id);
		return (-API_ERR_ACCESS);
	}
	request->owner = proc;
	request->access = access;
	result = io_entity_request(id, request);
	entity_release(id);
	return (result);
}

s64
io_entity_request(entity_id_t id, io_request_t *request)
{
	s64 result;
	int error;

	if (request == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	result = io_entity_request_body(id, request);
	io_request_end(request);
	return (result);
}

s64
io_handle_request(struct process *proc, int handle, io_request_t *request)
{
	s64 result;
	int error;

	if (request == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	result = io_handle_request_body(proc, handle, request);
	io_request_end(request);
	return (result);
}

u32
io_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	const io_provider_t *provider;
	u64 offset;
	u32 events;
	int owned;

	if (info != NULL) {
		memset(info, 0, sizeof(*info));
		info->size = sizeof(*info);
	}
	provider = io_provider_get(entity_arch(id));
	if (provider == NULL) {
		return (EVENT_INVALID);
	}
	if (info != NULL) {
		info->capabilities = provider->capabilities;
	}
	owned = event_lock_owned();
	if (!owned) {
		event_lock();
	}
	events = provider->poll != NULL ? provider->poll(id, watch, info)
					: EVENT_INVALID;
	if (!owned) {
		event_unlock();
	}
	if (info != NULL) {
		info->readiness = events;
		offset = 0;
		(void)entity_get_data(id, ENTITY_IO_DATA_OFFSET, &offset);
		info->offset = offset;
	}
	return (events);
}

int
io_handle_opened(entity_id_t id, u32 access)
{
	const io_provider_t *provider;
	io_object_t *object;
	int error;

	provider = io_provider_get(entity_arch(id));
	if (provider == NULL) {
		return (0);
	}
	object = io_object_get(id);
	if (object == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	event_lock();
	object->opens++;
	__atomic_store_n(&object->closed, 0, __ATOMIC_RELEASE);
	event_unlock();
	error = provider->opened != NULL ? provider->opened(id, access) : 0;
	if (error != 0) {
		event_lock();
		object->opens--;
		__atomic_store_n(&object->closed, object->opens == 0,
			__ATOMIC_RELEASE);
		event_unlock();
	}
	return (error);
}

void
io_handle_closed(entity_id_t id, u32 access)
{
	const io_provider_t *provider;
	io_object_t *object;
	int final;

	provider = io_provider_get(entity_arch(id));
	object = entity_io_ptr(id, IO_ENTITY_STATE_COLUMN);
	final = 0;
	if (object != NULL && provider != NULL) {
		event_lock();
		if (object->opens != 0) {
			object->opens--;
		}
		if (object->opens == 0) {
			__atomic_store_n(&object->closed, 1, __ATOMIC_RELEASE);
			final = 1;
		}
		event_unlock();
		if (final) {
			io_closed_notify(&object->closed);
		}
		proc_wakeup(object);
	}
	if (provider != NULL && provider->closed != NULL) {
		provider->closed(id, access);
	}
}

void
io_entity_release(entity_id_t id)
{
	const io_provider_t *provider;
	io_object_t *object;

	provider = io_provider_get(entity_arch(id));
	if (provider == NULL) {
		return;
	}
	object = entity_io_ptr(id, IO_ENTITY_STATE_COLUMN);
	if (object != NULL) {
		(void)entity_set_data(id, IO_ENTITY_STATE_COLUMN, 0);
		kmem_free(object);
	}
}
