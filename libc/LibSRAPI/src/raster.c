/* !DEFINES!

$define %type srapi_vertex_out as transformed vertex data
$define %func setup_vertex_input as function with args pipeline, vertex, input
$define %func fetch_vertex as function with args image, pipeline, viewport,
	buffer, index, out
$define %func edge_fn as function with args ax, ay, bx, by, px, py
$define %func interp_slot as function with args v0, v1, v2, slot, a, b, c
$define %func raster_triangle as procedure with args image, pipeline, v0,
	v1, v2
$define %func srapi_raster_clear as function with args image, color
$define %func srapi_raster_clear_rect as function with args image, rect, color
$define %func srapi_raster_blit_surface as function with args image, surface,
	src, dst, flags
$define %func srapi_raster_draw as function with args device, image, pipeline,
	viewport, vertex_buffer, first_vertex, vertex_count

*/

/* !SPACE!

$space %internal clamp_i32, clamp_i64_to_i32, store_color_ptr
$space %internal store_pixel, surface_fetch_pixel
$space %internal fixed_to_u8, pack_color
$space %internal setup_vertex_input, fetch_vertex, edge_fn
$space %internal interp_slot, shade_fragment
$space %internal clear_row_16, clear_row_24, clear_row_32
$space %internal raster_triangle
$space %export srapi_raster_clear, srapi_raster_clear_rect
$space %export srapi_raster_blit_surface
$space %export srapi_raster_draw

*/

/*
 * Copyright (c) 2026, otsos team
 */

#include <srapi.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "srapi_private.h"

/* Eight subpixel bits keep signed edge products within 64 bits. */
#define SUBPIXEL_BITS	8
#define SUBPIXEL_ONE	(1 << SUBPIXEL_BITS)
#define SUBPIXEL_HALF	(SUBPIXEL_ONE / 2)

static int32_t
clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
	if (v < lo) {
		return (lo);
	}
	if (v > hi) {
		return (hi);
	}
	return (v);
}

static int32_t
clamp_i64_to_i32(int64_t v)
{
	if (v > 2147483647LL) {
		return (2147483647);
	}
	if (v < (-2147483647LL - 1LL)) {
		return ((int32_t)(-2147483647LL - 1LL));
	}
	return ((int32_t)v);
}

static void
store_color_ptr(uint8_t *dst, uint32_t bytes_pp, uint32_t color)
{
	uint32_t	r, g, b;
	uint16_t	rgb565;

	if (bytes_pp == 4) {
		*(uint32_t *)(void *)dst = color;
	} else if (bytes_pp == 3) {
		dst[0] = (uint8_t)(color & 0xff);
		dst[1] = (uint8_t)((color >> 8) & 0xff);
		dst[2] = (uint8_t)((color >> 16) & 0xff);
	} else if (bytes_pp == 2) {
		r = (color >> 16) & 0xff;
		g = (color >> 8) & 0xff;
		b = color & 0xff;
		rgb565 = (uint16_t)(((r >> 3) << 11) |
		    ((g >> 2) << 5) | (b >> 3));
		*(uint16_t *)(void *)dst = rgb565;
	}
}

static void
store_pixel(srapi_image_t *image, uint32_t x, uint32_t y, uint32_t color)
{
	uint8_t		*base;
	uint64_t	offset;
	uint32_t	bytes_pp;

	if (!image || !image->pixels || x >= image->width ||
	    y >= image->height) {
		return;
	}
	bytes_pp = image->bpp / 8;
	base = (uint8_t *)image->pixels;
	offset = (uint64_t)y * image->pitch + (uint64_t)x * bytes_pp;
	if (offset + bytes_pp > image->size) {
		return;
	}
	store_color_ptr(base + offset, bytes_pp, color);
}

