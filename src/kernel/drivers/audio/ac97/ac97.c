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

$define %func ac97_read8 as function with args ac97_window_t *w, u32 off
$define %func ac97_read16 as function with args ac97_window_t *w, u32 off
$define %func ac97_read32 as function with args ac97_window_t *w, u32 off
$define %func ac97_write8 as procedure with args ac97_window_t *w, u32 off, u8
	value
$define %func ac97_write16 as procedure with args ac97_window_t *w, u32 off,
	u16 value
$define %func ac97_write32 as procedure with args ac97_window_t *w, u32 off,
	u32 value
$define %func ac97_now_us as function with args void
$define %func ac97_delay as function with args u32 us
$define %func ac97_fence as procedure with args ac97_softc_t *sc
$define %func ac97_map_window as function with args ac97_softc_t *sc,
	ac97_window_t *w, int rid, int type, u32 size
$define %func ac97_unmap_window as procedure with args ac97_softc_t *sc,
	ac97_window_t *w
$define %func ac97_map as function with args ac97_softc_t *sc
$define %func ac97_link_reset as function with args ac97_softc_t *sc
$define %func ac97_ack as function with args ac97_softc_t *sc
$define %func ac97_intr as function with args void *arg
$define %func ac97_poll as procedure with args void *arg
$define %func ac97_publish as function with args ac97_softc_t *sc, u32 index,
	const char *suffix, u32 flow, u16 source
$define %func ac97_cleanup as procedure with args ac97_softc_t *sc
$define %func ac97_attach as function with args pci_device_t *pci, const
	pci_match_t *match
$define %func ac97_detach as function with args pci_device_t *pci
$define %func ac97_newbus_probe as function with args device_t dev
$define %func ac97_newbus_attach as function with args device_t dev
$define %func ac97_newbus_detach as function with args device_t dev
$define %func ac97_shutdown as procedure with args device_t dev

*/

/* !SPACE!

$space %internal ac97_map_window
$space %internal ac97_unmap_window
$space %internal ac97_map
$space %internal ac97_link_reset
$space %internal ac97_ack
$space %internal ac97_intr
$space %internal ac97_poll
$space %internal ac97_publish
$space %internal ac97_cleanup
$space %internal ac97_attach
$space %internal ac97_detach
$space %internal ac97_newbus_probe
$space %internal ac97_newbus_attach
$space %internal ac97_newbus_detach
$space %internal ac97_shutdown
$space %export ac97_read8
$space %export ac97_read16
$space %export ac97_read32
$space %export ac97_write8
$space %export ac97_write16
$space %export ac97_write32
$space %export ac97_now_us
$space %export ac97_delay
$space %export ac97_fence

*/

#include <kernel/drivers/audio/ac97/ac97.h>
#include <kernel/audio/sysaudio/sysaudio.h>
#include <kernel/audio/api/api_audio.h>
#include <kernel/drivers/timer.h>
#include <kernel/time.h>
#include <kernel/panic.h>
#include <kernel/pci/utils/io.h>
#include <mm/vm/pmap.h>
#include <mlibc/stdio.h>

u8
ac97_read8(ac97_window_t *w, u32 off)
{
	return (w->mmio != NULL ? *(volatile u8 *)(w->mmio + off) :
	    inb((u16)(w->res->start + off)));
}

u16
ac97_read16(ac97_window_t *w, u32 off)
{
	return (w->mmio != NULL ? *(volatile u16 *)(w->mmio + off) :
	    inw((u16)(w->res->start + off)));
}

u32
ac97_read32(ac97_window_t *w, u32 off)
{
	return (w->mmio != NULL ? *(volatile u32 *)(w->mmio + off) :
	    pci_inl((u16)(w->res->start + off)));
}

void
ac97_write8(ac97_window_t *w, u32 off, u8 value)
{
	if (w->mmio != NULL) {
		*(volatile u8 *)(w->mmio + off) = value;
	} else {
		outb((u16)(w->res->start + off), value);
	}
}

void
ac97_write16(ac97_window_t *w, u32 off, u16 value)
{
	if (w->mmio != NULL) {
		*(volatile u16 *)(w->mmio + off) = value;
	} else {
		outw((u16)(w->res->start + off), value);
	}
}

void
ac97_write32(ac97_window_t *w, u32 off, u32 value)
{
	if (w->mmio != NULL) {
		*(volatile u32 *)(w->mmio + off) = value;
	} else {
		pci_outl((u16)(w->res->start + off), value);
	}
}

u64
ac97_now_us(void)
{
	struct timeval tv;

	microuptime(&tv);
	return (tv.tv_sec * USEC_PER_SEC + (u64)tv.tv_usec);
}

