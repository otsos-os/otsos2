/* !DEFINES!

$define %type api_io_request as synchronous handle I/O parameters and result
$define %type api_io_standard as three process-local standard handles

$define %func ioRequest as function with args struct api_io_request *request
$define %func io_transfer as function with args uint32_t target_kind,
	int target, void *buffer, size_t length, uint32_t flags, uint32_t operation
$define %func ioReadFlags as function with args int handle, void *buffer, size_t
	length, uint32_t flags
$define %func ioWriteFlags as function with args int handle, const void *buffer,
	size_t length, uint32_t flags
$define %func ioReadStandardFlags as function with args uint32_t index,
	void *buffer, size_t length, uint32_t flags
$define %func ioWriteStandardFlags as function with args uint32_t index,
	const void *buffer, size_t length, uint32_t flags
$define %func io_vectors as function with args int handle, const struct
	api_io_vector *vectors, uint32_t count, uint32_t flags, uint32_t
	operation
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
$space %internal io_transfer
$space %export ioReadFlags
$space %export ioWriteFlags
$space %export ioReadStandardFlags
$space %export ioWriteStandardFlags
$space %internal io_vectors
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

#include <errno.h>
#include <native.h>
#include <string.h>
#include "private.h"

ssize_t
ioRequest(struct api_io_request *request)
{
	long status;

	if (request == NULL) {
		errno = EINVAL;
		return (-1);
	}
	status = __syscall1(CALL_IO_REQUEST, (long)request);
	if (status < 0) {
		return (__sysret(status));
	}
	return (__sysret((long)request->result));
}

static ssize_t
io_transfer(uint32_t target_kind, int target, void *buffer, size_t length,
	uint32_t flags, uint32_t operation)
{
	struct api_io_request request;

	memset(&request, 0, sizeof(request));
	request.size = sizeof(request);
	request.operation = operation;
	request.target_kind = target_kind;
	if (target_kind == IO_TARGET_STANDARD) {
		request.standard = (uint32_t)target;
	} else {
		request.handle = target;
	}
	request.flags = flags;
	request.buffer = (uint64_t)(uintptr_t)buffer;
	request.length = length;
	request.timeout_ms = -1;
	return (ioRequest(&request));
}

ssize_t
ioReadFlags(int handle, void *buffer, size_t length, uint32_t flags)
{
	return (io_transfer(IO_TARGET_HANDLE, handle, buffer, length, flags,
	    IO_OP_READ));
}

ssize_t
ioWriteFlags(int handle, const void *buffer, size_t length, uint32_t flags)
{
	return (io_transfer(IO_TARGET_HANDLE, handle, (void *)buffer, length,
	    flags, IO_OP_WRITE));
}

ssize_t
ioReadStandardFlags(uint32_t index, void *buffer, size_t length,
	uint32_t flags)
{
	if (index >= IO_STANDARD_COUNT) {
		errno = EINVAL;
		return (-1);
	}
	return (io_transfer(IO_TARGET_STANDARD, (int)index, buffer, length,
	    flags, IO_OP_READ));
}

ssize_t
ioWriteStandardFlags(uint32_t index, const void *buffer, size_t length,
	uint32_t flags)
{
	if (index >= IO_STANDARD_COUNT) {
		errno = EINVAL;
		return (-1);
	}
	return (io_transfer(IO_TARGET_STANDARD, (int)index, (void *)buffer,
	    length, flags, IO_OP_WRITE));
}

static ssize_t
io_vectors(int handle, const struct api_io_vector *vectors, uint32_t count,
	uint32_t flags, uint32_t operation)
{
	struct api_io_request request;

	memset(&request, 0, sizeof(request));
	request.size = sizeof(request);
	request.operation = operation;
	request.handle = handle;
	request.flags = flags;
	request.buffer = (uint64_t)(uintptr_t)vectors;
	request.vector_count = count;
	request.timeout_ms = -1;
	return (ioRequest(&request));
}

ssize_t
ioReadv(int handle, const struct api_io_vector *vectors, uint32_t count,
	uint32_t flags)
{
	return (io_vectors(handle, vectors, count, flags, IO_OP_READV));
}

ssize_t
ioWritev(int handle, const struct api_io_vector *vectors, uint32_t count,
	uint32_t flags)
{
	return (io_vectors(handle, vectors, count, flags, IO_OP_WRITEV));
}

int
ioQuery(int handle, struct api_io_info *info)
{
	struct api_io_request request;

	if (info == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(info, 0, sizeof(*info));
	info->size = sizeof(*info);
	memset(&request, 0, sizeof(request));
	request.size = sizeof(request);
	request.operation = IO_OP_QUERY;
	request.handle = handle;
	request.buffer = (uint64_t)(uintptr_t)info;
	request.length = sizeof(*info);
	request.timeout_ms = -1;
	return ((int)ioRequest(&request));
}

int
ioGetStandards(int handles[IO_STANDARD_COUNT])
{
	struct api_io_standard request;
	int status;

	if (handles == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&request, 0, sizeof(request));
	request.size = sizeof(request);
	request.operation = API_IO_STD_GET;
	status = __sysret_int(__syscall1(CALL_IO_STANDARD, (long)&request));
	if (status == 0) {
		memcpy(handles, request.handles, sizeof(request.handles));
	}
	return (status);
}

int
ioSetStandards(const int handles[IO_STANDARD_COUNT])
{
	struct api_io_standard request;

	if (handles == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&request, 0, sizeof(request));
	request.size = sizeof(request);
	request.operation = API_IO_STD_SET;
	memcpy(request.handles, handles, sizeof(request.handles));
	return (__sysret_int(__syscall1(CALL_IO_STANDARD, (long)&request)));
}

int
ioGetStandard(uint32_t index)
{
	int handles[IO_STANDARD_COUNT];

	if (index >= IO_STANDARD_COUNT) {
		errno = EINVAL;
		return (-1);
	}
	if (ioGetStandards(handles) < 0) {
		return (-1);
	}
	return (handles[index]);
}
