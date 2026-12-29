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

$define %func ich_read8 as function with args ich_window_t *w, u32 off
$define %func ich_read16 as function with args ich_window_t *w, u32 off
$define %func ich_read32 as function with args ich_window_t *w, u32 off
$define %func ich_write8 as procedure with args ich_window_t *w, u32 off, u8
	value
$define %func ich_write16 as procedure with args ich_window_t *w, u32 off,
	u16 value
$define %func ich_write32 as procedure with args ich_window_t *w, u32 off,
	u32 value
$define %func ich_codec_acquire as function with args ich_softc_t *sc
$define %func ich_codec_read as function with args void *ctx, u16 reg,
	u16 *value
$define %func ich_codec_write as function with args void *ctx, u16
	reg, u16 value
$define %func ich_fence as procedure with args ich_softc_t *sc
$define %func ich_map_window as function with args ich_softc_t *sc,
	ich_window_t *w, int rid, int type, u32 size
$define %func ich_unmap_window as procedure with args ich_softc_t *sc,
	ich_window_t *w
$define %func ich_map as function with args ich_softc_t *sc
$define %func ich_link_reset as function with args ich_softc_t *sc
$define %func ich_ack as function with args ich_softc_t *sc
$define %func ich_intr as function with args void *arg
$define %func ich_poll as procedure with args void *arg
$define %func ich_publish as function with args ich_softc_t *sc, u32 index,
	const char *suffix, u32 flow, u16 source
$define %func ich_cleanup as procedure with args ich_softc_t *sc
$define %func ich_attach as function with args pci_device_t *pci, const
	pci_match_t *match
$define %func ich_detach as function with args pci_device_t *pci
$define %func ich_newbus_probe as function with args device_t dev
$define %func ich_newbus_attach as function with args device_t dev
$define %func ich_newbus_detach as function with args device_t dev
$define %func ich_shutdown as procedure with args device_t dev

*/

/* !SPACE!

$space %internal ich_map_window
$space %internal ich_unmap_window
$space %internal ich_map
$space %internal ich_link_reset
$space %internal ich_ack
$space %internal ich_intr
$space %internal ich_poll
$space %internal ich_publish
$space %internal ich_cleanup
$space %internal ich_attach
$space %internal ich_detach
$space %internal ich_newbus_probe
$space %internal ich_newbus_attach
$space %internal ich_newbus_detach
$space %internal ich_shutdown
$space %export ich_read8
$space %export ich_read16
$space %export ich_read32
$space %export ich_write8
$space %export ich_write16
$space %export ich_write32
$space %internal ich_codec_acquire, ich_codec_read, ich_codec_write
$space %export ich_fence

*/

#include <kernel/drivers/audio/ac97/intel-ich/ich.h>
#include <kernel/audio/sysaudio/sysaudio.h>
#include <kernel/panic.h>
#include <kernel/pci/utils/io.h>
#include <mm/vm/pmap.h>
#include <mlibc/stdio.h>

u8
ich_read8(ich_window_t *w, u32 off)
{
	return (w->mmio != NULL ? *(volatile u8 *)(w->mmio + off) :
	    inb((u16)(w->res->start + off)));
}

u16
ich_read16(ich_window_t *w, u32 off)
{
	return (w->mmio != NULL ? *(volatile u16 *)(w->mmio + off) :
	    inw((u16)(w->res->start + off)));
}

u32
ich_read32(ich_window_t *w, u32 off)
{
	return (w->mmio != NULL ? *(volatile u32 *)(w->mmio + off) :
	    pci_inl((u16)(w->res->start + off)));
}

void
ich_write8(ich_window_t *w, u32 off, u8 value)
{
	if (w->mmio != NULL) {
		*(volatile u8 *)(w->mmio + off) = value;
	} else {
		outb((u16)(w->res->start + off), value);
	}
}

void
ich_write16(ich_window_t *w, u32 off, u16 value)
{
	if (w->mmio != NULL) {
		*(volatile u16 *)(w->mmio + off) = value;
	} else {
		outw((u16)(w->res->start + off), value);
	}
}

