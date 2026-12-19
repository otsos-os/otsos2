/* !DEFINES!

$define %type u64 as 64 bit unsigned
$define %type trap_frame_t as CPU trap frame with saved registers
$define %type registers_t as compatibility name for trap_frame_t

$define %func trap_from_user as function with args const registers_t *

*/

/* !SPACE!

$space %internal trap_from_user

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

#ifndef KERNEL_INTERRUPTS_TRAP_H
#define KERNEL_INTERRUPTS_TRAP_H

#include <mlibc/mlibc.h>

typedef struct trap_frame {
	u64	r15, r14, r13, r12, r11, r10, r9, r8;
	u64	rbp, rdi, rsi, rdx, rcx, rbx, rax;
	u64	int_no, err_code;
	u64	rip, cs, rflags, rsp, ss;
} trap_frame_t;

typedef trap_frame_t registers_t;

static inline int
trap_from_user(const registers_t *regs)
{
	return (regs != NULL && (regs->cs & 3) == 3);
}

#endif
