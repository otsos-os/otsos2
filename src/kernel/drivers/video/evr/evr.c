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

/* !DEFINES!

$define %type evr_boot_info_t as validated boot framebuffer geometry and masks
$define %type evr_state_t as persistent raw surfaces and nonwaiting writer lease
$define %type evr_surface_t as bounded raw pixel memory and physical geometry
$define %type evr_lease_t as nonwaiting display writer and backend snapshot
$define %type evr_backend_t as prepared allocation free emergency callbacks

$define %func mask_contiguous as function with args u32 mask
$define %func evr_geometry_validate as function with args const
	evr_surface_t *surface
$define %func evr_surface_validate as function with args const
	evr_surface_t *surface
$define %func evr_channel_mask as function with args u8 position, u8
	bits, u8 bpp
$define %func evr_find_framebuffer as function with args u64 physical
$define %func evr_boot_from_newbus as function with args evr_boot_info_t *info
$define %func evr_start as function with args const evr_boot_info_t *info
$define %func evr_identify as procedure with args driver_t *driver,
	device_t parent
$define %func evr_probe as function with args device_t dev
$define %func evr_attach as function with args device_t dev
$define %func evr_shutdown as procedure with args device_t dev
$define %func evr_is_ready as function with args void
$define %func evr_is_active as function with args void
$define %func evr_get_width as function with args void
$define %func evr_get_height as function with args void
$define %func evr_surface_info as function with args evr_surface_t *surface
$define %func evr_boot_is_visible as function with args void
$define %func evr_boot_visibility_lost as procedure with args void
$define %func evr_emergency_register as function with args const
	evr_backend_t *backend
$define %func evr_emergency_unregister as procedure with args const
	evr_backend_t *backend
$define %func evr_acquire as function with args evr_lease_t *lease, u32 flags
$define %func evr_present as function with args evr_lease_t *lease,
	const evr_damage_t *damage
$define %func evr_release as procedure with args evr_lease_t *lease
$define %func evr_handoff as procedure with args void

*/

/* !SPACE!

$space %internal mask_contiguous
$space %internal evr_geometry_validate
$space %export evr_surface_validate
$space %internal evr_channel_mask
$space %internal evr_find_framebuffer
$space %internal evr_boot_from_newbus
$space %internal evr_start
$space %internal evr_identify
$space %internal evr_probe
$space %internal evr_attach
$space %internal evr_shutdown
$space %export evr_is_ready
$space %export evr_is_active
$space %export evr_get_width
$space %export evr_get_height
$space %export evr_surface_info
$space %export evr_boot_is_visible
$space %export evr_boot_visibility_lost
$space %export evr_emergency_register
$space %export evr_emergency_unregister
$space %export evr_acquire
$space %export evr_present
$space %export evr_release
$space %export evr_handoff

*/


#include <evr/evr.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/multiboot.h>
#include <kernel/multiboot2.h>
#include <mm/vm/pmap.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define	EVR_FRAMEBUFFER_RGB	1

typedef struct evr_boot_info {
	evr_surface_t surface;
	u8	type;
} evr_boot_info_t;

typedef struct evr_state {
	evr_surface_t surface;
	const evr_backend_t *emergency_backend;
	volatile u32 epoch, busy, emergency;
	volatile int ready, active, boot_visible;
} evr_state_t;

static evr_state_t	evr_state;

static int
mask_contiguous(u32 mask)
{
	if (mask == 0) {
		return (0);
	}
	while ((mask & 1U) == 0) {
		mask >>= 1;
	}
	return ((mask & (mask + 1U)) == 0);
}

static int
evr_geometry_validate(const evr_surface_t *surface)
{
	u64 row, required;
	u32 valid, red, green, blue;

	if (surface == NULL || surface->width == 0 || surface->height == 0 ||
		surface->width > 0x7FFFFFFFU || surface->height > 0x7FFFFFFFU ||
		(surface->bpp != 16 && surface->bpp != 24 &&
			surface->bpp != 32)) {
		return (EVR_ERR_INVAL);
	}
	red = surface->red_mask;
	green = surface->green_mask;
	blue = surface->blue_mask;
	valid = surface->bpp == 32 ? 0xFFFFFFFFU : (1U << surface->bpp) - 1U;
	if (!mask_contiguous(red) || !mask_contiguous(green) ||
		!mask_contiguous(blue) ||
		((red | green | blue) & ~valid) != 0 || (red & green) != 0 ||
		(red & blue) != 0 || (green & blue) != 0) {
		return (EVR_ERR_INVAL);
	}
	row = (u64)surface->width * (surface->bpp / 8);
	required = (u64)(surface->height - 1) * surface->pitch + row;
	if (surface->pitch < row || surface->size < required) {
		return (EVR_ERR_INVAL);
	}
	return (EVR_OK);
}

