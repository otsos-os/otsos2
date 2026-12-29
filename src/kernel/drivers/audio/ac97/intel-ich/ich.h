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

$define %type ich_window_t as one resource-backed I/O or MMIO register window
$define %type ich_bd_t as eight-byte Intel ICH bus-master descriptor
$define %type ich_stream_t as DMA buffers, engine state and byte cursor
$define %type ich_endpoint_t as directional miniport and streaming pin
$define %type ich_softc_t as PCI controller, codec and duplex engines
$define %func ich_read8 as function with args ich_window_t *w, u32 off
$define %func ich_read16 as function with args ich_window_t *w, u32 off
$define %func ich_read32 as function with args ich_window_t *w, u32 off
$define %func ich_write8 as procedure with args ich_window_t *w, u32 off, u8
	value
$define %func ich_write16 as procedure with args ich_window_t *w, u32 off,
	u16 value
$define %func ich_write32 as procedure with args ich_window_t *w, u32 off,
	u32 value
$define %func ich_engine_stop as function with args ich_softc_t *sc, u32
	base
$define %func ich_engine_init as function with args ich_softc_t *sc, u32
	base
$define %func ich_engine_reset as function with args ich_softc_t *sc, u32
	base
$define %func ich_fence as procedure with args ich_softc_t *sc
$define %func ich_miniport as function with args void

*/

/* !SPACE!

$space %export ich_read8
$space %export ich_read16
$space %export ich_read32
$space %export ich_write8
$space %export ich_write16
$space %export ich_write32
$space %export ich_fence
$space %export ich_engine_stop
$space %export ich_engine_init
$space %export ich_engine_reset
$space %export ich_miniport

*/

#ifndef KERNEL_DRIVERS_AUDIO_ICH_H
#define KERNEL_DRIVERS_AUDIO_ICH_H

#include <kernel/drivers/audio/ac97/ac97.h>
#include <kernel/drivers/audio/ac97/intel-ich/ich_reg.h>
#include <kernel/audio/portcls/pcport.h>
#include <kernel/pci/pci.h>

typedef struct ich_window {
	resource_t *res;
	volatile u8 *mmio;
	u32 size;
	int rid;
	int type;
} ich_window_t;

typedef struct ich_bd {
	u32 address;
	u16 samples;
	u16 flags;
} ich_bd_t;

struct ich_softc;
struct ich_endpoint;

typedef struct ich_stream {
	dma_mem_t buffer;
	dma_mem_t bdl;
	struct ich_endpoint *owner;
	u64 completed;
	u64 position;
	u64 fifo_errors;
	u32 base;
	u32 rate;
	ks_state_t state;
	u8 prepared;
	u8 last_civ;
} ich_stream_t;

typedef struct ich_endpoint {
	struct ich_softc *sc;
	pc_port_t *port;
	ks_device_t *ksdev;
	ks_pin_t pin;
	u32 flow;
	u16 source;
} ich_endpoint_t;

#define ICH_ENDPOINTS 3

typedef struct ich_softc {
	device_t dev;
	pci_device_t *pci;
	dma_tag_t tag;
	ich_window_t nam;
	ich_window_t nabm;
	resource_t *irq;
	void *intr_cookie;
	void *poll_cookie;
	ich_stream_t streams[2];
	ich_endpoint_t endpoints[ICH_ENDPOINTS];
	ac97_codec_t codec;
	u32 failed;
	u32 stopping;
	u16 saved_command;
} ich_softc_t;

u8 ich_read8(ich_window_t *w, u32 off);
u16 ich_read16(ich_window_t *w, u32 off);
u32 ich_read32(ich_window_t *w, u32 off);
void ich_write8(ich_window_t *w, u32 off, u8 value);
void ich_write16(ich_window_t *w, u32 off, u16 value);
void ich_write32(ich_window_t *w, u32 off, u32 value);
int ich_engine_stop(ich_softc_t *sc, u32 base);
/* Attach only, after pci_dma_quiesce() and before enabling bus mastering. */
int ich_engine_init(ich_softc_t *sc, u32 base);
int ich_engine_reset(ich_softc_t *sc, u32 base);
void ich_fence(ich_softc_t *sc);
const pc_miniport_t *ich_miniport(void);

#endif
