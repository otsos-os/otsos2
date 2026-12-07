/* !DEFINES!

$define %type epoll_t as a Linux epoll open file owning a kernel event queue
$define %type epoll_interest_t as one fd and open-file identity registration
$define %type epoll_event_t as packed Linux event data

$define %func epoll_release as procedure with args vnode_t *vn
$define %func epoll_from_vnode as function with args vnode_t *vn
$define %func epoll_poll as function with args vnode_t *vn, event_watch_t *watch
$define %func epoll_read as function with args vnode_t *vn, void *buf, u64
	count, u64 offset
$define %func epoll_write as function with args vnode_t *vn, const void *buf,
	u64 count, u64 offset
$define %func epoll_find as function with args epoll_t *ep, int fd, u64 file
$define %func epoll_unlink as procedure with args epoll_interest_t *interest
$define %func epoll_drop as procedure with args epoll_interest_t *interest
$define %func posix_epoll_file_closed as procedure with args u64 file
$define %func epoll_reaches as function with args epoll_t *ep, epoll_t *target
$define %func epoll_depth as function with args epoll_t *ep, int ancestors
$define %func epoll_create as function with args int flags
$define %func epoll_flags as function with args u32 events
$define %func posix_epoll_ctl as function with args u64 epfd, u64 operation, u64
	fd_u, u64 event_u, u64 a5, u64 a6, registers_t *regs
$define %func epoll_wait as function with args int fd, u64 events_u, int
	maxevents, s64 timeout_ms, u64 sigmask_u, u64 sigsetsize
$define %func posix_epoll_create as function with args u64 size, u64 a2, u64 a3,
	u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_epoll_create1 as function with args u64 flags, u64 a2, u64
	a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_epoll_wait as function with args u64 fd, u64 events, u64
	count, u64 timeout, u64 a5, u64 a6, registers_t *regs
$define %func posix_epoll_pwait as function with args u64 fd, u64 events, u64
	count, u64 timeout, u64 mask, u64 size, registers_t *regs
$define %func posix_epoll_pwait2 as function with args u64 fd, u64 events, u64
	count, u64 timeout, u64 mask, u64 size, registers_t *regs

*/

/* !SPACE!

$space %internal epoll_release
$space %internal epoll_from_vnode
$space %internal epoll_poll
$space %internal epoll_read
$space %internal epoll_write
$space %internal epoll_find
$space %internal epoll_unlink
$space %internal epoll_drop
$space %export posix_epoll_file_closed
$space %internal epoll_reaches
$space %internal epoll_depth
$space %internal epoll_create
$space %internal epoll_flags
$space %export posix_epoll_ctl
$space %internal epoll_wait
$space %export posix_epoll_create
$space %export posix_epoll_create1
$space %export posix_epoll_wait
$space %export posix_epoll_pwait
$space %export posix_epoll_pwait2

*/

#include <kernel/api/posix/epoll/epoll.h>
#include <kernel/api/api.h>
#include <kernel/event/event.h>
#include <kernel/process.h>
#include <kernel/signal.h>
#include <kernel/time.h>
#include <kernel/useraddr.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>

#define EPOLL_MAX_DEPTH	5
#define EPOLL_EVENTS	(EVENT_ALL & ~EVENT_INVALID)
#define EPOLL_FLAGS (EPOLL_ET | EPOLL_ONESHOT | EPOLL_EXCLUSIVE | EPOLL_WAKEUP)

typedef struct epoll_interest {
	struct epoll_interest	*next, *prev, *file_next, *file_prev;
	struct epoll		*owner;
	posix_fd_t		target;
	u64			ident;
	u32			events;
	int			fd;
} epoll_interest_t;

typedef struct epoll {
	kqueue_t		*queue;
	epoll_interest_t	*interests;
	u64			file, next_ident;
} epoll_t;

static void
epoll_release(vnode_t *);

static epoll_t *
epoll_from_vnode(vnode_t *vn)
{
	/* Identify the operation table before touching arbitrary vnode data. */
	return (vn && vn->release_fn == epoll_release ? vn->data : NULL);
}

