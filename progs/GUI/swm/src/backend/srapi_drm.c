/*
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

#include "backend.h"

#include <native.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

/*
 * The cursor plane's own framebuffer.  It is created on the first image and
 * rebuilt only when the image's size changes, because a commit of the cursor
 * plane blends the framebuffer's full extent: keeping it the size of the
 * pointer keeps a mouse move down to a few kilobytes of scanout traffic.
 */
struct swm_output {
	srapi_instance_t		*instance;
	srapi_device_t		*device;
	srapi_cmd_buffer_t	*commands;
	srapi_image_t		*backbuffer;
	struct srapi_device_info info;
	uint32_t		primary_plane;
	uint32_t		cursor_plane;
	uint32_t		cursor_crtc;
	uint32_t		cursor_gem;
	uint32_t		cursor_fb;
	uint32_t		*cursor_pixels;
	size_t			cursor_bytes;
	uint32_t		cursor_w;
	uint32_t		cursor_h;
	int32_t			cursor_hot_x;
	int32_t			cursor_hot_y;
	int32_t			cursor_x;
	int32_t			cursor_y;
	int			cursor_on;
	int			cursor_dirty;
	uint64_t		cursor_commits;
};

int
swm_output_create_default(swm_output_t **out)
{
	struct srapi_instance_desc instance_desc;
	struct srapi_device_desc device_desc;
	swm_output_t *output;
	int ret;

	if (out == NULL) {
		return (SRAPI_ERR_INVALID);
	}
	*out = NULL;
	output = calloc(1, sizeof(*output));
	if (output == NULL) {
		return (SRAPI_ERR_NO_MEMORY);
	}
	instance_desc.flags = 0;
	ret = srapiCreateInstance(&instance_desc, &output->instance);
	if (ret != SRAPI_OK) {
		free(output);
		return (ret);
	}
	device_desc.flags = 0;
	ret = srapiCreateDevice(output->instance, &device_desc,
	    &output->device);
	if (ret != SRAPI_OK) {
		srapiDestroyInstance(output->instance);
		free(output);
		return (ret);
	}
	ret = srapiDeviceInfo(output->device, &output->info);
	if (ret != SRAPI_OK) {
		swm_output_destroy(output);
		return (ret);
	}
	output->backbuffer = srapiDeviceBackbuffer(output->device);
	if (output->backbuffer == NULL) {
		swm_output_destroy(output);
		return (SRAPI_ERR_NO_DEVICE);
	}
	/*
	 * The cursor plane is optional: a display without one leaves every
	 * cursor_* field zero and swm_output_cursor_available() says so, and
	 * the compositor keeps its software pointer.
	 */
	{
		struct api_drm_info	drm_info;
		struct api_drm_objects	drm_objects;

		memset(&drm_info, 0, sizeof(drm_info));
		memset(&drm_objects, 0, sizeof(drm_objects));
		if (drmInfo(&drm_info) == 0 && drm_info.available &&
		    drmGetObjects(&drm_objects) == 0 &&
		    drm_objects.cursor_plane_id != 0 &&
		    drm_objects.primary_plane_id != 0 &&
		    drm_objects.crtc_id != 0) {
			output->primary_plane = drm_objects.primary_plane_id;
			output->cursor_plane = drm_objects.cursor_plane_id;
			output->cursor_crtc = drm_objects.crtc_id;
		}
	}
	ret = srapiCreateCommandBuffer(output->device, &output->commands);
	if (ret != SRAPI_OK) {
		swm_output_destroy(output);
		return (ret);
	}
	*out = output;
	return (SRAPI_OK);
}

