/* !DEFINES!

$define %func swm_cursor_sprite as function with args type
$define %func swm_cursor_sprite_argb as procedure with args sprite, pixels, pitch
$define %func swm_cursor_blend_sprite as procedure with args pixels, pitch, clip, position, type
$define %func swm_cursor_blend_image as procedure with args pixels, pitch, clip, position, image
$define %func swm_cursor_changed as function with args swm_state *
$define %func swm_cursor_sync as function with args swm_state *
$define %func swm_cursor_hardware as function with args swm_state *
$define %func swm_cursor_rect as procedure with args swm_state *, rect

*/

/* !SPACE!

$space %internal swm_cursor_shape_key, swm_cursor_active_image
$space %internal swm_cursor_argb_from_image, swm_cursor_upload
$space %export swm_cursor_sprite, swm_cursor_sprite_argb
$space %export swm_cursor_blend_sprite, swm_cursor_blend_image
$space %export swm_cursor_changed, swm_cursor_sync, swm_cursor_hardware
$space %export swm_cursor_rect

*/

/*
 * Copyright (c) 2026, otsos team
 */

#include "cursor.h"

#include "../backend/backend.h"
#include "../buffer/buffer.h"
#include "../render/render.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/*
 * The pointer.
 *
 * A mouse move is the most frequent thing a desktop does, and it changes
 * exactly one small rectangle of the screen at each end of the movement.  That
 * is only cheap if the pointer is not part of the composed frame: here the
 * shapes are turned into pixels for the display's cursor plane, which the
 * kernel blends over the scanout by itself, so moving the mouse touches the
 * desktop not at all.  The same shapes are also blended into a frame when the
 * display has no cursor plane, which is the only case where the compositor has
 * to take part.
 */

static const uint8_t swm_cursor_arrow[16][12] = {
	{1,0,0,0,0,0,0,0,0,0,0,0},
	{1,1,0,0,0,0,0,0,0,0,0,0},
	{1,2,1,0,0,0,0,0,0,0,0,0},
	{1,2,2,1,0,0,0,0,0,0,0,0},
	{1,2,2,2,1,0,0,0,0,0,0,0},
	{1,2,2,2,2,1,0,0,0,0,0,0},
	{1,2,2,2,2,2,1,0,0,0,0,0},
	{1,2,2,2,2,2,2,1,0,0,0,0},
	{1,2,2,2,2,2,2,2,1,0,0,0},
	{1,2,2,2,2,2,1,1,1,1,0,0},
	{1,2,2,1,2,2,1,0,0,0,0,0},
	{1,2,1,0,1,2,2,1,0,0,0,0},
	{1,1,0,0,1,2,2,1,0,0,0,0},
	{0,0,0,0,0,1,2,2,1,0,0,0},
	{0,0,0,0,0,1,2,2,1,0,0,0},
	{0,0,0,0,0,0,1,1,0,0,0,0},
};

static const uint8_t swm_cursor_ibeam[16][12] = {
	{0,0,0,1,1,1,1,1,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,0,0,1,0,0,0,0,0,0},
	{0,0,0,1,1,1,1,1,0,0,0,0},
};

static const uint8_t swm_cursor_hand[16][12] = {
	{0,0,0,0,1,1,0,0,0,0,0,0},
	{0,0,0,1,2,2,1,0,0,0,0,0},
	{0,0,0,1,2,2,1,0,0,0,0,0},
	{0,0,0,1,2,2,1,0,0,0,0,0},
	{0,0,0,1,2,2,1,1,1,0,0,0},
	{0,0,1,1,2,2,2,2,2,1,0,0},
	{0,1,2,2,2,2,2,2,2,2,1,0},
	{0,1,2,2,2,2,2,2,2,2,1,0},
	{1,2,2,2,2,2,2,2,2,2,1,0},
	{1,2,2,2,2,2,2,2,2,2,1,0},
	{1,2,2,2,2,2,2,2,2,2,1,0},
	{0,1,2,2,2,2,2,2,2,1,0,0},
	{0,0,1,2,2,2,2,2,2,1,0,0},
	{0,0,0,1,2,2,2,2,1,0,0,0},
	{0,0,0,0,1,2,2,1,0,0,0,0},
	{0,0,0,0,0,1,1,0,0,0,0,0},
};

