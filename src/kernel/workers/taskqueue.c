/* !DEFINES!

$define %type kernel_taskqueue_task_t as embedded task with queue
	lifecycle state
$define %type process_t as struct with process control block
$define %type spin_t as spin mutex with owner CPU and lock order level
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed

$define %func kernel_taskqueue_append_locked as procedure with args
	kernel_taskqueue_task_t *
$define %func kernel_taskqueue_remove_locked as procedure with args
	kernel_taskqueue_task_t *
$define %func kernel_taskqueue_worker as procedure with args void
$define %func kernel_taskqueue_task_init as procedure with args
	kernel_taskqueue_task_t *, void (*)(void *), void *
$define %func kernel_taskqueue_enqueue as function with args
	kernel_taskqueue_task_t *
$define %func kernel_taskqueue_cancel as function with args
	kernel_taskqueue_task_t *
$define %func kernel_taskqueue_init as function with args void

$define %func kernel_taskqueue_run_one as function with args void
$define %func kernel_taskqueue_bootstrap as function with args void

*/

/* !SPACE!

$space %internal kernel_taskqueue_append_locked
$space %internal kernel_taskqueue_remove_locked, kernel_taskqueue_worker
$space %export kernel_taskqueue_task_init, kernel_taskqueue_enqueue
$space %export kernel_taskqueue_cancel, kernel_taskqueue_init

$space %internal kernel_taskqueue_run_one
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

#include <kernel/event/event.h>
#include <kernel/process.h>
#include <kernel/sync/sync.h>
#include <kernel/workers/taskqueue.h>

static spin_t			kernel_taskqueue_lock =
	SPIN_INITIALIZER("kernel taskqueue", LO_EVENT);
static kernel_taskqueue_task_t	*kernel_taskqueue_head;
static kernel_taskqueue_task_t	*kernel_taskqueue_tail;
static int			kernel_taskqueue_started;
static int			kernel_taskqueue_bootstrap_active;
static int			kernel_taskqueue_ready;
static int			kernel_taskqueue_sleeping;

static void
kernel_taskqueue_append_locked(kernel_taskqueue_task_t *task)
{
	task->next = NULL;
	if (kernel_taskqueue_tail != NULL) {
		kernel_taskqueue_tail->next = task;
	} else {
		kernel_taskqueue_head = task;
	}
	kernel_taskqueue_tail = task;
	task->queued = 1;
}

static void
kernel_taskqueue_remove_locked(kernel_taskqueue_task_t *task)
{
	kernel_taskqueue_task_t *current, *previous;

	previous = NULL;
	for (current = kernel_taskqueue_head; current != NULL;
	    current = current->next) {
		if (current == task) {
			if (previous != NULL) {
				previous->next = current->next;
			} else {
				kernel_taskqueue_head = current->next;
			}
			if (kernel_taskqueue_tail == current) {
				kernel_taskqueue_tail = previous;
			}
			current->next = NULL;
			current->queued = 0;
			return;
		}
		previous = current;
	}
}

static int
kernel_taskqueue_run_one(void)
{
	kernel_taskqueue_task_t *task;
	void (*function)(void *);
	void *argument;
	int wake;

	spin_lock(&kernel_taskqueue_lock);
	task = kernel_taskqueue_head;
	if (task == NULL) {
		spin_unlock(&kernel_taskqueue_lock);
		return (0);
	}
	kernel_taskqueue_head = task->next;
	if (kernel_taskqueue_head == NULL) {
		kernel_taskqueue_tail = NULL;
	}
	task->next = NULL;
	task->queued = 0;
	task->running = 1;
	task->reschedule = 0;
	function = task->function;
	argument = task->argument;
	spin_unlock(&kernel_taskqueue_lock);
	if (function != NULL) {
		function(argument);
	}
	spin_lock(&kernel_taskqueue_lock);
	task->running = 0;
	wake = task->waiters;
	if (task->reschedule && !task->cancelled) {
		task->reschedule = 0;
		kernel_taskqueue_append_locked(task);
	}
	spin_unlock(&kernel_taskqueue_lock);
	if (wake) {
		proc_wakeup(task);
	}
	return (1);
}

/* The boot UI has no schedulable current thread. Service at most one task
 * there, with IRQs enabled and no caller spinlocks, until the worker exists. */