int
ac97_delay(u32 us)
{
	u64 start, interval;
	u32 i, hz;

	interval = (u64)us + 1;
	hz = timer_get_frequency();
	if (time_uptime_is_tick() && hz != 0) {
		interval += USEC_PER_SEC / hz;
	}
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		if (ac97_now_us() - start >= interval) {
			return (0);
		}
		__asm__ volatile("pause" ::: "memory");
	}
	return (-1);
}

void
ac97_fence(ac97_softc_t *sc)
{
	u32 base;

	for (base = AC97_PCM_IN; base <= AC97_MIC_IN; base += 0x10) {
		ac97_write8(&sc->nabm, base + AC97_CR, 0);
		ac97_write16(&sc->nabm, base + AC97_SR, AC97_SR_ACK);
	}
	pci_write_command(sc->pci,
	    pci_read_command(sc->pci) | PCI_COMMAND_INTX_DISABLE);
	if (pci_dma_quiesce(sc->pci) != 0) {
		panic("AC97: unable to fence controller DMA");
	}
	__atomic_store_n(&sc->failed, 1, __ATOMIC_RELEASE);
	drivers_log("[AC97] %s DMA fenced after controller failure\n",
	    device_get_nameunit(sc->dev));
}

static int
ac97_map_window(ac97_softc_t *sc, ac97_window_t *w, int rid,
    int type, u32 size)
{
	resource_t *res;

	res = bus_get_resource(sc->dev, type, rid);
	if (res == NULL || res->start == 0 || res->count < size ||
	    (type == SYS_RES_IOPORT && res->start + size > 0x10000)) {
		return (-1);
	}
	w->rid = rid;
	w->type = type;
	w->size = size;
	w->res = bus_alloc_resource(sc->dev, type, &rid, 0, 0, RF_ACTIVE);
	if (w->res == NULL) {
		return (-1);
	}
	if (type == SYS_RES_MEMORY) {
		w->mmio = pmap_map_mmio(w->res->start, size);
		if (w->mmio == NULL) {
			bus_release_resource(sc->dev, type, w->rid, w->res);
			w->res = NULL;
			return (-1);
		}
	}
	return (0);
}

static void
ac97_unmap_window(ac97_softc_t *sc, ac97_window_t *w)
{
	if (w->mmio != NULL) {
		pmap_unmap_mmio((void *)w->mmio, w->size);
	}
	if (w->res != NULL) {
		bus_release_resource(sc->dev, w->type, w->rid, w->res);
	}
	memset(w, 0, sizeof(*w));
}

static int
ac97_map(ac97_softc_t *sc)
{
	/* ICH4 and later may expose MMIO NAM/NABM at BAR2/BAR3. */
	if (ac97_map_window(sc, &sc->nam, 0, SYS_RES_IOPORT,
	    AC97_NAM_SIZE) == 0 &&
	    ac97_map_window(sc, &sc->nabm, 1, SYS_RES_IOPORT,
	    AC97_NABM_SIZE) == 0) {
		pci_enable_io_space(sc->pci);
		return ((pci_read_command(sc->pci) & PCI_COMMAND_IO) ? 0 : -1);
	}
	ac97_unmap_window(sc, &sc->nam);
	ac97_unmap_window(sc, &sc->nabm);
	if (ac97_map_window(sc, &sc->nam, 2, SYS_RES_MEMORY,
	    AC97_NAM_SIZE) != 0 ||
	    ac97_map_window(sc, &sc->nabm, 3, SYS_RES_MEMORY,
	    AC97_NABM_SIZE) != 0) {
		return (-1);
	}
	pci_enable_memory_space(sc->pci);
	return ((pci_read_command(sc->pci) & PCI_COMMAND_MEMORY) ? 0 : -1);
}

static int
ac97_link_reset(ac97_softc_t *sc)
{
	u64 start;
	u32 control, status, i;

	/* Keep the link in stereo and interrupt codec-ready events disabled. */
	control = ac97_read32(&sc->nabm, AC97_GLOB_CNT);
	if (control == 0xffffffffU) {
		drivers_log("[AC97] %s GLOB_CNT is inaccessible\n",
		    device_get_nameunit(sc->dev));
		return (-1);
	}
	control &= ~(AC97_GC_CHANNELS | AC97_GC_PCM20 | AC97_GC_SHUTOFF |
	    AC97_GC_WARM | 0x00000031U);
	ac97_write32(&sc->nabm, AC97_GLOB_CNT, control & ~AC97_GC_COLD);
	if (ac97_delay(1000) != 0) {
		drivers_log("[AC97] %s cold-reset delay failed\n",
		    device_get_nameunit(sc->dev));
		return (-1);
	}
	ac97_write32(&sc->nabm, AC97_GLOB_CNT, control | AC97_GC_COLD);
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		status = ac97_read32(&sc->nabm, AC97_GLOB_STA);
		if (status != 0xffffffffU && (status & AC97_GS_READY) != 0) {
			return (0);
		}
		if (ac97_now_us() - start >= 500000) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[AC97] %s codec-ready timeout: CNT=0x%08x "
	    "STA=0x%08x elapsed=%llu us\n", device_get_nameunit(sc->dev),
	    ac97_read32(&sc->nabm, AC97_GLOB_CNT), status,
	    (unsigned long long)(ac97_now_us() - start));
	return (-1);
}

