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
$define %type int as 32 bit signed
$define %type thread_t as struct with per-thread CPU context and state
$define %type process_t as struct with process control block
$define %type registers_t as struct with CPU register snapshot
$define %type scheduler_idle_sample_t as one generation of a CPU idle interval
$define %type scheduler_time_snapshot_t as uptime and summed CPU idle time
$const SCHED_IDLE_ACTIVE as a CPU with a currently open idle interval
$const SCHED_IDLE_SAMPLED as idle time measured by local timer tick sampling

$define %func scheduler_load_config as procedure with args void
$define %func scheduler_load_snapshot as procedure with args int *
$define %func scheduler_cpu_runnable_count as function with args int
$define %func scheduler_least_loaded_cpu as function with args void
$define %func scheduler_thread_can_run_on as function with args thread_t *, int, const int *
$define %func pick_next_thread as function with args thread_t *
$define %func pick_any_runnable_thread as function with args thread_t *
$define %func scheduler_reap_apc as procedure with args u64, u64, u64
$define %func scheduler_retire_dead as procedure with args thread_t *
$define %func scheduler_cm_update as function with args u32
$define %func scheduler_redirect_to_death as procedure with args thread_t *, registers_t *, int
$define %func scheduler_user_return_work as procedure with args registers_t *
$define %func scheduler_switch as procedure with args registers_t *, int
$define %func scheduler_tick as procedure with args registers_t *
$define %func scheduler_yield as procedure with args registers_t *
$define %func scheduler_return_frame as function with args registers_t *
$define %func scheduler_idle_enter as procedure with args void
$define %func scheduler_cpu_idle as procedure with args void
$define %func scheduler_idle_wakeup as procedure with args void
$define %func scheduler_interrupt_enter as procedure with args void
$define %func scheduler_account_tick as procedure with args u32
$define %func scheduler_time_snapshot as procedure with args
	scheduler_time_snapshot_t *

*/

/* !SPACE!

$space %internal scheduler_load_config, scheduler_load_snapshot
$space %internal scheduler_cpu_runnable_count, scheduler_least_loaded_cpu
$space %internal scheduler_thread_can_run_on
$space %internal pick_next_thread, pick_any_runnable_thread
$space %internal scheduler_reap_apc, scheduler_retire_dead
$space %internal scheduler_redirect_to_death, scheduler_user_return_work
$space %internal scheduler_switch
$space %internal scheduler_idle_enter, scheduler_idle_wakeup
$space %export scheduler_cm_update, scheduler_tick, scheduler_yield
$space %export scheduler_return_frame
$space %export scheduler_cpu_idle
$space %export scheduler_interrupt_enter, scheduler_account_tick
$space %export scheduler_time_snapshot

*/

#include <kernel/drivers/fs/chainFS/chainfs.h>
#include <mm/vm/pmap.h>
#include <kernel/apc.h>
#include <kernel/api/signal.h>
#include <kernel/gdt.h>
#include <kernel/cm/cm.h>
#include <kernel/entity/entity.h>
#include <kernel/process.h>
#include <kernel/scheduler.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <kernel/thread.h>
#include <kernel/trace/trace.h>
#include <kernel/api/posix/posix.h>
#include <mm/vm/vm_map.h>
static int	sched_strict_process_separation;
static int	sched_smart_migration = 1;
static int	sched_migration_threshold = 2;
static int	sched_next_cpu;
static spin_t	sched_spin = SPIN_INITIALIZER("sched", LO_SCHED);

static u8	sched_return_stack[PCPU_MAX_CPUS][KERNEL_STACK_SIZE]
		    __attribute__((aligned(16)));
static registers_t *sched_return_pending[PCPU_MAX_CPUS];

typedef struct scheduler_idle_sample {
	struct bintime	total, started;
	u32		generation, active;
} scheduler_idle_sample_t;

#define SCHED_IDLE_ACTIVE	1U
#define SCHED_IDLE_SAMPLED	2U

