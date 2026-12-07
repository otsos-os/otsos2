/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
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
#include <drm/auth.h>
#include <drm/fbdev.h>
#include <drm/init.h>
#include <drm/kms/crtc.h>
#include <drm/kms/plane.h>
#include <drm/kms/framebuffer.h>
#include <drm/rapi/rapi.h>
#include <evr/evr.h>
#include <drm/rapi/rapi.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/api/posix/posix.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mm/vm/pmap.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define PAGE_SIZE 4096
#define FBDEV_MAX_IO 0x7FFFFFFF

typedef struct fb_bitfield {
	u32 offset;
	u32 length;
	u32 msb_right;
} fb_bitfield_t;

typedef struct fb_fix_screeninfo {
	char id[16];
	unsigned long smem_start;
	u32 smem_len;
	u32 type;
	u32 type_aux;
	u32 visual;
	u16 xpanstep;
	u16 ypanstep;
	u16 ywrapstep;
	u32 line_length;
	unsigned long mmio_start;
	u32 mmio_len;
	u32 accel;
	u16 capabilities;
	u16 reserved[2];
} fb_fix_screeninfo_t;

typedef struct fb_var_screeninfo {
	u32 xres;
	u32 yres;
	u32 xres_virtual;
	u32 yres_virtual;
	u32 xoffset;
	u32 yoffset;
	u32 bits_per_pixel;
	u32 grayscale;
	fb_bitfield_t red;
	fb_bitfield_t green;
	fb_bitfield_t blue;
	fb_bitfield_t transp;
	u32 nonstd;
	u32 activate;
	u32 height;
	u32 width;
	u32 accel_flags;
	u32 pixclock;
	u32 left_margin;
	u32 right_margin;
	u32 upper_margin;
	u32 lower_margin;
	u32 hsync_len;
	u32 vsync_len;
	u32 sync;
	u32 vmode;
	u32 rotate;
	u32 colorspace;
	u32 reserved[4];
} fb_var_screeninfo_t;

typedef struct fb_cmap {
	u32 start;
	u32 len;
	u16 *red;
	u16 *green;
	u16 *blue;
	u16 *transp;
} fb_cmap_t;

typedef struct fb_con2fbmap {
	u32 console;
	u32 framebuffer;
} fb_con2fbmap_t;

typedef struct fb_vblank {
	u32 flags;
	u32 count;
	u32 vcount;
	u32 hcount;
	u32 reserved[4];
} fb_vblank_t;

static u8 *g_hw_base;
static u8 *g_compose;
static u64 g_hw_phys;
static u64 g_hw_size;
static u32 g_hw_pitch;
static u32 g_hw_width;
static u32 g_hw_height;
static u32 g_fb_xoffset;
static u32 g_fb_yoffset;
static u32 g_fb_blank;
static u8 g_hw_bpp;
static rapi_format_t g_hw_format;
static int g_cursor_valid;
static u32 g_cursor_x, g_cursor_y, g_cursor_w, g_cursor_h;
static drm_id_t g_primary_fb_id;
static u32 g_primary_src_y;

static int
fbdev_ready(void)
{
	return (g_hw_base != NULL && g_hw_phys != 0 && g_hw_size != 0 &&
		g_hw_pitch != 0 && g_hw_width != 0 && g_hw_height != 0 &&
		g_hw_bpp != 0);
}

static int
fbdev_require_privilege(void)
{
	if (!proc_has_privilege(process_current())) {
		return (-POSIX_EACCES);
	}
	return (0);
}

static void
fbdev_bitfield(fb_bitfield_t *field, u32 mask)
{
	memset(field, 0, sizeof(*field));
	if (mask == 0) {
		return;
	}
	while ((mask & 1U) == 0) {
		mask >>= 1;
		field->offset++;
	}
	while (mask != 0) {
		mask >>= 1;
		field->length++;
	}
}

static void
fbdev_bitfields(fb_var_screeninfo_t *var)
{
	fbdev_bitfield(&var->red, g_hw_format.red_mask);
	fbdev_bitfield(&var->green, g_hw_format.green_mask);
	fbdev_bitfield(&var->blue, g_hw_format.blue_mask);
	memset(&var->transp, 0, sizeof(var->transp));
}

