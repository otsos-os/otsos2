/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s16 as 16 bit signed
$define %type s32 as 32 bit signed
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type char as 8 bit signed
$define %type posix_fd_t as struct with used, cloexec, flags, offset, vnode
$define %type posix_fd_info_t as copied descriptor identity and metadata
$define %type posix_session_t as POSIX session, group and controlling capability
$define %type posix_pollfd_t as struct with fd, events, revents
$define %type posix_fdset_t as bitset for select file descriptors
$define %type posix_sigaction_t as struct with handler, mask, flags, restorer
$define %type posix_siginfo_t as struct with Linux siginfo header
$define %type posix_stack_t as struct with signal stack metadata
$define %type posix_mcontext_t as struct with x86_64 signal registers
$define %type posix_ucontext_t as struct with Linux ucontext payload
$define %type posix_rt_sigframe_t as struct with siginfo and ucontext
$define %type posix_clone_args_t as Linux clone3 argument block
$define %type posix_stat_t as packed struct with POSIX stat fields
$define %type posix_statfs_t as Linux x86-64 filesystem statistics
$define %type posix_utsname_t as struct with uname fields
$define %type posix_termios_t as 36 byte Linux TCGETS and TCSETS payload
$define %type registers_t as struct with CPU register snapshot
$define %type vnode_t as struct with VFS vnode

$define %func posix_syscall_handler as procedure with args registers_t *regs
$define %func posix_init_process as procedure with args struct process *proc
$define %func posix_copy_fds as function with args struct process *dst, const
	struct process *src
$define %func posix_inherit_fds as function with args struct process *dst, const
	struct process *src
$define %func posix_cleanup_process as procedure with args struct process *proc
$define %func posix_fd_release as procedure with args struct process *proc,
	posix_fd_t *pfd
$define %func posix_stdio_assign as function with args struct process *proc
$define %func posix_alloc_fd as function with args struct process *proc
$define %func posix_get_fd as function with args struct process *proc, int fd
$define %func posix_signal_pending as function with args struct process *proc
$define %func posix_signal_deliver as procedure with args struct process *proc,
	registers_t *regs
$define %func posix_signal_default as function with args int sig
$define %func posix_time as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_gettimeofday as function with args u64 tv, u64 tz, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_clock_gettime as function with args u64 clock_id, u64 tp,
	u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_clock_nanosleep as function with args u64 clock_id, u64
	flags, u64 req, u64 rem, u64 a5, u64 a6, registers_t *regs
$define %func posix_times as function with args u64 buf, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_getrandom as function with args u64 buf, u64 buflen, u64
	flags, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_setpgid as function with args u64 pid_u, u64 pgid_u, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getpgrp as function with args u64 a1, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getsid as function with args u64 pid_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_setsid as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_getpgid as function with args u64 pid_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_socket as function with args u64 domain, u64 type, u64
	protocol, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_connect as function with args u64 sockfd, u64 addr, u64
	addrlen, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_accept as function with args u64 sockfd, u64 addr, u64
	addrlen, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_accept4 as function with args u64 sockfd, u64 addr, u64
	addrlen, u64 flags, u64 a5, u64 a6, registers_t *regs
$define %func posix_sendto as function with args u64 sockfd, u64 buf, u64 len,
	u64 flags, u64 dest_addr, u64 addrlen, registers_t *regs
$define %func posix_recvfrom as function with args u64 sockfd, u64 buf, u64 len,
	u64 flags, u64 src_addr, u64 addrlen, registers_t *regs
$define %func posix_sendmsg as function with args u64 sockfd, u64 msg, u64
	flags, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_recvmsg as function with args u64 sockfd, u64 msg, u64
	flags, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_shutdown as function with args u64 sockfd, u64 how, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_bind as function with args u64 sockfd, u64 addr, u64
	addrlen, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_listen as function with args u64 sockfd, u64 backlog, u64
	a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getsockname as function with args u64 sockfd, u64 addr, u64
	addrlen, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getpeername as function with args u64 sockfd, u64 addr, u64
	addrlen, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_socketpair as function with args u64 domain, u64 type, u64
	protocol, u64 sv, u64 a5, u64 a6, registers_t *regs
