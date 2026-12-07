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

#include <kernel/useraddr.h>
#include <kernel/process.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_map.h>

#define USER_CANONICAL_MAX 0x00007FFFFFFFFFFFULL

struct user_fixup {
	u64 instruction;
	u64 recovery;
};

extern const struct user_fixup __start_user_fixup[];
extern const struct user_fixup __stop_user_fixup[];

int
is_user_address(const void *addr, size_t size)
{
	u64 start;

	start = (u64)addr;
	return (start != 0 && start <= USER_CANONICAL_MAX &&
	    (size == 0 || size - 1 <= USER_CANONICAL_MAX - start));
}

static int
user_range_fault_in_process(process_t *proc, const void *addr,
    size_t size, int write)
{
	u64 page, end, flags, error;

	if (!is_user_address(addr, size)) {
		return (0);
	}
	if (size == 0) {
		return (1);
	}
	if (proc == NULL || proc->cr3 != pmap_get_cr3()) {
		return (0);
	}
	page = (u64)addr & ~(PAGE_SIZE - 1);
	end = ((u64)addr + size - 1) & ~(PAGE_SIZE - 1);
	for (;;) {
		flags = pmap_extract_flags(page);
		if ((flags & (PTE_PRESENT | PTE_USER)) !=
		    (PTE_PRESENT | PTE_USER) ||
		    (write && (flags & PTE_RW) == 0)) {
			error = 4 | ((flags & PTE_PRESENT) != 0 ? 1 : 0) |
			    (write ? 2 : 0);
			if (vm_map_fault(&proc->vm_map, page, error) != 0 &&
			    (proc != process_current() ||
			    vm_cow_fault_in(&proc->vm_map, page, error) != 0)) {
				return (0);
			}
			flags = pmap_extract_flags(page);
			if ((flags & (PTE_PRESENT | PTE_USER)) !=
			    (PTE_PRESENT | PTE_USER) ||
			    (write && (flags & PTE_RW) == 0)) {
				return (0);
			}
		}
		if (page == end) {
			return (1);
		}
		page += PAGE_SIZE;
	}
}

int
user_range_fault_in(const void *addr, size_t size, int write)
{
	return (user_range_fault_in_process(process_current(), addr, size,
	    write));
}

/* Recovery is restricted to instructions recorded in .user_fixup. */
static int
user_copy(void *dst, const void *src, size_t size)
{
	int error;

	__asm__ volatile(
	    "1: rep movsb\n"
	    "xorl %0, %0\n"
	    "jmp 3f\n"
	    "2: movl $-1, %0\n"
	    "3:\n"
	    ".pushsection .user_fixup, \"a\", @progbits\n"
	    ".balign 8\n"
	    ".quad 1b, 2b\n"
	    ".popsection\n"
	    : "=&a"(error), "+D"(dst), "+S"(src), "+c"(size)
	    : : "memory");
	return (error);
}

/*
 * Copy resident pages under the map lock; fault missing/COW pages outside it.
 * Keep permissions and backing stable for one bounded copy: CPL0 can otherwise
 * read a page after PROT_NONE removes its user bit.
 */
static int
user_copy_pages(process_t *proc, void *kernel, void *user, size_t size,
    int write)
{
	u64 flags, required;
	size_t count;
	int error;

	if (size == 0) {
		return (0);
	}
	if (!is_user_address(user, size)) {
		return (-1);
	}
	if (proc == NULL || proc->cr3 != pmap_get_cr3()) {
		return (-1);
	}
	required = PTE_PRESENT | PTE_USER | (write ? PTE_RW : 0);
	while (size != 0) {
		count = PAGE_SIZE - ((u64)user & (PAGE_SIZE - 1));
		if (count > size) {
			count = size;
		}
		spin_lock(&proc->vm_map.spin);
		flags = pmap_extract_flags((u64)user);
		if ((flags & required) != required) {
			spin_unlock(&proc->vm_map.spin);
			if (!user_range_fault_in_process(proc, user, count,
			    write)) {
				return (-1);
			}
			spin_lock(&proc->vm_map.spin);
			flags = pmap_extract_flags((u64)user);
			if ((flags & required) != required) {
				spin_unlock(&proc->vm_map.spin);
				return (-1);
			}
		}
		error = write ? user_copy(user, kernel, count) :
		    user_copy(kernel, user, count);
		spin_unlock(&proc->vm_map.spin);
		if (error != 0) {
			return (error);
		}
		user = (u8 *)user + count;
		kernel = (u8 *)kernel + count;
		size -= count;
	}
	return (0);
}

int
copyin(const void *user, void *kernel, size_t size)
{
	return (user_copy_pages(process_current(), kernel, (void *)user, size,
	    0));
}

int
copyout(const void *kernel, void *user, size_t size)
{
	return (user_copy_pages(process_current(), (void *)kernel, user, size,
	    1));
}

int
copyout_process(process_t *proc, const void *kernel, void *user, size_t size)
{
	return (user_copy_pages(proc, (void *)kernel, user, size, 1));
}

int
copyinstr(const char *user, char *kernel, size_t size)
{
	size_t copied, count, i;

	copied = 0;
	while (copied < size) {
		count = PAGE_SIZE - ((u64)(user + copied) & (PAGE_SIZE - 1));
		if (count > size - copied) {
			count = size - copied;
		}
		/* Do not read past a NUL into a later, inaccessible page. */
		if (copyin(user + copied, kernel + copied, count) != 0) {
			return (-1);
		}
		for (i = 0; i < count; i++) {
			if (kernel[copied + i] == '\0') {
				return (0);
			}
		}
		copied += count;
	}
	return (-2);
}

int
user_load32(const u32 *user, u32 *result)
{
	process_t *proc;
	u64 flags;
	u32 value;
	int error;

	proc = process_current();
	if (proc == NULL || ((u64)user & 3) != 0 ||
	    !is_user_address(user, sizeof(*user))) {
		return (-1);
	}
	spin_lock(&proc->vm_map.spin);
	flags = pmap_extract_flags((u64)user);
	if ((flags & (PTE_PRESENT | PTE_USER)) != (PTE_PRESENT | PTE_USER)) {
		spin_unlock(&proc->vm_map.spin);
		return (-1);
	}
	__asm__ volatile(
	    "1: movl (%2), %0\n"
	    "xorl %1, %1\n"
	    "jmp 3f\n"
	    "2: movl $-1, %1\n"
	    "3:\n"
	    ".pushsection .user_fixup, \"a\", @progbits\n"
	    ".balign 8\n"
	    ".quad 1b, 2b\n"
	    ".popsection\n"
	    : "=&r"(value), "=&a"(error) : "r"(user) : "memory");
	spin_unlock(&proc->vm_map.spin);
	if (error == 0) {
		*result = value;
	}
	return (error);
}

int
user_copy_fault(registers_t *regs, u64 address)
{
	const struct user_fixup *fixup;

	if (regs->int_no != 14 || (regs->cs & 3) != 0 ||
	    !is_user_address((void *)address, 1)) {
		return (0);
	}
	for (fixup = __start_user_fixup; fixup < __stop_user_fixup; fixup++) {
		if (regs->rip == fixup->instruction) {
			regs->rip = fixup->recovery;
			return (1);
		}
	}
	return (0);
}
