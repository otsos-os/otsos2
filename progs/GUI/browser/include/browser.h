/* !DEFINES!

$define %type struct browser_svg_entry as fields ref, doc
$define %type browser_svg_entry_t as struct browser_svg_entry
$define %type struct browser_image_entry as fields url, image, failed
$define %type browser_image_entry_t as struct browser_image_entry
$define %type enum browser_load_state as enumerated state values
$define %type browser_load_state_t as enum browser_load_state
$define %type struct browser_history_entry as fields url, title
$define %type browser_history_entry_t as struct browser_history_entry
$define %type struct browser_loader as fields state, url, host, path, error,
	port, ip, DNS resolver, sock, deadline, tls, is_https, insecure, tls_suite,
	request, request_len, request_sent, response, response_len,
	response_cap, redirects, kq, wait_fd, wait_filter, wait_filter2
$define %type browser_loader_t as struct browser_loader
$define %type struct browser_state as fields conn, surface, ui, width, height,
	running, dirty_flags, last_hot_id, mouse_x, mouse_y, mouse_buttons,
	current_url, input_url, status_msg, hover_href, history, history_count,
	history_pos, raw_html, raw_html_len, doc, layout, scroll_y,
	max_scroll_y, is_loading, css_next, css_fetching, css_applied, img_next,
	img_fetching, img_url, caret_next_ms, kq, loader, pending_url,
	pending_nav, dragging_scrollbar, images_count, images_loaded,
	page_size_bytes, progress_kb, svg_cache, svg_count, image_cache,
	image_count, resize_width, resize_height, resize_pending
$define %type browser_state_t as struct browser_state
$define %type browser_render_debug_t as per page layout timing counters
$define %type browser_log_enabled as process diagnostic flag set by -log
$define %func browser_debug_now as function with args void
$define %func browser_debug_init as procedure with args browser_state_t *, URL
$define %func browser_debug_begin as function with args state, stage, units
$define %func browser_debug_end as procedure with args state, stage, start
$define %func browser_debug_text as procedure with args state, start
$define %func browser_layout_create as function with args state, width, height,
	stage
$define %func browser_http_decode as function with args browser_loader_t *
$define %func browser_url_normalize as procedure with args const char *, char *,
	size_t
$define %func browser_url_parse as function with args const char *, char *,
	size_t, int *, char *, size_t, int *
$define %func browser_url_resolve as procedure with args const char *, const
	char *, char *, size_t
$define %func browser_now_ms as function with args void
$define %func browser_http_request as function with args char *, size_t, const
	char *, int, const char *
$define %func browser_http_status as function with args const char *, size_t
$define %func browser_http_header as function with args const char *, size_t,
	const char *, char *, size_t
$define %func browser_http_location as function with args const char *, size_t,
	char *, size_t
$define %func browser_http_body_offset as function with args const char *,
	size_t
$define %func browser_tls_trust_load as function with args void
$define %func browser_tls_trust_roots as function with args void
$define %func browser_tls_trust_path as function with args void
$define %func browser_tls_open as function with args browser_loader_t *
$define %func browser_tls_handshake as function with args browser_loader_t *
$define %func browser_tls_send as function with args browser_loader_t *, const
	void *, size_t, size_t *
$define %func browser_tls_recv as function with args browser_loader_t *, void *,
	size_t
$define %func browser_tls_close as procedure with args browser_loader_t *
$define %func browser_tls_error as function with args const browser_loader_t *,
	int
$define %func browser_tls_note_suite as procedure with args browser_loader_t *
$define %func browser_tls_suite as function with args const browser_loader_t *
$define %func browser_loader_init as procedure with args browser_loader_t *, int
$define %func browser_loader_start as function with args browser_loader_t *,
	const char *
$define %func browser_loader_step as function with args browser_loader_t *
$define %func browser_loader_abort as procedure with args browser_loader_t *
$define %func browser_loader_reset as procedure with args browser_loader_t *
$define %func browser_loader_timeout as function with args const
	browser_loader_t *
$define %func browser_svg_cache_free as procedure with args browser_state_t *
$define %func browser_svg_draw as function with args void *, libg_context_t *,
	libg_rect_t, const char *
$define %func browser_image_cache_free as procedure with args browser_state_t *
$define %func browser_image_note as procedure with args browser_state_t *, const
	char *, libg_image_t *
$define %func browser_image_cached as function with args const browser_state_t
	*, const char *
$define %func browser_image_document as function with args browser_state_t *,
	const void *, size_t
$define %func browser_image_key as procedure with args const browser_state_t *,
	const char *, char *, size_t
$define %func browser_image_size as function with args void *, const char *,
	int32_t *, int32_t *
$define %func browser_text_measure as function with args void *, const char *,
	int32_t, html_text_metrics_t *
$define %func browser_image_draw as function with args void *, libg_context_t *,
	libg_rect_t, const char *
$define %func browser_navigate as function with args browser_state_t *, const
	char *
$define %func browser_load_poll as procedure with args browser_state_t *
$define %func browser_history_push as procedure with args browser_state_t *,
	const char *, const char *
$define %func browser_history_back as procedure with args browser_state_t *
$define %func browser_history_forward as procedure with args browser_state_t *
$define %func browser_ui_init as procedure with args browser_state_t *
$define %func browser_viewport_size as procedure with args state, width, height
$define %func browser_apply_resize as procedure with args browser_state_t *
$define %func browser_draw as procedure with args browser_state_t *
$define %func browser_handle_event as procedure with args browser_state_t *,
	const sprot_event_t *
$define %func browser_status_set as procedure with args browser_state_t *, const
	char *

*/