static void
swm_output_cursor_release(swm_output_t *output)
{
	if (output->cursor_fb != 0 &&
	    swm_output_cursor_move(output, 0, 0, 0) != SRAPI_OK) {
		return;
	}
	if (output->cursor_fb != 0) {
		(void)drmFbDestroy(output->cursor_fb);
		output->cursor_fb = 0;
	}
	if (output->cursor_pixels != NULL) {
		(void)memUnmap(output->cursor_pixels, output->cursor_bytes);
	}
	if (output->cursor_gem != 0) {
		(void)drmGemClose(output->cursor_gem);
		output->cursor_gem = 0;
	}
	output->cursor_pixels = NULL;
	output->cursor_bytes = 0;
	output->cursor_w = 0;
	output->cursor_h = 0;
	output->cursor_on = 0;
	output->cursor_hot_x = 0;
	output->cursor_hot_y = 0;
}

void
swm_output_destroy(swm_output_t *output)
{
	if (output == NULL) {
		return;
	}
	swm_output_cursor_release(output);
	if (output->commands != NULL) {
		srapiDestroyCommandBuffer(output->commands);
	}
	if (output->device != NULL) {
		srapiDestroyDevice(output->device);
	}
	if (output->instance != NULL) {
		srapiDestroyInstance(output->instance);
	}
	free(output);
}

uint32_t
swm_output_width(const swm_output_t *output)
{
	return (output != NULL ? output->info.width : 0);
}

uint32_t
swm_output_height(const swm_output_t *output)
{
	return (output != NULL ? output->info.height : 0);
}

srapi_device_t *
swm_output_device(swm_output_t *output)
{
	return (output != NULL ? output->device : NULL);
}

srapi_image_t *
swm_output_backbuffer(swm_output_t *output)
{
	return (output != NULL ? output->backbuffer : NULL);
}

int
swm_output_cursor_available(const swm_output_t *output)
{
	return (output != NULL && output->cursor_plane != 0);
}

uint64_t
swm_output_cursor_commits(const swm_output_t *output)
{
	return (output != NULL ? output->cursor_commits : 0);
}

/*
 * Uploads the pointer image, rebuilding the plane's framebuffer when the size
 * changes.  Pixels are straight ARGB: transparent where nothing is drawn, so
 * the blend the kernel performs leaves the desktop underneath untouched.
 */
int
swm_output_cursor_image(swm_output_t *output, const uint32_t *pixels,
    uint32_t width, uint32_t height, int32_t hot_x, int32_t hot_y)
{
	uint32_t	row;

	if (output == NULL || output->cursor_plane == 0) {
		return (SRAPI_ERR_INVALID);
	}
	if (pixels == NULL || width == 0 || height == 0 || width > 256 ||
	    height > 256) {
		return (SRAPI_ERR_INVALID);
	}
	if (output->cursor_fb == 0 || output->cursor_w != width ||
	    output->cursor_h != height) {
		uint32_t	gem, fb;
		void		*mapped;
		size_t		bytes;

		swm_output_cursor_release(output);
		if (output->cursor_fb != 0) {
			return (errno == EBUSY ? SRAPI_ERR_BUSY :
			    SRAPI_ERR_DRIVER);
		}
		bytes = (size_t)width * height * 4u;
		gem = 0;
		if (drmGemCreate(bytes, &gem) != 0 || gem == 0) {
			return (SRAPI_ERR_DRIVER);
		}
		fb = 0;
		if (drmFbCreate(gem, width, height, width * 4u, 32, &fb) != 0 ||
		    fb == 0) {
			(void)drmGemClose(gem);
			return (SRAPI_ERR_DRIVER);
		}
		mapped = drmGemMmap(gem, bytes, API_MAP_READ | API_MAP_WRITE);
		if (mapped == NULL) {
			(void)drmFbDestroy(fb);
			(void)drmGemClose(gem);
			return (SRAPI_ERR_DRIVER);
		}
		output->cursor_gem = gem;
		output->cursor_fb = fb;
		output->cursor_pixels = (uint32_t *)mapped;
		output->cursor_bytes = bytes;
		output->cursor_w = width;
		output->cursor_h = height;
	}
	for (row = 0; row < height; row++) {
		memcpy(output->cursor_pixels + (size_t)row * width,
		    pixels + (size_t)row * width, (size_t)width * 4u);
	}
	output->cursor_hot_x = hot_x;
	output->cursor_hot_y = hot_y;
	output->cursor_dirty = 1;
	return (SRAPI_OK);
}

