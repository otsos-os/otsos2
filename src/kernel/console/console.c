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

/* !DEFINES!

$define %func console_early_init as procedure with args void
$define %func console_putchar as procedure with args char c
$define %func console_puts as procedure with args const char *s
$define %func printf as procedure with args const char *fmt, ...

*/

/* !SPACE!

$space %export console_early_init
$space %export console_putchar
$space %export console_puts
$space %export printf

*/

#include <kernel/console/console.h>
#include <kernel/drivers/uart/uart.h>
#include <mlibc/stdio.h>
#include <stdarg.h>

void
console_early_init(void)
{
	uart_init();
}

void
console_putchar(char c)
{
	stdio_log_write(&c, 1);
}

void
console_puts(const char *s)
{
	u32 length;

	if (s == NULL) {
		return;
	}
	length = 0;
	while (s[length] != '\0') {
		length++;
	}
	stdio_log_write(s, length);
}

void
printf(const char *fmt, ...)
{
	char	buffer[512];
	va_list	 args;

	va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);
	console_puts(buffer);
}