void
ich_write32(ich_window_t *w, u32 off, u32 value)
{
	if (w->mmio != NULL) {
		*(volatile u32 *)(w->mmio + off) = value;
	} else {
		pci_outl((u16)(w->res->start + off), value);
	}
}

static int
ich_codec_acquire(ich_softc_t *sc)
{
	u64 start;
	u32 i;
	u8 semaphore;

	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		semaphore = ich_read8(&sc->nabm, ICH_CAS);
		if ((semaphore & 1) == 0) {
			return (0);
		}
		if (ac97_now_us() - start >= 10000) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[AC97] %s codec semaphore timeout: "
	    "CAS=0x%02x STA=0x%08x elapsed=%llu us\n",
	    device_get_nameunit(sc->dev), semaphore,
	    ich_read32(&sc->nabm, ICH_GLOB_STA),
	    (unsigned long long)(ac97_now_us() - start));
	return (-1);
}

static int
ich_codec_read(void *ctx, u16 reg, u16 *value)
{
	ich_softc_t *sc;
	u32 status;

	sc = ctx;

	if (value == NULL || reg > AC97_VENDOR2 || (reg & 1) != 0) {
		return (-1);
	}
	if (ich_codec_acquire(sc) != 0) {
		drivers_log("[AC97] %s codec read reg=0x%02x blocked\n",
		    device_get_nameunit(sc->dev), reg);
		return (-1);
	}
	ich_write32(&sc->nabm, ICH_GLOB_STA, ICH_GS_READ_ERROR);
	*value = ich_read16(&sc->nam, reg);
	status = ich_read32(&sc->nabm, ICH_GLOB_STA);
	if (status == 0xffffffffU || (status & ICH_GS_READ_ERROR) != 0) {
		drivers_log("[AC97] %s codec read reg=0x%02x "
		    "value=0x%04x STA=0x%08x failed\n",
		    device_get_nameunit(sc->dev), reg, *value, status);
		ich_write32(&sc->nabm, ICH_GLOB_STA, ICH_GS_READ_ERROR);
		return (-1);
	}
	return (0);
}

static int
ich_codec_write(void *ctx, u16 reg, u16 value)
{
	ich_softc_t *sc;

	sc = ctx;
	if (reg > AC97_VENDOR2 || (reg & 1) != 0) {
		return (-1);
	}
	if (ich_codec_acquire(sc) != 0) {
		drivers_log("[AC97] %s codec write reg=0x%02x blocked\n",
		    device_get_nameunit(sc->dev), reg);
		return (-1);
	}
	ich_write16(&sc->nam, reg, value);
	(void)ich_read32(&sc->nabm, ICH_GLOB_STA);
	return (0);
}

