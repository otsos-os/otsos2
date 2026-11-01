/* !DEFINES!
$define %type web_dom_method as DOM and class list operation
*/
/* !SPACE!
$space %internal web_node_get, web_node_set, web_dom_call
$space %export web_wrap, web_dom_install, web_own, web_next, web_dirty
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
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	D_QUERY,
	D_QUERY_ALL,
	D_ID,
	D_TAGS,
	D_CLASSES,
	D_CREATE,
	D_TEXT,
	D_GET_ATTR,
	D_SET_ATTR,
	D_REMOVE_ATTR,
	D_HAS_ATTR,
	D_APPEND,
	D_REMOVE,
	D_REMOVE_CHILD,
	D_MATCHES,
	D_CLOSEST,
	D_CONTAINS,
	D_CLASS_ADD,
	D_CLASS_REMOVE,
	D_CLASS_TOGGLE,
	D_CLASS_CONTAINS,
	D_STYLE_SET,
	D_STYLE_GET,
	D_STYLE_REMOVE,
	D_FRAGMENT
};

static int
web_style_get(js_vm *, void *, const char *, js_value *);
static int
web_style_set(js_vm *, void *, const char *, js_value);
static int
web_class_get(js_vm *, void *, const char *, js_value *);
static int
web_class_set(js_vm *, void *, const char *, js_value);
static js_value
web_dom_call(js_vm *, js_value, int, const js_value *, void *);

static const js_host_ops web_style_ops = {.get = web_style_get,
					  .set = web_style_set};
static const js_host_ops web_class_ops = {.get = web_class_get,
					  .set = web_class_set};

html_node_t *
web_next(html_node_t *node, html_node_t *root)
{
	if (node->first_child != NULL)
		return (node->first_child);
	while (node != root && node->next_sibling == NULL)
		node = node->parent;
	return (node == root ? NULL : node->next_sibling);
}

static const char *
web_css_tag(const void *node)
{
	return (((const html_node_t *)node)->tag_name);
}

static const char *
web_css_attr(const void *node, const char *key)
{
	return (html_node_get_attr(node, key));
}

static const void *
web_css_parent(const void *node)
{
	return (((const html_node_t *)node)->parent);
}

static const void *
web_css_prev(const void *node)
{
	const html_node_t *prev;

	prev = ((const html_node_t *)node)->prev_sibling;
	while (prev != NULL && prev->tag == HTML_TAG_TEXT)
		prev = prev->prev_sibling;
	return (prev);
}

const css_node_iface_t web_css_iface = {web_css_tag, web_css_attr,
					web_css_parent, web_css_prev};

void
web_dirty(browser_web *web)
{
	web->dirty = 1;
	web->st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
}

int
web_own(browser_web *web, html_node_t *node)
{
	web_owned *entry;

	for (entry = web->owned; entry; entry = entry->next) {
		if (entry->node == node)
			return (0);
	}
	if (web->owned_count >= WEB_MAX_NODES) {
		js_throw(web->vm,
			 "RangeError: detached DOM node limit exceeded");
		return (-1);
	}
	entry = calloc(1, sizeof(*entry));
	if (entry == NULL) {
		js_throw(web->vm, "Out of memory in DOM");
		return (-1);
	}
	entry->node = node;
	entry->next = web->owned;
	web->owned = entry;
	web->owned_count++;
	return (0);
}

int
web_dom_budget(browser_web *web, size_t bytes)
{
	if (bytes > WEB_MAX_DOM_BYTES - web->dom_bytes) {
		js_throw(web->vm,
			 "RangeError: document mutation limit exceeded");
		return (0);
	}
	web->dom_bytes += bytes;
	return (1);
}

int
web_clear_children(browser_web *web, html_node_t *node)
{
	html_node_t *child;

	while ((child = node->first_child) != NULL) {
		if (web_own(web, child) != 0)
			return (-1);
		html_node_detach(child);
	}
	return (0);
}

int
web_set_text(browser_web *web, html_node_t *node, const char *text)
{
	html_node_t *child;
	char *copy;

	if (!web_dom_budget(web, strlen(text) + 1))
		return (-1);
	copy = strdup(text);
	if (copy == NULL) {
		js_throw(web->vm, "Out of memory in textContent");
		return (-1);
	}
	if (node->tag == HTML_TAG_TEXT || node->tag == HTML_TAG_SCRIPT ||
	    node->tag == HTML_TAG_STYLE) {
		if (web_clear_children(web, node) != 0) {
			free(copy);
			return (-1);
		}
		free(node->text);
		node->text = copy;
	} else if (node->first_child != NULL &&
		   node->first_child == node->last_child &&
		   node->first_child->tag == HTML_TAG_TEXT) {
		free(node->first_child->text);
		node->first_child->text = copy;
	} else {
		child = html_node_create("#text");
		if (child == NULL || web_own(web, child) != 0) {
			html_node_free(child);
			free(copy);
			return (-1);
		}
		child->text = copy;
		if (web_clear_children(web, node) != 0 ||
		    html_node_append(node, child) != 0)
			return (-1);
	}
	web_dirty(web);
	return (0);
}

static js_value
web_text_value(browser_web *web, html_node_t *root)
{
	js_value result;
	html_node_t *node;
	char *buf;
	size_t length, used, n;
	unsigned visited;

	length = 0;
	visited = 0;
	for (node = root; node && ++visited <= BROWSER_MAX_NODES;
	     node = web_next(node, root)) {
		n = node->text != NULL ? strlen(node->text) : 0;
		if (n > WEB_MAX_DOM_BYTES - length) {
			js_throw(web->vm, "RangeError: textContent too long");
			return (js_undefined());
		}
		length += n;
	}
	buf = malloc(length + 1);
	if (buf == NULL) {
		js_throw(web->vm, "Out of memory in textContent");
		return (js_undefined());
	}
	used = 0;
	visited = 0;
	for (node = root; node && ++visited <= BROWSER_MAX_NODES;
	     node = web_next(node, root)) {
		if (node->text != NULL) {
			n = strlen(node->text);
			memcpy(buf + used, node->text, n);
			used += n;
		}
	}
	buf[used] = '\0';
	result = js_string_n(web->vm, buf, used);
	free(buf);
	return (result);
}

static int
web_set_html(browser_web *web, html_node_t *node, const char *text)
{
	html_doc_t *fragment;
	html_node_t *child, *scan;
	unsigned count;

	if (!web_dom_budget(web, strlen(text) + 1))
		return (-1);
	fragment = html_parse(text, strlen(text));
	if (fragment == NULL) {
		js_throw(web->vm, "Out of memory parsing innerHTML");
		return (-1);
	}
	count = 0;
	for (scan = fragment->root; scan;
	     scan = web_next(scan, fragment->root)) {
		if (++count > WEB_MAX_NODES) {
			html_doc_free(fragment);
			js_throw(web->vm,
				 "RangeError: innerHTML node limit exceeded");
			return (-1);
		}
	}
	if (web_clear_children(web, node) != 0) {
		html_doc_free(fragment);
		return (-1);
	}
	while ((child = fragment->root->first_child) != NULL) {
		if (web_own(web, child) != 0)
			break;
		html_node_detach(child);
		if (html_node_append(node, child) != 0) {
			js_throw(web->vm,
				 "HierarchyRequestError: DOM depth limit");
			break;
		}
	}
	html_doc_free(fragment);
	web_dirty(web);
	return (js_error(web->vm)[0] == '\0' ? 0 : -1);
}

typedef struct web_html_writer {
	char *data;
	size_t length;
	int failed;
} web_html_writer;

static void
web_html_put(web_html_writer *writer, const char *text)
{
	size_t length;

	if (text == NULL || writer->failed)
		return;
	length = strlen(text);
	if (length > WEB_MAX_DOM_BYTES - writer->length) {
		writer->failed = 1;
		return;
	}
	memcpy(writer->data + writer->length, text, length);
	writer->length += length;
}

static void
web_html_escape(web_html_writer *writer, const char *text, int attr)
{
	char letter[2];

	if (text == NULL)
		return;
	letter[1] = '\0';
	while (*text != '\0') {
		if (*text == '&')
			web_html_put(writer, "&amp;");
		else if (*text == '<')
			web_html_put(writer, "&lt;");
		else if (*text == '>' && !attr)
			web_html_put(writer, "&gt;");
		else if (*text == '"' && attr)
			web_html_put(writer, "&quot;");
		else {
			letter[0] = *text;
			web_html_put(writer, letter);
		}
		text++;
	}
}

static int
web_void(html_tag_t tag)
{
	return (tag == HTML_TAG_BR || tag == HTML_TAG_HR ||
		tag == HTML_TAG_IMG || tag == HTML_TAG_INPUT ||
		tag == HTML_TAG_META || tag == HTML_TAG_LINK ||
		tag == HTML_TAG_BASE || tag == HTML_TAG_COL ||
		tag == HTML_TAG_WBR || tag == HTML_TAG_AREA ||
		tag == HTML_TAG_EMBED || tag == HTML_TAG_PARAM ||
		tag == HTML_TAG_SOURCE || tag == HTML_TAG_TRACK);
}

static void
web_html_node(web_html_writer *writer, const html_node_t *node, unsigned depth)
{
	const html_node_t *child;
	const html_attr_t *attr;

	if (depth > 128) {
		writer->failed = 1;
		return;
	}
	if (node->tag == HTML_TAG_TEXT) {
		web_html_escape(writer, node->text, 0);
		return;
	}
	web_html_put(writer, "<");
	web_html_put(writer, node->tag_name);
	for (attr = node->attrs; attr; attr = attr->next) {
		web_html_put(writer, " ");
		web_html_put(writer, attr->name);
		web_html_put(writer, "=\"");
		web_html_escape(writer, attr->value, 1);
		web_html_put(writer, "\"");
	}
	web_html_put(writer, ">");
	if (web_void(node->tag))
		return;
	if (node->tag == HTML_TAG_SCRIPT || node->tag == HTML_TAG_STYLE) {
		web_html_put(writer, node->text);
	}
	for (child = node->first_child; child; child = child->next_sibling) {
		web_html_node(writer, child, depth + 1);
	}
	web_html_put(writer, "</");
	web_html_put(writer, node->tag_name);
	web_html_put(writer, ">");
}

static js_value
web_html_value(browser_web *web, html_node_t *node)
{
	web_html_writer writer;
	js_value result;
	html_node_t *child;

	memset(&writer, 0, sizeof(writer));
	writer.data = malloc(WEB_MAX_DOM_BYTES + 1);
	if (writer.data == NULL) {
		js_throw(web->vm, "Out of memory");
		return (js_undefined());
	}
	for (child = node->first_child; child; child = child->next_sibling) {
		web_html_node(&writer, child, 0);
	}
	if (writer.failed) {
		js_throw(web->vm, "RangeError: innerHTML serialization limit");
		result = js_undefined();
	} else
		result = js_string_n(web->vm, writer.data, writer.length);
	free(writer.data);
	return (result);
}

static const char *
web_attr_name(const char *key)
{
	if (strcmp(key, "className") == 0)
		return ("class");
	if (strcmp(key, "id") == 0 || strcmp(key, "value") == 0 ||
	    strcmp(key, "href") == 0 || strcmp(key, "src") == 0 ||
	    strcmp(key, "type") == 0 || strcmp(key, "name") == 0 ||
	    strcmp(key, "lang") == 0 || strcmp(key, "dir") == 0 ||
	    strcmp(key, "title") == 0 || strcmp(key, "placeholder") == 0 ||
	    strcmp(key, "alt") == 0)
		return (key);
	if (strcmp(key, "htmlFor") == 0)
		return ("for");
	return (NULL);
}

static int
web_node_get(js_vm *vm, void *userdata, const char *key, js_value *out)
{
	web_node *wrap;
	html_node_t *node, *child;
	const char *attr;
	char *name;
	size_t i;

	wrap = userdata;
	node = wrap->node;
	attr = web_attr_name(key);
	if (attr != NULL)
		*out = js_string(vm, html_node_get_attr(node, attr));
	else if (strcmp(key, "textContent") == 0 ||
		 strcmp(key, "innerText") == 0) {
		*out = web_text_value(wrap->web, node);
	} else if (strcmp(key, "tagName") == 0 ||
		   strcmp(key, "nodeName") == 0) {
		name = strdup(node->tag_name != NULL ? node->tag_name : "");
		if (name == NULL) {
			js_throw(vm, "Out of memory");
			return (-1);
		}
		if (node->tag != HTML_TAG_TEXT) {
			for (i = 0; name[i] != '\0'; i++)
				name[i] = (char)toupper((unsigned char)name[i]);
		}
		*out = js_string(vm, name);
		free(name);
	} else if (strcmp(key, "nodeType") == 0) {
		*out = js_number(node->tag == HTML_TAG_TEXT ? 3
				 : web_is_fragment(node)    ? 11
							    : 1);
	} else if (strcmp(key, "parentNode") == 0 ||
		   strcmp(key, "parentElement") == 0) {
		*out = web_wrap(wrap->web, node->parent);
	} else if (strcmp(key, "firstChild") == 0)
		*out = web_wrap(wrap->web, node->first_child);
	else if (strcmp(key, "lastChild") == 0)
		*out = web_wrap(wrap->web, node->last_child);
	else if (strcmp(key, "nextSibling") == 0)
		*out = web_wrap(wrap->web, node->next_sibling);
	else if (strcmp(key, "previousSibling") == 0)
		*out = web_wrap(wrap->web, node->prev_sibling);
	else if (strcmp(key, "firstElementChild") == 0 ||
		 strcmp(key, "lastElementChild") == 0 ||
		 strcmp(key, "nextElementSibling") == 0 ||
		 strcmp(key, "previousElementSibling") == 0) {
		if (strcmp(key, "firstElementChild") == 0)
			child = node->first_child;
		else if (strcmp(key, "lastElementChild") == 0)
			child = node->last_child;
		else if (strcmp(key, "nextElementSibling") == 0)
			child = node->next_sibling;
		else
			child = node->prev_sibling;
		while (child && child->tag == HTML_TAG_TEXT)
			child =
			    strcmp(key, "lastElementChild") == 0 ||
				    strcmp(key, "previousElementSibling") == 0
				? child->prev_sibling
				: child->next_sibling;
		*out = web_wrap(wrap->web, child);
	} else if (strcmp(key, "childElementCount") == 0) {
		i = 0;
		for (child = node->first_child; child;
		     child = child->next_sibling)
			if (child->tag != HTML_TAG_TEXT)
				i++;
		*out = js_number((double)i);
	} else if (strcmp(key, "isConnected") == 0) {
		for (child = node; child->parent; child = child->parent) {
		}
		*out = js_bool(child == wrap->web->st->doc->root);
	} else if (strcmp(key, "children") == 0 ||
		   strcmp(key, "childNodes") == 0) {
		*out = js_new_array(vm);
		for (child = node->first_child; child;
		     child = child->next_sibling) {
			if (strcmp(key, "childNodes") == 0 ||
			    child->tag != HTML_TAG_TEXT) {
				js_array_push(vm, *out,
					      web_wrap(wrap->web, child));
			}
		}
	} else if (strcmp(key, "checked") == 0 ||
		   strcmp(key, "disabled") == 0 || strcmp(key, "hidden") == 0)
		*out = js_bool(html_node_get_attr(node, key) != NULL);
	else if (strcmp(key, "style") == 0)
		*out = wrap->style;
	else if (strcmp(key, "classList") == 0)
		*out = wrap->classes;
	else if (strcmp(key, "dataset") == 0)
		*out = wrap->dataset;
	else if (strcmp(key, "ownerDocument") == 0)
		*out = wrap->web->document;
	else if (strcmp(key, "innerHTML") == 0) {
		*out =
		    node->tag == HTML_TAG_STYLE || node->tag == HTML_TAG_SCRIPT
			? web_text_value(wrap->web, node)
			: web_html_value(wrap->web, node);
	} else
		return (0);
	return (1);
}

static int
web_node_set(js_vm *vm, void *userdata, const char *key, js_value value)
{
	web_node *wrap;
	const char *attr, *text;
	int rc;

	wrap = userdata;
	attr = web_attr_name(key);
	if (strcmp(key, "checked") == 0 || strcmp(key, "disabled") == 0 ||
	    strcmp(key, "hidden") == 0) {
		rc = html_node_set_attr(wrap->node, key,
					js_truthy(value) ? "" : NULL);
	} else if (attr != NULL || strcmp(key, "textContent") == 0 ||
		   strcmp(key, "innerText") == 0 ||
		   strcmp(key, "innerHTML") == 0) {
		text = js_to_string(vm, value);
		if (text == NULL)
			return (-1);
		if (attr != NULL) {
			if (!web_dom_budget(wrap->web, strlen(text) + 1))
				return (-1);
			rc = html_node_set_attr(wrap->node, attr, text);
		} else if (strcmp(key, "innerHTML") == 0) {
			rc = wrap->node->tag == HTML_TAG_STYLE ||
				     wrap->node->tag == HTML_TAG_SCRIPT
				 ? web_set_text(wrap->web, wrap->node, text)
				 : web_set_html(wrap->web, wrap->node, text);
		} else
			rc = web_set_text(wrap->web, wrap->node,
					  value.type == JS_NULL ? "" : text);
	} else
		return (0);
	if (rc != 0) {
		js_throw(vm, "DOM mutation failed");
		return (-1);
	}
	web_dirty(wrap->web);
	return (1);
}

const js_host_ops web_node_ops = {.get = web_node_get, .set = web_node_set};

static void
web_method(browser_web *web, js_value target, const char *name, int op)
{
	js_set(web->vm, target, name,
	       js_new_native(web->vm, web_dom_call, (void *)(intptr_t)op));
}

js_value
web_wrap(browser_web *web, html_node_t *node)
{
	web_node *entry;

	if (node == NULL)
		return (js_null());
	for (entry = web->nodes; entry; entry = entry->next) {
		if (entry->node == node)
			return (entry->value);
	}
	if (web->node_count >= WEB_MAX_NODES) {
		js_throw(web->vm, "RangeError: DOM wrapper limit exceeded");
		return (js_undefined());
	}
	entry = calloc(1, sizeof(*entry));
	if (entry == NULL) {
		js_throw(web->vm, "Out of memory");
		return (js_undefined());
	}
	entry->web = web;
	entry->node = node;
	entry->next = web->nodes;
	web->nodes = entry;
	web->node_count++;
	entry->value = js_new_host(web->vm, &web_node_ops, entry);
	if (node->tag != HTML_TAG_TEXT && !web_is_fragment(node))
		js_set_prototype(web->vm, entry->value, web->element_proto);
	entry->style = js_new_host(web->vm, &web_style_ops, entry);
	entry->classes = js_new_host(web->vm, &web_class_ops, entry);
	web_dataset_install(entry);
	web_method(web, entry->value, "querySelector", D_QUERY);
	web_method(web, entry->value, "querySelectorAll", D_QUERY_ALL);
	web_method(web, entry->value, "getElementsByTagName", D_TAGS);
	web_method(web, entry->value, "getElementsByClassName", D_CLASSES);
	web_method(web, entry->value, "getAttribute", D_GET_ATTR);
	web_method(web, entry->value, "setAttribute", D_SET_ATTR);
	web_method(web, entry->value, "removeAttribute", D_REMOVE_ATTR);
	web_method(web, entry->value, "hasAttribute", D_HAS_ATTR);
	web_method(web, entry->value, "appendChild", D_APPEND);
	web_method(web, entry->value, "removeChild", D_REMOVE_CHILD);
	web_method(web, entry->value, "remove", D_REMOVE);
	web_method(web, entry->value, "matches", D_MATCHES);
	web_method(web, entry->value, "closest", D_CLOSEST);
	web_method(web, entry->value, "contains", D_CONTAINS);
	web_method(web, entry->classes, "add", D_CLASS_ADD);
	web_method(web, entry->classes, "remove", D_CLASS_REMOVE);
	web_method(web, entry->classes, "toggle", D_CLASS_TOGGLE);
	web_method(web, entry->classes, "contains", D_CLASS_CONTAINS);
	web_method(web, entry->style, "setProperty", D_STYLE_SET);
	web_method(web, entry->style, "getPropertyValue", D_STYLE_GET);
	web_method(web, entry->style, "removeProperty", D_STYLE_REMOVE);
	web_events_install(web, entry->value);
	web_mutation_install(web, entry->value);
	return (entry->value);
}

static int
web_class_has(const char *classes, const char *word)
{
	const char *p, *start;
	size_t length;

	if (classes == NULL)
		return (0);
	length = strlen(word);
	for (p = classes; *p != '\0';) {
		while (isspace((unsigned char)*p))
			p++;
		start = p;
		while (*p != '\0' && !isspace((unsigned char)*p))
			p++;
		if ((size_t)(p - start) == length &&
		    memcmp(start, word, length) == 0)
			return (1);
	}
	return (0);
}

static int
web_class_all(const char *classes, const char *words)
{
	const char *start;
	char token[256];
	size_t length;
	int count;

	count = 0;
	while (*words) {
		while (isspace((unsigned char)*words))
			words++;
		start = words;
		while (*words && !isspace((unsigned char)*words))
			words++;
		length = (size_t)(words - start);
		if (!length)
			break;
		if (length >= sizeof(token))
			return (0);
		memcpy(token, start, length);
		token[length] = '\0';
		if (!web_class_has(classes, token))
			return (0);
		count++;
	}
	return (count != 0);
}

static js_value
web_class_call(browser_web *web, web_node *wrap, int op, int argc,
	       const js_value *argv)
{
	const char *classes, *word, *p, *start;
	char buf[4096];
	size_t used, n;
	int i, present, add;

	for (i = 0; i < (op == D_CLASS_TOGGLE && argc > 0 ? 1 : argc); i++) {
		word = js_to_string(web->vm, argv[i]);
		if (word == NULL)
			return (js_undefined());
		if (*word == '\0') {
			js_throw(web->vm, "InvalidCharacterError: empty class");
			return (js_undefined());
		}
		for (p = word; *p; p++) {
			if (isspace((unsigned char)*p)) {
				js_throw(web->vm, "InvalidCharacterError: "
						  "class contains whitespace");
				return (js_undefined());
			}
		}
		classes = html_node_get_attr(wrap->node, "class");
		present = web_class_has(classes, word);
		if (op == D_CLASS_CONTAINS)
			return (js_bool(present));
		add = op == D_CLASS_ADD ||
		      (op == D_CLASS_TOGGLE &&
		       (argc > 1 ? js_truthy(argv[1]) : !present));
		used = 0;
		p = classes != NULL ? classes : "";
		while (*p != '\0') {
			while (isspace((unsigned char)*p))
				p++;
			start = p;
			while (*p && !isspace((unsigned char)*p))
				p++;
			n = (size_t)(p - start);
			if (n == 0 ||
			    (n == strlen(word) && memcmp(start, word, n) == 0))
				continue;
			if (used + n + 2 >= sizeof(buf))
				goto too_long;
			if (used)
				buf[used++] = ' ';
			memcpy(buf + used, start, n);
			used += n;
		}
		if (add) {
			n = strlen(word);
			if (used + n + 2 >= sizeof(buf))
				goto too_long;
			if (used)
				buf[used++] = ' ';
			memcpy(buf + used, word, n);
			used += n;
		}
		buf[used] = '\0';
		html_node_set_attr(wrap->node, "class", buf);
		web_dirty(web);
		if (op == D_CLASS_TOGGLE)
			return (js_bool(add));
	}
	return (js_undefined());
too_long:
	js_throw(web->vm, "RangeError: class list too long");
	return (js_undefined());
}

static int
web_class_get(js_vm *vm, void *userdata, const char *key, js_value *out)
{
	web_node *wrap;

	wrap = userdata;
	if (strcmp(key, "value") != 0)
		return (0);
	*out = js_string(vm, html_node_get_attr(wrap->node, "class"));
	return (1);
}

static int
web_class_set(js_vm *vm, void *userdata, const char *key, js_value value)
{
	web_node *wrap;
	const char *text;

	if (strcmp(key, "value") != 0)
		return (0);
	wrap = userdata;
	text = js_to_string(vm, value);
	if (text == NULL || !web_dom_budget(wrap->web, strlen(text) + 1))
		return (-1);
	if (html_node_set_attr(wrap->node, "class", text) != 0) {
		js_throw(vm, "Out of memory in classList");
		return (-1);
	}
	web_dirty(wrap->web);
	return (1);
}

static void
web_css_name(const char *key, char *out, size_t capacity)
{
	size_t used;

	used = 0;
	while (*key && used + 2 < capacity) {
		if (*key >= 'A' && *key <= 'Z') {
			out[used++] = '-';
			out[used++] = (char)tolower((unsigned char)*key);
		} else
			out[used++] = *key;
		key++;
	}
	out[used] = '\0';
}

static js_value
web_style_value(js_vm *vm, web_node *wrap, const char *key)
{
	const char *style, *p, *colon, *end, *value, *best;
	char name[128];
	size_t length, best_len, n;

	style = html_node_get_attr(wrap->node, "style");
	if (style == NULL)
		return (js_string(vm, ""));
	if (strcmp(key, "cssText") == 0)
		return (js_string(vm, style));
	web_css_name(key, name, sizeof(name));
	length = strlen(name);
	best = "";
	best_len = 0;
	for (p = style; *p != '\0'; p = *end ? end + 1 : end) {
		end = strchr(p, ';');
		if (end == NULL)
			end = p + strlen(p);
		colon = memchr(p, ':', (size_t)(end - p));
		if (colon == NULL)
			continue;
		while (p < colon && isspace((unsigned char)*p))
			p++;
		n = (size_t)(colon - p);
		while (n && isspace((unsigned char)p[n - 1]))
			n--;
		if (n == length && strncasecmp(p, name, n) == 0) {
			value = colon + 1;
			while (value < end && isspace((unsigned char)*value))
				value++;
			best = value;
			best_len = (size_t)(end - value);
			while (best_len &&
			       isspace((unsigned char)best[best_len - 1]))
				best_len--;
		}
	}
	return (js_string_n(vm, best, best_len));
}

static int
web_style_get(js_vm *vm, void *userdata, const char *key, js_value *out)
{
	if (strcmp(key, "setProperty") == 0 ||
	    strcmp(key, "getPropertyValue") == 0 ||
	    strcmp(key, "removeProperty") == 0)
		return (0);
	*out = web_style_value(vm, userdata, key);
	return (1);
}

static int
web_style_set(js_vm *vm, void *userdata, const char *key, js_value value)
{
	web_node *wrap;
	const char *old, *text, *p, *end, *colon;
	char name[128], *buf;
	size_t length, used, n;
	int rc;

	if (strcmp(key, "setProperty") == 0 ||
	    strcmp(key, "getPropertyValue") == 0 ||
	    strcmp(key, "removeProperty") == 0)
		return (0);
	wrap = userdata;
	text = js_to_string(vm, value);
	if (text == NULL)
		return (-1);
	if (strcmp(key, "cssText") == 0) {
		if (!web_dom_budget(wrap->web, strlen(text) + 1))
			return (-1);
		rc = html_node_set_attr(wrap->node, "style", text);
	} else {
		web_css_name(key, name, sizeof(name));
		old = html_node_get_attr(wrap->node, "style");
		if (old == NULL)
			old = "";
		length = strlen(old) + strlen(name) + strlen(text) + 4;
		if (length > 16384 || !web_dom_budget(wrap->web, length))
			return (-1);
		buf = malloc(length);
		if (buf == NULL) {
			js_throw(vm, "Out of memory");
			return (-1);
		}
		used = 0;
		for (p = old; *p != '\0'; p = *end ? end + 1 : end) {
			end = strchr(p, ';');
			if (end == NULL)
				end = p + strlen(p);
			colon = memchr(p, ':', (size_t)(end - p));
			while (p < end && isspace((unsigned char)*p))
				p++;
			n = colon != NULL ? (size_t)(colon - p) : 0;
			while (n && isspace((unsigned char)p[n - 1]))
				n--;
			if (n == strlen(name) && strncasecmp(p, name, n) == 0)
				continue;
			n = (size_t)(end - p);
			memcpy(buf + used, p, n);
			used += n;
			buf[used++] = ';';
		}
		buf[used] = '\0';
		if (*text != '\0')
			snprintf(buf + used, length - used, "%s:%s", name,
				 text);
		rc = html_node_set_attr(wrap->node, "style", buf);
		free(buf);
	}
	if (rc != 0) {
		js_throw(vm, "Style mutation failed");
		return (-1);
	}
	web_dirty(wrap->web);
	return (1);
}

static css_sheet_t *
web_selector(js_vm *vm, const char *selector)
{
	css_sheet_t *sheet;
	char text[2048];

	if (strlen(selector) + 16 >= sizeof(text) || strchr(selector, '{') ||
	    strchr(selector, '}')) {
		js_throw(vm, "SyntaxError: invalid selector");
		return (NULL);
	}
	snprintf(text, sizeof(text), "%s{color:black}", selector);
	sheet = NULL;
	if (css_parse(text, &sheet) != 0)
		js_throw(vm, "Selector parse failed");
	return (sheet);
}

static js_value
web_dom_call(js_vm *vm, js_value self, int argc, const js_value *argv,
	     void *userdata)
{
	js_value result;
	web_node *wrap, *other;
	browser_web *web;
	html_node_t *root, *node, *created, *scan;
	css_sheet_t *sheet;
	const char *arg, *text, *attr;
	unsigned visited;
	int op, all, match;

	op = (int)(intptr_t)userdata;
	wrap = js_host_data(self, &web_node_ops);
	if (wrap == NULL)
		wrap = js_host_data(self, &web_style_ops);
	if (wrap == NULL)
		wrap = js_host_data(self, &web_class_ops);
	web = wrap != NULL ? wrap->web : js_host_data(self, NULL);
	/* Document uses its own host operations; its web pointer is on a method. */
	if (web == NULL) {
		js_throw(vm, "TypeError: invalid DOM receiver");
		return (js_undefined());
	}
	root = wrap != NULL ? wrap->node : web->st->doc->root;
	if (op == D_REMOVE) {
		if (root == web->st->doc->root)
			return (js_undefined());
		if (web_own(web, root) == 0)
			html_node_detach(root);
		web_dirty(web);
		return (js_undefined());
	}
	arg = argc > 0 ? js_to_string(vm, argv[0]) : "";
	if (arg == NULL)
		return (js_undefined());
	if (op >= D_CLASS_ADD && op <= D_CLASS_CONTAINS) {
		return (web_class_call(web, wrap, op, argc, argv));
	}
	if (op == D_STYLE_GET)
		return (web_style_value(vm, wrap, arg));
	if (op == D_STYLE_SET || op == D_STYLE_REMOVE) {
		result = web_style_value(vm, wrap, arg);
		web_style_set(vm, wrap, arg,
			      op == D_STYLE_REMOVE ? js_string(vm, "")
			      : argc > 1	   ? argv[1]
						   : js_string(vm, ""));
		return (op == D_STYLE_REMOVE ? result : js_undefined());
	}
	if (op == D_CREATE || op == D_TEXT || op == D_FRAGMENT) {
		if (!web_dom_budget(web, strlen(arg) + sizeof(html_node_t)))
			return (js_undefined());
		created =
		    html_node_create(op == D_TEXT	? "#text"
				     : op == D_FRAGMENT ? "#document-fragment"
							: arg);
		if (created == NULL) {
			js_throw(vm, "InvalidCharacterError: element name");
			return (js_undefined());
		}
		if (web_own(web, created) != 0) {
			html_node_free(created);
			return (js_undefined());
		}
		if (op == D_TEXT)
			created->text = strdup(arg);
		return (web_wrap(web, created));
	}
	if (op == D_APPEND || op == D_REMOVE_CHILD || op == D_CONTAINS) {
		other = argc > 0 ? js_host_data(argv[0], &web_node_ops) : NULL;
		if (other == NULL || other->web != web) {
			if (op == D_CONTAINS)
				return (js_bool(0));
			js_throw(
			    vm,
			    "TypeError: expected a node from this document");
			return (js_undefined());
		}
		if (op == D_CONTAINS) {
			for (scan = other->node; scan; scan = scan->parent) {
				if (scan == root)
					return (js_bool(1));
			}
			return (js_bool(0));
		}
		if (op == D_APPEND) {
			if (web_insert(web, root, other->node, NULL) != 0) {
				return (js_undefined());
			}
		} else {
			if (other->node->parent != root) {
				js_throw(vm,
					 "NotFoundError: node is not a child");
				return (js_undefined());
			}
			if (web_own(web, other->node) != 0)
				return (js_undefined());
			html_node_detach(other->node);
		}
		web_dirty(web);
		return (argv[0]);
	}
	if (op == D_GET_ATTR || op == D_HAS_ATTR) {
		attr = html_node_get_attr(root, arg);
		return (op == D_HAS_ATTR ? js_bool(attr != NULL)
			: attr		 ? js_string(vm, attr)
					 : js_null());
	}
	if (op == D_SET_ATTR || op == D_REMOVE_ATTR) {
		text = op == D_REMOVE_ATTR ? NULL
		       : argc > 1	   ? js_to_string(vm, argv[1])
					   : "";
		if (op == D_SET_ATTR && text == NULL)
			return (js_undefined());
		if (text != NULL &&
		    !web_dom_budget(web, strlen(text) + strlen(arg) + 2))
			return (js_undefined());
		if (html_node_set_attr(root, arg, text) != 0)
			js_throw(vm, "Attribute mutation failed");
		web_dirty(web);
		return (js_undefined());
	}
	sheet = NULL;
	if (op == D_QUERY || op == D_QUERY_ALL || op == D_MATCHES ||
	    op == D_CLOSEST) {
		sheet = web_selector(vm, arg);
		if (sheet == NULL)
			return (js_undefined());
	}
	if (op == D_MATCHES || op == D_CLOSEST) {
		for (node = root; node; node = node->parent) {
			match = css_matches(sheet, &web_css_iface, node);
			if (match || op == D_MATCHES) {
				css_free(sheet);
				return (op == D_MATCHES ? js_bool(match)
							: web_wrap(web, node));
			}
		}
		css_free(sheet);
		return (js_null());
	}
	all = op == D_QUERY_ALL || op == D_TAGS || op == D_CLASSES;
	result = all ? js_new_array(vm) : js_null();
	visited = 0;
	for (node = root->first_child; node && ++visited <= BROWSER_MAX_NODES;
	     node = web_next(node, root)) {
		if (node->tag == HTML_TAG_TEXT)
			continue;
		if (op == D_ID) {
			attr = html_node_get_attr(node, "id");
			match = attr != NULL && strcmp(attr, arg) == 0;
		} else if (op == D_TAGS)
			match = strcmp(arg, "*") == 0 ||
				(node->tag_name &&
				 strcasecmp(node->tag_name, arg) == 0);
		else if (op == D_CLASSES)
			match = web_class_all(html_node_get_attr(node, "class"),
					      arg);
		else
			match = css_matches(sheet, &web_css_iface, node);
		if (!match)
			continue;
		if (all)
			js_array_push(vm, result, web_wrap(web, node));
		else {
			result = web_wrap(web, node);
			break;
		}
	}
	css_free(sheet);
	return (result);
}

