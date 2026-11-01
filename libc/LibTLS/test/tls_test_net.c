/* !DEFINES!

$define %func net_read as function with args context, buffer, length
$define %func net_write as function with args context, buffer, length
$define %func net_connect as function with args host, port
$define %func slurp as function with args path, length
$define %func http_get as function with args conn, host, path, out, limit
$define %func one_connection as function with args host, port, path, store, cache, expect_resumed
$define %func tls_test_net as function with args host, port, path, bundle

*/

/* !SPACE!

$space %internal net_read, net_write, net_connect, slurp, http_get
$space %internal one_connection
$space %export tls_test_net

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
 * SUBSTITUTE GOODS OR SERVICES; LOSS, USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */


/*
 * The end to end test: a real TLS 1.3 handshake against a real server over
 * TCP, an HTTPS request, and a second connection that resumes the session
 * the first one produced.
 *
 * Nothing here is faked.  The peer verifies our Finished with its own key
 * schedule, so a match means the transcript, the key schedule, HKDF, the
 * AEAD and the ECDH all agree with an independent implementation, and the
 * server's Finished proves the same in the other direction.  If the
 * certificate chain does not verify against the system roots the
 * handshake is refused, which is the trust store test.
 */

#include "test.h"
#include "testutil.h"

#include <libtls.h>

#include <errno.h>
#include <netdb.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define RESPONSE_MAX	16384
#define CONNECT_TIMEOUT	20

/*
 * The transport is two callbacks over the socket descriptor.  A blocking
 * socket with a receive timeout is used on purpose: the library's
 * TLS_ERR_AGAIN path is exercised by a non-blocking socket in a browser,
 * and here the point is the protocol, not the scheduling.
 */
static int
net_read(void *ctx, void *buf, size_t len)
{
	ssize_t	got;
	int	fd;

	fd = *(int *)ctx;
	got = recv(fd, buf, len, 0);
	if (got < 0) {
		if (errno == EINTR || errno == EAGAIN ||
		    errno == EWOULDBLOCK) {
			return (TLS_ERR_AGAIN);
		}
		printf("  (recv failed: errno %d)\n", errno);
		return (TLS_ERR_IO);
	}
	if (got == 0) {
		return (TLS_ERR_CLOSED);
	}
	return ((int)got);
}

static int
net_write(void *ctx, const void *buf, size_t len)
{
	ssize_t	sent;
	int	fd;

	fd = *(int *)ctx;
	sent = send(fd, buf, len, MSG_NOSIGNAL);
	if (sent < 0) {
		if (errno == EINTR) {
			return (TLS_ERR_AGAIN);
		}
		return (TLS_ERR_IO);
	}
	return ((int)sent);
}

static int
net_connect(const char *host, int port)
{
	struct addrinfo	hints, *res, *ai;
	struct timeval	tv;
	char		service[16];
	int		fd, rc;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	snprintf(service, sizeof(service), "%d", port);
	res = NULL;
	rc = getaddrinfo(host, service, &hints, &res);
	if (rc != 0 || res == NULL) {
		printf("  FAIL cannot resolve %s: %s\n", host,
		    gai_strerror(rc));
		g_failed++;
		return (-1);
	}
	fd = -1;
	for (ai = res; ai != NULL; ai = ai->ai_next) {
		fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
		if (fd < 0) {
			continue;
		}
		tv.tv_sec = CONNECT_TIMEOUT;
		tv.tv_usec = 0;
		(void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv,
		    sizeof(tv));
		(void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv,
		    sizeof(tv));
		if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) {
			break;
		}
		close(fd);
		fd = -1;
	}
	freeaddrinfo(res);
	if (fd < 0) {
		printf("  FAIL cannot connect to %s:%d\n", host, port);
		g_failed++;
	}
	return (fd);
}

static uint8_t *
slurp(const char *path, size_t *len)
{
	FILE		*f;
	uint8_t		*buf;
	long		size;

	f = fopen(path, "rb");
	if (f == NULL) {
		return (NULL);
	}
	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return (NULL);
	}
	size = ftell(f);
	if (size <= 0 || fseek(f, 0, SEEK_SET) != 0) {
		fclose(f);
		return (NULL);
	}
	buf = malloc((size_t)size + 1);
	if (buf == NULL) {
		fclose(f);
		return (NULL);
	}
	if (fread(buf, 1, (size_t)size, f) != (size_t)size) {
		free(buf);
		fclose(f);
		return (NULL);
	}
	fclose(f);
	buf[size] = 0;
	*len = (size_t)size;
	return (buf);
}

/*
 * Offset of the body inside a response, and the length the server said it
 * would be.  Together they turn "the first line looked right" into a real
 * end to end check: a TLS record that is dropped truncates the body, and
 * without comparing against Content-Length that is invisible to a test that
 * only reads the status line.
 */
static size_t
http_body_offset(const char *resp, size_t len)
{
	size_t	i;

	for (i = 0; i + 3 < len; i++) {
		if (resp[i] == '\r' && resp[i + 1] == '\n' &&
		    resp[i + 2] == '\r' && resp[i + 3] == '\n') {
			return (i + 4);
		}
	}
	return (0);
}

