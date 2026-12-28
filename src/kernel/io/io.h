/* !DEFINES!

$define %type io_request_t as synchronous request and interruptible wait state
$define %type io_provider_t as archetype I/O dispatch and handle lifecycle
$define %type io_transfer_fn as synchronous data transfer callback

$define %func io_init as procedure with args void
$define %func io_provider_register as function with args u16 arch, const
	io_provider_t *provider
$define %func io_provider_get as function with args u16 arch
$define %func io_request_init as function with args io_request_t *request, u32
	operation, void *buffer, u64 count, u32 flags, s64 timeout_ms
$define %func io_request_check as function with args io_request_t *request
$define %func io_request_sleep as function with args io_request_t *request, void
	*channel, spin_t *interlock
$define %func io_request_cancel as procedure with args io_request_t *request
$define %func io_position_transaction as function with args entity_id_t,
	io_request_t *, io_position_fn, void *
$define %func io_entity_request as function with args entity_id_t id,
	io_request_t *request
$define %func io_handle_request as function with args struct process *proc, int
	handle, io_request_t *request
$define %func io_handle_control as function with args struct process *proc, int
	handle, u64 command, void *user_argument
$define %func io_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func io_handle_opened as function with args entity_id_t id, u32 access
$define %func io_handle_closed as procedure with args entity_id_t id, u32 access
$define %func io_entity_release as procedure with args entity_id_t id
$define %func io_standard_init as procedure with args struct process *proc
$define %func io_standard_assign as function with args struct process *dst,
	const struct process *src, const int handles[IO_STANDARD_COUNT]
$define %func io_standard_inherit as function with args struct process *dst,
	const struct process *src
$define %func io_standard_fork as function with args struct process *dst, const
	struct process *src
$define %func io_standard_get as function with args const struct process *proc,
	int handles[IO_STANDARD_COUNT]
$define %func io_standard_pin as function with args const struct process *proc,
	u32 index, entity_id_t *id, u32 *access
$define %func io_standard_set as function with args struct process *proc, const
	int handles[IO_STANDARD_COUNT]
$define %func io_standard_adopt as function with args struct process *proc,
	const int handles[IO_STANDARD_COUNT]
$define %func api_io_request as function with args struct api_io_request
	*user_request
$define %func api_io_standard as function with args struct api_io_standard
	*user_standard
$define %func io_user_transfer as function with args struct process *proc, int
	handle, u32 operation, void *user_buffer, u32 count
$define %func io_user_entity_transfer as function with args entity_id_t id, u32
	access, void *user_buffer, u64 count, u32 operation, u32 flags, const
	volatile u32 *closed
$define %func io_user_callback_transfer as function with args io_request_t
	*request, void *user_buffer, io_transfer_fn transfer, void *context
$define %func io_user_callback_vector as function with args io_request_t
	*request, const struct api_io_vector *user_vectors, u32 vector_count,
	io_transfer_fn transfer, void *context
$define %func io_closed_notify as procedure with args const volatile u32 *closed
$define %func io_request_begin as function with args io_request_t *request
$define %func io_request_end as procedure with args io_request_t *request
$define %func io_request_clone as procedure with args io_request_t *dst, const
	io_request_t *src
$define %func io_legacy_sleep as function with args void *channel
$define %func io_process_active as function with args const struct process *proc
$define %func io_thread_defer_retirement as function with args struct thread
	*thread, int code
$define %func io_thread_finish_retirement as procedure with args void
$define %func io_execution_enter as function with args struct io_execution *
$define %func io_execution_leave as procedure with args struct io_execution *

*/

/* !SPACE!

$space %export io_init
$space %export io_provider_register
$space %export io_provider_get
$space %export io_request_init
$space %export io_request_check
$space %export io_request_sleep
$space %export io_request_cancel
$space %export io_position_transaction, io_entity_request
$space %export io_handle_request
$space %export io_handle_control
$space %export io_poll
$space %export io_handle_opened
$space %export io_handle_closed
$space %export io_entity_release
$space %export io_standard_init
$space %export io_standard_assign
$space %export io_standard_inherit
$space %export io_standard_fork
$space %export io_standard_get
$space %export io_standard_pin
$space %export io_standard_set
$space %export io_standard_adopt
$space %export api_io_request
$space %export api_io_standard
$space %export io_user_transfer
$space %export io_user_entity_transfer
$space %export io_user_callback_transfer
$space %export io_user_callback_vector
$space %export io_closed_notify
$space %export io_request_begin
$space %export io_request_end
$space %export io_request_clone
$space %export io_process_active, io_legacy_sleep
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

#ifndef KERNEL_IO_IO_H
#define KERNEL_IO_IO_H

#include <kernel/api/io_abi.h>
#include <kernel/entity/entity.h>
#include <kernel/event/poll.h>
#include <kernel/sync/sync.h>

struct process;
struct thread;

typedef struct io_request {
	struct process *owner;
	struct thread *thread;
	void *buffer;
	struct uio *uio;
	entity_id_t entity;
	u64 count, offset, command, deadline;
	s64 result;
	u32 operation, flags, access;
	volatile u32 cancelled;
	const volatile u32 *closed;
	const volatile u32 *provider_closed;
	void *wait_channel;
	spin_t *wait_lock;
	u32 wait_event;
	struct io_request *next;
	entity_id_t owner_entity;
	u32 active_depth;
} io_request_t;

struct io_execution {
	io_request_t	request;
	u32		lock_depth;
};

#define IO_CONTROL_IN 0x01U
#define IO_CONTROL_OUT 0x02U
#define IO_CONTROL_UNSUPPORTED 0xFFFFFFFFU

/* submit returns bytes transferred, a control result, or -API_ERR_*.
 * poll executes with event_lock held, must not sleep or allocate, and fills
 * optional info. opened/closed count actual handles; operation/watch pins
 * do not call them. Provider storage must outlive all published entities.
 */
