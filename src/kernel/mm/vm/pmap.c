/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type tlb_batch_t as accumulated translations for one page table root
$define %type struct pmap_device_mapping as a kernel device mapping

$define %func pmap_alloc_table as function with args void
$define %func pmap_table_ptr as function with args u64
$define %func pmap_changed as procedure with args tlb_batch_t *, u64, u64, u32
$define %func pmap_assert_inactive as procedure with args u64
$define %func pmap_alloc_zeroed_page as function with args void
$define %func pmap_free_phys_page as procedure with args u64
$define %func pmap_wrmsr as procedure with args u32, u64
$define %func pmap_rdmsr as function with args u32
$define %func split_huge_pde as function with args u64 *, u16, u64
$define %func get_next_level_from as function with args u64 *, u16, int,
	u64, tlb_batch_t *
$define %func pmap_share_user_pages_cow as function with args u64 *, u64 *
$define %func pmap_init as procedure with args void
$define %func pmap_is_initialized as function with args void
$define %func pmap_enter as procedure with args u64, u64, u64
$define %func pmap_remove as procedure with args u64
$define %func pmap_extract as function with args u64
$define %func pmap_enter_in as procedure with args u64 *, u64, u64, u64
$define %func pmap_enter_batch as procedure with args tlb_batch_t *, u64,
	u64, u64
$define %func pmap_remove_batch as procedure with args tlb_batch_t *, u64
$define %func pmap_extract_in as function with args u64, u64
$define %func pmap_extract_flags_in as function with args u64, u64
$define %func pmap_create as function with args void
$define %func pmap_kernel_cr3 as function with args void
$define %func pmap_extract_flags as function with args u64
$define %func pmap_clear_user_range as procedure with args u64, u64
$define %func pmap_clone as function with args u64
$define %func pmap_destroy as procedure with args u64
$define %func pmap_destroy_page_tables_only as procedure with args u64
$define %func pmap_cpuid as procedure with args u32, u32 *, u32 *, u32 *, u32 *
$define %func pmap_pat_init as procedure with args void
$define %func pmap_pat_is_wc_available as function with args void
$define %func pmap_direct_map as function with args u64, u64
$define %func pmap_map_pages as function with args tlb_batch_t *, u64, u64,
	u64, u64
$define %func pmap_device_alloc_va as function with args u64
$define %func pmap_device_insert as procedure with args
	struct pmap_device_mapping *
$define %func pmap_map_range as function with args u64, u64, u64
$define %func pmap_map_mmio as function with args u64, u64
$define %func pmap_unmap_mmio as procedure with args void *, u64
$define %func pmap_map_framebuffer as function with args u64, u64

$const PMAP_DEVICE_BASE as first virtual address reserved for device mappings
$const PMAP_DEVICE_END as exclusive end of the device mapping area

*/