static void
scheduler_idle_enter(void)
{
	struct bintime	now;
	pcpu_t		*pc;
	u32		active;

	if (!pcpu_is_ready()) {
		return;
	}
	pc = pcpu_current();
	(void)__atomic_fetch_add(&pc->idle_generation, 1, __ATOMIC_ACQ_REL);
	active = SCHED_IDLE_ACTIVE;
	if (time_uptime_is_tick()) {
		active |= SCHED_IDLE_SAMPLED;
	}
	binuptime(&now);
	__atomic_store_n(&pc->idle_started_sec, now.sec, __ATOMIC_RELAXED);
	__atomic_store_n(&pc->idle_started_frac, now.frac, __ATOMIC_RELAXED);
	__atomic_store_n(&pc->idle_active, active, __ATOMIC_RELAXED);
	(void)__atomic_fetch_add(&pc->idle_generation, 1, __ATOMIC_RELEASE);
}

static void
scheduler_idle_wakeup(void)
{
	struct bintime	now, started, total;
	pcpu_t		*pc;
	u32		active;

	if (!pcpu_is_ready()) {
		return;
	}
	pc = pcpu_current();
	active = __atomic_load_n(&pc->idle_active, __ATOMIC_RELAXED);
	if (active == 0) {
		return;
	}
	(void)__atomic_fetch_add(&pc->idle_generation, 1, __ATOMIC_ACQ_REL);
	if ((active & SCHED_IDLE_SAMPLED) == 0) {
		binuptime(&now);
		started.sec = __atomic_load_n(&pc->idle_started_sec,
		    __ATOMIC_RELAXED);
		started.frac = __atomic_load_n(&pc->idle_started_frac,
		    __ATOMIC_RELAXED);
		total.sec = __atomic_load_n(&pc->idle_sec, __ATOMIC_RELAXED);
		total.frac = __atomic_load_n(&pc->idle_frac, __ATOMIC_RELAXED);
		bintime_sub(&now, &started);
		bintime_add(&total, &now);
		__atomic_store_n(&pc->idle_sec, total.sec, __ATOMIC_RELAXED);
		__atomic_store_n(&pc->idle_frac, total.frac, __ATOMIC_RELAXED);
	}
	__atomic_store_n(&pc->idle_active, 0, __ATOMIC_RELAXED);
	(void)__atomic_fetch_add(&pc->idle_generation, 1, __ATOMIC_RELEASE);
}

void
scheduler_interrupt_enter(void)
{
	pcpu_t	*pc;

	if (!pcpu_is_ready()) {
		return;
	}
	pc = pcpu_current();
	pc->idle_interrupted = __atomic_load_n(&pc->idle_active,
	    __ATOMIC_RELAXED);
	scheduler_idle_wakeup();
}

void
scheduler_account_tick(u32 frequency)
{
	struct bintime	total, period;
	pcpu_t		*pc;
	u32		interrupted;

	pc = pcpu_current();
	interrupted = pc->idle_interrupted;
	pc->idle_interrupted = 0;
	if ((interrupted & SCHED_IDLE_SAMPLED) == 0 ||
	    frequency == 0) {
		return;
	}
	period.sec = frequency == 1 ? 1 : 0;
	period.frac = frequency == 1 ? 0 : (~0ULL / frequency) + 1;
	(void)__atomic_fetch_add(&pc->idle_generation, 1, __ATOMIC_ACQ_REL);
	total.sec = __atomic_load_n(&pc->idle_sec, __ATOMIC_RELAXED);
	total.frac = __atomic_load_n(&pc->idle_frac, __ATOMIC_RELAXED);
	bintime_add(&total, &period);
	__atomic_store_n(&pc->idle_sec, total.sec, __ATOMIC_RELAXED);
	__atomic_store_n(&pc->idle_frac, total.frac, __ATOMIC_RELAXED);
	(void)__atomic_fetch_add(&pc->idle_generation, 1, __ATOMIC_RELEASE);
}

void
scheduler_cpu_idle(void)
{
	u64	flags;

	__asm__ volatile("pushfq; pop %0; cli" : "=r"(flags) :: "memory");
	witness_check_sleep("scheduler_cpu_idle");
	scheduler_idle_enter();
	__asm__ volatile("sti; hlt; cli" ::: "memory");
	scheduler_idle_wakeup();
	spin_flags_restore(flags);
}

