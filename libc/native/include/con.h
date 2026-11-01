/* !DEFINES!

$define %type con_key_reader as caller-owned UTF-8 and ANSI input decoder
$define %type api_key_event as normalized key data decoded from a console stream

$define %func conCreate as function with args const struct api_con_size *size,
	struct api_con_create *result
$define %func conGetInfo as function with args int handle, struct api_con_info
	*info
$define %func conGetMode as function with args int handle, struct api_con_mode
	*mode
$define %func conSetMode as function with args int handle, const struct
	api_con_mode *mode, uint32_t action
$define %func conEnterRaw as function with args int handle, struct api_con_mode
	*saved
$define %func conRestoreMode as function with args int handle, const struct
	api_con_mode *saved
$define %func conGetSize as function with args int handle, struct api_con_size
	*size
$define %func conSetSize as function with args int handle, const struct
	api_con_size *size
$define %func conFlush as function with args int handle, uint32_t queues
$define %func conDrain as function with args int handle
$define %func conGetForeground as function with args int handle, uint32_t *pgid
$define %func conSetForeground as function with args int handle, uint32_t pgid
$define %func conAttach as function with args int handle, uint32_t pid, uint32_t
	flags
$define %func conDetach as function with args int handle
$define %func conHangup as function with args int handle
$define %func conGetState as function with args int handle, struct api_con_state
	*state
$define %func conGetLock as function with args int handle, uint32_t *locked
$define %func conSetLock as function with args int handle, uint32_t locked
$define %func conKeyInit as procedure with args struct con_key_reader *reader,
	int handle
$define %func conReadKey as function with args struct con_key_reader *reader,
	struct api_key_event *event, uint32_t flags

*/

/* !SPACE!

$space %export conCreate
$space %export conGetInfo
$space %export conGetMode
$space %export conSetMode
$space %export conEnterRaw
$space %export conRestoreMode
$space %export conGetSize
$space %export conSetSize
$space %export conFlush
$space %export conDrain
$space %export conGetForeground
$space %export conSetForeground
$space %export conAttach
$space %export conDetach
$space %export conHangup
$space %export conGetState
$space %export conGetLock
$space %export conSetLock
$space %export conKeyInit
$space %export conReadKey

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

#ifndef LIBC_NATIVE_CON_H
#define LIBC_NATIVE_CON_H

#include <stdint.h>
#include "../../../src/kernel/api/con_abi.h"

struct api_key_event;

/* One reader belongs to one input stream and one caller at a time. */
struct con_key_reader {
	uint64_t escape_started_ms;
	int handle;
	uint32_t length;
	uint8_t sequence[32];
};

int
conCreate(const struct api_con_size *size, struct api_con_create *result);
int
conGetInfo(int handle, struct api_con_info *info);
int
conGetMode(int handle, struct api_con_mode *mode);
int
conSetMode(int handle, const struct api_con_mode *mode, uint32_t action);
int
conEnterRaw(int handle, struct api_con_mode *saved);
int
conRestoreMode(int handle, const struct api_con_mode *saved);
int
conGetSize(int handle, struct api_con_size *size);
int
conSetSize(int handle, const struct api_con_size *size);
int
conFlush(int handle, uint32_t queues);
int
conDrain(int handle);
int
conGetForeground(int handle, uint32_t *pgid);
int
conSetForeground(int handle, uint32_t pgid);
int
conAttach(int handle, uint32_t pid, uint32_t flags);
int
conDetach(int handle);
int
conHangup(int handle);
int
conGetState(int handle, struct api_con_state *state);
int
conGetLock(int handle, uint32_t *locked);
int
conSetLock(int handle, uint32_t locked);
void
conKeyInit(struct con_key_reader *reader, int handle);
int
conReadKey(struct con_key_reader *reader, struct api_key_event *event,
	uint32_t flags);

#endif
