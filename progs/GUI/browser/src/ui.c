/* !DEFINES!

$define %type FILE as buffered diagnostics over an entity I/O handle
$define %type browser_ui as UI layout and rendering

$define %func browser_toolbar_height as function with args const browser_state_t
	*st
$define %func browser_viewport_size as procedure with args const browser_state_t
	*st, int32_t *width, int32_t *height
$define %func browser_apply_resize as procedure with args browser_state_t *st
$define %func browser_status_set as procedure with args browser_state_t *st,
	const char *msg
$define %func browser_history_push as procedure with args browser_state_t *st,
	const char *url, const char *title
$define %func browser_history_back as procedure with args browser_state_t *st
$define %func browser_history_forward as procedure with args browser_state_t *st
$define %func browser_navigate as function with args browser_state_t *st, const
	char *url
$define %func browser_count_images as function with args const html_node_t *root
$define %func browser_load_drop as procedure with args browser_state_t *st
$define %func browser_load_apply as procedure with args browser_state_t *st
$define %func browser_relayout as procedure with args browser_state_t *st
$define %func browser_css_fetch_next as function with args browser_state_t *st
$define %func browser_css_apply as procedure with args browser_state_t *st
$define %func browser_image_fetch_next as function with args browser_state_t *st
$define %func browser_image_apply as function with args browser_state_t *st
$define %func browser_next_resource as function with args browser_state_t *st
$define %func browser_css_done as procedure with args browser_state_t *st
$define %func browser_image_done as procedure with args browser_state_t *st
$define %func browser_load_progress as procedure with args browser_state_t *st
$define %func browser_caret_tick as procedure with args browser_state_t *st
$define %func browser_load_poll as procedure with args browser_state_t *st
$define %func browser_ui_init as procedure with args browser_state_t *st
$define %func draw_top_bar as procedure with args browser_state_t *st
$define %func draw_toolbar as procedure with args browser_state_t *st
$define %func draw_scrollbar as procedure with args browser_state_t *st, int32_t
	vx, int32_t vy, int32_t vw, int32_t vh
$define %func draw_viewport as procedure with args browser_state_t *st
$define %func draw_status_bar as procedure with args browser_state_t *st
$define %func browser_draw as procedure with args browser_state_t *st
$define %func get_header_widget_id as function with args const browser_state_t
	*st, int32_t x, int32_t y
$define %func browser_ctrl_edit as procedure with args browser_state_t *st,
	html_ctrl_box_t *c, size_t at, const char *text, size_t size
$define %func browser_ctrl_text as function with args browser_state_t *st, const
	char *text, size_t size
$define %func browser_ctrl_submit as procedure with args browser_state_t *st,
	html_ctrl_box_t *c
$define %func browser_ctrl_key as function with args browser_state_t *st,
	uint32_t scancode
$define %func browser_ctrl_click as function with args browser_state_t *st,
	int32_t doc_x, int32_t doc_y
$define %func browser_handle_event as procedure with args browser_state_t *st,
	const sprot_event_t *event

*/

/* !SPACE!

$space %internal browser_toolbar_height
$space %export browser_viewport_size
$space %export browser_apply_resize
$space %export browser_status_set
$space %export browser_history_push
$space %export browser_history_back
$space %export browser_history_forward
$space %export browser_navigate
$space %internal browser_count_images
$space %internal browser_load_drop
$space %internal browser_load_apply
$space %export browser_relayout
$space %internal browser_css_fetch_next
$space %internal browser_css_apply
$space %internal browser_image_fetch_next
$space %internal browser_image_apply
$space %internal browser_next_resource
$space %internal browser_css_done
$space %internal browser_image_done
$space %internal browser_load_progress
$space %internal browser_caret_tick
$space %export browser_load_poll
$space %export browser_ui_init
$space %internal draw_top_bar
$space %internal draw_toolbar
$space %internal draw_scrollbar
$space %internal draw_viewport
$space %internal draw_status_bar
$space %export browser_draw
$space %internal get_header_widget_id
$space %internal browser_ctrl_edit
$space %internal browser_ctrl_text
$space %internal browser_ctrl_submit
$space %internal browser_ctrl_key
$space %internal browser_ctrl_click
$space %export browser_handle_event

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
#include <web_api.h>
#include <ctype.h>
#include <html.h>
#include <libg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOP_BAR_H 32
/*
 * The toolbar band holds the navigation buttons AND the two-row stats box on
 * its right.  Its height is therefore the taller of the two, resolved from the
 * live font, so neither element can spill into the other or clip its text.
 */
#define TOOLBAR_BTN_H 28
#define TOOLBAR_H (browser_toolbar_height(st))
#define HEADER_TOTAL_H (TOP_BAR_H + TOOLBAR_H)

/*
 * Height of the toolbar band: enough for the navigation buttons and for the
 * two-row stats box beside them, whichever is taller.  Derived from the live
 * font so a larger font grows the band instead of pushing the stats box into
 * the page below.
 */
static int32_t
browser_toolbar_height(const browser_state_t *st)
{
	int32_t	stats;

	if (st->width < 464) {
		return (TOOLBAR_BTN_H + 8);
	}
	stats = libgLineBoxHeight(st->ui, 0, 2) * 2 + 4 + 2 * 4;
	return (stats > TOOLBAR_BTN_H + 8 ? stats : TOOLBAR_BTN_H + 8);
}
/*
 * The status bar is sized by the text it carries, not by a constant: a
 * hardcoded height clipped the message once the bar's text grew, so every
 * viewport calculation asks for this same measurement or the page paints
 * under the bar.
 */
#define STATUS_BAR_H (libgLineBoxHeight(st->ui, BROWSER_STATUS_PX, 4))
/*
 * Asked of LibG rather than hardcoded: the viewport width is derived from it in
 * several places, and a bar that widened in LibG while this stayed 16 would let
 * the page paint under the gutter and put every hit test one column off.
 */
#define SCROLLBAR_W (libgScrollbarThickness())

#define ID_LOCATION 101
#define ID_GO 102
#define ID_STOP_ICON 103
#define ID_BACK 104
#define ID_FORW 105
#define ID_HOME 106
#define ID_RELOAD 107
#define ID_STOP 108
/* One id for the whole bar; libgScrollbar derives its own for the arrows. */
#define ID_SCROLLBAR 109

void
browser_viewport_size(const browser_state_t *st, int32_t *width,
	int32_t *height)
{
	*width = (int32_t)st->width - SCROLLBAR_W;
	*height = (int32_t)st->height - HEADER_TOTAL_H - STATUS_BAR_H;
	if (*width < 0) {
		*width = 0;
	}
	if (*height < 0) {
		*height = 0;
	}
}

void
browser_apply_resize(browser_state_t *st)
{
	void *pixels;
	uint32_t width, height;
	int changed;

	if (!st->resize_pending) {
		return;
	}
	width = st->resize_width;
	height = st->resize_height;
	st->resize_pending = 0;
	pixels = sprot_surface_pixels(st->surface);
	changed = width != st->width || height != st->height;
	if (sprot_resize_surface(st->surface, width, height) != 0) {
		fputs("browser: cannot resize surface\n", stderr);
		st->running = 0;
		return;
	}
	if (!changed && pixels == sprot_surface_pixels(st->surface)) {
		return;
	}
	if (libgResizeTarget(st->ui, sprot_surface_pixels(st->surface), width,
		    height, sprot_surface_stride(st->surface)) != LIBG_OK) {
		fputs("browser: cannot resize render target\n", stderr);
		st->running = 0;
		return;
	}
	st->dirty_flags = BROWSER_DIRTY_ALL;
	if (!changed) {
		return;
	}
	st->width = width;
	st->height = height;
	st->dragging_scrollbar = 0;
	st->last_hot_id = 0;
	st->hover_href[0] = '\0';
	libgMousePosition(st->ui, &st->mouse_x, &st->mouse_y,
		&st->mouse_buttons);
	browser_relayout(st);
	browser_web_resize(st);
}

