/* !DEFINES!

$define %type fm_child as one program started by the file manager

$define %func fm_child_watch as function with args fm_app_t *, int
$define %func fm_child_collect as procedure with args fm_app_t *
$define %func fm_child_close_all as procedure with args fm_app_t *

*/

/* !SPACE!

$space %export fm_child_watch, fm_child_collect, fm_child_close_all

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
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "fm_internal.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Each view owns its children without replacing the host's exit upcall. */

int
fm_child_watch(fm_app_t *app, int pid)
{
	fm_child_t *grown;
	fm_child_t *child;
	int capacity, handle;

	handle = procOpen((uint32_t)pid);
	if (handle < 0) {
		return (-1);
	}
	if (app->child_count == app->child_capacity) {
		capacity = app->child_capacity == 0 ? FM_CHILD_CHUNK
						    : app->child_capacity * 2;
		grown =
		    realloc(app->children, (size_t)capacity * sizeof(*grown));
		if (grown == NULL) {
			(void)procClose(handle);
			return (-1);
		}
		app->children = grown;
		app->child_capacity = capacity;
	}
	child = &app->children[app->child_count++];
	child->handle = handle;
	child->pid = pid;
	fm_child_collect(app);
	return (0);
}

void
fm_child_collect(fm_app_t *app)
{
	fm_child_t *child;
	int code, pid, i;

	/*
	 * Children are removed by moving the last entry into the released
	 * slot, so the walk runs backwards to leave no entry unvisited.
	 */
	for (i = app->child_count - 1; i >= 0; i--) {
		child = &app->children[i];
		code = 0;
		if (procExitCode(child->handle, &code) != 1) {
			continue;
		}
		pid = child->pid;
		(void)procClose(child->handle);
		app->children[i] = app->children[app->child_count - 1];
		app->child_count--;
		fprintf(stderr, "fm: pid %d exited with %d\n", pid, code);
	}
}

void
fm_child_close_all(fm_app_t *app)
{
	int i;

	for (i = 0; i < app->child_count; i++) {
		(void)procClose(app->children[i].handle);
	}
	free(app->children);
	app->children = NULL;
	app->child_count = app->child_capacity = 0;
}
