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
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type char as 8 bit signed
$define %type vnode_t as struct with VFS vnode state
$define %type posix_fd_t as POSIX file descriptor table entry
$define %type unix_sock_t as AF_UNIX socket state
$define %type net_endpoint_t as native IPv4 network endpoint
$define %type net_endpoint_addr_t as native IPv4 endpoint address
$define %type posix_socket_t as POSIX socket wrapper over UNIX or IPv4
$define %type event_source_t as resource-owned readiness subscriptions
$define %type event_watch_t as one readiness consumer subscription
$define %type posix_sockaddr_in_t as Linux sockaddr_in layout
$define %type posix_msghdr_t as Linux x86_64 msghdr layout
$define %type posix_socket_address_t as trusted UNIX or IPv4 address storage

$define %func posix_net_ret as function with args int ret
$define %func posix_socket_from_vnode as function with args vnode_t *vn
$define %func posix_socket_from_fd as function with args int fd, posix_fd_t
	**out_pfd
$define %func posix_socket_alloc as function with args int kind, int domain, int
	type, int protocol
$define %func posix_socket_free as procedure with args posix_socket_t *sock
$define %func posix_socket_poll as function with args vnode_t *vn, event_watch_t
	*waiter
$define %func posix_socket_vnode as function with args posix_socket_t *sock
$define %func posix_socket_install as function with args posix_socket_t *sock,
	int flags, int cloexec
$define %func posix_socket_uninstall as procedure with args int fd
$define %func posix_sockaddr_in_from_user as function with args u64 addr_u, u64
	addrlen_u, net_endpoint_addr_t *addr
$define %func posix_sockaddr_in_to_user as function with args const
	net_endpoint_addr_t *addr, u64 addr_u, socklen_t *addrlen
$define %func posix_sockaddr_un_from_user as function with args u64 addr_u, u64
	addrlen_u, struct sockaddr_un *sun
$define %func posix_sockaddr_un_to_user as function with args unix_sock_t
	*local, u64 addr_u, socklen_t *addrlen
$define %func posix_socket_open_unix as function with args int domain, int type,
	int protocol, int flags, int cloexec
$define %func posix_socket_open_inet as function with args int domain, int type,
	int protocol, int flags, int cloexec
$define %func posix_socket as function with args u64 domain_u, u64 type_u, u64
	protocol_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_bind as function with args u64 sockfd_u, u64 addr_u, u64
	addrlen_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_connect as function with args u64 sockfd_u, u64 addr_u, u64
	addrlen_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_listen as function with args u64 sockfd_u, u64 backlog_u,
	u64 a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_accept_common as function with args u64 sockfd_u, u64
	addr_u, u64 addrlen_u, u64 flags_u
$define %func posix_accept as function with args u64 sockfd_u, u64 addr_u, u64
	addrlen_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_accept4 as function with args u64 sockfd_u, u64 addr_u, u64
	addrlen_u, u64 flags_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_socket_send_data as function with args posix_socket_t *,
	const void *, u32, int, const posix_socket_address_t *, int
$define %func posix_socket_recv_data as function with args posix_socket_t *,
	void *, u32, int, posix_socket_address_t *
$define %func posix_socket_address_copyout as function with args posix_socket_t *,
	const posix_socket_address_t *, u64, socklen_t *
$define %func posix_socket_user_io as function with args int, void *, u64,
	int, u64, socklen_t *, int
$define %func posix_sendto as function with args u64 sockfd_u, u64 buf_u, u64
	len_u, u64 flags_u, u64 dest_addr_u, u64 addrlen_u, registers_t *regs
$define %func posix_recvfrom as function with args u64 sockfd_u, u64 buf_u, u64
	len_u, u64 flags_u, u64 src_addr_u, u64 addrlen_u, registers_t *regs
$define %func posix_sendmsg as function with args u64 sockfd_u, u64 msg_u, u64
	flags_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_recvmsg as function with args u64 sockfd_u, u64 msg_u, u64
	flags_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_shutdown as function with args u64 sockfd_u, u64 how_u, u64
	a3, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getname_common as function with args u64 sockfd_u, u64
	addr_u, u64 addrlen_u, int peer
$define %func posix_getsockname as function with args u64 sockfd_u, u64 addr_u,
	u64 addrlen_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_getpeername as function with args u64 sockfd_u, u64 addr_u,
	u64 addrlen_u, u64 a4, u64 a5, u64 a6, registers_t *regs
$define %func posix_socketpair as function with args u64 domain_u, u64 type_u,
	u64 protocol_u, u64 sv_u, u64 a5, u64 a6, registers_t *regs
$define %func posix_setsockopt as function with args u64 sockfd_u, u64 level_u,
	u64 optname_u, u64 optval_u, u64 optlen_u, u64 a6, registers_t *regs
$define %func posix_copy_sockopt_int as function with args u64 optval_u, u64
	optlen_u, int val
$define %func posix_getsockopt as function with args u64 sockfd_u, u64 level_u,
	u64 optname_u, u64 optval_u, u64 optlen_u, u64 a6, registers_t *regs
$define %func posix_socket_read as function with args vnode_t *vn, void *buf,
	u32 count, int nonblock
$define %func posix_socket_write as function with args vnode_t *vn, const void
	*buf, u32 count, int nonblock
$define %func posix_socket_request as function with args vnode_t *vnode,
	io_request_t *request
$define %func posix_socket_vnode_closed as procedure with args vnode_t *vnode
$define %func posix_socket_close as procedure with args vnode_t *vn
$define %func posix_socket_set_nonblock as procedure with args vnode_t *vn, int
	nonblock
$define %func posix_socket_fd_status as function with args vnode_t *vn
$define %func posix_socket_fd_readable as function with args vnode_t *vn
$define %func posix_socket_fd_writable as function with args vnode_t *vn

*/

/* !SPACE!

$space %internal posix_net_ret
$space %internal posix_socket_from_vnode
$space %internal posix_socket_from_fd
$space %internal posix_socket_alloc
$space %internal posix_socket_free
$space %internal posix_socket_poll
$space %internal posix_socket_vnode
$space %internal posix_socket_install
$space %internal posix_socket_uninstall
$space %internal posix_sockaddr_in_from_user
$space %internal posix_sockaddr_in_to_user
$space %internal posix_sockaddr_un_from_user
$space %internal posix_sockaddr_un_to_user
$space %internal posix_socket_open_unix
$space %internal posix_socket_open_inet
$space %export posix_socket
$space %export posix_bind
$space %export posix_connect
$space %export posix_listen
$space %internal posix_accept_common
$space %export posix_accept
$space %export posix_accept4
$space %internal posix_socket_send_data
$space %internal posix_socket_user_io, posix_socket_address_copyout
$space %internal posix_socket_recv_data
$space %export posix_sendto
$space %export posix_recvfrom
$space %export posix_sendmsg
$space %export posix_recvmsg
$space %export posix_shutdown
$space %internal posix_getname_common
$space %export posix_getsockname
$space %export posix_getpeername
$space %export posix_socketpair
$space %export posix_setsockopt
$space %internal posix_copy_sockopt_int
$space %export posix_getsockopt
$space %export posix_socket_read
$space %export posix_socket_write
$space %export posix_socket_request
$space %export posix_socket_vnode_closed
$space %export posix_socket_close
$space %export posix_socket_set_nonblock
$space %export posix_socket_fd_status
$space %export posix_socket_fd_readable
$space %export posix_socket_fd_writable

*/

#include <kernel/api/errno.h>
#include <kernel/api/posix/posix.h>
#include <kernel/api/posix/posix_socket.h>
#include <kernel/api/api.h>
#include <kernel/drivers/net/unix_sock.h>
#include <kernel/entity/entity.h>
#include <kernel/event/event.h>
#include <kernel/io/io.h>
#include <kernel/net/endpoint.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

