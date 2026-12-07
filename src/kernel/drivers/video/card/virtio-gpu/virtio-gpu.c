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

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type virtio_hw_t as struct with resolved transport state
$define %type virtio_vq_t as struct with virtqueue runtime state
$define %type virtio_gpu_state_t as struct with GPU driver state
$define %type virtio_gpu_mem_entry_t as packed struct with memory entry
$define %type virtio_gpu_resp_display_info_t as packed struct with display info
$define %type drm_driver_t as struct with DRM driver vtable
$define %type drm_framebuffer_t as struct with framebuffer info
$define %type pci_device_t as struct with PCI device info
$define %type pci_match_t as struct with PCI match criteria
$define %type pci_driver_t as struct with PCI driver
$define %type vgpu_emergency_state_t as persistent raw scanout DMA and private
	completion cursor
$define %type evr_backend_t as prepared allocation free emergency callbacks
$define %type evr_surface_t as bounded raw pixel geometry and memory

$define %func virtio_gpu_drm_driver_get_internal as function with args void
$define %func vgpu_ring_index as function with args const void *ring
$define %func vgpu_ring_publish as procedure with args void *ring, u16 index
$define %func vgpu_emergency_drain as function with args vgpu_emergency_state_t
	*state
$define %func vgpu_emergency_send as function with args vgpu_emergency_state_t
	*state, const void *command, u32 length
$define %func vgpu_emergency_acquire as function with args void *cookie,
	evr_surface_t *surface
$define %func vgpu_emergency_present as function with args void *cookie, const
	evr_surface_t *surface, const evr_damage_t *damage
$define %func vgpu_emergency_prepare as function with args virtio_gpu_state_t
	*driver
$define %func vgpu_cursor_init as function with args virtio_gpu_state_t *st
$define %func vgpu_cursor_shutdown as function with args virtio_gpu_state_t *st
$define %func vgpu_cursor_update as function with args virtio_gpu_state_t *st,
	const drm_framebuffer_t *fb, s32 x, s32 y, int dirty
$define %func virtio_gpu_setup_queues as function with args virtio_gpu_state_t
	*st
$define %func virtio_gpu_query_display as function with args virtio_gpu_state_t
	*st
$define %func virtio_gpu_pci_probe as function with args pci_device_t *dev,
	const pci_match_t *match
$define %func drm_virtio_gpu_pci_register as function with args void
$define %func drm_virtio_gpu_is_ready as function with args void
$define %func attach_backing_store as function with args virtio_gpu_state_t *st
$define %func drm_virtio_gpu_display_init as function with args void
$define %func drm_virtio_gpu_display_shutdown as procedure with args void
$define %func vgpu_drm_probe as function with args const void *boot_info
$define %func vgpu_drm_init as function with args const void *boot_info
$define %func vgpu_drm_blit_full as function with args const drm_framebuffer_t
	*src, u32 src_y
$define %func vgpu_drm_blit_rect as function with args const drm_framebuffer_t
	*src, u32 src_y, u32 x, u32 y, u32 w, u32 h
$define %func vgpu_rect_include as procedure with args u32 *x, u32 *y, u32 *w,
	u32 *h, int *valid, u32 rx, u32 ry, u32 rw, u32 rh
$define %func vgpu_cursor_clip as function with args s32 x, s32 y, u32 w, u32 h,
	u32 *ox, u32 *oy, u32 *ow, u32 *oh
$define %func vgpu_drm_flush_rect as function with args u32 x, u32 y, u32 w, u32
	h
$define %func vgpu_drm_atomic_commit as function with args const drm_kms_state_t
	*state
$define %func vgpu_drm_get_modes as function with args drm_mode_t *modes, u32
	max_modes, u32 *count
$define %func vgpu_drm_set_mode as function with args u32 width, u32 height
$define %func vgpu_drm_shutdown as procedure with args void
$define %func vgpu_drm_is_visible as function with args void
$define %func drm_virtio_gpu_driver_get as function with args void

*/

/* !SPACE!

$space %internal virtio_gpu_drm_driver_get_internal
$space %internal vgpu_ring_index
$space %internal vgpu_ring_publish
$space %internal vgpu_emergency_drain
$space %internal vgpu_emergency_send
$space %internal vgpu_emergency_acquire
$space %internal vgpu_emergency_present
$space %internal vgpu_emergency_prepare
$space %internal vgpu_cursor_init
$space %internal vgpu_cursor_shutdown
$space %internal vgpu_cursor_update
$space %internal virtio_gpu_setup_queues
$space %internal virtio_gpu_query_display
$space %internal virtio_gpu_pci_probe
$space %export drm_virtio_gpu_pci_register
$space %export drm_virtio_gpu_is_ready
$space %internal attach_backing_store
$space %export drm_virtio_gpu_display_init
$space %export drm_virtio_gpu_display_shutdown
$space %internal vgpu_drm_probe
$space %internal vgpu_drm_init
$space %internal vgpu_drm_blit_full
$space %internal vgpu_drm_blit_rect
$space %internal vgpu_rect_include
$space %internal vgpu_cursor_clip
$space %internal vgpu_drm_flush_rect
$space %internal vgpu_drm_atomic_commit
$space %internal vgpu_drm_get_modes
$space %internal vgpu_drm_set_mode
$space %internal vgpu_drm_shutdown
$space %internal vgpu_drm_is_visible
$space %export drm_virtio_gpu_driver_get

*/

#include <kernel/drivers/video/card/virtio-gpu/virtio-gpu.h>
#include <kernel/drivers/virtio/virtio_pci.h>
#include <kernel/drivers/virtio/virtio_queue.h>
#include <kernel/drivers/video/card/virtio-gpu/virtio_gpu_cmds.h>
#include <drm/drm.h>
#include <evr/evr.h>
#include <drm/kms/crtc.h>
#include <drm/edid.h>
#include <drm/kms/framebuffer.h>
#include <drm/kms/plane.h>
#include <drm/rapi/rapi.h>
#include <kernel/pci/pci.h>
#include <kernel/pci/utils/bar.h>
#include <kernel/mm/dma/dma.h>
#include <kernel/mm/vm/pmap.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define	VIRTIO_GPU_QUEUE_SIZE		64
#define	VIRTIO_GPU_RESOURCE_ID		1
#define	VIRTIO_GPU_SCANOUT_ID		0
#define	VIRTIO_GPU_FALLBACK_W		1024
#define	VIRTIO_GPU_FALLBACK_H		768
#define	VIRTIO_GPU_BPP			32
#define	VIRTIO_GPU_MIN_W		320
#define	VIRTIO_GPU_MIN_H		200
#define	VIRTIO_GPU_MAX_W		4096
#define	VIRTIO_GPU_MAX_H		2160