void
scheduler_time_snapshot(scheduler_time_snapshot_t *snapshot)
{
	scheduler_idle_sample_t	samples[PCPU_MAX_CPUS];
	struct bintime		elapsed;
	pcpu_t			*pc;
	u32			cpu;

	if (snapshot == NULL) {
		return;
	}
	for (;;) {
		for (cpu = 0; cpu < PCPU_MAX_CPUS; cpu++) {
			pc = &pcpu_data[cpu];
			samples[cpu].generation = __atomic_load_n(
			    &pc->idle_generation, __ATOMIC_ACQUIRE);
			if ((samples[cpu].generation & 1U) != 0) {
				break;
			}
			samples[cpu].total.sec = __atomic_load_n(&pc->idle_sec,
			    __ATOMIC_RELAXED);
			samples[cpu].total.frac = __atomic_load_n(
			    &pc->idle_frac, __ATOMIC_RELAXED);
			samples[cpu].started.sec = __atomic_load_n(
			    &pc->idle_started_sec, __ATOMIC_RELAXED);
			samples[cpu].started.frac = __atomic_load_n(
			    &pc->idle_started_frac, __ATOMIC_RELAXED);
			samples[cpu].active = __atomic_load_n(&pc->idle_active,
			    __ATOMIC_RELAXED);
		}
		if (cpu != PCPU_MAX_CPUS) {
			__asm__ volatile("pause" ::: "memory");
			continue;
		}
		binuptime(&snapshot->uptime);
		__atomic_thread_fence(__ATOMIC_ACQUIRE);
		for (cpu = 0; cpu < PCPU_MAX_CPUS; cpu++) {
			pc = &pcpu_data[cpu];
			if (samples[cpu].generation != __atomic_load_n(
			    &pc->idle_generation, __ATOMIC_RELAXED)) {
				break;
			}
		}
		if (cpu == PCPU_MAX_CPUS) {
			break;
		}
	}
	snapshot->idle.sec = 0;
	snapshot->idle.frac = 0;
	for (cpu = 0; cpu < PCPU_MAX_CPUS; cpu++) {
		bintime_add(&snapshot->idle, &samples[cpu].total);
		if (samples[cpu].active == SCHED_IDLE_ACTIVE) {
			elapsed = snapshot->uptime;
			bintime_sub(&elapsed, &samples[cpu].started);
			bintime_add(&snapshot->idle, &elapsed);
		}
	}
}

registers_t *
scheduler_return_frame(registers_t *regs)
{
	registers_t	*frame;
	u32		cpu;

	cpu = pcpu_id();
	if (sched_return_pending[cpu] != regs) {
		return (regs);
	}
	sched_return_pending[cpu] = NULL;
	frame = (registers_t *)&sched_return_stack[cpu]
	    [KERNEL_STACK_SIZE - sizeof(*frame)];
	memcpy(frame, regs, sizeof(*frame));
	return (frame);
}

static void
scheduler_load_config(void)
{
	sched_strict_process_separation =
	    cm_get_bool_default(0, "SYSTEM", "Scheduler",
	    "StrictProcessSeparation", 0);
	sched_smart_migration =
	    cm_get_bool_default(0, "SYSTEM", "Scheduler",
	    "SmartMigration", 1);
	sched_migration_threshold =
	    (int)cm_get_u32_default(0, "SYSTEM", "Scheduler",
	    "MigrationThreshold", 0);
	if (sched_migration_threshold < 0) {
		sched_migration_threshold = 0;
	}
}
static void
scheduler_load_snapshot(int *load)
{
	thread_t	*td;
	int		i;

	for (i = 0; i < PCPU_MAX_CPUS; i++) {
		load[i] = 0;
	}
	for (i = 0; i < MAX_THREADS; i++) {
		td = &thread_table[i];
		if (!td->used || !td->proc) {
			continue;
		}
		if (td->state == PROC_STATE_TERMINATED ||
		    td->state == PROC_STATE_UNUSED) {
			continue;
		}
		if (td->proc->preferred_cpu >= 0 &&
		    td->proc->preferred_cpu < PCPU_MAX_CPUS) {
			load[td->proc->preferred_cpu]++;
		}
		if (td->running_cpu >= 0 && td->running_cpu < PCPU_MAX_CPUS &&
		    td->running_cpu != td->proc->preferred_cpu) {
			load[td->running_cpu]++;
		}
	}
}

