/* !DEFINES!

$define %type xml_node as parsed XML element
$define %func xmlParse as function with args text, out
$define %func xmlFree as procedure with args node
$define %func xmlAttr as function with args node, key

*/

/* !SPACE!

$space %internal xml_skip, xml_name, xml_entity, xml_text, xml_parse_elem
$space %internal xml_add_child, xml_new
$space %export xmlParse, xmlFree, xmlAttr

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


#include <xml.h>
#include <stdlib.h>
#include <string.h>

typedef struct xml_parse {
	const char	*p;
	int		depth;
	int		nodes;
	int		err;
} xml_parse_t;

static int
xml_is_ws(char c)
{
	return (c == ' ' || c == '\t' || c == '\n' || c == '\r');
}

static int
xml_is_name(char c)
{
	return ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
	    (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.' ||
	    c == ':');
}

static void
xml_skip(xml_parse_t *st)
{
	while (st->p[0] != '\0' && xml_is_ws(st->p[0])) {
		st->p++;
	}
}

static void
xml_skip_comment(xml_parse_t *st)
{
	if (st->p[0] == '<' && st->p[1] == '!' && st->p[2] == '-' &&
	    st->p[3] == '-') {
		st->p += 4;
		while (st->p[0] != '\0' &&
		    !(st->p[0] == '-' && st->p[1] == '-' && st->p[2] == '>')) {
			st->p++;
		}
		if (st->p[0] != '\0') {
			st->p += 3;
		}
	}
}

static void
xml_skip_pi(xml_parse_t *st)
{
	if (st->p[0] == '<' && st->p[1] == '?') {
		st->p += 2;
		while (st->p[0] != '\0' &&
		    !(st->p[0] == '?' && st->p[1] == '>')) {
			st->p++;
		}
		if (st->p[0] != '\0') {
			st->p += 2;
		}
	}
}

static void
xml_skip_misc(xml_parse_t *st)
{
	for (;;) {
		xml_skip(st);
		if (st->p[0] == '<' && st->p[1] == '!' && st->p[2] == '-' &&
		    st->p[3] == '-') {
			xml_skip_comment(st);
			continue;
		}
		if (st->p[0] == '<' && st->p[1] == '?') {
			xml_skip_pi(st);
			continue;
		}
		break;
	}
}

static xml_node_t *
xml_new(xml_parse_t *st)
{
	xml_node_t	*n;

	if (st->nodes >= XML_NODE_MAX) {
		st->err = XML_ERR_PARSE;
		return (NULL);
	}
	n = calloc(1, sizeof(*n));
	if (n == NULL) {
		st->err = XML_ERR_NOMEM;
		return (NULL);
	}
	st->nodes++;
	return (n);
}

static void
xml_add_child(xml_node_t *parent, xml_node_t *child)
{
	child->parent = parent;
	if (parent->last == NULL) {
		parent->first = child;
		parent->last = child;
		return;
	}
	child->prev = parent->last;
	parent->last->next = child;
	parent->last = child;
}

static int
xml_copy_name(char *dst, size_t cap, const char **pp)
{
	size_t		n;
	const char	*p;

	p = *pp;
	n = 0;
	if (!xml_is_name(p[0]) || (p[0] >= '0' && p[0] <= '9')) {
		return (-1);
	}
	while (xml_is_name(p[0]) && n + 1 < cap) {
		dst[n] = p[0];
		n++;
		p++;
	}
	dst[n] = '\0';
	*pp = p;
	return (n > 0 ? 0 : -1);
}

static char
xml_entity(xml_parse_t *st)
{
	if (st->p[0] != '&') {
		return (st->p[0]);
	}
	if (strncmp(st->p, "&lt;", 4) == 0) {
		st->p += 3;
		return ('<');
	}
	if (strncmp(st->p, "&gt;", 4) == 0) {
		st->p += 3;
		return ('>');
	}
	if (strncmp(st->p, "&amp;", 5) == 0) {
		st->p += 4;
		return ('&');
	}
	if (strncmp(st->p, "&quot;", 6) == 0) {
		st->p += 5;
		return ('"');
	}
	if (strncmp(st->p, "&apos;", 6) == 0) {
		st->p += 5;
		return ('\'');
	}
	return ('&');
}

static void
xml_read_quoted(xml_parse_t *st, char *dst, size_t cap)
{
	char	q;
	size_t	n;

	q = st->p[0];
	if (q != '"' && q != '\'') {
		st->err = XML_ERR_PARSE;
		return;
	}
	st->p++;
	n = 0;
	while (st->p[0] != '\0' && st->p[0] != q && n + 1 < cap) {
		dst[n] = xml_entity(st);
		n++;
		st->p++;
	}
	dst[n] = '\0';
	if (st->p[0] == q) {
		st->p++;
	} else {
		st->err = XML_ERR_PARSE;
	}
}

static xml_node_t	*xml_parse_elem(xml_parse_t *st);

static xml_node_t *
xml_parse_elem(xml_parse_t *st)
{
	xml_node_t	*node, *child;
	size_t		tn;
	int		self_close;

	xml_skip_misc(st);
	if (st->p[0] != '<') {
		st->err = XML_ERR_PARSE;
		return (NULL);
	}
	st->p++;
	if (st->p[0] == '/') {
		st->err = XML_ERR_PARSE;
		return (NULL);
	}
	if (st->depth >= XML_DEPTH_MAX) {
		st->err = XML_ERR_PARSE;
		return (NULL);
	}
	node = xml_new(st);
	if (node == NULL) {
		return (NULL);
	}
	if (xml_copy_name(node->name, sizeof(node->name), &st->p) != 0) {
		st->err = XML_ERR_PARSE;
		xmlFree(node);
		return (NULL);
	}
	self_close = 0;
	for (;;) {
		xml_skip(st);
		if (st->p[0] == '/') {
			st->p++;
			xml_skip(st);
			if (st->p[0] != '>') {
				st->err = XML_ERR_PARSE;
				xmlFree(node);
				return (NULL);
			}
			st->p++;
			self_close = 1;
			break;
		}
		if (st->p[0] == '>') {
			st->p++;
			break;
		}
		if (node->nattr >= XML_ATTR_MAX) {
			st->err = XML_ERR_PARSE;
			xmlFree(node);
			return (NULL);
		}
		if (xml_copy_name(node->attrs[node->nattr].key,
		    sizeof(node->attrs[0].key), &st->p) != 0) {
			st->err = XML_ERR_PARSE;
			xmlFree(node);
			return (NULL);
		}
		xml_skip(st);
		if (st->p[0] != '=') {
			st->err = XML_ERR_PARSE;
			xmlFree(node);
			return (NULL);
		}
		st->p++;
		xml_skip(st);
		xml_read_quoted(st, node->attrs[node->nattr].value,
		    sizeof(node->attrs[0].value));
		if (st->err != 0) {
			xmlFree(node);
			return (NULL);
		}
		node->nattr++;
	}
	if (self_close) {
		return (node);
	}
	st->depth++;
	tn = 0;
	for (;;) {
		xml_skip_misc(st);
		if (st->p[0] == '\0') {
			st->err = XML_ERR_PARSE;
			st->depth--;
			xmlFree(node);
			return (NULL);
		}
		if (st->p[0] == '<' && st->p[1] == '/') {
			st->p += 2;
			{
				char	end[XML_NAME_MAX];

				if (xml_copy_name(end, sizeof(end), &st->p) !=
				    0 || strcmp(end, node->name) != 0) {
					st->err = XML_ERR_PARSE;
					st->depth--;
					xmlFree(node);
					return (NULL);
				}
			}
			xml_skip(st);
			if (st->p[0] != '>') {
				st->err = XML_ERR_PARSE;
				st->depth--;
				xmlFree(node);
				return (NULL);
			}
			st->p++;
			break;
		}
		if (st->p[0] == '<') {
			child = xml_parse_elem(st);
			if (child == NULL) {
				st->depth--;
				xmlFree(node);
				return (NULL);
			}
			xml_add_child(node, child);
			continue;
		}
		while (st->p[0] != '\0' && st->p[0] != '<' &&
		    tn + 1 < sizeof(node->text)) {
			node->text[tn] = xml_entity(st);
			tn++;
			st->p++;
		}
		node->text[tn] = '\0';
	}
	st->depth--;
	return (node);
}

int
xmlParse(const char *text, xml_node_t **out)
{
	xml_parse_t	st;
	xml_node_t	*root;

	if (text == NULL || out == NULL) {
		return (XML_ERR_INVAL);
	}
	*out = NULL;
	memset(&st, 0, sizeof(st));
	st.p = text;
	xml_skip_misc(&st);
	root = xml_parse_elem(&st);
	if (root == NULL) {
		return (st.err != 0 ? st.err : XML_ERR_PARSE);
	}
	xml_skip_misc(&st);
	if (st.p[0] != '\0') {
		xmlFree(root);
		return (XML_ERR_PARSE);
	}
	*out = root;
	return (XML_OK);
}

void
xmlFree(xml_node_t *node)
{
	xml_node_t	*c, *n;

	if (node == NULL) {
		return;
	}
	c = node->first;
	while (c != NULL) {
		n = c->next;
		xmlFree(c);
		c = n;
	}
	free(node);
}

const char *
xmlAttr(const xml_node_t *node, const char *key)
{
	int	i;

	if (node == NULL || key == NULL) {
		return (NULL);
	}
	for (i = 0; i < node->nattr; i++) {
		if (strcmp(node->attrs[i].key, key) == 0) {
			return (node->attrs[i].value);
		}
	}
	return (NULL);
}
