/* !DEFINES!

$define %type procfs_key_t as process, thread and descriptor node identity
$define %type procfs_buffer_t as owned expandable byte snapshot
$define %type procfs_dir_snapshot_t as owned directory enumeration snapshot
$define %type procfs_open_t as vnode context with immutable read snapshots
$define %type procfs_definition_t as procedural namespace operation descriptor
$define %type procfs_cpu_flag_t as CPUID field, mask and Linux flag name
$define %type procfs_mount_flag_t as VFS policy bit and mount option name
$define %type procfs_show_t as process or system snapshot producer
$define %type procfs_link_t as symbolic target producer

$define %func procfs_reserve as function with args buffer, additional bytes
$define %func procfs_append as function with args buffer, bytes, length
$define %func procfs_format as function with args buffer, format, ...
$define %func procfs_escape as function with args buffer, text, escape spaces
$define %func procfs_octal as function with args buffer, value
$define %func procfs_mask as function with args buffer, value
$define %func procfs_definition as function with args node kind
$define %func procfs_inode as function with args node key
$define %func procfs_number as function with args text, maximum, output
$define %func procfs_access as function with args definition, process snapshot
$define %func procfs_fd_snapshot as function with args key, info, target, size
$define %func procfs_validate as function with args key, process snapshot
$define %func procfs_cached_access as function with args open context
$define %func procfs_show_status as function with args key, process, buffer
$define %func procfs_show_comm as function with args key, process, buffer
$define %func procfs_show_cmdline as function with args key, process, buffer
$define %func procfs_show_fdinfo as function with args key, process, buffer
$define %func procfs_show_version as function with args key, process, buffer
$define %func procfs_show_meminfo as function with args key, process, buffer
$define %func procfs_show_cpuinfo as function with args key, process, buffer
$define %func procfs_show_mounts as function with args key, process, buffer
$define %func procfs_show_filesystems as function with args key, process, buffer
$define %func procfs_show_uptime as function with args key, process, buffer
$define %func procfs_link_self as function with args key, buffer
$define %func procfs_link_thread_self as function with args key, buffer
$define %func procfs_link_exe as function with args key, buffer
$define %func procfs_link_cwd as function with args key, buffer
$define %func procfs_link_root as function with args key, buffer
$define %func procfs_link_fd as function with args key, buffer
$define %func procfs_parent_key as procedure with args key, parent
$define %func procfs_parent_inode as function with args vnode, output
$define %func procfs_directory_add as function with args directory, name, key
$define %func procfs_directory_sort as procedure with args directory, start
$define %func procfs_directory_build as function with args vnode, process
$define %func procfs_lookup as function with args relative path, vnode output
$define %func procfs_read as function with args vnode, buffer, count, offset
$define %func procfs_stat as function with args vnode, stat
$define %func procfs_listdir as function with args vnode, start, entries,
	maximum, count
$define %func procfs_readlink as function with args vnode, buffer, size
$define %func procfs_poll as function with args vnode, watch
$define %func procfs_release as procedure with args vnode
$define %func procfs_fsinfo as function with args filesystem metadata
$define %func procfs_deny_path as function with args path
$define %func procfs_deny_pair as function with args first path, second path
$define %func procfs_deny_truncate as function with args path, length
$define %func procfs_deny_write as function with args path, bytes, length
$define %func procfs_identify as procedure with args driver, parent
$define %func procfs_attach as function with args device

*/

