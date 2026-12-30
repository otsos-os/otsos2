/* !DEFINES!

$define %type api_cpu_counters as shared snapshot data
$define %type api_cpu_stats_entry as shared snapshot data
$define %type api_cpu_entry as shared snapshot data
$define %type api_proc_info as shared snapshot data
$define %type api_net_iface as shared snapshot data
$define %type api_bus_device as a device with snapshot-local IDs
$define %type sysctl_info as public metadata for one named value
$define %type sysctl_io as a native scatter buffer for one parameter

*/

/* !SPACE!

$space %export api_cpu_counters
$space %export api_cpu_stats_entry
$space %export api_cpu_entry
$space %export api_proc_info
$space %export api_net_iface
$space %export api_bus_device
$space %export sysctl_info
$space %export sysctl_io

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef API_SYSCTL_ABI_H
#define API_SYSCTL_ABI_H

#define SYSCTL_READ 1
#define SYSCTL_INFO 2
#define SYSCTL_NEXT 3
#define SYSCTL_WRITE 4
#define SYSCTL_NAMELEN 96
#define SYSCTL_BATCH 32

#define SYSCTL_U32 1
#define SYSCTL_U64 2
#define SYSCTL_STRING 3
#define SYSCTL_BYTES 4
#define SYSCTL_TABLE 5

#define SYSCTL_PRIV 1
#define SYSCTL_WR 2
#define SYSCTL_PREFIX 1

struct sysctl_info {
	char name[SYSCTL_NAMELEN];
	char description[96];
	char format[32];
	unsigned int type, flags, stride, limit;
};

/* length is capacity on entry and actual bytes on return. NULL probes size.
 * PREFIX permits a whole-record prefix of a table. Zero type accepts any.
 */
struct sysctl_io {
	const char *name;
	void *data;
	unsigned long length;
	unsigned int type, flags;
};

struct api_cpu_counters {
	unsigned long user_ns, kernel_ns, idle_ns, irq_ns;
	unsigned long context_switches, interrupts, syscalls;
};

struct api_cpu_stats_entry {
	struct api_cpu_counters counters;
	unsigned int cpu_index, online;
};

#define API_CPUINFO_MAX_CPUS 32
#define API_CPUINFO_MAX_PIDS 64

struct api_cpu_entry {
	unsigned int cpu_index;
	unsigned int lapic_id;
	unsigned int present;
	unsigned int online;
	unsigned int pid;
	unsigned int tid;
	unsigned int state;
	unsigned int pid_count;
	unsigned int pids[API_CPUINFO_MAX_PIDS];
	char proc_name[32];
};

struct api_proc_info {
	unsigned int pid;
	unsigned int ppid;
	char name[32];
	unsigned int state;
};

struct api_net_iface {
	unsigned int ifindex;
	unsigned int flags;
	unsigned int ip;
	unsigned int netmask;
	unsigned int gateway;
	unsigned int mtu;
	unsigned char mac[6];
	unsigned char pad[2];
	char name[16];
	char device[16];
};

/* IDs are local to one read. Zero parent denotes a root. */
struct api_bus_device {
	unsigned int id, parent, state, resources, failed;
	char name[48], driver[32];
};

#endif
