/* !DEFINES!

$define %type u64 as 64 bit unsigned
$define %type process_t as process state
$define %type registers_t as CPU trap frame

$define %func exception_log_user_registers as procedure with args
	const registers_t *regs
$define %func exception_report_user as procedure with args
	const registers_t *regs, const process_t *proc, u64 cr2
$define %func exception_dispatch as procedure with args registers_t *regs

*/

/* !SPACE!

$space %internal exception_log_user_registers, exception_report_user
$space %export exception_dispatch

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

#include <kernel/interrupts/exception.h>
#include <kernel/cm/cm.h>
#include <mm/vm/vm_map.h>
#include <kernel/panic.h>
#include <kernel/process.h>
#include <kernel/smp/smp.h>
#include <kernel/syscall.h>
#include <kernel/trace/trace.h>
#include <kernel/useraddr.h>
#include <mlibc/stdio.h>

static void
exception_log_user_registers(const registers_t *regs)
{
	klog("[KERNEL] RAX=%p RBX=%p RCX=%p RDX=%p\n",
		(void *)regs->rax, (void *)regs->rbx, (void *)regs->rcx,
		(void *)regs->rdx);
	klog("[KERNEL] RSI=%p RDI=%p RBP=%p RSP=%p\n",
		(void *)regs->rsi, (void *)regs->rdi, (void *)regs->rbp,
		(void *)regs->rsp);
	klog("[KERNEL] R8=%p R9=%p R10=%p R11=%p\n", (void *)regs->r8,
		(void *)regs->r9, (void *)regs->r10, (void *)regs->r11);
	klog("[KERNEL] R12=%p R13=%p R14=%p R15=%p\n", (void *)regs->r12,
		(void *)regs->r13, (void *)regs->r14, (void *)regs->r15);
}

static void
exception_report_user(const registers_t *regs, const process_t *proc, u64 cr2)
{
	if (regs->int_no == 14) {
		klog("[KERNEL] Page fault in process %d (%s) "
		     "RIP=%p CR2=%p ERR=0x%x\n",
			proc != NULL ? (int)proc->pid : -1,
			proc != NULL ? proc->name : "???", (void *)regs->rip,
			(void *)cr2, (unsigned)regs->err_code);
		klog("[KERNEL] Segmentation fault\n");
	} else if (regs->int_no == 13) {
		klog("[KERNEL] General protection fault ERR=0x%x\n",
			(unsigned)regs->err_code);
		klog("[KERNEL] General protection fault in process %d (%s) "
		     "RIP=%p\n",
			proc != NULL ? (int)proc->pid : -1,
			proc != NULL ? proc->name : "???", (void *)regs->rip);
	} else if (regs->int_no == 6) {
		klog("[KERNEL] Invalid opcode\n");
	} else if (regs->int_no == 0) {
		klog("[KERNEL] Division by zero\n");
	} else {
		klog("[KERNEL] Exception %d in process %d (%s) RIP=%p\n",
			regs->int_no, proc != NULL ? (int)proc->pid : -1,
			proc != NULL ? proc->name : "???", (void *)regs->rip);
	}
	if (cm_get_bool_default(0, "SYSTEM", "Log.Exception",
	    "UserExceptionDetails", 1)) {
		exception_log_user_registers(regs);
	}
}

void
exception_dispatch(registers_t *regs)
{
	process_t *proc;
	u64	cr2;

	cr2 = 0;
	if (regs->int_no == 2 && smp_panic_handle_nmi()) {
		return;
	}
	if (regs->int_no == 128) {
		syscall_handler(regs);
		return;
	}
	if (regs->int_no == 14) {
		__asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
		if (!trap_from_user(regs) && user_copy_fault(regs, cr2)) {
			return;
		}
	}
	if (regs->int_no == 2 || !trap_from_user(regs)) {
		kernel_panic(regs);
		return;
	}
	trace_exception(regs);
	proc = process_current();
	if (regs->int_no == 14 && proc != NULL &&
	    vm_map_fault(&proc->vm_map, cr2, regs->err_code) == 0) {
		return;
	}
	if (regs->int_no == 14 && vm_cow_fault(cr2, regs->err_code) == 0) {
		return;
	}
	exception_report_user(regs, proc, cr2);
	process_exit(-1);
}
