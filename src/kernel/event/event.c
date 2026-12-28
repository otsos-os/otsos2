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

$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s16 as 16 bit signed
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type kqueue_t as entity-backed queue with a resource readiness source
$define %type knote_t as struct with registered event state
$define %type filter_ops_t as struct with filter callbacks vtable
$define %type process_t as struct with process control block
$define %type pipe_t as struct with pipe ring buffer
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type net_endpoint_t as native network endpoint state
$define %type ipc_endpoint_t as native IPC endpoint state

$define %func knote_filter_link as procedure with args knote_t *kn
$define %func knote_filter_unlink as procedure with args knote_t *kn
$define %func event_filter_armed as function with args s16 filter
$define %func filter_index as function with args s16 filter
$define %func filter_register as procedure with args const filter_ops_t *ops
$define %func filter_lookup as function with args s16 filter
$define %func event_lock as procedure with args void
$define %func event_lock_owned as function with args void
$define %func event_sleep_locked as procedure with args void *channel
$define %func event_unlock as procedure with args void
$define %func event_knote_retire as procedure with args knote_t *kn
$define %func event_knote_release as procedure with args knote_t *kn, u64 entity
$define %func event_knote_release_object as procedure with args knote_t *,
	struct vm_object *
$define %func proc_sleep_wait as procedure with args thread_t *td
$define %func proc_sleep_common as function with args void *channel, spin_t
	*interlock, const volatile u32 *cancelled, int interruptible
$define %func proc_sleep_interlock as procedure with args void *channel, spin_t
	*interlock
$define %func proc_sleep_interruptible as function with args void *channel,
	spin_t *interlock, const volatile u32 *cancelled
$define %func event_sleep_interruptible as function with args void *channel,
	const volatile u32 *cancelled
$define %func proc_sleep as procedure with args void *channel
$define %func proc_wakeup as procedure with args void *channel
$define %func proc_wakeup_one as procedure with args void *channel
$define %func event_init as procedure with args void
$define %func kqueue_alloc as function with args struct process *owner
$define %func kqueue_reserve as function with args kqueue_t *kq, u32 count
$define %func kqueue_create as function with args void
$define %func kqueue_destroy as function with args int kq_idx
$define %func kqueue_get as function with args int kq_idx
$define %func kqueue_drain_locked as procedure with args kqueue_t *
$define %func kqueue_entity_release as procedure with args entity_id_t entity
$define %func knote_find as function with args kqueue_t *kq, u64 ident, s16
	filter
$define %func knote_alloc as function with args kqueue_t *kq
$define %func knote_free as procedure with args kqueue_t *kq, knote_t *kn
$define %func knote_add_to_ready as procedure with args kqueue_t *kq, knote_t
	*kn
$define %func knote_remove_from_ready as procedure with args kqueue_t *kq,
	knote_t *kn
$define %func knote_ready_locked as procedure with args knote_t *kn
$define %func knote_ready as procedure with args knote_t *kn
$define %func kqueue_wakeup_locked as procedure with args kqueue_t *kq
$define %func kqueue_wakeup as procedure with args kqueue_t *kq
$define %func knote_notify_all as procedure with args s16 filter, u64 ident, u32
	fflags, s64 data
$define %func event_ipc_watch_attach as procedure with args knote_t *kn, struct
	ipc_endpoint *endpoint
$define %func event_ipc_watch_detach as procedure with args knote_t *kn
$define %func event_ipc_watch_notify as procedure with args struct ipc_endpoint
	*endpoint, u32 fflags
$define %func event_ipc_watch_release as procedure with args struct ipc_endpoint
	*endpoint
$define %func process_change as function with args kqueue_t *kq, struct kevent
	*kev, void *object
$define %func collect_events as function with args kqueue_t *kq, struct kevent
	*eventlist, int nevents
$define %func kevent_process as function with args int kq_idx, struct kevent
	*changelist, int nchanges, struct kevent *eventlist, int nevents, s64
	timeout_ms
$define %func kqueue_change as function with args kqueue_t *kq, struct kevent
	*change, void *object
$define %func kqueue_poll as function with args kqueue_t *kq, event_watch_t
	*watch
$define %func kqueue_wait as function with args kqueue_t *kq, struct kevent
	*events, int nevents, s64 timeout_ms, int interruptible
$define %func event_timer_tick as procedure with args void
$define %func cleanup_proc_cb as function with args entity_id_t id, void *ctx
$define %func event_cleanup_process as procedure with args struct process *proc
$define %func event_fork_process as procedure with args struct process *parent,
	struct process *child
$define %func event_notify_ipc_change as procedure with args struct ipc_endpoint
	*endpoint
$define %func event_notify_entity as procedure with args u64 entity, u32 fflags

*/

