/* !DEFINES!

$define %func syscall_entry as procedure with args void
$define %func wrmsr as procedure with args u32 msr, u64 value
$define %func rdmsr as function with args u32 msr
$define %func syscall_init as procedure with args void
$define %func syscall_is_initialized as function with args void
$define %func syscall_kevent as function with args const void *user_args
$define %func syscall_handler as procedure with args registers_t *regs

*/

/* !SPACE!

$space %export syscall_entry
$space %internal wrmsr
$space %internal rdmsr
$space %export syscall_init
$space %export syscall_is_initialized
$space %internal syscall_kevent
$space %export syscall_handler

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

#include <kernel/gdt.h>
#include <kernel/interrupts/trap.h>
#include <kernel/api/api.h>
#include <kernel/io/io.h>
#include <kernel/api/session.h>
#include <kernel/api/shm.h>
#include <kernel/api/posix/posix.h>
#include <kernel/api/signal.h>
#include <kernel/apc.h>
#include <kernel/event/event.h>
#include <kernel/ipc/ipc.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/syscall.h>
#include <kernel/trace/trace.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <mlibc/stdio.h>
#include <kernel/useraddr.h>
#include <mm/kmem.h>

#define MSR_EFER 0xC0000080
#define MSR_STAR 0xC0000081
#define MSR_LSTAR 0xC0000082
#define MSR_SFMASK 0xC0000084

extern void
syscall_entry(void);
static int syscall_initialized = 0;

static inline void
wrmsr(u32 msr, u64 value)
{
	u32 low, high;

	low = value & 0xFFFFFFFF;
	high = value >> 32;
	__asm__ volatile("wrmsr" : : "c"(msr), "a"(low), "d"(high));
}

static inline u64
rdmsr(u32 msr)
{
	u32 low, high;
	__asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
	return (((u64)high << 32) | low);
}

void
syscall_init(void)
{
	u64 efer, star;

	/* 1. Enable SCE (System Call Extensions) in EFER */
	efer = rdmsr(MSR_EFER);
	wrmsr(MSR_EFER, efer | 1);

	/* 2. Configure STAR register
   * STAR[47:32] = Kernel CS/SS base  (0x08 -> KCODE=0x08, KDATA=0x10)
   * STAR[63:48] = User CS/SS base    (0x10 -> UDATA=0x18, UCODE=0x20)
   */
	star = ((u64)GDT_KERNEL_CODE << 32) | ((u64)GDT_KERNEL_DATA << 48);
	wrmsr(MSR_STAR, star);

	/* 3. Set LSTAR to our entry point */
	wrmsr(MSR_LSTAR, (u64)syscall_entry);

	/* 4. Configure SFMASK (RFLAGS mask)
   * Mask IF (interrupts), TF (trap), etc.
   */
	wrmsr(MSR_SFMASK, 0x44700); /* IF, TF, DF, NT and AC. */

	printk("[SYSCALL] syscall/sysret initialized\n");
	syscall_initialized = 1;
}

int
syscall_is_initialized(void)
{
	return (syscall_initialized);
}

