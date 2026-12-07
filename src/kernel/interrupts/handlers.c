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

#include <kernel/interrupts/apic/lapic.h>
#include <kernel/console/console.h>
#include <kernel/crypto/rng/rng.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/drivers/eventtimer.h>
#include <kernel/drivers/timer.h>
#include <kernel/event/event.h>
#include <kernel/interrupts/idt.h>
#include <kernel/interrupts/irq.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_map.h>
#include <kernel/scheduler.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <kernel/thread.h>
#include <kernel/useraddr.h>
#include <kernel/trace/trace.h>
#include <mlibc/mlibc.h>

extern void
kernel_panic(registers_t *regs);
#include <kernel/syscall.h>

#include <kernel/process.h>
#include <mlibc/stdio.h>

static spin_t	tick_spin = SPIN_INITIALIZER("tick", LO_TIMER);

void
isr_handler(registers_t *regs)
{
	process_t *proc;
	u64 cr2;

	if (regs->int_no == 2 && smp_panic_handle_nmi()) {
		return;
	}
	if (regs->int_no == 128) {
		syscall_handler(regs);
		return;
	}
	if (regs->int_no == 14 && (regs->cs & 3) == 0) {
		__asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
		if (user_copy_fault(regs, cr2)) {
			return;
		}
	}
	if (regs->int_no == 2 || (regs->cs & 3) != 3) {
		kernel_panic(regs);
		return;
	}
	trace_exception(regs);
	proc = process_current();
	if (regs->int_no == 14) {
		__asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
		if (proc != NULL &&
			vm_map_fault(&proc->vm_map, cr2, regs->err_code) == 0) {
			return;
		}
		if (vm_cow_fault(cr2, regs->err_code) == 0) {
			return;
		}
		klog("[KERNEL] Page fault in process %d (%s) "
		     "RIP=%p CR2=%p ERR=0x%x\n",
			proc != NULL ? (int)proc->pid : -1,
			proc != NULL ? proc->name : "???", (void *)regs->rip,
			(void *)cr2, (unsigned)regs->err_code);
		klog("[KERNEL] Segmentation fault\n");
	} else if (regs->int_no == 13) {
		/* A noncanonical user pointer raises #GP before page lookup. */
		klog("[KERNEL] General protection fault ERR=0x%x\n",
			(unsigned)regs->err_code);
		klog("[KERNEL] General protection fault in process %d (%s) "
		     "RIP=%p RSP=%p RBP=%p\n",
			proc != NULL ? (int)proc->pid : -1,
			proc != NULL ? proc->name : "???", (void *)regs->rip,
			(void *)regs->rsp, (void *)regs->rbp);
		klog("[KERNEL] RAX=%p RBX=%p RCX=%p RDX=%p\n",
			(void *)regs->rax, (void *)regs->rbx, (void *)regs->rcx,
			(void *)regs->rdx);
		klog("[KERNEL] RSI=%p RDI=%p R8=%p R9=%p\n", (void *)regs->rsi,
			(void *)regs->rdi, (void *)regs->r8, (void *)regs->r9);
	} else if (regs->int_no == 6) {
		klog("[KERNEL] Invalid opcode\n");
	} else if (regs->int_no == 0) {
		klog("[KERNEL] Division by zero\n");
	} else {
		klog("[KERNEL] Exception %d in process %d (%s) RIP=%p\n",
			regs->int_no, proc != NULL ? (int)proc->pid : -1,
			proc != NULL ? proc->name : "???", (void *)regs->rip);
	}
	process_exit(-1);
}

irq_result_t
irq_system_tick(registers_t *regs, void *arg)
{
	u64 ticks;

	(void)arg;
	if (!smp_ap_scheduling_enabled() && !smp_is_bsp()) {
		return (IRQ_HANDLED);
	}

	ticks = timer_tick();
	scheduler_account_tick(timer_get_frequency());
	if (ticks > 0 && spin_trylock(&tick_spin)) {
		eventtimer_dispatch();
		event_timer_tick();
		crypto_rng_tick();
		newbus_poll_dispatch(NB_POLL_TIMER);
		spin_unlock(&tick_spin);
	}

	trace_sample_tick(regs);
	scheduler_tick(regs);
	return (IRQ_HANDLED);
}

void
irq_handler(registers_t *regs)
{
	if (regs->int_no == IRQ_VECTOR_YIELD) {
		scheduler_yield(regs);
		return;
	}
	trace_irq_enter(regs);
	if (regs->int_no != IRQ_VECTOR_SPURIOUS) {
		(void)irq_dispatch((u32)regs->int_no, regs);
	}
	trace_irq_exit(regs);
}
