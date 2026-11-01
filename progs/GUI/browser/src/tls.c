/* !DEFINES!

$define %type browser_tls as TLS for the browser's loader, over the native net API
$define %func browser_tls_trust_load as function with args void
$define %func browser_tls_trust_roots as function with args void
$define %func browser_tls_trust_path as function with args void
$define %func browser_tls_open as function with args browser_loader_t *
$define %func browser_tls_handshake as function with args browser_loader_t *
$define %func browser_tls_send as function with args browser_loader_t *, buffer, length, bytes sent
$define %func browser_tls_recv as function with args browser_loader_t *, buffer, length
$define %func browser_tls_close as procedure with args browser_loader_t *
$define %func browser_tls_error as function with args browser_loader_t *, error
$define %func browser_tls_note_suite as procedure with args browser_loader_t *
$define %func browser_tls_suite as function with args browser_loader_t *

*/

/* !SPACE!

$space %internal tls_wall_seconds, tls_read_cb, tls_write_cb
$space %internal tls_read_file, tls_write_file
$space %internal tls_is_dir, tls_mkdir_one, tls_mkdir_p
$space %export browser_tls_trust_load, browser_tls_trust_roots
$space %export browser_tls_trust_path
$space %export browser_tls_open, browser_tls_handshake
$space %export browser_tls_send, browser_tls_recv, browser_tls_close
$space %export browser_tls_note_suite, browser_tls_suite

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

/*
 * TLS for the browser.
 *
 * LibTLS owns the protocol; what it needs from the program is a transport and
 * a trust store, and this file is both.  The transport is the loader's socket
 * read and written through the native net API, reporting TLS_ERR_AGAIN
 * whenever the socket would block, so a handshake is advanced by the same
 * event loop that pumps the page.
 *
 * The trust store is a file, read once and kept for the life of the process.
 * It is deliberately not shipped with the system: dcerts --tls fetches and
 * validates it before writing BROWSER_CERT_FILE, and
 * from then on every https connection is verified against it.  That first
 * download is the one thing here that cannot be verified, because it is what
 * verification is built from; the browser says so when it runs.
 *
 * What is verified, and what that means: the chain must end in a root in the
 * file, every signature along it must check out, the leaf must be inside its
 * validity window, and its subjectAltName must match the host.  A certificate
 * that fails any of those fails the connection, with the reason shown in the
 * status bar.
 */

#include <browser.h>
#include <errno.h>
#include <libtls.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TLS_ALPN_HTTP11		"http/1.1"
/* Resume up to this many hosts; a page rarely talks to more than a few. */
#define TLS_SESSION_CACHE_ENTRIES 8
/* A trust store larger than this is refused rather than read. */
#define TLS_CA_FILE_MAX		(4u * 1024u * 1024u)

static tls_trust_store_t	*g_trust;
static tls_session_cache_t	*g_cache;
static int			g_trust_state;	/* 0 unknown, 1 loaded, -1 absent */
static int			g_trust_roots;

/*
 * Wall clock seconds, which is the unit a certificate's validity window is
 * expressed in.  browser_now_ms() is deliberately uptime - it drives
 * deadlines, and a clock that a user or an NTP client can move must not be
 * able to freeze or expire a timeout - so it cannot be used here: against a
 * real certificate, uptime as "now" is 1970, and every chain would be
 * rejected as not yet valid.
 *
 * With no clock at all the epoch is returned and verification fails closed,
 * which is the right direction for a certificate test to fail in.
 */
static int64_t
tls_wall_seconds(void)
{
	struct api_timeinfo	ti;

	memset(&ti, 0, sizeof(ti));
	if (sysTimeInfo(&ti) != 0) {
		return (0);
	}
	return ((int64_t)ti.wall_sec);
}

/*
 * The transport.  netRecv/netSend take a message descriptor rather than a
 * plain buffer; everything else about these two is the mapping between the
 * socket's errno and the TLS layer's own "nothing right now".
 */