$define %func posix_setsockopt as function with args u64 sockfd, u64 level, u64
	optname, u64 optval, u64 optlen, u64 a6, registers_t *regs
$define %func posix_getsockopt as function with args u64 sockfd, u64 level, u64
	optname, u64 optval, u64 optlen, u64 a6, registers_t *regs
$define %func posix_file_install as function with args vnode_t *vn, int flags
$define %func posix_fd_retain as function with args posix_fd_t *fd
$define %func posix_fd_pin_locked as function with args struct process *, int,
	posix_fd_t *
$define %func posix_fd_pin as function with args struct process *proc, int fd,
	posix_fd_t *snapshot
$define %func posix_fd_unpin as procedure with args posix_fd_t *snapshot
$define %func posix_fd_list as function with args struct process *, u32,
	posix_fd_info_t *, u32, u32 *
$define %func posix_fd_snapshot as function with args struct process *, int,
	u64, posix_fd_info_t *, char *, size_t
$define %func posix_fd_publish as function with args struct process *proc,
	posix_fd_t *prepared, int count, int *indices
$define %func posix_fd_replace as function with args struct process *proc, int
	first, posix_fd_t *prepared, int count
$define %func posix_fd_duplicate as function with args struct process *proc, int
	source, int minimum, int target, int cloexec
$define %func posix_fd_close as function with args struct process *proc, int fd
$define %func posix_waitset as function with args posix_pollfd_t *fds, int nfds,
	s64 timeout_ms, u32 implicit_events
$define %func posix_errno_from_api as function with args int error

*/

