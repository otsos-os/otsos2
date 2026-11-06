/* !DEFINES!

$define %type api_io_request as typed handle or standard-slot I/O request
$define %type api_io_vector as userspace address and length
$define %type api_io_info as generic I/O capabilities and readiness
$define %type api_io_standard as process-local standard handle assignment

*/

/* !SPACE!

$space %export api_io_request, api_io_vector, api_io_info, api_io_standard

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

#ifndef KERNEL_API_IO_ABI_H
#define KERNEL_API_IO_ABI_H

#include <stddef.h>
#include <stdint.h>

#define CALL_IO_REQUEST 0xE00
#define CALL_IO_STANDARD 0xE01

#define IO_OP_READ 0x01U
#define IO_OP_WRITE 0x02U
#define IO_OP_READV 0x03U
#define IO_OP_WRITEV 0x04U
#define IO_OP_CONTROL 0x05U
#define IO_OP_QUERY 0x06U
#define IO_OP_SEEK 0x07U

#define IO_TARGET_HANDLE 0x00U
#define IO_TARGET_STANDARD 0x01U

#define IO_F_NONBLOCK 0x00000001U
#define IO_F_OFFSET 0x00000002U
#define IO_F_ATOMIC 0x00000004U
#define IO_F_ALL (IO_F_NONBLOCK | IO_F_OFFSET | IO_F_ATOMIC)

#define IO_CAP_READ 0x00000001U
#define IO_CAP_WRITE 0x00000002U
#define IO_CAP_SEEK 0x00000004U
#define IO_CAP_CONTROL 0x00000008U
#define IO_CAP_POLL 0x00000010U
#define IO_CAP_STREAM 0x00000020U
#define IO_CAP_ATOMIC 0x00000040U

#define API_IO_STD_GET 0x01U
#define API_IO_STD_SET 0x02U
#define IO_STANDARD_INPUT 0
#define IO_STANDARD_OUTPUT 1
#define IO_STANDARD_ERROR 2
#define IO_STANDARD_COUNT 3
#define IO_HANDLE_CLOSED (-1)

/* Addresses are integers so the request layout has no runtime dependencies.
 * READV/WRITEV use buffer as an array of vector_count descriptors. Other
 * operations use buffer/length directly. timeout_ms is -1 for no deadline,
 * 0 for an immediate operation, or a positive relative timeout.
 * SEEK uses command = SEEK_SET/CUR/END and returns the resulting offset.
 * The syscall returns status 0 and stores the operation result in result.
 * target_kind selects an actual process-local handle or a standard-slot
 * index. Standard targets are resolved and pinned once per request. The
 * former reserved word was zero, so existing handle requests retain their
 * meaning and layout. A standard target does not allocate an open handle.
 */
struct api_io_vector {
	uint64_t buffer;
	uint64_t length;
};

struct api_io_request {
	uint32_t size;
	uint32_t operation;
	uint32_t flags;
	uint32_t vector_count;
	union {
		int32_t handle;
		uint32_t standard;
	};
	uint32_t target_kind;
	uint64_t buffer;
	uint64_t length;
	int64_t offset;
	int64_t timeout_ms;
	uint64_t command;
	int64_t result;
};

struct api_io_info {
	uint32_t size;
	uint32_t capabilities;
	uint32_t readiness;
	uint32_t flags;
	uint64_t readable;
	uint64_t writable;
	uint64_t offset;
	uint64_t extent;
};

struct api_io_standard {
	uint32_t size;
	uint32_t operation;
	int32_t handles[IO_STANDARD_COUNT];
	uint32_t reserved;
};

_Static_assert(sizeof(struct api_io_vector) == 16, "I/O vector ABI");
_Static_assert(sizeof(struct api_io_request) == 72, "I/O request ABI");
_Static_assert(offsetof(struct api_io_request, target_kind) == 20,
	"I/O target ABI offset");
_Static_assert(offsetof(struct api_io_request, buffer) == 24,
	"I/O buffer ABI offset");
_Static_assert(offsetof(struct api_io_request, result) == 64,
	"I/O result ABI offset");
_Static_assert(sizeof(struct api_io_info) == 48, "I/O info ABI");
_Static_assert(sizeof(struct api_io_standard) == 24, "standard I/O ABI");

#endif
