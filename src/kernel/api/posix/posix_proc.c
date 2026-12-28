/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type long as 64 bit signed
$define %type char as 8 bit character
$define %type size_t as unsigned byte count
$define %type process_t as process state, maps and descriptors
$define %type process_image_t as immutable executable and startup arguments
$define %type registers_t as CPU register snapshot
$define %type entity_id_t as generation tagged entity identifier
$define %type vnode_t as reference counted filesystem node
$define %type posix_stat_t as POSIX file metadata
$define %type posix_clone_args_t as Linux clone3 argument block
$define %type auxv_desc_t as ELF auxiliary vector fields
$define %type elf_loadinfo_t as ELF image load metadata

$define %func pmap_destroy_page_tables_only as procedure with args u64 cr3
$define %func copy_user_string as function with args const char *user, char
	**out, size_t max_len, int too_long_errno
$define %func copy_user_string_array as function with args const char *const
	*user, char ***out, int max_count, size_t *bytes
$define %func free_string_array as procedure with args char **arr
$define %func allocate_execve_stack as function with args process_t *proc
$define %func execve_stack_fault_in as function with args process_t *proc, u64
	start, size_t size
$define %func build_execve_stack as function with args process_t *proc, char
	**argv, int argc, char **envp, int envc, const auxv_desc_t *aux, u64
	*out_rsp, u64 *out_argv, u64 *out_envp
$define %func copy_process_name as procedure with args char *dst, const char
	*path
$define %func execve_read_file as function with args const char *path, u8
	**out_buf, u32 *out_size
$define %func posix_getpid as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_getppid as function with args u64 a1, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getuid as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_getgid as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_geteuid as function with args u64 a1, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getegid as function with args u64 a1, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_setuid as function with args u64 uid_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_setgid as function with args u64 gid_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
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
$define %func posix_exit as function with args u64 code, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_exit_group as function with args u64 code, u64 a2, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_wait_status as function with args int code, int flags
$define %func posix_wait_target as function with args u64 pid_u
$define %func posix_wait4 as function with args u64 pid_u, u64 status_u, u64
	options, u64 rusage_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_user_tid_prepare as function with args u64 address
$define %func posix_child_tid_write as function with args process_t *child, u64
	address, u32 tid
$define %func posix_reset_caught_signals as procedure with args process_t *proc
$define %func posix_clone_thread as function with args u64 flags, u64 stack, u64
	ptid, u64 ctid, u64 tls, registers_t *regs
$define %func posix_clone_process as function with args u64 flags, u64 stack,
	u64 ptid, u64 ctid, u64 tls, int exit_signal, registers_t *regs
$define %func posix_clone_common as function with args u64 flags, u64 stack, u64
	ptid, u64 ctid, u64 tls, int exit_signal, registers_t *regs
$define %func posix_fork as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_execve as function with args u64 path_u, u64 argv_u, u64
	envp_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_kill as function with args u64 pid_u, u64 sig_u, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_uname as function with args u64 buf_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_nanosleep as function with args u64 req_u, u64 rem_u, u64
	a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_clone as function with args u64 flags_u, u64 stack, u64
	ptid, u64 ctid, u64 tls, u64 a6, registers_t *regs
$define %func posix_clone3 as function with args u64 args_u, u64 size_u, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_gettid as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_futex as function with args u64 uaddr_u, u64 op_u, u64
	val_u, u64 timeout, u64 uaddr2, u64 val3, registers_t *regs
$define %func posix_futex_descriptor as function with args u64 address
$define %func posix_set_tid_address as function with args u64 tidptr_u, u64 a2,
	u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_rdmsr as function with args u32 msr
$define %func posix_wrmsr as procedure with args u32 msr, u64 value
$define %func posix_arch_prctl as function with args u64 code, u64 addr, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getrandom as function with args u64 buf_u, u64 buflen, u64
	flags, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_time as function with args u64 a1, u64 a2, u64 a3, u64 a4,
	u64 a5, u64 a6, registers_t *regs
$define %func posix_gettimeofday as function with args u64 tv_u, u64 tz_u, u64
	a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_clock_gettime as function with args u64 clock_id, u64 tp_u,
	u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_clock_nanosleep as function with args u64 clock_id, u64
	flags, u64 req_u, u64 rem_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_times as function with args u64 buf_u, u64 a2, u64 a3, u64
	a4, u64 a5, u64 a6, registers_t *regs

*/

