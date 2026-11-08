/* !DEFINES!

$define %type futex_observer_t as Entity I/O notification source for a SHM word
$define %func observer_wake as function with args event_watch_t *, u32
$define %func observer_poll as function with args entity_id_t, event_watch_t *,
	struct api_io_info *
$define %func observer_release as procedure with args entity_id_t
$define %func observer_submit as function with args entity_id_t, io_request_t *
$define %func observer_opened as function with args entity_id_t, u32
$define %func observer_closed as procedure with args entity_id_t, u32
$define %func futex_io_init as procedure with args void
$define %func futex_observer_create as function with args u64, int *

*/

/* !SPACE!

$space %internal observer_wake, observer_poll, observer_release, observer_submit
$space %internal observer_opened, observer_closed
$space %export futex_io_init, futex_observer_create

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

#include <kernel/futex_io.h>
#include <kernel/futex.h>
#include <kernel/api/api.h>
#include <kernel/event/event.h>
#include <kernel/io/io.h>
#include <kernel/useraddr.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>

typedef struct {
	event_source_t source;
	event_watch_t word_watch;
	void *binding;
	u32 opens, retired, pending;
} futex_observer_t;

static int
observer_wake(event_watch_t *watch, u32 events)
{
	futex_observer_t *observer;

	observer = watch->owner;
	if (observer->retired || (events & EVENT_READ) == 0) {
		return (0);
	}
	observer->pending = 1;
	event_source_notify(&observer->source, EVENT_READ | EVENT_READ_NORMAL);
	proc_wakeup(observer);
	return (1);
}

static u32
observer_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	futex_observer_t *observer;
	u32 events;

	observer = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (observer == NULL || observer->retired) {
		return (EVENT_HUP | EVENT_ERR);
	}
	if (watch != NULL && event_watch_attach(watch, &observer->source) != 0) {
		return (EVENT_HUP | EVENT_ERR);
	}
	events = EVENT_WRITE | EVENT_WRITE_NORMAL;
	if (observer->pending) {
		events |= EVENT_READ | EVENT_READ_NORMAL;
	}
	if (info != NULL) {
		info->capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_POLL;
		info->readable = observer->pending ? sizeof(u64) : 0;
		info->writable = sizeof(u64);
		info->extent = sizeof(u64);
	}
	return (events);
}

static void
observer_release(entity_id_t id)
{
	futex_observer_t *observer;

	observer = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (observer == NULL) {
		return;
	}
	futex_unwatch_shared(observer->binding, &observer->word_watch);
	event_lock();
	event_source_destroy(&observer->source);
	event_unlock();
	kmem_free(observer);
}

static int
observer_opened(entity_id_t id, u32 access)
{
	futex_observer_t *observer;
	int error;

	(void)access;
	observer = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (observer == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	event_lock();
	error = observer->retired ? -API_ERR_BAD_HANDLE : 0;
	if (error == 0) {
		observer->opens++;
	}
	event_unlock();
	return (error);
}

static void
observer_closed(entity_id_t id, u32 access)
{
	futex_observer_t *observer;

	(void)access;
	observer = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (observer == NULL) {
		return;
	}
	event_lock();
	if (observer->opens != 0) {
		observer->opens--;
	}
	if (observer->opens == 0 && !observer->retired) {
		observer->retired = 1;
		observer->pending = 0;
		event_source_destroy(&observer->source);
		proc_wakeup(observer);
	}
	event_unlock();
}

static s64
observer_submit(entity_id_t id, io_request_t *request)
{
	struct api_io_info information;
	futex_observer_t *observer;
	u64 value;
	int error;

	observer = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (observer == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	request->provider_closed = &observer->retired;
	if (request->operation == IO_OP_QUERY) {
		if (request->buffer == NULL ||
		    request->count < sizeof(information)) {
			return (-API_ERR_BAD_VALUE);
		}
		(void)io_poll(id, NULL, &information);
		memcpy(request->buffer, &information, sizeof(information));
		return (0);
	}
	if (request->operation != IO_OP_READ &&
	    request->operation != IO_OP_WRITE) {
		return (request->operation == IO_OP_SEEK ?
		    -API_ERR_NOT_SEEKABLE : -API_ERR_NOT_SUPPORTED);
	}
	if (request->count == 0) {
		return (0);
	}
	if (request->buffer == NULL || request->count < sizeof(value)) {
		return (-API_ERR_BAD_VALUE);
	}
	value = 0;
	if (request->operation == IO_OP_WRITE) {
		memcpy(&value, request->buffer, sizeof(value));
	}
	event_lock();
	for (;;) {
		error = io_request_check(request);
		if (error != 0) {
			event_unlock();
			return (error);
		}
		if (request->operation == IO_OP_WRITE) {
			if (value != 0) {
				observer->pending = 1;
				event_source_notify(&observer->source,
				    EVENT_READ | EVENT_READ_NORMAL);
				proc_wakeup(observer);
			}
			event_unlock();
			return (sizeof(value));
		}
		if (observer->pending) {
			observer->pending = 0;
			event_source_notify(&observer->source,
			    EVENT_READ | EVENT_READ_NORMAL);
			event_unlock();
			value = 1;
			memcpy(request->buffer, &value, sizeof(value));
			return (sizeof(value));
		}
		error = io_request_sleep(request, observer, NULL);
		if (error != 0) {
			return (error);
		}
		event_lock();
	}
}

static const io_provider_t observer_provider = {
	.capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_POLL,
	.submit = observer_submit,
	.poll = observer_poll,
	.opened = observer_opened,
	.closed = observer_closed,
};

void
futex_io_init(void)
{
	(void)entity_arch_release_register(ENTITY_ARCH_FUTEX_OBSERVER,
	    observer_release);
	(void)io_provider_register(ENTITY_ARCH_FUTEX_OBSERVER,
	    &observer_provider);
}

entity_id_t
futex_observer_create(u64 address, int *error)
{
	futex_observer_t *observer;
	entity_id_t id;

	*error = -API_ERR_BAD_ADDR;
	if ((address & (sizeof(u32) - 1)) != 0 ||
	    !is_user_address((void *)address, sizeof(u32)) ||
	    !user_range_fault_in((void *)address, sizeof(u32), 0)) {
		return (0);
	}
	*error = -API_ERR_NO_MEMORY;
	observer = kmem_calloc(1, sizeof(*observer));
	if (observer == NULL) {
		return (0);
	}
	event_source_init(&observer->source);
	event_watch_init(&observer->word_watch, observer, observer_wake,
	    EVENT_READ, 0);
	id = entity_io_create_raw(ENTITY_ARCH_FUTEX_OBSERVER, 0);
	if (id == 0) {
		kmem_free(observer);
		return (0);
	}
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, observer);
	(void)entity_set_size(id, sizeof(u64));
	*error = futex_watch_shared(address, &observer->word_watch,
	    &observer->binding);
	if (*error != 0) {
		entity_release(id);
		return (0);
	}
	return (id);
}