/* !SPACE!

$space %export posix_syscall_handler
$space %export posix_init_process
$space %export posix_copy_fds
$space %export posix_inherit_fds
$space %export posix_cleanup_process
$space %export posix_fd_release
$space %export posix_stdio_assign
$space %export posix_alloc_fd
$space %export posix_get_fd
$space %export posix_signal_pending
$space %export posix_signal_deliver
$space %export posix_signal_default
$space %export posix_time
$space %export posix_gettimeofday
$space %export posix_clock_gettime
$space %export posix_clock_nanosleep
$space %export posix_times
$space %export posix_getrandom
$space %export posix_setpgid
$space %export posix_getpgrp
$space %export posix_getsid
$space %export posix_setsid
$space %export posix_getpgid
$space %export posix_socket
$space %export posix_connect
$space %export posix_accept
$space %export posix_accept4
$space %export posix_sendto
$space %export posix_recvfrom
$space %export posix_sendmsg
$space %export posix_recvmsg
$space %export posix_shutdown
$space %export posix_bind
$space %export posix_listen
$space %export posix_getsockname
$space %export posix_getpeername
$space %export posix_socketpair
$space %export posix_setsockopt
$space %export posix_getsockopt
$space %export posix_file_install
$space %export posix_fd_retain
$space %export posix_fd_pin, posix_fd_pin_locked
$space %export posix_fd_unpin
$space %export posix_fd_list, posix_fd_snapshot
$space %export posix_fd_publish
$space %export posix_fd_replace
$space %export posix_fd_duplicate
$space %export posix_fd_close
$space %export posix_waitset
$space %export posix_errno_from_api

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

#ifndef POSIX_H
#define POSIX_H

#include <kernel/interrupts/trap.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/thread.h>
#include <kernel/time.h>
#include <mlibc/mlibc.h>

#define POSIX_EMUL_PATH "/compat/linux"

#define POSIX_ENXIO		6
#define POSIX_ENOEXEC		8
#define POSIX_E2BIG		7
#define POSIX_EBADF		9
#define POSIX_ECHILD		10
#define POSIX_EAGAIN		11
#define POSIX_ENOMEM		12
#define POSIX_EACCES		13
#define POSIX_EFAULT		14
#define POSIX_EBUSY		16
#define POSIX_EEXIST		17
#define POSIX_EXDEV		18
#define POSIX_ENODEV		19
#define POSIX_ENOTDIR		20
#define POSIX_EISDIR		21
#define POSIX_EINVAL		22
#define POSIX_EMFILE		24
#define POSIX_ENOTTY		25
#define POSIX_EFBIG		27
#define POSIX_ENOSPC		28
#define POSIX_ESPIPE		29
#define POSIX_EROFS		30
#define POSIX_EPIPE		32
#define POSIX_ENOSYS		38
#define POSIX_ENOTEMPTY		39
#define POSIX_ELOOP		40
#define POSIX_ENAMETOOLONG	36
#define POSIX_ERANGE		34
#define POSIX_EOVERFLOW		75
#define POSIX_ESRCH		3
#define POSIX_EINTR		4
#define POSIX_EIO		5
#define POSIX_EPERM		1
#define POSIX_ENOENT		2
#define POSIX_ENOTSOCK		88
#define POSIX_EDESTADDRREQ	89
#define POSIX_EMSGSIZE		90
#define POSIX_EPROTOTYPE	91
#define POSIX_EOPNOTSUPP	95
#define POSIX_EAFNOSUPPORT	97
#define POSIX_EADDRINUSE	98
#define POSIX_ENOBUFS		105
#define POSIX_EISCONN		106
#define POSIX_ENOTCONN		107
#define POSIX_ESHUTDOWN		108
#define POSIX_ECONNREFUSED	111
#define POSIX_ENOTSOCK		88
#define POSIX_EDESTADDRREQ	89
#define POSIX_EMSGSIZE		90
#define POSIX_EPROTOTYPE	91
#define POSIX_ENOPROTOOPT	92
#define POSIX_EPROTONOSUPPORT	93
#define POSIX_ESOCKTNOSUPPORT	94
#define POSIX_EOPNOTSUPP	95
#define POSIX_EPFNOSUPPORT	96
#define POSIX_EAFNOSUPPORT	97
#define POSIX_EADDRINUSE	98
#define POSIX_EADDRNOTAVAIL	99
#define POSIX_ENETDOWN		100
#define POSIX_ENETUNREACH	101
#define POSIX_ENETRESET		102
#define POSIX_ECONNABORTED	103
#define POSIX_ECONNRESET	104
#define POSIX_ENOBUFS		105
#define POSIX_EISCONN		106
#define POSIX_ENOTCONN		107
#define POSIX_ESHUTDOWN		108
#define POSIX_ETOOMANYREFS	109
#define POSIX_ETIMEDOUT		110
#define POSIX_ECONNREFUSED	111
#define POSIX_EHOSTDOWN		112
#define POSIX_EHOSTUNREACH	113
#define POSIX_EALREADY		114
#define POSIX_EINPROGRESS	115
#define POSIX_ESTALE		116

#define POSIX_IPC_PRIVATE	0
#define POSIX_IPC_RMID		0
#define POSIX_IPC_SET		1
#define POSIX_IPC_STAT		2
#define POSIX_IPC_CREAT	01000
#define POSIX_IPC_EXCL		02000

#define MAX_POSIX_FDS		256
/* Personality metadata in the existing open-file entity data columns. */
#define POSIX_FILE_FDS		3
#define POSIX_FILE_INTERESTS	4
#define POSIX_FDSET_WORDS	(MAX_POSIX_FDS / 64)
#define MAX_POSIX_SIGS		64
#define POSIX_SIG_BLOCK		0
#define POSIX_SIG_UNBLOCK	1
#define POSIX_SIG_SETMASK	2

#define POSIX_O_RDONLY		0
#define POSIX_O_WRONLY		1
#define POSIX_O_RDWR		2
#define POSIX_O_CREAT		0100
#define POSIX_O_EXCL		0200
#define POSIX_O_TRUNC		01000
#define POSIX_O_APPEND		02000
#define POSIX_O_NONBLOCK	04000
#define POSIX_O_CLOEXEC		02000000
#define POSIX_O_DIRECTORY	0200000
#define POSIX_O_NOFOLLOW	0400000
#define POSIX_O_LARGEFILE	0100000

