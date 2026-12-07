/* !DEFINES!

$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s32 as 32 bit signed
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type char as 8 bit character
$define %type registers_t as CPU register snapshot
$define %type vnode_t as reference counted filesystem node
$define %type posix_fd_t as POSIX descriptor with entity or vnode ownership
$define %type posix_stat_t as POSIX file metadata
$define %type vm_map_entry_t as mapped range and its backing object
$define %type vm_object_t as reference counted VM backing object

$define %func align_up as function with args u64, u64
$define %func align_length as function with args u64, u64 *
$define %func posix_mmap_fbdev as function with args struct process *,
	vnode_t *, u64, u64, u64, u64, u64
$define %func posix_errno_from_api as function with args int
$define %func posix_unmap_pages as procedure with args struct process *,
	u64, u64
$define %func posix_resize_mremap_object as function with args
	vm_map_entry_t *, u64
$define %func posix_mremap_move as function with args struct process *,
	vm_map_entry_t *, u64, u64, u64, u64
$define %func posix_mmap as function with args u64, u64, u64, u64, u64,
	u64, registers_t *
$define %func posix_munmap as function with args u64, u64, u64, u64,
	u64, u64, registers_t *
$define %func posix_mremap as function with args u64, u64, u64, u64,
	u64, u64, registers_t *
$define %func posix_mprotect as function with args u64, u64, u64, u64,
	u64, u64, registers_t *
$define %func posix_shmget as function with args u64, u64, u64, u64,
	u64, u64, registers_t *
$define %func posix_shmat as function with args u64, u64, u64, u64, u64,
	u64, registers_t *
$define %func posix_shmdt as function with args u64, u64, u64, u64, u64,
	u64, registers_t *
$define %func posix_shmctl as function with args u64, u64, u64, u64,
	u64, u64, registers_t *
$define %func posix_brk as function with args u64, u64, u64, u64, u64,
	u64, registers_t *

*/

