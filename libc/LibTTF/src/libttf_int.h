/* !DEFINES!

$define %type ttf_font as parsed TrueType font (shared, internal)
$define %type ttf_table as parsed sfnt table directory entry
$define %type ttf_glyph as rendered glyph bitmap
$define %type ttf_point as outline point in 26.6 fixed point
$define %type ttf_segment as one quadratic bezier segment in 26.6
$define %type ttf_contour as a closed run of segments/points
$define %type uint16_t as 16 bit unsigned
$define %type uint32_t as 32 bit unsigned
$define %type int32_t as 32 bit signed
$define %type int64_t as 64 bit signed
$define %type size_t as unsigned word

$define %func ttf_u16 as function with args const uint8_t *
$define %func ttf_s16 as function with args const uint8_t *
$define %func ttf_u32 as function with args const uint8_t *
$define %func ttf_table_find as function with args ttf_font *, const char [4]
$define %func ttf_glyph_offset as function with args ttf_font *, ttf_glyph_id
$define %func ttf_load_glyf as function with args ttf_font *, ttf_glyph_id, ttf_outline **
$define %func ttf_outline_free as procedure with args ttf_outline *
$define %func ttf_outline_to_bitmap as function with args ttf_outline *, int32_t, int32_t, int32_t, uint32_t
$define %func ttf_glyph_composite_bounds as function with args ttf_font *, ttf_glyph_id, ttf_metrics_h *
$define %func ttf_cmap_lookup as function with args ttf_font *, ttf_codepoint

*/

/* !SPACE!

$space %export ttf_font_t, ttf_table_t, ttf_glyph_t, ttf_outline_t
$space %export ttf_u16, ttf_s16, ttf_u32, ttf_table_find
$space %export ttf_glyph_offset, ttf_load_glyf, ttf_outline_free
$space %export ttf_outline_to_bitmap, ttf_glyph_composite_bounds
$space %export ttf_cmap_lookup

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

#ifndef LIBTTF_INT_H
#define LIBTTF_INT_H

#include <libttf.h>
#include <stddef.h>
#include <stdint.h>

#define TTF_TAG(a, b, c, d) \
	((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | \
	(uint32_t)(c) << 8 | (uint32_t)(d))

/* TrueType outline point flags (glyf simple glyphs). */
#define TTF_PT_ON_CURVE		0x01
#define TTF_PT_X_SHORT		0x02
#define TTF_PT_Y_SHORT		0x04
#define TTF_PT_REPEAT		0x08
#define TTF_PT_X_SAME		0x10
#define TTF_PT_Y_SAME		0x20

/* Composite glyph component flags (glyf). */
#define TTF_COMP_ARG_1_2_WORDS	0x0001
#define TTF_COMP_ARGS_ARE_XY	0x0002
#define TTF_COMP_WE_HAVE_SCALE	0x0008
#define TTF_COMP_MORE		0x0020
#define TTF_COMP_X_AND_Y	0x0040
#define TTF_COMP_2X2		0x0080
#define TTF_COMP_SCALED_OFFSET	0x0800
#define TTF_COMP_UNSCALED_OFF	0x1000

/* A parsed sfnt table directory entry. */
typedef struct ttf_table {
	uint32_t	tag;
	uint32_t	offset;
	uint32_t	length;
} ttf_table_t;

struct ttf_font {
	uint8_t		*data;		/* owned copy of the whole font file */
	size_t		size;
	uint32_t	num_tables;
	ttf_table_t	*tables;	/* sorted by tag for binary search */

	/* head */	uint32_t	units_per_em;
	/* head */	int16_t		index_to_loc_format;
	/* hhea */	int16_t		ascender;
	/* hhea */	int16_t		descender;
	/* hhea */	int16_t		line_gap;
	/* hhea */	uint16_t	num_hmetrics;
	/* hhea */	uint16_t	number_of_glyphs;
	/* maxp */	uint16_t	num_glyphs;
	/* OS/2 */	int16_t		win_ascent;
	/* OS/2 */	int16_t		win_descent;
	/* OS/2 */	int16_t		typo_ascender;
	/* OS/2 */	int16_t		typo_descender;
	/* OS/2 */	int16_t		typo_line_gap;

	/* table offsets */ uint32_t	off_cmap;
	uint32_t	off_glyf;
	uint32_t	off_loca;
	uint32_t	off_hmtx;
	uint32_t	off_hhea;
	uint32_t	off_head;
	uint32_t	off_maxp;
	uint32_t	off_os2;
	uint32_t	off_kern;
};

/* Expanded glyph outline in 26.6 fixed point. */
typedef struct ttf_point {
	int64_t	x;
	int64_t	y;
	int	on_curve;
} ttf_point_t;

typedef struct ttf_segment {
	ttf_point_t	p0;	/* on-curve start (or implied midpoint) */
	ttf_point_t	p1;	/* off-curve control (or on-curve mid) */
	ttf_point_t	p2;	/* on-curve end */
	int		has_ctrl;	/* quadratic with p1 as control */
} ttf_segment_t;

typedef struct ttf_outline {
	ttf_segment_t	*segs;
	size_t		seg_count;
	size_t		seg_cap;
	int64_t		min_x;
	int64_t		min_y;
	int64_t		max_x;
	int64_t		max_y;
	int		advance_width;
	int		lsb;
} ttf_outline_t;

struct ttf_glyph {
	uint32_t	*bitmap;	/* ARGB coverage, row-major */
	int32_t		width;
	int32_t		height;
	int32_t		pitch;		/* bytes per row */
	int32_t		left;
	int32_t		top;
	int32_t		advance;	/* pixels */
};

/* Primitive big-endian readers over the raw font buffer. */
uint16_t	ttf_u16(const uint8_t *p);
int16_t		ttf_s16(const uint8_t *p);
uint32_t	ttf_u32(const uint8_t *p);

const ttf_table_t	*ttf_table_find(const ttf_font_t *font, uint32_t tag);
void	ttf_hmtx_entry(const ttf_font_t *font, ttf_glyph_id gid,
	    uint32_t *advance, int32_t *lsb);
uint32_t	ttf_glyph_offset(const ttf_font_t *font, ttf_glyph_id gid);
int	ttf_glyph_bbox(const ttf_font_t *font, ttf_glyph_id gid,
	    ttf_metrics_h_t *out);
int	ttf_load_glyf(const ttf_font_t *font, ttf_glyph_id gid,
	    ttf_outline_t **out);
void	ttf_outline_free(ttf_outline_t *outline);
int	ttf_outline_to_bitmap(const ttf_outline_t *outline, int32_t width,
	    int32_t height, int32_t left, int32_t top, uint32_t flags,
	    ttf_glyph_t **out_glyph);
ttf_glyph_id	ttf_cmap_lookup(const ttf_font_t *font, ttf_codepoint cp);

#endif