void
ich_fence(ich_softc_t *sc)
{
	u32 base;

	for (base = ICH_PCM_IN; base <= ICH_MIC_IN; base += 0x10) {
		ich_write8(&sc->nabm, base + ICH_CR, 0);
		ich_write16(&sc->nabm, base + ICH_SR, ICH_SR_ACK);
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
ich_map_window(ich_softc_t *sc, ich_window_t *w, int rid,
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
ich_unmap_window(ich_softc_t *sc, ich_window_t *w)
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
ich_map(ich_softc_t *sc)
{
	if (ich_map_window(sc, &sc->nam, 0, SYS_RES_IOPORT,
	    ICH_NAM_SIZE) == 0 &&
	    ich_map_window(sc, &sc->nabm, 1, SYS_RES_IOPORT,
	    ICH_NABM_SIZE) == 0) {
		pci_enable_io_space(sc->pci);
		return ((pci_read_command(sc->pci) & PCI_COMMAND_IO) ? 0 : -1);
	}
	ich_unmap_window(sc, &sc->nam);
	ich_unmap_window(sc, &sc->nabm);
	if (ich_map_window(sc, &sc->nam, 2, SYS_RES_MEMORY,
	    ICH_NAM_SIZE) != 0 ||
	    ich_map_window(sc, &sc->nabm, 3, SYS_RES_MEMORY,
	    ICH_NABM_SIZE) != 0) {
		return (-1);
	}
	pci_enable_memory_space(sc->pci);
	return ((pci_read_command(sc->pci) & PCI_COMMAND_MEMORY) ? 0 : -1);
}

static int
ich_link_reset(ich_softc_t *sc)
{
	u64 start;
	u32 control, status, i;

	control = ich_read32(&sc->nabm, ICH_GLOB_CNT);
	if (control == 0xffffffffU) {
		drivers_log("[AC97] %s GLOB_CNT is inaccessible\n",
		    device_get_nameunit(sc->dev));
		return (-1);
	}
	control &= ~(ICH_GC_CHANNELS | ICH_GC_PCM20 | ICH_GC_SHUTOFF |
	    ICH_GC_WARM | 0x00000031U);
	ich_write32(&sc->nabm, ICH_GLOB_CNT, control & ~ICH_GC_COLD);
	if (ac97_delay(1000) != 0) {
		drivers_log("[AC97] %s cold-reset delay failed\n",
		    device_get_nameunit(sc->dev));
		return (-1);
	}
	ich_write32(&sc->nabm, ICH_GLOB_CNT, control | ICH_GC_COLD);
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		status = ich_read32(&sc->nabm, ICH_GLOB_STA);
		if (status != 0xffffffffU && (status & ICH_GS_READY) != 0) {
			return (0);
		}
		if (ac97_now_us() - start >= 500000) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[AC97] %s codec-ready timeout: CNT=0x%08x "
	    "STA=0x%08x elapsed=%llu us\n", device_get_nameunit(sc->dev),
	    ich_read32(&sc->nabm, ICH_GLOB_CNT), status,
	    (unsigned long long)(ac97_now_us() - start));
	return (-1);
}

static int
ich_ack(ich_softc_t *sc)
{
	u32 base;
	u16 status;
	int handled;

	handled = 0;
	for (base = ICH_PCM_IN; base <= ICH_MIC_IN; base += 0x10) {
		status = ich_read16(&sc->nabm, base + ICH_SR);
		if (status == 0xffff || (status & ICH_SR_ACK) == 0) {
			continue;
		}
		if (base != ICH_MIC_IN && (status & ICH_SR_FIFOE) != 0) {
			__atomic_add_fetch(&sc->streams[base == ICH_PCM_OUT].
			    fifo_errors, 1, __ATOMIC_RELAXED);
		}
		ich_write16(&sc->nabm, base + ICH_SR, status & ICH_SR_ACK);
		handled = 1;
	}
	return (handled);
}

static int
ich_intr(void *arg)
{
	ich_softc_t *sc;

	sc = arg;
	if (__atomic_load_n(&sc->failed, __ATOMIC_ACQUIRE) ||
	    __atomic_load_n(&sc->stopping, __ATOMIC_ACQUIRE) || !ich_ack(sc)) {
		return (-1);
	}
	newbus_poll_dispatch(NB_POLL_IRQ);
	return (0);
}

static void
ich_poll(void *arg)
{
	ich_stream_t *stream;
	ich_softc_t *sc;
	u32 i;

	sc = arg;
	if (sc->stopping) {
		return;
	}
	if (!sc->failed) {
		(void)ich_ack(sc);
	}
	for (i = 0; i < ICH_ENDPOINTS; i++) {
		pc_port_process(sc->endpoints[i].port);
	}
	if (sc->failed) {
		return;
	}
	__atomic_thread_fence(__ATOMIC_RELEASE);
	for (i = 0; i < 2; i++) {
		stream = &sc->streams[i];
		if (stream->owner != NULL && stream->state == KS_STATE_RUN) {
			ich_write8(&sc->nabm, stream->base + ICH_LVI,
			    (stream->last_civ - 1) & 31);
		}
	}
}

static int
ich_publish(ich_softc_t *sc, u32 index, const char *suffix,
    u32 flow, u16 source)
{
	pc_miniport_t mp;
	ich_endpoint_t *ep;
	char name[KS_DEVICE_NAME_MAX];

	ep = &sc->endpoints[index];
	ep->sc = sc;
	ep->flow = flow;
	ep->source = source;
	snprintf(name, sizeof(name), "%s-%s",
	    device_get_nameunit(sc->dev), suffix);
	mp = *ich_miniport();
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
ich_cleanup(ich_softc_t *sc)
{
	ich_endpoint_t *ep;
	u32 i;

	__atomic_store_n(&sc->stopping, 1, __ATOMIC_RELEASE);
	if (sc->poll_cookie != NULL) {
		(void)bus_teardown_poll(sc->dev, sc->poll_cookie);
	}
	if (sc->nabm.res != NULL) {
		if (ich_engine_stop(sc, ICH_PCM_IN) != 0 ||
		    ich_engine_stop(sc, ICH_PCM_OUT) != 0 ||
		    ich_engine_stop(sc, ICH_MIC_IN) != 0) {
			ich_fence(sc);
		}
	}
	if (sc->intr_cookie != NULL) {
		bus_teardown_intr(sc->dev, sc->irq, sc->intr_cookie);
	}
	if (sc->irq != NULL) {
		bus_release_resource(sc->dev, SYS_RES_IRQ, 0, sc->irq);
	}
	if (pci_dma_quiesce(sc->pci) != 0) {
		panic("AC97: unable to fence DMA during detach");
	}
	for (i = 0; i < ICH_ENDPOINTS; i++) {
		ep = &sc->endpoints[i];
		sysaudio_unpublish_port(ep->port);
		pc_port_destroy(ep->port);
		if (ep->ksdev != NULL) {
			ks_device_destroy(ep->ksdev);
			kmem_free(ep->ksdev);
		}
	}
	dma_tag_destroy(sc->tag);
	ich_unmap_window(sc, &sc->nabm);
	ich_unmap_window(sc, &sc->nam);
	pci_write_command(sc->pci,
	    sc->saved_command & ~PCI_COMMAND_BUS_MASTER);
	kmem_free(sc);
}

static int
ich_attach(pci_device_t *pci, const pci_match_t *match)
{
	ich_softc_t *sc;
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
	if (pci_dma_quiesce(pci) != 0) {
		kmem_free(sc);
		return (1);
	}
	stage = "register mapping";
	if (ich_map(sc) != 0) {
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
	if (ich_link_reset(sc) != 0) {
		goto init_fail;
	}
	stage = "DMA engine reset";
	for (base = ICH_PCM_IN; base <= ICH_MIC_IN; base += 0x10) {
		if (ich_engine_init(sc, base) != 0) {
			goto init_fail;
		}
	}
	stage = "codec initialization";
	sc->codec.ctx = sc;
	sc->codec.name = device_get_nameunit(sc->dev);
	sc->codec.read = ich_codec_read;
	sc->codec.write = ich_codec_write;
	if (ac97_codec_init(&sc->codec) != 0) {
		goto init_fail;
	}
	if (dma_tag_create(parent, 16, DMA_BOUNDARY_NONE, 0,
	    0xffffffffULL, ICH_BUFFER_BYTES, 1, ICH_BUFFER_BYTES,
	    0, "ac97", &sc->tag) != 0 ||
	    bus_setup_poll(sc->dev, NB_POLL_TIMER | NB_POLL_IRQ,
	    ich_poll, sc, &sc->poll_cookie) != 0) {
		goto fail;
	}
	rid = 0;
	sc->irq = bus_alloc_resource_any(sc->dev, SYS_RES_IRQ, &rid,
	    RF_ACTIVE | RF_SHAREABLE);
	if (sc->irq != NULL && bus_setup_intr(sc->dev, sc->irq,
	    ich_intr, sc, &sc->intr_cookie) != 0) {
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
	    ich_publish(sc, 0, "playback", KS_DATAFLOW_OUT, 0) != 0 ||
	    ich_publish(sc, 1, "linein", KS_DATAFLOW_IN,
	    AC97_SOURCE_LINE) != 0 ||
	    ich_publish(sc, 2, "mic", KS_DATAFLOW_IN,
	    AC97_SOURCE_MIC) != 0) {
		goto fail;
	}
	device_set_softc(sc->dev, sc);
	drivers_log("[AC97] %s %04x:%04x codec=%08x VRA=%s %s\n",
	    device_get_nameunit(sc->dev), pci->vendor_id, pci->device_id,
	    sc->codec.codec_id, sc->codec.extended & AC97_EXT_VRA ? "yes" : "no",
	    sc->intr_cookie != NULL ? "IRQ+timer" : "timer polling");
	return (0);
init_fail:
	drivers_log("[AC97] %s %s failed\n",
	    device_get_nameunit(sc->dev), stage);
fail:
	ich_cleanup(sc);
	return (1);
}

static int
ich_detach(pci_device_t *pci)
{
	ich_softc_t *sc;
	u32 i;

	sc = device_get_softc(pci->nb_device);
	if (sc == NULL) {
		return (0);
	}
	for (i = 0; i < ICH_ENDPOINTS; i++) {
		if (sysaudio_port_busy(sc->endpoints[i].port)) {
			return (-1);
		}
	}
	device_set_softc(pci->nb_device, NULL);
	ich_cleanup(sc);
	return (0);
}

#define ICH(id) { 0x8086, (id), 0x04, 0x01, PCI_ANY_PROGIF }
static const pci_match_t ich_matches[] = {
	ICH(0x2415),	/* 82801AA / ICH  */
	ICH(0x2425),	/* 82801AB / ICH0 */
	ICH(0x2445),	/* 82801BA / ICH2 */
	ICH(0x2485),	/* 82801CA / ICH3 */
	ICH(0x24c5),	/* 82801DB / ICH4 */
	ICH(0x24d5),	/* 82801EB / ICH5 */
	ICH(0x25a6),	/* 6300ESB        */
	ICH(0x266e),	/* 82801FB / ICH6 */
	ICH(0x27de),	/* 82801GB / ICH7 */
};
#undef ICH

static pci_driver_t ich_pci_driver = {
	.name = "ac97",
	.matches = ich_matches,
	.match_count = sizeof(ich_matches) / sizeof(ich_matches[0]),
	.probe = ich_attach,
	.remove = ich_detach,
};

static devclass_t ich_devclass = {
	.name = "ac97",
	.maxunit = 4,
};

static int
ich_newbus_probe(device_t dev)
{
	return (pci_newbus_probe(dev, &ich_pci_driver));
}

static int
ich_newbus_attach(device_t dev)
{
	return (pci_newbus_attach(dev, &ich_pci_driver));
}

static int
ich_newbus_detach(device_t dev)
{
	return (pci_newbus_detach(dev, &ich_pci_driver));
}

static void
ich_shutdown(device_t dev)
{
	ich_softc_t *sc;

	sc = device_get_softc(dev);
	if (sc != NULL) {
		__atomic_store_n(&sc->stopping, 1, __ATOMIC_RELEASE);
		(void)ich_engine_stop(sc, ICH_PCM_IN);
		(void)ich_engine_stop(sc, ICH_PCM_OUT);
		(void)ich_engine_stop(sc, ICH_MIC_IN);
		if (pci_dma_quiesce(sc->pci) != 0) {
			ich_fence(sc);
		}
	}
}

static driver_t ich_newbus_driver = {
	.name = "ac97",
	.probe = ich_newbus_probe,
	.attach = ich_newbus_attach,
	.detach = ich_newbus_detach,
	.shutdown = ich_shutdown,
};

DRIVER_MODULE(ac97, pci, ich_newbus_driver, ich_devclass,
    NEWBUS_PASS_AUDIO, NEWBUS_ORDER_MIDDLE);
