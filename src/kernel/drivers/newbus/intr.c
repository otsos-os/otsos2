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

/* !DEFINES!

$define %type newbus_intr_entry_t as interrupt handler registration
$define %type int as 32 bit signed

$define %func bus_setup_intr as function with args device_t, resource_t *, newbus_intr_handler_t *, void *, void **
$define %func bus_teardown_intr as function with args device_t, resource_t *, void *
$define %func bus_intr_is_msi as function with args void *
$define %func bus_intr_resource as function with args void *
$define %func newbus_intr_invoke as function with args void *
$define %func bus_msi_ops_register as procedure with args const newbus_msi_ops_t *
$define %func newbus_intr_find_intx as function with args device_t
$define %func newbus_intr_setup_msi as function with args newbus_intr_entry_t *, device_t, u32

*/

/* !SPACE!

$space %internal newbus_intr_invoke, newbus_intr_find_intx
$space %internal newbus_intr_setup_msi
$space %export bus_setup_intr, bus_teardown_intr, bus_intr_is_msi
$space %export bus_intr_resource, bus_msi_ops_register

*/

#include <kernel/drivers/newbus/newbus.h>
#include <kernel/interrupts/apic/lapic.h>
#include <kernel/interrupts/irq.h>
#include <mlibc/mlibc.h>

typedef struct newbus_intr_entry {
	device_t			dev;
	resource_t		*res;
	resource_t		*requested;
	newbus_intr_handler_t	*handler;
	void			*arg;
	u8			irq;
	void			*irq_cookie;
	irq_source_t		source;
	u32			msi_entry;
	int			is_msi;
	int			used;
} newbus_intr_entry_t;

static irq_result_t
newbus_intr_invoke(registers_t *regs, void *arg)
{
	newbus_intr_entry_t	*entry;

	(void)regs;
	entry = arg;
	if (entry == NULL || !entry->used || entry->handler == NULL) {
		return (IRQ_NONE);
	}
	return (entry->handler(entry->arg) == 0 ? IRQ_HANDLED : IRQ_NONE);
}

static newbus_intr_entry_t	newbus_intrs[NEWBUS_MAX_INTR_HANDLERS];
static const newbus_msi_ops_t	*newbus_msi_ops;

void
bus_msi_ops_register(const newbus_msi_ops_t *ops)
{
	newbus_msi_ops = ops;
}

static resource_t *
newbus_intr_find_intx(device_t dev)
{
	resource_t	*res;
	int		i, count;

	count = dev->resource_count;
	for (i = 0; i < count; i++) {
		res = &dev->resources[i];
		if (res->type != SYS_RES_IRQ ||
		    (res->flags & (RF_IRQ_MSI | RF_BUSY)) != 0) {
			continue;
		}
		res->flags |= RF_ALLOCATED | RF_BUSY | RF_ACTIVE;
		return (res);
	}
	return (NULL);
}

static int
newbus_intr_setup_msi(newbus_intr_entry_t *entry, device_t dev, u32 msi_entry)
{
	irq_source_t	source;

	if (newbus_msi_ops == NULL || newbus_msi_ops->program == NULL) {
		return (-1);
	}
	if (newbus_msi_ops->allowed != NULL &&
	    newbus_msi_ops->allowed() == 0) {
		return (-1);
	}
	if (irq_source_msi(&source) != 0) {
		return (-1);
	}
	if (newbus_msi_ops->program(dev, msi_entry, source.vector,
	    lapic_get_id()) != 0) {
		irq_source_msi_release(&source);
		return (-1);
	}
	entry->source = source;
	entry->irq = source.vector;
	entry->msi_entry = msi_entry;
	entry->is_msi = 1;
	if (irq_request(source, newbus_intr_invoke, entry,
	    device_get_nameunit(dev), &entry->irq_cookie) != 0) {
		if (newbus_msi_ops->teardown != NULL) {
			newbus_msi_ops->teardown(dev, msi_entry);
		}
		irq_source_msi_release(&source);
		entry->is_msi = 0;
		return (-1);
	}
	return (0);
}

