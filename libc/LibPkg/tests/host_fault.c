/* !DEFINES!

$define %func host_fault_alloc as procedure with args successful_allocations
$define %func host_alloc_fail as function with args void
$define %func __wrap_malloc as function with args size
$define %func __wrap_calloc as function with args count, size
$define %func __wrap_realloc as function with args pointer, size

*/

/* !SPACE!

$space %internal host_alloc_fail
$space %export host_fault_alloc, __wrap_malloc, __wrap_calloc, __wrap_realloc

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include "host_fault.h"
#include <errno.h>
#include <stddef.h>

static long host_alloc_countdown = -1;

void *
__real_malloc(size_t size);
void *
__real_calloc(size_t count, size_t size);
void *
__real_realloc(void *pointer, size_t size);

void
host_fault_alloc(long successful_allocations)
{
	host_alloc_countdown = successful_allocations;
}

static int
host_alloc_fail(void)
{
	if (host_alloc_countdown < 0) {
		return (0);
	}
	if (host_alloc_countdown-- == 0) {
		errno = ENOMEM;
		return (1);
	}
	return (0);
}

void *
__wrap_malloc(size_t size)
{
	return (host_alloc_fail() ? NULL : __real_malloc(size));
}

void *
__wrap_calloc(size_t count, size_t size)
{
	return (host_alloc_fail() ? NULL : __real_calloc(count, size));
}

void *
__wrap_realloc(void *pointer, size_t size)
{
	return (host_alloc_fail() ? NULL : __real_realloc(pointer, size));
}