/* !SPACE!

$space %internal knote_filter_link
$space %internal knote_filter_unlink
$space %internal event_filter_armed
$space %internal filter_index
$space %export filter_register
$space %export filter_lookup
$space %export event_lock
$space %export event_lock_owned
$space %export event_sleep_locked
$space %export event_unlock
$space %internal event_knote_retire
$space %export event_knote_release
$space %export event_knote_release_object
$space %internal proc_sleep_wait
$space %internal proc_sleep_common
$space %export proc_sleep_interlock
$space %export proc_sleep_interruptible
$space %export event_sleep_interruptible
$space %export proc_sleep
$space %export proc_wakeup
$space %export proc_wakeup_one
$space %export event_init
$space %export kqueue_alloc
$space %export kqueue_reserve
$space %export kqueue_create
$space %export kqueue_destroy
$space %export kqueue_get
$space %internal kqueue_drain_locked
$space %export kqueue_entity_release
$space %internal knote_find
$space %internal knote_alloc
$space %internal knote_free
$space %internal knote_add_to_ready
$space %internal knote_remove_from_ready
$space %export knote_ready_locked
$space %export knote_ready
$space %export kqueue_wakeup_locked
$space %export kqueue_wakeup
$space %export knote_notify_all
$space %export event_ipc_watch_attach
$space %export event_ipc_watch_detach
$space %export event_ipc_watch_notify
$space %export event_ipc_watch_release
$space %internal process_change
$space %internal collect_events
$space %export kevent_process
$space %export kqueue_change
$space %export kqueue_poll
$space %export kqueue_wait
$space %export event_timer_tick
$space %internal cleanup_proc_cb
$space %export event_cleanup_process
$space %export event_fork_process
$space %export event_notify_ipc_change
$space %export event_notify_entity
$space %internal event_retired
$space %export event_spin

*/

#include <kernel/event/event.h>
#include <kernel/apc.h>
#include <kernel/api/api.h>
#include <kernel/ipc/ipc.h>
#include <kernel/interrupts/irq.h>
#include <kernel/drivers/timer.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/api/signal.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <kernel/scheduler/scheduler.h>
#include <kernel/panic.h>
#include <kernel/trace/trace.h>
#include <mm/kmem.h>
#include <kernel/io/io.h>
#include <mm/vm/vm_object.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

static int			event_initialized;
static const filter_ops_t	*filter_table[EVFILT_SYSCOUNT];
static spin_t event_spin = SPIN_INITIALIZER("event", LO_EVENT);
static knote_t *event_retired;

/*
 * Knotes are also kept on a per-filter list. Readiness notifications for
 * filters without a dedicated object registry (read/write/input/kbd/proc/
 * signal/entity) match on filter+ident, so they only need to walk the
 * knotes of that one filter instead of every kqueue and entity.
 */
static knote_t			*filter_knotes[EVFILT_SYSCOUNT];

static void
knote_filter_link(knote_t *kn);
static void
knote_filter_unlink(knote_t *kn);
static int
event_filter_armed(s16 filter);

static int
filter_index(s16 filter)
{
	int	idx;

	idx = -filter - 1;
	if (idx < 0 || idx >= EVFILT_SYSCOUNT) {
		return (-1);
	}
	return (idx);
}

void
filter_register(const filter_ops_t *ops)
{
	int	idx;

	idx = filter_index(ops->filter);
	if (idx < 0) {
		printk("[EVENT] filter_register: invalid "
		       "filter %d\n",
			ops->filter);
		return;
	}
	filter_table[idx] = ops;
	printk("[EVENT] registered filter '%s' "
	       "(id=%d)\n",
		ops->name, ops->filter);
}

const filter_ops_t *
filter_lookup(s16 filter)
{
	int	idx;

	idx = filter_index(filter);
	if (idx < 0) {
		return (NULL);
	}
	return (filter_table[idx]);
}

void
event_lock(void)
{
	spin_lock(&event_spin);
}

int
event_lock_owned(void)
{
	return (spin_owned(&event_spin));
}

void
event_sleep_locked(void *channel)
{
	proc_sleep_interlock(channel, &event_spin);
}

void
event_unlock(void)
{
	knote_t *retired, *next;
	entity_id_t id;
	u32 dispose;

	retired = event_retired;
	event_retired = NULL;
	spin_unlock(&event_spin);
	while (retired != NULL) {
		/* The retired flag owns this node until this batch releases it.
		 * Other CPUs can mark disposal but cannot free or relink it.
		 */
		next = retired->retired_next;
		id = retired->retired_entity;
		if (id != 0) {
			entity_release(id);
		}
		vm_object_unref(retired->retired_object);
		spin_lock(&event_spin);
		dispose = retired->dispose;
		retired->retired_entity = 0;
		retired->retired_object = NULL;
		retired->retired_next = NULL;
		retired->retired = 0;
		spin_unlock(&event_spin);
		if (dispose != 0) {
			kmem_free(retired);
		}
		retired = next;
	}
}

static void
event_knote_retire(knote_t *kn)
{
	spin_assert_owned(&event_spin, "event_knote_retire");
	if (kn->retired == 0) {
		kn->retired = 1;
		kn->retired_next = event_retired;
		event_retired = kn;
	}
}

void
event_knote_release(knote_t *kn, u64 entity)
{
	spin_assert_owned(&event_spin, "event_knote_release");
	if (entity != 0) {
		if (kn->retired_entity != 0) {
			panic("[EVENT] multiple retired pins on one note\n");
		}
		kn->retired_entity = entity;
		event_knote_retire(kn);
	}
}

void
event_knote_release_object(knote_t *kn, struct vm_object *object)
{
	spin_assert_owned(&event_spin, "event_knote_release_object");
	if (object != NULL) {
		if (kn->retired_object != NULL) {
			panic("[EVENT] multiple retired objects on one note\n");
		}
		kn->retired_object = object;
		event_knote_retire(kn);
	}
}

/*
 * The thread is already off every run queue, unlinked from its wait
 * channel and marked SLEEPING. Hand the CPU to another runnable thread
 * once; if there is none, halt until an interrupt (timer tick or a wakeup
 * from another CPU) makes this thread runnable again.
 */
static void
proc_sleep_wait(thread_t *td)
{
	__asm__ volatile("sti");
	__asm__ volatile("int %0" ::"i"(IRQ_VECTOR_YIELD) : "memory");
	__asm__ volatile("cli");
	while (__atomic_load_n(&td->wait_channel, __ATOMIC_ACQUIRE) != NULL) {
		scheduler_cpu_idle();
	}
}