#define	POSIX_SOCKET_MAGIC	0x50534f43u
#define	POSIX_SOCKET_UNIX	1
#define	POSIX_SOCKET_INET	2
#define	POSIX_SOCKET_ERR_NONE	0

#define	POSIX_MSG_SEND_MASK	(MSG_DONTWAIT | MSG_NOSIGNAL | MSG_MORE)
#define	POSIX_MSG_RECV_MASK	(MSG_DONTWAIT | MSG_TRUNC)

typedef struct posix_sockaddr_in {
	u16	sin_family;
	u16	sin_port;
	u32	sin_addr;
	u8	sin_zero[8];
} __attribute__((packed)) posix_sockaddr_in_t;

typedef struct posix_msghdr {
	void			*msg_name;
	socklen_t		msg_namelen;
	struct posix_iovec	*msg_iov;
	int			msg_iovlen;
	int			pad1;
	void			*msg_control;
	socklen_t		msg_controllen;
	int			pad2;
	int			msg_flags;
} posix_msghdr_t;

typedef union posix_socket_address {
	net_endpoint_addr_t inet;
	struct sockaddr_un local;
} posix_socket_address_t;

typedef struct posix_socket {
	u32		magic;
	int		kind;
	int		domain;
	int		type;
	int		protocol;
	int		so_error;
	int		reuseaddr;
	int		broadcast;
	int		keepalive;
	int		nosigpipe;
	int		listening;
	int		shut_rd;
	int		shut_wr;
	volatile u32 closed;
	union {
		unix_sock_t	*local;
		net_endpoint_t	*inet;
	} u;
} posix_socket_t;

static s64
posix_net_ret(int ret)
{
	int	err;

	if (ret >= 0) {
		return ((s64)ret);
	}

	err = -ret;
	switch (err) {
	case API_ERR_BAD_HANDLE:
		return (-POSIX_EBADF);
	case API_ERR_BAD_ADDR:
		return (-POSIX_EFAULT);
	case API_ERR_NO_MEMORY:
	case API_ERR_NOMEM:
		return (-POSIX_ENOMEM);
	case API_ERR_RETRY:
		return (-POSIX_EAGAIN);
	case API_ERR_BUSY:
		return (-POSIX_EADDRINUSE);
	case API_ERR_EXISTS:
		return (-POSIX_EADDRINUSE);
	case API_ERR_BAD_VALUE:
	case API_ERR_INVAL:
		return (-POSIX_EINVAL);
	case API_ERR_NOT_SUPPORTED:
		return (-POSIX_EOPNOTSUPP);
	case API_ERR_NO_DEVICE_ADDR:
		return (-POSIX_EADDRNOTAVAIL);
	case API_ERR_NO_DEVICE:
		return (-POSIX_ENETUNREACH);
	case API_ERR_TOO_BIG:
		return (-POSIX_EMSGSIZE);
	case API_ERR_PIPE_CLOSED:
		return (-POSIX_EPIPE);
	case API_ERR_TIMED_OUT:
		return (-POSIX_ETIMEDOUT);
	case API_ERR_NOT_FOUND:
		return (-POSIX_ENOTCONN);
	case API_ERR_IO:
		return (-POSIX_ECONNRESET);
	default:
		return (-POSIX_EIO);
	}
}

static posix_socket_t *
posix_socket_from_vnode(vnode_t *vn)
{
	posix_socket_t	*sock;

	if (!vn || vn->type != VSOCK || !vn->data) {
		return (NULL);
	}
	sock = (posix_socket_t *)vn->data;
	if (sock->magic != POSIX_SOCKET_MAGIC) {
		return (NULL);
	}
	return (sock);
}

static posix_socket_t *
posix_socket_from_fd(int fd, posix_fd_t **out_pfd)
{
	struct process	*proc;
	posix_fd_t	*pfd;

	if (out_pfd) {
		*out_pfd = NULL;
	}
	proc = process_current();
	if (!proc) {
		return (NULL);
	}
	pfd = posix_get_fd(proc, fd);
	if (!pfd || !pfd->vnode) {
		return (NULL);
	}
	if (pfd->vnode->type != VSOCK) {
		return (NULL);
	}
	if (out_pfd) {
		*out_pfd = pfd;
	}
	return (posix_socket_from_vnode(pfd->vnode));
}

static posix_socket_t *
posix_socket_alloc(int kind, int domain, int type, int protocol)
{
	posix_socket_t	*sock;

	sock = (posix_socket_t *)kmem_calloc(1, sizeof(*sock));
	if (!sock) {
		return (NULL);
	}
	sock->magic = POSIX_SOCKET_MAGIC;
	sock->kind = kind;
	sock->domain = domain;
	sock->type = type;
	sock->protocol = protocol;
	sock->so_error = POSIX_SOCKET_ERR_NONE;
	return (sock);
}

static void
posix_socket_free(posix_socket_t *sock)
{
	if (!sock || sock->magic != POSIX_SOCKET_MAGIC) {
		return;
	}
	if (sock->kind == POSIX_SOCKET_UNIX && sock->u.local) {
		unix_sock_put(sock->u.local);
		sock->u.local = NULL;
	} else if (sock->kind == POSIX_SOCKET_INET && sock->u.inet) {
		net_endpoint_close(sock->u.inet);
		sock->u.inet = NULL;
	}
	sock->magic = 0;
	kmem_free(sock);
}

static u32
posix_socket_poll(vnode_t *, event_watch_t *);

static vnode_t *
posix_socket_vnode(posix_socket_t *sock)
{
	vnode_t	*vn;

	vn = vnode_alloc(VSOCK, "socket");
	if (!vn) {
		return (NULL);
	}

	vn->data = sock;
	vn->data_owned = 0;
	vn->mode = POSIX_S_IFSOCK | 0600;
	vn->read_fn = NULL;
	vn->write_fn = NULL;
	vn->stat_fn = NULL;
	vn->readdir_fn = NULL;
	vn->ioctl_fn = NULL;
	vn->readlink_fn = NULL;
	vn->release_fn = posix_socket_close;
	vn->poll_fn = posix_socket_poll;
	return (vn);
}

static int
posix_socket_install(posix_socket_t *sock, int flags, int cloexec)
{
	posix_fd_t prepared;
	struct process	*proc;
	vnode_t		*vn;
	int fd, error;

	proc = process_current();
	if (!proc) {
		return (-POSIX_EFAULT);
	}

	vn = posix_socket_vnode(sock);
	if (!vn) {
		return (-POSIX_ENOMEM);
	}

	memset(&prepared, 0, sizeof(prepared));
	prepared.used = 1;
	prepared.cloexec = cloexec != 0;
	prepared.flags = POSIX_O_RDWR | flags;
	prepared.vnode = vn;
	prepared.entity = posix_file_install(vn, prepared.flags);
	if (prepared.entity == 0) {
		/* Caller releases sock on failure; vnode must not do it twice. */
		vn->release_fn = NULL;
		vnode_release(vn);
		return (-POSIX_ENOMEM);
	}
	error = posix_fd_publish(proc, &prepared, 1, &fd);
	if (error != 0) {
		vn->release_fn = NULL;
		posix_fd_release(proc, &prepared);
		return (error);
	}
	return (fd);
}

static void
posix_socket_uninstall(int fd)
{
	struct process	*proc;
	posix_fd_t	*pfd;

	proc = process_current();
	if (!proc) {
		return;
	}
	pfd = posix_get_fd(proc, fd);
	if (!pfd) {
		return;
	}
	posix_fd_release(proc, pfd);
}