/*
 * Commits the cursor plane alone: position and visibility, and nothing on the
 * primary plane.  The primary's dirty rectangle is explicitly cleared so that
 * a cursor commit never drags the whole desktop through a blit; the kernel
 * then restores the pixels under the old pointer position from the primary
 * surface and blends the pointer at the new one, which is two small rectangles
 * instead of a frame.
 */
int
swm_output_cursor_move(swm_output_t *output, int32_t x, int32_t y,
    int visible)
{
	struct api_drm_atomic_req	reqs[15];
	uint32_t			fb, count;

	if (output == NULL || output->cursor_plane == 0) {
		return (SRAPI_ERR_INVALID);
	}
	fb = visible && output->cursor_fb != 0 ? output->cursor_fb : 0;
	output->cursor_x = x;
	output->cursor_y = y;
	memset(reqs, 0, sizeof(reqs));
	count = 0;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_CRTC_ID;
	reqs[count].value = fb != 0 ? output->cursor_crtc : 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_FB_ID;
	reqs[count].value = fb;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_CRTC_X;
	reqs[count].value = (uint64_t)(int64_t)x;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_CRTC_Y;
	reqs[count].value = (uint64_t)(int64_t)y;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_CRTC_W;
	reqs[count].value = fb != 0 ? output->cursor_w : 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_CRTC_H;
	reqs[count].value = fb != 0 ? output->cursor_h : 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_SRC_X;
	reqs[count].value = 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_SRC_Y;
	reqs[count].value = 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_SRC_W;
	reqs[count].value = fb != 0 ? output->cursor_w : 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_SRC_H;
	reqs[count].value = fb != 0 ? output->cursor_h : 0;
	count++;
	reqs[count].obj_id = output->cursor_plane;
	reqs[count].prop_id = DRM_PROP_PLANE_DIRTY_W;
	reqs[count].value = output->cursor_dirty ? output->cursor_w : 0;
	count++;
	{
		const uint32_t	props[4] = {
			DRM_PROP_PLANE_DIRTY_X, DRM_PROP_PLANE_DIRTY_Y,
			DRM_PROP_PLANE_DIRTY_W, DRM_PROP_PLANE_DIRTY_H
		};
		uint32_t	i;

		for (i = 0; i < 4; i++) {
			reqs[count].obj_id = output->primary_plane;
			reqs[count].prop_id = props[i];
			reqs[count].value = 0;
			count++;
		}
	}
	if (drmAtomicCommit(reqs, count, 0) != 0) {
		return (errno == EBUSY ? SRAPI_ERR_BUSY : SRAPI_ERR_DRIVER);
	}
	output->cursor_on = fb != 0;
	output->cursor_dirty = 0;
	output->cursor_commits++;
	return (SRAPI_OK);
}

int
swm_output_present(swm_output_t *output, const struct srapi_region *region)
{
	int ret;

	if (output == NULL || output->commands == NULL ||
	    output->backbuffer == NULL) {
		return (SRAPI_ERR_INVALID);
	}

	ret = srapiImageDamage(output->backbuffer, region);
	if (ret == SRAPI_OK) {
		ret = srapiCmdReset(output->commands);
	}
	if (ret == SRAPI_OK) {
		ret = srapiCmdBegin(output->commands);
	}
	if (ret == SRAPI_OK) {
		ret = srapiCmdPresent(output->commands);
	}
	if (ret == SRAPI_OK) {
		ret = srapiCmdEnd(output->commands);
	}
	if (ret == SRAPI_OK) {
		ret = srapiSubmit(output->commands);
	}
	return (ret);
}
