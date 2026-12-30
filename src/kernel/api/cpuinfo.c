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
#include <kernel/api/api.h>
#include <kernel/process.h>
#include <kernel/scheduler/scheduler.h>
#include <kernel/smp/pcpu.h>
#include <kernel/smp/smp.h>
#include <kernel/thread.h>
#include <kernel/sysctl/sysctl.h>
#include <mlibc/mlibc.h>

_Static_assert(PCPU_MAX_CPUS <= API_CPUINFO_MAX_CPUS,
    "placement buffer must cover all CPUs");

struct placement_view {
	u32 entry_count;
	struct api_cpu_entry entries[PCPU_MAX_CPUS];
};

static int
sample_placement(void *data)
{
	struct placement_view *buf;
	int cpu, cpus, i;

	buf = data;
	cpus = smp_cpu_count();
	if (cpus <= 0 || cpus > PCPU_MAX_CPUS) {
		return (-API_ERR_RETRY);
	}
	buf->entry_count = (u32)cpus;

	for (cpu = 0; cpu < cpus; cpu++) {
		struct api_cpu_entry *entry;
		struct smp_cpu *smp_cpu;
		thread_t *td;
		process_t *proc;
		int j;
		entry = &buf->entries[cpu];
		smp_cpu = &smp_cpu_map[cpu];
		td = smp_cpu->current_thread;
		proc = td ? td->proc : NULL;
		entry->cpu_index = (u32)cpu;
		entry->lapic_id = smp_cpu->lapic_id;
		entry->present = (cpu == 0) ? 1 : smp_cpu->present;
		entry->online = entry->present && smp_cpu->online;
		entry->pid = proc ? proc->pid : 0;
		entry->tid = td ? td->tid : 0;
		entry->state = td ? (u32)td->state : 0;

		if (!proc) {
			continue;
		}
		for (j = 0; j < 31 && proc->name[j] != '\0'; j++) {
			entry->proc_name[j] = proc->name[j];
		}
		entry->proc_name[j] = '\0';
	}

	for (i = 0; i < MAX_PROCESSES; i++) {
		process_t *proc;
		int proc_cpu;

		proc = &process_table[i];
		if (proc->pid == 0) {
			continue;
		}
		proc_cpu = proc->last_cpu;
		if (proc_cpu < 0) {
			proc_cpu = proc->preferred_cpu;
		}
		if (proc_cpu < 0 || proc_cpu >= cpus) {
			continue;
		}
		if (buf->entries[proc_cpu].pid_count >= API_CPUINFO_MAX_PIDS) {
			continue;
		}
		buf->entries[proc_cpu].pids[buf->entries[proc_cpu].pid_count++] =
			proc->pid;
	}

	return (0);
}

static const struct ctl_field placement_fields[] = {
	CTL_TABLE(placement_view, entries, entry_count,
	    "kern.sched.placement", "cpu_placement",
	    "Current thread and process placement per CPU"),
};
CTL_SOURCE(placement_source, placement_view, placement_fields,
    sample_placement, NULL);

static void
cpu_stats_add(struct api_cpu_counters *sum,
    const struct api_cpu_counters *cpu)
{
	sum->user_ns += cpu->user_ns;
	sum->kernel_ns += cpu->kernel_ns;
	sum->idle_ns += cpu->idle_ns;
	sum->irq_ns += cpu->irq_ns;
	sum->context_switches += cpu->context_switches;
	sum->interrupts += cpu->interrupts;
	sum->syscalls += cpu->syscalls;
}

struct cpu_accounting {
	struct api_cpu_stats_entry entries[PCPU_MAX_CPUS];
	struct api_cpu_counters total;
	u64 uptime_ns;
	u32 flags, cpu_count, online_count, runnable_threads;
};

