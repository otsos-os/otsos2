/* !DEFINES!

$define %func char_unpack as procedure with args const x4_char_info_t *native,
	XCharStruct *metric
$define %func XLoadFont as function with args Display *public, const char
	*name
$define %func XQueryFont as function with args Display *public, XID id
$define %func XLoadQueryFont as function with args Display *display, const
	char *name
$define %func XUnloadFont as function with args Display *display, Font id
$define %func XFreeFont as function with args Display *display, XFontStruct
	*font
$define %func XFreeFontInfo as function with args char **names, XFontStruct
	*fonts, int count
$define %func font_character as function with args const XFontStruct *font,
	uint32_t codepoint
$define %func text_extents as function with args const XFontStruct *font,
	const void *text, int count, int wide, XCharStruct *overall
$define %func XTextWidth as function with args XFontStruct *font, const char
	*text, int count
$define %func XTextWidth16 as function with args XFontStruct *font, const
	XChar2b *text, int count
$define %func XTextExtents as function with args XFontStruct *font, const char
	*text, int count, int *direction, int *ascent, int *descent, XCharStruct
	*overall
$define %func XTextExtents16 as function with args XFontStruct *font, const
	XChar2b *text, int count, int *direction, int *ascent, int *descent,
	XCharStruct *overall
$define %func XGetFontProperty as function with args XFontStruct *font, Atom
	atom, unsigned long *value
$define %func XListFonts as function with args Display *display, const char
	*pattern, int maximum, int *count
$define %func XFreeFontNames as function with args char **names

*/

