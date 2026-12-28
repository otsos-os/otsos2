/* !DEFINES!

$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type char as 8 bit character
$define %type process_t as process state, maps and descriptors
$define %type thread_t as thread state, saved registers and kernel stack
$define %type vm_object_t as reference counted VM backing object
$define %type elf_loadinfo_t as ELF image load metadata

$define %func status_line as procedure with args const char *label, int ok
$define %func userspace_init as procedure with args void
$define %func allocate_user_stack as function with args process_t *proc
$define %func register_data_bss as function with args process_t *proc, u64
	data_start, u64 data_end
$define %func userspace_load_elf as function with args const char *name, void
	*elf_data, u64 elf_size
$define %func userspace_prepare_init as function with args void *module_start,
	u64 module_size
$define %func userspace_jump as procedure with args process_t *proc, void
	(*after_claim)(void)

*/

/* !SPACE!

$space %internal status_line
$space %export userspace_init
$space %internal allocate_user_stack
$space %export register_data_bss
$space %export userspace_load_elf
$space %export userspace_prepare_init
$space %export userspace_jump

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

#include <kernel/console/console.h>
#include <kernel/gdt.h>
#include <kernel/panic.h>
#include <kernel/workers/taskqueue.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_map.h>
#include <mm/vm/vm_object.h>
#include <mm/vm/vm_page.h>
#include <kernel/api/posix/posix.h>
#include <kernel/api/api.h>
#include <kernel/process.h>
#include <kernel/scheduler/scheduler.h>
#include <kernel/thread.h>
#include <mlibc/mlibc.h>
#include <userland/elf.h>
#include <userland/userspace.h>

static void
status_line(const char *label, int ok)
{
	int len, i;

	len = strlen(label);
	printf("%s", label);
	for (i = len; i < 32; i++) {
		console_putchar(' ');
	}
	printf(ok ? "[OK]\n" : "[FAILED]\n");
}

void
userspace_init(void)
{
	printk("[USERSPACE] Initializing userspace subsystem...\n");
	gdt_init();
	status_line("gdt", gdt_is_initialized());
	process_init();
	status_line("process", process_is_initialized());
	printk("[USERSPACE] Userspace ready\n");
}

static u64
allocate_user_stack(process_t *proc)
{
	if (vm_map_create_user_stack(&proc->vm_map) != 0) {
		printk("[USERSPACE] Error: Failed to allocate user stack\n");
		return (0);
	}
	return (USER_STACK_BASE);
}

int
register_data_bss(process_t *proc, u64 data_start, u64 data_end)
{
	u64 va, start, flags, next;
	u32 prot;

	if (data_start == 0 || data_end == 0 || data_start >= data_end) {
		return (0);
	}
	/* Writable PT_LOAD segments may have holes or share executable pages.
	 * Preserve the loader's actual page layout and permission union. */
	for (va = data_start; va < data_end;) {
		flags = pmap_extract_flags(va);
		if ((flags & (PTE_PRESENT | PTE_USER)) !=
		    (PTE_PRESENT | PTE_USER)) {
			va += PAGE_SIZE;
			continue;
		}
		start = va;
		do {
			va += PAGE_SIZE;
			next = pmap_extract_flags(va);
		} while (va < data_end &&
		    (next & (PTE_PRESENT | PTE_USER | PTE_RW | PTE_NX)) ==
		    (flags & (PTE_PRESENT | PTE_USER | PTE_RW | PTE_NX)));
		prot = API_MAP_READ | ((flags & PTE_RW) ? API_MAP_WRITE : 0) |
		    ((flags & PTE_NX) ? 0 : API_MAP_EXEC);
		if (vm_map_adopt(&proc->vm_map, start, va, prot) != 0) {
			return (-1);
		}
	}
	return (0);
}

