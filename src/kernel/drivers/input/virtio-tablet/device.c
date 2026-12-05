/* !DEFINES!
$define %func vt_probe as function with args device
$define %func vt_attach as function with args device
$define %func vt_detach as function with args device
$define %func vt_suspend as function with args device
$define %func vt_resume as function with args device
$define %func vt_shutdown as procedure with args device
$define %func vt_poll as procedure with args state
$define %func vt_stat as function with args device, stat
$define %func vt_read as function with args device, buffer, count, offset
$define %func vt_write as function with args device, buffer, count, offset
*/
/* !SPACE!
$space %internal vt_probe, vt_attach, vt_detach, vt_suspend, vt_resume
$space %internal vt_shutdown, vt_poll, vt_read, vt_write, vt_stat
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
#include <kernel/mm/kmem.h>
#include <kernel/smp/smp.h>
#include <mlibc/stdio.h>

static const newbus_interface_t vt_interface;

static int
vt_probe(device_t dev)
{
	pci_device_t *pdev;

	pdev = device_get_ivars(dev);
	return (pdev != NULL && pdev->vendor_id == VIRTIO_PCI_VENDOR_ID &&
	    pdev->device_id == VT_PCI_DEVICE ? 100 : -1);
}

static void
vt_poll(void *arg)
{
	vt_transport_service(arg);
}

static int
vt_read(device_t dev, void *buffer, u64 count, u64 offset)
{
	struct vt_info info;
	struct vt_state *st;
	u64 flags;

	st = device_get_softc(dev);
	if (st == NULL) {
		return (-API_ERR_NO_DEVICE);
	}
	if (offset >= sizeof(info) || count == 0) {
		return (0);
	}
	if (count > sizeof(info) - offset) {
		count = sizeof(info) - offset;
	}
	flags = vt_irq_save();
	smp_lock();
	info = st->info;
	smp_unlock();
	vt_irq_restore(flags);
	memcpy(buffer, (u8 *)&info + offset, count);
	return ((int)count);
}

static int
vt_write(device_t dev, const void *buffer, u64 count, u64 offset)
{
	struct vt_event event;
	struct vt_state *st;
	u64 flags;
	int result;

	st = device_get_softc(dev);
	if (st == NULL) {
		return (-API_ERR_NO_DEVICE);
	}
	if (offset != 0 || count != sizeof(event)) {
		return (-API_ERR_INVAL);
	}
	memcpy(&event, buffer, sizeof(event));
	flags = vt_irq_save();
	smp_lock();
	result = vt_status_submit(st, &event);
	smp_unlock();
	vt_irq_restore(flags);
	return (result == 0 ? (int)sizeof(event) : result);
}

static int
vt_stat(device_t dev, posix_stat_t *stat)
{
	if (device_get_softc(dev) == NULL) {
		return (-API_ERR_NO_DEVICE);
	}
	memset(stat, 0, sizeof(*stat));
	stat->st_mode = POSIX_S_IFCHR | 0600;
	stat->st_nlink = 1;
	stat->st_size = sizeof(struct vt_info);
	return (0);
}

static int
vt_attach(device_t dev)
{
	struct vt_state *st;
	pci_device_t *pdev;
	void *poll_cookie;
	u64 flags;
	int result;

	st = kmem_calloc(1, sizeof(*st));
	if (st == NULL) {
		return (-1);
	}
	pdev = device_get_ivars(dev);
	st->dev = dev;
	st->saved_command = pci_read_command(pdev);
	st->info.version = 1;
	st->info.size = sizeof(st->info);
	device_set_softc(dev, st);
	flags = vt_irq_save();
	smp_lock();
	result = vt_transport_start(st);
	if (result == 0 && bus_setup_poll(dev, NB_POLL_TIMER | NB_POLL_IDLE,
	    vt_poll, st, &st->poll_cookie) == 0 &&
	    newbus_interface_register(dev, &vt_interface) == 0) {
		st->iface_registered = 1;
		smp_unlock();
		vt_irq_restore(flags);
		drivers_log("[VIRTIO_TABLET] %s: '%s', axes [%d,%d] [%d,%d], "
		    "interrupts=%s\n", device_get_nameunit(dev), st->config.name,
		    st->config.axes[0].min, st->config.axes[0].max,
		    st->config.axes[1].min, st->config.axes[1].max,
		    st->info.interrupt_mode == 2 ? "MSI-X" :
		    st->info.interrupt_mode == 1 ? "INTx" : "poll");
		return (0);
	}
	st->suspended = 1;
	poll_cookie = st->poll_cookie;
	st->poll_cookie = NULL;
	smp_unlock();
	vt_irq_restore(flags);
	if (poll_cookie != NULL && bus_teardown_poll(dev, poll_cookie) != 0) {
		st->poll_cookie = poll_cookie;
		drivers_log("[VIRTIO_TABLET] poll teardown failed; "
		    "device state retained\n");
		return (0);
	}
	flags = vt_irq_save();
	smp_lock();
	result = vt_transport_stop(st);
	smp_unlock();
	vt_irq_restore(flags);
	if (result != 0) {
		/* Quarantine DMA; attach succeeds so later detach can retry reset. */
		st->suspended = 1;
		drivers_log("[VIRTIO_TABLET] reset unconfirmed; device quarantined\n");
		return (0);
	}
	pci_write_command(pdev, st->saved_command);
	device_set_softc(dev, NULL);
	kmem_free(st);
	return (-1);
}

