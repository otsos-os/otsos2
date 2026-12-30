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

#include <kernel/api/api.h>
#include <kernel/sysctl/sysctl.h>
#include <kernel/api/errno.h>
#include <kernel/drivers/video/drm/auth.h>
#include <kernel/drivers/video/drm/drm.h>
#include <kernel/drivers/video/drm/gem.h>
#include <kernel/drivers/video/drm/kms/atomic.h>
#include <kernel/drivers/video/drm/kms/connector.h>
#include <kernel/drivers/video/drm/kms/crtc.h>
#include <kernel/drivers/video/drm/kms/framebuffer.h>
#include <kernel/drivers/video/drm/kms/plane.h>
#include <kernel/drivers/video/drm/rapi/rapi.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>

static int
drm_api_result(int result)
{
	switch (result) {
	case DRM_OK:
		return (0);
	case DRM_ERR_NOMEM:
		return (-API_ERR_NOMEM);
	case DRM_ERR_NOENT:
		return (-API_ERR_NOT_FOUND);
	case DRM_ERR_BUSY:
		return (-API_ERR_BUSY);
	case DRM_ERR_PERM:
		return (-API_ERR_PERM);
	case DRM_ERR_NODEV:
		return (-API_ERR_NODEV);
	default:
		return (-API_ERR_INVAL);
	}
}

static int
drm_user_range(void *pointer, u64 length, int write)
{
	return (pointer != NULL && is_user_address(pointer, length) &&
		user_range_fault_in(pointer, length, write));
}

static u64
drm_argument_size(u64 operation)
{
	switch (operation) {
	case DRM_OP_CAPTURE:
		return (sizeof(struct api_drm_capture));
	case DRM_OP_GEM_CREATE:
		return (sizeof(struct api_drm_gem_create));
	case DRM_OP_GEM_MAP:
		return (sizeof(struct api_drm_gem_map));
	case DRM_OP_FB_CREATE:
		return (sizeof(struct api_drm_fb_create));
	case DRM_OP_GET_OBJECTS:
		return (sizeof(struct api_drm_objects));
	case DRM_OP_ATOMIC_COMMIT:
		return (sizeof(struct api_drm_atomic_commit));
	case DRM_OP_RAPI_CLEAR:
	case DRM_OP_RAPI_FILL_RECT:
		return (sizeof(struct api_drm_rapi_rect));
	case DRM_OP_RAPI_PUT_PIXEL:
		return (sizeof(struct api_drm_rapi_pixel));
	case DRM_OP_RAPI_GLYPH:
		return (sizeof(struct api_drm_rapi_glyph));
	case DRM_OP_RAPI_SCROLL:
		return (sizeof(struct api_drm_rapi_scroll));
	case DRM_OP_RAPI_BLIT:
		return (sizeof(struct api_drm_rapi_blit));
	case DRM_OP_DRIVER_SWITCH:
		return (sizeof(struct api_drm_driver_switch));
	case DRM_OP_DRIVER_LIST:
		return (sizeof(struct api_drm_driver_list));
	case DRM_OP_GET_MODES:
		return (sizeof(struct api_drm_modes));
	case DRM_OP_SET_MODE:
		return (sizeof(struct api_drm_set_mode));
	default:
		return (0);
	}
}

static int
drm_argument_write(u64 operation)
{
	return (operation == DRM_OP_GEM_CREATE ||
		operation == DRM_OP_GEM_MAP || operation == DRM_OP_FB_CREATE ||
		operation == DRM_OP_GET_OBJECTS ||
		operation == DRM_OP_DRIVER_LIST ||
		operation == DRM_OP_GET_MODES);
}