/* !SPACE!

$space %export pmap_destroy_page_tables_only
$space %internal copy_user_string
$space %internal copy_user_string_array
$space %internal free_string_array
$space %internal allocate_execve_stack
$space %internal execve_stack_fault_in
$space %internal build_execve_stack
$space %internal copy_process_name
$space %internal execve_read_file
$space %export posix_getpid
$space %export posix_getppid
$space %export posix_getuid
$space %export posix_getgid
$space %export posix_geteuid
$space %export posix_getegid
$space %export posix_setuid
$space %export posix_setgid
$space %export posix_setpgid
$space %export posix_getpgrp
$space %export posix_getsid
$space %export posix_setsid
$space %export posix_getpgid
$space %export posix_exit
$space %export posix_exit_group
$space %internal posix_wait_status
$space %internal posix_wait_target
$space %export posix_wait4
$space %internal posix_user_tid_prepare
$space %internal posix_child_tid_write
$space %internal posix_reset_caught_signals
$space %internal posix_clone_thread
$space %internal posix_clone_process
$space %internal posix_clone_common
$space %export posix_fork
$space %export posix_execve
$space %export posix_kill
$space %export posix_uname
$space %export posix_nanosleep
$space %export posix_clone
$space %export posix_clone3
$space %export posix_gettid
$space %export posix_futex
$space %internal posix_futex_descriptor
$space %export posix_set_tid_address
$space %internal posix_rdmsr
$space %internal posix_wrmsr
$space %export posix_arch_prctl
$space %export posix_getrandom
$space %export posix_time
$space %export posix_gettimeofday
$space %export posix_clock_gettime
$space %export posix_clock_nanosleep
$space %export posix_times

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
#include <kernel/api/posix/posix_socket.h>
#include <kernel/api/api.h>
#include <kernel/api/auxv.h>
#include <kernel/api/session.h>
#include <kernel/console/pty.h>
#include <kernel/crypto/rng/rng.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/timer.h>
#include <kernel/event/event.h>
#include <kernel/futex.h>
#include <kernel/futex_io.h>
#include <kernel/api/posix/io_entity.h>
#include <kernel/api/errno.h>
#include <kernel/gdt.h>
#include <kernel/cm/cm.h>
#include <kernel/process.h>
#include <kernel/scheduler/scheduler.h>
#include <kernel/thread.h>
#include <kernel/signal.h>
#include <kernel/useraddr.h>
#include <kernel/interrupts/trap.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_page.h>
#include <mm/vm/vm_map.h>
#include <userland/elf.h>
#include <userland/userspace.h>

extern void
pmap_destroy_page_tables_only(u64 cr3);

#define EXECVE_MAX_ARGS	4096
#define EXECVE_MAX_ENVP	4096
#define EXECVE_MAX_PATH	PAGE_SIZE
#define EXECVE_MAX_STR	(32 * PAGE_SIZE)
#define EXECVE_MAX_BYTES	(2 * 1024 * 1024)

static int
copy_user_string(const char *user, char **out, size_t max_len,
    int too_long_errno)
{
	char *buffer;
	int error;

	*out = NULL;
	buffer = kmem_alloc(max_len);
	if (buffer == NULL) {
		return (-POSIX_ENOMEM);
	}
	error = copyinstr(user, buffer, max_len);
	if (error != 0) {
		kmem_free(buffer);
		return (error == -2 ? -too_long_errno : -POSIX_EFAULT);
	}
	*out = buffer;
	return ((int)strlen(buffer) + 1);
}

static int
copy_user_string_array(const char *const *user, char ***out, int max_count,
    size_t *bytes)
{
	const char *ptr;
	char **arr, *scratch;
	size_t total, length;
	int count, i, ret;

	if (out == NULL || bytes == NULL) {
		return (-POSIX_EINVAL);
	}
	*out = NULL;
	if (user == NULL) {
		return (0);
	}
	if (!is_user_address(user, sizeof(ptr))) {
		return (-POSIX_EFAULT);
	}
	arr = kmem_calloc(max_count + 1, sizeof(*arr));
	if (arr == NULL) {
		return (-POSIX_ENOMEM);
	}
	scratch = NULL;
	total = *bytes;
	for (count = 0; count <= max_count; count++) {
		if (copyin(&user[count], &ptr, sizeof(ptr)) != 0) {
			ret = -POSIX_EFAULT;
			goto fail;
		}
		if (ptr == NULL) {
			*out = arr;
			*bytes = total;
			kmem_free(scratch);
			return (count);
		}
		if (count == max_count) {
			ret = -POSIX_E2BIG;
			goto fail;
		}
		if (scratch == NULL) {
			scratch = kmem_alloc(EXECVE_MAX_STR);
			if (scratch == NULL) {
				ret = -POSIX_ENOMEM;
				goto fail;
			}
		}
		ret = copyinstr(ptr, scratch, EXECVE_MAX_STR);
		if (ret != 0) {
			ret = ret == -2 ? -POSIX_E2BIG : -POSIX_EFAULT;
			goto fail;
		}
		length = strlen(scratch) + 1;
		if (total > EXECVE_MAX_BYTES - length) {
			ret = -POSIX_E2BIG;
			goto fail;
		}
		arr[count] = kmem_alloc(length);
		if (arr[count] == NULL) {
			ret = -POSIX_ENOMEM;
			goto fail;
		}
		memcpy(arr[count], scratch, length);
		total += length;
	}
	ret = -POSIX_E2BIG;
fail:
	for (i = 0; i < count; i++) {
		kmem_free(arr[i]);
	}
	kmem_free(scratch);
	kmem_free(arr);
	return (ret);
}

static void
free_string_array(char **arr)
{
	int	i;

	if (!arr) {
		return;
	}
	for (i = 0; arr[i]; i++) {
		kmem_free(arr[i]);
	}
	kmem_free(arr);
}

static u64
allocate_execve_stack(process_t *proc)
{
	if (vm_map_create_user_stack(&proc->vm_map) != 0) {
		return (0);
	}
	return (USER_STACK_BASE);
}

static int
execve_stack_fault_in(process_t *proc, u64 start, size_t size)
{
	u64	end;
	u64	page;
	u64	flags;
	u64	err;

	if (!proc || size == 0 || !is_user_address((void *)start, size)) {
		return (-POSIX_ENOMEM);
	}

	end = (start + (u64)size - 1) & ~(PAGE_SIZE - 1);
	page = start & ~(PAGE_SIZE - 1);
	for (;;) {
		flags = pmap_extract_flags(page);
		if (!(flags & PTE_PRESENT) || !(flags & PTE_RW)) {
			err = (flags & PTE_PRESENT) ? 0x3 : 0x2;
			if (vm_map_fault(&proc->vm_map, page, err) != 0) {
				return (-POSIX_ENOMEM);
			}
			flags = pmap_extract_flags(page);
			if (!(flags & PTE_PRESENT) || !(flags & PTE_RW)) {
				return (-POSIX_ENOMEM);
			}
		}
		if (page == end) {
			break;
		}
		page += PAGE_SIZE;
	}
	return (0);
}

#define EXECVE_AUXV_COUNT	14

static int
build_execve_stack(process_t *proc, char **argv, int argc, char **envp,
    int envc, const auxv_desc_t *aux, u64 *out_rsp, u64 *out_argv,
    u64 *out_envp)
{
	u8 random[16];
	u64 *stack, *argv_ptrs, *envp_ptrs, *auxv;
	u64 sp, stack_min, at_random_addr, execfn_addr;
	u64 words, total;
	size_t execfn_len, needed, string_bytes;
	int err, i;

	sp = USER_STACK_BASE & ~0xFULL;
	stack_min = USER_STACK_LIMIT;
	string_bytes = 0;
	for (i = 0; i < envc; i++) {
		string_bytes += strlen(envp[i]) + 1;
	}
	for (i = 0; i < argc; i++) {
		string_bytes += strlen(argv[i]) + 1;
	}
	execfn_len = strlen(aux->execfn) + 1;
	words = 1 + (u64)argc + 1 + (u64)envc + 1 + 2 * EXECVE_AUXV_COUNT;
	total = words * sizeof(*stack);
	needed = string_bytes + execfn_len + 16 + (size_t)total + 64;
	if (needed > USER_STACK_MAX_SIZE) {
		return (-POSIX_E2BIG);
	}
	err = execve_stack_fault_in(proc, sp - needed, needed);
	if (err != 0) {
		return (err);
	}

	stack = kmem_calloc(words, sizeof(*stack));
	if (stack == NULL) {
		return (-POSIX_ENOMEM);
	}
	stack[0] = (u64)argc;
	argv_ptrs = stack + 1;
	envp_ptrs = argv_ptrs + argc + 1;
	auxv = envp_ptrs + envc + 1;

	for (i = envc - 1; i >= 0; i--) {
		size_t len;

		len = strlen(envp[i]) + 1;
		if (sp < stack_min + len) {
			kmem_free(stack);
			return (-POSIX_ENOMEM);
		}
		sp -= len;
		if (copyout_process(proc, envp[i], (void *)sp, len) != 0) {
			goto fault;
		}
		envp_ptrs[i] = sp;
	}

	for (i = argc - 1; i >= 0; i--) {
		size_t len;

		len = strlen(argv[i]) + 1;
		if (sp < stack_min + len) {
			kmem_free(stack);
			return (-POSIX_ENOMEM);
		}
		sp -= len;
		if (copyout_process(proc, argv[i], (void *)sp, len) != 0) {
			goto fault;
		}
		argv_ptrs[i] = sp;
	}

	if (sp < stack_min + execfn_len) {
		kmem_free(stack);
		return (-POSIX_ENOMEM);
	}
	sp -= execfn_len;
	if (copyout_process(proc, aux->execfn, (void *)sp, execfn_len) != 0) {
		goto fault;
	}
	execfn_addr = sp;

	sp &= ~0xFULL;
	if (sp < stack_min + 16) {
		kmem_free(stack);
		return (-POSIX_ENOMEM);
	}
	sp -= 16;
	at_random_addr = sp;
	if (crypto_rng_bytes(random, sizeof(random)) != 0) {
		memset(random, 0, sizeof(random));
	}
	if (copyout_process(proc, random, (void *)sp, sizeof(random)) != 0) {
		goto fault;
	}

	sp &= ~0xFULL;

	if (sp < stack_min + total + 8) {
		kmem_free(stack);
		return (-POSIX_ENOMEM);
	}
	if (((sp - total) & 0xFULL) != 0) {
		sp -= 8;
	}

	auxv[0] = AT_PHDR;
	auxv[1] = aux->at_phdr;
	auxv[2] = AT_PHENT;
	auxv[3] = aux->at_phent;
	auxv[4] = AT_PHNUM;
	auxv[5] = aux->at_phnum;
	auxv[6] = AT_ENTRY;
	auxv[7] = aux->at_entry;
	auxv[8] = AT_BASE;
	auxv[9] = aux->at_base;
	auxv[10] = AT_PAGESZ;
	auxv[11] = aux->at_pagesz;
	auxv[12] = AT_RANDOM;
	auxv[13] = at_random_addr;
	auxv[14] = AT_UID;
	auxv[15] = aux->at_uid;
	auxv[16] = AT_EUID;
	auxv[17] = aux->at_euid;
	auxv[18] = AT_GID;
	auxv[19] = aux->at_gid;
	auxv[20] = AT_EGID;
	auxv[21] = aux->at_egid;
	auxv[22] = AT_SECURE;
	auxv[23] = aux->at_secure;
	auxv[24] = AT_EXECFN;
	auxv[25] = execfn_addr;
	auxv[26] = AT_NULL;
	auxv[27] = 0;

	sp -= total;
	if (copyout_process(proc, stack, (void *)sp, (size_t)total) != 0) {
		goto fault;
	}
	*out_rsp = sp;
	*out_argv = sp + sizeof(*stack);
	*out_envp = *out_argv + ((u64)argc + 1) * sizeof(*stack);
	kmem_free(stack);
	return (0);
fault:
	kmem_free(stack);
	return (-POSIX_EFAULT);
}

static void
copy_process_name(char *dst, const char *path)
{
	const char	*base;
	int		i;

	base = path;
	for (i = 0; path[i] != '\0'; i++) {
		if (path[i] == '/') {
			base = path + i + 1;
		}
	}

	memset(dst, 0, PROCESS_NAME_LEN);
	for (i = 0; i < PROCESS_NAME_LEN - 1 && base[i] != '\0'; i++) {
		dst[i] = base[i];
	}
}

static int
execve_read_file(const char *path, u8 **out_buf, u32 *out_size)
{
	posix_stat_t	st;
	vnode_t		*vn;
	u8		*buf;
	u32		size, total;

	vn = NULL;
	if (vfs_resolve(path, &vn) != 0 || vn == NULL) {
		return (-POSIX_ENOENT);
	}
	if (!vnode_can_exec(vn)) {
		vnode_release(vn);
		return (-POSIX_EACCES);
	}
	if (vn->type == VDIR) {
		vnode_release(vn);
		return (-POSIX_EISDIR);
	}
	if (vnode_stat(vn, &st) != 0 || st.st_size == 0) {
		vnode_release(vn);
		return (-POSIX_ENOEXEC);
	}

	size = (u32)st.st_size;
	buf = (u8 *)kmem_alloc(size);
	if (!buf) {
		vnode_release(vn);
		return (-POSIX_ENOMEM);
	}

	{
		int nr = vnode_read(vn, buf, size, 0);
		if (nr < 0) {
			vnode_release(vn);
			kmem_free(buf);
			return (-POSIX_EIO);
		}
		total = (u32)nr;
	}
	vnode_release(vn);

	if (total != size) {
		kmem_free(buf);
		return (-POSIX_EIO);
	}

	*out_buf = buf;
	*out_size = size;
	return (0);
}

#define	POSIX_WAIT_PASSES	4096
#define	POSIX_WNOHANG		1

s64
posix_getpid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}
	return ((s64)proc->pid);
}

s64
posix_getppid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}
	return ((s64)proc->ppid);
}

s64
posix_getuid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}
	return ((s64)proc->uid);
}

s64
posix_getgid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}
	return ((s64)proc->gid);
}

s64
posix_geteuid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}
	return ((s64)proc->euid);
}

s64
posix_getegid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}
	return ((s64)proc->egid);
}

s64
posix_setuid(u64 uid_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*proc;
	u32		uid;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	uid = (u32)uid_u;

	if (proc->euid == 0) {
		proc->uid = uid;
		proc->euid = uid;
		if (uid != 0) {
			proc->kusr_auth = 0;
		}
		proc->suid = uid;
		return (0);
	}
	if (uid == proc->uid || uid == proc->suid) {
		proc->euid = uid;
		if (uid != 0) {
			proc->kusr_auth = 0;
		}
		return (0);
	}
	return (-POSIX_EPERM);
}

s64
posix_setgid(u64 gid_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*proc;
	u32		gid;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	gid = (u32)gid_u;

	if (proc->euid == 0) {
		proc->gid = gid;
		proc->egid = gid;
		proc->sgid = gid;
		return (0);
	}
	if (gid == proc->gid || gid == proc->sgid) {
		proc->egid = gid;
		return (0);
	}
	return (-POSIX_EPERM);
}

s64
posix_setpgid(u64 pid_u, u64 pgid_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	process_t *pins[MAX_PROCESSES];
	process_t *caller, *target, *member;
	entity_id_t parent;
	u32 pid, pgid, member_pid;
	int index, pinned, found, error;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if ((s32)pid_u < 0 || (s32)pgid_u < 0) {
		return (-POSIX_EINVAL);
	}
	caller = process_current();
	if (caller == NULL) {
		return (-POSIX_ESRCH);
	}
	pid = pid_u != 0 ? (u32)pid_u : caller->pid;
	target = process_ref(pid);
	if (target == NULL || target->entity == 0) {
		process_unref(target);
		return (-POSIX_ESRCH);
	}
	pgid = pgid_u != 0 ? (u32)pgid_u : target->pid;
	pinned = 0;
	parent = 0;
	(void)entity_get_data(target->entity, PROC_REC_PARENT_ID, &parent);
	event_lock();
	error = 0;
	if (target->reapable ||
		__atomic_load_n(&target->resources_closing, __ATOMIC_ACQUIRE) ||
		(target != caller && parent != caller->entity)) {
		error = -POSIX_ESRCH;
	} else if (target->posix_session.sid != caller->posix_session.sid ||
		   target->posix_session.is_leader) {
		error = -POSIX_EPERM;
	}
	found = pgid == target->pid;
	for (index = 0; error == 0 && !found && index < MAX_PROCESSES;
		index++) {
		member_pid = __atomic_load_n(&process_table[index].pid,
			__ATOMIC_ACQUIRE);
		member = process_ref(member_pid);
		if (member == NULL) {
			continue;
		}
		found = !member->reapable &&
			!__atomic_load_n(&member->resources_closing,
				__ATOMIC_ACQUIRE) &&
			member->posix_session.pgid == pgid &&
			member->posix_session.sid == caller->posix_session.sid;
		pins[pinned++] = member;
	}
	if (error == 0 && !found) {
		error = -POSIX_EPERM;
	}
	if (error == 0) {
		target->posix_session.pgid = pgid;
	}
	event_unlock();
	for (index = 0; index < pinned; index++) {
		process_unref(pins[index]);
	}
	process_unref(target);
	return (error);
}

s64
posix_getpgrp(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_ESRCH);
	}
	return ((s64)proc->posix_session.pgid);
}

s64
posix_getsid(u64 pid_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	process_t *process;
	u32 pid, value;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	process = process_current();
	pid = pid_u != 0 ? (u32)pid_u : (process != NULL ? process->pid : 0);
	process = process_ref(pid);
	if (process == NULL) {
		return (-POSIX_ESRCH);
	}
	event_lock();
	value = process->posix_session.sid;
	event_unlock();
	process_unref(process);
	return ((s64)value);
}

s64
posix_setsid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	int		sid;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	sid = api_session_setsid();
	if (sid < 0) {
		if (sid == -API_ERR_BAD_VALUE || sid == -API_ERR_NO_PROC) {
			return (-POSIX_ESRCH);
		}
		if (sid == -API_ERR_PERM) {
			return (-POSIX_EPERM);
		}
		return (-POSIX_EPERM);
	}
	return ((s64)sid);
}

s64
posix_getpgid(u64 pid_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	process_t *process;
	u32 pid, value;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	process = process_current();
	pid = pid_u != 0 ? (u32)pid_u : (process != NULL ? process->pid : 0);
	process = process_ref(pid);
	if (process == NULL) {
		return (-POSIX_ESRCH);
	}
	event_lock();
	value = process->posix_session.pgid;
	event_unlock();
	process_unref(process);
	return ((s64)value);
}

s64
posix_exit(u64 code, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct process	*proc;
	struct thread	*td;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}

	td = thread_current();
	if (!td) {
		posix_cleanup_process(proc);
		process_exit((int)code);
		return (0);
	}

	/* If this is the last alive thread, exit the whole process */
	if (thread_count_alive(proc) <= 1) {
		posix_cleanup_process(proc);
		process_exit((int)code);
		return (0);
	}

	/* Otherwise just exit this thread */
	thread_exit((int)code);
	return (0);
}

