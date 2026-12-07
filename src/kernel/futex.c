/* !DEFINES!

$define %type u64 as 64 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type futex_key_t as owned mapping backing or private address-space key
$define %type futex_entry_t as keyed wait channel and resource-owned observers

$define %func futex_key as function with args u64, int, futex_key_t *
$define %func futex_find as function with args const futex_key_t *
$define %func futex_alloc as function with args futex_key_t *
$define %func futex_release as function with args futex_entry_t *
$define %func futex_wait_timeout as function with args u64, u32, int, s64
$define %func futex_wake_key as function with args u64, u32, int
$define %func filt_futex_attach as function with args knote_t *
$define %func filt_futex_detach as procedure with args knote_t *
$define %func filt_futex_event as function with args knote_t *, u32
$define %func filt_futex_touch as procedure with args knote_t *, struct kevent *
$define %func futex_wait as function with args u64, u32
$define %func futex_wake as function with args u64, u32
$define %func futex_wait_private as function with args u64, u32
$define %func futex_wake_private as function with args u64, u32
$define %func futex_wake_all as procedure with args u64
$define %func futex_thread_cleanup as procedure with args struct thread *
$define %func futex_watch_shared as function with args u64, event_watch_t *,
	void **
$define %func futex_unwatch_shared as procedure with args void *,
	event_watch_t *

*/

/* !SPACE!

$space %internal futex_key, futex_find, futex_alloc, futex_release
$space %internal futex_wake_key
$space %export futex_wait_timeout
$space %internal filt_futex_attach, filt_futex_detach
$space %internal filt_futex_event, filt_futex_touch
$space %export filter_futex_ops
$space %export futex_wait, futex_wake, futex_wake_all
$space %export futex_thread_cleanup
$space %export futex_watch_shared, futex_unwatch_shared
$space %export futex_wait_private, futex_wake_private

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

#include <kernel/event/event.h>
#include <kernel/api/api.h>
#include <kernel/drivers/timer.h>
#include <kernel/futex.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/useraddr.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_map.h>
#include <mm/vm/vm_object.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define MAX_FUTEX_ENTRIES 64

typedef struct {
	vm_object_t *object;
	u64 offset, space;
} futex_key_t;

typedef struct {
	futex_key_t key;
	knote_t *watchers;
	event_source_t source;
	u64 notifications;
	int	used;
	int	refcount;
	int	dummy;		/* unique wait channel per entry */
} futex_entry_t;

static futex_entry_t	futex_table[MAX_FUTEX_ENTRIES];

static int
futex_key(u64 address, int private, futex_key_t *key)
{
	process_t *proc;
	vm_object_t *object;
	u64 offset;
	u32 flags;

	memset(key, 0, sizeof(*key));
	if ((address & (sizeof(u32) - 1)) != 0) {
		return (-22);
	}
	key->offset = address;
	key->space = pmap_get_cr3();
	if (private) {
		return (0);
	}
	proc = process_current();
	if (proc == NULL) {
		return (-14);
	}
	object = vm_map_reference_object(&proc->vm_map, address,
	    sizeof(u32), &offset, &flags);
	if (object == NULL) {
		return (-14);
	}
	if (flags & API_MAP_SHARED) {
		key->object = object;
		key->offset = offset;
		key->space = 0;
	} else {
		vm_object_unref(object);
	}
	return (0);
}

static futex_entry_t *
futex_find(const futex_key_t *key)
{
	int		i;

	for (i = 0; i < MAX_FUTEX_ENTRIES; i++) {
		if (futex_table[i].used &&
		    futex_table[i].key.object == key->object &&
		    futex_table[i].key.offset == key->offset &&
		    futex_table[i].key.space == key->space) {
			return (&futex_table[i]);
		}
	}
	return (NULL);
}

static futex_entry_t *
futex_alloc(futex_key_t *key)
{
	futex_entry_t	*fe;
	int		i;

	for (i = 0; i < MAX_FUTEX_ENTRIES; i++) {
		if (!futex_table[i].used) {
			fe = &futex_table[i];
			memset(fe, 0, sizeof(futex_entry_t));
			fe->used = 1;
			fe->key = *key;
			key->object = NULL;
			fe->refcount = 0;
			event_source_init(&fe->source);
			return (fe);
		}
	}
	return (NULL);
}

