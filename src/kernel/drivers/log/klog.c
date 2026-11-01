/* !DEFINES!

$define %type newbus_interface_t as registered driver interface callbacks
$define %type driver_t as newbus driver descriptor
$define %type devclass_t as newbus device class descriptor
$define %type entity_id_t as existing interface entity identity
$define %func klog_read as function with args device_t dev, void *buffer,
	u64 count, u64 offset
$define %func klog_stat as function with args device_t dev, posix_stat_t *stat
$define %func klog_identify as procedure with args driver_t *driver,
	device_t parent
$define %func klog_attach as function with args device_t dev

*/

/* !SPACE!

$space %internal klog_read, klog_stat, klog_identify, klog_attach

*/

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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/api/errno.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/entity/entity.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

static entity_id_t klog_entity;

static int
klog_read(device_t dev, void *buffer, u64 count, u64 offset)
{
	(void)dev;
	if (count > 0x7FFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	return ((int)stdio_log_buffer_read(offset, buffer, (u32)count));
}

static int
klog_stat(device_t dev, posix_stat_t *stat)
{
	u64 first, end;

	(void)dev;
	stdio_log_bounds(&first, &end);
	memset(stat, 0, sizeof(*stat));
	stat->st_size = end - first;
	(void)entity_set_data(klog_entity, 3, first);
	return (0);
}

static const newbus_interface_t klog_interface = {
	.name = "log",
	.read = klog_read,
	.stat = klog_stat,
};

static void
klog_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "klog", 0) == NULL) {
		device_add_child(parent, "klog", 0);
	}
}

static int
klog_attach(device_t dev)
{
	char path[128];
	entity_id_t id;
	int error;

	error = newbus_interface_register(dev, &klog_interface);
	if (error != 0) {
		return (error);
	}
	snprintf(path, sizeof(path), "/Entity/Interface/Driver/%s/log",
	    device_get_nameunit(dev));
	error = entity_ns_lookup(path, &id);
	if (error == 0) {
		error = entity_ns_bind("/Entity/Interface/klog", id);
	}
	if (error != 0) {
		(void)newbus_interface_unregister(dev, &klog_interface);
	} else {
		klog_entity = id;
	}
	return (error);
}

static devclass_t klog_devclass = {
	.name = "klog",
	.maxunit = 1,
};

static driver_t klog_driver = {
	.name = "klog",
	.identify = klog_identify,
	.attach = klog_attach,
};

PSEUDO_DRIVER_MODULE(klog, klog_driver, klog_devclass, NEWBUS_PASS_CORE,
	NEWBUS_ORDER_LAST);