int
bus_setup_intr(device_t dev, resource_t *res,
    newbus_intr_handler_t *handler, void *arg, void **cookiep)
{
	u32	irq_flags;
	int	i;

	if (dev == NULL || res == NULL || handler == NULL ||
	    res->type != SYS_RES_IRQ || res->owner != dev ||
	    (res->flags & RF_ACTIVE) == 0 ||
	    (res->flags & RF_BUSY) == 0) {
		return (-1);
	}
	for (i = 0; i < NEWBUS_MAX_INTR_HANDLERS; i++) {
		if (newbus_intrs[i].used) {
			continue;
		}
		newbus_intrs[i].dev = dev;
		newbus_intrs[i].res = res;
		newbus_intrs[i].requested = res;
		newbus_intrs[i].handler = handler;
		newbus_intrs[i].arg = arg;
		newbus_intrs[i].irq = (u8)res->start;
		newbus_intrs[i].used = 1;
		newbus_intrs[i].is_msi = 0;
		newbus_intrs[i].msi_entry = 0;
		irq_flags = 0;
		if (res->flags & RF_SHAREABLE)
			irq_flags |= IRQF_SHARED;
		if (res->flags & RF_IRQ_LEVEL)
			irq_flags |= IRQF_LEVEL;
		if (res->flags & RF_IRQ_ACTIVE_LOW)
			irq_flags |= IRQF_ACTIVE_LOW;
		if ((res->flags & RF_IRQ_MSI) != 0) {
			if (newbus_intr_setup_msi(&newbus_intrs[i], dev,
			    (u32)res->start) == 0) {
				drivers_log("[IRQ] %s: msi vector=%u\n",
				    device_get_nameunit(dev),
				    newbus_intrs[i].source.vector);
				if (cookiep != NULL) {
					*cookiep = &newbus_intrs[i];
				}
				return (0);
			}
			drivers_log("[IRQ] %s: msi setup failed, "
			    "falling back to intx\n",
			    device_get_nameunit(dev));
			res = newbus_intr_find_intx(dev);
			if (res == NULL) {
				memset(&newbus_intrs[i], 0,
				    sizeof(newbus_intrs[i]));
				return (-1);
			}
			newbus_intrs[i].res = res;
			newbus_intrs[i].irq = (u8)res->start;
			irq_flags = 0;
			if (res->flags & RF_SHAREABLE)
				irq_flags |= IRQF_SHARED;
			if (res->flags & RF_IRQ_LEVEL)
				irq_flags |= IRQF_LEVEL;
			if (res->flags & RF_IRQ_ACTIVE_LOW)
				irq_flags |= IRQF_ACTIVE_LOW;
		}
		if (res->flags & RF_IRQ_GSI) {
			newbus_intrs[i].source = irq_source_gsi(
			    (u32)res->start, irq_flags);
		} else {
			newbus_intrs[i].source = irq_source_isa(
			    (u32)res->start);
			newbus_intrs[i].source.flags |= irq_flags;
		}
		if (irq_request(newbus_intrs[i].source,
		    newbus_intr_invoke, &newbus_intrs[i],
		    device_get_nameunit(dev), &newbus_intrs[i].irq_cookie) != 0) {
			if (res != newbus_intrs[i].requested) {
				(void)bus_release_resource(dev, SYS_RES_IRQ,
				    res->rid, res);
			}
			memset(&newbus_intrs[i], 0, sizeof(newbus_intrs[i]));
			return (-1);
		}
		drivers_log("[IRQ] %s: intx start=%u vector=%u domain=%u "
		    "gsi=%u flags=%x\n", device_get_nameunit(dev),
		    (u32)res->start, newbus_intrs[i].source.vector,
		    newbus_intrs[i].source.domain,
		    (res->flags & RF_IRQ_GSI) != 0 ? 1U : 0U, irq_flags);
		if (cookiep != NULL) {
			*cookiep = &newbus_intrs[i];
		}
		return (0);
	}
	return (-1);
}

int
bus_intr_is_msi(void *cookie)
{
	newbus_intr_entry_t	*entry;

	if (cookie == NULL) {
		return (0);
	}
	entry = (newbus_intr_entry_t *)cookie;
	if (!entry->used) {
		return (0);
	}
	return (entry->is_msi != 0);
}

resource_t *
bus_intr_resource(void *cookie)
{
	newbus_intr_entry_t	*entry;

	if (cookie == NULL) {
		return (NULL);
	}
	entry = (newbus_intr_entry_t *)cookie;
	if (!entry->used) {
		return (NULL);
	}
	return (entry->res);
}

int
bus_teardown_intr(device_t dev, resource_t *res, void *cookie)
{
	newbus_intr_entry_t	*entry;

	if (dev == NULL || res == NULL || cookie == NULL) {
		return (-1);
	}
	entry = (newbus_intr_entry_t *)cookie;
	if (!entry->used || entry->dev != dev ||
	    (entry->res != res && entry->requested != res)) {
		return (-1);
	}
	if (irq_release(entry->irq_cookie) != 0) {
		return (-1);
	}
	if (entry->is_msi) {
		if (newbus_msi_ops != NULL &&
		    newbus_msi_ops->teardown != NULL) {
			newbus_msi_ops->teardown(dev, entry->msi_entry);
		}
		entry->is_msi = 0;
	}
	if (entry->res != entry->requested) {
		(void)bus_release_resource(dev, SYS_RES_IRQ, entry->res->rid,
		    entry->res);
	}
	entry->requested = NULL;
	entry->msi_entry = 0;
	entry->used = 0;
	entry->dev = NULL;
	entry->res = NULL;
	entry->handler = NULL;
	entry->arg = NULL;
	entry->irq_cookie = NULL;
	return (0);
}