static int
web_document_get(js_vm *vm, void *userdata, const char *key, js_value *out)
{
	browser_web *web;
	html_node_t *node;

	web = userdata;
	if (strcmp(key, "body") == 0 || strcmp(key, "head") == 0) {
		node = (html_node_t *)html_node_find(
		    web->st->doc->root,
		    strcmp(key, "body") == 0 ? HTML_TAG_BODY : HTML_TAG_HEAD);
		*out = web_wrap(web, node);
	} else if (strcmp(key, "documentElement") == 0) {
		node = web->st->doc->root;
		if (node->first_child &&
		    node->first_child->tag == HTML_TAG_HTML)
			node = node->first_child;
		*out = web_wrap(web, node);
	} else if (strcmp(key, "title") == 0)
		*out = js_string(vm, web->st->doc->title);
	else if (strcmp(key, "activeElement") == 0) {
		if (web->st->layout != NULL && web->st->layout->focus != NULL)
			node = web->st->layout->focus->node;
		else
			node = (html_node_t *)html_node_find(web->st->doc->root,
							     HTML_TAG_BODY);
		*out = web_wrap(web, node);
	} else if (strcmp(key, "defaultView") == 0)
		*out = js_global(vm);
	else if (strcmp(key, "readyState") == 0)
		*out = js_string(vm, web->loaded  ? "complete"
				     : web->ready ? "interactive"
						  : "loading");
	else if (strcmp(key, "URL") == 0 || strcmp(key, "baseURI") == 0)
		*out = js_string(vm, web->st->current_url);
	else
		return (0);
	return (1);
}