int
evr_surface_validate(const evr_surface_t *surface)
{
	if (evr_geometry_validate(surface) != EVR_OK ||
		surface->pixels == NULL ||
		surface->size - 1 > ~0ULL - (u64)surface->pixels) {
		return (EVR_ERR_INVAL);
	}
	return (EVR_OK);
}

static u32
evr_channel_mask(u8 position, u8 bits, u8 bpp)
{
	if (bits == 0 || bits > 32 || position >= bpp ||
		(u32)position + bits > bpp) {
		return (0);
	}
	return ((bits == 32 ? 0xFFFFFFFFU : (1U << bits) - 1U) << position);
}

static const multiboot2_tag_framebuffer_t *
evr_find_framebuffer(u64 physical)
{
	const multiboot2_info_t *info;
	const multiboot2_tag_t *tag;
	u64 offset, next;

	info = pmap_direct_map(physical, sizeof(*info));
	if (info == NULL ||
		info->total_size < sizeof(*info) + 8 ||
		pmap_direct_map(physical, info->total_size) == NULL) {
		return (NULL);
	}
	for (offset = sizeof(*info); offset <= info->total_size - 8;
		offset = next) {
		tag = (const multiboot2_tag_t *)((const u8 *)info + offset);
		if (tag->size < 8 || tag->size > info->total_size - offset) {
			return (NULL);
		}
		if (tag->type == MULTIBOOT2_TAG_TYPE_END) {
			return (NULL);
		}
		if (tag->type == MULTIBOOT2_TAG_TYPE_FRAMEBUFFER) {
			if (tag->size <
				sizeof(multiboot2_tag_framebuffer_t) + 6) {
				return (NULL);
			}
			return ((const multiboot2_tag_framebuffer_t *)tag);
		}
		next = (offset + tag->size + 7) & ~7ULL;
	}
	return (NULL);
}

static int
evr_boot_from_newbus(evr_boot_info_t *info)
{
	const multiboot2_tag_framebuffer_t *fb2;
	const newbus_bootinfo_t *boot;
	const multiboot_info_t *mb1;
	const u8 *channels;
	evr_surface_t *surface;

	if (info == NULL) {
		return (EVR_ERR_INVAL);
	}
	memset(info, 0, sizeof(*info));
	boot = newbus_get_bootinfo();
	if (boot == NULL) {
		return (EVR_ERR_NODEV);
	}
	surface = &info->surface;
	if (boot->magic == MULTIBOOT2_BOOTLOADER_MAGIC && boot->mb2 != NULL) {
		fb2 = evr_find_framebuffer((u64)boot->mb2);
		if (fb2 == NULL) {
			return (EVR_ERR_NODEV);
		}
		surface->physical = fb2->framebuffer_addr;
		surface->pitch = fb2->framebuffer_pitch;
		surface->width = fb2->framebuffer_width;
		surface->height = fb2->framebuffer_height;
		surface->bpp = fb2->framebuffer_bpp;
		info->type = fb2->framebuffer_type;
		channels = (const u8 *)fb2 + sizeof(*fb2);
	} else if (boot->magic == MULTIBOOT_BOOTLOADER_MAGIC &&
		   boot->mb1 != NULL) {
		mb1 = pmap_direct_map((u64)boot->mb1, sizeof(*mb1));
		if (mb1 == NULL ||
			(mb1->flags & MULTIBOOT_FLAG_FRAMEBUFFER) == 0) {
			return (EVR_ERR_NODEV);
		}
		surface->physical = mb1->framebuffer_addr;
		surface->pitch = mb1->framebuffer_pitch;
		surface->width = mb1->framebuffer_width;
		surface->height = mb1->framebuffer_height;
		surface->bpp = mb1->framebuffer_bpp;
		info->type = mb1->framebuffer_type;
		channels = mb1->color_info;
	} else {
		return (EVR_ERR_NODEV);
	}
	if (info->type != EVR_FRAMEBUFFER_RGB || surface->physical == 0 ||
		surface->pitch == 0 || surface->height == 0) {
		return (EVR_ERR_INVAL);
	}
	surface->red_mask =
		evr_channel_mask(channels[0], channels[1], surface->bpp);
	surface->green_mask =
		evr_channel_mask(channels[2], channels[3], surface->bpp);
	surface->blue_mask =
		evr_channel_mask(channels[4], channels[5], surface->bpp);
	surface->size = (u64)surface->pitch * surface->height;
	if (surface->size > ~0ULL - surface->physical) {
		return (EVR_ERR_INVAL);
	}
	/* Geometry validation precedes creating or changing any MM mapping. */
	return (evr_geometry_validate(surface));
}