static int
ac97_ack(ac97_softc_t *sc)
{
	u32 base;
	u16 status;
	int handled;

	handled = 0;
	for (base = AC97_PCM_IN; base <= AC97_MIC_IN; base += 0x10) {
		status = ac97_read16(&sc->nabm, base + AC97_SR);
		if (status == 0xffff || (status & AC97_SR_ACK) == 0) {
			continue;
		}
		if (base != AC97_MIC_IN && (status & AC97_SR_FIFOE) != 0) {
			__atomic_add_fetch(&sc->streams[base == AC97_PCM_OUT].
			    fifo_errors, 1, __ATOMIC_RELAXED);
		}
		ac97_write16(&sc->nabm, base + AC97_SR, status & AC97_SR_ACK);
		handled = 1;
	}
	return (handled);
}

static int
ac97_intr(void *arg)
{
	ac97_softc_t *sc;

	sc = arg;
	if (__atomic_load_n(&sc->failed, __ATOMIC_ACQUIRE) ||
	    __atomic_load_n(&sc->stopping, __ATOMIC_ACQUIRE) || !ac97_ack(sc)) {
		return (-1);
	}
	newbus_poll_dispatch(NB_POLL_IRQ);
	return (0);
}

static void
ac97_poll(void *arg)
{
	ac97_stream_t *stream;
	ac97_softc_t *sc;
	u32 i;

	sc = arg;
	if (sc->stopping) {
		return;
	}
	if (!sc->failed) {
		(void)ac97_ack(sc);
	}
	for (i = 0; i < AC97_ENDPOINTS; i++) {
		pc_port_process(sc->endpoints[i].port);
	}
	if (sc->failed) {
		return;
	}
	/* Reuse only descriptors whose samples the port has accounted for. */
	__atomic_thread_fence(__ATOMIC_RELEASE);
	for (i = 0; i < 2; i++) {
		stream = &sc->streams[i];
		if (stream->owner != NULL && stream->state == KS_STATE_RUN) {
			ac97_write8(&sc->nabm, stream->base + AC97_LVI,
			    (stream->last_civ - 1) & 31);
		}
	}
}

static int
ac97_publish(ac97_softc_t *sc, u32 index, const char *suffix,
    u32 flow, u16 source)
{
	pc_miniport_t mp;
	ac97_endpoint_t *ep;
	char name[KS_DEVICE_NAME_MAX];

	ep = &sc->endpoints[index];
	ep->sc = sc;
	ep->flow = flow;
	ep->source = source;
	snprintf(name, sizeof(name), "%s-%s",
	    device_get_nameunit(sc->dev), suffix);
	mp = *ac97_miniport();
	mp.device_ctx = ep;
	ep->port = pc_port_create(&mp, name);
	ep->ksdev = ks_device_create(name, ep);
	if (ep->port == NULL || ep->ksdev == NULL) {
		return (-1);
	}
	ep->pin.flow = flow;
	ep->pin.format.container = KS_DATARANGE_PCM_S16LE;
	ep->pin.format.valid_bits = 16;
	ep->pin.format.channels = 2;
	ep->pin.format.channel_mask = 3;
	ep->pin.format.rate = 48000;
	ep->pin.formats = &ep->pin.format;
	ep->pin.formats_count = 1;
	if (ks_device_add_pin(ep->ksdev, &ep->pin) != 0) {
		return (-1);
	}
	return (sysaudio_publish_device(ep->ksdev, ep->port));
}

