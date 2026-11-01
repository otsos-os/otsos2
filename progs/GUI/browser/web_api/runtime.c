/* !DEFINES!
$define %type browser_web as per-navigation JavaScript execution context
$define %func browser_web_resize as procedure with args browser_state_t *
*/
/* !SPACE!
$space %internal web_console, web_timeout, web_interval, web_clear_timer
$space %export browser_web_init, browser_web_free, browser_web_scripts
$space %export browser_web_script_response, browser_web_tick
$space %export browser_web_loaded, web_report, web_runtime_install
$space %export browser_web_resize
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

#include "web_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void
web_report(browser_web *web)
{
	char message[256];

	snprintf(message, sizeof(message), "JavaScript: %s", js_error(web->vm));
	browser_status_set(web->st, message);
	fprintf(stderr, "%s\n", message);
}

static js_value
web_console(js_vm *vm, js_value self, int argc, const js_value *argv,
	    void *userdata)
{
	const char *text;
	int i;

	(void)self;
	(void)userdata;
	fprintf(stderr, "[JS]");
	for (i = 0; i < argc; i++) {
		text = js_to_string(vm, argv[i]);
		if (text == NULL)
			break;
		fprintf(stderr, " %s", text);
	}
	fprintf(stderr, "\n");
	return (js_undefined());
}

static js_value
web_add_timer(js_vm *vm, int argc, const js_value *argv, browser_web *web,
	      int repeating)
{
	double delay;
	unsigned i;
	int j;

	if (argc == 0 || !js_is_callable(argv[0])) {
		js_throw(vm, "TypeError: timer needs a function callback");
		return (js_undefined());
	}
	if (argc > 10) {
		js_throw(vm, "RangeError: too many timer arguments");
		return (js_undefined());
	}
	delay = argc > 1 ? js_to_number(vm, argv[1]) : 0;
	if (!(delay >= 0))
		delay = 0;
	if (delay > 86400000)
		delay = 86400000;
	if (repeating && delay < 4)
		delay = 4;
	for (i = 0; i < WEB_MAX_TIMERS; i++) {
		if (web->timers[i].id != 0)
			continue;
		web->timers[i].id = ++web->next_timer;
		if (web->timers[i].id == 0)
			web->timers[i].id = ++web->next_timer;
		web->timers[i].callback = argv[0];
		web->timers[i].due = browser_now_ms() + (uint64_t)delay;
		web->timers[i].interval = repeating ? (uint64_t)delay : 0;
		web->timers[i].argc = argc > 2 ? argc - 2 : 0;
		for (j = 2; j < argc; j++)
			web->timers[i].args[j - 2] = argv[j];
		return (js_number(web->timers[i].id));
	}
	js_throw(vm, "RangeError: timer limit exceeded");
	return (js_undefined());
}

static js_value
web_timeout(js_vm *vm, js_value self, int argc, const js_value *argv,
	    void *userdata)
{
	(void)self;
	return (web_add_timer(vm, argc, argv, userdata, 0));
}

static js_value
web_interval(js_vm *vm, js_value self, int argc, const js_value *argv,
	     void *userdata)
{
	(void)self;
	return (web_add_timer(vm, argc, argv, userdata, 1));
}

static js_value
web_clear_timer(js_vm *vm, js_value self, int argc, const js_value *argv,
		void *userdata)
{
	browser_web *web;
	double id;
	unsigned i;

	(void)self;
	web = userdata;
	id = argc > 0 ? js_to_number(vm, argv[0]) : 0;
	for (i = 0; i < WEB_MAX_TIMERS; i++) {
		if ((double)web->timers[i].id == id)
			web->timers[i].id = 0;
	}
	return (js_undefined());
}

static int
web_location_get(js_vm *vm, void *userdata, const char *key, js_value *out)
{
	browser_web *web;
	char host[BROWSER_MAX_HOST], path[BROWSER_MAX_PATH],
	    buf[BROWSER_MAX_URL];
	int port, https;

	web = userdata;
	if (strcmp(key, "href") == 0) {
		*out = js_string(vm, web->st->current_url);
		return (1);
	}
	if (browser_url_parse(web->st->current_url, host, sizeof(host), &port,
			      path, sizeof(path), &https) != 0)
		return (0);
	if (strcmp(key, "hostname") == 0)
		*out = js_string(vm, host);
	else if (strcmp(key, "pathname") == 0) {
		if (strchr(path, '?'))
			*strchr(path, '?') = '\0';
		*out = js_string(vm, path);
	} else if (strcmp(key, "protocol") == 0)
		*out = js_string(vm, https ? "https:" : "http:");
	else if (strcmp(key, "host") == 0) {
		if (port == (https ? 443 : 80))
			snprintf(buf, sizeof(buf), "%s", host);
		else
			snprintf(buf, sizeof(buf), "%s:%d", host, port);
		*out = js_string(vm, buf);
	} else
		return (0);
	return (1);
}

static int
web_location_set(js_vm *vm, void *userdata, const char *key, js_value value)
{
	browser_web *web;
	const char *url;

	if (strcmp(key, "href") != 0)
		return (0);
	web = userdata;
	url = js_to_string(vm, value);
	if (url == NULL)
		return (-1);
	browser_navigate(web->st, url);
	return (1);
}

static const js_host_ops web_location_ops = {.get = web_location_get,
					     .set = web_location_set};

static js_value
web_location_assign(js_vm *vm, js_value self, int argc, const js_value *argv,
		    void *userdata)
{
	(void)self;
	if (argc > 0)
		web_location_set(vm, userdata, "href", argv[0]);
	return (js_undefined());
}

void
web_runtime_install(browser_web *web)
{
	js_value global, console, navigator, languages;
	const char *locale;
	char language[32];
	size_t i;

	global = js_global(web->vm);
	js_set(web->vm, global, "window", global);
	js_set(web->vm, global, "self", global);
	js_set(web->vm, global, "globalThis", global);
	console = js_new_object(web->vm);
	js_set(web->vm, console, "log",
	       js_new_native(web->vm, web_console, web));
	js_set(web->vm, console, "warn",
	       js_new_native(web->vm, web_console, web));
	js_set(web->vm, console, "error",
	       js_new_native(web->vm, web_console, web));
	js_set(web->vm, global, "console", console);
	navigator = js_new_object(web->vm);
	js_set(web->vm, navigator, "userAgent",
	       js_string(web->vm, "OTSOS Dillo/0.2 LibJS/0.1"));
	locale = getenv("LANG");
	i = 0;
	if (locale != NULL) {
		while (locale[i] && locale[i] != '.' && locale[i] != '@' &&
		       i + 1 < sizeof(language)) {
			language[i] = locale[i] == '_' ? '-' : locale[i];
			i++;
		}
	}
	language[i] = '\0';
	if (i < 2 || strcmp(language, "POSIX") == 0)
		strcpy(language, "en");
	languages = js_new_array(web->vm);
	js_array_push(web->vm, languages, js_string(web->vm, language));
	js_set(web->vm, navigator, "language", js_string(web->vm, language));
	js_set(web->vm, navigator, "languages", languages);
	js_set(web->vm, navigator, "platform",
	       js_string(web->vm, "OTSOS x86_64"));
	js_set(web->vm, global, "navigator", navigator);
	web->location = js_new_host(web->vm, &web_location_ops, web);
	js_set(web->vm, web->location, "assign",
	       js_new_native(web->vm, web_location_assign, web));
	js_set(web->vm, global, "location", web->location);
	browser_web_resize(web->st);
	js_set(web->vm, global, "setTimeout",
	       js_new_native(web->vm, web_timeout, web));
	js_set(web->vm, global, "setInterval",
	       js_new_native(web->vm, web_interval, web));
	js_set(web->vm, global, "clearTimeout",
	       js_new_native(web->vm, web_clear_timer, web));
	js_set(web->vm, global, "clearInterval",
	       js_new_native(web->vm, web_clear_timer, web));
	web_events_install(web, global);
	web_event_constructors(web);
}

static double
web_wall_ms(void *userdata)
{
	struct api_timeinfo time;

	(void)userdata;
	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0)
		return (__builtin_nan(""));
	return ((double)time.wall_sec * 1000.0 +
	    (double)time.wall_nsec / 1000000.0);
}

int
browser_web_init(browser_state_t *st)
{
	browser_web *web;
	js_options options;
	html_node_t *node;
	unsigned visited;

	if (st->doc == NULL)
		return (-1);
	web = calloc(1, sizeof(*web));
	if (web == NULL)
		return (-1);
	web->st = st;
	memset(&options, 0, sizeof(options));
	options.now_ms = web_wall_ms;
	web->vm = js_create(&options);
	if (web->vm == NULL) {
		free(web);
		return (-1);
	}
	st->web = web;
	web_dom_install(web);
	web_runtime_install(web);
	visited = 0;
	for (node = st->doc->root; node && ++visited <= BROWSER_MAX_NODES;
	     node = web_next(node, st->doc->root)) {
		if (node->tag == HTML_TAG_NOSCRIPT)
			html_node_set_attr(node, "hidden", "");
		if (node->tag == HTML_TAG_SCRIPT &&
		    web->script_count < WEB_MAX_SCRIPTS) {
			web->scripts[web->script_count++] = node;
		}
	}
	if (js_error(web->vm)[0] != '\0') {
		web_report(web);
		browser_web_free(st);
		return (-1);
	}
	return (0);
}

void
browser_web_free(browser_state_t *st)
{
	browser_web *web;
	web_node *node, *next_node;
	web_owned *owned, *next_owned;
	web_event *event, *next_event;

	web = st->web;
	if (web == NULL)
		return;
	/* Decide roots before freeing any tree, so descendants stay inspectable. */
	for (owned = web->owned; owned; owned = owned->next) {
		owned->root = owned->node->parent == NULL;
	}
	for (owned = web->owned; owned; owned = next_owned) {
		next_owned = owned->next;
		if (owned->root)
			html_node_free(owned->node);
		free(owned);
	}
	for (node = web->nodes; node; node = next_node) {
		next_node = node->next;
		free(node);
	}
	js_destroy(web->vm);
	for (event = web->events; event; event = next_event) {
		next_event = event->next;
		free(event);
	}
	free(web->external_css);
	free(web);
	st->web = NULL;
}

