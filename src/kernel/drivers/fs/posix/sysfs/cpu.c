/* !DEFINES!

$define %func sysfs_cpu_list as function with args selector, buffer, size
$define %func sysfs_cpu_show as function with args identity, selector, buffer, size
$define %func sysfs_build_cpu as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_cpu
$space %internal sysfs_cpu_list, sysfs_cpu_show

*/

/*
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

#include <kernel/drivers/fs/posix/sysfs/internal.h>
#include <kernel/smp/smp.h>
#include <kernel/api/errno.h>

enum { CPU_POSSIBLE, CPU_PRESENT, CPU_ONLINE, CPU_OFFLINE, CPU_MAX,
	CPU_LOCAL_ONLINE };
static int
sysfs_cpu_list(u32 selector, char *buf, size_t size)
{
	size_t used;
	int i, first, last, selected, length;

	used = 0;
	first = -1;
	for (i = 0; i <= SMP_MAX_CPUS; i++) {
		selected = i < SMP_MAX_CPUS && smp_cpu_map[i].present &&
		    (selector == CPU_POSSIBLE || selector == CPU_PRESENT ||
		    (selector == CPU_ONLINE && smp_cpu_map[i].online) ||
		    (selector == CPU_OFFLINE && !smp_cpu_map[i].online));
		if (selected && first < 0) {
			first = i;
		}
		if (selected || first < 0) {
			continue;
		}
		last = i - 1;
		length = sysfs_format(buf + used, size - used,
		    "%s%d", used == 0 ? "" : ",", first);
		if (length < 0) {
			return (length);
		}
		used += length;
		if (last != first) {
			length = sysfs_format(buf + used, size - used, "-%d", last);
			if (length < 0) {
				return (length);
			}
			used += length;
		}
		first = -1;
	}
	length = sysfs_format(buf + used, size - used, "\n");
	return (length < 0 ? length : (int)used + length);
}

static int
sysfs_cpu_show(u64 identity, u32 selector, char *buf, size_t size)
{
	u32 cpu;

	if (selector == CPU_MAX) {
		return (sysfs_format(buf, size, "%u\n", SMP_MAX_CPUS - 1));
	}
	if (selector == CPU_LOCAL_ONLINE) {
		cpu = identity - 1;
		if (cpu >= SMP_MAX_CPUS || !smp_cpu_map[cpu].present) {
			return (-API_ERR_NODEV);
		}
		return (sysfs_format(buf, size, "%u\n", smp_cpu_map[cpu].online));
	}
	return (sysfs_cpu_list(selector, buf, size));
}

#define ATTR(name, id) { name, id, 0444, sysfs_cpu_show, NULL }
static const sysfs_attribute_t cpu_root_attributes[] = {
	ATTR("possible", CPU_POSSIBLE), ATTR("present", CPU_PRESENT),
	ATTR("online", CPU_ONLINE), ATTR("offline", CPU_OFFLINE),
	ATTR("kernel_max", CPU_MAX)
};
static const sysfs_attribute_t cpu_attributes[] = {
	ATTR("online", CPU_LOCAL_ONLINE)
};

void
sysfs_build_cpu(sysfs_catalog_t *catalog)
{
	char path[128], link[128];
	int i;

	sysfs_directory(catalog, "/bus/cpu/devices", 0);
	sysfs_directory(catalog, "/bus/cpu/drivers", 0);
	sysfs_attributes(catalog, "/devices/system/cpu", 0, cpu_root_attributes,
	    SYSFS_COUNT(cpu_root_attributes));
	for (i = 0; i < SMP_MAX_CPUS; i++) {
		if (!smp_cpu_map[i].present) {
			continue;
		}
		sysfs_format(path, sizeof(path), "/devices/system/cpu/cpu%d", i);
		sysfs_directory(catalog, path, (u64)i + 1);
		sysfs_attributes(catalog, path, (u64)i + 1, cpu_attributes,
		    SYSFS_COUNT(cpu_attributes));
		sysfs_format(link, sizeof(link), "%s/subsystem", path);
		sysfs_symlink(catalog, link, "/bus/cpu");
		sysfs_format(link, sizeof(link), "/bus/cpu/devices/cpu%d", i);
		sysfs_symlink(catalog, link, path);
	}
}

