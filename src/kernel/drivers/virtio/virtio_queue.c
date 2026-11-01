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
$define %type virtq_desc_t as packed struct with descriptor entry
$define %type virtq_avail_t as packed struct with available ring header
$define %type virtq_used_t as packed struct with used ring header
$define %type virtio_vq_t as struct with virtqueue runtime state
$define %type virtio_hw_t as struct with resolved transport state
$define %type dma_mem_t as struct with a coherent device-visible allocation

$define %func desc_table_size as function with args u16 qsize
$define %func avail_ring_size as function with args u16 qsize
$define %func used_ring_size as function with args u16 qsize
$define %func virtio_vq_create as function with args virtio_vq_t *vq,
	virtio_hw_t *hw, u16 queue_size
$define %func virtio_vq_destroy as procedure with args virtio_vq_t *vq
$define %func virtio_vq_bind as procedure with args virtio_vq_t *vq, virtio_hw_t
	*hw, u16 queue_index
$define %func virtio_vq_is_reserved as function with args const virtio_vq_t *vq,
	u16 index
$define %func virtio_vq_alloc_chain as function with args virtio_vq_t *vq, u16 n
$define %func virtio_vq_reserve_chain as function with args virtio_vq_t *vq, u16
	n
$define %func virtio_vq_set_desc as procedure with args virtio_vq_t *vq, u16
	idx, u64 addr, u32 len, u16 flags, u16 next_idx
$define %func virtio_vq_kick as procedure with args virtio_vq_t *vq, u16
	head_idx
$define %func virtio_vq_poll as function with args virtio_vq_t *vq
$define %func virtio_vq_poll_used as function with args virtio_vq_t *vq, u32
	*len
$define %func virtio_vq_pop_used as function with args virtio_vq_t *vq, u32 *len
$define %func virtio_vq_free_chain as procedure with args virtio_vq_t *vq, u16
	head_idx
$define %func virtio_vq_send_recv as function with args virtio_vq_t *vq, const
	void *cmd, u32 cmd_size, void *resp, u32 resp_size

*/

/* !SPACE!

$space %internal desc_table_size
$space %internal avail_ring_size
$space %internal used_ring_size
$space %export virtio_vq_create
$space %export virtio_vq_destroy
$space %export virtio_vq_bind
$space %export virtio_vq_is_reserved
$space %export virtio_vq_alloc_chain
$space %export virtio_vq_reserve_chain
$space %export virtio_vq_set_desc
$space %export virtio_vq_kick
$space %export virtio_vq_poll
$space %export virtio_vq_poll_used
$space %export virtio_vq_pop_used
$space %export virtio_vq_free_chain
$space %export virtio_vq_send_recv

*/

#include <kernel/drivers/virtio/virtio_queue.h>
#include <kernel/drivers/virtio/virtio_hw.h>
#include <kernel/mm/dma/dma.h>
#include <kernel/mm/vm/vm_page.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define	VIRTIO_VQ_POLL_LIMIT	2000000

static u32
desc_table_size(u16 qsize)
{
	return ((u32)qsize * sizeof(virtq_desc_t));
}

static u32
avail_ring_size(u16 qsize)
{
	return (sizeof(u16) * 2 + (u32)qsize * sizeof(u16));
}

static u32
used_ring_size(u16 qsize)
{
	return (sizeof(u16) * 2 + (u32)qsize * sizeof(virtq_used_elem_t));
}

int
virtio_vq_create(virtio_vq_t *vq, virtio_hw_t *hw, u16 queue_size)
{
	void	*mem;
	u64	mem_phys;
	u32	desc_sz, avail_sz, used_sz, total, offset;
	u16	i;

	if (!vq || !hw || queue_size == 0) {
		return (-1);
	}
	if (hw->ring_tag == NULL || hw->buf_tag == NULL) {
		drivers_log("[VIRTQ] transport has no DMA tags\n");
		return (-1);
	}

	memset(vq, 0, sizeof(*vq));

	desc_sz = desc_table_size(queue_size);
	avail_sz = avail_ring_size(queue_size);
	used_sz = used_ring_size(queue_size);

	total = desc_sz + 16 + avail_sz + PAGE_SIZE + used_sz;
	total = (total + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);

	if (dma_mem_alloc(hw->ring_tag, total, 0, &vq->ring_mem) != 0) {
		drivers_log("[VIRTQ] ring alloc failed (%u bytes)\n", total);
		return (-1);
	}
	mem = vq->ring_mem.virt;
	mem_phys = vq->ring_mem.phys;

	offset = 0;

	vq->desc = (virtq_desc_t *)((u8 *)mem + offset);
	vq->phys_desc = mem_phys + offset;
	offset += (desc_sz + 15) & ~15u;

	vq->avail = (virtq_avail_t *)((u8 *)mem + offset);
	vq->phys_avail = mem_phys + offset;
	offset = (offset + avail_sz + PAGE_SIZE - 1) & ~((u32)PAGE_SIZE - 1);

	vq->used = (virtq_used_t *)((u8 *)mem + offset);
	vq->phys_used = mem_phys + offset;

	vq->size = queue_size;
	vq->backing = mem;
	vq->backing_size = total;
	vq->hw = hw;

	if (dma_mem_alloc(hw->buf_tag, PAGE_SIZE, 0, &vq->cmd_mem) != 0 ||
		dma_mem_alloc(hw->buf_tag, PAGE_SIZE, 0, &vq->resp_mem) != 0) {
		drivers_log("[VIRTQ] DMA scratch alloc "
			    "failed\n");
		dma_mem_free(&vq->resp_mem);
		dma_mem_free(&vq->cmd_mem);
		dma_mem_free(&vq->ring_mem);
		memset(vq, 0, sizeof(*vq));
		return (-1);
	}
	vq->dma_cmd = vq->cmd_mem.virt;
	vq->dma_resp = vq->resp_mem.virt;
	vq->dma_cmd_phys = vq->cmd_mem.phys;
	vq->dma_resp_phys = vq->resp_mem.phys;

	for (i = 0; i < queue_size; i++) {
		vq->desc[i].next = (i + 1 < queue_size) ? (u16)(i + 1) : 0;
	}
	vq->free_head = 0;
	vq->num_free = queue_size;
	vq->avail_idx = 0;
	vq->used_idx = 0;

	return (0);
}

