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
$define %type char as 8 bit signed
$define %type uint32_t as 32 bit unsigned
$define %type uint64_t as 64 bit unsigned
$define %type inst_walk_fn as callback invoked once per source object
$define %type inst_ctx_t as installer run state

$define %func inst_measure_cb as function with args inst_ctx_t *, const char *, const struct api_fs_stat *, void *
$define %func inst_copy_cb as function with args inst_ctx_t *, const char *, const struct api_fs_stat *, void *
$define %func inst_copy_file as function with args inst_ctx_t *,
	struct inst_copy_state *, const char *, const char *, uint64_t
$define %func inst_mount_target as function with args inst_ctx_t *, uint64_t
$define %func inst_copy_attributes as function with args inst_ctx_t *,
	const char *, const struct api_fs_stat *, void *
$define %func inst_unmount_target as function with args inst_ctx_t *, int
$define %func inst_copy_total as function with args inst_ctx_t *, uint64_t *
$define %func inst_copy as function with args inst_ctx_t *, inst_progress_fn, void *

*/

/* !SPACE!

$space %internal inst_measure_cb, inst_copy_cb, inst_copy_file
$space %internal inst_copy_attributes
$space %export inst_copy_total, inst_copy, inst_mount_target
$space %export inst_unmount_target

*/

#include <disk.h>
#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "inst.h"
#include "plan.h"
#include "stage.h"
#include "walk.h"

struct inst_copy_state {
	inst_progress_fn	progress;
	void			*pctx;
	unsigned char		*buf;
	uint64_t		chunk;
	uint64_t		done;
	uint64_t		total;
};

static int
inst_measure_cb(inst_ctx_t *ctx, const char *path,
    const struct api_fs_stat *st, void *arg)
{
	uint64_t	*total;

	(void)ctx;
	(void)path;
	total = arg;
	if (st->type == API_FS_TYPE_REG) {
		*total += st->size;
	}
	return (0);
}


static int
inst_copy_file(inst_ctx_t *ctx, struct inst_copy_state *cs, const char *path,
    const char *destination, uint64_t size)
{
	uint64_t offset;
	ssize_t got;
	size_t want;
	int source, target, error;

	source = dataOpen(path, API_OPEN_READ);
	if (source < 0) {
		inst_fail(ctx, "cannot open %s: %s", path, strerror(errno));
		return (-1);
	}
	target = dataOpen(destination, API_OPEN_WRITE | API_OPEN_CREATE |
	    API_OPEN_TRUNC);
	if (target < 0) {
		inst_fail(ctx, "cannot create %s: %s", destination,
		    strerror(errno));
		(void)dataClose(source);
		return (-1);
	}
	offset = 0;
	error = 0;
	while (offset < size) {
		want = size - offset < cs->chunk ? size - offset : cs->chunk;
		got = dataRead(source, cs->buf, want);
		if (got <= 0) {
			inst_fail(ctx, "cannot read %s at %llu: %s", path,
			    (unsigned long long)offset,
			    got < 0 ? strerror(errno) : "unexpected EOF");
			error = -1;
			break;
		}
		if (dataWriteFull(target, cs->buf, (size_t)got) != 0) {
			inst_fail(ctx, "cannot write %s: %s", destination,
			    strerror(errno));
			error = -1;
			break;
		}
		offset += (uint64_t)got;
		cs->done += (uint64_t)got;
		if (cs->progress != NULL) {
			cs->progress(path, cs->done, cs->total, cs->pctx);
		}
	}
	(void)dataClose(source);
	if (dataClose(target) != 0 && error == 0) {
		inst_fail(ctx, "cannot close %s: %s", destination,
		    strerror(errno));
		error = -1;
	}
	return (error);
}

static int
inst_copy_attributes(inst_ctx_t *ctx, const char *path,
    const struct api_fs_stat *st, void *argument)
{
	struct api_fs_attr	attr;
	int			size;
	char			destination[INST_PATH_MAX];

	(void)argument;
	size = snprintf(destination, sizeof(destination), "%s%s",
	    ctx->mount_path, path);
	if (size < 0 || (size_t)size >= sizeof(destination)) {
		inst_fail(ctx, "path cannot be copied to the target: %s", path);
		return (-1);
	}
	memset(&attr, 0, sizeof(attr));
	attr.mask = API_FS_ATTR_MODE | API_FS_ATTR_UID | API_FS_ATTR_GID |
	    API_FS_ATTR_ATIME | API_FS_ATTR_MTIME;
	attr.mode = st->mode;
	attr.uid = st->uid;
	attr.gid = st->gid;
	attr.atime = st->atime;
	attr.mtime = st->mtime;
	attr.atime_nsec = st->atime_nsec;
	attr.mtime_nsec = st->mtime_nsec;
	if (fsSetAttr(destination, &attr) != 0) {
		inst_fail(ctx, "cannot set attributes for %s: %s", destination,
		    strerror(errno));
		return (-1);
	}
	return (0);
}

