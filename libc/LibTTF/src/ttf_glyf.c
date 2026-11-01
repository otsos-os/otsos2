/* !DEFINES!

$define %type ttf_font as parsed TrueType font
$define %type ttf_outline as expanded glyph outline in 26.6
$define %type ttf_point as outline point in 26.6 fixed
$define %type ttf_segment as one quadratic bezier segment
$define %type uint16_t as 16 bit unsigned
$define %type uint32_t as 32 bit unsigned
$define %type int16_t as 16 bit signed
$define %type int32_t as 32 bit signed
$define %type int64_t as 64 bit signed
$define %type size_t as unsigned word

$define %func ttf_outline_append as function with args ttf_outline *, ttf_point_t, ttf_point_t, int
$define %func ttf_outline_add_line as procedure with args ttf_outline *, ttf_point_t, ttf_point_t
$define %func ttf_outline_add_quad as procedure with args ttf_outline *, ttf_point_t, ttf_point_t, ttf_point_t
$define %func ttf_read_simple as function with args const ttf_font *, const uint8_t *, uint16_t, ttf_outline *
$define %func ttf_read_composite as function with args const ttf_font *, const uint8_t *, ttf_outline *, int
$define %func ttf_load_glyf as function with args const ttf_font *, ttf_glyph_id, ttf_outline **
$define %func ttf_glyph_bbox as function with args const ttf_font *, ttf_glyph_id, ttf_metrics_h_t *
$define %func ttf_outline_free as procedure with args ttf_outline *

*/

/* !SPACE!

$space %internal ttf_outline_append, ttf_outline_add_line, ttf_outline_add_quad
$space %internal ttf_read_simple, ttf_read_composite
$space %export ttf_load_glyf, ttf_glyph_bbox, ttf_outline_free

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

#include <stdlib.h>
#include <string.h>

#include "libttf_int.h"

#define GLYF_MAX_POINTS		2048
#define COMP_MAX_DEPTH		6

/*
 * The outline struct is allocated once by ttf_load_glyf and passed by
 * pointer to the append helpers; only the segment array is reallocated, so
 * the outline's address stays stable throughout.
 */
static int
ttf_outline_append(ttf_outline_t *ol, ttf_point_t p0, ttf_point_t p1,
    ttf_point_t p2, int has_ctrl)
{
	ttf_segment_t	*seg;
	size_t		need, cap;

	need = ol->seg_count + 1;
	if (need > ol->seg_cap) {
		cap = ol->seg_cap ? ol->seg_cap * 2 : 32;
		while (cap < need) {
			cap *= 2;
		}
		seg = (ttf_segment_t *)realloc(ol->segs,
		    cap * sizeof(ttf_segment_t));
		if (!seg) {
			return (TTF_ERR_NOMEM);
		}
		ol->segs = seg;
		ol->seg_cap = cap;
	}
	seg = &ol->segs[ol->seg_count];
	seg->p0 = p0;
	seg->p1 = p1;
	seg->p2 = p2;
	seg->has_ctrl = has_ctrl;
	ol->seg_count++;
	return (TTF_OK);
}

static void
ttf_outline_add_line(ttf_outline_t *ol, ttf_point_t p0, ttf_point_t p1)
{
	(void)ttf_outline_append(ol, p0, p0, p1, 0);
}

static void
ttf_outline_add_quad(ttf_outline_t *ol, ttf_point_t p0, ttf_point_t p1,
    ttf_point_t p2)
{
	(void)ttf_outline_append(ol, p0, p1, p2, 1);
}

void
ttf_outline_free(ttf_outline_t *outline)
{
	if (!outline) {
		return;
	}
	free(outline->segs);
	free(outline);
}

/*
 * Read a simple glyph.  Decodes flags/x/y coordinate arrays and reconstructs
 * each contour as a connected sequence of quadratic/linear segments, closing
 * the final segment back to the contour start.
 */
