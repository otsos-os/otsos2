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

$define %type u64 as 64 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u8 as 8 bit unsigned
$define %type int as 32 bit signed
$define %type cpu_context_t as struct with saved CPU registers for context
	switch
$define %type fpu_context_t as aligned 512 byte FXSAVE image
$define %type process_state_t as enum with thread scheduling states
$define %type thread_t as CPU context, wait interlock state and APC counters
$define %type thread_snapshot_t as copied thread identity and placement
$define %type registers_t as struct with CPU register snapshot from interrupt
$define %const THREAD_WITNESS_DEPTH as ceiling on nested sleepable locks per
	thread

$define %func thread_init as procedure with args void
$define %func thread_is_initialized as function with args void
$define %func thread_alloc as function with args void
$define %func thread_create as function with args struct process *proc, u64 rip,
	u64 rsp, u64 cs, u64 ss
$define %func thread_create_suspended as function with args struct process
	*proc, u64 rip, u64 rsp, u64 cs, u64 ss
$define %func thread_publish as function with args thread_t *td
$define %func thread_current as function with args void
$define %func thread_set_current as procedure with args thread_t *td
$define %func thread_save_context as procedure with args thread_t *td,
	registers_t *regs
$define %func thread_load_context as procedure with args thread_t *td,
	registers_t *regs
$define %func thread_load_fpu_context as procedure with args thread_t *td
$define %func thread_copy_fpu_context as procedure with args thread_t *dst,
	thread_t *src
$define %func thread_get_by_proc as function with args struct process *proc
$define %func thread_get as function with args u32 tid
$define %func thread_snapshot_get as function with args entity_id_t, u32,
	entity_id_t, thread_snapshot_t *
$define %func thread_snapshot_list as function with args entity_id_t, u32,
	thread_snapshot_t *, u32, u32 *
$define %func thread_destroy as procedure with args thread_t *td
$define %func thread_exit as procedure with args int code
$define %func thread_clear_tid_address as procedure with args thread_t *td
$define %func thread_join as function with args u32 tid, int *status
$define %func thread_count_alive as function with args struct process *proc
$define %func thread_kill_all as procedure with args struct process *proc
$define %func thread_mark_dead as procedure with args thread_t *td
$define %func thread_has_dead as function with args void
$define %func thread_retired_dead as procedure with args void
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
$define %func thread_sleep_enqueue as procedure with args thread_t *td, void
	*channel, u64 deadline
$define %func thread_sleep_dequeue as procedure with args thread_t *td
$define %func thread_wake_unit as procedure with args thread_t *td
$define %func thread_wake_channel as function with args void *channel, int one
$define %func thread_wake_deadlines as function with args u64 now
$define %func thread_wake_sleeping as procedure with args struct process *proc

*/

/* !SPACE!

$space %export thread_init
$space %export thread_is_initialized
$space %export thread_alloc
$space %export thread_create
$space %export thread_create_suspended
$space %export thread_publish
$space %export thread_current
$space %export thread_set_current
$space %export thread_save_context
$space %export thread_load_context
$space %export thread_load_fpu_context
$space %export thread_copy_fpu_context
$space %export thread_get_by_proc
$space %export thread_get
$space %export thread_snapshot_get, thread_snapshot_list
$space %export thread_destroy
$space %export thread_exit
$space %export thread_clear_tid_address
$space %export thread_join
$space %export thread_count_alive
$space %export thread_kill_all
$space %export thread_mark_dead
$space %export thread_has_dead
$space %export thread_retired_dead
$space %export thread_lock
$space %export thread_unlock
$space %export thread_lock_held
$space %export thread_state_set
$space %export thread_state_get
$space %export thread_runq_enqueue
$space %export thread_runq_remove
$space %export thread_runq_count
$space %export thread_runq_head
$space %export thread_sleep_enqueue
$space %export thread_sleep_dequeue
$space %export thread_wake_unit
$space %export thread_wake_channel
$space %export thread_wake_deadlines
$space %export thread_wake_sleeping

*/

#ifndef THREAD_H
#define THREAD_H

#include <kernel/interrupts/trap.h>
#include <kernel/entity/entity.h>
#include <mlibc/mlibc.h>

#define MAX_THREADS 256
#define FPU_FXSAVE_SIZE 512
#define THREAD_MAX_APCS 16
#define THREAD_WITNESS_DEPTH 8
#define THREAD_WAITQ_BUCKETS 128

struct process;

/* CPU context saved during context switch */
typedef struct {
	u64	r15, r14, r13, r12, r11, r10, r9, r8;
	u64	rbp, rdi, rsi, rdx, rcx, rbx, rax;
	u64	rip;
	u64	cs;
	u64	rflags;
	u64	rsp;
	u64	ss;
} __attribute__((packed)) cpu_context_t;

typedef struct {
	u8	bytes[FPU_FXSAVE_SIZE];
} __attribute__((aligned(16))) fpu_context_t;

