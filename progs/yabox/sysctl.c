/* !DEFINES!

$define %func main as start with args int argc, char **argv
$define %func dump as procedure with args const unsigned char *data, size_t
    length
$define %func row as procedure with args const struct sysctl_info *info,
    const void *data, size_t index
$define %func print_value as procedure with args const struct sysctl_info
    *info, const unsigned char *data, size_t length
$define %func describe as procedure with args const struct sysctl_info *info
$define %func show as function with args const struct sysctl_info *info,
    size_t count, int walking
$define %func query as function with args const char *name
$define %func assign as function with args const char *name, const char
    *text

*/

/* !SPACE!

$space %export main
$space %internal dump
$space %internal row
$space %internal print_value
$space %internal describe
$space %internal show
$space %internal query
$space %internal assign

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

#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "yabox.h"

static int mode, quiet;

static void
dump(const unsigned char *data, size_t length)
{
	static const char digits[] = "0123456789abcdef";
	char line[48];
	size_t i, j, pos;

	for (i = 0; i < length; i += 16) {
		pos = 0;
		for (j = i; j < length && j < i + 16; j++) {
			if (j > i) {
				line[pos++] = ' ';
			}
			line[pos++] = digits[data[j] >> 4];
			line[pos++] = digits[data[j] & 15];
		}
		line[pos] = 0;
		printf("%s%04lx  %s", i ? "\n" : "", i, line);
	}
}

static void
row(const struct sysctl_info *info, const void *data, size_t index)
{
	char ip[16], gateway[16];
	const struct api_cpu_stats_entry *cpu;
	const struct api_cpu_counters *c;
	const struct api_cpu_entry *placement;
	const struct api_bus_device *dev;
	const struct api_net_iface *iface;
	const struct api_proc_info *proc;
	const char *format;

	format = info->format;
	if (!strcmp(format, "process") && info->stride == sizeof(*proc)) {
		proc = data;
		printf("pid=%u ppid=%u state=%u %s", proc->pid, proc->ppid,
		    proc->state, proc->name);
	} else if (!strcmp(format, "cpu_accounting") &&
	    info->stride == sizeof(*cpu)) {
		cpu = data;
		c = &cpu->counters;
		printf("cpu%u online=%u user_ns=%lu kernel_ns=%lu "
		    "idle_ns=%lu irq_ns=%lu switches=%lu interrupts=%lu "
		    "entries=%lu", cpu->cpu_index, cpu->online, c->user_ns,
		    c->kernel_ns, c->idle_ns, c->irq_ns, c->context_switches,
		    c->interrupts, c->syscalls);
	} else if (!strcmp(format, "cpu_placement") &&
	    info->stride == sizeof(*placement)) {
		placement = data;
		printf("cpu%u lapic=%u pid=%u tid=%u %s",
		    placement->cpu_index, placement->lapic_id, placement->pid,
		    placement->tid, placement->proc_name);
	} else if (!strcmp(format, "interface") &&
	    info->stride == sizeof(*iface)) {
		iface = data;
		netIpv4Format(iface->ip, ip, sizeof(ip));
		netIpv4Format(iface->gateway, gateway, sizeof(gateway));
		printf("%u %s (%s) ip=%s gateway=%s mtu=%u flags=0x%x",
		    iface->ifindex, iface->name, iface->device, ip, gateway,
		    iface->mtu, iface->flags);
	} else if (!strcmp(format, "bus_device") &&
	    info->stride == sizeof(*dev)) {
		dev = data;
		printf("%u %s parent=%u state=%u driver=%s resources=%u "
		    "failed=%u", dev->id, dev->name, dev->parent, dev->state,
		    dev->driver[0] ? dev->driver : "-", dev->resources,
		    dev->failed);
	} else if (!strcmp(format, "u64") && info->stride == 8) {
		printf("[%lu] %lu", index, *(const uint64_t *)data);
	} else {
		dump(data, info->stride);
	}
}

static void
print_value(const struct sysctl_info *info, const unsigned char *data,
    size_t length)
{
	size_t i;

	if (info->type == SYSCTL_U32) {
		printf(mode == 'x' ? "0x%08x" : "%u", *(const uint32_t *)data);
	} else if (info->type == SYSCTL_U64) {
		printf(mode == 'x' ? "0x%016lx" : "%lu",
		    *(const uint64_t *)data);
	} else if (info->type == SYSCTL_STRING && mode != 'x') {
		printf("%s", (const char *)data);
	} else if (mode == 'x' || info->type == SYSCTL_BYTES) {
		dump(data, length);
	} else {
		if (!length) {
			printf("(empty)");
		}
		for (i = 0; i < length; i += info->stride) {
			if (i || !quiet) {
				printf("\n  ");
			}
			row(info, data + i, i / info->stride);
		}
	}
	putchar('\n');
}

static void
describe(const struct sysctl_info *info)
{
	static const char *types[] = {
		"", "u32", "u64", "string", "bytes", "table"
	};

	if (mode == 'N') {
		puts(info->name);
		return;
	}
	if (!quiet) {
		printf("%s: ", info->name);
	}
	if (mode == 'd') {
		puts(info->description);
	} else {
		printf("%s%s%s %s%s\n", types[info->type],
		    info->format[0] ? " " : "", info->format,
		    info->flags & SYSCTL_WR ? "rw" : "ro",
		    info->flags & SYSCTL_PRIV ? " privileged" : "");
	}
}

static int
show(const struct sysctl_info *info, size_t count, int walking)
{
	struct sysctl_io io[SYSCTL_BATCH];
	size_t i, allocated;
	int error;

	if (mode == 'N' || mode == 'd' || mode == 't') {
		for (i = 0; i < count; i++) {
			describe(&info[i]);
		}
		return (0);
	}
	for (allocated = 0; allocated < count; allocated++) {
		i = allocated;
		io[i].length = (size_t)info[i].limit * info[i].stride;
		io[i].data = malloc(io[i].length);
		if (!io[i].data) {
			error = ENOMEM;
			goto release;
		}
		io[i].name = info[i].name;
		io[i].type = info[i].type;
		io[i].flags = 0;
	}
	error = sysctlReadv(io, count) < 0 ? errno : 0;
	if (!error) {
		for (i = 0; i < count; i++) {
			if (!quiet) {
				printf("%s: ", info[i].name);
			}
			print_value(&info[i], io[i].data, io[i].length);
		}
	}
release:
	for (i = 0; i < allocated; i++) {
		free(io[i].data);
	}
	if (!error) {
		return (0);
	}
	if (!walking || (error != EPERM && error != ENODEV)) {
		errno = error;
		return (-1);
	}
	/* Isolate unavailable sources without dropping their neighbours. */
	if (count > 1) {
		i = count / 2;
		if (show(info, i, 1) < 0) {
			return (-1);
		}
		return (show(info + i, count - i, 1));
	}
	if (!quiet) {
		printf("%s: <%s>\n", info->name,
		    error == EPERM ? "privileged" : "absent");
	}
	return (0);
}

