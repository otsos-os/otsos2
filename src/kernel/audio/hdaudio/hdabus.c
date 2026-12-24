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

$define %type hda_bus_t as one Intel HDA controller bus instance

$define %func hda_bus_reg_read8 as function with args hda_bus_t *, u32
$define %func hda_bus_reg_read16 as function with args hda_bus_t *, u32
$define %func hda_bus_reg_read32 as function with args hda_bus_t *, u32
$define %func hda_bus_reg_write8 as procedure with args hda_bus_t *, u32, u8
$define %func hda_bus_reg_write16 as procedure with args hda_bus_t *, u32, u16
$define %func hda_bus_reg_write32 as procedure with args hda_bus_t *, u32, u32
$define %func hda_now_us as function with args void
$define %func hda_bus_wait_us as function with args u32
$define %func hda_bus_set_crst as function with args hda_bus_t *, u32
$define %func hda_bus_control8 as function with args hda_bus_t *, u32, u8, u8
$define %func hda_bus_reset_pointer as function with args hda_bus_t *, u32, u16
$define %func hda_bus_ring_size as function with args hda_bus_t *, u32
$define %func hda_bus_init as function with args hda_bus_t *, void *, u64
$define %func hda_bus_start as function with args hda_bus_t *
$define %func hda_bus_stop as function with args hda_bus_t *
$define %func hda_bus_command as function with args hda_bus_t *, u32, u32 *

*/

/* !SPACE!

$space %internal hda_now_us, hda_bus_wait_us, hda_bus_set_crst
$space %internal hda_bus_reset_pointer, hda_bus_ring_size
$space %export hda_bus_control8
$space %export hda_bus_reg_read8, hda_bus_reg_write8
$space %export hda_bus_reg_read16, hda_bus_reg_write16
$space %export hda_bus_reg_read32, hda_bus_reg_write32
$space %export hda_bus_init, hda_bus_start, hda_bus_stop, hda_bus_command

*/

#include <kernel/audio/hdaudio/hdabus.h>
#include <kernel/drivers/timer.h>
#include <kernel/time.h>
#include <mlibc/stdio.h>

#define	HDA_CONTROL_TIMEOUT_US	10000U
#define	HDA_RESET_HOLD_US	100U
#define	HDA_CODEC_SETTLE_US	1000U
#define	HDA_POLL_LIMIT		1000000U

u32
hda_bus_reg_read32(hda_bus_t *bus, u32 off)
{
	if (bus == NULL || bus->regs == NULL) {
		return (0);
	}
	return (*(volatile u32 *)(bus->regs + off));
}

void
hda_bus_reg_write32(hda_bus_t *bus, u32 off, u32 val)
{
	if (bus != NULL && bus->regs != NULL) {
		*(volatile u32 *)(bus->regs + off) = val;
	}
}

u16
hda_bus_reg_read16(hda_bus_t *bus, u32 off)
{
	if (bus == NULL || bus->regs == NULL) {
		return (0);
	}
	return (*(volatile u16 *)(bus->regs + off));
}

void
hda_bus_reg_write16(hda_bus_t *bus, u32 off, u16 val)
{
	if (bus != NULL && bus->regs != NULL) {
		*(volatile u16 *)(bus->regs + off) = val;
	}
}

u8
hda_bus_reg_read8(hda_bus_t *bus, u32 off)
{
	if (bus == NULL || bus->regs == NULL) {
		return (0);
	}
	return (*(volatile u8 *)(bus->regs + off));
}

void
hda_bus_reg_write8(hda_bus_t *bus, u32 off, u8 val)
{
	if (bus != NULL && bus->regs != NULL) {
		*(volatile u8 *)(bus->regs + off) = val;
	}
}

static u64
hda_now_us(void)
{
	struct timeval tv;

	microuptime(&tv);
	return (tv.tv_sec * USEC_PER_SEC + (u64)tv.tv_usec);
}

static int
hda_bus_wait_us(u32 us)
{
	u64 start, interval;
	u32 i, hz;

	/* Allow a full count of uncertainty on a tick-only clock. */
	interval = us + 1;
	hz = timer_get_frequency();
	if (time_uptime_is_tick() && hz != 0) {
		interval += USEC_PER_SEC / hz;
	}
	start = hda_now_us();
	for (i = 0; i < HDA_POLL_LIMIT; i++) {
		if (hda_now_us() - start >= interval) {
			return (0);
		}
		__asm__ volatile("pause" ::: "memory");
	}
	return (-1);
}