/* !SPACE!

$space %export browser_render_debug_t, browser_debug_now
$space %export browser_log_enabled
$space %export browser_debug_init, browser_debug_begin, browser_debug_end
$space %export browser_debug_text, browser_layout_create, browser_http_decode
$space %export browser_url_normalize
$space %export browser_url_parse
$space %export browser_url_resolve
$space %export browser_now_ms
$space %export browser_http_request
$space %export browser_http_status
$space %export browser_http_header
$space %export browser_http_location
$space %export browser_http_body_offset
$space %export browser_tls_trust_load
$space %export browser_tls_trust_roots
$space %export browser_tls_trust_path
$space %export browser_tls_open
$space %export browser_tls_handshake
$space %export browser_tls_send
$space %export browser_tls_recv
$space %export browser_tls_close
$space %export browser_tls_error
$space %export browser_tls_note_suite
$space %export browser_tls_suite
$space %export browser_loader_init
$space %export browser_loader_start
$space %export browser_loader_step
$space %export browser_loader_abort
$space %export browser_loader_reset
$space %export browser_loader_timeout
$space %export browser_svg_cache_free
$space %export browser_svg_draw
$space %export browser_image_cache_free
$space %export browser_image_note
$space %export browser_image_cached
$space %export browser_image_document
$space %export browser_image_key
$space %export browser_image_size
$space %export browser_text_measure
$space %export browser_image_draw
$space %export browser_navigate
$space %export browser_load_poll
$space %export browser_history_push
$space %export browser_history_back
$space %export browser_history_forward
$space %export browser_ui_init
$space %export browser_viewport_size, browser_apply_resize
$space %export browser_draw
$space %export browser_handle_event
$space %export browser_status_set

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

#ifndef _BROWSER_H
#define _BROWSER_H

#include <html.h>
#include <libdns.h>
#include <libg.h>
#include <libtls.h>
#include <native.h>
#include <sprot/client.h>
#include <sprot/sprot.h>
#include <stdint.h>
#include <stddef.h>

#define BROWSER_VERSION "0.2"
#define BROWSER_DEFAULT_URL "http://example.com"
#define BROWSER_MAX_URL 1024
#define BROWSER_HISTORY_MAX 32
#define BROWSER_MAX_HOST 256
#define BROWSER_MAX_PATH 1024
#define BROWSER_MAX_REDIRECTS 5

#define BROWSER_DIRTY_HEADER 0x01
#define BROWSER_DIRTY_VIEWPORT 0x02
#define BROWSER_DIRTY_STATUS 0x04
#define BROWSER_DIRTY_ALL \
	(BROWSER_DIRTY_HEADER | BROWSER_DIRTY_VIEWPORT | BROWSER_DIRTY_STATUS)

/*
 * Where the trust anchors live and where the one download that creates them
 * comes from.  Nothing is shipped at that path: a trust store is a list of
 * other people's public keys, and an operating system that carries one is
 * asserting, on its author's behalf, that all of those keys are honest.  The
 * dcerts --tls installs the list and the browser only reads it, and
 * every other TLS client on the system reads the same file.
 *
 * The source is hardcoded because the first download cannot be verified:
 * there is nothing to verify it with yet.  That one request is the bootstrap,
 * and the file it writes is what everything afterwards is checked against.
 */
