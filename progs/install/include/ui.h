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

$define %type enum inst_run_stage as ordered installation stages
$define %type struct inst_job as progress and result shared with the worker

$define %func inst_ui_run as function with args inst_ctx_t *
$define %func inst_run_start as function with args inst_ctx_t *,
	struct inst_job **
$define %func inst_stage_name as function with args int

*/

/* !SPACE!

$space %export inst_ui_run, inst_run_start, inst_stage_name
$space %export enum inst_run_stage, struct inst_job

*/

#ifndef INSTALL_UI_H
#define INSTALL_UI_H

#include "inst.h"

enum inst_run_stage {
	INST_RUN_PREPARE,
	INST_RUN_PARTITION,
	INST_RUN_FORMAT,
	INST_RUN_COPY,
	INST_RUN_BOOT,
	INST_RUN_VERIFY,
	INST_RUN_COUNT
};

struct inst_job {
	char	error[INST_ERR_MAX];
	int	stage, percent, finished;
};

int		inst_ui_run(inst_ctx_t *ctx);
int		inst_run_start(inst_ctx_t *ctx, struct inst_job **out);
const char	*inst_stage_name(int stage);

#endif