static int
evr_start(const evr_boot_info_t *info)
{
	evr_surface_t surface;
	void	*mapped;

	surface = info->surface;
	mapped = pmap_map_framebuffer(surface.physical, surface.size);
	if (mapped == NULL) {
		return (EVR_ERR_NODEV);
	}
	surface.pixels = mapped;
	if (evr_surface_validate(&surface) != EVR_OK) {
		return (EVR_ERR_INVAL);
	}
	evr_state.surface = surface;
	__atomic_store_n(&evr_state.boot_visible, 1, __ATOMIC_RELEASE);
	__atomic_store_n(&evr_state.ready, 1, __ATOMIC_RELEASE);
	__atomic_store_n(&evr_state.active, 1, __ATOMIC_RELEASE);
	return (EVR_OK);
}

static void
evr_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "evr", 0) == NULL) {
		device_add_child(parent, "evr", 0);
	}
}

static int
evr_probe(device_t dev)
{
	evr_boot_info_t	info;
	int error;

	(void)dev;
	error = evr_boot_from_newbus(&info);
	if (error != EVR_OK) {
		drivers_log("[EVR] boot framebuffer rejected: %d\n", error);
	}
	return (error);
}

static int
evr_attach(device_t dev)
{
	evr_boot_info_t	info;
	int error;

	(void)dev;
	error = evr_boot_from_newbus(&info);
	if (error != EVR_OK) {
		return (error);
	}
	error = evr_start(&info);
	if (error != EVR_OK) {
		return (error);
	}
	drivers_log("[EVR] raw surface: %ux%ux%u, pitch=%u\n",
		info.surface.width, info.surface.height, (u32)info.surface.bpp,
		info.surface.pitch);
	return (EVR_OK);
}

static void
evr_shutdown(device_t dev)
{
	(void)dev;
	evr_handoff();
}

int
evr_is_ready(void)
{
	return (__atomic_load_n(&evr_state.ready, __ATOMIC_ACQUIRE));
}

int
evr_is_active(void)
{
	return (__atomic_load_n(&evr_state.active, __ATOMIC_ACQUIRE));
}

int
evr_get_width(void)
{
	return (evr_is_ready() ? (int)evr_state.surface.width : 0);
}

int
evr_get_height(void)
{
	return (evr_is_ready() ? (int)evr_state.surface.height : 0);
}

int
evr_surface_info(evr_surface_t *surface)
{
	if (surface == NULL) {
		return (EVR_ERR_INVAL);
	}
	if (!evr_is_ready()) {
		memset(surface, 0, sizeof(*surface));
		return (EVR_ERR_NODEV);
	}
	*surface = evr_state.surface;
	return (EVR_OK);
}

int
evr_boot_is_visible(void)
{
	return (evr_is_ready() &&
		__atomic_load_n(&evr_state.boot_visible, __ATOMIC_ACQUIRE));
}

void
evr_boot_visibility_lost(void)
{
	__atomic_store_n(&evr_state.boot_visible, 0, __ATOMIC_RELEASE);
}

int
evr_emergency_register(const evr_backend_t *backend)
{
	if (backend == NULL || backend->acquire == NULL ||
		backend->present == NULL) {
		return (EVR_ERR_INVAL);
	}
	__atomic_store_n(&evr_state.emergency_backend, backend,
		__ATOMIC_RELEASE);
	return (EVR_OK);
}