static int
drm_op_capture(const struct api_drm_capture *input)
{
	struct api_drm_capture arg;
	drm_framebuffer_t *fb;
	drm_gem_buffer_t *gem;
	drm_plane_t *plane;
	u64 first, row, pitch, size;
	u32 y;
	int result;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	plane = drm_plane_get_primary();
	if (plane == NULL || plane->fb == NULL || plane->crtc == NULL) {
		return (-API_ERR_NODEV);
	}
	fb = plane->fb;
	if (arg.generation != drm_mode_generation() ||
	    arg.width != fb->width || arg.height != fb->height ||
	    arg.bpp != fb->bpp) {
		return (-API_ERR_BUSY);
	}
	first = plane->props[DRM_PROP_PLANE_SRC_Y];
	if (drm_framebuffer_check_region(fb, 0, first, arg.width,
	    arg.height) != DRM_OK) {
		return (-API_ERR_INVAL);
	}
	row = (u64)arg.width * (arg.bpp / 8);
	size = row * arg.height;
	pitch = fb->pitch;
	gem = fb->gem;
	if (!is_user_address(arg.pixels, size)) {
		return (-API_ERR_BAD_ADDR);
	}
	/* A page fault during copyout can outlive the plane binding. */
	if (drm_gem_ref(gem) != DRM_OK) {
		return (-API_ERR_BUSY);
	}
	result = 0;
	for (y = 0; y < arg.height; y++) {
		if (copyout(gem->data + (first + y) * pitch,
		    (u8 *)arg.pixels + y * row, row) != 0) {
			result = -API_ERR_BAD_ADDR;
			break;
		}
	}
	drm_gem_unref(gem);
	return (result);
}

static int
display_sample(void *data)
{
	struct api_drm_info info;
	const char *name;
	u32 i;

	memset(&info, 0, sizeof(info));
	info.available = drm_is_ready();
	if (info.available) {
		info.width = drm_crtc_get_width();
		info.height = drm_crtc_get_height();
		info.pitch = drm_crtc_get_pitch();
		info.bpp = drm_crtc_get_bpp();
		info.generation = drm_mode_generation();
		info.capabilities =
			drm_mode_capable() ? API_DRM_CAP_MODESET : 0;
		name = drm_driver_get_selected_name();
		if (name != NULL) {
			for (i = 0; i < sizeof(info.driver_name) - 1 && name[i];
				i++) {
				info.driver_name[i] = name[i];
			}
		}
	}
	memcpy(data, &info, sizeof(info));
	return (0);
}

static const struct ctl_field display_fields[] = {
	CTL_FIELD(api_drm_info, available,
	    "hw.display.available", SYSCTL_U32, 0,
	    "Display ready"),
	CTL_FIELD(api_drm_info, width,
	    "hw.display.width", SYSCTL_U32, 0,
	    "Active width in pixels"),
	CTL_FIELD(api_drm_info, height,
	    "hw.display.height", SYSCTL_U32, 0,
	    "Active height in pixels"),
	CTL_FIELD(api_drm_info, pitch,
	    "hw.display.pitch", SYSCTL_U32, 0,
	    "Bytes per scanline"),
	CTL_FIELD(api_drm_info, bpp,
	    "hw.display.bpp", SYSCTL_U32, 0,
	    "Bits per pixel"),
	CTL_FIELD(api_drm_info, generation,
	    "hw.display.generation", SYSCTL_U32, 0,
	    "Mode generation"),
	CTL_FIELD(api_drm_info, capabilities,
	    "hw.display.capabilities", SYSCTL_U32, 0,
	    "Mode setting capabilities"),
	CTL_FIELD(api_drm_info, driver_name,
	    "hw.display.driver", SYSCTL_STRING, 0,
	    "Selected display driver"),
};
CTL_SOURCE(display_source, api_drm_info, display_fields,
    display_sample, NULL);