static long
http_content_length(const char *resp, size_t len)
{
	const char	*p, *end;
	long		value;

	p = resp;
	end = resp + len;
	while (p + 15 < end) {
		if ((p == resp || p[-1] == '\n') &&
		    strncasecmp(p, "content-length:", 15) == 0) {
			value = 0;
			p += 15;
			while (p < end && (*p == ' ' || *p == '\t')) {
				p++;
			}
			if (p >= end || *p < '0' || *p > '9') {
				return (-1);
			}
			while (p < end && *p >= '0' && *p <= '9') {
				value = value * 10 + (*p - '0');
				p++;
			}
			return (value);
		}
		p++;
	}
	return (-1);
}

/*
 * An HTTP/1.1 request over the connection, read until the server closes.
 * The response is returned in out, with its length, and the caller checks
 * that it looks like HTTP.
 */
static size_t
http_get(tls_conn_t *conn, const char *host, const char *path, char *out,
    size_t limit, size_t *total_out)
{
	char	req[1024];
	size_t	used, n, total;
	int	ret;

	snprintf(req, sizeof(req),
	    "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: otsos-libtls\r\n"
	    "Accept: */*\r\nConnection: close\r\n\r\n", path, host);
	ret = tls_write(conn, req, strlen(req));
	if (ret < 0) {
		printf("  (write stopped: %s)\n", tls_strerror(ret));
		return (0);
	}
	used = 0;
	total = 0;
	for (;;) {
		if (used + 1 >= limit) {
			/*
			 * The response is larger than the caller's buffer.
			 * The rest is drained and discarded, because the
			 * tickets a server sends after the handshake arrive
			 * behind it and have to be processed for resumption
			 * to be tested at all.
			 */
			char	scratch[4096];

			ret = tls_read(conn, scratch, sizeof(scratch));
			if (ret <= 0) {
				printf("  (read ended: %s, %zu bytes "
				    "received)\n", ret == 0 ? "close_notify" :
				    tls_strerror(ret), total);
				break;
			}
			total += (size_t)ret;
			continue;
		}
		ret = tls_read(conn, out + used, limit - used - 1);
		if (ret == TLS_ERR_CLOSED || ret == TLS_ERR_IO || ret == 0) {
			printf("  (read ended: %s, %zu bytes so far)\n",
			    ret == 0 ? "close_notify" : tls_strerror(ret),
			    used);
			break;
		}
		if (ret == TLS_ERR_AGAIN) {
			continue;
		}
		if (ret < 0) {
			printf("  (read stopped: %s)\n", tls_strerror(ret));
			break;
		}
		n = (size_t)ret;
		used += n;
		total += n;
		/*
		 * The whole response is read, not just its headers: the
		 * session tickets a server sends after the handshake arrive
		 * while this loop runs, and stopping early would mean never
		 * seeing them and so never testing resumption.
		 */
	}
	if (total_out != NULL) {
		*total_out = total;
	}
	out[used < limit ? used : limit - 1] = 0;
	return (used < limit ? used : limit - 1);
}

