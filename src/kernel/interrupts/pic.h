/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type int as 32 bit signed

$define %func pic_remap as procedure with args int master_offset, int slave_offset
$define %func pic_send_eoi as procedure with args u8 irq
$define %func pic_unmask_irq as procedure with args u8 irq
$define %func pic_mask_irq as procedure with args u8 irq
$define %func pic_is_spurious as function with args u8 irq

*/

/* !SPACE!

$space %export pic_remap, pic_send_eoi
$space %export pic_unmask_irq, pic_mask_irq
$space %export pic_is_spurious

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

#ifndef KERNEL_INTERRUPTS_PIC_H
#define KERNEL_INTERRUPTS_PIC_H

#include <mlibc/mlibc.h>

void
pic_remap(int master_offset, int slave_offset);
void
pic_send_eoi(u8 irq);
void
pic_unmask_irq(u8 irq);
void
pic_mask_irq(u8 irq);
int
pic_is_spurious(u8 irq);

#endif