s64
posix_exit_group(u64 code, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*proc;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	proc = process_current();
	if (!proc) {
		return (0);
	}

	posix_cleanup_process(proc);
	process_exit((int)code);
	return (0);
}

static int
posix_wait_status(int code, int flags)
{
	if (flags & PROC_EXIT_KILLED) {
		if (code >= 128 && code < 128 + MAX_SIGNALS) {
			return (code - 128);
		}
		return (SIGKILL);
	}
	return ((code & 0xff) << 8);
}

static u32
posix_wait_target(u64 pid_u)
{
	s64	want;

	want = (s64)pid_u;
	if (want > 0) {
		return ((u32)want);
	}
	return (0);
}

s64
posix_wait4(u64 pid_u, u64 status_u, u64 options, u64 rusage_u, u64 a5, u64 a6,
	registers_t *regs)
{
	struct process	*current;
	entity_id_t	id;
	int		*status;
	u32		pid, ppid, want;
	int		code, flags, pass;

	(void)rusage_u;
	(void)a5;
	(void)a6;
	(void)regs;

	current = process_current();
	if (!current || current->entity == 0) {
		return (-POSIX_ECHILD);
	}

	status = (int *)status_u;
	want = posix_wait_target(pid_u);

	for (pass = 0; pass < POSIX_WAIT_PASSES; pass++) {
		id = process_record_find_child(current->entity, want);
		if (id != 0) {
			if (process_record_read(id, &code, &flags, &pid,
				    &ppid) != 0) {
				return (-POSIX_ECHILD);
			}
			code = posix_wait_status(code, flags);
			if (status != NULL &&
			    copyout(&code, status, sizeof(code)) != 0) {
				return (-POSIX_EFAULT);
			}
			if (process_record_consume(id) != 0) {
				return (-POSIX_ECHILD);
			}
			return ((s64)pid);
		}

		if (process_child_count(current->pid) == 0) {
			return (-POSIX_ECHILD);
		}
		if (options & POSIX_WNOHANG) {
			return (0);
		}
		proc_sleep((void *)current);
	}

	return (-POSIX_ECHILD);
}

