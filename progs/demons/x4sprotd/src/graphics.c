/* !DEFINES!

$define %type x4_server_gc_t as server GC values and clipping ownership
$define %type x4_graphics as per-client graphics resources
$define %func gc_find as function with args x4_peer_t *peer, uint32_t id
$define %func x4GraphicsFont as function with args x4_peer_t *peer, uint32_t
	id
$define %func text_request as function with args x4_peer_t *peer, const
	unsigned char *bytes, size_t length, uint32_t *resource
$define %func drawable_find as function with args x4_peer_t *peer, uint32_t id
$define %func gc_update as function with args x4_server_gc_t *gc, uint32_t
	mask, const unsigned char *bytes, size_t length
$define %func raster_operation as function with args uint32_t source, uint32_t
	destination, uint32_t operation
$define %func gc_contains as function with args const x4_server_gc_t *gc,
	int32_t x, int32_t y
$define %func apply_coverage as procedure with args x4_drawable_t *drawable,
	const x4_server_gc_t *gc, const uint32_t *coverage
$define %func arc_shape as function with args libg_context_t *graphics, const
	xArc *arc, const x4_server_gc_t *gc, int filled
$define %func draw_request as function with args x4_peer_t *peer, const
	unsigned char *bytes, size_t length, uint32_t *resource
$define %func x4GraphicsDispatch as function with args x4_peer_t *peer, const
	unsigned char *bytes, size_t length, uint32_t *resource
$define %func x4GraphicsClose as procedure with args x4_peer_t *peer

*/

