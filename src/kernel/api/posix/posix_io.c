/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s32 as 32 bit signed
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type long as 64 bit signed
$define %type short as 16 bit signed
$define %type char as 8 bit character
$define %type size_t as unsigned byte count
$define %type thread_t as thread state, saved registers and kernel stack
$define %type registers_t as CPU register snapshot
$define %type entity_id_t as generation tagged entity identifier
$define %type vnode_t as reference counted filesystem node
$define %type posix_fd_t as POSIX descriptor with entity or vnode ownership
$define %type posix_fdset_t as POSIX descriptor readiness bitset
$define %type posix_pollfd_t as POSIX poll request and returned readiness
$define %type posix_stat_t as POSIX file metadata

$define %func copy_user_string as function with args const char *user, int
	max_len
$define %func posix_vfs_ret as function with args int ret
$define %func posix_dtype_from_vtype as function with args int type
$define %func posix_check_perm as function with args vnode_t *vn, int access
$define %func posix_do_open as function with args const char *path, int
	posix_flags, u64 mode
$define %func build_dir_path as function with args vnode_t *dir_vn, const char
	*name
$define %func posix_readlinkat as function with args u64 dirfd_u, u64 path_u,
	u64 buf_u, u64 size_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_open as function with args u64 path_u, u64 flags, u64 mode,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_openat as function with args u64 dirfd_u, u64 path_u, u64
	flags, u64 mode, u64 a5, u64 a6, registers_t *regs
$define %func posix_close as function with args u64 fd_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_fd_kernel_transfer as function with args void *context,
	io_request_t *request
$define %func posix_user_transfer as function with args u64 fd_u, u64 buffer_u,
	u64 count, u32 operation, u64 offset, int positioned
$define %func posix_read as function with args u64 fd_u, u64 buf_u, u64 count,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_write as function with args u64 fd_u, u64 buf_u, u64 count,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_user_vector as function with args u64 fd_u, u64 vectors_u,
	u64 count, u32 operation
$define %func posix_readv as function with args u64 fd_u, u64 iov_u, u64
	iovcnt_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_writev as function with args u64 fd_u, u64 iov_u, u64
	iovcnt_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_poll as function with args u64 fds_u, u64 nfds_u, u64
	timeout_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_fdset_words as function with args int nfds
$define %func posix_fdset_bytes as function with args int nfds
$define %func posix_fdset_zero as procedure with args posix_fdset_t *set
$define %func posix_fdset_isset as function with args posix_fdset_t *set, int fd
$define %func posix_fdset_set as procedure with args posix_fdset_t *set, int fd
$define %func posix_fdset_copyin as function with args u64 set_u, posix_fdset_t
	*set, int nfds
$define %func posix_fdset_copyout as function with args u64 set_u, posix_fdset_t
	*set, int nfds
$define %func posix_timeout_ms_to_ticks as function with args u64 ms
$define %func posix_select_timeval_timeout as function with args u64 timeout_u,
	int *has_timeout, u64 *ticks
$define %func posix_select_timespec_timeout as function with args u64 timeout_u,
	int *has_timeout, u64 *ticks
$define %func posix_select_wait as function with args struct process *proc, int
	nfds, posix_fdset_t *readfds, posix_fdset_t *writefds, posix_fdset_t
	*exceptfds, posix_fdset_t *readout, posix_fdset_t *writeout,
	posix_fdset_t *exceptout, int has_timeout, u64 timeout_ticks
$define %func posix_select_mask_fixup as procedure with args struct process
	*proc
$define %func posix_pselect_apply_mask as function with args struct process
	*proc, u64 sigmask_u, u64 *oldmask, int *changed
$define %func posix_select_common as function with args u64 nfds_u, u64
	readfds_u, u64 writefds_u, u64 exceptfds_u, int has_timeout, u64
	timeout_ticks
$define %func posix_select as function with args u64 nfds, u64 readfds, u64
	writefds, u64 exceptfds, u64 timeout, u64 a6, registers_t *regs
$define %func posix_pselect6 as function with args u64 nfds, u64 readfds, u64
	writefds, u64 exceptfds, u64 timeout, u64 sigmask, registers_t *regs
$define %func posix_lseek as function with args u64 fd_u, u64 offset_u, u64
	whence_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_pread64 as function with args u64 fd_u, u64 buf_u, u64
	count, u64 pos_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_pwrite64 as function with args u64 fd_u, u64 buf_u, u64
	count, u64 pos_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_stat as function with args u64 path_u, u64 buf_u, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_fstat as function with args u64 fd_u, u64 buf_u, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_newfstatat as function with args u64 dirfd_u, u64 path_u,
	u64 buf_u, u64 flags, u64 a5, u64 a6, registers_t *regs
$define %func posix_lstat as function with args u64 path_u, u64 buf_u, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_pipe2 as function with args u64 pipefd_u, u64 flags_u, u64
	a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_pipe as function with args u64 pipefd_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_dup as function with args u64 fd_u, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_dup2 as function with args u64 oldfd_u, u64 newfd_u, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_dup3 as function with args u64 oldfd_u, u64 newfd_u, u64
	flags_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_fcntl as function with args u64 fd_u, u64 cmd_u, u64 arg_u,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_ioctl as function with args u64 fd_u, u64 cmd_u, u64 arg_u,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_access as function with args u64 path_u, u64 mode, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_creat as function with args u64 path_u, u64 mode, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getdents64 as function with args u64 fd_u, u64 buf_u, u64
	count, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_flock as function with args u64 fd, u64 op, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs

*/