static void
fbdev_fill_fix(fb_fix_screeninfo_t *fix)
{
	memset(fix, 0, sizeof(*fix));
	memcpy(fix->id, "otsos2-fb", 9);
	fix->smem_start = (unsigned long)g_hw_phys;
	fix->smem_len = (u32)g_hw_size;
	fix->type = DRM_FB_TYPE_PACKED_PIXELS;
	fix->visual = DRM_FB_VISUAL_TRUECOLOR;
	fix->line_length = g_hw_pitch;
	fix->accel = DRM_FB_ACCEL_NONE;
}

static void
fbdev_fill_var(fb_var_screeninfo_t *var)
{
	memset(var, 0, sizeof(*var));
	var->xres = g_hw_width;
	var->yres = g_hw_height;
	var->xres_virtual = g_hw_width;
	var->yres_virtual = g_hw_height;
	var->xoffset = g_fb_xoffset;
	var->yoffset = g_fb_yoffset;
	var->bits_per_pixel = g_hw_bpp;
	var->height = 0xFFFFFFFF;
	var->width = 0xFFFFFFFF;
	var->vmode = DRM_FB_VMODE_NONINTERLACED;
	fbdev_bitfields(var);
}

static int
fbdev_check_var(const fb_var_screeninfo_t *var)
{
	u32 activate;

	activate = var->activate & DRM_FB_ACTIVATE_MASK;
	if (activate != 0 && activate != DRM_FB_ACTIVATE_TEST) {
		return (-POSIX_EINVAL);
	}
	if (var->xres != g_hw_width || var->yres != g_hw_height) {
		return (-POSIX_EINVAL);
	}
	if (var->xres_virtual != 0 && var->xres_virtual != g_hw_width) {
		return (-POSIX_EINVAL);
	}
	if (var->yres_virtual != 0 && var->yres_virtual != g_hw_height) {
		return (-POSIX_EINVAL);
	}
	if (var->bits_per_pixel != 0 && var->bits_per_pixel != g_hw_bpp) {
		return (-POSIX_EINVAL);
	}
	if (var->xoffset != 0 || var->yoffset != 0) {
		return (-POSIX_EINVAL);
	}
	return (0);
}

static int
fbdev_clip_io(u64 offset, u64 count, u64 *out_count)
{
	if (!fbdev_ready()) {
		return (-POSIX_ENODEV);
	}
	if (offset >= g_hw_size) {
		*out_count = 0;
		return (0);
	}
	if (count > g_hw_size - offset) {
		count = g_hw_size - offset;
	}
	if (count > FBDEV_MAX_IO) {
		count = FBDEV_MAX_IO;
	}
	*out_count = count;
	return (0);
}

static int
fbdev_cmap_validate(const fb_cmap_t *cmap)
{
	u64 bytes;

	if (cmap->len == 0) {
		return (0);
	}
	if (cmap->start >= 256 || cmap->len > 256 ||
		cmap->start + cmap->len > 256) {
		return (-POSIX_EINVAL);
	}
	bytes = (u64)cmap->len * sizeof(u16);
	if (!cmap->red || !cmap->green || !cmap->blue) {
		return (-POSIX_EFAULT);
	}
	if (!is_user_address(cmap->red, bytes) ||
		!is_user_address(cmap->green, bytes) ||
		!is_user_address(cmap->blue, bytes)) {
		return (-POSIX_EFAULT);
	}
	if (cmap->transp && !is_user_address(cmap->transp, bytes)) {
		return (-POSIX_EFAULT);
	}
	return (0);
}