static int
posix_sockaddr_in_from_user(u64 addr_u, u64 addrlen_u,
	net_endpoint_addr_t *addr)
{
	posix_sockaddr_in_t	sin;
	u64			need;

	need = sizeof(posix_sockaddr_in_t);
	if (!addr_u || !addr) {
		return (-POSIX_EFAULT);
	}
	if (addrlen_u < need) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)addr_u, need) ||
		!user_range_fault_in((void *)addr_u, need, 0)) {
		return (-POSIX_EFAULT);
	}

	memset(&sin, 0, sizeof(sin));
	if (copyin((void *)addr_u, &sin, sizeof(sin)) != 0) {
		return (-POSIX_EFAULT);
	}
	if (sin.sin_family != AF_INET) {
		return (-POSIX_EAFNOSUPPORT);
	}

	addr->family = NET_ENDPOINT_ADDR_IP4;
	addr->port = __builtin_bswap16(sin.sin_port);
	addr->ip = __builtin_bswap32(sin.sin_addr);
	addr->ifindex = NET_ENDPOINT_IF_AUTO;
	return (0);
}

static int
posix_sockaddr_in_to_user(const net_endpoint_addr_t *addr, u64 addr_u,
	socklen_t *addrlen)
{
	posix_sockaddr_in_t	sin;
	socklen_t		ulen;

	if (!addr || !addrlen) {
		return (0);
	}
	if (!addr_u) {
		return (-POSIX_EFAULT);
	}
	ulen = *addrlen;
	if (ulen > sizeof(sin)) {
		ulen = sizeof(sin);
	}
	if (!is_user_address((void *)addr_u, ulen) ||
		!user_range_fault_in((void *)addr_u, ulen, 1)) {
		return (-POSIX_EFAULT);
	}

	memset(&sin, 0, sizeof(sin));
	sin.sin_family = AF_INET;
	sin.sin_port = __builtin_bswap16(addr->port);
	sin.sin_addr = __builtin_bswap32(addr->ip);
	if (ulen != 0) {
		if (copyout(&sin, (void *)addr_u, (unsigned long)ulen) != 0) {
			return (-POSIX_EFAULT);
		}
	}
	*addrlen = sizeof(sin);
	return (0);
}

static int
posix_sockaddr_un_from_user(u64 addr_u, u64 addrlen_u, struct sockaddr_un *sun)
{
	u64	copy_len;

	if (!addr_u || !sun) {
		return (-POSIX_EFAULT);
	}
	if (addrlen_u < 2) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)addr_u, addrlen_u) ||
		!user_range_fault_in((void *)addr_u, addrlen_u, 0)) {
		return (-POSIX_EFAULT);
	}

	copy_len = addrlen_u;
	if (copy_len > sizeof(*sun)) {
		copy_len = sizeof(*sun);
	}
	memset(sun, 0, sizeof(*sun));
	if (copyin((void *)addr_u, sun, (unsigned long)copy_len) != 0) {
		return (-POSIX_EFAULT);
	}
	if (sun->sun_path[sizeof(sun->sun_path) - 1] != '\0') {
		return (-POSIX_ENAMETOOLONG);
	}
	if (sun->sun_family != AF_UNIX) {
		return (-POSIX_EAFNOSUPPORT);
	}
	return (0);
}

static int
posix_sockaddr_un_to_user(unix_sock_t *local, u64 addr_u, socklen_t *addrlen)
{
	struct sockaddr_un	sun;
	socklen_t		ulen;
	int			path_len;
	int			ret;

	if (!local || !addrlen) {
		return (0);
	}
	if (!addr_u) {
		return (-POSIX_EFAULT);
	}

	ulen = *addrlen;
	if (ulen > sizeof(sun)) {
		ulen = sizeof(sun);
	}
	if (!is_user_address((void *)addr_u, ulen) ||
		!user_range_fault_in((void *)addr_u, ulen, 1)) {
		return (-POSIX_EFAULT);
	}

	memset(&sun, 0, sizeof(sun));
	sun.sun_family = AF_UNIX;
	path_len = sizeof(sun.sun_path);
	ret = unix_sock_getsockname(local, sun.sun_path, &path_len);
	if (ret < 0) {
		return (ret);
	}
	if (ulen != 0) {
		if (copyout(&sun, (void *)addr_u, (unsigned long)ulen) != 0) {
			return (-POSIX_EFAULT);
		}
	}
	*addrlen = sizeof(sun);
	return (0);
}

static int
posix_socket_open_unix(int domain, int type, int protocol, int flags,
	int cloexec)
{
	posix_socket_t	*sock;
	unix_sock_t	*local;
	int		fd;

	if (type != SOCK_STREAM && type != SOCK_DGRAM) {
		return (-POSIX_ESOCKTNOSUPPORT);
	}

	local = unix_sock_alloc(domain, type, protocol);
	if (!local) {
		return (-POSIX_ENOMEM);
	}

	sock = posix_socket_alloc(POSIX_SOCKET_UNIX, domain, type, protocol);
	if (!sock) {
		unix_sock_put(local);
		return (-POSIX_ENOMEM);
	}
	sock->u.local = local;

	fd = posix_socket_install(sock,
		(flags & SOCK_NONBLOCK) ? POSIX_O_NONBLOCK : 0, cloexec);
	if (fd < 0) {
		posix_socket_free(sock);
		return (fd);
	}
	return (fd);
}

static int
posix_socket_open_inet(int domain, int type, int protocol, int flags,
	int cloexec)
{
	posix_socket_t	*sock;
	net_endpoint_t	*ep;
	u32		ep_flags;
	int		ep_proto, ep_mode;
	int		fd;

	ep_proto = 0;
	ep_mode = 0;
	if (type == SOCK_STREAM) {
		if (protocol != 0 && protocol != IPPROTO_TCP) {
			return (-POSIX_EPROTONOSUPPORT);
		}
		ep_proto = NET_ENDPOINT_PROTO_TCP;
		ep_mode = NET_ENDPOINT_MODE_STREAM;
		protocol = IPPROTO_TCP;
	} else if (type == SOCK_DGRAM) {
		if (protocol != 0 && protocol != IPPROTO_UDP) {
			return (-POSIX_EPROTONOSUPPORT);
		}
		ep_proto = NET_ENDPOINT_PROTO_UDP;
		ep_mode = NET_ENDPOINT_MODE_DGRAM;
		protocol = IPPROTO_UDP;
	} else {
		return (-POSIX_ESOCKTNOSUPPORT);
	}

	ep_flags = 0;
	if (flags & SOCK_NONBLOCK) {
		ep_flags |= NET_ENDPOINT_FLAG_NONBLOCK;
	}
	ep = net_endpoint_open(ep_proto, ep_mode, ep_flags);
	if (!ep) {
		return (-POSIX_ENOMEM);
	}

	sock = posix_socket_alloc(POSIX_SOCKET_INET, domain, type, protocol);
	if (!sock) {
		net_endpoint_close(ep);
		return (-POSIX_ENOMEM);
	}
	sock->u.inet = ep;

	fd = posix_socket_install(sock,
		(flags & SOCK_NONBLOCK) ? POSIX_O_NONBLOCK : 0, cloexec);
	if (fd < 0) {
		posix_socket_free(sock);
		return (fd);
	}
	return (fd);
}

s64
posix_socket(u64 domain_u, u64 type_u, u64 protocol_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	int	domain, type, protocol;
	int	flags, cloexec;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	domain = (int)domain_u;
	type = (int)type_u;
	protocol = (int)protocol_u;
	flags = type & (SOCK_NONBLOCK | SOCK_CLOEXEC);
	type &= ~(SOCK_NONBLOCK | SOCK_CLOEXEC);
	cloexec = (flags & SOCK_CLOEXEC) ? 1 : 0;

	if (domain == AF_INET) {
		return ((s64)posix_socket_open_inet(domain, type, protocol,
			flags, cloexec));
	}
	if (domain == AF_UNIX || domain == AF_LOCAL || domain == AF_UNSPEC) {
		return ((s64)posix_socket_open_unix(domain, type, protocol,
			flags, cloexec));
	}
	return (-POSIX_EAFNOSUPPORT);
}

