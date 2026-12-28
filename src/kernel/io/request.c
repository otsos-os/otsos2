/* !DEFINES!

$define %func io_request_begin as function with args io_request_t *request
$define %func io_request_end as procedure with args io_request_t *request
$define %func io_legacy_sleep as function with args void *channel
$define %func io_process_active as function with args const struct process *proc
$define %func io_request_clone as procedure with args io_request_t *dst, const
	io_request_t *src
$define %func io_closed_notify as procedure with args const volatile u32 *closed
$define %func io_thread_defer_retirement as function with args thread_t *thread,
	int code
$define %func io_thread_finish_retirement as procedure with args void
$define %func io_execution_enter as function with args struct io_execution *
$define %func io_execution_leave as procedure with args struct io_execution *

*/

/* !SPACE!

$space %export io_request_begin
$space %export io_request_end
$space %export io_process_active, io_legacy_sleep
$space %export io_request_clone
$space %export io_closed_notify
$space %export io_thread_defer_retirement
$space %export io_thread_finish_retirement
$space %export io_execution_enter, io_execution_leave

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

#include <kernel/api/errno.h>
#include <kernel/event/event.h>
#include <kernel/io/io.h>
#include <kernel/process.h>
#include <kernel/smp/smp.h>
#include <kernel/thread.h>

int
io_request_begin(io_request_t *request)
{
	thread_t *thread;
	int error;

	thread = request->thread;
	if (thread == NULL) {
		return (0);
	}
	error = 0;
	thread_lock();
	if (request->active_depth == 0 && request->owner != NULL &&
		__atomic_load_n(&request->owner->resources_closing,
			__ATOMIC_ACQUIRE) != 0) {
		thread_unlock();
		return (-API_ERR_BAD_HANDLE);
	}
	if (request->active_depth == 0) {
		request->owner_entity =
			request->owner != NULL ? request->owner->entity : 0;
		if (request->owner_entity != 0) {
			error = entity_pin(request->owner_entity);
		}
		if (error == 0) {
			request->next = thread->io_requests;
			thread->io_requests = request;
		}
	}
	if (error == 0) {
		request->active_depth++;
		if (thread->io_retire_pending != 0) {
			__atomic_store_n(&request->cancelled, 1,
				__ATOMIC_RELEASE);
		}
	}
	thread_unlock();
	return (error);
}

void
io_request_end(io_request_t *request)
{
	io_request_t **link;
	entity_id_t owner;
	thread_t *thread;

	thread = request->thread;
	if (thread == NULL) {
		return;
	}
	owner = 0;
	thread_lock();
	if (request->active_depth != 0 && --request->active_depth == 0) {
		link = &thread->io_requests;
		while (*link != NULL && *link != request) {
			link = &(*link)->next;
		}
		if (*link == request) {
			*link = request->next;
		}
		owner = request->owner_entity;
		request->owner_entity = 0;
		request->next = NULL;
	}
	thread_unlock();
	if (owner != 0) {
		entity_release(owner);
	}
}

int
io_legacy_sleep(void *channel)
{
	io_request_t *request;
	thread_t *thread;

	thread = thread_current();
	request = thread != NULL ? thread->io_requests : NULL;
	if (request == NULL) {
		proc_sleep(channel);
		return (0);
	}
	event_lock();
	return (io_request_sleep(request, channel, NULL));
}

int
io_process_active(const struct process *proc)
{
	thread_t *thread;
	int active;

	if (proc == NULL) {
		return (0);
	}
	active = 0;
	thread_lock();
	for (thread = proc->thread_list; thread != NULL;
		thread = thread->next) {
		if (thread->io_requests != NULL) {
			active = 1;
			break;
		}
	}
	thread_unlock();
	return (active);
}

void
io_request_clone(io_request_t *dst, const io_request_t *src)
{
	dst->owner = src->owner;
	dst->thread = src->thread;
	dst->buffer = src->buffer;
	dst->uio = src->uio;
	dst->entity = src->entity;
	dst->count = src->count;
	dst->offset = src->offset;
	dst->command = src->command;
	dst->deadline = src->deadline;
	dst->result = src->result;
	dst->operation = src->operation;
	dst->flags = src->flags;
	dst->access = src->access;
	dst->cancelled = __atomic_load_n(&src->cancelled, __ATOMIC_ACQUIRE);
	dst->closed = __atomic_load_n(&src->closed, __ATOMIC_ACQUIRE);
	dst->provider_closed =
		__atomic_load_n(&src->provider_closed, __ATOMIC_ACQUIRE);
	dst->next = NULL;
	dst->owner_entity = 0;
	dst->active_depth = 0;
	dst->wait_channel = NULL;
	dst->wait_lock = NULL;
	dst->wait_event = 0;
}

void
io_closed_notify(const volatile u32 *closed)
{
	io_request_t *request;
	thread_t *thread;
	int i, wake;

	if (closed == NULL) {
		return;
	}
	thread_lock();
	for (i = 0; i < MAX_THREADS; i++) {
		thread = &thread_table[i];
		if (!thread->used) {
			continue;
		}
		wake = 0;
		for (request = thread->io_requests; request != NULL;
			request = request->next) {
			if (__atomic_load_n(&request->closed,
				    __ATOMIC_ACQUIRE) != closed &&
				__atomic_load_n(&request->provider_closed,
					__ATOMIC_ACQUIRE) != closed) {
				continue;
			}
			__atomic_store_n(&request->cancelled, 1,
				__ATOMIC_RELEASE);
			if (__atomic_load_n(&request->wait_channel,
				    __ATOMIC_ACQUIRE) != NULL) {
				wake = 1;
			}
		}
		if (wake && thread_state_get(thread) == PROC_STATE_SLEEPING) {
			thread_wake_unit(thread);
		}
	}
	thread_unlock();
}

int
io_thread_defer_retirement(thread_t *thread, int code)
{
	io_request_t *request;
	s32 flags, process_code;
	int generic_wait;

	if (thread->io_requests == NULL) {
		return (0);
	}
	flags = 0;
	if (thread->proc != NULL && thread->proc->entity != 0 &&
		entity_get_i32(thread->proc->entity, PROC_REC_FLAGS, &flags) ==
			0 &&
		(flags & PROC_EXIT_EXITED) != 0 &&
		entity_get_i32(thread->proc->entity, PROC_REC_CODE,
			&process_code) == 0) {
		code = process_code;
	}
	thread->exit_code = code;
	thread->io_retire_pending = 1;
	generic_wait = 0;
	for (request = thread->io_requests; request != NULL;
		request = request->next) {
		__atomic_store_n(&request->cancelled, 1, __ATOMIC_RELEASE);
		if (__atomic_load_n(&request->wait_channel, __ATOMIC_ACQUIRE) !=
			NULL) {
			generic_wait = 1;
		}
	}
	/* Legacy provider waits are left for their real completion/timeout. */
	if (generic_wait && thread_state_get(thread) == PROC_STATE_SLEEPING) {
		thread_wake_unit(thread);
	}
	return (1);
}

void
io_thread_finish_retirement(void)
{
	thread_t *thread;
	int retire, code;

	thread = thread_current();
	if (thread == NULL) {
		return;
	}
	thread_lock();
	retire = thread->io_retire_pending != 0 && thread->io_requests == NULL;
	code = thread->exit_code;
	thread_unlock();
	if (retire) {
		thread_exit(code);
	}
}

int
io_execution_enter(struct io_execution *execution)
{
	io_request_t	*request;
	int		error;

	if (critical_nest() != 0) {
		return (-API_ERR_BUSY);
	}
	memset(execution, 0, sizeof(*execution));
	request = &execution->request;
	request->thread = thread_current();
	request->owner = process_current();
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	if (request->cancelled) {
		io_request_end(request);
		return (-API_ERR_INTR);
	}
	if (request->thread != NULL) {
		execution->lock_depth = smp_lock_release_all();
	}
	return (0);
}

void
io_execution_leave(struct io_execution *execution)
{
	smp_lock_acquire_depth(execution->lock_depth);
	io_request_end(&execution->request);
}