static int
tls_read_cb(void *ctx, void *buf, size_t len)
{
	browser_loader_t	*ld;
	struct api_net_msg	msg;
	ssize_t			n;

	ld = (browser_loader_t *)ctx;
	if (ld == NULL || ld->sock < 0 || len == 0) {
		return (ld == NULL || ld->sock < 0 ? TLS_ERR_IO :
		    TLS_ERR_AGAIN);
	}
	if (len > 0xffffffffu) {
		len = 0xffffffffu;
	}
	memset(&msg, 0, sizeof(msg));
	msg.data = buf;
	msg.length = (uint32_t)len;
	n = netRecv(ld->sock, &msg);
	if (n < 0) {
		return (errno == EAGAIN ? TLS_ERR_AGAIN : TLS_ERR_IO);
	}
	if (n == 0) {
		/*
		 * An orderly close.  Reported as a closed transport rather
		 * than as end of file so the handshake fails with a message
		 * about the peer rather than about a short read.
		 */
		return (TLS_ERR_CLOSED);
	}
	return ((int)n);
}

static int
tls_write_cb(void *ctx, const void *buf, size_t len)
{
	browser_loader_t	*ld;
	struct api_net_msg	msg;
	ssize_t			n;

	ld = (browser_loader_t *)ctx;
	if (ld == NULL || ld->sock < 0) {
		return (TLS_ERR_IO);
	}
	if (len > 0xffffffffu) {
		len = 0xffffffffu;
	}
	memset(&msg, 0, sizeof(msg));
	msg.data = (void *)buf;
	msg.length = (uint32_t)len;
	n = netSend(ld->sock, &msg);
	if (n < 0) {
		return (errno == EAGAIN ? TLS_ERR_AGAIN : TLS_ERR_IO);
	}
	if (n == 0) {
		/* No progress and no error: the window is full, come back. */
		return (TLS_ERR_AGAIN);
	}
	return ((int)n);
}

const char *
browser_tls_trust_path(void)
{
	return (BROWSER_CERT_FILE);
}

int
browser_tls_trust_roots(void)
{
	return (g_trust_roots);
}

/*
 * Reads a whole file.  Returns the length and a malloc'd buffer, or -1 with
 * the reason in err.
 */
static int
tls_read_file(const char *path, char **out, size_t *out_len,
    char *err, size_t err_len)
{
	struct api_fs_stat	st;
	char			*buf;
	size_t			len;
	int			handle, ret;

	*out = NULL;
	*out_len = 0;
	memset(&st, 0, sizeof(st));
	if (fsStat(path, &st, 0) != 0) {
		snprintf(err, err_len, "%s: not found", path);
		return (-1);
	}
	if (st.type != API_FS_TYPE_REG || st.size <= 0) {
		snprintf(err, err_len, "%s: not a file", path);
		return (-1);
	}
	if ((uint64_t)st.size > TLS_CA_FILE_MAX) {
		snprintf(err, err_len, "%s: too large", path);
		return (-1);
	}
	len = (size_t)st.size;
	buf = malloc(len + 1);
	if (buf == NULL) {
		snprintf(err, err_len, "out of memory");
		return (-1);
	}
	handle = dataOpen(path, API_OPEN_READ);
	if (handle < 0) {
		free(buf);
		snprintf(err, err_len, "%s: cannot open", path);
		return (-1);
	}
	ret = dataReadFull(handle, buf, len);
	(void)dataClose(handle);
	if (ret != 0) {
		free(buf);
		snprintf(err, err_len, "%s: read failed", path);
		return (-1);
	}
	buf[len] = '\0';
	*out = buf;
	*out_len = len;
	return (0);
}

/*
 * Loads the trust store, once.  A missing file is not an error here: it is
 * the state of a system whose owner has not fetched one, and the https path
 * turns it into a message that says how to fix it.
 */
int
browser_tls_trust_load(void)
{
	char	err[256];
	char	*pem;
	size_t	len;

	if (g_trust_state != 0) {
		return (g_trust_state > 0 ? 0 : -1);
	}
	g_trust_state = -1;
	err[0] = '\0';
	if (tls_read_file(BROWSER_CERT_FILE, &pem, &len, err, sizeof(err)) != 0) {
		return (-1);
	}
	g_trust = tls_trust_store_new();
	if (g_trust == NULL) {
		free(pem);
		return (-1);
	}
	if (tls_trust_store_add_pem(g_trust, pem, len) != TLS_OK) {
		tls_trust_store_free(g_trust);
		g_trust = NULL;
		free(pem);
		return (-1);
	}
	g_trust_roots = (int)tls_trust_store_count(g_trust);
	free(pem);
	if (g_trust_roots == 0) {
		tls_trust_store_free(g_trust);
		g_trust = NULL;
		return (-1);
	}
	if (g_cache == NULL) {
		g_cache = tls_session_cache_new(TLS_SESSION_CACHE_ENTRIES);
	}
	g_trust_state = 1;
	return (0);
}

