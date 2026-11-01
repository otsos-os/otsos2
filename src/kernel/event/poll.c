/* !DEFINES!

$define %type event_source_t as resource-owned readiness subscriptions
$define %type event_watch_t as one consumer subscription
$define %func event_source_init as procedure with args event_source_t *
$define %func event_watch_init as procedure with args event_watch_t *, void *,
	event_watch_fn, u32, int
$define %func event_watch_attach as function with args event_watch_t *,
	event_source_t *
$define %func event_watch_detach as procedure with args event_watch_t *
$define %func event_source_notify as procedure with args event_source_t *, u32
$define %func event_source_destroy as procedure with args event_source_t *

*/

/* !SPACE!

$space %export event_source_init, event_watch_init
$space %export event_watch_attach, event_watch_detach
$space %export event_source_notify, event_source_destroy

*/

#include <kernel/event/event.h>
#include <kernel/event/poll.h>
#include <kernel/api/errno.h>
#include <mlibc/mlibc.h>

void
event_source_init(event_source_t *source)
{
	memset(source, 0, sizeof(*source));
}

void
event_watch_init(event_watch_t *watch, void *owner, event_watch_fn wake,
    u32 events, int exclusive)
{
	memset(watch, 0, sizeof(*watch));
	watch->owner = owner;
	watch->wake = wake;
	watch->events = events;
	watch->exclusive = exclusive;
}

int
event_watch_attach(event_watch_t *watch, event_source_t *source)
{
	if (!source || source->dead || !watch->wake) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (watch->source == source) {
		return (0);
	}
	if (watch->source != NULL) {
		return (-API_ERR_BUSY);
	}
	watch->source = source;
	watch->prev = source->tail;
	if (source->tail) {
		source->tail->next = watch;
	} else {
		source->head = watch;
	}
	source->tail = watch;
	return (0);
}

void
event_watch_detach(event_watch_t *watch)
{
	event_source_t	*source;

	source = watch->source;
	if (!source) {
		return;
	}
	if (watch->prev) {
		watch->prev->next = watch->next;
	} else {
		source->head = watch->next;
	}
	if (watch->next) {
		watch->next->prev = watch->prev;
	} else {
		source->tail = watch->prev;
	}
	watch->source = NULL;
	watch->next = watch->prev = NULL;
}

void
event_source_notify(event_source_t *source, u32 events)
{
	event_watch_t	*watch, *selected;
	u32		matched;
	int		owned;

	owned = event_lock_owned();
	if (!owned) {
		event_lock();
	}
	if (events & EVENT_READ) events |= EVENT_READ_NORMAL;
	if (events & EVENT_WRITE) events |= EVENT_WRITE_NORMAL;
	selected = NULL;
	if (!source->dead) {
		for (watch = source->head; watch; watch = watch->next) {
			matched = events & watch->events;
			if (matched == 0 || (watch->exclusive && selected)) {
				continue;
			}
			if (watch->wake(watch, matched) && watch->exclusive) {
				selected = watch;
			}
		}
	}
	/* Fairness between exclusive subscriptions, after traversal. */
	if (selected && selected != source->tail) {
		event_watch_detach(selected);
		(void)event_watch_attach(selected, source);
	}
	if (!owned) {
		event_unlock();
	}
}

void
event_source_destroy(event_source_t *source)
{
	event_watch_t	*watch;
	int		owned;

	owned = event_lock_owned();
	if (!owned) {
		event_lock();
	}
	source->dead = 1;
	while ((watch = source->head) != NULL) {
		/* The callback observes dead before the backing object is freed. */
		(void)watch->wake(watch, EVENT_ERR | EVENT_HUP);
		event_watch_detach(watch);
	}
	if (!owned) {
		event_unlock();
	}
}