void
browser_status_set(browser_state_t *st, const char *msg)
{
	if (st == NULL || msg == NULL) {
		return;
	}
	/*
	 * Compared before storing: the loader re-derives its status text on every
	 * step, and marking the bar dirty each time would repaint the window as
	 * fast as the event loop spins for the whole duration of a load.
	 */
	if (strcmp(st->status_msg, msg) == 0) {
		return;
	}
	strncpy(st->status_msg, msg, sizeof(st->status_msg) - 1);
	st->status_msg[sizeof(st->status_msg) - 1] = '\0';
	st->dirty_flags |= BROWSER_DIRTY_STATUS;
}

void
browser_history_push(browser_state_t *st, const char *url, const char *title)
{
	if (st == NULL || url == NULL) {
		return;
	}
	/*
	 * Reload and back/forward re-enter here with the URL already at the
	 * cursor.  Pushing it again would truncate the forward list and make Back
	 * appear to do nothing, so the entry is only refreshed in place.
	 */
	if (st->history_pos >= 0 && st->history_pos < st->history_count &&
		strcmp(st->history[st->history_pos].url, url) == 0) {
		if (title != NULL) {
			strncpy(st->history[st->history_pos].title, title,
				sizeof(st->history[0].title) - 1);
			st->history[st->history_pos]
				.title[sizeof(st->history[0].title) - 1] = '\0';
		}
		return;
	}
	if (st->history_pos + 1 < BROWSER_HISTORY_MAX) {
		st->history_pos++;
	} else {
		for (int i = 0; i < BROWSER_HISTORY_MAX - 1; i++) {
			st->history[i] = st->history[i + 1];
		}
		st->history_pos = BROWSER_HISTORY_MAX - 1;
	}
	strncpy(st->history[st->history_pos].url, url, BROWSER_MAX_URL - 1);
	st->history[st->history_pos].url[BROWSER_MAX_URL - 1] = '\0';
	if (title != NULL) {
		strncpy(st->history[st->history_pos].title, title,
			sizeof(st->history[0].title) - 1);
	} else {
		st->history[st->history_pos].title[0] = '\0';
	}
	/*
	 * strncpy leaves no terminator when the title fills the field, and the
	 * shift above copies entries by value, so the truncated tail would travel
	 * with the entry and later be printed as the window title.
	 */
	st->history[st->history_pos].title[sizeof(st->history[0].title) - 1] =
		'\0';
	st->history_count = st->history_pos + 1;
}

void
browser_history_back(browser_state_t *st)
{
	if (st == NULL || st->history_pos <= 0) {
		return;
	}
	st->history_pos--;
	browser_navigate(st, st->history[st->history_pos].url);
}

void
browser_history_forward(browser_state_t *st)
{
	if (st == NULL || st->history_pos + 1 >= st->history_count) {
		return;
	}
	st->history_pos++;
	browser_navigate(st, st->history[st->history_pos].url);
}

/*
 * Queues a navigation instead of performing it.  Every caller reaches this from
 * inside browser_draw() - a link click, a toolbar button, a submitted URL - and
 * fetching there is what froze the window for the whole duration of a load.  The
 * main loop picks the request up after the frame is presented.
 */
int
browser_navigate(browser_state_t *st, const char *url)
{
	char	full_url[BROWSER_MAX_URL];
	char	status[BROWSER_MAX_URL + 64];

	if (st == NULL || url == NULL || url[0] == '\0') {
		return (-1);
	}

	/*
	 * Resolved against the current page here rather than in the loader: by
	 * the time the queued request runs, a redirect may already have moved
	 * current_url, and a relative href must bind to the page it came from.
	 */
	if (st->current_url[0] != '\0' && strncasecmp(url, "http://", 7) != 0 &&
		strncasecmp(url, "https://", 8) != 0) {
		browser_url_resolve(st->current_url, url, full_url,
			sizeof(full_url));
	} else {
		browser_url_normalize(url, full_url, sizeof(full_url));
	}
	if (full_url[0] == '\0') {
		return (-1);
	}

	strncpy(st->pending_url, full_url, sizeof(st->pending_url) - 1);
	st->pending_url[sizeof(st->pending_url) - 1] = '\0';
	st->pending_nav = 1;

	snprintf(status, sizeof(status), "Looking up %s...", full_url);
	browser_status_set(st, status);
	return (0);
}

/*
 * Iterative rather than recursive, with a node ceiling: a deeply nested document
 * would otherwise put an unbounded frame count on the stack just to fill in a
 * counter in the status area.
 */
static int
browser_count_images(const html_node_t *root)
{
	const html_node_t	*node;
	int			count, visited;

	count = 0;
	visited = 0;
	node = root;
	while (node != NULL && visited < BROWSER_MAX_NODES) {
		visited++;
		if (node->tag == HTML_TAG_IMG) {
			count++;
		}
		if (node->first_child != NULL) {
			node = node->first_child;
			continue;
		}
		while (node != NULL && node->next_sibling == NULL) {
			node = node->parent;
			if (node == root) {
				return (count);
			}
		}
		if (node == NULL) {
			break;
		}
		node = node->next_sibling;
	}
	return (count);
}

static void
browser_load_drop(browser_state_t *st)
{
	browser_images_abort(st);
	browser_web_free(st);
	browser_image_cache_free(st);
	if (st->layout != NULL) {
		html_layout_free(st->layout);
		st->layout = NULL;
	}
	if (st->doc != NULL) {
		html_doc_free(st->doc);
		st->doc = NULL;
	}
	free(st->raw_html);
	st->raw_html = NULL;
	st->raw_html_len = 0;
}

/*
 * Takes ownership of the loader's response buffer and turns it into the shown
 * document.  The body is moved to the front of that same allocation rather than
 * copied out: pages run to megabytes and a second buffer would double the peak.
 */
