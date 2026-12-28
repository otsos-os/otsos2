/* !DEFINES!

$define %func main as start with args void

*/

/* !SPACE!

$space %export main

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
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <errno.h>
#include <native.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "yabox.h"
#include "state.h"

int
main(void)
{
	struct api_cpuinfo info;
	struct api_cpu_entry *cpu;
	uint32_t i, j;
	int code;

	if (sysCpuInfo(&info) < 0) {
		code = errno;
		ybx_error("cpus", NULL, code);
		return (1);
	}
	printf("CPUs detected: ");
	printf("%d", (int)info.cpu_count);
	putchar('\n');
	puts("CPU\tLAPIC\tONLINE\tCURPID\tTID\tSTATE\tNAME\tPIDS");
	for (i = 0; i < info.entry_count && i < API_CPUINFO_MAX_CPUS; i++) {
		cpu = &info.entries[i];
		printf("%d", (int)cpu->cpu_index);
		putchar('\t');
		printf("%d", (int)cpu->lapic_id);
		putchar('\t');
		printf("%s", cpu->online ? "yes" : "no");
		putchar('\t');
		if (cpu->pid) {
			printf("%d", (int)cpu->pid);
		} else {
			printf("-");
		}
		putchar('\t');
		if (cpu->tid) {
			printf("%d", (int)cpu->tid);
		} else {
			printf("-");
		}
		putchar('\t');
		printf("%s", ybx_state_name(cpu->state));
		putchar('\t');
		printf("%s", cpu->proc_name[0] ? cpu->proc_name : "-");
		putchar('\t');
		if (cpu->pid_count == 0) {
			printf("-");
		}
		for (j = 0; j < cpu->pid_count &&
		    j < API_CPUINFO_MAX_PIDS; j++) {
			if (j > 0) {
				putchar(',');
			}
			printf("%d", (int)cpu->pids[j]);
		}
		putchar('\n');
	}
	return (0);
}