static vm_object_t *
futex_release(futex_entry_t *entry)
{
	vm_object_t *object;

	object = NULL;
	if (--entry->refcount == 0) {
		event_source_destroy(&entry->source);
		object = entry->key.object;
		memset(entry, 0, sizeof(*entry));
	}
	return (object);
}

int
futex_wait_timeout(u64 uaddr, u32 expected_val, int private, s64 timeout_ms)
{
	futex_key_t key;
	futex_entry_t	*fe;
	vm_object_t *object;
	thread_t *thread;
	u64 start, ticks, frequency, milliseconds;
	u32 *ptr;
	u32 value;
	int error;

	ptr = (u32 *)uaddr;
	if ((uaddr & (sizeof(*ptr) - 1)) != 0) {
		return (-22);	/* EINVAL */
	}
	if (!user_range_fault_in(ptr, sizeof(*ptr), 0) ||
	    (pmap_extract_flags(uaddr) & PTE_USER) == 0) {
		return (-14);	/* EFAULT */
	}

	error = futex_key(uaddr, private, &key);
	if (error != 0) {
		return (error);
	}
	thread = thread_current();
	start = timer_get_ticks();
	ticks = 0;
	if (timeout_ms > 0) {
		frequency = timer_get_frequency();
		if (frequency == 0) {
			frequency = 1000;
		}
		milliseconds = (u64)timeout_ms;
		ticks = milliseconds > (UINT64_MAX - 999) / frequency ?
		    UINT64_MAX : (milliseconds * frequency + 999) / 1000;
		if (ticks > UINT64_MAX - start) {
			ticks = UINT64_MAX - start;
		}
	}
	event_lock();
	if (user_load32(ptr, &value) != 0) {
		event_unlock();
		vm_object_unref(key.object);
		return (-14);
	}
	if (value != expected_val) {
		event_unlock();
		vm_object_unref(key.object);
		return (-11);
	}
	if (timeout_ms == 0) {
		event_unlock();
		vm_object_unref(key.object);
		return (-110);
	}
	fe = futex_find(&key);
	if (!fe) {
		fe = futex_alloc(&key);
		if (!fe) {
			event_unlock();
			vm_object_unref(key.object);
			return (-12);	/* ENOMEM */
		}
	}
	/* Existing entries hold another object pin, so this cannot destroy it. */
	vm_object_unref(key.object);
	fe->refcount++;
	if (thread != NULL) {
		thread->futex_waiter = fe;
	}
	if (thread != NULL && timeout_ms > 0) {
		thread->sleep_target_ticks = start + ticks;
	}
	error = event_sleep_interruptible(&fe->dummy, NULL);
	if (thread != NULL) {
		thread->sleep_target_ticks = 0;
	}
	event_lock();
	object = NULL;
	if (thread == NULL || thread->futex_waiter == fe) {
		if (thread != NULL) {
			thread->futex_waiter = NULL;
		}
		object = futex_release(fe);
	}
	event_unlock();
	vm_object_unref(object);
	if (error != 0) {
		return (-4);
	}
	return (timeout_ms > 0 && timer_get_ticks() - start >= ticks ?
	    -110 : 0);
}

static int
futex_wake_key(u64 uaddr, u32 max_waiters, int private)
{
	futex_key_t key;
	futex_entry_t	*fe;
	knote_t *note;
	int woken, error;

	error = futex_key(uaddr, private, &key);
	if (error != 0) {
		return (error);
	}
	event_lock();
	fe = futex_find(&key);
	if (!fe) {
		event_unlock();
		vm_object_unref(key.object);
		return (0);
	}

	woken = 0;
	while ((u32)woken < max_waiters) {
		if (thread_wake_channel((void *)&fe->dummy, 1) == 0) {
			break;
		}
		woken++;
	}
	if (max_waiters != 0) {
		fe->notifications++;
		for (note = fe->watchers; note != NULL;
		    note = note->watch_next) {
			knote_ready_locked(note);
		}
		event_source_notify(&fe->source, EVENT_READ);
	}
	event_unlock();
	vm_object_unref(key.object);
	return (woken);
}

int
futex_wait(u64 uaddr, u32 expected_val)
{
	return (futex_wait_timeout(uaddr, expected_val, 0, -1));
}

