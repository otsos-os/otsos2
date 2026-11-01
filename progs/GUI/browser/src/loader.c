/* !DEFINES!

$define %func loader_begin_connect as function with args browser_loader_t *
$define %func loader_unwatch as procedure with args browser_loader_t *
$define %func loader_wait_pair as function with args browser_loader_t *, int,
	int16_t, int16_t
$define %func loader_wait as function with args browser_loader_t *, int, int16_t
$define %func loader_close_sock as procedure with args browser_loader_t *
$define %func loader_close_dns as procedure with args browser_loader_t *
$define %func loader_drop_response as procedure with args browser_loader_t *
$define %func loader_fail as function with args browser_loader_t *, const char *
$define %func browser_loader_init as procedure with args browser_loader_t *, int
$define %func browser_loader_reset as procedure with args browser_loader_t *
$define %func browser_loader_abort as procedure with args browser_loader_t *
$define %func browser_loader_timeout as function with args const
	browser_loader_t *
$define %func loader_begin_dns as function with args browser_loader_t *
$define %func loader_step_dns as function with args browser_loader_t *
$define %func loader_step_tls as function with args browser_loader_t *
$define %func loader_step_connect as function with args browser_loader_t *
$define %func loader_step_send as function with args browser_loader_t *
$define %func loader_grow as function with args browser_loader_t *, size_t
$define %func loader_follow as function with args browser_loader_t *, const char
	*
$define %func loader_finish as function with args browser_loader_t *
$define %func loader_step_recv as function with args browser_loader_t *
$define %func browser_loader_start as function with args browser_loader_t *,
	const char *
$define %func browser_loader_step as function with args browser_loader_t *

*/

/* !SPACE!

$space %internal loader_begin_connect
$space %internal loader_unwatch
$space %internal loader_wait_pair
$space %internal loader_wait
$space %internal loader_close_sock
$space %internal loader_close_dns
$space %internal loader_drop_response
$space %internal loader_fail
$space %export browser_loader_init
$space %export browser_loader_reset
$space %export browser_loader_abort
$space %export browser_loader_timeout
$space %internal loader_begin_dns
$space %internal loader_step_dns
$space %internal loader_step_tls
$space %internal loader_step_connect
$space %internal loader_step_send
$space %internal loader_grow
$space %internal loader_follow
$space %internal loader_finish
$space %internal loader_step_recv
$space %export browser_loader_start
$space %export browser_loader_step

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#include <browser.h>
#include <errno.h>
#include <libdns.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Initial response buffer; grows geometrically up to BROWSER_MAX_RESPONSE. */
#define LOADER_RESP_INIT 16384
/* Bytes drained per step, so a fast server cannot starve the UI. */
#define LOADER_RECV_ROUNDS 16

/*
 * Forward-declared because resolving an address chains straight into opening
 * the socket: entering CONNECT with no descriptor registered would park the
 * caller in eventWait with nothing able to wake it.
 */
static int
loader_begin_connect(browser_loader_t *ld);

/*
 * Closing a handle does NOT drop its knote - the kernel only detaches on
 * EV_DELETE or kqueue teardown.  Every descriptor must therefore be
 * unregistered before it is closed, or each navigation leaks a knote and the
 * pool runs dry after a few dozen page loads.
 */
static void
loader_unwatch(browser_loader_t *ld)
{
	struct kevent change[2];
	int n;

	if (ld->wait_fd < 0 || ld->kq < 0) {
		ld->wait_fd = -1;
		ld->wait_filter = 0;
		ld->wait_filter2 = 0;
		return;
	}

	/*
	 * Both filters are removed in one call.  A TLS handshake arms read and
	 * write together, and a knote left behind survives the close of its
	 * descriptor, so a state that forgot one would leak it per navigation.
	 */
	n = 0;
	memset(change, 0, sizeof(change));
	if (ld->wait_filter != 0) {
		change[n].ident = (uint64_t)ld->wait_fd;
		change[n].filter = ld->wait_filter;
		change[n].flags = EV_DELETE;
		n++;
	}
	if (ld->wait_filter2 != 0) {
		change[n].ident = (uint64_t)ld->wait_fd;
		change[n].filter = ld->wait_filter2;
		change[n].flags = EV_DELETE;
		n++;
	}
	/* Not-found is fine: the caller may be tearing down after a failure. */
	if (n > 0) {
		(void)eventWait(ld->kq, change, n, NULL, 0, 0);
	}

	ld->wait_fd = -1;
	ld->wait_filter = 0;
	ld->wait_filter2 = 0;
}

