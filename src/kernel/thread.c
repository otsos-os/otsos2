/* !DEFINES!

$define %type u64 as 64 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type int as 32 bit signed
$define %type thread_t as struct with per-thread CPU context, stack, state
$define %type thread_snapshot_t as copied thread identity and placement
$define %type process_t as struct with process control block
$define %type registers_t as struct with CPU register snapshot
$define %type cpu_context_t as struct with saved CPU registers
$define %type fpu_context_t as aligned 512 byte FXSAVE image
$define %type u8 as 8 bit unsigned
$define %const THREAD_JOIN_SPINS as bound on thread_join waits

$define %func thread_rdmsr as function with args u32 msr
$define %func thread_wrmsr as procedure with args u32 msr, u64 value
$define %func thread_link as procedure with args process_t *proc, thread_t *td
$define %func thread_unlink as procedure with args thread_t *td
$define %func thread_fpu_init_context as procedure with args fpu_context_t *ctx
$define %func thread_fpu_save as procedure with args thread_t *td
$define %func thread_release_hook as procedure with args entity_id_t id
$define %func thread_lock as procedure with args void
$define %func thread_unlock as procedure with args void
$define %func thread_lock_held as function with args void
$define %func thread_state_set as procedure with args thread_t *td,
	process_state_t state
$define %func thread_state_get as function with args thread_t *td
$define %func thread_runq_enqueue as procedure with args thread_t *td
$define %func thread_runq_remove as procedure with args thread_t *td
$define %func thread_runq_count as function with args void
$define %func thread_runq_head as function with args void
$define %func thread_waitq_hash as function with args void *channel
$define %func thread_waitq_insert as procedure with args thread_t *td, void
	*channel
$define %func thread_waitq_remove as procedure with args thread_t *td
$define %func thread_sleep_insert as procedure with args thread_t *td, u64
	deadline
$define %func thread_sleep_remove as procedure with args thread_t *td
$define %func thread_sleep_enqueue as procedure with args thread_t *td, void
	*channel, u64 deadline
$define %func thread_sleep_dequeue as procedure with args thread_t *td
$define %func thread_wake_unit as procedure with args thread_t *td
$define %func thread_wake_channel as function with args void *channel, int one
$define %func thread_wake_deadlines as function with args u64 now
$define %func thread_wake_sleeping as procedure with args process_t *proc
$define %func thread_mark_dead as procedure with args thread_t *td
$define %func thread_has_dead as function with args void
$define %func thread_retired_dead as procedure with args void
$define %func thread_init as procedure with args void
$define %func thread_is_initialized as function with args void
$define %func thread_alloc as function with args void
$define %func thread_create_suspended as function with args process_t *proc, u64
	rip, u64 rsp, u64 cs, u64 ss
$define %func thread_publish as function with args thread_t *td
$define %func thread_create as function with args process_t *proc, u64 rip, u64
	rsp, u64 cs, u64 ss
$define %func thread_current as function with args void
$define %func thread_set_current as procedure with args thread_t *td
$define %func thread_save_context as procedure with args thread_t *td,
	registers_t *regs
$define %func thread_load_context as procedure with args thread_t *td,
	registers_t *regs
$define %func thread_load_fpu_context as procedure with args thread_t *td
$define %func thread_copy_fpu_context as procedure with args thread_t *dst,
	thread_t *src
$define %func thread_get_by_proc as function with args process_t *proc
$define %func thread_get as function with args u32 tid
$define %func thread_snapshot_get as function with args entity_id_t, u32,
	entity_id_t, thread_snapshot_t *
$define %func thread_snapshot_list as function with args entity_id_t, u32,
	thread_snapshot_t *, u32, u32 *
$define %func thread_snapshot_copy as procedure with args thread_t *,
	thread_snapshot_t *
$define %func thread_destroy as procedure with args thread_t *td
$define %func thread_clear_tid_address as procedure with args thread_t *td
$define %func thread_exit as procedure with args int code
$define %func thread_join as function with args u32 tid, int *status
$define %func thread_count_alive as function with args process_t *proc
$define %func thread_kill_all as procedure with args process_t *proc

*/

