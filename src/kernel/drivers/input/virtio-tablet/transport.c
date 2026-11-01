/* !DEFINES!
$define %func vt_interrupt as function with args state
$define %func vt_interrupt_remove as procedure with args state
$define %func vt_interrupt_setup as function with args state
$define %func vt_transport_start as function with args state
$define %func vt_transport_stop as function with args state
$define %func vt_transport_service as procedure with args state
*/
/* !SPACE!
$space %internal vt_interrupt, vt_interrupt_remove, vt_interrupt_setup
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

#include "tablet.h"
#include <kernel/drivers/timer.h>
#include <kernel/smp/smp.h>
#include <mlibc/stdio.h>

#define VT_RESET_LIMIT 200000

static int
vt_interrupt(void *arg)
{
	struct vt_state *st;
	u64 flags;
	u8 isr;

	st = arg;
	flags = vt_irq_save();
	smp_lock();
	if (!st->ready) {
		smp_unlock();
		vt_irq_restore(flags);
		return (1);
	}
	isr = virtio_hw_read_isr(&st->hw);
	if (st->info.interrupt_mode != 2 && isr == 0) {
		smp_unlock();
		vt_irq_restore(flags);
		return (1);
	}
	if (isr & 2) {
		st->config_pending = 1;
	}
	if (vt_queues_drain(st) != 0) {
		st->fault = 1;
	}
	smp_unlock();
	vt_irq_restore(flags);
	return (0);
}

static void
vt_interrupt_remove(struct vt_state *st)
{
	if (st->irq_cookie != NULL) {
		bus_teardown_intr(st->dev, bus_intr_resource(st->irq_cookie),
		    st->irq_cookie);
		st->irq_cookie = NULL;
	}
	if (st->irq_res != NULL) {
		bus_release_resource(st->dev, SYS_RES_IRQ, st->irq_res->rid,
		    st->irq_res);
		st->irq_res = NULL;
	}
	st->info.interrupt_mode = 0;
}

static int
vt_interrupt_setup(struct vt_state *st)
{
	pci_device_t *pdev;
	u32 index;
	int rid;

	pdev = st->hw.pci_dev;
	if (pci_msix_supported(pdev) && pci_msix_policy_enabled()) {
		rid = PCI_MSI_RID;
		st->irq_res = bus_alloc_resource_any(st->dev, SYS_RES_IRQ,
		    &rid, RF_ACTIVE);
		if (st->irq_res != NULL && bus_setup_intr(st->dev,
		    st->irq_res, vt_interrupt, st, &st->irq_cookie) == 0) {
			if (bus_intr_is_msi(st->irq_cookie) && pdev->msix_live) {
				if (virtio_hw_set_config_vector(&st->hw, 0) != 0) {
					return (-1);
				}
				for (index = 0; index < 2; index++) {
					virtio_hw_select_queue(&st->hw, (u16)index);
					if (virtio_hw_set_queue_vector(&st->hw,
					    0) != 0) {
						return (-1);
					}
				}
				st->info.interrupt_mode = 2;
				return (0);
			}
		}
		vt_interrupt_remove(st);
	}
	/* All queue/config interrupts share the device's normal INTx line. */
	rid = 0;
	st->irq_res = bus_alloc_resource_any(st->dev, SYS_RES_IRQ, &rid,
	    RF_ACTIVE | RF_SHAREABLE);
	if (st->irq_res != NULL && bus_setup_intr(st->dev, st->irq_res,
	    vt_interrupt, st, &st->irq_cookie) == 0) {
		st->info.interrupt_mode = 1;
	} else {
		vt_interrupt_remove(st);
	}
	/* Newbus timer polling remains available without a usable IRQ. */
	return (0);
}

int
vt_transport_stop(struct vt_state *st)
{
	pci_device_t *pdev;
	u32 attempt;

	st->ready = 0;
	st->info.ready = 0;
	vt_report_release(st);
	if (!st->transport_initialized) {
		st->reset_confirmed = 1;
		return (0);
	}
	st->reset_confirmed = 0;
	virtio_hw_set_status(&st->hw, VIRTIO_STATUS_RESET);
	for (attempt = 0; attempt < VT_RESET_LIMIT; attempt++) {
		if (virtio_hw_get_status(&st->hw) == VIRTIO_STATUS_RESET) {
			st->reset_confirmed = 1;
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	vt_interrupt_remove(st);
	if (!st->reset_confirmed) {
		pdev = st->hw.pci_dev;
		pci_write_command(pdev, pci_read_command(pdev) &
		    ~PCI_COMMAND_BUS_MASTER);
		/* Keep buffers and DMA tags while device ownership is uncertain. */
		return (-1);
	}
	vt_queues_destroy(st);
	virtio_dma_tags_destroy(&st->hw);
	st->hw.ready = 0;
	st->transport_initialized = 0;
	return (0);
}

int
vt_transport_start(struct vt_state *st)
{
	pci_device_t *pdev;
	u8 status;

	pdev = device_get_ivars(st->dev);
	if (st->transport_initialized && vt_transport_stop(st) != 0) {
		return (-1);
	}
	st->fault = 0;
	st->config_pending = 0;
	st->reset_confirmed = 0;
	if (virtio_pci_init(&st->hw, pdev, 0) != 0) {
		st->transport_initialized = st->hw.common_base != 0;
		goto fail;
	}
	st->transport_initialized = 1;
	if (st->hw.transport != VIRTIO_TRANSPORT_MODERN ||
	    vt_config_read(st) != 0 || vt_queues_create(st) != 0 ||
	    vt_interrupt_setup(st) != 0) {
		goto fail;
	}
	vt_report_reset(&st->report);
	status = VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER |
	    VIRTIO_STATUS_FEATURES_OK | VIRTIO_STATUS_DRIVER_OK;
	st->ready = 1;
	virtio_hw_set_status(&st->hw, status);
	if (virtio_hw_get_status(&st->hw) != status) {
		goto fail;
	}
	__asm__ volatile("sfence" ::: "memory");
	virtio_hw_notify_queue(&st->hw, VT_EVENTQ);
	st->generation = virtio_hw_get_config_generation(&st->hw);
	st->info.ready = 1;
	return (0);
fail:
	st->fault = 1;
	(void)vt_transport_stop(st);
	return (-1);
}

void
vt_transport_service(struct vt_state *st)
{
	u64 now, flags;
	u8 isr, status;

	flags = vt_irq_save();
	smp_lock();
	if (st->suspended) {
		goto out;
	}
	now = timer_get_ticks();
	if (st->ready) {
		isr = virtio_hw_read_isr(&st->hw);
		status = virtio_hw_get_status(&st->hw);
		if ((isr & 2) != 0 || st->generation !=
		    virtio_hw_get_config_generation(&st->hw)) {
			st->config_pending = 1;
		}
		if ((status & (VIRTIO_STATUS_NEEDS_RESET |
		    VIRTIO_STATUS_FAILED)) != 0 ||
		    (status & VIRTIO_STATUS_DRIVER_OK) == 0 ||
		    vt_queues_drain(st) != 0) {
			st->fault = 1;
		}
		if (!st->fault && !st->config_pending) {
			goto out;
		}
		if (vt_transport_stop(st) != 0) {
			st->next_retry = now + timer_get_frequency();
			goto out;
		}
		st->next_retry = now;
	}
	if (now >= st->next_retry) {
		st->info.resets++;
		if (vt_transport_start(st) != 0) {
			st->next_retry = now + timer_get_frequency();
		}
	}
out:
	smp_unlock();
	vt_irq_restore(flags);
}