/* !SPACE!

$space %internal pmap_alloc_table, pmap_alloc_zeroed_page
$space %internal pmap_table_ptr, pmap_changed, pmap_assert_inactive
$space %internal pmap_free_phys_page, pmap_wrmsr, pmap_rdmsr
$space %internal split_huge_pde, get_next_level_from
$space %internal pmap_share_user_pages_cow
$space %internal pmap_cpuid, pmap_map_pages, pmap_map_range
$space %internal pmap_device_alloc_va, pmap_device_insert
$space %internal struct pmap_device_mapping
$space %export pmap_init, pmap_is_initialized, pmap_enter
$space %export pmap_remove, pmap_extract, pmap_enter_in
$space %export pmap_enter_batch, pmap_remove_batch
$space %export pmap_extract_in, pmap_extract_flags_in
$space %export pmap_create, pmap_kernel_cr3, pmap_extract_flags
$space %export pmap_clear_user_range, pmap_clone, pmap_destroy
$space %export pmap_destroy_page_tables_only
$space %export pmap_pat_init, pmap_pat_is_wc_available
$space %export pmap_direct_map
$space %export pmap_map_mmio, pmap_unmap_mmio, pmap_map_framebuffer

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

#include <mm/vm/pmap.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>
#include <mm/vm/vm_page.h>
#include <kernel/panic.h>
#include <kernel/sync/sync.h>

#define MSR_EFER		0xC0000080
#define EFER_NXE		(1ULL << 11)
#define MSR_IA32_PAT		0x277
#define PAT_TYPE_UC		0x00ULL
#define PAT_TYPE_WC		0x01ULL
#define PAT_TYPE_WT		0x04ULL
#define PAT_TYPE_WP		0x05ULL
#define PAT_TYPE_UC_MINUS	0x07ULL
#define PAT_TYPE_WB		0x06ULL
#define PAT_ENTRY(idx, type)	((type) << ((idx) * 8))
#define CPUID_FEAT_EDX_PAT	(1U << 16)
#define CPUID_EXT_MAX		0x80000000U
#define CPUID_ADDR_WIDTH	0x80000008U
#define PMAP_PHYS_BITS_MAX	52
#define PMAP_DEVICE_BASE	(DMAP_BASE + PMAP_DMAP_SIZE)
#define PMAP_DEVICE_END		(DMAP_BASE + (1ULL << 39))

struct pmap_device_mapping {
	struct pmap_device_mapping	*next;
	u64				start, end, vaddr, cache_flags;
	u32				refs;
	u32				pad;
};

static struct pmap_device_mapping	*pmap_device_mappings;
static spin_t	pmap_device_lock = SPIN_INITIALIZER("pmap-device", LO_PMAP);
static u64	pmap_phys_limit = PMAP_DMAP_SIZE;
static u64	g_kernel_cr3 = 0;
static int	pmap_initialized = 0;
static int	pmap_pat_wc_ready = 0;

static void
pmap_changed(tlb_batch_t *batch, u64 vaddr, u64 old, u32 flags)
{
	if (((vaddr >> 39) & 0x1FF) >= 256 || (old & PTE_GLOBAL) != 0) {
		flags |= TLB_SHARED;
	}
	vaddr &= ~((u64)PAGE_SIZE - 1);
	tlb_batch_add(batch, vaddr, vaddr + PAGE_SIZE, flags);
}

static void
pmap_assert_inactive(u64 cr3)
{
	if (tlb_active_cpus(cr3) != 0) {
		panic("[PMAP] freeing active page table %p\n", (void *)cr3);
	}
}

static u64 *
pmap_table_ptr(u64 phys)
{
	return ((u64 *)((phys & PTE_ADDR_MASK) + DMAP_BASE));
}

static u64 *
pmap_alloc_table(void)
{
	u64	phys;

	phys = vm_page_alloc_phys(VM_ALLOC_WIRED);
	if (phys == 0) {
		return (NULL);
	}
	memset(pmap_table_ptr(phys), 0, PAGE_SIZE);
	return ((u64 *)phys);
}

static u64
pmap_alloc_zeroed_page(void)
{
	u64	phys;

	phys = vm_page_alloc_phys(0);
	if (phys == 0) {
		return (0);
	}
	memset((void *)(phys + DMAP_BASE), 0, PAGE_SIZE);
	return (phys);
}

static void
pmap_free_phys_page(u64 phys)
{
	if (phys != 0) {
		vm_page_free_phys(phys & PTE_ADDR_MASK);
	}
}

static void
pmap_wrmsr(u32 msr, u64 value)
{
	u32	low;
	u32	high;

	low = value & 0xFFFFFFFF;
	high = value >> 32;
	__asm__ volatile("wrmsr" : : "c"(msr), "a"(low),
	    "d"(high));
}

static u64
pmap_rdmsr(u32 msr)
{
	u32	low;
	u32	high;

	__asm__ volatile("rdmsr" : "=a"(low), "=d"(high) :
	    "c"(msr));
	return (((u64)high << 32) | low);
}

static void
pmap_cpuid(u32 leaf, u32 *eax, u32 *ebx, u32 *ecx, u32 *edx)
{
	u32	a, b, c, d;

	__asm__ volatile("cpuid"
	    : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
	    : "a"(leaf), "c"(0));
	if (eax) {
		*eax = a;
	}
	if (ebx) {
		*ebx = b;
	}
	if (ecx) {
		*ecx = c;
	}
	if (edx) {
		*edx = d;
	}
}

void
pmap_pat_init(void)
{
	u64	pat;
	u32	edx;

	pmap_pat_wc_ready = 0;
	edx = 0;
	pmap_cpuid(1, NULL, NULL, NULL, &edx);
	if (!(edx & CPUID_FEAT_EDX_PAT)) {
		printk("[PMAP] PAT unsupported, framebuffer stays UC\n");
		return;
	}

	pat = pmap_rdmsr(MSR_IA32_PAT);
	pat &= ~(0xFFULL << (4 * 8));
	pat |= PAT_ENTRY(4, PAT_TYPE_WC);

	pmap_wrmsr(MSR_IA32_PAT, pat);
	tlb_flush_local();

	pmap_pat_wc_ready = 1;
	printk("[PMAP] PAT programmed, PA4=WC\n");
}

int
pmap_pat_is_wc_available(void)
{
	return (pmap_pat_wc_ready);
}

static u64 *
split_huge_pde(u64 *pd, u16 pd_index, u64 flags)
{
	u64	*pdv;
	u64	*pt;
	u64	*ptv;
	u64	base;
	u64	pde_flags;
	u64	entry_flags;
	u64	new_pde;
	u64	pde;
	u64	i;

	pdv = pmap_table_ptr((u64)pd);
	pde = pdv[pd_index];
	if (!(pde & PTE_PRESENT) || !(pde & PTE_HUGE)) {
		return (NULL);
	}

	base = pde & PTE_ADDR_MASK & ~((1ULL << 21) - 1);
	pde_flags = pde & PTE_FLAGS_MASK;

	pt = pmap_alloc_table();
	if (pt == NULL) {
		printk("[PMAP] split huge page failed\n");
		return (NULL);
	}
	ptv = pmap_table_ptr((u64)pt);
	memset(ptv, 0, PAGE_SIZE);

	entry_flags = (pde_flags & ~PTE_HUGE) | PTE_PRESENT;
	/* The PAT bit moves from bit 12 in a huge PDE to bit 7 in a PTE. */
	if ((pde & (1ULL << 12)) != 0) {
		entry_flags |= PTE_PAT;
	}
	for (i = 0; i < 512; i++) {
		ptv[i] = (base + (i * PAGE_SIZE)) | entry_flags;
	}

	new_pde = (u64)pt | PTE_PRESENT | PTE_RW;
	if (flags & PTE_USER) {
		new_pde |= PTE_USER;
	} else if (pde_flags & PTE_USER) {
		new_pde |= PTE_USER;
	}
	pdv[pd_index] = new_pde;

	return (pt);
}