/* !SPACE!

$space %internal copy_user_string
$space %internal posix_vfs_ret
$space %internal posix_dtype_from_vtype
$space %internal posix_check_perm
$space %internal posix_do_open
$space %internal build_dir_path
$space %export posix_readlinkat
$space %export posix_open
$space %export posix_openat
$space %export posix_close
$space %internal posix_fd_kernel_transfer
$space %internal posix_user_transfer
$space %export posix_read
$space %export posix_write
$space %internal posix_user_vector
$space %export posix_readv
$space %export posix_writev
$space %export posix_poll
$space %internal posix_fdset_words
$space %internal posix_fdset_bytes
$space %internal posix_fdset_zero
$space %internal posix_fdset_isset
$space %internal posix_fdset_set
$space %internal posix_fdset_copyin
$space %internal posix_fdset_copyout
$space %internal posix_timeout_ms_to_ticks
$space %internal posix_select_timeval_timeout
$space %internal posix_select_timespec_timeout
$space %internal posix_select_wait
$space %internal posix_select_mask_fixup
$space %internal posix_pselect_apply_mask
$space %internal posix_select_common
$space %export posix_select
$space %export posix_pselect6
$space %export posix_lseek
$space %export posix_pread64
$space %export posix_pwrite64
$space %export posix_stat
$space %export posix_fstat
$space %export posix_newfstatat
$space %export posix_lstat
$space %export posix_pipe2
$space %export posix_pipe
$space %export posix_dup
$space %export posix_dup2
$space %export posix_dup3
$space %export posix_fcntl
$space %export posix_ioctl
$space %export posix_access
$space %export posix_creat
$space %export posix_getdents64
$space %export posix_flock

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

#include <kernel/api/posix/posix.h>
#include <kernel/api/posix/epoll/epoll.h>
#include <kernel/api/posix/posix_socket.h>
#include <kernel/api/posix/io_entity.h>
#include <kernel/api/api.h>
#include <kernel/entity/entity.h>
#include <kernel/event/event.h>
#include <kernel/signal.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/io/pipe.h>
#include <kernel/drivers/timer.h>
#include <kernel/other/restrict.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/useraddr.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

#define	POSIX_GETDENTS_BATCH	16

static char *
copy_user_string(const char *user, int max_len)
{
	char	*kbuf;
	int	len;

	if (!user || !user_range_fault_in(user, 1, 0)) {
		return (NULL);
	}

	len = 0;
	while (len < max_len) {
		if (!user_range_fault_in(user + len, 1, 0)) {
			return (NULL);
		}
		if (user[len] == '\0') {
			break;
		}
		len++;
	}

	if (len >= max_len) {
		return (NULL);
	}

	kbuf = (char *)kmem_calloc(len + 1, 1);
	if (!kbuf) {
		return (NULL);
	}

	memcpy(kbuf, user, len);
	kbuf[len] = '\0';
	return (kbuf);
}

static s64
posix_vfs_ret(int ret)
{
	int	err;

	if (ret >= 0) {
		return ((s64)ret);
	}

	err = -ret;
	switch (err) {
	case API_ERR_PERM:
		return (-POSIX_EPERM);
	case API_ERR_NO_PROC:
		return (-POSIX_ESRCH);
	case API_ERR_INTR:
		return (-POSIX_EINTR);
	case API_ERR_BAD_HANDLE:
		return (-POSIX_EBADF);
	case API_ERR_RETRY:
		return (-POSIX_EAGAIN);
	case API_ERR_ACCESS:
		return (-POSIX_EACCES);
	case API_ERR_NOT_FOUND:
		return (-POSIX_ENOENT);
	case API_ERR_BAD_ADDR:
		return (-POSIX_EFAULT);
	case API_ERR_NO_MEMORY:
	case API_ERR_NOMEM:
		return (-POSIX_ENOMEM);
	case API_ERR_BUSY:
		return (-POSIX_EBUSY);
	case API_ERR_EXISTS:
		return (-POSIX_EEXIST);
	case API_ERR_NODEV:
		return (-POSIX_ENODEV);
	case API_ERR_NOT_DIR:
		return (-POSIX_ENOTDIR);
	case API_ERR_IS_DIR:
		return (-POSIX_EISDIR);
	case API_ERR_NOT_SUPPORTED:
		return (-POSIX_ENOSYS);
	case API_ERR_TOO_BIG:
		return (-POSIX_ENAMETOOLONG);
	case API_ERR_FILE_TOO_BIG:
		return (-POSIX_EFBIG);
	case API_ERR_HANDLES_FULL:
		return (-POSIX_EMFILE);
	case API_ERR_OBJECTS_FULL:
		return (-POSIX_ENOSPC);
	case API_ERR_READ_ONLY:
		return (-POSIX_EROFS);
	case API_ERR_NO_SPACE:
		return (-POSIX_ENOSPC);
	case API_ERR_PIPE_CLOSED:
		return (-POSIX_EPIPE);
	case API_ERR_NOT_SEEKABLE:
		return (-POSIX_ESPIPE);
	case API_ERR_TIMED_OUT:
		return (-POSIX_ETIMEDOUT);
	case API_ERR_IO:
		return (-POSIX_EIO);
	case API_ERR_CROSS_DEVICE:
		return (-POSIX_EXDEV);
	case API_ERR_NOT_EMPTY:
		return (-POSIX_ENOTEMPTY);
	case API_ERR_BAD_VALUE:
	case API_ERR_INVAL:
	default:
		return (-POSIX_EINVAL);
	}
}

static u8
posix_dtype_from_vtype(int type)
{
	switch (type) {
	case VREG:
		return (POSIX_DT_REG);
	case VDIR:
		return (POSIX_DT_DIR);
	case VCHR:
		return (POSIX_DT_CHR);
	case VPIPE:
		return (POSIX_DT_FIFO);
	case VLNK:
		return (POSIX_DT_LNK);
	case VSOCK:
		return (POSIX_DT_SOCK);
	default:
		return (POSIX_DT_UNKNOWN);
	}
}

static int
posix_check_perm(vnode_t *vn, int access)
{
	struct process	*proc;
	int			mode;

	if (!vn || !access) {
		return (0);
	}

	proc = process_current();
	if (!proc) {
		return (-POSIX_EACCES);
	}

	if (proc->euid == 0) {
		return (0);
	}

	if (proc->euid == vn->uid) {
		mode = (vn->mode >> 6) & 7;
		if ((access & 4) && !(mode & 4))
			return (-POSIX_EACCES);
		if ((access & 2) && !(mode & 2))
			return (-POSIX_EACCES);
		if ((access & 1) && !(mode & 1))
			return (-POSIX_EACCES);
		return (0);
	}

	if (proc->egid == vn->gid) {
		mode = (vn->mode >> 3) & 7;
		if ((access & 4) && !(mode & 4))
			return (-POSIX_EACCES);
		if ((access & 2) && !(mode & 2))
			return (-POSIX_EACCES);
		if ((access & 1) && !(mode & 1))
			return (-POSIX_EACCES);
		return (0);
	}

	mode = vn->mode & 7;
	if ((access & 4) && !(mode & 4))
		return (-POSIX_EACCES);
	if ((access & 2) && !(mode & 2))
		return (-POSIX_EACCES);
	if ((access & 1) && !(mode & 1))
		return (-POSIX_EACCES);
	return (0);
}

static s64
posix_do_open(const char *path, int posix_flags, u64 mode)
{
	posix_fd_t prepared;
	struct process	*proc;
	vnode_t		*vn;
	int		fd;
	int		exists;
	int		perm;
	int		ret;
	int		want;

	(void)mode;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	if (path[0] == '\0') {
		return (-POSIX_ENOENT);
	}

	if (restrict_kusr_check(path)) {
		return (-POSIX_EACCES);
	}

	vn = NULL;
	if (posix_flags & POSIX_O_NOFOLLOW) {
		ret = vfs_resolve_nofollow(path, &vn);
	} else {
		ret = vfs_resolve(path, &vn);
	}
	if (ret == 0 && vn != NULL) {
		exists = 1;
		if ((posix_flags & POSIX_O_NOFOLLOW) && vn->type == VLNK) {
			vnode_release(vn);
			return (-POSIX_ELOOP);
		}
		if (vn->type == VDIR) {
			/*
			 * Directories may be opened read-only (for
			 * getdents64 / opendir).  Reject write/open
			 * attempts as EISDIR.
			 */
			if ((posix_flags & POSIX_O_WRONLY) ||
				(posix_flags & POSIX_O_RDWR)) {
				vnode_release(vn);
				return (-POSIX_EISDIR);
			}
		}
	} else {
		if (ret != 0 && ret != -API_ERR_NOT_FOUND) {
			return (posix_vfs_ret(ret));
		}
		exists = 0;
	}

	if (!exists) {
		if (!(posix_flags & POSIX_O_CREAT)) {
			return (-POSIX_ENOENT);
		}

		if (posix_flags & POSIX_O_DIRECTORY) {
			return (-POSIX_ENOTDIR);
		}

		ret = vfs_create_file(path);
		if (ret != 0) {
			return (posix_vfs_ret(ret));
		}

		ret = vfs_resolve(path, &vn);
		if (ret != 0) {
			return (posix_vfs_ret(ret));
		}
		if (vn == NULL) {
			return (-POSIX_EIO);
		}

		vn->uid = proc->euid;
		vn->gid = proc->egid;
	} else {
		if ((posix_flags & POSIX_O_CREAT) &&
			(posix_flags & POSIX_O_EXCL)) {
			vnode_release(vn);
			return (-POSIX_EEXIST);
		}

		if ((posix_flags & POSIX_O_DIRECTORY) && vn->type != VDIR) {
			vnode_release(vn);
			return (-POSIX_ENOTDIR);
		}
	}

	want = 0;
	if (posix_flags & POSIX_O_RDWR) {
		want = 6;
	} else if (posix_flags & POSIX_O_WRONLY) {
		want = 2;
	} else {
		want = 4;
	}

	if ((want & 2) != 0 || (posix_flags & POSIX_O_TRUNC) != 0) {
		ret = vnode_check_write(vn);
		if (ret != 0) {
			vnode_release(vn);
			return (posix_vfs_ret(ret));
		}
	}
	perm = posix_check_perm(vn, want);
	if (perm != 0) {
		vnode_release(vn);
		return ((s64)perm);
	}

	if (posix_flags & POSIX_O_TRUNC) {
		if (vn->type != VCHR) {
			ret = vfs_truncate(path, 0);
			if (ret != 0) {
				vnode_release(vn);
				return (posix_vfs_ret(ret));
			}
		}
		vn->size = 0;
	}

	memset(&prepared, 0, sizeof(prepared));
	prepared.entity = posix_file_install(vn, posix_flags);
	if (prepared.entity == 0) {
		vnode_release(vn);
		return (-POSIX_ENOMEM);
	}

	prepared.used = 1;
	prepared.cloexec = (posix_flags & POSIX_O_CLOEXEC) != 0;
	prepared.flags =
		posix_flags & ~(POSIX_O_CREAT | POSIX_O_EXCL | POSIX_O_CLOEXEC |
				      POSIX_O_DIRECTORY | POSIX_O_NOFOLLOW |
				      POSIX_O_LARGEFILE);
	prepared.offset = (posix_flags & POSIX_O_APPEND) ? vn->size : 0;
	prepared.vnode = vn;
	ret = posix_fd_publish(proc, &prepared, 1, &fd);
	if (ret != 0) {
		posix_fd_release(proc, &prepared);
		return (ret);
	}
	return (fd);
}