static int
scheduler_cpu_runnable_count(int cpu)
{
	int	load[PCPU_MAX_CPUS];

	if (cpu < 0 || cpu >= PCPU_MAX_CPUS) {
		return (0);
	}
	thread_lock();
	scheduler_load_snapshot(load);
	thread_unlock();
	return (load[cpu]);
}

static int
scheduler_least_loaded_cpu(void)
{
	int	load[PCPU_MAX_CPUS];
	int	cpu, cpus, best_cpu;

	cpus = smp_sched_cpu_count();
	if (cpus <= 0) {
		return (0);
	}
	if (cpus > PCPU_MAX_CPUS) {
		cpus = PCPU_MAX_CPUS;
	}
	thread_lock();
	scheduler_load_snapshot(load);
	thread_unlock();
	best_cpu = 0;
	for (cpu = 1; cpu < cpus; cpu++) {
		if (load[cpu] < load[best_cpu]) {
			best_cpu = cpu;
		}
	}
	return (best_cpu);
}

static int
scheduler_thread_can_run_on(thread_t *td, int cpu, const int *load)
{
	process_t	*proc;

	if (!td || !td->proc) {
		return (0);
	}
	proc = td->proc;
	if (td->running_cpu >= 0 && td->running_cpu != cpu) {
		return (0);
	}
	if (proc->preferred_cpu < 0) {
		return (1);
	}
	if (sched_strict_process_separation) {
		return (proc->preferred_cpu == cpu);
	}
	if (!sched_smart_migration) {
		return (1);
	}
	if (proc->last_cpu == cpu || proc->preferred_cpu == cpu) {
		return (1);
	}
	if (cpu < 0 || cpu >= PCPU_MAX_CPUS ||
	    proc->preferred_cpu >= PCPU_MAX_CPUS) {
		return (0);
	}
	return (load[cpu] + sched_migration_threshold <
	    load[proc->preferred_cpu]);
}

void
scheduler_init(void)
{
	scheduler_load_config();
	cm_register_consumer(CM_CONSUMER_SCHEDULER, "scheduler",
	    scheduler_cm_update);
	sched_next_cpu = 0;
	printk("[SCHED] strict=%d smart=%d migration_threshold=%d\n",
	    sched_strict_process_separation, sched_smart_migration,
	    sched_migration_threshold);
}

int
scheduler_cm_update(u32 flags)
{
	(void)flags;
	scheduler_load_config();
	printk("[SCHED] updated strict=%d smart=%d migration_threshold=%d\n",
	    sched_strict_process_separation, sched_smart_migration,
	    sched_migration_threshold);
	return (0);
}

void
scheduler_assign_process(process_t *proc)
{
	int	cpus;

	if (!proc) {
		return;
	}
	cpus = smp_sched_cpu_count();
	if (cpus <= 0) {
		cpus = 1;
	}
	if (sched_strict_process_separation) {
		proc->preferred_cpu = sched_next_cpu % cpus;
		sched_next_cpu = (sched_next_cpu + 1) % cpus;
	} else if (sched_smart_migration) {
		proc->preferred_cpu = scheduler_least_loaded_cpu();
	} else {
		proc->preferred_cpu = -1;
	}
	proc->last_cpu = -1;
	printk("[SCHED] PID %d preferred_cpu=%d\n", proc->pid,
	    proc->preferred_cpu);
}