static void
browser_load_apply(browser_state_t *st)
{
	browser_loader_t	*ld;
	char			*synth;
	char			win_title[256];
	char			status[128];
	char			ctype[128];
	const char		*title;
	size_t			off, body_len;
	uint64_t		start, step;
	int32_t			viewport_w, view_h;
	int			is_image, is_image_doc;

	ld = &st->loader;
	browser_debug_init(st, ld->url);
	start = browser_debug_begin(st, "page.apply", ld->response_len);
	off = browser_http_body_offset(ld->response, ld->response_len);
	if (off > ld->response_len) {
		off = ld->response_len;
	}
	body_len = ld->response_len - off;

	is_image = 0;
	if (body_len != 0) {
		if (browser_http_header(ld->response, ld->response_len,
			    "Content-Type:", ctype, sizeof(ctype)) == 0 &&
			strcasecmp(ctype, "application/octet-stream") != 0) {
			is_image = strncasecmp(ctype, "image/", 6) == 0;
		} else if (libgImageProbe(ld->response + off, body_len)) {
			is_image = 1;
		}
	}

	step = browser_debug_begin(st, "page.drop", st->raw_html_len);
	browser_load_drop(st);
	browser_debug_end(st, "page.drop", step);

	if (off != 0) {
		memmove(ld->response, ld->response + off, body_len);
	}
	ld->response[body_len] = '\0';

	st->raw_html = ld->response;
	st->raw_html_len = body_len;
	st->page_size_bytes = body_len;

	/* Ownership moved; cleared so browser_loader_reset does not free it. */
	ld->response = NULL;
	ld->response_len = 0;
	ld->response_cap = 0;

	strncpy(st->current_url, ld->url, sizeof(st->current_url) - 1);
	st->current_url[sizeof(st->current_url) - 1] = '\0';
	strncpy(st->input_url, ld->url, sizeof(st->input_url) - 1);
	st->input_url[sizeof(st->input_url) - 1] = '\0';

	is_image_doc = 0;
	if (is_image) {
		synth = browser_image_document(st, st->raw_html,
			st->raw_html_len);
		if (synth != NULL) {
			free(st->raw_html);
			st->raw_html = synth;
			st->raw_html_len = strlen(synth);
			is_image_doc = 1;
		} else {
			synth = strdup(
				"<html><head><title>Image</title>"
				"</head><body><p>This image could not be "
				"decoded.</p></body></html>");
			if (synth != NULL) {
				free(st->raw_html);
				st->raw_html = synth;
				st->raw_html_len = strlen(synth);
			}
		}
	}

	step = browser_debug_begin(st, "html.parse", st->raw_html_len);
	st->doc = html_parse(st->raw_html, st->raw_html_len);
	browser_debug_end(st, "html.parse", step);
	step = browser_debug_begin(st, "web.init", st->raw_html_len);
	(void)browser_web_init(st);
	browser_debug_end(st, "web.init", step);
	step = browser_debug_begin(st, "images.count", 0);
	st->images_count =
		(st->doc != NULL) ? browser_count_images(st->doc->root) : 0;
	browser_debug_end(st, "images.count", step);

	st->images_loaded = (is_image_doc != 0) ? 1 : 0;
	browser_viewport_size(st, &viewport_w, &view_h);
	st->layout =
		browser_layout_create(st, viewport_w, view_h, "layout.initial");

	st->scroll_y = 0;
	if (st->layout != NULL && st->layout->content_height > view_h) {
		st->max_scroll_y = st->layout->content_height - view_h;
	} else {
		st->max_scroll_y = 0;
	}

	title = NULL;
	if (st->doc != NULL && st->doc->title != NULL &&
		st->doc->title[0] != '\0') {
		title = st->doc->title;
	}
	snprintf(win_title, sizeof(win_title), "Dillo: %s",
		(title != NULL) ? title : st->current_url);
	browser_history_push(st, st->current_url,
		(title != NULL) ? title : st->current_url);
	if (st->surface != NULL) {
		sprot_set_title(st->surface, win_title);
	}

	if (st->loader.is_https && browser_tls_suite(&st->loader)[0] != '\0') {
		snprintf(status, sizeof(status), "Loaded %u bytes, %s",
			(unsigned int)body_len, browser_tls_suite(&st->loader));
	} else {
		snprintf(status, sizeof(status), "Loaded %u bytes",
			(unsigned int)body_len);
	}
	browser_status_set(st, status);
	st->dirty_flags = BROWSER_DIRTY_ALL;

	/*
	 * The page is shown unstyled first, then restyled as each sheet lands.
	 * Waiting for the sheets before the first paint would leave the window
	 * blank for the length of another round of DNS and connects.
	 */
	st->css_next = 0;
	st->css_applied = 0;
	st->img_next = 0;
	st->img_fetching = 0;
	st->img_url[0] = '\0';
	st->image_jobs_started = 1;
	browser_debug_end(st, "page.apply", start);
}

void
browser_relayout(browser_state_t *st)
{
	html_ctrl_box_t		*ctrl;
	const html_node_t	*focus_node;
	size_t			 caret;
	uint64_t		 start;
	int32_t			 viewport_w, view_h;
	int			 caret_on;

	if (st == NULL || st->doc == NULL) {
		return;
	}

	browser_viewport_size(st, &viewport_w, &view_h);

	focus_node = NULL;
	caret = 0;
	caret_on = 0;
	if (st->layout != NULL) {
		if (st->layout->focus != NULL) {
			focus_node = st->layout->focus->node;
			caret = st->layout->caret;
			caret_on = st->layout->caret_on;
		}
		start = browser_debug_begin(st, "layout.free", 0);
		html_layout_free(st->layout);
		browser_debug_end(st, "layout.free", start);
	}
	st->layout =
		browser_layout_create(st, viewport_w, view_h, "layout.rebuild");

	if (st->layout != NULL && focus_node != NULL) {
		for (ctrl = st->layout->ctrls; ctrl != NULL;
			ctrl = ctrl->next) {
			if (ctrl->node == focus_node) {
				st->layout->focus = ctrl;
				st->layout->caret = caret;
				st->layout->caret_on = caret_on;
				break;
			}
		}
	}

	if (st->layout != NULL && st->layout->content_height > view_h) {
		st->max_scroll_y = st->layout->content_height - view_h;
	} else {
		st->max_scroll_y = 0;
	}
	if (st->scroll_y > st->max_scroll_y) {
		st->scroll_y = st->max_scroll_y;
	}
	st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
}

/*
 * Starts fetching the next <link rel=stylesheet>, or returns 0 when there are
 * no more to fetch.
 *
 * Sheets are pulled one at a time on the single loader the document came in
 * on.  That is slower than fetching them in parallel, but the loader holds one
 * socket and one response buffer, and giving each sheet its own would multiply
 * the browser's peak memory by the number of links on the page.
 */
static int
browser_css_fetch_next(browser_state_t *st)
{
	char	href[BROWSER_MAX_URL];
	char	url[BROWSER_MAX_URL];
	char	status[BROWSER_MAX_URL + 64];
	int	port;
	char	host[BROWSER_MAX_HOST];
	char	path[BROWSER_MAX_PATH];

	if (st->doc == NULL) {
		return (0);
	}

	while (st->css_next < BROWSER_MAX_CSS_LINKS) {
		int	idx = st->css_next++;

		if (html_doc_stylesheet_link(st->doc, idx, href,
			    sizeof(href)) != 0) {
			return (0);	/* no more links */
		}

		/*
		 * Resolved against current_url, not the pending URL: by now the
		 * document's own load has finished and current_url is the page
		 * these hrefs are relative to, redirects included.
		 */
		if (strncasecmp(href, "http://", 7) != 0 &&
			strncasecmp(href, "https://", 8) != 0) {
			browser_url_resolve(st->current_url, href, url,
				sizeof(url));
		} else {
			browser_url_normalize(href, url, sizeof(url));
		}
		if (url[0] == '\0') {
			continue;
		}

		/*
		 * Any scheme the loader can fetch is fetched: http, and https
		 * now that the loader speaks TLS.  A sheet behind a
		 * certificate this system does not trust still fails here,
		 * and it fails quietly - the page is already on screen and
		 * readable, and replacing that with a stylesheet error would
		 * say the page failed when it did not.
		 */
		if (browser_url_parse(url, host, sizeof(host), &port, path,
			    sizeof(path), NULL) != 0) {
			continue;
		}

		browser_loader_reset(&st->loader);
		if (browser_loader_start(&st->loader, url) != 0) {
			continue;
		}
		st->css_fetching = 1;
		st->is_loading = 1;
		snprintf(status, sizeof(status), "Fetching stylesheet %s...",
			host);
		browser_status_set(st, status);
		return (1);
	}
	return (0);
}

/*
 * Folds a fetched stylesheet into the document.
 *
 * The bytes are copied out rather than adopted: unlike the document body, this
 * response buffer stays owned by the loader and is freed by the next
 * browser_loader_reset().  Getting that wrong is a use-after-free that only
 * shows up on the second page with a stylesheet.
 */
static void
browser_css_apply(browser_state_t *st)
{
	browser_loader_t	*ld;
	size_t			off, len;
	uint64_t		start;
	int			status;

	ld = &st->loader;
	status = browser_http_status(ld->response, ld->response_len);

	/*
	 * Only 2xx carries a stylesheet.  A 404 body is HTML, and feeding an
	 * error page to the CSS parser produces rules from whatever happens to
	 * look like a selector in it.
	 */
	if (status < 200 || status >= 300) {
		return;
	}

	off = browser_http_body_offset(ld->response, ld->response_len);
	if (off > ld->response_len) {
		return;
	}
	len = ld->response_len - off;
	if (len == 0 || len > BROWSER_MAX_CSS_BYTES) {
		return;
	}

	start = browser_debug_begin(st, "css.append", len);
	if (browser_web_append_css(st, ld->response + off, len) == 0) {
		st->css_applied++;
	}
	browser_debug_end(st, "css.append", start);
}

static int
browser_image_fetch_next(browser_state_t *st)
{
	return (browser_images_poll(st));
}

