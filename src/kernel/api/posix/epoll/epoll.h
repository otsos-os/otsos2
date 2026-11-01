/* !DEFINES!

$define %type epoll_event_t as the packed Linux x86-64 epoll event ABI
$define %func posix_epoll_create as function with args Linux syscall tuple
$define %func posix_epoll_create1 as function with args Linux syscall tuple
$define %func posix_epoll_ctl as function with args Linux syscall tuple
$define %func posix_epoll_wait as function with args Linux syscall tuple
$define %func posix_epoll_pwait as function with args Linux syscall tuple
$define %func posix_epoll_pwait2 as function with args Linux syscall tuple
$define %func posix_epoll_file_closed as procedure with args u64

*/

/* !SPACE!

$space %export posix_epoll_create, posix_epoll_create1, posix_epoll_ctl
$space %export posix_epoll_wait, posix_epoll_pwait, posix_epoll_pwait2
$space %export posix_epoll_file_closed

*/

#ifndef POSIX_EPOLL_H
#define POSIX_EPOLL_H

#include <kernel/api/posix/posix.h>

#define EPOLL_CTL_ADD	1
#define EPOLL_CTL_DEL	2
#define EPOLL_CTL_MOD	3
#define EPOLL_EXCLUSIVE	(1U << 28)
#define EPOLL_WAKEUP	(1U << 29)
#define EPOLL_ONESHOT	(1U << 30)
#define EPOLL_ET		(1U << 31)

typedef struct epoll_event {
	u32	events;
	u64	data;
} __attribute__((packed)) epoll_event_t;

_Static_assert(sizeof(epoll_event_t) == 12, "Linux epoll_event size");
_Static_assert(__builtin_offsetof(epoll_event_t, data) == 4,
    "Linux epoll_event data offset");

s64 posix_epoll_create(u64, u64, u64, u64, u64, u64, registers_t *);
s64 posix_epoll_create1(u64, u64, u64, u64, u64, u64, registers_t *);
s64 posix_epoll_ctl(u64, u64, u64, u64, u64, u64, registers_t *);
s64 posix_epoll_wait(u64, u64, u64, u64, u64, u64, registers_t *);
s64 posix_epoll_pwait(u64, u64, u64, u64, u64, u64, registers_t *);
s64 posix_epoll_pwait2(u64, u64, u64, u64, u64, u64, registers_t *);
void posix_epoll_file_closed(u64 entity);

#endif