static int
posix_user_tid_prepare(u64 address)
{
	if (!is_user_address((void *)address, sizeof(u32))) {
		return (-POSIX_EFAULT);
	}
	if (user_range_fault_in((void *)address, sizeof(u32), 1)) {
		return (0);
	}
	if (vm_cow_fault(address, 0x3) == 0 &&
		user_range_fault_in((void *)address, sizeof(u32), 1)) {
		return (0);
	}
	return (-POSIX_EFAULT);
}

static int
posix_child_tid_write(process_t *child, u64 address, u32 tid)
{
	u64 previous;
	int error;

	if (child == NULL || child->cr3 == 0) {
		return (-POSIX_EFAULT);
	}
	previous = pmap_get_cr3();
	pmap_load(child->cr3);
	error = copyout_process(child, &tid, (void *)address, sizeof(tid));
	pmap_load(previous);
	return (error == 0 ? 0 : -POSIX_EFAULT);
}

static void
posix_reset_caught_signals(process_t *proc)
{
	int	i;

	for (i = 0; i < MAX_POSIX_SIGS; i++) {
		if (proc->sigaction[i].handler == POSIX_SIG_IGN) {
			continue;
		}
		proc->sigaction[i].handler = POSIX_SIG_DFL;
		proc->sigaction[i].mask = 0;
		proc->sigaction[i].flags = 0;
		proc->sigaction[i].restorer = 0;
	}
}

static s64
posix_clone_thread(u64 flags, u64 stack, u64 ptid, u64 ctid, u64 tls,
	registers_t *regs)
{
	process_t	*parent;
	thread_t	*parent_td, *child_td;
	u64		 allowed;

	allowed = POSIX_CLONE_VM | POSIX_CLONE_FS | POSIX_CLONE_FILES |
		  POSIX_CLONE_SIGHAND | POSIX_CLONE_THREAD |
		  POSIX_CLONE_SYSVSEM | POSIX_CLONE_SETTLS |
		  POSIX_CLONE_PARENT_SETTID | POSIX_CLONE_CHILD_CLEARTID |
		  POSIX_CLONE_CHILD_SETTID | POSIX_CLONE_DETACHED;
	if ((flags & ~allowed) != 0 ||
		(flags & (POSIX_CLONE_VM | POSIX_CLONE_FS | POSIX_CLONE_FILES |
				 POSIX_CLONE_SIGHAND)) !=
			(POSIX_CLONE_VM | POSIX_CLONE_FS | POSIX_CLONE_FILES |
				POSIX_CLONE_SIGHAND)) {
		return (-POSIX_EINVAL);
	}
	if (stack == 0 || !is_user_address((void *)(stack - 1), 1)) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_SETTLS) != 0 && tls != 0 &&
		!is_user_address((void *)tls, 1)) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_PARENT_SETTID) != 0 &&
		posix_user_tid_prepare(ptid) != 0) {
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_CHILD_SETTID) != 0 &&
		posix_user_tid_prepare(ctid) != 0) {
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_CHILD_CLEARTID) != 0 && ctid != 0 &&
		!is_user_address((void *)ctid, sizeof(u32))) {
		return (-POSIX_EFAULT);
	}

	parent = process_current();
	parent_td = thread_current();
	if (!parent || !parent_td || !regs) {
		return (-POSIX_EFAULT);
	}

	thread_save_context(parent_td, regs);
	child_td = thread_create_suspended(parent, regs->rip, stack, USER_CS, USER_DS);
	if (!child_td) {
		return (-POSIX_ENOMEM);
	}
	child_td->context = parent_td->context;
	thread_copy_fpu_context(child_td, parent_td);
	child_td->context.rax = 0;
	child_td->context.rsp = stack;
	child_td->fs_base =
		(flags & POSIX_CLONE_SETTLS) != 0 ? tls : parent_td->fs_base;

	if (((flags & POSIX_CLONE_PARENT_SETTID) != 0 &&
	    copyout(&child_td->tid, (void *)ptid, sizeof(child_td->tid)) != 0) ||
	    ((flags & POSIX_CLONE_CHILD_SETTID) != 0 &&
	    copyout(&child_td->tid, (void *)ctid, sizeof(child_td->tid)) != 0)) {
		thread_destroy(child_td);
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_CHILD_CLEARTID) != 0) {
		child_td->tid_address = ctid;
	}

	if (thread_publish(child_td) != 0) {
		thread_destroy(child_td);
		return (-POSIX_EFAULT);
	}
	printk("[POSIX clone] new thread tid=%d PID %d\n", child_td->tid,
		parent->pid);
	return ((s64)child_td->tid);
}