static int
browser_image_apply(browser_state_t *st)
{
	browser_loader_t	*ld;
	libg_image_t		*img;
	size_t			 off, len;
	int			 status;

	ld = &st->loader;
	img = NULL;

	status = browser_http_status(ld->response, ld->response_len);
	if (status < 200 || status >= 300) {
		browser_image_note(st, st->img_url, NULL);
		return (0);
	}

	off = browser_http_body_offset(ld->response, ld->response_len);
	if (off > ld->response_len) {
		browser_image_note(st, st->img_url, NULL);
		return (0);
	}
	len = ld->response_len - off;
	if (len == 0 || len > BROWSER_MAX_IMAGE_BYTES) {
		browser_image_note(st, st->img_url, NULL);
		return (0);
	}

	if (libgImageLoad(ld->response + off, len, &img) != LIBG_OK) {
		browser_image_note(st, st->img_url, NULL);
		return (0);
	}

	browser_image_note(st, st->img_url, img);
	st->images_loaded++;
	return (1);
}

static int
browser_next_resource(browser_state_t *st)
{
	if (browser_css_fetch_next(st) != 0) {
		return (1);
	}
	if (browser_web_scripts(st) != 0)
		return (1);
	if (browser_image_fetch_next(st) != 0)
		return (1);
	browser_web_loaded(st);
	return (0);
}

static void
browser_css_done(browser_state_t *st)
{
	char	status[128];

	if (st->css_applied > 0) {
		browser_relayout(st);
		snprintf(status, sizeof(status),
			"Loaded, %d stylesheet%s applied", st->css_applied,
			(st->css_applied == 1) ? "" : "s");
		browser_status_set(st, status);
	}
	if (browser_next_resource(st) == 0) {
		st->is_loading = 0;
	}
}

static void
browser_image_done(browser_state_t *st)
{
	char	status[128];

	browser_web_loaded(st);

	st->is_loading = 0;
	if (st->images_count <= 0) {
		return;
	}
	snprintf(status, sizeof(status), "Loaded, %d of %d image%s",
		st->images_loaded, st->images_count,
		(st->images_count == 1) ? "" : "s");
	browser_status_set(st, status);
	st->dirty_flags |= BROWSER_DIRTY_HEADER;
}

/*
 * Progress text for an in-flight load.  Byte counts are reported in KB so the
 * string only changes about once per kilobyte; formatting the raw count would
 * mark the status bar dirty on every single packet.
 */
static void
browser_load_progress(browser_state_t *st)
{
	const browser_loader_t	*ld;
	char			status[BROWSER_MAX_HOST + 64];
	size_t			kb;

	ld = &st->loader;
	kb = ld->response_len / 1024u;
	if (kb != st->progress_kb) {
		st->progress_kb = kb;
		st->dirty_flags |= BROWSER_DIRTY_HEADER;
	}

	switch (ld->state) {
	case BROWSER_LOAD_DNS:
		snprintf(status, sizeof(status), "Looking up %s...", ld->host);
		break;
	case BROWSER_LOAD_CONNECT:
		snprintf(status, sizeof(status), "Connecting to %s:%d...",
			ld->host, ld->port);
		break;
	case BROWSER_LOAD_TLS:
		snprintf(status, sizeof(status), "Securing %s...", ld->host);
		break;
	case BROWSER_LOAD_SEND:
		snprintf(status, sizeof(status), "Requesting %s...", ld->path);
		break;
	case BROWSER_LOAD_RECV:
		snprintf(status, sizeof(status), "Receiving from %s (%u KB)...",
			ld->host, (unsigned int)(ld->response_len / 1024u));
		break;
	default:
		return;
	}
	browser_status_set(st, status);
}

/*
 * Advances the caret blink.
 *
 * Driven off the load poll rather than its own timer because the main loop
 * already wakes every 20 ms, and the blink only needs to mark the viewport
 * dirty - which it does only on the frames where the phase actually flips, or
 * the window would repaint fifty times a second for nothing.
 */
static void
browser_caret_tick(browser_state_t *st)
{
	uint64_t	now;

	if (st->layout == NULL || st->layout->focus == NULL) {
		return;
	}
	now = browser_now_ms();
	if (st->caret_next_ms == 0) {
		st->caret_next_ms = now + BROWSER_CARET_MS;
		st->layout->caret_on = 1;
		return;
	}
	if (now < st->caret_next_ms) {
		return;
	}
	st->caret_next_ms = now + BROWSER_CARET_MS;
	st->layout->caret_on = (st->layout->caret_on == 0);
	st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
}

/*
 * Called once per pass of the main loop: starts whatever navigation the draw
 * pass queued, advances the in-flight load, and commits it when it finishes.
 */
void
browser_load_poll(browser_state_t *st)
{
	browser_loader_t	*ld;
	char			status[BROWSER_MAX_URL + 64];
	char			url[BROWSER_MAX_URL];

	if (st == NULL) {
		return;
	}
	browser_caret_tick(st);
	browser_web_tick(st);
	(void)browser_images_poll(st);
	ld = &st->loader;

	if (st->pending_nav) {
		browser_images_abort(st);
		browser_web_free(st);
		st->pending_nav = 0;
		/*
		 * Copied out first: the loader's own redirect handling writes
		 * through browser_loader_start, and pending_url may be reused by
		 * a click that lands while this load is running.
		 */
		strncpy(url, st->pending_url, sizeof(url) - 1);
		url[sizeof(url) - 1] = '\0';
		st->pending_url[0] = '\0';

		browser_loader_reset(ld);
		st->css_fetching = 0;
		st->css_next = BROWSER_MAX_CSS_LINKS;
		st->img_fetching = 0;
		st->img_next = BROWSER_MAX_IMAGES;
		st->img_url[0] = '\0';
		st->is_loading = 1;
		st->page_size_bytes = 0;
		st->progress_kb = 0;
		st->dirty_flags |= BROWSER_DIRTY_HEADER;
		(void)browser_loader_start(ld, url);
	}

	if (ld->state == BROWSER_LOAD_IDLE) {
		if (st->is_loading && !browser_images_pending(st)) {
			browser_image_done(st);
		} else if (browser_images_pending(st)) {
			snprintf(status, sizeof(status),
				"Loading images (%d of %d)...",
				st->images_loaded, st->images_count);
			browser_status_set(st, status);
		}
		return;
	}

	(void)browser_loader_step(ld);

	switch (ld->state) {
	case BROWSER_LOAD_DONE:
		if (browser_web_script_pending(st)) {
			browser_web_script_response(st, 1);
			browser_loader_reset(ld);
			if (browser_next_resource(st) == 0)
				st->is_loading = 0;
			break;
		}
		if (st->img_fetching != 0) {
			st->img_fetching = 0;

			if (browser_image_apply(st) != 0) {
				if (st->layout != NULL &&
					st->layout->images_estimated > 0) {
					browser_relayout(st);
				} else {
					st->dirty_flags |=
						BROWSER_DIRTY_VIEWPORT;
				}
			}
			browser_loader_reset(ld);
			if (browser_image_fetch_next(st) == 0) {
				browser_image_done(st);
			}
			break;
		}
		if (st->css_fetching != 0) {
			st->css_fetching = 0;
			browser_css_apply(st);
			browser_loader_reset(ld);
			if (browser_css_fetch_next(st) == 0) {
				browser_css_done(st);
			}
			break;
		}
		st->is_loading = 0;
		browser_load_apply(st);
		browser_loader_reset(ld);
		if (browser_next_resource(st) != 0) {
			st->dirty_flags |= BROWSER_DIRTY_HEADER;
		}
		break;
	case BROWSER_LOAD_ERROR:
		if (browser_web_script_pending(st)) {
			browser_web_script_response(st, 0);
			browser_loader_reset(ld);
			if (browser_next_resource(st) == 0)
				st->is_loading = 0;
			break;
		}
		if (st->img_fetching != 0) {
			st->img_fetching = 0;
			browser_image_note(st, st->img_url, NULL);
			browser_loader_reset(ld);
			if (browser_image_fetch_next(st) == 0) {
				browser_image_done(st);
			}
			break;
		}
		if (st->css_fetching != 0) {
			/*
			 * A sheet that will not load is skipped, not surfaced:
			 * the page is already on screen and readable, and
			 * replacing "Loaded" with a stylesheet error would say
			 * the page failed when it did not.
			 */
			st->css_fetching = 0;
			browser_loader_reset(ld);
			if (browser_css_fetch_next(st) == 0) {
				browser_css_done(st);
			}
			break;
		}
		st->is_loading = 0;
		snprintf(status, sizeof(status), "%s: %s",
			(ld->error[0] != '\0') ? ld->error : "Load failed",
			ld->url);
		browser_status_set(st, status);
		browser_loader_reset(ld);
		break;
	default:
		browser_load_progress(st);
		break;
	}
}

