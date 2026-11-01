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

#ifndef USERSPACE_H
#define USERSPACE_H

#include <kernel/process.h>
#include <kernel/thread.h>
#include <mlibc/mlibc.h>

/* Initialize userspace subsystem */
void
userspace_init(void);

/* Prepare owned, unqueued init with root credentials; NULL cleans failure. */
process_t *
userspace_prepare_init(void *module_start, u64 module_size);

/* Load ELF into an owned process whose main thread remains an EMBRYO. */
process_t *
userspace_load_elf(const char *name, void *elf_data, u64 elf_size);
void
register_data_bss(process_t *proc, u64 data_start, u64 data_end);

/*
 * Claim prepared init under CLI/thread_lock, then call after_claim while the
 * kernel CR3 is still active. The optional callback only allocates, initializes
 * and publishes; it must not sleep or replace the current thread. Failure
 * before the claim restores incoming IRQ state and never calls the callback.
 * Success enters Ring 3 and never returns, including callback allocation
 * failure.
 */
void
userspace_jump(process_t *proc, void (*after_claim)(void));

/* Assembly function to switch to Ring 3 */
void
userspace_enter(u64 entry, u64 user_stack, u64 user_cs, u64 user_ds);

#endif
