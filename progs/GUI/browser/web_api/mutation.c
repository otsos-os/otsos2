/* !DEFINES!
$define %type mutation_op as DOM insertion and replacement operation
*/
/* !SPACE!
$space %internal mutation_call, mutation_insert, mutation_html, dataset_get
$space %export web_mutation_install, web_dataset_install, web_is_fragment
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
	M_APPEND,
	M_PREPEND,
	M_BEFORE,
	M_AFTER,
	M_REPLACE_WITH,
	M_REPLACE_CHILDREN,
	M_INSERT_BEFORE,
	M_REPLACE_CHILD,
	M_ADJACENT_HTML,
	M_ADJACENT_TEXT,
	M_ADJACENT_ELEMENT,
	M_CLONE,
	M_FRAGMENT,
	M_CLICK,
	M_FOCUS,
	M_BLUR
};

int
web_is_fragment(const html_node_t *node)
{
	return (node != NULL && node->tag_name != NULL &&
		strcmp(node->tag_name, "#document-fragment") == 0);
}

static html_node_t *
mutation_text(browser_web *web, const char *text)
{
	html_node_t *node;

	if (!web_dom_budget(web, strlen(text) + sizeof(*node)))
		return (NULL);
	node = html_node_create("#text");
	if (node == NULL) {
		js_throw(web->vm, "Out of memory in DOM");
		return (NULL);
	}
	if (web_own(web, node) != 0) {
		html_node_free(node);
		return (NULL);
	}
	node->text = strdup(text);
	if (node->text == NULL) {
		js_throw(web->vm, "Out of memory in DOM");
		return (NULL);
	}
	return (node);
}

static int
mutation_valid(browser_web *web, html_node_t *parent, html_node_t *node)
{
	html_node_t *ancestor;

	if (node == web->st->doc->root) {
		js_throw(web->vm,
			 "HierarchyRequestError: cannot move document root");
		return (0);
	}
	for (ancestor = parent; ancestor; ancestor = ancestor->parent) {
		if (ancestor == node) {
			js_throw(web->vm, "HierarchyRequestError: node "
					  "contains insertion target");
			return (0);
		}
	}
	return (1);
}

int
web_insert(browser_web *web, html_node_t *parent, html_node_t *node,
	   html_node_t *reference)
{
	html_node_t *child;

	if (!mutation_valid(web, parent, node))
		return (-1);
	if (web_is_fragment(node)) {
		while ((child = node->first_child) != NULL) {
			if (html_node_insert_before(parent, child, reference) !=
			    0) {
				js_throw(web->vm, "HierarchyRequestError: "
						  "insertion depth exceeded");
				return (-1);
			}
		}
	} else if (html_node_insert_before(parent, node, reference) != 0) {
		js_throw(web->vm, "HierarchyRequestError: invalid insertion");
		return (-1);
	}
	web_dirty(web);
	return (0);
}

static int
mutation_position(html_node_t *target, const char *position,
		  html_node_t **parent, html_node_t **reference)
{
	if (strcasecmp(position, "beforebegin") == 0) {
		*parent = target->parent;
		*reference = target;
	} else if (strcasecmp(position, "afterend") == 0) {
		*parent = target->parent;
		*reference = target->next_sibling;
	} else if (strcasecmp(position, "afterbegin") == 0) {
		*parent = target;
		*reference = target->first_child;
	} else if (strcasecmp(position, "beforeend") == 0) {
		*parent = target;
		*reference = NULL;
	} else
		return (-1);
	return (*parent != NULL ? 0 : -1);
}

static int
mutation_html(browser_web *web, html_node_t *parent, html_node_t *reference,
	      const char *text)
{
	html_doc_t *fragment;
	html_node_t *node, *scan;
	unsigned count;
	int result;

	if (!web_dom_budget(web, strlen(text) + 1))
		return (-1);
	fragment = html_parse(text, strlen(text));
	if (fragment == NULL) {
		js_throw(web->vm, "Out of memory parsing HTML");
		return (-1);
	}
	count = 0;
	result = 0;
	for (scan = fragment->root; scan;
	     scan = web_next(scan, fragment->root)) {
		if (++count > WEB_MAX_NODES) {
			js_throw(web->vm,
				 "RangeError: fragment node limit exceeded");
			result = -1;
			break;
		}
	}
	while (result == 0 && (node = fragment->root->first_child) != NULL) {
		if (web_own(web, node) != 0) {
			result = -1;
			break;
		}
		html_node_detach(node);
		result = web_insert(web, parent, node, reference);
	}
	html_doc_free(fragment);
	return (result);
}

static html_node_t *
mutation_clone(browser_web *web, html_node_t *source, int deep, unsigned depth,
	       unsigned *count)
{
	html_node_t *node, *child, *copy;
	html_attr_t *attr;

	if (depth >= 128 || ++*count > WEB_MAX_NODES) {
		js_throw(web->vm, "RangeError: clone depth or node limit");
		return (NULL);
	}
	if (!web_dom_budget(web, sizeof(*node)))
		return (NULL);
	node = html_node_create(source->tag_name);
	if (node == NULL) {
		js_throw(web->vm, "Out of memory cloning DOM");
		return (NULL);
	}
	if (web_own(web, node) != 0) {
		html_node_free(node);
		return (NULL);
	}
	for (attr = source->attrs; attr; attr = attr->next) {
		if (!web_dom_budget(web, strlen(attr->name) +
					     strlen(attr->value) + 2))
			return (NULL);
		if (html_node_set_attr(node, attr->name, attr->value) != 0) {
			js_throw(web->vm, "Out of memory cloning attributes");
			return (NULL);
		}
	}
	if (source->text != NULL) {
		if (!web_dom_budget(web, strlen(source->text) + 1))
			return (NULL);
		node->text = strdup(source->text);
		if (node->text == NULL) {
			js_throw(web->vm, "Out of memory cloning text");
			return (NULL);
		}
	}
	if (deep) {
		for (child = source->first_child; child;
		     child = child->next_sibling) {
			copy = mutation_clone(web, child, 1, depth + 1, count);
			if (copy == NULL || html_node_append(node, copy) != 0)
				return (NULL);
		}
	}
	return (node);
}

static js_value
mutation_call(js_vm *vm, js_value self, int argc, const js_value *argv,
	      void *userdata)
{
	js_value result;
	web_node *wrap, *other, *ref_wrap;
	browser_web *web;
	html_node_t *target, *parent, *reference, *node, *marker;
	html_ctrl_box_t *control, *old_focus;
	const char *position, *text;
	unsigned count;
	int op, i;

	op = (int)(intptr_t)userdata;
	wrap = js_host_data(self, &web_node_ops);
	if (wrap == NULL) {
		js_throw(vm, "TypeError: node receiver required");
		return (js_undefined());
	}
	web = wrap->web;
	target = wrap->node;
	result = js_undefined();
	if (op == M_FRAGMENT) {
		node = html_node_create("#document-fragment");
		if (node == NULL) {
			js_throw(vm, "Out of memory");
			return (result);
		}
		if (web_own(web, node) != 0) {
			html_node_free(node);
			return (result);
		}
		return (web_wrap(web, node));
	}
	if (op == M_CLONE) {
		count = 0;
		node = mutation_clone(
		    web, target, argc > 0 && js_truthy(argv[0]), 0, &count);
		return (node != NULL ? web_wrap(web, node) : result);
	}
	if (op == M_CLICK) {
		if (html_node_get_attr(target, "disabled") == NULL)
			web_dispatch(web, self, "click", 1);
		return (result);
	}
	if (op == M_FOCUS || op == M_BLUR) {
		if (web->st->layout == NULL)
			return (result);
		old_focus = web->st->layout->focus;
		if (old_focus && (op == M_BLUR || old_focus->node != target)) {
			web->st->layout->focus = NULL;
			web_dispatch(web, web_wrap(web, old_focus->node),
				     "blur", 0);
		}
		if (op == M_FOCUS) {
			for (control = web->st->layout->ctrls; control;
			     control = control->next) {
				if (control->node == target &&
				    !control->disabled) {
					web->st->layout->focus = control;
					web->st->layout->caret_on = 1;
					web_dispatch(web, self, "focus", 0);
					break;
				}
			}
		}
		web->st->dirty_flags |= BROWSER_DIRTY_VIEWPORT;
		return (result);
	}
	if (op == M_ADJACENT_HTML || op == M_ADJACENT_TEXT ||
	    op == M_ADJACENT_ELEMENT) {
		if (argc < 2) {
			js_throw(
			    vm,
			    "TypeError: insertion needs position and content");
			return (result);
		}
		position = js_to_string(vm, argv[0]);
		if (position == NULL ||
		    mutation_position(target, position, &parent, &reference) !=
			0) {
			js_throw(
			    vm,
			    "SyntaxError: invalid adjacent insertion position");
			return (result);
		}
		if (op == M_ADJACENT_ELEMENT) {
			other = js_host_data(argv[1], &web_node_ops);
			if (other == NULL || other->web != web ||
			    other->node->tag == HTML_TAG_TEXT) {
				js_throw(vm, "TypeError: element from this "
					     "document required");
				return (result);
			}
			web_insert(web, parent, other->node, reference);
			return (argv[1]);
		}
		text = js_to_string(vm, argv[1]);
		if (text == NULL)
			return (result);
		if (op == M_ADJACENT_HTML)
			mutation_html(web, parent, reference, text);
		else {
			node = mutation_text(web, text);
			if (node != NULL)
				web_insert(web, parent, node, reference);
		}
		return (result);
	}
	if (op == M_INSERT_BEFORE || op == M_REPLACE_CHILD) {
		other = argc > 0 ? js_host_data(argv[0], &web_node_ops) : NULL;
		ref_wrap =
		    argc > 1 ? js_host_data(argv[1], &web_node_ops) : NULL;
		if (other == NULL || other->web != web || argc < 2 ||
		    (ref_wrap == NULL && argv[1].type != JS_NULL) ||
		    (op == M_REPLACE_CHILD && ref_wrap == NULL)) {
			js_throw(vm, "TypeError: insert/replace requires "
				     "document nodes");
			return (result);
		}
		reference = ref_wrap != NULL ? ref_wrap->node : NULL;
		if (reference &&
		    (ref_wrap->web != web || reference->parent != target)) {
			js_throw(vm, "NotFoundError: reference is not a child");
			return (result);
		}
		if (reference == other->node)
			return (argv[0]);
		if (op == M_REPLACE_CHILD && web_own(web, reference) != 0)
			return (result);
		if (web_insert(web, target, other->node, reference) == 0 &&
		    op == M_REPLACE_CHILD)
			html_node_detach(reference);
		return (op == M_REPLACE_CHILD ? argv[1] : argv[0]);
	}
	parent = op == M_BEFORE || op == M_AFTER || op == M_REPLACE_WITH
		     ? target->parent
		     : target;
	if (parent == NULL)
		return (result);
	reference = op == M_BEFORE || op == M_REPLACE_WITH ? target
		    : op == M_AFTER   ? target->next_sibling
		    : op == M_PREPEND ? target->first_child
				      : NULL;
	for (i = 0; i < argc; i++) {
		other = js_host_data(argv[i], &web_node_ops);
		if (other != NULL &&
		    (other->web != web ||
		     !mutation_valid(web, parent, other->node)))
			return (result);
	}
	marker = html_node_create("#text");
	if (marker == NULL ||
	    html_node_insert_before(parent, marker, reference) != 0) {
		html_node_free(marker);
		js_throw(vm, "HierarchyRequestError: insertion marker");
		return (result);
	}
	/* A marker survives moves of nodes supplied as arguments, preserving order. */
	if (op == M_REPLACE_CHILDREN) {
		for (node = target->first_child; node;) {
			html_node_t *next;

			next = node->next_sibling;
			if (node != marker) {
				if (web_own(web, node) != 0)
					break;
				html_node_detach(node);
			}
			node = next;
		}
	}
	for (i = 0; i < argc && js_error(vm)[0] == '\0'; i++) {
		other = js_host_data(argv[i], &web_node_ops);
		if (other != NULL)
			node = other->node;
		else {
			text = js_to_string(vm, argv[i]);
			node = text != NULL ? mutation_text(web, text) : NULL;
		}
		if (node == NULL || web_insert(web, parent, node, marker) != 0)
			break;
	}
	html_node_detach(marker);
	html_node_free(marker);
	if (op == M_REPLACE_WITH && js_error(vm)[0] == '\0' &&
	    web_own(web, target) == 0)
		html_node_detach(target);
	web_dirty(web);
	return (result);
}

