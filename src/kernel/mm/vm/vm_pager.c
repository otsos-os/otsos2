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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type vm_pager_t as backing operations retaining a vnode or device

$define %func default_getpage as function with args vm_pager_t *pager, u64
	offset, u64 *out_phys
$define %func default_putpage as function with args vm_pager_t *pager, u64
	offset, u64 phys
$define %func default_haspage as function with args vm_pager_t *pager, u64
	offset
$define %func vm_pager_create_default as function with args u64 size
$define %func vnode_getpage as function with args vm_pager_t *pager, u64 offset,
	u64 *out_phys
$define %func vnode_putpage as function with args vm_pager_t *pager, u64 offset,
	u64 phys
$define %func vnode_haspage as function with args vm_pager_t *pager, u64 offset
$define %func vm_pager_create_vnode as function with args struct vnode *vn, u64
	size
$define %func device_getpage as function with args vm_pager_t *pager, u64
	offset, u64 *out_phys
$define %func device_putpage as function with args vm_pager_t *pager, u64
	offset, u64 phys
$define %func device_haspage as function with args vm_pager_t *pager, u64 offset
$define %func vm_pager_create_device as function with args void *data, u64 size
$define %func vm_pager_destroy as procedure with args vm_pager_t *pager

*/

/* !SPACE!

$space %internal default_getpage
$space %internal default_putpage
$space %internal default_haspage
$space %export vm_pager_create_default
$space %internal vnode_getpage
$space %internal vnode_putpage
$space %internal vnode_haspage
$space %export vm_pager_create_vnode
$space %internal device_getpage
$space %internal device_putpage
$space %internal device_haspage
$space %export vm_pager_create_device
$space %export vm_pager_destroy

*/

#include <mm/vm/vm_pager.h>
#include <mm/vm/vm_page.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <kernel/drivers/fs/vfs/vfs.h>

#define PAGE_SIZE 4096

static int
default_getpage(vm_pager_t *pager, u64 offset, u64 *out_phys)
{
	u64 phys;

	phys = vm_page_alloc_phys(0);
	if (phys == 0) {
		return (-1);
	}
	memset((void *)(phys + DMAP_BASE), 0, PAGE_SIZE);
	*out_phys = phys;
	return (0);
}

static int
default_putpage(vm_pager_t *pager, u64 offset, u64 phys)
{
	return (0);
}

static int
default_haspage(vm_pager_t *pager, u64 offset)
{
	return (0);
}

vm_pager_t *
vm_pager_create_default(u64 size)
{
	vm_pager_t *p;

	p = kmem_calloc(1, sizeof(vm_pager_t));
	if (p == NULL) {
		return (NULL);
	}
	p->type = VM_PAGER_DEFAULT;
	p->size = size;
	p->getpage = default_getpage;
	p->putpage = default_putpage;
	p->haspage = default_haspage;
	return (p);
}

static int
vnode_getpage(vm_pager_t *pager, u64 offset, u64 *out_phys)
{
	u64	phys;
	u32	bytes;
	int	n;

	if (pager == NULL || pager->vn == NULL || out_phys == NULL ||
		offset > ~0ULL - (PAGE_SIZE - 1)) {
		return (-1);
	}
	*out_phys = 0;
	phys = vm_page_alloc_phys(0);
	if (phys == 0) {
		return (-1);
	}
	memset((void *)(phys + DMAP_BASE), 0, PAGE_SIZE);
	bytes = 0;
	while (bytes < PAGE_SIZE) {
		n = vnode_read_committed(pager->vn,
		    (void *)(phys + DMAP_BASE + bytes), PAGE_SIZE - bytes,
		    offset + bytes);
		if (n < 0) {
			vm_page_free_phys(phys);
			printk("[VM] file read failed: %s "
			       "offset=%llu error=%d\n",
				pager->vn->path != NULL ? pager->vn->path
							: pager->vn->name,
				(unsigned long long)(offset + bytes), n);
			return (n);
		}
		if (n == 0) {
			break;
		}
		if ((u32)n > PAGE_SIZE - bytes) {
			vm_page_free_phys(phys);
			return (-1);
		}
		bytes += (u32)n;
	}
	if (bytes == 0) {
		vm_page_free_phys(phys);
		return (-1);
	}
	*out_phys = phys;
	return (0);
}

static int
vnode_putpage(vm_pager_t *pager, u64 offset, u64 phys)
{
	return (0);
}

static int
vnode_haspage(vm_pager_t *pager, u64 offset)
{
	return (1);
}

vm_pager_t *
vm_pager_create_vnode(struct vnode *vn, u64 size)
{
	vm_pager_t	*p;

	if (vn == NULL || (vn->read_fn == NULL && vn->submit == NULL)) {
		return (NULL);
	}
	p = kmem_calloc(1, sizeof(*p));
	if (p == NULL) {
		return (NULL);
	}
	p->type = VM_PAGER_VNODE;
	p->size = size;
	p->vn = vnode_acquire(vn);
	if (p->vn == NULL) {
		kmem_free(p);
		return (NULL);
	}
	p->getpage = vnode_getpage;
	p->putpage = vnode_putpage;
	p->haspage = vnode_haspage;
	return (p);
}

static int
device_getpage(vm_pager_t *pager, u64 offset, u64 *out_phys)
{
	if (out_phys == NULL || offset >= pager->size ||
		(offset & 4095U) != 0 || (u64)pager->handle > ~0ULL - offset) {
		return (-1);
	}
	*out_phys = (u64)pager->handle + offset;
	return (0);
}

static int
device_putpage(vm_pager_t *pager, u64 offset, u64 phys)
{
	return (0);
}

static int
device_haspage(vm_pager_t *pager, u64 offset)
{
	return (offset < pager->size && (offset & 4095U) == 0);
}

vm_pager_t *
vm_pager_create_device(void *data, u64 size)
{
	vm_pager_t *p;

	if (((u64)data & 4095U) != 0 ||
		(size != 0 && size - 1 > ~0ULL - (u64)data)) {
		return (NULL);
	}
	p = kmem_calloc(1, sizeof(vm_pager_t));
	if (p == NULL) {
		return (NULL);
	}
	p->type = VM_PAGER_DEVICE;
	p->size = size;
	p->handle = data;
	p->getpage = device_getpage;
	p->putpage = device_putpage;
	p->haspage = device_haspage;
	return (p);
}

void
vm_pager_destroy(vm_pager_t *pager)
{
	if (pager == NULL) {
		return;
	}
	if (pager->vn != NULL) {
		vnode_release(pager->vn);
		pager->vn = NULL;
	}
	kmem_free(pager);
}