void
browser_ui_init(browser_state_t *st)
{
	if (st == NULL) {
		return;
	}
	strncpy(st->input_url, BROWSER_DEFAULT_URL, sizeof(st->input_url) - 1);
	st->input_url[sizeof(st->input_url) - 1] = '\0';
	strncpy(st->status_msg, "Ready", sizeof(st->status_msg) - 1);
	st->status_msg[sizeof(st->status_msg) - 1] = '\0';
	st->hover_href[0] = '\0';
	st->scroll_y = 0;
	st->max_scroll_y = 0;
	st->images_count = 0;
	st->images_loaded = 0;
	st->page_size_bytes = 0;
	st->progress_kb = 0;
	st->history_count = 0;
	st->history_pos = -1;
	st->pending_url[0] = '\0';
	st->pending_nav = 0;
	st->dirty_flags = BROWSER_DIRTY_ALL;
	st->last_hot_id = 0;
	/*
	 * Starts past the end so an early poll cannot begin a stylesheet fetch
	 * before there is a document to attach one to.
	 */
	st->css_next = BROWSER_MAX_CSS_LINKS;
	st->css_fetching = 0;
	st->css_applied = 0;
	/* Same reason: no document yet, so no image to attach a fetch to. */
	st->img_next = BROWSER_MAX_IMAGES;
	st->img_fetching = 0;
	st->img_url[0] = '\0';
	st->image_count = 0;
	st->caret_next_ms = 0;
}

static void
draw_top_bar(browser_state_t *st)
{
	libg_style_t	style, field_style;
	libg_rect_t	rect;
	uint32_t	tf_res;

	libgGetStyle(st->ui, &style);

	rect.x = 0;
	rect.y = 0;
	rect.width = (int32_t)st->width;
	rect.height = TOP_BAR_H;
	libgFillRect(st->ui, rect, 0xFF2C2C2C);
	libgLine(st->ui, 0, TOP_BAR_H - 1, (int32_t)st->width, TOP_BAR_H - 1,
		0xFF3F3F3F);

	/* Red stop/clear box */
	rect.x = 6;
	rect.y = 5;
	rect.width = 22;
	rect.height = 22;
	if (libgButton(st->ui, ID_STOP_ICON, rect, "X") & LIBG_WIDGET_CLICKED) {
		st->input_url[0] = '\0';
		st->dirty_flags |= BROWSER_DIRTY_HEADER;
	}

	/* Location text field (soft green background Dillo-style) */
	rect.x = 34;
	rect.y = 5;
	rect.width = (int32_t)st->width - 34 - 58;
	rect.height = 22;

	field_style = style;
	field_style.field = 0xFF1C1C1C;
	field_style.field_focus = 0xFF1C1C1C;
	libgSetStyle(st->ui, &field_style);

	tf_res = libgTextField(st->ui, ID_LOCATION, rect,
	    st->input_url, sizeof(st->input_url));
	if (tf_res & LIBG_WIDGET_SUBMIT) {
		browser_navigate(st, st->input_url);
	} else if (tf_res & LIBG_WIDGET_CHANGED) {
		st->dirty_flags |= BROWSER_DIRTY_HEADER;
	}

	libgSetStyle(st->ui, &style);

	/* Go button */
	rect.x = (int32_t)st->width - 50;
	rect.y = 5;
	rect.width = 44;
	rect.height = 22;
	if (libgButton(st->ui, ID_GO, rect, "Go") & LIBG_WIDGET_CLICKED) {
		browser_navigate(st, st->input_url);
	}
}

static void
draw_toolbar(browser_state_t *st)
{
	libg_rect_t rect, box1, box2, b1, b2;
	char img_str[32], page_str[32];
	size_t shown;
	int32_t x, y, btn_h;

	x = 6;
	y = TOP_BAR_H + 4;
	btn_h = TOOLBAR_BTN_H;

	rect.x = 0;
	rect.y = TOP_BAR_H;
	rect.width = (int32_t)st->width;
	rect.height = TOOLBAR_H;
	libgFillRect(st->ui, rect, 0xFF202020);
	libgLine(st->ui, 0, HEADER_TOTAL_H - 1, (int32_t)st->width,
		HEADER_TOTAL_H - 1, 0xFF3F3F3F);

	/* Back */
	rect.x = x;
	rect.y = y;
	rect.width = 54;
	rect.height = btn_h;
	if (libgButton(st->ui, ID_BACK, rect, "< Back") & LIBG_WIDGET_CLICKED) {
		browser_history_back(st);
	}
	x += 58;

	/* Forward */
	rect.x = x;
	rect.y = y;
	rect.width = 54;
	rect.height = btn_h;
	if (libgButton(st->ui, ID_FORW, rect, "Forw >") & LIBG_WIDGET_CLICKED) {
		browser_history_forward(st);
	}
	x += 58;

	/* Home */
	rect.x = x;
	rect.y = y;
	rect.width = 54;
	rect.height = btn_h;
	if (libgButton(st->ui, ID_HOME, rect, "Home") & LIBG_WIDGET_CLICKED) {
		browser_navigate(st, BROWSER_DEFAULT_URL);
	}
	x += 58;

	/* Reload */
	rect.x = x;
	rect.y = y;
	rect.width = 62;
	rect.height = btn_h;
	if (libgButton(st->ui, ID_RELOAD, rect, "Reload") &
		LIBG_WIDGET_CLICKED) {
		browser_navigate(st, st->current_url);
	}
	x += 66;

	/* Stop */
	rect.x = x;
	rect.y = y;
	rect.width = 54;
	rect.height = btn_h;
	if (libgButton(st->ui, ID_STOP, rect, "Stop") & LIBG_WIDGET_CLICKED) {
		/*
		 * Also clears a queued navigation: a click that arrives in the
		 * same frame as Stop would otherwise start the load Stop meant
		 * to cancel.
		 */
		st->pending_nav = 0;
		st->pending_url[0] = '\0';
		browser_loader_abort(&st->loader);
		browser_images_abort(st);
		st->is_loading = 0;
		browser_status_set(st, "Stopped");
	}
	if (st->width < 464) {
		return;
	}

	/* Stats box */
	/*
	 * Stats box.  LibG sizes the two stacked rows from the live font instead
	 * of a fixed 13-pixel step, which used to overlap the label with its
	 * value and clip both once the scalable font replaced the bitmap cell.
	 * The toolbar below grows to match, so the box never spills into it.
	 */
	rect.height = libgLineBoxHeight(st->ui, 0, 2) * 2 + 4;
	rect.x = (int32_t)st->width - 150;
	rect.y = TOP_BAR_H + 4;
	rect.width = 144;
	libgStrokeRoundRect(st->ui, rect, 4, 0xFF3F3F3F);

	box1 = (libg_rect_t){rect.x + 1, rect.y + 1, 70, rect.height - 2};
	box2 = (libg_rect_t){rect.x + 72, rect.y + 1, 71, rect.height - 2};
	libgFillRect(st->ui, box1, 0xFF2C2C2C);
	libgFillRect(st->ui, box2, 0xFF2C2C2C);
	libgLine(st->ui, rect.x + 71, rect.y, rect.x + 71, rect.y + rect.height,
		0xFF3F3F3F);

	snprintf(img_str, sizeof(img_str), "%d of %d", st->images_loaded,
		st->images_count);
	b1 = (libg_rect_t){box1.x + 6, box1.y + 2, box1.width - 8,
		box1.height - 4};
	libgTextPair(st->ui, b1, "Images", img_str, 0xFFC5C5C5, 0xFFFFFFFF, 0);

	/*
	 * While a load runs this shows what has arrived so far, which is the only
	 * visible sign that a slow transfer is still making progress.
	 */
	shown = st->is_loading ? st->loader.response_len : st->page_size_bytes;
	snprintf(page_str, sizeof(page_str), "%u.%u KB",
		(unsigned int)(shown / 1024u),
		(unsigned int)((shown % 1024u) * 10u / 1024u));
	b2 = (libg_rect_t){box2.x + 6, box2.y + 2, box2.width - 8,
		box2.height - 4};
	libgTextPair(st->ui, b2, "Page", page_str, 0xFFC5C5C5, 0xFFFFFFFF, 0);
}