/*
 * Modes this driver can allocate on its own.  A 2D resource is plain guest
 * memory and the host scales it to the scanout, so unlike a physical
 * connector there is no fixed timing list: these are the sizes this driver
 * offers when the host provides no EDID.  Refresh is nominal.
 */
typedef struct {
	u16	width;
	u16	height;
	u16	refresh;
} virtio_gpu_mode_t;

static const virtio_gpu_mode_t g_virtio_gpu_modes[] = {
	{640, 480, 60},
	{800, 600, 60},
	{1024, 768, 60},
	{1280, 720, 60},
	{1280, 800, 60},
	{1280, 1024, 60},
	{1366, 768, 60},
	{1440, 900, 60},
	{1600, 900, 60},
	{1600, 1200, 60},
	{1680, 1050, 60},
	{1920, 1080, 60},
	{1920, 1200, 60},
	{2560, 1440, 60},
	{2560, 1600, 60},
	{3840, 2160, 60},
};

typedef struct {
	virtio_hw_t	hw;
	virtio_vq_t	vqs[VIRTIO_GPU_NUM_VQS];
	u32		width;
	u32		height;
	u32		pitch;
	u8		bpp;
	dma_mem_t	backing_mem;
	dma_mem_t	cursor_mem;
	u8		*backing;
	u64		backing_size;
	u32		backing_resource_id;
	int		hw_ready;
	int		display_ready;
	int		cursor_ready, cursor_on;
	drm_id_t	cursor_fb_id;
	u32		cursor_clip_x, cursor_clip_y;
	s32		cursor_x, cursor_y;
} virtio_gpu_state_t;

static virtio_gpu_state_t	g_state;
static int			g_cursor_valid;
static u32			g_cursor_x, g_cursor_y;
static u32			g_cursor_w, g_cursor_h;
static drm_id_t		g_primary_fb_id;
static u32		g_primary_src_y;

static const drm_driver_t *
virtio_gpu_drm_driver_get_internal(void);

#define VGPU_CURSOR_RESOURCE 2
#define VGPU_CURSOR_SIZE 64

#define VGPU_EMERGENCY_RESOURCE 3U
#define VGPU_EMERGENCY_LIMIT 10000000U

typedef struct vgpu_emergency_state {
	dma_mem_t backing_mem, command_mem, response_mem;
	virtio_vq_t *queue;
	virtio_hw_t *hardware;
	u64 fence;
	u32 width, height, pitch;
	u32 ready, failed, pending;
	u16 head, response, used;
} vgpu_emergency_state_t;

static vgpu_emergency_state_t g_emergency;

/* DMA rings are page aligned; their packed 16-bit indices are at byte 2. */
_Static_assert(__builtin_offsetof(virtq_avail_t, idx) == 2,
	"virtio available index alignment");
_Static_assert(__builtin_offsetof(virtq_used_t, idx) == 2,
	"virtio used index alignment");

static u16
vgpu_ring_index(const void *ring)
{
	u16 index;

	index = *(const volatile u16 *)((const u8 *)ring + 2);
	__asm__ volatile("" ::: "memory");
	return (index);
}

static void
vgpu_ring_publish(void *ring, u16 index)
{
	__asm__ volatile("" ::: "memory");
	*(volatile u16 *)((u8 *)ring + 2) = index;
}

/*
 * Panic has quiesced every other CPU. Pending published device transactions
 * must finish before replacing scanout, so a late normal SET_SCANOUT cannot
 * overwrite the emergency resource. This waits only for bounded device
 * progress; the interrupted CPU writer and normal transaction state are unused.
 */