static char *
build_dir_path(vnode_t *dir_vn, const char *name)
{
	const char	*base;
	size_t		base_len;
	size_t		name_len;
	size_t		total_len;
	char		*resolved;

	if (!dir_vn || dir_vn->type != VDIR) {
		return (NULL);
	}

	if (dir_vn->path) {
		base = dir_vn->path;
	} else if (dir_vn->readdir_fn == devfs_root_readdir) {
		base = "/dev";
	} else {
		return (NULL);
	}

	base_len = strlen(base);
	name_len = strlen(name);
	total_len = base_len + name_len + 2;
	if (total_len > VFS_PATH_MAX) {
		return (NULL);
	}

	resolved = (char *)kmem_calloc(total_len, 1);
	if (!resolved) {
		return (NULL);
	}

	memcpy(resolved, base, base_len);
	if (base_len > 0 && base[base_len - 1] != '/') {
		resolved[base_len] = '/';
		memcpy(resolved + base_len + 1, name, name_len + 1);
	} else {
		memcpy(resolved + base_len, name, name_len + 1);
	}

	return (resolved);
}

s64
posix_readlinkat(u64 dirfd_u, u64 path_u, u64 buf_u, u64 size_u, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_fd_t *fd;
	char *path, *resolved, *buffer;
	u64 size;
	s64 result;
	int dirfd;

	(void)a5;
	(void)a6;
	(void)regs;
	if (size_u == 0) {
		return (-POSIX_EINVAL);
	}
	path = copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (path == NULL) {
		return (-POSIX_EFAULT);
	}
	resolved = NULL;
	dirfd = (int)dirfd_u;
	fd = NULL;
	result = 0;
	if (path[0] != '/' && dirfd != POSIX_AT_FDCWD) {
		fd = posix_get_fd(process_current(), dirfd);
		if (fd == NULL || fd->vnode == NULL) {
			result = -POSIX_EBADF;
		} else if (path[0] != '\0') {
			if (fd->vnode->type != VDIR) {
				result = -POSIX_ENOTDIR;
			} else {
				resolved = build_dir_path(fd->vnode, path);
				if (resolved == NULL) {
					result = -POSIX_ENOMEM;
				}
			}
		}
	}
	if (result != 0) {
		goto out;
	}
	size = size_u > VFS_PATH_MAX ? VFS_PATH_MAX : size_u;
	if (!user_range_fault_in((void *)buf_u, size, 1)) {
		result = -POSIX_EFAULT;
		goto out;
	}
	buffer = kmem_alloc(size);
	if (buffer == NULL) {
		result = -POSIX_ENOMEM;
		goto out;
	}
	if (path[0] == '\0') {
		result = fd != NULL ? vnode_readlink(fd->vnode, buffer, size)
				    : -API_ERR_NOT_FOUND;
	} else {
		result = vfs_readlink(resolved != NULL ? resolved : path,
			buffer, size);
	}
	if (result >= 0) {
		memcpy((void *)buf_u, buffer, result);
	} else {
		result = posix_vfs_ret(result);
	}
	kmem_free(buffer);
out:
	kmem_free(resolved);
	kmem_free(path);
	return (result);
}

s64
posix_open(u64 path_u, u64 flags, u64 mode, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	char		*path;
	s64		ret;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	path = copy_user_string((const char *)path_u, 256);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	ret = posix_do_open(path, (int)flags, mode);
	kmem_free(path);

	return (ret);
}

s64
posix_openat(u64 dirfd_u, u64 path_u, u64 flags, u64 mode, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*proc;
	posix_fd_t	*pfd;
	char		*path;
	char		*resolved;
	s64		ret;
	int		dirfd;

	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	path = copy_user_string((const char *)path_u, 256);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	if (path[0] == '\0') {
		kmem_free(path);
		return (-POSIX_ENOENT);
	}

	dirfd = (int)dirfd_u;

	if (path[0] != '/' && dirfd != POSIX_AT_FDCWD) {
		pfd = posix_get_fd(proc, dirfd);
		if (!pfd) {
			kmem_free(path);
			return (-POSIX_EBADF);
		}

		if (!pfd->vnode || pfd->vnode->type != VDIR) {
			kmem_free(path);
			return (-POSIX_ENOTDIR);
		}

		resolved = build_dir_path(pfd->vnode, path);
		kmem_free(path);
		if (!resolved) {
			return (-POSIX_ENOTDIR);
		}

		ret = posix_do_open(resolved, (int)flags, mode);
		kmem_free(resolved);
		return (ret);
	}

	ret = posix_do_open(path, (int)flags, mode);
	kmem_free(path);
	return (ret);
}

s64
posix_close(u64 fd_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_fd_close(process_current(), (int)fd_u));
}

static s64
posix_fd_kernel_transfer(void *context, io_request_t *request)
{
	io_request_t nested;
	posix_fd_t *snapshot;
	int result;

	snapshot = context;
	if (posix_io_vnode_is(snapshot->vnode)) {
		result = posix_io_vnode_request(snapshot->vnode, request);
		return (result < 0 ? posix_vfs_ret(result) : result);
	}
	if (snapshot->vnode->type == VSOCK) {
		return (posix_socket_request(snapshot->vnode, request));
	}
	io_request_clone(&nested, request);
	/* The legacy VFS ignores O_NONBLOCK, as before; the generic frame still
	 * protects its trusted kernel buffer and published nested device waits.
	 */
	nested.flags &= ~IO_F_NONBLOCK;
	result = (int)io_entity_request(snapshot->entity, &nested);
	return (result < 0 ? posix_vfs_ret(result) : result);
}