static uint32_t
surface_fetch_pixel(const srapi_surface_t *surface, uint32_t x, uint32_t y)
{
	const uint8_t	*row;
	uint8_t		index;

	row = (const uint8_t *)surface->pixels + (size_t)y * surface->pitch;
	if (surface->format == SRAPI_SURFACE_FORMAT_ARGB8888) {
		return (((const uint32_t *)(const void *)row)[x]);
	}
	index = row[x];
	return (surface->palette[index]);
}

static uint32_t
fixed_to_u8(int32_t v)
{
	v = clamp_i32(v, 0, SRAPI_FIXED_ONE);
	return ((uint32_t)(((int64_t)v * 255) / SRAPI_FIXED_ONE));
}

static uint32_t
pack_color(const int32_t *io)
{
	uint32_t	r, g, b, a;

	r = fixed_to_u8(io[SRAPI_IO_R]);
	g = fixed_to_u8(io[SRAPI_IO_G]);
	b = fixed_to_u8(io[SRAPI_IO_B]);
	a = fixed_to_u8(io[SRAPI_IO_A]);
	return ((a << 24) | (r << 16) | (g << 8) | b);
}

static int
setup_vertex_input(const srapi_pipeline_t *pipeline, const uint8_t *vertex,
    int32_t *input)
{
	const struct srapi_vertex_attr	*attr;
	uint32_t			color, i, need;

	memset(input, 0, sizeof(int32_t) * SRAPI_VM_IO_SLOTS);
	input[SRAPI_IO_W] = SRAPI_FIXED_ONE;
	input[SRAPI_IO_A] = SRAPI_FIXED_ONE;
	for (i = 0; i < pipeline->vertex_layout.attr_count; i++) {
		attr = &pipeline->vertex_layout.attrs[i];
		if (attr->location == SRAPI_VERTEX_LOCATION_POSITION &&
		    (attr->format == SRAPI_VERTEX_FORMAT_FIXED2 ||
		    attr->format == SRAPI_VERTEX_FORMAT_FIXED4)) {
			need = attr->format == SRAPI_VERTEX_FORMAT_FIXED4 ?
			    4 * sizeof(int32_t) : 2 * sizeof(int32_t);
			if (attr->offset > pipeline->vertex_layout.stride ||
			    need > pipeline->vertex_layout.stride -
			    attr->offset) {
				return (SRAPI_ERR_RANGE);
			}
			memcpy(&input[SRAPI_IO_X], vertex + attr->offset,
			    need);
		} else if (attr->location == SRAPI_VERTEX_LOCATION_COLOR &&
		    attr->format == SRAPI_VERTEX_FORMAT_UNORM8_4) {
			need = sizeof(uint32_t);
			if (attr->offset > pipeline->vertex_layout.stride ||
			    need > pipeline->vertex_layout.stride -
			    attr->offset) {
				return (SRAPI_ERR_RANGE);
			}
			memcpy(&color, vertex + attr->offset, sizeof(color));
			input[SRAPI_IO_A] = SRAPI_FIXED_FROM_RATIO(
			    (color >> 24) & 0xff, 255);
			input[SRAPI_IO_R] = SRAPI_FIXED_FROM_RATIO(
			    (color >> 16) & 0xff, 255);
			input[SRAPI_IO_G] = SRAPI_FIXED_FROM_RATIO(
			    (color >> 8) & 0xff, 255);
			input[SRAPI_IO_B] = SRAPI_FIXED_FROM_RATIO(
			    color & 0xff, 255);
		}
	}
	return (SRAPI_OK);
}

