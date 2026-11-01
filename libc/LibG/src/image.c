/* !DEFINES!

$define %type struct libg_image as fields img, svg
$define %type struct libg_image_bounds as fields x0, y0, x1, y1
$define %type libg_image_bounds_t as struct libg_image_bounds
$define %func libg_image_svg as function with args const void *, size_t
$define %func libg_image_map_err as function with args int
$define %func libg_image_clip as function with args const libg_context_t *,
	int32_t, int32_t, int32_t, int32_t, libg_image_bounds_t *
$define %func libg_image_blit_span as procedure with args uint32_t *, const
	uint32_t *, uint32_t
$define %func libgImageProbe as function with args const void *, size_t
$define %func libgImageLoad as function with args const void *, size_t,
	libg_image_t **
$define %func libgImageLoadFile as function with args const char *, libg_image_t
	**
$define %func libgImageFree as procedure with args libg_image_t *
$define %func libgImageWidth as function with args const libg_image_t *
$define %func libgImageHeight as function with args const libg_image_t *
$define %func libgImageDraw as procedure with args libg_context_t *, const
	libg_image_t *, int32_t, int32_t
$define %func libgImageDrawScaled as procedure with args libg_context_t *, const
	libg_image_t *, libg_rect_t
$define %func libgImageDrawCover as procedure with args libg_context_t *, const
	libg_image_t *, libg_rect_t
$define %func libgImageStrerror as function with args int

*/

/* !SPACE!

$space %internal libg_image_svg
$space %internal libg_image_map_err
$space %internal libg_image_clip
$space %internal libg_image_blit_span
$space %export libgImageProbe
$space %export libgImageLoad
$space %export libgImageLoadFile
$space %export libgImageFree
$space %export libgImageWidth
$space %export libgImageHeight
$space %export libgImageDraw
$space %export libgImageDrawScaled
$space %export libgImageDrawCover
$space %export libgImageStrerror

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
#include <libimage.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "libg_int.h"
struct libg_image {
	li_image_t *img;
	svg_doc_t *svg;
};

typedef struct libg_image_bounds {
	int32_t x0, y0, x1, y1;
} libg_image_bounds_t;

static int
libg_image_svg(const void *data, size_t len)
{
	const unsigned char *bytes;
	size_t i;
	unsigned char next, quote;

	if (data == NULL || len < 5) {
		return (0);
	}
	bytes = data;
	i = len >= 3 && memcmp(bytes, "\xef\xbb\xbf", 3) == 0 ? 3 : 0;
	/* Only the document element identifies SVG, never an embedded icon. */
	while (i < len) {
		while (i < len && (bytes[i] == ' ' || bytes[i] == '\t' ||
				   bytes[i] == '\r' || bytes[i] == '\n'))
			i++;
		if (len - i >= 4 && memcmp(bytes + i, "<!--", 4) == 0) {
			i += 4;
			while (len - i >= 3 && memcmp(bytes + i, "-->", 3) != 0)
				i++;
			if (len - i < 3)
				return (0);
			i += 3;
			continue;
		}
		if (len - i >= 2 && bytes[i] == '<' && bytes[i + 1] == '?') {
			i += 2;
			while (len - i >= 2 && memcmp(bytes + i, "?>", 2) != 0)
				i++;
			if (len - i < 2)
				return (0);
			i += 2;
			continue;
		}
		if (len - i >= 9 &&
		    strncasecmp((const char *)bytes + i, "<!DOCTYPE", 9) == 0) {
			i += 9;
			quote = 0;
			while (i < len) {
				next = bytes[i++];
				if (quote) {
					if (next == quote)
						quote = 0;
				} else if (next == '\'' || next == '"')
					quote = next;
				else if (next == '>')
					break;
			}
			continue;
		}
		if (len - i < 5 || memcmp(bytes + i, "<svg", 4) != 0)
			return (0);
		next = bytes[i + 4];
		return (next == '>' || next == '/' || next == ' ' ||
			next == '\t' || next == '\r' || next == '\n');
	}
	return (0);
}

