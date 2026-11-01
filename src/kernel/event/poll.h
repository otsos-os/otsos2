/* !DEFINES!

$define %type event_source_t as readiness subscriptions owned by one resource
$define %type event_watch_t as intrusive subscription owned by one consumer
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

#ifndef KERNEL_EVENT_POLL_H
#define KERNEL_EVENT_POLL_H

#include <mlibc/mlibc.h>

/* Readiness bits, shared by resource operations and event consumers. */
#define EVENT_READ		0x0001U
#define EVENT_PRI		0x0002U
#define EVENT_WRITE		0x0004U
#define EVENT_ERR		0x0008U
#define EVENT_HUP		0x0010U
#define EVENT_INVALID		0x0020U
#define EVENT_READ_NORMAL	0x0040U
#define EVENT_READ_BAND		0x0080U
#define EVENT_WRITE_NORMAL	0x0100U
#define EVENT_WRITE_BAND		0x0200U
#define EVENT_READ_HUP		0x2000U
#define EVENT_ALWAYS		(EVENT_ERR | EVENT_HUP)
#define EVENT_ALL		0x23ffU

struct event_watch;
typedef int (*event_watch_fn)(struct event_watch *, u32);

typedef struct event_source {
	struct event_watch	*head, *tail;
	int			dead;
} event_source_t;

typedef struct event_watch {
	struct event_watch	*next, *prev;
	event_source_t		*source;
	void			*owner;
	event_watch_fn		wake;
	u32			events;
	int			exclusive;
} event_watch_t;

/* init needs exclusive ownership. attach/detach require event_lock.
 * Callbacks execute under event_lock and must not sleep, allocate, free
 * subscriptions, or change the source list currently being traversed.
 * notify carries wake hints, never an authoritative readiness snapshot.
 * Consumers query the resource again; dead marks the terminal notification.
 */
void	event_source_init(event_source_t *source);
void	event_watch_init(event_watch_t *watch, void *owner,
    event_watch_fn wake, u32 events, int exclusive);
int	event_watch_attach(event_watch_t *watch, event_source_t *source);
void	event_watch_detach(event_watch_t *watch);
void	event_source_notify(event_source_t *source, u32 events);
void	event_source_destroy(event_source_t *source);

#endif
