/* !DEFINES!

$define %type cpu_mode as mutually exclusive CPU execution states
$define %type cpu_interval as pending interval under a sequence counter
$define %func cpu_ns as function with args const struct bintime *
$define %func cpu_charge as procedure with args pcpu_t *, u32, u64
$define %func cpu_transition as procedure with args u32
$define %func scheduler_syscall_enter as procedure with args void
$define %func scheduler_cpu_online as procedure with args void
$define %func scheduler_user_enter as procedure with args void
$define %func scheduler_trap_enter as function with args const registers_t *
$define %func scheduler_trap_leave as procedure with args const registers_t *,
    u32
$define %func scheduler_account_tick as procedure with args u32
$define %func scheduler_cpu_idle as procedure with args void
$define %func cpu_read as function with args pcpu_t *, struct cpu_interval *,
    scheduler_cpu_sample_t *
$define %func scheduler_cpu_snapshot as procedure with args
    scheduler_time_snapshot_t *, scheduler_cpu_sample_t *
$define %func scheduler_time_snapshot as procedure with args
    scheduler_time_snapshot_t *

*/

/* !SPACE!

$space %internal cpu_ns, cpu_charge, cpu_transition, cpu_read
$space %export scheduler_syscall_enter, scheduler_user_enter
$space %export scheduler_cpu_online
$space %export scheduler_trap_enter, scheduler_trap_leave
$space %export scheduler_account_tick, scheduler_cpu_idle
$space %export scheduler_cpu_snapshot, scheduler_time_snapshot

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
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/interrupts/irq.h>
#include <kernel/scheduler/scheduler.h>
#include <kernel/smp/pcpu.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>

/* Zero-initialized CPUs begin in kernel mode. */
enum cpu_mode {
	CPU_KERNEL,
	CPU_USER,
	CPU_IDLE,
	CPU_IRQ
};

struct cpu_interval {
	u64 start;
	u32 generation, mode;
};

static u64
cpu_ns(const struct bintime *time)
{
	return (time->sec * NSEC_PER_SEC + bintime_frac_to_nsec(time->frac));
}

void
scheduler_cpu_online(void)
{
	struct bintime time;
	pcpu_t *pc;

	pc = pcpu_current();
	binuptime(&time);
	__atomic_store_n(&pc->mode_start_ns, cpu_ns(&time), __ATOMIC_RELEASE);
}

static void
cpu_charge(pcpu_t *pc, u32 mode, u64 elapsed)
{
	u64 *total;

	switch (mode) {
	case CPU_USER:
		total = &pc->user_ns;
		break;
	case CPU_IDLE:
		total = &pc->idle_ns;
		break;
	case CPU_IRQ:
		total = &pc->irq_ns;
		break;
	default:
		total = &pc->kernel_ns;
		break;
	}
	__atomic_store_n(total, __atomic_load_n(total, __ATOMIC_RELAXED) +
	    elapsed, __ATOMIC_RELAXED);
}

/* Only the local CPU writes these fields, with interrupts masked. */
static void
cpu_transition(u32 mode)
{
	struct bintime time;
	pcpu_t *pc;
	u64 now, start;
	u32 previous;

	if (!pcpu_is_ready()) {
		return;
	}
	pc = pcpu_current();
	previous = __atomic_load_n(&pc->cpu_mode, __ATOMIC_RELAXED);
	if (previous == mode) {
		return;
	}
	__atomic_fetch_add(&pc->account_generation, 1, __ATOMIC_ACQ_REL);
	if (time_uptime_is_tick()) {
		/* Never interpolate a period already charged by sampling. */
		__atomic_store_n(&pc->mode_start_ns, ~0ULL, __ATOMIC_RELAXED);
	} else {
		binuptime(&time);
		now = cpu_ns(&time);
		start = __atomic_load_n(&pc->mode_start_ns, __ATOMIC_RELAXED);
		if (now >= start) {
			cpu_charge(pc, previous, now - start);
		}
		__atomic_store_n(&pc->mode_start_ns, now, __ATOMIC_RELAXED);
	}
	__atomic_store_n(&pc->cpu_mode, mode, __ATOMIC_RELAXED);
	__atomic_fetch_add(&pc->account_generation, 1, __ATOMIC_RELEASE);
}

void
scheduler_syscall_enter(void)
{
	cpu_transition(CPU_KERNEL);
	__atomic_fetch_add(&pcpu_current()->syscall_count, 1, __ATOMIC_RELAXED);
}

void
scheduler_user_enter(void)
{
	cpu_transition(CPU_USER);
}

u32
scheduler_trap_enter(const registers_t *regs)
{
	pcpu_t *pc;
	u32 previous, vector;

	if (!pcpu_is_ready()) {
		return (CPU_KERNEL);
	}
	pc = pcpu_current();
	previous = __atomic_load_n(&pc->cpu_mode, __ATOMIC_RELAXED);
	vector = (u32)regs->int_no;
	if (vector == IRQ_VECTOR_SYSCALL) {
		scheduler_syscall_enter();
	} else if (vector < IRQ_VECTOR_FIRST ||
	    irq_vector_is_software(vector) || vector == IRQ_VECTOR_SPURIOUS) {
		cpu_transition(CPU_KERNEL);
	} else {
		pc->interrupted_mode = previous;
		cpu_transition(CPU_IRQ);
		__atomic_fetch_add(&pc->irq_count, 1, __ATOMIC_RELAXED);
	}
	return (previous);
}