static int
fetch_vertex(srapi_image_t *image, srapi_pipeline_t *pipeline,
    const struct srapi_viewport *viewport, srapi_buffer_t *buffer,
    uint32_t index, struct srapi_vertex_out *out)
{
	int32_t		input[SRAPI_VM_IO_SLOTS], output[SRAPI_VM_IO_SLOTS];
	uint8_t		*vertex;
	uint64_t	offset;
	int64_t		sx, sy;
	uint32_t	vx, vy, vw, vh;
	int		ret;

	offset = (uint64_t)index * pipeline->vertex_layout.stride;
	if (offset + pipeline->vertex_layout.stride > buffer->size) {
		return (SRAPI_ERR_RANGE);
	}
	vertex = (uint8_t *)buffer->data + offset;
	ret = setup_vertex_input(pipeline, vertex, input);
	if (ret != SRAPI_OK) {
		return (ret);
	}
	memset(output, 0, sizeof(output));
	output[SRAPI_IO_A] = SRAPI_FIXED_ONE;
	ret = srapi_vm_run(pipeline->vertex_shader, input, pipeline->push,
	    output);
	if (ret != SRAPI_OK) {
		return (ret);
	}
	memcpy(out->io, output, sizeof(out->io));
	vx = viewport && viewport->width != 0 ? viewport->x : 0;
	vy = viewport && viewport->height != 0 ? viewport->y : 0;
	vw = viewport && viewport->width != 0 ? viewport->width : image->width;
	vh = viewport && viewport->height ? viewport->height : image->height;
	if (vx >= image->width || vy >= image->height) {
		return (SRAPI_ERR_RANGE);
	}
	if (vw > image->width - vx) {
		vw = image->width - vx;
	}
	if (vh > image->height - vy) {
		vh = image->height - vy;
	}
	if (vw == 0 || vh == 0) {
		return (SRAPI_ERR_RANGE);
	}
	sx = (int64_t)output[SRAPI_IO_X] + SRAPI_FIXED_ONE;
	sy = SRAPI_FIXED_ONE - (int64_t)output[SRAPI_IO_Y];
	sx = sx * (vw - 1) / 2 + (int64_t)vx * SRAPI_FIXED_ONE;
	sy = sy * (vh - 1) / 2 + (int64_t)vy * SRAPI_FIXED_ONE;
	out->sx = clamp_i64_to_i32(sx) >> (16 - SUBPIXEL_BITS);
	out->sy = clamp_i64_to_i32(sy) >> (16 - SUBPIXEL_BITS);
	return (SRAPI_OK);
}

static int64_t
edge_fn(int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t px,
    int32_t py)
{
	return ((int64_t)(px - ax) * (int64_t)(by - ay) -
	    (int64_t)(py - ay) * (int64_t)(bx - ax));
}

static int32_t
interp_slot(const struct srapi_vertex_out *v0,
    const struct srapi_vertex_out *v1, const struct srapi_vertex_out *v2,
    uint32_t slot, int64_t a, int64_t b, int64_t c)
{
	int64_t	sum;

	sum = v0->io[slot] * a + v1->io[slot] * b + v2->io[slot] * c;
	return ((int32_t)((sum + (1LL << 31)) >> 32));
}

static uint32_t
shade_fragment(srapi_pipeline_t *pipeline, const int32_t *input)
{
	int32_t	output[SRAPI_VM_IO_SLOTS];
	int	ret;

	memset(output, 0, sizeof(output));
	output[SRAPI_IO_A] = SRAPI_FIXED_ONE;
	ret = srapi_vm_run(pipeline->fragment_shader, input, pipeline->push,
	    output);
	if (ret != SRAPI_OK) {
		return (0xffff00ffU);
	}
	return (pack_color(output));
}