int
kernel_taskqueue_bootstrap(void)
{
	u64 flags;
	int result;

	__asm__ volatile("pushfq; popq %0" : "=r"(flags));
	if ((flags & 0x200) == 0 || thread_current() != NULL ||
	    __atomic_load_n(&kernel_taskqueue_started, __ATOMIC_ACQUIRE) != 0 ||
	    __atomic_exchange_n(&kernel_taskqueue_bootstrap_active, 1,
	    __ATOMIC_ACQ_REL) != 0) {
		return (0);
	}
	result = kernel_taskqueue_run_one();
	__atomic_store_n(&kernel_taskqueue_bootstrap_active, 0, __ATOMIC_RELEASE);
	return (result);
}

static void
kernel_taskqueue_worker(void)
{
	for (;;) {
		spin_lock(&kernel_taskqueue_lock);
		while (kernel_taskqueue_head == NULL) {
			kernel_taskqueue_sleeping = 1;
			proc_sleep_interlock(&kernel_taskqueue_head,
			    &kernel_taskqueue_lock);
			spin_lock(&kernel_taskqueue_lock);
			kernel_taskqueue_sleeping = 0;
		}
		spin_unlock(&kernel_taskqueue_lock);
		(void)kernel_taskqueue_run_one();
	}
}

void
kernel_taskqueue_task_init(kernel_taskqueue_task_t *task,
    void (*function)(void *), void *argument)
{
	if (task == NULL) {
		return;
	}
	task->function = function;
	task->argument = argument;
	task->next = NULL;
	task->queued = 0;
	task->running = 0;
	task->reschedule = 0;
	task->cancelled = 0;
	task->waiters = 0;
}

int
kernel_taskqueue_enqueue(kernel_taskqueue_task_t *task)
{
	int	wake;

	if (task == NULL || task->function == NULL) {
		return (-1);
	}
	spin_lock(&kernel_taskqueue_lock);
	if (task->cancelled) {
		spin_unlock(&kernel_taskqueue_lock);
		return (-1);
	}
	if (task->running) {
		task->reschedule = 1;
		spin_unlock(&kernel_taskqueue_lock);
		return (0);
	}
	if (task->queued) {
		spin_unlock(&kernel_taskqueue_lock);
		return (0);
	}
	kernel_taskqueue_append_locked(task);
	wake = kernel_taskqueue_ready && kernel_taskqueue_sleeping;
	if (wake) {
		kernel_taskqueue_sleeping = 0;
	}
	spin_unlock(&kernel_taskqueue_lock);
	if (wake) {
		proc_wakeup(&kernel_taskqueue_head);
	}
	return (0);
}

int
kernel_taskqueue_cancel(kernel_taskqueue_task_t *task)
{
	if (task == NULL) {
		return (-1);
	}
	spin_lock(&kernel_taskqueue_lock);
	task->cancelled = 1;
	task->reschedule = 0;
	if (task->queued) {
		kernel_taskqueue_remove_locked(task);
	}
	while (task->running) {
		task->waiters = 1;
		proc_sleep_interlock(task, &kernel_taskqueue_lock);
		spin_lock(&kernel_taskqueue_lock);
	}
	task->waiters = 0;
	spin_unlock(&kernel_taskqueue_lock);
	return (0);
}

int
kernel_taskqueue_init(void)
{
	process_t *process;
	int wake;

	if (__atomic_exchange_n(&kernel_taskqueue_started, 1,
	    __ATOMIC_ACQ_REL) != 0) {
		return (0);
	}
	process = process_create_kernel("kernel_taskqueue",
	    kernel_taskqueue_worker);
	if (process == NULL) {
		__atomic_store_n(&kernel_taskqueue_started, 0, __ATOMIC_RELEASE);
		return (-1);
	}
	spin_lock(&kernel_taskqueue_lock);
	kernel_taskqueue_ready = 1;
	wake = kernel_taskqueue_sleeping;
	if (wake) {
		kernel_taskqueue_sleeping = 0;
	}
	spin_unlock(&kernel_taskqueue_lock);
	if (wake) {
		proc_wakeup(&kernel_taskqueue_head);
	}
	return (0);
}