#define POSIX_AT_FDCWD		(-100)
#define POSIX_AT_SYMLINK_NOFOLLOW	0x100
#define POSIX_AT_NO_AUTOMOUNT	0x800
#define POSIX_AT_EMPTY_PATH	0x1000

#define POSIX_SEEK_SET		0
#define POSIX_SEEK_CUR		1
#define POSIX_SEEK_END		2

#define POSIX_F_DUPFD		0
#define POSIX_F_DUPFD_CLOEXEC	1030
#define POSIX_F_GETFD		1
#define POSIX_F_SETFD		2
#define POSIX_F_GETFL		3
#define POSIX_F_SETFL		4
#define POSIX_FD_CLOEXEC	1

#define POSIX_SIG_DFL		0
#define POSIX_SIG_IGN		1

#define POSIX_SA_SIGINFO	0x00000004
#define POSIX_SA_RESTORER	0x04000000
#define POSIX_SA_ONSTACK	0x08000000
#define POSIX_SA_RESTART	0x10000000
#define POSIX_SA_NODEFER	0x40000000
#define POSIX_SA_RESETHAND	0x80000000

#define POSIX_POLLIN		0x0001
#define POSIX_POLLPRI		0x0002
#define POSIX_POLLOUT		0x0004
#define POSIX_POLLERR		0x0008
#define POSIX_POLLHUP		0x0010
#define POSIX_POLLNVAL		0x0020
#define POSIX_POLLRDNORM	0x0040
#define POSIX_POLLRDBAND	0x0080
#define POSIX_POLLWRNORM	0x0100
#define POSIX_POLLWRBAND	0x0200
#define POSIX_POLLRDHUP		0x2000
char *posix_copy_user_string(const char *user, int capacity);
int posix_check_perm(vnode_t *vn, int access);

#define POSIX_DT_UNKNOWN	0
#define POSIX_DT_FIFO		1
#define POSIX_DT_CHR		2
#define POSIX_DT_DIR		4
#define POSIX_DT_BLK		6
#define POSIX_DT_REG		8
#define POSIX_DT_LNK		10
#define POSIX_DT_SOCK		12

#define POSIX_DIRENT64_NAME_OFF	19

#define POSIX_TIOCGWINSZ	0x5413
#define POSIX_TIOCSWINSZ	0x5414
#define POSIX_TCGETS		0x5401

/* The Linux ioctl payload differs from libc's 60-byte struct termios. */
#define POSIX_TERMIOS_NCCS	19
typedef struct {
	u32	c_iflag;
	u32	c_oflag;
	u32	c_cflag;
	u32	c_lflag;
	u8	c_line;
	u8	c_cc[POSIX_TERMIOS_NCCS];
} posix_termios_t;

_Static_assert(sizeof(posix_termios_t) == 36,
	"Linux TCGETS/TCSETS payload must be 36 bytes");

#define POSIX_TCSETS		0x5402
#define POSIX_TCSETSW		0x5403
#define POSIX_TCSETSF		0x5404
#define POSIX_TCFLSH		0x540B
#define POSIX_TIOCGPGRP		0x540F
#define POSIX_TIOCSPGRP		0x5410
#define POSIX_TIOCGSID		0x5429
#define	POSIX_TIOCSCTTY		0x540E
#define	POSIX_TIOCGPTN		0x80045430
#define POSIX_TIOCSPTLCK 0x40045431U
#define POSIX_TIOCGPTLCK 0x80045439U
#define POSIX_TIOCNOTTY 0x5422U
#define	POSIX_FIONREAD		0x541B

#define POSIX_TCIFLUSH		0
#define POSIX_TCOFLUSH		1
#define POSIX_TCIOFLUSH		2