static int
web_document_set(js_vm *vm, void *userdata, const char *key, js_value value)
{
	browser_web *web;
	const char *text;
	char *title, window_title[256];

	if (strcmp(key, "title") != 0)
		return (0);
	web = userdata;
	text = js_to_string(vm, value);
	if (text == NULL || !web_dom_budget(web, strlen(text) + 1))
		return (-1);
	title = strdup(text);
	if (title == NULL) {
		js_throw(vm, "Out of memory");
		return (-1);
	}
	free(web->st->doc->title);
	web->st->doc->title = title;
	snprintf(window_title, sizeof(window_title), "Dillo: %s", text);
	if (web->st->surface != NULL)
		sprot_set_title(web->st->surface, window_title);
	return (1);
}

static const js_host_ops web_document_ops = {.get = web_document_get,
					     .set = web_document_set};

/* Document calls adapt the receiver to the same node method implementation. */
static js_value
web_document_call(js_vm *vm, js_value self, int argc, const js_value *argv,
		  void *userdata)
{
	browser_web *web;
	js_value root;

	web = js_host_data(self, &web_document_ops);
	if (web == NULL) {
		js_throw(vm, "TypeError: invalid document receiver");
		return (js_undefined());
	}
	root = web_wrap(web, web->st->doc->root);
	return (web_dom_call(vm, root, argc, argv, userdata));
}