static void
raster_triangle(srapi_image_t *image, srapi_pipeline_t *pipeline,
    const struct srapi_vertex_out *v0, const struct srapi_vertex_out *v1,
    const struct srapi_vertex_out *v2)
{
	int32_t		input[SRAPI_VM_IO_SLOTS];
	uint32_t	varying[SRAPI_VM_IO_SLOTS];
	int32_t		*depth;
	uint64_t	inverse;
	int64_t		area, w0, w1, w2, row_w0, row_w1, row_w2;
	int64_t		w0dx, w1dx, w2dx, w0dy, w1dy, w2dy, a, b, c;
	int32_t		minx, miny, maxx, maxy, px, py, x, y, z;
	uint32_t	count, i, slot, color;

	area = edge_fn(v0->sx, v0->sy, v1->sx, v1->sy, v2->sx, v2->sy);
	if (area == 0) {
		return;
	}
	minx = v0->sx < v1->sx ? v0->sx : v1->sx;
	minx = minx < v2->sx ? minx : v2->sx;
	miny = v0->sy < v1->sy ? v0->sy : v1->sy;
	miny = miny < v2->sy ? miny : v2->sy;
	maxx = v0->sx > v1->sx ? v0->sx : v1->sx;
	maxx = maxx > v2->sx ? maxx : v2->sx;
	maxy = v0->sy > v1->sy ? v0->sy : v1->sy;
	maxy = maxy > v2->sy ? maxy : v2->sy;
	/* Include only pixel centers inside the projected bounds. */
	minx = (minx + SUBPIXEL_HALF - 1) >> SUBPIXEL_BITS;
	miny = (miny + SUBPIXEL_HALF - 1) >> SUBPIXEL_BITS;
	maxx = (maxx - SUBPIXEL_HALF) >> SUBPIXEL_BITS;
	maxy = (maxy - SUBPIXEL_HALF) >> SUBPIXEL_BITS;
	minx = minx < 0 ? 0 : minx;
	miny = miny < 0 ? 0 : miny;
	if (maxx >= (int32_t)image->width) {
		maxx = (int32_t)image->width - 1;
	}
	if (maxy >= (int32_t)image->height) {
		maxy = (int32_t)image->height - 1;
	}
	if (minx > maxx || miny > maxy) {
		return;
	}
	px = minx * SUBPIXEL_ONE + SUBPIXEL_HALF;
	py = miny * SUBPIXEL_ONE + SUBPIXEL_HALF;
	w0 = edge_fn(v1->sx, v1->sy, v2->sx, v2->sy, px, py);
	w1 = edge_fn(v2->sx, v2->sy, v0->sx, v0->sy, px, py);
	w2 = edge_fn(v0->sx, v0->sy, v1->sx, v1->sy, px, py);
	w0dx = (int64_t)(v2->sy - v1->sy) * SUBPIXEL_ONE;
	w1dx = (int64_t)(v0->sy - v2->sy) * SUBPIXEL_ONE;
	w2dx = (int64_t)(v1->sy - v0->sy) * SUBPIXEL_ONE;
	w0dy = -(int64_t)(v2->sx - v1->sx) * SUBPIXEL_ONE;
	w1dy = -(int64_t)(v0->sx - v2->sx) * SUBPIXEL_ONE;
	w2dy = -(int64_t)(v1->sx - v0->sx) * SUBPIXEL_ONE;
	if (area < 0) {
		area = -area;
		w0 = -w0;
		w1 = -w1;
		w2 = -w2;
		w0dx = -w0dx;
		w1dx = -w1dx;
		w2dx = -w2dx;
		w0dy = -w0dy;
		w1dy = -w1dy;
		w2dy = -w2dy;
	}
	depth = NULL;
	if (pipeline->flags & SRAPI_PIPELINE_DEPTH_GREATER) {
		depth = image->depth + (size_t)miny * image->width;
	}
	count = 0;
	for (slot = 0; slot < SRAPI_VM_IO_SLOTS; slot++) {
		input[slot] = v0->io[slot];
		if ((depth && slot == SRAPI_IO_Z) ||
		    slot == SRAPI_IO_PIXEL_X || slot == SRAPI_IO_PIXEL_Y) {
			continue;
		}
		if (input[slot] != v1->io[slot] ||
		    input[slot] != v2->io[slot]) {
			varying[count++] = slot;
		}
	}

	inverse = UINT64_MAX / (uint64_t)area;
	row_w0 = w0;
	row_w1 = w1;
	row_w2 = w2;
	for (y = miny; y <= maxy; y++) {
		w0 = row_w0 - w0dx;
		w1 = row_w1 - w1dx;
		w2 = row_w2 - w2dx;
		for (x = minx; x <= maxx; x++) {
			w0 += w0dx;
			w1 += w1dx;
			w2 += w2dx;
			if (w0 < 0 || w1 < 0 || w2 < 0) {
				continue;
			}
			b = ((uint64_t)w1 * inverse) >> 32;
			c = ((uint64_t)w2 * inverse) >> 32;
			a = (1LL << 32) - b - c;
			if (depth) {
				z = interp_slot(v0, v1, v2, SRAPI_IO_Z,
				    a, b, c);
				if (z <= depth[x]) {
					continue;
				}
				input[SRAPI_IO_Z] = depth[x] = z;
			}
			for (i = 0; i < count; i++) {
				slot = varying[i];
				input[slot] = interp_slot(v0, v1, v2, slot,
				    a, b, c);
			}
			input[SRAPI_IO_PIXEL_X] = x << 16;
			input[SRAPI_IO_PIXEL_Y] = y << 16;
			color = shade_fragment(pipeline, input);
			store_pixel(image, x, y, color);
		}
		row_w0 += w0dy;
		row_w1 += w1dy;
		row_w2 += w2dy;
		if (depth) {
			depth += image->width;
		}
	}
	srapi_image_mark_dirty(image, (uint32_t)minx, (uint32_t)miny,
	    (uint32_t)(maxx - minx + 1), (uint32_t)(maxy - miny + 1));
}