void
pmap_init(void)
{
	u64	efer, cr3;
	u32	max_leaf, phys_bits;

	efer = pmap_rdmsr(MSR_EFER);
	if (!(efer & EFER_NXE)) {
		pmap_wrmsr(MSR_EFER, efer | EFER_NXE);
	}
	pmap_pat_init();
	tlb_cpu_init();
	cr3 = pmap_get_cr3();
	if (g_kernel_cr3 == 0) {
		pmap_cpuid(CPUID_EXT_MAX, &max_leaf, NULL, NULL, NULL);
		if (max_leaf >= CPUID_ADDR_WIDTH) {
			pmap_cpuid(CPUID_ADDR_WIDTH, &phys_bits, NULL, NULL,
			    NULL);
			phys_bits &= 0xFFU;
			if (phys_bits >= 32 && phys_bits <= PMAP_PHYS_BITS_MAX) {
				pmap_phys_limit = 1ULL << phys_bits;
			}
		}
		g_kernel_cr3 = cr3;
	}
	printk("[PMAP] Initialized. CR3: %p\n",
	    (void *)cr3);
	pmap_initialized = 1;
}

int
pmap_is_initialized(void)
{
	u64	efer;

	if (!pmap_initialized) {
		return (0);
	}
	efer = pmap_rdmsr(MSR_EFER);
	if (!(efer & EFER_NXE)) {
		return (0);
	}
	return (g_kernel_cr3 != 0);
}

static u64 *
get_next_level_from(u64 *current_table, u16 index, int alloc,
    u64 flags, tlb_batch_t *batch)
{
	u64	*table;
	u64	*new_table;
	u64	*old_table;
	u64	entry;
	u64	new_entry;

	table = pmap_table_ptr((u64)current_table);
	entry = table[index];

	if (entry & PTE_PRESENT) {
		if ((entry & PTE_HUGE) != 0) {
			return (NULL);
		}
		if (flags & PTE_USER) {
			if (!(entry & PTE_USER)) {
				old_table = pmap_table_ptr(entry);
				new_table = pmap_alloc_table();
				if (new_table == NULL) {
					printk("[PMAP] alloc "
					    "table failed\n");
					return (NULL);
				}
				memcpy(pmap_table_ptr((u64)new_table), old_table,
				    PAGE_SIZE);
				new_entry = ((u64)new_table) |
				    (entry & PTE_FLAGS_MASK) |
				    PTE_USER | PTE_PRESENT;
				table[index] = new_entry;
				/* Flush users of the replaced ancestor. */
				tlb_batch_add(batch, 0, 0,
				    TLB_FULL | TLB_SHARED);
				entry = new_entry;
			} else {
				table[index] |= PTE_USER;
			}
		}
		return ((u64 *)(entry & PTE_ADDR_MASK));
	}

	if (!alloc) {
		return (NULL);
	}

	new_table = pmap_alloc_table();
	if (new_table == NULL) {
		printk("[PMAP] alloc table failed\n");
		return (NULL);
	}

	new_entry = (u64)new_table | PTE_PRESENT | PTE_RW;
	if (flags & PTE_USER) {
		new_entry |= PTE_USER;
	}

	table[index] = new_entry;
	return (new_table);
}

void
pmap_enter(u64 vaddr, u64 paddr, u64 flags)
{
	tlb_batch_t	batch;

	tlb_batch_init(&batch, pmap_get_cr3());
	pmap_enter_batch(&batch, vaddr, paddr, flags);
	tlb_batch_flush(&batch);
}

void
pmap_enter_batch(tlb_batch_t *batch, u64 vaddr, u64 paddr, u64 flags)
{
	u64	*pml4;
	u64	*pdpt;
	u64	*pd;
	u64	*pdv;
	u64	*pt;
	u64	*ptv;
	u64	pml4_index;
	u64	pdpt_index;
	u64	pd_index;
	u64	pt_index;
	u64	pde;
	u64	pte;

	if ((flags & PTE_USER) != 0) {
		flags &= ~PTE_GLOBAL;
	}
	pml4_index = (vaddr >> 39) & 0x1FF;
	pdpt_index = (vaddr >> 30) & 0x1FF;
	pd_index = (vaddr >> 21) & 0x1FF;
	pt_index = (vaddr >> 12) & 0x1FF;

	pml4 = (u64 *)batch->cr3;
	if (pml4 == NULL) {
		return;
	}

	pdpt = get_next_level_from(pml4, (u16)pml4_index, 1,
	    flags, batch);
	if (pdpt == NULL) {
		return;
	}

	pd = get_next_level_from(pdpt, (u16)pdpt_index, 1,
	    flags, batch);
	if (pd == NULL) {
		return;
	}

	pdv = pmap_table_ptr((u64)pd);
	pde = pdv[pd_index];
	if ((pde & PTE_PRESENT) && (pde & PTE_HUGE)) {
		if (split_huge_pde(pd, (u16)pd_index, flags)
		    == NULL) {
			return;
		}
		pmap_changed(batch, vaddr, pde, TLB_FULL);
	}

	pt = get_next_level_from(pd, (u16)pd_index, 1, flags, batch);
	if (pt == NULL) {
		return;
	}

	ptv = pmap_table_ptr((u64)pt);
	pte = ptv[pt_index];
	if ((pte & PTE_PRESENT) != 0 &&
	    (pte & PTE_ADDR_MASK) == (paddr & PTE_ADDR_MASK)) {
		flags |= pte & PTE_PMAP_REF;
	}
	paddr = (paddr & PTE_ADDR_MASK) |
	    (flags & PTE_FLAGS_MASK) | PTE_PRESENT;
	if (pte != paddr) {
		ptv[pt_index] = paddr;
		pmap_changed(batch, vaddr, pte | paddr, 0);
	}
}

void
pmap_remove(u64 vaddr)
{
	tlb_batch_t	batch;

	tlb_batch_init(&batch, pmap_get_cr3());
	pmap_remove_batch(&batch, vaddr);
	tlb_batch_flush(&batch);
}

