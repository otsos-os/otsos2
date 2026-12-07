/* !DEFINES!

$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type process_t as process state, maps and descriptors
$define %type entity_id_t as generation tagged entity identifier
$define %type vnode_t as reference counted filesystem node
$define %type posix_stat_t as POSIX file metadata
$define %type vm_map_entry_t as mapped range and its backing object
$define %type vm_object_t as reference counted VM backing object
$define %type mmap_args_t as packed native memory mapping request

$define %func align_up as function with args u64 val, u64 align
$define %func kernel_virt_to_phys as function with args void *ptr
$define %func mmap_gem_release as procedure with args void *owner
$define %func mmap_gem as function with args process_t *proc, u32 gem_handle,
	u64 length, u32 prot, u32 flags, u64 addr, u64 offset
$define %func mmap_anon as function with args process_t *proc, u64 length, u32
	prot, u32 flags, u64 addr
$define %func mmap_file as function with args process_t *proc, u64 length, u32
	prot, u32 flags, u64 addr, int fd, u64 offset
$define %func api_mem_map as function with args const void *uargs
$define %func api_mem_unmap as function with args void *addr, u64 length

*/

/* !SPACE!

$space %internal align_up
$space %internal kernel_virt_to_phys
$space %internal mmap_gem_release
$space %internal mmap_gem
$space %internal mmap_anon
$space %internal mmap_file
$space %export api_mem_map
$space %export api_mem_unmap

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

#include <kernel/api/api.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/video/drm/gem.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_page.h>
#include <mm/vm/vm_object.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mm/vm/vm_map.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define PAGE_SIZE 4096

typedef struct {
	u64 addr;
	u64 length;
	u32 prot;
	u32 flags;
	int fd;
	u64 offset;
} __attribute__((packed)) mmap_args_t;

static u64
align_up(u64 val, u64 align)
{
	return ((val + align - 1) & ~(align - 1));
}

static u64
kernel_virt_to_phys(void *ptr)
{
	u64 vaddr, page, phys;

	vaddr = (u64)ptr;
	page = vaddr & ~(u64)(PAGE_SIZE - 1);
	phys = pmap_extract(page);
	if (phys == 0 && vaddr >= KERNEL_VMA) {
		phys = page - KERNEL_VMA;
	}
	if (phys == 0 && vaddr >= DMAP_BASE && vaddr < KERNEL_VMA) {
		phys = page - DMAP_BASE;
	}
	return (phys != 0 ? phys | (vaddr & (PAGE_SIZE - 1)) : 0);
}

static void
mmap_gem_release(void *owner)
{
	drm_gem_unref(owner);
}

/* The VM object owns backing for every lazy fault, split and forked VMA. */
static u64
mmap_gem(process_t *proc, u32 gem_handle, u64 length, u32 prot, u32 flags,
	u64 addr, u64 offset)
{
	drm_gem_buffer_t *buffer;
	vm_object_t *object;
	u64 aligned, physical;

	if (!proc_has_privilege(proc)) {
		return ((u64)-API_ERR_PERM);
	}
	buffer = drm_gem_lookup_ref(gem_handle);
	if (buffer == NULL) {
		return ((u64)-API_ERR_NOT_FOUND);
	}
	if (offset >= buffer->size || (offset & (PAGE_SIZE - 1)) != 0) {
		drm_gem_unref(buffer);
		return ((u64)-API_ERR_BAD_VALUE);
	}
	if (length > buffer->size - offset) {
		length = buffer->size - offset;
	}
	aligned = align_up(length, PAGE_SIZE);
	if (flags & API_MAP_FIXED) {
		if (addr == 0 || (addr & (PAGE_SIZE - 1)) != 0) {
			drm_gem_unref(buffer);
			return ((u64)-API_ERR_BAD_VALUE);
		}
	} else {
		addr = vm_map_find_free(&proc->vm_map, aligned);
		if (addr == 0) {
			drm_gem_unref(buffer);
			return ((u64)-API_ERR_NO_MEMORY);
		}
	}
	physical = kernel_virt_to_phys(buffer->data);
	if (physical == 0 || (physical & (PAGE_SIZE - 1)) != 0) {
		drm_gem_unref(buffer);
		return ((u64)-API_ERR_NO_MEMORY);
	}
	object = vm_object_create_owned(VM_OBJ_GEM, buffer->size,
		(void *)physical, buffer, mmap_gem_release);
	if (object == NULL) {
		drm_gem_unref(buffer);
		return ((u64)-API_ERR_NO_MEMORY);
	}
	if (vm_map_insert(&proc->vm_map, addr, addr + aligned, prot, flags,
		    gem_handle, object, offset) != 0) {
		vm_object_unref(object);
		return ((u64)-API_ERR_NO_MEMORY);
	}
	vm_object_unref(object);
	return (addr);
}