s64
posix_bind(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	struct sockaddr_un	sun;
	net_endpoint_addr_t	addr;
	posix_fd_t		fd;
	posix_socket_t		*sock;
	int			error;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	error = posix_fd_pin(process_current(), (int)sockfd_u, &fd);
	if (error != 0) {
		return (error);
	}
	sock = posix_socket_from_vnode(fd.vnode);
	if (sock == NULL) {
		error = -POSIX_EBADF;
	} else if (sock->kind == POSIX_SOCKET_INET) {
		error = posix_sockaddr_in_from_user(addr_u, addrlen_u, &addr);
		if (error == 0) {
			error = posix_net_ret(net_endpoint_bind(sock->u.inet,
			    &addr));
		}
	} else {
		error = posix_sockaddr_un_from_user(addr_u, addrlen_u, &sun);
		if (error == 0) {
			error = sun.sun_path[0] == '\0' ? -POSIX_EINVAL :
			    unix_sock_bind(sock->u.local, sun.sun_path);
		}
	}
	posix_fd_unpin(&fd);
	return (error);
}

s64
posix_connect(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	struct sockaddr_un	sun;
	net_endpoint_addr_t	addr;
	posix_fd_t		fd;
	posix_socket_t		*sock;
	unix_sock_t		*target;
	int			error;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	error = posix_fd_pin(process_current(), (int)sockfd_u, &fd);
	if (error != 0) {
		return (error);
	}
	sock = posix_socket_from_vnode(fd.vnode);
	if (sock == NULL) {
		error = -POSIX_EBADF;
	} else if (sock->kind == POSIX_SOCKET_INET) {
		error = posix_sockaddr_in_from_user(addr_u, addrlen_u, &addr);
		if (error == 0) {
			error = net_endpoint_connect(sock->u.inet, &addr);
			error = error == -API_ERR_RETRY ? -POSIX_EINPROGRESS :
			    posix_net_ret(error);
		}
	} else {
		error = posix_sockaddr_un_from_user(addr_u, addrlen_u, &sun);
		if (error == 0) {
			target = unix_sock_find_by_path(sun.sun_path);
			error = target == NULL ? -POSIX_ECONNREFUSED :
			    unix_sock_connect_stream(sock->u.local, target);
		}
	}
	posix_fd_unpin(&fd);
	return (error);
}

s64
posix_listen(u64 sockfd_u, u64 backlog_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_socket_t	*sock;
	int		ret;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	sock = posix_socket_from_fd((int)sockfd_u, NULL);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	if (sock->kind == POSIX_SOCKET_INET) {
		ret = net_endpoint_listen(sock->u.inet, (int)backlog_u);
		if (ret == 0) {
			sock->listening = 1;
		}
		return (posix_net_ret(ret));
	}
	ret = unix_sock_listen(sock->u.local);
	if (ret == 0) {
		sock->listening = 1;
	}
	return ((s64)ret);
}

static s64
posix_accept_common(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 flags_u)
{
	net_endpoint_addr_t	inet_addr;
	posix_socket_t		*sock;
	posix_socket_t		*child_sock;
	net_endpoint_t		*child_ep;
	unix_sock_t		*child_unix;
	posix_fd_t		*pfd;
	socklen_t		ulen;
	u32			msg_flags;
	int			ret, fd, fd_flags, cloexec;

	pfd = NULL;
	sock = posix_socket_from_fd((int)sockfd_u, &pfd);
	if (!sock || !pfd) {
		return (-POSIX_EBADF);
	}
	if (flags_u & ~(SOCK_NONBLOCK | SOCK_CLOEXEC)) {
		return (-POSIX_EINVAL);
	}
	if (!addr_u) {
		addrlen_u = 0;
	} else if (!addrlen_u) {
		return (-POSIX_EFAULT);
	}
	if (addrlen_u) {
		if (!is_user_address((void *)addrlen_u, sizeof(ulen)) ||
			!user_range_fault_in((void *)addrlen_u, sizeof(ulen),
				1)) {
			return (-POSIX_EFAULT);
		}
		if (copyin((void *)addrlen_u, &ulen, sizeof(ulen)) != 0) {
		return (-POSIX_EFAULT);
	}
	}

	msg_flags = 0;
	if ((pfd->flags & POSIX_O_NONBLOCK) || (flags_u & SOCK_NONBLOCK)) {
		msg_flags |= NET_ENDPOINT_MSG_NONBLOCK;
	}
	fd_flags = (flags_u & SOCK_NONBLOCK) ? POSIX_O_NONBLOCK : 0;
	cloexec = (flags_u & SOCK_CLOEXEC) ? 1 : 0;

	if (sock->kind == POSIX_SOCKET_INET) {
		child_ep = NULL;
		ret = net_endpoint_accept(sock->u.inet, &child_ep,
			addr_u ? &inet_addr : NULL, msg_flags);
		if (ret != 0) {
			return (posix_net_ret(ret));
		}
		child_sock = posix_socket_alloc(POSIX_SOCKET_INET, AF_INET,
			SOCK_STREAM, IPPROTO_TCP);
		if (!child_sock) {
			net_endpoint_close(child_ep);
			return (-POSIX_ENOMEM);
		}
		child_sock->u.inet = child_ep;
		fd = posix_socket_install(child_sock, fd_flags, cloexec);
		if (fd < 0) {
			posix_socket_free(child_sock);
			return ((s64)fd);
		}
		if (addr_u && addrlen_u) {
			ret = posix_sockaddr_in_to_user(&inet_addr, addr_u,
				&ulen);
			if (ret != 0) {
				posix_socket_uninstall(fd);
				return ((s64)ret);
			}
			if (copyout(&ulen, (void *)addrlen_u, sizeof(ulen)) != 0) {
				posix_socket_uninstall(fd);
				return (-POSIX_EFAULT);
			}
		}
		return ((s64)fd);
	}

	child_unix = unix_sock_accept_dequeue(sock->u.local, msg_flags ? 1 : 0);
	if (!child_unix) {
		return (msg_flags ? -POSIX_EAGAIN : -POSIX_EINVAL);
	}
	child_sock = posix_socket_alloc(POSIX_SOCKET_UNIX, AF_UNIX, sock->type,
		sock->protocol);
	if (!child_sock) {
		unix_sock_put(child_unix);
		return (-POSIX_ENOMEM);
	}
	child_sock->u.local = child_unix;
	fd = posix_socket_install(child_sock, fd_flags, cloexec);
	if (fd < 0) {
		posix_socket_free(child_sock);
		return ((s64)fd);
	}
	if (addr_u && addrlen_u) {
		ret = posix_sockaddr_un_to_user(
			child_unix->peer ? child_unix->peer : child_unix,
			addr_u, &ulen);
		if (ret != 0) {
			posix_socket_uninstall(fd);
			return ((s64)ret);
		}
		if (copyout(&ulen, (void *)addrlen_u, sizeof(ulen)) != 0) {
			posix_socket_uninstall(fd);
			return (-POSIX_EFAULT);
		}
	}
	return ((s64)fd);
}

s64
posix_accept(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_accept_common(sockfd_u, addr_u, addrlen_u, 0));
}

s64
posix_accept4(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 flags_u, u64 a5,
	u64 a6, registers_t *regs)
{
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_accept_common(sockfd_u, addr_u, addrlen_u, flags_u));
}

