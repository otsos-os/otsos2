/* !DEFINES!

$define %type ttf_font as opaque loaded TrueType font
$define %type ttf_glyph as rendered glyph bitmap (ARGB coverage)
$define %type ttf_glyph_id as glyph index within a font
$define %type ttf_codepoint as Unicode scalar value
$define %type ttf_rect as integer pixel bounds
$define %type ttf_metrics_h as horizontal metrics for one glyph
$define %type ttf_font_metrics as vertical/global font metrics
$define %type ttf_render_flags as bitmap render option bits
$define %type uint16_t as 16 bit unsigned
$define %type uint32_t as 32 bit unsigned
$define %type int32_t as 32 bit signed
$define %type size_t as unsigned word

$define %func ttfLoadFile as function with args const char *, ttf_font **
$define %func ttfLoadMemory as function with args const void *, size_t, ttf_font **
$define %func ttfFree as procedure with args ttf_font *
$define %func ttfGlyphIndex as function with args ttf_font *, ttf_codepoint
$define %func ttfNominalGlyphCount as function with args ttf_font *
$define %func ttfUnitsPerEm as function with args ttf_font *
$define %func ttfGlyphMetrics as function with args ttf_font *, ttf_glyph_id, ttf_metrics_h *
$define %func ttfGlyphPixelMetrics as function with args ttf_font *, ttf_glyph_id, float size, int *, int *, int *
$define %func ttfGlyphKerning as function with args ttf_font *, ttf_glyph_id, ttf_glyph_id
$define %func ttfFontMetrics as function with args ttf_font *, float size, ttf_font_metrics *
$define %func ttfScaleForSize as function with args ttf_font *, float
$define %func ttfRenderGlyph as function with args ttf_font *, ttf_glyph_id, float scale, ttf_glyph **
$define %func ttfGlyphFree as procedure with args ttf_glyph *
$define %func ttfGlyphWidth as function with args ttf_glyph *
$define %func ttfGlyphHeight as function with args ttf_glyph *
$define %func ttfGlyphAdvance as function with args ttf_glyph *
$define %func ttfGlyphPixels as function with args ttf_glyph *
$define %func ttfGlyphPitch as function with args ttf_glyph *
$define %func ttfGlyphLeft as function with args ttf_glyph *
$define %func ttfGlyphTop as function with args ttf_glyph *
$define %func ttfStrError as function with args int

*/

/* !SPACE!

$space %export ttf_font_t, ttf_glyph_t, ttf_rect_t, ttf_metrics_h_t
$space %export ttf_font_metrics_t, TTF_OK, TTF_ERR_INVAL, TTF_ERR_NOMEM
$space %export TTF_ERR_IO, TTF_ERR_FORMAT, TTF_ERR_UNSUPPORTED
$space %export ttfLoadFile, ttfLoadMemory, ttfFree
$space %export ttfGlyphIndex, ttfNominalGlyphCount, ttfUnitsPerEm
$space %export ttfGlyphMetrics, ttfGlyphPixelMetrics, ttfGlyphKerning
$space %export ttfFontMetrics, ttfScaleForSize, ttfRenderGlyph, ttfGlyphFree
$space %export ttfGlyphWidth, ttfGlyphHeight, ttfGlyphAdvance, ttfGlyphPixels, ttfGlyphPitch
$space %export ttfGlyphLeft, ttfGlyphTop, ttfStrError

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
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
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

#ifndef LIBTTF_H
#define LIBTTF_H

#include <stddef.h>
#include <stdint.h>

#define TTF_VERSION_MAJOR	0
#define TTF_VERSION_MINOR	1

/* Result codes. */
#define TTF_OK			0
#define TTF_ERR_INVAL		-1
#define TTF_ERR_NOMEM		-2
#define TTF_ERR_IO		-3
#define TTF_ERR_FORMAT		-4
#define TTF_ERR_UNSUPPORTED	-5
#define TTF_ERR_NOTFOUND	-6

/* A sentinel "missing glyph" index. */
#define TTF_GLYPH_MISSING	0xFFFFu

/*
 * Bitmap render options.  The default (0) produces a 1:1 coverage bitmap at
 * the requested scale with full anti-aliasing.  NO_AA disables filtering and
 * thresholds the coverage (crisper, cheaper, but jagged); MONO produces a
 * 1-bit mask.
 */