/* !SPACE!

$space %internal gc_find, drawable_find, gc_update, raster_operation,
	gc_contains, apply_coverage, arc_shape, draw_request
$space %export x4GraphicsDispatch, x4GraphicsClose
$space %export x4GraphicsFont
$space %internal text_request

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

#include <X11/X.h>
#include <X11/Xproto.h>
#include <svg_int.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define X4_PI 3.14159265358979323846

typedef struct x4_server_gc {
	struct x4_server_gc *next;
	x4_peer_t *peer;
	x4_font_t *font;
	xRectangle *clips;
	size_t clip_count;
	uint32_t id, depth, values[23];
	int clipped;
} x4_server_gc_t;

struct x4_graphics {
	x4_server_gc_t *gcs;
};

static x4_server_gc_t *
gc_find(x4_peer_t *peer, uint32_t id)
{
	x4_server_gc_t *gc;

	if (peer->graphics == NULL) {
		return (NULL);
	}
	for (gc = peer->graphics->gcs; gc != NULL; gc = gc->next) {
		if (gc->id == id) {
			return (gc);
		}
	}
	return (NULL);
}

x4_font_t *
x4GraphicsFont(x4_peer_t *peer, uint32_t id)
{
	x4_server_gc_t *gc;

	gc = gc_find(peer, id);
	if (gc == NULL) {
		return (NULL);
	}
	if (gc->font == NULL) {
		gc->font = x4FontAcquire(peer, gc->values[14]);
	}
	return (gc->font);
}

static x4_drawable_t *
drawable_find(x4_peer_t *peer, uint32_t id)
{
	x4_drawable_t *drawable;
	unsigned int index;

	for (index = 0; index < X4_CLIENT_SLOTS; index++) {
		drawable = x4DrawableFind(&peer->daemon->peers[index], id);
		if (drawable != NULL) {
			return (drawable);
		}
	}
	return (NULL);
}

static int
gc_update(x4_server_gc_t *gc, uint32_t mask, const unsigned char *bytes,
    size_t length)
{
	uint32_t values[23], value;
	x4_font_t *font;
	unsigned int bit;
	size_t count, offset;

	if (mask & ~0x7fffffu) {
		return (BadValue);
	}
	count = (size_t)__builtin_popcount(mask);
	if (length != count * sizeof(uint32_t)) {
		return (BadLength);
	}
	memcpy(values, gc->values, sizeof(values));
	offset = 0;
	for (bit = 0; bit < 23; bit++) {
		if (mask & (1u << bit)) {
			memcpy(&value, bytes + offset, sizeof(value));
			values[bit] = value;
			offset += sizeof(value);
		}
	}
	if (values[0] > GXset || values[4] > UINT16_MAX ||
	    values[5] > LineDoubleDash || values[6] > CapProjecting ||
	    values[7] > JoinBevel || values[8] > FillOpaqueStippled ||
	    values[9] > WindingRule || values[15] > IncludeInferiors ||
	    values[16] > 1 || values[22] > ArcPieSlice) {
		return (BadValue);
	}
	if (mask & GCFont) {
		font = values[14] != 0 ? x4FontAcquire(gc->peer, values[14]) : NULL;
		if (font == NULL) {
			return (BadFont);
		}
		x4FontRelease(gc->font);
		gc->font = font;
	}
	memcpy(gc->values, values, sizeof(values));
	if (mask & GCClipMask) {
		free(gc->clips);
		gc->clips = NULL;
		gc->clip_count = 0;
		gc->clipped = 0;
	}
	return (0);
}

static uint32_t
raster_operation(uint32_t source, uint32_t destination, uint32_t operation)
{
	switch (operation) {
	case GXclear: return (0);
	case GXand: return (source & destination);
	case GXandReverse: return (source & ~destination);
	case GXcopy: return (source);
	case GXandInverted: return (~source & destination);
	case GXnoop: return (destination);
	case GXxor: return (source ^ destination);
	case GXor: return (source | destination);
	case GXnor: return (~(source | destination));
	case GXequiv: return (~(source ^ destination));
	case GXinvert: return (~destination);
	case GXorReverse: return (source | ~destination);
	case GXcopyInverted: return (~source);
	case GXorInverted: return (~source | destination);
	case GXnand: return (~(source & destination));
	default: return (UINT32_MAX);
	}
}

static int
gc_contains(const x4_server_gc_t *gc, int32_t x, int32_t y)
{
	const xRectangle *rectangle;
	size_t index;
	int32_t left, top;

	if (!gc->clipped) {
		return (1);
	}
	for (index = 0; index < gc->clip_count; index++) {
		rectangle = &gc->clips[index];
		left = (int16_t)gc->values[17] + rectangle->x;
		top = (int16_t)gc->values[18] + rectangle->y;
		if (x >= left && y >= top &&
		    (int64_t)x < (int64_t)left + rectangle->width &&
		    (int64_t)y < (int64_t)top + rectangle->height) {
			return (1);
		}
	}
	return (0);
}

static void
apply_coverage(x4_drawable_t *drawable, const x4_server_gc_t *gc,
    const uint32_t *coverage)
{
	uint32_t *pixels;
	uint32_t row, column, source, destination, mask, result;

	mask = gc->values[1] & (drawable->depth == 1 ? 1u : 0xffffffu);
	for (row = 0; row < drawable->height; row++) {
		pixels = (uint32_t *)((unsigned char *)drawable->pixels +
		    (size_t)row * drawable->stride);
		for (column = 0; column < drawable->width; column++) {
			source = coverage[(size_t)row * drawable->width + column];
			if ((source >> 24) == 0 ||
			    !gc_contains(gc, (int32_t)column, (int32_t)row)) {
				continue;
			}
			source = 0xff000000u | gc->values[2];
			destination = pixels[column];
			result = raster_operation(source, destination, gc->values[0]);
			pixels[column] = 0xff000000u |
			    (((result & mask) | (destination & ~mask)) &
			    (drawable->depth == 1 ? 1u : 0xffffffu));
		}
	}
	libgInvalidateAll(drawable->graphics);
}

static int
arc_shape(libg_context_t *graphics, const xArc *arc, const x4_server_gc_t *gc,
    int filled)
{
	svg_doc_t *document;
	char markup[1024], path[640], arc_path[480];
	double start, extent, cx, cy, rx, ry, x0, y0, x1, y1, xm, ym;
	double transform[6];
	int length, index, sweep, full, large;

	if (arc->width == 0 || arc->height == 0 || arc->angle2 == 0) {
		return (0);
	}
	start = (double)arc->angle1 * X4_PI / (180.0 * 64.0);
	extent = (double)arc->angle2 * X4_PI / (180.0 * 64.0);
	if (extent > 2 * X4_PI) {
		extent = 2 * X4_PI;
	} else if (extent < -2 * X4_PI) {
		extent = -2 * X4_PI;
	}
	rx = arc->width / 2.0;
	ry = arc->height / 2.0;
	cx = arc->x + rx;
	cy = arc->y + ry;
	x0 = cx + rx * svg_cos(start);
	y0 = cy - ry * svg_sin(start);
	x1 = cx + rx * svg_cos(start + extent);
	y1 = cy - ry * svg_sin(start + extent);
	xm = cx + rx * svg_cos(start + extent / 2);
	ym = cy - ry * svg_sin(start + extent / 2);
	sweep = extent < 0;
	full = extent >= 2 * X4_PI || extent <= -2 * X4_PI;
	large = extent > X4_PI || extent < -X4_PI;
	if (full) {
		length = snprintf(arc_path, sizeof(arc_path),
		    "M %.9f %.9f A %.9f %.9f 0 0 %d %.9f %.9f "
		    "A %.9f %.9f 0 0 %d %.9f %.9f",
		    x0, y0, rx, ry, sweep, xm, ym, rx, ry, sweep, x0, y0);
	} else {
		length = snprintf(arc_path, sizeof(arc_path),
		    "M %.9f %.9f A %.9f %.9f 0 %d %d %.9f %.9f",
		    x0, y0, rx, ry, large, sweep, x1, y1);
	}
	if (length < 0 || (size_t)length >= sizeof(arc_path)) {
		return (BadAlloc);
	}
	if (filled && !full && gc->values[22] == ArcPieSlice) {
		length = snprintf(path, sizeof(path), "%s L %.9f %.9f Z",
		    arc_path, cx, cy);
	} else {
		length = snprintf(path, sizeof(path), "%s%s", arc_path,
		    filled || full ? " Z" : "");
	}
	if (length < 0 || (size_t)length >= sizeof(path)) {
		return (BadAlloc);
	}
	length = snprintf(markup, sizeof(markup),
	    "<svg><path d='%s' fill='%s' stroke='%s' "
	    "stroke-width='%u'/></svg>", path, filled ? "#ffffff" : "none",
	    filled ? "none" : "#ffffff", gc->values[4] != 0 ? gc->values[4] : 1);
	if (length < 0 || (size_t)length >= sizeof(markup) ||
	    svg_parse(markup, (size_t)length, &document) != 0) {
		return (BadAlloc);
	}
	memset(transform, 0, sizeof(transform));
	transform[0] = transform[3] = 1;
	for (index = 0; index < document->nshapes; index++) {
		document->shapes[index].fill = gc->values[2];
		document->shapes[index].stroke = gc->values[2];
		libgSvgShape(graphics, &document->shapes[index], transform);
	}
	svg_doc_free(document);
	return (0);
}

static int
draw_request(x4_peer_t *peer, const unsigned char *bytes, size_t length,
    uint32_t *resource)
{
	const xPolyPointReq *request;
	const xFillPolyReq *polygon;
	x4_drawable_t *drawable;
	x4_server_gc_t *gc;
	libg_context_t *graphics;
	svg_shape_t shape;
	libg_rect_t bounds;
	const xPoint *points;
	const xRectangle *rectangles;
	const xSegment *segments;
	const xArc *arcs;
	uint32_t *coverage, color;
	double transform[6], *coordinates;
	size_t header, count, index, payload, stride;
	int32_t x, y, previous_x, previous_y;
	int subpath, error, filled, stroked;

	request = (const xPolyPointReq *)bytes;
	if (length < sizeof(*request)) {
		return (BadLength);
	}
	*resource = request->drawable;
	drawable = drawable_find(peer, request->drawable);
	if (drawable == NULL || drawable->depth == 0) {
		return (BadDrawable);
	}
	gc = gc_find(peer, request->gc);
	if (gc == NULL) {
		*resource = request->gc;
		return (BadGC);
	}
	if (gc->depth != drawable->depth) {
		return (BadMatch);
	}
	filled = request->reqType == X_PolyFillRectangle ||
	    request->reqType == X_PolyFillArc || request->reqType == X_FillPoly;
	stroked = request->reqType != X_PolyPoint && !filled;
	if ((filled && gc->values[8] != FillSolid) ||
	    (stroked && gc->values[5] != LineSolid) ||
	    (stroked && gc->values[4] > 1 &&
	    !((request->reqType == X_PolyRectangle && gc->values[7] == JoinMiter) ||
	    (request->reqType == X_PolyArc &&
	    gc->values[6] == CapRound && gc->values[7] == JoinRound))) ||
	    gc->values[19] != None) {
		return (BadImplementation);
	}
	header = sizeof(*request);
	switch (request->reqType) {
	case X_PolyPoint:
	case X_PolyLine:
		if (request->coordMode > CoordModePrevious) {
			return (BadValue);
		}
		stride = sizeof(xPoint);
		break;
	case X_FillPoly:
		header = sizeof(xFillPolyReq);
		if (length < header) {
			return (BadLength);
		}
		polygon = (const xFillPolyReq *)bytes;
		if (polygon->shape > Convex || polygon->coordMode > CoordModePrevious) {
			return (BadValue);
		}
		stride = sizeof(xPoint);
		break;
	case X_PolySegment:
		stride = sizeof(xSegment);
		break;
	case X_PolyRectangle:
	case X_PolyFillRectangle:
		stride = sizeof(xRectangle);
		break;
	case X_PolyArc:
	case X_PolyFillArc:
		stride = sizeof(xArc);
		break;
	default:
		return (BadRequest);
	}
	payload = length - header;
	if (payload % stride != 0) {
		return (BadLength);
	}
	count = payload / stride;
	if (count == 0) {
		return (0);
	}
	coverage = calloc((size_t)drawable->width * drawable->height,
	    sizeof(*coverage));
	if (coverage == NULL) {
		return (BadAlloc);
	}
	if (libgCreateForTarget(coverage, drawable->width, drawable->height,
	    drawable->width * sizeof(*coverage), NULL, NULL, NULL,
	    &graphics) != LIBG_OK) {
		free(coverage);
		return (BadAlloc);
	}
	color = 0xff000000u | gc->values[2];
	error = 0;
	points = (const xPoint *)(bytes + header);
	rectangles = (const xRectangle *)(bytes + header);
	segments = (const xSegment *)(bytes + header);
	arcs = (const xArc *)(bytes + header);
	memset(&shape, 0, sizeof(shape));
	memset(transform, 0, sizeof(transform));
	transform[0] = transform[3] = 1;
	subpath = 0;
	coordinates = NULL;
	if (request->reqType == X_FillPoly) {
		coordinates = calloc(count * 2, sizeof(*coordinates));
		if (coordinates == NULL) {
			error = BadAlloc;
			goto done;
		}
	}
	x = y = previous_x = previous_y = 0;
	for (index = 0; index < count; index++) {
		switch (request->reqType) {
		case X_PolyPoint:
		case X_PolyLine:
		case X_FillPoly:
			if (index == 0 || (request->reqType == X_FillPoly ?
			    ((const xFillPolyReq *)bytes)->coordMode : request->coordMode)
			    == CoordModeOrigin) {
				x = points[index].x;
				y = points[index].y;
			} else {
				x += points[index].x;
				y += points[index].y;
			}
			if (request->reqType == X_PolyPoint) {
				bounds.x = x;
				bounds.y = y;
				bounds.width = bounds.height = 1;
				libgFillRect(graphics, bounds, color);
				apply_coverage(drawable, gc, coverage);
				memset(coverage, 0, (size_t)drawable->width *
				    drawable->height * sizeof(*coverage));
			} else if (request->reqType == X_PolyLine && index > 0) {
				libgLine(graphics, previous_x, previous_y, x, y, color);
				if (gc->values[4] == 0) {
					if (index > 1 && previous_x >= 0 && previous_y >= 0 &&
					    (uint32_t)previous_x < drawable->width &&
					    (uint32_t)previous_y < drawable->height) {
						coverage[(size_t)previous_y * drawable->width +
						    (uint32_t)previous_x] = 0;
					}
					if (index == count - 1 && x >= 0 && y >= 0 &&
					    (uint32_t)x < drawable->width &&
					    (uint32_t)y < drawable->height &&
					    (gc->values[6] == CapNotLast ||
					    (count > 2 && x == points[0].x && y == points[0].y))) {
						coverage[(size_t)y * drawable->width + (uint32_t)x] = 0;
					}
					apply_coverage(drawable, gc, coverage);
					memset(coverage, 0, (size_t)drawable->width *
					    drawable->height * sizeof(*coverage));
				}
			} else if (request->reqType == X_FillPoly) {
				coordinates[index * 2] = x;
				coordinates[index * 2 + 1] = y;
			}
			previous_x = x;
			previous_y = y;
			break;
		case X_PolySegment:
			libgLine(graphics, segments[index].x1, segments[index].y1,
			    segments[index].x2, segments[index].y2, color);
			if (gc->values[4] == 0 && gc->values[6] == CapNotLast &&
			    segments[index].x2 >= 0 && segments[index].y2 >= 0 &&
			    (uint32_t)segments[index].x2 < drawable->width &&
			    (uint32_t)segments[index].y2 < drawable->height) {
				coverage[(size_t)segments[index].y2 * drawable->width +
				    (uint32_t)segments[index].x2] = 0;
			}
			apply_coverage(drawable, gc, coverage);
			memset(coverage, 0, (size_t)drawable->width *
			    drawable->height * sizeof(*coverage));
			break;
		case X_PolyRectangle:
		case X_PolyFillRectangle:
			bounds.x = rectangles[index].x;
			bounds.y = rectangles[index].y;
			bounds.width = rectangles[index].width;
			bounds.height = rectangles[index].height;
			if (filled) {
				libgFillRect(graphics, bounds, color);
			} else if (gc->values[4] > 1) {
				/* X11 centers the outline; LibG takes outer bounds.
				 * Half-width bias preserves odd-width placement.
				 * Apply the coverage once for XOR at the corners. */
				bounds.x -= (int32_t)(gc->values[4] / 2);
				bounds.y -= (int32_t)(gc->values[4] / 2);
				bounds.width += (int32_t)gc->values[4];
				bounds.height += (int32_t)gc->values[4];
				libgStrokeRectWidth(graphics, bounds,
				    (int32_t)gc->values[4], color);
			} else {
				libgLine(graphics, bounds.x, bounds.y,
				    bounds.x + bounds.width, bounds.y, color);
				libgLine(graphics, bounds.x + bounds.width, bounds.y,
				    bounds.x + bounds.width, bounds.y + bounds.height,
				    color);
				libgLine(graphics, bounds.x + bounds.width,
				    bounds.y + bounds.height, bounds.x,
				    bounds.y + bounds.height, color);
				libgLine(graphics, bounds.x, bounds.y + bounds.height,
				    bounds.x, bounds.y, color);
			}
			apply_coverage(drawable, gc, coverage);
			memset(coverage, 0, (size_t)drawable->width *
			    drawable->height * sizeof(*coverage));
			break;
		case X_PolyArc:
		case X_PolyFillArc:
			error = arc_shape(graphics, &arcs[index], gc, filled);
			if (error != 0) {
				goto done;
			}
			apply_coverage(drawable, gc, coverage);
			memset(coverage, 0, (size_t)drawable->width *
			    drawable->height * sizeof(*coverage));
			break;
		}
	}
	if (request->reqType == X_FillPoly) {
		shape.flags = SVG_FILL | SVG_CLOSED |
		    (gc->values[9] == EvenOddRule ? SVG_EVENODD : 0);
		shape.fill = gc->values[2];
		shape.fill_opacity = 1;
		shape.pts = coordinates;
		shape.npts = (int)count;
		shape.subs = &subpath;
		shape.nsubs = 1;
		libgSvgShape(graphics, &shape, transform);
	}
	if ((request->reqType == X_PolyLine && gc->values[4] != 0) ||
	    request->reqType == X_FillPoly) {
		apply_coverage(drawable, gc, coverage);
	}