static u32
epoll_poll(vnode_t *vn, event_watch_t *watch)
{
	epoll_t	*ep;

	ep = epoll_from_vnode(vn);
	return (ep ? kqueue_poll(ep->queue, watch) : EVENT_INVALID);
}

static int
epoll_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)buf;
	(void)count;
	(void)offset;
	return (-API_ERR_BAD_VALUE);
}

static int
epoll_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)buf;
	(void)count;
	(void)offset;
	return (-API_ERR_BAD_VALUE);
}

static epoll_interest_t *
epoll_find(epoll_t *ep, int fd, u64 file)
{
	epoll_interest_t	*interest;

	for (interest = ep->interests; interest; interest = interest->next) {
		if (interest->fd == fd && interest->target.entity == file) {
			return (interest);
		}
	}
	return (NULL);
}

static void
epoll_unlink(epoll_interest_t *interest)
{
	struct kevent		change;

	/* All graph and subscription changes share the event interlock. */
	memset(&change, 0, sizeof(change));
	EV_SET(&change, interest->ident, EVFILT_POLL, EV_DELETE, 0, 0, 0);
	(void)kqueue_change(interest->owner->queue, &change, NULL);
	if (interest->prev) {
		interest->prev->next = interest->next;
	} else {
		interest->owner->interests = interest->next;
	}
	if (interest->next) {
		interest->next->prev = interest->prev;
	}
	if (interest->file_prev) {
		interest->file_prev->file_next = interest->file_next;
	} else {
		entity_set_data(interest->target.entity, POSIX_FILE_INTERESTS,
			(u64)interest->file_next);
	}
	if (interest->file_next) {
		interest->file_next->file_prev = interest->file_prev;
	}
}

static void
epoll_drop(epoll_interest_t *interest)
{
	posix_fd_unpin(&interest->target);
	kmem_free(interest);
}

void
posix_epoll_file_closed(u64 file)
{
	epoll_interest_t	*interest, *retired, *next;
	u64			count;

	retired = NULL;
	event_lock();
	entity_get_data(file, POSIX_FILE_FDS, &count);
	if (!count) {
		while ((interest = entity_io_ptr(file, POSIX_FILE_INTERESTS)) !=
			NULL) {
			epoll_unlink(interest);
			interest->next = retired;
			retired = interest;
		}
	}
	event_unlock();
	for (interest = retired; interest; interest = next) {
		next = interest->next;
		epoll_drop(interest);
	}
}

static void
epoll_release(vnode_t *vn)
{
	epoll_interest_t	*interest, *retired, *next;
	epoll_t			*ep;

	ep = vn->data;
	retired = NULL;
	event_lock();
	while ((interest = ep->interests) != NULL) {
		epoll_unlink(interest);
		interest->next = retired;
		retired = interest;
	}
	vn->data = NULL;
	event_unlock();
	/* Queue and target refs can run destructors; never drop them in ctl. */
	entity_release(ep->queue->entity);
	for (interest = retired; interest; interest = next) {
		next = interest->next;
		epoll_drop(interest);
	}
	kmem_free(ep);
}

static int
epoll_reaches(epoll_t *ep, epoll_t *target)
{
	epoll_interest_t	*interest;
	epoll_t			*child;

	if (ep == target) {
		return (1);
	}
	for (interest = ep->interests; interest; interest = interest->next) {
		child = epoll_from_vnode(interest->target.vnode);
		if (child && epoll_reaches(child, target)) {
			return (1);
		}
	}
	return (0);
}

static int
epoll_depth(epoll_t *ep, int ancestors)
{
	epoll_interest_t	*interest;
	epoll_t			*next;
	int			depth, candidate;

	depth = 1;
	interest = ancestors ? entity_io_ptr(ep->file, POSIX_FILE_INTERESTS)
			     : ep->interests;
	for (; interest;
		interest = ancestors ? interest->file_next : interest->next) {
		next = ancestors ? interest->owner
				 : epoll_from_vnode(interest->target.vnode);
		if (!next) {
			continue;
		}
		candidate = 1 + epoll_depth(next, ancestors);
		if (candidate > depth) {
			depth = candidate;
		}
	}
	return (depth);
}