static s64
posix_socket_send_data(posix_socket_t *sock, const void *buf, u32 len,
    int flags, const posix_socket_address_t *destination, int nonblock)
{
	const net_endpoint_addr_t *addr;
	u32 msg_flags;
	int ret;
	u8 empty;

	if (sock == NULL) {
		return (-POSIX_EBADF);
	}
	if ((flags & ~POSIX_MSG_SEND_MASK) != 0) {
		return (-POSIX_EOPNOTSUPP);
	}
	if (len != 0 && buf == NULL) {
		return (-POSIX_EFAULT);
	}
	empty = 0;
	if (buf == NULL) {
		buf = &empty;
	}
	if (sock->shut_wr) {
		return (-POSIX_EPIPE);
	}
	if (sock->type == SOCK_STREAM && destination != NULL) {
		return (-POSIX_EISCONN);
	}
	if (sock->kind == POSIX_SOCKET_UNIX) {
		if (sock->type == SOCK_STREAM) {
			return (unix_sock_stream_write(sock->u.local, buf, len,
			    nonblock || (flags & MSG_DONTWAIT)));
		}
		if (destination != NULL) {
			if (destination->local.sun_path[0] == '\0') {
				return (-POSIX_EDESTADDRREQ);
			}
			return (unix_sock_dgram_sendto(sock->u.local, buf, len,
			    destination->local.sun_path));
		}
		if (sock->u.local->peer == NULL) {
			return (-POSIX_EDESTADDRREQ);
		}
		return (unix_sock_dgram_sendto(sock->u.local, buf, len,
		    sock->u.local->peer->bound_path));
	}
	msg_flags = nonblock || (flags & MSG_DONTWAIT) ?
	    NET_ENDPOINT_MSG_NONBLOCK : 0;
	addr = destination != NULL ? &destination->inet : NULL;
	ret = net_endpoint_send(sock->u.inet, buf, len, addr, msg_flags);
	if (ret == -API_ERR_BAD_VALUE && sock->type == SOCK_DGRAM &&
	    addr == NULL) {
		return (-POSIX_EDESTADDRREQ);
	}
	if (ret < 0) {
		sock->so_error = (int)-posix_net_ret(ret);
	}
	return (posix_net_ret(ret));
}

static s64
posix_socket_recv_data(posix_socket_t *sock, void *buf, u32 len, int flags,
    posix_socket_address_t *source)
{
	u32 msg_flags, out_flags, from_len;
	int ret;

	if (sock == NULL) {
		return (-POSIX_EBADF);
	}
	if ((flags & ~POSIX_MSG_RECV_MASK) != 0) {
		return (-POSIX_EOPNOTSUPP);
	}
	if (len != 0 && buf == NULL) {
		return (-POSIX_EFAULT);
	}
	if (sock->shut_rd) {
		return (0);
	}
	if (sock->kind == POSIX_SOCKET_UNIX) {
		if (sock->type == SOCK_STREAM) {
			return (unix_sock_stream_read(sock->u.local, buf, len,
			    flags & MSG_DONTWAIT));
		}
		from_len = source != NULL ? sizeof(source->local.sun_path) : 0;
		if (source != NULL) {
			memset(source, 0, sizeof(*source));
			source->local.sun_family = AF_UNIX;
		}
		return (unix_sock_dgram_recvfrom(sock->u.local, buf, len,
		    source != NULL ? source->local.sun_path : NULL,
		    source != NULL ? &from_len : NULL, flags & MSG_DONTWAIT));
	}
	msg_flags = flags & MSG_DONTWAIT ? NET_ENDPOINT_MSG_NONBLOCK : 0;
	out_flags = 0;
	ret = net_endpoint_recv(sock->u.inet, buf, len,
	    source != NULL ? &source->inet : NULL, msg_flags, &out_flags);
	if (ret < 0) {
		sock->so_error = (int)-posix_net_ret(ret);
		return (posix_net_ret(ret));
	}
	return (ret);
}

static int
posix_socket_address_copyout(posix_socket_t *sock,
    const posix_socket_address_t *source, u64 address, socklen_t *length)
{
	socklen_t copied;

	if (sock->kind == POSIX_SOCKET_INET) {
		return (posix_sockaddr_in_to_user(&source->inet, address, length));
	}
	if (sock->type == SOCK_STREAM) {
		*length = 0;
		return (0);
	}
	copied = *length < sizeof(source->local) ?
	    *length : sizeof(source->local);
	if (copyout(&source->local, (void *)address, copied) != 0) {
		return (-POSIX_EFAULT);
	}
	*length = sizeof(source->local);
	return (0);
}

static s64
posix_socket_user_io(int fd, void *user, u64 length, int flags,
    u64 address, socklen_t *address_length, int reading)
{
	posix_socket_address_t address_value, *address_ptr;
	io_request_t request;
	posix_fd_t snapshot;
	posix_socket_t *socket;
	void *buffer, *channel;
	s64 result;
	int error;

	if (length > 0x7fffffffU) {
		return (-POSIX_EMSGSIZE);
	}
	(void)io_request_init(&request, reading ? IO_OP_READ : IO_OP_WRITE,
	    NULL, length, 0, -1);
	error = io_request_begin(&request);
	if (error != 0) {
		return (posix_net_ret(error));
	}
	error = posix_fd_pin(process_current(), fd, &snapshot);
	if (error != 0) {
		io_request_end(&request);
		return (error);
	}
	result = -POSIX_EBADF;
	buffer = NULL;
	socket = posix_socket_from_vnode(snapshot.vnode);
	if (socket == NULL) {
		goto out;
	}
	request.closed = &socket->closed;
	if ((snapshot.flags & POSIX_O_NONBLOCK) != 0 ||
	    (flags & MSG_DONTWAIT) != 0) {
		request.flags |= IO_F_NONBLOCK;
	}
	address_ptr = address != 0 && address_length != NULL ?
	    &address_value : NULL;
	memset(&address_value, 0, sizeof(address_value));
	if (!reading && address_ptr != NULL) {
		error = socket->kind == POSIX_SOCKET_INET ?
		    posix_sockaddr_in_from_user(address, *address_length,
		    &address_value.inet) :
		    posix_sockaddr_un_from_user(address, *address_length,
		    &address_value.local);
		if (error != 0) {
			result = error;
			goto out;
		}
	}
	if (length != 0 && (!is_user_address(user, length) ||
	    (reading && !user_range_fault_in(user, length, 1)))) {
		result = -POSIX_EFAULT;
		goto out;
	}
	buffer = kmem_alloc(length != 0 ? length : 1);
	if (buffer == NULL) {
		result = -POSIX_ENOMEM;
		goto out;
	}
	if (!reading && copyin(user, buffer, length) != 0) {
		result = -POSIX_EFAULT;
		goto out;
	}
	channel = socket->kind == POSIX_SOCKET_UNIX ?
	    (reading ? (void *)&socket->u.local->read_wait :
	    (void *)&socket->u.local->write_wait) : (void *)socket->u.inet;
	/* Both the readiness check and sleep consume the same interlock.
	 * Transport callbacks see only trusted, stable kernel buffers. */
	for (;;) {
		event_lock();
		error = io_request_check(&request);
		if (error != 0) {
			event_unlock();
			result = posix_net_ret(error);
			break;
		}
		result = reading ?
		    posix_socket_recv_data(socket, buffer, (u32)length,
		    flags | MSG_DONTWAIT, address_ptr) :
		    posix_socket_send_data(socket, buffer, (u32)length,
		    flags | MSG_DONTWAIT, address_ptr, 1);
		if (result != -POSIX_EAGAIN) {
			event_unlock();
			break;
		}
		error = io_request_sleep(&request, channel, NULL);
		if (error != 0) {
			result = posix_net_ret(error);
			break;
		}
	}
	if (reading && result >= 0) {
		if ((u64)result > length ||
		    copyout(buffer, user, (size_t)result) != 0) {
			result = -POSIX_EFAULT;
		} else if (address_ptr != NULL) {
			error = posix_socket_address_copyout(socket, address_ptr,
			    address, address_length);
			if (error != 0) {
				result = error;
			}
		}
	}
out:
	kmem_free(buffer);
	request.closed = NULL;
	posix_fd_unpin(&snapshot);
	io_request_end(&request);
	return (result);
}