static int
libg_image_map_err(int err)
{
	switch (err) {
	case LI_OK:
		return (LIBG_OK);
	case LI_ERR_NOMEM:
		return (LIBG_ERR_NOMEM);
	case LI_ERR_INVAL:
		return (LIBG_ERR_INVAL);
	default:
		return (LIBG_ERR_DRIVER);
	}
}

static int
libg_image_clip(const libg_context_t *ctx, int32_t x, int32_t y, int32_t w,
		int32_t h, libg_image_bounds_t *out)
{
	out->x0 = x;
	out->y0 = y;
	out->x1 = x + w;
	out->y1 = y + h;

	if (ctx->clip_valid) {
		if (out->x0 < ctx->clip_x0) {
			out->x0 = ctx->clip_x0;
		}
		if (out->y0 < ctx->clip_y0) {
			out->y0 = ctx->clip_y0;
		}
		if (out->x1 > ctx->clip_x1) {
			out->x1 = ctx->clip_x1;
		}
		if (out->y1 > ctx->clip_y1) {
			out->y1 = ctx->clip_y1;
		}
	}
	if (out->x0 < 0) {
		out->x0 = 0;
	}
	if (out->y0 < 0) {
		out->y0 = 0;
	}
	if (out->x1 > (int32_t)ctx->width) {
		out->x1 = (int32_t)ctx->width;
	}
	if (out->y1 > (int32_t)ctx->height) {
		out->y1 = (int32_t)ctx->height;
	}
	if (out->x0 >= out->x1 || out->y0 >= out->y1) {
		return (0);
	}
	return (1);
}

static void
libg_image_blit_span(uint32_t *dst, const uint32_t *src, uint32_t count)
{
	uint32_t pixel, i;

	for (i = 0; i < count; i++) {
		pixel = src[i];
		if ((pixel >> 24) == 0xffu) {
			dst[i] = pixel;
		} else if ((pixel >> 24) != 0u) {
			dst[i] = libg_blend(dst[i], pixel);
		}
	}
}

int
libgImageProbe(const void *data, size_t len)
{
	if (!data || len == 0) {
		return (0);
	}
	return (li_probe(data, len) != LI_FORMAT_UNKNOWN ||
		libg_image_svg(data, len));
}

