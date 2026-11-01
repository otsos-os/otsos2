/* !DEFINES!

$define %func filter_io_mask as function with args knote_t *kn, event_watch_t
	*watch
$define %func filter_io_event as function with args knote_t *kn, u32 collect
$define %func filter_io_wake as function with args event_watch_t *watch, u32
	events
$define %func filter_io_attach as function with args knote_t *kn
$define %func filter_io_detach as procedure with args knote_t *kn

*/

/* !SPACE!

$space %internal filter_io_mask
$space %export filter_io_event
$space %internal filter_io_wake
$space %export filter_io_attach
$space %export filter_io_detach

*/

#include <kernel/event/event.h>
#include <kernel/api/api.h>
#include <kernel/io/io.h>
#include <kernel/process.h>

static u32
filter_io_mask(knote_t *kn, event_watch_t *watch)
{
	return (kn->fpriv != 0 ? io_poll(kn->fpriv, watch, NULL)
			       : EVENT_HUP | EVENT_ERR);
}

int
filter_io_event(knote_t *kn, u32 collect)
{
	struct api_io_info info;
	u32	mask, wanted;

	mask = kn->fpriv != 0 ? io_poll(kn->fpriv, NULL, &info)
			      : EVENT_HUP | EVENT_ERR;
	wanted = kn->filter == EVFILT_READ
			 ? EVENT_READ | EVENT_READ_NORMAL | EVENT_HUP |
				   EVENT_READ_HUP | EVENT_ERR
			 : EVENT_WRITE | EVENT_WRITE_NORMAL | EVENT_ERR |
				   EVENT_HUP;
	if ((mask & (EVENT_HUP | EVENT_READ_HUP)) != 0) {
		kn->flags |= EV_EOF;
	} else {
		kn->flags &= ~EV_EOF;
	}
	kn->data = 0;
	if (kn->fpriv != 0) {
		kn->data = kn->filter == EVFILT_READ ? (s64)info.readable
						     : (s64)info.writable;
		if (kn->data == 0 && (mask & (EVENT_READ | EVENT_WRITE)) != 0 &&
			(mask & (EVENT_HUP | EVENT_READ_HUP)) == 0) {
			kn->data = 1;
		}
	}
	return ((mask & wanted) != 0
			? (collect && (kn->flags & EV_CLEAR) == 0 ? 2 : 1)
			: 0);
}

static int
filter_io_wake(event_watch_t *watch, u32 events)
{
	knote_t	*kn;

	(void)events;
	kn = watch->owner;
	if (kn->disabled || !filter_io_event(kn, 0)) {
		return (0);
	}
	knote_ready_locked(kn);
	return (1);
}

int
filter_io_attach(knote_t *kn)
{
	u32		access, mask, required;
	int error;

	required = kn->filter == EVFILT_READ ? ENTITY_ACCESS_READ
					     : ENTITY_ACCESS_WRITE;
	error = entity_handle_pin(kn->kq->owner, (int)kn->ident, &kn->fpriv,
		&access);
	if (error != 0 || (required & ~access) != 0) {
		if (error == 0) {
			event_knote_release(kn, kn->fpriv);
			kn->fpriv = 0;
		}
		return (-API_ERR_BAD_HANDLE);
	}
	mask = kn->filter == EVFILT_READ
		       ? EVENT_READ | EVENT_READ_NORMAL | EVENT_READ_HUP |
				 EVENT_ALWAYS
		       : EVENT_WRITE | EVENT_WRITE_NORMAL | EVENT_ALWAYS;
	event_watch_init(&kn->readiness, kn, filter_io_wake, mask, 0);
	mask = filter_io_mask(kn, &kn->readiness);
	if ((mask & EVENT_INVALID) != 0) {
		event_watch_detach(&kn->readiness);
		event_knote_release(kn, kn->fpriv);
		kn->fpriv = 0;
		return (-API_ERR_NOT_SUPPORTED);
	}
	return (0);
}

void
filter_io_detach(knote_t *kn)
{
	entity_id_t id;

	event_watch_detach(&kn->readiness);
	id = kn->fpriv;
	kn->fpriv = 0;
	if (id != 0) {
		event_knote_release(kn, id);
	}
}