/*
 * Points the kqueue at exactly one (fd, filter) pair.  Only one is ever armed:
 * leaving EVFILT_WRITE registered on an established socket would report ready
 * on every pass and spin the event loop while the body is still arriving.
 */
static int
loader_wait_pair(browser_loader_t *ld, int fd, int16_t filter, int16_t filter2)
{
	struct kevent change[2];
	int n;

	if (ld->wait_fd == fd && ld->wait_filter == filter &&
	    ld->wait_filter2 == filter2) {
		return (0);
	}
	loader_unwatch(ld);
	if (fd < 0 || ld->kq < 0) {
		return (0);
	}

	n = 0;
	memset(change, 0, sizeof(change));
	if (filter != 0) {
		change[n].ident = (uint64_t)fd;
		change[n].filter = filter;
		change[n].flags = EV_ADD | EV_CLEAR;
		n++;
	}
	if (filter2 != 0) {
		change[n].ident = (uint64_t)fd;
		change[n].filter = filter2;
		change[n].flags = EV_ADD | EV_CLEAR;
		n++;
	}
	if (n == 0) {
		return (0);
	}
	if (eventWait(ld->kq, change, n, NULL, 0, 0) < 0) {
		return (-1);
	}
	ld->wait_fd = fd;
	ld->wait_filter = filter;
	ld->wait_filter2 = filter2;
	return (0);
}

static int
loader_wait(browser_loader_t *ld, int fd, int16_t filter)
{
	return (loader_wait_pair(ld, fd, filter, 0));
}

static void
loader_close_sock(browser_loader_t *ld)
{
	/*
	 * The TLS session goes first and while the socket is still open: its
	 * close sends the close_notify record, and a peer that never receives
	 * one is entitled to log the connection as truncated.
	 */
	browser_tls_close(ld);
	if (ld->sock < 0) {
		return;
	}
	if (ld->wait_fd == ld->sock) {
		loader_unwatch(ld);
	}
	dataClose(ld->sock);
	ld->sock = -1;
}

static void
loader_close_dns(browser_loader_t *ld)
{
	int socket;

	if (ld->dns == NULL) {
		return;
	}
	socket = dns_resolver_fd(ld->dns);
	if (ld->wait_fd == socket) {
		loader_unwatch(ld);
	}
	dns_resolver_free(ld->dns);
	ld->dns = NULL;
}

static void
loader_drop_response(browser_loader_t *ld)
{
	free(ld->response);
	ld->response = NULL;
	ld->response_len = 0;
	ld->response_cap = 0;
	ld->response_headers = ld->response_sized = 0;
	ld->response_body = ld->response_expected = 0;
}

/*
 * Terminal failure.  Every descriptor is dropped and unregistered here, so no
 * path out of the state machine can leave a socket open or a knote armed.
 */
static int
loader_fail(browser_loader_t *ld, const char *msg)
{
	loader_close_dns(ld);
	loader_close_sock(ld);
	loader_unwatch(ld);
	snprintf(ld->error, sizeof(ld->error), "%s", msg);
	ld->state = BROWSER_LOAD_ERROR;
	return (-1);
}

void
browser_loader_init(browser_loader_t *ld, int kq)
{
	if (ld == NULL) {
		return;
	}
	memset(ld, 0, sizeof(*ld));
	ld->sock = -1;
	ld->wait_fd = -1;
	ld->kq = kq;
	ld->state = BROWSER_LOAD_IDLE;
}

void
browser_loader_reset(browser_loader_t *ld)
{
	if (ld == NULL) {
		return;
	}
	loader_close_dns(ld);
	loader_close_sock(ld);
	loader_unwatch(ld);
	loader_drop_response(ld);
	ld->request_len = 0;
	ld->request_sent = 0;
	ld->redirects = 0;
	ld->ip = 0;
	ld->is_https = 0;
	ld->insecure = 0;
	ld->error[0] = '\0';
	ld->state = BROWSER_LOAD_IDLE;
}

void
browser_loader_abort(browser_loader_t *ld)
{
	if (ld == NULL || ld->state == BROWSER_LOAD_IDLE) {
		return;
	}
	browser_loader_reset(ld);
	snprintf(ld->error, sizeof(ld->error), "Stopped");
}

/*
 * How long the caller may block in eventWait.  Bounded by whichever deadline is
 * live, because a peer that simply goes quiet produces no event at all - the
 * expiry is noticed by the next step, not by the kqueue.
 */