static void
web_run_script(browser_web *web, const char *source, size_t length,
	       const char *name)
{
	uint64_t start;
	int result;

	if (length > WEB_MAX_SCRIPT_BYTES - web->script_bytes) {
		js_throw(web->vm,
			 "RangeError: page script size limit exceeded");
		web_report(web);
		return;
	}
	web->script_bytes += length;
	start = browser_debug_begin(web->st, "js.eval", length);
	result = js_eval(web->vm, source, length, name, NULL);
	browser_debug_end(web->st, "js.eval", start);
	if (result != 0)
		web_report(web);
}

int
browser_web_scripts(browser_state_t *st)
{
	browser_web *web;
	html_node_t *node;
	const char *type, *src, *base;
	char url[BROWSER_MAX_URL];

	web = st->web;
	if (web == NULL || web->ready || web->fetching)
		return (web != NULL && web->fetching);
	while (web->script_index < web->script_count && !st->pending_nav) {
		node = web->scripts[web->script_index++];
		type = html_node_get_attr(node, "type");
		if (type != NULL && *type != '\0' &&
		    strcasecmp(type, "text/javascript") != 0 &&
		    strcasecmp(type, "application/javascript") != 0)
			continue;
		src = html_node_get_attr(node, "src");
		if (src != NULL && *src != '\0') {
			base = st->doc->base_url != NULL ? st->doc->base_url
							 : st->current_url;
			browser_url_resolve(base, src, url, sizeof(url));
			browser_loader_reset(&st->loader);
			if (browser_loader_start(&st->loader, url) == 0) {
				web->fetching = 1;
				st->is_loading = 1;
				return (1);
			}
		} else if (node->text != NULL) {
			web_run_script(web, node->text, strlen(node->text),
				       st->current_url);
		}
	}
	if (!st->pending_nav) {
		web->ready = 1;
		web_dispatch(web, web->document, "DOMContentLoaded", 1);
		if (web->dirty) {
			web_rebuild_css(web);
			browser_relayout(st);
			web->dirty = 0;
		}
	}
	return (0);
}

