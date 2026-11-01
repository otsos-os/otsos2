/* !DEFINES!

$define %func libg_binding_find as function with args const libg_binding_t *,
	size_t, const char *
$define %func libg_bind_node as function with args libg_elem_t *, const
	libg_binding_t *, size_t, const libg_action_t *, size_t, void *
$define %func libgXmlBind as function with args libg_elem_t *, const
	libg_binding_t *, size_t, const libg_action_t *, size_t, void *
$define %func libg_elem_binding_write as procedure with args libg_elem_t *, int
$define %func libgXmlRefresh as function with args libg_elem_t *

*/

/* !SPACE!

$space %internal libg_binding_find
$space %internal libg_bind_node
$space %export libgXmlBind
$space %export libg_elem_binding_write
$space %export libgXmlRefresh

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

#include <libg.h>
#include <string.h>

#include "libg_int.h"

static const libg_binding_t *
libg_binding_find(const libg_binding_t *bindings, size_t count,
		  const char *name)
{
	size_t i;

	for (i = 0; i < count; i++) {
		if (bindings[i].name != NULL &&
		    strcmp(bindings[i].name, name) == 0) {
			return (&bindings[i]);
		}
	}
	return (NULL);
}

static int
libg_bind_node(libg_elem_t *elem, const libg_binding_t *bindings,
	       size_t binding_count, const libg_action_t *actions,
	       size_t action_count, void *userdata)
{
	libg_elem_t *child;
	libg_expr_t *expr;
	const libg_binding_t *binding;
	size_t i;
	int prop, kind, event, found;

	for (prop = 0; prop < LIBG_PROP_COUNT; prop++) {
		expr = &elem->properties[prop];
		if (expr->name[0] == '\0') {
			continue;
		}
		kind = LIBG_BIND_BOOL;
		if (prop == LIBG_PROP_TEXT || prop == LIBG_PROP_SOURCE) {
			kind = LIBG_BIND_STRING;
		} else if (prop == LIBG_PROP_VALUE ||
			   prop == LIBG_PROP_SELECTED) {
			kind = LIBG_BIND_INT;
		} else if (prop == LIBG_PROP_ITEMS) {
			kind = LIBG_BIND_LIST;
		}
		binding =
		    libg_binding_find(bindings, binding_count, expr->name);
		if (binding == NULL || binding->data == NULL ||
		    binding->kind != kind ||
		    ((kind == LIBG_BIND_INT || kind == LIBG_BIND_BOOL) &&
		     binding->capacity < sizeof(int32_t)) ||
		    (kind == LIBG_BIND_LIST &&
		     binding->capacity < sizeof(libg_list_model_t)) ||
		    (expr->negate && kind != LIBG_BIND_BOOL)) {
			return (LIBG_ERR_INVAL);
		}
		if (kind == LIBG_BIND_STRING &&
		    (binding->capacity == 0 ||
		     memchr(binding->data, '\0', binding->capacity) == NULL)) {
			return (LIBG_ERR_INVAL);
		}
		expr->binding = binding;
		if (prop == LIBG_PROP_TEXT &&
		    (elem->kind == LIBG_KIND_TEXTBOX ||
		     elem->kind == LIBG_KIND_PASSWORD) &&
		    elem->max_length >= binding->capacity) {
			elem->max_length = binding->capacity - 1;
		}
	}
	for (event = 0; event < LIBG_EVENT_COUNT; event++) {
		if (elem->action_names[event][0] == '\0') {
			continue;
		}
		found = 0;
		for (i = 0; i < action_count; i++) {
			if (strcmp(actions[i].name,
				   elem->action_names[event]) == 0 &&
			    actions[i].invoke != NULL) {
				elem->handlers[event] = actions[i].invoke;
				elem->handler_data[event] = userdata;
				found = 1;
				break;
			}
		}
		if (!found) {
			return (LIBG_ERR_INVAL);
		}
	}
	if (elem->list_drag != NULL && elem->list_drag->action[0] != '\0') {
		found = 0;
		for (i = 0; i < action_count; i++) {
			if (strcmp(actions[i].name,
				elem->list_drag->action) == 0 &&
			    actions[i].invoke != NULL) {
				elem->list_drag->handler = actions[i].invoke;
				elem->list_drag->userdata = userdata;
				found = 1;
				break;
			}
		}
		if (!found) {
			return (LIBG_ERR_INVAL);
		}
	}
	for (child = elem->first; child != NULL; child = child->next) {
		if (libg_bind_node(child, bindings, binding_count, actions,
				   action_count, userdata) != LIBG_OK) {
			return (LIBG_ERR_INVAL);
		}
	}
	return (LIBG_OK);
}

int
libgXmlBind(libg_elem_t *root, const libg_binding_t *bindings,
	    size_t binding_count, const libg_action_t *actions,
	    size_t action_count, void *userdata)
{
	size_t i;
	int result;

	if (root == NULL || (binding_count != 0 && bindings == NULL) ||
	    (action_count != 0 && actions == NULL)) {
		return (LIBG_ERR_INVAL);
	}
	for (i = 0; i < binding_count; i++) {
		if (bindings[i].name == NULL) {
			return (LIBG_ERR_INVAL);
		}
	}
	for (i = 0; i < action_count; i++) {
		if (actions[i].name == NULL) {
			return (LIBG_ERR_INVAL);
		}
	}
	result = libg_bind_node(root, bindings, binding_count, actions,
				action_count, userdata);
	if (result != LIBG_OK) {
		return (result);
	}
	return (libgXmlRefresh(root));
}

void
libg_elem_binding_write(libg_elem_t *elem, int prop)
{
	const libg_binding_t *binding;
	size_t len;
	int value;

	binding = elem->properties[prop].binding;
	if (binding == NULL) {
		return;
	}
	if (prop == LIBG_PROP_TEXT) {
		len = strlen(elem->text);
		if (len < binding->capacity) {
			memcpy(binding->data, elem->text, len + 1);
		}
		return;
	}
	value = 0;
	if (prop == LIBG_PROP_CHECKED) {
		value = elem->checked;
	} else if (prop == LIBG_PROP_SELECTED) {
		value = elem->selected;
	} else if (prop == LIBG_PROP_VALUE) {
		value = elem->value;
	} else {
		return;
	}
	if (elem->properties[prop].negate) {
		value = !value;
	}
	*(int32_t *)binding->data = value;
}

int
libgXmlRefresh(libg_elem_t *root)
{
	static const int properties[LIBG_PROP_COUNT] = {
	    LIBG_PROP_TEXT,	LIBG_PROP_ENABLED, LIBG_PROP_VISIBLE,
	    LIBG_PROP_CHECKED,	LIBG_PROP_VALUE,   LIBG_PROP_ITEMS,
	    LIBG_PROP_SELECTED, LIBG_PROP_SOURCE};
	libg_elem_t *child;
	const libg_binding_t *binding;
	const libg_list_model_t *model;
	int prop, value, result, index;

	if (root == NULL) {
		return (LIBG_ERR_INVAL);
	}
	for (index = 0; index < LIBG_PROP_COUNT; index++) {
		prop = properties[index];
		binding = root->properties[prop].binding;
		if (binding == NULL) {
			continue;
		}
		if ((prop == LIBG_PROP_SOURCE || prop == LIBG_PROP_TEXT) &&
		    memchr(binding->data, '\0', binding->capacity) == NULL) {
			return (LIBG_ERR_INVAL);
		}
		if (prop == LIBG_PROP_SOURCE) {
			result = libgElemSetSource(root, binding->data);
			if (result == LIBG_ERR_NOMEM) {
				return (result);
			}
			continue;
		}
		if (prop == LIBG_PROP_TEXT) {
			result = libgElemTrySetText(root, binding->data);
			if (result != LIBG_OK) {
				return (result);
			}
			continue;
		}
		if (prop == LIBG_PROP_ITEMS) {
			model = binding->data;
			if (root->list_model != model ||
			    root->model_revision != model->revision) {
				result = libgListSetRows(root, model->rows,
							 model->count);
				if (result != LIBG_OK) {
					return (result);
				}
				root->list_model = model;
				root->model_revision = model->revision;
			}
			continue;
		}
		value = *(const int32_t *)binding->data;
		if (root->properties[prop].negate) {
			value = !value;
		}
		switch (prop) {
		case LIBG_PROP_ENABLED:
			libgElemSetEnabled(root, value);
			break;
		case LIBG_PROP_VISIBLE:
			libgElemSetVisible(root, value);
			break;
		case LIBG_PROP_CHECKED:
			libgToggleSet(root, value);
			break;
		case LIBG_PROP_SELECTED:
			if (root->kind == LIBG_KIND_TABS) {
				libgTabsSelect(root, value);
			} else if (root->selected != value) {
				libgListSelect(root, value);
			}
			break;
		case LIBG_PROP_VALUE:
			if (root->value != value) {
				libgSliderSetValue(root, value);
			}
			break;
		default:
			break;
		}
	}
	for (child = root->first; child != NULL; child = child->next) {
		result = libgXmlRefresh(child);
		if (result != LIBG_OK) {
			return (result);
		}
	}
	return (LIBG_OK);
}
