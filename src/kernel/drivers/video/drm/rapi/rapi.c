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

#include <drm/drm.h>
#include <drm/rapi/rapi.h>
#include <kernel/drivers/video/font.h>
#include <mlibc/mlibc.h>

static int
adapter_result(int result)
{
	switch (result) {
	case RAPI_OK:
	case RAPI_CHANGED:
		return (DRM_OK);
	case RAPI_ERR_RANGE:
		return (DRM_ERR_RANGE);
	case RAPI_ERR_NOMEM:
		return (DRM_ERR_NOMEM);
	default:
		return (DRM_ERR_INVAL);
	}
}

static int
adapter_surface(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp,
	rapi_surface_t *surface)
{
	rapi_format_t format;
	u64 height;

	if (buffer == NULL || buffer->data == NULL || pitch == 0 ||
		rapi_format_default(&format, bpp, bpp == 32) != RAPI_OK) {
		return (DRM_ERR_INVAL);
	}
	height = buffer->size / pitch;
	if (height == 0 || height > 0x7FFFFFFFU) {
		return (DRM_ERR_RANGE);
	}
	return (adapter_result(rapi_surface_init(surface, buffer->data,
		buffer->size, pitch / (bpp / 8), (u32)height, pitch, &format)));
}

/* Retain the original raw pixel color ABI for 16-bit RAPI operations. */
static u32
adapter_color(u32 color, u8 bpp)
{
	u32 red, green, blue;

	if (bpp != 16) {
		return (color);
	}
	red = ((color >> 11) & 31) * 255 / 31;
	green = ((color >> 5) & 63) * 255 / 63;
	blue = (color & 31) * 255 / 31;
	return (0xFF000000U | (red << 16) | (green << 8) | blue);
}

int
rapi_put_pixel(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 x, u32 y,
	u32 color)
{
	rapi_surface_t surface;
	rapi_canvas_t canvas;
	int rc;

	rc = adapter_surface(buffer, pitch, bpp, &surface);
	if (rc != DRM_OK) {
		return (rc);
	}
	if (x >= surface.width || y >= surface.height) {
		return (DRM_ERR_RANGE);
	}
	(void)rapi_canvas_init(&canvas, &surface, NULL);
	rapi_draw_pixel(&canvas, (s32)x, (s32)y, adapter_color(color, bpp));
	return (DRM_OK);
}

int
rapi_fill_rect(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, rapi_rect_t rect,
	u32 color)
{
	rapi_surface_t surface;
	rapi_canvas_t canvas;
	rapi_box_t box;
	int rc;

	rc = adapter_surface(buffer, pitch, bpp, &surface);
	if (rc != DRM_OK) {
		return (rc);
	}
	if (rect.x >= surface.width || rect.y >= surface.height ||
		rect.width == 0 || rect.height == 0) {
		return (DRM_ERR_RANGE);
	}
	box.x = (s32)rect.x;
	box.y = (s32)rect.y;
	box.width = rect.width;
	box.height = rect.height;
	(void)rapi_canvas_init(&canvas, &surface, NULL);
	rapi_draw_fill(&canvas, box, adapter_color(color, bpp));
	return (DRM_OK);
}

int
rapi_clear(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 color)
{
	rapi_surface_t surface;
	rapi_canvas_t canvas;
	int rc;

	rc = adapter_surface(buffer, pitch, bpp, &surface);
	if (rc != DRM_OK) {
		return (rc);
	}
	(void)rapi_canvas_init(&canvas, &surface, NULL);
	rapi_draw_fill(&canvas, canvas.clip, adapter_color(color, bpp));
	return (DRM_OK);
}

int
rapi_blit(drm_gem_buffer_t *source, u32 source_pitch, u8 bpp,
	rapi_rect_t source_rect, drm_gem_buffer_t *destination,
	u32 destination_pitch, u32 x, u32 y)
{
	rapi_surface_t src, dst;
	rapi_canvas_t canvas;
	rapi_box_t box;
	int rc;

	rc = adapter_surface(source, source_pitch, bpp, &src);
	if (rc != DRM_OK) {
		return (rc);
	}
	rc = adapter_surface(destination, destination_pitch, bpp, &dst);
	if (rc != DRM_OK) {
		return (rc);
	}
	if (source_rect.x >= src.width || source_rect.y >= src.height ||
		x >= dst.width || y >= dst.height) {
		return (DRM_ERR_RANGE);
	}
	box.x = (s32)source_rect.x;
	box.y = (s32)source_rect.y;
	box.width = source_rect.width;
	box.height = source_rect.height;
	(void)rapi_canvas_init(&canvas, &dst, NULL);
	return (adapter_result(
		rapi_draw_blit(&canvas, &src, box, (s32)x, (s32)y, 255, 0)));
}