process_t *
userspace_load_elf(const char *name, void *elf_data, u64 elf_size)
{
	elf_loadinfo_t li;
	process_t *new_proc;
	thread_t *td;
	u64 new_cr3, old_cr3, entry, user_stack;
	int i;

	if (name == NULL || elf_data == NULL || elf_size == 0) {
		return (NULL);
	}
	printk("[USERSPACE] Loading ELF process '%s' (%d bytes)\n", name,
		(int)elf_size);
	new_cr3 = pmap_create();
	if (new_cr3 == 0) {
		printk("[USERSPACE] Error: Failed to create address space\n");
		return (NULL);
	}
	new_proc = alloc_process();
	if (new_proc == NULL) {
		printk("[USERSPACE] Error: No free process slots\n");
		pmap_destroy(new_cr3);
		return (NULL);
	}
	memset(new_proc, 0, sizeof(*new_proc));
	new_proc->cr3 = new_cr3;
	new_proc->owns_address_space = 1;
	if (vm_map_init(&new_proc->vm_map, 0, VM_MAP_STACK_END) != 0) {
		pmap_destroy(new_cr3);
		memset(new_proc, 0, sizeof(*new_proc));
		return (NULL);
	}
	vm_map_hint_set(&new_proc->vm_map, MMAP_BASE);
	old_cr3 = pmap_get_cr3();
	pmap_load(new_cr3);
	entry = elf_load_full(elf_data, elf_size, &li);
	if (entry == 0) {
		printk("[USERSPACE] Error: Failed to load ELF\n");
		pmap_load(old_cr3);
		process_creation_abort(new_proc);
		return (NULL);
	}
	user_stack = allocate_user_stack(new_proc);
	if (user_stack == 0) {
		pmap_load(old_cr3);
		process_creation_abort(new_proc);
		return (NULL);
	}
	if (register_data_bss(new_proc, li.data_start, li.data_end) != 0) {
		pmap_load(old_cr3);
		process_creation_abort(new_proc);
		return (NULL);
	}
	pmap_load(old_cr3);
	new_proc->pid = next_pid++;
	new_proc->ppid = 0;
	for (i = 0; i < PROCESS_NAME_LEN - 1 && name[i] != '\0'; i++) {
		new_proc->name[i] = name[i];
	}
	new_proc->name[i] = '\0';
	new_proc->cr3 = new_cr3;
	new_proc->entry_point = entry;
	new_proc->user_stack = user_stack;
	new_proc->owns_address_space = 1;
	new_proc->preferred_cpu = -1;
	new_proc->last_cpu = -1;
	new_proc->uid = 0;
	new_proc->gid = 0;
	new_proc->euid = 0;
	new_proc->egid = 0;
	new_proc->suid = 0;
	new_proc->sgid = 0;
	if (li.data_end != 0) {
		new_proc->brk_min = li.data_end;
	} else if (li.load_addr_max != 0) {
		new_proc->brk_min =
			(li.load_addr_max + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
	} else {
		new_proc->brk_min = MMAP_BASE;
	}
	new_proc->brk = new_proc->brk_min;
	api_init_process(new_proc);
	posix_init_process(new_proc);
	new_proc->personality = PERSONALITY_POSIX;
	if (process_entity_attach(new_proc) != 0) {
		printk("[USERSPACE] error: entity attach failed\n");
		process_creation_abort(new_proc);
		return (NULL);
	}
	scheduler_assign_process(new_proc);
	td = thread_create_suspended(new_proc, entry, user_stack, USER_CS,
		USER_DS);
	if (td == NULL) {
		printk("[USERSPACE] error: Failed to create thread\n");
		process_creation_abort(new_proc);
		return (NULL);
	}
	new_proc->main_thread = td;
	new_proc->cur_thread = td;
	printk("[USERSPACE] Created process '%s' (PID %d)\n", new_proc->name,
		new_proc->pid);
	printk("[USERSPACE]   Entry: %p\n", (void *)entry);
	printk("[USERSPACE]   User stack: %p\n", (void *)user_stack);
	printk("[USERSPACE]   Kernel stack: %p\n", (void *)td->kernel_stack);
	return (new_proc);
}

process_t *
userspace_prepare_init(void *module_start, u64 module_size)
{
	process_t *init;

	printk("[USERSPACE] Loading init process from module...\n");
	printk("[USERSPACE] Module at %p, size %d bytes\n", module_start,
		(int)module_size);
	init = userspace_load_elf("init", module_start, module_size);
	if (init == NULL) {
		printk("[USERSPACE] FATAL: Failed to load init!\n");
		return (NULL);
	}
	init->kusr_auth = 1;
	init->uid = 0;
	init->gid = 0;
	init->euid = 0;
	init->egid = 0;
	init->suid = 0;
	init->sgid = 0;
	printk("[USERSPACE] Granted kusr rights to init (PID %d)\n", init->pid);
	if (init->pid != 1) {
		printk("[USERSPACE] Error: init must be PID 1 (got %d)\n",
			init->pid);
		process_creation_abort(init);
		return (NULL);
	}
	process_dump(init);
	return (init);
}

void
userspace_jump(process_t *proc, void (*after_claim)(void))
{
	thread_t *td;
	u64 flags;
	int valid;

	if (proc == NULL) {
		printk("[USERSPACE] Error: Cannot jump to NULL process\n");
		return;
	}
	__asm__ volatile("pushfq; pop %0; cli" : "=r"(flags)::"memory");
	thread_lock();
	td = proc->main_thread;
	valid = td != NULL && td->used && td->proc == proc && !td->rq_queued &&
		td->running_cpu < 0 && !td->retiring &&
		thread_state_get(td) == PROC_STATE_EMBRYO &&
		thread_current() == NULL && proc->cr3 != 0 &&
		td->kernel_stack != 0 && (td->context.cs & 3) == 3 &&
		(td->context.ss & 3) == 3 && td->context.rip != 0 &&
		td->context.rsp != 0 &&
		__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE) ==
			0;
	if (valid) {
		thread_set_current(td);
	}
	thread_unlock();
	if (!valid) {
		__asm__ volatile("push %0; popfq" ::"r"(flags)
			: "memory", "cc");
		printk("[USERSPACE] Error: Cannot claim "
		       "prepared main thread\n");
		return;
	}
	printk("[USERSPACE] Jumping to userspace: %s (PID %d)\n", proc->name,
		proc->pid);
	printk("[USERSPACE]   Entry: %p\n", (void *)proc->entry_point);
	printk("[USERSPACE]   Stack: %p\n", (void *)proc->user_stack);
	printk("[USERSPACE]   CS: 0x%x, SS: 0x%x\n", (u32)td->context.cs,
		(u32)td->context.ss);
	if (kernel_taskqueue_init() != 0) {
		panic("[TASKQUEUE] worker creation failed\n");
	}
	if (after_claim != NULL) {
		after_claim();
	}
	thread_load_fpu_context(td);
	pmap_load(proc->cr3);
	scheduler_user_enter();
	userspace_enter(proc->entry_point, proc->user_stack, td->context.cs,
		td->context.ss);
	printk("[USERSPACE] FATAL: Returned from userspace!\n");
	for (;;) {
		__asm__ volatile("hlt");
	}
}
