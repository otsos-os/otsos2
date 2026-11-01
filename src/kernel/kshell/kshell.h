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

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type int as 32 bit signed
$define %type char as 8 bit signed

$define %func kshell_set_boot_info as procedure with args int is_multiboot2
$define %func kshell_is_multiboot2 as function with args void
$define %func kshell_run as procedure with args void
$define %func kshell_request_open as procedure with args void
$define %func kshell_try_open_if_requested as function with args void
$define %func kshell_console_clear as procedure with args void
$define %func kshell_console_putc as procedure with args char c
$define %func kshell_console_write as procedure with args const char *s
$define %func kshell_console_write_int as procedure with args int value
$define %func kshell_console_write_ptr as procedure with args const void *ptr
$define %func kshell_parse_line as function with args char *line, char
*argv[], int max_args
$define %func kshell_echo_command as function with args int argc, char *argv[]
$define %func kshell_drm_switch_command as function with args int argc, char
*argv[]

*/

/* !SPACE!

$space %export kshell_set_boot_info
$space %export kshell_is_multiboot2
$space %export kshell_run
$space %export kshell_request_open
$space %export kshell_try_open_if_requested
$space %export kshell_console_clear
$space %export kshell_console_putc
$space %export kshell_console_write
$space %export kshell_console_write_int
$space %export kshell_console_write_ptr
$space %export kshell_parse_line
$space %export kshell_echo_command
$space %export kshell_drm_switch_command

*/

#ifndef KSHELL_H
#define KSHELL_H

#include <mlibc/mlibc.h>

#define	KSHELL_MAX_LINE	256
#define	KSHELL_MAX_ARGS	16

void	kshell_set_boot_info(int is_multiboot2);
int	kshell_is_multiboot2(void);
void	kshell_run(void);
void	kshell_request_open(void);
int	kshell_try_open_if_requested(void);
void	kshell_console_clear(void);
void	kshell_console_putc(char c);
void	kshell_console_write(const char *s);
void	kshell_console_write_int(int value);
void	kshell_console_write_ptr(const void *ptr);
int	kshell_parse_line(char *line, char *argv[], int max_args);

#ifdef CONFIG_KSHELL_CMD_ECHO
int	kshell_echo_command(int argc, char *argv[]);
#endif

#ifdef CONFIG_KSHELL_CMD_DRM_SWITCH
int	kshell_drm_switch_command(int argc, char *argv[]);
#endif

#endif