void
pmap_remove_batch(tlb_batch_t *batch, u64 vaddr)
{
	u64	*pml4;
	u64	*pdpt;
	u64	*pd;
	u64	*pt;
	u64	*ptv;
	u64	*pdv;
	u64	pde, pte;
	u64	pml4_index;
	u64	pdpt_index;
	u64	pd_index;
	u64	pt_index;

	pml4_index = (vaddr >> 39) & 0x1FF;
	pdpt_index = (vaddr >> 30) & 0x1FF;
	pd_index = (vaddr >> 21) & 0x1FF;
	pt_index = (vaddr >> 12) & 0x1FF;

	pml4 = (u64 *)batch->cr3;
	if (pml4 == NULL) {
		return;
	}

	pdpt = get_next_level_from(pml4, (u16)pml4_index, 0, 0, NULL);
	if (pdpt == NULL) {
		return;
	}

	pd = get_next_level_from(pdpt, (u16)pdpt_index, 0, 0, NULL);
	if (pd == NULL) {
		return;
	}

	pdv = pmap_table_ptr((u64)pd);
	pde = pdv[pd_index];
	if ((pde & (PTE_PRESENT | PTE_HUGE)) ==
	    (PTE_PRESENT | PTE_HUGE)) {
		if (split_huge_pde(pd, (u16)pd_index, pde) == NULL) {
			return;
		}
		pmap_changed(batch, vaddr, pde, TLB_FULL);
	}
	pt = get_next_level_from(pd, (u16)pd_index, 0, 0, NULL);
	if (pt == NULL) {
		return;
	}

	ptv = pmap_table_ptr((u64)pt);
	pte = ptv[pt_index];
	if ((pte & PTE_PRESENT) != 0) {
		ptv[pt_index] = 0;
		pmap_changed(batch, vaddr, pte, 0);
	}
}

void *
pmap_direct_map(u64 paddr, u64 size)
{
	if (paddr == 0 || size == 0 || paddr >= PMAP_DMAP_SIZE ||
	    size > PMAP_DMAP_SIZE - paddr) {
		return (NULL);
	}
	return ((void *)(DMAP_BASE + paddr));
}

static u64
pmap_map_pages(tlb_batch_t *batch, u64 vaddr, u64 start, u64 end,
    u64 cache_flags)
{
	u64	page, flags, mask;

	flags = PTE_PRESENT | PTE_RW | PTE_NX | cache_flags;
	mask = PTE_PRESENT | PTE_RW | PTE_USER | PTE_NX | PTE_PAT |
	    PMAP_CACHE_UC;
	for (page = start; page < end; page += PAGE_SIZE) {
		pmap_enter_batch(batch, vaddr, page, flags);
		if (pmap_extract_in(batch->cr3, vaddr) != page ||
		    (pmap_extract_flags_in(batch->cr3, vaddr) & mask) != flags) {
			break;
		}
		vaddr += PAGE_SIZE;
	}
	return (page);
}

static u64
pmap_device_alloc_va(u64 span)
{
	struct pmap_device_mapping	*mapping;
	u64				vaddr, mapping_end;

	vaddr = PMAP_DEVICE_BASE;
	for (mapping = pmap_device_mappings; mapping != NULL;
	    mapping = mapping->next) {
		if (mapping->vaddr >= vaddr &&
		    mapping->vaddr - vaddr >= span) {
			return (vaddr);
		}
		mapping_end = mapping->vaddr +
		    (mapping->end - mapping->start);
		if (mapping_end > vaddr) {
			vaddr = mapping_end;
		}
	}
	if (span > PMAP_DEVICE_END - vaddr) {
		return (0);
	}
	return (vaddr);
}

static void
pmap_device_insert(struct pmap_device_mapping *mapping)
{
	struct pmap_device_mapping	**link;

	link = &pmap_device_mappings;
	while (*link != NULL && (*link)->vaddr < mapping->vaddr) {
		link = &(*link)->next;
	}
	mapping->next = *link;
	*link = mapping;
}

static void *
pmap_map_range(u64 paddr, u64 size, u64 cache_flags)
{
	tlb_batch_t			batch;
	struct pmap_device_mapping	*mapping;
	void				*result;
	u64				cr3, start, end, vaddr, mapped;

	cr3 = pmap_kernel_cr3();
	if (cr3 == 0 || size == 0 || paddr >= pmap_phys_limit ||
	    size > pmap_phys_limit - paddr) {
		return (NULL);
	}

	start = paddr & ~((u64)PAGE_SIZE - 1);
	end = (paddr + size + PAGE_SIZE - 1) & ~((u64)PAGE_SIZE - 1);
	result = NULL;
	tlb_batch_init(&batch, cr3);
	spin_lock(&pmap_device_lock);
	for (mapping = pmap_device_mappings; mapping != NULL;
	    mapping = mapping->next) {
		if (start >= mapping->end || end <= mapping->start) {
			continue;
		}
		if (cache_flags != mapping->cache_flags) {
			goto out;
		}
		if (end > PMAP_DMAP_SIZE &&
		    start >= mapping->start && end <= mapping->end) {
			mapping->refs++;
			result = (void *)(mapping->vaddr +
			    (paddr - mapping->start));
			goto out;
		}
	}

	if (end <= PMAP_DMAP_SIZE) {
		if (pmap_map_pages(&batch, DMAP_BASE + start, start, end,
		    cache_flags) == end) {
			result = (void *)(DMAP_BASE + paddr);
		}
		goto out;
	}

	vaddr = pmap_device_alloc_va(end - start);
	if (vaddr == 0) {
		goto out;
	}
	mapping = kmem_alloc(sizeof(*mapping));
	if (mapping == NULL) {
		goto out;
	}

	mapped = pmap_map_pages(&batch, vaddr, start, end, cache_flags);
	if (mapped != end) {
		goto rollback;
	}
	if (start < PMAP_DMAP_SIZE &&
	    pmap_map_pages(&batch, DMAP_BASE + start, start, PMAP_DMAP_SIZE,
	    cache_flags) != PMAP_DMAP_SIZE) {
		goto rollback;
	}

	mapping->start = start;
	mapping->end = end;
	mapping->vaddr = vaddr;
	mapping->cache_flags = cache_flags;
	mapping->refs = 1;
	mapping->pad = 0;
	pmap_device_insert(mapping);
	result = (void *)(vaddr + (paddr - start));
	goto out;

rollback:
	while (mapped > start) {
		mapped -= PAGE_SIZE;
		pmap_remove_batch(&batch, vaddr + (mapped - start));
	}
	kmem_free(mapping);
out:
	tlb_batch_flush(&batch);
	spin_unlock(&pmap_device_lock);
	return (result);
}