static int
one_connection(const char *host, int port, const char *path,
    tls_trust_store_t *store, tls_session_cache_t *cache, int expect_resumed,
    int offer_alpn, int *negotiated)
{
	static const char	*alpn[] = { "http/1.1" };
	tls_transport_t		io;
	tls_config_t		config;
	tls_conn_t		*conn;
	const tls_x509_cert_t	*peer;
	char			response[RESPONSE_MAX];
	size_t			used, total, off;
	long			clen;
	int			fd, ret, tries;

	memset(&config, 0, sizeof(config));
	config.server_name = host;
	if (offer_alpn) {
		config.alpn = alpn;
		config.alpn_count = 1;
	}
	if (g_test_suites != NULL) {
		config.suites = g_test_suites;
		config.suite_count = g_test_suites_count;
	}
	config.max_version = g_test_max_version;
	config.store = store;
	config.cache = cache;
	config.verify = 1;
	config.now = (int64_t)time(NULL);
	if (g_test_insecure) {
		/*
		 * No trust store is consulted at all.  The chain is still
		 * parsed and the peer still has to prove it holds the key by
		 * signing the handshake, which is everything except the one
		 * question of whether a third party vouches for it.
		 */
		config.store = NULL;
		config.verify = 0;
	}

	fd = net_connect(host, port);
	if (fd < 0) {
		return (1);
	}
	io.read = net_read;
	io.write = net_write;
	io.ctx = &fd;
	conn = tls_conn_new(&config, &io);
	check(conn != NULL, "connection object is created");
	if (conn == NULL) {
		close(fd);
		return (1);
	}
	ret = TLS_ERR_AGAIN;
	tries = 0;
	while (ret == TLS_ERR_AGAIN && tries < 100) {
		ret = tls_handshake(conn);
		tries++;
	}
	if (ret != TLS_OK) {
		printf("  FAIL handshake with %s: %s\n", host,
		    tls_strerror(ret));
		g_failed++;
		tls_conn_free(conn);
		close(fd);
		return (1);
	}
	check(tls_conn_suite(conn) != NULL, "a cipher suite was negotiated");
	printf("  (suite %s, alpn %s, %s)\n",
	    tls_conn_suite(conn) != NULL ? tls_conn_suite(conn)->name : "?",
	    tls_conn_alpn(conn) != NULL ? tls_conn_alpn(conn) : "(none)",
	    tls_conn_resumed(conn) ? "resumed" : "full handshake");
	if (negotiated != NULL) {
		*negotiated = tls_conn_alpn(conn) != NULL;
	}
	/*
	 * A server that does not speak ALPN at all is allowed to answer
	 * without the extension (RFC 7301 leaves that to the client), so
	 * what is checked here is that a negotiated protocol is the one
	 * that was offered, never that one was negotiated.
	 */
	check(tls_conn_alpn(conn) == NULL ||
	    strcmp(tls_conn_alpn(conn), "http/1.1") == 0,
	    "the negotiated protocol, if any, is the one that was offered");
	check(tls_conn_resumed(conn) == expect_resumed,
	    expect_resumed ? "the session was resumed" :
	    "a full handshake ran");
	peer = tls_conn_peer(conn);
	if (expect_resumed) {
		/*
		 * A resumed handshake authenticates with the ticket, so no
		 * certificate is sent: that is the protocol, not a gap.
		 */
		check(peer == NULL,
		    "a resumed handshake carries no certificate");
	} else {
		check(peer != NULL, "the server sent a certificate");
		if (peer != NULL) {
			check(tls_x509_check_host(peer, host) == TLS_OK,
			    "the certificate matches the host name");
			check(tls_x509_valid_at(peer, config.now) == TLS_OK,
			    "the certificate is valid now");
		}
	}
	total = 0;
	used = http_get(conn, host, path, response, sizeof(response), &total);
	check(used > 0 && strncmp(response, "HTTP/1.", 7) == 0,
	    "an HTTP response arrives over the encrypted stream");
	if (used > 0) {
		char	first[128];
		size_t	line;

		line = 0;
		while (line < used && response[line] != '\r' &&
		    response[line] != '\n' && line < sizeof(first) - 1) {
			first[line] = response[line];
			line++;
		}
		first[line] = 0;
		printf("  (%zu bytes, first line: %s)\n", used, first);

		/*
		 * Every byte the server promised has to have arrived.  This
		 * is the check that catches a record layer which drops a
		 * record: the status line is in the first one, so a body
		 * truncated by a bug still starts with HTTP/1.1 200 OK.
		 */
		clen = http_content_length(response, used);
		if (clen >= 0) {
			off = http_body_offset(response, used);
			check(total == off + (size_t)clen,
			    "the whole body arrives");
			printf("  (%zu of %zu body bytes received)\n",
			    total > off ? total - off : 0, (size_t)clen);
		}
	}
	check(tls_close(conn) == TLS_OK || tls_close(conn) == TLS_ERR_AGAIN,
	    "close_notify is sent");
	tls_conn_free(conn);
	close(fd);
	return (0);
}

int
tls_test_net(const char *host, int port, const char *path, const char *bundle)
{
	uint8_t			*pem;
	size_t			pem_len;
	tls_trust_store_t	*store;
	tls_session_cache_t	*cache;
	size_t			cached;
	int			before, negotiated;

	printf("== live handshake with %s:%d\n", host, port);
	before = g_failed;
	pem = slurp(bundle, &pem_len);
	if (pem == NULL) {
		printf("  FAIL cannot read %s\n", bundle);
		g_failed++;
		return (1);
	}
	store = tls_trust_store_new();
	check(store != NULL, "trust store is created");
	if (store == NULL) {
		free(pem);
		return (1);
	}
	check(tls_trust_store_add_pem(store, pem, pem_len) == TLS_OK,
	    "system roots are loaded");
	free(pem);
	cache = tls_session_cache_new(8);
	check(cache != NULL, "session cache is created");

	negotiated = 0;
	one_connection(host, port, path, store, cache, 0, 1, &negotiated);
	cached = tls_session_cache_count(cache);
	/*
	 * A cached session is not always a ticket: a TLS 1.2 server that
	 * does not issue them can still be resumed by session id, and the
	 * entry looks the same from here.
	 */
	printf("  (%zu resumable session(s) cached)\n", cached);
	if (cached == 0) {
		printf("  (the server issued no ticket, resumption not"
		    " tested)\n");
	} else {
		/*
		 * A ticket is bound to the ALPN it was issued under.  When
		 * the server negotiated none, the second connection must
		 * not offer one either, or the cache correctly refuses to
		 * resume: that is the policy working, not a test failure.
		 */
		one_connection(host, port, path, store, cache, 1, negotiated,
		    NULL);
	}
	printf("net: %d checks, %d failed\n", g_checks, g_failed);
	tls_session_cache_free(cache);
	tls_trust_store_free(store);
	return (g_failed - before);
}