static s64
posix_clone_process(u64 flags, u64 stack, u64 ptid, u64 ctid, u64 tls,
	int exit_signal, registers_t *regs)
{
	process_t	*parent, *child;
	thread_t	*parent_td, *child_td;
	u64		 allowed, child_cr3;
	int		 shared_vm;

	allowed = POSIX_CLONE_PARENT_SETTID | POSIX_CLONE_SETTLS |
		  POSIX_CLONE_CHILD_SETTID | POSIX_CLONE_CHILD_CLEARTID |
		  POSIX_CLONE_CLEAR_SIGHAND;
	shared_vm = (flags & POSIX_CLONE_VM) != 0;
	if (shared_vm || (flags & POSIX_CLONE_VFORK) != 0) {
		if ((flags & (POSIX_CLONE_VM | POSIX_CLONE_VFORK)) !=
			(POSIX_CLONE_VM | POSIX_CLONE_VFORK)) {
			return (-POSIX_EINVAL);
		}
		allowed |= POSIX_CLONE_VM | POSIX_CLONE_VFORK;
	}
	if ((flags & ~allowed) != 0) {
		return (-POSIX_EINVAL);
	}
	if (exit_signal != 0 && exit_signal != SIGCHLD) {
		return (-POSIX_EINVAL);
	}
	if (stack != 0 && !is_user_address((void *)(stack - 1), 1)) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_SETTLS) != 0 && tls != 0 &&
		!is_user_address((void *)tls, 1)) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_PARENT_SETTID) != 0 &&
		posix_user_tid_prepare(ptid) != 0) {
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_CHILD_SETTID) != 0 &&
		posix_user_tid_prepare(ctid) != 0) {
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_CHILD_CLEARTID) != 0 && ctid != 0 &&
		!is_user_address((void *)ctid, sizeof(u32))) {
		return (-POSIX_EFAULT);
	}

	parent = process_current();
	parent_td = thread_current();
	if (!parent || !parent_td || !regs) {
		return (-POSIX_EFAULT);
	}
	child = alloc_process();
	if (!child) {
		return (-POSIX_EAGAIN);
	}
	memset(child, 0, sizeof(process_t));

	child->pid = next_pid++;
	child->ppid = parent->pid;
	child->entry_point = parent->entry_point;
	copy_process_name(child->name, parent->name);
	child->user_stack = stack != 0 ? stack : parent->user_stack;
	child->preferred_cpu = -1;
	child->last_cpu = -1;
	child->brk_min = parent->brk_min;
	child->brk = parent->brk;
	child->kusr_auth = parent->kusr_auth;
	child->uid = parent->uid;
	child->gid = parent->gid;
	child->euid = parent->euid;
	child->egid = parent->egid;
	child->suid = parent->suid;
	child->sgid = parent->sgid;

	if (shared_vm) {
		child->cr3 = parent->cr3;
		child->owns_address_space = 0;
		if (vm_map_init(&child->vm_map, 0, VM_MAP_STACK_END) != 0) {
			process_creation_abort(child);
			return (-POSIX_ENOMEM);
		}
		spin_lock(&parent->vm_map.spin);
		child->vm_map.rb_root = parent->vm_map.rb_root;
		child->vm_map.head = parent->vm_map.head;
		child->vm_map.tail = parent->vm_map.tail;
		child->vm_map.min_addr = parent->vm_map.min_addr;
		child->vm_map.max_addr = parent->vm_map.max_addr;
		child->vm_map.hint = parent->vm_map.hint;
		child->vm_map.pmap_root = parent->vm_map.pmap_root;
		child->vm_map.entry_count = parent->vm_map.entry_count;
		spin_unlock(&parent->vm_map.spin);
	} else {
		child_cr3 = pmap_clone(parent->cr3);
		if (child_cr3 == 0) {
			memset(child, 0, sizeof(process_t));
			return (-POSIX_ENOMEM);
		}
		child->cr3 = child_cr3;
		child->owns_address_space = 1;
		if (vm_map_init(&child->vm_map, 0, VM_MAP_STACK_END) != 0 ||
			vm_map_fork(&parent->vm_map, &child->vm_map) != 0) {
			process_creation_abort(child);
			return (-POSIX_ENOMEM);
		}
	}

	if (api_copy_handles(child, parent) != 0) {
		process_creation_abort(child);
		return (-POSIX_ENOMEM);
	}
	if (posix_copy_fds(child, parent) != 0 ||
		api_session_fork(parent, child) != 0) {
		process_creation_abort(child);
		return (-POSIX_ENOMEM);
	}
	if ((flags & POSIX_CLONE_CLEAR_SIGHAND) != 0) {
		posix_reset_caught_signals(child);
	}
	if (process_image_inherit(child, parent) != 0 ||
	    process_entity_attach(child) != 0) {
		process_creation_abort(child);
		return (-POSIX_ENOMEM);
	}
	scheduler_assign_process(child);

	thread_save_context(parent_td, regs);
	child_td = thread_create_suspended(child, regs->rip, child->user_stack, USER_CS,
		USER_DS);
	if (!child_td) {
		process_creation_abort(child);
		return (-POSIX_ENOMEM);
	}
	child->main_thread = child_td;
	child->cur_thread = child_td;
	child_td->context = parent_td->context;
	thread_copy_fpu_context(child_td, parent_td);
	child_td->context.rax = 0;
	if (stack != 0) {
		child_td->context.rsp = stack;
	}
	child_td->fs_base =
		(flags & POSIX_CLONE_SETTLS) != 0 ? tls : parent_td->fs_base;

	if ((flags & POSIX_CLONE_CHILD_SETTID) != 0 &&
		posix_child_tid_write(child, ctid, child_td->tid) != 0) {
		thread_destroy(child_td);
		process_creation_abort(child);
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_PARENT_SETTID) != 0 &&
	    copyout(&child->pid, (void *)ptid, sizeof(child->pid)) != 0) {
		thread_destroy(child_td);
		process_creation_abort(child);
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_CHILD_CLEARTID) != 0) {
		child_td->tid_address = ctid;
	}
	if (thread_publish(child_td) != 0) {
		thread_destroy(child_td);
		process_creation_abort(child);
		return (-POSIX_EFAULT);
	}
	if ((flags & POSIX_CLONE_VFORK) != 0) {
		while (!child->owns_address_space && !child->reapable) {
			proc_sleep((void *)child);
		}
	}
	return ((s64)child->pid);
}

static s64
posix_clone_common(u64 flags, u64 stack, u64 ptid, u64 ctid, u64 tls,
	int exit_signal, registers_t *regs)
{
	if ((flags & POSIX_CLONE_SIGHAND) != 0 &&
		(flags & POSIX_CLONE_VM) == 0) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_THREAD) != 0 &&
		(flags & POSIX_CLONE_SIGHAND) == 0) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_THREAD) != 0 &&
		(flags & POSIX_CLONE_VFORK) != 0) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_CLEAR_SIGHAND) != 0 &&
		(flags & POSIX_CLONE_SIGHAND) != 0) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_CLONE_THREAD) != 0) {
		if (exit_signal != 0) {
			return (-POSIX_EINVAL);
		}
		return (posix_clone_thread(flags, stack, ptid, ctid, tls,
			regs));
	}
	return (posix_clone_process(flags, stack, ptid, ctid, tls, exit_signal,
		regs));
}

s64
posix_fork(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;

	return (posix_clone_common(0, 0, 0, 0, 0, SIGCHLD, regs));
}