static void
ac97_cleanup(ac97_softc_t *sc)
{
	ac97_endpoint_t *ep;
	u32 i;

	__atomic_store_n(&sc->stopping, 1, __ATOMIC_RELEASE);
	/* No spin locks: teardown drains deferred callbacks synchronously. */
	if (sc->poll_cookie != NULL) {
		(void)bus_teardown_poll(sc->dev, sc->poll_cookie);
	}
	if (sc->nabm.res != NULL) {
		if (ac97_engine_stop(sc, AC97_PCM_IN) != 0 ||
		    ac97_engine_stop(sc, AC97_PCM_OUT) != 0 ||
		    ac97_engine_stop(sc, AC97_MIC_IN) != 0) {
			ac97_fence(sc);
		}
	}
	if (sc->intr_cookie != NULL) {
		bus_teardown_intr(sc->dev, sc->irq, sc->intr_cookie);
	}
	if (sc->irq != NULL) {
		bus_release_resource(sc->dev, SYS_RES_IRQ, 0, sc->irq);
	}
	/* Fence even firmware-owned BDBARs before restoring PCI decoding. */
	if (pci_dma_quiesce(sc->pci) != 0) {
		panic("AC97: unable to fence DMA during detach");
	}
	for (i = 0; i < AC97_ENDPOINTS; i++) {
		ep = &sc->endpoints[i];
		sysaudio_unpublish_port(ep->port);
		pc_port_destroy(ep->port);
		if (ep->ksdev != NULL) {
			ks_device_destroy(ep->ksdev);
			kmem_free(ep->ksdev);
		}
	}
	dma_tag_destroy(sc->tag);
	ac97_unmap_window(sc, &sc->nabm);
	ac97_unmap_window(sc, &sc->nam);
	pci_write_command(sc->pci,
	    sc->saved_command & ~PCI_COMMAND_BUS_MASTER);
	kmem_free(sc);
}

static int
ac97_attach(pci_device_t *pci, const pci_match_t *match)
{
	ac97_softc_t *sc;
	const char *stage;
	dma_tag_t parent;
	u32 base;
	u16 command;
	int rid;

	(void)match;
	if (pci == NULL || pci->nb_device == NULL ||
	    pci_get_power_state(pci) != PCI_POWER_D0) {
		return (1);
	}
	parent = bus_get_dma_tag(pci->nb_device);
	command = pci_read_command(pci);
	if (parent == NULL || command == 0xffff) {
		return (1);
	}
	sc = kmem_calloc(1, sizeof(*sc));
	if (sc == NULL) {
		return (1);
	}
	sc->dev = pci->nb_device;
	sc->pci = pci;
	sc->saved_command = command;
	/* Claim the DMA engines before touching descriptor registers. */
	if (pci_dma_quiesce(pci) != 0) {
		kmem_free(sc);
		return (1);
	}
	stage = "register mapping";
	if (ac97_map(sc) != 0) {
		goto init_fail;
	}
	drivers_log("[AC97] %s %02x:%02x.%u %04x:%04x "
	    "NAM=BAR%d@0x%llx NABM=BAR%d@0x%llx %s\n",
	    device_get_nameunit(sc->dev), pci->bus, pci->slot, pci->function,
	    pci->vendor_id, pci->device_id, sc->nam.rid,
	    (unsigned long long)sc->nam.res->start, sc->nabm.rid,
	    (unsigned long long)sc->nabm.res->start,
	    sc->nabm.mmio != NULL ? "MMIO" : "I/O");
	stage = "AC-link reset";
	if (ac97_link_reset(sc) != 0) {
		goto init_fail;
	}
	stage = "DMA engine reset";
	for (base = AC97_PCM_IN; base <= AC97_MIC_IN; base += 0x10) {
		if (ac97_engine_init(sc, base) != 0) {
			goto init_fail;
		}
	}
	stage = "codec initialization";
	if (ac97_codec_init(sc) != 0) {
		goto init_fail;
	}
	if (dma_tag_create(parent, 16, DMA_BOUNDARY_NONE, 0,
	    0xffffffffULL, AC97_BUFFER_BYTES, 1, AC97_BUFFER_BYTES,
	    0, "ac97", &sc->tag) != 0 ||
	    bus_setup_poll(sc->dev, NB_POLL_TIMER | NB_POLL_IRQ,
	    ac97_poll, sc, &sc->poll_cookie) != 0) {
		goto fail;
	}
	rid = 0;
	sc->irq = bus_alloc_resource_any(sc->dev, SYS_RES_IRQ, &rid,
	    RF_ACTIVE | RF_SHAREABLE);
	if (sc->irq != NULL && bus_setup_intr(sc->dev, sc->irq,
	    ac97_intr, sc, &sc->intr_cookie) != 0) {
		bus_release_resource(sc->dev, SYS_RES_IRQ, rid, sc->irq);
		sc->irq = NULL;
	}
	command = pci_read_command(pci);
	if (sc->intr_cookie != NULL && !bus_intr_is_msi(sc->intr_cookie)) {
		command &= ~PCI_COMMAND_INTX_DISABLE;
	} else {
		command |= PCI_COMMAND_INTX_DISABLE;
	}
	pci_write_command(pci, command);
	pci_enable_bus_mastering(pci);
	command = pci_read_command(pci);
	if (command == 0xffff || (command & PCI_COMMAND_BUS_MASTER) == 0 ||
	    ac97_publish(sc, 0, "playback", KS_DATAFLOW_OUT, 0) != 0 ||
	    ac97_publish(sc, 1, "linein", KS_DATAFLOW_IN,
	    AC97_SOURCE_LINE) != 0 ||
	    ac97_publish(sc, 2, "mic", KS_DATAFLOW_IN,
	    AC97_SOURCE_MIC) != 0) {
		goto fail;
	}
	device_set_softc(sc->dev, sc);
	drivers_log("[AC97] %s %04x:%04x codec=%08x VRA=%s %s\n",
	    device_get_nameunit(sc->dev), pci->vendor_id, pci->device_id,
	    sc->codec_id, sc->extended & AC97_EXT_VRA ? "yes" : "no",
	    sc->intr_cookie != NULL ? "IRQ+timer" : "timer polling");
	return (0);
init_fail:
	drivers_log("[AC97] %s %s failed\n",
	    device_get_nameunit(sc->dev), stage);
fail:
	ac97_cleanup(sc);
	return (1);
}