int
rapi_blend_argb32_to_raw(const drm_framebuffer_t *source, u8 *destination,
	u32 destination_pitch, u8 destination_bpp, u32 width, u32 height, s32 x,
	s32 y, rapi_rect_t *dirty)
{
	rapi_surface_t src, dst;
	rapi_canvas_t canvas;
	rapi_damage_t damage;
	rapi_format_t format;
	rapi_box_t box;
	int rc;

	if (dirty != NULL) {
		memset(dirty, 0, sizeof(*dirty));
	}
	if (source == NULL || source->gem == NULL || source->bpp != 32 ||
		destination_pitch == 0) {
		return (DRM_ERR_INVAL);
	}
	(void)rapi_format_default(&format, 32, 1);
	rc = rapi_surface_init(&src, source->gem->data, source->gem->size,
		source->width, source->height, source->pitch, &format);
	if (rc != RAPI_OK) {
		return (adapter_result(rc));
	}
	rc = rapi_format_default(&format, destination_bpp, 0);
	if (rc != RAPI_OK) {
		return (adapter_result(rc));
	}
	rc = rapi_surface_init(&dst, destination,
		(u64)destination_pitch * height, width, height,
		destination_pitch, &format);
	if (rc != RAPI_OK) {
		return (adapter_result(rc));
	}
	rapi_damage_reset(&damage);
	(void)rapi_canvas_init(&canvas, &dst, &damage);
	box.x = 0;
	box.y = 0;
	box.width = src.width;
	box.height = src.height;
	rc = rapi_draw_blit(&canvas, &src, box, x, y, 255, 1);
	if (rc == RAPI_OK && dirty != NULL && damage.valid) {
		dirty->x = (u32)damage.bounds.x;
		dirty->y = (u32)damage.bounds.y;
		dirty->width = damage.bounds.width;
		dirty->height = damage.bounds.height;
	}
	return (adapter_result(rc));
}

int
rapi_scroll_up(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 lines,
	u32 color)
{
	rapi_surface_t surface;
	rapi_canvas_t canvas;
	int rc;

	rc = adapter_surface(buffer, pitch, bpp, &surface);
	if (rc != DRM_OK || lines == 0) {
		return (rc != DRM_OK ? rc : DRM_ERR_INVAL);
	}
	(void)rapi_canvas_init(&canvas, &surface, NULL);
	if (lines >= surface.height) {
		rapi_draw_fill(&canvas, canvas.clip, adapter_color(color, bpp));
		return (DRM_OK);
	}
	return (adapter_result(rapi_draw_scroll(&canvas, canvas.clip, 0,
		-(s32)lines, adapter_color(color, bpp))));
}

int
rapi_glyph(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 x, u32 y,
	char character, u32 foreground, u32 background)
{
	rapi_surface_t surface;
	rapi_canvas_t canvas;
	rapi_text_style_t style;
	int rc;

	rc = adapter_surface(buffer, pitch, bpp, &surface);
	if (rc != DRM_OK) {
		return (rc);
	}
	if (x >= surface.width || y >= surface.height ||
		surface.width - x < 8 || surface.height - y < 16) {
		return (DRM_ERR_RANGE);
	}
	if (video_font_glyph((u8)character) == NULL) {
		return (DRM_ERR_NOENT);
	}
	memset(&style, 0, sizeof(style));
	style.font = rapi_font_default();
	style.foreground = adapter_color(foreground, bpp);
	style.background = adapter_color(background, bpp);
	style.scale = 1;
	style.flags = RAPI_TEXT_OPAQUE;
	(void)rapi_canvas_init(&canvas, &surface, NULL);
	rapi_draw_glyph(&canvas, (s32)x, (s32)y, (u8)character, &style);
	return (DRM_OK);
}
