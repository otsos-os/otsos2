/* !DEFINES!
$define %type vt_config as validated tablet capabilities
$define %type vt_report as staged SYN_REPORT input state
$define %type vt_queue as virtqueue and owned event buffers
$define %type vt_info as versioned device information and counters
$define %type vt_state as per-device transport and lifecycle state
$define %func vt_irq_save as function with args void
$define %func vt_irq_restore as procedure with args flags
$define %func vt_config_read as function with args state
$define %func vt_bit as function with args bitmap, code
$define %func vt_report_reset as procedure with args report
$define %func vt_event_apply as procedure with args state, event
$define %func vt_report_release as procedure with args state
$define %func vt_queues_create as function with args state
$define %func vt_queues_destroy as procedure with args state
$define %func vt_queues_drain as function with args state
$define %func vt_status_submit as function with args state, event
$define %func vt_transport_start as function with args state
$define %func vt_transport_stop as function with args state
$define %func vt_transport_service as procedure with args state
*/
/* !SPACE!
$space %export vt_irq_save, vt_irq_restore
$space %export vt_config_read, vt_bit
$space %export vt_report_reset, vt_event_apply, vt_report_release
$space %export vt_queues_create, vt_queues_destroy, vt_queues_drain
$space %export vt_status_submit
$space %export vt_transport_start, vt_transport_stop, vt_transport_service
*/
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

#ifndef VIRTIO_TABLET_H
#define VIRTIO_TABLET_H

#include "protocol.h"
#include <kernel/drivers/virtio/virtio_pci.h>
#include <kernel/drivers/virtio/virtio_queue.h>
#include <kernel/drivers/newbus/newbus.h>

struct vt_config {
	struct vt_absinfo axes[2];
	struct vt_devids ids;
	char name[129], serial[129];
	u8 properties[VT_BITMAP_SIZE];
	u8 events[VT_EVENT_TYPES][VT_BITMAP_SIZE];
};

struct vt_report {
	s32 x, y, published_x, published_y, wheel;
	u32 buttons, published_buttons, seen;
	u8 keys[VT_BITMAP_SIZE];
	int valid, dropping, lost;
};

struct vt_queue {
	virtio_vq_t vq;
	dma_mem_t mem;
	u8 posted[VT_QUEUE_MAX];
};

/* Read the newbus "tablet" interface for this versioned snapshot. */
struct vt_info {
	u64 events, reports, malformed, dropped, resets;
	u64 status_sent, status_completed;
	struct vt_absinfo axes[2];
	struct vt_devids ids;
	u32 version, size, ready, interrupt_mode;
	char name[129], serial[129];
};

struct vt_state {
	virtio_hw_t hw;
	struct vt_config config;
	struct vt_report report;
	struct vt_queue queues[2];
	struct vt_info info;
	device_t dev;
	resource_t *irq_res;
	void *irq_cookie, *poll_cookie;
	u64 next_retry;
	u16 saved_command;
	u8 generation;
	int ready, fault, config_pending, suspended;
	int iface_registered, transport_initialized, reset_confirmed;
};

/* Mask local interrupts before acquiring the kernel lock. */
static inline u64
vt_irq_save(void)
{
	u64 flags;

	__asm__ volatile("pushfq; popq %0; cli" : "=r"(flags) :: "memory");
	return (flags);
}

static inline void
vt_irq_restore(u64 flags)
{
	if (flags & 0x200) {
		__asm__ volatile("sti" ::: "memory");
	}
}

int vt_config_read(struct vt_state *st);
int vt_bit(const u8 *bitmap, u16 code);
void vt_report_reset(struct vt_report *report);
void vt_event_apply(struct vt_state *st, const struct vt_event *event);
void vt_report_release(struct vt_state *st);
int vt_queues_create(struct vt_state *st);
void vt_queues_destroy(struct vt_state *st);
int vt_queues_drain(struct vt_state *st);
int vt_status_submit(struct vt_state *st, const struct vt_event *event);
int vt_transport_start(struct vt_state *st);
int vt_transport_stop(struct vt_state *st);
void vt_transport_service(struct vt_state *st);

#endif