static int
ttf_read_simple(const ttf_font_t *font, const uint8_t *g, uint16_t ncontours,
    ttf_outline_t *ol)
{
	const uint8_t	*endp;
	const uint8_t	*p;
	uint8_t		*flags;
	ttf_point_t	*pts;
	uint16_t	*ends;
	uint16_t	i, npoints;
	int32_t		ip;

	(void)font;
	ends = (uint16_t *)malloc((size_t)ncontours * sizeof(uint16_t));
	if (!ends) {
		return (TTF_ERR_NOMEM);
	}
	endp = g + 10;
	for (i = 0; i < ncontours; i++) {
		ends[i] = ttf_u16(endp + i * 2);
	}
	npoints = 0;
	for (i = 0; i < ncontours; i++) {
		if ((uint16_t)(ends[i] + 1) > npoints) {
			npoints = (uint16_t)(ends[i] + 1);
		}
	}
	if (npoints == 0) {
		free(ends);
		return (TTF_OK);
	}
	if (npoints > GLYF_MAX_POINTS) {
		free(ends);
		return (TTF_ERR_FORMAT);
	}
	flags = (uint8_t *)malloc((size_t)npoints);
	pts = (ttf_point_t *)calloc((size_t)npoints, sizeof(ttf_point_t));
	if (!flags || !pts) {
		free(flags);
		free(pts);
		free(ends);
		return (TTF_ERR_NOMEM);
	}

	p = endp + (uint32_t)ncontours * 2;
	{
		uint16_t	instr_len;

		instr_len = ttf_u16(p);
		p += 2 + instr_len;
	}

	/* --- flags --- */
	ip = 0;
	while (ip < npoints) {
		uint8_t	f;
		uint8_t	rep;

		f = *p++;
		flags[ip] = f;
		ip++;
		if (f & TTF_PT_REPEAT) {
			rep = *p++;
			while (rep-- && ip < npoints) {
				flags[ip] = f;
				ip++;
			}
		}
	}

	/* --- x coords --- */
	{
		int32_t	x, d;

		x = 0;
		for (ip = 0; ip < npoints; ip++) {
			if (flags[ip] & TTF_PT_X_SHORT) {
				d = *p++;
				if (!(flags[ip] & TTF_PT_X_SAME)) {
					d = -d;
				}
			} else {
				if (flags[ip] & TTF_PT_X_SAME) {
					d = 0;
				} else {
					d = ttf_s16(p);
					p += 2;
				}
			}
			x += d;
			pts[ip].x = (int64_t)x * 64;
		}
	}

	/* --- y coords --- */
	{
		int32_t	y, d;

		y = 0;
		for (ip = 0; ip < npoints; ip++) {
			if (flags[ip] & TTF_PT_Y_SHORT) {
				d = *p++;
				if (!(flags[ip] & TTF_PT_Y_SAME)) {
					d = -d;
				}
			} else {
				if (flags[ip] & TTF_PT_Y_SAME) {
					d = 0;
				} else {
					d = ttf_s16(p);
					p += 2;
				}
			}
			y += d;
			pts[ip].y = (int64_t)y * 64;
			pts[ip].on_curve = (flags[ip] & TTF_PT_ON_CURVE) ? 1 : 0;
		}
	}

	/* --- reconstruct contours --- */
	{
		uint16_t	start, end, ci, pi;

		start = 0;
		for (ci = 0; ci < ncontours; ci++) {
			ttf_point_t	first_on, prev, pending_off;
			int		have_prev, have_off;
			uint16_t	k;

			end = ends[ci];
			if (end >= npoints) {
				end = (uint16_t)(npoints - 1);
			}
			have_prev = 0;
			have_off = 0;
			for (k = start; k <= end; k++) {
				ttf_point_t	cur;

				pi = k;
				cur = pts[pi];
				if (cur.on_curve) {
					if (have_prev) {
						if (have_off) {
							ttf_outline_add_quad(ol,
							    prev, pending_off,
							    cur);
							have_off = 0;
						} else {
							ttf_outline_add_line(ol,
							    prev, cur);
						}
					} else {
						first_on = cur;
					}
					prev = cur;
					have_prev = 1;
				} else {
					if (have_off) {
						ttf_point_t	mid;

						mid.x = (pending_off.x +
						    cur.x) / 2;
						mid.y = (pending_off.y +
						    cur.y) / 2;
						mid.on_curve = 1;
						ttf_outline_add_quad(ol,
						    prev, pending_off,
						    mid);
						prev = mid;
						have_prev = 1;
					}
					pending_off = cur;
					have_off = 1;
				}
			}
			if (have_prev) {
				if (have_off) {
					ttf_outline_add_quad(ol, prev,
					    pending_off, first_on);
				} else {
					ttf_outline_add_line(ol, prev, first_on);
				}
			}
			start = (uint16_t)(end + 1);
		}
	}

	free(flags);
	free(pts);
	free(ends);
	return (TTF_OK);
}