int
browser_tls_open(browser_loader_t *ld)
{
	static const char	*alpn[] = { TLS_ALPN_HTTP11 };
	tls_config_t		config;
	tls_transport_t		io;

	if (ld == NULL || ld->tls != NULL) {
		return (0);
	}
	if (!ld->insecure && browser_tls_trust_load() != 0) {
		return (-1);
	}
	memset(&config, 0, sizeof(config));
	config.server_name = ld->host;
	config.alpn = alpn;
	config.alpn_count = 1;
	if (!ld->insecure) {
		config.store = g_trust;
		config.cache = g_cache;
		config.verify = 1;
	}
	config.now = tls_wall_seconds();
	memset(&io, 0, sizeof(io));
	io.read = tls_read_cb;
	io.write = tls_write_cb;
	io.ctx = ld;
	ld->tls = tls_conn_new(&config, &io);
	return (ld->tls != NULL ? 0 : -1);
}

int
browser_tls_handshake(browser_loader_t *ld)
{
	if (ld == NULL || ld->tls == NULL) {
		return (TLS_ERR_INVAL);
	}
	return (tls_handshake(ld->tls));
}

/*
 * Returns the number of bytes accepted, TLS_ERR_AGAIN when the socket cannot
 * take more right now, or another TLS_ERR_* on failure.
 */
int
browser_tls_send(browser_loader_t *ld, const void *buf, size_t len,
    size_t *done)
{
	int	ret;

	*done = 0;
	if (ld == NULL || ld->tls == NULL) {
		return (TLS_ERR_INVAL);
	}
	ret = tls_write(ld->tls, buf, len);
	if (ret > 0) {
		*done = (size_t)ret;
	}
	return (ret);
}

int
browser_tls_recv(browser_loader_t *ld, void *buf, size_t len)
{
	if (ld == NULL || ld->tls == NULL) {
		return (TLS_ERR_INVAL);
	}
	return (tls_read(ld->tls, buf, len));
}

void
browser_tls_close(browser_loader_t *ld)
{
	if (ld == NULL || ld->tls == NULL) {
		return;
	}
	/*
	 * close_notify first: it tells the peer the stream ended cleanly
	 * rather than was cut, and a server that never sees it logs the
	 * connection as a truncation attack.
	 */
	(void)tls_close(ld->tls);
	tls_conn_free(ld->tls);
	ld->tls = NULL;
}

/*
 * The suite this connection settled on.  The name has to outlive the TLS
 * session, because the status line that reports it is written after the
 * connection has been closed, so it is copied into the loader at the moment
 * the handshake succeeds.
 */
const char *
browser_tls_suite(const browser_loader_t *ld)
{
	return (ld != NULL ? ld->tls_suite : "");
}

void
browser_tls_note_suite(browser_loader_t *ld)
{
	const tls_suite_t	*suite;

	if (ld == NULL || ld->tls == NULL) {
		return;
	}
	suite = tls_conn_suite(ld->tls);
	if (suite != NULL && suite->name != NULL) {
		snprintf(ld->tls_suite, sizeof(ld->tls_suite), "%s",
		    suite->name);
	}
}

/*
 * A failure the user can act on.  The library's own message is used where
 * there is one; the cases that matter to a browser are the certificate and
 * the missing store, because those are the two a person has to do something
 * about.
 */
const char *
browser_tls_error(const browser_loader_t *ld, int err)
{
	if (err == TLS_ERR_CERT && ld != NULL && !ld->insecure &&
	    browser_tls_trust_load() != 0) {
		return ("no certificate store: run dcerts --tls");
	}
	return (tls_strerror(err));
}