static void
draw_scrollbar(browser_state_t *st, int32_t vx, int32_t vy, int32_t vw,
	int32_t vh)
{
	libg_rect_t	rect;
	uint32_t	res;
	int32_t		content, before;

	(void)vx;
	(void)vw;

	rect.x = (int32_t)st->width - SCROLLBAR_W;
	rect.y = vy;
	rect.width = SCROLLBAR_W;
	rect.height = vh;
	content = vh;
	if (st->layout != NULL && st->layout->content_height > content) {
		content = st->layout->content_height;
	}

	before = st->scroll_y;
	res = libgScrollbar(st->ui, ID_SCROLLBAR, rect, LIBG_SCROLL_VERTICAL,
		vh, content, BROWSER_SCROLL_STEP, &st->scroll_y);

	if ((res & LIBG_WIDGET_CHANGED) != 0 || st->scroll_y != before) {
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
	}
	st->dragging_scrollbar = ((res & LIBG_WIDGET_ACTIVE) != 0);
}

static void
draw_viewport(browser_state_t *st)
{
	libg_rect_t rect;
	int32_t vx, vy, vw, vh;

	vx = 0;
	vy = HEADER_TOTAL_H;
	browser_viewport_size(st, &vw, &vh);
	if (vw <= 0 || vh <= 0) {
		return;
	}

	rect.x = vx;
	rect.y = vy;
	rect.width = vw;
	rect.height = vh;

	libgSetClip(st->ui, rect);
	{
		uint32_t	bg = 0xFFFFFFFFu;

		if (st->layout != NULL && st->layout->has_page_bg != 0) {
			bg = st->layout->page_bg;
		}
		libgFillRect(st->ui, rect, bg);
	}

	if (st->layout != NULL) {
		html_layout_render(st->ui, st->layout, vx, vy, vw, vh,
			st->scroll_y, browser_image_draw, st);
	}
	libgClearClip(st->ui);

	draw_scrollbar(st, vx, vy, vw, vh);
}

static void
draw_status_bar(browser_state_t *st)
{
	libg_rect_t rect, text;
	int32_t y;

	/*
	 * The bar is sized from the text it carries, through the same macro
	 * the viewport maths uses, so the two can never disagree.
	 */
	rect.height = libgLineBoxHeight(st->ui, BROWSER_STATUS_PX, 4);
	y = (int32_t)st->height - rect.height;

	rect.x = 0;
	rect.y = y;
	rect.width = (int32_t)st->width;
	libgFillRect(st->ui, rect, 0xFF2C2C2C);
	libgLine(st->ui, 0, y, (int32_t)st->width, y, 0xFF3F3F3F);

	text = rect;
	text.x = 8;
	text.width -= 16;
	if (st->hover_href[0] != '\0') {
		char link_msg[300];
		snprintf(link_msg, sizeof(link_msg), "Link to: %s",
			st->hover_href);
		libgTextInRect(st->ui, text, link_msg, 0xFF60CDFF,
			BROWSER_STATUS_PX);
	} else {
		libgTextInRect(st->ui, text, st->status_msg, 0xFFFFFFFF,
			BROWSER_STATUS_PX);
	}

	libgLine(st->ui, (int32_t)st->width - 12, (int32_t)st->height - 4,
		(int32_t)st->width - 4, (int32_t)st->height - 12, 0xFF888888);
	libgLine(st->ui, (int32_t)st->width - 8, (int32_t)st->height - 4,
		(int32_t)st->width - 4, (int32_t)st->height - 8, 0xFF888888);
	libgLine(st->ui, (int32_t)st->width - 4, (int32_t)st->height - 4,
		(int32_t)st->width - 4, (int32_t)st->height - 4, 0xFF888888);
}

void
browser_draw(browser_state_t *st)
{
	uint64_t start;
	int profile;

	if (st == NULL || st->ui == NULL || st->dirty_flags == 0) {
		return;
	}
	profile = browser_log_enabled && st->render_debug.id != 0 &&
		  (st->dirty_flags & BROWSER_DIRTY_VIEWPORT) != 0;
	start = profile ? browser_debug_begin(st, "page.draw", 0) : 0;

	libgBeginOverlay(st->ui);

	draw_top_bar(st);
	draw_toolbar(st);
	draw_viewport(st);
	draw_status_bar(st);

	libgPresent(st->ui);
	st->dirty_flags = 0;
	if (profile)
		browser_debug_end(st, "page.draw", start);
}

static uint32_t
get_header_widget_id(const browser_state_t *st, int32_t x, int32_t y)
{
	int32_t	bx;

	if (y < 0 || y >= HEADER_TOTAL_H || x < 0 || x >= (int32_t)st->width) {
		return (0);
	}
	if (y < TOP_BAR_H) {
		if (x >= 6 && x <= 28 && y >= 5 && y <= 27)
			return (ID_STOP_ICON);
		if (x >= 34 && x <= (int32_t)st->width - 58 && y >= 5 &&
			y <= 27)
			return (ID_LOCATION);
		if (x >= (int32_t)st->width - 50 &&
			x <= (int32_t)st->width - 6 && y >= 5 && y <= 27)
			return (ID_GO);
		return (0);
	}
	bx = 6;
	if (x >= bx && x <= bx + 54 && y >= 36 && y <= 64)
		return (ID_BACK);
	bx += 58;
	if (x >= bx && x <= bx + 54 && y >= 36 && y <= 64)
		return (ID_FORW);
	bx += 58;
	if (x >= bx && x <= bx + 54 && y >= 36 && y <= 64)
		return (ID_HOME);
	bx += 58;
	if (x >= bx && x <= bx + 62 && y >= 36 && y <= 64)
		return (ID_RELOAD);
	bx += 66;
	if (x >= bx && x <= bx + 54 && y >= 36 && y <= 64)
		return (ID_STOP);
	return (0);
}

/*
 * USB HID usage codes for the editing keys.  Named because the numbers appear
 * nowhere else in this file and a bare 0x4c in a switch is unreadable.
 */
#define KEY_ESCAPE	0x29
#define KEY_TAB		0x2b
#define KEY_HOME	0x4a
#define KEY_DELETE	0x4c
#define KEY_END		0x4d
#define KEY_RIGHT	0x4f
#define KEY_LEFT	0x50
#define KEY_ENTER	0x28
#define KEY_KP_ENTER	0x58
#define KEY_BACKSPACE	0x2a

/* Byte offsets always point to the start of a UTF-8 scalar. */
static void
browser_ctrl_edit(browser_state_t *st, html_ctrl_box_t *c, size_t at,
	const char *text, size_t size)
{
	char buf[BROWSER_CTRL_VALUE_MAX];
	const char *old;
	size_t len, removed;

	old = html_node_get_attr(c->node, "value");
	if (old == NULL) {
		old = "";
	}
	len = strlen(old);
	if (at > len) {
		at = len;
	}
	removed = text == NULL ? libgUtf8Decode(old + at, NULL) : 0;
	if (size >= sizeof(buf) || len - removed >= sizeof(buf) - size) {
		return;
	}
	memcpy(buf, old, at);
	if (size != 0) {
		memcpy(buf + at, text, size);
	}
	memcpy(buf + at + size, old + at + removed, len - at - removed + 1);
	if (html_node_set_attr(c->node, "value", buf) != 0) {
		return;
	}
	st->layout->caret = at + size;
	st->layout->caret_on = 1;
	st->caret_next_ms = browser_now_ms() + BROWSER_CARET_MS;
	st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
	(void)browser_web_dispatch(st, c->node, "input");
}