static ttf_point_t
ttf_transform_point(ttf_point_t q, int64_t a, int64_t b, int64_t c,
    int64_t d, int64_t tx, int64_t ty)
{
	ttf_point_t	r;

	r.x = (a * q.x + c * q.y) / 16384 + tx;
	r.y = (b * q.x + d * q.y) / 16384 + ty;
	r.on_curve = q.on_curve;
	return (r);
}

static int
ttf_read_composite(const ttf_font_t *font, const uint8_t *g,
    ttf_outline_t *ol, int depth)
{
	const uint8_t	*p;
	int		more;

	if (depth > COMP_MAX_DEPTH) {
		return (TTF_ERR_FORMAT);
	}
	p = g + 10;
	more = 1;
	while (more) {
		ttf_outline_t	*sub;
		uint16_t	flags, glyph_index;
		int64_t		a, b, c, d, tx, ty;
		int		ret;

		flags = ttf_u16(p);
		p += 2;
		glyph_index = ttf_u16(p);
		p += 2;
		more = (flags & TTF_COMP_MORE) != 0;

		/* Transform matrix in 2.14 fixed point.  Default is identity
		 * (a=d=16384, b=c=0); bits select which scale terms are present
		 * in the component record. */
		a = 16384;
		b = 0;
		c = 0;
		d = 16384;
		if (flags & TTF_COMP_2X2) {
			a = ttf_s16(p);
			b = ttf_s16(p + 2);
			c = ttf_s16(p + 4);
			d = ttf_s16(p + 6);
			p += 8;
		} else if (flags & TTF_COMP_WE_HAVE_SCALE) {
			a = ttf_s16(p);
			d = a;
			p += 2;
		} else if (flags & TTF_COMP_X_AND_Y) {
			a = ttf_s16(p);
			d = ttf_s16(p + 2);
			p += 4;
		}

		if (flags & TTF_COMP_ARG_1_2_WORDS) {
			tx = ttf_s16(p);
			ty = ttf_s16(p + 2);
			p += 4;
		} else {
			tx = (int8_t)*p;
			ty = (int8_t)*(p + 1);
			p += 2;
		}
		if (flags & TTF_COMP_ARGS_ARE_XY) {
			tx = tx * 64;
			ty = ty * 64;
		} else {
			/* point matching is unsupported; offset degenerates. */
			tx = 0;
			ty = 0;
		}

		sub = NULL;
		ret = ttf_load_glyf(font, glyph_index, &sub);
		if (ret == TTF_OK && sub) {
			size_t	k;

			for (k = 0; k < sub->seg_count; k++) {
				ttf_segment_t	s;

				s = sub->segs[k];
				s.p0 = ttf_transform_point(s.p0, a, b, c, d,
				    tx, ty);
				s.p1 = ttf_transform_point(s.p1, a, b, c, d,
				    tx, ty);
				s.p2 = ttf_transform_point(s.p2, a, b, c, d,
				    tx, ty);
				(void)ttf_outline_append(ol, s.p0, s.p1, s.p2,
				    s.has_ctrl);
			}
			ttf_outline_free(sub);
		}
	}
	return (TTF_OK);
}

