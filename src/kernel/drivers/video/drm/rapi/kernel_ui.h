/* !DEFINES!

$define %type u32 as 32 bit unsigned byte count
$define %type int as signed operation result

$define %func kernel_gui_status as function with args const char *title, const
	char *message
$define %func kernel_gui_read_password as function with args char *buf, u32
	size, const char *label
$define %func kernel_gui_read_password_required as function with args char *buf,
	u32 size, const char *label
$define %func kernel_gui_read_command as function with args char *buf, u32 size,
	const char *label
$define %func kernel_gui_read_text as function with args char *buf, u32 size,
	const char *label
$define %func kernel_gui_debug_begin as function with args const char *title
$define %func kernel_gui_debug_append as procedure with args const char *bytes,
	u32 length
$define %func kernel_gui_debug_clear as procedure with args void
$define %func kernel_gui_poll as function with args void
$define %func kernel_gui_release as function with args void
$define %func kernel_gui_retry as function with args const char *title, const
	char *message
$define %func kernel_gui_runtime_start as procedure with args void
$define %func kernel_gui_request_debug as procedure with args void

*/

/* !SPACE!

$space %export kernel_gui_status
$space %export kernel_gui_read_password
$space %export kernel_gui_read_password_required
$space %export kernel_gui_read_command
$space %export kernel_gui_read_text
$space %export kernel_gui_debug_begin
$space %export kernel_gui_debug_append
$space %export kernel_gui_debug_clear
$space %export kernel_gui_poll
$space %export kernel_gui_release
$space %export kernel_gui_retry
$space %export kernel_gui_runtime_start
$space %export kernel_gui_request_debug

*/

/*
 * BSD 2-Clause License
 *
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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef DRM_RAPI_KERNEL_UI_H
#define DRM_RAPI_KERNEL_UI_H

#include <mlibc/mlibc.h>

/* Ordinary GUI functions run only in an explicit kernel UI context. */
int
kernel_gui_status(const char *title, const char *message);
int
kernel_gui_read_password(char *buf, u32 size, const char *label);
int
kernel_gui_read_password_required(char *buf, u32 size, const char *label);
int
kernel_gui_read_command(char *buf, u32 size, const char *label);
int
kernel_gui_read_text(char *buf, u32 size, const char *label);
int
kernel_gui_debug_begin(const char *title);
void
kernel_gui_debug_append(const char *bytes, u32 length);
void
kernel_gui_debug_clear(void);
int
kernel_gui_poll(void);
int
kernel_gui_release(void);
int
kernel_gui_retry(const char *title, const char *message);
/* Bootstrap calls start after init is claimed, before changing CR3. */
void
kernel_gui_runtime_start(void);
/* IRQ producers only publish and wake this request. */
void
kernel_gui_request_debug(void);

#endif