static int
browser_ctrl_text(browser_state_t *st, const char *text, size_t size)
{
	html_ctrl_box_t *c;

	if (st->layout == NULL || st->layout->focus == NULL) {
		return (0);
	}
	c = st->layout->focus;
	if (c->kind != HTML_CTRL_TEXT && c->kind != HTML_CTRL_TEXTAREA) {
		return (0);
	}
	browser_ctrl_edit(st, c, st->layout->caret, text, size);
	return (1);
}

/*
 * Submits the form `c` belongs to.
 *
 * A control outside any form, or a form this cannot express as a GET, produces
 * a status message rather than silence: from the user's side a button that does
 * nothing is indistinguishable from one that is broken.
 */
static void
browser_ctrl_submit(browser_state_t *st, html_ctrl_box_t *c)
{
	const html_node_t	*form;
	char			url[BROWSER_MAX_URL];

	form = html_node_form(c->node);
	if (form != NULL &&
		(browser_web_dispatch(st, (html_node_t *)form, "submit") ||
			st->pending_nav))
		return;
	if (form == NULL) {
		browser_status_set(st, "Control is not inside a form");
		return;
	}

	if (html_form_submit_url(form, c->node, url, sizeof(url)) != 0) {
		const char	*m = html_node_get_attr(form, "method");

		browser_status_set(st,
			(m != NULL && strcasecmp(m, "get") != 0)
				? "Cannot submit: POST forms are not supported"
				: "Cannot submit: form is too large");
		return;
	}

	/*
	 * An empty action means "this page", which browser_navigate resolves
	 * against current_url.  A bare "?query" would resolve to the wrong
	 * thing, so the current path is put back in front of it.
	 */
	if (url[0] == '?' || url[0] == '\0') {
		char	combined[BROWSER_MAX_URL];
		size_t	n = 0;

		while (st->current_url[n] != '\0' &&
			st->current_url[n] != '?' &&
			st->current_url[n] != '#' && n + 1 < sizeof(combined)) {
			combined[n] = st->current_url[n];
			n++;
		}
		combined[n] = '\0';
		if (n + strlen(url) + 1 < sizeof(combined)) {
			memcpy(combined + n, url, strlen(url) + 1);
			(void)browser_navigate(st, combined);
			return;
		}
	}

	(void)browser_navigate(st, url);
}

/* True when the key was consumed by a focused page control. */
static int
browser_ctrl_key(browser_state_t *st, uint32_t scancode)
{
	html_ctrl_box_t	*c;
	const char	*val;
	size_t		len;

	if (st->layout == NULL || st->layout->focus == NULL) {
		return (0);
	}
	c = st->layout->focus;
	if (c->kind != HTML_CTRL_TEXT && c->kind != HTML_CTRL_TEXTAREA) {
		return (0);
	}

	val = html_node_get_attr(c->node, "value");
	len = (val != NULL) ? strlen(val) : 0;
	if (st->layout->caret > len) {
		st->layout->caret = len;
	}

	switch (scancode) {
	case KEY_LEFT:
		if (st->layout->caret > 0) {
			st->layout->caret =
				libgUtf8Prev(val, st->layout->caret);
		}
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	case KEY_RIGHT:
		if (st->layout->caret < len) {
			st->layout->caret +=
				libgUtf8Decode(val + st->layout->caret, NULL);
		}
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	case KEY_HOME:
		st->layout->caret = 0;
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	case KEY_END:
		st->layout->caret = len;
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	case KEY_ESCAPE:
	case KEY_TAB:
		/*
		 * Tab drops focus rather than advancing it: there is no focus
		 * order here, and leaving focus put while the key does nothing
		 * traps the user in the field.
		 */
		st->layout->focus = NULL;
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	case KEY_ENTER:
	case KEY_KP_ENTER:
		browser_ctrl_submit(st, c);
		return (1);
	case KEY_BACKSPACE:
		if (st->layout->caret > 0) {
			browser_ctrl_edit(st, c,
				libgUtf8Prev(val, st->layout->caret), NULL, 0);
		}
		return (1);
	case KEY_DELETE:
		browser_ctrl_edit(st, c, st->layout->caret, NULL, 0);
		return (1);
	default:
		break;
	}

	/*
	 * Anything else is swallowed while a field has focus.  Letting it
	 * through would scroll the page with the arrow keys the user is trying
	 * to edit with, and feed characters into the URL bar behind the field.
	 */
	return (1);
}

/*
 * Click on a control: focus a field, toggle a box, or submit.
 *
 * Returns 1 when the click was consumed.  Must be tried before link hit
 * testing - a search box inside an <a> would otherwise navigate away the moment
 * it was clicked.
 */
static int
browser_ctrl_click(browser_state_t *st, int32_t doc_x, int32_t doc_y)
{
	html_ctrl_box_t	*c;

	if (st->layout == NULL) {
		return (0);
	}
	c = html_layout_ctrl_at(st->layout, doc_x, doc_y);
	if (c == NULL) {
		if (st->layout->focus != NULL) {
			st->layout->focus = NULL;
			st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		}
		return (0);
	}

	if (c->disabled != 0) {
		return (1);	/* consumed, but does nothing - as in a browser */
	}

	switch (c->kind) {
	case HTML_CTRL_TEXT:
	case HTML_CTRL_TEXTAREA: {
		const char	*val;
		size_t		len;
		int32_t		adv, off;

		val = html_node_get_attr(c->node, "value");
		len = (val != NULL) ? strlen(val) : 0;
		/*
		 * The advance the field was drawn with, not a constant: the
		 * caret has to land between the same characters the user sees.
		 */
		adv = html_layout_text_width(st->layout, "M", c->font_px);

		st->layout->focus = c;

		/* Caret at the clicked column, clamped to the text length. */
		off = doc_x - (c->rect.x + c->pad_left);
		if (adv <= 0) {
			adv = BROWSER_GLYPH_ADVANCE;
		}
		if (off < 0) {
			off = 0;
		}
		st->layout->caret = (size_t)(off / adv);
		if (st->layout->caret > len) {
			st->layout->caret = len;
		}
		st->layout->caret_on = 1;
		st->caret_next_ms = browser_now_ms() + BROWSER_CARET_MS;
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	}
	case HTML_CTRL_CHECKBOX:
		st->layout->focus = NULL;
		if (html_node_get_attr(c->node, "checked") != NULL) {
			(void)html_node_set_attr(c->node, "checked", NULL);
		} else {
			(void)html_node_set_attr(c->node, "checked", "checked");
		}
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	case HTML_CTRL_RADIO: {
		/*
		 * Radios are exclusive by name within the form, so every
		 * same-named sibling has to be cleared.  Done over the control
		 * list rather than the DOM because that list is already the set
		 * of radios the user can see and click.
		 */
		const char		*name;
		const html_node_t	*form;
		html_ctrl_box_t		*o;

		name = html_node_get_attr(c->node, "name");
		form = html_node_form(c->node);
		st->layout->focus = NULL;
		if (name != NULL) {
			for (o = st->layout->ctrls; o != NULL; o = o->next) {
				const char	*on;

				if (o->kind != HTML_CTRL_RADIO) {
					continue;
				}
				on = html_node_get_attr(o->node, "name");
				if (on == NULL || strcmp(on, name) != 0) {
					continue;
				}
				if (html_node_form(o->node) != form) {
					continue;
				}
				(void)html_node_set_attr(o->node, "checked",
					NULL);
			}
		}
		(void)html_node_set_attr(c->node, "checked", "checked");
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	}
	case HTML_CTRL_SUBMIT:
		st->layout->focus = NULL;
		browser_ctrl_submit(st, c);
		return (1);
	case HTML_CTRL_BUTTON:
	case HTML_CTRL_SELECT:
	default:
		/*
		 * A plain button's behaviour is script, and a dropdown needs a
		 * popup neither LibG nor this UI has.  Both take focus away and
		 * are otherwise inert, which at least tells the user the click
		 * landed.
		 */
		st->layout->focus = NULL;
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (1);
	}
}

