/*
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

/* !DEFINES!

$define %type newbus_poll_entry_t as polling hook with callback context
	and active callback count
$define %type kernel_taskqueue_task_t as embedded deferred task lifecycle state
$define %type spin_t as spin mutex with owner CPU and lock order level
$define %type int as 32 bit signed

$define %func bus_setup_poll as function with args
	device_t, u32, newbus_poll_handler_t *, void *, void **
$define %func bus_setup_poll_irq as function with args
	device_t, u32, newbus_poll_handler_t *, void *, void **
$define %func bus_teardown_poll as function with args device_t, void *
$define %func newbus_poll_run_deferred as procedure with args void *
$define %func newbus_poll_leave as procedure with args entry
$define %func newbus_poll_setup as function with args
	device_t, u32, handler, argument, cookie, IRQ mode
$define %func newbus_poll_dispatch as procedure with args u32

*/

/* !SPACE!

$space %internal newbus_poll_run_deferred
$space %internal newbus_poll_leave, newbus_poll_setup
$space %export bus_setup_poll, bus_setup_poll_irq, bus_teardown_poll
$space %export newbus_poll_dispatch

*/

#include <kernel/drivers/newbus/newbus.h>
#include <kernel/event/event.h>
#include <kernel/sync/sync.h>
#include <kernel/workers/taskqueue.h>

typedef struct newbus_poll_entry {
	device_t			dev;
	newbus_poll_handler_t		*handler;
	void				*arg;
	kernel_taskqueue_task_t		task;
	u32				event;
	u32				pending;
	u32				active;
	int				irq_safe;
	int				used;
} newbus_poll_entry_t;

static spin_t			newbus_poll_lock =
	SPIN_INITIALIZER("newbus poll", LO_PROC);
static newbus_poll_entry_t	newbus_polls[NEWBUS_MAX_POLL_HOOKS];

static void
newbus_poll_leave(newbus_poll_entry_t *entry)
{
	spin_lock(&newbus_poll_lock);
	if (entry->active != 0) {
		entry->active--;
	}
	spin_unlock(&newbus_poll_lock);
	proc_wakeup(&entry->active);
}

static void
newbus_poll_run_deferred(void *arg)
{
	newbus_poll_entry_t	*entry;
	newbus_poll_handler_t	*handler;
	void			*handler_arg;
	int			run;

	entry = (newbus_poll_entry_t *)arg;
	handler = NULL;
	handler_arg = NULL;
	run = 0;
	spin_lock(&newbus_poll_lock);
	if (entry->used && !entry->irq_safe && entry->pending != 0) {
		entry->pending = 0;
		entry->active++;
		handler = entry->handler;
		handler_arg = entry->arg;
		run = 1;
	}
	spin_unlock(&newbus_poll_lock);
	if (run) {
		handler(handler_arg);
		newbus_poll_leave(entry);
	}
}

static int
newbus_poll_setup(device_t dev, u32 event, newbus_poll_handler_t *handler,
    void *arg, void **cookiep, int irq_safe)
{
	newbus_poll_entry_t	*entry;
	int			i;

	if (dev == NULL || handler == NULL || event == 0) {
		return (-1);
	}
	spin_lock(&newbus_poll_lock);
	for (i = 0; i < NEWBUS_MAX_POLL_HOOKS; i++) {
		entry = &newbus_polls[i];
		if (entry->used) {
			continue;
		}
		entry->dev = dev;
		entry->handler = handler;
		entry->arg = arg;
		entry->event = event;
		entry->pending = 0;
		entry->active = 0;
		entry->irq_safe = irq_safe;
		kernel_taskqueue_task_init(&entry->task,
		    newbus_poll_run_deferred, entry);
		entry->used = 1;
		if (cookiep != NULL) {
			*cookiep = entry;
		}
		spin_unlock(&newbus_poll_lock);
		return (0);
	}
	spin_unlock(&newbus_poll_lock);
	return (-1);
}

int
bus_setup_poll(device_t dev, u32 event,
    newbus_poll_handler_t *handler, void *arg, void **cookiep)
{
	return (newbus_poll_setup(dev, event, handler, arg, cookiep, 0));
}

int
bus_setup_poll_irq(device_t dev, u32 event,
    newbus_poll_handler_t *handler, void *arg, void **cookiep)
{
	return (newbus_poll_setup(dev, event, handler, arg, cookiep, 1));
}

int
bus_teardown_poll(device_t dev, void *cookie)
{
	newbus_poll_entry_t	*entry;
	int			irq_safe, i;

	if (dev == NULL || cookie == NULL) {
		return (-1);
	}
	entry = NULL;
	spin_lock(&newbus_poll_lock);
	for (i = 0; i < NEWBUS_MAX_POLL_HOOKS; i++) {
		if (cookie == &newbus_polls[i]) {
			entry = &newbus_polls[i];
			break;
		}
	}
	if (entry == NULL || !entry->used || entry->dev != dev) {
		spin_unlock(&newbus_poll_lock);
		return (-1);
	}
	entry->used = 0;
	entry->pending = 0;
	irq_safe = entry->irq_safe;
	spin_unlock(&newbus_poll_lock);

	if (!irq_safe) {
		(void)kernel_taskqueue_cancel(&entry->task);
	}
	for (;;) {
		spin_lock(&newbus_poll_lock);
		if (entry->active == 0) {
			entry->dev = NULL;
			entry->handler = NULL;
			entry->arg = NULL;
			entry->event = 0;
			spin_unlock(&newbus_poll_lock);
			break;
		}
		proc_sleep_interlock(&entry->active, &newbus_poll_lock);
	}
	return (0);
}

void
newbus_poll_dispatch(u32 event)
{
	newbus_poll_entry_t	*entry;
	newbus_poll_handler_t	*handler;
	void			*arg;
	int			i, run_irq;

	for (i = 0; i < NEWBUS_MAX_POLL_HOOKS; i++) {
		entry = &newbus_polls[i];
		handler = NULL;
		arg = NULL;
		run_irq = 0;
		spin_lock(&newbus_poll_lock);
		if (entry->used && (entry->event & event) != 0) {
			if (entry->irq_safe) {
				entry->active++;
				handler = entry->handler;
				arg = entry->arg;
				run_irq = 1;
			} else {
				entry->pending |= event;
				(void)kernel_taskqueue_enqueue(&entry->task);
			}
		}
		spin_unlock(&newbus_poll_lock);
		if (run_irq) {
			handler(arg);
			newbus_poll_leave(entry);
		}
	}
}
