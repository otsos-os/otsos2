/* !DEFINES!

$define %type pkg_relations as cursor for binary Debian relations
$define %func relation_space as procedure with args text, offset
$define %func relation_name_byte as function with args byte, first
$define %func relation_version as function with args text, offset, relation
$define %func pkg_relations_init as procedure with args cursor, expression
$define %func pkg_relation_next as function with args cursor, relation

*/

/* !SPACE!

$space %internal relation_space, relation_name_byte, relation_version
$space %export pkg_relations_init, pkg_relation_next

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include <pkg.h>
#include <stdlib.h>
#include <string.h>

static void
relation_space(const char *text, size_t *offset)
{
	while (text[*offset] == ' ' || text[*offset] == '\t' ||
	       text[*offset] == '\n' || text[*offset] == '\r') {
		(*offset)++;
	}
}

static int
relation_name_byte(unsigned char c, int first)
{
	if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
		return (1);
	}
	return (!first && (c == '+' || c == '-' || c == '.'));
}

static int
relation_version(const char *text, size_t *offset, struct pkg_relation *rel)
{
	char *version;
	size_t i, begin;
	int ret;

	i = *offset + 1;
	relation_space(text, &i);
	if (text[i] == '=' && text[i + 1] != '=') {
		rel->op = PKG_REL_EQ;
		i++;
	} else if (text[i] == '<' && text[i + 1] == '<') {
		rel->op = PKG_REL_LT;
		i += 2;
	} else if (text[i] == '<' && text[i + 1] == '=') {
		rel->op = PKG_REL_LE;
		i += 2;
	} else if (text[i] == '>' && text[i + 1] == '>') {
		rel->op = PKG_REL_GT;
		i += 2;
	} else if (text[i] == '>' && text[i + 1] == '=') {
		rel->op = PKG_REL_GE;
		i += 2;
	} else {
		return (PKG_EFORMAT);
	}
	relation_space(text, &i);
	begin = i;
	while (text[i] != 0 && text[i] != ')' && text[i] != ' ' &&
	       text[i] != '\t' && text[i] != '\n' && text[i] != '\r') {
		i++;
	}
	rel->version.data = text + begin;
	rel->version.size = i - begin;
	ret = pkg_slice_copy(rel->version, &version);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = pkg_version_valid(version) ? PKG_OK : PKG_EFORMAT;
	free(version);
	if (ret != PKG_OK) {
		return (ret);
	}
	relation_space(text, &i);
	if (text[i] != ')') {
		return (PKG_EFORMAT);
	}
	*offset = i + 1;
	return (PKG_OK);
}

void
pkg_relations_init(struct pkg_relations *cursor, const char *expression)
{
	cursor->text = expression == NULL ? "" : expression;
	cursor->offset = 0;
	cursor->done = 0;
}

int
pkg_relation_next(struct pkg_relations *cursor, struct pkg_relation *rel)
{
	const char *text;
	size_t i, begin;
	int ret;

	if (cursor == NULL || rel == NULL || cursor->text == NULL) {
		return (PKG_EINVAL);
	}
	if (cursor->done) {
		return (PKG_DONE);
	}
	text = cursor->text;
	i = cursor->offset;
	relation_space(text, &i);
	if (text[i] == 0) {
		cursor->done = 1;
		return (cursor->offset == 0 ? PKG_DONE : PKG_EFORMAT);
	}
	memset(rel, 0, sizeof(*rel));
	begin = i;
	while (relation_name_byte(text[i], i == begin)) {
		i++;
	}
	if (i - begin < 2) {
		return (PKG_EFORMAT);
	}
	rel->name.data = text + begin;
	rel->name.size = i - begin;
	if (text[i] == ':') {
		begin = ++i;
		while ((text[i] >= 'a' && text[i] <= 'z') ||
		       (text[i] >= '0' && text[i] <= '9') || text[i] == '-') {
			i++;
		}
		if (i == begin) {
			return (PKG_EFORMAT);
		}
		rel->architecture.data = text + begin;
		rel->architecture.size = i - begin;
	}
	relation_space(text, &i);
	if (text[i] == '(') {
		ret = relation_version(text, &i, rel);
		if (ret != PKG_OK) {
			return (ret);
		}
		relation_space(text, &i);
	}
	/* Architecture restrictions/profiles belong to source Build-Depends. */
	if (text[i] != 0 && text[i] != ',' && text[i] != '|') {
		return (PKG_EFORMAT);
	}
	rel->alternative = text[i] == '|';
	if (text[i] == 0) {
		cursor->done = 1;
	} else {
		i++;
	}
	cursor->offset = i;
	return (PKG_ITEM);
}