void
browser_web_script_response(browser_state_t *st, int success)
{
	browser_web *web;
	browser_loader_t *loader;
	size_t offset, length;
	int status;

	web = st->web;
	if (web == NULL)
		return;
	web->fetching = 0;
	loader = &st->loader;
	status = success ? browser_http_status(loader->response,
					       loader->response_len)
			 : 0;
	if (status >= 200 && status < 300) {
		offset = browser_http_body_offset(loader->response,
						  loader->response_len);
		if (offset <= loader->response_len) {
			length = loader->response_len - offset;
			web_run_script(web, loader->response + offset, length,
				       loader->url);
		}
	} else {
		fprintf(stderr, "[JS] Script load failed: %s\n", loader->url);
	}
}

int
browser_web_script_pending(const browser_state_t *st)
{
	return (st->web != NULL && st->web->fetching);
}

void
browser_web_resize(browser_state_t *st)
{
	js_value global;
	browser_web *web;
	int32_t width, height;

	web = st->web;
	if (web == NULL) {
		return;
	}
	browser_viewport_size(st, &width, &height);
	global = js_global(web->vm);
	/* innerWidth includes the page scrollbar and excludes chrome. */
	js_set(web->vm, global, "innerWidth", js_number(st->width));
	js_set(web->vm, global, "innerHeight", js_number(height));
	if (web->ready && !st->pending_nav) {
		(void)web_dispatch(web, global, "resize", 0);
	}
}