static void
mutation_method(browser_web *web, js_value target, const char *name, int op)
{
	js_set(web->vm, target, name,
	       js_new_native(web->vm, mutation_call, (void *)(intptr_t)op));
}

void
web_mutation_install(browser_web *web, js_value target)
{
	mutation_method(web, target, "append", M_APPEND);
	mutation_method(web, target, "prepend", M_PREPEND);
	mutation_method(web, target, "before", M_BEFORE);
	mutation_method(web, target, "after", M_AFTER);
	mutation_method(web, target, "replaceWith", M_REPLACE_WITH);
	mutation_method(web, target, "replaceChildren", M_REPLACE_CHILDREN);
	mutation_method(web, target, "insertBefore", M_INSERT_BEFORE);
	mutation_method(web, target, "replaceChild", M_REPLACE_CHILD);
	mutation_method(web, target, "insertAdjacentHTML", M_ADJACENT_HTML);
	mutation_method(web, target, "insertAdjacentText", M_ADJACENT_TEXT);
	mutation_method(web, target, "insertAdjacentElement",
			M_ADJACENT_ELEMENT);
	mutation_method(web, target, "cloneNode", M_CLONE);
	mutation_method(web, target, "createDocumentFragment", M_FRAGMENT);
	mutation_method(web, target, "click", M_CLICK);
	mutation_method(web, target, "focus", M_FOCUS);
	mutation_method(web, target, "blur", M_BLUR);
}

