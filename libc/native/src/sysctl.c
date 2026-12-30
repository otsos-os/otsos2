/* !DEFINES!

$define %func sysctlReadv as function with args struct sysctl_io *io, size_t
    count
$define %func sysctlGet as function with args const char *name, void *data,
    size_t *length
$define %func sysctlGetString as function with args const char *name, char
    *data, size_t *length
$define %func sysctlGetU32 as function with args const char *name, uint32_t
    *value
$define %func sysctlGetU64 as function with args const char *name, uint64_t
    *value
$define %func sysctlSet as function with args const char *name, const void
    *data, size_t length
$define %func sysctlInfo as function with args const char *name, struct
    sysctl_info *info
$define %func sysctlList as function with args const char *after, struct
    sysctl_info *info
$define %func get as function with args const char *name, void *data, size_t
    *length, uint32_t type

*/

/* !SPACE!

$space %export sysctlReadv
$space %export sysctlGet
$space %export sysctlGetString
$space %export sysctlGetU32
$space %export sysctlGetU64
$space %export sysctlSet
$space %export sysctlInfo
$space %export sysctlList
$space %internal get

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <native.h>
#include "private.h"

int
sysctlReadv(struct sysctl_io *io, size_t count)
{
	return (__sysret_int(__syscall3(CALL_SYSCTL, SYSCTL_READ,
	    (long)io, (long)count)));
}

static int
get(const char *name, void *data, size_t *length, uint32_t type)
{
	struct sysctl_io io;
	int result;

	if (!length) {
		errno = EFAULT;
		return (-1);
	}
	io = (struct sysctl_io){name, data, data ? *length : 0, type, 0};
	result = sysctlReadv(&io, 1);
	if (!result || errno == ENOSPC) {
		*length = io.length;
	}
	return (result);
}

int
sysctlGet(const char *name, void *data, size_t *length)
{
	return (get(name, data, length, 0));
}

int
sysctlGetString(const char *name, char *data, size_t *length)
{
	return (get(name, data, length, SYSCTL_STRING));
}

int
sysctlGetU32(const char *name, uint32_t *value)
{
	size_t length;

	if (!value) {
		errno = EFAULT;
		return (-1);
	}
	length = sizeof(*value);
	return (get(name, value, &length, SYSCTL_U32));
}

int
sysctlGetU64(const char *name, uint64_t *value)
{
	size_t length;

	if (!value) {
		errno = EFAULT;
		return (-1);
	}
	length = sizeof(*value);
	return (get(name, value, &length, SYSCTL_U64));
}

int
sysctlSet(const char *name, const void *data, size_t length)
{
	struct sysctl_io io;

	io = (struct sysctl_io){name, (void *)data, length, 0, 0};
	return (__sysret_int(__syscall3(CALL_SYSCTL, SYSCTL_WRITE,
	    (long)&io, 1)));
}

int
sysctlInfo(const char *name, struct sysctl_info *info)
{
	return (__sysret_int(__syscall3(CALL_SYSCTL, SYSCTL_INFO,
	    (long)name, (long)info)));
}

int
sysctlList(const char *after, struct sysctl_info *info)
{
	return (__sysret_int(__syscall3(CALL_SYSCTL, SYSCTL_NEXT,
	    (long)after, (long)info)));
}
