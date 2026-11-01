/* !DEFINES!

$define %type knote_t as a bound readiness registration
$define %func filt_poll_attach as function with args knote_t *
$define %func filt_poll_detach as procedure with args knote_t *
$define %func filt_poll_event as function with args knote_t *, u32
$define %func filt_poll_wake as function with args event_watch_t *, u32
$define %func filt_poll_touch as procedure with args knote_t *, struct kevent *

*/

/* !SPACE!

$space %internal filt_poll_attach, filt_poll_detach, filt_poll_event
$space %internal filt_poll_wake, filt_poll_touch
$space %export filter_poll_ops

*/

#include <kernel/event/event.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/api/errno.h>

static int filt_poll_event(knote_t *, u32);

static int
filt_poll_wake(event_watch_t *watch, u32 events)
{
	knote_t	*kn;
	u32	mask;

	kn = watch->owner;
	if (!kn->used || kn->disabled) {
		return (0);
	}
	if (watch->source && watch->source->dead) {
		kn->object = NULL;
		kn->flags |= EV_EOF;
	}
	if (filt_poll_event(kn, 0) <= 0) {
		return (0);
	}
	mask = kn->fflags;
	/* ET follows resource wakeups, not per-descriptor rescanning. */
	if ((mask & events) == 0) {
		return (0);
	}
	knote_ready_locked(kn);
	return (1);
}

static int
filt_poll_attach(knote_t *kn)
{
	u32	mask;

	if (!kn->object) {
		/* This filter binds a kernel object, never a numeric native fd. */
		return (-API_ERR_BAD_VALUE);
	}
	event_watch_init(&kn->readiness, kn, filt_poll_wake,
	    kn->sfflags, (kn->flags & EV_EXCLUSIVE) != 0);
	mask = vnode_poll(kn->object, &kn->readiness);
	return ((mask & EVENT_INVALID) ? -API_ERR_NOT_SUPPORTED : 0);
}

static void
filt_poll_detach(knote_t *kn)
{
	event_watch_detach(&kn->readiness);
}

static int
filt_poll_event(knote_t *kn, u32 collect)
{
	u32	mask;

	mask = kn->object ? vnode_poll(kn->object, NULL) : EVENT_HUP;
	kn->fflags = mask & kn->sfflags;
	if (!kn->fflags) {
		return (0);
	}
	return (collect && !(kn->flags & EV_CLEAR) ? 2 : 1);
}

static void
filt_poll_touch(knote_t *kn, struct kevent *change)
{
	kn->readiness.events = change->fflags;
	kn->readiness.exclusive = (change->flags & EV_EXCLUSIVE) != 0;
}

const filter_ops_t filter_poll_ops = {
	.filter = EVFILT_POLL,
	.name = "poll",
	.attach = filt_poll_attach,
	.detach = filt_poll_detach,
	.event = filt_poll_event,
	.touch = filt_poll_touch,
};
