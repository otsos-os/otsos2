/* !DEFINES!

$define %type acpi_gas_t as firmware register address and access description
$define %type acpi_fadt_t as firmware fixed hardware description
$define %type pm_timer_softc_t as persistent PM timer resource and access path
$define %type timecounter as independent system time source
$define %type device_t as newbus device reference
$define %type driver_t as newbus driver operation table
$define %type devclass_t as newbus device class
$define %type resource_t as allocated bus register range
$define %type u64 as 64 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type int as 32 bit signed

$const PM_TIMER_FREQUENCY as the ACPI PM timer frequency in Hz
$const PM_TIMER_MASK24 as the legacy counter wrap mask
$const PM_TIMER_MASK32 as the extended counter wrap mask
$define %func pm_timer_address as function with args acpi_gas_t *, u32 *
$define %func pm_timer_read as function with args pm_timer_softc_t *
$define %func pm_timer_timecount as function with args struct timecounter *
$define %func pm_timer_identify as procedure with args driver_t *, device_t
$define %func pm_timer_probe as function with args device_t
$define %func pm_timer_attach as function with args device_t

*/

/* !SPACE!

$space %internal pm_timer_address, pm_timer_read, pm_timer_timecount
$space %internal pm_timer_identify, pm_timer_probe, pm_timer_attach
$space %internal pm_timer_softc, pm_timer_counter
$space %internal pm_timer_devclass, pm_timer_driver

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
 * INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/drivers/acpi/acpi.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/time.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/vm/pmap.h>

#define PM_TIMER_FREQUENCY	3579545ULL
#define PM_TIMER_MASK24		0x00ffffffU
#define PM_TIMER_MASK32		0xffffffffU

typedef struct pm_timer_softc {
	volatile u32	*mmio;
	resource_t	*resource;
	u32		mask;
	u16		port;
} pm_timer_softc_t;

static pm_timer_softc_t pm_timer_softc;

static int
pm_timer_address(acpi_gas_t *gas, u32 *mask)
{
	acpi_fadt_t	*fadt;

	fadt = acpi_get_fadt();
	if (fadt == NULL || fadt->header.length <
	    __builtin_offsetof(acpi_fadt_t, flags) + sizeof(fadt->flags) ||
	    (fadt->flags & ACPI_FADT_HW_REDUCED) != 0) {
		return (-1);
	}
	memset(gas, 0, sizeof(*gas));
	if (fadt->header.length >=
	    __builtin_offsetof(acpi_fadt_t, x_pm_timer_block) + sizeof(*gas)) {
		memcpy(gas, &fadt->x_pm_timer_block, sizeof(*gas));
	}
	if (gas->address == 0) {
		if (fadt->pm_timer_block == 0 || fadt->pm_timer_length < 4) {
			return (-1);
		}
		gas->address = fadt->pm_timer_block;
		gas->address_space = ACPI_GAS_SYSTEM_IO;
		gas->bit_width = 32;
		gas->access_size = 3;
	}
	if (gas->bit_offset != 0 || gas->bit_width < 24 ||
	    gas->bit_width > 32 ||
	    (gas->access_size != 0 && gas->access_size != 3)) {
		return (-1);
	}
	if (gas->address_space == ACPI_GAS_SYSTEM_IO) {
		if (gas->address > 0xfffcULL) {
			return (-1);
		}
	} else if (gas->address_space != ACPI_GAS_SYSTEM_MEMORY ||
	    (gas->address & 3U) != 0) {
		return (-1);
	}
	*mask = (fadt->flags & ACPI_FADT_TMR_VAL_EXT) != 0 ?
	    PM_TIMER_MASK32 : PM_TIMER_MASK24;
	return (0);
}

static u32
pm_timer_read(pm_timer_softc_t *sc)
{
	u32	value;

	if (sc->mmio != NULL) {
		value = *sc->mmio;
	} else {
		__asm__ volatile("inl %1, %0" : "=a"(value) : "Nd"(sc->port));
	}
	return (value & sc->mask);
}

static u64
pm_timer_timecount(struct timecounter *tc)
{
	pm_timer_softc_t	*sc;
	u32		first, second, third;

	sc = tc->tc_priv;
	do {
		first = pm_timer_read(sc);
		second = pm_timer_read(sc);
		third = pm_timer_read(sc);
	} while ((first > second && first < third) ||
	    (second > third && second < first) ||
	    (third > first && third < second));
	return (second);
}

static struct timecounter pm_timer_counter = {
	.tc_counter_mask = PM_TIMER_MASK24,
	.tc_frequency = PM_TIMER_FREQUENCY,
	.tc_get_timecount = pm_timer_timecount,
	.tc_quality = 1000,
	.tc_name = "acpi_pm",
	.tc_priv = &pm_timer_softc,
};

static void
pm_timer_identify(driver_t *driver, device_t parent)
{
	acpi_gas_t	gas;
	u32		mask;

	(void)driver;
	if (pm_timer_address(&gas, &mask) == 0 &&
	    device_find_child(parent, "acpi_pm", 0) == NULL) {
		device_add_child(parent, "acpi_pm", 0);
	}
}

static int
pm_timer_probe(device_t dev)
{
	acpi_gas_t	gas;
	u32		mask;

	(void)dev;
	return (pm_timer_address(&gas, &mask));
}

static int
pm_timer_attach(device_t dev)
{
	acpi_gas_t	gas;
	resource_t	*res;
	u32		mask, first, count;
	int		type, rid;

	if (pm_timer_address(&gas, &mask) != 0) {
		return (-1);
	}
	type = gas.address_space == ACPI_GAS_SYSTEM_IO ?
	    SYS_RES_IOPORT : SYS_RES_MEMORY;
	rid = 0;
	if (bus_set_resource(dev, type, rid, gas.address, 4, 0) != 0) {
		return (-1);
	}
	res = bus_alloc_resource_any(dev, type, &rid, RF_ACTIVE);
	if (res == NULL) {
		return (-1);
	}
	pm_timer_softc.resource = res;
	pm_timer_softc.mask = mask;
	if (type == SYS_RES_MEMORY) {
		pm_timer_softc.mmio = pmap_map_mmio(res->start, res->count);
		if (pm_timer_softc.mmio == NULL) {
			goto fail;
		}
	} else {
		pm_timer_softc.port = (u16)res->start;
	}
	first = pm_timer_read(&pm_timer_softc);
	for (count = 0; count < 64; count++) {
		if (pm_timer_read(&pm_timer_softc) != first) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	if (count == 64) {
		goto fail;
	}
	pm_timer_counter.tc_counter_mask = mask;
	tc_register(&pm_timer_counter);
	time_windup_current();
	drivers_log("[TIME] ACPI PM timer: %u-bit independent counter\n",
	    mask == PM_TIMER_MASK32 ? 32U : 24U);
	return (0);
fail:
	(void)bus_release_resource(dev, type, rid, res);
	memset(&pm_timer_softc, 0, sizeof(pm_timer_softc));
	return (-1);
}

static devclass_t pm_timer_devclass = {
	.name = "acpi_pm",
	.maxunit = 1,
};

static driver_t pm_timer_driver = {
	.name = "acpi_pm",
	.identify = pm_timer_identify,
	.probe = pm_timer_probe,
	.attach = pm_timer_attach,
};

FIRMWARE_DRIVER_MODULE(acpi_pm, pm_timer_driver, pm_timer_devclass,
    NEWBUS_PASS_TIMER, NEWBUS_ORDER_EARLY);
