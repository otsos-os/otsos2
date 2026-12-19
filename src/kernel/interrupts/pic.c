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

#include <kernel/interrupts/pic.h>
#include <mlibc/mlibc.h>

#define PIC_MASTER_COMMAND	0x20
#define PIC_MASTER_DATA		0x21
#define PIC_SLAVE_COMMAND	0xA0
#define PIC_SLAVE_DATA		0xA1
#define PIC_READ_ISR		0x0B
#define PIC_EOI		0x20
#define PIC_IRQ_COUNT		16
#define PIC_SLAVE_IRQ_BASE	8
#define PIC_MASTER_CASCADE_IRQ	0x04
#define PIC_MASTER_MASK		0xF8
#define PIC_SLAVE_MASK		0xEF
#define ICW1_ICW4		0x01
#define ICW1_INIT		0x10
#define ICW4_8086		0x01

static u16
pic_data_port(u8 irq)
{
	return (irq < PIC_SLAVE_IRQ_BASE) ? PIC_MASTER_DATA : PIC_SLAVE_DATA;
}

void
pic_remap(int master_offset, int slave_offset)
{
	outb(PIC_MASTER_COMMAND, ICW1_INIT | ICW1_ICW4);
	outb(PIC_SLAVE_COMMAND, ICW1_INIT | ICW1_ICW4);
	outb(PIC_MASTER_DATA, (u8)master_offset);
	outb(PIC_SLAVE_DATA, (u8)slave_offset);
	outb(PIC_MASTER_DATA, PIC_MASTER_CASCADE_IRQ);
	outb(PIC_SLAVE_DATA, 2);
	outb(PIC_MASTER_DATA, ICW4_8086);
	outb(PIC_SLAVE_DATA, ICW4_8086);
	outb(PIC_MASTER_DATA, PIC_MASTER_MASK);
	outb(PIC_SLAVE_DATA, PIC_SLAVE_MASK);
}

void
pic_send_eoi(u8 irq)
{
	if (irq >= PIC_IRQ_COUNT) {
		return;
	}
	if (irq >= PIC_SLAVE_IRQ_BASE) {
		outb(PIC_SLAVE_COMMAND, PIC_EOI);
	}
	outb(PIC_MASTER_COMMAND, PIC_EOI);
}

void
pic_unmask_irq(u8 irq)
{
	u16	port;
	u8	value;

	if (irq >= PIC_IRQ_COUNT) {
		return;
	}
	port = pic_data_port(irq);
	if (irq >= PIC_SLAVE_IRQ_BASE) {
		irq -= PIC_SLAVE_IRQ_BASE;
	}
	value = inb(port) & (u8)~(1U << irq);
	outb(port, value);
}

void
pic_mask_irq(u8 irq)
{
	u16	port;
	u8	value;

	if (irq >= PIC_IRQ_COUNT) {
		return;
	}
	port = pic_data_port(irq);
	if (irq >= PIC_SLAVE_IRQ_BASE) {
		irq -= PIC_SLAVE_IRQ_BASE;
	}
	value = inb(port) | (u8)(1U << irq);
	outb(port, value);
}

int
pic_is_spurious(u8 irq)
{
	u8	isr;

	if (irq != 7 && irq != 15) {
		return (0);
	}
	if (irq == 7) {
		outb(PIC_MASTER_COMMAND, PIC_READ_ISR);
		isr = inb(PIC_MASTER_COMMAND);
		return ((isr & 0x80) == 0);
	}
	outb(PIC_SLAVE_COMMAND, PIC_READ_ISR);
	isr = inb(PIC_SLAVE_COMMAND);
	if ((isr & 0x80) != 0) {
		return (0);
	}
	outb(PIC_MASTER_COMMAND, PIC_EOI);
	return (1);
}