static int
ac97_detach(pci_device_t *pci)
{
	ac97_softc_t *sc;
	u32 i;

	sc = device_get_softc(pci->nb_device);
	if (sc == NULL) {
		return (0);
	}
	for (i = 0; i < AC97_ENDPOINTS; i++) {
		if (api_audio_port_busy(sc->endpoints[i].port)) {
			return (-1);
		}
	}
	device_set_softc(pci->nb_device, NULL);
	ac97_cleanup(sc);
	return (0);
}

/* Explicit Intel ICH-compatible bus masters; VIA/SiS use other transports. */
#define ICH(id) { 0x8086, (id), 0x04, 0x01, PCI_ANY_PROGIF }
static const pci_match_t ac97_matches[] = {
	ICH(0x2415),	/* 82801AA / ICH, also QEMU and VirtualBox */
	ICH(0x2425),	/* 82801AB / ICH0 */
	ICH(0x2445),	/* 82801BA / ICH2 */
	ICH(0x2485),	/* 82801CA / ICH3 */
	ICH(0x24c5),	/* 82801DB / ICH4 */
	ICH(0x24d5),	/* 82801EB / ICH5 */
	ICH(0x25a6),	/* 6300ESB */
	ICH(0x266e),	/* 82801FB / ICH6 */
	ICH(0x27de),	/* 82801GB / ICH7 */
};
#undef ICH

static pci_driver_t ac97_pci_driver = {
	.name = "ac97",
	.matches = ac97_matches,
	.match_count = sizeof(ac97_matches) / sizeof(ac97_matches[0]),
	.probe = ac97_attach,
	.remove = ac97_detach,
};

static devclass_t ac97_devclass = {
	.name = "ac97",
	.maxunit = 4,
};

static int
ac97_newbus_probe(device_t dev)
{
	return (pci_newbus_probe(dev, &ac97_pci_driver));
}

static int
ac97_newbus_attach(device_t dev)
{
	return (pci_newbus_attach(dev, &ac97_pci_driver));
}

static int
ac97_newbus_detach(device_t dev)
{
	return (pci_newbus_detach(dev, &ac97_pci_driver));
}

static void
ac97_shutdown(device_t dev)
{
	ac97_softc_t *sc;

	sc = device_get_softc(dev);
	if (sc != NULL) {
		__atomic_store_n(&sc->stopping, 1, __ATOMIC_RELEASE);
		(void)ac97_engine_stop(sc, AC97_PCM_IN);
		(void)ac97_engine_stop(sc, AC97_PCM_OUT);
		(void)ac97_engine_stop(sc, AC97_MIC_IN);
		if (pci_dma_quiesce(sc->pci) != 0) {
			ac97_fence(sc);
		}
	}
}

static driver_t ac97_newbus_driver = {
	.name = "ac97",
	.probe = ac97_newbus_probe,
	.attach = ac97_newbus_attach,
	.detach = ac97_newbus_detach,
	.shutdown = ac97_shutdown,
};

DRIVER_MODULE(ac97, pci, ac97_newbus_driver, ac97_devclass,
    NEWBUS_PASS_AUDIO, NEWBUS_ORDER_MIDDLE);
