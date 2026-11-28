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

$define %type int as 32 bit signed
$define %type uint64_t as 64 bit unsigned
$define %type inst_ctx_t as installer run state

$define %func inst_check_role as function with args inst_ctx_t *, const char *,
	void *, size_t
$define %func inst_verify as function with args inst_ctx_t *

*/

/* !SPACE!

$space %internal inst_check_role
$space %export inst_verify

*/

#include <native.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "inst.h"
#include "plan.h"
#include "stage.h"

#define INST_VERIFY_PROBE	512U

static int
inst_check_role(inst_ctx_t *ctx, const char *role, void *probe, size_t size)
{
	char path[INST_PATH_MAX];
	const inst_module_t *module;
	ssize_t got;
	int handle;

	module = inst_module_by_role(&ctx->plan, role);
	if (module == NULL) {
		inst_fail(ctx, "no module carries the %s role", role);
		return (-1);
	}
	snprintf(path, sizeof(path), "%s%s", ctx->mount_path, module->dest);
	handle = dataOpen(path, API_OPEN_READ);
	got = handle >= 0 ? dataRead(handle, probe, size) : -1;
	if (got <= 0) {
		inst_fail(ctx, "cannot read installed %s at %s: %s", role,
		    module->dest, got < 0 ? strerror(errno) : "empty file");
	}
	if (handle >= 0) {
		(void)dataClose(handle);
	}
	return (got > 0 ? 0 : -1);
}

int
inst_verify(inst_ctx_t *ctx)
{
	unsigned char probe[INST_VERIFY_PROBE];
	int error;

	if (ctx == NULL) {
		return (-1);
	}
	if (!ctx->copied || !ctx->target.root.present) {
		inst_fail(ctx, "the target root has not been installed");
		return (-1);
	}
	error = inst_mount_target(ctx, API_MS_RDONLY);
	if (error != 0) {
		return (error);
	}
	error = inst_check_role(ctx, INST_ROLE_KERNEL, probe, sizeof(probe));
	if (error == 0) {
		error = inst_check_role(ctx, INST_ROLE_CMSEED, probe,
		    sizeof(probe));
	}
	return (inst_unmount_target(ctx, error));
}