/* !SPACE!

$space %internal procfs_reserve, procfs_append, procfs_format, procfs_escape
$space %internal procfs_octal, procfs_mask, procfs_definition, procfs_inode
$space %internal procfs_number, procfs_access, procfs_fd_snapshot
$space %internal procfs_validate, procfs_cached_access
$space %internal procfs_show_status, procfs_show_comm, procfs_show_cmdline
$space %internal procfs_show_fdinfo, procfs_show_version, procfs_show_meminfo
$space %internal procfs_show_cpuinfo, procfs_show_mounts
$space %internal procfs_show_filesystems, procfs_show_uptime
$space %internal procfs_link_self, procfs_link_thread_self, procfs_link_exe
$space %internal procfs_link_cwd, procfs_link_root, procfs_link_fd
$space %internal procfs_parent_key, procfs_parent_inode
$space %internal procfs_directory_add, procfs_directory_sort
$space %internal procfs_directory_build, procfs_lookup, procfs_read
$space %internal procfs_stat, procfs_listdir, procfs_readlink, procfs_poll
$space %internal procfs_release, procfs_fsinfo, procfs_deny_path
$space %internal procfs_deny_pair, procfs_deny_truncate, procfs_deny_write
$space %internal procfs_identify, procfs_attach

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

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/api/posix/posix.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/process.h>
#include <kernel/scheduler.h>
#include <kernel/smp/pcpu.h>
#include <kernel/smp/smp.h>
#include <kernel/thread.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>
#include <mm/vm/vm_page.h>
#include <mm/vm/vm_phys.h>

#define PROCFS_MAGIC		0x9fa0ULL
#define PROCFS_PAGE_SIZE		4096U
#define PROCFS_COUNT(a)		(sizeof(a) / sizeof((a)[0]))
#define PROCFS_PARENT(k)		(1U << (k))
#define PROCFS_PROCESS_FILES	(PROCFS_PARENT(PROCFS_PROCESS) | \
				    PROCFS_PARENT(PROCFS_THREAD))

enum procfs_kind {
	PROCFS_ROOT = 1,
	PROCFS_PROCESS,
	PROCFS_TASKS,
	PROCFS_THREAD,
	PROCFS_FDS,
	PROCFS_FDINFO_DIR,
	PROCFS_SELF,
	PROCFS_THREAD_SELF,
	PROCFS_STATUS,
	PROCFS_COMM,
	PROCFS_CMDLINE,
	PROCFS_EXE,
	PROCFS_CWD,
	PROCFS_ROOT_LINK,
	PROCFS_FD_LINK,
	PROCFS_FDINFO,
	PROCFS_VERSION,
	PROCFS_MEMINFO,
	PROCFS_CPUINFO,
	PROCFS_MOUNTS,
	PROCFS_FILESYSTEMS,
	PROCFS_UPTIME
};

typedef struct procfs_key {
	entity_id_t	process_entity, thread_entity, fd_entity;
	u32		pid, tid, fd, kind;
} procfs_key_t;

typedef struct procfs_buffer {
	char	*data;
	size_t	length, capacity;
	int	error;
} procfs_buffer_t;

typedef struct procfs_dir_snapshot {
	vfs_dirent_t	*entries;
	u32		count, capacity;
	int		ready;
} procfs_dir_snapshot_t;

typedef struct procfs_open {
	process_snapshot_t	owner;
	procfs_key_t		key;
	procfs_buffer_t		text;
	procfs_dir_snapshot_t	directory;
	int			text_ready;
} procfs_open_t;

typedef int procfs_show_t(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
typedef int procfs_link_t(const procfs_key_t *, procfs_buffer_t *);

typedef struct procfs_definition {
	const char	*name;
	procfs_show_t	*show;
	procfs_link_t	*link;
	u32		parents, kind, mode;
	int		type, restricted;
} procfs_definition_t;

typedef struct procfs_cpu_flag {
	const char	*name;
	u32		offset, mask;
} procfs_cpu_flag_t;

typedef struct procfs_mount_flag {
	const char	*name;
	u64		mask;
} procfs_mount_flag_t;

static int
procfs_show_status(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_comm(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_cmdline(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_fdinfo(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_version(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_meminfo(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_cpuinfo(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_mounts(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_filesystems(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_show_uptime(const procfs_key_t *,
	const process_snapshot_t *, procfs_buffer_t *);
static int
procfs_link_self(const procfs_key_t *, procfs_buffer_t *);
static int
procfs_link_thread_self(const procfs_key_t *, procfs_buffer_t *);
static int
procfs_link_exe(const procfs_key_t *, procfs_buffer_t *);
static int
procfs_link_cwd(const procfs_key_t *, procfs_buffer_t *);
static int
procfs_link_root(const procfs_key_t *, procfs_buffer_t *);
static int
procfs_link_fd(const procfs_key_t *, procfs_buffer_t *);
static int
procfs_read(vnode_t *, void *, u64, u64);
static int
procfs_stat(vnode_t *, posix_stat_t *);
static int
procfs_listdir(vnode_t *, u32, vfs_dirent_t *, u32, u32 *);
static int
procfs_readlink(vnode_t *, char *, size_t);
static u32
procfs_poll(vnode_t *, event_watch_t *);
static void
procfs_release(vnode_t *);

#define NODE(n, p, k, t, m, r, s, l) \
	{ n, s, l, p, k, m, t, r }
static const procfs_definition_t procfs_definitions[] = {
	NODE(NULL, 0, PROCFS_ROOT, VDIR, 0555, 0, NULL, NULL),
	NODE(NULL, PROCFS_PARENT(PROCFS_ROOT), PROCFS_PROCESS, VDIR,
	    0555, 0, NULL, NULL),
	NODE(NULL, PROCFS_PARENT(PROCFS_TASKS), PROCFS_THREAD, VDIR,
	    0555, 0, NULL, NULL),
	NODE(NULL, PROCFS_PARENT(PROCFS_FDS), PROCFS_FD_LINK, VLNK,
	    0777, 1, NULL, procfs_link_fd),
	NODE(NULL, PROCFS_PARENT(PROCFS_FDINFO_DIR), PROCFS_FDINFO, VREG,
	    0400, 1, procfs_show_fdinfo, NULL),
	NODE("self", PROCFS_PARENT(PROCFS_ROOT), PROCFS_SELF, VLNK,
	    0777, 0, NULL, procfs_link_self),
	NODE("thread-self", PROCFS_PARENT(PROCFS_ROOT), PROCFS_THREAD_SELF,
	    VLNK, 0777, 0, NULL, procfs_link_thread_self),
	NODE("version", PROCFS_PARENT(PROCFS_ROOT), PROCFS_VERSION, VREG,
	    0444, 0, procfs_show_version, NULL),
	NODE("meminfo", PROCFS_PARENT(PROCFS_ROOT), PROCFS_MEMINFO, VREG,
	    0444, 0, procfs_show_meminfo, NULL),
	NODE("cpuinfo", PROCFS_PARENT(PROCFS_ROOT), PROCFS_CPUINFO, VREG,
	    0444, 0, procfs_show_cpuinfo, NULL),
	NODE("mounts", PROCFS_PARENT(PROCFS_ROOT), PROCFS_MOUNTS, VREG,
	    0444, 0, procfs_show_mounts, NULL),
	NODE("filesystems", PROCFS_PARENT(PROCFS_ROOT), PROCFS_FILESYSTEMS,
	    VREG, 0444, 0, procfs_show_filesystems, NULL),
	NODE("uptime", PROCFS_PARENT(PROCFS_ROOT), PROCFS_UPTIME, VREG,
	    0444, 0, procfs_show_uptime, NULL),
	NODE("status", PROCFS_PROCESS_FILES, PROCFS_STATUS, VREG,
	    0444, 0, procfs_show_status, NULL),
	NODE("comm", PROCFS_PROCESS_FILES, PROCFS_COMM, VREG,
	    0444, 0, procfs_show_comm, NULL),
	NODE("cmdline", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_CMDLINE, VREG,
	    0400, 1, procfs_show_cmdline, NULL),
	NODE("exe", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_EXE, VLNK,
	    0777, 1, NULL, procfs_link_exe),
	NODE("cwd", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_CWD, VLNK,
	    0777, 1, NULL, procfs_link_cwd),
	NODE("root", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_ROOT_LINK, VLNK,
	    0777, 1, NULL, procfs_link_root),
	NODE("fd", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_FDS, VDIR,
	    0500, 1, NULL, NULL),
	NODE("fdinfo", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_FDINFO_DIR, VDIR,
	    0500, 1, NULL, NULL),
	NODE("task", PROCFS_PARENT(PROCFS_PROCESS), PROCFS_TASKS, VDIR,
	    0555, 0, NULL, NULL)
};
#undef NODE

_Static_assert(MAX_PROCESSES <= 256 && MAX_THREADS <= 256 &&
	MAX_POSIX_FDS <= 256, "procfs inode identity fields need wider slots");
_Static_assert(PROCFS_UPTIME < 32, "procfs parent masks need widening");

static const char procfs_hex_digits[] = "0123456789abcdef";

static const procfs_definition_t *
procfs_definition(u32 kind)
{
	u32	index;

	for (index = 0; index < PROCFS_COUNT(procfs_definitions); index++) {
		if (procfs_definitions[index].kind == kind) {
			return (&procfs_definitions[index]);
		}
	}
	return (NULL);
}

static u64
procfs_inode(const procfs_key_t *key)
{
	u64	process, thread;

	process = ((u64)entity_id_generation(key->process_entity) << 8) |
	    entity_id_index(key->process_entity);
	thread = ((u64)entity_id_generation(key->thread_entity) << 8) |
	    entity_id_index(key->thread_entity);
	return ((process << 40) | (thread << 16) | ((u64)key->fd << 8) |
	    key->kind);
}

static int
procfs_reserve(procfs_buffer_t *buffer, size_t additional)
{
	char	*data;
	size_t	required, capacity;

	if (buffer->error != 0) {
		return (buffer->error);
	}
	if (__builtin_add_overflow(buffer->length, additional, &required)) {
		buffer->error = -API_ERR_FILE_TOO_BIG;
		return (buffer->error);
	}
	if (required <= buffer->capacity) {
		return (0);
	}
	capacity = buffer->capacity != 0 ? buffer->capacity : 512;
	while (capacity < required) {
		if (__builtin_mul_overflow(capacity, (size_t)2, &capacity)) {
			capacity = required;
			break;
		}
	}
	data = kmem_alloc(capacity);
	if (data == NULL) {
		buffer->error = -API_ERR_NO_MEMORY;
		return (buffer->error);
	}
	if (buffer->length != 0) {
		memcpy(data, buffer->data, buffer->length);
	}
	kmem_free(buffer->data);
	buffer->data = data;
	buffer->capacity = capacity;
	return (0);
}

static int
procfs_append(procfs_buffer_t *buffer, const void *data, size_t length)
{
	size_t	additional;

	if (length == 0 || buffer->error != 0) {
		return (buffer->error);
	}
	if (__builtin_add_overflow(length, (size_t)1, &additional)) {
		buffer->error = -API_ERR_FILE_TOO_BIG;
		return (buffer->error);
	}
	if (procfs_reserve(buffer, additional) != 0) {
		return (buffer->error);
	}
	memcpy(buffer->data + buffer->length, data, length);
	buffer->length += length;
	buffer->data[buffer->length] = '\0';
	return (0);
}

static int
procfs_format(procfs_buffer_t *buffer, const char *format, ...)
{
	__builtin_va_list	args;
	size_t			available;
	int			length;

	if (procfs_reserve(buffer, 128) != 0) {
		return (buffer->error);
	}
	available = buffer->capacity - buffer->length;
	__builtin_va_start(args, format);
	length = vsnprintf(buffer->data + buffer->length, available,
	    format, args);
	__builtin_va_end(args);
	if (length < 0) {
		buffer->error = -API_ERR_IO;
		return (buffer->error);
	}
	if ((size_t)length >= available) {
		if (procfs_reserve(buffer, (size_t)length + 1) != 0) {
			return (buffer->error);
		}
		available = buffer->capacity - buffer->length;
		__builtin_va_start(args, format);
		length = vsnprintf(buffer->data + buffer->length, available,
		    format, args);
		__builtin_va_end(args);
		if (length < 0 || (size_t)length >= available) {
			buffer->error = -API_ERR_IO;
			return (buffer->error);
		}
	}
	buffer->length += (size_t)length;
	return (0);
}

static int
procfs_escape(procfs_buffer_t *buffer, const char *text, int spaces)
{
	char	quoted[4];
	u8	ch;

	while (*text != '\0' && buffer->error == 0) {
		ch = (u8)*text++;
		if (ch == '\\' || ch < ' ' || (spaces && ch == ' ')) {
			quoted[0] = '\\';
			quoted[1] = '0' + ((ch >> 6) & 7);
			quoted[2] = '0' + ((ch >> 3) & 7);
			quoted[3] = '0' + (ch & 7);
			(void)procfs_append(buffer, quoted, sizeof(quoted));
		} else {
			(void)procfs_append(buffer, &ch, 1);
		}
	}
	return (buffer->error);
}

static int
procfs_octal(procfs_buffer_t *buffer, u32 value)
{
	char	digits[16];
	u32	count;

	count = 0;
	do {
		digits[count++] = '0' + (value & 7U);
		value >>= 3;
	} while (value != 0);
	(void)procfs_append(buffer, "0", 1);
	while (count != 0) {
		(void)procfs_append(buffer, &digits[--count], 1);
	}
	return (buffer->error);
}

static int
procfs_mask(procfs_buffer_t *buffer, u64 value)
{
	char	text[16];
	u32	index;

	for (index = 0; index < sizeof(text); index++) {
		text[index] =
		    procfs_hex_digits[(value >> ((15 - index) * 4)) & 15U];
	}
	return (procfs_append(buffer, text, sizeof(text)));
}

static int
procfs_number(const char *text, u32 maximum, u32 *out)
{
	u32	value, digit;

	if (*text == '\0') {
		return (-API_ERR_NOT_FOUND);
	}
	value = 0;
	while (*text != '\0') {
		if (*text < '0' || *text > '9') {
			return (-API_ERR_NOT_FOUND);
		}
		digit = (u32)(*text++ - '0');
		if (digit > maximum || value > (maximum - digit) / 10) {
			return (-API_ERR_NOT_FOUND);
		}
		value = value * 10 + digit;
	}
	*out = value;
	return (0);
}

static int
procfs_access(const procfs_definition_t *definition,
	const process_snapshot_t *process)
{
	process_t	*caller;

	if (!definition->restricted) {
		return (0);
	}
	caller = process_current();
	if (caller == NULL || proc_has_privilege(caller) ||
	    caller->euid == 0 || caller->entity == process->entity) {
		return (0);
	}
	return (caller->euid == process->uid &&
	    process->uid == process->euid && process->euid == process->suid ?
	    0 : -API_ERR_ACCESS);
}

static int
procfs_fd_snapshot(const procfs_key_t *key, posix_fd_info_t *info,
	char *target, size_t size)
{
	process_t	*process;
	int		ret;

	process = process_ref(key->pid);
	if (process == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	ret = -API_ERR_NOT_FOUND;
	if (process->entity == key->process_entity) {
		ret = posix_fd_snapshot(process, (int)key->fd, key->fd_entity,
		    info, target, size);
	}
	process_unref(process);
	return (ret);
}

static int
procfs_validate(const procfs_key_t *key, process_snapshot_t *process)
{
	thread_snapshot_t		thread;
	const procfs_definition_t	*definition;
	int				ret;

	memset(process, 0, sizeof(*process));
	definition = procfs_definition(key->kind);
	if (definition == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (key->pid == 0) {
		return (0);
	}
	ret = process_snapshot_get(key->pid, key->process_entity, process);
	if (ret != 0) {
		return (ret);
	}
	ret = procfs_access(definition, process);
	if (ret != 0) {
		return (ret);
	}
	if (key->kind == PROCFS_EXE && !process->has_executable) {
		return (-API_ERR_NOT_FOUND);
	}
	if (key->thread_entity != 0) {
		ret = thread_snapshot_get(key->process_entity, key->tid,
		    key->thread_entity, &thread);
		if (ret != 0) {
			return (ret);
		}
	}
	if (key->kind == PROCFS_FD_LINK || key->kind == PROCFS_FDINFO) {
		return (procfs_fd_snapshot(key, NULL, NULL, 0));
	}
	return (0);
}

static int
procfs_cached_access(procfs_open_t *open)
{
	return (procfs_access(procfs_definition(open->key.kind), &open->owner));
}

static int
procfs_show_status(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	thread_snapshot_t	thread;
	const char		*state;
	process_state_t		scheduling;
	u32			pid;
	int			ret;

	pid = process->pid;
	scheduling = process->state;
	if (key->thread_entity != 0) {
		ret = thread_snapshot_get(key->process_entity, key->tid,
		    key->thread_entity, &thread);
		if (ret != 0) {
			return (ret);
		}
		pid = thread.tid;
		scheduling = thread.state;
	}
	switch (scheduling) {
	case PROC_STATE_RUNNING:
	case PROC_STATE_RUNNABLE:
		state = "R (running)";
		break;
	case PROC_STATE_SLEEPING:
		state = "S (sleeping)";
		break;
	case PROC_STATE_TERMINATED:
		state = "Z (zombie)";
		break;
	default:
		state = "X (dead)";
		break;
	}
	(void)procfs_append(buffer, "Name:\t", 6);
	(void)procfs_escape(buffer, process->name, 0);
	(void)procfs_format(buffer, "\nState:\t%s\nTgid:\t%u\nPid:\t%u\n"
	    "PPid:\t%u\nUid:\t%u\t%u\t%u\t%u\nGid:\t%u\t%u\t%u\t%u\n"
	    "FDSize:\t%u\nThreads:\t%u\nShdPnd:\t", state, process->pid, pid,
	    process->ppid, process->uid, process->euid, process->suid,
	    process->euid, process->gid, process->egid, process->sgid,
	    process->egid, MAX_POSIX_FDS, process->threads);
	(void)procfs_mask(buffer, process->sigpending);
	(void)procfs_append(buffer, "\nSigBlk:\t", 9);
	(void)procfs_mask(buffer, process->sigblocked);
	(void)procfs_append(buffer, "\nSigIgn:\t", 9);
	(void)procfs_mask(buffer, process->sigignored);
	(void)procfs_append(buffer, "\nSigCgt:\t", 9);
	(void)procfs_mask(buffer, process->sigcaught);
	(void)procfs_append(buffer, "\n", 1);
	return (buffer->error);
}

static int
procfs_show_comm(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	(void)key;
	(void)procfs_append(buffer, process->name, strlen(process->name));
	(void)procfs_append(buffer, "\n", 1);
	return (buffer->error);
}

static int
procfs_show_cmdline(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	process_image_t	*image;
	int		ret;

	if (process->resources_closing ||
	    (process->exit_flags & PROC_EXIT_EXITED) != 0) {
		return (0);
	}
	ret = process_image_get(key->pid, key->process_entity, &image);
	if (ret != 0) {
		return (ret);
	}
	if (image != NULL) {
		ret = procfs_append(buffer, image->arguments,
		    image->argument_length);
		process_image_release(image);
	}
	return (ret);
}

static int
procfs_show_fdinfo(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	posix_fd_info_t	info;
	u32		flags;
	int		ret;

	(void)process;
	ret = procfs_fd_snapshot(key, &info, NULL, 0);
	if (ret != 0) {
		return (ret);
	}
	flags = (u32)info.flags;
	if (info.cloexec) {
		flags |= POSIX_O_CLOEXEC;
	}
	(void)procfs_format(buffer, "pos:\t%llu\nflags:\t", info.position);
	(void)procfs_octal(buffer, flags);
	(void)procfs_format(buffer, "\nmnt_id:\t%u\nino:\t%llu\n",
	    info.mount_id, info.inode);
	return (buffer->error);
}

static int
procfs_show_version(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	struct api_sysinfo	info;

	(void)key;
	(void)process;
	api_info_fill(&info);
	return (procfs_format(buffer, "%s version %s (%s)\n", info.sysname,
	    info.release, info.version));
}

static int
procfs_show_uptime(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	scheduler_time_snapshot_t	info;
	u32				uptime_fraction, idle_fraction;

	(void)key;
	(void)process;
	scheduler_time_snapshot(&info);
	uptime_fraction = (u32)(bintime_frac_to_nsec(info.uptime.frac) /
	    10000000ULL);
	idle_fraction = (u32)(bintime_frac_to_nsec(info.idle.frac) /
	    10000000ULL);
	return (procfs_format(buffer, "%llu.%02u %llu.%02u\n",
	    info.uptime.sec, uptime_fraction, info.idle.sec, idle_fraction));
}

static int
procfs_show_meminfo(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	vm_phys_stat_t	info;
	u64		active, inactive;

	(void)key;
	(void)process;
	vm_phys_stats(&info);
	vm_page_queue_counts(&active, &inactive, NULL, NULL);
	return (procfs_format(buffer, "MemTotal:       %llu kB\n"
	    "MemFree:        %llu kB\nActive:         %llu kB\n"
	    "Inactive:       %llu kB\nSwapTotal:      0 kB\n"
	    "SwapFree:       0 kB\n", info.page_total * 4,
	    info.page_free * 4, active * 4, inactive * 4));
}


#define CPU_FLAG(field, bit, text) \
	{ text, __builtin_offsetof(pcpu_cpuinfo_t, field), 1U << (bit) }
static const procfs_cpu_flag_t procfs_cpu_flags[] = {
	CPU_FLAG(leaf1_edx, 0, "fpu"),
	CPU_FLAG(leaf1_edx, 3, "pse"),
	CPU_FLAG(leaf1_edx, 4, "tsc"),
	CPU_FLAG(leaf1_edx, 5, "msr"),
	CPU_FLAG(leaf1_edx, 6, "pae"),
	CPU_FLAG(leaf1_edx, 8, "cx8"),
	CPU_FLAG(leaf1_edx, 9, "apic"),
	CPU_FLAG(leaf1_edx, 11, "sep"),
	CPU_FLAG(leaf1_edx, 12, "mtrr"),
	CPU_FLAG(leaf1_edx, 13, "pge"),
	CPU_FLAG(leaf1_edx, 15, "cmov"),
	CPU_FLAG(leaf1_edx, 16, "pat"),
	CPU_FLAG(leaf1_edx, 19, "clflush"),
	CPU_FLAG(leaf1_edx, 23, "mmx"),
	CPU_FLAG(leaf1_edx, 24, "fxsr"),
	CPU_FLAG(leaf1_edx, 25, "sse"),
	CPU_FLAG(leaf1_edx, 26, "sse2"),
	CPU_FLAG(leaf1_ecx, 0, "pni"),
	CPU_FLAG(leaf1_ecx, 1, "pclmulqdq"),
	CPU_FLAG(leaf1_ecx, 9, "ssse3"),
	CPU_FLAG(leaf1_ecx, 13, "cx16"),
	CPU_FLAG(leaf1_ecx, 19, "sse4_1"),
	CPU_FLAG(leaf1_ecx, 20, "sse4_2"),
	CPU_FLAG(leaf1_ecx, 22, "movbe"),
	CPU_FLAG(leaf1_ecx, 23, "popcnt"),
	CPU_FLAG(leaf1_ecx, 25, "aes"),
	CPU_FLAG(leaf1_ecx, 30, "rdrand"),
	CPU_FLAG(leaf1_ecx, 31, "hypervisor"),
	CPU_FLAG(leaf7_ebx, 3, "bmi1"),
	CPU_FLAG(leaf7_ebx, 8, "bmi2"),
	CPU_FLAG(leaf7_ebx, 9, "erms"),
	CPU_FLAG(leaf7_ebx, 18, "rdseed"),
	CPU_FLAG(leaf7_ebx, 19, "adx"),
	CPU_FLAG(leaf7_ecx, 22, "rdpid"),
	CPU_FLAG(ext1_edx, 11, "syscall"),
	CPU_FLAG(ext1_edx, 20, "nx"),
	CPU_FLAG(ext1_edx, 27, "rdtscp"),
	CPU_FLAG(ext1_edx, 29, "lm"),
	CPU_FLAG(ext1_ecx, 0, "lahf_lm"),
	CPU_FLAG(ext1_ecx, 5, "abm")
};
#undef CPU_FLAG

static int
procfs_show_cpuinfo(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	pcpu_cpuinfo_t			info;
	const procfs_cpu_flag_t		*flag;
	const char			*brand;
	const u32			*word;
	u32				cpu, index;

	(void)key;
	(void)process;
	for (cpu = 0; cpu < SMP_MAX_CPUS && buffer->error == 0; cpu++) {
		if ((cpu != 0 && (!smp_cpu_map[cpu].present ||
		    !smp_cpu_map[cpu].online)) ||
		    pcpu_cpuinfo_get(cpu, &info) != 0) {
			continue;
		}
		(void)procfs_format(buffer, "processor\t: %u\nvendor_id\t: %s\n"
		    "cpu family\t: %u\nmodel\t\t: %u\nstepping\t: %u\n"
		    "apicid\t\t: %u\n", info.cpu_index, info.vendor, info.family,
		    info.model, info.stepping, info.lapic_id);
		brand = info.brand;
		while (*brand == ' ') {
			brand++;
		}
		if (*brand != '\0') {
			(void)procfs_format(buffer, "model name\t: %s\n", brand);
		}
		(void)procfs_append(buffer, "flags\t\t:", 8);
		for (index = 0; index < PROCFS_COUNT(procfs_cpu_flags); index++) {
			flag = &procfs_cpu_flags[index];
			word = (const u32 *)((const char *)&info + flag->offset);
			if ((*word & flag->mask) != 0) {
				(void)procfs_format(buffer, " %s", flag->name);
			}
		}
		(void)procfs_append(buffer, "\n\n", 2);
	}
	return (buffer->error);
}

static const procfs_mount_flag_t procfs_mount_flags[] = {
	{ "nosuid", VFS_MNT_NOSUID },
	{ "nodev", VFS_MNT_NODEV },
	{ "noexec", VFS_MNT_NOEXEC },
	{ "sync", VFS_MNT_SYNCHRONOUS },
	{ "mand", VFS_MNT_MANDLOCK },
	{ "dirsync", VFS_MNT_DIRSYNC },
	{ "noatime", VFS_MNT_NOATIME },
	{ "nodiratime", VFS_MNT_NODIRATIME },
	{ "relatime", VFS_MNT_RELATIME }
};

static int
procfs_show_mounts(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	vfs_mount_info_t	*entries, *mount;
	u32		start, count, index, flag;
	int		ret;

	(void)key;
	(void)process;
	entries = kmem_calloc(2, sizeof(*entries));
	if (entries == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	start = 0;
	ret = 0;
	while (buffer->error == 0) {
		ret = vfs_mount_list(start, entries, 2, &count);
		if (ret != 0 || count == 0) {
			break;
		}
		for (index = 0; index < count; index++) {
			mount = &entries[index];
			(void)procfs_append(buffer, "none ", 5);
			(void)procfs_escape(buffer, mount->path, 1);
			(void)procfs_append(buffer, " ", 1);
			(void)procfs_escape(buffer, mount->fstype, 1);
			(void)procfs_format(buffer, " %s",
			    (mount->flags & VFS_MNT_RDONLY) != 0 ? "ro" : "rw");
			for (flag = 0; flag < PROCFS_COUNT(procfs_mount_flags);
			    flag++) {
				if ((mount->flags &
				    procfs_mount_flags[flag].mask) != 0) {
					(void)procfs_format(buffer, ",%s",
					    procfs_mount_flags[flag].name);
				}
			}
			(void)procfs_append(buffer, " 0 0\n", 5);
		}
		start += count;
	}
	kmem_free(entries);
	return (ret != 0 ? ret : buffer->error);
}

static int
procfs_show_filesystems(const procfs_key_t *key,
	const process_snapshot_t *process, procfs_buffer_t *buffer)
{
	vfs_type_info_t	entries[8];
	u32		start, count, index;
	int		ret;

	(void)key;
	(void)process;
	start = 0;
	ret = 0;
	while (buffer->error == 0) {
		ret = vfs_type_list(start, entries, PROCFS_COUNT(entries), &count);
		if (ret != 0 || count == 0) {
			break;
		}
		for (index = 0; index < count; index++) {
			(void)procfs_format(buffer, "%s%s\n",
			    entries[index].requires_device ? "\t" : "nodev\t",
			    entries[index].name);
		}
		start += count;
	}
	return (ret != 0 ? ret : buffer->error);
}

static int
procfs_link_self(const procfs_key_t *key, procfs_buffer_t *buffer)
{
	process_t	*process;

	(void)key;
	process = process_current();
	return (process != NULL ? procfs_format(buffer, "%u", process->pid) :
	    -API_ERR_NOT_FOUND);
}

static int
procfs_link_thread_self(const procfs_key_t *key, procfs_buffer_t *buffer)
{
	process_t	*process;
	thread_t	*thread;

	(void)key;
	process = process_current();
	thread = thread_current();
	if (process == NULL || thread == NULL || thread->proc != process) {
		return (-API_ERR_NOT_FOUND);
	}
	return (procfs_format(buffer, "%u/task/%u", process->pid, thread->tid));
}

static int
procfs_link_exe(const procfs_key_t *key, procfs_buffer_t *buffer)
{
	process_image_t	*image;
	int		ret;

	ret = process_image_get(key->pid, key->process_entity, &image);
	if (ret != 0) {
		return (ret);
	}
	ret = -API_ERR_NOT_FOUND;
	if (image != NULL && image->executable != NULL &&
	    image->executable->path != NULL) {
		ret = procfs_append(buffer, image->executable->path,
		    strlen(image->executable->path));
	}
	process_image_release(image);
	return (ret);
}

static int
procfs_link_cwd(const procfs_key_t *key, procfs_buffer_t *buffer)
{
	char	*path;
	int	ret;

	(void)key;
	path = kmem_alloc(VFS_PATH_MAX);
	if (path == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	ret = vfs_getcwd(path, VFS_PATH_MAX);
	if (ret == 0) {
		ret = procfs_append(buffer, path, strlen(path));
	}
	kmem_free(path);
	return (ret);
}

static int
procfs_link_root(const procfs_key_t *key, procfs_buffer_t *buffer)
{
	(void)key;
	return (procfs_append(buffer, "/", 1));
}

static int
procfs_link_fd(const procfs_key_t *key, procfs_buffer_t *buffer)
{
	char	*target;
	int	ret;

	target = kmem_alloc(VFS_PATH_MAX);
	if (target == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	ret = procfs_fd_snapshot(key, NULL, target, VFS_PATH_MAX);
	if (ret == 0) {
		ret = procfs_append(buffer, target, strlen(target));
	}
	kmem_free(target);
	return (ret);
}

static void
procfs_parent_key(const procfs_key_t *key, procfs_key_t *parent)
{
	*parent = *key;
	if (key->kind == PROCFS_ROOT || key->kind == PROCFS_PROCESS) {
		memset(parent, 0, sizeof(*parent));
		parent->kind = PROCFS_ROOT;
	} else if (key->kind == PROCFS_THREAD) {
		parent->kind = PROCFS_TASKS;
		parent->tid = 0;
		parent->thread_entity = 0;
	} else {
		parent->kind = PROCFS_PROCESS;
	}
	parent->fd = 0;
	parent->fd_entity = 0;
}

static int
procfs_parent_inode(vnode_t *vn, u64 *inode)
{
	posix_stat_t	stat;
	vnode_t		*parent;
	char		*path;
	size_t		length;
	int		ret;

	*inode = 0;
	if (vn->path == NULL) {
		return (0);
	}
	length = strlen(vn->path);
	path = kmem_alloc(length + 1);
	if (path == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	memcpy(path, vn->path, length + 1);
	while (length > 1 && path[length - 1] == '/') {
		length--;
	}
	while (length > 1 && path[length - 1] != '/') {
		length--;
	}
	if (length > 1) {
		length--;
	}
	path[length] = '\0';
	parent = NULL;
	ret = vfs_resolve(path, &parent);
	if (ret == 0) {
		ret = vnode_stat(parent, &stat);
		if (ret == 0) {
			*inode = stat.st_ino;
		}
	}
	vnode_release(parent);
	kmem_free(path);
	return (ret == -API_ERR_NO_MEMORY ? ret : 0);
}

static int
procfs_directory_add(procfs_dir_snapshot_t *directory, const char *name,
	const procfs_key_t *key)
{
	const procfs_definition_t	*definition;
	vfs_dirent_t			*entry;
	size_t				length;

	length = strlen(name);
	definition = procfs_definition(key->kind);
	if (directory->count == directory->capacity || definition == NULL ||
	    length >= VFS_NAME_MAX) {
		return (-API_ERR_IO);
	}
	entry = &directory->entries[directory->count++];
	memset(entry, 0, sizeof(*entry));
	memcpy(entry->name, name, length + 1);
	entry->inode = procfs_inode(key);
	entry->type = definition->type;
	return (0);
}

static void
procfs_directory_sort(procfs_dir_snapshot_t *directory, u32 start)
{
	vfs_dirent_t	entry;
	vfs_dirent_t	*previous;
	size_t		length, previous_length;
	u32		index, position;

	for (index = start + 1; index < directory->count; index++) {
		entry = directory->entries[index];
		length = strlen(entry.name);
		position = index;
		while (position > start) {
			previous = &directory->entries[position - 1];
			previous_length = strlen(previous->name);
			if (previous_length < length ||
			    (previous_length == length &&
			    strcmp(previous->name, entry.name) <= 0)) {
				break;
			}
			directory->entries[position] = *previous;
			position--;
		}
		directory->entries[position] = entry;
	}
}

static int
procfs_directory_build(vnode_t *vn, const process_snapshot_t *snapshot)
{
	procfs_key_t			child, parent;
	procfs_dir_snapshot_t		directory;
	char				name[16];
	const procfs_definition_t	*definition;
	process_snapshot_t		*processes;
	thread_snapshot_t		*threads;
	posix_fd_info_t			*fds;
	procfs_open_t			*open;
	process_t			*process;
	u32				count, index, numeric_start;
	int				ret;

	open = vn->data;
	processes = NULL;
	threads = NULL;
	fds = NULL;
	process = NULL;
	memset(&directory, 0, sizeof(directory));
	directory.capacity = PROCFS_COUNT(procfs_definitions) + 2;
	if (open->key.kind == PROCFS_ROOT) {
		directory.capacity += MAX_PROCESSES;
	} else if (open->key.kind == PROCFS_TASKS) {
		directory.capacity += MAX_THREADS;
	} else if (open->key.kind == PROCFS_FDS ||
	    open->key.kind == PROCFS_FDINFO_DIR) {
		directory.capacity += MAX_POSIX_FDS;
	}
	directory.entries = kmem_calloc(directory.capacity,
	    sizeof(*directory.entries));
	if (directory.entries == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	ret = procfs_directory_add(&directory, ".", &open->key);
	if (ret != 0) {
		goto out;
	}
	procfs_parent_key(&open->key, &parent);
	ret = procfs_directory_add(&directory, "..", &parent);
	if (ret != 0) {
		goto out;
	}
	if (open->key.kind == PROCFS_ROOT) {
		ret = procfs_parent_inode(vn, &directory.entries[1].inode);
		if (ret != 0) {
			goto out;
		}
	}
	for (index = 0; index < PROCFS_COUNT(procfs_definitions); index++) {
		definition = &procfs_definitions[index];
		if (definition->name == NULL ||
		    (definition->parents & PROCFS_PARENT(open->key.kind)) == 0 ||
		    (definition->kind == PROCFS_EXE &&
		    !snapshot->has_executable)) {
			continue;
		}
		child = open->key;
		child.kind = definition->kind;
		ret = procfs_directory_add(&directory, definition->name, &child);
		if (ret != 0) {
			goto out;
		}
	}
	numeric_start = directory.count;
	if (open->key.kind == PROCFS_ROOT) {
		processes = kmem_alloc(MAX_PROCESSES * sizeof(*processes));
		if (processes == NULL) {
			ret = -API_ERR_NO_MEMORY;
			goto out;
		}
		ret = process_snapshot_list(0, processes, MAX_PROCESSES, &count);
		if (ret != 0) {
			goto out;
		}
		for (index = 0; index < count; index++) {
			memset(&child, 0, sizeof(child));
			child.kind = PROCFS_PROCESS;
			child.pid = processes[index].pid;
			child.process_entity = processes[index].entity;
			(void)snprintf(name, sizeof(name), "%u", child.pid);
			ret = procfs_directory_add(&directory, name, &child);
			if (ret != 0) {
				goto out;
			}
		}
	} else if (open->key.kind == PROCFS_TASKS) {
		threads = kmem_alloc(MAX_THREADS * sizeof(*threads));
		if (threads == NULL) {
			ret = -API_ERR_NO_MEMORY;
			goto out;
		}
		ret = thread_snapshot_list(open->key.process_entity, 0, threads,
		    MAX_THREADS, &count);
		if (ret != 0) {
			goto out;
		}
		for (index = 0; index < count; index++) {
			child = open->key;
			child.kind = PROCFS_THREAD;
			child.tid = threads[index].tid;
			child.thread_entity = threads[index].entity;
			(void)snprintf(name, sizeof(name), "%u", child.tid);
			ret = procfs_directory_add(&directory, name, &child);
			if (ret != 0) {
				goto out;
			}
		}
	} else if (open->key.kind == PROCFS_FDS ||
	    open->key.kind == PROCFS_FDINFO_DIR) {
		process = process_ref(open->key.pid);
		if (process != NULL &&
		    process->entity != open->key.process_entity) {
			ret = -API_ERR_NOT_FOUND;
			goto out;
		}
		if (process != NULL) {
			fds = kmem_alloc(MAX_POSIX_FDS * sizeof(*fds));
			if (fds == NULL) {
				ret = -API_ERR_NO_MEMORY;
				goto out;
			}
			ret = posix_fd_list(process, 0, fds, MAX_POSIX_FDS, &count);
			if (ret != 0) {
				goto out;
			}
			for (index = 0; index < count; index++) {
				child = open->key;
				child.kind = open->key.kind == PROCFS_FDS ?
				    PROCFS_FD_LINK : PROCFS_FDINFO;
				child.fd = (u32)fds[index].fd;
				child.fd_entity = fds[index].entity;
				(void)snprintf(name, sizeof(name), "%u", child.fd);
				ret = procfs_directory_add(&directory, name,
				    &child);
				if (ret != 0) {
					goto out;
				}
			}
		}
	}
	procfs_directory_sort(&directory, numeric_start);
	directory.ready = 1;
	kmem_free(open->directory.entries);
	open->directory = directory;
	open->owner = *snapshot;
	directory.entries = NULL;
	ret = 0;
out:
	process_unref(process);
	kmem_free(processes);
	kmem_free(threads);
	kmem_free(fds);
	kmem_free(directory.entries);
	return (ret);
}

static int
procfs_lookup(const char *path, vnode_t **out)
{
	char				name[VFS_NAME_MAX];
	process_snapshot_t		process;
	procfs_key_t			key;
	posix_fd_info_t			fd;
	thread_snapshot_t		thread;
	const procfs_definition_t	*definition, *candidate;
	procfs_open_t			*open;
	vnode_t				*vn;
	const char			*cursor, *start;
	size_t				length;
	u32				index, value;
	int				ret;

	if (out == NULL || path == NULL || path[0] != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	*out = NULL;
	memset(&key, 0, sizeof(key));
	memset(&process, 0, sizeof(process));
	key.kind = PROCFS_ROOT;
	cursor = path;
	ret = 0;
	smp_lock();
	for (;;) {
		while (*cursor == '/') {
			cursor++;
		}
		if (*cursor == '\0') {
			break;
		}
		definition = procfs_definition(key.kind);
		if (definition == NULL || definition->type != VDIR) {
			ret = -API_ERR_NOT_DIR;
			goto out;
		}
		start = cursor;
		while (*cursor != '\0' && *cursor != '/') {
			cursor++;
		}
		length = (size_t)(cursor - start);
		if (length >= sizeof(name)) {
			ret = -API_ERR_TOO_BIG;
			goto out;
		}
		memcpy(name, start, length);
		name[length] = '\0';
		candidate = NULL;
		for (index = 0; index < PROCFS_COUNT(procfs_definitions);
		    index++) {
			definition = &procfs_definitions[index];
			if (definition->name != NULL &&
			    (definition->parents & PROCFS_PARENT(key.kind)) != 0 &&
			    strcmp(definition->name, name) == 0) {
				candidate = definition;
				break;
			}
		}
		if (candidate != NULL) {
			key.kind = candidate->kind;
		} else if (key.kind == PROCFS_ROOT) {
			ret = procfs_number(name, 0xffffffffU, &value);
			if (ret != 0 || value == 0) {
				ret = -API_ERR_NOT_FOUND;
				goto out;
			}
			ret = process_snapshot_get(value, 0, &process);
			if (ret != 0) {
				goto out;
			}
			key.kind = PROCFS_PROCESS;
			key.pid = value;
			key.process_entity = process.entity;
		} else if (key.kind == PROCFS_TASKS) {
			ret = procfs_number(name, 0xffffffffU, &value);
			if (ret != 0 || value == 0) {
				ret = -API_ERR_NOT_FOUND;
				goto out;
			}
			ret = thread_snapshot_get(key.process_entity, value, 0,
			    &thread);
			if (ret != 0) {
				goto out;
			}
			key.kind = PROCFS_THREAD;
			key.tid = value;
			key.thread_entity = thread.entity;
		} else if (key.kind == PROCFS_FDS ||
		    key.kind == PROCFS_FDINFO_DIR) {
			ret = procfs_number(name, MAX_POSIX_FDS - 1, &value);
			if (ret != 0) {
				goto out;
			}
			key.fd = value;
			ret = procfs_fd_snapshot(&key, &fd, NULL, 0);
			if (ret != 0) {
				goto out;
			}
			key.fd_entity = fd.entity;
			key.kind = key.kind == PROCFS_FDS ?
			    PROCFS_FD_LINK : PROCFS_FDINFO;
		} else {
			ret = -API_ERR_NOT_FOUND;
			goto out;
		}
		ret = procfs_validate(&key, &process);
		if (ret != 0) {
			goto out;
		}
	}
	definition = procfs_definition(key.kind);
	if (definition->name != NULL) {
		strncpy(name, definition->name, sizeof(name) - 1);
		name[sizeof(name) - 1] = '\0';
	} else if (key.kind == PROCFS_ROOT) {
		strcpy(name, "proc");
	} else {
		value = key.kind == PROCFS_PROCESS ? key.pid :
		    key.kind == PROCFS_THREAD ? key.tid : key.fd;
		(void)snprintf(name, sizeof(name), "%u", value);
	}
	open = kmem_calloc(1, sizeof(*open));
	if (open == NULL) {
		ret = -API_ERR_NO_MEMORY;
		goto out;
	}
	vn = vnode_alloc(definition->type, name);
	if (vn == NULL) {
		kmem_free(open);
		ret = -API_ERR_NO_MEMORY;
		goto out;
	}
	open->key = key;
	open->owner = process;
	vn->data = open;
	vn->uid = key.pid != 0 ? process.euid : 0;
	vn->gid = key.pid != 0 ? process.egid : 0;
	vn->mode = (vn->mode & POSIX_S_IFMT) | definition->mode;
	vn->stat_fn = procfs_stat;
	vn->release_fn = procfs_release;
	if (vn->type == VDIR) {
		vn->listdir_fn = procfs_listdir;
		vn->read_fn = procfs_read;
	} else if (vn->type == VLNK) {
		vn->readlink_fn = procfs_readlink;
	} else {
		vn->read_fn = procfs_read;
		vn->poll_fn = procfs_poll;
		vn->flags = VNODE_F_DYNAMIC | VNODE_F_NOMMAP;
	}
	*out = vn;
out:
	smp_unlock();
	return (ret);
}

static int
procfs_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	process_snapshot_t		process;
	procfs_buffer_t			buffer;
	const procfs_definition_t	*definition;
	procfs_open_t			*open;
	int				ret;

	if (count == 0) {
		return (0);
	}
	if (vn->type == VDIR) {
		return (-API_ERR_IS_DIR);
	}
	open = vn->data;
	definition = procfs_definition(open->key.kind);
	if (definition->show == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	memset(&buffer, 0, sizeof(buffer));
	smp_lock();
	ret = procfs_validate(&open->key, &process);
	if (ret != 0) {
		if (ret != -API_ERR_NOT_FOUND || offset == 0 ||
		    !open->text_ready) {
			goto out;
		}
		ret = procfs_cached_access(open);
		if (ret != 0) {
			goto out;
		}
	} else if (offset == 0 || !open->text_ready) {
		ret = definition->show(&open->key, &process, &buffer);
		if (ret != 0) {
			goto out;
		}
		kmem_free(open->text.data);
		open->text = buffer;
		buffer.data = NULL;
		open->owner = process;
		open->text_ready = 1;
	}
	if (offset >= open->text.length) {
		ret = 0;
	} else {
		if (count > open->text.length - offset) {
			count = open->text.length - offset;
		}
		if (count > 0x7fffffffU) {
			count = 0x7fffffffU;
		}
		memcpy(buf, open->text.data + (size_t)offset, (size_t)count);
		ret = (int)count;
	}
out:
	kmem_free(buffer.data);
	smp_unlock();
	return (ret);
}

static int
procfs_stat(vnode_t *vn, posix_stat_t *stat)
{
	process_snapshot_t		process;
	procfs_buffer_t			target;
	const procfs_definition_t	*definition;
	procfs_open_t			*open;
	int				ret;

	open = vn->data;
	definition = procfs_definition(open->key.kind);
	memset(&target, 0, sizeof(target));
	smp_lock();
	ret = procfs_validate(&open->key, &process);
	if (ret == 0 && definition->link != NULL) {
		ret = definition->link(&open->key, &target);
	}
	if (ret == 0) {
		memset(stat, 0, sizeof(*stat));
		stat->st_dev = vn->mount_id;
		stat->st_ino = procfs_inode(&open->key);
		stat->st_mode = vn->mode;
		stat->st_uid = open->key.pid != 0 ? process.euid : 0;
		stat->st_gid = open->key.pid != 0 ? process.egid : 0;
		stat->st_nlink = vn->type == VDIR ? 2 : 1;
		stat->st_blksize = PROCFS_PAGE_SIZE;
		stat->st_size = (s64)target.length;
	}
	kmem_free(target.data);
	smp_unlock();
	return (ret);
}

static int
procfs_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries, u32 maximum,
	u32 *count)
{
	process_snapshot_t	process;
	procfs_open_t		*open;
	u32			available;
	int			ret;

	if (count == NULL || (maximum != 0 && entries == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	if (vn->type != VDIR) {
		return (-API_ERR_NOT_DIR);
	}
	if (maximum == 0) {
		return (0);
	}
	open = vn->data;
	smp_lock();
	ret = procfs_validate(&open->key, &process);
	if (ret != 0) {
		if (ret != -API_ERR_NOT_FOUND || start == 0 ||
		    !open->directory.ready) {
			goto out;
		}
		ret = procfs_cached_access(open);
		if (ret != 0) {
			goto out;
		}
	} else if (start == 0 || !open->directory.ready) {
		ret = procfs_directory_build(vn, &process);
		if (ret != 0) {
			goto out;
		}
	}
	if (start < open->directory.count) {
		available = open->directory.count - start;
		if (available > maximum) {
			available = maximum;
		}
		memcpy(entries, open->directory.entries + start,
		    (size_t)available * sizeof(*entries));
		*count = available;
	}
	ret = 0;
out:
	smp_unlock();
	return (ret);
}

static int
procfs_readlink(vnode_t *vn, char *buf, size_t size)
{
	process_snapshot_t		process;
	procfs_buffer_t			target;
	const procfs_definition_t	*definition;
	procfs_open_t			*open;
	size_t				length;
	int				ret;

	open = vn->data;
	definition = procfs_definition(open->key.kind);
	memset(&target, 0, sizeof(target));
	smp_lock();
	ret = procfs_validate(&open->key, &process);
	if (ret == 0) {
		ret = definition->link != NULL ?
		    definition->link(&open->key, &target) : -API_ERR_BAD_VALUE;
	}
	if (ret == 0) {
		length = target.length < size ? target.length : size;
		if (length > 0x7fffffffU) {
			length = 0x7fffffffU;
		}
		if (length != 0) {
			memcpy(buf, target.data, length);
		}
		ret = (int)length;
	}
	kmem_free(target.data);
	smp_unlock();
	return (ret);
}

static u32
procfs_poll(vnode_t *vn, event_watch_t *watch)
{
	(void)vn;
	(void)watch;
	return (EVENT_READ);
}

static void
procfs_release(vnode_t *vn)
{
	procfs_open_t	*open;

	open = vn->data;
	if (open == NULL) {
		return;
	}
	kmem_free(open->text.data);
	kmem_free(open->directory.entries);
	kmem_free(open);
}

static int
procfs_fsinfo(vfs_fsinfo_t *info)
{
	memset(info, 0, sizeof(*info));
	info->type = PROCFS_MAGIC;
	info->block_size = PROCFS_PAGE_SIZE;
	info->name_max = VFS_NAME_MAX - 1;
	return (0);
}

static int
procfs_deny_path(const char *path)
{
	(void)path;
	return (-API_ERR_READ_ONLY);
}

static int
procfs_deny_pair(const char *first, const char *second)
{
	(void)second;
	return (procfs_deny_path(first));
}

static int
procfs_deny_truncate(const char *path, u64 length)
{
	(void)length;
	return (procfs_deny_path(path));
}

static int
procfs_deny_write(const char *path, const u8 *data, u32 length)
{
	(void)data;
	(void)length;
	return (procfs_deny_path(path));
}

static const vfs_back_ops_t procfs_ops = {
	.name = "procfs",
	.lookup_relative_checked = procfs_lookup,
	.fsinfo = procfs_fsinfo,
	.create_file = procfs_deny_path,
	.mkdir = procfs_deny_path,
	.rmdir = procfs_deny_path,
	.unlink = procfs_deny_path,
	.rename = procfs_deny_pair,
	.truncate = procfs_deny_truncate,
	.symlink = procfs_deny_pair,
	.link = procfs_deny_pair,
	.write_file = procfs_deny_write,
	.required_flags = VFS_MNT_RDONLY | VFS_MNT_NODEV | VFS_MNT_NOEXEC |
	    VFS_MNT_NOSUID
};

static void
procfs_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "procfs", 0) == NULL) {
		(void)device_add_child(parent, "procfs", 0);
	}
}

static int
procfs_attach(device_t dev)
{
	int	ret;

	(void)dev;
	if (!vfs_is_initialized()) {
		return (-API_ERR_NODEV);
	}
	ret = vfs_back_register_ops(&procfs_ops);
	if (ret != 0) {
		return (ret);
	}
	return (vfs_back_mount_flags("/proc", &procfs_ops, 0));
}

static devclass_t procfs_devclass = {
	.name = "procfs",
	.maxunit = 1
};

static driver_t procfs_driver = {
	.name = "procfs",
	.identify = procfs_identify,
	.attach = procfs_attach
};

PSEUDO_DRIVER_MODULE(procfs, procfs_driver, procfs_devclass,
	NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_LAST);