static thread_t *
pick_next_thread(thread_t *current)
{
	thread_t	*td;
	thread_t	*next;
	int		load[PCPU_MAX_CPUS];
	int		use_load, cpu;

	cpu = (int)pcpu_current()->cpu_index;
	use_load = sched_smart_migration && !sched_strict_process_separation;
	if (use_load) {
		scheduler_load_snapshot(load);
	}
	for (td = thread_runq_head(); td != NULL; td = next) {
		next = td->rq_next;
		if (!td->used || thread_state_get(td) != PROC_STATE_RUNNABLE) {
			continue;
		}
		if (scheduler_thread_can_run_on(td, cpu, load)) {
			thread_runq_remove(td);
			return (td);
		}
	}

	return (current);
}

static thread_t *
pick_any_runnable_thread(thread_t *current)
{
	thread_t	*td;
	thread_t	*next;

	for (td = thread_runq_head(); td != NULL; td = next) {
		next = td->rq_next;
		if (!td->used || thread_state_get(td) != PROC_STATE_RUNNABLE) {
			continue;
		}
		if (td->running_cpu >= 0 &&
		    td->running_cpu != (int)pcpu_id()) {
			continue;
		}
		thread_runq_remove(td);
		return (td);
	}

	return (current);
}

static void
scheduler_reap_apc(u64 arg1, u64 arg2, u64 arg3)
{
	(void)arg1;
	(void)arg2;
	(void)arg3;
	process_reap();
}

static void
scheduler_retire_dead(thread_t *current)
{
	thread_t	*td;
	int	cpu, i, retired;

	if (!thread_has_dead()) {
		return;
	}

	retired = 0;
	cpu = (int)pcpu_current()->cpu_index;
	thread_lock();
	for (i = 0; i < MAX_THREADS; i++) {
		td = &thread_table[i];
		if (td->used && td != current &&
		    thread_state_get(td) == PROC_STATE_TERMINATED &&
		    td->running_cpu == cpu &&
		    !smp_thread_is_current_anywhere(td)) {
			__atomic_store_n(&td->running_cpu, -1,
			    __ATOMIC_RELEASE);
			thread_retired_dead();
			retired++;
		}
	}
	thread_unlock();

	if (retired > 0 && current != NULL &&
	    thread_state_get(current) != PROC_STATE_TERMINATED &&
	    process_has_reapable()) {
		(void)apc_queue_kernel(current, scheduler_reap_apc, 0, 0, 0);
	}
}

static void
scheduler_redirect_to_death(thread_t *td, registers_t *regs, int code)
{
	u64	rsp;

	rsp = (td->kernel_stack - 64) & ~0xFULL;
	rsp -= 8;

	regs->rip = (u64)process_exit_signalled;
	regs->cs = KERNEL_CS;
	regs->ss = KERNEL_DS;
	regs->rsp = rsp;
	regs->err_code = 0;
	regs->rflags = 0x202;
	regs->rdi = (u64)(u32)code;
}

static void
scheduler_user_return_work(registers_t *regs)
{
	process_t	*proc;
	thread_t	*td;
	int		sig;

	if (!regs || (regs->cs & 3) != 3) {
		return;
	}

	td = thread_current();
	if (!td || td->state == PROC_STATE_TERMINATED) {
		return;
	}
	proc = td->proc;
	if (!proc || proc->pid == 0) {
		return;
	}

	sig = signal_fatal_pending(proc);
	if (sig > 0) {
		signal_clear_pending(proc, sig);
		scheduler_redirect_to_death(td, regs, 128 + sig);
		return;
	}

	(void)apc_deliver(td, regs, APC_AT_USER_RETURN);
}

