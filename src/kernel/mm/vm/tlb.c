/* !DEFINES!

$define %type u64 as 64 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type int as 32 bit signed
$define %type tlb_batch_t as accumulated translations for one page table root
$define %func tlb_irq_save as function with args void
$define %func tlb_irq_restore as procedure with args u64
$define %func tlb_lock_enter as function with args void
$define %func tlb_lock_leave as procedure with args u64
$define %func tlb_local_range as procedure with args u64, u64, u64, u32
$define %func tlb_cpu_init as procedure with args void
$define %func tlb_ipi_init as procedure with args void
$define %func tlb_activate as procedure with args u64
$define %func tlb_active_cpus as function with args u64
$define %func tlb_flush_local as procedure with args void
$define %func tlb_poll as procedure with args void
$define %func tlb_ipi as procedure with args void
$define %func tlb_invalidate as procedure with args u64, u64, u64, u32
$define %func tlb_batch_init as procedure with args tlb_batch_t *, u64
$define %func tlb_batch_add as procedure with args tlb_batch_t *, u64, u64, u32
$define %func tlb_batch_flush as procedure with args tlb_batch_t *

*/

/* !SPACE!

$space %internal tlb_irq_save, tlb_irq_restore, tlb_lock_enter, tlb_lock_leave
$space %internal tlb_local_range
$space %export tlb_cpu_init, tlb_ipi_init, tlb_activate, tlb_active_cpus
$space %export tlb_flush_local, tlb_poll, tlb_ipi, tlb_ipi_vector
$space %export tlb_invalidate, tlb_batch_init, tlb_batch_add, tlb_batch_flush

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

#include <kernel/interrupts/apic/lapic.h>
#include <kernel/interrupts/irq.h>
#include <kernel/panic.h>
#include <kernel/smp/pcpu.h>
#include <kernel/smp/smp.h>
#include <mm/vm/pmap.h>
#include <mm/vm/tlb.h>

#define TLB_WAIT_SPINS	200000000ULL
#define CR4_PGE		(1ULL << 7)
#define CR4_PCIDE	(1ULL << 17)

_Static_assert(PCPU_MAX_CPUS == SMP_MAX_CPUS && PCPU_MAX_CPUS <= 32,
    "TLB masks must cover every SMP and PCPU slot");

static tlb_batch_t	tlb_request;
static u64		tlb_roots[PCPU_MAX_CPUS];
static u32		tlb_lock;
static u32		tlb_pending;
u32			tlb_ipi_vector;

static u64
tlb_irq_save(void)
{
	u64	flags;

	__asm__ volatile("pushfq; pop %0; cli" : "=r"(flags) :: "memory");
	return (flags);
}

static void
tlb_irq_restore(u64 flags)
{
	__asm__ volatile("push %0; popfq" :: "r"(flags) : "memory", "cc");
}

static u64
tlb_lock_enter(void)
{
	u64	flags;

	flags = tlb_irq_save();
	while (__atomic_exchange_n(&tlb_lock, 1, __ATOMIC_ACQUIRE) != 0) {
		/* A sender may be waiting for this CPU with IRQs disabled. */
		tlb_poll();
		__asm__ volatile("pause");
	}
	return (flags);
}

static void
tlb_lock_leave(u64 flags)
{
	__atomic_store_n(&tlb_lock, 0, __ATOMIC_RELEASE);
	tlb_irq_restore(flags);
}

void
tlb_flush_local(void)
{
	u64	flags, cr3, cr4;

	flags = tlb_irq_save();
	cr3 = pmap_get_cr3();
	__asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
	if ((cr4 & CR4_PGE) != 0) {
		__asm__ volatile("mov %0, %%cr4; mov %1, %%cr4"
		    :: "r"(cr4 & ~CR4_PGE), "r"(cr4) : "memory");
	} else {
		__asm__ volatile("mov %0, %%cr3" :: "r"(cr3) : "memory");
	}
	tlb_irq_restore(flags);
}

static void
tlb_local_range(u64 cr3, u64 start, u64 end, u32 flags)
{
	u64	current, va;

	current = pmap_get_cr3();
	if ((flags & TLB_SHARED) == 0 &&
	    (current & PTE_ADDR_MASK) != cr3) {
		return;
	}
	if ((flags & TLB_FULL) != 0) {
		if ((flags & TLB_SHARED) != 0) {
			tlb_flush_local();
		} else {
			__asm__ volatile("mov %0, %%cr3"
			    :: "r"(current) : "memory");
		}
		return;
	}
	for (va = start; va < end; va += PAGE_SIZE) {
		__asm__ volatile("invlpg (%0)" :: "r"(va) : "memory");
	}
}

void
tlb_poll(void)
{
	u64	flags;
	u32	bit;

	if (__atomic_load_n(&tlb_pending, __ATOMIC_ACQUIRE) == 0) {
		return;
	}
	flags = tlb_irq_save();
	bit = 1U << pcpu_id();
	if ((__atomic_load_n(&tlb_pending, __ATOMIC_ACQUIRE) & bit) != 0) {
		tlb_local_range(tlb_request.cr3, tlb_request.start,
		    tlb_request.end, tlb_request.flags);
		__atomic_fetch_and(&tlb_pending, ~bit, __ATOMIC_RELEASE);
	}
	tlb_irq_restore(flags);
}

void
tlb_ipi(void)
{
	tlb_poll();
	pcpu_current()->ipi_count++;
	lapic_eoi();
}