void
virtio_vq_destroy(virtio_vq_t *vq)
{
	if (!vq || !vq->backing) {
		return;
	}
	dma_mem_free(&vq->resp_mem);
	dma_mem_free(&vq->cmd_mem);
	dma_mem_free(&vq->ring_mem);
	memset(vq, 0, sizeof(*vq));
}

void
virtio_vq_bind(virtio_vq_t *vq, virtio_hw_t *hw, u16 queue_index)
{
	if (!vq) {
		return;
	}
	vq->hw = hw;
	vq->queue_index = queue_index;
}

int
virtio_vq_is_reserved(const virtio_vq_t *vq, u16 index)
{
	u16 current, i;

	if (vq == NULL || vq->reserved_count == 0 || vq->desc == NULL) {
		return (0);
	}
	current = vq->reserved_head;
	for (i = 0; i < vq->reserved_count && current < vq->size; i++) {
		if (current == index) {
			return (1);
		}
		current = vq->desc[current].next;
	}
	return (0);
}

u16
virtio_vq_alloc_chain(virtio_vq_t *vq, u16 n)
{
	u16 head, current, i;

	if (vq == NULL || vq->desc == NULL || n == 0 || vq->num_free < n ||
		vq->reserved_count > vq->size ||
		vq->num_free > vq->size - vq->reserved_count) {
		return ((u16)-1);
	}
	head = vq->free_head;
	current = head;
	for (i = 0; i < n; i++) {
		if (current >= vq->size || virtio_vq_is_reserved(vq, current)) {
			return ((u16)-1);
		}
		current = vq->desc[current].next;
	}
	vq->free_head = current;
	vq->num_free -= n;
	return (head);
}

u16
virtio_vq_reserve_chain(virtio_vq_t *vq, u16 n)
{
	u16 head, current, next, i;

	if (vq == NULL || vq->reserved_count != 0 || n == 0 || vq->size < 2 ||
		n > vq->size - 2 || vq->num_free != vq->size) {
		return ((u16)-1);
	}
	head = virtio_vq_alloc_chain(vq, n);
	if (head == (u16)-1) {
		return ((u16)-1);
	}
	current = head;
	for (i = 0; i < n; i++) {
		next = vq->desc[current].next;
		vq->desc[current].flags = i + 1 < n ? VIRTQ_DESC_F_NEXT : 0;
		if (i + 1 == n) {
			vq->desc[current].next = 0;
		}
		current = next;
	}
	vq->reserved_head = head;
	vq->reserved_count = n;
	return (head);
}

void
virtio_vq_set_desc(virtio_vq_t *vq, u16 idx, u64 addr, u32 len, u16 flags,
	u16 next_idx)
{
	if (!vq || idx >= vq->size) {
		return;
	}
	vq->desc[idx].addr = addr;
	vq->desc[idx].len = len;
	vq->desc[idx].flags = flags;
	vq->desc[idx].next = next_idx;
}

void
virtio_vq_kick(virtio_vq_t *vq, u16 head_idx)
{
	u16	avail_pos;

	if (!vq) {
		return;
	}
	avail_pos = vq->avail_idx % vq->size;
	vq->avail->ring[avail_pos] = head_idx;
	__asm__ volatile("" ::: "memory");
	vq->avail->idx = vq->avail_idx + 1;
	__asm__ volatile("" ::: "memory");
	vq->avail_idx++;
}

u16
virtio_vq_poll(virtio_vq_t *vq)
{
	return (virtio_vq_poll_used(vq, NULL));
}