static int
syscall_kevent(const void *user_args)
{
	struct {
		int kq_idx;
		struct kevent *changelist;
		int nchanges;
		struct kevent *eventlist;
		int nevents;
		s64 timeout_ms;
	} args;
	io_request_t request;
	struct kevent *changes, *events;
	size_t change_size, event_size;
	int result;

	if (copyin(user_args, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (args.nchanges < 0 || args.nevents < 0 || args.timeout_ms < -1) {
		return (-API_ERR_BAD_VALUE);
	}
	change_size = (size_t)args.nchanges * sizeof(*changes);
	event_size = (size_t)args.nevents * sizeof(*events);
	changes = NULL;
	events = NULL;
	(void)io_request_init(&request, IO_OP_QUERY, NULL, 0, 0, -1);
	result = io_request_begin(&request);
	if (result != 0) {
		return (result);
	}
	if (change_size != 0) {
		changes = kmem_alloc(change_size);
		if (changes == NULL) {
			result = -API_ERR_NO_MEMORY;
			goto out;
		}
		if (copyin(args.changelist, changes, change_size) != 0) {
			result = -API_ERR_BAD_ADDR;
			goto out;
		}
	}
	if (event_size != 0) {
		if (!user_range_fault_in(args.eventlist, event_size, 1)) {
			result = -API_ERR_BAD_ADDR;
			goto out;
		}
		events = kmem_calloc(1, event_size);
		if (events == NULL) {
			result = -API_ERR_NO_MEMORY;
			goto out;
		}
	}
	result = kevent_process(args.kq_idx, changes, args.nchanges,
	    events, args.nevents, args.timeout_ms);
	if (result > 0 && copyout(events, args.eventlist,
	    (size_t)result * sizeof(*events)) != 0) {
		result = -API_ERR_BAD_ADDR;
	}
out:
	kmem_free(events);
	kmem_free(changes);
	io_request_end(&request);
	return (result);
}

void
syscall_handler(registers_t *regs)
{
	process_t *cur_proc;
	u64 syscall_number, arg1, arg2, arg3, arg4, arg5, arg6, trace_start;
	int apc_context;

	syscall_number = regs->rax;
	arg1 = regs->rdi;
	arg2 = regs->rsi;
	arg3 = regs->rdx;
	arg4 = regs->r10;
	arg5 = regs->r8;
	arg6 = regs->r9;
	trace_start = trace_syscall_enter(regs);

	if (syscall_number == CALL_PERSONALITY) {
		process_t *proc;
		u64 old_personality, new_personality;

		proc = process_current();
		if (!proc) {
			regs->rax = (u64)(-API_ERR_BAD_VALUE);
			trace_syscall_exit(regs, syscall_number, regs->rax,
				trace_start);
			return;
		}
		new_personality = arg1;
		if (new_personality != PERSONALITY_OTSOS &&
		    new_personality != PERSONALITY_POSIX) {
			regs->rax = (u64)(-API_ERR_BAD_VALUE);
		} else {
			old_personality = (u64)__atomic_exchange_n(
			    &proc->personality, (int)new_personality,
			    __ATOMIC_ACQ_REL);
			regs->rax = old_personality;
		}
		io_thread_finish_retirement();
		trace_syscall_exit(regs, syscall_number, regs->rax,
			trace_start);
		return;
	}

	cur_proc = process_current();
	if (cur_proc) {
		if (__atomic_load_n(&cur_proc->personality, __ATOMIC_ACQUIRE) ==
		    PERSONALITY_POSIX) {
			posix_syscall_handler(regs);
			io_thread_finish_retirement();
			posix_signal_deliver(cur_proc, regs);
			apc_deliver(thread_current(), regs, APC_AT_SYSCALL);
			trace_syscall_exit(regs, syscall_number, regs->rax,
				trace_start);
			return;
		}
	}
	apc_context = APC_AT_SYSCALL;

	switch (syscall_number) {
	case CALL_IO_REQUEST:
		regs->rax = (u64)api_io_request((struct api_io_request *)arg1);
		break;
	case CALL_IO_STANDARD:
		regs->rax =
			(u64)api_io_standard((struct api_io_standard *)arg1);
		break;
	case CALL_INPUT_READ:
		regs->rax = (u64)api_input_read((struct api_key_event *)arg1,
			(u32)arg2, (u32)arg3);
		break;
	case CALL_INPUT_POLL:
		regs->rax = (u64)api_input_poll();
		break;
	case CALL_INPUT_FLUSH:
		regs->rax = (u64)api_input_flush();
		break;
	case CALL_DATA_OPEN:
		regs->rax = (u64)api_data_open((const char *)arg1, (int)arg2);
		break;
	case CALL_DATA_CLOSE:
		regs->rax = (u64)api_data_close((int)arg1);
		break;
	case CALL_DATA_READ:
		regs->rax =
			(u64)api_data_read((int)arg1, (void *)arg2, (u32)arg3);
		break;
	case CALL_DATA_WRITE:
		regs->rax = (u64)api_data_write((int)arg1, (const void *)arg2,
			(u32)arg3);
		break;
	case CALL_DATA_SEEK:
		regs->rax =
			(u64)api_data_seek((int)arg1, (long)arg2, (int)arg3);
		break;
	case CALL_DATA_PIPE:
		regs->rax = (u64)api_data_pipe((int *)arg1);
		break;
	case CALL_DATA_DIR:
		regs->rax = (u64)api_data_dir((u32)arg1, (const char *)arg2,
			(const char *)arg3);
		break;
	case CALL_FS_CHDIR:
		regs->rax = (u64)api_fs_chdir((const char *)arg1);
		break;
	case CALL_FS_GETCWD:
		regs->rax = (u64)api_fs_getcwd((char *)arg1, (u32)arg2);
		break;
	case CALL_FS_LISTDIR:
		regs->rax = (u64)api_fs_listdir((const char *)arg1,
			(struct api_dirent *)arg2, (u32)arg3);
		break;
	case CALL_FS_LISTDIR_AT:
		regs->rax = (u64)api_fs_listdir_at((const char *)arg1,
			(u32)arg2, (struct api_dirent *)arg3, (u32)arg4);
		break;
	case CALL_FS_TRANSACTION:
		regs->rax = (u64)api_fs_transaction((u32)arg1,
		    (const char *)arg2);
		break;
	case CALL_FS_STAT:
		regs->rax = (u64)api_fs_stat((const char *)arg1,
			(struct api_fs_stat *)arg2, (u32)arg3);
		break;
	case CALL_FS_SETATTR:
		regs->rax = (u64)api_fs_setattr((const char *)arg1,
			(const struct api_fs_attr *)arg2);
		break;
	case CALL_FS_RENAME:
		regs->rax = (u64)api_fs_rename((const char *)arg1,
			(const char *)arg2);
		break;
	case CALL_FS_UNLINK:
		regs->rax = (u64)api_fs_unlink((const char *)arg1);
		break;
	case CALL_FS_LINKNEW:
		regs->rax = (u64)api_fs_linknew((const char *)arg1,
			(const char *)arg2, (u32)arg3);
		break;
	case CALL_FS_LINKGO:
		regs->rax = (u64)api_fs_linkgo((const char *)arg1, (char *)arg2,
			(u32)arg3);
		break;
	case CALL_FS_MNT:
		regs->rax =
			(u64)api_fs_mnt((const char *)arg1, (const char *)arg2,
				(const char *)arg3, arg4, (const void *)arg5);
		break;
	case CALL_FS_UMNT:
		regs->rax = (u64)api_fs_umnt((const char *)arg1, arg2);
		break;
	case CALL_MEM_MAP:
		regs->rax = (u64)api_mem_map((const void *)arg1);
		break;
	case CALL_MEM_UNMAP:
		regs->rax = (u64)api_mem_unmap((void *)arg1, arg2);
		break;
	case CALL_SHM_GET:
		regs->rax = (u64)api_shm_get((struct api_shmget_args *)arg1);
		break;
	case CALL_SHM_MAP:
		regs->rax = (u64)api_shm_map((struct api_shmmap_args *)arg1);
		break;
	case CALL_SHM_CTL:
		regs->rax =
			(u64)api_shm_ctl((int)arg1, (int)arg2, (void *)arg3);
		break;
	case CALL_PROC_CLONE:
		regs->rax = (u64)api_proc_clone(arg1, arg2, arg3, regs);
		break;
	case CALL_PROC_COPY:
		regs->rax = (u64)api_proc_copy(regs);
		break;
	case CALL_PROC_SPAWN:
		regs->rax = (u64)api_proc_spawn(
			(const struct api_proc_spawn_args *)arg1);
		break;
	case CALL_PROC_EXIT: {
		process_t *proc;

		proc = process_current();
		if (proc && thread_count_alive(proc) > 1) {
			api_thread_exit((int)arg1);
		} else {
			process_exit((int)arg1);
		}
		break;
	}
	case CALL_PROC_WAIT:
		regs->rax = (u64)api_proc_wait((int *)arg1);
		break;
	case CALL_PROC_TRYWAIT:
		regs->rax = (u64)api_proc_trywait((int *)arg1);
		break;
	case CALL_PROC_OPEN:
		regs->rax = (u64)api_proc_open((u32)arg1);
		break;
	case CALL_PROC_CLOSE:
		regs->rax = (u64)api_proc_close((int)arg1);
		break;
	case CALL_PROC_EXITCODE:
		regs->rax = (u64)api_proc_exitcode((int)arg1, (int *)arg2);
		break;
	case CALL_PROC_WAITH:
		regs->rax = (u64)api_proc_waith((int)arg1, (int *)arg2);
		break;
	case CALL_PROC_NOTIFY:
		regs->rax = (u64)api_proc_notify((int)arg1, (int)arg2);
		break;
	case CALL_PROC_UPCALL:
		regs->rax = (u64)api_proc_upcall(arg1, (int)arg2);
		break;
	case CALL_APC_RETURN: {
		int apc_ret;

		apc_ret = apc_return(thread_current(), regs);
		if (apc_ret != 0) {
			regs->rax = (u64)apc_ret;
		}
		return;
	}
	case CALL_APC_ALERT:
		regs->rax = (u64)api_apc_alert((u64)arg1);
		apc_context |= APC_AT_ALERTABLE;
		break;
	case CALL_APC_QUEUE:
		regs->rax = (u64)api_apc_queue((u32)arg1, arg2, arg3);
		break;
	case CALL_PROC_KILL:
		regs->rax = process_signal_user((u32)arg1, (int)arg2);
		break;
	case CALL_PROC_LIST:

		regs->rax = (u64)api_proc_list((struct api_proc_info *)arg1,
			(u32)arg2);
		break;
	case CALL_KUSR_AUTH:
		regs->rax = (u64)api_kusr_auth((const char *)arg1);
		break;
	case CALL_SYS_INFO:
		regs->rax = (u64)api_info((struct api_sysinfo *)arg1);
		break;
	case CALL_SYS_MEMINFO:
		regs->rax = (u64)api_meminfo((struct api_meminfo *)arg1);
		break;
	case CALL_SYS_KMEMINFO:
		regs->rax = (u64)api_kmeminfo((struct api_kmeminfo *)arg1);
		break;
	case CALL_DRM_CALL:
		regs->rax = (u64)api_drm_call(arg1, (void *)arg2);
		break;
	case CALL_EVENT_KQUEUE:
		regs->rax = (u64)kqueue_create();
		break;
	case CALL_EVENT_KEVENT:
		regs->rax = (u64)syscall_kevent((const void *)arg2);
		break;
	case CALL_EVENT_CLOSE:
		regs->rax = (u64)kqueue_destroy((int)arg1);
		break;
	case CALL_NET_OPEN:
		regs->rax = (u64)api_net_open((int)arg1, (int)arg2, (u32)arg3);
		break;
	case CALL_NET_BIND:
		regs->rax = (u64)api_net_bind((int)arg1,
			(const struct api_net_addr *)arg2);
		break;
	case CALL_NET_CONNECT:
		regs->rax = (u64)api_net_connect((int)arg1,
			(const struct api_net_addr *)arg2);
		break;
	case CALL_NET_SEND:
		regs->rax = (u64)api_net_send((int)arg1,
			(const struct api_net_msg *)arg2);
		break;
	case CALL_NET_RECV:
		regs->rax = (u64)api_net_recv((int)arg1,
			(struct api_net_msg *)arg2);
		break;
	case CALL_NET_CTL:
		regs->rax =
			(u64)api_net_ctl((int)arg1, (int)arg2, (void *)arg3);
		break;
	case CALL_NET_LISTEN:
		regs->rax = (u64)api_net_listen((int)arg1, (int)arg2);
		break;
	case CALL_NET_ACCEPT:
		regs->rax = (u64)api_net_accept((int)arg1,
			(struct api_net_addr *)arg2, (u32)arg3);
		break;
	case CALL_REG_OPEN:
		regs->rax = (u64)api_reg_open((const char *)arg1,
			(const char *)arg2, (u32)arg3, (u32)arg4);
		break;
	case CALL_REG_CLOSE:
		regs->rax = (u64)api_reg_close((int)arg1);
		break;
	case CALL_REG_GET:
		regs->rax = (u64)api_reg_get((int)arg1,
			(struct api_reg_value *)arg2);
		break;
	case CALL_REG_SET:
		regs->rax = (u64)api_reg_set((int)arg1,
			(const struct api_reg_value *)arg2);
		break;
	case CALL_REG_CREATE_KEY:
		regs->rax =
			(u64)api_reg_create_key((int)arg1, (const char *)arg2);
		break;
	case CALL_REG_DELETE_KEY:
		regs->rax =
			(u64)api_reg_delete_key((int)arg1, (const char *)arg2);
		break;
	case CALL_REG_DELETE_VALUE:
		regs->rax = (u64)api_reg_delete_value((int)arg1,
			(const char *)arg2);
		break;
	case CALL_REG_ENUM:
		regs->rax = (u64)api_reg_enum((int)arg1,
			(struct api_reg_entry *)arg2);
		break;
	case CALL_REG_UPD:
		regs->rax = (u64)api_reg_upd((u32)arg1);
		break;
	case CALL_REG_ENUM_HIVES:
		regs->rax =
			(u64)api_reg_enum_hives((struct api_reg_hive *)arg1);
		break;
	case CALL_REG_GENERATION:
		regs->rax = (u64)api_reg_generation((int)arg1, (u64 *)arg2);
		break;
	case CALL_REG_SET_MANY:
		regs->rax = (u64)api_reg_set_many((int)arg1,
			(const struct api_reg_value *)arg2, (u32)arg3);
		break;
	case CALL_REG_CREATE_VALUES:
		regs->rax = (u64)api_reg_create_values((int)arg1,
			(const char *)arg2, (const struct api_reg_value *)arg3,
			(u32)arg4);
		break;
	case CALL_IPC_CREATE:
		regs->rax = (u64)api_ipc_create((const char *)arg1, (u32)arg2,
			(u32)arg3);
		break;
	case CALL_IPC_CONNECT:
		regs->rax = (u64)api_ipc_connect((const char *)arg1, (u32)arg2);
		break;
	case CALL_IPC_SEND:
		regs->rax = (u64)api_ipc_send((int)arg1,
			(const struct api_ipc_message *)arg2);
		break;
	case CALL_IPC_RECV:
		regs->rax = (u64)api_ipc_recv((int)arg1,
			(struct api_ipc_message *)arg2, (u32)arg3);
		break;
	case CALL_IPC_CALL:
		regs->rax = (u64)api_ipc_call((int)arg1,
			(struct api_ipc_call *)arg2);
		break;
	case CALL_IPC_CTL:
		regs->rax =
			(u64)api_ipc_ctl((int)arg1, (u32)arg2, (void *)arg3);
		break;
	case CALL_KOFO_LOAD:
		regs->rax = (u64)api_kofo_load((const char *)arg1, (u32)arg2);
		break;
	case CALL_KOFO_INFO:
		regs->rax = (u64)api_kofo_info((u32)arg1,
			(struct api_kofo_info *)arg2);
		break;
	case CALL_KOFO_UNLOAD:
		regs->rax = (u64)api_kofo_unload((u32)arg1, (u32)arg2);
		break;
	case CALL_ENTITY_CREATE:
		regs->rax = (u64)api_entity_create(
			(const struct api_entity_create_args *)arg1);
		break;
	case CALL_ENTITY_OPEN:
		regs->rax = (u64)api_entity_open((const char *)arg1, (u32)arg2);
		break;
	case CALL_ENTITY_CLOSE:
		regs->rax = (u64)api_entity_close((int)arg1);
		break;
	case CALL_ENTITY_DUP:
		regs->rax = (u64)api_entity_dup((int)arg1, (u32)arg2);
		break;
	case CALL_ENTITY_STAT:
		regs->rax = (u64)api_entity_stat((int)arg1,
			(struct api_entity_stat *)arg2);
		break;
	case CALL_ENTITY_LIST:
		regs->rax = (u64)api_entity_list(
			(const struct api_entity_list *)arg1);
		break;
	case CALL_ENTITY_CTL:
		regs->rax =
			(u64)api_entity_ctl((int)arg1, (u32)arg2, (void *)arg3);
		break;
	case CALL_ENTITY_QUERY:
		regs->rax = (u64)api_entity_query(
			(const struct api_entity_query *)arg1);
		break;
	case CALL_ENTITY_READ:
		regs->rax = (u64)api_entity_read((int)arg1, (void *)arg2,
			(u32)arg3);
		break;
	case CALL_ENTITY_WRITE:
		regs->rax = (u64)api_entity_write((int)arg1, (const void *)arg2,
			(u32)arg3);
		break;
	case CALL_ENTITY_SEEK:
		regs->rax =
			(u64)api_entity_seek((int)arg1, (long)arg2, (int)arg3);
		break;
	case CALL_TRACE_OPEN:
		regs->rax = (u64)api_trace_open((u32)arg1);
		break;
	case CALL_TRACE_CLOSE:
		regs->rax = (u64)api_trace_close((int)arg1);
		break;
	case CALL_TRACE_READ:
		regs->rax = (u64)api_trace_read((int)arg1,
			(struct api_trace_read *)arg2);
		break;
	case CALL_TRACE_CTL:
		regs->rax =
			(u64)api_trace_ctl((int)arg1, (u32)arg2, (void *)arg3);
		break;
	case CALL_TRACE_INFO:
		regs->rax = (u64)api_trace_info((u32)arg1, (void *)arg2);
		break;
	case CALL_TRACE_MARK:
		regs->rax = (u64)api_trace_mark((u32)arg1, arg2, arg3, arg4,
			arg5, arg6);
		break;
	case CALL_PROC_GETPID:
		regs->rax = (u64)api_proc_getpid();
		break;
	case CALL_PROC_GETPPID:
		regs->rax = (u64)api_proc_getppid();
		break;
	case CALL_PROC_THREAD_EXIT:
		api_thread_exit((int)arg1);
		break;
	case CALL_PROC_THREAD_JOIN:
		regs->rax = (u64)api_thread_join((u32)arg1, (int *)arg2);
		break;
	case CALL_PROC_GETTID:
		regs->rax = (u64)api_proc_gettid();
		break;
	case CALL_PROC_PERM:
		regs->rax = (u64)api_proc_perm((u32)arg1);
		break;
	case CALL_PROC_EXIT_GROUP:
		api_proc_exit_group((int)arg1);
		break;
	case CALL_PROC_SET_TID_ADDR:
		regs->rax = (u64)api_proc_set_tid_address(arg1);
		break;
	case CALL_PROC_SETSID:
		regs->rax = (u64)api_session_setsid();
		break;
	case CALL_PROC_GETSID:
		regs->rax = (u64)api_session_getsid();
		break;
	case CALL_FUTEX_WAIT:
		regs->rax = (u64)api_futex_wait(arg1, (u32)arg2);
		break;
	case CALL_FUTEX_WAKE:
		regs->rax = (u64)api_futex_wake(arg1, (u32)arg2);
		break;
	case CALL_FUTEX_OBSERVE:
		regs->rax = (u64)api_futex_observe(arg1);
		break;
	case CALL_SYS_RANDOM:
		regs->rax = (u64)api_sys_random((u8 *)arg1, (u32)arg2);
		break;
	case CALL_SYS_TIMEINFO:
		regs->rax = (u64)api_timeinfo((struct api_timeinfo *)arg1);
		break;
	case CALL_SYS_TIME:
		regs->rax = (u64)api_time();
		break;
	case CALL_SYS_CPUSTATS:
		regs->rax = (u64)api_cpu_stats((struct api_cpu_stats *)arg1);
		break;
	case CALL_SYS_CPUINFO:
		regs->rax = (u64)api_cpuinfo((struct api_cpuinfo *)arg1);
		break;
	case CALL_POWER_STATE:
		regs->rax = (u64)api_power_state((u32)arg1);
		break;
	default:
		printk("Unknown syscall: %d\n", syscall_number);
		regs->rax = -API_ERR_NO_CALL;
		break;
	}

	io_thread_finish_retirement();
	if (cur_proc) {
		signal_deliver(cur_proc, regs);
	}
	apc_deliver(thread_current(), regs, apc_context);
	trace_syscall_exit(regs, syscall_number, regs->rax, trace_start);
}
