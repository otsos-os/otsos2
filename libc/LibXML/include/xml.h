/* !DEFINES!

$define %type xml_attr as one XML attribute
$define %type xml_node as parsed XML element
$define %func xmlParse as function with args text, out
$define %func xmlFree as procedure with args node
$define %func xmlAttr as function with args node, key

*/

/* !SPACE!

$space %export xml_attr_t, xml_node_t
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

#ifndef LIBXML_H
#define LIBXML_H

#include <stddef.h>

#define XML_OK		0
#define XML_ERR_INVAL	-1
#define XML_ERR_NOMEM	-2
#define XML_ERR_PARSE	-3

#define XML_NAME_MAX	64
#define XML_ATTR_MAX	16
#define XML_TEXT_MAX	512
#define XML_DEPTH_MAX	32
#define XML_NODE_MAX	2048

typedef struct xml_attr {
	char	key[XML_NAME_MAX];
	char	value[XML_TEXT_MAX];
} xml_attr_t;

typedef struct xml_node {
	char			name[XML_NAME_MAX];
	char			text[XML_TEXT_MAX];
	xml_attr_t		attrs[XML_ATTR_MAX];
	int			nattr;
	struct xml_node		*parent;
	struct xml_node		*first;
	struct xml_node		*last;
	struct xml_node		*next;
	struct xml_node		*prev;
} xml_node_t;

int		xmlParse(const char *text, xml_node_t **out);
void		xmlFree(xml_node_t *node);
const char	*xmlAttr(const xml_node_t *node, const char *key);

#endif
