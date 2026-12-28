/* !DEFINES!

$define %func environment_find as function with args const char *key
$define %func path_variable as function with args const char *key
$define %func environment_list as function with args const char *key,
	Node *value
$define %func environment_get as function with args const char *key
$define %func environment_set as function with args const char *key,
	Node *value
$define %func environment_init as function with args char **envp

*/

/* !SPACE!

$space %internal environment_find, path_variable, environment_list
$space %export environment_get, environment_set, environment_init

*/

/*
 * BSD 2-Clause License
 *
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

#include "sh.h"

static Node *
environment_find(const char *key)
{
	Node *v;

	for (v = sh.environment->a; v; v = v->next) {
		if (SAME(v->text, key)) {
			return (v);
		}
	}
	return (NULL);
}

static int
path_variable(const char *key)
{
	size_t len;

	len = strlen(key);
	return (len >= 4 && SAME(key + len - 4, "PATH"));
}

/* Preserve spaces and empty fields; only path variables split on import. */
static Node *
environment_list(const char *key, Node *value)
{
	const char *s, *end;
	Node *items, *it, *v;

	items = list();
	if (value->kind == LIST) {
		for (it = value->a; it; it = it->next) {
			v = it->a;
			if (v->kind != STRING && v->kind != NUMBER &&
			    v->kind != BOOLEAN) {
				return (fail("invalid environment list item"));
			}
			if (path_variable(key) && strchr(text(v), ':')) {
				return (fail("':' inside path list item"));
			}
			append(items, string(text(v)));
		}
		return (items);
	}
	if (value->kind != STRING && value->kind != NUMBER &&
	    value->kind != BOOLEAN) {
		return (fail("environment value requires a scalar or list"));
	}
	s = text(value);
	if (path_variable(key)) {
		while ((end = strchr(s, ':'))) {
			append(items, node(STRING, s, end - s));
			s = end + 1;
		}
	}
	append(items, string(s));
	return (items);
}

Node *
environment_get(const char *key)
{
	Node *v;

	v = environment_find(key);
	return (v ? v->a : node(NIL, NULL, 0));
}

/* Publish the typed value and its native environment entry together. */
Node *
environment_set(const char *key, Node *value)
{
	char entry[PATHLEN];
	const char *s;
	char *copy;
	Node *items, *it, *v;
	size_t len, used, slot;
	char separator;

	len = strlen(key);
	if (!len || strchr(key, '=') || len >= sizeof(entry) - 1) {
		return (fail("invalid environment name"));
	}
	v = environment_find(key);
	if (v) {
		slot = v->num;
	} else {
		for (slot = 0; sh.env[slot]; slot++) {
			;
		}
		if (slot == ARGS) {
			return (fail("environment full"));
		}
	}
	items = environment_list(key, value);
	if (!items) {
		return (NULL);
	}
	memcpy(entry, key, len);
	entry[len] = '=';
	used = len + 1;
	separator = path_variable(key) ? ':' : ' ';
	for (it = items->a; it; it = it->next) {
		if (it != items->a) {
			if (used == sizeof(entry) - 1) {
				return (fail("environment entry too long"));
			}
			entry[used++] = separator;
		}
		s = it->a->text;
		len = strlen(s);
		if (len > sizeof(entry) - 1 - used) {
			return (fail("environment entry too long"));
		}
		memcpy(entry + used, s, len);
		used += len;
	}
	entry[used] = 0;
	copy = strdup(entry);
	if (!copy) {
		return (fail("out of memory"));
	}
	if (!v) {
		v = node(BINDING, key, strlen(key));
		v->num = slot;
		v->next = sh.environment->a;
		sh.environment->a = v;
		sh.env[slot + 1] = NULL;
	}
	free(sh.env[slot]);
	sh.env[slot] = copy;
	v->a = items;
	return (boolean(1));
}

int
environment_init(char **envp)
{
	static char *entries[ARGS + 1];
	char key[PATHLEN];
	const char *equal;
	size_t len;

	sh.environment = node(SCOPE, NULL, 0);
	sh.env = environ = entries;
	for (; envp && *envp; envp++) {
		equal = strchr(*envp, '=');
		if (!equal || equal == *envp) {
			fail("invalid inherited environment entry");
			return (-1);
		}
		len = equal - *envp;
		if (len >= sizeof(key)) {
			fail("environment name too long");
			return (-1);
		}
		memcpy(key, *envp, len);
		key[len] = 0;
		if (!environment_set(key, string(equal + 1))) {
			return (-1);
		}
	}
	if (!environment_find("PATH") &&
	    !environment_set("PATH", string("/usr/bin"))) {
		return (-1);
	}
	return (0);
}