static void
clear_row_32(uint8_t *row, uint32_t width, uint32_t color)
{
	uint32_t	x;
	uint32_t	*dst;

	dst = (uint32_t *)(void *)row;
	for (x = 0; x < width; x++) {
		dst[x] = color;
	}
}

static void
clear_row_24(uint8_t *row, uint32_t width, uint32_t color)
{
	uint32_t	x;

	for (x = 0; x < width; x++) {
		row[x * 3] = (uint8_t)(color & 0xff);
		row[x * 3 + 1] = (uint8_t)((color >> 8) & 0xff);
		row[x * 3 + 2] = (uint8_t)((color >> 16) & 0xff);
	}
}

static void
clear_row_16(uint8_t *row, uint32_t width, uint32_t color)
{
	uint32_t	x, r, g, b;
	uint16_t	rgb565;
	uint16_t	*dst;

	r = (color >> 16) & 0xff;
	g = (color >> 8) & 0xff;
	b = color & 0xff;
	rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
	dst = (uint16_t *)(void *)row;
	for (x = 0; x < width; x++) {
		dst[x] = rgb565;
	}
}

int
srapi_raster_clear_rect(srapi_image_t *image, uint32_t x, uint32_t y,
    uint32_t width, uint32_t height, uint32_t color)
{
	uint8_t		*base, *first, *row;
	uint64_t	offset;
	uint32_t	bytes_pp, endx, endy, yy, row_bytes;

	if (!image || !image->pixels || width == 0 || height == 0) {
		return (SRAPI_ERR_INVALID);
	}
	if (x >= image->width || y >= image->height) {
		return (SRAPI_OK);
	}
	endx = x + width;
	endy = y + height;
	if (endx > image->width || endx < x) {
		endx = image->width;
	}
	if (endy > image->height || endy < y) {
		endy = image->height;
	}
	width = endx - x;
	height = endy - y;
	if (image->depth) {
		for (yy = y; yy < endy; yy++) {
			memset(image->depth + (size_t)yy * image->width + x,
			    0, (size_t)width * sizeof(*image->depth));
		}
	}
	bytes_pp = image->bpp / 8;
	row_bytes = width * bytes_pp;
	offset = (uint64_t)y * image->pitch + (uint64_t)x * bytes_pp;
	if (offset + row_bytes > image->size) {
		return (SRAPI_ERR_RANGE);
	}
	base = (uint8_t *)image->pixels;
	first = base + offset;
	if (bytes_pp == 4) {
		clear_row_32(first, width, color);
	} else if (bytes_pp == 3) {
		clear_row_24(first, width, color);
	} else if (bytes_pp == 2) {
		clear_row_16(first, width, color);
	} else {
		return (SRAPI_ERR_UNSUPPORTED);
	}
	for (yy = 1; yy < height; yy++) {
		row = first + (uint64_t)yy * image->pitch;
		if ((uint64_t)(row - base) + row_bytes > image->size) {
			return (SRAPI_ERR_RANGE);
		}
		memcpy(row, first, row_bytes);
	}
	srapi_image_mark_dirty(image, x, y, width, height);
	return (SRAPI_OK);
}