static int
vgpu_emergency_drain(vgpu_emergency_state_t *state)
{
	virtio_vq_t *queue;
	u32 i;
	u16 published, completed;

	queue = state->queue;
	published = vgpu_ring_index(queue->avail);
	if (vgpu_ring_index(queue->used) != published) {
		virtio_hw_notify_queue(state->hardware, VIRTIO_GPU_CONTROLQ);
	}
	for (i = 0; i < VGPU_EMERGENCY_LIMIT; i++) {
		completed = vgpu_ring_index(queue->used);
		if (completed == published) {
			state->used = completed;
			return (EVR_OK);
		}
		if ((u16)(published - completed) > queue->size) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	state->failed = 1;
	return (EVR_ERR_PRESENT);
}

/*
 * Reserved descriptors and DMA pages are private to this irreversible
 * takeover. Neither allocation/free nor the normal consumer cursor is used.
 * A timeout leaves pending set and latches failure: the host may still own
 * request/response DMA, so even a nested panic must not reuse that storage.
 */
static int
vgpu_emergency_send(vgpu_emergency_state_t *state, const void *command,
	u32 length)
{
	volatile virtio_gpu_ctrl_hdr_t *response;
	virtio_gpu_ctrl_hdr_t *request;
	virtio_vq_t *queue;
	u64 fence;
	u32 i, id, used_length;
	u16 published, available, slot;

	if (!state->ready || state->failed || state->pending ||
		length < sizeof(*request) || length > PAGE_SIZE) {
		return (EVR_ERR_PRESENT);
	}
	queue = state->queue;
	state->pending = 1;
	memcpy(state->command_mem.virt, command, length);
	memset(state->response_mem.virt, 0, sizeof(*response));
	request = state->command_mem.virt;
	response = state->response_mem.virt;
	fence = ++state->fence;
	request->flags = VIRTIO_GPU_FLAG_FENCE;
	request->fence_id = fence;
	queue->desc[state->head].addr = state->command_mem.phys;
	queue->desc[state->head].len = length;
	queue->desc[state->head].flags = VIRTQ_DESC_F_NEXT;
	queue->desc[state->head].next = state->response;
	queue->desc[state->response].addr = state->response_mem.phys;
	queue->desc[state->response].len = sizeof(*response);
	queue->desc[state->response].flags = VIRTQ_DESC_F_WRITE;
	queue->desc[state->response].next = 0;
	/* x86 coherent DMA: publish descriptors and pixel stores before the ring. */
	pmap_wc_fence();
	available = vgpu_ring_index(queue->avail);
	queue->avail->ring[available % queue->size] = state->head;
	vgpu_ring_publish(queue->avail, (u16)(available + 1));
	virtio_hw_notify_queue(state->hardware, VIRTIO_GPU_CONTROLQ);
	for (i = 0; i < VGPU_EMERGENCY_LIMIT; i++) {
		published = vgpu_ring_index(queue->used);
		if ((u16)(published - state->used) > queue->size) {
			break;
		}
		while (state->used != published) {
			slot = state->used % queue->size;
			id = queue->used->ring[slot].id;
			used_length = queue->used->ring[slot].len;
			state->used++;
			if (id != state->head) {
				if (id >= queue->size) {
					state->failed = 1;
					return (EVR_ERR_PRESENT);
				}
				continue;
			}
			__atomic_thread_fence(__ATOMIC_ACQUIRE);
			state->pending = 0;
			if (used_length >= sizeof(*response) &&
				response->type == VIRTIO_GPU_RESP_OK_NODATA &&
				(response->flags & VIRTIO_GPU_FLAG_FENCE) !=
					0 &&
				response->fence_id == fence) {
				return (EVR_OK);
			}
			state->failed = 1;
			return (EVR_ERR_PRESENT);
		}
		__asm__ volatile("pause" ::: "memory");
	}
	state->failed = 1;
	return (EVR_ERR_PRESENT);
}

static int
vgpu_emergency_acquire(void *cookie, evr_surface_t *surface)
{
	virtio_gpu_set_scanout_t command;
	vgpu_emergency_state_t *state;

	state = cookie;
	if (surface == NULL ||
		!__atomic_load_n(&state->ready, __ATOMIC_ACQUIRE) ||
		state->failed || state->pending ||
		vgpu_emergency_drain(state) != EVR_OK) {
		return (EVR_ERR_PRESENT);
	}
	memset(&command, 0, sizeof(command));
	command.hdr.type = VIRTIO_GPU_CMD_SET_SCANOUT;
	command.r.width = state->width;
	command.r.height = state->height;
	command.scanout_id = VIRTIO_GPU_SCANOUT_ID;
	command.resource_id = VGPU_EMERGENCY_RESOURCE;
	if (vgpu_emergency_send(state, &command, sizeof(command)) != EVR_OK) {
		return (EVR_ERR_PRESENT);
	}
	memset(surface, 0, sizeof(*surface));
	surface->pixels = state->backing_mem.virt;
	surface->size = state->backing_mem.size;
	surface->physical = state->backing_mem.phys;
	surface->width = state->width;
	surface->height = state->height;
	surface->pitch = state->pitch;
	surface->bpp = 32;
	surface->red_mask = 0x00FF0000U;
	surface->green_mask = 0x0000FF00U;
	surface->blue_mask = 0x000000FFU;
	return (EVR_OK);
}

static int
vgpu_emergency_present(void *cookie, const evr_surface_t *surface,
	const evr_damage_t *damage)
{
	virtio_gpu_transfer_to_host_2d_t transfer;
	virtio_gpu_resource_flush_t flush;
	vgpu_emergency_state_t *state;

	state = cookie;
	if (surface->pixels != state->backing_mem.virt ||
		surface->width != state->width ||
		surface->height != state->height ||
		surface->pitch != state->pitch || damage->x >= state->width ||
		damage->y >= state->height ||
		damage->width > state->width - damage->x ||
		damage->height > state->height - damage->y) {
		return (EVR_ERR_INVAL);
	}
	memset(&transfer, 0, sizeof(transfer));
	transfer.hdr.type = VIRTIO_GPU_CMD_TRANSFER_TO_HOST_2D;
	transfer.r.x = damage->x;
	transfer.r.y = damage->y;
	transfer.r.width = damage->width;
	transfer.r.height = damage->height;
	transfer.offset = (u64)damage->y * state->pitch + (u64)damage->x * 4;
	transfer.resource_id = VGPU_EMERGENCY_RESOURCE;
	if (vgpu_emergency_send(state, &transfer, sizeof(transfer)) != EVR_OK) {
		return (EVR_ERR_PRESENT);
	}
	memset(&flush, 0, sizeof(flush));
	flush.hdr.type = VIRTIO_GPU_CMD_RESOURCE_FLUSH;
	flush.r = transfer.r;
	flush.resource_id = VGPU_EMERGENCY_RESOURCE;
	return (vgpu_emergency_send(state, &flush, sizeof(flush)));
}

static const evr_backend_t vgpu_emergency_backend = {
	.acquire = vgpu_emergency_acquire,
	.present = vgpu_emergency_present,
	.cookie = &g_emergency};

static int
vgpu_emergency_prepare(virtio_gpu_state_t *driver)
{
	virtio_gpu_mem_entry_t entry;
	vgpu_emergency_state_t *state;
	virtio_vq_t *queue;
	u64 size;
	u16 head;

	state = &g_emergency;
	if (state->ready) {
		return (evr_emergency_register(&vgpu_emergency_backend));
	}
	if (state->failed || state->backing_mem.virt != NULL) {
		return (EVR_ERR_PRESENT);
	}
	queue = &driver->vqs[VIRTIO_GPU_CONTROLQ];
	if (((u64)queue->avail & 1) != 0 || ((u64)queue->used & 1) != 0) {
		return (EVR_ERR_INVAL);
	}
	size = (u64)driver->pitch * driver->height;
	if (size == 0 || size > 0xFFFFFFFFU ||
		dma_mem_alloc(driver->hw.buf_tag, size, 0,
			&state->backing_mem) != 0 ||
		dma_mem_alloc(driver->hw.buf_tag, PAGE_SIZE, 0,
			&state->command_mem) != 0 ||
		dma_mem_alloc(driver->hw.buf_tag, PAGE_SIZE, 0,
			&state->response_mem) != 0) {
		dma_mem_free(&state->response_mem);
		dma_mem_free(&state->command_mem);
		dma_mem_free(&state->backing_mem);
		return (EVR_ERR_PRESENT);
	}
	memset(state->backing_mem.virt, 0, size);
	state->width = driver->width;
	state->height = driver->height;
	state->pitch = driver->pitch;
	state->queue = queue;
	state->hardware = &driver->hw;
	memset(&entry, 0, sizeof(entry));
	entry.addr = state->backing_mem.phys;
	entry.length = (u32)size;
	if (virtio_gpu_cmd_resource_create_2d(&driver->hw, queue,
		    VGPU_EMERGENCY_RESOURCE, VIRTIO_GPU_FORMAT_B8G8R8X8_UNORM,
		    state->width, state->height) != 0 ||
		virtio_gpu_cmd_attach_backing(&driver->hw, queue,
			VGPU_EMERGENCY_RESOURCE, &entry, 1) != 0 ||
		virtio_gpu_cmd_transfer_to_host_2d(&driver->hw, queue,
			VGPU_EMERGENCY_RESOURCE, 0, 0, state->width,
			state->height, 0) != 0 ||
		virtio_gpu_cmd_resource_flush(&driver->hw, queue,
			VGPU_EMERGENCY_RESOURCE, 0, 0, state->width,
			state->height) != 0) {
		/* A timeout leaves host ownership uncertain; keep DMA resident. */
		state->failed = 1;
		return (EVR_ERR_PRESENT);
	}
	head = virtio_vq_reserve_chain(queue, 2);
	if (head == (u16)-1) {
		state->failed = 1;
		return (EVR_ERR_PRESENT);
	}
	state->head = head;
	state->response = queue->desc[head].next;
	__atomic_store_n(&state->ready, 1, __ATOMIC_RELEASE);
	return (evr_emergency_register(&vgpu_emergency_backend));
}

static int
vgpu_cursor_init(virtio_gpu_state_t *st)
{
	virtio_gpu_mem_entry_t entry;
	virtio_vq_t *vq;

	if (st->cursor_ready) {
		return (0);
	}
	vq = &st->vqs[VIRTIO_GPU_CONTROLQ];
	if (st->cursor_mem.virt != NULL ||
		dma_mem_alloc(st->hw.buf_tag,
			VGPU_CURSOR_SIZE * VGPU_CURSOR_SIZE * 4, 0,
			&st->cursor_mem) != 0) {
		return (-1);
	}
	if (virtio_gpu_cmd_resource_create_2d(&st->hw, vq, VGPU_CURSOR_RESOURCE,
		    VIRTIO_GPU_FORMAT_B8G8R8A8_UNORM, VGPU_CURSOR_SIZE,
		    VGPU_CURSOR_SIZE) != 0) {
		dma_mem_free(&st->cursor_mem);
		return (-1);
	}
	memset(&entry, 0, sizeof(entry));
	entry.addr = st->cursor_mem.phys;
	entry.length = VGPU_CURSOR_SIZE * VGPU_CURSOR_SIZE * 4;
	if (virtio_gpu_cmd_attach_backing(&st->hw, vq, VGPU_CURSOR_RESOURCE,
		    &entry, 1) != 0) {
		/* A failed response can leave host ownership uncertain. */
		return (-1);
	}
	st->cursor_ready = 1;
	return (0);
}

static int
vgpu_cursor_shutdown(virtio_gpu_state_t *st)
{
	virtio_vq_t *vq;

	if (!st->cursor_ready) {
		return (0);
	}
	if (st->cursor_on && virtio_gpu_cmd_cursor(&st->vqs[VIRTIO_GPU_CURSORQ],
				     1, 0, 0, 0) != 0) {
		return (-1);
	}
	st->cursor_on = 0;
	vq = &st->vqs[VIRTIO_GPU_CONTROLQ];
	if (virtio_gpu_cmd_detach_backing(&st->hw, vq, VGPU_CURSOR_RESOURCE) !=
			0 ||
		virtio_gpu_cmd_resource_unref(&st->hw, vq,
			VGPU_CURSOR_RESOURCE) != 0) {
		return (-1);
	}
	dma_mem_free(&st->cursor_mem);
	st->cursor_ready = 0;
	st->cursor_fb_id = DRM_ID_NONE;
	return (0);
}

/*
 * QEMU GTK needs absolute input to keep this host cursor visible.  The
 * virtio-tablet driver supplies it when virtio-tablet-pci is present.
 */
static int
vgpu_cursor_update(virtio_gpu_state_t *st, const drm_framebuffer_t *fb, s32 x,
	s32 y, int dirty)
{
	u32 *dst;
	const u32 *src;
	u32 clip_x, clip_y, row, col, p, a, r, g, b;
	int upload;

	if (fb == NULL || x >= (s32)st->width || y >= (s32)st->height ||
		x <= -(s32)fb->width || y <= -(s32)fb->height) {
		if (st->cursor_on &&
			virtio_gpu_cmd_cursor(&st->vqs[VIRTIO_GPU_CURSORQ], 1,
				0, 0, 0) != 0) {
			return (-1);
		}
		st->cursor_on = 0;
		return (0);
	}
	if (vgpu_cursor_init(st) != 0) {
		return (-1);
	}
	clip_x = x < 0 ? (u32)-x : 0;
	clip_y = y < 0 ? (u32)-y : 0;
	upload = dirty || !st->cursor_on || st->cursor_fb_id != fb->id ||
		 clip_x != st->cursor_clip_x || clip_y != st->cursor_clip_y;
	if (upload) {
		dst = st->cursor_mem.virt;
		memset(dst, 0, VGPU_CURSOR_SIZE * VGPU_CURSOR_SIZE * 4);
		for (row = clip_y; row < fb->height; row++) {
			src = (const u32 *)(fb->gem->data +
					    (u64)row * fb->pitch);
			for (col = clip_x; col < fb->width; col++) {
				p = src[col];
				a = p >> 24;
				r = ((p >> 16) & 255) * a / 255;
				g = ((p >> 8) & 255) * a / 255;
				b = (p & 255) * a / 255;
				dst[(row - clip_y) * VGPU_CURSOR_SIZE + col -
					clip_x] =
					a << 24 | r << 16 | g << 8 | b;
			}
		}
		/* The fenced transfer completes before cursorq sees UPDATE. */
		if (virtio_gpu_cmd_transfer_to_host_2d(&st->hw,
			    &st->vqs[VIRTIO_GPU_CONTROLQ], VGPU_CURSOR_RESOURCE,
			    0, 0, VGPU_CURSOR_SIZE, VGPU_CURSOR_SIZE, 0) != 0) {
			return (-1);
		}
	}
	if (upload || st->cursor_x != x || st->cursor_y != y) {
		if (virtio_gpu_cmd_cursor(&st->vqs[VIRTIO_GPU_CURSORQ], upload,
			    VGPU_CURSOR_RESOURCE, x < 0 ? 0 : (u32)x,
			    y < 0 ? 0 : (u32)y) != 0) {
			return (-1);
		}
	}
	st->cursor_on = 1;
	st->cursor_fb_id = fb->id;
	st->cursor_clip_x = clip_x;
	st->cursor_clip_y = clip_y;
	st->cursor_x = x;
	st->cursor_y = y;
	return (0);
}

static int
virtio_gpu_setup_queues(virtio_gpu_state_t *st)
{
	virtio_hw_t	*hw;
	int		i;
	u16		qsize;

	hw = &st->hw;

	for (i = 0; i < VIRTIO_GPU_NUM_VQS; i++) {
		virtio_hw_select_queue(hw, (u16)i);
		qsize = virtio_hw_get_queue_size(hw);
		if (qsize == 0) {
			qsize = VIRTIO_GPU_QUEUE_SIZE;
		}
		if (qsize > VIRTIO_GPU_QUEUE_SIZE) {
			qsize = VIRTIO_GPU_QUEUE_SIZE;
		}

		if (virtio_vq_create(&st->vqs[i], hw, qsize) != 0) {
			drivers_log("[VIRTIO_GPU] vq %d create "
				    "failed\n",
				i);
			return (-1);
		}

		virtio_vq_bind(&st->vqs[i], hw, (u16)i);

		virtio_hw_set_queue_size(hw, qsize);
		virtio_hw_set_queue_desc(hw, st->vqs[i].phys_desc);
		virtio_hw_set_queue_driver(hw, st->vqs[i].phys_avail);
		virtio_hw_set_queue_device(hw, st->vqs[i].phys_used);
		virtio_hw_enable_queue(hw);

		drivers_log("[VIRTIO_GPU] vq %d: size=%u\n", i, qsize);
	}
	return (0);
}

static int
virtio_gpu_query_display(virtio_gpu_state_t *st)
{
	u32				crtc_w, crtc_h;
	virtio_gpu_resp_display_info_t	info;
	int				rc, i;

	crtc_w = drm_crtc_get_width();
	crtc_h = drm_crtc_get_height();

	if (crtc_w > 0 && crtc_h > 0) {
		st->width = crtc_w;
		st->height = crtc_h;
		drivers_log("[VIRTIO_GPU] using KMS mode: "
			    "%ux%u\n",
			st->width, st->height);
	} else {
		rc = virtio_gpu_cmd_get_display_info(&st->hw,
			&st->vqs[VIRTIO_GPU_CONTROLQ], &info);
		if (rc != 0) {
			drivers_log("[VIRTIO_GPU] GET_DISPLAY_INFO "
				    "failed\n");
			st->width = VIRTIO_GPU_FALLBACK_W;
			st->height = VIRTIO_GPU_FALLBACK_H;
			return (0);
		}

		for (i = 0; i < VIRTIO_GPU_MAX_SCANOUTS; i++) {
			if (info.pmodes[i].enabled) {
				st->width = info.pmodes[i].r.width;
				st->height = info.pmodes[i].r.height;
				drivers_log("[VIRTIO_GPU] device "
					    "display %d: %ux%u\n",
					i, st->width, st->height);
				return (0);
			}
		}

		drivers_log("[VIRTIO_GPU] scanout doesnt "
			    "enabled\n");
		st->width = VIRTIO_GPU_FALLBACK_W;
		st->height = VIRTIO_GPU_FALLBACK_H;
	}
	return (0);
}

static int
virtio_gpu_pci_probe(pci_device_t *dev, const pci_match_t *match)
{
	(void)match;
	if (!dev) {
		return (-1);
	}

	drivers_log("[VIRTIO_GPU] probing PCI\n");
	memset(&g_state, 0, sizeof(g_state));
	g_state.backing_resource_id = VIRTIO_GPU_RESOURCE_ID;
	if (virtio_pci_init(&g_state.hw, dev, 0) != 0) {
		drivers_log("[VIRTIO_GPU] transport init "
			    "failed\n");
		return (-1);
	}
	if (virtio_gpu_setup_queues(&g_state) != 0) {
		drivers_log("[VIRTIO_GPU] queue setup "
			    "failed\n");
		return (-1);
	}

	virtio_hw_set_status(&g_state.hw,
		VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER |
			VIRTIO_STATUS_FEATURES_OK | VIRTIO_STATUS_DRIVER_OK);

	if (virtio_gpu_query_display(&g_state) != 0) {
		drivers_log("[VIRTIO_GPU] display query "
			    "failed\n");
		return (-1);
	}

	g_state.pitch = g_state.width * (VIRTIO_GPU_BPP / 8);
	g_state.bpp = VIRTIO_GPU_BPP;
	g_state.hw_ready = 1;
	(void)drm_register_driver(virtio_gpu_drm_driver_get_internal());

	drivers_log("[VIRTIO_GPU] hardware ready: %ux%u "
		    "x%u bpp\n",
		g_state.width, g_state.height, g_state.bpp);
	return (0);
}

static pci_match_t virtio_gpu_matches[] = {
	{
		.vendor_id	= VIRTIO_PCI_VENDOR_ID,
		.device_id	= VIRTIO_GPU_DEVICE_ID,
		.class_code	= PCI_ANY_CLASS,
		.subclass	= PCI_ANY_SUBCLASS,
		.prog_if	= PCI_ANY_PROGIF,
	},
};

static pci_driver_t virtio_gpu_pci_driver = {
	.name		= "virtio-gpu",
	.matches	= virtio_gpu_matches,
	.match_count	= 1,
	.probe		= virtio_gpu_pci_probe,
	.remove		= NULL,
};

static devclass_t virtio_gpu_devclass = {
	.name		= "virtio-gpu",
	.maxunit	= 1,
};

PCI_DRIVER_MODULE(virtio_gpu, virtio_gpu_pci_driver, virtio_gpu_devclass,
	NEWBUS_PASS_DISPLAY, NEWBUS_ORDER_MIDDLE);

int
drm_virtio_gpu_pci_register(void)
{
	drivers_log("[VIRTIO_GPU] pci_register entry is deprecated; "
		    "using PCI_DRIVER_MODULE\n");
	return (0);
}

int
drm_virtio_gpu_is_ready(void)
{
	return (g_state.hw_ready);
}

static int
attach_backing_store(virtio_gpu_state_t *st)
{
	u64			fb_size, aligned, backing_phys;
	virtio_gpu_mem_entry_t	entry;
	int			rc;

	fb_size = (u64)st->pitch * st->height;
	aligned = (fb_size + PAGE_SIZE - 1) & ~((u64)PAGE_SIZE - 1);

	if (dma_mem_alloc(st->hw.buf_tag, aligned, 0, &st->backing_mem) != 0) {
		drivers_log("[VIRTIO_GPU] backing alloc "
			    "failed\n");
		return (-1);
	}
	st->backing = st->backing_mem.virt;
	st->backing_size = aligned;

	backing_phys = st->backing_mem.phys;
	drivers_log("[VIRTIO_GPU] backing: virt=%p "
		    "phys=%p size=%u\n",
		st->backing, (void *)backing_phys, (u32)aligned);

	entry.addr = backing_phys;
	entry.length = (u32)aligned;
	entry.padding = 0;

	rc = virtio_gpu_cmd_attach_backing(&st->hw,
		&st->vqs[VIRTIO_GPU_CONTROLQ], st->backing_resource_id, &entry,
		1);
	if (rc != 0) {
		drivers_log("[VIRTIO_GPU] attach backing "
			    "failed\n");
		dma_mem_free(&st->backing_mem);
		st->backing = NULL;
		st->backing_size = 0;
		return (-1);
	}

	/* A fresh scanout starts black instead of exposing stale memory. */
	memset(st->backing, 0, st->backing_size);

	drivers_log("[VIRTIO_GPU] backing attached\n");
	return (0);
}

int
drm_virtio_gpu_display_init(void)
{
	virtio_gpu_state_t	*st;

	st = &g_state;

	if (!st->hw_ready) {
		drivers_log("[VIRTIO_GPU] display_init: "
			    "hw not ready\n");
		return (-1);
	}
	if (st->display_ready) {
		return (0);
	}

	drivers_log("[VIRTIO_GPU] display_init: "
		    "creating 2D resource\n");
	if (virtio_gpu_cmd_resource_create_2d(&st->hw,
		    &st->vqs[VIRTIO_GPU_CONTROLQ], st->backing_resource_id,
		    VIRTIO_GPU_FORMAT_B8G8R8A8_UNORM, st->width,
		    st->height) != 0) {
		drivers_log("[VIRTIO_GPU] resource create "
			    "failed\n");
		return (-1);
	}

	drivers_log("[VIRTIO_GPU] display_init: "
		    "attaching backing\n");
	if (attach_backing_store(st) != 0) {
		return (-1);
	}

	drivers_log("[VIRTIO_GPU] display_init: "
		    "setting scanout\n");
	if (virtio_gpu_cmd_set_scanout(&st->hw, &st->vqs[VIRTIO_GPU_CONTROLQ],
		    VIRTIO_GPU_SCANOUT_ID, st->backing_resource_id, 0, 0,
		    st->width, st->height) != 0) {
		drivers_log("[VIRTIO_GPU] set scanout "
			    "failed\n");
		return (-1);
	}
	evr_boot_visibility_lost();

	drm_crtc_set_mode_geometry(st->width, st->height, st->pitch, st->bpp,
		0);

	drivers_log("[VIRTIO_GPU] display_init: "
		    "initial transfer+flush\n");
	if (virtio_gpu_cmd_transfer_to_host_2d(&st->hw,
		    &st->vqs[VIRTIO_GPU_CONTROLQ], st->backing_resource_id, 0,
		    0, st->width, st->height, 0) != 0) {
		drivers_log("[VIRTIO_GPU] initial "
			    "transfer failed\n");
		return (-1);
	}
	if (virtio_gpu_cmd_resource_flush(&st->hw,
		    &st->vqs[VIRTIO_GPU_CONTROLQ], st->backing_resource_id, 0,
		    0, st->width, st->height) != 0) {
		drivers_log("[VIRTIO_GPU] initial flush "
			    "failed\n");
		return (-1);
	}

	st->display_ready = 1;
	if (vgpu_emergency_prepare(st) != EVR_OK) {
		drivers_log("[VIRTIO_GPU] emergency scanout unavailable\n");
	}
	drivers_log("[VIRTIO_GPU] display ready\n");
	return (0);
}

void
drm_virtio_gpu_display_shutdown(void)
{
	virtio_gpu_state_t	*st;

	st = &g_state;
	if (!st->display_ready) {
		return;
	}
	if (vgpu_cursor_shutdown(st) != 0) {
		return;
	}

	virtio_gpu_cmd_set_scanout(&st->hw, &st->vqs[VIRTIO_GPU_CONTROLQ],
		VIRTIO_GPU_SCANOUT_ID, 0, 0, 0, 0, 0);

	virtio_gpu_cmd_detach_backing(&st->hw, &st->vqs[VIRTIO_GPU_CONTROLQ],
		st->backing_resource_id);
	virtio_gpu_cmd_resource_unref(&st->hw, &st->vqs[VIRTIO_GPU_CONTROLQ],
		st->backing_resource_id);

	dma_mem_free(&st->backing_mem);
	st->backing = NULL;
	st->backing_size = 0;

	st->display_ready = 0;
}

static int
vgpu_drm_probe(const void *boot_info)
{
	(void)boot_info;
	return (g_state.hw_ready ? 0 : -1);
}

static int
vgpu_drm_init(const void *boot_info)
{
	(void)boot_info;
	g_cursor_valid = 0;
	g_primary_fb_id = DRM_ID_NONE;
	return (drm_virtio_gpu_display_init());
}

static int
vgpu_drm_blit_full(const drm_framebuffer_t *src, u32 src_y)
{
	virtio_gpu_state_t	*st;
	u32			line_bytes, copy, y;

	st = &g_state;
	if (drm_framebuffer_check_region(src, 0, src_y,
	    src->width, src->height) != DRM_OK || src->height > st->height ||
	    (u64)st->pitch * src->height > st->backing_size) {
		return (-1);
	}
	line_bytes = src->width * (u32)(src->bpp / 8);
	copy = line_bytes < src->pitch ? line_bytes : src->pitch;
	if (copy > st->pitch) {
		copy = st->pitch;
	}
	for (y = 0; y < src->height; y++) {
		memcpy(st->backing + (u64)y * st->pitch,
			src->gem->data + ((u64)y + src_y) * src->pitch, copy);
	}
	return (0);
}

static int
vgpu_drm_blit_rect(const drm_framebuffer_t *src, u32 src_y, u32 x, u32 y, u32 w,
	u32 h)
{
	virtio_gpu_state_t	*st;
	u32			x2, y2, rw, rh, bpp_bytes;
	u32			src_line_bytes, ry;

	st = &g_state;
	if (x >= st->width || y >= st->height || w == 0 || h == 0) {
		return (0);
	}

	x2 = x + (w < st->width - x ? w : st->width - x);
	y2 = y + (h < st->height - y ? h : st->height - y);
	rw = x2 - x;
	rh = y2 - y;

	if (drm_framebuffer_check_region(src, x, (u64)y + src_y,
	    rw, rh) != DRM_OK ||
	    (u64)st->pitch * (y + rh) > st->backing_size) {
		return (-1);
	}
	bpp_bytes = (u32)(src->bpp / 8);
	src_line_bytes = rw * bpp_bytes;

	for (ry = 0; ry < rh; ry++) {
		memcpy(st->backing + (u64)(y + ry) * st->pitch +
				(u64)x * bpp_bytes,
			src->gem->data + ((u64)y + ry + src_y) * src->pitch +
				(u64)x * bpp_bytes,
			src_line_bytes);
	}

	return (0);
}

static void
vgpu_rect_include(u32 *x, u32 *y, u32 *w, u32 *h, int *valid, u32 rx, u32 ry,
	u32 rw, u32 rh)
{
	u32	x2, y2, rx2, ry2;

	if (rw == 0 || rh == 0) {
		return;
	}
	if (!*valid) {
		*x = rx;
		*y = ry;
		*w = rw;
		*h = rh;
		*valid = 1;
		return;
	}
	x2 = *x + *w;
	y2 = *y + *h;
	rx2 = rx + rw;
	ry2 = ry + rh;
	if (rx < *x) {
		*x = rx;
	}
	if (ry < *y) {
		*y = ry;
	}
	if (rx2 > x2) {
		x2 = rx2;
	}
	if (ry2 > y2) {
		y2 = ry2;
	}
	*w = x2 - *x;
	*h = y2 - *y;
}

/*
 * The part of a cursor image that lands inside the mode. A cursor hanging over
 * the left or top edge is normal, and the blend clips those pixels away, so
 * the rectangle that has to be flushed is the clipped one.
 */
static int
vgpu_cursor_clip(s32 x, s32 y, u32 w, u32 h, u32 *ox, u32 *oy, u32 *ow, u32 *oh)
{
	s32	x2, y2;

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
	if (x2 > (s32)g_state.width) {
		x2 = (s32)g_state.width;
	}
	if (y2 > (s32)g_state.height) {
		y2 = (s32)g_state.height;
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
vgpu_drm_flush_rect(u32 x, u32 y, u32 w, u32 h)
{
	virtio_gpu_state_t	*st;
	u64			offset;
	u32			x2, y2, rw, rh, bpp_bytes;

	st = &g_state;
	if (x >= st->width || y >= st->height || w == 0 || h == 0) {
		return (0);
	}
	x2 = x + (w < st->width - x ? w : st->width - x);
	y2 = y + (h < st->height - y ? h : st->height - y);
	rw = x2 - x;
	rh = y2 - y;
	bpp_bytes = (u32)(st->bpp / 8);
	offset = (u64)y * st->pitch + (u64)x * bpp_bytes;
	if (virtio_gpu_cmd_transfer_to_host_2d(&st->hw,
		    &st->vqs[VIRTIO_GPU_CONTROLQ], st->backing_resource_id, x,
		    y, rw, rh, offset) != 0) {
		return (-1);
	}
	if (virtio_gpu_cmd_resource_flush(&st->hw,
		    &st->vqs[VIRTIO_GPU_CONTROLQ], st->backing_resource_id, x,
		    y, rw, rh) != 0) {
		return (-1);
	}
	return (0);
}

static int
vgpu_drm_atomic_commit(const drm_kms_state_t *state)
{
	rapi_rect_t		cursor_dirty;
	drm_framebuffer_t	*src, *cursor;
	drm_id_t		fb_id, cursor_id;
	u32			dx, dy, dw, dh, cw, ch;
	u32			rcx, rcy, rcw, rch;
	s32			ccx, ccy;
	u32			src_y;
	int			dirty_valid, full_update, cursor_rect_valid;

	if (!state) {
		return (-1);
	}
	if (!g_state.display_ready) {
		return (-1);
	}
	fb_id = (drm_id_t)state->plane_props[0][DRM_PROP_PLANE_FB_ID];
	if (fb_id == DRM_ID_NONE) {
		if (vgpu_cursor_update(&g_state, NULL, 0, 0, 0) != 0) {
			return (-1);
		}
		memset(g_state.backing, 0, g_state.backing_size);
		if (vgpu_drm_flush_rect(0, 0, g_state.width, g_state.height) !=
			0) {
			return (-1);
		}
		g_primary_fb_id = DRM_ID_NONE;
		g_cursor_valid = 0;
		return (0);
	}
	src = drm_framebuffer_get(fb_id);
	if (!src || !src->gem || !src->gem->data) {
		return (-1);
	}
	if (src->width != g_state.width || src->height != g_state.height ||
		src->bpp != g_state.bpp) {
		return (-1);
	}
	if (state->plane_props[0][DRM_PROP_PLANE_SRC_Y] > 0xFFFFFFFFULL) {
		return (-1);
	}
	src_y = (u32)state->plane_props[0][DRM_PROP_PLANE_SRC_Y];
	if (drm_framebuffer_check_region(src, 0, src_y,
	    src->width, src->height) != DRM_OK) {
		return (-1);
	}

	dx = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_X];
	dy = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_Y];
	dw = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_W];
	dh = (u32)state->plane_props[0][DRM_PROP_PLANE_DIRTY_H];
	/* Clip before unioning rectangles; no addition of untrusted extents. */
	if (dx >= g_state.width || dy >= g_state.height) {
		dw = dh = 0;
	} else {
		if (dw > g_state.width - dx) {
			dw = g_state.width - dx;
		}
		if (dh > g_state.height - dy) {
			dh = g_state.height - dy;
		}
	}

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
				cursor_rect_valid = vgpu_cursor_clip(ccx, ccy,
					cw, ch, &rcx, &rcy, &rcw, &rch);
			}
		}
	}
	if (cursor == NULL ||
		(cw <= VGPU_CURSOR_SIZE && ch <= VGPU_CURSOR_SIZE)) {
		if (vgpu_cursor_update(&g_state, cursor, ccx, ccy,
			    state->plane_count > 1 &&
				    state->plane_props
						    [1]
						    [DRM_PROP_PLANE_DIRTY_W] !=
					    0) != 0) {
			return (-1);
		}
		cursor = NULL;
		cursor_rect_valid = 0;
	} else if (vgpu_cursor_update(&g_state, NULL, 0, 0, 0) != 0) {
		return (-1);
	}

	dirty_valid = 0;
	full_update = (fb_id != g_primary_fb_id || src_y != g_primary_src_y);
	if (!full_update && dw > 0 && dh > 0) {
		vgpu_rect_include(&dx, &dy, &dw, &dh, &dirty_valid, dx, dy, dw,
			dh);
	}
	if (!full_update && g_cursor_valid) {
		vgpu_rect_include(&dx, &dy, &dw, &dh, &dirty_valid, g_cursor_x,
			g_cursor_y, g_cursor_w, g_cursor_h);
	}
	if (!full_update && cursor_rect_valid) {
		vgpu_rect_include(&dx, &dy, &dw, &dh, &dirty_valid, rcx, rcy,
			rcw, rch);
	}

	if (!full_update && dirty_valid) {
		if (vgpu_drm_blit_rect(src, src_y, dx, dy, dw, dh) != 0) {
			return (-1);
		}
	} else if (full_update) {
		if (vgpu_drm_blit_full(src, src_y) != 0) {
			return (-1);
		}
		dx = 0;
		dy = 0;
		dw = g_state.width;
		dh = g_state.height;
		dirty_valid = 1;
	} else {
		return (0);
	}

	if (cursor) {
		if (rapi_blend_argb32_to_raw(cursor, g_state.backing,
			    g_state.pitch, (u8)g_state.bpp, g_state.width,
			    g_state.height, ccx, ccy,
			    &cursor_dirty) != DRM_OK) {
			return (-1);
		}
		if (cursor_dirty.width == 0 || cursor_dirty.height == 0) {
			g_cursor_valid = 0;
		} else {
			vgpu_rect_include(&dx, &dy, &dw, &dh, &dirty_valid,
				cursor_dirty.x, cursor_dirty.y,
				cursor_dirty.width, cursor_dirty.height);
			g_cursor_valid = 1;
			g_cursor_x = cursor_dirty.x;
			g_cursor_y = cursor_dirty.y;
			g_cursor_w = cursor_dirty.width;
			g_cursor_h = cursor_dirty.height;
		}
	} else {
		g_cursor_valid = 0;
	}

	if (vgpu_drm_flush_rect(dx, dy, dw, dh) != 0) {
		return (-1);
	}
	g_primary_fb_id = fb_id;
	g_primary_src_y = src_y;
	return (0);
}

