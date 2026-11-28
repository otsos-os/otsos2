/* !DEFINES!

$define %type api_fs_stat as struct with native file metadata
$define %type api_fs_attr as struct with mutable native file metadata
$define %type api_dirent as struct with native directory entry
$define %func fsStat as function with args
	const char *, api_fs_stat *, uint32_t
$define %func fsSetAttr as function with args
	const char *, const api_fs_attr *
$define %func fsListdirAt as function with args
	const char *, uint32_t, api_dirent *, uint32_t
$define %func fsMnt as function with args
	const char *, const char *, const char *, uint64_t, const void *
$define %func fsUmnt as function with args const char *, uint64_t
$define %func fsTransactionBegin as function with args const char *
$define %func fsTransactionCommit as function with args void
$define %func fsTransactionRollback as function with args void

*/

/* !SPACE!

$space %export fsChdir, fsGetcwd, fsListdir, fsListdirAt
$space %export fsStat, fsSetAttr, fsRename, fsUnlink
$space %export fsLinkNew, fsLinkGo, fsMnt, fsUmnt
$space %export fsTransactionBegin, fsTransactionCommit, fsTransactionRollback

*/

#include <native.h>
#include <stddef.h>
#include <stdint.h>
#include "private.h"

int
fsChdir(const char *path)
{
	return (__sysret_int(__syscall1(CALL_FS_CHDIR, (long)path)));
}

int
fsGetcwd(char *buf, size_t size)
{
	if (!__count_ok(size)) {
		return (-1);
	}
	return (__sysret_int(__syscall2(CALL_FS_GETCWD, (long)buf,
	    (long)size)));
}

int
fsListdir(const char *path, struct api_dirent *buf, uint32_t max_entries)
{
	return (__sysret_int(__syscall3(CALL_FS_LISTDIR, (long)path,
	    (long)buf, (long)max_entries)));
}

int
fsListdirAt(const char *path, uint32_t offset, struct api_dirent *buf,
    uint32_t max_entries)
{
	return (__sysret_int(__syscall4(CALL_FS_LISTDIR_AT, (long)path,
	    (long)offset, (long)buf, (long)max_entries)));
}

int
fsStat(const char *path, struct api_fs_stat *buf, uint32_t flags)
{
	return (__sysret_int(__syscall3(CALL_FS_STAT, (long)path,
	    (long)buf, (long)flags)));
}

int
fsSetAttr(const char *path, const struct api_fs_attr *attr)
{
	return (__sysret_int(__syscall2(CALL_FS_SETATTR, (long)path,
	    (long)attr)));
}

int
fsRename(const char *oldpath, const char *newpath)
{
	return (__sysret_int(__syscall2(CALL_FS_RENAME, (long)oldpath,
	    (long)newpath)));
}

int
fsUnlink(const char *path)
{
	return (__sysret_int(__syscall1(CALL_FS_UNLINK, (long)path)));
}

int
fsLinkNew(const char *target, const char *linkpath, uint32_t flags)
{
	return (__sysret_int(__syscall3(CALL_FS_LINKNEW, (long)target,
	    (long)linkpath, (long)flags)));
}

int
fsLinkGo(const char *path, char *buf, uint32_t bufsize)
{
	return (__sysret_int(__syscall3(CALL_FS_LINKGO, (long)path,
	    (long)buf, (long)bufsize)));
}
int
fsMnt(const char *source, const char *target, const char *fstype,
    uint64_t flags, const void *data)
{
	return (__sysret_int(__syscall5(CALL_FS_MNT, (long)source,
	    (long)target, (long)fstype, (long)flags, (long)data)));
}
int
fsUmnt(const char *target, uint64_t flags)
{
	return (__sysret_int(__syscall2(CALL_FS_UMNT, (long)target,
	    (long)flags)));
}

int
fsTransactionBegin(const char *volume_path)
{
	return (__sysret_int(__syscall2(CALL_FS_TRANSACTION, API_FS_TX_BEGIN,
	    (long)volume_path)));
}

int
fsTransactionCommit(void)
{
	return (__sysret_int(__syscall2(CALL_FS_TRANSACTION, API_FS_TX_COMMIT,
	    0)));
}

int
fsTransactionRollback(void)
{
	return (__sysret_int(__syscall2(CALL_FS_TRANSACTION, API_FS_TX_ROLLBACK,
	    0)));
}
