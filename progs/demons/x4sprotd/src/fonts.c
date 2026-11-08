/* !DEFINES!

$define %type x4_font as immutable retained TrueType face and legacy metrics
$define %func font_find as function with args x4_peer_t *peer, uint32_t id,
	int named
$define %func pixel_floor as function with args float value
$define %func pixel_ceil as function with args float value
$define %func x4FontMetrics as function with args x4_font_t *font, uint32_t
	codepoint, x4_char_info_t *result
$define %func font_resolve as function with args const char *name, char *path,
	size_t capacity, int32_t *size, uint32_t *last
$define %func font_open as function with args x4_peer_t *peer, uint32_t id,
	const char *name
$define %func x4FontAcquire as function with args x4_peer_t *peer, uint32_t id
$define %func x4FontInformation as function with args const x4_font_t *font
$define %func x4FontRelease as procedure with args x4_font_t *font
$define %func x4FontDraw as function with args x4_font_t *font, libg_context_t
	*graphics, int32_t x, int32_t y, uint32_t codepoint, uint32_t color
$define %func x4FontsDispatch as function with args x4_peer_t *peer, const
	x4_packet_t *request, x4_packet_t *reply
$define %func x4FontsClose as procedure with args x4_peer_t *peer

*/

/* !SPACE!

$space %internal font_find, pixel_floor, pixel_ceil, font_resolve, font_open
$space %export x4FontMetrics, x4FontAcquire, x4FontRelease, x4FontDraw,
	x4FontsDispatch, x4FontsClose
$space %export x4FontInformation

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

#include "daemon.h"

#include <libttf.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct x4_font {
	struct x4_font *next;
	x4_peer_t *peer;
	ttf_font_t *face;
	x4_font_info_t info;
	char *path;
	uint32_t references;
	int named;
};

static x4_font_t *
font_find(x4_peer_t *peer, uint32_t id, int named)
{
	x4_font_t *font;

	for (font = peer->fonts; font != NULL; font = font->next) {
		if (font->info.id == id && (!named || font->named)) {
			return (font);
		}
	}
	return (NULL);
}

static int32_t
pixel_floor(float value)
{
	int32_t integer;

	integer = (int32_t)value;
	return (value < integer ? integer - 1 : integer);
}

static int32_t
pixel_ceil(float value)
{
	int32_t integer;

	integer = (int32_t)value;
	return (value > integer ? integer + 1 : integer);
}

int
x4FontMetrics(x4_font_t *font, uint32_t codepoint, x4_char_info_t *result)
{
	ttf_metrics_h_t metric;
	ttf_glyph_id glyph;
	int32_t advance, left, top;
	float scale;

	memset(result, 0, sizeof(*result));
	glyph = ttfGlyphIndex(font->face, codepoint);
	if (glyph == TTF_GLYPH_MISSING) {
		return (0);
	}
	scale = ttfScaleForSize(font->face, (float)font->info.size);
	if (ttfGlyphMetrics(font->face, glyph, &metric) != TTF_OK ||
	    ttfGlyphPixelMetrics(font->face, glyph, (float)font->info.size,
	    &advance, &left, &top) != TTF_OK) {
		return (EINVAL);
	}
	result->left = pixel_floor(metric.min_x * scale);
	result->right = pixel_ceil(metric.max_x * scale);
	result->width = advance;
	result->ascent = pixel_ceil(metric.max_y * scale);
	result->descent = -pixel_floor(metric.min_y * scale);
	if (result->left < INT16_MIN || result->right > INT16_MAX ||
	    result->width < INT16_MIN || result->width > INT16_MAX ||
	    result->ascent < INT16_MIN || result->ascent > INT16_MAX ||
	    result->descent < INT16_MIN || result->descent > INT16_MAX) {
		return (EINVAL);
	}
	return (0);
}

static int
font_resolve(const char *name, char *path, size_t capacity, int32_t *size,
    uint32_t *last)
{
	char *copy, *parts[14], *separator, *end;
	const char *family;
	long pixels, points, dpi;
	size_t index, length;
	int mono;

	*size = 13;
	*last = 255;
	copy = NULL;
	family = name;
	if (name[0] == '/') {
		if (strlen(name) >= capacity) {
			return (EINVAL);
		}
		strcpy(path, name);
		return (0);
	}
	if (name[0] == '-') {
		copy = strdup(name + 1);
		if (copy == NULL) {
			return (ENOMEM);
		}
		parts[0] = copy;
		for (index = 1; index < 14; index++) {
			separator = strchr(parts[index - 1], '-');
			if (separator == NULL) {
				free(copy);
				return (EINVAL);
			}
			*separator = 0;
			parts[index] = separator + 1;
		}
		family = parts[1];
		pixels = strtol(parts[6], &end, 10);
		if (end != parts[6] && *end == 0 && pixels > 0) {
			*size = (int32_t)pixels;
		} else {
			points = strtol(parts[7], &end, 10);
			if (end != parts[7] && *end == 0 && points > 0) {
				dpi = strtol(parts[9], &end, 10);
				if (end == parts[9] || *end != 0 || dpi <= 0) {
					dpi = 96;
				}
				if (points > INT32_MAX / dpi) {
					free(copy);
					return (EINVAL);
				}
				*size = (int32_t)(points * dpi / 720);
			}
		}
		if (strcasecmp(parts[12], "iso10646") == 0) {
			*last = 65535;
		}
	}
	mono = strcasecmp(family, "fixed") == 0 ||
	    strcasecmp(family, "monospace") == 0 ||
	    strcasecmp(family, "courier") == 0 ||
	    strcasecmp(family, "noto sans mono") == 0 ||
	    strcmp(family, "*") == 0 || strcmp(family, "XtDefaultFont") == 0;
	if (!mono && strcasecmp(family, "variable") != 0 &&
	    strcasecmp(family, "sans") != 0 &&
	    strcasecmp(family, "sans-serif") != 0 &&
	    strcasecmp(family, "helvetica") != 0 &&
	    strcasecmp(family, "arial") != 0 &&
	    strcasecmp(family, "google sans") != 0) {
		free(copy);
		return (ENOENT);
	}
	length = strlen(mono ? LIBG_DEFAULT_MONOSPACE_FONT : LIBG_DEFAULT_FONT);
	if (length >= capacity || *size <= 0 || *size > INT16_MAX) {
		free(copy);
		return (EINVAL);
	}
	strcpy(path, mono ? LIBG_DEFAULT_MONOSPACE_FONT : LIBG_DEFAULT_FONT);
	free(copy);
	return (0);
}

static x4_font_t *
font_open(x4_peer_t *peer, uint32_t id, const char *name)
{
	x4_char_info_t metric;
	ttf_font_metrics_t vertical;
	char path[512];
	x4_font_t *font;
	uint32_t codepoint, last;
	int32_t size;
	int result, have;

	result = font_resolve(name, path, sizeof(path), &size, &last);
	if (result != 0) {
		errno = result;
		return (NULL);
	}
	font = calloc(1, sizeof(*font));
	if (font == NULL) {
		return (NULL);
	}
	font->path = strdup(path);
	if (font->path == NULL || ttfLoadFile(path, &font->face) != TTF_OK) {
		free(font->path);
		free(font);
		errno = ENOENT;
		return (NULL);
	}
	font->info.id = id;
	font->info.first = 0;
	font->info.last = last;
	font->info.size = size;
	font->info.default_char = '?';
	if (ttfFontMetrics(font->face, (float)size, &vertical) != TTF_OK) {
		ttfFree(font->face);
		free(font->path);
		free(font);
		errno = EINVAL;
		return (NULL);
	}
	font->info.ascent = vertical.ascent;
	font->info.descent = vertical.descent;
	font->info.all_exist = 1;
	have = 0;
	for (codepoint = 0; codepoint <= last; codepoint++) {
		if (ttfGlyphIndex(font->face, codepoint) == TTF_GLYPH_MISSING) {
			font->info.all_exist = 0;
			continue;
		}
		result = x4FontMetrics(font, codepoint, &metric);
		if (result != 0) {
			ttfFree(font->face);
			free(font->path);
			free(font);
			errno = result;
			return (NULL);
		}
		if (!have) {
			font->info.minimum = font->info.maximum = metric;
			have = 1;
		} else {
#define FONT_BOUND(member) \
	if (metric.member < font->info.minimum.member) { \
		font->info.minimum.member = metric.member; \
	} \
	if (metric.member > font->info.maximum.member) { \
		font->info.maximum.member = metric.member; \
	}
			FONT_BOUND(left)
			FONT_BOUND(right)
			FONT_BOUND(width)
			FONT_BOUND(ascent)
			FONT_BOUND(descent)
#undef FONT_BOUND
		}
	}
	font->peer = peer;
	font->references = 1;
	font->named = 1;
	font->next = peer->fonts;
	peer->fonts = font;
	return (font);
}

x4_font_t *
x4FontAcquire(x4_peer_t *peer, uint32_t id)
{
	x4_font_t *font;

	font = font_find(peer, id, 1);
	if (font == NULL && id == 0) {
		font = font_open(peer, 0, "fixed");
	}
	if (font == NULL || font->references == UINT32_MAX) {
		return (NULL);
	}
	font->references++;
	return (font);
}

const x4_font_info_t *
x4FontInformation(const x4_font_t *font)
{
	return (&font->info);
}

void
x4FontRelease(x4_font_t *font)
{
	x4_font_t **link;

	if (font == NULL || --font->references != 0) {
		return;
	}
	for (link = &font->peer->fonts; *link != NULL; link = &(*link)->next) {
		if (*link == font) {
			*link = font->next;
			break;
		}
	}
	ttfFree(font->face);
	free(font->path);
	free(font);
}

int
x4FontDraw(x4_font_t *font, libg_context_t *graphics, int32_t x, int32_t y,
    uint32_t codepoint, uint32_t color)
{
	ttf_glyph_t *bitmap;
	ttf_glyph_id glyph;
	float scale;
	int32_t advance;

	glyph = ttfGlyphIndex(font->face, codepoint);
	if (glyph == TTF_GLYPH_MISSING) {
		glyph = ttfGlyphIndex(font->face, font->info.default_char);
	}
	if (glyph == TTF_GLYPH_MISSING) {
		return (0);
	}
	scale = ttfScaleForSize(font->face, (float)font->info.size);
	if (ttfRenderGlyph(font->face, glyph, scale, &bitmap) != TTF_OK) {
		errno = ENOMEM;
		return (-1);
	}
	advance = libgGlyphDraw(graphics, bitmap, x, y, color,
	    LIBG_GLYPH_MONOCHROME);
	ttfGlyphFree(bitmap);
	return (advance);
}

int
x4FontsDispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply)
{
	x4_char_info_t metric;
	x4_font_t *font;
	char *name;
	uint32_t range[2], index;
	size_t length;
	int result;

	if (request->opcode < X4_OP_FONT_OPEN ||
	    request->opcode > X4_OP_FONT_METRICS) {
		return (0);
	}
	length = request->length - X4_PACKET_HEADER;
	if (request->opcode == X4_OP_FONT_OPEN) {
		if (request->object == 0 || length == 0 ||
		    memchr(request->data, 0, length) != NULL ||
		    font_find(peer, request->object, 1) != NULL) {
			reply->status = EINVAL;
			return (1);
		}
		name = malloc(length + 1);
		if (name == NULL) {
			reply->status = ENOMEM;
			return (1);
		}
		memcpy(name, request->data, length);
		name[length] = 0;
		font = font_open(peer, request->object, name);
		free(name);
		if (font == NULL) {
			reply->status = errno != 0 ? errno : ENOMEM;
			return (1);
		}
		memcpy(reply->data, &font->info, sizeof(font->info));
		reply->length += sizeof(font->info);
		return (1);
	}
	font = request->object != 0 ? font_find(peer, request->object, 1) : NULL;
	if (font == NULL && (request->opcode == X4_OP_FONT_INFO ||
	    request->opcode == X4_OP_FONT_METRICS)) {
		font = x4GraphicsFont(peer, request->object);
	}
	if (font == NULL) {
		reply->status = ENOENT;
		return (1);
	}
	if (request->opcode == X4_OP_FONT_CLOSE) {
		if (length != 0) {
			reply->status = EINVAL;
		} else {
			font->named = 0;
			x4FontRelease(font);
		}
		return (1);
	}
	if (request->opcode == X4_OP_FONT_INFO) {
		if (length != 0) {
			reply->status = EINVAL;
		} else {
			memcpy(reply->data, &font->info, sizeof(font->info));
			reply->length += sizeof(font->info);
		}
		return (1);
	}
	if (length != sizeof(range)) {
		reply->status = EINVAL;
		return (1);
	}
	memcpy(range, request->data, sizeof(range));
	if (range[0] > 0x10ffff || range[1] > 128 ||
	    range[1] > 0x110000u - range[0]) {
		reply->status = EINVAL;
		return (1);
	}
	for (index = 0; index < range[1]; index++) {
		result = x4FontMetrics(font, range[0] + index, &metric);
		if (result != 0) {
			reply->status = result;
			return (1);
		}
		memcpy(reply->data + index * sizeof(metric), &metric, sizeof(metric));
	}
	reply->length += range[1] * sizeof(metric);
	return (1);
}

void
x4FontsClose(x4_peer_t *peer)
{
	x4_font_t *font;

	while (peer->fonts != NULL) {
		font = peer->fonts;
		peer->fonts = font->next;
		ttfFree(font->face);
		free(font->path);
		free(font);
	}
}