void
scheduler_trap_leave(const registers_t *regs, u32 previous)
{
	/* A switch can replace the saved frame. HLT resumes in kernel code. */
	if (trap_from_user(regs)) {
		cpu_transition(CPU_USER);
	} else {
		cpu_transition(previous == CPU_IRQ ? CPU_IRQ : CPU_KERNEL);
	}
}

/*
 * A tick clock cannot measure sub-tick intervals. Sample the interrupted
 * mode once per local timer tick and retain fractional nanoseconds.
 */
void
scheduler_account_tick(u32 frequency)
{
	pcpu_t *pc;
	u64 period;

	if (!time_uptime_is_tick() || frequency == 0) {
		return;
	}
	pc = pcpu_current();
	period = NSEC_PER_SEC + pc->tick_remainder;
	pc->tick_remainder = period % frequency;
	__atomic_fetch_add(&pc->account_generation, 1, __ATOMIC_ACQ_REL);
	cpu_charge(pc, pc->interrupted_mode, period / frequency);
	__atomic_fetch_add(&pc->account_generation, 1, __ATOMIC_RELEASE);
}

void
scheduler_cpu_idle(void)
{
	u64 flags;

	__asm__ volatile("pushfq; pop %0; cli" : "=r"(flags) :: "memory");
	witness_check_sleep("scheduler_cpu_idle");
	cpu_transition(CPU_IDLE);
	__asm__ volatile("sti; hlt; cli" ::: "memory");
	cpu_transition(CPU_KERNEL);
	spin_flags_restore(flags);
}

static int
cpu_read(pcpu_t *pc, struct cpu_interval *open, scheduler_cpu_sample_t *sample)
{
	open->generation = __atomic_load_n(&pc->account_generation,
	    __ATOMIC_ACQUIRE);
	if (open->generation & 1U) {
		return (0);
	}
	open->start = __atomic_load_n(&pc->mode_start_ns, __ATOMIC_RELAXED);
	open->mode = __atomic_load_n(&pc->cpu_mode, __ATOMIC_RELAXED);
	sample->kernel_ns = __atomic_load_n(&pc->kernel_ns, __ATOMIC_RELAXED);
	sample->user_ns = __atomic_load_n(&pc->user_ns, __ATOMIC_RELAXED);
	sample->idle_ns = __atomic_load_n(&pc->idle_ns, __ATOMIC_RELAXED);
	sample->irq_ns = __atomic_load_n(&pc->irq_ns, __ATOMIC_RELAXED);
	sample->switches = __atomic_load_n(&pc->switch_count, __ATOMIC_RELAXED);
	sample->interrupts = __atomic_load_n(&pc->irq_count, __ATOMIC_RELAXED);
	sample->syscalls = __atomic_load_n(&pc->syscall_count,
	    __ATOMIC_RELAXED);
	return (1);
}

/*
 * Validate every interval around one clock read, including open idle time.
 * The caller provides PCPU_MAX_CPUS entries. Event counts are independent.
 */
void
scheduler_cpu_snapshot(scheduler_time_snapshot_t *time,
    scheduler_cpu_sample_t *samples)
{
	struct cpu_interval open[PCPU_MAX_CPUS];
	u64 now, elapsed, idle;
	u32 i;

	for (;;) {
		for (i = 0; i < PCPU_MAX_CPUS; i++) {
			if (!cpu_read(&pcpu_data[i], &open[i], &samples[i])) {
				break;
			}
		}
		if (i != PCPU_MAX_CPUS) {
			__asm__ volatile("pause");
			continue;
		}
		time->sampled = time_uptime_is_tick();
		binuptime(&time->uptime);
		__atomic_thread_fence(__ATOMIC_ACQUIRE);
		for (i = 0; i < PCPU_MAX_CPUS; i++) {
			if (open[i].generation != __atomic_load_n(
			    &pcpu_data[i].account_generation,
			    __ATOMIC_RELAXED)) {
				break;
			}
		}
		if (i == PCPU_MAX_CPUS) {
			break;
		}
	}
	now = cpu_ns(&time->uptime);
	idle = 0;
	for (i = 0; i < PCPU_MAX_CPUS; i++) {
		elapsed = 0;
		samples[i].online = smp_cpu_map[i].present &&
		    __atomic_load_n(&smp_cpu_map[i].online, __ATOMIC_ACQUIRE);
		if (!time->sampled && now >= open[i].start &&
		    samples[i].online) {
			elapsed = now - open[i].start;
		}
		switch (open[i].mode) {
		case CPU_KERNEL:
			samples[i].kernel_ns += elapsed;
			break;
		case CPU_USER:
			samples[i].user_ns += elapsed;
			break;
		case CPU_IDLE:
			samples[i].idle_ns += elapsed;
			break;
		case CPU_IRQ:
			samples[i].irq_ns += elapsed;
			break;
		}
		idle += samples[i].idle_ns;
	}
	time->idle.sec = idle / NSEC_PER_SEC;
	time->idle.frac = 0;
	bintime_add_ns(&time->idle, idle % NSEC_PER_SEC);
}

void
scheduler_time_snapshot(scheduler_time_snapshot_t *snapshot)
{
	scheduler_cpu_sample_t samples[PCPU_MAX_CPUS];

	if (snapshot != NULL) {
		scheduler_cpu_snapshot(snapshot, samples);
	}
}