static int
sample_accounting(void *data)
{
	scheduler_cpu_sample_t samples[PCPU_MAX_CPUS];
	scheduler_time_snapshot_t time;
	struct api_cpu_stats_entry *entry;
	struct cpu_accounting *stats;
	scheduler_cpu_sample_t *sample;
	u32 i;

	stats = data;
	stats->cpu_count = smp_cpu_count();
	if (!stats->cpu_count || stats->cpu_count > PCPU_MAX_CPUS) {
		return (-API_ERR_RETRY);
	}
	stats->runnable_threads = thread_runq_count();
	scheduler_cpu_snapshot(&time, samples);
	stats->uptime_ns = time.uptime.sec * NSEC_PER_SEC +
	    bintime_frac_to_nsec(time.uptime.frac);
	if (time.sampled) {
		stats->flags |= API_CPU_STATS_SAMPLED;
	}
	for (i = 0; i < stats->cpu_count; i++) {
		sample = &samples[i];
		entry = &stats->entries[i];
		entry->cpu_index = i;
		entry->online = sample->online;
		entry->counters.user_ns = sample->user_ns;
		entry->counters.kernel_ns = sample->kernel_ns;
		entry->counters.idle_ns = sample->idle_ns;
		entry->counters.irq_ns = sample->irq_ns;
		entry->counters.context_switches = sample->switches;
		entry->counters.interrupts = sample->interrupts;
		entry->counters.syscalls = sample->syscalls;
		if (entry->online) {
			stats->online_count++;
			cpu_stats_add(&stats->total, &entry->counters);
		}
	}
	return (0);
}

static const struct ctl_field accounting_fields[] = {
	CTL_FIELD(cpu_accounting, flags,
	    "kern.sched.accounting.flags", SYSCTL_U32, 0,
	    "Accounting flags (bit 0 means tick sampling)"),
	CTL_FIELD(cpu_accounting, cpu_count,
	    "hw.ncpu", SYSCTL_U32, 0,
	    "Detected logical processors"),
	CTL_FIELD(cpu_accounting, online_count,
	    "hw.ncpuonline", SYSCTL_U32, 0,
	    "Online logical processors"),
	CTL_FIELD(cpu_accounting, runnable_threads,
	    "kern.sched.runq.length", SYSCTL_U32, 0,
	    "Threads waiting for a processor"),
	CTL_FIELD(cpu_accounting, uptime_ns,
	    "kern.uptime_ns", SYSCTL_U64, 0,
	    "Monotonic time since boot in ns"),
	CTL_FIELD(cpu_accounting, total.user_ns,
	    "kern.sched.time.user_ns", SYSCTL_U64, 0,
	    "Online CPU time in user mode in ns"),
	CTL_FIELD(cpu_accounting, total.kernel_ns,
	    "kern.sched.time.kernel_ns", SYSCTL_U64, 0,
	    "Online CPU time in kernel mode in ns"),
	CTL_FIELD(cpu_accounting, total.idle_ns,
	    "kern.sched.time.idle_ns", SYSCTL_U64, 0,
	    "Online CPU idle time in ns"),
	CTL_FIELD(cpu_accounting, total.irq_ns,
	    "kern.sched.time.irq_ns", SYSCTL_U64, 0,
	    "Online CPU interrupt time in ns"),
	CTL_FIELD(cpu_accounting, total.context_switches,
	    "kern.sched.events.switches", SYSCTL_U64, 0,
	    "Thread switches on online CPUs"),
	CTL_FIELD(cpu_accounting, total.interrupts,
	    "kern.sched.events.interrupts", SYSCTL_U64, 0,
	    "Hardware interrupts on online CPUs"),
	CTL_FIELD(cpu_accounting, total.syscalls,
	    "kern.sched.events.syscall_entries", SYSCTL_U64, 0,
	    "Native and POSIX syscall entries on online CPUs"),
	CTL_TABLE(cpu_accounting, entries, cpu_count,
	    "kern.sched.percpu", "cpu_accounting",
	    "CPU time and events by logical processor"),
};
CTL_SOURCE(accounting_source, cpu_accounting, accounting_fields,
    sample_accounting, NULL);