static int
fbdev_get_cmap(void *arg)
{
	fb_cmap_t cmap;
	u32 i, idx;
	int rc;
	u16 val;

	if (!arg || !is_user_address(arg, sizeof(cmap))) {
		return (-POSIX_EFAULT);
	}
	if (copyin(arg, &cmap, sizeof(cmap)) != 0) {
		return (-POSIX_EFAULT);
	}
	rc = fbdev_cmap_validate(&cmap);
	if (rc != 0 || cmap.len == 0) {
		return (rc);
	}
	for (i = 0; i < cmap.len; i++) {
		idx = cmap.start + i;
		val = (u16)((idx << 8) | idx);
		if (copyout(&val, &cmap.red[i], sizeof(val)) != 0 ||
		    copyout(&val, &cmap.green[i], sizeof(val)) != 0 ||
		    copyout(&val, &cmap.blue[i], sizeof(val)) != 0) {
			return (-POSIX_EFAULT);
		}
		val = 0xffff;
		if (cmap.transp != NULL &&
		    copyout(&val, &cmap.transp[i], sizeof(val)) != 0) {
			return (-POSIX_EFAULT);
		}
	}
	return (0);
}

static int
fbdev_put_cmap(void *arg)
{
	fb_cmap_t cmap;

	if (!arg || !is_user_address(arg, sizeof(cmap))) {
		return (-POSIX_EFAULT);
	}
	if (copyin(arg, &cmap, sizeof(cmap)) != 0) {
		return (-POSIX_EFAULT);
	}
	return (fbdev_cmap_validate(&cmap));
}

static int
fbdev_probe(const void *boot_info)
{
	rapi_format_t format;
	const drm_fbdev_boot_t *boot;
	u64 size;

	boot = boot_info;
	if (boot == NULL || boot->hw_address == 0 || boot->width == 0 ||
		boot->height == 0 || boot->width > 0x7FFFFFFFU ||
		boot->height > 0x7FFFFFFFU ||
		rapi_format_default(&format, boot->bpp, 0) != RAPI_OK ||
		(u64)boot->width * (boot->bpp / 8) > boot->pitch) {
		return (-1);
	}
	size = (u64)boot->pitch * boot->height;
	return (size <= ~0ULL - boot->hw_address ? 0 : -1);
}

static int
fbdev_init(const void *boot_info)
{
	evr_surface_t surface;
	rapi_format_t format;
	const drm_fbdev_boot_t *boot;
	void *mapped;
	u8 *compose;
	u64 size;

	boot = boot_info;
	if (fbdev_probe(boot) != 0) {
		return (-1);
	}
	size = (u64)boot->pitch * boot->height;
	mapped = pmap_map_framebuffer(boot->hw_address, size);
	if (mapped == NULL) {
		return (-1);
	}
	compose = kmem_alloc(size);
	if (compose == NULL) {
		return (-1);
	}
	(void)rapi_format_default(&format, boot->bpp, 0);
	if (evr_surface_info(&surface) == EVR_OK &&
		surface.physical == boot->hw_address &&
		surface.width == boot->width &&
		surface.height == boot->height && surface.bpp == boot->bpp) {
		(void)rapi_format_init(&format, boot->bpp, surface.red_mask,
			surface.green_mask, surface.blue_mask, 0);
	}
	memset(compose, 0, size);
	if (g_compose != NULL) {
		kmem_free(g_compose);
	}
	g_compose = compose;
	g_hw_format = format;
	g_hw_base = mapped;
	g_hw_phys = boot->hw_address;
	g_hw_size = size;
	g_hw_pitch = boot->pitch;
	g_hw_width = boot->width;
	g_hw_height = boot->height;
	g_hw_bpp = boot->bpp;
	g_fb_xoffset = 0;
	g_fb_yoffset = 0;
	g_fb_blank = 0;
	g_cursor_valid = 0;
	g_primary_fb_id = DRM_ID_NONE;
	drm_crtc_set_mode_geometry(boot->width, boot->height, boot->pitch,
		boot->bpp, boot->hw_address);
	drivers_log("[FBDEV] hw fb mapped: %ux%u (%s)\n", boot->width,
		boot->height, pmap_pat_is_wc_available() ? "WC" : "UC");
	return (0);
}