static int
dataset_name(const char *key, char *name, size_t capacity)
{
	size_t used;

	used = 5;
	memcpy(name, "data-", used);
	while (*key) {
		if (used + 2 >= capacity)
			return (-1);
		if (*key >= 'A' && *key <= 'Z') {
			name[used++] = '-';
			name[used++] = (char)tolower((unsigned char)*key);
		} else
			name[used++] = *key;
		key++;
	}
	name[used] = '\0';
	return (0);
}

static int
dataset_get(js_vm *vm, void *userdata, const char *key, js_value *out)
{
	web_node *node;
	const char *value;
	char name[256];

	node = userdata;
	if (dataset_name(key, name, sizeof(name)) != 0)
		return (0);
	value = html_node_get_attr(node->node, name);
	if (value == NULL)
		return (0);
	*out = js_string(vm, value);
	return (1);
}

static int
dataset_set(js_vm *vm, void *userdata, const char *key, js_value value)
{
	web_node *node;
	const char *text;
	char name[256];

	node = userdata;
	text = js_to_string(vm, value);
	if (text == NULL || dataset_name(key, name, sizeof(name)) != 0 ||
	    !web_dom_budget(node->web, strlen(text) + strlen(name) + 2)) {
		js_throw(vm, "RangeError: invalid dataset property");
		return (-1);
	}
	if (html_node_set_attr(node->node, name, text) != 0) {
		js_throw(vm, "Out of memory in dataset");
		return (-1);
	}
	web_dirty(node->web);
	return (1);
}