/* !SPACE!

$space %internal thread_rdmsr
$space %internal thread_wrmsr
$space %internal thread_link
$space %internal thread_unlink
$space %internal thread_fpu_init_context
$space %internal thread_fpu_save
$space %internal thread_release_hook
$space %export thread_lock
$space %export thread_unlock
$space %export thread_lock_held
$space %export thread_state_set
$space %export thread_state_get
$space %export thread_runq_enqueue
$space %export thread_runq_remove
$space %export thread_runq_count
$space %export thread_runq_head
$space %internal thread_waitq_hash
$space %internal thread_waitq_insert
$space %internal thread_waitq_remove
$space %internal thread_sleep_insert
$space %internal thread_sleep_remove
$space %export thread_sleep_enqueue
$space %export thread_sleep_dequeue
$space %export thread_wake_unit
$space %export thread_wake_channel
$space %export thread_wake_deadlines
$space %export thread_wake_sleeping
$space %export thread_mark_dead
$space %export thread_has_dead
$space %export thread_retired_dead
$space %export thread_init
$space %export thread_is_initialized
$space %export thread_alloc
$space %export thread_create_suspended
$space %export thread_publish
$space %export thread_create
$space %export thread_current
$space %export thread_set_current
$space %export thread_save_context
$space %export thread_load_context
$space %export thread_load_fpu_context
$space %export thread_copy_fpu_context
$space %export thread_get_by_proc
$space %export thread_get
$space %export thread_snapshot_get, thread_snapshot_list
$space %internal thread_snapshot_copy
$space %export thread_destroy
$space %export thread_clear_tid_address
$space %export thread_exit
$space %export thread_join
$space %export thread_count_alive
$space %export thread_kill_all

*/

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

#include <kernel/apc.h>
#include <kernel/futex.h>
#include <kernel/gdt.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/io/io.h>
#include <kernel/useraddr.h>
#include <kernel/event/event.h>
#include <kernel/entity/entity.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>
#include <mm/vm/vm_map.h>

#define	THREAD_JOIN_SPINS	100000

#define	MSR_FS_BASE	0xC0000100
#define	FPU_FCW_DEFAULT	0x037F
#define	FPU_MXCSR_DEFAULT	0x1F80
#define	FPU_MXCSR_MASK_DEFAULT	0xFFFF

static inline u64
thread_rdmsr(u32 msr)
{
	u32	low, high;

	__asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
	return (((u64)high << 32) | low);
}

static inline void
thread_wrmsr(u32 msr, u64 value)
{
	u32	low, high;

	low = (u32)value;
	high = (u32)(value >> 32);
	__asm__ volatile("wrmsr" : : "c"(msr), "a"(low), "d"(high));
}

thread_block_t	thread_block;
u32		next_tid = 1;
static int	thread_initialized = 0;
static volatile int	thread_dead_pending;
static spin_t	thread_spin = SPIN_INITIALIZER("thread", LO_THREAD);

static thread_t	*thread_runq_head_ptr;
static thread_t	*thread_runq_tail_ptr;
static u32	thread_runq_length;
static thread_t	*thread_waitq[THREAD_WAITQ_BUCKETS];
static thread_t	*thread_sleep_head;

static void
thread_link(process_t *proc, thread_t *td);
static void
thread_unlink(thread_t *td);
static void
thread_fpu_init_context(fpu_context_t *ctx);
static void
thread_fpu_save(thread_t *td);
static void
thread_release_hook(entity_id_t id);

void
thread_lock(void)
{
	spin_lock(&thread_spin);
}

void
thread_unlock(void)
{
	spin_unlock(&thread_spin);
}

int
thread_lock_held(void)
{
	return (spin_owned(&thread_spin));
}

void
thread_state_set(thread_t *td, process_state_t state)
{
	if (!td) {
		return;
	}
	__atomic_store_n(&td->state, state, __ATOMIC_RELEASE);
}

process_state_t
thread_state_get(thread_t *td)
{
	if (!td) {
		return (PROC_STATE_UNUSED);
	}
	return (__atomic_load_n(&td->state, __ATOMIC_ACQUIRE));
}

void
thread_runq_enqueue(thread_t *td)
{
	if (!td || td->rq_queued ||
	    thread_state_get(td) != PROC_STATE_RUNNABLE) {
		return;
	}
	td->rq_next = NULL;
	if (thread_runq_tail_ptr != NULL) {
		thread_runq_tail_ptr->rq_next = td;
	} else {
		thread_runq_head_ptr = td;
	}
	thread_runq_tail_ptr = td;
	td->rq_queued = 1;
	thread_runq_length++;
}

