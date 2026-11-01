/* !DEFINES!

$define %func posix_waitset as function with args posix_pollfd_t *fds, int nfds,
	s64 timeout_ms, u32 implicit_events

*/

/* !SPACE!

$space %export posix_waitset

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

#include <kernel/api/posix/posix.h>
#include <kernel/event/event.h>
#include <kernel/process.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>

_Static_assert(POSIX_POLLIN == EVENT_READ && POSIX_POLLOUT == EVENT_WRITE &&
		       POSIX_POLLERR == EVENT_ERR &&
		       POSIX_POLLHUP == EVENT_HUP &&
		       POSIX_POLLNVAL == EVENT_INVALID &&
		       POSIX_POLLRDHUP == EVENT_READ_HUP,
	"POSIX readiness translation must match the resource mask");

/* A temporary kqueue translates poll/select requests. Numeric fd slots are
 * resolved once and pinned; notifications use the same filter as epoll.
 */
s64
posix_waitset(posix_pollfd_t *fds, int nfds, s64 timeout_ms,
	u32 implicit_events)
{
	struct kevent	change, *events;
	posix_fd_t	*pins;
	kqueue_t	*queue;
	int		ret, i, ready, slots;

	slots = nfds ? nfds : 1;
	pins = kmem_calloc(slots, sizeof(*pins));
	events = kmem_calloc(slots, sizeof(*events));
	queue = kqueue_alloc(NULL);
	if (!pins || !events || !queue) {
		if (pins)
			kmem_free(pins);
		if (events)
			kmem_free(events);
		if (queue)
			entity_release(queue->entity);
		return (-POSIX_ENOMEM);
	}
	ret = 0;
	ready = 0;
	for (i = 0; i < nfds; i++) {
		fds[i].revents = 0;
		if (fds[i].fd < 0) {
			continue;
		}
		if (posix_fd_pin(process_current(), fds[i].fd, &pins[i])) {
			fds[i].revents = POSIX_POLLNVAL;
			ready++;
			continue;
		}
		memset(&change, 0, sizeof(change));
		EV_SET(&change, i, EVFILT_POLL, EV_ADD,
			((u16)fds[i].events | implicit_events) &
				(EVENT_ALL & ~EVENT_INVALID),
			0, i);
		ret = kqueue_reserve(queue, 1);
		if (ret != 0) {
			ret = -POSIX_ENOMEM;
			break;
		}
		event_lock();
		ret = kqueue_change(queue, &change, pins[i].vnode);
		event_unlock();
		if (ret) {
			ret = -POSIX_ENOMEM;
			break;
		}
	}
	if (!ret) {
		ret = kqueue_wait(queue, events, slots, ready ? 0 : timeout_ms,
			1);
		for (i = 0; i < ret; i++) {
			fds[events[i].ident].revents = (short)events[i].fflags;
		}
		if (ret >= 0) {
			ret = 0;
			for (i = 0; i < nfds; i++) {
				ret += fds[i].revents != 0;
			}
		}
	}
	entity_release(queue->entity);
	for (i = 0; i < nfds; i++) {
		posix_fd_unpin(&pins[i]);
	}
	kmem_free(pins);
	kmem_free(events);
	return (ret);
}
