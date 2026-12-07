/* !DEFINES!

$define %type kernel_taskqueue_task_t as embedded task with queue
	lifecycle state
$define %type int as 32 bit signed

$define %func kernel_taskqueue_task_init as procedure with args
	kernel_taskqueue_task_t *, void (*)(void *), void *
$define %func kernel_taskqueue_enqueue as function with args
	kernel_taskqueue_task_t *
$define %func kernel_taskqueue_cancel as function with args
	kernel_taskqueue_task_t *
$define %func kernel_taskqueue_init as function with args void
$define %func kernel_taskqueue_bootstrap as function with args void

*/

/* !SPACE!

$space %export kernel_taskqueue_task_init, kernel_taskqueue_enqueue
$space %export kernel_taskqueue_cancel, kernel_taskqueue_init
$space %export kernel_taskqueue_bootstrap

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

#ifndef KERNEL_TASKQUEUE_H
#define KERNEL_TASKQUEUE_H

#include <mlibc/mlibc.h>

typedef struct kernel_taskqueue_task {
	void				(*function)(void *);
	void				*argument;
	struct kernel_taskqueue_task	*next;
	int				queued;
	int				running;
	int				reschedule;
	int				cancelled;
	int				waiters;
} kernel_taskqueue_task_t;

void	kernel_taskqueue_task_init(kernel_taskqueue_task_t *,
				void (*)(void *), void *);
int	kernel_taskqueue_enqueue(kernel_taskqueue_task_t *);
int	kernel_taskqueue_cancel(kernel_taskqueue_task_t *);
int	kernel_taskqueue_init(void);
/* Boot UI only: no current thread, IRQs enabled, no held spinlocks. */
int	kernel_taskqueue_bootstrap(void);

#endif