void
thread_runq_remove(thread_t *td)
{
	thread_t	*cur;
	thread_t	*prev;

	if (!td || !td->rq_queued) {
		return;
	}
	prev = NULL;
	cur = thread_runq_head_ptr;
	while (cur != NULL && cur != td) {
		prev = cur;
		cur = cur->rq_next;
	}
	if (cur == td) {
		thread_runq_length--;
		if (prev != NULL) {
			prev->rq_next = td->rq_next;
		} else {
			thread_runq_head_ptr = td->rq_next;
		}
		if (thread_runq_tail_ptr == td) {
			thread_runq_tail_ptr = prev;
		}
	}
	td->rq_next = NULL;
	td->rq_queued = 0;
}

u32
thread_runq_count(void)
{
	u32 count;

	thread_lock();
	count = thread_runq_length;
	thread_unlock();
	return (count);
}

thread_t *
thread_runq_head(void)
{
	return (thread_runq_head_ptr);
}

static u32
thread_waitq_hash(void *channel)
{
	return ((u32)(((u64)channel >> 4) & (THREAD_WAITQ_BUCKETS - 1)));
}

static void
thread_waitq_insert(thread_t *td, void *channel)
{
	u32	bucket;

	bucket = thread_waitq_hash(channel);
	td->wq_bucket = bucket;
	td->wq_prev = NULL;
	td->wq_next = thread_waitq[bucket];
	if (thread_waitq[bucket] != NULL) {
		thread_waitq[bucket]->wq_prev = td;
	}
	thread_waitq[bucket] = td;
	td->wq_queued = 1;
}

static void
thread_waitq_remove(thread_t *td)
{
	u32	bucket;

	if (!td->wq_queued) {
		return;
	}
	bucket = td->wq_bucket;
	if (td->wq_prev != NULL) {
		td->wq_prev->wq_next = td->wq_next;
	} else if (thread_waitq[bucket] == td) {
		thread_waitq[bucket] = td->wq_next;
	}
	if (td->wq_next != NULL) {
		td->wq_next->wq_prev = td->wq_prev;
	}
	td->wq_next = NULL;
	td->wq_prev = NULL;
	td->wq_queued = 0;
}

static void
thread_sleep_insert(thread_t *td, u64 deadline)
{
	thread_t	*cur;
	thread_t	*prev;

	td->sleep_target_ticks = deadline;
	td->sleep_queued = 1;
	prev = NULL;
	cur = thread_sleep_head;
	while (cur != NULL && cur->sleep_target_ticks <= deadline) {
		prev = cur;
		cur = cur->sleep_next;
	}
	td->sleep_prev = prev;
	td->sleep_next = cur;
	if (prev != NULL) {
		prev->sleep_next = td;
	} else {
		thread_sleep_head = td;
	}
	if (cur != NULL) {
		cur->sleep_prev = td;
	}
}

static void
thread_sleep_remove(thread_t *td)
{
	if (!td->sleep_queued) {
		return;
	}
	if (td->sleep_prev != NULL) {
		td->sleep_prev->sleep_next = td->sleep_next;
	} else if (thread_sleep_head == td) {
		thread_sleep_head = td->sleep_next;
	}
	if (td->sleep_next != NULL) {
		td->sleep_next->sleep_prev = td->sleep_prev;
	}
	td->sleep_next = NULL;
	td->sleep_prev = NULL;
	td->sleep_queued = 0;
	td->sleep_target_ticks = 0;
}

void
thread_sleep_enqueue(thread_t *td, void *channel, u64 deadline)
{
	__atomic_store_n(&td->wait_channel, channel, __ATOMIC_RELEASE);
	thread_waitq_insert(td, channel);
	if (deadline != 0) {
		thread_sleep_insert(td, deadline);
	}
	thread_state_set(td, PROC_STATE_SLEEPING);
}

void
thread_sleep_dequeue(thread_t *td)
{
	thread_sleep_remove(td);
	thread_waitq_remove(td);
	__atomic_store_n(&td->wait_channel, NULL, __ATOMIC_RELEASE);
}

void
thread_wake_unit(thread_t *td)
{
	if (td == NULL) {
		return;
	}
	thread_sleep_dequeue(td);
	if (!td->used || thread_state_get(td) != PROC_STATE_SLEEPING) {
		return;
	}
	thread_state_set(td, PROC_STATE_RUNNABLE);
	thread_runq_enqueue(td);
}