/* Anonymous mapping: pages are populated by vm_map_fault(). */
static u64
mmap_anon(process_t *proc, u64 length, u32 prot, u32 flags, u64 addr)
{
	vm_object_t *object;
	u64 aligned;

	aligned = align_up(length, PAGE_SIZE);
	if (flags & API_MAP_FIXED) {
		if (addr == 0 || (addr & (PAGE_SIZE - 1)) != 0) {
			return ((u64)-API_ERR_BAD_VALUE);
		}
	} else {
		addr = vm_map_find_free(&proc->vm_map, aligned);
		if (addr == 0) {
			return ((u64)-API_ERR_NO_MEMORY);
		}
	}
	object = vm_object_create(VM_OBJ_ANON, aligned, NULL);
	if (object == NULL) {
		return ((u64)-API_ERR_NO_MEMORY);
	}
	if (vm_map_insert(&proc->vm_map, addr, addr + aligned, prot, flags, 0,
		    object, 0) != 0) {
		vm_object_unref(object);
		return ((u64)-API_ERR_NO_MEMORY);
	}
	vm_object_unref(object);
	return (addr);
}

/* File-backed mapping: pages are read by vm_map_fault(). */
static u64
mmap_file(process_t *proc, u64 length, u32 prot, u32 flags, u64 addr, int fd,
	u64 offset)
{
	posix_stat_t	st;
	vm_object_t	*obj;
	vnode_t		*vn;
	entity_id_t	id;
	u64		aligned;
	u32		access;
	int		ret;

	ret = entity_handle_lookup(proc, fd, &id, &access);
	if (ret != 0) {
		return ((u64)(-API_ERR_BAD_HANDLE));
	}
	if ((access & ENTITY_ACCESS_READ) == 0 ||
	    ((flags & API_MAP_SHARED) != 0 && (prot & API_MAP_WRITE) != 0 &&
	    (access & ENTITY_ACCESS_WRITE) == 0)) {
		return ((u64)-API_ERR_ACCESS);
	}
	if (entity_arch(id) != ENTITY_ARCH_FILE) {
		return ((u64)(-API_ERR_NO_DEVICE));
	}
	vn = (vnode_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (vn == NULL) {
		return ((u64)(-API_ERR_BAD_HANDLE));
	}
	if (!vnode_can_mmap(vn)) {
		return ((u64)(-API_ERR_NO_DEVICE));
	}
	if (vnode_stat(vn, &st) != 0) {
		return ((u64)(-API_ERR_NOT_FOUND));
	}

	aligned = align_up(length, PAGE_SIZE);
	if (flags & API_MAP_FIXED) {
		if (addr == 0 || (addr & (PAGE_SIZE - 1)) != 0) {
			return ((u64)(-API_ERR_BAD_VALUE));
		}
	} else {
		addr = vm_map_find_free(&proc->vm_map, aligned);
		if (addr == 0) {
			return ((u64)(-API_ERR_NO_MEMORY));
		}
	}

	obj = vm_object_create(VM_OBJ_FILE, aligned, vn);
	if (obj == NULL) {
		return ((u64)(-API_ERR_NO_MEMORY));
	}
	if (vm_map_insert(&proc->vm_map, addr, addr + aligned, prot, flags, 0,
		    obj, offset) != 0) {
		vm_object_unref(obj);
		return ((u64)(-API_ERR_NO_MEMORY));
	}
	vm_object_unref(obj);
	return (addr);
}

u64
api_mem_map(const void *uargs)
{
	mmap_args_t args;
	process_t *proc;
	u64 length, addr;

	proc = process_current();
	if (proc == NULL) {
		return ((u64)-API_ERR_BAD_VALUE);
	}
	if (!is_user_address(uargs, sizeof(args))) {
		return ((u64)-API_ERR_BAD_ADDR);
	}
	if (copyin(uargs, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (args.length == 0 || args.length > ~0ULL - (PAGE_SIZE - 1) ||
		(args.prot & ~(API_MAP_READ | API_MAP_WRITE | API_MAP_EXEC)) !=
			0 ||
		((args.flags & API_MAP_ANON) == 0 &&
			(args.offset & (PAGE_SIZE - 1)) != 0)) {
		return ((u64)-API_ERR_BAD_VALUE);
	}
	length = align_up(args.length, PAGE_SIZE);
	addr = args.addr;
	if (args.flags & API_MAP_GEM) {
		return (mmap_gem(proc, (u32)args.fd, length, args.prot,
			args.flags, addr, args.offset));
	}
	if (args.flags & API_MAP_ANON) {
		return (mmap_anon(proc, length, args.prot, args.flags, addr));
	}
	return (mmap_file(proc, length, args.prot, args.flags, addr, args.fd,
		args.offset));
}

int
api_mem_unmap(void *addr, u64 length)
{
	vm_map_entry_t *vma;
	process_t *proc;
	u64 vaddr, aligned;

	proc = process_current();
	if (proc == NULL || addr == NULL || length == 0 ||
		length > ~0ULL - (PAGE_SIZE - 1)) {
		return (-API_ERR_BAD_VALUE);
	}
	vaddr = (u64)addr;
	if ((vaddr & (PAGE_SIZE - 1)) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!is_user_address(addr, length)) {
		return (-API_ERR_BAD_ADDR);
	}
	vma = vm_map_lookup(&proc->vm_map, vaddr);
	if (vma == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	aligned = align_up(length, PAGE_SIZE);
	if (vm_map_remove_range(&proc->vm_map, vaddr, vaddr + aligned) != 0) {
		return (-API_ERR_NO_MEMORY);
	}
	return (0);
}