static int
dataset_remove(js_vm *vm, void *userdata, const char *key)
{
	web_node *node;
	char name[256];

	(void)vm;
	node = userdata;
	if (dataset_name(key, name, sizeof(name)) != 0)
		return (0);
	html_node_set_attr(node->node, name, NULL);
	web_dirty(node->web);
	return (1);
}

static int
dataset_keys(js_vm *vm, void *userdata, js_value *out)
{
	web_node *node;
	html_attr_t *attr;
	const char *p;
	char key[256];
	size_t used;

	node = userdata;
	*out = js_new_array(vm);
	for (attr = node->node->attrs; attr; attr = attr->next) {
		if (strncmp(attr->name, "data-", 5) != 0)
			continue;
		used = 0;
		for (p = attr->name + 5; *p && used + 1 < sizeof(key); p++) {
			if (*p == '-' && p[1] >= 'a' && p[1] <= 'z') {
				key[used++] =
				    (char)toupper((unsigned char)*++p);
			} else
				key[used++] = *p;
		}
		key[used] = '\0';
		if (*p == '\0')
			js_array_push(vm, *out, js_string(vm, key));
	}
	return (1);
}

static const js_host_ops dataset_ops = {.get = dataset_get,
					.set = dataset_set,
					.remove = dataset_remove,
					.keys = dataset_keys};

void
web_dataset_install(web_node *node)
{
	node->dataset = js_new_host(node->web->vm, &dataset_ops, node);
}
