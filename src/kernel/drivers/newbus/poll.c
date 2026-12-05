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
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <kernel/workers/taskqueue.h>
#define	LO_NEWBUS_POLL	LO_PROC

typedef struct newbus_poll_entry {
	struct newbus_poll_entry	*next;
	device_t			dev;
	newbus_poll_handler_t		*handler;
	void				*arg;
	u32				event;
	u32				active;
	int				irq_safe;
	int				used;
	int				waiters;
} newbus_poll_entry_t;

static spin_t			newbus_poll_lock =
	SPIN_INITIALIZER("newbus poll", LO_NEWBUS_POLL);
static newbus_poll_entry_t	newbus_polls[NEWBUS_MAX_POLL_HOOKS];
static newbus_poll_entry_t	*newbus_poll_head;
static newbus_poll_entry_t	*newbus_poll_tail;
static kernel_taskqueue_task_t	newbus_poll_task;
static u32			newbus_poll_pending;
static int			newbus_poll_task_initialized;

static void
newbus_poll_leave(newbus_poll_entry_t *entry)
{
	int	wake;

	spin_lock(&newbus_poll_lock);
	if (entry->active != 0) {
		entry->active--;
	}
	wake = entry->active == 0 && entry->waiters;
	spin_unlock(&newbus_poll_lock);
	if (wake) {
		proc_wakeup(&entry->active);
	}
}

static void
newbus_poll_run_deferred(void *arg)
{
	newbus_poll_entry_t *entry, *processed[NEWBUS_MAX_POLL_HOOKS];
	newbus_poll_handler_t *handler;
	void *handler_arg;
	u32 events, processed_count, i;
	int seen;

	(void)arg;
	spin_lock(&newbus_poll_lock);
	events = newbus_poll_pending;
	newbus_poll_pending = 0;
	spin_unlock(&newbus_poll_lock);
	if (events == 0) {
		return;
	}

	smp_lock();
	processed_count = 0;
	for (;;) {
		entry = NULL;
		handler = NULL;
		handler_arg = NULL;
		spin_lock(&newbus_poll_lock);
		for (entry = newbus_poll_head; entry != NULL;
		    entry = entry->next) {
			if (!entry->used || entry->irq_safe ||
			    (entry->event & events) == 0) {
				continue;
			}
			seen = 0;
			for (i = 0; i < processed_count; i++) {
				if (processed[i] == entry) {
					seen = 1;
					break;
				}
			}
			if (seen) {
				continue;
			}
			entry->active++;
			handler = entry->handler;
			handler_arg = entry->arg;
			break;
		}
		spin_unlock(&newbus_poll_lock);
		if (entry == NULL || handler == NULL) {
			break;
		}
		processed[processed_count++] = entry;
		handler(handler_arg);
		newbus_poll_leave(entry);
	}
	smp_unlock();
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
		entry->active = 0;
		entry->irq_safe = irq_safe;
		entry->waiters = 0;
		entry->used = 1;
		entry->next = NULL;
		if (newbus_poll_tail != NULL) {
			newbus_poll_tail->next = entry;
		} else {
			newbus_poll_head = entry;
		}
		newbus_poll_tail = entry;
		if (!irq_safe && !newbus_poll_task_initialized) {
			kernel_taskqueue_task_init(&newbus_poll_task,
			    newbus_poll_run_deferred, NULL);
			newbus_poll_task_initialized = 1;
		}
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
	newbus_poll_entry_t *entry, *previous;

	if (dev == NULL || cookie == NULL) {
		return (-1);
	}
	entry = NULL;
	previous = NULL;
	spin_lock(&newbus_poll_lock);
	for (entry = newbus_poll_head; entry != NULL; entry = entry->next) {
		if (entry == cookie) {
			break;
		}
		previous = entry;
	}
	if (entry == NULL || !entry->used || entry->dev != dev) {
		spin_unlock(&newbus_poll_lock);
		return (-1);
	}
	if (previous != NULL) {
		previous->next = entry->next;
	} else {
		newbus_poll_head = entry->next;
	}
	if (newbus_poll_tail == entry) {
		newbus_poll_tail = previous;
	}
	entry->next = NULL;
	spin_unlock(&newbus_poll_lock);

	for (;;) {
		spin_lock(&newbus_poll_lock);
		if (entry->active == 0) {
			entry->dev = NULL;
			entry->handler = NULL;
			entry->arg = NULL;
			entry->event = 0;
			entry->waiters = 0;
			entry->used = 0;
			spin_unlock(&newbus_poll_lock);
			break;
		}
		entry->waiters = 1;
		proc_sleep_interlock(&entry->active, &newbus_poll_lock);
	}
	return (0);
}

void
newbus_poll_dispatch(u32 event)
{
	newbus_poll_entry_t	*entry;
	newbus_poll_entry_t	*irq_callbacks[NEWBUS_MAX_POLL_HOOKS];
	u32				irq_count;
	u32				i;

	irq_count = 0;
	spin_lock(&newbus_poll_lock);
	for (entry = newbus_poll_head; entry != NULL; entry = entry->next) {
		if (!entry->used || (entry->event & event) == 0) {
			continue;
		}
		if (entry->irq_safe) {
			entry->active++;
			irq_callbacks[irq_count++] = entry;
		} else {
			newbus_poll_pending |= event;
		}
	}
	if (newbus_poll_pending != 0 && newbus_poll_task_initialized) {
		(void)kernel_taskqueue_enqueue(&newbus_poll_task);
	}
	spin_unlock(&newbus_poll_lock);

	for (i = 0; i < irq_count; i++) {
		entry = irq_callbacks[i];
		entry->handler(entry->arg);
		newbus_poll_leave(entry);
	}
}