static int
proc_sleep_common(void *channel, spin_t *interlock,
	const volatile u32 *cancelled, int interruptible)
{
	thread_t	*td;
	process_t *proc;
	u64		flags;
	u64		deadline;
	u32		depth;
	int error;

	td = thread_current();
	if (!td) {
		if (interlock != NULL) {
			spin_unlock(interlock);
		}
		return (-API_ERR_RETRY);
	}

	deadline = td->sleep_target_ticks;
	td->sleep_target_ticks = 0;

	/* Keep IRQs masked from publishing SLEEPING through releasing the BKL. */
	flags = 0;
	if (interlock == NULL) {
		__asm__ volatile("pushfq; pop %0; cli" : "=r"(flags)::"memory");
	}
	thread_lock();
	__atomic_store_n(&td->wait_interruptible, interruptible,
		__ATOMIC_RELEASE);
	proc = td->proc;
	error = 0;
	if (interruptible &&
		((cancelled != NULL &&
			 __atomic_load_n(cancelled, __ATOMIC_ACQUIRE) != 0) ||
			(proc != NULL &&
				(__atomic_load_n(&proc->sigpending,
					 __ATOMIC_ACQUIRE) &
					~__atomic_load_n(&proc->sigmask,
						__ATOMIC_ACQUIRE)) != 0) ||
			apc_interrupt_pending(td))) {
		error = -API_ERR_INTR;
	}
	if (error != 0) {
		__atomic_store_n(&td->wait_interruptible, 0, __ATOMIC_RELEASE);
		thread_unlock();
		if (interlock != NULL) {
			spin_unlock(interlock);
		} else {
			spin_flags_restore(flags);
		}
		return (error);
	}
	thread_sleep_enqueue(td, channel, deadline);
	thread_unlock();

	if (interlock != NULL) {
		flags = spin_unlock_nocli(interlock);
	}

	depth = smp_lock_release_all();
	witness_check_sleep("proc_sleep");
	proc_sleep_wait(td);
	if (depth != 0) {
		smp_lock_acquire_depth(depth);
	}

	/*
	 * A waker normally unlinks us; do it again so a spurious wakeup
	 * cannot leave the thread on a queue it no longer belongs to.
	 */
	thread_lock();
	thread_sleep_dequeue(td);
	__atomic_store_n(&td->wait_interruptible, 0, __ATOMIC_RELEASE);
	thread_unlock();

	thread_state_set(td, PROC_STATE_RUNNING);
	spin_flags_restore(flags);
	return (0);
}

void
proc_sleep_interlock(void *channel, spin_t *interlock)
{
	(void)proc_sleep_common(channel, interlock, NULL, 0);
}

int
proc_sleep_interruptible(void *channel, spin_t *interlock,
	const volatile u32 *cancelled)
{
	return (proc_sleep_common(channel, interlock, cancelled, 1));
}

int
event_sleep_interruptible(void *channel, const volatile u32 *cancelled)
{
	return (proc_sleep_interruptible(channel, &event_spin, cancelled));
}

void
proc_sleep(void *channel)
{
	proc_sleep_interlock(channel, NULL);
}

void
proc_wakeup(void *channel)
{
	(void)thread_wake_channel(channel, 0);
}

void
proc_wakeup_one(void *channel)
{
	(void)thread_wake_channel(channel, 1);
}

void
event_init(void)
{
	printk("[EVENT] Initializing event subsystem...\n");

	memset(filter_table, 0, sizeof(filter_table));
	memset(filter_knotes, 0, sizeof(filter_knotes));

	{
		extern const filter_ops_t filter_read_ops;
		extern const filter_ops_t filter_write_ops;
		extern const filter_ops_t filter_timer_ops;
		extern const filter_ops_t filter_proc_ops;
		extern const filter_ops_t filter_signal_ops;
		extern const filter_ops_t filter_user_ops;
		extern const filter_ops_t filter_kbd_ops;
		extern const filter_ops_t filter_ipc_ops;
		extern const filter_ops_t filter_input_ops;
		extern const filter_ops_t filter_entity_ops;
		extern const filter_ops_t filter_power_ops;
		extern const filter_ops_t filter_drm_ops;
		extern const filter_ops_t filter_poll_ops;
		extern const filter_ops_t filter_futex_ops;

		filter_register(&filter_read_ops);
		filter_register(&filter_write_ops);
		filter_register(&filter_timer_ops);
		filter_register(&filter_proc_ops);
		filter_register(&filter_signal_ops);
		filter_register(&filter_user_ops);
		filter_register(&filter_kbd_ops);
		filter_register(&filter_ipc_ops);
		filter_register(&filter_input_ops);
		filter_register(&filter_entity_ops);
		filter_register(&filter_power_ops);
		filter_register(&filter_drm_ops);
		filter_register(&filter_poll_ops);
		filter_register(&filter_futex_ops);
	}

	entity_event_set_notify(event_notify_entity);
	event_initialized = 1;
	printk("[EVENT] Event subsystem initialized\n");
}

kqueue_t *
kqueue_alloc(struct process *owner)
{
	kqueue_t	*kq;
	entity_id_t	id;

	if (!event_initialized) {
		return (NULL);
	}
	kq = kmem_calloc(1, sizeof(*kq));
	if (!kq) {
		return (NULL);
	}
	id = entity_io_create_raw(ENTITY_ARCH_KQUEUE, 0);
	if (!id) {
		kmem_free(kq);
		return (NULL);
	}
	kq->used = 1;
	kq->owner = owner;
	kq->entity = id;
	kq->entity_handle = -1;
	kq->wait_channel = kq;
	event_source_init(&kq->source);
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, kq);
	return (kq);
}