static int
drm_op_gem_create(struct api_drm_gem_create *out)
{
	struct api_drm_gem_create arg;
	drm_handle_t handle;

	if (copyin(out, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	handle = drm_gem_create(arg.size);
	if (handle == 0) {
		return (-API_ERR_NOMEM);
	}
	arg.handle = handle;
	if (copyout(&arg, out, sizeof(arg)) != 0) {
		(void)drm_gem_close(handle);
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
drm_op_gem_map(struct api_drm_gem_map *out)
{
	struct api_drm_gem_map arg;
	void *address;

	if (copyin(out, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	address = drm_gem_vaddr(arg.handle);
	if (address == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	arg.vaddr = (u64)address;
	arg.size = drm_gem_size(arg.handle);
	if (copyout(&arg, out, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
drm_op_fb_create(struct api_drm_fb_create *out)
{
	struct api_drm_fb_create arg;
	drm_id_t id;

	if (copyin(out, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	id = drm_framebuffer_create(arg.gem_handle, arg.width, arg.height,
		arg.pitch, arg.bpp);
	if (id == DRM_ID_NONE) {
		return (-API_ERR_INVAL);
	}
	arg.fb_id = id;
	if (copyout(&arg, out, sizeof(arg)) != 0) {
		(void)drm_framebuffer_destroy(id);
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
drm_op_get_objects(struct api_drm_objects *out)
{
	struct api_drm_objects objects;
	drm_plane_t *primary, *cursor;
	drm_crtc_t *crtc;
	drm_connector_t *connector;

	primary = drm_plane_get_primary();
	cursor = drm_plane_get_cursor();
	crtc = drm_crtc_get_primary();
	connector = drm_connector_get_primary();
	memset(&objects, 0, sizeof(objects));
	objects.primary_plane_id = primary != NULL ? primary->id : 0;
	objects.cursor_plane_id = cursor != NULL ? cursor->id : 0;
	objects.crtc_id = crtc != NULL ? crtc->id : 0;
	objects.connector_id = connector != NULL ? connector->id : 0;
	if (copyout(&objects, out, sizeof(objects)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
drm_op_atomic_commit(struct api_drm_atomic_commit *input)
{
	struct api_drm_atomic_commit arg;
	drm_atomic_req_t *requests;
	struct api_drm_atomic_req request;
	u64 bytes;
	u32 i;
	int rc;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	bytes = (u64)arg.count * sizeof(*arg.reqs);
	if (arg.count == 0 || !drm_user_range(arg.reqs, bytes, 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	requests = kmem_alloc((u64)arg.count * sizeof(*requests));
	if (requests == NULL) {
		return (-API_ERR_NOMEM);
	}
	for (i = 0; i < arg.count; i++) {
		if (copyin(&arg.reqs[i], &request, sizeof(request)) != 0) {
			kmem_free(requests);
			return (-API_ERR_BAD_ADDR);
		}
		requests[i].obj_id = request.obj_id;
		requests[i].prop_id = request.prop_id;
		requests[i].value = request.value;
	}
	rc = drm_atomic_commit(requests, arg.count, arg.flags);
	kmem_free(requests);
	return (drm_api_result(rc));
}

static int
drm_op_rapi_rect(struct api_drm_rapi_rect *input, int clear)
{
	struct api_drm_rapi_rect arg;
	rapi_rect_t rect;
	drm_gem_buffer_t *buffer;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	buffer = drm_gem_lookup(arg.handle);
	if (buffer == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	if (clear) {
		return (drm_api_result(
			rapi_clear(buffer, arg.pitch, arg.bpp, arg.color)));
	}
	rect.x = arg.x;
	rect.y = arg.y;
	rect.width = arg.width;
	rect.height = arg.height;
	return (drm_api_result(
		rapi_fill_rect(buffer, arg.pitch, arg.bpp, rect, arg.color)));
}

static int
drm_op_rapi_pixel(struct api_drm_rapi_pixel *input)
{
	struct api_drm_rapi_pixel arg;
	drm_gem_buffer_t *buffer;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	buffer = drm_gem_lookup(arg.handle);
	return (buffer == NULL
			? -API_ERR_NOT_FOUND
			: drm_api_result(rapi_put_pixel(buffer, arg.pitch,
				  arg.bpp, arg.x, arg.y, arg.color)));
}

static int
drm_op_rapi_glyph(struct api_drm_rapi_glyph *input)
{
	struct api_drm_rapi_glyph arg;
	drm_gem_buffer_t *buffer;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	buffer = drm_gem_lookup(arg.handle);
	return (buffer == NULL
			? -API_ERR_NOT_FOUND
			: drm_api_result(rapi_glyph(buffer, arg.pitch, arg.bpp,
				  arg.x, arg.y, arg.c, arg.fg, arg.bg)));
}

static int
drm_op_rapi_scroll(struct api_drm_rapi_scroll *input)
{
	struct api_drm_rapi_scroll arg;
	drm_gem_buffer_t *buffer;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	buffer = drm_gem_lookup(arg.handle);
	return (buffer == NULL
			? -API_ERR_NOT_FOUND
			: drm_api_result(rapi_scroll_up(buffer, arg.pitch,
				  arg.bpp, arg.lines, arg.bg)));
}

static int
drm_op_rapi_blit(struct api_drm_rapi_blit *input)
{
	struct api_drm_rapi_blit arg;
	rapi_rect_t rect;
	drm_gem_buffer_t *source, *destination;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	source = drm_gem_lookup(arg.src_handle);
	destination = drm_gem_lookup(arg.dst_handle);
	if (source == NULL || destination == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	rect.x = arg.sx;
	rect.y = arg.sy;
	rect.width = arg.sw;
	rect.height = arg.sh;
	return (drm_api_result(rapi_blit(source, arg.src_pitch, arg.bpp, rect,
		destination, arg.dst_pitch, arg.dx, arg.dy)));
}

static int
drm_op_get_modes(struct api_drm_modes *out)
{
	drm_mode_t list[DRM_KMS_MAX_MODES];
	struct api_drm_modes arg;
	struct api_drm_mode mode, *entry;
	u32 count, i, n;
	int rc;

	if (copyin(out, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (arg.max_entries == 0 || arg.entries == NULL) {
		return (-API_ERR_INVAL);
	}
	rc = drm_mode_get_list(list, DRM_KMS_MAX_MODES, &count);
	if (rc != DRM_OK) {
		return (drm_api_result(rc));
	}
	n = count < arg.max_entries ? count : arg.max_entries;
	if (n != 0 && !drm_user_range(arg.entries,
			      (u64)n * sizeof(*arg.entries), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	arg.count = n;
	arg.current = 0;
	arg.preferred = 0;
	for (i = 0; i < n; i++) {
		entry = &mode;
		entry->width = list[i].width;
		entry->height = list[i].height;
		entry->refresh = list[i].refresh;
		entry->flags = 0;
		if ((list[i].flags & DRM_MODE_F_CURRENT) != 0) {
			entry->flags |= API_DRM_MODE_CURRENT;
			arg.current = i;
		}
		if ((list[i].flags & DRM_MODE_F_PREFERRED) != 0) {
			entry->flags |= API_DRM_MODE_PREFERRED;
			arg.preferred = i;
		}
		if ((list[i].flags & DRM_MODE_F_EDID) != 0) {
			entry->flags |= API_DRM_MODE_EDID;
		}
		if (copyout(entry, &arg.entries[i], sizeof(*entry)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
	}
	arg.generation = drm_mode_generation();
	if (copyout(&arg, out, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
drm_op_set_mode(struct api_drm_set_mode *input)
{
	struct api_drm_set_mode	 arg;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (drm_api_result(drm_mode_set(arg.width, arg.height)));
}

static int
drm_op_driver_list(struct api_drm_driver_list *out)
{
	struct api_drm_driver_list arg;
	const drm_driver_t *driver;
	struct api_drm_driver_entry output, *entry;
	u32 count, i, j;

	if (copyin(out, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	count = drm_driver_available_count();
	if (count > arg.max_entries) {
		count = arg.max_entries;
	}
	if (count != 0 && !drm_user_range(arg.entries,
				  (u64)count * sizeof(*arg.entries), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	arg.count = 0;
	for (i = 0; i < count; i++) {
		driver = drm_driver_available_get(i);
		if (driver == NULL) {
			continue;
		}
		entry = &output;
		memset(entry, 0, sizeof(*entry));
		entry->id = i;
		entry->active = driver == drm_driver_get_selected();
		if (driver->name != NULL) {
			for (j = 0;
				j < sizeof(entry->name) - 1 && driver->name[j];
				j++) {
				entry->name[j] = driver->name[j];
			}
		}
		if (copyout(entry, &arg.entries[i], sizeof(*entry)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		arg.count++;
	}
	if (copyout(&arg, out, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

static int
drm_op_driver_switch(struct api_drm_driver_switch *input)
{
	const drm_driver_t *driver;
	struct api_drm_driver_switch arg;

	if (copyin(input, &arg, sizeof(arg)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	driver = drm_driver_available_get(arg.id);
	if (driver == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	if (driver == drm_driver_get_selected()) {
		return (0);
	}
	return (drm_api_result(drm_reinit(driver, NULL)));
}

int
api_drm_call(u64 operation, void *argument)
{
	process_t *process;
	u64 size;
	int privileged;

	if (!drm_is_ready()) {
		return (-API_ERR_NODEV);
	}
	process = process_current();
	privileged = proc_has_privilege(process);
	if ((operation == DRM_OP_GEM_MAP || operation == DRM_OP_DRIVER_SWITCH ||
		    operation == DRM_OP_SET_MODE ||
		    operation == DRM_OP_CAPTURE) &&
		!privileged) {
		return (-API_ERR_PERM);
	}
	if ((operation == DRM_OP_ATOMIC_COMMIT ||
		    operation == DRM_OP_DRIVER_SWITCH ||
		    operation == DRM_OP_SET_MODE) &&
		drm_auth_kernel_is_held()) {
		return (-API_ERR_BUSY);
	}
	if (operation == DRM_OP_GEM_CLOSE) {
		return (drm_api_result(drm_gem_close((u32)(u64)argument)));
	}
	if (operation == DRM_OP_FB_DESTROY) {
		return (drm_api_result(
			drm_framebuffer_destroy((u32)(u64)argument)));
	}
	size = drm_argument_size(operation);
	if (size == 0) {
		return (-API_ERR_INVAL);
	}
	if (!drm_user_range(argument, size, drm_argument_write(operation))) {
		return (-API_ERR_BAD_ADDR);
	}
	switch (operation) {
	case DRM_OP_CAPTURE:
		return (drm_op_capture(argument));
	case DRM_OP_GEM_CREATE:
		return (drm_op_gem_create(argument));
	case DRM_OP_GEM_MAP:
		return (drm_op_gem_map(argument));
	case DRM_OP_FB_CREATE:
		return (drm_op_fb_create(argument));
	case DRM_OP_GET_OBJECTS:
		return (drm_op_get_objects(argument));
	case DRM_OP_ATOMIC_COMMIT:
		return (drm_op_atomic_commit(argument));
	case DRM_OP_RAPI_CLEAR:
		return (drm_op_rapi_rect(argument, 1));
	case DRM_OP_RAPI_FILL_RECT:
		return (drm_op_rapi_rect(argument, 0));
	case DRM_OP_RAPI_PUT_PIXEL:
		return (drm_op_rapi_pixel(argument));
	case DRM_OP_RAPI_GLYPH:
		return (drm_op_rapi_glyph(argument));
	case DRM_OP_RAPI_SCROLL:
		return (drm_op_rapi_scroll(argument));
	case DRM_OP_RAPI_BLIT:
		return (drm_op_rapi_blit(argument));
	case DRM_OP_DRIVER_SWITCH:
		return (drm_op_driver_switch(argument));
	case DRM_OP_DRIVER_LIST:
		return (drm_op_driver_list(argument));
	case DRM_OP_GET_MODES:
		return (drm_op_get_modes(argument));
	case DRM_OP_SET_MODE:
		return (drm_op_set_mode(argument));
	default:
		return (-API_ERR_INVAL);
	}
}
