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
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

int
api_cpuinfo(struct api_cpuinfo *user)
{
	struct api_cpuinfo *buf;
	int cpu, cpus, reported_cpus, i, error;

	buf = kmem_calloc(1, sizeof(*buf));
	if (buf == NULL) {
		return (-API_ERR_NO_MEMORY);
	}

	reported_cpus = smp_cpu_count();
	if (reported_cpus <= 0) {
		reported_cpus = 1;
	}
	cpus = reported_cpus;
	if (cpus > API_CPUINFO_MAX_CPUS) {
		cpus = API_CPUINFO_MAX_CPUS;
	}

	buf->cpu_count = (u32)reported_cpus;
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

	error = copyout(buf, user, sizeof(*buf));
	kmem_free(buf);
	return (error == 0 ? 0 : -API_ERR_BAD_ADDR);
}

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

int
api_cpu_stats(struct api_cpu_stats *user)
{
	scheduler_cpu_sample_t samples[PCPU_MAX_CPUS];
	struct api_cpu_stats stats;
	struct api_cpu_stats_entry entry;
	scheduler_time_snapshot_t time;
	struct api_cpu_stats_entry *entries;
	scheduler_cpu_sample_t *sample;
	u32 capacity, i;

	if (copyin(user, &stats, sizeof(stats)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (stats.size != sizeof(stats) || stats.entry_size != sizeof(entry) ||
	    (stats.capacity && !stats.entries)) {
		return (-API_ERR_BAD_VALUE);
	}
	entries = stats.entries;
	capacity = stats.capacity;
	memset(&stats, 0, sizeof(stats));
	stats.size = sizeof(stats);
	stats.entry_size = sizeof(entry);
	stats.entries = entries;
	stats.capacity = capacity;
	stats.cpu_count = smp_cpu_count();
	if (!stats.cpu_count || stats.cpu_count > PCPU_MAX_CPUS) {
		return (-API_ERR_RETRY);
	}
	stats.entry_count = capacity < stats.cpu_count ? capacity :
	    stats.cpu_count;
	if (stats.entry_count && !is_user_address(entries,
	    stats.entry_count * sizeof(entry))) {
		return (-API_ERR_BAD_ADDR);
	}
	stats.runnable_threads = thread_runq_count();
	scheduler_cpu_snapshot(&time, samples);
	stats.uptime_ns = time.uptime.sec * NSEC_PER_SEC +
	    bintime_frac_to_nsec(time.uptime.frac);
	if (time.sampled) {
		stats.flags |= API_CPU_STATS_SAMPLED;
	}
	for (i = 0; i < stats.cpu_count; i++) {
		sample = &samples[i];
		entry.cpu_index = i;
		entry.online = sample->online;
		entry.counters.user_ns = sample->user_ns;
		entry.counters.kernel_ns = sample->kernel_ns;
		entry.counters.idle_ns = sample->idle_ns;
		entry.counters.irq_ns = sample->irq_ns;
		entry.counters.context_switches = sample->switches;
		entry.counters.interrupts = sample->interrupts;
		entry.counters.syscalls = sample->syscalls;
		if (entry.online) {
			stats.online_count++;
			cpu_stats_add(&stats.total, &entry.counters);
		}
		if (i < stats.entry_count &&
		    copyout(&entry, &entries[i], sizeof(entry)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
	}
	if (copyout(&stats, user, sizeof(stats)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}