static void
fbdev_stage_cursor(const drm_framebuffer_t *src, u32 src_y, u32 x, u32 y, u32 w,
	u32 h)
{
	u32 bpp_bytes, x2, y2, copy, ry;

	if (x >= g_hw_width || y >= g_hw_height || w == 0 || h == 0) {
		return;
	}
	if (w > g_hw_width - x)
		w = g_hw_width - x;
	if (h > g_hw_height - y)
		h = g_hw_height - y;
	bpp_bytes = (u32)(src->bpp / 8);
	x2 = x + w;
	y2 = y + h;
	copy = (x2 - x) * bpp_bytes;
	for (ry = y; ry < y2; ry++) {
		memcpy(g_compose + (u64)ry * g_hw_pitch + (u64)x * bpp_bytes,
			src->gem->data + (u64)(ry + src_y) * src->pitch +
				(u64)x * bpp_bytes,
			copy);
	}
}

static void
fbdev_publish_cursor(u32 x, u32 y, u32 w, u32 h)
{
	u32 row, bytes, bpp_bytes;

	if (x >= g_hw_width || y >= g_hw_height || w == 0 || h == 0) {
		return;
	}
	if (w > g_hw_width - x)
		w = g_hw_width - x;
	if (h > g_hw_height - y)
		h = g_hw_height - y;
	bpp_bytes = g_hw_bpp / 8;
	bytes = w * bpp_bytes;
	for (row = y; row < y + h; row++) {
		memcpy(g_hw_base + (u64)row * g_hw_pitch + (u64)x * bpp_bytes,
			g_compose + (u64)row * g_hw_pitch + (u64)x * bpp_bytes,
			bytes);
	}
}

/* Copy primary pixels once, leaving the current cursor for publication below. */
static void
fbdev_publish_primary(const drm_framebuffer_t *src, u32 src_y, u32 x, u32 y,
	u32 w, u32 h, const rapi_rect_t *cursor)
{
	const u8 *in;
	u8 *out;
	u32 row, x2, y2, left, right, bpp_bytes;

	if (x >= g_hw_width || y >= g_hw_height || w == 0 || h == 0) {
		return;
	}
	if (w > g_hw_width - x)
		w = g_hw_width - x;
	if (h > g_hw_height - y)
		h = g_hw_height - y;
	x2 = x + w;
	y2 = y + h;
	bpp_bytes = g_hw_bpp / 8;
	for (row = y; row < y2; row++) {
		in = src->gem->data + (u64)(row + src_y) * src->pitch;
		out = g_hw_base + (u64)row * g_hw_pitch;
		if (cursor == NULL || row < cursor->y ||
			row >= cursor->y + cursor->height ||
			x >= cursor->x + cursor->width || x2 <= cursor->x) {
			memcpy(out + (u64)x * bpp_bytes,
				in + (u64)x * bpp_bytes, (u64)w * bpp_bytes);
			continue;
		}
		left = cursor->x > x ? cursor->x : x;
		right = cursor->x + cursor->width;
		if (right > x2)
			right = x2;
		if (left > x) {
			memcpy(out + (u64)x * bpp_bytes,
				in + (u64)x * bpp_bytes,
				(u64)(left - x) * bpp_bytes);
		}
		if (right < x2) {
			memcpy(out + (u64)right * bpp_bytes,
				in + (u64)right * bpp_bytes,
				(u64)(x2 - right) * bpp_bytes);
		}
	}
}

/*
 * The screen-space rectangle a cursor image actually covers. A cursor may be
 * positioned so that it hangs over the left or top edge; the blend clips those
 * pixels away, and this returns the part that remains. Returns 0 when nothing
 * of the image is on screen.
 */
static int
fbdev_cursor_clip(s32 x, s32 y, u32 w, u32 h, u32 *ox, u32 *oy, u32 *ow,
	u32 *oh)
{
	s32 x2, y2;

	if (w == 0 || h == 0) {
		return (0);
	}
	x2 = x + (s32)w;
	y2 = y + (s32)h;
	if (x < 0) {
		x = 0;
	}
	if (y < 0) {
		y = 0;
	}
	if (x2 > (s32)g_hw_width) {
		x2 = (s32)g_hw_width;
	}
	if (y2 > (s32)g_hw_height) {
		y2 = (s32)g_hw_height;
	}
	if (x2 <= x || y2 <= y) {
		return (0);
	}
	*ox = (u32)x;
	*oy = (u32)y;
	*ow = (u32)(x2 - x);
	*oh = (u32)(y2 - y);
	return (1);
}

