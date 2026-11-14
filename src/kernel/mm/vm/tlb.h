/* !DEFINES!

$define %type u64 as 64 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type tlb_batch_t as accumulated translations for one page table root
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

#ifndef KERNEL_MM_VM_TLB_H
#define KERNEL_MM_VM_TLB_H

#include <mlibc/mlibc.h>

#define TLB_SHARED	0x01U
#define TLB_FULL		0x02U
#define TLB_MAX_PAGES	32U

typedef struct tlb_batch {
	u64	cr3;
	u64	start;
	u64	end;
	u32	flags;
	u32	pending;
} tlb_batch_t;

extern u32	tlb_ipi_vector;

void
tlb_cpu_init(void);
void
tlb_ipi_init(void);
void
tlb_activate(u64 cr3);
u32
tlb_active_cpus(u64 cr3);
void
tlb_flush_local(void);
void
tlb_poll(void);
void
tlb_ipi(void);
void
tlb_invalidate(u64 cr3, u64 start, u64 end, u32 flags);
void
tlb_batch_init(tlb_batch_t *batch, u64 cr3);
void
tlb_batch_add(tlb_batch_t *batch, u64 start, u64 end, u32 flags);
void
tlb_batch_flush(tlb_batch_t *batch);

#endif