done:
	free(coordinates);
	libgDestroy(graphics);
	free(coverage);
	return (error);
}


static int
text_request(x4_peer_t *peer, const unsigned char *bytes, size_t length,
    uint32_t *resource)
{
	x4_server_gc_t copy, *gc;
	x4_char_info_t metric;
	libg_rect_t bounds;
	const xPolyTextReq *request;
	const x4_font_info_t *information;
	x4_drawable_t *drawable;
	x4_font_t *changed;
	libg_context_t *graphics;
	uint32_t *coverage, codepoint, id;
	int64_t x, right, left, top, bottom, advance;
	int32_t y;
	size_t position, count, index, unit, needed;
	int image, error;

	if (length < sizeof(*request)) {
		return (BadLength);
	}
	request = (const xPolyTextReq *)bytes;
	*resource = request->drawable;
	drawable = drawable_find(peer, request->drawable);
	if (drawable == NULL || drawable->depth == 0) {
		return (BadDrawable);
	}
	gc = gc_find(peer, request->gc);
	if (gc == NULL) {
		*resource = request->gc;
		return (BadGC);
	}
	if (gc->depth != drawable->depth || gc->values[19] != None) {
		return (BadMatch);
	}
	if (x4GraphicsFont(peer, request->gc) == NULL) {
		return (BadFont);
	}
	image = request->reqType == X_ImageText8 || request->reqType == X_ImageText16;
	unit = request->reqType == X_PolyText16 || request->reqType == X_ImageText16 ?
	    2 : 1;
	coverage = calloc((size_t)drawable->width * drawable->height,
	    sizeof(*coverage));
	if (coverage == NULL) {
		return (BadAlloc);
	}
	if (libgCreateForTarget(coverage, drawable->width, drawable->height,
	    drawable->width * sizeof(*coverage), NULL, NULL, NULL,
	    &graphics) != LIBG_OK) {
		free(coverage);
		return (BadAlloc);
	}
	x = request->x;
	y = request->y;
	position = sizeof(*request);
	error = 0;
	copy = *gc;
	if (image) {
		count = ((const xImageTextReq *)bytes)->nChars;
		needed = count * unit;
		if (((needed + 3) & ~(size_t)3) != length - position) {
			error = BadLength;
			goto done;
		}
		advance = 0;
		for (index = 0; index < count; index++) {
			codepoint = unit == 2 ? ((uint32_t)bytes[position + index * 2] << 8) |
			    bytes[position + index * 2 + 1] : bytes[position + index];
			if (x4FontMetrics(gc->font, codepoint, &metric) != 0) {
				error = BadFont;
				goto done;
			}
			if (metric.width == 0 && metric.left == 0 && metric.right == 0 &&
			    metric.ascent == 0 && metric.descent == 0) {
				(void)x4FontMetrics(gc->font, '?', &metric);
			}
			advance += metric.width;
		}
		information = x4FontInformation(gc->font);
		left = x > 0 ? x : 0;
		right = x + advance < drawable->width ? x + advance : drawable->width;
		top = (int64_t)y - information->ascent;
		bottom = (int64_t)y + information->descent;
		if (top < 0) {
			top = 0;
		}
		if (bottom > drawable->height) {
			bottom = drawable->height;
		}
		copy.values[0] = GXcopy;
		copy.values[2] = gc->values[3];
		if (left < right && top < bottom) {
			bounds.x = (int32_t)left;
			bounds.y = (int32_t)top;
			bounds.width = (int32_t)(right - left);
			bounds.height = (int32_t)(bottom - top);
			libgFillRect(graphics, bounds, 0xffffffffu);
			apply_coverage(drawable, &copy, coverage);
			memset(coverage, 0, (size_t)drawable->width *
			    drawable->height * sizeof(*coverage));
		}
		copy.values[2] = gc->values[2];
	} else {
		count = 0;
	}
	while (position < length) {
		if (!image) {
			if (length - position < 2) {
				break;
			}
			if (bytes[position] == 255) {
				if (length - position < 5) {
					error = BadLength;
					goto done;
				}
				id = ((uint32_t)bytes[position + 1] << 24) |
				    ((uint32_t)bytes[position + 2] << 16) |
				    ((uint32_t)bytes[position + 3] << 8) |
				    bytes[position + 4];
				changed = x4FontAcquire(peer, id);
				if (changed == NULL) {
					*resource = id;
					error = BadFont;
					goto done;
				}
				x4FontRelease(gc->font);
				gc->font = changed;
				gc->values[14] = id;
				copy.font = changed;
				copy.values[14] = id;
				position += 5;
				continue;
			}
			count = bytes[position];
			x += (int8_t)bytes[position + 1];
			position += 2;
			if (count * unit > length - position) {
				error = BadLength;
				goto done;
			}
		}
		for (index = 0; index < count; index++) {
			codepoint = unit == 2 ? ((uint32_t)bytes[position + index * 2] << 8) |
			    bytes[position + index * 2 + 1] : bytes[position + index];
			if (x4FontMetrics(gc->font, codepoint, &metric) != 0) {
				error = BadFont;
				goto done;
			}
			if (metric.width == 0 && metric.left == 0 && metric.right == 0 &&
			    metric.ascent == 0 && metric.descent == 0) {
				(void)x4FontMetrics(gc->font, '?', &metric);
			}
			advance = metric.width;
			if (x + metric.right > 0 && x + metric.left < drawable->width &&
			    (int64_t)y - metric.ascent < drawable->height &&
			    (int64_t)y + metric.descent > 0 && x >= INT32_MIN &&
			    x <= INT32_MAX) {
				advance = x4FontDraw(gc->font, graphics, (int32_t)x, y,
				    codepoint, 0xffffffffu);
				if (advance < 0) {
					error = BadAlloc;
					goto done;
				}
			}
			x += advance;
			if (!image && gc->values[0] != GXcopy) {
				apply_coverage(drawable, gc, coverage);
				memset(coverage, 0, (size_t)drawable->width *
				    drawable->height * sizeof(*coverage));
			}
		}
		position += count * unit;
		if (image) {
			break;
		}
	}
	if (image) {
		apply_coverage(drawable, &copy, coverage);
	} else if (gc->values[0] == GXcopy) {
		apply_coverage(drawable, gc, coverage);
	}

done:
	libgDestroy(graphics);
	free(coverage);
	return (error);
}