static int
fbdev_blend_cursor(const drm_framebuffer_t *cursor, s32 x, s32 y,
	rapi_rect_t *dirty)
{
	rapi_surface_t source, destination;
	rapi_canvas_t canvas;
	rapi_damage_t damage;
	rapi_format_t format;
	rapi_box_t box;

	if (cursor == NULL || cursor->gem == NULL || cursor->bpp != 32) {
		return (-1);
	}
	(void)rapi_format_default(&format, 32, 1);
	if (rapi_surface_init(&source, cursor->gem->data, cursor->gem->size,
		    cursor->width, cursor->height, cursor->pitch,
		    &format) != RAPI_OK ||
		rapi_surface_init(&destination, g_compose, g_hw_size,
			g_hw_width, g_hw_height, g_hw_pitch,
			&g_hw_format) != RAPI_OK) {
		return (-1);
	}
	rapi_damage_reset(&damage);
	(void)rapi_canvas_init(&canvas, &destination, &damage);
	box.x = 0;
	box.y = 0;
	box.width = source.width;
	box.height = source.height;
	if (rapi_draw_blit(&canvas, &source, box, x, y, 255, 1) != RAPI_OK) {
		return (-1);
	}
	memset(dirty, 0, sizeof(*dirty));
	if (damage.valid) {
		dirty->x = (u32)damage.bounds.x;
		dirty->y = (u32)damage.bounds.y;
		dirty->width = damage.bounds.width;
		dirty->height = damage.bounds.height;
	}
	return (0);
}

static int
fbdev_atomic_commit(const drm_kms_state_t *state)
{
	rapi_rect_t cursor_dirty;
	drm_framebuffer_t *src;
	drm_framebuffer_t *cursor;
	const rapi_rect_t *cursor_rect;
	drm_id_t fb_id;
	drm_id_t cursor_id;
	u32 dx, dy, dw, dh, cw, ch, rcx, rcy, rcw, rch;
	s32 ccx, ccy;
	u32 src_y;
	int full_update, full_dirty, cursor_rect_valid;

	if (!state || !g_hw_base || !evr_boot_is_visible()) {
		return (-1);
	}
	/* Use the primary plane for scanout. */
	fb_id = (drm_id_t)state->plane_props[0][DRM_PROP_PLANE_FB_ID];
	if (fb_id == DRM_ID_NONE) {
		memset(g_hw_base, 0, g_hw_size);
		g_primary_fb_id = DRM_ID_NONE;
		g_cursor_valid = 0;
		pmap_wc_fence();
		return (0);
	}
	src = drm_framebuffer_get(fb_id);
	if (!src || !src->gem || !src->gem->data) {
		return (-1);
	}
	if (src->width != g_hw_width || src->height != g_hw_height ||
		src->bpp != g_hw_bpp) {
		return (-1);
	}
	src_y = (u32)state->plane_props[0][DRM_PROP_PLANE_SRC_Y];
	if ((u64)src->width * (src->bpp / 8) > src->pitch ||
		((u64)src_y + src->height) * src->pitch > src->gem->size) {
		return (-1);
	}

	dx = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_X];
	dy = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_Y];
	dw = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_W];
	dh = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_H];
	cursor = NULL;
	cursor_id = DRM_ID_NONE;
	ccx = ccy = 0;
	cw = ch = 0;
	rcx = rcy = rcw = rch = 0;
	cursor_rect_valid = 0;
	if (state->plane_count > 1) {
		cursor_id =
			(drm_id_t)state->plane_props[1][DRM_PROP_PLANE_FB_ID];
		if (cursor_id != DRM_ID_NONE) {
			cursor = drm_framebuffer_get(cursor_id);
			ccx = (s32)state->plane_props[1][DRM_PROP_PLANE_CRTC_X];
			ccy = (s32)state->plane_props[1][DRM_PROP_PLANE_CRTC_Y];
			if (cursor) {
				cw = cursor->width;
				ch = cursor->height;
				cursor_rect_valid = fbdev_cursor_clip(ccx, ccy,
					cw, ch, &rcx, &rcy, &rcw, &rch);
			}
		}
	}

	full_update = (fb_id != g_primary_fb_id || src_y != g_primary_src_y);
	full_dirty =
		(dx == 0 && dy == 0 && dw >= g_hw_width && dh >= g_hw_height);

	cursor_rect = NULL;
	if (cursor_rect_valid) {
		fbdev_stage_cursor(src, src_y, rcx, rcy, rcw, rch);
		if (fbdev_blend_cursor(cursor, ccx, ccy, &cursor_dirty) != 0) {
			return (-1);
		}
		cursor_rect = &cursor_dirty;
	}
	/* Only cursor pixels need staging; the rest go directly to scanout. */
	if (full_update || full_dirty) {
		fbdev_publish_primary(src, src_y, 0, 0, g_hw_width, g_hw_height,
			cursor_rect);
	} else {
		fbdev_publish_primary(src, src_y, dx, dy, dw, dh, cursor_rect);
		if (g_cursor_valid) {
			fbdev_publish_primary(src, src_y, g_cursor_x,
				g_cursor_y, g_cursor_w, g_cursor_h,
				cursor_rect);
		}
	}
	if (cursor_rect_valid) {
		fbdev_publish_cursor(rcx, rcy, rcw, rch);
		g_cursor_valid = 1;
		g_cursor_x = rcx;
		g_cursor_y = rcy;
		g_cursor_w = rcw;
		g_cursor_h = rch;
	} else {
		g_cursor_valid = 0;
	}
	g_primary_fb_id = fb_id;
	g_primary_src_y = src_y;
	pmap_wc_fence();
	return (0);
}