/* !SPACE!

$space %internal align_up, align_length, posix_mmap_fbdev
$space %export posix_errno_from_api
$space %internal posix_unmap_pages
$space %internal posix_resize_mremap_object, posix_mremap_move
$space %export posix_mmap, posix_munmap, posix_mremap, posix_mprotect
$space %export posix_shmget, posix_shmat, posix_shmdt, posix_shmctl, posix_brk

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
#include <kernel/api/api.h>
#include <kernel/api/shm.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/video/drm/fbdev.h>
#include <kernel/drivers/video/drm/gem.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_page.h>
#include <mm/vm/vm_object.h>
#include <mm/vm/vm_map.h>

#define PAGE_SIZE	4096
#define POSIX_MREMAP_MAYMOVE	1
#define POSIX_MREMAP_FIXED	2
#define POSIX_MREMAP_DONTUNMAP	4
#define POSIX_MREMAP_KNOWN	(POSIX_MREMAP_MAYMOVE | \
    POSIX_MREMAP_FIXED | POSIX_MREMAP_DONTUNMAP)

static u64
align_up(u64 val, u64 align)
{
	return ((val + align - 1) & ~(align - 1));
}

static int
align_length(u64 length, u64 *aligned)
{
	if (length == 0 || aligned == NULL) {
		return (-1);
	}
	if (length > (~(u64)0 - (PAGE_SIZE - 1))) {
		return (-1);
	}
	*aligned = align_up(length, PAGE_SIZE);
	if (*aligned == 0) {
		return (-1);
	}
	return (0);
}

static void	posix_unmap_pages(struct process *proc, u64 start, u64 end);

static s64
posix_mmap_fbdev(struct process *proc, vnode_t *vn, u64 addr, u64 length,
    u64 prot, u64 flags, u64 offset)
{
	drm_fbdev_info_t	info;
	vm_object_t		*obj;
	u64			map_size;
	u32			api_prot;
	u32			api_flags;

	(void)vn;
	if (!proc_has_privilege(proc)) {
		return (-POSIX_EACCES);
	}
	if ((flags & POSIX_MAP_SHARED) == 0) {
		return (-POSIX_EINVAL);
	}
	if ((offset & (PAGE_SIZE - 1)) != 0) {
		return (-POSIX_EINVAL);
	}
	if (drm_fbdev_get_info(&info) != 0) {
		return (-POSIX_ENODEV);
	}
	if ((info.hw_address & (PAGE_SIZE - 1)) != 0) {
		return (-POSIX_ENODEV);
	}
	if (offset >= info.size || length > info.size - offset) {
		return (-POSIX_EINVAL);
	}

	map_size = align_up(length, PAGE_SIZE);
	api_prot = 0;
	if (prot & POSIX_PROT_READ) api_prot |= API_MAP_READ;
	if (prot & POSIX_PROT_WRITE) api_prot |= API_MAP_WRITE;
	if (prot & POSIX_PROT_EXEC) api_prot |= API_MAP_EXEC;

	api_flags = API_MAP_SHARED;
	if (flags & POSIX_MAP_FIXED) api_flags |= API_MAP_FIXED;

	obj = vm_object_create(VM_OBJ_DEVICE, map_size,
	    (void *)(info.hw_address + offset));
	if (!obj) {
		return (-POSIX_ENOMEM);
	}
	if (flags & POSIX_MAP_FIXED) {
		posix_unmap_pages(proc, addr, addr + map_size);
		vm_map_remove_range(&proc->vm_map, addr, addr + map_size);
	}
	if (vm_map_insert(&proc->vm_map, addr, addr + map_size, api_prot,
	    api_flags, 0, obj, 0) != 0) {
		vm_object_unref(obj);
		return (-POSIX_ENOMEM);
	}
	vm_object_unref(obj);
	return ((s64)addr);
}

struct posix_ipc_perm {
	s32		key;
	u32		uid;
	u32		gid;
	u32		cuid;
	u32		cgid;
	u32		mode;
	s32		seq;
	s64		pad1;
	s64		pad2;
};

struct posix_shmid_ds {
	struct posix_ipc_perm	shm_perm;
	u64			shm_segsz;
	s64			shm_atime;
	s64			shm_dtime;
	s64			shm_ctime;
	s32			shm_cpid;
	s32			shm_lpid;
	u64			shm_nattch;
	u64			pad1;
	u64			pad2;
};

s64
posix_errno_from_api(int error)
{
	if (error > 0) {
		error = -error;
	}

	switch (-error) {
	case API_ERR_NOT_FOUND:
		return (-POSIX_ENOENT);
	case API_ERR_EXISTS:
		return (-POSIX_EEXIST);
	case API_ERR_NO_MEMORY:
	case API_ERR_NOMEM:
		return (-POSIX_ENOMEM);
	case API_ERR_BAD_ADDR:
		return (-POSIX_EFAULT);
	case API_ERR_PERM:
	case API_ERR_ACCESS:
		return (-POSIX_EACCES);
	case API_ERR_BAD_VALUE:
	case API_ERR_INVAL:
		return (-POSIX_EINVAL);
	default:
		return (-POSIX_EINVAL);
	}
}

static void
posix_unmap_pages(struct process *proc, u64 start, u64 end)
{
	if (proc == NULL || end <= start) {
		return;
	}
	vm_map_unmap_pages(&proc->vm_map, start, end);
}

static int
posix_resize_mremap_object(vm_map_entry_t *vma, u64 new_length)
{
	u64	required;

	if (vma == NULL || vma->object == NULL) {
		return (0);
	}
	if (new_length > (~(u64)0 - vma->object_base)) {
		return (-1);
	}

	required = vma->object_base + new_length;
	if (required > vma->object->size) {
		if (vma->object->type == VM_OBJ_GEM ||
		    vma->object->type == VM_OBJ_DEVICE) {
			return (-1);
		}
		return (vm_object_resize(vma->object, required));
	}

	if (vma->object->ref_count == 1 && vma->object_base == 0) {
		return (vm_object_resize(vma->object, required));
	}
	return (0);
}

static s64
posix_mremap_move(struct process *proc, vm_map_entry_t *vma, u64 old_addr,
    u64 old_length, u64 new_addr, u64 new_length)
{
	tlb_batch_t	batch;
	u64	va;
	u64	phys;
	u64	pflags;

	if (new_length > old_length) {
		if (posix_resize_mremap_object(vma, new_length) != 0) {
			return (-POSIX_ENOMEM);
		}
	}

	tlb_batch_init(&batch, proc->cr3);
	for (va = new_addr; va < new_addr + new_length; va += PAGE_SIZE) {
		pmap_remove_batch(&batch, va);
	}

	for (va = 0; va < old_length && va < new_length; va += PAGE_SIZE) {
		phys = pmap_extract(old_addr + va);
		pflags = pmap_extract_flags(old_addr + va);
		if (phys != 0 && pflags != 0) {
			pmap_enter_batch(&batch, new_addr + va, phys, pflags);
		}
		pmap_remove_batch(&batch, old_addr + va);
	}
	tlb_batch_flush(&batch);
	if (old_length > new_length) {
		posix_unmap_pages(proc, old_addr + new_length,
		    old_addr + old_length);
	}

	if (vm_map_relocate(&proc->vm_map, vma, new_addr, new_addr + new_length)
	    != 0) {
		return (-POSIX_ENOMEM);
	}
	return ((s64)new_addr);
}

s64
posix_mmap(u64 addr_u, u64 length, u64 prot, u64 flags, u64 fd_u,
    u64 offset, registers_t *regs)
{
	struct process	*proc;
	u64		aligned;
	u64		addr;

	(void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	if (length == 0) {
		return (-POSIX_EINVAL);
	}

	if (align_length(length, &aligned) != 0) {
		return (-POSIX_EINVAL);
	}
	addr = addr_u;

	if (flags & POSIX_MAP_FIXED) {
		if (addr == 0 || (addr & (PAGE_SIZE - 1)) != 0) {
			return (-POSIX_EINVAL);
		}
		if (!is_user_address((void *)addr, aligned)) {
			return (-POSIX_EFAULT);
		}
	} else {
		addr = vm_map_find_free(&proc->vm_map, aligned);
		if (!addr) {
			return (-POSIX_ENOMEM);
		}
	}

	if (flags & POSIX_MAP_ANON) {
		vm_object_t	*obj;
		u32		api_prot;
		u32		api_flags;

		api_prot = 0;
		if (prot & POSIX_PROT_READ) api_prot |= API_MAP_READ;
		if (prot & POSIX_PROT_WRITE) api_prot |= API_MAP_WRITE;
		if (prot & POSIX_PROT_EXEC) api_prot |= API_MAP_EXEC;

		api_flags = API_MAP_ANON | API_MAP_PRIVATE;
		if (flags & POSIX_MAP_FIXED) api_flags |= API_MAP_FIXED;

		obj = vm_object_create(VM_OBJ_ANON, aligned, NULL);
		if (!obj) {
			return (-POSIX_ENOMEM);
		}

		if (flags & POSIX_MAP_FIXED) {
			posix_unmap_pages(proc, addr, addr + aligned);
			vm_map_remove_range(&proc->vm_map, addr, addr + aligned);
		}
		if (vm_map_insert(&proc->vm_map, addr, addr + aligned, api_prot,
		    api_flags, 0, obj, 0) != 0) {
			vm_object_unref(obj);
			return (-POSIX_ENOMEM);
		}
		vm_object_unref(obj);
		return ((s64)addr);
	}

	{
		posix_stat_t	st;
		posix_fd_t	*pfd;
		vnode_t		*vn;
		vm_object_t	*obj;
		u32		api_prot;
		u32		api_flags;

		pfd = posix_get_fd(proc, (int)fd_u);
		if (!pfd || !pfd->vnode) {
			return (-POSIX_EBADF);
		}

		if ((pfd->flags & 3) == POSIX_O_WRONLY ||
		    ((flags & POSIX_MAP_SHARED) != 0 &&
		    (prot & POSIX_PROT_WRITE) != 0 &&
		    (pfd->flags & 3) != POSIX_O_RDWR)) {
			return (-POSIX_EACCES);
		}
		vn = pfd->vnode;
		if (vn->type == VCHR) {
			if (strcmp(vn->name, "fb0") == 0) {
				return (posix_mmap_fbdev(proc, vn, addr,
				    length, prot, flags, offset));
			}
			return (-POSIX_ENODEV);
		}
		if (!vnode_can_mmap(vn)) {
			return (-POSIX_ENODEV);
		}

		if (vnode_stat(vn, &st) != 0) {
			return (-POSIX_EIO);
		}

		api_prot = 0;
		if (prot & POSIX_PROT_READ) api_prot |= API_MAP_READ;
		if (prot & POSIX_PROT_WRITE) api_prot |= API_MAP_WRITE;
		if (prot & POSIX_PROT_EXEC) api_prot |= API_MAP_EXEC;

		api_flags = API_MAP_PRIVATE;
		if (flags & POSIX_MAP_FIXED) api_flags |= API_MAP_FIXED;

		obj = vm_object_create(VM_OBJ_FILE, aligned, vn);
		if (!obj) {
			return (-POSIX_ENOMEM);
		}

		if (flags & POSIX_MAP_FIXED) {
			posix_unmap_pages(proc, addr, addr + aligned);
			vm_map_remove_range(&proc->vm_map, addr, addr + aligned);
		}
		if (vm_map_insert(&proc->vm_map, addr, addr + aligned, api_prot,
		    api_flags, 0, obj, offset) != 0) {
			vm_object_unref(obj);
			return (-POSIX_ENOMEM);
		}
		vm_object_unref(obj);

		return ((s64)addr);
	}
}

s64
posix_munmap(u64 addr_u, u64 length, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	struct process	*proc;
	u64		vaddr;
	u64		aligned;
	vm_map_entry_t	*vma;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	proc = process_current();
	if (!proc || length == 0) {
		return (-POSIX_EINVAL);
	}

	vaddr = addr_u;
	if ((vaddr & (PAGE_SIZE - 1)) != 0) {
		return (-POSIX_EINVAL);
	}

	if (!is_user_address((void *)vaddr, length)) {
		return (-POSIX_EFAULT);
	}

	vma = vm_map_lookup(&proc->vm_map, vaddr);
	if (!vma) {
		return (-POSIX_EINVAL);
	}

	if (align_length(length, &aligned) != 0) {
		return (-POSIX_EINVAL);
	}

	posix_unmap_pages(proc, vaddr, vaddr + aligned);
	vm_map_remove_range(&proc->vm_map, vaddr, vaddr + aligned);
	return (0);
}

s64
posix_mremap(u64 old_addr_u, u64 old_size_u, u64 new_size_u, u64 flags,
    u64 new_addr_u, u64 a6, registers_t *regs)
{
	struct process	*proc;
	vm_map_entry_t	*vma;
	u64		old_addr;
	u64		new_addr;
	u64		old_length;
	u64		new_length;
	u64		old_end;
	u64		new_end;

	(void)a6; (void)regs;

	proc = process_current();
	if (proc == NULL) {
		return (-POSIX_EFAULT);
	}

	if ((flags & ~POSIX_MREMAP_KNOWN) != 0) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_MREMAP_DONTUNMAP) != 0) {
		return (-POSIX_EINVAL);
	}
	if ((flags & POSIX_MREMAP_FIXED) != 0 &&
	    (flags & POSIX_MREMAP_MAYMOVE) == 0) {
		return (-POSIX_EINVAL);
	}

	old_addr = old_addr_u;
	new_addr = new_addr_u;
	if ((old_addr & (PAGE_SIZE - 1)) != 0) {
		return (-POSIX_EINVAL);
	}
	if (align_length(old_size_u, &old_length) != 0 ||
	    align_length(new_size_u, &new_length) != 0) {
		return (-POSIX_EINVAL);
	}
	if (old_addr > (~(u64)0 - old_length)) {
		return (-POSIX_EINVAL);
	}
	old_end = old_addr + old_length;
	if (!is_user_address((void *)old_addr, old_length)) {
		return (-POSIX_EFAULT);
	}

	vma = vm_map_lookup(&proc->vm_map, old_addr);
	if (vma == NULL || old_end > vma->end) {
		return (-POSIX_EFAULT);
	}
	if (vm_map_clip_range(&proc->vm_map, old_addr, old_end) != 0) {
		return (-POSIX_EINVAL);
	}
	vma = vm_map_lookup(&proc->vm_map, old_addr);
	if (vma == NULL || vma->start != old_addr || vma->end != old_end) {
		return (-POSIX_EFAULT);
	}

	if (new_length == old_length &&
	    (flags & POSIX_MREMAP_FIXED) == 0) {
		return ((s64)old_addr);
	}

	if ((flags & POSIX_MREMAP_FIXED) == 0 && new_length < old_length) {
		posix_unmap_pages(proc, old_addr + new_length, old_end);
		vm_map_remove_range(&proc->vm_map, old_addr + new_length, old_end);
		vma->end = old_addr + new_length;
		if (posix_resize_mremap_object(vma, new_length) != 0) {
			return (-POSIX_ENOMEM);
		}
		return ((s64)old_addr);
	}

	new_end = old_addr + new_length;
	if ((flags & POSIX_MREMAP_FIXED) == 0 && new_end >= old_addr &&
	    is_user_address((void *)old_addr, new_length) &&
	    vm_map_range_free(&proc->vm_map, old_end, new_end, vma)) {
		if (posix_resize_mremap_object(vma, new_length) != 0) {
			return (-POSIX_ENOMEM);
		}
		vma->end = new_end;
		return ((s64)old_addr);
	}

	if ((flags & POSIX_MREMAP_MAYMOVE) == 0) {
		return (-POSIX_ENOMEM);
	}

	if ((flags & POSIX_MREMAP_FIXED) != 0) {
		if (new_addr == 0 || (new_addr & (PAGE_SIZE - 1)) != 0) {
			return (-POSIX_EINVAL);
		}
		if (new_addr > (~(u64)0 - new_length)) {
			return (-POSIX_EINVAL);
		}
		new_end = new_addr + new_length;
		if (!is_user_address((void *)new_addr, new_length)) {
			return (-POSIX_EFAULT);
		}
		if (new_addr < old_end && new_end > old_addr) {
			return (-POSIX_EINVAL);
		}
		posix_unmap_pages(proc, new_addr, new_end);
		vm_map_remove_range(&proc->vm_map, new_addr, new_end);
	} else {
		new_addr = vm_map_find_free(&proc->vm_map, new_length);
		if (new_addr == 0) {
			return (-POSIX_ENOMEM);
		}
	}

	return (posix_mremap_move(proc, vma, old_addr, old_length,
	    new_addr, new_length));
}

s64
posix_mprotect(u64 addr_u, u64 length, u64 prot, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	struct process	*proc;
	u64		aligned;
	u32		api_prot;

	(void)a4; (void)a5; (void)a6; (void)regs;

	proc = process_current();
	if (!proc || (addr_u & (PAGE_SIZE - 1)) != 0 ||
	    (prot & ~(u64)(POSIX_PROT_READ | POSIX_PROT_WRITE |
	    POSIX_PROT_EXEC)) != 0) {
		return (-POSIX_EINVAL);
	}
	if (length == 0) {
		return (0);
	}
	if (align_length(length, &aligned) != 0) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)addr_u, aligned)) {
		return (-POSIX_ENOMEM);
	}
	api_prot = 0;
	if (prot & POSIX_PROT_READ) {
		api_prot |= API_MAP_READ;
	}
	if (prot & POSIX_PROT_WRITE) {
		api_prot |= API_MAP_WRITE;
	}
	if (prot & POSIX_PROT_EXEC) {
		api_prot |= API_MAP_EXEC;
	}
	if (vm_map_protect(&proc->vm_map, addr_u, addr_u + aligned,
	    api_prot) != 0) {
		return (-POSIX_ENOMEM);
	}
	return (0);
}

s64
posix_shmget(u64 key, u64 size, u64 shmflg, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	shm_segment_t	*seg;
	int		error;

	(void)a4; (void)a5; (void)a6; (void)regs;

	seg = shm_get_or_create(key, size, (int)shmflg, &error);
	if (seg == NULL) {
		return (posix_errno_from_api(error));
	}

	error = seg->id;
	shm_put(seg);
	return ((s64)error);
}

s64
posix_shmat(u64 shmid, u64 shmaddr, u64 shmflg, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	shm_segment_t	*seg;
	u64		addr;
	u32		prot;
	u32		flags;

	(void)a4; (void)a5; (void)a6; (void)regs;

	seg = shm_get((int)shmid);
	if (seg == NULL) {
		return (-POSIX_EINVAL);
	}

	addr = shmaddr;
	if ((shmflg & POSIX_SHM_RND) && addr != 0) {
		addr &= ~((u64)PAGE_SIZE - 1);
	}

	prot = API_MAP_READ;
	if (!(shmflg & POSIX_SHM_RDONLY)) {
		prot |= API_MAP_WRITE;
	}
	if (shmflg & POSIX_SHM_EXEC) {
		prot |= API_MAP_EXEC;
	}

	flags = API_MAP_SHARED;
	if (addr != 0) {
		flags |= API_MAP_FIXED;
	}

	addr = shm_map(seg, addr, seg->size, prot, flags);
	shm_put(seg);
	if ((s64)addr < 0) {
		return (posix_errno_from_api((int)addr));
	}
	return ((s64)addr);
}

s64
posix_shmdt(u64 shmaddr, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	struct process	*proc;
	vm_map_entry_t	*vma;

	(void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	proc = process_current();
	if (proc == NULL || shmaddr == 0) {
		return (-POSIX_EINVAL);
	}
	if ((shmaddr & (PAGE_SIZE - 1)) != 0) {
		return (-POSIX_EINVAL);
	}

	vma = vm_map_lookup(&proc->vm_map, shmaddr);
	if (vma == NULL || !(vma->flags & API_MAP_SHARED) ||
	    vma->start != shmaddr) {
		return (-POSIX_EINVAL);
	}

	return (posix_munmap(shmaddr, vma->end - vma->start, 0, 0, 0, 0,
	    regs));
}

s64
posix_shmctl(u64 shmid, u64 cmd, u64 buf, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	struct posix_shmid_ds	ds;
	struct api_shminfo_args	info;
	int			ret;

	(void)a4; (void)a5; (void)a6; (void)regs;

	if ((int)cmd == POSIX_IPC_RMID) {
		ret = shm_remove((int)shmid);
		if (ret != 0) {
			return (posix_errno_from_api(ret));
		}
		return (0);
	}

	if ((int)cmd == POSIX_IPC_SET) {
		return (-POSIX_EPERM);
	}
	if ((int)cmd != POSIX_IPC_STAT) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)buf, sizeof(ds))) {
		return (-POSIX_EFAULT);
	}

	ret = shm_info((int)shmid, &info);
	if (ret != 0) {
		return (posix_errno_from_api(ret));
	}

	memset(&ds, 0, sizeof(ds));
	ds.shm_perm.key = (s32)info.key;
	ds.shm_perm.uid = 0;
	ds.shm_perm.gid = 0;
	ds.shm_perm.cuid = 0;
	ds.shm_perm.cgid = 0;
	ds.shm_perm.mode = info.mode;
	ds.shm_segsz = info.size;
	ds.shm_nattch = info.refs;
	if (copyout(&ds, (void *)buf, sizeof(ds)) != 0) {
		return (-POSIX_EFAULT);
	}
	return (0);
}

s64
posix_brk(u64 addr_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	struct process	*proc;
	vm_map_entry_t	*vma;
	u64		old_brk;
	u64		new_brk;
	u64		va;
	u64		phys;
	u64		obj_size;
	u64		idx;
	u64		p;

	(void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	if (addr_u == 0) {
		return ((s64)proc->brk);
	}

	old_brk = proc->brk;
	/* Linux brk reports the unchanged break when a request fails. */
	if (proc->brk_min == 0 || addr_u < proc->brk_min ||
	    addr_u > ~(u64)0 - (PAGE_SIZE - 1)) {
		return ((s64)old_brk);
	}
	new_brk = (addr_u + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
	if (!is_user_address((void *)proc->brk_min,
	    new_brk - proc->brk_min)) {
		return ((s64)old_brk);
	}
	if (new_brk == old_brk) {
		return ((s64)proc->brk);
	}

	vma = NULL;
	if (old_brk > proc->brk_min) {
		vma = vm_map_lookup(&proc->vm_map, old_brk - 1);
	}
	if (vma != NULL && (vma->start > proc->brk_min ||
	    vma->end != old_brk || vma->object == NULL ||
	    (vma->flags & API_MAP_ANON) == 0)) {
		return ((s64)old_brk);
	}
	if (new_brk > old_brk) {
		if (!vm_map_range_free(&proc->vm_map, old_brk, new_brk, vma)) {
			return ((s64)old_brk);
		}
		/* ELF pages need checking too: spawn has no VMA for them. */
		for (va = old_brk; va < new_brk; va += PAGE_SIZE) {
			if ((pmap_extract_flags(va) & PTE_PRESENT) != 0) {
				return ((s64)old_brk);
			}
		}
	}

	if (vma == NULL) {
		/* No data/BSS vma; fallback to direct page mapping. */
		if (new_brk > old_brk) {
			for (va = old_brk; va < new_brk; va += PAGE_SIZE) {
				phys = vm_page_alloc_phys(0);
				if (phys == 0) {
					/* Undo only allocations from this call. */
					for (idx = old_brk; idx < va;
					    idx += PAGE_SIZE) {
						p = pmap_extract(idx);
						if (p) {
							pmap_remove(idx);
							vm_page_free_phys(p);
						}
					}
					return ((s64)old_brk);
				}
				memset((void *)(phys + DMAP_BASE), 0, PAGE_SIZE);
				pmap_enter(va, phys,
				    PTE_PRESENT | PTE_RW | PTE_USER | PTE_NX);
			}
		} else {
			for (va = new_brk; va < old_brk; va += PAGE_SIZE) {
				p = pmap_extract(va);
				if (p) {
					pmap_remove(va);
					vm_page_free_phys(p);
				}
			}
		}
		proc->brk = new_brk;
		return ((s64)proc->brk);
	}

	obj_size = new_brk - vma->start;
	if (new_brk < old_brk) {
		posix_unmap_pages(proc, new_brk, old_brk);
	}
	if (vm_object_resize(vma->object, obj_size) != 0) {
		return ((s64)old_brk);
	}
	vma->end = new_brk;

	if (new_brk > old_brk) {
		for (va = old_brk; va < new_brk; va += PAGE_SIZE) {
			idx = (va - vma->start) / PAGE_SIZE;
			phys = vm_object_get_page(vma->object, idx, 0);
			if (phys == 0) {
				posix_unmap_pages(proc, old_brk, new_brk);
				vm_object_resize(vma->object,
				    old_brk - vma->start);
				vma->end = old_brk;
				return ((s64)old_brk);
			}
			pmap_enter(va, phys,
			    PTE_PRESENT | PTE_RW | PTE_USER | PTE_NX);
		}
	}

	proc->brk = new_brk;
	return ((s64)proc->brk);
}