void *
pmap_map_mmio(u64 paddr, u64 size)
{
	return (pmap_map_range(paddr, size, PMAP_CACHE_UC));
}

void
pmap_unmap_mmio(void *virt, u64 size)
{
	tlb_batch_t			batch;
	struct pmap_device_mapping	**link;
	struct pmap_device_mapping	*mapping;
	u64				cr3, vaddr, span, page, end;

	if (virt == NULL || size == 0) {
		return;
	}
	vaddr = (u64)virt;
	if (vaddr >= DMAP_BASE && vaddr < PMAP_DEVICE_BASE) {
		/* Direct-map MMIO aliases live in the static kernel dmap. */
		return;
	}
	if (vaddr < PMAP_DEVICE_BASE || vaddr >= PMAP_DEVICE_END ||
	    size > PMAP_DEVICE_END - vaddr) {
		return;
	}
	cr3 = pmap_kernel_cr3();
	if (cr3 == 0) {
		return;
	}

	tlb_batch_init(&batch, cr3);
	spin_lock(&pmap_device_lock);
	for (link = &pmap_device_mappings; *link != NULL;
	    link = &(*link)->next) {
		mapping = *link;
		span = mapping->end - mapping->start;
		if (vaddr < mapping->vaddr ||
		    vaddr + size > mapping->vaddr + span) {
			continue;
		}
		if (mapping->refs > 1) {
			mapping->refs--;
			break;
		}
		*link = mapping->next;
		end = mapping->vaddr + span;
		for (page = mapping->vaddr; page < end; page += PAGE_SIZE) {
			pmap_remove_batch(&batch, page);
		}
		kmem_free(mapping);
		break;
	}
	tlb_batch_flush(&batch);
	spin_unlock(&pmap_device_lock);
}

void *
pmap_map_framebuffer(u64 paddr, u64 size)
{
	u64	cache;

	cache = pmap_pat_wc_ready ? PMAP_CACHE_WC : PMAP_CACHE_UC;
	return (pmap_map_range(paddr, size, cache));
}

u64
pmap_extract(u64 vaddr)
{
	return (pmap_extract_in(pmap_get_cr3(), vaddr));
}

u64
pmap_extract_in(u64 cr3, u64 vaddr)
{
	u64	*pml4;
	u64	*pdpt;
	u64	*pd;
	u64	*pt;
	u64	pml4_index;
	u64	pdpt_index;
	u64	pd_index;
	u64	pt_index;
	u64	pml4e;
	u64	pdpte;
	u64	pde;
	u64	pte;

	pml4_index = (vaddr >> 39) & 0x1FF;
	pdpt_index = (vaddr >> 30) & 0x1FF;
	pd_index = (vaddr >> 21) & 0x1FF;
	pt_index = (vaddr >> 12) & 0x1FF;

	if ((cr3 & PTE_ADDR_MASK) == 0) {
		return (0);
	}
	pml4 = pmap_table_ptr(cr3);

	pml4e = pml4[pml4_index];
	if (!(pml4e & PTE_PRESENT)) {
		return (0);
	}
	pdpt = pmap_table_ptr(pml4e);

	pdpte = pdpt[pdpt_index];
	if (!(pdpte & PTE_PRESENT)) {
		return (0);
	}

	if (pdpte & PTE_HUGE) {
		return ((pdpte & PTE_ADDR_MASK & ~((1ULL << 30) - 1)) +
		    (vaddr & 0x3FFFFFFF));
	}

	pd = pmap_table_ptr(pdpte);
	pde = pd[pd_index];
	if (!(pde & PTE_PRESENT)) {
		return (0);
	}

	if (pde & PTE_HUGE) {
		return ((pde & PTE_ADDR_MASK & ~((1ULL << 21) - 1)) +
		    (vaddr & 0x1FFFFF));
	}

	pt = pmap_table_ptr(pde);
	pte = pt[pt_index];
	if (!(pte & PTE_PRESENT)) {
		return (0);
	}

	return ((pte & PTE_ADDR_MASK) + (vaddr & 0xFFF));
}

void
pmap_enter_in(u64 *pml4, u64 vaddr, u64 paddr, u64 flags)
{
	tlb_batch_t	batch;

	tlb_batch_init(&batch, (u64)pml4);
	pmap_enter_batch(&batch, vaddr, paddr, flags);
	tlb_batch_flush(&batch);
}