static int
epoll_create(int flags)
{
	posix_fd_t prepared;
	struct process	*proc;
	epoll_t		*ep;
	vnode_t		*vn;
	u64		file;
	int fd, error;

	if (flags & ~POSIX_O_CLOEXEC) {
		return (-POSIX_EINVAL);
	}
	proc = process_current();
	ep = kmem_calloc(1, sizeof(*ep));
	if (!ep) {
		return (-POSIX_ENOMEM);
	}
	ep->queue = kqueue_alloc(NULL);
	if (!ep->queue) {
		kmem_free(ep);
		return (-POSIX_ENOMEM);
	}
	vn = vnode_alloc(VCHR, "[eventpoll]");
	if (!vn) {
		entity_release(ep->queue->entity);
		kmem_free(ep);
		return (-POSIX_ENOMEM);
	}
	vn->data = ep;
	vn->release_fn = epoll_release;
	vn->poll_fn = epoll_poll;
	vn->read_fn = epoll_read;
	vn->write_fn = epoll_write;
	vn->mode = POSIX_S_IFCHR | 0600;
	file = posix_file_install(vn, POSIX_O_RDWR);
	if (!file) {
		vnode_release(vn);
		return (-POSIX_ENOMEM);
	}
	ep->file = file;
	memset(&prepared, 0, sizeof(prepared));
	prepared.vnode = vn;
	prepared.entity = file;
	prepared.flags = POSIX_O_RDWR;
	prepared.cloexec = flags != 0;
	prepared.used = 1;
	error = posix_fd_publish(proc, &prepared, 1, &fd);
	if (error != 0) {
		posix_fd_release(proc, &prepared);
		return (error);
	}
	return (fd);
}

static u16
epoll_flags(u32 events)
{
	u16	flags;

	flags = EV_ADD | EV_ENABLE;
	if (events & EPOLL_ET) {
		flags |= EV_CLEAR;
	}
	if (events & EPOLL_ONESHOT) {
		flags |= EV_DISPATCH;
	}
	if (events & EPOLL_EXCLUSIVE) {
		flags |= EV_EXCLUSIVE;
	}
	return (flags);
}

