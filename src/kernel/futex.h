/* !DEFINES!

$define %type u64 as 64 bit unsigned user address
$define %type u32 as 32 bit unsigned futex word
$define %func futex_wait as function with args u64, u32
$define %func futex_wake as function with args u64, u32
$define %func futex_wait_private as function with args u64, u32
$define %func futex_wait_timeout as function with args u64, u32, int, s64
$define %func futex_wake_private as function with args u64, u32
$define %func futex_wake_all as procedure with args u64
$define %func futex_thread_cleanup as procedure with args struct thread *
$define %func futex_watch_shared as function with args u64, event_watch_t *,
	void **
$define %func futex_unwatch_shared as procedure with args void *,
	event_watch_t *

*/

/* !SPACE!

$space %export futex_wait, futex_wake, futex_wake_all
$space %export futex_thread_cleanup
$space %export futex_watch_shared, futex_unwatch_shared
$space %export futex_wait_private, futex_wake_private
$space %export futex_wait_timeout

*/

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

#ifndef KERNEL_FUTEX_H
#define KERNEL_FUTEX_H

#include <mlibc/mlibc.h>
#include <kernel/event/poll.h>

struct thread;

int	futex_wait(u64 uaddr, u32 expected_val);
int	futex_wake(u64 uaddr, u32 max_waiters);
int	futex_wait_private(u64 uaddr, u32 expected_val);
int	futex_wait_timeout(u64 uaddr, u32 expected_val, int private,
	    s64 timeout_ms);
int	futex_wake_private(u64 uaddr, u32 max_waiters);
void	futex_wake_all(u64 uaddr);
void	futex_thread_cleanup(struct thread *thread);
int	futex_watch_shared(u64 address, event_watch_t *watch, void **binding);
void	futex_unwatch_shared(void *binding, event_watch_t *watch);

#endif