int
kqueue_reserve(kqueue_t *kq, u32 count)
{
	knote_t *allocated, *kn, *next;
	u32 missing, i;
	int error;

	if (kq == NULL || event_lock_owned()) {
		return (-API_ERR_BAD_VALUE);
	}
	event_lock();
	error = !kq->used || kq->dying ||
				(kq->owner != NULL &&
					__atomic_load_n(
						&kq->owner->resources_closing,
						__ATOMIC_ACQUIRE) != 0)
			? -API_ERR_BAD_HANDLE
			: 0;
	missing = count > kq->spare_count ? count - kq->spare_count : 0;
	event_unlock();
	if (error != 0 || missing == 0) {
		return (error);
	}
	allocated = NULL;
	for (i = 0; i < missing; i++) {
		kn = kmem_alloc(sizeof(*kn));
		if (kn == NULL) {
			error = -API_ERR_NO_MEMORY;
			break;
		}
		kn->all_next = allocated;
		allocated = kn;
	}
	if (error == 0) {
		event_lock();
		if (!kq->used || kq->dying ||
			(kq->owner != NULL &&
				__atomic_load_n(&kq->owner->resources_closing,
					__ATOMIC_ACQUIRE) != 0)) {
			error = -API_ERR_BAD_HANDLE;
		} else {
			while (allocated != NULL) {
				next = allocated->all_next;
				allocated->all_next = kq->spares;
				kq->spares = allocated;
				kq->spare_count++;
				allocated = next;
			}
		}
		event_unlock();
	}
	while (allocated != NULL) {
		next = allocated->all_next;
		kmem_free(allocated);
		allocated = next;
	}
	return (error);
}

int
kqueue_create(void)
{
	kqueue_t	*kq;
	int		handle;

	kq = kqueue_alloc(process_current());
	if (!kq) {
		return (-API_ERR_NO_MEMORY);
	}
	handle = entity_io_attach(kq->entity,
		ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE);
	if (handle < 0) {
		entity_release(kq->entity);
		return (handle);
	}
	kq->entity_handle = handle;
	trace_kqueue_create(handle, kq->owner ? kq->owner->pid : 0);
	return (handle);
}

int
kqueue_destroy(int kq_idx)
{
	process_t	*owner;
	kqueue_t	*kq;

	kq = kqueue_get(kq_idx);
	if (!kq) {
		return (-1);
	}
	owner = process_current();
	if (owner && kq->owner != owner) {
		return (-API_ERR_PERM);
	}
	return (entity_handle_free(owner, kq_idx));
}