s64
posix_epoll_ctl(u64 epfd, u64 operation, u64 fd_u, u64 event_u, u64 a5, u64 a6,
	registers_t *regs)
{
	struct kevent		change;
	posix_fd_t		holder, target;
	epoll_event_t		event;
	epoll_interest_t	*interest, *allocated, *head;
	epoll_t			*ep, *child;
	u64			fds;
	u32			allowed;
	int			ret, fd, op;

	(void)a5;
	(void)a6;
	(void)regs;
	fd = (int)fd_u;
	op = (int)operation;
	if (op != EPOLL_CTL_ADD && op != EPOLL_CTL_MOD && op != EPOLL_CTL_DEL) {
		return (-POSIX_EINVAL);
	}
	memset(&event, 0, sizeof(event));
	if (op != EPOLL_CTL_DEL) {
		if (!is_user_address((void *)event_u, sizeof(event)) ||
			!user_range_fault_in((void *)event_u, sizeof(event),
				0)) {
			return (-POSIX_EFAULT);
		}
		if (copyin((void *)event_u, &event, sizeof(event)) != 0) {
			return (-POSIX_EFAULT);
		}
	}
	ret = posix_fd_pin(process_current(), (int)epfd, &holder);
	if (ret) {
		return (ret);
	}
	ep = epoll_from_vnode(holder.vnode);
	ret = ep ? posix_fd_pin(process_current(), fd, &target) : -POSIX_EINVAL;
	if (ret) {
		posix_fd_unpin(&holder);
		return (ret);
	}
	allocated =
		op == EPOLL_CTL_ADD ? kmem_calloc(1, sizeof(*allocated)) : NULL;
	if (op == EPOLL_CTL_ADD) {
		ret = allocated != NULL ? kqueue_reserve(ep->queue, 1)
					: -API_ERR_NO_MEMORY;
		if (ret != 0) {
			kmem_free(allocated);
			posix_fd_unpin(&target);
			posix_fd_unpin(&holder);
			return (ret == -API_ERR_BAD_HANDLE ? -POSIX_EBADF
							   : -POSIX_ENOMEM);
		}
	}
	ret = 0;
	interest = NULL;
	event_lock();
	child = epoll_from_vnode(target.vnode);
	if (!target.entity) {
		ret = -POSIX_ENOMEM;
	} else if (child == ep) {
		ret = -POSIX_EINVAL;
	} else if (!target.vnode->poll_fn) {
		ret = -POSIX_EPERM;
	} else {
		entity_get_data(target.entity, POSIX_FILE_FDS, &fds);
		interest = epoll_find(ep, fd, target.entity);
		if (!fds) {
			ret = -POSIX_EBADF;
		}
	}
	if (!ret && op == EPOLL_CTL_ADD && interest) {
		ret = -POSIX_EEXIST;
	}
	if (!ret && op != EPOLL_CTL_ADD && !interest) {
		ret = -POSIX_ENOENT;
	}
	if (!ret && op != EPOLL_CTL_DEL) {
		if ((event.events & EPOLL_EXCLUSIVE) ||
			(interest && (interest->events & EPOLL_EXCLUSIVE))) {
			allowed = EVENT_READ | EVENT_WRITE | EVENT_ALWAYS |
				  EPOLL_ET | EPOLL_WAKEUP | EPOLL_EXCLUSIVE;
			if (op == EPOLL_CTL_MOD || child ||
				(event.events & ~allowed)) {
				ret = -POSIX_EINVAL;
			}
		}
	}
	if (!ret && op == EPOLL_CTL_ADD && child &&
		(epoll_reaches(child, ep) ||
			epoll_depth(child, 0) + epoll_depth(ep, 1) >
				EPOLL_MAX_DEPTH)) {
		ret = -POSIX_ELOOP;
	}
	if (!ret && op == EPOLL_CTL_ADD) {
		if (!allocated) {
			ret = -POSIX_ENOMEM;
		} else {
			interest = allocated;
			interest->owner = ep;
			interest->target = target;
			interest->fd = fd;
			interest->ident = ++ep->next_ident;
		}
	}
	if (!ret && op == EPOLL_CTL_DEL) {
		epoll_unlink(interest);
	} else if (!ret) {
		memset(&change, 0, sizeof(change));
		EV_SET(&change, interest->ident, EVFILT_POLL,
			epoll_flags(event.events),
			(event.events & EPOLL_EVENTS) | EVENT_ALWAYS, 0,
			event.data);
		ret = kqueue_change(ep->queue, &change, target.vnode);
		if (ret) {
			ret = ret == -API_ERR_NOT_SUPPORTED ? -POSIX_EPERM
							    : -POSIX_ENOMEM;
		} else {
			interest->events =
				event.events & (EPOLL_EVENTS | EPOLL_FLAGS);
			if (op == EPOLL_CTL_ADD) {
				head = entity_io_ptr(target.entity,
					POSIX_FILE_INTERESTS);
				interest->file_next = head;
				if (head) {
					head->file_prev = interest;
				}
				entity_set_data(target.entity,
					POSIX_FILE_INTERESTS, (u64)interest);
				interest->next = ep->interests;
				if (ep->interests)
					ep->interests->prev = interest;
				ep->interests = interest;
				allocated = NULL;
				memset(&target, 0, sizeof(target));
			}
		}
	}
	event_unlock();
	if (!ret && op == EPOLL_CTL_DEL) {
		epoll_drop(interest);
	}
	if (allocated) {
		kmem_free(allocated);
	}
	posix_fd_unpin(&target);
	posix_fd_unpin(&holder);
	return (ret);
}