static int
hda_bus_set_crst(hda_bus_t *bus, u32 crst)
{
	u64 start;
	u32 i, ctl;

	start = hda_now_us();
	hda_bus_reg_write32(bus, HDAC_GCTL, crst);
	for (i = 0; i < HDA_POLL_LIMIT; i++) {
		ctl = hda_bus_reg_read32(bus, HDAC_GCTL);
		if (ctl == 0xFFFFFFFFU) {
			break;
		}
		if ((ctl & HDAC_GCTL_CRST) == crst) {
			return (0);
		}
		if (hda_now_us() - start >= HDA_CONTROL_TIMEOUT_US) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	return (-1);
}

int
hda_bus_control8(hda_bus_t *bus, u32 reg, u8 ctl, u8 mask)
{
	u64 start;
	u32 i;
	u8 current;

	start = hda_now_us();
	hda_bus_reg_write8(bus, reg, ctl);
	for (i = 0; i < HDA_POLL_LIMIT; i++) {
		current = hda_bus_reg_read8(bus, reg);
		if (current == 0xFF) {
			break;
		}
		if ((current & mask) == (ctl & mask)) {
			return (0);
		}
		if (hda_now_us() - start >= HDA_CONTROL_TIMEOUT_US) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[HDA] control 0x%x: wrote 0x%02x, read 0x%02x\n",
	    reg, ctl, current);
	return (-1);
}

int
hda_bus_stop(hda_bus_t *bus)
{
	int corb, rirb;

	hda_bus_reg_write32(bus, HDAC_INTCTL, 0);
	hda_bus_reg_write16(bus, HDAC_WAKEEN, 0);
	corb = hda_bus_control8(bus, HDAC_CORBCTL, 0, HDAC_CORBCTL_RUN);
	rirb = hda_bus_control8(bus, HDAC_RIRBCTL, 0, HDAC_RIRBCTL_RIRBDMAEN);
	return (corb == 0 && rirb == 0 ? 0 : -1);
}

static u32
hda_bus_ring_size(hda_bus_t *bus, u32 reg)
{
	static const u32 sizes[] = { 2, 16, 256 };
	u8 value, caps, code;

	/* Both size registers encode the same three supported depths. */
	value = hda_bus_reg_read8(bus, reg);
	if (value == 0xFF) {
		return (0);
	}
	caps = (value >> HDAC_CORBSIZE_CAP_SHIFT) & 7;
	code = value & 3;
	if (caps != 0) {
		code = (caps & 4) ? HDAC_CORBSIZE_ENTRIES_256 :
		    (caps & 2) ? HDAC_CORBSIZE_ENTRIES_16 :
		    HDAC_CORBSIZE_ENTRIES_2;
		hda_bus_reg_write8(bus, reg, code);
	}
	if (code >= 3 || (hda_bus_reg_read8(bus, reg) & 3) != code) {
		return (0);
	}
	return (sizes[code]);
}

int
hda_bus_init(hda_bus_t *bus, void *mmio, u64 bar_size)
{
	u32 streams, ctl;
	u16 status;

	if (bus == NULL || mmio == NULL || bar_size < HDAC_SD_BASE) {
		return (-1);
	}
	memset(bus, 0, sizeof(*bus));
	bus->regs = mmio;
	bus->gcap = hda_bus_reg_read16(bus, HDAC_GCAP);
	streams = HDAC_GCAP_ISS(bus->gcap) + HDAC_GCAP_OSS(bus->gcap);
	if (bus->gcap == 0xFFFF || streams == 0 ||
	    bar_size < HDAC_SD_BASE + streams * HDAC_SD_STRIDE ||
	    hda_bus_reg_read8(bus, HDAC_VMAJ) != HDAC_MAJORVER) {
		drivers_log("[HDA] invalid capabilities (GCAP=0x%04x)\n",
		    bus->gcap);
		return (-1);
	}
	ctl = hda_bus_reg_read32(bus, HDAC_GCTL);
	if (ctl == 0xFFFFFFFFU) {
		return (-1);
	}
	if ((ctl & HDAC_GCTL_CRST) != 0) {
		if (hda_bus_stop(bus) != 0) {
			return (-1);
		}
		hda_bus_reg_write16(bus, HDAC_STATESTS, 0x7FFF);
	}

	/* Hold reset for at least 100 us. Allow 25 link frames for codecs
	 * to signal presence after the controller acknowledges link up. */
	if (hda_bus_set_crst(bus, 0) != 0 ||
	    hda_bus_wait_us(HDA_RESET_HOLD_US) != 0 ||
	    hda_bus_set_crst(bus, HDAC_GCTL_CRST) != 0 ||
	    hda_bus_wait_us(HDA_CODEC_SETTLE_US) != 0) {
		drivers_log("[HDA] controller reset failed\n");
		return (-1);
	}
	hda_bus_reg_write32(bus, HDAC_INTCTL, 0);
	hda_bus_reg_write16(bus, HDAC_WAKEEN, 0);
	status = hda_bus_reg_read16(bus, HDAC_STATESTS);
	if (status == 0xFFFF || (status & 0x7FFF) == 0) {
		drivers_log("[HDA] no codecs (STATESTS=0x%04x)\n", status);
		return (-1);
	}
	bus->codec_mask = status & 0x7FFF;
	hda_bus_reg_write16(bus, HDAC_STATESTS, bus->codec_mask);
	bus->corb_entries = hda_bus_ring_size(bus, HDAC_CORBSIZE);
	bus->rirb_entries = hda_bus_ring_size(bus, HDAC_RIRBSIZE);
	drivers_log("[HDA] GCAP=0x%04x codecs=0x%04x CORB=%u RIRB=%u\n",
	    bus->gcap, bus->codec_mask, bus->corb_entries, bus->rirb_entries);
	return (bus->corb_entries && bus->rirb_entries ? 0 : -1);
}

static int
hda_bus_reset_pointer(hda_bus_t *bus, u32 reg, u16 reset)
{
	u64 start;
	u32 i;
	u16 value;

	start = hda_now_us();
	hda_bus_reg_write16(bus, reg, reset);
	for (i = 0; i < HDA_POLL_LIMIT; i++) {
		value = hda_bus_reg_read16(bus, reg);
		if (value == 0) {
			return (0);
		}
		if (value == 0xFFFF ||
		    hda_now_us() - start >= HDA_CONTROL_TIMEOUT_US) {
			break;
		}
		/* RIRBWP self-clears. CORBRP may require an explicit ack. */
		if (reg == HDAC_CORBRP && (value & HDAC_CORBRP_RST) != 0) {
			hda_bus_reg_write16(bus, reg, 0);
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[HDA] ring pointer 0x%x stuck at 0x%04x\n", reg, value);
	return (-1);
}

int
hda_bus_start(hda_bus_t *bus)
{
	if (bus == NULL || bus->corb == NULL || bus->rirb == NULL ||
	    bus->corb_entries == 0 || bus->rirb_entries == 0) {
		return (-1);
	}
	bus->corb_wp = 0;
	bus->rirb_rp = 0;
	hda_bus_reg_write32(bus, HDAC_CORBLBASE, (u32)bus->corb_phys);
	hda_bus_reg_write32(bus, HDAC_CORBUBASE, (u32)(bus->corb_phys >> 32));
	hda_bus_reg_write32(bus, HDAC_RIRBLBASE, (u32)bus->rirb_phys);
	hda_bus_reg_write32(bus, HDAC_RIRBUBASE, (u32)(bus->rirb_phys >> 32));
	hda_bus_reg_write16(bus, HDAC_CORBWP, 0);
	if (hda_bus_reset_pointer(bus, HDAC_CORBRP, HDAC_CORBRP_RST) != 0 ||
	    hda_bus_reset_pointer(bus, HDAC_RIRBWP, HDAC_RIRBWP_RST) != 0) {
		return (-1);
	}
	hda_bus_reg_write8(bus, HDAC_CORBSTS, HDAC_CORBSTS_CMEI);
	hda_bus_reg_write8(bus, HDAC_RIRBSTS, HDAC_RIRBSTS_MASK);
	hda_bus_reg_write16(bus, HDAC_RINTCNT, 0xFF);
	/* Verbs are polled. Arm the response ring before accepting work. */
	if (hda_bus_control8(bus, HDAC_RIRBCTL, HDAC_RIRBCTL_RIRBDMAEN,
	    HDAC_RIRBCTL_RIRBDMAEN) != 0) {
		return (-1);
	}
	return (hda_bus_control8(bus, HDAC_CORBCTL, HDAC_CORBCTL_RUN,
	    HDAC_CORBCTL_RUN));
}

int
hda_bus_command(hda_bus_t *bus, u32 verb, u32 *response)
{
	u64 start, entry;
	u32 addr, wp, i, extra;
	u16 rp;

	addr = verb >> HDA_CODEC_ADDR_SHIFT;
	if (bus == NULL || bus->corb == NULL || bus->rirb == NULL ||
	    (bus->codec_mask & (1U << addr)) == 0) {
		return (-1);
	}
	wp = (bus->corb_wp + 1) & (bus->corb_entries - 1);
	rp = hda_bus_reg_read16(bus, HDAC_CORBRP);
	if (rp >= bus->corb_entries || rp == wp) {
		goto failed;
	}
	bus->corb[wp] = verb;
	__atomic_thread_fence(__ATOMIC_RELEASE);
	bus->corb_wp = wp;
	hda_bus_reg_write16(bus, HDAC_CORBWP, (u16)wp);

	start = hda_now_us();
	for (i = 0; i < HDA_POLL_LIMIT; i++) {
		wp = hda_bus_reg_read16(bus, HDAC_RIRBWP);
		if (wp >= bus->rirb_entries) {
			break;
		}
		__atomic_thread_fence(__ATOMIC_ACQUIRE);
		while (bus->rirb_rp != wp) {
			bus->rirb_rp = (bus->rirb_rp + 1) &
			    (bus->rirb_entries - 1);
			entry = bus->rirb[bus->rirb_rp];
			extra = (u32)(entry >> 32);
			if ((extra & HDAC_RIRB_RESPONSE_EX_UNSOL) != 0 ||
			    (extra & HDAC_RIRB_RESPONSE_EX_ADDR) != addr) {
				continue;
			}
			if (response != NULL) {
				*response = (u32)entry;
			}
			return (0);
		}
		if (hda_now_us() - start >= HDA_CMD_TIMEOUT_US) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}

failed:
	/* A late reply has no verb ID. Do not reuse this codec address. */
	bus->codec_mask &= ~(1U << addr);
	drivers_log("[HDA] no valid reply to 0x%08x (CORBRP=%u RIRBWP=%u)\n",
	    verb, rp, hda_bus_reg_read16(bus, HDAC_RIRBWP));
	return (-1);
}