#define BROWSER_CERT_DIR "/usr/security/certs"
#define BROWSER_CERT_FILE TLS_CA_FILE

#define BROWSER_DNS_TIMEOUT_MS 2000
#define BROWSER_CONNECT_TIMEOUT_MS 10000
#define BROWSER_RECV_TIMEOUT_MS 20000

/* Response ceiling: a hostile or endless stream must not exhaust the heap. */
#define BROWSER_MAX_RESPONSE (8u * 1024u * 1024u)
#define BROWSER_CHUNK_SIZE 4096

/* Ceiling on a document walk, so a malformed tree cannot spin the UI. */
#define BROWSER_MAX_NODES 200000
#define BROWSER_SVG_CACHE_MAX 16
#define BROWSER_SCROLL_STEP 40
#define BROWSER_IMAGE_CACHE_MAX 16
#define BROWSER_MAX_IMAGES 16
#define BROWSER_MAX_IMAGE_BYTES (4u * 1024u * 1024u)

/*
 * External stylesheets fetched per page.  Sheets are pulled one at a time
 * through the same loader as the document, so each one costs a full DNS +
 * connect + read; past a handful the page would take visibly longer to appear
 * for progressively less styling.  Sheets beyond the limit are ignored.
 */
#define BROWSER_MAX_CSS_LINKS 8

/*
 * A stylesheet larger than this is skipped rather than parsed.  The CSS engine
 * caps its own text at 256 KB, and a sheet that big is a bundle full of rules
 * this renderer cannot express anyway.
 */
#define BROWSER_MAX_CSS_BYTES (256u * 1024u)

/* Caret blink half-period.  Long enough not to be a strobe, short enough to
 * read as a cursor rather than a stuck pixel. */
#define BROWSER_CARET_MS 500

/*
 * Longest value a page text field will hold.  A query string longer than this
 * would not survive BROWSER_MAX_URL after percent-encoding anyway.
 */
#define BROWSER_CTRL_VALUE_MAX 512

/*
 * Text sizes for the chrome, in pixels.  The toolbar and the stats rows are
 * drawn at the context's default em; the status bar carries one size up from
 * that, which is what its old "scale 2" meant.
 */
#define BROWSER_STATUS_PX 32

/*
 * Last-ditch glyph advance, used only when a measurement comes back empty.
 * Duplicated from LibHtml's own copy on purpose: this one converts a click x
 * into a caret index, and if the two ever disagree the symptom is the caret
 * landing one character off from where the user clicked.
 */
#define BROWSER_GLYPH_ADVANCE 6

typedef struct browser_svg_entry {
	char *ref;
	svg_doc_t *doc;
} browser_svg_entry_t;