static s64
posix_user_transfer(u64 fd_u, u64 buffer_u, u64 count, u32 operation,
	u64 offset, int positioned)
{
	io_request_t request;
	posix_fd_t snapshot;
	process_t *process;
	s64 result;
	int error;

	if (positioned && offset > 0x7FFFFFFFFFFFFFFFULL) {
		return (-POSIX_EINVAL);
	}
	if (count > 0x7FFFFFFF) {
		count = 0x7FFFFFFF;
	}
	process = process_current();
	error = io_request_init(&request, operation, NULL, count,
		positioned ? IO_F_OFFSET : 0, -1);
	if (error != 0) {
		return (posix_vfs_ret(error));
	}
	error = io_request_begin(&request);
	if (error != 0) {
		return (posix_vfs_ret(error));
	}
	error = posix_fd_pin(process, (int)fd_u, &snapshot);
	if (error != 0) {
		io_request_end(&request);
		return (error);
	}
	request.offset = offset;
	request.entity = snapshot.entity;
	request.access = operation == IO_OP_READ ? ENTITY_ACCESS_READ
						 : ENTITY_ACCESS_WRITE;
	if (snapshot.flags & POSIX_O_NONBLOCK) {
		request.flags |= IO_F_NONBLOCK;
	}
	if ((operation == IO_OP_READ &&
		    (snapshot.flags & 3) == POSIX_O_WRONLY) ||
		(operation == IO_OP_WRITE &&
			(snapshot.flags & 3) == POSIX_O_RDONLY)) {
		result = -POSIX_EBADF;
	} else if (positioned && snapshot.vnode->type == VDIR) {
		result = -POSIX_EISDIR;
	} else if (count == 0) {
		result = 0;
	} else {
		result = io_user_callback_transfer(&request, (void *)buffer_u,
			posix_fd_kernel_transfer, &snapshot);
		if (result == -API_ERR_INVAL) {
			result = -POSIX_EINVAL;
		} else if (result == -API_ERR_NOMEM) {
			result = -POSIX_ENOMEM;
		}
	}
	request.closed = NULL;
	posix_fd_unpin(&snapshot);
	if (result == -POSIX_EPIPE && operation == IO_OP_WRITE) {
		(void)process_send_signal(process->pid, SIGPIPE);
	}
	io_request_end(&request);
	return (result);
}

s64
posix_read(u64 fd_u, u64 buf_u, u64 count, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_user_transfer(fd_u, buf_u, count, IO_OP_READ, 0, 0));
}

s64
posix_write(u64 fd_u, u64 buf_u, u64 count, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_user_transfer(fd_u, buf_u, count, IO_OP_WRITE, 0, 0));
}

_Static_assert(
	sizeof(struct posix_iovec) == sizeof(struct api_io_vector) &&
		__builtin_offsetof(struct posix_iovec, iov_base) ==
			__builtin_offsetof(struct api_io_vector, buffer) &&
		__builtin_offsetof(struct posix_iovec, iov_len) ==
			__builtin_offsetof(struct api_io_vector, length),
	"POSIX vectors use the generic address/length ABI");

static s64
posix_user_vector(u64 fd_u, u64 vectors_u, u64 count, u32 operation)
{
	io_request_t request;
	posix_fd_t snapshot;
	process_t *process;
	s64 result;
	int error, reading;

	if (count > 1024) {
		return (-POSIX_EINVAL);
	}
	process = process_current();
	reading = operation == IO_OP_READV;
	(void)io_request_init(&request, operation, NULL, 0, 0, -1);
	error = io_request_begin(&request);
	if (error != 0) {
		return (posix_vfs_ret(error));
	}
	error = posix_fd_pin(process, (int)fd_u, &snapshot);
	if (error != 0) {
		io_request_end(&request);
		return (error);
	}
	request.entity = snapshot.entity;
	request.access = reading ? ENTITY_ACCESS_READ : ENTITY_ACCESS_WRITE;
	if (snapshot.flags & POSIX_O_NONBLOCK) {
		request.flags |= IO_F_NONBLOCK;
	}
	if ((reading && (snapshot.flags & 3) == POSIX_O_WRONLY) ||
		(!reading && (snapshot.flags & 3) == POSIX_O_RDONLY)) {
		result = -POSIX_EBADF;
	} else {
		result = io_user_callback_vector(&request,
			(const struct api_io_vector *)vectors_u, (u32)count,
			posix_fd_kernel_transfer, &snapshot);
		if (result == -API_ERR_TOO_BIG || result == -API_ERR_INVAL) {
			result = -POSIX_EINVAL;
		} else if (result == -API_ERR_NOMEM) {
			result = -POSIX_ENOMEM;
		}
	}
	request.closed = NULL;
	posix_fd_unpin(&snapshot);
	if (result == -POSIX_EPIPE && !reading) {
		(void)process_send_signal(process->pid, SIGPIPE);
	}
	io_request_end(&request);
	return (result);
}

s64
posix_readv(u64 fd_u, u64 iov_u, u64 iovcnt_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_user_vector(fd_u, iov_u, iovcnt_u, IO_OP_READV));
}

s64
posix_writev(u64 fd_u, u64 iov_u, u64 iovcnt_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_user_vector(fd_u, iov_u, iovcnt_u, IO_OP_WRITEV));
}

s64
posix_poll(u64 fds_u, u64 nfds_u, u64 timeout_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_pollfd_t		*fds;
	s64			ret;
	int			 nfds;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	if (nfds_u > 1024) {
		return (-POSIX_EINVAL);
	}

	nfds = (int)nfds_u;
	fds = (posix_pollfd_t *)fds_u;
	if (nfds > 0) {
		if (!is_user_address(fds, sizeof(*fds) * nfds_u)) {
			return (-POSIX_EFAULT);
		}
		if (!user_range_fault_in(fds, sizeof(*fds) * nfds_u, 1)) {
			return (-POSIX_EFAULT);
		}
	}
	fds = kmem_calloc(nfds ? nfds : 1, sizeof(*fds));
	if (!fds) {
		return (-POSIX_ENOMEM);
	}
	if (nfds) {
		memcpy(fds, (void *)fds_u, nfds * sizeof(*fds));
	}
	ret = posix_waitset(fds, nfds, (int)timeout_u, EVENT_ALWAYS);
	if (ret >= 0 && nfds) {
		if (!user_range_fault_in((void *)fds_u, nfds * sizeof(*fds),
			    1)) {
			ret = -POSIX_EFAULT;
		} else {
			memcpy((void *)fds_u, fds, nfds * sizeof(*fds));
		}
	}
	kmem_free(fds);
	return (ret);
}

typedef struct {
	s64	tv_sec;
	s64	tv_usec;
} posix_timeval_t;

typedef struct {
	s64	tv_sec;
	s64	tv_nsec;
} posix_timespec_t;

typedef struct {
	u64	sigmask;
	u64	sigsetsize;
} posix_pselect_sigmask_t;

static int
posix_fdset_words(int nfds)
{
	return ((nfds + 63) / 64);
}

static int
posix_fdset_bytes(int nfds)
{
	return (posix_fdset_words(nfds) * (int)sizeof(u64));
}

static void
posix_fdset_zero(posix_fdset_t *set)
{
	memset(set, 0, sizeof(*set));
}

static int
posix_fdset_isset(posix_fdset_t *set, int fd)
{
	return ((set->bits[fd / 64] & (1ULL << (fd % 64))) != 0);
}

static void
posix_fdset_set(posix_fdset_t *set, int fd)
{
	set->bits[fd / 64] |= (1ULL << (fd % 64));
}

static s64
posix_fdset_copyin(u64 set_u, posix_fdset_t *set, int nfds)
{
	int	bytes;

	posix_fdset_zero(set);
	bytes = posix_fdset_bytes(nfds);
	if (set_u == 0 || bytes == 0) {
		return (0);
	}
	if (!is_user_address((void *)set_u, (size_t)bytes) ||
		!user_range_fault_in((void *)set_u, (size_t)bytes, 0)) {
		return (-POSIX_EFAULT);
	}
	memcpy(set->bits, (void *)set_u, (size_t)bytes);
	return (0);
}