static int
query(const char *name)
{
	static struct sysctl_info batch[SYSCTL_BATCH];
	struct sysctl_info info;
	const char *cursor;
	size_t len, count;
	int found;

	len = strlen(name);
	if (len && sysctlInfo(name, &info) == 0) {
		return (show(&info, 1, 0));
	}
	if (len && errno != ENOENT) {
		return (-1);
	}
	cursor = name;
	found = 0;
	count = 0;
	for (;;) {
		if (sysctlList(cursor, &info) < 0) {
			if (errno != ENOENT) {
				return (-1);
			}
			break;
		}
		cursor = info.name;
		if (len && strncmp(cursor, name, len)) {
			break;
		}
		if (len && cursor[len] != '.') {
			continue;
		}
		if (count && (count == SYSCTL_BATCH ||
		    ((info.flags ^ batch[0].flags) & SYSCTL_PRIV))) {
			if (show(batch, count, 1) < 0) {
				return (-1);
			}
			count = 0;
		}
		batch[count++] = info;
		found = 1;
	}
	if (!found) {
		errno = ENOENT;
		return (-1);
	}
	return (count ? show(batch, count, 1) : 0);
}

static int
assign(const char *name, const char *text)
{
	struct sysctl_info info;

	if (sysctlInfo(name, &info) < 0) {
		return (-1);
	}
	if (!(info.flags & SYSCTL_WR)) {
		errno = EROFS;
		return (-1);
	}
	if (info.type != SYSCTL_STRING) {
		errno = EINVAL;
		return (-1);
	}
	if (sysctlSet(name, text, strlen(text) + 1) < 0) {
		return (-1);
	}
	return (show(&info, 1, 0));
}

int
main(int argc, char **argv)
{
	char *opt, *eq;
	int all, write, i, j, failed;

	all = write = failed = 0;
	for (i = 1; i < argc && argv[i][0] == '-'; i++) {
		opt = argv[i] + 1;
		if (!*opt) {
			goto usage;
		}
		for (; *opt; opt++) {
			if (*opt == 'a') {
				all = 1;
			} else if (*opt == 'n') {
				quiet = 1;
			} else if (*opt == 'w') {
				write = 1;
			} else if (strchr("dtxN", *opt) && !mode) {
				mode = *opt;
			} else {
				goto usage;
			}
		}
	}
	if ((write && (mode || all)) || (quiet && mode == 'N') ||
	    (all && i < argc)) {
		goto usage;
	}
	if (i == argc) {
		if (write || (!all && !mode)) {
			goto usage;
		}
		if (query("") < 0) {
			ybx_error("sysctl", NULL, errno);
			return (1);
		}
		return (0);
	}
	for (j = i; j < argc; j++) {
		eq = strchr(argv[j], '=');
		if (!argv[j][0] || eq == argv[j] || (eq && mode) ||
		    (write && !eq)) {
			goto usage;
		}
	}
	for (; i < argc; i++) {
		eq = strchr(argv[i], '=');
		if (eq) {
			*eq++ = 0;
		}
		if ((eq ? assign(argv[i], eq) : query(argv[i])) < 0) {
			ybx_error("sysctl", argv[i], errno);
			failed = 1;
		}
	}
	return (failed);

usage:
	fprintf(stderr, "usage: sysctl [-n] [-d | -t | -x | -N] "
	    "[-a | name ...]\n       sysctl [-nw] name=value ...\n");
	return (1);
}