kqueue_t *
kqueue_get(int kq_idx)
{
	process_t	*proc;
	entity_id_t	id;
	kqueue_t	*kq;
	u32		access;
	int		ret;

	proc = process_current();
	ret = entity_handle_lookup(proc, kq_idx, &id, &access);
	if (ret != 0) {
		return (NULL);
	}
	if (entity_arch(id) != ENTITY_ARCH_KQUEUE) {
		return (NULL);
	}
	kq = (kqueue_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (!kq || !kq->used) {
		return (NULL);
	}
	return (kq);
}

static void
kqueue_drain_locked(kqueue_t *kq)
{
	knote_t *kn, *next;
	const filter_ops_t *ops;

	if (kq->dying) {
		return;
	}
	kq->dying = 1;
	kq->owner = NULL;
	event_source_destroy(&kq->source);
	trace_kqueue_destroy(kq->entity_handle);
	for (kn = kq->knotes; kn != NULL; kn = next) {
		next = kn->all_next;
		ops = filter_lookup(kn->filter);
		if (ops != NULL && ops->detach != NULL) {
			ops->detach(kn);
		}
		knote_filter_unlink(kn);
		kn->used = 0;
		kn->dispose = 1;
		event_knote_retire(kn);
	}
	kq->knotes = NULL;
	kq->ready_head = NULL;
	kq->ready_tail = NULL;
	kq->ready_count = 0;
	proc_wakeup(kq->wait_channel);
}

void
kqueue_entity_release(entity_id_t entity)
{
	kqueue_t *kq;
	knote_t *spares, *next;

	kq = entity_io_ptr(entity, ENTITY_IO_PTR_BACKING);
	if (kq == NULL) {
		return;
	}
	event_lock();
	kqueue_drain_locked(kq);
	kq->used = 0;
	spares = kq->spares;
	kq->spares = NULL;
	kq->spare_count = 0;
	event_unlock();
	while (spares != NULL) {
		next = spares->all_next;
		kmem_free(spares);
		spares = next;
	}
	entity_io_set_ptr(entity, ENTITY_IO_PTR_BACKING, NULL);
	kmem_free(kq);
}

static knote_t *
knote_find(kqueue_t *kq, u64 ident, s16 filter)
{
	knote_t	*kn;

	for (kn = kq->knotes; kn != NULL; kn = kn->all_next) {
		if (kn->ident == ident && kn->filter == filter) {
			return (kn);
		}
	}
	return (NULL);
}

static knote_t *
knote_alloc(kqueue_t *kq)
{
	knote_t	*kn;

	kn = kq->spares;
	if (!kn) {
		return (NULL);
	}
	kq->spares = kn->all_next;
	kq->spare_count--;
	memset(kn, 0, sizeof(*kn));
	kn->all_next = kq->knotes;
	kq->knotes = kn;
	return (kn);
}

static void
knote_free(kqueue_t *kq, knote_t *kn)
{
	knote_t	*prev, *cur;

	prev = NULL;
	cur = kq->knotes;
	while (cur != NULL && cur != kn) {
		prev = cur;
		cur = cur->all_next;
	}
	if (cur == NULL) {
		return;
	}
	if (prev != NULL) {
		prev->all_next = kn->all_next;
	} else {
		kq->knotes = kn->all_next;
	}
	knote_filter_unlink(kn);
	kn->used = 0;
	kn->dispose = 1;
	event_knote_retire(kn);
}

static void
knote_add_to_ready(kqueue_t *kq, knote_t *kn)
{
	if (kn->pending) {
		return;
	}

	kn->pending = 1;
	kn->next = NULL;

	if (kq->ready_tail) {
		kq->ready_tail->next = kn;
		kq->ready_tail = kn;
	} else {
		kq->ready_head = kn;
		kq->ready_tail = kn;
	}
	kq->ready_count++;
	if (kq->ready_count == 1) {
		event_source_notify(&kq->source, EVENT_READ);
	}
}

static void
knote_remove_from_ready(kqueue_t *kq, knote_t *kn)
{
	knote_t	*prev, *cur;

	if (!kn->pending) {
		return;
	}

	prev = NULL;
	cur = kq->ready_head;
	while (cur) {
		if (cur == kn) {
			if (prev) {
				prev->next = kn->next;
			} else {
				kq->ready_head = kn->next;
			}
			if (kq->ready_tail == kn) {
				kq->ready_tail = prev;
			}
			kn->next = NULL;
			kn->pending = 0;
			kq->ready_count--;
			if (kq->ready_count == 0) {
				event_source_notify(&kq->source, EVENT_READ);
			}
			return;
		}
		prev = cur;
		cur = cur->next;
	}
}

void
knote_ready_locked(knote_t *kn)
{
	kqueue_t	*kq;

	if (!kn || !kn->used || kn->disabled) {
		return;
	}

	kq = kn->kq;
	if (!kq || !kq->used) {
		return;
	}

	knote_add_to_ready(kq, kn);
	kqueue_wakeup_locked(kq);
	trace_knote_ready(kn->filter, kn->ident, kn->data);
}

void
knote_ready(knote_t *kn)
{
	spin_lock(&event_spin);
	knote_ready_locked(kn);
	event_unlock();
}

void
kqueue_wakeup_locked(kqueue_t *kq)
{
	if (kq && kq->used) {
		proc_wakeup_one(kq->wait_channel);
	}
}

void
kqueue_wakeup(kqueue_t *kq)
{
	spin_lock(&event_spin);
	kqueue_wakeup_locked(kq);
	event_unlock();
}

static void
knote_filter_link(knote_t *kn)
{
	int	idx;

	idx = filter_index(kn->filter);
	if (idx < 0) {
		return;
	}
	kn->flt_index = (s16)idx;
	kn->flt_prev = NULL;
	kn->flt_next = filter_knotes[idx];
	if (filter_knotes[idx] != NULL) {
		filter_knotes[idx]->flt_prev = kn;
	}
	filter_knotes[idx] = kn;
}

static void
knote_filter_unlink(knote_t *kn)
{
	int	idx;

	idx = kn->flt_index;
	if (idx < 0 || idx >= EVFILT_SYSCOUNT) {
		return;
	}
	if (kn->flt_prev != NULL) {
		kn->flt_prev->flt_next = kn->flt_next;
	} else if (filter_knotes[idx] == kn) {
		filter_knotes[idx] = kn->flt_next;
	}
	if (kn->flt_next != NULL) {
		kn->flt_next->flt_prev = kn->flt_prev;
	}
	kn->flt_next = NULL;
	kn->flt_prev = NULL;
	kn->flt_index = -1;
}

static int
event_filter_armed(s16 filter)
{
	int	idx;
	int	locked;
	int	armed;

	idx = filter_index(filter);
	if (idx < 0) {
		return (0);
	}
	locked = spin_owned(&event_spin);
	if (!locked) {
		spin_lock(&event_spin);
	}
	armed = filter_knotes[idx] != NULL;
	if (!locked) {
		event_unlock();
	}
	return (armed);
}

void
knote_notify_all(s16 filter, u64 ident, u32 fflags, s64 data)
{
	knote_t	*kn;
	knote_t	*next;
	int	idx;
	int	locked;

	idx = filter_index(filter);
	if (idx < 0) {
		return;
	}
	locked = spin_owned(&event_spin);
	if (!locked) {
		spin_lock(&event_spin);
	}
	for (kn = filter_knotes[idx]; kn != NULL; kn = next) {
		next = kn->flt_next;
		if (!kn->used || kn->ident != ident) {
			continue;
		}
		if (fflags) {
			if (kn->sfflags != 0 && (kn->sfflags & fflags) == 0) {
				continue;
			}
			kn->fflags |= (kn->sfflags != 0)
					      ? (kn->sfflags & fflags)
					      : fflags;
		}
		if (data) {
			kn->data = data;
		}
		knote_ready_locked(kn);
	}
	if (!locked) {
		event_unlock();
	}
}

/*
 * IPC readiness is edge-driven through a per-endpoint watcher list. Only
 * the knotes registered on an endpoint are touched, so the cost of an IPC
 * message is proportional to the endpoint's waiters instead of the number
 * of processes, handles and kqueues in the whole system.
 *
 * The watcher list is protected by event_spin. attach/detach are always
 * called from the kqueue machinery with that lock held; notify/release
 * arrive from the IPC core and acquire it themselves.
 */
void
event_ipc_watch_attach(knote_t *kn, struct ipc_endpoint *endpoint)
{
	if (!kn || !endpoint) {
		return;
	}
	kn->object = endpoint;
	kn->watch_prev = NULL;
	kn->watch_next = endpoint->watchers;
	if (endpoint->watchers != NULL) {
		endpoint->watchers->watch_prev = kn;
	}
	endpoint->watchers = kn;
}

void
event_ipc_watch_detach(knote_t *kn)
{
	struct ipc_endpoint	*endpoint;

	if (!kn || kn->object == NULL) {
		return;
	}
	endpoint = (struct ipc_endpoint *)kn->object;
	if (kn->watch_prev != NULL) {
		kn->watch_prev->watch_next = kn->watch_next;
	} else if (endpoint->watchers == kn) {
		endpoint->watchers = kn->watch_next;
	}
	if (kn->watch_next != NULL) {
		kn->watch_next->watch_prev = kn->watch_prev;
	}
	kn->watch_prev = NULL;
	kn->watch_next = NULL;
	kn->object = NULL;
}

void
event_ipc_watch_notify(struct ipc_endpoint *endpoint, u32 fflags)
{
	knote_t	*kn;
	int	locked;

	if (!endpoint) {
		return;
	}
	locked = spin_owned(&event_spin);
	if (!locked) {
		spin_lock(&event_spin);
	}
	for (kn = endpoint->watchers; kn != NULL; kn = kn->watch_next) {
		if (!kn->used) {
			continue;
		}
		if (fflags != 0) {
			if (kn->sfflags != 0 && (kn->sfflags & fflags) == 0) {
				continue;
			}
			kn->fflags |= (kn->sfflags != 0)
					      ? (fflags & kn->sfflags)
					      : fflags;
		}
		knote_ready_locked(kn);
	}
	if (!locked) {
		event_unlock();
	}
}

void
event_ipc_watch_release(struct ipc_endpoint *endpoint)
{
	knote_t	*kn;
	knote_t	*next;
	int	locked;

	if (!endpoint) {
		return;
	}
	locked = spin_owned(&event_spin);
	if (!locked) {
		spin_lock(&event_spin);
	}
	for (kn = endpoint->watchers; kn != NULL; kn = next) {
		next = kn->watch_next;
		event_ipc_watch_detach(kn);
		kn->flags |= EV_EOF;
		kn->fflags = NOTE_IPC_HUP;
		kn->data = 0;
		knote_ready_locked(kn);
	}
	if (!locked) {
		event_unlock();
	}
}

static int
process_change(kqueue_t *kq, struct kevent *kev, void *object)
{
	const filter_ops_t	*ops;
	knote_t			*kn;
	int			ret, pending;

	if ((kev->flags & EV_ADD) != 0 && kq->owner != NULL &&
		__atomic_load_n(&kq->owner->resources_closing,
			__ATOMIC_ACQUIRE) != 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	ops = filter_lookup(kev->filter);
	if (!ops) {
		printk("[EVENT] unknown filter %d\n", kev->filter);
		return (-API_ERR_INVAL);
	}

	if (kev->flags & EV_DELETE) {
		kn = knote_find(kq, kev->ident, kev->filter);
		if (!kn) {
			return (-API_ERR_NOT_FOUND);
		}
		if (ops->detach) {
			ops->detach(kn);
		}
		knote_remove_from_ready(kq, kn);
		knote_free(kq, kn);
		return (0);
	}

	kn = knote_find(kq, kev->ident, kev->filter);

	if (kev->flags & EV_ADD) {
		if (kn) {
			kn->flags = kev->flags;
			kn->fflags = kev->fflags;
			kn->sfflags = kev->fflags;
			kn->data = kev->data;
			if (!(kev->flags & EV_KEEPUDATA)) {
				kn->udata = kev->udata;
			}
			if (ops->touch) {
				ops->touch(kn, kev);
			}
			if (kev->flags & EV_DISABLE) {
				kn->disabled = 1;
				knote_remove_from_ready(kq, kn);
			} else if (kev->flags & EV_ENABLE) {
				kn->disabled = 0;
			}
			if (!kn->disabled && ops->event &&
				ops->event(kn, 0) > 0) {
				knote_ready_locked(kn);
			}
		} else {
			kn = knote_alloc(kq);
			if (!kn) {
				printk("[EVENT] no memory for knote\n");
				return (-API_ERR_NO_MEMORY);
			}

			kn->used = 1;
			kn->ident = kev->ident;
			kn->filter = kev->filter;
			kn->flt_index = -1;
			knote_filter_link(kn);
			kn->flags = kev->flags;
			kn->fflags = kev->fflags;
			kn->sfflags = kev->fflags;
			kn->data = kev->data;
			kn->udata = kev->udata;
			kn->kq = kq;
			kn->object = object;

			if (kev->flags & EV_DISABLE) {
				kn->disabled = 1;
			}

			if (ops->attach) {
				ret = ops->attach(kn);
				if (ret != 0) {
					if (ops->detach) {
						ops->detach(kn);
					}
					knote_free(kq, kn);
					printk("[EVENT] filter "
					       "attach failed: %d\n",
						ret);
					return (ret);
				}
			}

			/*printk("[EVENT] added knote "
			    "ident=%llu filter=%d\n",
			    kev->ident, kev->filter);*/

			if (!kn->disabled && ops->event) {
				pending = ops->event(kn, 0);
				if (pending > 0) {
					knote_ready_locked(kn);
				}
			}
		}
		return (0);
	}

	if (kev->flags & EV_ENABLE) {
		if (!kn) {
			return (-API_ERR_NOT_FOUND);
		}
		kn->disabled = 0;
		if (ops->event) {
			pending = ops->event(kn, 0);
			if (pending > 0) {
				knote_ready_locked(kn);
			}
		}
	}

	if (kev->flags & EV_DISABLE) {
		if (!kn) {
			return (-API_ERR_NOT_FOUND);
		}
		kn->disabled = 1;
		knote_remove_from_ready(kq, kn);
	}

	return (0);
}

static int
collect_events(kqueue_t *kq, struct kevent *eventlist, int nevents)
{
	knote_t			*kn;
	const filter_ops_t	*ops;
	int			count, remaining;
	int			result, requeue;

	count = 0;
	remaining = kq->ready_count;

	while (kq->ready_head && count < nevents && remaining-- > 0) {
		kn = kq->ready_head;
		requeue = 0;

		ops = filter_lookup(kn->filter);
		if (ops && ops->event) {
			result = ops->event(kn, 1);
			if (result <= 0) {
				knote_remove_from_ready(kq, kn);
				continue;
			}
			if (result > 1) {
				requeue = 1;
			}
		}

		eventlist[count].ident = kn->ident;
		eventlist[count].filter = kn->filter;
		eventlist[count].flags = kn->flags;
		eventlist[count].fflags = kn->fflags;
		eventlist[count].data = kn->data;
		eventlist[count].udata = kn->udata;
		eventlist[count].input = kn->input;

		if (kn->filter == EVFILT_PROC && (kn->fflags & NOTE_EXIT)) {
			eventlist[count].flags |= EV_EOF;
		}

		count++;

		if (kn->flags & EV_ONESHOT) {
			if (ops && ops->detach) {
				ops->detach(kn);
			}
			knote_remove_from_ready(kq, kn);
			knote_free(kq, kn);
			continue;
		}

		if (kn->flags & EV_CLEAR) {
			kn->fflags = 0;
			kn->data = 0;
			memset(&kn->input, 0, sizeof(kn->input));
		}

		if (kn->flags & EV_DISPATCH) {
			kn->disabled = 1;
			requeue = 0;
		}

		if (requeue && !kn->disabled) {
			if (kq->ready_tail != kn) {
				kq->ready_head = kn->next;
				kn->next = NULL;
				kq->ready_tail->next = kn;
				kq->ready_tail = kn;
			}
		} else {
			knote_remove_from_ready(kq, kn);
		}
	}

	if (kq->ready_count) {
		kqueue_wakeup_locked(kq);
	}
	return (count);
}

int
kevent_process(int kq_idx, struct kevent *changelist, int nchanges,
	struct kevent *eventlist, int nevents, s64 timeout_ms)
{
	kqueue_t	*kq;
	process_t	*owner;
	entity_id_t	id;
	u32 access, required;
	int		i, count, ret, receipts;

	if (!event_initialized) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (nchanges < 0 || nevents < 0 ||
	    (nchanges != 0 && changelist == NULL) ||
	    (nevents != 0 && eventlist == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	receipts = 0;
	owner = process_current();
	ret = entity_handle_pin(owner, kq_idx, &id, &access);
	if (ret != 0) {
		return (ret);
	}
	kq = entity_arch(id) == ENTITY_ARCH_KQUEUE
		     ? entity_io_ptr(id, ENTITY_IO_PTR_BACKING)
		     : NULL;
	if (!kq || !kq->used || kq->dying) {
		entity_release(id);
		return (-API_ERR_BAD_HANDLE);
	}
	if (owner && kq->owner != owner) {
		entity_release(id);
		return (-API_ERR_PERM);
	}
	required = (nchanges > 0 ? ENTITY_ACCESS_WRITE : 0) |
		   (nevents > 0 ? ENTITY_ACCESS_READ : 0);
	if ((required & ~access) != 0) {
		entity_release(id);
		return (-API_ERR_ACCESS);
	}
	ret = kqueue_reserve(kq, nchanges > 0 ? (u32)nchanges : 0);
	if (ret != 0) {
		entity_release(id);
		return (ret);
	}
	trace_kevent_wait(kq_idx, nchanges, nevents, timeout_ms);

	spin_lock(&event_spin);
	for (i = 0; i < nchanges; i++) {
		struct kevent	*kev;

		kev = &changelist[i];
		ret = process_change(kq, kev, NULL);

		if (kev->flags & EV_RECEIPT) {
			if (nevents > 0 && eventlist) {
				eventlist[0].ident = kev->ident;
				eventlist[0].filter = kev->filter;
				eventlist[0].flags = EV_ERROR;
				eventlist[0].data = ret;
				eventlist++;
				nevents--;
				receipts++;
			}
		} else if (ret != 0 && (kev->flags & EV_ADD)) {
			if (nevents > 0 && eventlist) {
				eventlist[0].ident = kev->ident;
				eventlist[0].filter = kev->filter;
				eventlist[0].flags = EV_ERROR;
				eventlist[0].data = ret;
				eventlist++;
				nevents--;
				receipts++;
			}
		}
	}

	if (nevents <= 0) {
		event_unlock();
		entity_release(id);
		trace_kevent_return(kq_idx, receipts, timeout_ms);
		return (receipts);
	}

	event_unlock();
	count = kqueue_wait(kq, eventlist, nevents,
	    receipts != 0 ? 0 : timeout_ms, 0);
	if (count >= 0) {
		count += receipts;
	}
	entity_release(id);
	trace_kevent_return(kq_idx, count, timeout_ms);
	return (count);
}

int
kqueue_change(kqueue_t *kq, struct kevent *change, void *object)
{
	/* Caller owns event_lock and the queue's entity reference. */
	if (!kq || !kq->used || kq->dying) {
		return (-API_ERR_BAD_HANDLE);
	}
	return (process_change(kq, change, object));
}

u32
kqueue_poll(kqueue_t *kq, event_watch_t *watch)
{
	knote_t			*kn, *next;
	const filter_ops_t	*ops;

	if (!kq || kq->dying) {
		return (EVENT_HUP);
	}
	if (watch && event_watch_attach(watch, &kq->source) != 0) {
		return (EVENT_INVALID);
	}
	for (kn = kq->ready_head; kn; kn = next) {
		next = kn->next;
		ops = filter_lookup(kn->filter);
		if (ops && ops->event && ops->event(kn, 0) <= 0) {
			knote_remove_from_ready(kq, kn);
		}
	}
	return (kq->ready_count ? EVENT_READ : 0);
}

int
kqueue_wait(kqueue_t *kq, struct kevent *events, int nevents, s64 timeout_ms,
	int interruptible)
{
	io_request_t request;
	thread_t	*td;
	u64		start, ticks, elapsed, ms, frequency;
	int		count, error;

	(void)io_request_init(&request, IO_OP_QUERY, NULL, 0, 0, -1);
	error = io_request_begin(&request);
	if (error != 0) {
		return (error);
	}
	td = thread_current();
	start = timer_get_ticks();
	frequency = timer_get_frequency();
	if (!frequency) {
		frequency = 1000;
	}
	ticks = 0;
	if (timeout_ms > 0) {
		ms = (u64)timeout_ms;
		/* Saturate before multiplication and addition. */
		ticks = ms > (0x7fffffffffffffffULL - 999) / frequency
				? 0x7fffffffffffffffULL
				: (ms * frequency + 999) / 1000;
		if (!ticks) {
			ticks = 1;
		}
	}
	event_lock();
	for (;;) {
		if (!kq->used || kq->dying) {
			count = -API_ERR_BAD_HANDLE;
			break;
		}
		count = collect_events(kq, events, nevents);
		if (count || timeout_ms == 0) {
			break;
		}
		if (interruptible && signal_pending(process_current())) {
			count = -API_ERR_INTR;
			break;
		}
		elapsed = timer_get_ticks() - start;
		if (timeout_ms > 0 && elapsed >= ticks) {
			break;
		}
		if (td && timeout_ms > 0) {
			td->sleep_target_ticks =
				timer_get_ticks() + ticks - elapsed;
		}
		request.deadline = td != NULL ? td->sleep_target_ticks : 0;
		error = io_request_sleep(&request, kq->wait_channel, NULL);
		if (td) {
			td->sleep_target_ticks = 0;
		}
		event_lock();
		if (error != 0) {
			count = error == -API_ERR_TIMED_OUT ? 0 : error;
			break;
		}
	}
	event_unlock();
	io_request_end(&request);
	return (count);
}

void
event_timer_tick(void)
{
	if (!event_initialized) {
		return;
	}
	trace_event_timer_tick();

	{
		extern void filter_timer_tick(void);
		filter_timer_tick();
	}
	ipc_timer_tick();
}

struct cleanup_proc_ctx {
	process_t	*proc;
};

static int
cleanup_proc_cb(entity_id_t id, void *ctx)
{
	struct cleanup_proc_ctx	*cpc;
	kqueue_t		*kq;
	knote_t			*kn;
	const filter_ops_t	*ops;

	cpc = (struct cleanup_proc_ctx *)ctx;
	kq = (kqueue_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (!kq || !kq->used) {
		return (0);
	}

	if (kq->owner == cpc->proc) {
		kqueue_drain_locked(kq);
		return (0);
	}
	for (kn = kq->knotes; kn != NULL; kn = kn->all_next) {
		if (!kn->used || kn->filter != EVFILT_PROC ||
			kn->ident != (u64)cpc->proc->pid) {
			continue;
		}
		ops = filter_lookup(kn->filter);
		if (ops && ops->detach) {
			ops->detach(kn);
		}
	}
	return (0);
}

void
event_cleanup_process(struct process *proc)
{
	struct cleanup_proc_ctx	cpc;

	if (!proc || !event_initialized) {
		return;
	}

	if (proc->pid == 0) {
		return;
	}

	spin_lock(&event_spin);
	cpc.proc = proc;
	entity_foreach(ENTITY_ARCH_KQUEUE, 0, cleanup_proc_cb, &cpc);
	event_unlock();
}

void
event_fork_process(struct process *parent, struct process *child)
{
	if (!parent || !child || !event_initialized) {
		return;
	}

	(void)parent;
	(void)child;
}

void
event_notify_ipc_change(struct ipc_endpoint *endpoint)
{
	event_ipc_watch_notify(endpoint, NOTE_IPC_ALL);
	if (endpoint != NULL) {
		event_source_notify(&endpoint->source, EVENT_ALL);
	}
}

void
event_notify_entity(u64 entity, u32 fflags)
{
	knote_t *kn;
	u32 notes;
	int index, locked;

	if (!event_initialized) {
		return;
	}
	index = filter_index(EVFILT_ENTITY);
	locked = event_lock_owned();
	if (!locked) {
		event_lock();
	}
	for (kn = filter_knotes[index]; kn != NULL; kn = kn->flt_next) {
		if (!kn->used || kn->disabled || kn->fpriv != entity) {
			continue;
		}
		notes = kn->sfflags != 0 ? fflags & kn->sfflags : fflags;
		if (notes != 0) {
			kn->fflags |= notes;
			knote_ready_locked(kn);
		}
	}
	if (!locked) {
		event_unlock();
	}
}