/*
 * A firmware linear framebuffer has exactly one mode: the one the firmware
 * programmed.  Report it so the KMS mode list is well defined; there is no
 * set_mode, and the driver does not advertise DRM_DRIVER_F_MODESET, so a
 * request to change the mode is rejected by the core instead of silently
 * doing nothing.
 */
static int
fbdev_get_modes(drm_mode_t *modes, u32 max_modes, u32 *count)
{
	drm_mode_t mode;

	if (!modes || !count) {
		return (DRM_ERR_INVAL);
	}
	*count = 0;
	if (g_hw_width == 0 || g_hw_height == 0) {
		return (DRM_ERR_NODEV);
	}
	memset(&mode, 0, sizeof(mode));
	mode.width = g_hw_width;
	mode.height = g_hw_height;
	mode.flags = DRM_MODE_F_PREFERRED | DRM_MODE_F_CURRENT;
	if (max_modes == 0) {
		return (DRM_ERR_NOMEM);
	}
	modes[0] = mode;
	*count = 1;
	return (DRM_OK);
}

static int
fbdev_is_visible(void)
{
	return (fbdev_ready() && evr_boot_is_visible());
}

static const drm_driver_t g_fbdev_driver = {
	.name = "fbdev",
	.priority = 10,
	.flags = DRM_DRIVER_F_BOOT_FB,
	.probe = fbdev_probe,
	.init = fbdev_init,
	.atomic_commit = fbdev_atomic_commit,
	.get_modes = fbdev_get_modes,
	.set_mode = NULL,
	.is_visible = fbdev_is_visible,
	.shutdown = NULL,
};

const drm_driver_t *
drm_fbdev_driver_get(void)
{
	return (&g_fbdev_driver);
}

static void
fbdev_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "fbdev", 0) == NULL) {
		device_add_child(parent, "fbdev", 0);
	}
}

static int
fbdev_attach(device_t dev)
{
	int ret;

	(void)dev;
	ret = drm_register_driver(&g_fbdev_driver);
	if (ret != DRM_OK) {
		return (ret);
	}
	return (drm_register_boot_info_provider(drm_fbdev_get_boot_info));
}

