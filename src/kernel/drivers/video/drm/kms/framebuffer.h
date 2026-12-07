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

#ifndef DRM_KMS_FRAMEBUFFER_H
#define DRM_KMS_FRAMEBUFFER_H

#include <drm/drm.h>

/* Validate a rectangle against both row stride and retained GEM backing. */
int
drm_framebuffer_check_region(const drm_framebuffer_t *fb, u64 x, u64 y,
    u64 width, u64 height);

/* Wrap a GEM buffer as a scanout framebuffer. Returns an id or DRM_ID_NONE. */
drm_id_t
drm_framebuffer_create(drm_handle_t gem, u32 width, u32 height, u32 pitch,
	u8 bpp);

/* Destroy a framebuffer. Fails if currently bound to a plane. */
int
drm_framebuffer_destroy(drm_id_t id);

/* Look up by id (internal). */
drm_framebuffer_t *
drm_framebuffer_get(drm_id_t id);
drm_framebuffer_t *
drm_framebuffer_get_by_index(u32 index);
u32
drm_framebuffer_count(void);
void
drm_framebuffer_reset_all(void);

/* A kernel pin prevents destruction; retired pins survive DRM reset. */
drm_framebuffer_t *
drm_framebuffer_ref(drm_id_t id);
void
drm_framebuffer_unref(drm_framebuffer_t *framebuffer);

#endif
