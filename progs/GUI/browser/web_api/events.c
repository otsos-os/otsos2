/* !DEFINES!
$define %type web_event as event propagation and cancellation state
*/
/* !SPACE!
$space %export web_events_install, web_event_constructors, web_dispatch
$space %export browser_web_dispatch, browser_web_click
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

static int
web_same(js_value a, js_value b)
{
	return (a.type == JS_OBJECT && b.type == JS_OBJECT &&
		a.u.object == b.u.object);
}

static int
web_event_get(js_vm *vm, void *data, const char *key, js_value *out)
{
	web_event *e;

	e = data;
	if (strcmp(key, "type") == 0)
		*out = js_string(vm, e->type);
	else if (strcmp(key, "target") == 0)
		*out = e->target;
	else if (strcmp(key, "currentTarget") == 0)
		*out = e->current;
	else if (strcmp(key, "detail") == 0)
		*out = e->detail;
	else if (strcmp(key, "eventPhase") == 0)
		*out = js_number(e->phase);
	else if (strcmp(key, "bubbles") == 0)
		*out = js_bool(e->bubbles);
	else if (strcmp(key, "cancelable") == 0)
		*out = js_bool(e->cancelable);
	else if (strcmp(key, "defaultPrevented") == 0)
		*out = js_bool(e->prevented);
	else if (strcmp(key, "cancelBubble") == 0)
		*out = js_bool(e->stopped);
	else if (strcmp(key, "returnValue") == 0)
		*out = js_bool(!e->prevented);
	else if (strcmp(key, "isTrusted") == 0)
		*out = js_bool(0);
	else
		return (0);
	return (1);
}

static int
web_event_set(js_vm *vm, void *data, const char *key, js_value value)
{
	web_event *e;
	js_value ignored;

	e = data;
	if (strcmp(key, "cancelBubble") == 0) {
		if (js_truthy(value))
			e->stopped = 1;
		return (1);
	}
	if (strcmp(key, "returnValue") == 0) {
		if (!js_truthy(value) && e->cancelable && !e->passive)
			e->prevented = 1;
		return (1);
	}
	return (web_event_get(vm, data, key, &ignored));
}

static const js_host_ops web_event_ops = {.get = web_event_get,
					  .set = web_event_set};

static js_value
web_event_method(js_vm *vm, js_value self, int argc, const js_value *argv,
		 void *userdata)
{
	web_event *e;
	int op;

	(void)argc;
	(void)argv;
	e = js_host_data(self, &web_event_ops);
	if (e == NULL) {
		js_throw(vm, "TypeError: Event receiver required");
		return (js_undefined());
	}
	op = (int)(intptr_t)userdata;
	if (op == 0) {
		if (e->cancelable && !e->passive)
			e->prevented = 1;
	} else {
		e->stopped = 1;
		if (op == 2)
			e->immediate = 1;
	}
	return (js_undefined());
}

static web_event *
web_event_create(browser_web *web, const char *type, int bubbles,
		 int cancelable, js_value detail)
{
	web_event *e;

	if (strlen(type) >= sizeof(e->type) || web->event_count >= 2048) {
		js_throw(web->vm, "RangeError: event type or allocation limit");
		return (NULL);
	}
	e = calloc(1, sizeof(*e));
	if (e == NULL) {
		js_throw(web->vm, "Out of memory creating Event");
		return (NULL);
	}
	e->next = web->events;
	web->events = e;
	web->event_count++;
	e->web = web;
	strcpy(e->type, type);
	e->bubbles = bubbles;
	e->cancelable = cancelable;
	e->target = e->current = js_null();
	e->detail = detail;
	e->value = js_new_host(web->vm, &web_event_ops, e);
	js_set(web->vm, e->value, "preventDefault",
	       js_new_native(web->vm, web_event_method, (void *)(intptr_t)0));
	js_set(web->vm, e->value, "stopPropagation",
	       js_new_native(web->vm, web_event_method, (void *)(intptr_t)1));
	js_set(web->vm, e->value, "stopImmediatePropagation",
	       js_new_native(web->vm, web_event_method, (void *)(intptr_t)2));
	return (e);
}

static js_value
web_event_constructor(js_vm *vm, js_value self, int argc, const js_value *argv,
		      void *userdata)
{
	web_event *e;
	js_value options, detail;
	const char *type;
	int bubbles, cancelable;

	(void)self;
	if (argc == 0) {
		js_throw(vm, "TypeError: Event needs a type");
		return (js_undefined());
	}
	type = js_to_string(vm, argv[0]);
	if (type == NULL)
		return (js_undefined());
	options = argc > 1 ? argv[1] : js_undefined();
	bubbles = cancelable = 0;
	detail = js_null();
	if (options.type == JS_OBJECT) {
		bubbles = js_truthy(js_get(vm, options, "bubbles"));
		cancelable = js_truthy(js_get(vm, options, "cancelable"));
		detail = js_get(vm, options, "detail");
		if (detail.type == JS_UNDEFINED)
			detail = js_null();
	}
	e = web_event_create(userdata, type, bubbles, cancelable, detail);
	return (e != NULL ? e->value : js_undefined());
}

void
web_event_constructors(browser_web *web)
{
	js_value constructor, global;

	global = js_global(web->vm);
	constructor = js_new_native(web->vm, web_event_constructor, web);
	js_set(web->vm, global, "Event", constructor);
	js_set(web->vm, global, "CustomEvent", constructor);
}

static int
web_capture(js_vm *vm, int argc, const js_value *argv)
{
	return (argc > 2 && (argv[2].type == JS_OBJECT
				 ? js_truthy(js_get(vm, argv[2], "capture"))
				 : js_truthy(argv[2])));
}

static js_value
web_listen(js_vm *vm, js_value self, int argc, const js_value *argv,
	   void *userdata)
{
	browser_web *web;
	web_listener *l;
	const char *type;
	js_value callback;
	unsigned i, free_slot;
	int capture;

	web = userdata;
	if (argc < 2 || argv[1].type == JS_NULL || argv[1].type == JS_UNDEFINED)
		return (js_undefined());
	callback = argv[1];
	if (!js_is_callable(callback) &&
	    (callback.type != JS_OBJECT ||
	     !js_is_callable(js_get(vm, callback, "handleEvent")))) {
		js_throw(vm, "TypeError: addEventListener needs a callback");
		return (js_undefined());
	}
	capture = web_capture(vm, argc, argv);
	type = js_to_string(vm, argv[0]);
	if (type == NULL)
		return (js_undefined());
	if (strlen(type) >= sizeof(web->listeners[0].type)) {
		js_throw(vm, "RangeError: event type too long");
		return (js_undefined());
	}
	free_slot = WEB_MAX_LISTENERS;
	for (i = 0; i < WEB_MAX_LISTENERS; i++) {
		l = &web->listeners[i];
		if (!l->active) {
			if (free_slot == WEB_MAX_LISTENERS)
				free_slot = i;
			continue;
		}
		if (web_same(self, l->target) &&
		    web_same(callback, l->callback) && l->capture == capture &&
		    strcmp(type, l->type) == 0)
			return (js_undefined());
	}
	if (free_slot == WEB_MAX_LISTENERS) {
		js_throw(vm, "RangeError: event listener limit exceeded");
		return (js_undefined());
	}
	l = &web->listeners[free_slot];
	l->target = self;
	l->callback = callback;
	strcpy(l->type, type);
	l->capture = capture;
	l->once = argc > 2 && argv[2].type == JS_OBJECT &&
		  js_truthy(js_get(vm, argv[2], "once"));
	l->passive = argc > 2 && argv[2].type == JS_OBJECT &&
		     js_truthy(js_get(vm, argv[2], "passive"));
	l->active = 1;
	l->serial = ++web->next_listener;
	return (js_undefined());
}

static js_value
web_unlisten(js_vm *vm, js_value self, int argc, const js_value *argv,
	     void *userdata)
{
	browser_web *web;
	web_listener *l;
	const char *type;
	unsigned i;
	int capture;

	web = userdata;
	if (argc < 2)
		return (js_undefined());
	capture = web_capture(vm, argc, argv);
	type = js_to_string(vm, argv[0]);
	if (type == NULL)
		return (js_undefined());
	for (i = 0; i < WEB_MAX_LISTENERS; i++) {
		l = &web->listeners[i];
		if (l->active && web_same(self, l->target) &&
		    web_same(argv[1], l->callback) && l->capture == capture &&
		    strcmp(type, l->type) == 0)
			l->active = 0;
	}
	return (js_undefined());
}

static void
web_event_report(browser_web *web)
{
	web_report(web);
	(void)js_clear_exception(web->vm);
}

static void
web_dispatch_target(browser_web *web, js_value target, web_event *e,
		    uint32_t cutoff, int capture)
{
	js_value handler, result, callback, receiver;
	web_listener *l;
	web_node *wrap;
	const char *source;
	char property[40], *body;
	size_t length;
	uint32_t serial, next;
	unsigned i, selected;

	e->current = target;
	serial = 0;
	while (!e->immediate && js_error(web->vm)[0] == '\0') {
		next = UINT32_MAX;
		selected = WEB_MAX_LISTENERS;
		for (i = 0; i < WEB_MAX_LISTENERS; i++) {
			l = &web->listeners[i];
			if (!l->active || l->serial <= serial ||
			    l->serial > cutoff || l->capture != capture ||
			    !web_same(target, l->target) ||
			    strcmp(e->type, l->type) != 0)
				continue;
			if (l->serial < next) {
				next = l->serial;
				selected = i;
			}
		}
		if (selected == WEB_MAX_LISTENERS)
			break;
		l = &web->listeners[selected];
		serial = l->serial;
		callback = l->callback;
		e->passive = l->passive;
		if (l->once)
			l->active = 0;
		receiver = target;
		if (!js_is_callable(callback)) {
			receiver = callback;
			callback = js_get(web->vm, callback, "handleEvent");
		}
		if (js_is_callable(callback) &&
		    js_call(web->vm, callback, receiver, 1, &e->value, NULL) !=
			0)
			web_event_report(web);
		e->passive = 0;
	}
	if (capture || e->immediate || js_error(web->vm)[0] != '\0')
		return;
	snprintf(property, sizeof(property), "on%s", e->type);
	wrap = js_host_data(target, &web_node_ops);
	handler = js_get(web->vm, target, property);
	if (!js_is_callable(handler) && wrap != NULL) {
		source = html_node_get_attr(wrap->node, property);
		if (source != NULL && strlen(source) <= WEB_MAX_SCRIPT_BYTES) {
			length = strlen(source) + 48;
			body = malloc(length);
			if (body != NULL) {
				snprintf(body, length,
					 "(function(event){%s\n})", source);
				if (js_eval(web->vm, body, strlen(body),
					    "<event>", &handler) == 0) {
					js_set(web->vm, target, property,
					       handler);
				} else
					web_event_report(web);
				free(body);
			}
		}
	}
	if (js_is_callable(handler)) {
		if (js_call(web->vm, handler, target, 1, &e->value, &result) !=
		    0)
			web_event_report(web);
		else if (result.type == JS_BOOL && !result.u.boolean &&
			 e->cancelable)
			e->prevented = 1;
	}
}

static int
web_send(browser_web *web, js_value target, web_event *e)
{
	js_value path[132];
	web_node *wrap;
	html_node_t *node;
	uint32_t cutoff;
	unsigned count, i;

	if (e->dispatching || web->dispatching >= 8) {
		js_throw(web->vm,
			 "InvalidStateError: recursive event dispatch");
		return (-1);
	}
	js_begin_task(web->vm);
	web->dispatching++;
	e->dispatching = 1;
	e->target = target;
	e->stopped = e->immediate = 0;
	cutoff = web->next_listener;
	count = 0;
	path[count++] = target;
	wrap = js_host_data(target, &web_node_ops);
	if (wrap != NULL) {
		node = wrap->node;
		while (node->parent != NULL && count < 129) {
			node = node->parent;
			if (node != web->st->doc->root)
				path[count++] = web_wrap(web, node);
		}
		if (node == web->st->doc->root) {
			path[count++] = web->document;
			path[count++] = js_global(web->vm);
		}
	} else if (web_same(target, web->document)) {
		path[count++] = js_global(web->vm);
	}
	e->phase = 1;
	for (i = count; i > 1 && !e->stopped; i--)
		web_dispatch_target(web, path[i - 1], e, cutoff, 1);
	if (!e->stopped) {
		e->phase = 2;
		web_dispatch_target(web, target, e, cutoff, 1);
		web_dispatch_target(web, target, e, cutoff, 0);
	}
	e->phase = 3;
	for (i = 1; i < count && e->bubbles && !e->stopped; i++)
		web_dispatch_target(web, path[i], e, cutoff, 0);
	e->phase = 0;
	e->current = js_null();
	e->dispatching = e->passive = 0;
	e->stopped = e->immediate = 0;
	web->dispatching--;
	js_end_task(web->vm);
	return (e->prevented);
}

static js_value
web_dispatch_event(js_vm *vm, js_value self, int argc, const js_value *argv,
		   void *userdata)
{
	browser_web *web;
	web_event *e;
	int prevented;

	web = userdata;
	e = argc > 0 ? js_host_data(argv[0], &web_event_ops) : NULL;
	if (e == NULL || e->web != web || e->type[0] == '\0') {
		js_throw(vm, "TypeError: dispatchEvent requires an Event");
		return (js_undefined());
	}
	prevented = web_send(web, self, e);
	return (prevented >= 0 ? js_bool(!prevented) : js_undefined());
}

void
web_events_install(browser_web *web, js_value target)
{
	js_set(web->vm, target, "addEventListener",
	       js_new_native(web->vm, web_listen, web));
	js_set(web->vm, target, "removeEventListener",
	       js_new_native(web->vm, web_unlisten, web));
	js_set(web->vm, target, "dispatchEvent",
	       js_new_native(web->vm, web_dispatch_event, web));
}

int
web_dispatch(browser_web *web, js_value target, const char *type, int bubble)
{
	web_event *e;
	int prevented;

	js_begin_task(web->vm);
	e = web_event_create(web, type, bubble,
			     strcmp(type, "click") == 0 ||
				 strcmp(type, "submit") == 0,
			     js_null());
	prevented = e != NULL ? web_send(web, target, e) : 0;
	js_end_task(web->vm);
	return (prevented > 0);
}

int
browser_web_dispatch(browser_state_t *st, html_node_t *target, const char *type)
{
	if (st->web == NULL || target == NULL)
		return (0);
	return (web_dispatch(st->web, web_wrap(st->web, target), type, 1));
}

int
browser_web_click(browser_state_t *st, int32_t x, int32_t y)
{
	html_node_t *node;

	if (st->web == NULL)
		return (0);
	node = (html_node_t *)html_layout_node_at(st->layout, x, y);
	return (browser_web_dispatch(st, node, "click"));
}
