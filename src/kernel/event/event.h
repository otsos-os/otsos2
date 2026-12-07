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

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s16 as 16 bit signed
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type kevent as struct with ident, filter, flags, fflags, data, udata
$define %type filter_ops_t as struct with filter callbacks vtable
$define %type knote_t as registration with deferred entity-pin disposal
$define %type kqueue_t as entity-backed event queue with a readiness source
$define %type event_watch_t as consumer-owned resource subscription
$define %type process as struct with process control block
$define %type pipe as struct with pipe ring buffer
$define %type net_endpoint_t as native network endpoint state
$define %type ipc_endpoint_t as native IPC endpoint state

$define %func event_init as procedure with args void
$define %func kqueue_create as function with args void
$define %func kqueue_destroy as function with args int kq_idx
$define %func kqueue_get as function with args int kq_idx
$define %func kqueue_entity_release as procedure with args u64 entity
$define %func kevent_process as function with args int kq_idx, struct kevent
	*changelist, int nchanges, struct kevent *eventlist, int nevents, s64
	timeout_ms
$define %func knote_ready as procedure with args knote_t *kn
$define %func knote_ready_locked as procedure with args knote_t *kn
$define %func knote_notify_all as procedure with args s16 filter, u64 ident, u32
	fflags, s64 data
$define %func event_ipc_watch_attach as procedure with args knote_t *kn, struct
	ipc_endpoint *endpoint
$define %func event_ipc_watch_detach as procedure with args knote_t *kn
$define %func event_ipc_watch_notify as procedure with args struct ipc_endpoint
	*endpoint, u32 fflags
$define %func event_ipc_watch_release as procedure with args struct ipc_endpoint
	*endpoint
$define %func kqueue_wakeup as procedure with args kqueue_t *kq
$define %func kqueue_wakeup_locked as procedure with args kqueue_t *kq
$define %func filter_register as procedure with args const filter_ops_t *ops
$define %func filter_lookup as function with args s16 filter
$define %func event_timer_tick as procedure with args void
$define %func event_cleanup_process as procedure with args struct process *proc
$define %func event_fork_process as procedure with args struct process *parent,
	struct process *child
$define %func event_notify_proc_exit as procedure with args u32 pid, int
	exit_code
$define %func event_notify_proc_fork as procedure with args u32 parent_pid, u32
	child_pid
$define %func event_notify_proc_reap as procedure with args u32 parent_pid
$define %func event_notify_signal as procedure with args u32 pid, int sig
$define %func event_notify_ipc_change as procedure with args struct ipc_endpoint
	*endpoint
$define %func event_notify_entity as procedure with args u64 entity, u32 fflags
$define %func proc_sleep as procedure with args void *channel
$define %func proc_sleep_interlock as procedure with args void *channel, struct
	spin *interlock
$define %func proc_sleep_interruptible as function with args void *channel,
	struct spin *interlock, const volatile u32 *cancelled
$define %func event_sleep_interruptible as function with args void *channel,
	const volatile u32 *cancelled
$define %func proc_wakeup as procedure with args void *channel
$define %func proc_wakeup_one as procedure with args void *channel
$define %func event_lock as procedure with args void
$define %func event_unlock as procedure with args void
$define %func event_knote_release as procedure with args knote_t *kn, u64 entity
$define %func event_knote_release_object as procedure with args knote_t *,
	struct vm_object *
$define %func event_lock_owned as function with args void
$define %func event_sleep_locked as procedure with args void *channel
$define %func kqueue_alloc as function with args struct process *owner
$define %func kqueue_reserve as function with args kqueue_t *kq, u32 count
$define %func kqueue_change as function with args kqueue_t *kq, struct kevent
	*change, void *object
$define %func kqueue_wait as function with args kqueue_t *kq, struct kevent
	*events, int count, s64 timeout_ms, int interruptible
$define %func kqueue_poll as function with args kqueue_t *kq, event_watch_t
	*watch
$define %func filter_io_attach as function with args knote_t *kn
$define %func filter_io_detach as procedure with args knote_t *kn
$define %func filter_io_event as function with args knote_t *kn, u32 collect

*/

