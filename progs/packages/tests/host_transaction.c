/* !DEFINES!

$define %type snapshot as a saved host fixture directory
$define %func host_transaction_paths as procedure with args const char *,
	const char *
$define %func delete_entry as function with args path, stat, type, walk
$define %func copy_tree as function with args const char *, const char *
$define %func finish as function with args int
$define %func fsTransactionBegin as function with args const char *
$define %func fsTransactionCommit as function with args void
$define %func fsTransactionRollback as function with args void
$define %func host_transaction_reject_commit as procedure with args void
$define %func sysRandom as function with args void *, size_t

*/

/* !SPACE!

$space %internal delete_entry, copy_tree, finish
$space %export host_transaction_paths
$space %export fsTransactionBegin, fsTransactionCommit, fsTransactionRollback
$space %export host_transaction_reject_commit
$space %export sysRandom

*/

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

#include <native.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <ftw.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

struct snapshot {
	char directory[PATH_MAX];
	char saved[PATH_MAX];
	const char *path;
};

static struct snapshot snapshots[2];
static int active;
static int reject_commit;

void
host_transaction_paths(const char *first, const char *second)
{
	snapshots[0].path = first;
	snapshots[1].path = second;
}

static int
delete_entry(const char *path, const struct stat *stat, int type,
    struct FTW *walk)
{
	(void)stat;
	(void)type;
	(void)walk;
	return (remove(path));
}

static int
copy_tree(const char *source, const char *destination)
{
	pid_t child, waited;
	int status;

	child = fork();
	if (child < 0) {
		return (-1);
	}
	if (child == 0) {
		execlp("cp", "cp", "-a", "--", source, destination, (char *)0);
		_exit(127);
	}
	do {
		waited = waitpid(child, &status, 0);
	} while (waited < 0 && errno == EINTR);
	return (waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0
	    ? 0 : -1);
}

static int
finish(int restore)
{
	char discard[PATH_MAX];
	struct snapshot *snapshot;
	size_t i;
	int error, length;

	error = 0;
	for (i = 0; i < sizeof(snapshots) / sizeof(snapshots[0]); i++) {
		snapshot = &snapshots[i];
		if (snapshot->directory[0] == '\0') {
			continue;
		}
		if (restore) {
			length = snprintf(discard, sizeof(discard),
			    "%s/changed",
			    snapshot->directory);
			if (length < 0 || (size_t)length >= sizeof(discard) ||
			    rename(snapshot->path, discard) != 0 ||
			    rename(snapshot->saved, snapshot->path) != 0) {
				error = -1;
				continue;
			}
		}
		if (nftw(snapshot->directory, delete_entry, 8,
		    FTW_DEPTH | FTW_PHYS) != 0) {
			error = -1;
		}
		snapshot->directory[0] = '\0';
	}
	active = 0;
	return (error);
}

int
fsTransactionBegin(const char *path)
{
	struct stat	source, target;
	struct snapshot *snapshot;
	size_t i;
	int length;

	if (active || path == NULL || snapshots[0].path == NULL) {
		errno = EINVAL;
		return (-1);
	}
	if (stat(path, &source) != 0) {
		return (-1);
	}
	for (i = 0; i < sizeof(snapshots) / sizeof(snapshots[0]); i++) {
		if (snapshots[i].path == NULL) {
			continue;
		}
		if (stat(snapshots[i].path, &target) != 0) {
			return (-1);
		}
		if (target.st_dev != source.st_dev) {
			errno = EXDEV;
			return (-1);
		}
	}
	for (i = 0; i < sizeof(snapshots) / sizeof(snapshots[0]); i++) {
		snapshot = &snapshots[i];
		if (snapshot->path == NULL) {
			continue;
		}
		length = snprintf(snapshot->directory,
		    sizeof(snapshot->directory),
		    "%s.tx-XXXXXX", snapshot->path);
		if (length < 0 ||
		    (size_t)length >= sizeof(snapshot->directory) ||
		    mkdtemp(snapshot->directory) == NULL) {
			snapshot->directory[0] = '\0';
			(void)finish(0);
			return (-1);
		}
		length = snprintf(snapshot->saved, sizeof(snapshot->saved),
		    "%s/original", snapshot->directory);
		if (length < 0 || (size_t)length >= sizeof(snapshot->saved) ||
		    copy_tree(snapshot->path, snapshot->saved) != 0) {
			(void)finish(0);
			return (-1);
		}
	}
	active = 1;
	return (0);
}

int
fsTransactionCommit(void)
{
	if (!active) {
		errno = EINVAL;
		return (-1);
	}
	if (reject_commit) {
		reject_commit = 0;
		(void)finish(1);
		errno = EIO;
		return (-1);
	}
	return (finish(0));
}

void
host_transaction_reject_commit(void)
{
	reject_commit = 1;
}

int
fsTransactionRollback(void)
{
	if (!active) {
		errno = EINVAL;
		return (-1);
	}
	return (finish(1));
}

int
sysRandom(void *buffer, size_t length)
{
	static unsigned char	sequence;

	memset(buffer, ++sequence, length);
	return ((int)length);
}