/*
 * Report display modes.  The host's EDID is authoritative when it exists:
 * it names the monitor's native timing and every mode the monitor states.
 * A host without EDID leaves the guest to pick, and then this driver offers
 * the sizes it can allocate.
 */
static int
vgpu_drm_get_modes(drm_mode_t *modes, u32 max_modes, u32 *count)
{
	virtio_gpu_resp_edid_t	edid;
	u32			n, i, preferred;

	if (!modes || !count) {
		return (DRM_ERR_INVAL);
	}
	*count = 0;
	if (!g_state.hw_ready || max_modes == 0) {
		return (DRM_ERR_NODEV);
	}

	n = 0;
	memset(&edid, 0, sizeof(edid));
	if (virtio_gpu_cmd_get_edid(&g_state.hw,
		    &g_state.vqs[VIRTIO_GPU_CONTROLQ], VIRTIO_GPU_SCANOUT_ID,
		    &edid) == 0 &&
		edid.size >= 128) {
		preferred = 0;
		n = drm_edid_parse(edid.edid, edid.size, modes, max_modes,
			&preferred);
		if (n > 0) {
			drivers_log("[VIRTIO_GPU] EDID: %u mode(s), "
				    "native %ux%u\n",
				n, modes[preferred].width,
				modes[preferred].height);
		}
	}

	/*
	 * A 2D resource is plain guest memory and the host scales it to the
	 * scanout, so this driver can drive more sizes than a monitor's
	 * timing list names.  Offer them after the EDID modes: the monitor's
	 * timings stay authoritative for AutoResize, and a configured size
	 * (SYSTEM\Drm.Screen Width/Height) can still select one of these.
	 */
	for (i = 0; i < sizeof(g_virtio_gpu_modes) /
				    sizeof(g_virtio_gpu_modes[0]) &&
		    n < max_modes;
		i++) {
		memset(&modes[n], 0, sizeof(modes[n]));
		modes[n].width = g_virtio_gpu_modes[i].width;
		modes[n].height = g_virtio_gpu_modes[i].height;
		modes[n].refresh = g_virtio_gpu_modes[i].refresh;
		n++;
	}
	*count = n;
	return (DRM_OK);
}