typedef struct io_provider {
	u32 capabilities;
	int (*accepts_uio)(entity_id_t id);
	s64 (*submit)(entity_id_t id, io_request_t *request);
	u32 (*poll)(entity_id_t id, event_watch_t *watch,
		struct api_io_info *info);
	u32 (*control_size)(entity_id_t id, u64 command, u32 *direction);
	int (*opened)(entity_id_t id, u32 access);
	void (*closed)(entity_id_t id, u32 access);
	void (*control_complete)(entity_id_t id, io_request_t *request,
		int committed);
} io_provider_t;

typedef s64 (*io_transfer_fn)(void *context, io_request_t *request);
typedef s64 (*io_position_fn)(void *context, u64 *position,
    io_request_t *request);
s64 io_position_transaction(entity_id_t id, io_request_t *request,
    io_position_fn operation, void *context);

void
io_init(void);
int
io_provider_register(u16 arch, const io_provider_t *provider);
const io_provider_t *
io_provider_get(u16 arch);
int
io_request_init(io_request_t *request, u32 operation, void *buffer, u64 count,
	u32 flags, s64 timeout_ms);
int
io_request_check(io_request_t *request);
int
io_request_sleep(io_request_t *request, void *channel, spin_t *interlock);
void
io_request_cancel(io_request_t *request);
s64
io_entity_request(entity_id_t id, io_request_t *request);
s64
io_handle_request(struct process *proc, int handle, io_request_t *request);
int
io_handle_control(struct process *proc, int handle, u64 command,
	void *user_argument);
u32
io_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info);
int
io_handle_opened(entity_id_t id, u32 access);
void
io_handle_closed(entity_id_t id, u32 access);
void
io_entity_release(entity_id_t id);
void
io_standard_init(struct process *proc);
int
io_standard_assign(struct process *dst, const struct process *src,
	const int handles[IO_STANDARD_COUNT]);
int
io_standard_inherit(struct process *dst, const struct process *src);
int
io_standard_fork(struct process *dst, const struct process *src);
int
io_standard_get(const struct process *proc, int handles[IO_STANDARD_COUNT]);
/* Resolve under the standard lock and return a memory pin, not an open.
 * Success owns one entity reference, released with entity_release().
 */
int
io_standard_pin(const struct process *proc, u32 index, entity_id_t *id,
	u32 *access);
int
io_standard_set(struct process *proc, const int handles[IO_STANDARD_COUNT]);
/* Consume owned mapped handles, also on error. Reject closing owners unless
 * every supplied slot is closed. Callers must not supply foreign handles.
 */
int
io_standard_adopt(struct process *proc, const int handles[IO_STANDARD_COUNT]);
int
api_io_request(struct api_io_request *user_request);
int
api_io_standard(struct api_io_standard *user_standard);
int
io_user_transfer(struct process *proc, int handle, u32 operation,
	void *user_buffer, u32 count);
/* Trusted callers supply validated rights and retain closed-word storage.
 * Transfers use the shared position; IO_F_OFFSET requires api_io_request.
 */
s64
io_user_entity_transfer(entity_id_t id, u32 access, void *user_buffer,
	u64 count, u32 operation, u32 flags, const volatile u32 *closed);
/* Callback receives a cursor or a kernel buffer. Caller retains its
 * context and backing. It must not increase request->count.
 */
s64
io_user_callback_transfer(io_request_t *request, void *user_buffer,
	io_transfer_fn transfer, void *context);
s64
io_user_callback_vector(io_request_t *request,
	const struct api_io_vector *user_vectors, u32 vector_count,
	io_transfer_fn transfer, void *context);
/* Invoke after publishing final close, outside resource/event locks. */
void
io_closed_notify(const volatile u32 *closed);
int
io_request_begin(io_request_t *request);
void
io_request_end(io_request_t *request);
/* Copy operation state into a fresh nested request, not its active linkage. */
void
io_request_clone(io_request_t *dst, const io_request_t *src);
/* BKL-serialized legacy provider: caller owns no resource/event lock. */
int
io_legacy_sleep(void *channel);
int
io_process_active(const struct process *proc);
/* Caller holds thread_lock; only generic published waits are woken. */
int
io_thread_defer_retirement(struct thread *thread, int code);
void
io_thread_finish_retirement(void);
int
io_execution_enter(struct io_execution *execution);
void
io_execution_leave(struct io_execution *execution);

#endif