static int
vt_detach(device_t dev)
{
	struct vt_state *st;
	pci_device_t *pdev;
	void *poll_cookie;
	u64 flags;

	st = device_get_softc(dev);
	if (st == NULL) {
		return (0);
	}
	flags = vt_irq_save();
	smp_lock();
	if (st->iface_registered &&
	    newbus_interface_unregister(dev, &vt_interface) != 0) {
		smp_unlock();
		vt_irq_restore(flags);
		return (-1);
	}
	st->iface_registered = 0;
	st->suspended = 1;
	poll_cookie = st->poll_cookie;
	st->poll_cookie = NULL;
	smp_unlock();
	vt_irq_restore(flags);
	if (poll_cookie != NULL && bus_teardown_poll(dev, poll_cookie) != 0) {
		flags = vt_irq_save();
		smp_lock();
		st->poll_cookie = poll_cookie;
		smp_unlock();
		vt_irq_restore(flags);
		return (-1);
	}
	flags = vt_irq_save();
	smp_lock();
	if (vt_transport_stop(st) != 0) {
		smp_unlock();
		vt_irq_restore(flags);
		return (-1);
	}
	pdev = device_get_ivars(dev);
	pci_write_command(pdev, st->saved_command);
	device_set_softc(dev, NULL);
	kmem_free(st);
	smp_unlock();
	vt_irq_restore(flags);
	return (0);
}

static int
vt_suspend(device_t dev)
{
	struct vt_state *st;
	u64 flags;
	int result;

	st = device_get_softc(dev);
	if (st == NULL) {
		return (-1);
	}
	flags = vt_irq_save();
	smp_lock();
	st->suspended = 1;
	result = vt_transport_stop(st);
	smp_unlock();
	vt_irq_restore(flags);
	return (result);
}

static int
vt_resume(device_t dev)
{
	struct vt_state *st;
	u64 flags;
	int result;

	st = device_get_softc(dev);
	if (st == NULL) {
		return (-1);
	}
	flags = vt_irq_save();
	smp_lock();
	result = vt_transport_start(st);
	if (result == 0) {
		st->suspended = 0;
	}
	smp_unlock();
	vt_irq_restore(flags);
	return (result);
}

static void
vt_shutdown(device_t dev)
{
	(void)vt_suspend(dev);
}

static const newbus_interface_t vt_interface = {
	.name = "tablet",
	.read = vt_read,
	.write = vt_write,
	.stat = vt_stat,
};

static devclass_t vt_devclass = {
	.name = "virtio-tablet",
	.maxunit = 16,
};

static driver_t vt_driver = {
	.name = "virtio_tablet",
	.probe = vt_probe,
	.attach = vt_attach,
	.detach = vt_detach,
	.suspend = vt_suspend,
	.resume = vt_resume,
	.shutdown = vt_shutdown,
};

DRIVER_MODULE(virtio_tablet, pci, vt_driver, vt_devclass,
    NEWBUS_PASS_INPUT, NEWBUS_ORDER_LATE);