s64
posix_sendto(u64 sockfd_u, u64 buf_u, u64 len_u, u64 flags_u,
    u64 dest_addr_u, u64 addrlen_u, registers_t *regs)
{
	socklen_t length;

	(void)regs;
	if (addrlen_u > 0xffffffffU) {
		return (-POSIX_EINVAL);
	}
	length = (socklen_t)addrlen_u;
	return (posix_socket_user_io((int)sockfd_u, (void *)buf_u, len_u,
	    (int)flags_u, dest_addr_u, &length, 0));
}

s64
posix_recvfrom(u64 sockfd_u, u64 buf_u, u64 len_u, u64 flags_u,
    u64 src_addr_u, u64 addrlen_u, registers_t *regs)
{
	s64 result;
	socklen_t length;

	(void)regs;
	length = 0;
	if (src_addr_u != 0 &&
	    copyin((void *)addrlen_u, &length, sizeof(length)) != 0) {
		return (-POSIX_EFAULT);
	}
	result = posix_socket_user_io((int)sockfd_u, (void *)buf_u, len_u,
	    (int)flags_u, src_addr_u, src_addr_u != 0 ? &length : NULL, 1);
	if (result >= 0 && src_addr_u != 0 &&
	    copyout(&length, (void *)addrlen_u, sizeof(length)) != 0) {
		result = -POSIX_EFAULT;
	}
	return (result);
}

s64
posix_sendmsg(u64 sockfd_u, u64 msg_u, u64 flags_u, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	posix_msghdr_t message;
	struct posix_iovec vector;
	socklen_t length;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if (copyin((void *)msg_u, &message, sizeof(message)) != 0) {
		return (-POSIX_EFAULT);
	}
	if (message.msg_iovlen != 1) {
		return (-POSIX_EINVAL);
	}
	if (copyin(message.msg_iov, &vector, sizeof(vector)) != 0) {
		return (-POSIX_EFAULT);
	}
	length = message.msg_namelen;
	return (posix_socket_user_io((int)sockfd_u, vector.iov_base,
	    vector.iov_len, (int)flags_u, (u64)message.msg_name, &length, 0));
}

s64
posix_recvmsg(u64 sockfd_u, u64 msg_u, u64 flags_u, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	posix_msghdr_t message;
	struct posix_iovec vector;
	s64 result;
	socklen_t length;

	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if (copyin((void *)msg_u, &message, sizeof(message)) != 0) {
		return (-POSIX_EFAULT);
	}
	if (message.msg_iovlen != 1) {
		return (-POSIX_EINVAL);
	}
	if (copyin(message.msg_iov, &vector, sizeof(vector)) != 0) {
		return (-POSIX_EFAULT);
	}
	length = message.msg_namelen;
	result = posix_socket_user_io((int)sockfd_u, vector.iov_base,
	    vector.iov_len, (int)flags_u, (u64)message.msg_name,
	    message.msg_name != NULL ? &length : NULL, 1);
	if (result >= 0) {
		message.msg_namelen = length;
		message.msg_flags = 0;
		if (copyout(&message, (void *)msg_u, sizeof(message)) != 0) {
			result = -POSIX_EFAULT;
		}
	}
	return (result);
}

s64
posix_shutdown(u64 sockfd_u, u64 how_u, u64 a3, u64 a4, u64 a5, u64 a6,
	registers_t *regs)
{
	posix_socket_t	*sock;
	int		how;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	sock = posix_socket_from_fd((int)sockfd_u, NULL);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	how = (int)how_u;
	if (how != SHUT_RD && how != SHUT_WR && how != SHUT_RDWR) {
		return (-POSIX_EINVAL);
	}
	if (sock->kind == POSIX_SOCKET_UNIX) {
		unix_sock_shutdown(sock->u.local, how);
		return (0);
	}
	if (how == SHUT_RD || how == SHUT_RDWR) {
		sock->shut_rd = 1;
	}
	if (how == SHUT_WR || how == SHUT_RDWR) {
		sock->shut_wr = 1;
		if (sock->type == SOCK_STREAM) {
			net_endpoint_close(sock->u.inet);
		}
	}
	return (0);
}

static s64
posix_getname_common(u64 sockfd_u, u64 addr_u, u64 addrlen_u, int peer)
{
	net_endpoint_addr_t	addr;
	posix_socket_t		*sock;
	socklen_t		ulen;
	int			ret;

	sock = posix_socket_from_fd((int)sockfd_u, NULL);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	if (!addr_u || !addrlen_u) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)addrlen_u, sizeof(ulen)) ||
		!user_range_fault_in((void *)addrlen_u, sizeof(ulen), 1)) {
		return (-POSIX_EFAULT);
	}
	if (copyin((void *)addrlen_u, &ulen, sizeof(ulen)) != 0) {
		return (-POSIX_EFAULT);
	}

	if (sock->kind == POSIX_SOCKET_INET) {
		if (peer) {
			ret = net_endpoint_get_peer(sock->u.inet, &addr);
			if (ret != 0) {
				return (posix_net_ret(ret));
			}
		} else {
			net_endpoint_get_local(sock->u.inet, &addr);
		}
		ret = posix_sockaddr_in_to_user(&addr, addr_u, &ulen);
	} else {
		if (peer && !sock->u.local->peer) {
			return (-POSIX_ENOTCONN);
		}
		ret = posix_sockaddr_un_to_user(peer ? sock->u.local->peer
						     : sock->u.local,
			addr_u, &ulen);
	}
	if (ret != 0) {
		return ((s64)ret);
	}
	if (copyout(&ulen, (void *)addrlen_u, sizeof(ulen)) != 0) {
		return (-POSIX_EFAULT);
	}
	return (0);
}

s64
posix_getsockname(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 a4, u64 a5,
	u64 a6, registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_getname_common(sockfd_u, addr_u, addrlen_u, 0));
}

s64
posix_getpeername(u64 sockfd_u, u64 addr_u, u64 addrlen_u, u64 a4, u64 a5,
	u64 a6, registers_t *regs)
{
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	return (posix_getname_common(sockfd_u, addr_u, addrlen_u, 1));
}

