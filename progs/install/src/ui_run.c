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

/* !DEFINES!

$define %type struct inst_step as a stage label and its implementation

$define %func inst_stage_name as function with args int
$define %func inst_run_progress as procedure with args const char *, uint64_t,
	uint64_t, void *
$define %func inst_run as function with args inst_ctx_t *, struct inst_job *
$define %func inst_run_start as function with args inst_ctx_t *,
	struct inst_job **

*/

/* !SPACE!

$space %internal struct inst_step, inst_steps, inst_run_progress, inst_run
$space %export inst_stage_name, inst_run_start

*/

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "stage.h"
#include "ui.h"

#define INST_SERVICE		"system.install"
#define INST_STEP_PERCENT	(100 / (INST_RUN_COUNT - 1))

struct inst_step {
	const char	*name;
	int		(*run)(inst_ctx_t *);
};

static const struct inst_step inst_steps[INST_RUN_COUNT] = {
	[INST_RUN_PREPARE] = { "Preparing the installation", NULL },
	[INST_RUN_PARTITION] = { "Partitioning the disk", inst_partition },
	[INST_RUN_FORMAT] = { "Creating filesystems", inst_format },
	[INST_RUN_COPY] = { "Copying system files", NULL },
	[INST_RUN_BOOT] = { "Installing boot code", inst_boot },
	[INST_RUN_VERIFY] = { "Verifying the installed system", inst_verify },
};

const char *
inst_stage_name(int stage)
{
	return (inst_steps[stage].name);
}

static void
inst_run_progress(const char *label, uint64_t done, uint64_t total, void *arg)
{
	struct inst_job	*job;
	int		percent;

	(void)label;
	job = arg;
	percent = INST_STEP_PERCENT * (INST_RUN_COPY - 1);
	if (total != 0) {
		if (done >= total) {
			percent += INST_STEP_PERCENT;
		} else {
			percent += (int)((double)done * INST_STEP_PERCENT /
			    (double)total);
		}
	}
	__atomic_store_n(&job->percent, percent, __ATOMIC_RELAXED);
}

static int
inst_run(inst_ctx_t *ctx, struct inst_job *job)
{
	int	lock, stage, ret;

	inst_error_clear(ctx);
	/* The worker owns the reservation until its process exits. */
	lock = ipcCreate(INST_SERVICE, IPC_OPEN_EXCLUSIVE, 0600);
	ret = 0;
	if (lock < 0) {
		if (errno == EEXIST) {
			inst_fail(ctx, "Another installation is in progress.");
		} else {
			inst_fail(ctx, "Cannot reserve the installer: %s",
			    strerror(errno));
		}
		ret = -1;
	}

	for (stage = INST_RUN_PARTITION; ret == 0 && stage < INST_RUN_COUNT;
	    stage++) {
		__atomic_store_n(&job->stage, stage, __ATOMIC_RELAXED);
		if (stage == INST_RUN_COPY) {
			ret = inst_copy(ctx, inst_run_progress, job);
		} else {
			ret = inst_steps[stage].run(ctx);
		}
		if (ret == 0) {
			__atomic_store_n(&job->percent,
			    stage * INST_STEP_PERCENT,
			    __ATOMIC_RELAXED);
		}
	}

	if (ret != 0) {
		snprintf(job->error, sizeof(job->error), "%s", inst_error(ctx));
	}
	__atomic_store_n(&job->finished, 1, __ATOMIC_RELEASE);
	return (ret);
}

int
inst_run_start(inst_ctx_t *ctx, struct inst_job **out)
{
	struct mem_map_args	args;
	struct inst_job		*job;
	int			pid;

	*out = NULL;
	memset(&args, 0, sizeof(args));
	args.length = sizeof(*job);
	args.prot = API_MAP_READ | API_MAP_WRITE;
	args.flags = API_MAP_ANON | API_MAP_SHARED;
	job = memMap(&args);
	if (job == NULL) {
		inst_fail(ctx, "Cannot allocate installation progress: %s",
		    strerror(errno));
		return (-1);
	}
	memset(job, 0, sizeof(*job));

	/* Give the worker its own native libc heap and errno. */
	pid = procCopy();
	if (pid == 0) {
		procExit(inst_run(ctx, job) == 0 ? 0 : 1);
	}
	if (pid < 0) {
		inst_fail(ctx, "Cannot start the installer: %s",
		    strerror(errno));
		(void)memUnmap(job, sizeof(*job));
		return (-1);
	}
	*out = job;
	return (pid);
}
