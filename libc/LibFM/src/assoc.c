/* !DEFINES!

$define %func fm_assoc_load as function with args fm_app_t *
$define %func fm_assoc_free as procedure with args fm_app_t *
$define %func fm_assoc_launch_program as function with args fm_app_t *,
	const char *
$define %func fm_assoc_launch as function with args fm_app_t *, const char *,
	const char *

*/

/* !SPACE!

$space %export fm_assoc_load
$space %export fm_assoc_free
$space %export fm_assoc_launch
$space %internal fm_assoc_launch_program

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

#include "fm_internal.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

int
fm_assoc_load(fm_app_t *app)
{
	if (app == NULL) {
		errno = EINVAL;
		return (-1);
	}
	if (app->associations.loaded) {
		return (desktopStoreRefresh(&app->associations) < 0 ? -1 : 0);
	}
	app->associations.handle = -1;
	return (
	    desktopStoreOpen(&app->associations, DESKTOP_STORE_ASSOCIATIONS));
}

void
fm_assoc_free(fm_app_t *app)
{
	if (app != NULL) {
		desktopStoreClose(&app->associations);
	}
}

static int
fm_assoc_launch_program(fm_app_t *app, const char *path)
{
	struct api_fs_stat st;
	int pid;

	memset(&st, 0, sizeof(st));
	if (fsStat(path, &st, 0) != 0) {
		return (-1);
	}
	if (st.type != API_FS_TYPE_REG && st.type != API_FS_TYPE_LNK) {
		return (-1);
	}
	pid = procSpawnArguments(path, "", NULL, API_PROC_SPAWN_ABI_POSIX);
	if (pid < 0) {
		return (-1);
	}
	if (fm_child_watch(app, pid) != 0) {
		fprintf(stderr, "fm: pid %d (%s) is not watched: %s\n", pid,
		    path, strerror(errno));
	}
	return (0);
}

int
fm_assoc_launch(fm_app_t *app, const char *path, const char *name)
{
	const desktop_record_t *record;
	int pid;

	if (app == NULL || path == NULL || name == NULL) {
		errno = EINVAL;
		return (-1);
	}
	record = NULL;
	if (fm_assoc_load(app) == 0) {
		record = desktopAssociation(&app->associations, name);
	} else if (errno != ENOENT) {
		return (-1);
	}
	if (record == NULL) {
		if (fm_assoc_launch_program(app, path) == 0) {
			return (0);
		}
		errno = ENOENT;
		return (-1);
	}
	pid = desktopRecordLaunch(record, path);
	if (pid < 0) {
		return (-1);
	}
	if (fm_child_watch(app, pid) != 0) {
		fprintf(stderr, "fm: pid %d (%s) is not watched: %s\n", pid,
		    record->path, strerror(errno));
	}
	return (0);
}