s64
posix_socketpair(u64 domain_u, u64 type_u, u64 protocol_u, u64 sv_u, u64 a5,
	u64 a6, registers_t *regs)
{
	posix_socket_t	*a_sock, *b_sock;
	unix_sock_t	*a_unix, *b_unix;
	int		*sv;
	int		domain, type, protocol;
	int		flags, fd_flags, cloexec;
	int		fd_a, fd_b, descriptors[2];

	(void)a5;
	(void)a6;
	(void)regs;

	domain = (int)domain_u;
	type = (int)type_u;
	protocol = (int)protocol_u;
	flags = type & (SOCK_NONBLOCK | SOCK_CLOEXEC);
	type &= ~(SOCK_NONBLOCK | SOCK_CLOEXEC);
	fd_flags = (flags & SOCK_NONBLOCK) ? POSIX_O_NONBLOCK : 0;
	cloexec = (flags & SOCK_CLOEXEC) ? 1 : 0;

	if (domain != AF_UNIX && domain != AF_LOCAL && domain != AF_UNSPEC) {
		return (-POSIX_EAFNOSUPPORT);
	}
	if (type != SOCK_STREAM && type != SOCK_DGRAM) {
		return (-POSIX_ESOCKTNOSUPPORT);
	}

	sv = (int *)sv_u;
	if (!sv || !is_user_address(sv, sizeof(int) * 2) ||
		!user_range_fault_in(sv, sizeof(int) * 2, 1)) {
		return (-POSIX_EFAULT);
	}

	a_unix = unix_sock_alloc(domain, type, protocol);
	b_unix = unix_sock_alloc(domain, type, protocol);
	if (!a_unix || !b_unix) {
		if (a_unix) {
			unix_sock_put(a_unix);
		}
		if (b_unix) {
			unix_sock_put(b_unix);
		}
		return (-POSIX_ENOMEM);
	}
	unix_sock_pair(a_unix, b_unix);

	a_sock = posix_socket_alloc(POSIX_SOCKET_UNIX, domain, type, protocol);
	b_sock = posix_socket_alloc(POSIX_SOCKET_UNIX, domain, type, protocol);
	if (!a_sock || !b_sock) {
		if (a_sock) {
			posix_socket_free(a_sock);
		}
		if (b_sock) {
			posix_socket_free(b_sock);
		}
		unix_sock_put(a_unix);
		unix_sock_put(b_unix);
		return (-POSIX_ENOMEM);
	}
	a_sock->u.local = a_unix;
	b_sock->u.local = b_unix;

	fd_a = posix_socket_install(a_sock, fd_flags, cloexec);
	if (fd_a < 0) {
		posix_socket_free(a_sock);
		posix_socket_free(b_sock);
		return ((s64)fd_a);
	}
	fd_b = posix_socket_install(b_sock, fd_flags, cloexec);
	if (fd_b < 0) {
		posix_socket_uninstall(fd_a);
		posix_socket_free(b_sock);
		return ((s64)fd_b);
	}

	descriptors[0] = fd_a;
	descriptors[1] = fd_b;
	if (copyout(descriptors, sv, sizeof(descriptors)) != 0) {
		posix_socket_uninstall(fd_a);
		posix_socket_uninstall(fd_b);
		return (-POSIX_EFAULT);
	}
	return (0);
}

s64
posix_setsockopt(u64 sockfd_u, u64 level_u, u64 optname_u, u64 optval_u,
	u64 optlen_u, u64 a6, registers_t *regs)
{
	posix_socket_t	*sock;
	int		level, optname, val;

	(void)a6;
	(void)regs;

	sock = posix_socket_from_fd((int)sockfd_u, NULL);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	level = (int)level_u;
	optname = (int)optname_u;
	val = 0;
	if (optlen_u >= sizeof(int)) {
		if (!optval_u ||
			!is_user_address((void *)optval_u, sizeof(int)) ||
			!user_range_fault_in((void *)optval_u, sizeof(int),
				0)) {
			return (-POSIX_EFAULT);
		}
		if (copyin((void *)optval_u, &val, sizeof(val)) != 0) {
			return (-POSIX_EFAULT);
		}
	}

	if (level == SOL_SOCKET) {
		switch (optname) {
		case SO_REUSEADDR:
			sock->reuseaddr = val ? 1 : 0;
			return (0);
		case SO_BROADCAST:
			sock->broadcast = val ? 1 : 0;
			return (0);
		case SO_KEEPALIVE:
			sock->keepalive = val ? 1 : 0;
			return (0);
		case SO_NOSIGPIPE:
			sock->nosigpipe = val ? 1 : 0;
			return (0);
		case SO_SNDBUF:
		case SO_RCVBUF:
		case SO_LINGER:
			return (0);
		default:
			return (-POSIX_ENOPROTOOPT);
		}
	}
	if (level == IPPROTO_TCP && optname == TCP_NODELAY &&
		sock->kind == POSIX_SOCKET_INET && sock->type == SOCK_STREAM) {
		return (0);
	}
	return (-POSIX_ENOPROTOOPT);
}

static int
posix_copy_sockopt_int(u64 optval_u, u64 optlen_u, int val)
{
	socklen_t	len;

	if (!optval_u || !optlen_u) {
		return (-POSIX_EINVAL);
	}
	if (!is_user_address((void *)optlen_u, sizeof(len)) ||
		!user_range_fault_in((void *)optlen_u, sizeof(len), 1)) {
		return (-POSIX_EFAULT);
	}
	if (copyin((void *)optlen_u, &len, sizeof(len)) != 0) {
		return (-POSIX_EFAULT);
	}
	if (len > sizeof(val)) {
		len = sizeof(val);
	}
	if (!is_user_address((void *)optval_u, len) ||
		!user_range_fault_in((void *)optval_u, len, 1)) {
		return (-POSIX_EFAULT);
	}
	if (len != 0) {
		if (copyout(&val, (void *)optval_u, (unsigned long)len) != 0) {
			return (-POSIX_EFAULT);
		}
	}
	len = sizeof(val);
	if (copyout(&len, (void *)optlen_u, sizeof(len)) != 0) {
		return (-POSIX_EFAULT);
	}
	return (0);
}

s64
posix_getsockopt(u64 sockfd_u, u64 level_u, u64 optname_u, u64 optval_u,
	u64 optlen_u, u64 a6, registers_t *regs)
{
	posix_socket_t	*sock;
	int		level, optname, val;

	(void)a6;
	(void)regs;

	sock = posix_socket_from_fd((int)sockfd_u, NULL);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	level = (int)level_u;
	optname = (int)optname_u;

	if (level == SOL_SOCKET) {
		switch (optname) {
		case SO_TYPE:
			val = sock->type;
			break;
		case SO_ERROR:
			val = sock->so_error;
			sock->so_error = 0;
			break;
		case SO_DOMAIN:
			val = sock->domain;
			break;
		case SO_PROTOCOL:
			val = sock->protocol;
			break;
		case SO_ACCEPTCONN:
			val = sock->listening;
			break;
		case SO_REUSEADDR:
			val = sock->reuseaddr;
			break;
		case SO_BROADCAST:
			val = sock->broadcast;
			break;
		case SO_KEEPALIVE:
			val = sock->keepalive;
			break;
		case SO_SNDBUF:
			val = 8192;
			break;
		case SO_RCVBUF:
			val = 8192;
			break;
		default:
			return (-POSIX_ENOPROTOOPT);
		}
		return ((s64)posix_copy_sockopt_int(optval_u, optlen_u, val));
	}
	if (level == IPPROTO_TCP && optname == TCP_NODELAY &&
		sock->kind == POSIX_SOCKET_INET && sock->type == SOCK_STREAM) {
		return ((s64)posix_copy_sockopt_int(optval_u, optlen_u, 0));
	}
	return (-POSIX_ENOPROTOOPT);
}

int
posix_socket_read(vnode_t *vn, void *buf, u32 count, int nonblock)
{
	posix_socket_t	*sock;
	s64		ret;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	ret = posix_socket_recv_data(sock, buf, count,
		nonblock ? MSG_DONTWAIT : 0, NULL);
	return ((int)ret);
}

int
posix_socket_write(vnode_t *vn, const void *buf, u32 count, int nonblock)
{
	posix_socket_t	*sock;
	s64		ret;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return (-POSIX_EBADF);
	}
	ret = posix_socket_send_data(sock, buf, count,
		nonblock ? MSG_DONTWAIT : 0, NULL, nonblock);
	return ((int)ret);
}