u64
pmap_create(void)
{
	u64	*src_pml4;
	u64	*src_pml4v;
	u64	*new_pml4;
	u64	*new_pml4v;
	int	i;

	src_pml4 = (u64 *)(pmap_kernel_cr3() & PTE_ADDR_MASK);
	new_pml4 = pmap_alloc_table();
	if (new_pml4 == NULL) {
		return (0);
	}
	src_pml4v = pmap_table_ptr((u64)src_pml4);
	new_pml4v = pmap_table_ptr((u64)new_pml4);
	for (i = 0; i < 512; i++) {
		if (i == 0) {
			continue;
		}
		if (i > 0 && i < 256) {
			continue;
		}
		if (!(src_pml4v[i] & PTE_PRESENT)) {
			continue;
		}
		new_pml4v[i] = src_pml4v[i];
	}

	/* User paging structures are allocated lazily by pmap_enter(). */

	return ((u64)new_pml4);
}

u64
pmap_kernel_cr3(void)
{
	return (g_kernel_cr3);
}

u64
pmap_extract_flags(u64 vaddr)
{
	return (pmap_extract_flags_in(pmap_get_cr3(), vaddr));
}

u64
pmap_extract_flags_in(u64 cr3, u64 vaddr)
{
	u64	*pml4;
	u64	*pdpt;
	u64	*pd;
	u64	*pt;
	u64	pml4_index;
	u64	pdpt_index;
	u64	pd_index;
	u64	pt_index;
	u64	pml4e;
	u64	pdpte;
	u64	pde;
	u64	pte;

	pml4_index = (vaddr >> 39) & 0x1FF;
	pdpt_index = (vaddr >> 30) & 0x1FF;
	pd_index = (vaddr >> 21) & 0x1FF;
	pt_index = (vaddr >> 12) & 0x1FF;

	if ((cr3 & PTE_ADDR_MASK) == 0) {
		return (0);
	}
	pml4 = pmap_table_ptr(cr3);

	pml4e = pml4[pml4_index];
	if (!(pml4e & PTE_PRESENT)) {
		return (0);
	}
	pdpt = pmap_table_ptr(pml4e);
	pdpte = pdpt[pdpt_index];
	if (!(pdpte & PTE_PRESENT)) {
		return (0);
	}
	if (pdpte & PTE_HUGE) {
		return ((pdpte & PTE_FLAGS_MASK & ~PTE_HUGE) |
		    ((pdpte & (1ULL << 12)) != 0 ? PTE_PAT : 0));
	}
	pd = pmap_table_ptr(pdpte);
	pde = pd[pd_index];
	if (!(pde & PTE_PRESENT)) {
		return (0);
	}
	if (pde & PTE_HUGE) {
		return ((pde & PTE_FLAGS_MASK & ~PTE_HUGE) |
		    ((pde & (1ULL << 12)) != 0 ? PTE_PAT : 0));
	}
	pt = pmap_table_ptr(pde);
	pte = pt[pt_index];
	if (!(pte & PTE_PRESENT)) {
		return (0);
	}
	return (pte & PTE_FLAGS_MASK);
}

void
pmap_clear_user_range(u64 start, u64 end)
{
	tlb_batch_t	batch;
	u64	*pml4;
	u64	*pdpt;
	u64	*pd;
	u64	*pd_phys;
	u64	*pt;
	u64	*pte_ptr;
	u64	vaddr;
	u64	pml4_index;
	u64	pdpt_index;
	u64	pd_index;
	u64	pt_index;
	u64	pml4e;
	u64	pdpte;
	u64	pde;

	if (end <= start) {
		return;
	}

	tlb_batch_init(&batch, pmap_get_cr3());
	vaddr = start & ~(PAGE_SIZE - 1);
	for (; vaddr < end; vaddr += PAGE_SIZE) {
		pml4_index = (vaddr >> 39) & 0x1FF;
		pdpt_index = (vaddr >> 30) & 0x1FF;
		pd_index = (vaddr >> 21) & 0x1FF;
		pt_index = (vaddr >> 12) & 0x1FF;

		pml4 = pmap_table_ptr(pmap_get_cr3());
		pml4e = pml4[pml4_index];
		if (!(pml4e & PTE_PRESENT)) {
			continue;
		}

		pdpt = pmap_table_ptr(pml4e);
		pdpte = pdpt[pdpt_index];
		if (!(pdpte & PTE_PRESENT)) {
			continue;
		}
		if (pdpte & PTE_HUGE) {
			continue;
		}

		pd_phys = (u64 *)(pdpte & PTE_ADDR_MASK);
		pd = pmap_table_ptr(pdpte);
		pde = pd[pd_index];
		if (!(pde & PTE_PRESENT)) {
			continue;
		}
		if (pde & PTE_HUGE) {
			if (split_huge_pde(pd_phys,
			    (u16)pd_index,
			    pde & PTE_FLAGS_MASK) == NULL) {
				continue;
			}
			pmap_changed(&batch, vaddr, pde, TLB_FULL);
			pde = pd[pd_index];
			if (!(pde & PTE_PRESENT) ||
			    (pde & PTE_HUGE)) {
				continue;
			}
		}

		pt = pmap_table_ptr(pde);
		pte_ptr = &pt[pt_index];
		if (!(*pte_ptr & PTE_PRESENT)) {
			continue;
		}
		if (*pte_ptr & PTE_USER) {
			pmap_changed(&batch, vaddr, *pte_ptr, 0);
			*pte_ptr &= ~PTE_USER;
		}
	}
	tlb_batch_flush(&batch);
}

