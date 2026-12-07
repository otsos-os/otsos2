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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <drm/drm.h>
#include <drm/gem.h>
#include <drm/object.h>
#include <drm/kms/framebuffer.h>
#include <drm/kms/plane.h>
#include <mlibc/mlibc.h>

static drm_framebuffer_t g_framebuffers[DRM_KMS_MAX_FRAMEBUFFERS];
static u32 g_framebuffer_count;

static u32
framebuffer_alloc_index(void)
{
	u32 i;

	for (i = 0; i < DRM_KMS_MAX_FRAMEBUFFERS; i++) {
		/* Retired objects remain resident until explicit kernel pins end. */
		if (g_framebuffers[i].refcount == 0) {
			return (i);
		}
	}
	return (DRM_KMS_MAX_FRAMEBUFFERS);
}

int
drm_framebuffer_check_region(const drm_framebuffer_t *fb, u64 x, u64 y,
    u64 width, u64 height)
{
	u64 available, bytes, column;

	if (fb == NULL || fb->gem == NULL || fb->gem->data == NULL ||
	    fb->pitch == 0 || width == 0 || height == 0 || x >= fb->width ||
	    width > fb->width - x ||
	    (fb->bpp != 16 && fb->bpp != 24 && fb->bpp != 32)) {
		return (DRM_ERR_RANGE);
	}
	column = x * (fb->bpp / 8);
	bytes = width * (fb->bpp / 8);
	if (column > fb->pitch || bytes > fb->pitch - column ||
	    y > fb->gem->size / fb->pitch) {
		return (DRM_ERR_RANGE);
	}
	available = fb->gem->size - y * fb->pitch;
	if (column > available || bytes > available - column ||
	    height - 1 > (available - column - bytes) / fb->pitch) {
		return (DRM_ERR_RANGE);
	}
	return (DRM_OK);
}

drm_id_t
drm_framebuffer_create(drm_handle_t gem, u32 width, u32 height, u32 pitch,
	u8 bpp)
{
	drm_gem_buffer_t *buffer;
	drm_framebuffer_t *framebuffer;
	drm_id_t id;
	u32 index;

	buffer = drm_gem_lookup_ref(gem);
	if (buffer == NULL || width == 0 || height == 0 ||
		width > 0x7FFFFFFFU || height > 0x7FFFFFFFU ||
		(bpp != 16 && bpp != 24 && bpp != 32) ||
		(u64)width * (bpp / 8) > pitch ||
		(u64)pitch * height > buffer->size) {
		drm_gem_unref(buffer);
		return (DRM_ID_NONE);
	}
	index = framebuffer_alloc_index();
	if (index >= DRM_KMS_MAX_FRAMEBUFFERS) {
		drm_gem_unref(buffer);
		return (DRM_ID_NONE);
	}
	framebuffer = &g_framebuffers[index];
	memset(framebuffer, 0, sizeof(*framebuffer));
	framebuffer->index = index;
	framebuffer->width = width;
	framebuffer->height = height;
	framebuffer->pitch = pitch;
	framebuffer->bpp = bpp;
	framebuffer->gem = buffer;
	framebuffer->refcount = 1;
	id = drm_object_register(DRM_OBJECT_FRAMEBUFFER, framebuffer, index);
	if (id == DRM_ID_NONE) {
		drm_gem_unref(buffer);
		memset(framebuffer, 0, sizeof(*framebuffer));
		return (DRM_ID_NONE);
	}
	framebuffer->id = id;
	if (index + 1 > g_framebuffer_count) {
		g_framebuffer_count = index + 1;
	}
	return (id);
}

drm_framebuffer_t *
drm_framebuffer_get(drm_id_t id)
{
	return (drm_object_get(id, DRM_OBJECT_FRAMEBUFFER));
}

drm_framebuffer_t *
drm_framebuffer_get_by_index(u32 index)
{
	return (index < DRM_KMS_MAX_FRAMEBUFFERS ? &g_framebuffers[index]
						 : NULL);
}

u32
drm_framebuffer_count(void)
{
	return (g_framebuffer_count);
}

drm_framebuffer_t *
drm_framebuffer_ref(drm_id_t id)
{
	drm_framebuffer_t *framebuffer;
	u32 expected;

	framebuffer = drm_framebuffer_get(id);
	if (framebuffer == NULL) {
		return (NULL);
	}
	expected = __atomic_load_n(&framebuffer->refcount, __ATOMIC_ACQUIRE);
	while (expected != 0 && expected != 0xFFFFFFFFU) {
		if (__atomic_compare_exchange_n(&framebuffer->refcount,
			    &expected, expected + 1, 0, __ATOMIC_ACQ_REL,
			    __ATOMIC_ACQUIRE)) {
			return (framebuffer);
		}
	}
	return (NULL);
}

void
drm_framebuffer_unref(drm_framebuffer_t *framebuffer)
{
	u32 expected;

	if (framebuffer == NULL) {
		return;
	}
	expected = __atomic_load_n(&framebuffer->refcount, __ATOMIC_ACQUIRE);
	while (expected != 0) {
		if (__atomic_compare_exchange_n(&framebuffer->refcount,
			    &expected, expected - 1, 0, __ATOMIC_ACQ_REL,
			    __ATOMIC_ACQUIRE)) {
			if (expected == 1) {
				drm_gem_unref(framebuffer->gem);
				memset(framebuffer, 0, sizeof(*framebuffer));
			}
			return;
		}
	}
}

int
drm_framebuffer_destroy(drm_id_t id)
{
	drm_framebuffer_t *framebuffer;

	framebuffer = drm_framebuffer_get(id);
	if (framebuffer == NULL) {
		return (DRM_ERR_NOENT);
	}
	if (drm_plane_find_by_fb(id) != NULL ||
		__atomic_load_n(&framebuffer->refcount, __ATOMIC_ACQUIRE) !=
			1) {
		return (DRM_ERR_BUSY);
	}
	(void)drm_object_unregister(id);
	framebuffer->id = DRM_ID_NONE;
	drm_framebuffer_unref(framebuffer);
	return (DRM_OK);
}

void
drm_framebuffer_reset_all(void)
{
	drm_framebuffer_t *framebuffer;
	u32 i;

	for (i = 0; i < DRM_KMS_MAX_FRAMEBUFFERS; i++) {
		framebuffer = &g_framebuffers[i];
		if (framebuffer->id != DRM_ID_NONE) {
			(void)drm_object_unregister(framebuffer->id);
			framebuffer->id = DRM_ID_NONE;
			/* Drop registry ownership, retaining outstanding kernel pins. */
			drm_framebuffer_unref(framebuffer);
		}
	}
	g_framebuffer_count = 0;
}