typedef struct browser_image_entry {
	char *url;
	libg_image_t *image;
	int failed;
} browser_image_entry_t;

typedef enum browser_load_state {
	BROWSER_LOAD_IDLE = 0,
	BROWSER_LOAD_DNS,
	BROWSER_LOAD_CONNECT,
	/*
	 * The TLS handshake, which sits between the TCP connect and the first
	 * byte of the request because it is what turns the byte stream into
	 * one the request can be written to.  Resumable exactly like the rest:
	 * tls_handshake returns TLS_ERR_AGAIN when the socket has nothing to
	 * give and the state machine waits for either readiness.
	 */
	BROWSER_LOAD_TLS,
	BROWSER_LOAD_SEND,
	BROWSER_LOAD_RECV,
	BROWSER_LOAD_DONE,
	BROWSER_LOAD_ERROR
} browser_load_state_t;

typedef struct browser_history_entry {
	char url[BROWSER_MAX_URL];
	char title[128];
} browser_history_entry_t;

/*
 * One in-flight HTTP GET, advanced a step at a time by browser_loader_step().
 * Nothing in here blocks: every socket is opened API_NET_OPEN_NONBLOCK and
 * every wait is expressed as (wait_fd, wait_filter, deadline) for the caller's
 * kqueue.  That is what keeps the UI responsive during a load.
 */
typedef struct browser_loader {
	browser_load_state_t state;
	char url[BROWSER_MAX_URL];
	char host[BROWSER_MAX_HOST];
	char path[BROWSER_MAX_PATH];
	char error[128];
	int port;
	uint32_t ip;

	/* DNS */
	dns_resolver_t *dns;

	/* TCP */
	int sock;
	uint64_t deadline;

	/*
	 * TLS, when the URL is https.  `insecure` is set only for the one
	 * request that fetches the trust store, which by definition has
	 * nothing to check against; every other https connection verifies the
	 * chain against the file that request writes.
	 */
	tls_conn_t *tls;
	int is_https;
	int insecure;
	/*
	 * The suite the handshake settled on, kept after the connection is
	 * gone: the status line reports it once the page has loaded, which is
	 * long after the TLS session has been closed.
	 */
	char tls_suite[64];

	/* Request */
	char request[2048];
	size_t request_len;
	size_t request_sent;

	/* Response */
	char *response;
	size_t response_len;
	size_t response_cap;
	size_t response_body, response_expected;
	int response_headers, response_sized;

	int redirects;

	/*
	 * The loader owns its own kqueue registrations because closing a handle
	 * does not detach its knote - only EV_DELETE or kqueue teardown does.
	 * Exactly one (wait_fd, wait_filter) pair is armed at a time; wait_fd is
	 * -1 when nothing is pending.
	 */
	int kq;
	int wait_fd;
	int16_t wait_filter;
	/*
	 * A TLS handshake needs both directions watched at once: the client
	 * has bytes to write and bytes to read in the same state, and arming
	 * only the read filter would stall the flight on a socket whose send
	 * buffer is full.  Zero means "not armed".
	 */
	int16_t wait_filter2;
} browser_loader_t;

#define BROWSER_IMAGE_JOBS 3

typedef struct browser_image_job {
	browser_loader_t loader;
	char url[BROWSER_MAX_URL];
	uint64_t deadline;
	int active;
} browser_image_job_t;

/* Diagnostic timing only; JavaScript console and errors remain available. */
extern int browser_log_enabled;

typedef struct browser_render_debug {
	char url[BROWSER_MAX_URL];
	uint64_t page_us, report_us, phase_us[4];
	uint64_t css_us, css_max_us, css_calls;
	uint64_t text_us, text_max_us, text_calls;
	uint64_t alloc_us, alloc_max_us, alloc_calls, alloc_bytes;
	unsigned id, layout_id;
	int active;
} browser_render_debug_t;