static s64
posix_fdset_copyout(u64 set_u, posix_fdset_t *set, int nfds)
{
	int	bytes;

	bytes = posix_fdset_bytes(nfds);
	if (set_u == 0 || bytes == 0) {
		return (0);
	}
	if (!is_user_address((void *)set_u, (size_t)bytes) ||
		!user_range_fault_in((void *)set_u, (size_t)bytes, 1)) {
		return (-POSIX_EFAULT);
	}
	memcpy((void *)set_u, set->bits, (size_t)bytes);
	return (0);
}

static u64
posix_timeout_ms_to_ticks(u64 ms)
{
	u64	freq;
	u64	ticks;

	if (ms == 0) {
		return (0);
	}
	freq = timer_get_frequency();
	if (freq == 0) {
		return (ms);
	}
	if (ms > (0xffffffffffffffffULL - 999ULL) / freq) {
		return (0xffffffffffffffffULL);
	}
	ticks = (ms * freq + 999ULL) / 1000ULL;
	if (ticks == 0) {
		ticks = 1;
	}
	return (ticks);
}

static s64
posix_select_timeval_timeout(u64 timeout_u, int *has_timeout, u64 *ticks)
{
	posix_timeval_t	tv;
	u64		ms, fraction;

	*has_timeout = 0;
	*ticks = 0;
	if (timeout_u == 0) {
		return (0);
	}
	if (!is_user_address((void *)timeout_u, sizeof(tv)) ||
		!user_range_fault_in((void *)timeout_u, sizeof(tv), 0)) {
		return (-POSIX_EFAULT);
	}
	memcpy(&tv, (void *)timeout_u, sizeof(tv));
	if (tv.tv_sec < 0 || tv.tv_usec < 0 || tv.tv_usec >= 1000000) {
		return (-POSIX_EINVAL);
	}
	fraction = ((u64)tv.tv_usec + 999ULL) / 1000ULL;
	ms = (u64)tv.tv_sec > (0x7fffffffffffffffULL - fraction) / 1000
		     ? 0x7fffffffffffffffULL
		     : (u64)tv.tv_sec * 1000 + fraction;
	*has_timeout = 1;
	*ticks = posix_timeout_ms_to_ticks(ms);
	return (0);
}

static s64
posix_select_timespec_timeout(u64 timeout_u, int *has_timeout, u64 *ticks)
{
	posix_timespec_t	ts;
	u64		ms, fraction;

	*has_timeout = 0;
	*ticks = 0;
	if (timeout_u == 0) {
		return (0);
	}
	if (!is_user_address((void *)timeout_u, sizeof(ts)) ||
		!user_range_fault_in((void *)timeout_u, sizeof(ts), 0)) {
		return (-POSIX_EFAULT);
	}
	memcpy(&ts, (void *)timeout_u, sizeof(ts));
	if (ts.tv_sec < 0 || ts.tv_nsec < 0 || ts.tv_nsec >= 1000000000) {
		return (-POSIX_EINVAL);
	}
	fraction = ((u64)ts.tv_nsec + 999999ULL) / 1000000ULL;
	ms = (u64)ts.tv_sec > (0x7fffffffffffffffULL - fraction) / 1000
		     ? 0x7fffffffffffffffULL
		     : (u64)ts.tv_sec * 1000 + fraction;
	*has_timeout = 1;
	*ticks = posix_timeout_ms_to_ticks(ms);
	return (0);
}

static s64
posix_select_wait(struct process *proc, int nfds, posix_fdset_t *readfds,
	posix_fdset_t *writefds, posix_fdset_t *exceptfds,
	posix_fdset_t *readout, posix_fdset_t *writeout,
	posix_fdset_t *exceptout, int has_timeout, u64 timeout_ticks)
{
	posix_pollfd_t	*fds;
	u64		frequency, seconds, fraction;
	s64		ret, timeout_ms;
	int		fd, ready;

	(void)proc;
	fds = kmem_calloc(nfds ? nfds : 1, sizeof(*fds));
	if (!fds) {
		return (-POSIX_ENOMEM);
	}
	for (fd = 0; fd < nfds; fd++) {
		fds[fd].fd = -1;
		if (posix_fdset_isset(readfds, fd)) {
			fds[fd].events |=
				EVENT_READ | EVENT_READ_NORMAL | EVENT_ALWAYS;
		}
		if (posix_fdset_isset(writefds, fd)) {
			fds[fd].events |=
				EVENT_WRITE | EVENT_WRITE_NORMAL | EVENT_ERR;
		}
		if (posix_fdset_isset(exceptfds, fd)) {
			fds[fd].events |= EVENT_PRI;
		}
		if (fds[fd].events) {
			fds[fd].fd = fd;
		}
	}
	timeout_ms = -1;
	if (has_timeout) {
		frequency = timer_get_frequency();
		if (!frequency)
			frequency = 1000;
		seconds = timeout_ticks / frequency;
		fraction = (timeout_ticks % frequency * 1000 + frequency - 1) /
			   frequency;
		timeout_ms = seconds > (0x7fffffffffffffffULL - fraction) / 1000
				     ? 0x7fffffffffffffffLL
				     : (s64)(seconds * 1000 + fraction);
	}
	ret = posix_waitset(fds, nfds, timeout_ms, 0);
	posix_fdset_zero(readout);
	posix_fdset_zero(writeout);
	posix_fdset_zero(exceptout);
	ready = 0;
	if (ret >= 0) {
		for (fd = 0; fd < nfds; fd++) {
			if (fds[fd].revents & EVENT_INVALID) {
				ret = -POSIX_EBADF;
				break;
			}
			if (posix_fdset_isset(readfds, fd) &&
				(fds[fd].revents &
					(EVENT_READ | EVENT_READ_NORMAL |
						EVENT_ALWAYS))) {
				posix_fdset_set(readout, fd);
				ready++;
			}
			if (posix_fdset_isset(writefds, fd) &&
				(fds[fd].revents &
					(EVENT_WRITE | EVENT_WRITE_NORMAL |
						EVENT_ERR))) {
				posix_fdset_set(writeout, fd);
				ready++;
			}
			if (posix_fdset_isset(exceptfds, fd) &&
				(fds[fd].revents & EVENT_PRI)) {
				posix_fdset_set(exceptout, fd);
				ready++;
			}
		}
	}
	kmem_free(fds);
	return (ret < 0 ? ret : ready);
}

static void
posix_select_mask_fixup(struct process *proc)
{
	if (!proc) {
		return;
	}
	proc->sigmask &= ~(1ULL << (SIGKILL - 1));
	proc->sigmask &= ~(1ULL << (SIGSTOP - 1));
}

static s64
posix_pselect_apply_mask(struct process *proc, u64 sigmask_u, u64 *oldmask,
	int *changed)
{
	posix_pselect_sigmask_t	data;
	u64			newmask;

	*changed = 0;
	*oldmask = 0;
	if (sigmask_u == 0) {
		return (0);
	}
	if (!is_user_address((void *)sigmask_u, sizeof(data)) ||
		!user_range_fault_in((void *)sigmask_u, sizeof(data), 0)) {
		return (-POSIX_EFAULT);
	}
	memcpy(&data, (void *)sigmask_u, sizeof(data));
	if (data.sigmask == 0) {
		return (0);
	}
	if (data.sigsetsize != 8) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)data.sigmask, sizeof(newmask)) ||
		!user_range_fault_in((void *)data.sigmask, sizeof(newmask),
			0)) {
		return (-POSIX_EFAULT);
	}
	memcpy(&newmask, (void *)data.sigmask, sizeof(newmask));

	event_lock();
	*oldmask = proc->sigmask;
	proc->sigmask = newmask;
	posix_select_mask_fixup(proc);
	*changed = 1;
	event_unlock();
	return (0);
}

