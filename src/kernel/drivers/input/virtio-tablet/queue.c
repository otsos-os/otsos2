/* !DEFINES!

$define %func vt_queue_create as function with args struct vt_state *st, u16
	index
$define %func vt_post_event as function with args struct vt_queue *queue
$define %func vt_queues_create as function with args struct vt_state *st
$define %func vt_queues_destroy as procedure with args struct vt_state *st
$define %func vt_pop as function with args struct vt_queue *queue, u16 *head,
	u32 *length
$define %func vt_queues_drain as function with args struct vt_state *st
$define %func vt_status_submit as function with args struct vt_state *st, const
	struct vt_event *event

*/

/* !SPACE!

$space %internal vt_queue_create
$space %internal vt_post_event
$space %export vt_queues_create
$space %export vt_queues_destroy
$space %internal vt_pop
$space %export vt_queues_drain
$space %export vt_status_submit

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

#include "tablet.h"
#include <kernel/api/errno.h>

static int
vt_queue_create(struct vt_state *st, u16 index)
{
	struct vt_queue *queue;
	u16 size;

	queue = &st->queues[index];
	virtio_hw_select_queue(&st->hw, index);
	size = virtio_hw_get_queue_size(&st->hw);
	if (size < 4 || (size & (size - 1)) != 0) {
		return (-1);
	}
	if (size > VT_QUEUE_MAX) {
		size = VT_QUEUE_MAX;
	}
	if (virtio_vq_create(&queue->vq, &st->hw, size) != 0 ||
		dma_mem_alloc(st->hw.buf_tag,
			(u64)size * sizeof(struct vt_event), 0,
			&queue->mem) != 0) {
		return (-1);
	}
	virtio_vq_bind(&queue->vq, &st->hw, index);
	virtio_hw_set_queue_size(&st->hw, size);
	virtio_hw_set_queue_desc(&st->hw, queue->vq.phys_desc);
	virtio_hw_set_queue_driver(&st->hw, queue->vq.phys_avail);
	virtio_hw_set_queue_device(&st->hw, queue->vq.phys_used);
	virtio_hw_enable_queue(&st->hw);
	return (0);
}

static int
vt_post_event(struct vt_queue *queue)
{
	u16 head;

	head = virtio_vq_alloc_chain(&queue->vq, 1);
	if (head == (u16)-1 || queue->posted[head]) {
		return (-1);
	}
	virtio_vq_set_desc(&queue->vq, head,
		queue->mem.phys + (u64)head * sizeof(struct vt_event),
		sizeof(struct vt_event), VIRTQ_DESC_F_WRITE, 0);
	queue->posted[head] = 1;
	virtio_vq_kick(&queue->vq, head);
	return (0);
}

int
vt_queues_create(struct vt_state *st)
{
	u16 i;

	if (virtio_hw_get_num_queues(&st->hw) < 2 ||
		vt_queue_create(st, VT_EVENTQ) != 0 ||
		vt_queue_create(st, VT_STATUSQ) != 0) {
		return (-1);
	}
	for (i = 0; i < st->queues[VT_EVENTQ].vq.size; i++) {
		if (vt_post_event(&st->queues[VT_EVENTQ]) != 0) {
			return (-1);
		}
	}
	return (0);
}

void
vt_queues_destroy(struct vt_state *st)
{
	u32 i;

	/* Only the confirmed device reset permits releasing posted DMA. */
	if (!st->reset_confirmed) {
		return;
	}
	for (i = 0; i < 2; i++) {
		virtio_vq_destroy(&st->queues[i].vq);
		dma_mem_free(&st->queues[i].mem);
		memset(st->queues[i].posted, 0, sizeof(st->queues[i].posted));
	}
}

static int
vt_pop(struct vt_queue *queue, u16 *head, u32 *length)
{
	virtio_vq_t *vq;
	virtq_used_elem_t used;
	u16 available;

	vq = &queue->vq;
	available = (u16)(vq->used->idx - vq->used_idx);
	if (available == 0) {
		return (0);
	}
	if (available > vq->size) {
		return (-1);
	}
	/* Acquire the device's entries and payload after observing used.idx. */
	__asm__ volatile("lfence" ::: "memory");
	used = vq->used->ring[vq->used_idx % vq->size];
	if (used.id >= vq->size || !queue->posted[used.id]) {
		return (-1);
	}
	*head = (u16)used.id;
	*length = used.len;
	queue->posted[used.id] = 0;
	vq->used_idx++;
	return (1);
}

int
vt_queues_drain(struct vt_state *st)
{
	struct vt_event event;
	struct vt_queue *queue;
	u32 length, budget, completed;
	int result, notify;
	u16 head;

	queue = &st->queues[VT_EVENTQ];
	notify = 0;
	/* Do not reuse an event descriptor while validating this batch. */
	__asm__ volatile("" ::: "memory");
	completed = (u16)(queue->vq.used->idx - queue->vq.used_idx);
	if (completed > queue->vq.size) {
		return (-1);
	}
	for (budget = 0; budget < completed; budget++) {
		result = vt_pop(queue, &head, &length);
		if (result < 0) {
			return (-1);
		}
		if (result == 0) {
			break;
		}
		if (length != sizeof(event)) {
			st->info.malformed++;
			return (-1);
		}
		memcpy(&event,
			(u8 *)queue->mem.virt + (u64)head * sizeof(event),
			sizeof(event));
		vt_event_apply(st, &event);
		virtio_vq_free_chain(&queue->vq, head);
		notify = 1;
	}
	for (budget = 0; budget < completed; budget++) {
		if (vt_post_event(queue) != 0) {
			return (-1);
		}
	}
	if (notify) {
		__asm__ volatile("sfence" ::: "memory");
		virtio_hw_notify_queue(&st->hw, VT_EVENTQ);
	}
	queue = &st->queues[VT_STATUSQ];
	for (budget = 0; budget < queue->vq.size; budget++) {
		result = vt_pop(queue, &head, &length);
		if (result < 0 || (result > 0 && length > sizeof(event))) {
			return (-1);
		}
		if (result == 0) {
			break;
		}
		virtio_vq_free_chain(&queue->vq, head);
		st->info.status_completed++;
	}
	return (0);
}

int
vt_status_submit(struct vt_state *st, const struct vt_event *event)
{
	struct vt_queue *queue;
	u16 head;

	if (!st->ready) {
		return (-API_ERR_NO_DEVICE);
	}
	if ((event->type != VT_EV_LED && event->type != VT_EV_SND) ||
		event->value < 0 || event->type >= VT_EVENT_TYPES ||
		!vt_bit(st->config.events[event->type], event->code)) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	queue = &st->queues[VT_STATUSQ];
	head = virtio_vq_alloc_chain(&queue->vq, 1);
	if (head == (u16)-1) {
		return (-API_ERR_RETRY);
	}
	memcpy((u8 *)queue->mem.virt + (u64)head * sizeof(*event), event,
		sizeof(*event));
	virtio_vq_set_desc(&queue->vq, head,
		queue->mem.phys + (u64)head * sizeof(*event), sizeof(*event), 0,
		0);
	queue->posted[head] = 1;
	virtio_vq_kick(&queue->vq, head);
	__asm__ volatile("sfence" ::: "memory");
	virtio_hw_notify_queue(&st->hw, VT_STATUSQ);
	st->info.status_sent++;
	return (0);
}
