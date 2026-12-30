/* !DEFINES!

$define %func sysCpuStats as function with args struct api_cpu_stats *,
    struct api_cpu_stats_entry *, uint32_t
$define %func sysCpuUsage as function with args const struct api_cpu_counters *,
    const struct api_cpu_counters *

$define %type api_sysinfo as struct with kernel identity strings
$define %type api_kmeminfo as struct with native kernel memory data
$define %type api_timeinfo as struct with native time data
$define %func sysMemInfo as function with args struct api_meminfo *
$define %func sysKmemInfo as function with args struct api_kmeminfo *
$define %func sysCpuInfo as function with args struct api_cpuinfo *
$define %func sysInfo as function with args api_sysinfo *

*/

/* !SPACE!

$space %export sysCpuStats, sysCpuUsage

$space %export sysInfo, sysMemInfo, sysKmemInfo, sysCpuInfo, sysRandom
$space %export sysTimeInfo, sysTime

*/

#include <native.h>
#include <stddef.h>
#include <string.h>
#include "private.h"

int
sysInfo(struct api_sysinfo *buf)
{
	struct sysctl_io io[6];

	if (!buf) {
		errno = EFAULT;
		return (-1);
	}
	memset(buf, 0, sizeof(*buf));
	io[0] = SYSCTL_ITEM("kern.ostype",
	    buf->sysname, SYSCTL_STRING);
	io[1] = SYSCTL_ITEM("kern.osrelease",
	    buf->release, SYSCTL_STRING);
	io[2] = SYSCTL_ITEM("kern.version",
	    buf->version, SYSCTL_STRING);
	io[3] = SYSCTL_ITEM("hw.machine",
	    buf->machine, SYSCTL_STRING);
	io[4] = SYSCTL_ITEM("kern.hostname",
	    buf->nodename, SYSCTL_STRING);
	io[5] = SYSCTL_ITEM("kern.domainname",
	    buf->domainname, SYSCTL_STRING);
	if (sysctlReadv(io, 6) < 0) {
		return (-1);
	}
	return (0);
}

int
sysMemInfo(struct api_meminfo *buf)
{
	struct sysctl_io io[10];

	if (!buf) {
		errno = EFAULT;
		return (-1);
	}
	memset(buf, 0, sizeof(*buf));
	io[0] = SYSCTL_ITEM("vm.ram.total_kb",
	    buf->ram_total_kb, SYSCTL_U64);
	io[1] = SYSCTL_ITEM("vm.ram.free_kb",
	    buf->ram_free_kb, SYSCTL_U64);
	io[2] = SYSCTL_ITEM("vm.page.total",
	    buf->pages_total, SYSCTL_U64);
	io[3] = SYSCTL_ITEM("vm.page.free",
	    buf->pages_free, SYSCTL_U64);
	io[4] = SYSCTL_ITEM("vm.page.active",
	    buf->pages_active, SYSCTL_U64);
	io[5] = SYSCTL_ITEM("vm.page.inactive",
	    buf->pages_inactive, SYSCTL_U64);
	io[6] = SYSCTL_ITEM("vm.page.cache",
	    buf->pages_cache, SYSCTL_U64);
	io[7] = SYSCTL_ITEM("vm.page.wired",
	    buf->pages_wired, SYSCTL_U64);
	io[8] = SYSCTL_ITEM("vm.map.base",
	    buf->mmap_base, SYSCTL_U64);
	io[9] = SYSCTL_ITEM("vm.map.limit",
	    buf->mmap_limit, SYSCTL_U64);
	if (sysctlReadv(io, 10) < 0) {
		return (-1);
	}
	buf->user_heap_base = buf->mmap_base;
	buf->user_heap_size_kb = (buf->mmap_limit - buf->mmap_base) / 1024;
	return (0);
}

int
sysKmemInfo(struct api_kmeminfo *buf)
{
	struct sysctl_io io[4];

	if (!buf) {
		errno = EFAULT;
		return (-1);
	}
	memset(buf, 0, sizeof(*buf));
	io[0] = SYSCTL_ITEM("vm.kmem.total_kb",
	    buf->kmem_heap_total_kb, SYSCTL_U64);
	io[1] = SYSCTL_ITEM("vm.kmem.used_kb",
	    buf->kmem_heap_used_kb, SYSCTL_U64);
	io[2] = SYSCTL_ITEM("vm.kmem.free_kb",
	    buf->kmem_heap_free_kb, SYSCTL_U64);
	io[3] = SYSCTL_ITEM("vm.boot.free_kb",
	    buf->bootmem_free_kb, SYSCTL_U64);
	if (sysctlReadv(io, 4) < 0) {
		return (-1);
	}
	return (0);
}