int
ttf_load_glyf(const ttf_font_t *font, ttf_glyph_id gid, ttf_outline_t **out)
{
	const uint8_t	*g;
	int16_t		ncontours;
	ttf_outline_t	*ol;
	uint32_t	off;
	int		ret;

	if (!out) {
		return (TTF_ERR_INVAL);
	}
	*out = NULL;
	if (!font || gid >= font->number_of_glyphs) {
		return (TTF_ERR_INVAL);
	}

	off = ttf_glyph_offset(font, gid);
	if (off == 0 || off >= font->size) {
		return (TTF_OK);	/* empty glyph */
	}
	g = font->data + off;
	ncontours = ttf_s16(g);

	ol = (ttf_outline_t *)calloc(1, sizeof(*ol));
	if (!ol) {
		return (TTF_ERR_NOMEM);
	}
	ol->seg_count = 0;

	if (ncontours >= 0) {
		ret = ttf_read_simple(font, g, (uint16_t)ncontours, ol);
	} else {
		ret = ttf_read_composite(font, g, ol, 0);
	}
	if (ret != TTF_OK) {
		ttf_outline_free(ol);
		return (ret);
	}

	/* Compute the outline bbox from all endpoints and control points. */
	ol->min_x = ol->min_y = 0x7FFFFFFFFFFFFFFFLL;
	ol->max_x = ol->max_y = (-0x7FFFFFFFFFFFFFFFLL - 1LL);
	{
		size_t	i;

		if (ol->seg_count == 0) {
			ol->min_x = ol->min_y = ol->max_x = ol->max_y = 0;
		}
		for (i = 0; i < ol->seg_count; i++) {
			ttf_segment_t	*s;
			int64_t		p;

			s = &ol->segs[i];
			p = s->p0.x;
			if (p < ol->min_x) ol->min_x = p;
			if (p > ol->max_x) ol->max_x = p;
			p = s->p0.y;
			if (p < ol->min_y) ol->min_y = p;
			if (p > ol->max_y) ol->max_y = p;
			p = s->p2.x;
			if (p < ol->min_x) ol->min_x = p;
			if (p > ol->max_x) ol->max_x = p;
			p = s->p2.y;
			if (p < ol->min_y) ol->min_y = p;
			if (p > ol->max_y) ol->max_y = p;
			if (s->has_ctrl) {
				p = s->p1.x;
				if (p < ol->min_x) ol->min_x = p;
				if (p > ol->max_x) ol->max_x = p;
				p = s->p1.y;
				if (p < ol->min_y) ol->min_y = p;
				if (p > ol->max_y) ol->max_y = p;
			}
		}
	}

	*out = ol;
	return (TTF_OK);
}

int
ttf_glyph_bbox(const ttf_font_t *font, ttf_glyph_id gid, ttf_metrics_h_t *out)
{
	const ttf_table_t *loca, *glyf;
	const uint8_t *p;
	size_t entry_size;
	uint32_t off, next;

	if (!font || !out || gid >= font->number_of_glyphs) {
		return (TTF_ERR_INVAL);
	}
	memset(out, 0, sizeof(*out));
	loca = ttf_table_find(font, TTF_TAG('l', 'o', 'c', 'a'));
	glyf = ttf_table_find(font, TTF_TAG('g', 'l', 'y', 'f'));
	if (loca == NULL || glyf == NULL ||
	    (font->index_to_loc_format != 0 && font->index_to_loc_format != 1))
		return (TTF_ERR_FORMAT);
	entry_size = font->index_to_loc_format == 0 ? 2 : 4;
	if ((size_t)gid + 2 > loca->length / entry_size)
		return (TTF_ERR_FORMAT);
	p = font->data + loca->offset + (size_t)gid * entry_size;
	if (entry_size == 2) {
		off = (uint32_t)ttf_u16(p) * 2;
		next = (uint32_t)ttf_u16(p + 2) * 2;
	} else {
		off = ttf_u32(p);
		next = ttf_u32(p + 4);
	}
	if (next < off || next > glyf->length)
		return (TTF_ERR_FORMAT);
	if (off == next)
		return (TTF_OK);
	if (next - off < 10)
		return (TTF_ERR_FORMAT);

	/*
	 * Both simple and composite glyf records declare their bounding box.
	 * Text measurement must read that header, not allocate and expand the
	 * outline for every character. Rendering still loads the full outline.
	 */
	p = font->data + glyf->offset + off;
	out->min_x = ttf_s16(p + 2);
	out->min_y = ttf_s16(p + 4);
	out->max_x = ttf_s16(p + 6);
	out->max_y = ttf_s16(p + 8);
	if (out->min_x > out->max_x || out->min_y > out->max_y)
		return (TTF_ERR_FORMAT);
	return (TTF_OK);
}