u16
virtio_vq_poll_used(virtio_vq_t *vq, u32 *len)
{
	u64	i;
	u16	used_pos, head;

	if (!vq) {
		return ((u16)-1);
	}
	for (i = 0; i < VIRTIO_VQ_POLL_LIMIT; i++) {
		__asm__ volatile("" ::: "memory");
		if (vq->used->idx != vq->used_idx) {
			used_pos = vq->used_idx % vq->size;
			head = (u16)vq->used->ring[used_pos].id;
			if (head >= vq->size ||
				virtio_vq_is_reserved(vq, head)) {
				drivers_log(
					"[VIRTQ] invalid used descriptor %u\n",
					head);
				if (!virtio_vq_is_reserved(vq, head)) {
					vq->used_idx++;
				}
				return ((u16)-1);
			}
			if (len) {
				*len = vq->used->ring[used_pos].len;
			}
			vq->used_idx++;
			return (head);
		}
		__asm__ volatile("pause");
	}
	return ((u16)-1);
}

u16
virtio_vq_pop_used(virtio_vq_t *vq, u32 *len)
{
	u16	used_pos, head;

	if (!vq || vq->used->idx == vq->used_idx) {
		return ((u16)-1);
	}
	__asm__ volatile("" ::: "memory");
	used_pos = vq->used_idx % vq->size;
	head = (u16)vq->used->ring[used_pos].id;
	if (head >= vq->size || virtio_vq_is_reserved(vq, head)) {
		drivers_log("[VIRTQ] invalid used descriptor %u\n", head);
		if (!virtio_vq_is_reserved(vq, head)) {
			vq->used_idx++;
		}
		return ((u16)-1);
	}
	if (len) {
		*len = vq->used->ring[used_pos].len;
	}
	vq->used_idx++;
	return (head);
}

void
virtio_vq_free_chain(virtio_vq_t *vq, u16 head_idx)
{
	u16 index, flags, next, count;

	if (vq == NULL || head_idx >= vq->size ||
		virtio_vq_is_reserved(vq, head_idx)) {
		return;
	}
	/* Validate the entire chain before mutating the existing free list. */
	index = head_idx;
	count = 0;
	for (;;) {
		if (index >= vq->size || count >= vq->size ||
			virtio_vq_is_reserved(vq, index)) {
			return;
		}
		count++;
		if ((vq->desc[index].flags & VIRTQ_DESC_F_NEXT) == 0) {
			break;
		}
		index = vq->desc[index].next;
	}
	if ((u32)vq->num_free + count + vq->reserved_count > vq->size) {
		return;
	}
	index = head_idx;
	for (;;) {
		flags = vq->desc[index].flags;
		next = vq->desc[index].next;
		vq->desc[index].next = vq->free_head;
		vq->desc[index].flags = 0;
		vq->desc[index].addr = 0;
		vq->desc[index].len = 0;
		vq->free_head = index;
		vq->num_free++;
		if ((flags & VIRTQ_DESC_F_NEXT) == 0) {
			break;
		}
		index = next;
	}
}

int
virtio_vq_send_recv(virtio_vq_t *vq, const void *cmd, u32 cmd_size, void *resp,
	u32 resp_size)
{
	u16	head, desc_cmd, desc_resp, used_head;

	if (!vq || !cmd || !resp || cmd_size == 0 || resp_size == 0) {
		return (-1);
	}
	if (cmd_size > PAGE_SIZE || resp_size > PAGE_SIZE) {
		drivers_log("[VIRTQ] cmd/resp too large: "
			    "cmd=%u resp=%u\n",
			cmd_size, resp_size);
		return (-1);
	}

	if ((u32)vq->num_free + vq->reserved_count != vq->size ||
		vq->num_free < 2) {
		drivers_log("[VIRTQ] not enough free "
			    "descriptors\n");
		return (-1);
	}

	head = virtio_vq_alloc_chain(vq, 2);
	if (head == (u16)-1) {
		return (-1);
	}

	memcpy(vq->dma_cmd, cmd, cmd_size);
	memset(vq->dma_resp, 0, resp_size);

	desc_cmd = head;
	desc_resp = vq->desc[head].next;

	virtio_vq_set_desc(vq, desc_cmd, vq->dma_cmd_phys, cmd_size,
		VIRTQ_DESC_F_NEXT, desc_resp);
	virtio_vq_set_desc(vq, desc_resp, vq->dma_resp_phys, resp_size,
		VIRTQ_DESC_F_WRITE, 0);

	__asm__ volatile("" ::: "memory");

	virtio_vq_kick(vq, head);

	if (vq->hw) {
		virtio_hw_notify_queue(vq->hw, vq->queue_index);
	}

	used_head = virtio_vq_poll(vq);
	if (used_head == (u16)-1) {
		drivers_log("[VIRTQ] timeout: cmd_size=%u "
			    "avail_idx=%u used_idx=%u used->idx=%u\n",
			cmd_size, vq->avail_idx, vq->used_idx, vq->used->idx);
		/* Host may still access the shared command and response DMA. */
		return (-1);
	}
	if (used_head != head) {
		drivers_log("[VIRTQ] unexpected completion %u, expected %u\n",
			used_head, head);
		return (-1);
	}

	memcpy(resp, vq->dma_resp, resp_size);

	virtio_vq_free_chain(vq, used_head);
	return (0);
}