static s64
posix_select_common(u64 nfds_u, u64 readfds_u, u64 writefds_u, u64 exceptfds_u,
	int has_timeout, u64 timeout_ticks)
{
	struct process	*proc;
	posix_fdset_t	readfds, writefds, exceptfds;
	posix_fdset_t	readout, writeout, exceptout;
	s64		ret;
	int		nfds;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}
	if (nfds_u > MAX_POSIX_FDS) {
		return (-POSIX_EINVAL);
	}
	nfds = (int)nfds_u;
	if (nfds < 0) {
		return (-POSIX_EINVAL);
	}

	ret = posix_fdset_copyin(readfds_u, &readfds, nfds);
	if (ret != 0) {
		return (ret);
	}
	ret = posix_fdset_copyin(writefds_u, &writefds, nfds);
	if (ret != 0) {
		return (ret);
	}
	ret = posix_fdset_copyin(exceptfds_u, &exceptfds, nfds);
	if (ret != 0) {
		return (ret);
	}

	ret = posix_select_wait(proc, nfds, &readfds, &writefds, &exceptfds,
		&readout, &writeout, &exceptout, has_timeout, timeout_ticks);
	if (ret < 0) {
		return (ret);
	}

	if (posix_fdset_copyout(readfds_u, &readout, nfds) != 0) {
		return (-POSIX_EFAULT);
	}
	if (posix_fdset_copyout(writefds_u, &writeout, nfds) != 0) {
		return (-POSIX_EFAULT);
	}
	if (posix_fdset_copyout(exceptfds_u, &exceptout, nfds) != 0) {
		return (-POSIX_EFAULT);
	}
	return (ret);
}

s64
posix_select(u64 nfds, u64 readfds, u64 writefds, u64 exceptfds, u64 timeout,
	u64 a6, registers_t *regs)
{
	u64	timeout_ticks;
	s64	ret;
	int	has_timeout;

	(void)a6;
	(void)regs;

	ret = posix_select_timeval_timeout(timeout, &has_timeout,
		&timeout_ticks);
	if (ret != 0) {
		return (ret);
	}
	return (posix_select_common(nfds, readfds, writefds, exceptfds,
		has_timeout, timeout_ticks));
}

s64
posix_pselect6(u64 nfds, u64 readfds, u64 writefds, u64 exceptfds, u64 timeout,
	u64 sigmask, registers_t *regs)
{
	struct process	*proc;
	u64		timeout_ticks;
	u64		oldmask;
	s64		ret;
	int		has_timeout;
	int		mask_changed;

	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}
	ret = posix_select_timespec_timeout(timeout, &has_timeout,
		&timeout_ticks);
	if (ret != 0) {
		return (ret);
	}
	ret = posix_pselect_apply_mask(proc, sigmask, &oldmask, &mask_changed);
	if (ret != 0) {
		return (ret);
	}
	ret = posix_select_common(nfds, readfds, writefds, exceptfds,
		has_timeout, timeout_ticks);
	if (mask_changed) {
		event_lock();
		if (ret == -POSIX_EINTR) {
			proc->posix_saved_sigmask = oldmask;
			proc->posix_restore_sigmask = 1;
		} else {
			proc->sigmask = oldmask;
			posix_select_mask_fixup(proc);
		}
		event_unlock();
	}
	return (ret);
}

s64
posix_lseek(u64 fd_u, u64 offset_u, u64 whence_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	io_request_t request;
	posix_fd_t snapshot;
	process_t *process;
	posix_fd_t *slot;
	u64 base, displacement;
	s64 offset, result;
	int error, fd, whence;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	process = process_current();
	fd = (int)fd_u;
	(void)io_request_init(&request, IO_OP_SEEK, NULL, 0, 0, -1);
	error = io_request_begin(&request);
	if (error != 0) {
		return (posix_vfs_ret(error));
	}
	error = posix_fd_pin(process, fd, &snapshot);
	if (error != 0) {
		io_request_end(&request);
		return (error);
	}
	offset = (s64)offset_u;
	whence = (int)whence_u;
	if (posix_io_vnode_is(snapshot.vnode)) {
		result = posix_io_vnode_seek(snapshot.vnode, offset, whence);
	} else if (snapshot.vnode->type != VDIR) {
		request.offset = offset_u;
		request.command = whence_u;
		request.access = ENTITY_ACCESS_DEFAULT;
		result = io_entity_request(snapshot.entity, &request);
	} else {
		event_lock();
		slot = posix_get_fd(process, fd);
		result = -POSIX_EBADF;
		if (slot != NULL && slot->entity == snapshot.entity &&
			slot->vnode == snapshot.vnode) {
			base = 0;
			result = 0;
			switch (whence) {
			case POSIX_SEEK_SET:
				break;
			case POSIX_SEEK_CUR:
				base = slot->offset;
				break;
			case POSIX_SEEK_END:
				base = snapshot.vnode->size;
				break;
			default:
				result = -POSIX_EINVAL;
				break;
			}
			displacement = offset < 0 ? (u64)(-(offset + 1)) + 1
						  : (u64)offset;
			if (result == 0 &&
				(base > 0x7FFFFFFFFFFFFFFFULL ||
					(offset < 0 && displacement > base) ||
					(offset >= 0 &&
						displacement >
							0x7FFFFFFFFFFFFFFFULL -
								base))) {
				result = -POSIX_EINVAL;
			}
			if (result == 0) {
				slot->offset = offset < 0 ? base - displacement
							  : base + displacement;
				result = (s64)slot->offset;
			}
		}
		event_unlock();
	}
	posix_fd_unpin(&snapshot);
	io_request_end(&request);
	return (result < 0 ? posix_vfs_ret((int)result) : result);
}

s64
posix_pread64(u64 fd_u, u64 buf_u, u64 count, u64 pos_u, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_user_transfer(fd_u, buf_u, count, IO_OP_READ, pos_u, 1));
}

s64
posix_pwrite64(u64 fd_u, u64 buf_u, u64 count, u64 pos_u, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_user_transfer(fd_u, buf_u, count, IO_OP_WRITE, pos_u, 1));
}

s64
posix_stat(u64 path_u, u64 buf_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	char		*path;
	vnode_t		*vn;
	posix_stat_t	*st;
	int		ret;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	path = copy_user_string((const char *)path_u, 256);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	if (!is_user_address((void *)buf_u, sizeof(posix_stat_t))) {
		kmem_free(path);
		return (-POSIX_EFAULT);
	}

	ret = vfs_resolve(path, &vn);
	if (ret != 0) {
		kmem_free(path);
		return (posix_vfs_ret(ret));
	}
	if (vn == NULL) {
		kmem_free(path);
		return (-POSIX_ENOENT);
	}

	st = (posix_stat_t *)buf_u;
	ret = vnode_stat(vn, st);
	if (ret != 0) {
		vnode_release(vn);
		kmem_free(path);
		return (posix_vfs_ret(ret));
	}

	vnode_release(vn);
	kmem_free(path);
	return (0);
}

s64
posix_fstat(u64 fd_u, u64 buf_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*proc;
	posix_fd_t	*pfd;
	posix_stat_t	*st;
	int		ret;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	pfd = posix_get_fd(proc, (int)fd_u);
	if (!pfd) {
		return (-POSIX_EBADF);
	}

	if (!is_user_address((void *)buf_u, sizeof(posix_stat_t))) {
		return (-POSIX_EFAULT);
	}

	st = (posix_stat_t *)buf_u;
	ret = vnode_stat(pfd->vnode, st);
	if (ret != 0) {
		return (posix_vfs_ret(ret));
	}

	return (0);
}