static void
scheduler_switch(registers_t *regs, int voluntary)
{
	thread_t	*current, *next;
	u32		trace_reason;
	int		cpu;

	if (smp_lock_depth() > 1) {
		return;
	}
	scheduler_user_return_work(regs);

	cpu = (int)pcpu_current()->cpu_index;
	current = thread_current();
	if (!current) {
		spin_lock(&sched_spin);
		thread_lock();
		next = pick_next_thread(NULL);
		if (!next || next->state != PROC_STATE_RUNNABLE) {
			thread_unlock();
			spin_unlock(&sched_spin);
			return;
		}
		thread_set_current(next);
		thread_unlock();
		spin_unlock(&sched_spin);
		if (next->proc && next->proc->cr3 != 0) {
			pmap_load(next->proc->cr3);
		}
		trace_sched_switch(NULL, next, TRACE_SCHED_BOOT, regs);
		thread_load_context(next, regs);
		sched_return_pending[cpu] = regs;
		return;
	}

	if (!voluntary && (regs->cs & 3) == 0 &&
	    thread_state_get(current) == PROC_STATE_RUNNING) {
		return;
	}

	if (thread_state_get(current) == PROC_STATE_SLEEPING) {
		spin_lock(&sched_spin);
		thread_lock();
		next = pick_next_thread(current);
		if (!next || next == current) {
			thread_runq_remove(current);
			thread_unlock();
			spin_unlock(&sched_spin);
			return;
		}
		thread_save_context(current, regs);
		current->running_cpu = -1;
		thread_set_current(next);
		thread_unlock();
		spin_unlock(&sched_spin);
		trace_sched_switch(current, next, TRACE_SCHED_SLEEP, regs);
		if (next->proc && next->proc->cr3 != 0 &&
		    next->proc->cr3 != pmap_get_cr3()) {
			pmap_load(next->proc->cr3);
		}
		thread_load_context(next, regs);
		sched_return_pending[cpu] = regs;
		return;
	}

	trace_reason = TRACE_SCHED_PREEMPT;
	spin_lock(&sched_spin);
	scheduler_retire_dead(current);
	process_reap();

	thread_lock();
	thread_save_context(current, regs);

	if (current->state == PROC_STATE_RUNNING) {
		thread_state_set(current, PROC_STATE_RUNNABLE);
		current->running_cpu = -1;
		thread_runq_enqueue(current);
	} else if (current->state != PROC_STATE_TERMINATED) {
		current->running_cpu = -1;
	}

	next = pick_next_thread(current);
	if (!next || next == current) {
		if (current->state == PROC_STATE_TERMINATED) {
			next = pick_any_runnable_thread(current);
		}
	}

	if (!next || next == current) {
		thread_runq_remove(current);
		if (current->state == PROC_STATE_TERMINATED) {
			current->running_cpu = cpu;
			thread_unlock();
			spin_unlock(&sched_spin);
			return;
		}
		thread_state_set(current, PROC_STATE_RUNNING);
		current->running_cpu = cpu;
		thread_unlock();
		spin_unlock(&sched_spin);
		return;
	}

	if (current->state == PROC_STATE_TERMINATED) {
		trace_reason = TRACE_SCHED_EXIT;
	}
	thread_set_current(next);
	thread_unlock();
	spin_unlock(&sched_spin);
	trace_sched_switch(current, next, trace_reason, regs);
	if (next->proc && next->proc->cr3 != 0 &&
	    next->proc->cr3 != pmap_get_cr3()) {
		pmap_load(next->proc->cr3);
	}

	thread_load_context(next, regs);
	sched_return_pending[cpu] = regs;
}

void
scheduler_tick(registers_t *regs)
{
	static u32	last_magic = 0;
	process_t	*proc;

	if (last_magic == 0) {
		last_magic = g_chainfs.superblock.magic;
	} else if (g_chainfs.superblock.magic != last_magic) {
		proc = process_current();
		printk("[CHAINFS] magic changed in tick "
		    "(pid=%d) old=0x%x new=0x%x "
		    "rip=%p cs=0x%x cr3=%p phys=%p init_phys=%p\n",
		    proc ? proc->pid : -1, last_magic,
		    g_chainfs.superblock.magic,
		    (void *)(regs ? regs->rip : 0),
		    regs ? regs->cs : 0,
		    (void *)pmap_get_cr3(),
		    (void *)pmap_extract((u64)&g_chainfs),
		    (void *)g_chainfs_phys);
		last_magic = g_chainfs.superblock.magic;
	}

	if (!regs) {
		return;
	}
	trace_sched_tick(regs);
	scheduler_switch(regs, 0);
}

void
scheduler_yield(registers_t *regs)
{
	if (!regs) {
		return;
	}
	scheduler_switch(regs, 1);
}