void
evr_emergency_unregister(const evr_backend_t *backend)
{
	const evr_backend_t *expected;

	expected = backend;
	(void)__atomic_compare_exchange_n(&evr_state.emergency_backend,
		&expected, NULL, 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}

int
evr_acquire(evr_lease_t *lease, u32 flags)
{
	const evr_backend_t *backend;
	u32 expected;
	int rc;

	if (lease == NULL || (flags & ~EVR_ACQUIRE_EMERGENCY) != 0) {
		return (EVR_ERR_INVAL);
	}
	memset(lease, 0, sizeof(*lease));
	if ((flags & EVR_ACQUIRE_EMERGENCY) != 0) {
		__atomic_store_n(&evr_state.emergency, 1, __ATOMIC_RELEASE);
		__atomic_store_n(&evr_state.active, 0, __ATOMIC_RELEASE);
		lease->emergency = 1;
		lease->token = __atomic_add_fetch(&evr_state.epoch, 1,
			__ATOMIC_ACQ_REL);
		backend = __atomic_load_n(&evr_state.emergency_backend,
			__ATOMIC_ACQUIRE);
		if (backend != NULL) {
			rc = backend->acquire(backend->cookie, &lease->surface);
			if (rc != EVR_OK ||
				evr_surface_validate(&lease->surface) !=
					EVR_OK) {
				return (EVR_ERR_PRESENT);
			}
			lease->backend = backend;
		} else if (evr_boot_is_visible()) {
			lease->surface = evr_state.surface;
		} else {
			return (EVR_ERR_NOT_VISIBLE);
		}
		lease->visible = 1;
		return (EVR_OK);
	}
	if (!evr_is_ready() || !evr_is_active()) {
		return (EVR_ERR_NODEV);
	}
	if (!evr_boot_is_visible() ||
		__atomic_load_n(&evr_state.emergency, __ATOMIC_ACQUIRE) != 0) {
		return (EVR_ERR_NOT_VISIBLE);
	}
	expected = 0;
	if (!__atomic_compare_exchange_n(&evr_state.busy, &expected, 1, 0,
		    __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
		return (EVR_ERR_BUSY);
	}
	if (!evr_is_active() ||
		__atomic_load_n(&evr_state.emergency, __ATOMIC_ACQUIRE) != 0) {
		__atomic_store_n(&evr_state.busy, 0, __ATOMIC_RELEASE);
		return (EVR_ERR_BUSY);
	}
	lease->token =
		__atomic_add_fetch(&evr_state.epoch, 1, __ATOMIC_ACQ_REL);
	lease->surface = evr_state.surface;
	lease->visible = 1;
	return (EVR_OK);
}

int
evr_present(evr_lease_t *lease, const evr_damage_t *damage)
{
	evr_damage_t visible;

	if (lease == NULL || !lease->visible ||
		lease->token !=
			__atomic_load_n(&evr_state.epoch, __ATOMIC_ACQUIRE)) {
		return (EVR_ERR_STALE);
	}
	if (!lease->emergency && !evr_boot_is_visible()) {
		return (EVR_ERR_NOT_VISIBLE);
	}
	visible.x = 0;
	visible.y = 0;
	visible.width = lease->surface.width;
	visible.height = lease->surface.height;
	if (damage != NULL) {
		visible = *damage;
		if (visible.x >= lease->surface.width ||
			visible.y >= lease->surface.height) {
			return (EVR_OK);
		}
		if (visible.width > lease->surface.width - visible.x) {
			visible.width = lease->surface.width - visible.x;
		}
		if (visible.height > lease->surface.height - visible.y) {
			visible.height = lease->surface.height - visible.y;
		}
	}
	pmap_wc_fence();
	if (lease->backend != NULL && visible.width != 0 &&
		visible.height != 0 &&
		lease->backend->present(lease->backend->cookie, &lease->surface,
			&visible) != EVR_OK) {
		return (EVR_ERR_PRESENT);
	}
	return (EVR_OK);
}

void
evr_release(evr_lease_t *lease)
{
	if (lease == NULL) {
		return;
	}
	if (!lease->emergency &&
		lease->token ==
			__atomic_load_n(&evr_state.epoch, __ATOMIC_ACQUIRE)) {
		__atomic_store_n(&evr_state.busy, 0, __ATOMIC_RELEASE);
	}
	memset(lease, 0, sizeof(*lease));
}

void
evr_handoff(void)
{
	__atomic_store_n(&evr_state.active, 0, __ATOMIC_RELEASE);
}

static devclass_t evr_devclass = {.name = "evr", .maxunit = 1};

static driver_t evr_driver = {.name = "evr",
	.identify = evr_identify,
	.probe = evr_probe,
	.attach = evr_attach,
	.shutdown = evr_shutdown};

FIRMWARE_DRIVER_MODULE(evr, evr_driver, evr_devclass, NEWBUS_PASS_FIRMWARE,
	NEWBUS_ORDER_EARLY);