s64
posix_newfstatat(u64 dirfd_u, u64 path_u, u64 buf_u, u64 flags, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*proc;
	posix_fd_t	*pfd;
	vnode_t		*vn;
	char		*path, *resolved;
	int		ret, dirfd;

	(void)a5;
	(void)a6;
	(void)regs;

	if (flags & ~(POSIX_AT_SYMLINK_NOFOLLOW | POSIX_AT_NO_AUTOMOUNT |
			    POSIX_AT_EMPTY_PATH)) {
		return (-POSIX_EINVAL);
	}
	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}
	if (!is_user_address((void *)buf_u, sizeof(posix_stat_t)) ||
		!user_range_fault_in((void *)buf_u, sizeof(posix_stat_t), 1)) {
		return (-POSIX_EFAULT);
	}

	/* Linux also permits a NULL path with AT_EMPTY_PATH. */
	if (path_u == 0 && (flags & POSIX_AT_EMPTY_PATH)) {
		path = (char *)kmem_calloc(1, 1);
		if (!path) {
			return (-POSIX_ENOMEM);
		}
	} else {
		path = copy_user_string((const char *)path_u, 256);
		if (!path) {
			return (-POSIX_EFAULT);
		}
	}

	dirfd = (int)dirfd_u;
	vn = NULL;
	ret = 0;
	if (path[0] == '\0') {
		if ((flags & POSIX_AT_EMPTY_PATH) == 0) {
			ret = -POSIX_ENOENT;
		} else if (dirfd == POSIX_AT_FDCWD) {
			ret = posix_vfs_ret(vfs_resolve(".", &vn));
		} else {
			pfd = posix_get_fd(proc, dirfd);
			if (!pfd || !pfd->vnode) {
				ret = -POSIX_EBADF;
			} else {
				vn = vnode_acquire(pfd->vnode);
			}
		}
	} else {
		if (path[0] != '/' && dirfd != POSIX_AT_FDCWD) {
			pfd = posix_get_fd(proc, dirfd);
			if (!pfd || !pfd->vnode) {
				ret = -POSIX_EBADF;
			} else if (pfd->vnode->type != VDIR) {
				ret = -POSIX_ENOTDIR;
			} else {
				resolved = build_dir_path(pfd->vnode, path);
				if (!resolved) {
					ret = -POSIX_ENOMEM;
				} else {
					kmem_free(path);
					path = resolved;
				}
			}
		}
		if (ret == 0) {
			if (flags & POSIX_AT_SYMLINK_NOFOLLOW) {
				ret = vfs_resolve_nofollow(path, &vn);
			} else {
				ret = vfs_resolve(path, &vn);
			}
			ret = posix_vfs_ret(ret);
		}
	}
	if (ret == 0) {
		if (!vn) {
			ret = -POSIX_ENOENT;
		} else {
			ret = posix_vfs_ret(
				vnode_stat(vn, (posix_stat_t *)buf_u));
		}
	}
	if (vn) {
		vnode_release(vn);
	}
	kmem_free(path);
	return (ret);
}

s64
posix_lstat(u64 path_u, u64 buf_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	char		*path;
	vnode_t		*vn;
	posix_stat_t	*st;
	int		ret;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	path = copy_user_string((const char *)path_u, 256);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	if (!is_user_address((void *)buf_u, sizeof(posix_stat_t))) {
		kmem_free(path);
		return (-POSIX_EFAULT);
	}

	ret = vfs_resolve_nofollow(path, &vn);
	if (ret != 0) {
		kmem_free(path);
		return (posix_vfs_ret(ret));
	}
	if (vn == NULL) {
		kmem_free(path);
		return (-POSIX_ENOENT);
	}

	st = (posix_stat_t *)buf_u;
	ret = vnode_stat(vn, st);
	if (ret != 0) {
		vnode_release(vn);
		kmem_free(path);
		return (posix_vfs_ret(ret));
	}

	vnode_release(vn);
	kmem_free(path);
	return (0);
}

s64
posix_pipe2(u64, u64, u64, u64, u64, u64, registers_t *);

s64
posix_pipe(u64 pipefd_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a2;
	return (posix_pipe2(pipefd_u, 0, a3, a4, a5, a6, regs));
}

s64
posix_pipe2(u64 pipefd_u, u64 flags_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_fd_t prepared[2];
	entity_id_t endpoints[2];
	struct process	*proc;
	vnode_t *vnode;
	int descriptors[2];
	int *user_descriptors;
	int flags, index, error;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	proc = process_current();
	if (proc == NULL) {
		return (-POSIX_EFAULT);
	}
	user_descriptors = (int *)pipefd_u;
	if (!is_user_address(user_descriptors, sizeof(descriptors)) ||
		!user_range_fault_in(user_descriptors, sizeof(descriptors),
			1)) {
		return (-POSIX_EFAULT);
	}
	if (flags_u & ~(u64)(POSIX_O_NONBLOCK | POSIX_O_CLOEXEC)) {
		return (-POSIX_EINVAL);
	}
	flags = (int)flags_u;
	error = io_pipe_create(endpoints);
	if (error != 0) {
		return (posix_vfs_ret(error));
	}
	memset(prepared, 0, sizeof(prepared));
	for (index = 0; index < 2; index++) {
		vnode = posix_io_vnode_create(endpoints[index],
			index == 0 ? ENTITY_ACCESS_READ : ENTITY_ACCESS_WRITE);
		if (vnode == NULL) {
			error = -POSIX_ENOMEM;
			break;
		}
		prepared[index].vnode = vnode;
		prepared[index].flags =
			(index == 0 ? POSIX_O_RDONLY : POSIX_O_WRONLY) |
			(flags & POSIX_O_NONBLOCK);
		prepared[index].entity =
			posix_file_install(vnode, prepared[index].flags);
		if (prepared[index].entity == 0) {
			vnode_release(vnode);
			memset(&prepared[index], 0, sizeof(prepared[index]));
			error = -POSIX_ENOMEM;
			break;
		}
		prepared[index].cloexec = (flags & POSIX_O_CLOEXEC) != 0;
		prepared[index].used = 1;
	}
	entity_release(endpoints[0]);
	entity_release(endpoints[1]);
	if (error == 0 &&
		(!is_user_address(user_descriptors, sizeof(descriptors)) ||
			!user_range_fault_in(user_descriptors,
				sizeof(descriptors), 1))) {
		error = -POSIX_EFAULT;
	}
	if (error == 0) {
		error = posix_fd_publish(proc, prepared, 2, descriptors);
	}
	for (index = 0; index < 2; index++) {
		posix_fd_release(proc, &prepared[index]);
	}
	if (error != 0) {
		return (error);
	}
	memcpy(user_descriptors, descriptors, sizeof(descriptors));
	return (0);
}

s64
posix_dup(u64 fd_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_fd_duplicate(process_current(), (int)fd_u, 0, -1, 0));
}

s64
posix_dup2(u64 oldfd_u, u64 newfd_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if ((int)newfd_u < 0) {
		return (-POSIX_EBADF);
	}
	return (posix_fd_duplicate(process_current(), (int)oldfd_u, 0,
		(int)newfd_u, 0));
}

s64
posix_dup3(u64 oldfd_u, u64 newfd_u, u64 flags_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if (flags_u & ~(u64)POSIX_O_CLOEXEC || oldfd_u == newfd_u) {
		return (-POSIX_EINVAL);
	}
	if ((int)newfd_u < 0) {
		return (-POSIX_EBADF);
	}
	return (posix_fd_duplicate(process_current(), (int)oldfd_u, 0,
		(int)newfd_u, (flags_u & POSIX_O_CLOEXEC) != 0));
}