/* !SPACE!

$space %export event_init
$space %export kqueue_create
$space %export kqueue_destroy
$space %export kqueue_get
$space %export kqueue_entity_release
$space %export kevent_process
$space %export knote_ready
$space %export knote_ready_locked
$space %export knote_notify_all
$space %export event_ipc_watch_attach
$space %export event_ipc_watch_detach
$space %export event_ipc_watch_notify
$space %export event_ipc_watch_release
$space %export kqueue_wakeup
$space %export kqueue_wakeup_locked
$space %export filter_register
$space %export filter_lookup
$space %export event_timer_tick
$space %export event_cleanup_process
$space %export event_fork_process
$space %export event_notify_proc_exit
$space %export event_notify_proc_fork
$space %export event_notify_proc_reap
$space %export event_notify_signal
$space %export event_notify_ipc_change
$space %export event_notify_entity
$space %export proc_sleep
$space %export proc_sleep_interlock
$space %export proc_sleep_interruptible
$space %export event_sleep_interruptible
$space %export proc_wakeup
$space %export proc_wakeup_one
$space %export event_lock
$space %export event_unlock
$space %export event_knote_release
$space %export event_knote_release_object
$space %export event_lock_owned
$space %export event_sleep_locked
$space %export kqueue_alloc
$space %export kqueue_reserve
$space %export kqueue_change
$space %export kqueue_wait
$space %export kqueue_poll
$space %export filter_io_attach
$space %export filter_io_detach
$space %export filter_io_event

*/

#ifndef KERNEL_EVENT_H
#define KERNEL_EVENT_H

#include <kernel/event/poll.h>
#include <kernel/api/input_abi.h>
#include <kernel/interrupts/idt.h>
#include <mlibc/mlibc.h>

#define	EVFILT_READ	(-1)
#define	EVFILT_WRITE	(-2)
#define	EVFILT_TIMER	(-3)
#define	EVFILT_PROC	(-4)
#define	EVFILT_SIGNAL	(-5)
#define	EVFILT_USER	(-6)
#define	EVFILT_KBD	(-7)
#define	EVFILT_IPC	(-9)
#define	EVFILT_INPUT	(-10)
#define	EVFILT_ENTITY	(-11)
#define	EVFILT_POWER	(-12)
#define	EVFILT_DRM	(-13)

#define	EVFILT_POLL	(-14)
#define	EVFILT_FUTEX	(-15)
#define	EVFILT_SYSCOUNT	15

#define	EV_ADD		0x0001
#define	EV_DELETE	0x0002
#define	EV_ENABLE	0x0004
#define	EV_DISABLE	0x0008
#define	EV_ONESHOT	0x0010
#define	EV_CLEAR	0x0020
#define	EV_RECEIPT	0x0040
#define	EV_DISPATCH	0x0080
#define	EV_EXCLUSIVE	0x0400
#define	EV_EOF		0x8000
#define	EV_ERROR	0x4000
#define	EV_KEEPUDATA	0x2000

#define	NOTE_EXIT	0x80000000
#define	NOTE_FORK	0x40000000
#define	NOTE_EXEC	0x20000000
#define	NOTE_TRACK	0x00000001
#define	NOTE_CHILD	0x00000002
#define	NOTE_TRACKERR	0x00000004
#define	NOTE_REAP	0x00000008

#define	NOTE_SECONDS	0x00000001
#define	NOTE_MSECONDS	0x00000002
#define	NOTE_USECONDS	0x00000004
#define	NOTE_NSECONDS	0x00000008

#define	NOTE_FFNOP	0x00000000
#define	NOTE_FFAND	0x40000000
#define	NOTE_FFOR	0x80000000
#define	NOTE_FFCOPY	0xC0000000
#define	NOTE_FFCTRLMASK	0xC0000000
#define	NOTE_FFLAGSMASK	0x00FFFFFF
#define	NOTE_TRIGGER	0x01000000

#define	NOTE_LOWAT	0x00000001

#define	NOTE_IPC_READ	0x00000001
#define	NOTE_IPC_WRITE	0x00000002
#define	NOTE_IPC_HUP	0x00000004
#define	NOTE_IPC_PEER	0x00000008
#define	NOTE_IPC_ALL	0x0000000F

#define	POWER_EVENT_IDENT_SYSTEM	0
#define	NOTE_POWER_BUTTON	0x00000001
/* Registered on EVFILT_DRM: the display mode changed.  data carries the new
 * mode generation. */
#define	NOTE_DRM_MODE		0x00000001

#define	MAX_KEVENTS	64

struct kevent {
	u64	ident;
	s16	filter;
	u16	flags;
	u32	fflags;
	s64	data;
	u64	udata;
	struct api_input_event input;
};

#define	EV_SET(kevp, id, filt, fl, ffl, d, ud)			\
	do {							\
		(kevp)->ident = (u64)(id);			\
		(kevp)->filter = (s16)(filt);			\
		(kevp)->flags = (u16)(fl);			\
		(kevp)->fflags = (u32)(ffl);			\
		(kevp)->data = (s64)(d);			\
		(kevp)->udata = (u64)(ud);			\
	} while (0)

struct kqueue;
struct knote;
struct process;
struct thread;
struct pipe;
struct net_endpoint;
struct ipc_endpoint;
struct vm_object;