static int
pmap_share_user_pages_cow(u64 *dst_pml4, u64 *src_pml4)
{
	tlb_batch_t	batch;
	u64	*src_pml4v;
	u64	*dst_pml4v;
	u64	*src_pdpt;
	u64	*src_pdptv;
	u64	*dst_pdpt;
	u64	*dst_pdptv;
	u64	*src_pd;
	u64	*src_pdv;
	u64	*dst_pd;
	u64	*dst_pdv;
	u64	*src_pt;
	u64	*src_ptv;
	u64	*dst_pt;
	u64	*dst_ptv;
	u64	pml4e;
	u64	pdpte;
	u64	pde;
	u64	pte;
	u64	phys;
	u64	ro_flags;
	u64	pml4_flags;
	u64	pdpt_flags;
	u64	pd_flags;
	u64	vaddr;
	u64	i;
	u64	j;
	u64	k;
	u64	l;

	tlb_batch_init(&batch, (u64)src_pml4);
	src_pml4v = pmap_table_ptr((u64)src_pml4);
	dst_pml4v = pmap_table_ptr((u64)dst_pml4);
	for (i = 0; i < 512; i++) {
		pml4e = src_pml4v[i];
		if (!(pml4e & PTE_PRESENT)) {
			continue;
		}
		if (!(pml4e & PTE_USER)) {
			dst_pml4v[i] = pml4e;
			continue;
		}

		src_pdpt = (u64 *)(pml4e & PTE_ADDR_MASK);
		src_pdptv = pmap_table_ptr((u64)src_pdpt);
		dst_pdpt = pmap_alloc_table();
		if (dst_pdpt == NULL) {
			goto fail;
		}
		dst_pdptv = pmap_table_ptr((u64)dst_pdpt);
		pml4_flags = pml4e & PTE_FLAGS_MASK;
		dst_pml4v[i] = ((u64)dst_pdpt) | pml4_flags |
		    PTE_PRESENT;

		for (j = 0; j < 512; j++) {
			pdpte = src_pdptv[j];
			if (!(pdpte & PTE_PRESENT)) {
				continue;
			}
			if (pdpte & PTE_HUGE) {
				if (!(pdpte & PTE_USER)) {
					dst_pdptv[j] = pdpte;
					continue;
				}
				printk("[PMAP] 1GB huge not "
				    "supported in clone\n");
				goto fail;
			}
			if (!(pdpte & PTE_USER)) {
				dst_pdptv[j] = pdpte;
				continue;
			}

			src_pd = (u64 *)(pdpte & PTE_ADDR_MASK);
			src_pdv = pmap_table_ptr((u64)src_pd);
			dst_pd = pmap_alloc_table();
			if (dst_pd == NULL) {
				goto fail;
			}
			dst_pdv = pmap_table_ptr((u64)dst_pd);
			pdpt_flags = pdpte & PTE_FLAGS_MASK;
			dst_pdptv[j] = ((u64)dst_pd) | pdpt_flags |
			    PTE_PRESENT;

			for (k = 0; k < 512; k++) {
				pde = src_pdv[k];
				if (!(pde & PTE_PRESENT)) {
					continue;
				}
				if (pde & PTE_HUGE) {
					if (!(pde & PTE_USER)) {
						dst_pdv[k] = pde;
						continue;
					}
					if (split_huge_pde(src_pd,
					    (u16)k,
					    pde & PTE_FLAGS_MASK)
					    == NULL) {
						goto fail;
					}
					vaddr = (i << 39) | (j << 30) |
					    (k << 21);
					pmap_changed(&batch, vaddr, pde,
					    TLB_FULL);
					pde = src_pdv[k];
					if (!(pde & PTE_PRESENT) ||
					    (pde & PTE_HUGE)) {
						continue;
					}
				}
				if (!(pde & PTE_USER)) {
					dst_pdv[k] = pde;
					continue;
				}

				src_pt = (u64 *)(pde &
				    PTE_ADDR_MASK);
				src_ptv = pmap_table_ptr((u64)src_pt);
				dst_pt = pmap_alloc_table();
				if (dst_pt == NULL) {
					goto fail;
				}
				dst_ptv = pmap_table_ptr((u64)dst_pt);
				pd_flags = pde & PTE_FLAGS_MASK;
				dst_pdv[k] = ((u64)dst_pt) |
				    (pd_flags & ~PTE_HUGE) |
				    PTE_PRESENT;

				for (l = 0; l < 512; l++) {
					pte = src_ptv[l];
					if (!(pte & PTE_PRESENT)) {
						continue;
					}
					if (!(pte & PTE_USER)) {
						dst_ptv[l] = pte;
						continue;
					}

					phys = pte & PTE_ADDR_MASK;
					vm_page_ref_phys(phys);

					ro_flags = (pte &
					    PTE_FLAGS_MASK) & ~PTE_RW;
					if (pte & PTE_RW) {
						ro_flags |= PTE_COW;
					}

					dst_ptv[l] = (phys &
					    PTE_ADDR_MASK) |
					    ro_flags | PTE_PMAP_REF | PTE_PRESENT;
					src_ptv[l] = (phys &
					    PTE_ADDR_MASK) |
					    ro_flags | PTE_PRESENT;

					vaddr = (i << 39) |
					    (j << 30) |
					    (k << 21) |
					    (l << 12);
					if ((pte & PTE_FLAGS_MASK) !=
					    ro_flags) {
						pmap_changed(&batch, vaddr,
						    pte, 0);
					}
				}
			}
		}
	}

	tlb_batch_flush(&batch);
	return (0);
fail:
	/* Partially protected source mappings also need a completed flush. */
	tlb_batch_flush(&batch);
	return (-1);
}

