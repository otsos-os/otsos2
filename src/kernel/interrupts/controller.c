/* !DEFINES!

$define %type irq_source_t as hardware interrupt identity

$define %func irq_controller_route as function with args
	const irq_source_t *source
$define %func irq_controller_mask as procedure with args
	const irq_source_t *source
$define %func irq_controller_unmask as procedure with args
	const irq_source_t *source
$define %func irq_controller_eoi as procedure with args
	const irq_source_t *source
$define %func irq_controller_eoi_vector as procedure with args u32 vector
$define %func irq_controller_is_spurious as function with args
	const irq_source_t *source

*/

/* !SPACE!

$space %internal irq_controller_route, irq_controller_mask
$space %internal irq_controller_unmask, irq_controller_eoi
$space %internal irq_controller_eoi_vector
$space %internal irq_controller_is_spurious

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
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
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

#include <kernel/interrupts/apic/ioapic.h>
#include <kernel/interrupts/apic/lapic.h>
#include <kernel/interrupts/controller.h>
#include <kernel/interrupts/pic.h>

#define IRQ_PIC_VECTOR_BASE	32
#define IRQ_PIC_VECTOR_COUNT	16

int
irq_controller_route(const irq_source_t *source)
{
	if (source == NULL) {
		return (-1);
	}
	if (source->domain != IRQ_DOMAIN_IOAPIC) {
		return (0);
	}
	return (ioapic_route_gsi(source->hwirq, source->vector,
	    lapic_get_id(), (source->flags & IRQF_LEVEL) != 0,
	    (source->flags & IRQF_ACTIVE_LOW) != 0));
}

void
irq_controller_mask(const irq_source_t *source)
{
	if (source == NULL) {
		return;
	}
	if (source->domain == IRQ_DOMAIN_IOAPIC) {
		(void)ioapic_mask_gsi(source->hwirq);
	} else if (source->domain == IRQ_DOMAIN_PIC) {
		pic_mask_irq((u8)source->hwirq);
	}
}

void
irq_controller_unmask(const irq_source_t *source)
{
	if (source == NULL) {
		return;
	}
	if (source->domain == IRQ_DOMAIN_IOAPIC) {
		(void)ioapic_unmask_gsi(source->hwirq);
	} else if (source->domain == IRQ_DOMAIN_PIC) {
		pic_unmask_irq((u8)source->hwirq);
	}
}

void
irq_controller_eoi(const irq_source_t *source)
{
	if (source == NULL) {
		return;
	}
	if (source->domain == IRQ_DOMAIN_IOAPIC ||
	    source->domain == IRQ_DOMAIN_LOCAL ||
	    source->domain == IRQ_DOMAIN_MSI) {
		lapic_eoi();
	} else if (source->domain == IRQ_DOMAIN_PIC) {
		pic_send_eoi((u8)source->hwirq);
	}
}

void
irq_controller_eoi_vector(u32 vector)
{
	if (vector == IRQ_VECTOR_SPURIOUS) {
		return;
	}
	if (!lapic_is_enabled() && vector >= IRQ_PIC_VECTOR_BASE &&
	    vector < IRQ_PIC_VECTOR_BASE + IRQ_PIC_VECTOR_COUNT) {
		pic_send_eoi((u8)(vector - IRQ_PIC_VECTOR_BASE));
	} else if (lapic_is_enabled()) {
		lapic_eoi();
	}
}

int
irq_controller_is_spurious(const irq_source_t *source)
{
	if (source == NULL || source->domain != IRQ_DOMAIN_PIC) {
		return (0);
	}
	return (pic_is_spurious((u8)source->hwirq));
}