typedef struct browser_state {
	struct browser_web *web;
	sprot_connection_t *conn;
	sprot_surface_t *surface;
	libg_context_t *ui;
	uint32_t width;
	uint32_t height;
	uint32_t resize_width, resize_height;
	int resize_pending;
	int running;
	uint32_t dirty_flags;
	uint32_t last_hot_id;
	int32_t mouse_x;
	int32_t mouse_y;
	uint32_t mouse_buttons;

	/* URL and navigation */
	char current_url[BROWSER_MAX_URL];
	char input_url[BROWSER_MAX_URL];
	char status_msg[256];
	char hover_href[BROWSER_MAX_URL];

	/* History */
	browser_history_entry_t history[BROWSER_HISTORY_MAX];
	int history_count;
	int history_pos;

	/* Current document */
	browser_render_debug_t render_debug;
	char *raw_html;
	size_t raw_html_len;
	html_doc_t *doc;
	html_layout_t *layout;
	int32_t scroll_y;
	int32_t max_scroll_y;
	int is_loading;

	/*
	 * External stylesheet fetch phase.  css_next is the index of the <link>
	 * being fetched; css_fetching says the loader currently holds a sheet
	 * rather than a document, which is what tells browser_load_poll() not to
	 * replace the page with the CSS it just received.
	 */
	int css_next;
	int css_fetching;
	int css_applied;
	int img_next;
	int img_fetching;
	char img_url[BROWSER_MAX_URL];
	browser_image_job_t image_jobs[BROWSER_IMAGE_JOBS];
	int image_jobs_ready, image_jobs_started;

	/*
	 * Caret blink state for a focused page control.  Kept here and not in
	 * the layout so that rebuilding the layout does not reset the phase
	 * mid-blink.
	 */
	uint64_t caret_next_ms;

	/* In-flight load */
	int kq;
	browser_loader_t loader;
	/*
	 * Set when a navigation is requested from inside a draw pass (a button
	 * or a link click).  Starting the load right there would recurse into
	 * drawing, so the main loop picks it up after the frame.
	 */
	char pending_url[BROWSER_MAX_URL];
	int pending_nav;

	int dragging_scrollbar;

	/* Stats */
	int images_count;
	int images_loaded;
	size_t page_size_bytes;
	/*
	 * Last byte count published to the header, in KB.  Compared before
	 * repainting: without it the stats box would be marked dirty on every
	 * received packet and the window would redraw hundreds of times a page.
	 */
	size_t progress_kb;
	browser_svg_entry_t svg_cache[BROWSER_SVG_CACHE_MAX];
	int svg_count;
	browser_image_entry_t image_cache[BROWSER_IMAGE_CACHE_MAX];
	int image_count;
} browser_state_t;

uint64_t
browser_debug_now(void);
void
browser_debug_init(browser_state_t *st, const char *url);
uint64_t
browser_debug_begin(browser_state_t *st, const char *stage, size_t units);
void
browser_debug_end(browser_state_t *st, const char *stage, uint64_t start);
void
browser_debug_text(browser_state_t *st, uint64_t start);
html_layout_t *
browser_layout_create(browser_state_t *st, int32_t width, int32_t height,
    const char *stage);
/* NULL on success; otherwise a readable error, response stays loader-owned. */
const char *
browser_http_decode(browser_loader_t *ld);

void browser_images_init(browser_state_t *st);
void browser_images_abort(browser_state_t *st);
int browser_images_poll(browser_state_t *st);
int browser_images_pending(const browser_state_t *st);
void browser_relayout(browser_state_t *st);
void
browser_viewport_size(const browser_state_t *st, int32_t *width,
	int32_t *height);
void
browser_apply_resize(browser_state_t *st);

/* URL and HTTP helpers (pure, no I/O) */
void
browser_url_normalize(const char *url, char *out, size_t max_out);
int
browser_url_parse(const char *url, char *host, size_t max_host, int *port,
		  char *path, size_t max_path, int *is_https);