s64
posix_execve(u64 path_u, u64 argv_u, u64 envp_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	process_t	new_as;
	posix_stat_t	st;
	auxv_desc_t	aux;
	struct process	*proc;
	process_image_t	*image;
	thread_t	*td;
	vnode_t		*vn;
	char		*kpath, **kargv, **kenvp;
	u8		*elf_buf;
	u64		new_cr3, old_cr3, entry_point;
	u64		user_stack, new_rsp, argv_addr, envp_addr;
	u64		data_start, data_end;
	size_t		arg_bytes, pointer_bytes;
	u32		elf_size;
	int		argc, envc, i, release_vfork, ret;

	(void)a4;
	(void)a5;
	(void)a6;

	proc = process_current();
	if (!proc || !regs) {
		return (-POSIX_EFAULT);
	}
	td = thread_current();
	release_vfork = !proc->owns_address_space;

	image = NULL;
	kpath = NULL;
	ret = copy_user_string((const char *)path_u, &kpath, EXECVE_MAX_PATH,
		POSIX_ENAMETOOLONG);
	if (ret < 0) {
		return ((s64)ret);
	}

	kargv = NULL;
	kenvp = NULL;
	arg_bytes = 0;
	argc = copy_user_string_array((const char *const *)argv_u, &kargv,
		EXECVE_MAX_ARGS, &arg_bytes);
	if (argc < 0) {
		kmem_free(kpath);
		return ((s64)argc);
	}
	envc = copy_user_string_array((const char *const *)envp_u, &kenvp,
		EXECVE_MAX_ENVP, &arg_bytes);
	if (envc < 0) {
		free_string_array(kargv);
		kmem_free(kpath);
		return ((s64)envc);
	}
	pointer_bytes = ((size_t)argc + (size_t)envc + 2) * sizeof(char *);
	if (arg_bytes > EXECVE_MAX_BYTES - pointer_bytes) {
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_E2BIG);
	}

	vn = NULL;
	if (vfs_resolve(kpath, &vn) != 0 || vn == NULL) {
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_ENOENT);
	}
	if (!vnode_can_exec(vn)) {
		vnode_release(vn);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_EACCES);
	}

	if (vn->type == VDIR) {
		vnode_release(vn);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_EISDIR);
	}

	if (vnode_stat(vn, &st) != 0) {
		vnode_release(vn);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_EIO);
	}

	if (st.st_size == 0) {
		vnode_release(vn);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_ENOEXEC);
	}

	elf_size = (u32)st.st_size;
	elf_buf = (u8 *)kmem_alloc(elf_size);
	if (!elf_buf) {
		vnode_release(vn);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_ENOMEM);
	}

	{
		u32	total;
		int	nr;

		nr = vnode_read(vn, elf_buf, elf_size, 0);
		if (nr < 0) {
			vnode_release(vn);
			kmem_free(elf_buf);
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return (-POSIX_EIO);
		}
		total = (u32)nr;

		if (total != elf_size) {
			vnode_release(vn);
			kmem_free(elf_buf);
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return (-POSIX_EIO);
		}
		ret = process_image_create(vn, kargv, (u32)argc, &image);
		vnode_release(vn);
		if (ret != 0) {
			kmem_free(elf_buf);
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return ((s64)ret);
		}
	}

	data_start = 0;
	data_end = 0;
	memset(&new_as, 0, sizeof(new_as));

	new_cr3 = pmap_create();
	if (!new_cr3) {
		process_image_release(image);
		kmem_free(elf_buf);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_ENOMEM);
	}

	old_cr3 = pmap_get_cr3();
	new_as.cr3 = new_cr3;
	new_as.owns_address_space = 1;
	if (vm_map_init(&new_as.vm_map, 0, VM_MAP_STACK_END) != 0) {
		pmap_destroy(new_cr3);
		process_image_release(image);
		kmem_free(elf_buf);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_ENOMEM);
	}
	vm_map_hint_set(&new_as.vm_map, MMAP_BASE);
	pmap_load(new_cr3);

	{
		elf_loadinfo_t	li;

		entry_point = elf_load_full(elf_buf, elf_size, &li);
		if (entry_point == 0) {
			kmem_free(elf_buf);
			pmap_load(old_cr3);
			pmap_destroy(new_cr3);
			process_image_release(image);
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return (-POSIX_ENOEXEC);
		}

		data_start = li.data_start;
		data_end = li.data_end;
		if (data_end == 0 && li.load_addr_max != 0) {
			data_end = (li.load_addr_max + PAGE_SIZE - 1) &
				   ~(PAGE_SIZE - 1);
			data_start = 0;
		}

		aux.at_phdr = li.phdr_vaddr;
		aux.at_phent = li.phent;
		aux.at_phnum = li.phnum;
		aux.at_entry = li.entry;
		aux.at_base = 0;
		aux.at_pagesz = PAGE_SIZE;
		aux.at_uid = proc->uid;
		aux.at_euid = proc->euid;
		aux.at_gid = proc->gid;
		aux.at_egid = proc->egid;
		aux.at_secure =
			proc->uid != proc->euid || proc->gid != proc->egid;
		aux.execfn = kpath;

		if (li.interp_off != 0 && li.interp_len != 0) {
			char	interp_path[256];
			u64	ilen;
			u8	*interp_buf;
			u64	interp_entry;
			u32	interp_size;
			int	ierr;

			ilen = li.interp_len;
			if (ilen > sizeof(interp_path)) {
				ilen = sizeof(interp_path);
			}
			memcpy(interp_path, (char *)elf_buf + li.interp_off,
				ilen);
			interp_path[ilen - 1] = '\0';
			kmem_free(elf_buf);
			elf_buf = NULL;

			interp_buf = NULL;
			interp_size = 0;
			/* Keep blocking VFS I/O in the current process's map. */
			pmap_load(old_cr3);
			ierr = execve_read_file(interp_path, &interp_buf,
				&interp_size);
			if (ierr < 0) {
				pmap_load(old_cr3);
				pmap_destroy(new_cr3);
				process_image_release(image);
				free_string_array(kargv);
				free_string_array(kenvp);
				kmem_free(kpath);
				return ((s64)ierr);
			}

			pmap_load(new_cr3);
			interp_entry = elf_load_interp(interp_buf, interp_size,
				ELF_INTERP_BASE);
			kmem_free(interp_buf);
			if (interp_entry == 0) {
				pmap_load(old_cr3);
				pmap_destroy(new_cr3);
				process_image_release(image);
				free_string_array(kargv);
				free_string_array(kenvp);
				kmem_free(kpath);
				return (-POSIX_ENOEXEC);
			}

			aux.at_base = ELF_INTERP_BASE;
			entry_point = interp_entry;
		} else {
			kmem_free(elf_buf);
			elf_buf = NULL;
		}
	}

	user_stack = allocate_execve_stack(&new_as);
	if (user_stack == 0) {
		pmap_load(old_cr3);
		pmap_destroy(new_cr3);
		process_image_release(image);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-POSIX_ENOMEM);
	}

	{
		int	err;
		err = build_execve_stack(&new_as, kargv, argc, kenvp, envc,
			&aux, &new_rsp, &argv_addr, &envp_addr);
		if (err < 0) {
			vm_map_free_all(&new_as.vm_map);
			pmap_load(old_cr3);
			pmap_destroy(new_cr3);
			process_image_release(image);
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return ((s64)err);
		}
	}

	free_string_array(kargv);
	free_string_array(kenvp);

	if (data_end != 0 &&
	    register_data_bss(&new_as, data_start, data_end) != 0) {
		vm_map_free_all(&new_as.vm_map);
		pmap_load(old_cr3);
		pmap_destroy(new_cr3);
		process_image_release(image);
		kmem_free(kpath);
		return (-POSIX_ENOMEM);
	}

	pmap_load(old_cr3);

	if (proc->owns_address_space && proc->cr3) {
		u64	dead_cr3;

		if (thread_count_alive(proc) > 1 ||
		    (tlb_active_cpus(proc->cr3) & ~(1U << pcpu_id())) != 0) {
			vm_map_free_all_in(&new_as.vm_map, new_cr3);
			pmap_destroy(new_cr3);
			process_image_release(image);
			kmem_free(kpath);
			return (-POSIX_EBUSY);
		}
		dead_cr3 = proc->cr3;
		vm_map_free_all_in(&proc->vm_map, dead_cr3);
		pmap_load(new_cr3);
		pmap_destroy(dead_cr3);
	} else {
		pmap_load(new_cr3);
	}

	proc->vm_map = new_as.vm_map;
	memset(&new_as.vm_map, 0, sizeof(new_as.vm_map));
	proc->cr3 = new_cr3;
	proc->entry_point = entry_point;
	proc->user_stack = user_stack;
	proc->owns_address_space = 1;
	proc->kusr_auth = 0;
	proc->suid = proc->euid;
	proc->sgid = proc->egid;
	if (td != NULL) {
		td->tid_address = 0;
	}

	process_image_replace(proc, image);
	image = NULL;
	copy_process_name(proc->name, kpath);
	kmem_free(kpath);

	for (i = 0; i < MAX_POSIX_FDS; i++) {
		if (proc->posix_fds[i].used && proc->posix_fds[i].cloexec) {
			posix_fd_release(proc, &proc->posix_fds[i]);
		}
	}

	posix_reset_caught_signals(proc);

	regs->rip = entry_point;
	regs->rsp = new_rsp;
	regs->rdi = (u64)argc;
	regs->rsi = argv_addr;
	regs->rdx = envp_addr;
	regs->rax = 0;
	regs->rbx = 0;
	regs->rcx = 0;
	regs->rbp = 0;
	regs->r8 = 0;
	regs->r9 = 0;
	regs->r10 = 0;
	regs->r11 = 0x202;
	regs->r12 = 0;
	regs->r13 = 0;
	regs->r14 = 0;
	regs->r15 = 0;

	if (data_end != 0) {
		proc->brk_min = data_end;
		proc->brk = data_end;
	}
	if (release_vfork) {
		proc_wakeup((void *)proc);
	}

	return (0);
}