#define POSIX_MAP_READ		0x1
#define POSIX_MAP_WRITE		0x2
#define POSIX_MAP_EXEC		0x4

#define POSIX_MAP_PRIVATE	0x02
#define POSIX_MAP_SHARED	0x01
#define POSIX_MAP_FIXED		0x10
#define POSIX_MAP_ANON		0x20
#define POSIX_PROT_NONE		0
#define POSIX_PROT_READ		1
#define POSIX_PROT_WRITE	2
#define POSIX_PROT_EXEC		4
#define POSIX_SHM_RDONLY	010000
#define POSIX_SHM_RND		020000
#define POSIX_SHM_REMAP	040000
#define POSIX_SHM_EXEC		0100000

#define SYS_read		0
#define SYS_write		1
#define SYS_open		2
#define SYS_openat		257
#define SYS_newfstatat		262
#define SYS_readlinkat		267
#define SYS_close		3
#define SYS_stat		4
#define SYS_fstat		5
#define SYS_lstat		6
#define SYS_poll		7
#define SYS_lseek		8
#define SYS_mmap		9
#define SYS_readv		19
#define SYS_writev		20
#define SYS_select		23
#define SYS_mprotect		10
#define SYS_munmap		11
#define SYS_brk		12
#define SYS_rt_sigaction	13
#define SYS_rt_sigprocmask	14
#define SYS_rt_sigreturn	15
#define SYS_ioctl		16
#define SYS_pread64		17
#define SYS_pwrite64		18
#define SYS_access		21
#define SYS_pipe		22
#define SYS_mremap		25
#define SYS_shmget		29
#define SYS_shmat		30
#define SYS_shmctl		31
#define SYS_dup			32
#define SYS_dup2		33
#define SYS_nanosleep		35
#define SYS_getpid		39
#define SYS_socket		41
#define SYS_connect		42
#define SYS_accept		43
#define SYS_sendto		44
#define SYS_recvfrom		45
#define SYS_sendmsg		46
#define SYS_recvmsg		47
#define SYS_shutdown		48
#define SYS_bind		49
#define SYS_listen		50
#define SYS_getsockname		51
#define SYS_getpeername		52
#define SYS_socketpair		53
#define SYS_setsockopt		54
#define SYS_getsockopt		55
#define SYS_fork		57
#define SYS_execve		59
#define SYS_exit		60
#define SYS_wait4		61
#define SYS_kill		62
#define SYS_uname		63
#define SYS_shmdt		67
#define SYS_mount		165
#define SYS_umount2		166
#define SYS_time		201
#define SYS_gettimeofday	96
#define SYS_clock_gettime	228
#define SYS_clock_nanosleep	230
#define SYS_times		100
#define SYS_fcntl		72
#define SYS_flock		73
#define SYS_fsync		74
#define SYS_fdatasync		75
#define SYS_truncate		76
#define SYS_ftruncate		77
#define SYS_getcwd		79
#define SYS_chdir		80
#define SYS_rename		82
#define SYS_mkdir		83
#define SYS_rmdir		84
#define SYS_creat		85
#define SYS_link		86
#define SYS_symlink		88
#define SYS_unlink		87
#define SYS_readlink		89
#define SYS_statfs		137
#define SYS_fstatfs		138
#define SYS_chmod		90
#define SYS_fchmod		91
#define SYS_chown		92
#define SYS_getuid		102
#define SYS_setuid		105
#define SYS_getgid		104
#define SYS_setgid		106
#define SYS_geteuid		107
#define SYS_getegid		108
#define SYS_getppid		110
#define SYS_setpgid		109
#define SYS_getpgrp		111
#define SYS_setsid		112
#define SYS_getpgid		121
#define SYS_getsid		124
#define SYS_getdents64		217
#define SYS_set_tid_address	218
#define SYS_exit_group		231
#define SYS_dup3		292
#define SYS_pipe2		293
#define SYS_pselect6		270
#define SYS_epoll_create	213
#define SYS_epoll_wait		232
#define SYS_epoll_ctl		233
#define SYS_epoll_pwait		281
#define SYS_epoll_create1	291
#define SYS_epoll_pwait2	441