static devclass_t fbdev_devclass = {
	.name = "fbdev",
	.maxunit = 1,
};

static driver_t fbdev_driver = {
	.name = "fbdev",
	.identify = fbdev_identify,
	.probe = NULL,
	.attach = fbdev_attach,
};

FIRMWARE_DRIVER_MODULE(fbdev, fbdev_driver, fbdev_devclass,
	NEWBUS_PASS_FIRMWARE, NEWBUS_ORDER_MIDDLE);

int
drm_fbdev_is_ready(void)
{
	return (fbdev_ready());
}

int
drm_fbdev_get_info(drm_fbdev_info_t *info)
{
	if (!info) {
		return (-1);
	}
	if (!fbdev_ready()) {
		return (-1);
	}
	info->hw_address = g_hw_phys;
	info->size = g_hw_size;
	info->pitch = g_hw_pitch;
	info->width = g_hw_width;
	info->height = g_hw_height;
	info->xoffset = g_fb_xoffset;
	info->yoffset = g_fb_yoffset;
	info->blank = g_fb_blank;
	info->bpp = g_hw_bpp;
	return (0);
}

int
drm_fbdev_vnode_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	u64 n;
	int rc;

	(void)vn;
	rc = fbdev_require_privilege();
	if (rc != 0) {
		return (rc);
	}
	rc = fbdev_clip_io(offset, count, &n);
	if (rc != 0 || n == 0) {
		return (rc);
	}
	memcpy(buf, g_hw_base + offset, n);
	return (int)n;
}

int
drm_fbdev_vnode_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	u64 n;
	int rc;

	(void)vn;
	if (count == 0) {
		return (0);
	}
	if (!buf) {
		return (-POSIX_EFAULT);
	}
	rc = fbdev_require_privilege();
	if (rc != 0) {
		return (rc);
	}
	if (drm_auth_kernel_is_held()) {
		return (-POSIX_EBUSY);
	}
	rc = fbdev_clip_io(offset, count, &n);
	if (rc != 0 || n == 0) {
		return (rc);
	}
	memcpy(g_hw_base + offset, buf, n);
	pmap_wc_fence();
	return (int)n;
}

