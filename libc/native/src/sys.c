/* !DEFINES!

$define %func sysCpuStats as function with args struct api_cpu_stats *,
    struct api_cpu_stats_entry *, uint32_t
$define %func sysCpuUsage as function with args const struct api_cpu_counters *,
    const struct api_cpu_counters *

$define %type api_sysinfo as struct with kernel identity strings
$define %type api_kmeminfo as struct with native kernel memory data
$define %type api_timeinfo as struct with native time data
$define %func sysInfo as function with args api_sysinfo *

*/

/* !SPACE!

$space %export sysCpuStats, sysCpuUsage

$space %export sysInfo, sysMemInfo, sysKmemInfo, sysCpuInfo, sysRandom
$space %export sysTimeInfo, sysTime

*/

#include <native.h>
#include <stddef.h>
#include "private.h"

int
sysInfo(struct api_sysinfo *buf)
{
	return (__sysret_int(__syscall1(CALL_SYS_INFO, (long)buf)));
}

int
sysMemInfo(struct api_meminfo *buf)
{
	return (__sysret_int(__syscall1(CALL_SYS_MEMINFO, (long)buf)));
}
int
sysKmemInfo(struct api_kmeminfo *buf)
{
	return (__sysret_int(__syscall1(CALL_SYS_KMEMINFO, (long)buf)));
}

int
sysCpuInfo(struct api_cpuinfo *buf)
{
	return (__sysret_int(__syscall1(CALL_SYS_CPUINFO, (long)buf)));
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
	if (stats == NULL || (capacity != 0 && entries == NULL)) {
		errno = EINVAL;
		return (-1);
	}
	stats->size = sizeof(*stats);
	stats->entry_size = sizeof(*entries);
	stats->entries = entries;
	stats->capacity = capacity;
	return (__sysret_int(__syscall1(CALL_SYS_CPUSTATS, (long)stats)));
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