void
browser_url_resolve(const char *base, const char *ref, char *out,
		    size_t max_out);
uint64_t
browser_now_ms(void);
int
browser_http_request(char *out, size_t max_out, const char *host, int port,
		     const char *path);
int
browser_http_status(const char *resp, size_t len);
int
browser_http_header(const char *resp, size_t len, const char *name, char *out,
		    size_t max_out);
int
browser_http_location(const char *resp, size_t len, char *out, size_t max_out);
size_t
browser_http_body_offset(const char *resp, size_t len);

/*
 * TLS.  The trust store is read once from the path above and shared by every
 * connection, as is the session cache: a second visit to the same host
 * resumes instead of paying for a full handshake, which matters most for the
 * many small requests a page makes.
 *
 * Nothing here blocks.  The transport calls netRecv/netSend on the loader's
 * socket and reports TLS_ERR_AGAIN when the socket would block, which is what
 * lets the handshake be driven from the same kqueue as everything else.
 */
int
browser_tls_trust_load(void);
int
browser_tls_trust_roots(void);
const char *
browser_tls_trust_path(void);
int
browser_tls_open(browser_loader_t *ld);
int
browser_tls_handshake(browser_loader_t *ld);
int
browser_tls_send(browser_loader_t *ld, const void *buf, size_t len,
		 size_t *done);
int
browser_tls_recv(browser_loader_t *ld, void *buf, size_t len);
void
browser_tls_close(browser_loader_t *ld);
const char *
browser_tls_error(const browser_loader_t *ld, int err);
void
browser_tls_note_suite(browser_loader_t *ld);
const char *
browser_tls_suite(const browser_loader_t *ld);

/* Async loader */
void
browser_loader_init(browser_loader_t *ld, int kq);
int
browser_loader_start(browser_loader_t *ld, const char *url);
int
browser_loader_step(browser_loader_t *ld);
void
browser_loader_abort(browser_loader_t *ld);
void
browser_loader_reset(browser_loader_t *ld);
int
browser_loader_timeout(const browser_loader_t *ld);

void
browser_svg_cache_free(browser_state_t *st);
int
browser_svg_draw(void *userdata, libg_context_t *ctx, libg_rect_t rect,
		 const char *ref);

void
browser_image_cache_free(browser_state_t *st);
void
browser_image_note(browser_state_t *st, const char *url, libg_image_t *img);
int
browser_image_cached(const browser_state_t *st, const char *url);
char *
browser_image_document(browser_state_t *st, const void *data, size_t len);
void
browser_image_key(const browser_state_t *st, const char *ref, char *out,
		  size_t max_out);
int
browser_image_size(void *userdata, const char *ref, int32_t *out_w,
		   int32_t *out_h);
/*
 * Text measurement handed to LibHtml, which lays a page out before anything
 * is drawn: without it the layout works from a guessed glyph advance and the
 * renderer, which draws with the real font, writes the next word on top of
 * the last.  Same measurement the caret and the hit tests use, so a click
 * lands on the character it looks like it landed on.
 */
int
browser_text_measure(void *userdata, const char *text, int32_t font_px,
		     html_text_metrics_t *out);
int
browser_image_draw(void *userdata, libg_context_t *ctx, libg_rect_t rect,
		   const char *ref);

/* Navigation */
int
browser_navigate(browser_state_t *st, const char *url);
void
browser_load_poll(browser_state_t *st);
void
browser_history_push(browser_state_t *st, const char *url, const char *title);
void
browser_history_back(browser_state_t *st);
void
browser_history_forward(browser_state_t *st);

/* UI & Drawing */
void
browser_ui_init(browser_state_t *st);
void
browser_draw(browser_state_t *st);
void
browser_handle_event(browser_state_t *st, const sprot_event_t *event);
void
browser_status_set(browser_state_t *st, const char *msg);

#endif