#define TTF_RENDER_NO_AA	0x00000001u
#define TTF_RENDER_MONO	0x00000002u

typedef struct ttf_font	ttf_font_t;
typedef struct ttf_glyph	ttf_glyph_t;
typedef uint32_t		ttf_glyph_id;
typedef uint32_t		ttf_codepoint;

typedef struct ttf_rect {
	int32_t	x;
	int32_t	y;
	int32_t	width;
	int32_t	height;
} ttf_rect_t;

/* Per-glyph horizontal metrics, in font design units (unscaled). */
typedef struct ttf_metrics_h {
	uint32_t	advance_width;
	int32_t		lsb;		/* left side bearing */
	int32_t		min_x;		/* outline bbox in font units */
	int32_t		min_y;
	int32_t		max_x;
	int32_t		max_y;
} ttf_metrics_h_t;

/* Global vertical metrics, scaled to a requested pixel size. */
typedef struct ttf_font_metrics {
	int32_t		ascent;
	int32_t		descent;
	int32_t		line_gap;
	int32_t		line_height;	/* ascent + descent + line_gap */
} ttf_font_metrics_t;

/*
 * Load a TrueType font.  The file path is opened through the host data API;
 * ttfLoadMemory consumes a caller-owned buffer that must outlive the call
 * only until it returns (the font keeps an internal copy).
 */
int	ttfLoadFile(const char *path, ttf_font_t **out);
int	ttfLoadMemory(const void *data, size_t len, ttf_font_t **out);
void	ttfFree(ttf_font_t *font);

/* Character <-> glyph mapping. */
ttf_glyph_id	ttfGlyphIndex(const ttf_font_t *font, ttf_codepoint cp);
uint32_t	ttfNominalGlyphCount(const ttf_font_t *font);
uint32_t	ttfUnitsPerEm(const ttf_font_t *font);

/* Metrics in font design units. */
int	ttfGlyphMetrics(const ttf_font_t *font, ttf_glyph_id gid,
	    ttf_metrics_h_t *out);

/* Pixel-space side offsets for a glyph at a given point size. */
int	ttfGlyphPixelMetrics(const ttf_font_t *font, ttf_glyph_id gid,
	    float size_px, int32_t *out_advance, int32_t *out_lsb,
	    int32_t *out_top);

/* Kerning adjustment between two glyphs, in font design units. */
int32_t	ttfGlyphKerning(const ttf_font_t *font, ttf_glyph_id left,
	    ttf_glyph_id right);

int	ttfFontMetrics(const ttf_font_t *font, float size_px,
	    ttf_font_metrics_t *out);

/*
 * Scale factor that converts font units to pixels for the requested pixel
 * em size.  Equivalent to size_px / unitsPerEm; kept as a float so callers
 * can share one factor across glyphs without refetching unitsPerEm.
 */
float	ttfScaleForSize(const ttf_font_t *font, float size_px);

/*
 * Render a glyph to an ARGB coverage bitmap (alpha holds coverage, RGB is
 * opaque white) at the given scale.  The returned bitmap is 32-bit ARGB with
 * width/height/left/top describing its placement relative to the pen; the
 * caller owns it and frees it with ttfGlyphFree.  scale is in pixels per
 * font unit (i.e. ttfScaleForSize(font, 16.0f)).
 */
int	ttfRenderGlyph(const ttf_font_t *font, ttf_glyph_id gid, float scale,
	    ttf_glyph_t **out);
void	ttfGlyphFree(ttf_glyph_t *glyph);

int32_t		ttfGlyphWidth(const ttf_glyph_t *glyph);
int32_t		ttfGlyphHeight(const ttf_glyph_t *glyph);
int32_t		ttfGlyphAdvance(const ttf_glyph_t *glyph);
const uint32_t	*ttfGlyphPixels(const ttf_glyph_t *glyph);
int32_t		ttfGlyphPitch(const ttf_glyph_t *glyph);
int32_t		ttfGlyphLeft(const ttf_glyph_t *glyph);
int32_t		ttfGlyphTop(const ttf_glyph_t *glyph);

const char	*ttfStrError(int err);

#endif
