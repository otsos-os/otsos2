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

#include <kernel/interrupts/idt.h>
#include <kernel/interrupts/irq.h>
#include <kernel/interrupts/pic.h>

#define IDT_EXCEPTION_COUNT	32
#define IDT_GATE_KERNEL		0x8E
#define IDT_GATE_USER		0xEE

typedef struct idt_entry {
	u16	low_offset;
	u16	selector;
	u8	ist;
	u8	type_attr;
	u16	mid_offset;
	u32	high_offset;
	u32	reserved;
} __attribute__((packed)) idt_entry_t;

static idt_entry_t	idt[256];
static int		idt_loaded;

idt_ptr_t	idt_ptr;

extern void	load_idt(idt_ptr_t *idt_ptr_addr);
extern void	isr_stub_128(void);
extern void	*isr_vector_stubs[];
extern void	*irq_vector_stubs[];

static void
idt_set_gate(u32 vector, u64 handler, u8 type_attr)
{
	idt[vector].low_offset = (u16)handler;
	idt[vector].selector = 0x08;
	idt[vector].ist = 0;
	idt[vector].type_attr = type_attr;
	idt[vector].mid_offset = (u16)(handler >> 16);
	idt[vector].high_offset = (u32)(handler >> 32);
	idt[vector].reserved = 0;
}

void
init_idt(void)
{
	u32	vector;

	idt_ptr.limit = sizeof(idt) - 1;
	idt_ptr.base = (u64)&idt;
	pic_remap(0x20, 0x28);
	irq_init();

	for (vector = 0; vector < IDT_EXCEPTION_COUNT; vector++) {
		idt_set_gate(vector, (u64)isr_vector_stubs[vector],
		    IDT_GATE_KERNEL);
	}
	idt[8].ist = 1;
	for (vector = IRQ_VECTOR_FIRST; vector <= IRQ_VECTOR_SPURIOUS;
	    vector++) {
		if (vector == IRQ_VECTOR_SYSCALL) {
			continue;
		}
		if (irq_vector_stubs[vector - IRQ_VECTOR_FIRST] == NULL) {
			continue;
		}
		idt_set_gate(vector,
		    (u64)irq_vector_stubs[vector - IRQ_VECTOR_FIRST],
		    IDT_GATE_KERNEL);
	}
	idt_set_gate(IRQ_VECTOR_SYSCALL, (u64)isr_stub_128, IDT_GATE_USER);
	load_idt(&idt_ptr);
	idt_loaded = 1;
}

int
idt_is_loaded(void)
{
	idt_ptr_t	current;
	u64		expected_base;
	u16		expected_limit;

	__asm__ volatile("sidt %0" : "=m"(current));
	expected_base = (u64)&idt;
	expected_limit = (u16)(sizeof(idt) - 1);
	if (current.base != expected_base || current.limit != expected_limit) {
		return (0);
	}
	return (idt_loaded);
}