static int
inst_copy_cb(inst_ctx_t *ctx, const char *path, const struct api_fs_stat *st,
    void *arg)
{
	struct inst_copy_state	*cs;
	int			size, error;
	char			destination[INST_PATH_MAX];
	char			link[API_FS_PATH_MAX];

	cs = arg;
	size = snprintf(destination, sizeof(destination), "%s%s",
	    ctx->mount_path, path);
	if (size < 0 || (size_t)size >= sizeof(destination)) {
		inst_fail(ctx, "path cannot be copied to the target: %s", path);
		return (-1);
	}
	if (st->type == API_FS_TYPE_DIR) {
		error = dataDir(API_DATA_DIR_MKDIR, destination, NULL);
		if (error != 0 && errno != EEXIST) {
			inst_fail(ctx, "cannot create %s: %s", destination,
			    strerror(errno));
			return (-1);
		}
		if (cs->progress != NULL) {
			cs->progress(path, cs->done, cs->total, cs->pctx);
		}
		return (0);
	}
	if (st->type == API_FS_TYPE_LNK) {
		size = fsLinkGo(path, link, sizeof(link) - 1);
		if (size < 0 || (size_t)size >= sizeof(link) - 1) {
			inst_fail(ctx, "cannot read link %s: %s", path,
			    strerror(errno));
			return (-1);
		}
		link[size] = '\0';
		if (fsLinkNew(link, destination, API_LINK_SYMLINK) != 0) {
			inst_fail(ctx, "cannot copy link %s: %s", path,
			    strerror(errno));
			return (-1);
		}
	} else if (st->type == API_FS_TYPE_REG) {
		if (inst_copy_file(ctx, cs, path, destination, st->size) != 0) {
			return (-1);
		}
	} else {
		return (0);
	}
	return (inst_copy_attributes(ctx, path, st, arg));
}

int
inst_mount_target(inst_ctx_t *ctx, uint64_t flags)
{
	uint64_t	nonce;
	int		attempt, created;

	created = 0;
	for (attempt = 0; attempt < 16; attempt++) {
		if (sysRandom(&nonce, sizeof(nonce)) != (int)sizeof(nonce)) {
			inst_fail(ctx, "cannot select a target mount name");
			return (-1);
		}
		snprintf(ctx->mount_path, sizeof(ctx->mount_path),
		    "/.install-%016llx", (unsigned long long)nonce);
		if (dataDir(API_DATA_DIR_MKDIR, ctx->mount_path, NULL) == 0) {
			created = 1;
			break;
		}
		if (errno != EEXIST) {
			break;
		}
	}
	if (!created) {
		inst_fail(ctx, "cannot create the target mount point: %s",
		    strerror(errno));
		ctx->mount_path[0] = '\0';
		return (-1);
	}
	if (fsMnt(ctx->target.root.slice.path, ctx->mount_path,
	    "nsfs", flags | API_MS_PROCESS, NULL) != 0) {
		inst_fail(ctx, "cannot mount the target as NSFS: %s",
		    strerror(errno));
		(void)dataDir(API_DATA_DIR_RMDIR, ctx->mount_path, NULL);
		ctx->mount_path[0] = '\0';
		return (-1);
	}
	return (0);
}

int
inst_unmount_target(inst_ctx_t *ctx, int previous)
{
	int	error;

	error = fsUmnt(ctx->mount_path, 0);
	if (error == 0) {
		error = dataDir(API_DATA_DIR_RMDIR, ctx->mount_path, NULL);
		ctx->mount_path[0] = '\0';
	}
	if (error != 0 && previous == 0) {
		inst_fail(ctx, "cannot release the target mount: %s",
		    strerror(errno));
	}
	return (previous != 0 ? previous : error);
}

int
inst_copy_total(inst_ctx_t *ctx, uint64_t *out)
{
	uint64_t	total;
	int		i;

	if (ctx == NULL || out == NULL) {
		return (-1);
	}
	*out = 0;
	total = 0;
	for (i = 0; i < ctx->plan.tree_count; i++) {
		if (inst_walk(ctx, ctx->plan.trees[i], inst_measure_cb,
		    NULL, &total) != 0) {
			return (-1);
		}
	}
	*out = total;
	return (0);
}

int
inst_copy(inst_ctx_t *ctx, inst_progress_fn progress, void *pctx)
{
	struct inst_copy_state	cs;
	int			i, error;

	if (ctx == NULL) {
		return (-1);
	}
	if (ctx->target.partitioned == 0 || ctx->target.root.present == 0) {
		inst_fail(ctx, "target root partition is not ready");
		return (-1);
	}
	if (ctx->plan.tree_count == 0) {
		inst_fail(ctx, "nothing to install: the module map produced no "
		    "directories");
		return (-1);
	}

	memset(&cs, 0, sizeof(cs));
	if (inst_copy_total(ctx, &cs.total) != 0) {
		return (-1);
	}


	cs.chunk = ldisk_chunk_max();
	if (cs.chunk > INST_CHUNK_CAP) {
		cs.chunk = INST_CHUNK_CAP;
	}
	if (cs.chunk == 0) {
		inst_fail(ctx, "the kernel reports a zero write chunk");
		return (-1);
	}
	cs.buf = malloc((size_t)cs.chunk);
	if (cs.buf == NULL) {
		inst_fail(ctx, "out of memory allocating a %llu byte copy "
		    "buffer", (unsigned long long)cs.chunk);
		return (-1);
	}

	error = inst_mount_target(ctx, 0);
	if (error != 0) {
		free(cs.buf);
		return (error);
	}
	cs.progress = progress;
	cs.pctx = pctx;

	if (fsTransactionBegin(ctx->mount_path) != 0) {
		inst_fail(ctx, "cannot begin copying to the target: %s",
		    strerror(errno));
		error = -1;
	} else {
		for (i = 0; error == 0 && i < ctx->plan.tree_count; i++) {
			error = inst_walk(ctx, ctx->plan.trees[i], inst_copy_cb,
			    inst_copy_attributes, &cs);
		}
		if (error != 0) {
			(void)fsTransactionRollback();
		} else if (fsTransactionCommit() != 0) {
			inst_fail(ctx, "target filesystem commit failed: %s",
			    strerror(errno));
			error = -1;
		}
	}
	error = inst_unmount_target(ctx, error);
	free(cs.buf);
	if (error != 0) {
		return (error);
	}

	ctx->copied = 1;
	return (0);
}