/* !SPACE!

$space %internal char_unpack, font_character, text_extents
$space %export XLoadFont, XQueryFont, XLoadQueryFont, XUnloadFont, XFreeFont,
	XFreeFontInfo, XTextWidth, XTextWidth16, XTextExtents, XTextExtents16,
	XGetFontProperty, XListFonts, XFreeFontNames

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

#include "xlib_internal.h"

#include <fnmatch.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static void
char_unpack(const x4_char_info_t *native, XCharStruct *metric)
{
	memset(metric, 0, sizeof(*metric));
	metric->lbearing = (short)native->left;
	metric->rbearing = (short)native->right;
	metric->width = (short)native->width;
	metric->ascent = (short)native->ascent;
	metric->descent = (short)native->descent;
}

Font
XLoadFont(Display *public, const char *name)
{
	x4_packet_t reply;
	Font id;
	size_t length;

	if (name == NULL || (length = strlen(name)) == 0 ||
	    length > X4_PACKET_BYTES) {
		return (None);
	}
	XLockDisplay(public);
	id = _XAllocID(public);
	if (id == None || x4Rpc((x4_display_t *)public, X4_OP_FONT_OPEN,
	    (uint32_t)id, name, length, &reply) != 0) {
		id = None;
	}
	XUnlockDisplay(public);
	return (id);
}

XFontStruct *
XQueryFont(Display *public, XID id)
{
	x4_packet_t reply;
	x4_font_info_t info;
	x4_char_info_t metric;
	XFontStruct *font;
	_XExtension *extension;
	uint32_t range[2];
	size_t count, offset, batch, index;

	XLockDisplay(public);
	if (x4Rpc((x4_display_t *)public, X4_OP_FONT_INFO, (uint32_t)id,
	    NULL, 0, &reply) != 0 ||
	    reply.length != X4_PACKET_HEADER + sizeof(info)) {
		XUnlockDisplay(public);
		return (NULL);
	}
	memcpy(&info, reply.data, sizeof(info));
	if (info.first > info.last || info.last > 65535) {
		XUnlockDisplay(public);
		return (NULL);
	}
	count = info.last - info.first + 1u;
	font = calloc(1, sizeof(*font));
	if (font == NULL) {
		XUnlockDisplay(public);
		return (NULL);
	}
	font->per_char = calloc(count, sizeof(*font->per_char));
	if (font->per_char == NULL) {
		free(font);
		XUnlockDisplay(public);
		return (NULL);
	}
	font->fid = id;
	font->direction = FontLeftToRight;
	font->min_char_or_byte2 = info.first & 255;
	font->max_char_or_byte2 = info.last & 255;
	font->min_byte1 = info.first >> 8;
	font->max_byte1 = info.last >> 8;
	font->default_char = info.default_char;
	font->all_chars_exist = info.all_exist;
	font->ascent = info.ascent;
	font->descent = info.descent;
	char_unpack(&info.minimum, &font->min_bounds);
	char_unpack(&info.maximum, &font->max_bounds);
	for (offset = 0; offset < count; offset += batch) {
		batch = count - offset;
		if (batch > 128) {
			batch = 128;
		}
		range[0] = info.first + (uint32_t)offset;
		range[1] = (uint32_t)batch;
		if (x4Rpc((x4_display_t *)public, X4_OP_FONT_METRICS, (uint32_t)id,
		    range, sizeof(range), &reply) != 0 ||
		    reply.length != X4_PACKET_HEADER + batch * sizeof(metric)) {
			free(font->per_char);
			free(font);
			XUnlockDisplay(public);
			return (NULL);
		}
		for (index = 0; index < batch; index++) {
			memcpy(&metric, reply.data + index * sizeof(metric), sizeof(metric));
			char_unpack(&metric, &font->per_char[offset + index]);
		}
	}
	for (extension = public->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->create_Font != NULL) {
			(void)extension->create_Font(public, font, &extension->codes);
		}
	}
	XUnlockDisplay(public);
	return (font);
}

XFontStruct *
XLoadQueryFont(Display *display, const char *name)
{
	XFontStruct *font;
	Font id;

	id = XLoadFont(display, name);
	if (id == None) {
		return (NULL);
	}
	font = XQueryFont(display, id);
	if (font == NULL) {
		(void)XUnloadFont(display, id);
	}
	return (font);
}

int
XUnloadFont(Display *display, Font id)
{
	return (x4Rpc((x4_display_t *)display, X4_OP_FONT_CLOSE, (uint32_t)id,
	    NULL, 0, NULL) == 0);
}

int
XFreeFont(Display *display, XFontStruct *font)
{
	_XExtension *extension;

	XLockDisplay(display);
	for (extension = display->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->free_Font != NULL) {
			(void)extension->free_Font(display, font, &extension->codes);
		}
	}
	(void)XUnloadFont(display, font->fid);
	(void)_XFreeExtData(font->ext_data);
	free(font->per_char);
	free(font->properties);
	free(font);
	XUnlockDisplay(display);
	return (1);
}

int
XFreeFontInfo(char **names, XFontStruct *fonts, int count)
{
	int index;

	if (names != NULL) {
		(void)XFreeFontNames(names);
	}
	for (index = 0; index < count; index++) {
		(void)_XFreeExtData(fonts[index].ext_data);
		free(fonts[index].properties);
		free(fonts[index].per_char);
	}
	free(fonts);
	return (1);
}

static const XCharStruct *
font_character(const XFontStruct *font, uint32_t codepoint)
{
	const XCharStruct *metric;
	size_t row, column, columns, index;
	int fallback;

	if (font->per_char == NULL) {
		return (&font->min_bounds);
	}
	columns = font->max_char_or_byte2 - font->min_char_or_byte2 + 1;
	for (fallback = 0; fallback < 2; fallback++) {
		row = codepoint >> 8;
		column = codepoint & 255;
		if (row >= font->min_byte1 && row <= font->max_byte1 &&
		    column >= font->min_char_or_byte2 &&
		    column <= font->max_char_or_byte2) {
			index = (row - font->min_byte1) * columns +
			    column - font->min_char_or_byte2;
			metric = &font->per_char[index];
			if (metric->width != 0 || metric->lbearing != 0 ||
			    metric->rbearing != 0 || metric->ascent != 0 ||
			    metric->descent != 0) {
				return (metric);
			}
		}
		codepoint = font->default_char;
	}
	return (NULL);
}

static int
text_extents(const XFontStruct *font, const void *text, int count, int wide,
    XCharStruct *overall)
{
	const XCharStruct *metric;
	const XChar2b *characters;
	const unsigned char *bytes;
	int64_t advance, left, right;
	uint32_t codepoint;
	int index, have;

	if (overall != NULL) {
		memset(overall, 0, sizeof(*overall));
	}
	bytes = text;
	characters = text;
	advance = 0;
	have = 0;
	for (index = 0; index < count; index++) {
		codepoint = wide ? ((uint32_t)characters[index].byte1 << 8) |
		    characters[index].byte2 : bytes[index];
		metric = font_character(font, codepoint);
		if (metric == NULL) {
			continue;
		}
		if (overall != NULL) {
			left = advance + metric->lbearing;
			right = advance + metric->rbearing;
			if (!have || left < overall->lbearing) {
				overall->lbearing = (short)left;
			}
			if (!have || right > overall->rbearing) {
				overall->rbearing = (short)right;
			}
			if (!have || metric->ascent > overall->ascent) {
				overall->ascent = metric->ascent;
			}
			if (!have || metric->descent > overall->descent) {
				overall->descent = metric->descent;
			}
			have = 1;
		}
		advance += metric->width;
	}
	if (overall != NULL) {
		overall->width = (short)advance;
	}
	return (advance > INT_MAX ? INT_MAX :
	    advance < INT_MIN ? INT_MIN : (int)advance);
}

int
XTextWidth(XFontStruct *font, const char *text, int count)
{
	return (text_extents(font, text, count, 0, NULL));
}

int
XTextWidth16(XFontStruct *font, const XChar2b *text, int count)
{
	return (text_extents(font, text, count, 1, NULL));
}

int
XTextExtents(XFontStruct *font, const char *text, int count, int *direction,
    int *ascent, int *descent, XCharStruct *overall)
{
	*direction = (int)font->direction;
	*ascent = font->ascent;
	*descent = font->descent;
	(void)text_extents(font, text, count, 0, overall);
	return (1);
}

int
XTextExtents16(XFontStruct *font, const XChar2b *text, int count,
    int *direction, int *ascent, int *descent, XCharStruct *overall)
{
	*direction = (int)font->direction;
	*ascent = font->ascent;
	*descent = font->descent;
	(void)text_extents(font, text, count, 1, overall);
	return (1);
}

Bool
XGetFontProperty(XFontStruct *font, Atom atom, unsigned long *value)
{
	int index;

	for (index = 0; index < font->n_properties; index++) {
		if (font->properties[index].name == atom) {
			*value = font->properties[index].card32;
			return (True);
		}
	}
	return (False);
}

char **
XListFonts(Display *display, const char *pattern, int maximum, int *count)
{
	static const char *aliases[] = { "fixed", "variable", "monospace", "sans" };
	char **names, *pool;
	size_t index, total, offset;

	(void)display;
	*count = 0;
	total = 0;
	for (index = 0; index < sizeof(aliases) / sizeof(*aliases); index++) {
		if (*count < maximum && fnmatch(pattern, aliases[index], 0) == 0) {
			total += strlen(aliases[index]) + 1;
			(*count)++;
		}
	}
	names = calloc((size_t)*count + 1, sizeof(*names));
	pool = malloc(total != 0 ? total : 1);
	if (names == NULL || pool == NULL) {
		free(names);
		free(pool);
		*count = 0;
		return (NULL);
	}
	offset = 0;
	*count = 0;
	for (index = 0; index < sizeof(aliases) / sizeof(*aliases); index++) {
		if (*count < maximum && fnmatch(pattern, aliases[index], 0) == 0) {
			names[(*count)++] = pool + offset;
			strcpy(pool + offset, aliases[index]);
			offset += strlen(aliases[index]) + 1;
		}
	}
	if (*count == 0) {
		free(pool);
	}
	return (names);
}

int
XFreeFontNames(char **names)
{
	if (names != NULL) {
		free(names[0]);
		free(names);
	}
	return (1);
}