const swm_cursor_sprite_t *
swm_cursor_sprite(uint32_t type)
{
	static const swm_cursor_sprite_t	arrow = {
		12, 16, 0, 0, (const uint8_t *)swm_cursor_arrow
	};
	static const swm_cursor_sprite_t	ibeam = {
		12, 16, 5, 8, (const uint8_t *)swm_cursor_ibeam
	};
	static const swm_cursor_sprite_t	hand = {
		12, 16, 4, 0, (const uint8_t *)swm_cursor_hand
	};

	if (type == SPROT_CURSOR_IBEAM) {
		return (&ibeam);
	}
	if (type == SPROT_CURSOR_HAND) {
		return (&hand);
	}
	return (&arrow);
}

/*
 * A client's cursor image while one is set, otherwise nothing: the built-in
 * shapes are not buffers, they are the sprite table above.
 */
static const swm_buffer_t *
swm_cursor_active_image(const swm_state_t *swm)
{
	if (swm->cursor_buffer == NULL || !swm->cursor_visible) {
		return (NULL);
	}
	return (swm->cursor_buffer);
}

void
swm_cursor_rect(const swm_state_t *swm, swm_rect_t *out)
{
	const swm_cursor_sprite_t	*sprite;
	const swm_buffer_t		*image;
	int32_t				w, h, hot_x, hot_y;

	if (out == NULL) {
		return;
	}
	sprite = swm_cursor_sprite(swm->current_cursor);
	image = swm_cursor_active_image(swm);
	if (image != NULL) {
		w = (int32_t)swm_buffer_width(image);
		h = (int32_t)swm_buffer_height(image);
		hot_x = swm->cursor_hotspot_x;
		hot_y = swm->cursor_hotspot_y;
	} else {
		w = (int32_t)sprite->width;
		h = (int32_t)sprite->height;
		hot_x = sprite->hot_x;
		hot_y = sprite->hot_y;
	}
	out->x = swm->mouse_x - hot_x;
	out->y = swm->mouse_y - hot_y;
	out->w = w;
	out->h = h;
}

void
swm_cursor_sprite_argb(const swm_cursor_sprite_t *sprite, uint32_t *dst,
    int32_t pitch_px)
{
	uint32_t	x, y;

	if (sprite == NULL || dst == NULL) {
		return;
	}
	for (y = 0; y < sprite->height; y++) {
		const uint8_t	*row;
		uint32_t	*d;

		row = sprite->bits + (size_t)y * sprite->width;
		d = dst + (size_t)y * (size_t)pitch_px;
		for (x = 0; x < sprite->width; x++) {
			uint8_t	v;

			v = row[x];
			if (v == 1) {
				d[x] = 0xFF000000u;
			} else if (v == 2) {
				d[x] = 0xFFFFFFFFu;
			} else {
				d[x] = 0x00000000u;
			}
		}
	}
}

/*
 * Source-over with a straight-alpha source: the scanout and the client
 * surfaces are opaque, so only the source's coverage matters.
 */
static uint32_t
swm_cursor_blend_pixel(uint32_t dst, uint32_t src)
{
	uint32_t	a, ia, rb, g;

	a = src >> 24;
	if (a == 0) {
		return (dst);
	}
	if (a == 255) {
		return (src);
	}
	ia = 255u - a;
	rb = (src & 0x00FF00FFu) + (((dst & 0x00FF00FFu) * ia) >> 8);
	g = (src & 0x0000FF00u) + (((dst & 0x0000FF00u) * ia) >> 8);
	return (0xFF000000u | (rb & 0x00FF00FFu) | (g & 0x0000FF00u));
}

void
swm_cursor_blend_sprite(uint32_t *pixels, int32_t pitch_px, int32_t clip_x0,
    int32_t clip_y0, int32_t clip_x1, int32_t clip_y1, int32_t mx, int32_t my,
    uint32_t type)
{
	const swm_cursor_sprite_t	*sprite;
	int32_t				ox, oy;
	uint32_t			x, y;

	sprite = swm_cursor_sprite(type);
	ox = mx - sprite->hot_x;
	oy = my - sprite->hot_y;
	for (y = 0; y < sprite->height; y++) {
		int32_t	py = oy + (int32_t)y;

		if (py < clip_y0 || py >= clip_y1) {
			continue;
		}
		for (x = 0; x < sprite->width; x++) {
			uint8_t	v;
			int32_t	px = ox + (int32_t)x;

			if (px < clip_x0 || px >= clip_x1) {
				continue;
			}
			v = sprite->bits[(size_t)y * sprite->width + x];
			if (v == 0) {
				continue;
			}
			pixels[(size_t)py * pitch_px + px] =
			    v == 1 ? 0xFF000000u : 0xFFFFFFFFu;
		}
	}
}