#define SYS_clone		56
#define SYS_clone3		435
#define SYS_gettid		186
#define SYS_futex		202
#define SYS_arch_prctl		158
#define SYS_getrandom		318

#define SYS_socket		41
#define SYS_connect		42
#define SYS_accept		43
#define SYS_sendto		44
#define SYS_recvfrom		45
#define SYS_sendmsg		46
#define SYS_recvmsg		47
#define SYS_shutdown		48
#define SYS_bind		49
#define SYS_listen		50
#define SYS_getsockname		51
#define SYS_getpeername		52
#define SYS_socketpair		53
#define SYS_setsockopt		54
#define SYS_getsockopt		55
#define SYS_accept4		288

#define POSIX_CLOCK_REALTIME	0
#define POSIX_CLOCK_MONOTONIC	1
#define POSIX_CLOCK_TIMER_ABSTIME	1

#define POSIX_MS_RDONLY		0x00000001ULL
#define POSIX_MS_NOSUID		0x00000002ULL
#define POSIX_MS_NODEV		0x00000004ULL
#define POSIX_MS_NOEXEC		0x00000008ULL
#define POSIX_MS_SYNCHRONOUS	0x00000010ULL
#define POSIX_MS_MANDLOCK	0x00000040ULL
#define POSIX_MS_DIRSYNC	0x00000080ULL
#define POSIX_MS_NOATIME	0x00000400ULL
#define POSIX_MS_NODIRATIME	0x00000800ULL
#define POSIX_MS_RELATIME	0x00200000ULL
#define POSIX_MS_KUSR_ONLY	0x100000000ULL

/* futex operations */
#define FUTEX_PRIVATE_FLAG	128
#define FUTEX_WAIT		0
#define FUTEX_WAKE		1
#define FUTEX_FD		2
#define FUTEX_REQUEUE		3
#define FUTEX_CMP_REQUEUE	4
#define FUTEX_WAKE_OP		5
#define FUTEX_LOCK_PI		6
#define FUTEX_UNLOCK_PI		7
#define FUTEX_TRYLOCK_PI	8
#define FUTEX_WAIT_BITSET	9
#define FUTEX_WAKE_BITSET	10

/* clone flags (Linux-compatible) */
#define POSIX_CLONE_VM		0x00000100
#define POSIX_CLONE_FS		0x00000200
#define POSIX_CLONE_FILES	0x00000400
#define POSIX_CLONE_SIGHAND	0x00000800
#define POSIX_CLONE_VFORK	0x00004000
#define POSIX_CLONE_THREAD	0x00010000
#define POSIX_CLONE_SYSVSEM	0x00040000
#define POSIX_CLONE_SETTLS	0x00080000
#define POSIX_CLONE_PARENT_SETTID	0x00100000
#define POSIX_CLONE_CHILD_CLEARTID	0x00200000
#define POSIX_CLONE_DETACHED		0x00400000
#define POSIX_CLONE_CHILD_SETTID	0x01000000
#define POSIX_CLONE_CLEAR_SIGHAND	0x100000000ULL

#define POSIX_CLONE_ARGS_MIN_SIZE	64
#define POSIX_CLONE_ARGS_SIZE		88

typedef struct {
	u64	flags;
	u64	pidfd;
	u64	child_tid;
	u64	parent_tid;
	u64	exit_signal;
	u64	stack;
	u64	stack_size;
	u64	tls;
	u64	set_tid;
	u64	set_tid_size;
	u64	cgroup;
} posix_clone_args_t;

_Static_assert(sizeof(posix_clone_args_t) == POSIX_CLONE_ARGS_SIZE,
	"Linux clone_args payload must be 88 bytes");

#define POSIX_AF_UNIX		1
#define POSIX_AF_INET		2