static void
web_document_method(browser_web *web, const char *name, int op)
{
	js_set(web->vm, web->document, name,
	       js_new_native(web->vm, web_document_call, (void *)(intptr_t)op));
}

static js_value
web_element_constructor(js_vm *vm, js_value self, int argc,
    const js_value *argv, void *userdata)
{
	(void)self;
	(void)argc;
	(void)argv;
	(void)userdata;
	js_throw(vm, "TypeError: use document.createElement()");
	return (js_undefined());
}

void
web_dom_install(browser_web *web)
{
	js_value constructor;

	web->element_proto = js_new_object(web->vm);
	web_method(web, web->element_proto, "matches", D_MATCHES);
	web_method(web, web->element_proto, "closest", D_CLOSEST);
	constructor = js_new_native(web->vm, web_element_constructor, web);
	js_set(web->vm, constructor, "prototype", web->element_proto);
	js_set(web->vm, web->element_proto, "constructor", constructor);
	js_set(web->vm, js_global(web->vm), "Element", constructor);
	web->document = js_new_host(web->vm, &web_document_ops, web);
	web_document_method(web, "getElementById", D_ID);
	web_document_method(web, "querySelector", D_QUERY);
	web_document_method(web, "querySelectorAll", D_QUERY_ALL);
	web_document_method(web, "getElementsByTagName", D_TAGS);
	web_document_method(web, "getElementsByClassName", D_CLASSES);
	web_document_method(web, "createElement", D_CREATE);
	web_document_method(web, "createTextNode", D_TEXT);
	web_document_method(web, "createDocumentFragment", D_FRAGMENT);
	web_events_install(web, web->document);
	js_set(web->vm, js_global(web->vm), "document", web->document);
}