void
tlb_cpu_init(void)
{
	u64	flags, cr4;

	__asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
	/* Inactive roots rely on the flush performed by every CR3 switch. */
	if ((cr4 & CR4_PCIDE) != 0) {
		panic("[TLB] PCID requires a tagged context protocol\n");
	}
	flags = tlb_lock_enter();
	tlb_roots[pcpu_id()] = pmap_get_cr3() & PTE_ADDR_MASK;
	tlb_lock_leave(flags);
}

void
tlb_ipi_init(void)
{
	int	vector;

	if (tlb_ipi_vector != 0) {
		return;
	}
	vector = irq_reserve_ipi();
	if (vector < 0) {
		panic("[TLB] no interrupt vector for shootdown\n");
	}
	tlb_ipi_vector = (u32)vector;
}

void
tlb_activate(u64 cr3)
{
	u64	flags;

	cr3 &= PTE_ADDR_MASK;
	if (cr3 == 0) {
		panic("[TLB] cannot activate a null page table\n");
	}
	flags = tlb_lock_enter();
	if ((pmap_get_cr3() & PTE_ADDR_MASK) != cr3) {
		__asm__ volatile("mov %0, %%cr3" :: "r"(cr3) : "memory");
	}
	/* Switching and target selection share the same interlock. */
	tlb_roots[pcpu_id()] = cr3;
	tlb_lock_leave(flags);
}

u32
tlb_active_cpus(u64 cr3)
{
	u64	flags;
	u32	mask, cpu;

	cr3 &= PTE_ADDR_MASK;
	flags = tlb_lock_enter();
	mask = 0;
	for (cpu = 0; cpu < PCPU_MAX_CPUS; cpu++) {
		if (cr3 != 0 && tlb_roots[cpu] == cr3) {
			mask |= 1U << cpu;
		}
	}
	tlb_lock_leave(flags);
	return (mask);
}

void
tlb_invalidate(u64 cr3, u64 start, u64 end, u32 flags)
{
	u64	irq_flags, spins;
	u32	mask, cpu, self;

	cr3 &= PTE_ADDR_MASK;
	if ((start >> 63) != 0 ||
	    (end > start && ((end - 1) >> 63) != 0)) {
		flags |= TLB_SHARED;
	}
	if ((flags & TLB_FULL) == 0) {
		if (end <= start) {
			return;
		}
		start &= ~((u64)PAGE_SIZE - 1);
		if (end > ~0ULL - (PAGE_SIZE - 1)) {
			flags |= TLB_FULL;
		} else {
			end = (end + PAGE_SIZE - 1) & ~((u64)PAGE_SIZE - 1);
			if ((end - start) / PAGE_SIZE > TLB_MAX_PAGES) {
				flags |= TLB_FULL;
			}
		}
	}
	irq_flags = tlb_lock_enter();
	self = pcpu_id();
	mask = 0;
	for (cpu = 0; cpu < PCPU_MAX_CPUS; cpu++) {
		if (cpu != self && __atomic_load_n(&smp_cpu_map[cpu].online,
		    __ATOMIC_ACQUIRE) != 0 &&
		    ((flags & TLB_SHARED) != 0 || tlb_roots[cpu] == cr3)) {
			mask |= 1U << cpu;
		}
	}
	if (mask != 0 && (tlb_ipi_vector == 0 || !lapic_is_enabled())) {
		panic("[TLB] remote invalidation before IPI initialization\n");
	}
	tlb_request.cr3 = cr3;
	tlb_request.start = start;
	tlb_request.end = end;
	tlb_request.flags = flags;
	__atomic_store_n(&tlb_pending, mask, __ATOMIC_RELEASE);
	for (cpu = 0; cpu < PCPU_MAX_CPUS; cpu++) {
		if ((mask & (1U << cpu)) != 0) {
			lapic_icr_send(tlb_ipi_vector,
			    smp_cpu_map[cpu].lapic_id);
		}
	}
	tlb_local_range(cr3, start, end, flags);
	spins = 0;
	while (__atomic_load_n(&tlb_pending, __ATOMIC_ACQUIRE) != 0) {
		if (++spins == TLB_WAIT_SPINS) {
			panic("[TLB] shootdown stalled on CPU mask 0x%x\n",
			    __atomic_load_n(&tlb_pending, __ATOMIC_RELAXED));
		}
		__asm__ volatile("pause");
	}
	tlb_lock_leave(irq_flags);
}

void
tlb_batch_init(tlb_batch_t *batch, u64 cr3)
{
	batch->cr3 = cr3 & PTE_ADDR_MASK;
	batch->start = 0;
	batch->end = 0;
	batch->flags = 0;
	batch->pending = 0;
}

void
tlb_batch_add(tlb_batch_t *batch, u64 start, u64 end, u32 flags)
{
	if (end <= start) {
		flags |= TLB_FULL;
	}
	if (batch->pending == 0) {
		batch->start = start;
		batch->end = end;
	} else {
		if (start < batch->start) {
			batch->start = start;
		}
		if (end > batch->end) {
			batch->end = end;
		}
	}
	batch->flags |= flags;
	batch->pending = 1;
}

void
tlb_batch_flush(tlb_batch_t *batch)
{
	if (batch->pending != 0) {
		tlb_invalidate(batch->cr3, batch->start, batch->end,
		    batch->flags);
		tlb_batch_init(batch, batch->cr3);
	}
}