#define POSIX_SOCK_STREAM	1
#define POSIX_SOCK_DGRAM	2
#define POSIX_SOCK_SEQPACKET	5
#define POSIX_SOCK_RAW		3
#define POSIX_SOCK_RDM		4
#define POSIX_SOCK_NONBLOCK	0x800
#define POSIX_SOCK_CLOEXEC	0x20000

#define POSIX_SOL_SOCKET	1

#define POSIX_SO_TYPE		3
#define POSIX_SO_ERROR		4
#define POSIX_SO_NOSIGPIPE	0x8000

#define POSIX_SHUT_RD		0
#define POSIX_SHUT_WR		1
#define POSIX_SHUT_RDWR		2

#define POSIX_MSG_DONTWAIT	0x40
#define POSIX_MSG_NOSIGNAL	0x4000
#define POSIX_MSG_PEEK		0x2
#define POSIX_MSG_WAITALL	0x100
#define POSIX_MSG_OOB		0x1

#define POSIX_SOMAXCONN		128

#define POSIX_AF_UNIX_PATH_MAX	108

struct posix_sockaddr_un {
	u16	sun_family;
	char	sun_path[POSIX_AF_UNIX_PATH_MAX];
};

struct posix_iovec {
	void	*iov_base;
	size_t	iov_len;
};

struct process;

typedef struct posix_session {
	u64 controlling_con;
	u32 sid, pgid;
	int is_leader;
} posix_session_t;

typedef struct posix_fd {
	int		used;
	int		cloexec;
	int		flags;
	u64		offset;
	vnode_t		*vnode;
	u64		entity;
} posix_fd_t;

typedef struct posix_fd_info {
	u64	entity, position, inode;
	u32	mount_id;
	int	fd, flags, cloexec;
} posix_fd_info_t;

typedef struct posix_pollfd {
	int		fd;
	short		events;
	short		revents;
} posix_pollfd_t;

typedef struct {
	u64		bits[POSIX_FDSET_WORDS];
} posix_fdset_t;

typedef struct {
	u64		handler;
	u64		mask;
	u32		flags;
	u64		restorer;
} posix_sigaction_t;

typedef struct {
	int		signo;
	int		errno_;
	int		code;
	int		pad0;
	u64		fields[14];
} posix_siginfo_t;

typedef struct {
	u64		ss_sp;
	int		ss_flags;
	int		pad0;
	u64		ss_size;
} posix_stack_t;

typedef struct {
	u64		gregs[23];
	u64		fpregs;
	u64		reserved[8];
} posix_mcontext_t;

typedef struct {
	u64			flags;
	u64			link;
	posix_stack_t		stack;
	posix_mcontext_t	mcontext;
	u64			sigmask[16];
	u64			fpregs_mem[64];
} posix_ucontext_t;

typedef struct {
	posix_siginfo_t		info;
	posix_ucontext_t	uc;
} posix_rt_sigframe_t;

typedef struct {
	char		sysname[65];
	char		nodename[65];
	char		release[65];
	char		version[65];
	char		machine[65];
	char		domainname[65];
} posix_utsname_t;

typedef struct {
	u64		d_ino;
	s64		d_off;
	u16		d_reclen;
	u8		d_type;
	char		d_name[256];
} posix_dirent64_t;

typedef struct {
	u64		addr;
	u64		length;
	u64		prot;
	u64		flags;
	u64		fd;
	u64		offset;
} posix_mmap_args_t;

void
posix_syscall_handler(registers_t *regs);
void
posix_init_process(struct process *proc);
int
posix_copy_fds(struct process *dst, const struct process *src);
int
posix_inherit_fds(struct process *dst, const struct process *src);
void
posix_cleanup_process(struct process *proc);
void
posix_fd_release(struct process *proc, posix_fd_t *pfd);
int
posix_stdio_assign(struct process *proc);
int
posix_alloc_fd(struct process *proc);
posix_fd_t *
posix_get_fd(struct process *proc, int fd);

