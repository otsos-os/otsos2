/* !DEFINES!
$define %type web_node as stable DOM wrapper
$define %type browser_web as per-document runtime and resources
*/
/* !SPACE!
$space %internal web_node, web_listener, web_timer, web_owned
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

#ifndef _BROWSER_WEB_INTERNAL_H
#define _BROWSER_WEB_INTERNAL_H

#include "web_api.h"
#include <css.h>

#define WEB_MAX_NODES 4096
#define WEB_MAX_LISTENERS 256
#define WEB_MAX_TIMERS 64
#define WEB_MAX_SCRIPTS 32
#define WEB_MAX_SCRIPT_BYTES (1024u * 1024u)
#define WEB_MAX_DOM_BYTES (1024u * 1024u)

typedef struct web_node {
	struct web_node *next;
	struct browser_web *web;
	html_node_t *node;
	js_value value, style, classes;
	js_value dataset;
} web_node;

typedef struct web_listener {
	js_value target, callback;
	char type[32];
	int active;
	int capture, once, passive;
	uint32_t serial;
} web_listener;

typedef struct web_event {
	struct web_event *next;
	struct browser_web *web;
	js_value value, target, current, detail;
	char type[32];
	int bubbles, cancelable, prevented, stopped, immediate;
	int phase, passive, dispatching;
} web_event;

typedef struct web_timer {
	js_value callback;
	js_value args[8];
	uint64_t due, interval;
	uint32_t id;
	int argc;
} web_timer;

typedef struct web_owned {
	struct web_owned *next;
	html_node_t *node;
	int root;
} web_owned;

typedef struct browser_web {
	web_listener listeners[WEB_MAX_LISTENERS];
	web_timer timers[WEB_MAX_TIMERS];
	js_vm *vm;
	browser_state_t *st;
	web_node *nodes;
	web_owned *owned;
	web_event *events;
	js_value document, location, element_proto;
	char *external_css;
	size_t external_css_length;
	html_node_t *scripts[WEB_MAX_SCRIPTS];
	unsigned node_count, owned_count, script_count, script_index;
	unsigned event_count;
	uint32_t next_timer;
	uint32_t next_listener;
	size_t dom_bytes, script_bytes;
	int fetching, ready, loaded, dirty, dispatching;
} browser_web;

extern const js_host_ops web_node_ops;
extern const css_node_iface_t web_css_iface;
js_value
web_wrap(browser_web *web, html_node_t *node);
int
web_own(browser_web *web, html_node_t *node);
void
web_dirty(browser_web *web);
void
web_dom_install(browser_web *web);
void
web_events_install(browser_web *web, js_value target);
void
web_event_constructors(browser_web *web);
void
web_runtime_install(browser_web *web);
void
web_report(browser_web *web);
int
web_dispatch(browser_web *web, js_value target, const char *type, int bubble);
html_node_t *
web_next(html_node_t *node, html_node_t *root);
int
web_dom_budget(browser_web *web, size_t bytes);
int
web_set_text(browser_web *web, html_node_t *node, const char *text);
int
web_clear_children(browser_web *web, html_node_t *node);
void
web_mutation_install(browser_web *web, js_value target);
void
web_dataset_install(web_node *node);
int
web_is_fragment(const html_node_t *node);
int
web_insert(browser_web *web, html_node_t *parent, html_node_t *node,
	   html_node_t *reference);
void
web_rebuild_css(browser_web *web);

#endif