void
browser_web_loaded(browser_state_t *st)
{
	if (st->web != NULL && st->web->ready && !st->web->loaded &&
	    !st->pending_nav) {
		st->web->loaded = 1;
		web_dispatch(st->web, js_global(st->web->vm), "load", 0);
	}
}

void
browser_web_tick(browser_state_t *st)
{
	browser_web *web;
	web_timer timer;
	uint64_t now;
	uint32_t cutoff;
	unsigned i, fired;

	web = st->web;
	if (web == NULL || st->pending_nav)
		return;
	now = browser_now_ms();
	cutoff = web->next_timer;
	fired = 0;
	if (web->ready) {
		js_begin_task(web->vm);
		for (i = 0; i < WEB_MAX_TIMERS && fired < 8 && !st->pending_nav;
		     i++) {
			if (web->timers[i].id == 0 ||
			    web->timers[i].id > cutoff ||
			    web->timers[i].due > now)
				continue;
			timer = web->timers[i];
			if (timer.interval != 0)
				web->timers[i].due = now + timer.interval;
			else
				web->timers[i].id = 0;
			if (js_call(web->vm, timer.callback, js_global(web->vm),
				    timer.argc, timer.args, NULL) != 0) {
				web_report(web);
				if (web->timers[i].id == timer.id)
					web->timers[i].id = 0;
				if (js_clear_exception(web->vm) != 0)
					break;
			}
			fired++;
		}
		js_end_task(web->vm);
	}
	if (web->dirty) {
		web_rebuild_css(web);
		browser_relayout(st);
		web->dirty = 0;
	}
}

int
browser_web_append_css(browser_state_t *st, const char *text, size_t length)
{
	browser_web *web;
	char *grown;

	web = st->web;
	if (web == NULL)
		return (html_doc_append_css(st->doc, text, length));
	if (web->external_css_length >= BROWSER_MAX_CSS_BYTES ||
	    length >= BROWSER_MAX_CSS_BYTES - web->external_css_length)
		return (-1);
	grown =
	    realloc(web->external_css, web->external_css_length + length + 2);
	if (grown == NULL)
		return (-1);
	web->external_css = grown;
	memcpy(grown + web->external_css_length, text, length);
	web->external_css_length += length;
	grown[web->external_css_length++] = '\n';
	grown[web->external_css_length] = '\0';
	web_rebuild_css(web);
	return (0);
}

void
web_rebuild_css(browser_web *web)
{
	html_node_t *node, *part;
	char *text;
	size_t used, length;
	uint64_t start;
	unsigned visited;

	start = browser_debug_begin(web->st, "css.collect", 0);
	text = malloc(BROWSER_MAX_CSS_BYTES + 1);
	if (text == NULL) {
		browser_debug_end(web->st, "css.collect", start);
		return;
	}
	used = 0;
	visited = 0;
	for (node = web->st->doc->root; node && ++visited <= BROWSER_MAX_NODES;
	     node = web_next(node, web->st->doc->root)) {
		if (node->tag != HTML_TAG_STYLE)
			continue;
		for (part = node; part; part = web_next(part, node)) {
			if (part->text == NULL)
				continue;
			length = strlen(part->text);
			if (used + length + 1 > BROWSER_MAX_CSS_BYTES) {
				free(text);
				browser_debug_end(web->st, "css.collect", start);
				return;
			}
			memcpy(text + used, part->text, length);
			used += length;
		}
		if (used >= BROWSER_MAX_CSS_BYTES) {
			free(text);
			browser_debug_end(web->st, "css.collect", start);
			return;
		}
		text[used++] = '\n';
	}
	if (web->external_css_length > BROWSER_MAX_CSS_BYTES - used) {
		free(text);
		browser_debug_end(web->st, "css.collect", start);
		return;
	}
	if (web->external_css != NULL)
		memcpy(text + used, web->external_css,
		       web->external_css_length);
	used += web->external_css_length;
	text[used] = '\0';
	free(web->st->doc->stylesheet);
	web->st->doc->stylesheet = text;
	browser_debug_end(web->st, "css.collect", start);
}