void
browser_handle_event(browser_state_t *st, const sprot_event_t *event)
{
	struct srapi_input_event srapi_ev;
	const char *link;
	uint32_t wid;
	int32_t mx, my, vy, vw, vh, doc_x, doc_y;
	int pressed;

	if (st == NULL || event == NULL) {
		return;
	}

	if (event->kind == SPROT_EVENT_SURFACE_CLOSE ||
		event->kind == SPROT_EVENT_DISCONNECT) {
		st->running = 0;
		return;
	}
	if (event->kind == SPROT_EVENT_SURFACE_CONFIGURE) {
		if (event->object_id == sprot_surface_id(st->surface) &&
			event->u.configure.width != 0 &&
			event->u.configure.height != 0) {
			st->resize_width = event->u.configure.width;
			st->resize_height = event->u.configure.height;
			st->resize_pending = 1;
			st->dirty_flags = BROWSER_DIRTY_ALL;
		}
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
		event->kind == SPROT_EVENT_POINTER_ENTER ||
		event->kind == SPROT_EVENT_POINTER_BUTTON ||
		event->kind == SPROT_EVENT_POINTER_AXIS ||
		event->kind == SPROT_EVENT_KEY ||
		event->kind == SPROT_EVENT_TEXT) {
		/* Hit tests use the geometry preceding this input. */
		browser_apply_resize(st);
		if (!st->running) {
			return;
		}
	}

	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
		event->kind == SPROT_EVENT_POINTER_ENTER) {
		mx = event->u.pointer_motion.x;
		my = event->u.pointer_motion.y;
		st->mouse_x = mx;
		st->mouse_y = my;

		memset(&srapi_ev, 0, sizeof(srapi_ev));
		srapi_ev.type = SRAPI_INPUT_MOUSE;
		srapi_ev.flags = SRAPI_MOUSE_MOVE | SRAPI_MOUSE_ABSOLUTE;
		srapi_ev.x = mx;
		srapi_ev.y = my;
		srapi_ev.buttons = st->mouse_buttons;
		libgHandleInput(st->ui, &srapi_ev);

		vy = HEADER_TOTAL_H;
		browser_viewport_size(st, &vw, &vh);

		if (st->dragging_scrollbar != 0) {
			st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
			return;
		}

		if (my >= vy && my < vy + vh && mx >= 0 && mx < vw) {
			doc_x = mx;
			doc_y = my - vy + st->scroll_y;
			link = html_layout_hit_test(st->layout, doc_x, doc_y);
			if (link != NULL) {
				if (strcmp(st->hover_href, link) != 0) {
					strncpy(st->hover_href, link,
						sizeof(st->hover_href) - 1);
					st->hover_href[sizeof(st->hover_href) -
						       1] = '\0';
					st->dirty_flags |= BROWSER_DIRTY_STATUS;
				}
			} else if (st->hover_href[0] != '\0') {
				st->hover_href[0] = '\0';
				st->dirty_flags |= BROWSER_DIRTY_STATUS;
			}
		} else {
			if (st->hover_href[0] != '\0') {
				st->hover_href[0] = '\0';
				st->dirty_flags |= BROWSER_DIRTY_STATUS;
			}
			wid = get_header_widget_id(st, mx, my);
			if (wid != st->last_hot_id) {
				st->last_hot_id = wid;
				st->dirty_flags |= BROWSER_DIRTY_HEADER;
			}
		}
		return;
	}

	if (event->kind == SPROT_EVENT_POINTER_BUTTON) {
		mx = st->mouse_x;
		my = st->mouse_y;
		pressed = event->u.pointer_button.state ==
			  SPROT_BUTTON_STATE_PRESSED;

		memset(&srapi_ev, 0, sizeof(srapi_ev));
		srapi_ev.type = SRAPI_INPUT_MOUSE;
		srapi_ev.flags = SRAPI_MOUSE_BUTTON | SRAPI_MOUSE_ABSOLUTE;
		srapi_ev.x = mx;
		srapi_ev.y = my;
		if (event->u.pointer_button.button == SRAPI_MOUSE_LEFT) {
			st->mouse_buttons = pressed ? SRAPI_MOUSE_LEFT : 0;
		}
		srapi_ev.buttons = st->mouse_buttons;
		libgHandleInput(st->ui, &srapi_ev);

		vy = HEADER_TOTAL_H;
		browser_viewport_size(st, &vw, &vh);

		if (pressed && my >= vy && my < vy + vh && mx >= 0 && mx < vw) {
			doc_x = mx;
			doc_y = my - vy + st->scroll_y;

			if (browser_web_click(st, doc_x, doc_y) ||
				st->pending_nav) {
				return;
			}

			/* Controls first: one inside an <a> must not navigate. */
			if (browser_ctrl_click(st, doc_x, doc_y) != 0) {
				return;
			}
			link = html_layout_hit_test(st->layout, doc_x, doc_y);
			if (link != NULL) {
				browser_navigate(st, link);
				return;
			}
		}

		if (my < HEADER_TOTAL_H) {
			st->dirty_flags |= BROWSER_DIRTY_HEADER;
		} else {
			st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		}
		return;
	}

	if (event->kind == SPROT_EVENT_POINTER_AXIS) {
		if (event->u.pointer_axis.dy > 0) {
			st->scroll_y -= 48;
			if (st->scroll_y < 0) {
				st->scroll_y = 0;
			}
		} else if (event->u.pointer_axis.dy < 0) {
			st->scroll_y += 48;
			if (st->scroll_y > st->max_scroll_y) {
				st->scroll_y = st->max_scroll_y;
			}
		}
		st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return;
	}

	if (event->kind == SPROT_EVENT_TEXT) {
		if (!browser_ctrl_text(st, event->u.text.utf8,
			    event->u.text.length)) {
			(void)libgHandleText(st->ui, event->u.text.utf8,
				event->u.text.length);
			st->dirty_flags |= BROWSER_DIRTY_HEADER;
		}
		return;
	}

	if (event->kind == SPROT_EVENT_KEY) {
		pressed = event->u.key.state == SPROT_KEY_STATE_PRESSED;

		/*
		 * A focused page field claims the keyboard before the scroll
		 * keys and before LibG's URL bar.  Both would otherwise act on
		 * the same keystroke: typing in a search box would scroll the
		 * page and edit the location field at the same time.
		 */
		if (pressed &&
			browser_ctrl_key(st, event->u.key.scancode) != 0) {
			return;
		}
		if (pressed) {
			if (event->u.key.scancode == 0x51) { /* Down arrow */
				st->scroll_y += 24;
				if (st->scroll_y > st->max_scroll_y) {
					st->scroll_y = st->max_scroll_y;
				}
				st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
				return;
			} else if (event->u.key.scancode ==
				   0x52) { /* Up arrow */
				st->scroll_y -= 24;
				if (st->scroll_y < 0) {
					st->scroll_y = 0;
				}
				st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
				return;
			} else if (event->u.key.scancode ==
				   0x4e) { /* Page Down */
				st->scroll_y += 200;
				if (st->scroll_y > st->max_scroll_y) {
					st->scroll_y = st->max_scroll_y;
				}
				st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
				return;
			} else if (event->u.key.scancode ==
				   0x4b) { /* Page Up */
				st->scroll_y -= 200;
				if (st->scroll_y < 0) {
					st->scroll_y = 0;
				}
				st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
				return;
			}
		}

		memset(&srapi_ev, 0, sizeof(srapi_ev));
		srapi_ev.type = SRAPI_INPUT_KEYBOARD;
		srapi_ev.flags = pressed ? SRAPI_KEY_PRESS : SRAPI_KEY_RELEASE;
		srapi_ev.key = event->u.key.scancode;
		srapi_ev.mods = event->u.key.modifiers;
		libgHandleInput(st->ui, &srapi_ev);
		st->dirty_flags |= BROWSER_DIRTY_HEADER;
		return;
	}
}