void
swm_cursor_blend_image(uint32_t *pixels, int32_t pitch_px, int32_t clip_x0,
    int32_t clip_y0, int32_t clip_x1, int32_t clip_y1, int32_t mx, int32_t my,
    const uint32_t *src, int32_t src_w, int32_t src_h, int32_t src_pitch_px,
    int32_t hot_x, int32_t hot_y)
{
	int32_t	ox, oy, x, y;

	if (src == NULL || src_w <= 0 || src_h <= 0) {
		return;
	}
	ox = mx - hot_x;
	oy = my - hot_y;
	for (y = 0; y < src_h; y++) {
		int32_t	py = oy + y;

		if (py < clip_y0 || py >= clip_y1) {
			continue;
		}
		for (x = 0; x < src_w; x++) {
			int32_t	px = ox + x;

			if (px < clip_x0 || px >= clip_x1) {
				continue;
			}
			pixels[(size_t)py * pitch_px + px] = swm_cursor_blend_pixel(
			    pixels[(size_t)py * pitch_px + px],
			    src[(size_t)y * src_pitch_px + x]);
		}
	}
}

/*
 * Everything that decides the pointer's pixels, folded into one number: which
 * shape, whether a client image replaced it, and where it is.  A pointer that
 * has not changed costs neither an upload nor a commit.
 */
static uint32_t
swm_cursor_shape_key(const swm_state_t *swm)
{
	const swm_buffer_t	*image;
	uint32_t		key;

	image = swm_cursor_active_image(swm);
	key = swm->current_cursor;
	key = key * 31u + (image != NULL ? 1u : 0u);
	key = key * 31u + swm->cursor_generation;
	if (image != NULL) {
		key = key * 31u + swm_buffer_width(image) * 7u +
		    swm_buffer_height(image);
		key = key * 31u + (uint32_t)swm->cursor_hotspot_x * 3u +
		    (uint32_t)swm->cursor_hotspot_y;
		key = key * 31u + (uint32_t)(uintptr_t)swm_buffer_pixels(image);
	} else {
		const swm_cursor_sprite_t	*sprite;

		sprite = swm_cursor_sprite(swm->current_cursor);
		key = key * 31u + sprite->width * 7u + sprite->height;
		key = key * 31u + (uint32_t)sprite->hot_x * 3u +
		    (uint32_t)sprite->hot_y;
	}
	return (key);
}

int
swm_cursor_changed(swm_state_t *swm)
{
	uint32_t	key;

	key = swm_cursor_shape_key(swm);
	if (swm->cursor_key_valid && key == swm->cursor_key) {
		return (0);
	}
	swm->cursor_key = key;
	swm->cursor_key_valid = 1;
	return (1);
}

/*
 * The client's cursor image arrives in the premultiplied BGRA the software
 * blend wants, while the display's cursor plane is blended as straight ARGB,
 * so translucent pixels are divided back out on the way in.  A fully
 * transparent pixel stays transparent and a fully opaque one is copied.
 */
static void
swm_cursor_argb_from_image(const uint32_t *src, int32_t src_w, int32_t src_h,
    int32_t src_pitch_px, uint32_t *dst)
{
	int32_t	x, y;

	for (y = 0; y < src_h; y++) {
		for (x = 0; x < src_w; x++) {
			uint32_t	p, a, r, g, b;

			p = src[(size_t)y * src_pitch_px + x];
			a = p >> 24;
			if (a == 0) {
				dst[(size_t)y * src_w + x] = 0;
				continue;
			}
			if (a == 255) {
				dst[(size_t)y * src_w + x] = p;
				continue;
			}
			r = ((p >> 16) & 0xFFu) * 255u / a;
			g = ((p >> 8) & 0xFFu) * 255u / a;
			b = (p & 0xFFu) * 255u / a;
			if (r > 255u) r = 255u;
			if (g > 255u) g = 255u;
			if (b > 255u) b = 255u;
			dst[(size_t)y * src_w + x] =
			    (a << 24) | (r << 16) | (g << 8) | b;
		}
	}
}