typedef int	(*filter_attach_fn)(struct knote *kn);
typedef void	(*filter_detach_fn)(struct knote *kn);
typedef int	(*filter_event_fn)(struct knote *kn, u32 nevents);
typedef void (*filter_touch_fn)(struct knote *kn, struct kevent *kev);

typedef struct {
	s16			filter;
	const char		*name;
	filter_attach_fn	 attach;
	filter_detach_fn	 detach;
	filter_event_fn		 event;
	filter_touch_fn		 touch;
} filter_ops_t;

typedef struct knote {
	struct knote		*all_next;
	struct knote *retired_next;
	struct knote		*timer_next;
	struct knote		*watch_next;
	struct knote		*watch_prev;
	struct knote		*flt_next;
	struct knote		*flt_prev;
	void			*object;
	event_watch_t		readiness;
	int			used;
	int			pending;
	int			disabled;
	u64			ident;
	s16			filter;
	s16			flt_index;
	u16			flags;
	u32			fflags;
	u32			sfflags;
	s64			data;
	u64			udata;
	u64			fpriv;
	u64 timer_period;
	u64 retired_entity;
	struct vm_object *retired_object;
	u32 retired;
	u32 dispose;
	struct api_input_event	input;
	struct kqueue		*kq;
	struct knote		*next;
} knote_t;

typedef struct kqueue {
	int			used;
	int			dying;
	struct process		*owner;
	u64			entity;
	int			entity_handle;
	knote_t			*knotes;
	knote_t *spares;
	u32 spare_count;
	knote_t			*ready_head;
	knote_t			*ready_tail;
	int			ready_count;
	void			*wait_channel;
	event_source_t		source;
} kqueue_t;

void
event_init(void);
int
kqueue_create(void);
int
kqueue_destroy(int kq_idx);
kqueue_t *
kqueue_get(int kq_idx);
void
kqueue_entity_release(u64 entity);
int
kevent_process(int kq_idx, struct kevent *changelist, int nchanges,
	struct kevent *eventlist, int nevents, s64 timeout_ms);
void
knote_ready(knote_t *kn);
void
knote_ready_locked(knote_t *kn);
void
knote_notify_all(s16 filter, u64 ident, u32 fflags, s64 data);
void
event_ipc_watch_attach(knote_t *kn, struct ipc_endpoint *endpoint);
void
event_ipc_watch_detach(knote_t *kn);
void
event_ipc_watch_notify(struct ipc_endpoint *endpoint, u32 fflags);
void
event_ipc_watch_release(struct ipc_endpoint *endpoint);
void
kqueue_wakeup(kqueue_t *kq);
void
kqueue_wakeup_locked(kqueue_t *kq);
void
filter_register(const filter_ops_t *ops);
const filter_ops_t *
filter_lookup(s16 filter);
void
event_timer_tick(void);
void
event_cleanup_process(struct process *proc);
void
event_fork_process(struct process *parent, struct process *child);

void
event_notify_proc_exit(u32 pid, int exit_code);
void
event_notify_proc_fork(u32 parent_pid, u32 child_pid);
void
event_notify_proc_reap(u32 parent_pid);
void
event_notify_signal(u32 pid, int sig);
void
event_notify_ipc_change(struct ipc_endpoint *endpoint);
void
event_notify_entity(u64 entity, u32 fflags);

struct spin;

void
proc_sleep(void *channel);
void
proc_sleep_interlock(void *channel, struct spin *interlock);
int
proc_sleep_interruptible(void *channel, struct spin *interlock,
	const volatile u32 *cancelled);
int
event_sleep_interruptible(void *channel, const volatile u32 *cancelled);
void
proc_wakeup(void *channel);
void
proc_wakeup_one(void *channel);
void
event_lock(void);
void
event_unlock(void);
/* One acquired entity pin per note lifetime; no provider hooks here. */
void
event_knote_release(knote_t *kn, u64 entity);
void
event_knote_release_object(knote_t *kn, struct vm_object *object);
int
event_lock_owned(void);
void
event_sleep_locked(void *channel);
kqueue_t *
kqueue_alloc(struct process *owner);
/* Reserve unpublished note storage outside event_lock with backing pinned. */
int
kqueue_reserve(kqueue_t *kq, u32 count);
int
kqueue_change(kqueue_t *kq, struct kevent *change, void *object);
int
kqueue_wait(kqueue_t *kq, struct kevent *events, int count, s64 timeout_ms,
	int interruptible);
u32
kqueue_poll(kqueue_t *kq, event_watch_t *watch);
int
filter_io_attach(knote_t *kn);
void
filter_io_detach(knote_t *kn);
int
filter_io_event(knote_t *kn, u32 collect);

#endif