s64
posix_socket_request(vnode_t *vnode, io_request_t *request)
{
	posix_socket_t *sock;
	void *channel;
	s64 result;
	int error;

	sock = posix_socket_from_vnode(vnode);
	if (sock == NULL || request == NULL ||
		(request->operation != IO_OP_READ &&
			request->operation != IO_OP_WRITE)) {
		return (-POSIX_EBADF);
	}
	if (request->count > 0x7FFFFFFF || (request->flags & IO_F_OFFSET)) {
		return (-POSIX_ESPIPE);
	}
	request->closed = &sock->closed;
	channel =
		sock->kind == POSIX_SOCKET_UNIX
			? (request->operation == IO_OP_READ
					  ? (void *)&sock->u.local->read_wait
					  : (void *)&sock->u.local->write_wait)
			: (void *)sock->u.inet;
	for (;;) {
		event_lock();
		error = io_request_check(request);
		if (error != 0) {
			event_unlock();
			return (error);
		}
		if (request->operation == IO_OP_READ) {
			result = posix_socket_read(vnode, request->buffer,
				(u32)request->count, 1);
		} else {
			result = posix_socket_write(vnode, request->buffer,
				(u32)request->count, 1);
		}
		if (result != -POSIX_EAGAIN) {
			event_unlock();
			return (result);
		}
		error = io_request_sleep(request, channel, NULL);
		if (error != 0) {
			return (error);
		}
	}
}

void
posix_socket_vnode_closed(vnode_t *vnode)
{
	posix_socket_t *sock;

	sock = posix_socket_from_vnode(vnode);
	if (sock == NULL ||
		__atomic_exchange_n(&sock->closed, 1, __ATOMIC_ACQ_REL)) {
		return;
	}
	io_closed_notify(&sock->closed);
	event_lock();
	sock->shut_rd = sock->shut_wr = 1;
	if (sock->kind == POSIX_SOCKET_UNIX) {
		unix_sock_shutdown(sock->u.local, SHUT_RDWR);
		proc_wakeup(&sock->u.local->read_wait);
		proc_wakeup(&sock->u.local->write_wait);
	} else {
		(void)net_endpoint_close(sock->u.inet);
		proc_wakeup(sock->u.inet);
	}
	event_unlock();
}

void
posix_socket_close(vnode_t *vn)
{
	posix_socket_t	*sock;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return;
	}
	posix_socket_vnode_closed(vn);
	vn->data = NULL;
	posix_socket_free(sock);
}

void
posix_socket_set_nonblock(vnode_t *vn, int nonblock)
{
	posix_socket_t	*sock;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return;
	}
	if (sock->kind == POSIX_SOCKET_INET) {
		net_endpoint_set_nonblock(sock->u.inet, nonblock);
	}
}

short
posix_socket_fd_status(vnode_t *vn)
{
	posix_socket_t	*sock;
	u32		net_error;
	u32		net_state;
	short		status;

	status = 0;
	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return (POSIX_POLLNVAL);
	}
	if (sock->kind == POSIX_SOCKET_INET) {
		if (!sock->u.inet) {
			return (POSIX_POLLNVAL);
		}
		if (sock->so_error != 0) {
			status |= POSIX_POLLERR;
		}
		net_error = 0;
		net_state = NET_ENDPOINT_STATE_CLOSED;
		(void)net_endpoint_get_state(sock->u.inet, &net_state,
			&net_error);
		if (net_error != 0) {
			status |= POSIX_POLLERR;
		}
		if (net_state == NET_ENDPOINT_STATE_PEER_CLOSED) {
			status |= POSIX_POLLRDHUP;
		}
		if (sock->shut_rd)
			status |= POSIX_POLLRDHUP;
		if (net_state == NET_ENDPOINT_STATE_CLOSED) {
			status |= POSIX_POLLHUP | POSIX_POLLRDHUP;
		}
		return (status);
	}
	if (!sock->u.local || sock->u.local->state == UNIX_SOCK_FREE) {
		return (POSIX_POLLNVAL);
	}
	if (sock->u.local->error != 0) {
		status |= POSIX_POLLERR;
	}
	if (sock->u.local->state == UNIX_SOCK_CLOSED) {
		status |= POSIX_POLLHUP;
	}
	if (sock->u.local->type == SOCK_STREAM && sock->u.local->peer &&
		sock->u.local->peer->state == UNIX_SOCK_CLOSED) {
		status |= POSIX_POLLHUP | POSIX_POLLRDHUP;
	}
	if (sock->u.local->type == SOCK_STREAM && sock->u.local->peer &&
		sock->u.local->peer->shut_wr) {
		status |= POSIX_POLLRDHUP;
	}
	if (sock->u.local->type == SOCK_STREAM &&
		sock->u.local->state == UNIX_SOCK_CONNECTED &&
		(!sock->u.local->peer ||
			sock->u.local->peer->state == UNIX_SOCK_FREE)) {
		status |= POSIX_POLLHUP | POSIX_POLLRDHUP;
	}
	if (sock->u.local->shut_rd)
		status |= POSIX_POLLRDHUP;
	return (status);
}

int
posix_socket_fd_readable(vnode_t *vn)
{
	posix_socket_t	*sock;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return (0);
	}
	if (sock->kind == POSIX_SOCKET_INET) {
		if (sock->shut_rd) {
			return (1);
		}
		return (net_endpoint_readable(sock->u.inet));
	}
	if (!sock->u.local || sock->u.local->state == UNIX_SOCK_FREE) {
		return (0);
	}
	if (sock->u.local->state == UNIX_SOCK_LISTENING) {
		return (sock->u.local->accept_count > 0);
	}
	if (sock->u.local->shut_rd ||
		sock->u.local->state == UNIX_SOCK_CLOSED) {
		return (1);
	}
	if (sock->u.local->type == SOCK_DGRAM) {
		return (sock->u.local->msg_count > 0);
	}
	if (sock->u.local->stream_count > 0) {
		return (1);
	}
	if (!sock->u.local->peer ||
		sock->u.local->peer->state == UNIX_SOCK_FREE ||
		sock->u.local->peer->state == UNIX_SOCK_CLOSED ||
		sock->u.local->peer->shut_wr) {
		return (1);
	}
	return (0);
}

int
posix_socket_fd_writable(vnode_t *vn)
{
	posix_socket_t	*sock;
	int		next;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return (0);
	}
	if (sock->kind == POSIX_SOCKET_INET) {
		if (sock->shut_wr) {
			return (0);
		}
		return (net_endpoint_writable(sock->u.inet));
	}
	if (!sock->u.local || sock->u.local->state == UNIX_SOCK_FREE ||
		sock->u.local->shut_wr) {
		return (0);
	}
	if (sock->u.local->type == SOCK_DGRAM) {
		return (sock->u.local->state != UNIX_SOCK_CLOSED);
	}
	if (!sock->u.local->peer ||
		sock->u.local->peer->state == UNIX_SOCK_FREE ||
		sock->u.local->peer->state == UNIX_SOCK_CLOSED) {
		return (0);
	}
	next = (sock->u.local->peer->stream_head + 1) % UNIX_SOCK_BUF_SIZE;
	return (next != sock->u.local->peer->stream_tail);
}

static u32
posix_socket_poll(vnode_t *vn, event_watch_t *waiter)
{
	posix_socket_t	*sock;
	event_source_t	*source;
	u32		 events;

	sock = posix_socket_from_vnode(vn);
	if (!sock) {
		return (EVENT_ERR);
	}
	if (sock->kind == POSIX_SOCKET_UNIX) {
		source = unix_sock_event_source(sock->u.local);
	} else {
		source = net_endpoint_event_source(sock->u.inet);
	}
	if (waiter != NULL && (!source || event_watch_attach(waiter, source))) {
		return (EVENT_INVALID);
	}
	events = (u32)(u16)posix_socket_fd_status(vn);
	if (posix_socket_fd_readable(vn)) {
		events |= EVENT_READ | EVENT_READ_NORMAL;
	}
	if (posix_socket_fd_writable(vn)) {
		events |= EVENT_WRITE | EVENT_WRITE_NORMAL;
	}
	return (events);
}