s64
posix_kill(u64 pid_u, u64 sig_u, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	int result;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;
	if (sig_u > MAX_POSIX_SIGS) {
		return (-POSIX_EINVAL);
	}
	result = process_signal_user((u32)pid_u, (int)sig_u);
	if (result == -API_ERR_NO_PROC) {
		return (-POSIX_ESRCH);
	}
	if (result == -API_ERR_PERM) {
		return (-POSIX_EPERM);
	}
	return (result);
}

s64
posix_uname(u64 buf_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_utsname_t value;
	posix_utsname_t	*buf;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	buf = &value;
	memset(buf, 0, sizeof(posix_utsname_t));

	cm_get_string_default(0, "SYSTEM", "Os", "SysName", buf->sysname,
		sizeof(buf->sysname), "otsos2");
	cm_get_string_default(0, "SYSTEM", "Os", "NodeName", buf->nodename,
		sizeof(buf->nodename), "localhost");
	cm_get_string_default(0, "SYSTEM", "Os", "Release", buf->release,
		sizeof(buf->release), "0.0.0");
	cm_get_string_default(0, "SYSTEM", "Os", "Version", buf->version,
		sizeof(buf->version), "unknown");
	cm_get_string_default(0, "SYSTEM", "Os", "Machine", buf->machine,
		sizeof(buf->machine), "x86_64");
	cm_get_string_default(0, "SYSTEM", "Os", "DomainName", buf->domainname,
		sizeof(buf->domainname), "localdomain");

	return (copyout(&value, (void *)buf_u, sizeof(value)) == 0 ?
	    0 : -POSIX_EFAULT);
}

static volatile int	nanosleep_channel;

s64
posix_nanosleep(u64 req_u, u64 rem_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	return (posix_clock_nanosleep(POSIX_CLOCK_REALTIME, 0, req_u, rem_u, a5,
		a6, regs));
}

s64
posix_clone(u64 flags_u, u64 stack, u64 ptid, u64 ctid, u64 tls, u64 a6,
	registers_t *regs)
{
	u64		flags;
	int		exit_signal;

	(void)a6;

	exit_signal = (int)(flags_u & 0xff);
	flags = flags_u & ~0xffULL;
	return (posix_clone_common(flags, stack, ptid, ctid, tls, exit_signal,
		regs));
}

s64
posix_clone3(u64 args_u, u64 size_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_clone_args_t	args;
	u64			stack;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;

	if (size_u < POSIX_CLONE_ARGS_MIN_SIZE) {
		return (-POSIX_EINVAL);
	}
	if (size_u > POSIX_CLONE_ARGS_SIZE) {
		return (-POSIX_E2BIG);
	}
	if (!user_range_fault_in((void *)args_u, (size_t)size_u, 0)) {
		return (-POSIX_EFAULT);
	}
	memset(&args, 0, sizeof(args));
	if (copyin((void *)args_u, &args, (size_t)size_u) != 0) {
		return (-POSIX_EFAULT);
	}

	if ((args.flags & POSIX_CLONE_DETACHED) != 0) {
		return (-POSIX_EINVAL);
	}
	if (args.pidfd != 0 || args.set_tid != 0 || args.set_tid_size != 0 ||
		args.cgroup != 0) {
		return (-POSIX_EINVAL);
	}
	if (args.exit_signal != 0 && args.exit_signal != SIGCHLD) {
		return (-POSIX_EINVAL);
	}
	if ((args.stack == 0) != (args.stack_size == 0)) {
		return (-POSIX_EINVAL);
	}
	stack = 0;
	if (args.stack != 0) {
		if (args.stack > ~0ULL - args.stack_size ||
			!is_user_address((void *)args.stack,
				(size_t)args.stack_size)) {
			return (-POSIX_EINVAL);
		}
		stack = args.stack + args.stack_size;
	}

	return (posix_clone_common(args.flags, stack, args.parent_tid,
		args.child_tid, args.tls, (int)args.exit_signal, regs));
}

s64
posix_gettid(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	struct thread	*td;

	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	td = thread_current();
	if (!td) {
		return (0);
	}
	return ((s64)td->tid);
}

static int
posix_futex_descriptor(u64 address)
{
	posix_fd_t prepared;
	process_t *process;
	vnode_t *vnode;
	u64 entity;
	int error, fd;

	process = process_current();
	entity = futex_observer_create(address, &error);
	if (entity == 0) {
		return (posix_errno_from_api(error));
	}
	vnode = posix_io_vnode_create(entity,
	    ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE);
	entity_release(entity);
	if (vnode == NULL) {
		return (-POSIX_ENOMEM);
	}
	memset(&prepared, 0, sizeof(prepared));
	prepared.vnode = vnode;
	prepared.flags = POSIX_O_RDWR;
	prepared.used = 1;
	prepared.entity = posix_file_install(vnode, prepared.flags);
	if (prepared.entity == 0) {
		vnode_release(vnode);
		return (-POSIX_ENOMEM);
	}
	error = posix_fd_publish(process, &prepared, 1, &fd);
	if (error != 0) {
		posix_fd_release(process, &prepared);
		return (error);
	}
	return (fd);
}

s64
posix_futex(u64 uaddr_u, u64 op_u, u64 val_u, u64 timeout, u64 uaddr2, u64 val3,
	registers_t *regs)
{
	struct {
		s64 seconds, nanoseconds;
	} interval;
	u64		uaddr;
	s64 milliseconds;
	u32		val;
	int		op, private;

	(void)uaddr2;
	(void)val3;
	(void)regs;

	uaddr = uaddr_u;
	op = (int)op_u & ~FUTEX_PRIVATE_FLAG;
	private = (op_u & FUTEX_PRIVATE_FLAG) != 0;
	val = (u32)val_u;

	if ((uaddr & (sizeof(u32) - 1)) != 0) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)uaddr, sizeof(u32))) {
		return (-POSIX_EFAULT);
	}

	switch (op) {
	case FUTEX_FD:
		if (private || val != 0) {
			return (-POSIX_ENOSYS);
		}
		return (posix_futex_descriptor(uaddr));
	case FUTEX_WAIT:
		milliseconds = -1;
		if (timeout != 0) {
			if (!is_user_address((void *)timeout, sizeof(interval)) ||
			    !user_range_fault_in((void *)timeout,
			    sizeof(interval), 0)) {
				return (-POSIX_EFAULT);
			}
			if (copyin((void *)timeout, &interval,
			    sizeof(interval)) != 0) {
				return (-POSIX_EFAULT);
			}
			if (interval.seconds < 0 || interval.nanoseconds < 0 ||
			    interval.nanoseconds >= 1000000000) {
				return (-POSIX_EINVAL);
			}
			milliseconds = interval.seconds >
			    (0x7fffffffffffffffLL - 1000) / 1000 ?
			    0x7fffffffffffffffLL : interval.seconds * 1000 +
			    (interval.nanoseconds + 999999) / 1000000;
		}
		return ((s64)futex_wait_timeout(uaddr, val, private,
		    milliseconds));

	case FUTEX_WAKE:
		if ((s32)val < 0) {
			return (-POSIX_EINVAL);
		}
		if (private) {
			return ((s64)futex_wake_private(uaddr, val));
		}
		return ((s64)futex_wake(uaddr, val));

	default:
		printk("[POSIX futex] unsupported op=%d\n", (int)op_u);
		return (-POSIX_ENOSYS);
	}
}

