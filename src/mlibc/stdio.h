/*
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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef MLIBC_STDIO_H
#define MLIBC_STDIO_H

#include <mlibc/mlibc.h>

int	vsnprintf(char *str, size_t size, const char *fmt,
    __builtin_va_list args);
int	snprintf(char *str, size_t size, const char *fmt, ...);

void	printk(const char *fmt, ...);
void	drivers_log(const char *fmt, ...);
void	klog(const char *fmt, ...);

void	stdio_init(void);
/* Producers only copy bytes and mirror UART; consumers render explicitly. */
void	stdio_log_write(const void *buffer, u32 length);
u64	stdio_log_next_seq(void);
u32	stdio_log_read(u64 *cursor, void *buffer, u32 length);
u32	stdio_log_pending(u64 cursor);
void	stdio_log_bounds(u64 *first, u64 *end);
u32	stdio_log_buffer_read(u64 offset, void *buffer, u32 length);
/* The Con notification bridge is the sole dirty-flag consumer. */
int	stdio_log_take_dirty(void);
int	scanf(const char *format, ...);

#endif
