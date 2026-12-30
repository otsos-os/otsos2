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
#include <kernel/thread.h>
#include <kernel/sysctl/sysctl.h>
#include <mlibc/mlibc.h>

struct process_list {
	struct api_proc_info rows[MAX_PROCESSES];
	u32 count;
};

static int
sample_processes(void *data)
{
	struct process_list *list;
	struct api_proc_info *info;
	process_t *proc;
	thread_t *td;
	int i;

	list = data;
	for (i = 0; i < MAX_PROCESSES; i++) {
		proc = &process_table[i];
		td = proc->main_thread;
		if (proc->pid == 0 || td == NULL || td->proc != proc) {
			continue;
		}
		info = &list->rows[list->count++];
		info->pid = proc->pid;
		info->ppid = proc->ppid;
		info->state = (u32)thread_state_get(td);
		memcpy(info->name, proc->name, sizeof(info->name) - 1);
	}
	return (0);
}

static const struct ctl_field process_fields[] = {
	CTL_TABLE(process_list, rows, count, "kern.proc.all", "process",
	    "Processes with a main thread"),
	CTL_FIELD(process_list, count, "kern.proc.count", SYSCTL_U32, 0,
	    "Number of processes with a main thread"),
};
CTL_SOURCE(process_source, process_list, process_fields,
    sample_processes, NULL);