typedef struct posix_statfs {
	u64 type, bsize, blocks, bfree, bavail, files, ffree;
	s32 fsid[2];
	u64 namelen, frsize, flags, spare[4];
} posix_statfs_t;

_Static_assert(sizeof(posix_statfs_t) == 120, "Linux x86-64 statfs ABI size");
#define SIG_DFL_IGNORE		0
#define SIG_DFL_TERMINATE	1
#define SIG_DFL_STOP		2

int
posix_signal_pending(struct process *proc);
void
posix_signal_deliver(struct process *proc, registers_t *regs);
int
posix_signal_default(int sig);

s64
posix_time(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs);
s64
posix_gettimeofday(u64 tv, u64 tz, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_clock_gettime(u64 clock_id, u64 tp, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_clock_nanosleep(u64 clock_id, u64 flags, u64 req, u64 rem, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_times(u64 buf, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs);

s64
posix_getrandom(u64 buf, u64 buflen, u64 flags, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_setpgid(u64 pid_u, u64 pgid_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_getpgrp(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_getsid(u64 pid_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_setsid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs);
s64
posix_getpgid(u64 pid_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);

/* Socket syscall declarations */
s64
posix_socket(u64 domain, u64 type, u64 protocol, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_connect(u64 sockfd, u64 addr, u64 addrlen, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_accept(u64 sockfd, u64 addr, u64 addrlen, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_accept4(u64 sockfd, u64 addr, u64 addrlen, u64 flags, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_sendto(u64 sockfd, u64 buf, u64 len, u64 flags, u64 dest_addr,
	u64 addrlen, registers_t *regs);
s64
posix_recvfrom(u64 sockfd, u64 buf, u64 len, u64 flags, u64 src_addr,
	u64 addrlen, registers_t *regs);
s64
posix_sendmsg(u64 sockfd, u64 msg, u64 flags, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_recvmsg(u64 sockfd, u64 msg, u64 flags, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_shutdown(u64 sockfd, u64 how, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_bind(u64 sockfd, u64 addr, u64 addrlen, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_listen(u64 sockfd, u64 backlog, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_getsockname(u64 sockfd, u64 addr, u64 addrlen, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_getpeername(u64 sockfd, u64 addr, u64 addrlen, u64 a4, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_socketpair(u64 domain, u64 type, u64 protocol, u64 sv, u64 a5, u64 a6,
	registers_t *regs);
s64
posix_setsockopt(u64 sockfd, u64 level, u64 optname, u64 optval, u64 optlen,
	u64 a6, registers_t *regs);
s64
posix_getsockopt(u64 sockfd, u64 level, u64 optname, u64 optval, u64 optlen,
	u64 a6, registers_t *regs);

u64
posix_file_install(vnode_t *vn, int flags);
int
posix_fd_retain(posix_fd_t *fd);
/* Caller owns event_lock. */
int
posix_fd_pin_locked(struct process *proc, int fd, posix_fd_t *snapshot);
int
posix_fd_pin(struct process *proc, int fd, posix_fd_t *snapshot);
void
posix_fd_unpin(posix_fd_t *snapshot);
/* Metadata APIs return API_ERR_*; NULL outputs permit identity validation. */
int
posix_fd_list(struct process *proc, u32 start, posix_fd_info_t *entries,
    u32 maximum, u32 *count);
int
posix_fd_snapshot(struct process *proc, int fd, u64 identity,
    posix_fd_info_t *info, char *target, size_t target_size);
/* Publication consumes prepared ownership only on success. */
int
posix_fd_publish(struct process *proc, posix_fd_t *prepared, int count,
	int *indices);
int
posix_fd_replace(struct process *proc, int first, posix_fd_t *prepared,
	int count);
int
posix_fd_duplicate(struct process *proc, int source, int minimum, int target,
	int cloexec);
int
posix_fd_close(struct process *proc, int fd);
s64
posix_waitset(posix_pollfd_t *fds, int nfds, s64 timeout_ms,
	u32 implicit_events);

s64
posix_errno_from_api(int error);

#endif