int
browser_loader_timeout(const browser_loader_t *ld)
{
	uint64_t now, target;

	if (ld == NULL) {
		return (-1);
	}
	switch (ld->state) {
	case BROWSER_LOAD_DNS:
		target = dns_resolver_deadline(ld->dns);
		break;
	case BROWSER_LOAD_CONNECT:
	case BROWSER_LOAD_TLS:
	case BROWSER_LOAD_SEND:
	case BROWSER_LOAD_RECV:
		target = ld->deadline;
		break;
	default:
		return (-1);
	}

	now = browser_now_ms();
	if (target <= now) {
		return (0);
	}
	if (target - now > 1000u) {
		/* Capped so a stalled load is still stepped about once a sec. */
		return (1000);
	}
	return ((int)(target - now));
}

static int
loader_begin_dns(browser_loader_t *ld)
{
	int ret, socket;

	loader_close_dns(ld);
	ret = dns_resolver_start(ld->host, BROWSER_DNS_TIMEOUT_MS,
	    browser_now_ms(), &ld->dns, &ld->ip);
	if (ret == DNS_OK) {
		return (loader_begin_connect(ld));
	}
	if (ret != DNS_PENDING) {
		return (loader_fail(ld, "DNS lookup failed"));
	}
	ld->state = BROWSER_LOAD_DNS;
	socket = dns_resolver_fd(ld->dns);
	if (loader_wait(ld, socket, EVFILT_READ) != 0) {
		return (loader_fail(ld, "DNS: cannot watch socket"));
	}
	return (0);
}

static int
loader_step_dns(browser_loader_t *ld)
{
	uint32_t ip;
	int ret;

	ret = dns_resolver_step(ld->dns, browser_now_ms(), &ip);
	if (ret == DNS_PENDING) {
		return (0);
	}
	if (ret != DNS_OK) {
		return (loader_fail(ld, "DNS lookup failed"));
	}
	ld->ip = ip;
	loader_close_dns(ld);
	return (loader_begin_connect(ld));
}

static int
loader_begin_connect(browser_loader_t *ld)
{
	struct api_net_addr addr;
	int ret;

	loader_close_sock(ld);
	ld->sock = netOpen(API_NET_PROTO_TCP, API_NET_MODE_STREAM,
			   API_NET_OPEN_NONBLOCK);
	if (ld->sock < 0) {
		return (loader_fail(ld, "cannot open TCP socket"));
	}

	memset(&addr, 0, sizeof(addr));
	addr.family = API_NET_ADDR_IP4;
	addr.port = (uint32_t)ld->port;
	addr.ip = ld->ip;

	ld->deadline = browser_now_ms() + BROWSER_CONNECT_TIMEOUT_MS;
	ld->request_sent = 0;

	ret = netConnect(ld->sock, &addr);
	if (ret != 0 && errno != EAGAIN) {
		return (loader_fail(ld, "connect failed"));
	}

	/*
	 * Either the handshake finished inline (loopback) or the SYN is out.
	 * Both are reported as writability by the kernel, so the same wait
	 * covers them; the CONNECT step reads the real state.
	 */
	ld->state = (ret == 0)
			? (ld->is_https ? BROWSER_LOAD_TLS : BROWSER_LOAD_SEND)
			: BROWSER_LOAD_CONNECT;
	if (loader_wait(ld, ld->sock, EVFILT_WRITE) != 0) {
		return (loader_fail(ld, "cannot watch socket"));
	}
	return (0);
}

/*
 * The TLS handshake, driven one step at a time.  Both directions are watched
 * because the client writes and reads inside the same state, and a handshake
 * that only waited for readability would stall once the flight no longer fits
 * the send window.
 */
static int
loader_step_tls(browser_loader_t *ld)
{
	int ret;

	if (ld->tls == NULL) {
		if (browser_tls_open(ld) != 0) {
			return (loader_fail(
			    ld, "TLS: no certificate store; run dcerts --tls"));
		}
		ld->deadline = browser_now_ms() + BROWSER_CONNECT_TIMEOUT_MS;
	}

	ret = browser_tls_handshake(ld);
	if (ret == TLS_OK) {
		browser_tls_note_suite(ld);
		ld->state = BROWSER_LOAD_SEND;
		ld->deadline = browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
		if (loader_wait(ld, ld->sock, EVFILT_WRITE) != 0) {
			return (loader_fail(ld, "cannot watch socket"));
		}
		return (0);
	}
	if (ret != TLS_ERR_AGAIN) {
		return (loader_fail(ld, browser_tls_error(ld, ret)));
	}
	if (browser_now_ms() >= ld->deadline) {
		return (loader_fail(ld, "TLS handshake timed out"));
	}
	if (loader_wait_pair(ld, ld->sock, EVFILT_READ, EVFILT_WRITE) != 0) {
		return (loader_fail(ld, "cannot watch socket"));
	}
	return (0);
}