int
srapi_raster_clear(srapi_image_t *image, uint32_t color)
{
	if (!image) {
		return (SRAPI_ERR_INVALID);
	}
	return (srapi_raster_clear_rect(image, 0, 0, image->width,
	    image->height, color));
}

int
srapi_raster_blit_surface(srapi_image_t *image, srapi_surface_t *surface,
    const struct srapi_region *src_region,
    const struct srapi_region *dst_region, uint32_t flags)
{
	struct srapi_region	src, dst, orig_dst;
	uint8_t			*base, *dst_row;
	uint32_t		*dst32;
	uint32_t		bytes_pp, x, y, sx, sy, color;
	uint64_t		x_start, x_step, x_fp, y_fp, y_step;

	if (!image || !image->pixels || !surface || !surface->pixels) {
		return (SRAPI_ERR_INVALID);
	}
	if (surface->device != image->device) {
		return (SRAPI_ERR_INVALID);
	}
	if (flags & ~SRAPI_BLIT_NEAREST) {
		return (SRAPI_ERR_UNSUPPORTED);
	}
	if (!src_region || src_region->width == 0 ||
	    src_region->height == 0) {
		src.x = 0;
		src.y = 0;
		src.width = surface->width;
		src.height = surface->height;
	} else {
		src = *src_region;
	}
	if (src.x >= surface->width || src.y >= surface->height) {
		return (SRAPI_OK);
	}
	if (src.width > surface->width - src.x) {
		src.width = surface->width - src.x;
	}
	if (src.height > surface->height - src.y) {
		src.height = surface->height - src.y;
	}
	if (src.width == 0 || src.height == 0) {
		return (SRAPI_OK);
	}
	if (!dst_region || dst_region->width == 0 ||
	    dst_region->height == 0) {
		dst.x = 0;
		dst.y = 0;
		dst.width = image->width;
		dst.height = image->height;
	} else {
		dst = *dst_region;
	}
	if (dst.x >= image->width || dst.y >= image->height ||
	    dst.width == 0 || dst.height == 0) {
		return (SRAPI_OK);
	}
	orig_dst = dst;
	if (dst.width > image->width - dst.x) {
		dst.width = image->width - dst.x;
	}
	if (dst.height > image->height - dst.y) {
		dst.height = image->height - dst.y;
	}
	bytes_pp = image->bpp / 8;
	if (bytes_pp != 2 && bytes_pp != 3 && bytes_pp != 4) {
		return (SRAPI_ERR_UNSUPPORTED);
	}
	base = (uint8_t *)image->pixels;

	/*
	 * A one-to-one blit - a window's surface onto the frame it belongs to -
	 * is the common case by far, and there is nothing to interpolate in it:
	 * whole rows of pixels move at once instead of one pixel per iteration.
	 * The surface's own pitch is what makes this a row copy and not one
	 * memcpy: the source rows are not necessarily contiguous.
	 */
	if (orig_dst.width == src.width && orig_dst.height == src.height &&
	    orig_dst.width == dst.width && orig_dst.height == dst.height &&
	    bytes_pp == 4 &&
	    surface->format == SRAPI_SURFACE_FORMAT_ARGB8888) {
		for (y = 0; y < dst.height; y++) {
			const uint32_t	*src_row;
			uint32_t	*dst_row32;

			src_row = (const uint32_t *)(const void *)
			    ((const uint8_t *)surface->pixels +
			    (size_t)(src.y + y) * surface->pitch) + src.x;
			dst_row32 = (uint32_t *)(void *)(base +
			    (size_t)(dst.y + y) * image->pitch +
			    (size_t)dst.x * bytes_pp);
			memcpy(dst_row32, src_row,
			    (size_t)dst.width * bytes_pp);
		}
		srapi_image_mark_dirty(image, dst.x, dst.y, dst.width,
		    dst.height);
		return (SRAPI_OK);
	}

	x_start = (((uint64_t)(dst.x - orig_dst.x) * src.width) << 16) /
	    orig_dst.width;
	x_step = ((uint64_t)src.width << 16) / orig_dst.width;
	y_fp = (((uint64_t)(dst.y - orig_dst.y) * src.height) << 16) /
	    orig_dst.height;
	y_step = ((uint64_t)src.height << 16) / orig_dst.height;
	for (y = 0; y < dst.height; y++) {
		sy = src.y + (uint32_t)(y_fp >> 16);
		x_fp = x_start;
		dst_row = base + (size_t)(dst.y + y) * image->pitch +
		    (size_t)dst.x * bytes_pp;
		if (bytes_pp == 4) {
			dst32 = (uint32_t *)(void *)dst_row;
			for (x = 0; x < dst.width; x++) {
				sx = src.x + (uint32_t)(x_fp >> 16);
				dst32[x] = surface_fetch_pixel(surface, sx, sy);
				x_fp += x_step;
			}
		} else {
			for (x = 0; x < dst.width; x++) {
				sx = src.x + (uint32_t)(x_fp >> 16);
				color = surface_fetch_pixel(surface, sx, sy);
				store_color_ptr(dst_row + (size_t)x * bytes_pp,
				    bytes_pp, color);
				x_fp += x_step;
			}
		}
		y_fp += y_step;
	}
	srapi_image_mark_dirty(image, dst.x, dst.y, dst.width, dst.height);
	return (SRAPI_OK);
}