int
thread_wake_channel(void *channel, int one)
{
	thread_t	*td;
	thread_t	*next;
	u32		bucket;
	int		woken;

	if (channel == NULL) {
		return (0);
	}
	woken = 0;
	bucket = thread_waitq_hash(channel);
	thread_lock();
	for (td = thread_waitq[bucket]; td != NULL; td = next) {
		next = td->wq_next;
		if (__atomic_load_n(&td->wait_channel, __ATOMIC_ACQUIRE) !=
			channel) {
			continue;
		}
		thread_wake_unit(td);
		woken++;
		if (one) {
			break;
		}
	}
	thread_unlock();
	return (woken);
}

int
thread_wake_deadlines(u64 now)
{
	thread_t	*td;
	int		woken;

	woken = 0;
	thread_lock();
	while ((td = thread_sleep_head) != NULL &&
		td->sleep_target_ticks != 0 && td->sleep_target_ticks <= now) {
		thread_wake_unit(td);
		woken++;
	}
	thread_unlock();
	return (woken);
}

void
thread_wake_sleeping(process_t *proc)
{
	thread_t	*td;
	thread_t	*next;

	if (!proc) {
		return;
	}
	thread_lock();
	for (td = proc->thread_list; td != NULL; td = next) {
		next = td->next;
		if (td->used && thread_state_get(td) == PROC_STATE_SLEEPING) {
			thread_wake_unit(td);
		}
	}
	thread_unlock();
}

void
thread_mark_dead(thread_t *td)
{
	if (!td) {
		return;
	}
	thread_lock();
	if (io_thread_defer_retirement(td, td->exit_code)) {
		thread_unlock();
		return;
	}
	if (thread_state_get(td) != PROC_STATE_TERMINATED) {
		if (__atomic_load_n(&td->running_cpu, __ATOMIC_ACQUIRE) >= 0) {
			__atomic_fetch_add(&thread_dead_pending, 1,
				__ATOMIC_RELAXED);
		}
		thread_state_set(td, PROC_STATE_TERMINATED);
	}
	thread_runq_remove(td);
	thread_sleep_dequeue(td);
	thread_unlock();
	api_fs_transaction_cleanup(td);
}

int
thread_has_dead(void)
{
	return (__atomic_load_n(&thread_dead_pending, __ATOMIC_RELAXED) != 0);
}