int
x4GraphicsDispatch(x4_peer_t *peer, const unsigned char *bytes, size_t length,
    uint32_t *resource)
{
	x4_server_gc_t *gc, **link;
	x4_drawable_t *drawable;
	xRectangle *clips;
	uint32_t id;
	size_t count;
	int error;

	switch (bytes[0]) {
	case X_CreateGC: {
		const xCreateGCReq *request;

		if (length < sizeof(*request)) {
			return (BadLength);
		}
		request = (const xCreateGCReq *)bytes;
		id = request->gc;
		*resource = id;
		if (id == 0 || gc_find(peer, id) != NULL) {
			return (BadIDChoice);
		}
		drawable = drawable_find(peer, request->drawable);
		if (request->drawable != 0xfffffffeu &&
		    (drawable == NULL || drawable->depth == 0)) {
			*resource = request->drawable;
			return (BadDrawable);
		}
		if (peer->graphics == NULL) {
			peer->graphics = calloc(1, sizeof(*peer->graphics));
			if (peer->graphics == NULL) {
				return (BadAlloc);
			}
		}
		gc = calloc(1, sizeof(*gc));
		if (gc == NULL) {
			return (BadAlloc);
		}
		gc->id = id;
		gc->peer = peer;
		gc->depth = drawable != NULL ? drawable->depth : 24;
		gc->values[0] = GXcopy;
		gc->values[1] = UINT32_MAX;
		gc->values[3] = 1;
		gc->values[6] = CapButt;
		gc->values[16] = 1;
		gc->values[21] = 4;
		gc->values[22] = ArcPieSlice;
		error = gc_update(gc, request->mask, bytes + sizeof(*request),
		    length - sizeof(*request));
		if (error != 0) {
			free(gc);
			return (error);
		}
		gc->next = peer->graphics->gcs;
		peer->graphics->gcs = gc;
		return (0);
	}
	case X_ChangeGC: {
		const xChangeGCReq *request;

		if (length < sizeof(*request)) {
			return (BadLength);
		}
		request = (const xChangeGCReq *)bytes;
		*resource = request->gc;
		gc = gc_find(peer, request->gc);
		if (gc == NULL) {
			return (BadGC);
		}
		return (gc_update(gc, request->mask, bytes + sizeof(*request),
		    length - sizeof(*request)));
	}
	case X_FreeGC:
		if (length != sizeof(xResourceReq)) {
			return (BadLength);
		}
		id = ((const xResourceReq *)bytes)->id;
		*resource = id;
		if (peer->graphics != NULL) {
			for (link = &peer->graphics->gcs; *link != NULL;
			    link = &(*link)->next) {
				gc = *link;
				if (gc->id == id) {
					*link = gc->next;
					free(gc->clips);
					x4FontRelease(gc->font);
					free(gc);
					return (0);
				}
			}
		}
		return (BadGC);
	case X_SetClipRectangles: {
		const xSetClipRectanglesReq *request;

		if (length < sizeof(*request) ||
		    (length - sizeof(*request)) % sizeof(xRectangle) != 0) {
			return (BadLength);
		}
		request = (const xSetClipRectanglesReq *)bytes;
		*resource = request->gc;
		gc = gc_find(peer, request->gc);
		if (gc == NULL) {
			return (BadGC);
		}
		if (request->ordering > YXBanded) {
			return (BadValue);
		}
		count = (length - sizeof(*request)) / sizeof(xRectangle);
		clips = malloc(count != 0 ? count * sizeof(*clips) : 1);
		if (clips == NULL) {
			return (BadAlloc);
		}
		memcpy(clips, request + 1, count * sizeof(*clips));
		free(gc->clips);
		gc->clips = clips;
		gc->clip_count = count;
		gc->clipped = 1;
		gc->values[17] = (uint32_t)(int32_t)request->xOrigin;
		gc->values[18] = (uint32_t)(int32_t)request->yOrigin;
		gc->values[19] = None;
		return (0);
	}
	case X_PolyPoint:
	case X_PolyLine:
	case X_PolySegment:
	case X_PolyRectangle:
	case X_PolyArc:
	case X_FillPoly:
	case X_PolyFillRectangle:
	case X_PolyFillArc:
		return (draw_request(peer, bytes, length, resource));
	case X_PolyText8:
	case X_PolyText16:
	case X_ImageText8:
	case X_ImageText16:
		return (text_request(peer, bytes, length, resource));
	default:
		break;
	}
	return (-1);
}

void
x4GraphicsClose(x4_peer_t *peer)
{
	x4_server_gc_t *gc;

	if (peer->graphics == NULL) {
		return;
	}
	while (peer->graphics->gcs != NULL) {
		gc = peer->graphics->gcs;
		peer->graphics->gcs = gc->next;
		free(gc->clips);
		x4FontRelease(gc->font);
		free(gc);
	}
	free(peer->graphics);
	peer->graphics = NULL;
}