int
srapi_raster_draw(srapi_device_t *device, srapi_image_t *image,
    srapi_pipeline_t *pipeline, const struct srapi_viewport *viewport,
    srapi_buffer_t *vertex_buffer, uint32_t first_vertex,
    uint32_t vertex_count)
{
	struct srapi_vertex_out	v[3];
	uint32_t		i;
	int			ret;

	if (!image || !pipeline || !vertex_buffer || !vertex_buffer->data ||
	    image->device != device || pipeline->device != device ||
	    vertex_buffer->device != device) {
		return (SRAPI_ERR_INVALID);
	}
	if (vertex_count < 3) {
		return (SRAPI_OK);
	}
	if (first_vertex > UINT32_MAX - (vertex_count - 1)) {
		return (SRAPI_ERR_RANGE);
	}
	for (i = 0; i <= vertex_count - 3; i += 3) {
		ret = fetch_vertex(image, pipeline, viewport, vertex_buffer,
		    first_vertex + i, &v[0]);
		if (ret != SRAPI_OK) {
			return (ret);
		}
		ret = fetch_vertex(image, pipeline, viewport, vertex_buffer,
		    first_vertex + i + 1, &v[1]);
		if (ret != SRAPI_OK) {
			return (ret);
		}
		ret = fetch_vertex(image, pipeline, viewport, vertex_buffer,
		    first_vertex + i + 2, &v[2]);
		if (ret != SRAPI_OK) {
			return (ret);
		}
		raster_triangle(image, pipeline, &v[0], &v[1], &v[2]);
	}
	return (SRAPI_OK);
}