static int
loader_step_connect(browser_loader_t *ld)
{
	struct api_net_state st;

	/*
	 * API_NET_CTL_GET_STATE is the readiness check.  A zero-length send
	 * cannot serve here - the kernel short-circuits len == 0 before it
	 * looks at the connection - and a real send returns EPIPE both while
	 * the handshake is outstanding and after a refusal, so the two are
	 * indistinguishable from send alone.
	 */
	memset(&st, 0, sizeof(st));
	if (netCtl(ld->sock, API_NET_CTL_GET_STATE, &st) != 0) {
		return (loader_fail(ld, "cannot read socket state"));
	}

	if (st.error != 0) {
		return (loader_fail(ld, "connection refused"));
	}

	if (st.state == API_NET_STATE_CONNECTED ||
	    st.state == API_NET_STATE_PEER_CLOSED) {
		ld->state = ld->is_https ? BROWSER_LOAD_TLS : BROWSER_LOAD_SEND;
		ld->deadline = browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
		return (0);
	}

	if (st.state != API_NET_STATE_CONNECTING) {
		/* CLOSED with no latched error: the peer sent a bare RST. */
		return (loader_fail(ld, "connection failed"));
	}

	if (browser_now_ms() >= ld->deadline) {
		return (loader_fail(ld, "connection timed out"));
	}
	return (0);
}

static int
loader_step_send(browser_loader_t *ld)
{
	struct api_net_msg msg;
	ssize_t n;
	size_t done;
	int ret;

	if (ld->is_https) {
		while (ld->request_sent < ld->request_len) {
			ret = browser_tls_send(
			    ld, ld->request + ld->request_sent,
			    ld->request_len - ld->request_sent, &done);
			if (ret == TLS_ERR_AGAIN || ret == 0) {
				if (browser_now_ms() >= ld->deadline) {
					return (
					    loader_fail(ld, "send timed out"));
				}
				return (
				    loader_wait_pair(ld, ld->sock, EVFILT_READ,
						     EVFILT_WRITE) == 0
					? 0
					: loader_fail(ld,
						      "cannot watch socket"));
			}
			if (ret < 0) {
				return (loader_fail(
				    ld, browser_tls_error(ld, ret)));
			}
			ld->request_sent += done;
			ld->deadline =
			    browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
		}
		ld->state = BROWSER_LOAD_RECV;
		ld->deadline = browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
		if (loader_wait(ld, ld->sock, EVFILT_READ) != 0) {
			return (loader_fail(ld, "cannot watch socket"));
		}
		return (0);
	}

	while (ld->request_sent < ld->request_len) {
		memset(&msg, 0, sizeof(msg));
		msg.data = ld->request + ld->request_sent;
		msg.length = (uint32_t)(ld->request_len - ld->request_sent);
		n = netSend(ld->sock, &msg);
		if (n < 0) {
			if (errno != EAGAIN) {
				return (loader_fail(ld, "send failed"));
			}
			if (browser_now_ms() >= ld->deadline) {
				return (loader_fail(ld, "send timed out"));
			}
			return (loader_wait(ld, ld->sock, EVFILT_WRITE) == 0
				    ? 0
				    : loader_fail(ld, "cannot watch socket"));
		}
		if (n == 0) {
			/* No progress, no error: wait rather than spin. */
			return (loader_wait(ld, ld->sock, EVFILT_WRITE) == 0
				    ? 0
				    : loader_fail(ld, "cannot watch socket"));
		}
		/*
		 * A short write is expected: the stack sends one segment per
		 * ACK, so a request can take several passes to drain.
		 */
		ld->request_sent += (size_t)n;
		ld->deadline = browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
	}

	ld->state = BROWSER_LOAD_RECV;
	ld->deadline = browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
	if (loader_wait(ld, ld->sock, EVFILT_READ) != 0) {
		return (loader_fail(ld, "cannot watch socket"));
	}
	return (0);
}

