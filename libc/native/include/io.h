/* !DEFINES!

$define %type api_io_request as synchronous handle I/O parameters and result
$define %type api_io_vector as one vector in a vectored I/O operation
$define %type api_io_info as generic I/O capabilities and readiness
$define %type api_io_standard as 24 byte standard handle request

$define %func ioRequest as function with args struct api_io_request *request
$define %func ioReadFlags as function with args int handle, void *buffer, size_t
	length, uint32_t flags
$define %func ioWriteFlags as function with args int handle, const void *buffer,
	size_t length, uint32_t flags
$define %func ioReadStandardFlags as function with args uint32_t index,
	void *buffer, size_t length, uint32_t flags
$define %func ioWriteStandardFlags as function with args uint32_t index,
	const void *buffer, size_t length, uint32_t flags
$define %func ioReadv as function with args int handle, const struct
	api_io_vector *vectors, uint32_t count, uint32_t flags
$define %func ioWritev as function with args int handle, const struct
	api_io_vector *vectors, uint32_t count, uint32_t flags
$define %func ioQuery as function with args int handle, struct api_io_info *info
$define %func ioGetStandards as function with args int
	handles[IO_STANDARD_COUNT]
$define %func ioSetStandards as function with args const int
	handles[IO_STANDARD_COUNT]
$define %func ioGetStandard as function with args uint32_t index

*/

/* !SPACE!

$space %export ioRequest
$space %export ioReadFlags
$space %export ioWriteFlags
$space %export ioReadStandardFlags
$space %export ioWriteStandardFlags
$space %export ioReadv
$space %export ioWritev
$space %export ioQuery
$space %export ioGetStandards
$space %export ioSetStandards
$space %export ioGetStandard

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

#ifndef LIBC_NATIVE_IO_H
#define LIBC_NATIVE_IO_H

#include <stddef.h>
#include <stdint.h>
#include "../../../src/kernel/api/io_abi.h"

/* Return the operation result, with native errors mapped to errno. */
ssize_t
ioRequest(struct api_io_request *request);
ssize_t
ioReadFlags(int handle, void *buffer, size_t length, uint32_t flags);
ssize_t
ioWriteFlags(int handle, const void *buffer, size_t length, uint32_t flags);
ssize_t
ioReadStandardFlags(uint32_t index, void *buffer, size_t length,
	uint32_t flags);
ssize_t
ioWriteStandardFlags(uint32_t index, const void *buffer, size_t length,
	uint32_t flags);
ssize_t
ioReadv(int handle, const struct api_io_vector *vectors, uint32_t count,
	uint32_t flags);
ssize_t
ioWritev(int handle, const struct api_io_vector *vectors, uint32_t count,
	uint32_t flags);
int
ioQuery(int handle, struct api_io_info *info);
int
ioGetStandards(int handles[IO_STANDARD_COUNT]);
int
ioSetStandards(const int handles[IO_STANDARD_COUNT]);

/* Returns a borrowed process-local handle; -1 is a successfully queried
 * closed standard stream and does not change errno. Do not close a borrowed
 * handle unless intentionally closing that standard stream.
 */
int
ioGetStandard(uint32_t index);

#endif