static int
swm_cursor_upload(swm_state_t *swm)
{
	const swm_cursor_sprite_t	*sprite;
	const swm_buffer_t		*image;
	int32_t				w, h, hot_x, hot_y;

	/*
	 * A client may set a pointer image up to the protocol's 256x256, which is
	 * too much for the stack, and it is uploaded again only when the shape
	 * changes, so one buffer serves for the whole session.
	 */
	if (swm->cursor_staging == NULL) {
		swm->cursor_staging = malloc(sizeof(uint32_t) *
		    SWM_CURSOR_MAX_PIXELS);
		if (swm->cursor_staging == NULL) {
			return (-1);
		}
	}
	sprite = swm_cursor_sprite(swm->current_cursor);
	image = swm_cursor_active_image(swm);
	if (image != NULL) {
		const uint32_t	*src;
		int32_t		pitch;

		src = swm_buffer_pixels(image);
		w = (int32_t)swm_buffer_width(image);
		h = (int32_t)swm_buffer_height(image);
		pitch = (int32_t)(swm_buffer_stride(image) / 4u);
		if (src == NULL || w <= 0 || h <= 0 ||
		    (size_t)(w * h) > SWM_CURSOR_MAX_PIXELS) {
			return (-1);
		}
		hot_x = swm->cursor_hotspot_x;
		hot_y = swm->cursor_hotspot_y;
		swm_cursor_argb_from_image(src, w, h, pitch, swm->cursor_staging);
		return (swm_output_cursor_image(swm->output, swm->cursor_staging,
		    (uint32_t)w, (uint32_t)h, hot_x, hot_y));
	}
	memset(swm->cursor_staging, 0, sizeof(uint32_t) *
	    SWM_CURSOR_MAX_PIXELS);
	swm_cursor_sprite_argb(sprite, swm->cursor_staging,
	    (int32_t)sprite->width);
	hot_x = sprite->hot_x;
	hot_y = sprite->hot_y;
	return (swm_output_cursor_image(swm->output, swm->cursor_staging,
	    sprite->width, sprite->height, hot_x, hot_y));
}

int
swm_cursor_hardware(const swm_state_t *swm)
{
	return (swm->cursor_hw_ok);
}

/*
 * Brings the pointer plane up to date.  Returns 1 when the plane took the
 * pointer and the compositor therefore has nothing to do, 0 when the pointer
 * has to be blended into the frame instead.
 */
int
swm_cursor_sync(swm_state_t *swm)
{
	swm_rect_t	rect;
	int32_t		x, y;
	int		uploaded, ret;

	if (swm->output == NULL || !swm->cursor_hw_ok) {
		return (0);
	}
	uploaded = 0;
	if (swm_cursor_changed(swm) || swm->cursor_force_upload) {
		ret = swm_cursor_upload(swm);
		if (ret == SRAPI_ERR_BUSY) {
			swm->cursor_force_upload = 1;
			swm->cursor_plane_on = 0;
			return (1);
		}
		if (ret != SRAPI_OK) {
			fprintf(stderr, "swm: cursor image upload failed\n");
			(void)swm_output_cursor_move(swm->output, 0, 0, 0);
			swm_damage_all(swm);
			swm->cursor_hw_ok = 0;
			return (0);
		}
		swm->cursor_force_upload = 0;
		uploaded = 1;
	}
	swm_cursor_rect(swm, &rect);
	x = rect.x;
	y = rect.y;
	if (!uploaded && swm->cursor_plane_on &&
	    swm->cursor_plane_x == x && swm->cursor_plane_y == y) {
		/*
		 * The plane already shows this pointer at this position and
		 * nothing about it changed, so a commit would only repeat
		 * itself.  Uploading new pixels does need one, because the
		 * frame is only re-blended when a commit happens.
		 */
		return (1);
	}
	ret = swm_output_cursor_move(swm->output, x, y, 1);
	if (ret == SRAPI_ERR_BUSY) {
		swm->cursor_plane_on = 0;
		return (1);
	}
	if (ret != SRAPI_OK) {
		fprintf(stderr, "swm: cursor plane commit failed\n");
		(void)swm_output_cursor_move(swm->output, 0, 0, 0);
		swm_damage_all(swm);
		swm->cursor_hw_ok = 0;
		return (0);
	}
	swm->cursor_plane_on = 1;
	swm->cursor_plane_x = x;
	swm->cursor_plane_y = y;
	swm->cursor_plane_commits = swm_output_cursor_commits(swm->output);
	return (1);
}