static s64
epoll_wait(int fd, u64 events_u, int maxevents, s64 timeout_ms, u64 sigmask_u,
	u64 sigsetsize)
{
	posix_fd_t		holder;
	epoll_event_t		out;
	struct kevent		*events;
	epoll_t			*ep;
	struct process		*proc;
	u64			oldmask, newmask;
	int			ret, count, i;

	if (maxevents <= 0 || maxevents > 0x7fffffff / 12) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)events_u, (u64)maxevents * 12)) {
		return (-POSIX_EFAULT);
	}
	newmask = 0;
	if (sigmask_u) {
		if (sigsetsize != 8) {
			return (-POSIX_EINVAL);
		}
		if (!is_user_address((void *)sigmask_u, 8) ||
			!user_range_fault_in((void *)sigmask_u, 8, 0)) {
			return (-POSIX_EFAULT);
		}
		if (copyin((void *)sigmask_u, &newmask, 8) != 0) {
			return (-POSIX_EFAULT);
		}
		newmask &= ~((1ULL << (SIGKILL - 1)) | (1ULL << (SIGSTOP - 1)));
	}
	proc = process_current();
	ret = posix_fd_pin(proc, fd, &holder);
	if (ret) {
		return (ret);
	}
	ep = epoll_from_vnode(holder.vnode);
	if (!ep) {
		posix_fd_unpin(&holder);
		return (-POSIX_EINVAL);
	}
	count = maxevents < MAX_KEVENTS ? maxevents : MAX_KEVENTS;
	events = kmem_calloc(count, sizeof(*events));
	if (!events) {
		posix_fd_unpin(&holder);
		return (-POSIX_ENOMEM);
	}
	if (!user_range_fault_in((void *)events_u, (u64)count * 12, 1)) {
		kmem_free(events);
		posix_fd_unpin(&holder);
		return (-POSIX_EFAULT);
	}
	oldmask = 0;
	if (sigmask_u) {
		event_lock();
		oldmask = proc->sigmask;
		proc->sigmask = newmask;
		event_unlock();
	}
	ret = kqueue_wait(ep->queue, events, count, timeout_ms, 1);
	if (sigmask_u) {
		event_lock();
		if (ret == -API_ERR_INTR) {
			/* Delivery uses the temporary mask; sigreturn restores oldmask. */
			proc->posix_saved_sigmask = oldmask;
			proc->posix_restore_sigmask = 1;
		} else {
			proc->sigmask = oldmask;
		}
		event_unlock();
	}
	for (i = 0; i < ret; i++) {
		out.events = events[i].fflags;
		out.data = events[i].udata;
		if (!user_range_fault_in((void *)(events_u + (u64)i * 12), 12,
			    1)) {
			ret = i ? i : -POSIX_EFAULT;
			break;
		}
		if (copyout(&out, (void *)(events_u + (u64)i * 12), 12) != 0) {
			ret = i != 0 ? i : -POSIX_EFAULT;
			break;
		}
	}
	kmem_free(events);
	posix_fd_unpin(&holder);
	return (ret);
}

s64
posix_epoll_create(u64 size, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return ((int)size > 0 ? epoll_create(0) : -POSIX_EINVAL);
}

s64
posix_epoll_create1(u64 flags, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (epoll_create((int)flags));
}

s64
posix_epoll_wait(u64 fd, u64 events, u64 count, u64 timeout, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a5;
	(void)a6;
	(void)regs;
	return (epoll_wait((int)fd, events, (int)count, (int)timeout, 0, 0));
}

s64
posix_epoll_pwait(u64 fd, u64 events, u64 count, u64 timeout, u64 mask,
	u64 size, registers_t *regs)
{
	(void)regs;
	return (epoll_wait((int)fd, events, (int)count, (int)timeout, mask,
		size));
}

s64
posix_epoll_pwait2(u64 fd, u64 events, u64 count, u64 timeout, u64 mask,
	u64 size, registers_t *regs)
{
	struct timespec	value;
	s64		ms;
	u64		fraction;

	(void)regs;
	ms = -1;
	if (timeout) {
		if (!is_user_address((void *)timeout, sizeof(value)) ||
			!user_range_fault_in((void *)timeout, sizeof(value),
				0)) {
			return (-POSIX_EFAULT);
		}
		if (copyin((void *)timeout, &value, sizeof(value)) != 0) {
			return (-POSIX_EFAULT);
		}
		if ((s64)value.tv_sec < 0 || (s64)value.tv_nsec < 0 ||
			value.tv_nsec >= 1000000000) {
			return (-POSIX_EINVAL);
		}
		fraction = ((u64)value.tv_nsec + 999999) / 1000000;
		ms = (u64)value.tv_sec >
				     (0x7fffffffffffffffULL - fraction) / 1000
			     ? 0x7fffffffffffffffLL
			     : (s64)((u64)value.tv_sec * 1000 + fraction);
	}
	return (epoll_wait((int)fd, events, (int)count, ms, mask, size));
}
