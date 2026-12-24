/* !DEFINES!

$define %type api_fs_stat as native filesystem metadata
$define %func record_path as function with args const char *, char *, int
$define %func gameLoad as function with args const char *, void *, size_t
$define %func gameSave as function with args const char *, const void *, size_t

*/

/* !SPACE!

$space %internal record_path
$space %export gameLoad, gameSave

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

#include <libgame.h>
#include <native.h>
#include <string.h>

#define SAVE_ROOT	"/usr/games/saves"
#define SAVE_FILE	"/state.bin"
#define SAVE_PATH	(sizeof(SAVE_ROOT) + API_FS_NAME_MAX + \
			    sizeof(SAVE_FILE))

static int
record_path(const char *id, char *path, int create)
{
	struct api_fs_stat	st;
	size_t			len;

	if (!id || !*id || strchr(id, '/') || !strcmp(id, ".") ||
	    !strcmp(id, "..")) {
		return (-1);
	}
	len = strlen(id);
	if (len >= API_FS_NAME_MAX) {
		return (-1);
	}
	memcpy(path, SAVE_ROOT "/", sizeof(SAVE_ROOT));
	memcpy(path + sizeof(SAVE_ROOT), id, len + 1);
	if (create) {
		if (fsStat(SAVE_ROOT, &st, 0) &&
		    dataDir(API_DATA_DIR_MKDIR, SAVE_ROOT, NULL)) {
			return (-1);
		}
		if (fsStat(path, &st, 0) &&
		    dataDir(API_DATA_DIR_MKDIR, path, NULL)) {
			return (-1);
		}
	}
	memcpy(path + sizeof(SAVE_ROOT) + len, SAVE_FILE, sizeof(SAVE_FILE));
	return (0);
}

int
gameLoad(const char *id, void *data, size_t size)
{
	struct api_fs_stat	st;
	char			path[SAVE_PATH];
	int			fd, result;

	if (!data || !size || record_path(id, path, 0) ||
	    fsStat(path, &st, 0) || st.type != API_FS_TYPE_REG ||
	    st.size != size) {
		return (-1);
	}
	fd = dataOpen(path, API_OPEN_READ);
	if (fd < 0) {
		return (-1);
	}
	result = dataReadFull(fd, data, size);
	(void)dataClose(fd);
	return (result);
}

int
gameSave(const char *id, const void *data, size_t size)
{
	char	path[SAVE_PATH];
	int	fd, result;

	if (!data || !size || fsTransactionBegin("/usr/games")) {
		return (-1);
	}
	if (record_path(id, path, 1)) {
		goto rollback;
	}
	fd = dataOpen(path, API_OPEN_CREATE | API_OPEN_TRUNC | API_OPEN_WRITE);
	if (fd < 0) {
		goto rollback;
	}
	result = dataWriteFull(fd, data, size);
	if (dataClose(fd) || result) {
		goto rollback;
	}
	return (fsTransactionCommit());
rollback:
	(void)fsTransactionRollback();
	return (-1);
}