void
thread_retired_dead(void)
{
	int	cur;

	for (;;) {
		cur = __atomic_load_n(&thread_dead_pending, __ATOMIC_RELAXED);
		if (cur <= 0) {
			return;
		}
		if (__atomic_compare_exchange_n(&thread_dead_pending, &cur,
			    cur - 1, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {
			return;
		}
	}
}

static void
thread_fpu_init_context(fpu_context_t *ctx)
{
	if (!ctx) {
		return;
	}

	memset(ctx, 0, sizeof(*ctx));
	ctx->bytes[0] = (u8)(FPU_FCW_DEFAULT & 0xff);
	ctx->bytes[1] = (u8)(FPU_FCW_DEFAULT >> 8);
	ctx->bytes[24] = (u8)(FPU_MXCSR_DEFAULT & 0xff);
	ctx->bytes[25] = (u8)((FPU_MXCSR_DEFAULT >> 8) & 0xff);
	ctx->bytes[26] = (u8)((FPU_MXCSR_DEFAULT >> 16) & 0xff);
	ctx->bytes[27] = (u8)(FPU_MXCSR_DEFAULT >> 24);
	ctx->bytes[28] = (u8)(FPU_MXCSR_MASK_DEFAULT & 0xff);
	ctx->bytes[29] = (u8)((FPU_MXCSR_MASK_DEFAULT >> 8) & 0xff);
	ctx->bytes[30] = (u8)((FPU_MXCSR_MASK_DEFAULT >> 16) & 0xff);
	ctx->bytes[31] = (u8)(FPU_MXCSR_MASK_DEFAULT >> 24);
}

static void
thread_fpu_save(thread_t *td)
{
	__asm__ volatile("fxsave64 %0" : "=m"(td->fpu_context)::"memory");
	td->fpu_valid = 1;
}

static void
thread_release_hook(entity_id_t id)
{
	int	i;

	thread_lock();
	for (i = 0; i < MAX_THREADS; i++) {
		if (thread_table[i].entity == id) {
			thread_table[i].entity = 0;
			thread_unlock();
			return;
		}
	}
	thread_unlock();
}

void
thread_init(void)
{
	printk("[THREAD] Initializing thread subsystem...\n");
	memset(thread_table, 0, sizeof(thread_table));
	entity_meta_register(ENTITY_ARCH_THREAD, &thread_block.meta, 0,
		MAX_THREADS);
	entity_arch_release_register(ENTITY_ARCH_THREAD, thread_release_hook);
	next_tid = 1;
	smp_set_current_thread(NULL);
	thread_initialized = 1;
	printk("[THREAD] Thread table initialized "
	       "(%d slots)\n",
		MAX_THREADS);
}

int
thread_is_initialized(void)
{
	return (thread_initialized);
}

thread_t *
thread_alloc(void)
{
	thread_t	*td;
	int i, entity_ready;

	entity_ready = entity_is_initialized();
	for (i = 0; i < MAX_THREADS; i++) {
		if (entity_ready &&
			entity_slot_used(ENTITY_ARCH_THREAD, (u32)i)) {
			continue;
		}
		thread_lock();
		if (thread_table[i].used) {
			thread_unlock();
			continue;
		}
		td = &thread_table[i];
		memset(td, 0, sizeof(thread_t));
		td->used = 1;
		td->tid = next_tid++;
		td->apc_head = -1;
		td->running_cpu = -1;
		thread_unlock();
		return (td);
	}
	return (NULL);
}

thread_t *
thread_create_suspended(process_t *proc, u64 rip, u64 rsp, u64 cs, u64 ss)
{
	thread_t	*td;
	u8		*kstack;

	if (!proc) {
		return (NULL);
	}

	td = thread_alloc();
	if (!td) {
		printk("[THREAD] Error: no free thread slots\n");
		return (NULL);
	}

	kstack = (u8 *)kmem_alloc_aligned(KERNEL_STACK_SIZE, 16);
	if (!kstack) {
		printk("[THREAD] Error: failed to allocate "
		       "kernel stack\n");
		thread_lock();
		td->used = 0;
		thread_unlock();
		return (NULL);
	}
	memset(kstack, 0, KERNEL_STACK_SIZE);

	td->proc = proc;
	thread_state_set(td, PROC_STATE_EMBRYO);
	td->kernel_stack = (u64)(kstack + KERNEL_STACK_SIZE);

	memset(&td->context, 0, sizeof(cpu_context_t));
	td->context.rip = rip;
	td->context.cs = cs;
	td->context.rflags = 0x202;
	if ((cs & 3) == 3) {
		td->context.rsp = rsp - 8;
	} else {
		td->context.rsp = rsp;
	}
	td->context.ss = ss;

	td->wait_channel = NULL;
	td->next = NULL;
	td->prev = NULL;
	td->exit_code = 0;
	td->fs_base = 0;
	td->trace_last_tsc = 0;
	td->trace_runtime_cycles = 0;
	td->trace_switches = 0;
	td->running_cpu = -1;
	td->fpu_valid = 0;
	td->apc_head = -1;
	td->apc_count = 0;
	td->apc_alertable = 0;
	td->apc_in_user = 0;
	thread_fpu_init_context(&td->fpu_context);
	if (entity_is_initialized()) {
		char	name[64];

		td->entity = entity_attach(ENTITY_ARCH_THREAD,
			(u32)(td - thread_table), 0, proc->pid, proc->uid,
			proc->gid, proc->euid, proc->egid, proc->kusr_auth);
		if (td->entity == 0) {
			printk("[THREAD] Error: entity attach failed "
			       "for tid=%d (slot %d)\n",
				td->tid, (int)(td - thread_table));
			kmem_free(kstack);
			thread_lock();
			td->used = 0;
			thread_unlock();
			return (NULL);
		}
		snprintf(name, sizeof(name), "/Entity/Thread/%u", td->tid);
		entity_ns_bind(name, td->entity);
	}

	thread_lock();
	thread_link(proc, td);
	thread_unlock();

	printk("[THREAD] Created thread tid=%d for PID %d "
	       "rip=%p\n",
		td->tid, proc->pid, (void *)rip);

	return (td);
}

int
thread_publish(thread_t *td)
{
	int error;

	if (td == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	thread_lock();
	error = 0;
	if (!td->used || td->proc == NULL ||
		__atomic_load_n(&td->proc->resources_closing,
			__ATOMIC_ACQUIRE) != 0) {
		error = -API_ERR_BAD_HANDLE;
	} else if (thread_state_get(td) != PROC_STATE_EMBRYO || td->rq_queued ||
		   td->running_cpu >= 0 || td->retiring) {
		error = -API_ERR_BUSY;
	} else {
		thread_state_set(td, PROC_STATE_RUNNABLE);
		thread_runq_enqueue(td);
	}
	thread_unlock();
	return (error);
}

thread_t *
thread_create(process_t *proc, u64 rip, u64 rsp, u64 cs, u64 ss)
{
	thread_t *td;

	td = thread_create_suspended(proc, rip, rsp, cs, ss);
	if (td == NULL) {
		return (NULL);
	}
	if (thread_publish(td) != 0) {
		thread_destroy(td);
		return (NULL);
	}
	return (td);
}

static void
thread_link(process_t *proc, thread_t *td)
{
	if (!proc || !td) {
		return;
	}

	td->prev = NULL;
	td->next = proc->thread_list;
	if (proc->thread_list) {
		proc->thread_list->prev = td;
	}
	proc->thread_list = td;
	proc->thread_count++;
}

static void
thread_unlink(thread_t *td)
{
	process_t	*proc;

	if (!td || !td->proc) {
		return;
	}

	proc = td->proc;

	if (td->prev) {
		td->prev->next = td->next;
	} else {
		proc->thread_list = td->next;
	}
	if (td->next) {
		td->next->prev = td->prev;
	}

	if (proc->main_thread == td) {
		proc->main_thread = NULL;
	}
	if (proc->cur_thread == td) {
		proc->cur_thread = NULL;
	}
	proc->thread_count--;
	if (proc->thread_count < 0) {
		proc->thread_count = 0;
	}
}

thread_t *
thread_current(void)
{
	return (smp_current_thread());
}

void
thread_set_current(thread_t *td)
{
	if (td != NULL && td != thread_current()) {
		__atomic_fetch_add(&pcpu_current()->switch_count, 1,
		    __ATOMIC_RELAXED);
	}
	smp_set_current_thread(td);
	if (td) {
		td->state = PROC_STATE_RUNNING;
		td->running_cpu = smp_cpu_index();
		if (td->proc) {
			td->proc->cur_thread = td;
			td->proc->last_cpu = td->running_cpu;
		}
		tss_set_rsp0(td->kernel_stack);
	}
}

void
thread_save_context(thread_t *td, registers_t *regs)
{
	if (!td || !regs) {
		return;
	}

	td->context.r15 = regs->r15;
	td->context.r14 = regs->r14;
	td->context.r13 = regs->r13;
	td->context.r12 = regs->r12;
	td->context.r11 = regs->r11;
	td->context.r10 = regs->r10;
	td->context.r9 = regs->r9;
	td->context.r8 = regs->r8;
	td->context.rbp = regs->rbp;
	td->context.rdi = regs->rdi;
	td->context.rsi = regs->rsi;
	td->context.rdx = regs->rdx;
	td->context.rcx = regs->rcx;
	td->context.rbx = regs->rbx;
	td->context.rax = regs->rax;
	td->context.rip = regs->rip;
	td->context.cs = regs->cs;
	td->context.rflags = regs->rflags;
	td->context.rsp = regs->rsp;
	td->context.ss = regs->ss;
	td->fs_base = thread_rdmsr(MSR_FS_BASE);
	thread_fpu_save(td);
}

void
thread_load_context(thread_t *td, registers_t *regs)
{
	if (!td || !regs) {
		return;
	}

	regs->r15 = td->context.r15;
	regs->r14 = td->context.r14;
	regs->r13 = td->context.r13;
	regs->r12 = td->context.r12;
	regs->r11 = td->context.r11;
	regs->r10 = td->context.r10;
	regs->r9 = td->context.r9;
	regs->r8 = td->context.r8;
	regs->rbp = td->context.rbp;
	regs->rdi = td->context.rdi;
	regs->rsi = td->context.rsi;
	regs->rdx = td->context.rdx;
	regs->rcx = td->context.rcx;
	regs->rbx = td->context.rbx;
	regs->rax = td->context.rax;
	regs->rip = td->context.rip;
	regs->cs = td->context.cs;
	regs->rflags = td->context.rflags;
	regs->rsp = td->context.rsp;
	regs->ss = td->context.ss;
	regs->err_code = 0;
	thread_wrmsr(MSR_FS_BASE, td->fs_base);
	thread_load_fpu_context(td);
}

void
thread_load_fpu_context(thread_t *td)
{
	if (!td) {
		return;
	}

	if (!td->fpu_valid) {
		thread_fpu_init_context(&td->fpu_context);
		td->fpu_valid = 1;
	}
	__asm__ volatile("fxrstor64 %0" ::"m"(td->fpu_context) : "memory");
}

void
thread_copy_fpu_context(thread_t *dst, thread_t *src)
{
	if (!dst || !src) {
		return;
	}

	if (src == thread_current()) {
		thread_fpu_save(src);
	}
	if (!src->fpu_valid) {
		thread_fpu_init_context(&dst->fpu_context);
		dst->fpu_valid = 0;
		return;
	}
	memcpy(&dst->fpu_context, &src->fpu_context, sizeof(dst->fpu_context));
	dst->fpu_valid = src->fpu_valid;
}

thread_t *
thread_get_by_proc(process_t *proc)
{
	if (!proc) {
		return (NULL);
	}
	return (proc->main_thread);
}

thread_t *
thread_get(u32 tid)
{
	thread_t	*td;
	int		i;

	td = NULL;
	thread_lock();
	for (i = 0; i < MAX_THREADS; i++) {
		if (thread_table[i].used && thread_table[i].tid == tid) {
			td = &thread_table[i];
			break;
		}
	}
	thread_unlock();
	return (td);
}

static void
thread_snapshot_copy(thread_t *td, thread_snapshot_t *snapshot)
{
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->process_entity = td->proc->entity;
	snapshot->entity = td->entity;
	snapshot->tid = td->tid;
	snapshot->state = thread_state_get(td);
	snapshot->cpu = td->running_cpu;
}

int
thread_snapshot_get(entity_id_t process_entity, u32 tid,
    entity_id_t identity, thread_snapshot_t *snapshot)
{
	thread_t	*td;
	u32		index;
	int		ret;

	if (snapshot == NULL || process_entity == 0 || tid == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	memset(snapshot, 0, sizeof(*snapshot));
	ret = -API_ERR_NOT_FOUND;
	smp_lock();
	thread_lock();
	for (index = 0; index < MAX_THREADS; index++) {
		td = &thread_table[index];
		if (!td->used || td->proc == NULL || td->tid != tid ||
		    td->proc->entity != process_entity || td->entity == 0 ||
		    (identity != 0 && td->entity != identity) ||
		    td->state == PROC_STATE_UNUSED ||
		    td->state == PROC_STATE_EMBRYO ||
		    td->state == PROC_STATE_TERMINATED) {
			continue;
		}
		thread_snapshot_copy(td, snapshot);
		ret = 0;
		break;
	}
	thread_unlock();
	smp_unlock();
	return (ret);
}

int
thread_snapshot_list(entity_id_t process_entity, u32 start,
    thread_snapshot_t *entries, u32 maximum, u32 *count)
{
	thread_t	*td;
	u32		index, seen;

	if (process_entity == 0 || count == NULL ||
	    (maximum != 0 && entries == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	seen = 0;
	smp_lock();
	thread_lock();
	for (index = 0; index < MAX_THREADS && *count < maximum; index++) {
		td = &thread_table[index];
		if (!td->used || td->proc == NULL ||
		    td->proc->entity != process_entity || td->entity == 0 ||
		    td->state == PROC_STATE_UNUSED ||
		    td->state == PROC_STATE_EMBRYO ||
		    td->state == PROC_STATE_TERMINATED) {
			continue;
		}
		if (seen++ < start) {
			continue;
		}
		thread_snapshot_copy(td, &entries[*count]);
		(*count)++;
	}
	thread_unlock();
	smp_unlock();
	return (0);
}

void
thread_destroy(thread_t *td)
{
	entity_id_t	entity;
	u8		*kstack_base;

	if (!td || !td->used) {
		return;
	}
	if (td == thread_current() || td->running_cpu >= 0 ||
		smp_thread_is_current_anywhere(td)) {
		printk("[THREAD] Error: refusing to destroy tid=%d "
		       "still on CPU %d\n",
			td->tid, td->running_cpu);
		return;
	}

	thread_lock();
	if (!td->used || td->running_cpu >= 0 || td->retiring) {
		thread_unlock();
		return;
	}
	if (io_thread_defer_retirement(td, td->exit_code)) {
		thread_unlock();
		return;
	}
	td->retiring = 1;
	thread_state_set(td, PROC_STATE_TERMINATED);
	thread_runq_remove(td);
	thread_sleep_dequeue(td);
	thread_unlink(td);
	entity = td->entity;
	kstack_base = td->kernel_stack
			      ? (u8 *)(td->kernel_stack - KERNEL_STACK_SIZE)
			      : NULL;
	thread_unlock();
	apc_flush_thread(td);
	futex_thread_cleanup(td);
	api_fs_transaction_cleanup(td);
	thread_lock();
	memset(td, 0, sizeof(thread_t));
	td->apc_head = -1;
	td->running_cpu = -1;
	thread_unlock();

	if (kstack_base != NULL) {
		kmem_free(kstack_base);
	}
	if (entity != 0) {
		entity_destroy(entity);
	}
}

void
thread_clear_tid_address(thread_t *td)
{
	u64	address;
	u32 zero;

	address = td->tid_address;
	if (address == 0) {
		return;
	}
	td->tid_address = 0;
	zero = 0;
	(void)copyout_process(td->proc, &zero, (void *)address, sizeof(zero));
	futex_wake_all(address);
}

void
thread_exit(int code)
{
	thread_t	*td;
	process_t	*proc;

	td = thread_current();
	if (!td) {
		return;
	}

	api_fs_transaction_cleanup(td);
	proc = td->proc;

	printk("[THREAD] tid=%d (PID %d) exiting code=%d\n", td->tid,
		proc ? (int)proc->pid : 0, code);

	td->exit_code = code;
	__atomic_store_n(&td->running_cpu, (int)pcpu_current()->cpu_index,
		__ATOMIC_RELEASE);
	thread_mark_dead(td);

	thread_clear_tid_address(td);

	/* Wake up anyone joining this thread */
	proc_wakeup((void *)td);

	/* If this was the last alive thread, kill the whole process */
	if (proc && thread_count_alive(proc) == 0) {
		printk("[THREAD] last thread exited, "
		       "process PID %d terminating\n",
			(int)proc->pid);
		process_exit(code);
	}

	while (1) {
		process_yield();
	}
}

int
thread_join(u32 tid, int *status)
{
	thread_t	*td;
	int		i;

	td = thread_get(tid);
	if (!td || td->proc != process_current()) {
		return (-1);
	}
	if (td == thread_current()) {
		return (-1);
	}

	for (i = 0; i < THREAD_JOIN_SPINS; i++) {
		if (!td->used || td->tid != tid ||
		    td->proc != process_current()) {
			return (-1);
		}
		if (thread_state_get(td) == PROC_STATE_TERMINATED ||
			thread_state_get(td) == PROC_STATE_UNUSED) {
			break;
		}
		proc_sleep((void *)td);
	}
	if (thread_state_get(td) != PROC_STATE_TERMINATED) {
		return (-1);
	}

	if (status) {
		*status = td->exit_code;
	}

	for (i = 0; i < THREAD_JOIN_SPINS; i++) {
		if (!td->used || td->tid != tid ||
		    td->proc != process_current()) {
			return (-1);
		}
		if (__atomic_load_n(&td->running_cpu, __ATOMIC_ACQUIRE) < 0) {
			break;
		}
		process_yield();
	}

	if (__atomic_load_n(&td->running_cpu, __ATOMIC_ACQUIRE) >= 0 ||
		smp_thread_is_current_anywhere(td)) {
		return ((int)tid);
	}

	i = (int)td->tid;
	thread_destroy(td);
	return (i);
}

int
thread_count_alive(process_t *proc)
{
	thread_t	*td;
	int		count;

	if (!proc) {
		return (0);
	}

	count = 0;
	thread_lock();
	for (td = proc->thread_list; td; td = td->next) {
		if (td->state != PROC_STATE_TERMINATED &&
			td->state != PROC_STATE_UNUSED) {
			count++;
		}
	}
	thread_unlock();
	return (count);
}

void
thread_kill_all(process_t *proc)
{
	thread_t	*td, *next;

	if (proc == NULL) {
		return;
	}
	smp_lock();
	for (td = proc->thread_list; td != NULL; td = next) {
		next = td->next;
		if (td != thread_current() &&
		    thread_state_get(td) != PROC_STATE_TERMINATED) {
			td->exit_code = -1;
			thread_mark_dead(td);
		}
	}
	smp_unlock();
}