/* Ensures room for `need` more bytes plus the trailing NUL. */
static int
loader_grow(browser_loader_t *ld, size_t need)
{
	size_t cap;
	char *buf;

	if (ld->response_len + need + 1 <= ld->response_cap) {
		return (0);
	}
	if (ld->response_len + need > BROWSER_MAX_RESPONSE) {
		return (-1);
	}

	cap = (ld->response_cap != 0) ? ld->response_cap : LOADER_RESP_INIT;
	while (cap < ld->response_len + need + 1) {
		cap *= 2;
		if (cap > BROWSER_MAX_RESPONSE + 1) {
			cap = BROWSER_MAX_RESPONSE + 1;
			break;
		}
	}
	if (cap < ld->response_len + need + 1) {
		return (-1);
	}

	buf = (char *)realloc(ld->response, cap);
	if (buf == NULL) {
		return (-1);
	}
	ld->response = buf;
	ld->response_cap = cap;
	return (0);
}

/*
 * Re-points the loader at a redirect target and restarts from DNS.  The
 * response is dropped first: keeping it would prepend the 302's own body to
 * the real page.
 */
static int
loader_follow(browser_loader_t *ld, const char *location)
{
	char next[1024];

	if (ld->redirects >= BROWSER_MAX_REDIRECTS) {
		return (loader_fail(ld, "too many redirects"));
	}
	browser_url_resolve(ld->url, location, next, sizeof(next));
	if (next[0] == '\0') {
		return (loader_fail(ld, "bad redirect target"));
	}

	ld->redirects++;
	return (browser_loader_start(ld, next));
}

static int
loader_finish(browser_loader_t *ld)
{
	char location[1024];
	const char *decode_error;
	int status;

	loader_close_sock(ld);
	loader_unwatch(ld);

	if (ld->response == NULL || ld->response_len == 0) {
		return (loader_fail(ld, "empty response"));
	}
	ld->response[ld->response_len] = '\0';
	if (ld->response_sized &&
	    ld->response_len - ld->response_body < ld->response_expected) {
		return (loader_fail(ld, "incomplete HTTP response"));
	}

	status = browser_http_status(ld->response, ld->response_len);
	if (status == 301 || status == 302 || status == 303 || status == 307 ||
	    status == 308) {
		if (browser_http_location(ld->response, ld->response_len,
					  location, sizeof(location)) == 0) {
			return (loader_follow(ld, location));
		}
		/* Redirect with no usable Location: show what the server sent. */
	}

	decode_error = browser_http_decode(ld);
	if (decode_error != NULL)
		return (loader_fail(ld, decode_error));
	ld->state = BROWSER_LOAD_DONE;
	return (0);
}

/* Finish sized responses as soon as the body arrives, even on keep-alive. */
static int
loader_response_complete(browser_loader_t *ld)
{
	char length[32], transfer[64];
	const char *p;
	size_t expected;

	if (!ld->response_headers) {
		ld->response_body =
		    browser_http_body_offset(ld->response, ld->response_len);
		if (ld->response_body == 0)
			return (0);
		ld->response_headers = 1;
		if (browser_http_header(ld->response, ld->response_len,
					"Transfer-Encoding:", transfer,
					sizeof(transfer)) == 0 &&
		    strcasecmp(transfer, "identity") != 0)
			return (0);
		if (browser_http_header(ld->response, ld->response_len,
					"Content-Length:", length,
					sizeof(length)) != 0)
			return (0);
		expected = 0;
		for (p = length; *p >= '0' && *p <= '9'; p++) {
			if (expected > BROWSER_MAX_RESPONSE / 10)
				return (-1);
			expected = expected * 10 + (size_t)(*p - '0');
			if (expected > BROWSER_MAX_RESPONSE)
				return (-1);
		}
		while (*p == ' ' || *p == '\t')
			p++;
		if (p == length || *p != '\0')
			return (-1);
		ld->response_sized = 1;
		ld->response_expected = expected;
	}
	if (ld->response_sized &&
	    ld->response_len - ld->response_body >= ld->response_expected) {
		ld->response_len = ld->response_body + ld->response_expected;
		return (1);
	}
	return (0);
}