s64
posix_set_tid_address(u64 tidptr_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct thread	*td;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	td = thread_current();
	if (!td) {
		return (-POSIX_EFAULT);
	}

	td->tid_address = tidptr_u;
	return ((s64)td->tid);
}

#define	MSR_FS_BASE	0xC0000100
#define	MSR_KERNEL_GS_BASE_USER	0xC0000102

static inline u64
posix_rdmsr(u32 msr)
{
	u32	low, high;

	__asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
	return (((u64)high << 32) | low);
}

static inline void
posix_wrmsr(u32 msr, u64 value)
{
	u32	low, high;

	low = (u32)value;
	high = (u32)(value >> 32);
	__asm__ volatile("wrmsr" : : "c"(msr), "a"(low), "d"(high));
}

#define	ARCH_SET_FS	0x1002
#define	ARCH_GET_FS	0x1003
#define	ARCH_SET_GS	0x1001
#define	ARCH_GET_GS	0x1004

s64
posix_arch_prctl(u64 code, u64 addr, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct thread	*td;
	u64 value;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	td = thread_current();
	if (!td) {
		return (-POSIX_EFAULT);
	}

	switch (code) {
	case ARCH_SET_FS:
		if (addr != 0 && !is_user_address((void *)addr, 1)) {
			return (-POSIX_EPERM);
		}
		posix_wrmsr(MSR_FS_BASE, addr);
		td->fs_base = addr;
		return (0);

	case ARCH_GET_FS:
		if (!is_user_address((void *)addr, sizeof(u64))) {
			return (-POSIX_EFAULT);
		}
		value = posix_rdmsr(MSR_FS_BASE);
		if (copyout(&value, (void *)addr, sizeof(value)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);

	case ARCH_SET_GS:
		if (addr != 0 && !is_user_address((void *)addr, 1)) {
			return (-POSIX_EPERM);
		}
		posix_wrmsr(MSR_KERNEL_GS_BASE_USER, addr);
		return (0);

	case ARCH_GET_GS:
		if (!is_user_address((void *)addr, sizeof(u64))) {
			return (-POSIX_EFAULT);
		}
		value = posix_rdmsr(MSR_KERNEL_GS_BASE_USER);
		if (copyout(&value, (void *)addr, sizeof(value)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);

	default:
		return (-POSIX_EINVAL);
	}
}
s64
posix_getrandom(u64 buf_u, u64 buflen, u64 flags, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	if (flags & ~3) {
		return (-POSIX_EINVAL);
	}
	if (buflen == 0) {
		return (0);
	}
	if (!is_user_address((void *)buf_u, buflen)) {
		return (-POSIX_EFAULT);
	}

	return ((s64)api_sys_random((u8 *)buf_u, (u32)buflen));
}

s64
posix_time(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs)
{
	(void)a1;
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	return ((s64)time_second);
}

s64
posix_gettimeofday(u64 tv_u, u64 tz_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct bintime	bt;
	struct {
		long	tv_sec;
		long	tv_usec;
	} tv;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	bintime(&bt);

	if (tv_u != 0) {
		tv.tv_sec = (long)bt.sec;
		tv.tv_usec = (long)bintime_frac_to_usec(bt.frac);
		if (copyout(&tv, (void *)tv_u, sizeof(tv)) != 0) {
			return (-POSIX_EFAULT);
		}
	}

	(void)tz_u;
	return (0);
}

s64
posix_clock_gettime(u64 clock_id, u64 tp_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct bintime	bt;
	struct {
		long	tv_sec;
		long	tv_nsec;
	} tp;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	if (clock_id == POSIX_CLOCK_REALTIME) {
		bintime(&bt);
	} else if (clock_id == POSIX_CLOCK_MONOTONIC) {
		binuptime(&bt);
	} else {
		return (-POSIX_EINVAL);
	}

	if (tp_u == 0) {
		return (-POSIX_EFAULT);
	}
	tp.tv_sec = (long)bt.sec;
	tp.tv_nsec = (long)bintime_frac_to_nsec(bt.frac);
	return (copyout(&tp, (void *)tp_u, sizeof(tp)) == 0 ?
	    0 : -POSIX_EFAULT);
}

s64
posix_clock_nanosleep(u64 clock_id, u64 flags, u64 req_u, u64 rem_u, u64 a5,
	u64 a6, registers_t *regs)
{
	struct {
		long	tv_sec;
		long	tv_nsec;
	} req;
	struct thread	*td;
	u64		ns;
	u64		ms;
	u64		target_ticks;

	(void)rem_u;
	(void)a5;
	(void)a6;
	(void)regs;

	if (clock_id != POSIX_CLOCK_REALTIME &&
		clock_id != POSIX_CLOCK_MONOTONIC) {
		return (-POSIX_EINVAL);
	}

	if (req_u == 0) {
		return (-POSIX_EFAULT);
	}
	if (copyin((void *)req_u, &req, sizeof(req)) != 0) {
		return (-POSIX_EFAULT);
	}

	if (req.tv_sec < 0 || req.tv_nsec < 0 ||
		(u64)req.tv_nsec >= NSEC_PER_SEC) {
		return (-POSIX_EINVAL);
	}

	ns = (u64)req.tv_sec * NSEC_PER_SEC + (u64)req.tv_nsec;
	ms = ns / 1000000ULL;
	if (ms == 0) {
		return (0);
	}

	td = thread_current();
	if (!td) {
		return (-POSIX_EINTR);
	}

	if (flags & POSIX_CLOCK_TIMER_ABSTIME) {
		u64	boot_epoch;

		boot_epoch = time_second - time_uptime;
		if ((u64)req.tv_sec < boot_epoch) {
			return (0);
		}
		ns = ((u64)req.tv_sec - boot_epoch) * NSEC_PER_SEC +
		     (u64)req.tv_nsec;
		ms = ns / 1000000ULL;
	}

	target_ticks = timer_get_ticks() + ms;
	if (target_ticks < timer_get_ticks()) {
		target_ticks = timer_get_ticks();
	}

	td->sleep_target_ticks = target_ticks;
	proc_sleep((void *)&nanosleep_channel);

	return (0);
}

s64
posix_times(u64 buf_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	struct {
		long	tms_utime;
		long	tms_stime;
		long	tms_cutime;
		long	tms_cstime;
	} buf;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	if (buf_u == 0) {
		return (0);
	}
	buf.tms_utime = 0;
	buf.tms_stime = 0;
	buf.tms_cutime = 0;
	buf.tms_cstime = 0;
	return (copyout(&buf, (void *)buf_u, sizeof(buf)) == 0 ?
	    0 : -POSIX_EFAULT);
}