int
drm_fbdev_vnode_ioctl(vnode_t *vn, u64 cmd, void *arg)
{
	fb_var_screeninfo_t var;
	fb_fix_screeninfo_t fix;
	fb_vblank_t vblank;
	fb_con2fbmap_t conmap;
	int rc;

	(void)vn;
	rc = fbdev_require_privilege();
	if (rc != 0) {
		return (rc);
	}
	if (!fbdev_ready()) {
		return (-POSIX_ENODEV);
	}

	switch (cmd) {
	case DRM_FBIOGET_FSCREENINFO:
		if (!arg || !is_user_address(arg, sizeof(fix))) {
			return (-POSIX_EFAULT);
		}
		fbdev_fill_fix(&fix);
		if (copyout(&fix, arg, sizeof(fix)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);
	case DRM_FBIOGET_VSCREENINFO:
		if (!arg || !is_user_address(arg, sizeof(var))) {
			return (-POSIX_EFAULT);
		}
		fbdev_fill_var(&var);
		if (copyout(&var, arg, sizeof(var)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);
	case DRM_FBIOPUT_VSCREENINFO:
		if (!arg || !is_user_address(arg, sizeof(var))) {
			return (-POSIX_EFAULT);
		}
		if (copyin(arg, &var, sizeof(var)) != 0) {
			return (-POSIX_EFAULT);
		}
		rc = fbdev_check_var(&var);
		if (rc != 0) {
			return (rc);
		}
		if ((var.activate & DRM_FB_ACTIVATE_MASK) !=
			DRM_FB_ACTIVATE_TEST) {
			g_fb_xoffset = var.xoffset;
			g_fb_yoffset = var.yoffset;
		}
		fbdev_fill_var(&var);
		if (copyout(&var, arg, sizeof(var)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);
	case DRM_FBIOPAN_DISPLAY:
		if (!arg || !is_user_address(arg, sizeof(var))) {
			return (-POSIX_EFAULT);
		}
		if (copyin(arg, &var, sizeof(var)) != 0) {
			return (-POSIX_EFAULT);
		}
		if (var.xoffset != 0 || var.yoffset != 0) {
			return (-POSIX_EINVAL);
		}
		g_fb_xoffset = 0;
		g_fb_yoffset = 0;
		fbdev_fill_var(&var);
		if (copyout(&var, arg, sizeof(var)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);
	case DRM_FBIOGETCMAP:
		return (fbdev_get_cmap(arg));
	case DRM_FBIOPUTCMAP:
		return (fbdev_put_cmap(arg));
	case DRM_FBIOBLANK:
		if ((u64)arg > 4) {
			return (-POSIX_EINVAL);
		}
		g_fb_blank = (u32)(u64)arg;
		return (0);
	case DRM_FBIOGET_CON2FBMAP:
		if (!arg || !is_user_address(arg, sizeof(conmap))) {
			return (-POSIX_EFAULT);
		}
		if (copyin(arg, &conmap, sizeof(conmap)) != 0) {
			return (-POSIX_EFAULT);
		}
		conmap.framebuffer = 0;
		if (copyout(&conmap, arg, sizeof(conmap)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);
	case DRM_FBIOPUT_CON2FBMAP:
		if (!arg || !is_user_address(arg, sizeof(conmap))) {
			return (-POSIX_EFAULT);
		}
		if (copyin(arg, &conmap, sizeof(conmap)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (conmap.framebuffer == 0) ? 0 : -POSIX_EINVAL;
	case DRM_FBIOGET_VBLANK:
		if (!arg || !is_user_address(arg, sizeof(vblank))) {
			return (-POSIX_EFAULT);
		}
		memset(&vblank, 0, sizeof(vblank));
		if (copyout(&vblank, arg, sizeof(vblank)) != 0) {
			return (-POSIX_EFAULT);
		}
		return (0);
	case DRM_FBIO_WAITFORVSYNC:
		if (arg && !is_user_address(arg, sizeof(u32))) {
			return (-POSIX_EFAULT);
		}
		return (-POSIX_EOPNOTSUPP);
	default:
		return (-POSIX_ENOTTY);
	}
}

int
drm_fbdev_vnode_stat(vnode_t *vn, posix_stat_t *st)
{
	(void)vn;
	if (!st) {
		return (-1);
	}
	if (!fbdev_ready()) {
		return (-POSIX_ENODEV);
	}
	memset(st, 0, sizeof(*st));
	st->st_mode = POSIX_S_IFCHR | 0600;
	st->st_rdev = 29UL << 8;
	st->st_size = (s64)g_hw_size;
	st->st_blksize = PAGE_SIZE;
	st->st_blocks = (s64)((g_hw_size + PAGE_SIZE - 1) / PAGE_SIZE);
	st->st_nlink = 1;
	st->st_uid = 0;
	st->st_gid = 0;
	return (0);
}

static void
fbdev_devfs_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "fbdev_devfs", 0) == NULL) {
		device_add_child(parent, "fbdev_devfs", 0);
	}
}

static int
fbdev_devfs_probe(device_t dev)
{
	(void)dev;
	return (drm_fbdev_is_ready() ? 0 : -1);
}

static int
fbdev_devfs_attach(device_t dev)
{
	(void)dev;
	return (devfs_register("fb0", DEVFS_DEV_FB0, drm_fbdev_vnode_read,
		drm_fbdev_vnode_write, drm_fbdev_vnode_ioctl,
		drm_fbdev_vnode_stat, NULL, NULL));
}

static devclass_t fbdev_devfs_devclass = {
	.name = "fbdev",
	.maxunit = 1,
};

static driver_t fbdev_devfs_driver = {
	.name = "fbdev_devfs",
	.identify = fbdev_devfs_identify,
	.probe = fbdev_devfs_probe,
	.attach = fbdev_devfs_attach,
};

PSEUDO_DRIVER_MODULE(fbdev_devfs, fbdev_devfs_driver, fbdev_devfs_devclass,
	NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_LAST);