typedef enum {
	PROC_STATE_UNUSED = 0,
	PROC_STATE_EMBRYO,
	PROC_STATE_RUNNABLE,
	PROC_STATE_RUNNING,
	PROC_STATE_SLEEPING,
	PROC_STATE_TERMINATED
} process_state_t;

typedef struct thread_snapshot {
	entity_id_t	process_entity, entity;
	u32		tid;
	process_state_t	state;
	int		cpu;
} thread_snapshot_t;

typedef struct thread {
	int			used;
	u32			tid;
	u64			entity;
	struct process		*proc;
	process_state_t		state;
	cpu_context_t		context;
	fpu_context_t		fpu_context;
	u64			kernel_stack;
	void			*wait_channel;
	struct thread		*rq_next;
	struct thread		*wq_next;
	struct thread		*wq_prev;
	struct thread		*sleep_next;
	struct thread		*sleep_prev;
	u32			wq_bucket;
	int			rq_queued;
	int			wq_queued;
	int			sleep_queued;
	cpu_context_t		saved_context;
	u64			saved_sigmask;
	int			exit_code;
	/* set_tid_address: cleared on exit. */
	u64 tid_address;
	u64			fs_base;	/* FS segment base (TLS) */
	/* Absolute wakeup tick; zero means none. */
	u64 sleep_target_ticks;
	u64			trace_last_tsc;
	u64			trace_runtime_cycles;
	u64			trace_switches;
	/* -1 when not running on any CPU. */
	int running_cpu;
	int			fpu_valid;
	int			apc_head;
	int			apc_count;
	u32 apc_kernel_count;
	u32 apc_special_count;
	u32 wait_interruptible;
	struct io_request *io_requests;
	entity_id_t fs_transaction;
	int fs_transaction_handle;
	u32 io_retire_pending;
	u32 retiring;
	int			apc_alertable;
	int			apc_in_user;
	cpu_context_t		apc_saved_context;
	fpu_context_t		apc_saved_fpu;
	u32			lock_depth;
	u32			lock_level[THREAD_WITNESS_DEPTH];
	const char		*lock_name[THREAD_WITNESS_DEPTH];
	struct thread		*next;
	struct thread		*prev;
	/* One backing reference owned by the active futex wait. */
	void *futex_waiter;
} thread_t;

void
thread_init(void);
int
thread_is_initialized(void);
thread_t *
thread_alloc(void);
thread_t *
thread_create(struct process *proc, u64 rip, u64 rsp, u64 cs, u64 ss);
/* Caller owns the unqueued EMBRYO and completes its context before publish. */
thread_t *
thread_create_suspended(struct process *proc, u64 rip, u64 rsp, u64 cs, u64 ss);
/* Atomically publish once; a rejected thread remains owned by the caller. */
int
thread_publish(thread_t *td);
thread_t *
thread_current(void);
void
thread_set_current(thread_t *td);
void
thread_save_context(thread_t *td, registers_t *regs);
void
thread_load_context(thread_t *td, registers_t *regs);
void
thread_load_fpu_context(thread_t *td);
void
thread_copy_fpu_context(thread_t *dst, thread_t *src);
thread_t *
thread_get_by_proc(struct process *proc);
thread_t *
thread_get(u32 tid);
/* Copy while the thread interlock protects slots; no thread pointer escapes. */
int
thread_snapshot_get(entity_id_t process_entity, u32 tid,
    entity_id_t identity, thread_snapshot_t *snapshot);
int
thread_snapshot_list(entity_id_t process_entity, u32 start,
    thread_snapshot_t *entries, u32 maximum, u32 *count);
void
thread_destroy(thread_t *td);
void
thread_exit(int code);
void
thread_clear_tid_address(thread_t *td);
int
thread_join(u32 tid, int *status);
int
thread_count_alive(struct process *proc);
void
thread_kill_all(struct process *proc);
void
thread_mark_dead(thread_t *td);
int
thread_has_dead(void);
void
thread_retired_dead(void);
void
thread_lock(void);
void
thread_unlock(void);
int
thread_lock_held(void);
void
thread_state_set(thread_t *td, process_state_t state);
process_state_t
thread_state_get(thread_t *td);
void
thread_runq_enqueue(thread_t *td);
void
thread_runq_remove(thread_t *td);
u32
thread_runq_count(void);
thread_t *
thread_runq_head(void);
void
thread_sleep_enqueue(thread_t *td, void *channel, u64 deadline);
void
thread_sleep_dequeue(thread_t *td);
void
thread_wake_unit(thread_t *td);
int
thread_wake_channel(void *channel, int one);
int
thread_wake_deadlines(u64 now);
void
thread_wake_sleeping(struct process *proc);

/*
 * AoSoA: threads and their entity metadata live in one block so the
 * objects and metadata share the same allocation and cache lines.
 */
typedef struct thread_block {
	entity_meta_block_t	meta;
	thread_t		threads[MAX_THREADS];
} thread_block_t;

extern thread_block_t thread_block;
#define thread_table (thread_block.threads)
extern u32	next_tid;

#endif