u64
pmap_clone(u64 src_cr3)
{
	u64	*src_pml4;
	u64	*dst_pml4;

	src_pml4 = (u64 *)(src_cr3 & PTE_ADDR_MASK);
	dst_pml4 = (u64 *)pmap_create();
	if (dst_pml4 == NULL) {
		return (0);
	}

	if (pmap_share_user_pages_cow(dst_pml4, src_pml4)
	    != 0) {
		pmap_destroy((u64)dst_pml4);
		return (0);
	}

	return ((u64)dst_pml4);
}

void
pmap_destroy(u64 cr3)
{
	u64	*pml4;
	u64	*pml4v;
	u64	*pdpt;
	u64	*pdptv;
	u64	*pd;
	u64	*pdv;
	u64	*pt;
	u64	*ptv;
	u64	pml4e;
	u64	pdpte;
	u64	pde;
	u64	pte;
	u64	i;
	u64	j;
	u64	k;
	u64	l;
	int	pdpt_has_present;
	int	pd_has_present;
	int	pt_has_present;

	pml4 = (u64 *)(cr3 & PTE_ADDR_MASK);
	if (pml4 == NULL || (cr3 & PTE_ADDR_MASK) ==
	    (g_kernel_cr3 & PTE_ADDR_MASK)) {
		return;
	}
	pmap_assert_inactive(cr3);

	pml4v = pmap_table_ptr((u64)pml4);
	for (i = 0; i < 512; i++) {
		pml4e = pml4v[i];
		if (!(pml4e & PTE_PRESENT) ||
		    !(pml4e & PTE_USER)) {
			continue;
		}
		pdpt = (u64 *)(pml4e & PTE_ADDR_MASK);
		pdptv = pmap_table_ptr((u64)pdpt);
		pdpt_has_present = 0;
		for (j = 0; j < 512; j++) {
			pdpte = pdptv[j];
			if (!(pdpte & PTE_PRESENT)) {
				continue;
			}
			if (!(pdpte & PTE_USER)) {
				pdpt_has_present = 1;
				continue;
			}
			if (pdpte & PTE_HUGE) {
				pdpt_has_present = 1;
				continue;
			}
			pd = (u64 *)(pdpte & PTE_ADDR_MASK);
			pdv = pmap_table_ptr((u64)pd);
			pd_has_present = 0;
			for (k = 0; k < 512; k++) {
				pde = pdv[k];
				if (!(pde & PTE_PRESENT)) {
					continue;
				}
				if (!(pde & PTE_USER)) {
					pd_has_present = 1;
					continue;
				}
				if (pde & PTE_HUGE) {
					pd_has_present = 1;
					continue;
				}
				pt = (u64 *)(pde & PTE_ADDR_MASK);
				ptv = pmap_table_ptr((u64)pt);
				pt_has_present = 0;
				for (l = 0; l < 512; l++) {
					pte = ptv[l];
					if (!(pte & PTE_PRESENT)) {
						continue;
					}
					if (!(pte & PTE_USER)) {
						pt_has_present = 1;
						continue;
					}
					pmap_free_phys_page(pte &
					    PTE_ADDR_MASK);
					ptv[l] = 0;
				}
				if (pt_has_present) {
					pd_has_present = 1;
				} else {
					pmap_free_phys_page((u64)pt);
					pdv[k] = 0;
				}
			}
			if (pd_has_present) {
				pdpt_has_present = 1;
			} else {
				pmap_free_phys_page((u64)pd);
				pdptv[j] = 0;
			}
		}
		if (!pdpt_has_present) {
			pmap_free_phys_page((u64)pdpt);
			pml4v[i] = 0;
		}
	}
	pmap_free_phys_page((u64)pml4);
}

void
pmap_destroy_page_tables_only(u64 cr3)
{
	u64	*pml4;
	u64	*pml4v;
	u64	*pdpt;
	u64	*pdptv;
	u64	*pd;
	u64	*pdv;
	u64	pml4e;
	u64	pdpte;
	u64	pde;
	u64	i;
	u64	j;
	u64	k;

	pml4 = (u64 *)(cr3 & PTE_ADDR_MASK);
	if (pml4 == NULL || (cr3 & PTE_ADDR_MASK) ==
	    (g_kernel_cr3 & PTE_ADDR_MASK)) {
		return;
	}
	pmap_assert_inactive(cr3);

	pml4v = pmap_table_ptr((u64)pml4);
	for (i = 0; i < 512; i++) {
		pml4e = pml4v[i];
		if (!(pml4e & PTE_PRESENT) ||
		    !(pml4e & PTE_USER)) {
			continue;
		}
		pdpt = (u64 *)(pml4e & PTE_ADDR_MASK);
		pdptv = pmap_table_ptr((u64)pdpt);
		for (j = 0; j < 512; j++) {
			pdpte = pdptv[j];
			if (!(pdpte & PTE_PRESENT) ||
			    !(pdpte & PTE_USER) ||
			    (pdpte & PTE_HUGE)) {
				continue;
			}
			pd = (u64 *)(pdpte & PTE_ADDR_MASK);
			pdv = pmap_table_ptr((u64)pd);
			for (k = 0; k < 512; k++) {
				pde = pdv[k];
				if (!(pde & PTE_PRESENT) ||
				    !(pde & PTE_USER) ||
				    (pde & PTE_HUGE)) {
					continue;
				}
				pmap_free_phys_page((u64)(u64 *)
				    (pde & PTE_ADDR_MASK));
			}
			pmap_free_phys_page((u64)pd);
		}
		pmap_free_phys_page((u64)pdpt);
	}
	pmap_free_phys_page((u64)pml4);
}