/*
 * Program a new scanout size: tear the current resource down completely and
 * build a new one.  The framebuffer that userspace had bound to the plane
 * no longer matches the mode; the atomic commit path rejects it until its
 * owner supplies a matching one.
 */
static int
vgpu_drm_set_mode(u32 width, u32 height)
{
	virtio_gpu_state_t	*st;
	u32			old_w, old_h;

	st = &g_state;
	if (!st->display_ready) {
		return (DRM_ERR_NODEV);
	}
	if (width < VIRTIO_GPU_MIN_W || height < VIRTIO_GPU_MIN_H ||
		width > VIRTIO_GPU_MAX_W || height > VIRTIO_GPU_MAX_H) {
		return (DRM_ERR_RANGE);
	}
	if (width == st->width && height == st->height) {
		return (DRM_OK);
	}

	old_w = st->width;
	old_h = st->height;
	drm_virtio_gpu_display_shutdown();
	if (st->display_ready) {
		return (DRM_ERR_NODEV);
	}

	st->width = width;
	st->height = height;
	st->pitch = width * (VIRTIO_GPU_BPP / 8);
	st->bpp = VIRTIO_GPU_BPP;
	g_primary_fb_id = DRM_ID_NONE;
	g_cursor_valid = 0;

	drivers_log("[VIRTIO_GPU] set mode %ux%u\n", width, height);
	if (drm_virtio_gpu_display_init() != 0) {
		drivers_log("[VIRTIO_GPU] set mode failed, rolling back "
			    "to %ux%u\n",
			old_w, old_h);
		st->width = old_w;
		st->height = old_h;
		st->pitch = old_w * (VIRTIO_GPU_BPP / 8);
		(void)drm_virtio_gpu_display_init();
		return (DRM_ERR_NODEV);
	}
	return (DRM_OK);
}

static void
vgpu_drm_shutdown(void)
{
	drm_virtio_gpu_display_shutdown();
}

static int
vgpu_drm_is_visible(void)
{
	return (g_state.display_ready);
}

static const drm_driver_t g_virtio_gpu_driver = {
	.name		= "virtio-gpu",
	.priority	= 50,
	.flags		= DRM_DRIVER_F_MODESET,
	.probe		= vgpu_drm_probe,
	.init		= vgpu_drm_init,
	.atomic_commit	= vgpu_drm_atomic_commit,
	.get_modes	= vgpu_drm_get_modes,
	.set_mode	= vgpu_drm_set_mode,
	.is_visible = vgpu_drm_is_visible,
	.shutdown	= vgpu_drm_shutdown,
};

static const drm_driver_t *
virtio_gpu_drm_driver_get_internal(void)
{
	return (&g_virtio_gpu_driver);
}

const drm_driver_t *
drm_virtio_gpu_driver_get(void)
{
	return (virtio_gpu_drm_driver_get_internal());
}