s64
posix_fcntl(u64 fd_u, u64 cmd_u, u64 arg_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_fd_t snapshot;
	struct process	*proc;
	posix_fd_t *slot;
	s64 result;
	s32 shared_flags;
	int fd, command, argument, socket_update;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	fd = (int)fd_u;
	command = (int)cmd_u;
	argument = (int)arg_u;
	proc = process_current();
	if (command == POSIX_F_DUPFD || command == POSIX_F_DUPFD_CLOEXEC) {
		if (argument < 0 || argument >= MAX_POSIX_FDS) {
			return (-POSIX_EINVAL);
		}
		return (posix_fd_duplicate(proc, fd, argument, -1,
			command == POSIX_F_DUPFD_CLOEXEC));
	}
	memset(&snapshot, 0, sizeof(snapshot));
	event_lock();
	slot = posix_get_fd(proc, fd);
	if (slot == NULL ||
		__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)) {
		event_unlock();
		return (-POSIX_EBADF);
	}
	socket_update = 0;
	shared_flags = slot->flags;
	if (slot->entity != 0) {
		(void)entity_io_i32(slot->entity, ENTITY_IO_I32_FLAGS,
			&shared_flags);
	}
	switch (command) {
	case POSIX_F_GETFD:
		result = slot->cloexec ? POSIX_FD_CLOEXEC : 0;
		break;
	case POSIX_F_SETFD:
		slot->cloexec = (argument & POSIX_FD_CLOEXEC) != 0;
		result = 0;
		break;
	case POSIX_F_GETFL:
		result = shared_flags;
		break;
	case POSIX_F_SETFL:
		slot->flags =
			(shared_flags & ~(POSIX_O_NONBLOCK | POSIX_O_APPEND)) |
			(argument & (POSIX_O_NONBLOCK | POSIX_O_APPEND));
		if (slot->entity != 0) {
			(void)entity_io_set_i32(slot->entity,
				ENTITY_IO_I32_FLAGS, slot->flags);
		}
		result = 0;
		if (slot->vnode != NULL && slot->vnode->type == VSOCK) {
			result = posix_fd_pin(proc, fd, &snapshot);
			socket_update = result == 0;
		}
		break;
	default:
		result = -POSIX_EINVAL;
		break;
	}
	event_unlock();
	if (socket_update) {
		posix_socket_set_nonblock(snapshot.vnode,
			(snapshot.flags & POSIX_O_NONBLOCK) != 0);
		posix_fd_unpin(&snapshot);
	}
	return (result);
}

s64
posix_ioctl(u64 fd_u, u64 cmd_u, u64 arg_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	io_request_t request;
	posix_fd_t snapshot;
	s64 result;
	int error;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	(void)io_request_init(&request, IO_OP_QUERY, NULL, 0, 0, -1);
	error = io_request_begin(&request);
	if (error != 0) {
		return (posix_vfs_ret(error));
	}
	if (posix_fd_pin(process_current(), (int)fd_u, &snapshot) != 0) {
		io_request_end(&request);
		return (-POSIX_EBADF);
	}
	if (snapshot.vnode->type == VCHR &&
		strcmp(snapshot.vnode->name, "fb0") == 0) {
		result = vnode_ioctl(snapshot.vnode, cmd_u, (void *)arg_u);
	} else {
		switch (cmd_u) {
		case POSIX_TIOCGWINSZ:
		case POSIX_TIOCSWINSZ:
		case POSIX_TCGETS:
		case POSIX_TCSETS:
		case POSIX_TCSETSW:
		case POSIX_TCSETSF:
		case POSIX_TCFLSH:
		case POSIX_FIONREAD:
		case POSIX_TIOCGPGRP:
		case POSIX_TIOCSPGRP:
		case POSIX_TIOCGSID:
		case POSIX_TIOCSCTTY:
		case POSIX_TIOCNOTTY:
		case POSIX_TIOCGPTN:
		case POSIX_TIOCSPTLCK:
		case POSIX_TIOCGPTLCK:
			result = vnode_ioctl(snapshot.vnode, cmd_u,
				(void *)arg_u);
			break;
		default:
			result = -POSIX_ENOTTY;
			break;
		}
	}
	posix_fd_unpin(&snapshot);
	io_request_end(&request);
	return (result);
}

s64
posix_access(u64 path_u, u64 mode, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	char		*path;
	vnode_t		*vn;
	int			perm;
	int			ret;
	int			want;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	path = copy_user_string((const char *)path_u, 256);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	if (restrict_kusr_check(path)) {
		kmem_free(path);
		return (-POSIX_EACCES);
	}

	ret = vfs_resolve(path, &vn);
	if (ret != 0) {
		kmem_free(path);
		return (posix_vfs_ret(ret));
	}
	if (vn == NULL) {
		kmem_free(path);
		return (-POSIX_ENOENT);
	}

	want = (int)mode & 7;
	perm = posix_check_perm(vn, want);
	vnode_release(vn);
	kmem_free(path);
	return ((s64)perm);
}

s64
posix_creat(u64 path_u, u64 mode, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	return (posix_open(path_u,
		POSIX_O_WRONLY | POSIX_O_CREAT | POSIX_O_TRUNC, mode, a4, a5,
		a6, regs));
}

s64
posix_getdents64(u64 fd_u, u64 buf_u, u64 count, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	vfs_dirent_t	entries[POSIX_GETDENTS_BATCH];
	struct process	*proc;
	posix_dirent64_t	*de;
	posix_fd_t	*pfd;
	u8		*buf;
	u32		idx, batch_count, batch_index, consumed, want;
	u32		name_len;
	u64		pos;
	int		ret;
	u16		reclen;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	pfd = posix_get_fd(proc, (int)fd_u);
	if (!pfd) {
		return (-POSIX_EBADF);
	}

	if (!pfd->vnode || pfd->vnode->type != VDIR) {
		return (-POSIX_ENOTDIR);
	}

	if (!is_user_address((void *)buf_u, count)) {
		return (-POSIX_EFAULT);
	}
	if (!user_range_fault_in((void *)buf_u, count, 1)) {
		return (-POSIX_EFAULT);
	}

	buf = (u8 *)buf_u;
	pos = 0;
	idx = (u32)pfd->offset;

	while (pos + POSIX_DIRENT64_NAME_OFF + 1 <= count) {
		want = POSIX_GETDENTS_BATCH;
		batch_count = 0;
		ret = vnode_listdir(pfd->vnode, idx, entries, want,
			&batch_count);
		if (ret != 0) {
			return (posix_vfs_ret(ret));
		}
		if (batch_count == 0) {
			break;
		}
		if (batch_count > want) {
			batch_count = want;
		}

		consumed = 0;
		for (batch_index = 0; batch_index < batch_count;
			batch_index++) {
			name_len = strlen(entries[batch_index].name);
			reclen = (u16)((POSIX_DIRENT64_NAME_OFF + name_len + 1 +
					       7) &
				       ~7);

			if (pos + reclen > count) {
				break;
			}

			de = (posix_dirent64_t *)(buf + pos);
			de->d_ino = entries[batch_index].inode != 0 ?
			    entries[batch_index].inode : idx + consumed + 1;
			de->d_off = (s64)(idx + consumed + 1);
			de->d_reclen = reclen;
			de->d_type = posix_dtype_from_vtype(
				entries[batch_index].type);
			memcpy(de->d_name, entries[batch_index].name, name_len);
			de->d_name[name_len] = '\0';

			pos += reclen;
			consumed++;
		}

		idx += consumed;
		if (consumed < batch_count) {
			break;
		}
	}

	pfd->offset = (u64)idx;
	return ((s64)pos);
}

s64
posix_flock(u64 fd, u64 op, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	(void)fd;
	(void)op;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (0);
}