int
futex_wake(u64 uaddr, u32 max_waiters)
{
	return (futex_wake_key(uaddr, max_waiters, 0));
}

int
futex_wait_private(u64 uaddr, u32 expected_val)
{
	return (futex_wait_timeout(uaddr, expected_val, 1, -1));
}

int
futex_wake_private(u64 uaddr, u32 max_waiters)
{
	return (futex_wake_key(uaddr, max_waiters, 1));
}

void
futex_wake_all(u64 uaddr)
{
	(void)futex_wake_key(uaddr, UINT32_MAX, 0);
	(void)futex_wake_key(uaddr, UINT32_MAX, 1);
}

void
futex_thread_cleanup(struct thread *thread)
{
	vm_object_t *object;
	futex_entry_t *entry;

	if (thread == NULL) {
		return;
	}
	object = NULL;
	event_lock();
	entry = thread->futex_waiter;
	if (entry != NULL) {
		thread->futex_waiter = NULL;
		object = futex_release(entry);
	}
	event_unlock();
	vm_object_unref(object);
}

int
futex_watch_shared(u64 address, event_watch_t *watch, void **binding)
{
	futex_key_t key;
	futex_entry_t *entry;
	vm_object_t *retired;
	int error;

	*binding = NULL;
	error = futex_key(address, 0, &key);
	if (error != 0) {
		return (error);
	}
	if (key.object == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	retired = NULL;
	event_lock();
	entry = futex_find(&key);
	if (entry == NULL) {
		entry = futex_alloc(&key);
	}
	if (entry == NULL) {
		error = -API_ERR_NO_MEMORY;
	} else {
		entry->refcount++;
		error = event_watch_attach(watch, &entry->source);
		if (error != 0) {
			retired = futex_release(entry);
		} else {
			*binding = entry;
		}
	}
	event_unlock();
	vm_object_unref(key.object);
	vm_object_unref(retired);
	return (error);
}

void
futex_unwatch_shared(void *binding, event_watch_t *watch)
{
	vm_object_t *retired;

	if (binding == NULL) {
		return;
	}
	event_lock();
	event_watch_detach(watch);
	retired = futex_release(binding);
	event_unlock();
	vm_object_unref(retired);
}

static int
filt_futex_attach(knote_t *note)
{
	futex_key_t key;
	futex_entry_t *entry;
	int error;

	error = futex_key(note->ident, 0, &key);
	if (error != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	entry = futex_find(&key);
	if (entry == NULL) {
		entry = futex_alloc(&key);
	}
	if (entry == NULL) {
		event_knote_release_object(note, key.object);
		return (-API_ERR_NO_MEMORY);
	}
	vm_object_unref(key.object);
	entry->refcount++;
	note->object = entry;
	note->fpriv = entry->notifications;
	note->flags |= EV_CLEAR;
	note->watch_next = entry->watchers;
	if (entry->watchers != NULL) {
		entry->watchers->watch_prev = note;
	}
	entry->watchers = note;
	return (0);
}

static void
filt_futex_detach(knote_t *note)
{
	futex_entry_t *entry;

	entry = note->object;
	if (entry == NULL) {
		return;
	}
	if (note->watch_prev != NULL) {
		note->watch_prev->watch_next = note->watch_next;
	} else {
		entry->watchers = note->watch_next;
	}
	if (note->watch_next != NULL) {
		note->watch_next->watch_prev = note->watch_prev;
	}
	note->watch_next = note->watch_prev = NULL;
	note->object = NULL;
	event_knote_release_object(note, futex_release(entry));
}

static int
filt_futex_event(knote_t *note, u32 collect)
{
	futex_entry_t *entry;

	entry = note->object;
	if (entry == NULL || note->fpriv == entry->notifications) {
		return (0);
	}
	note->data = (s64)entry->notifications;
	if (collect != 0) {
		note->fpriv = entry->notifications;
	}
	return (1);
}

static void
filt_futex_touch(knote_t *note, struct kevent *change)
{
	(void)note;
	(void)change;
}

const filter_ops_t filter_futex_ops = {
	.filter = EVFILT_FUTEX,
	.name = "futex",
	.attach = filt_futex_attach,
	.detach = filt_futex_detach,
	.event = filt_futex_event,
	.touch = filt_futex_touch,
};