int
sysCpuInfo(struct api_cpuinfo *buf)
{
	struct sysctl_io io;

	if (!buf) {
		errno = EFAULT;
		return (-1);
	}
	memset(buf, 0, sizeof(*buf));
	io = SYSCTL_ITEM("kern.sched.placement", buf->entries, SYSCTL_TABLE);
	if (sysctlReadv(&io, 1) < 0) {
		return (-1);
	}
	buf->entry_count = io.length / sizeof(buf->entries[0]);
	buf->cpu_count = buf->entry_count;
	return (0);
}

int
sysRandom(void *buf, size_t len)
{
	if (!__count_ok(len)) {
		return (-1);
	}
	return (__sysret_int(__syscall2(CALL_SYS_RANDOM, (long)buf,
	    (long)len)));
}

int
sysTimeInfo(struct api_timeinfo *buf)
{
	return (__sysret_int(__syscall1(CALL_SYS_TIMEINFO, (long)buf)));
}

int
sysTime(void)
{
	return (__sysret_int(__syscall0(CALL_SYS_TIME)));
}

int
sysCpuStats(struct api_cpu_stats *stats, struct api_cpu_stats_entry *entries,
    uint32_t capacity)
{
	struct sysctl_io io[13];

	if (!stats || (capacity && !entries)) {
		errno = EINVAL;
		return (-1);
	}
	memset(stats, 0, sizeof(*stats));
	stats->size = sizeof(*stats);
	stats->entry_size = sizeof(*entries);
	stats->entries = entries;
	stats->capacity = capacity;
	io[0] = SYSCTL_ITEM("kern.sched.accounting.flags",
	    stats->flags, SYSCTL_U32);
	io[1] = SYSCTL_ITEM("hw.ncpu",
	    stats->cpu_count, SYSCTL_U32);
	io[2] = SYSCTL_ITEM("hw.ncpuonline",
	    stats->online_count, SYSCTL_U32);
	io[3] = SYSCTL_ITEM("kern.sched.runq.length",
	    stats->runnable_threads, SYSCTL_U32);
	io[4] = SYSCTL_ITEM("kern.uptime_ns",
	    stats->uptime_ns, SYSCTL_U64);
	io[5] = SYSCTL_ITEM("kern.sched.time.user_ns",
	    stats->total.user_ns, SYSCTL_U64);
	io[6] = SYSCTL_ITEM("kern.sched.time.kernel_ns",
	    stats->total.kernel_ns, SYSCTL_U64);
	io[7] = SYSCTL_ITEM("kern.sched.time.idle_ns",
	    stats->total.idle_ns, SYSCTL_U64);
	io[8] = SYSCTL_ITEM("kern.sched.time.irq_ns",
	    stats->total.irq_ns, SYSCTL_U64);
	io[9] = SYSCTL_ITEM("kern.sched.events.switches",
	    stats->total.context_switches, SYSCTL_U64);
	io[10] = SYSCTL_ITEM("kern.sched.events.interrupts",
	    stats->total.interrupts, SYSCTL_U64);
	io[11] = SYSCTL_ITEM("kern.sched.events.syscall_entries",
	    stats->total.syscalls, SYSCTL_U64);
	io[12] = (struct sysctl_io){"kern.sched.percpu", entries,
	    capacity * sizeof(*entries), SYSCTL_TABLE, SYSCTL_PREFIX};
	if (sysctlReadv(io, 12 + (capacity != 0)) < 0) {
		return (-1);
	}
	if (capacity) {
		stats->entry_count = io[12].length / sizeof(*entries);
	}
	return (0);
}

int
sysCpuUsage(const struct api_cpu_counters *before,
    const struct api_cpu_counters *after)
{
	uint64_t busy, idle, total;

	if (!before || !after || after->user_ns < before->user_ns ||
	    after->kernel_ns < before->kernel_ns ||
	    after->irq_ns < before->irq_ns || after->idle_ns < before->idle_ns) {
		errno = EINVAL;
		return (-1);
	}
	busy = after->user_ns - before->user_ns;
	if (__builtin_add_overflow(busy, after->kernel_ns - before->kernel_ns,
	    &busy) || __builtin_add_overflow(busy, after->irq_ns -
	    before->irq_ns, &busy)) {
		errno = EOVERFLOW;
		return (-1);
	}
	idle = after->idle_ns - before->idle_ns;
	if (__builtin_add_overflow(busy, idle, &total)) {
		errno = EOVERFLOW;
		return (-1);
	}
	if (!total) {
		errno = EAGAIN;
		return (-1);
	}
	/* Keep the rounded ratio in 64 bits even for long sample windows. */
	while (total > UINT64_MAX / 10001) {
		total >>= 1;
		busy >>= 1;
	}
	return ((int)((busy * 10000 + total / 2) / total));
}