int
libgImageLoad(const void *data, size_t len, libg_image_t **out)
{
	libg_image_t *wrap;
	char *xml;
	int result;

	if (out == NULL || data == NULL || len == 0 || len > 32 * 1024 * 1024) {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	wrap = calloc(1, sizeof(*wrap));
	if (wrap == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	if (li_probe(data, len) != LI_FORMAT_UNKNOWN) {
		result =
		    libg_image_map_err(li_load_memory(data, len, &wrap->img));
	} else if (libg_image_svg(data, len)) {
		xml = malloc(len + 1);
		if (xml == NULL) {
			free(wrap);
			return (LIBG_ERR_NOMEM);
		}
		memcpy(xml, data, len);
		xml[len] = '\0';
		result = svg_parse(xml, len, &wrap->svg) == 0 &&
				 wrap->svg != NULL && wrap->svg->width >= 1 &&
				 wrap->svg->height >= 1 &&
				 wrap->svg->width <= INT32_MAX &&
				 wrap->svg->height <= INT32_MAX
			     ? LIBG_OK
			     : LIBG_ERR_PARSE;
		free(xml);
	} else {
		result = LIBG_ERR_PARSE;
	}
	if (result != LIBG_OK) {
		libgImageFree(wrap);
		return (result);
	}
	*out = wrap;
	return (LIBG_OK);
}

int
libgImageLoadFile(const char *path, libg_image_t **out)
{
	FILE *file;
	void *data;
	long size;
	int result;

	if (out == NULL || path == NULL || path[0] == '\0') {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	file = fopen(path, "r");
	if (file == NULL) {
		return (LIBG_ERR_INVAL);
	}
	if (fseek(file, 0, SEEK_END) != 0) {
		fclose(file);
		return (LIBG_ERR_INVAL);
	}
	size = ftell(file);
	if (size <= 0 || size > 32 * 1024 * 1024 ||
	    fseek(file, 0, SEEK_SET) != 0) {
		fclose(file);
		return (LIBG_ERR_INVAL);
	}
	data = malloc((size_t)size);
	if (data == NULL) {
		fclose(file);
		return (LIBG_ERR_NOMEM);
	}
	if (fread(data, 1, (size_t)size, file) != (size_t)size) {
		result = LIBG_ERR_INVAL;
	} else {
		result = libgImageLoad(data, (size_t)size, out);
	}
	free(data);
	fclose(file);
	return (result);
}

void
libgImageFree(libg_image_t *img)
{
	if (!img) {
		return;
	}
	svg_doc_free(img->svg);
	li_free(img->img);
	img->img = NULL;
	free(img);
}

int32_t
libgImageWidth(const libg_image_t *img)
{
	if (img == NULL) {
		return (0);
	}
	if (img->svg != NULL) {
		return ((int32_t)img->svg->width);
	}
	if (img->img == NULL) {
		return (0);
	}
	return ((int32_t)img->img->width);
}

int32_t
libgImageHeight(const libg_image_t *img)
{
	if (img == NULL) {
		return (0);
	}
	if (img->svg != NULL) {
		return ((int32_t)img->svg->height);
	}
	if (img->img == NULL) {
		return (0);
	}
	return ((int32_t)img->img->height);
}

void
libgImageDraw(libg_context_t *ctx, const libg_image_t *img, int32_t x,
	      int32_t y)
{
	libg_image_bounds_t b;
	const li_image_t *src;
	const uint32_t *srow;
	uint32_t *drow;
	uint32_t spitch;
	int32_t row;

	if (ctx != NULL && img != NULL && img->svg != NULL) {
		libgSvgDoc(ctx, img->svg,
			   (libg_rect_t){x, y, libgImageWidth(img),
					 libgImageHeight(img)});
		return;
	}
	if (!ctx || !ctx->pixels || !img || !img->img) {
		return;
	}
	src = img->img;
	if (src->width == 0 || src->height == 0 || !src->pixels) {
		return;
	}
	if ((src->pitch % sizeof(uint32_t)) != 0) {
		return;
	}
	spitch = src->pitch / (uint32_t)sizeof(uint32_t);
	if (!libg_image_clip(ctx, x, y, (int32_t)src->width,
			     (int32_t)src->height, &b)) {
		return;
	}

	libg_mark_dirty(ctx, b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);

	for (row = b.y0; row < b.y1; row++) {
		srow = src->pixels + (uint32_t)(row - y) * spitch +
		       (uint32_t)(b.x0 - x);
		drow = (uint32_t *)(void *)(ctx->pixels +
					    (uint32_t)row * ctx->pitch +
					    (uint32_t)b.x0 * sizeof(uint32_t));
		libg_image_blit_span(drow, srow, (uint32_t)(b.x1 - b.x0));
	}
}

void
libgImageDrawScaled(libg_context_t *ctx, const libg_image_t *img,
		    libg_rect_t rect)
{
	libg_image_bounds_t b;
	const li_image_t *src;
	const uint32_t *srow;
	uint32_t *drow;
	uint32_t step_x, step_y, spitch, sx, sy, pixel;
	int32_t row, col;

	if (ctx != NULL && img != NULL && img->svg != NULL) {
		libgSvgDoc(ctx, img->svg, rect);
		return;
	}
	if (!ctx || !ctx->pixels || !img || !img->img) {
		return;
	}
	if (rect.width <= 0 || rect.height <= 0) {
		return;
	}
	src = img->img;
	if (src->width == 0 || src->height == 0 || !src->pixels) {
		return;
	}
	if ((src->pitch % sizeof(uint32_t)) != 0) {
		return;
	}
	spitch = src->pitch / (uint32_t)sizeof(uint32_t);
	if (!libg_image_clip(ctx, rect.x, rect.y, rect.width, rect.height,
			     &b)) {
		return;
	}

	step_x = (src->width << 16) / (uint32_t)rect.width;
	step_y = (src->height << 16) / (uint32_t)rect.height;

	libg_mark_dirty(ctx, b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);

	for (row = b.y0; row < b.y1; row++) {
		sy = ((uint32_t)(row - rect.y) * step_y) >> 16;
		if (sy >= src->height) {
			sy = src->height - 1;
		}
		srow = src->pixels + sy * spitch;
		drow = (uint32_t *)(void *)(ctx->pixels +
					    (uint32_t)row * ctx->pitch +
					    (uint32_t)b.x0 * sizeof(uint32_t));
		for (col = b.x0; col < b.x1; col++) {
			sx = ((uint32_t)(col - rect.x) * step_x) >> 16;
			if (sx >= src->width) {
				sx = src->width - 1;
			}
			pixel = srow[sx];
			if ((pixel >> 24) == 0xffu) {
				drow[col - b.x0] = pixel;
			} else if ((pixel >> 24) != 0u) {
				drow[col - b.x0] =
				    libg_blend(drow[col - b.x0], pixel);
			}
		}
	}
}

void
libgImageDrawCover(libg_context_t *ctx, const libg_image_t *img,
		   libg_rect_t rect)
{
	libg_image_bounds_t bounds;
	libg_rect_t scaled, saved;
	uint64_t width, height;
	int32_t iw, ih;
	int clipped;

	if (ctx == NULL || rect.width <= 0 || rect.height <= 0) {
		return;
	}
	iw = libgImageWidth(img);
	ih = libgImageHeight(img);
	if (iw <= 0 || ih <= 0 || !libg_image_clip(ctx, rect.x, rect.y,
	    rect.width, rect.height, &bounds)) {
		return;
	}
	width = (uint32_t)rect.width;
	height = (uint32_t)rect.height;
	if (width * (uint32_t)ih >= height * (uint32_t)iw) {
		height = (width * (uint32_t)ih + (uint32_t)iw - 1) /
		    (uint32_t)iw;
	} else {
		width = (height * (uint32_t)iw + (uint32_t)ih - 1) /
		    (uint32_t)ih;
	}
	if (width > INT32_MAX || height > INT32_MAX) {
		return;
	}
	scaled = rect;
	scaled.width = (int32_t)width;
	scaled.height = (int32_t)height;
	scaled.x -= (scaled.width - rect.width) / 2;
	scaled.y -= (scaled.height - rect.height) / 2;
	clipped = ctx->clip_valid;
	saved = (libg_rect_t){ctx->clip_x0, ctx->clip_y0,
	    ctx->clip_x1 - ctx->clip_x0, ctx->clip_y1 - ctx->clip_y0};
	libgSetClip(ctx, (libg_rect_t){bounds.x0, bounds.y0,
	    bounds.x1 - bounds.x0, bounds.y1 - bounds.y0});
	libgImageDrawScaled(ctx, img, scaled);
	if (clipped) {
		libgSetClip(ctx, saved);
	} else {
		libgClearClip(ctx);
	}
}

const char *
libgImageStrerror(int err)
{
	switch (err) {
	case LIBG_OK:
		return ("ok");
	case LIBG_ERR_INVAL:
		return ("invalid argument");
	case LIBG_ERR_NOMEM:
		return ("out of memory");
	case LIBG_ERR_DRIVER:
		return ("image not decodable");
	default:
		return ("unknown error");
	}
}