static int
loader_step_recv(browser_loader_t *ld)
{
	struct api_net_msg msg;
	ssize_t n;
	int rounds;
	int complete;

	for (rounds = 0; rounds < LOADER_RECV_ROUNDS; rounds++) {
		if (loader_grow(ld, BROWSER_CHUNK_SIZE) != 0) {
			return (loader_fail(ld, "page too large"));
		}
		if (ld->is_https) {
			n = browser_tls_recv(ld,
					     ld->response + ld->response_len,
					     BROWSER_CHUNK_SIZE);
			if (n == TLS_ERR_AGAIN) {
				if (browser_now_ms() >= ld->deadline) {
					if (ld->response_len != 0) {
						return (loader_finish(ld));
					}
					return (loader_fail(
					    ld, "receive timed out"));
				}
				return (0);
			}
			if (n == TLS_ERR_CLOSED || n == TLS_ERR_IO || n == 0) {
				/* close_notify, or a peer that just hung up:
				 * either way what arrived is the body. */
				return (loader_finish(ld));
			}
			if (n < 0) {
				if (ld->response_len != 0) {
					return (loader_finish(ld));
				}
				return (loader_fail(
				    ld, browser_tls_error(ld, (int)n)));
			}
			ld->response_len += (size_t)n;
			complete = loader_response_complete(ld);
			if (complete > 0)
				return (loader_finish(ld));
			if (complete < 0)
				return (
				    loader_fail(ld, "bad HTTP body length"));
			ld->deadline =
			    browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
			continue;
		}
		memset(&msg, 0, sizeof(msg));
		msg.data = ld->response + ld->response_len;
		msg.length = BROWSER_CHUNK_SIZE;
		n = netRecv(ld->sock, &msg);
		if (n < 0) {
			if (errno != EAGAIN) {
				/*
				 * A reset after a complete-looking body is
				 * common on HTTP/1.0 closes; keep what arrived
				 * instead of discarding the page.
				 */
				if (ld->response_len != 0) {
					return (loader_finish(ld));
				}
				return (loader_fail(ld, "receive failed"));
			}
			if (browser_now_ms() >= ld->deadline) {
				if (ld->response_len != 0) {
					return (loader_finish(ld));
				}
				return (loader_fail(ld, "receive timed out"));
			}
			return (0);
		}
		if (n == 0) {
			/* Orderly close: with HTTP/1.0 that ends the body. */
			return (loader_finish(ld));
		}
		ld->response_len += (size_t)n;
		complete = loader_response_complete(ld);
		if (complete > 0)
			return (loader_finish(ld));
		if (complete < 0)
			return (loader_fail(ld, "bad HTTP body length"));
		ld->deadline = browser_now_ms() + BROWSER_RECV_TIMEOUT_MS;
	}
	return (0);
}

int
browser_loader_start(browser_loader_t *ld, const char *url)
{
	char normalized[1024];
	int is_https, len;

	if (ld == NULL || url == NULL || url[0] == '\0') {
		return (-1);
	}

	loader_close_dns(ld);
	loader_close_sock(ld);
	loader_unwatch(ld);
	loader_drop_response(ld);
	ld->request_sent = 0;
	ld->error[0] = '\0';
	ld->ip = 0;

	browser_url_normalize(url, normalized, sizeof(normalized));
	if (normalized[0] == '\0') {
		return (loader_fail(ld, "empty URL"));
	}
	snprintf(ld->url, sizeof(ld->url), "%s", normalized);

	if (browser_url_parse(ld->url, ld->host, sizeof(ld->host), &ld->port,
			      ld->path, sizeof(ld->path), &is_https) != 0) {
		return (loader_fail(ld, "malformed URL"));
	}

	/*
	 * The URL decides whether the request is written straight to the
	 * socket or into a TLS session over it.  Everything else about the
	 * load is identical, which is why the scheme is one flag here rather
	 * than a second state machine.
	 */
	ld->is_https = is_https;

	len = browser_http_request(ld->request, sizeof(ld->request), ld->host,
				   ld->port, ld->path);
	if (len < 0) {
		return (loader_fail(ld, "request too long"));
	}
	ld->request_len = (size_t)len;

	return (loader_begin_dns(ld));
}

int
browser_loader_step(browser_loader_t *ld)
{
	if (ld == NULL) {
		return (-1);
	}

	switch (ld->state) {
	case BROWSER_LOAD_DNS:
		return (loader_step_dns(ld));
	case BROWSER_LOAD_CONNECT:
		return (loader_step_connect(ld));
	case BROWSER_LOAD_TLS:
		return (loader_step_tls(ld));
	case BROWSER_LOAD_SEND:
		return (loader_step_send(ld));
	case BROWSER_LOAD_RECV:
		return (loader_step_recv(ld));
	case BROWSER_LOAD_IDLE:
	case BROWSER_LOAD_DONE:
	case BROWSER_LOAD_ERROR:
	default:
		return (0);
	}
}
