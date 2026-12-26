/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the conditions in the BSD
 * 2-Clause License are met. THIS SOFTWARE IS PROVIDED "AS IS".
 */

/* !DEFINES!

$define %type ohci_hcca_t as OHCI host controller communications area
$define %type ohci_ed_t as OHCI endpoint descriptor
$define %type ohci_td_t as OHCI transfer descriptor
$define %type ohci_state_t as OHCI controller state
$define %type dma_tag_t as opaque pointer to a device DMA constraint set
$define %type dma_mem_t as struct with a coherent device-visible allocation
$define %func ohci_port_finish as function with args void *, u8
$define %func ohci_tags_create as function with args ohci_state_t *
$define %func ohci_tags_destroy as procedure with args ohci_state_t *
$define %func ohci_pci_register as function with args void

$define %func ohci_schedule_pause as function with args ohci_state_t *, u32
$define %func ohci_rebuild as procedure with args ohci_state_t *, u32
$define %func ohci_submit as function with args void *, usb_device_t *,
    usb_endpoint_t *, void *, u32, usb_complete_t, void *
$define %func ohci_schedule_resume as procedure with args ohci_state_t *, u32
$define %func ohci_cancel as function with args void *, usb_device_t *, usb_endpoint_t *
$define %func ohci_remove_device as function with args void *, usb_device_t *

*/

/* !SPACE!

$space %internal ohci_tags_create, ohci_tags_destroy
$space %internal ohci_port_finish
$space %internal ohci_wait, ohci_transfer, ohci_poll
$space %internal ohci_pci_probe, ohci_pci_remove
$space %export ohci_pci_register

$space %internal ohci_schedule_pause, ohci_rebuild, ohci_submit
$space %internal ohci_schedule_resume
$space %internal ohci_cancel
$space %internal ohci_remove_device

*/

#include <kernel/drivers/USB/ohci.h>
#include <kernel/panic.h>
#include <kernel/drivers/USB/usb.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/mm/dma/dma.h>
#include <kernel/mm/kmem.h>
#include <kernel/mm/vm/pmap.h>
#include <kernel/pci/pci.h>
#include <kernel/pci/utils/bar.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define OHCI_MAX	8
#define OHCI_MAX_REQ	32
#define OHCI_DMA_MAX	0xffffffffULL
#define OHCI_HCCA_ALIGN		256
#define OHCI_DESC_ALIGN		16
#define OHCI_PAYLOAD_ALIGN	4096
#define OHCI_PAYLOAD_MAX	8192
#define OHCI_SETUP_BYTES	8
#define OHCI_PAYLOAD_TAG_MAX	(OHCI_PAYLOAD_MAX + OHCI_SETUP_BYTES)

#define OHCI_REV	0x00
#define OHCI_CONTROL	0x04
#define OHCI_CMD	0x08
#define OHCI_INT_STATUS	0x0c
#define OHCI_INT_ENABLE	0x10
#define OHCI_INT_DISABLE	0x14
#define OHCI_HCCA	0x18
#define OHCI_PERIODIC	0x14
#define OHCI_CTRL_HEAD	0x20
#define OHCI_CTRL_CURRENT	0x24
#define OHCI_BULK_HEAD	0x28
#define OHCI_BULK_CURRENT	0x2c
#define OHCI_DONE_HEAD	0x30
#define OHCI_FM_INTERVAL	0x34
#define OHCI_FM_NUMBER	0x3c
#define OHCI_CTRL_HCFS	0x000000c0
#define OHCI_PERIODIC_START	0x40
#define OHCI_LS_THRESHOLD	0x44
#define OHCI_RH_DESC_A	0x48
#define OHCI_RH_STATUS	0x50
#define OHCI_RH_PORT	0x54
#define OHCI_CTRL_IR	0x00000080
#define OHCI_CTRL_OPERATIONAL	0x00000080
#define OHCI_CTRL_CLE	0x00000010
#define OHCI_CTRL_BLE	0x00000020
#define OHCI_CTRL_PLE	0x00000004
#define OHCI_CMD_RESET	0x00000001
#define OHCI_CMD_RESUME	0x00000002
#define OHCI_CMD_CLF	0x00000002
#define OHCI_CMD_BLF	0x00000004
#define OHCI_INT_WDH	0x00000002
#define OHCI_INT_SO	0x00000001
#define OHCI_INT_SF	0x00000004
#define OHCI_INT_UE	0x00000010
#define OHCI_INT_RHSC	0x00000040
#define OHCI_INT_MIE	0x80000000
#define OHCI_FI_DEFAULT	0x2edf
#define OHCI_PORT_CSC	0x00010000
#define OHCI_PORT_PESC	0x00020000
#define OHCI_PORT_PSSC	0x00040000
#define OHCI_PORT_OCIC	0x00080000
#define OHCI_PORT_PRSC	0x00100000
#define OHCI_PORT_CHANGE	(OHCI_PORT_CSC | OHCI_PORT_PESC | \
	OHCI_PORT_PSSC | OHCI_PORT_OCIC | OHCI_PORT_PRSC)
#define OHCI_ED_SKIP	0x00004000
#define OHCI_ED_DIR_OUT	0x00000800
#define OHCI_ED_DIR_IN	0x00001000
#define OHCI_ED_DIR_TD	0x00001800
#define OHCI_ED_SPEED	0x00002000
#define OHCI_TD_R	0x00040000
#define OHCI_TD_DP_SETUP	0x00000000
#define OHCI_TD_DP_IN	0x00100000
#define OHCI_TD_DP_OUT	0x00080000
#define OHCI_TD_T_CARRY	0x00000000
#define OHCI_TD_T_DATA0	0x02000000
#define OHCI_TD_T_DATA1	0x03000000
#define OHCI_TD_DI	0xe0000000
#define OHCI_TD_CC_MASK	0xf0000000
#define OHCI_CC_NOERROR	0
#define OHCI_CC_NOTACCESSED	0xfU
#define OHCI_CC_STALL	4

typedef struct {
	u32 interrupt[32];
	u16 frame;
	u16 pad;
	u32 done;
} __attribute__((packed, aligned(256))) ohci_hcca_t;

typedef struct {
	u32 info;
	u32 tail;
	u32 head;
	u32 next;
} __attribute__((packed, aligned(16))) ohci_ed_t;

typedef struct {
	u32 info;
	u32 cbp;
	u32 next;
	u32 be;
} __attribute__((packed, aligned(16))) ohci_td_t;

typedef struct {
	usb_device_t *dev;
	usb_endpoint_t *ep;
	void *data;
	dma_mem_t desc_dma;
	dma_mem_t payload_dma;
	ohci_ed_t *ed;
	ohci_td_t *td;
	u32 length;
	usb_complete_t complete;
	void *arg;
	u8 used;
	u8 periodic;
} ohci_request_t;

typedef struct {
	pci_device_t *pci;
	device_t nb_dev;
	volatile u8 *regs;
	dma_tag_t tag;
	dma_tag_t hcca_tag;
	dma_tag_t desc_tag;
	dma_tag_t payload_tag;
	dma_mem_t hcca_dma;
	dma_mem_t list_dma;
	ohci_hcca_t *hcca;
	ohci_ed_t *control_ed;
	ohci_ed_t *bulk_ed;
	ohci_request_t requests[OHCI_MAX_REQ];
	usb_controller_t usb;
	void *irq_cookie;
	void *poll_cookie;
	u32 pending_status;
	resource_t *irq_res;
	resource_t *irq_intr_res;
	u8 ports;
	u8 busy;
	u8 error_logs;
	u8 usb_initialized;
	u8 failed;
} ohci_state_t;

static ohci_state_t *ohci_states[OHCI_MAX];

static void
ohci_tags_destroy(ohci_state_t *st)
{
	if (st->payload_tag != NULL) {
		dma_tag_destroy(st->payload_tag);
		st->payload_tag = NULL;
	}
	if (st->desc_tag != NULL) {
		dma_tag_destroy(st->desc_tag);
		st->desc_tag = NULL;
	}
	if (st->hcca_tag != NULL) {
		dma_tag_destroy(st->hcca_tag);
		st->hcca_tag = NULL;
	}
	if (st->tag != NULL) {
		dma_tag_destroy(st->tag);
		st->tag = NULL;
	}
}


static int
ohci_tags_create(ohci_state_t *st)
{
	if (dma_tag_create(bus_get_dma_tag(st->nb_dev), 1, DMA_BOUNDARY_NONE, 0,
	    OHCI_DMA_MAX, 0, 1, DMA_SEGSZ_MAX, 0, "ohci", &st->tag) != 0)
		return (-1);
	if (dma_tag_create(st->tag, OHCI_HCCA_ALIGN, DMA_BOUNDARY_NONE, 0,
	    DMA_HIGHADDR_ANY, sizeof(ohci_hcca_t), 1, DMA_SEGSZ_MAX, 0,
	    "ohci-hcca", &st->hcca_tag) != 0)
		goto fail;
	if (dma_tag_create(st->tag, OHCI_DESC_ALIGN, DMA_BOUNDARY_NONE, 0,
	    DMA_HIGHADDR_ANY, 0, 1, DMA_SEGSZ_MAX, 0, "ohci-desc",
	    &st->desc_tag) != 0)
		goto fail;
	if (dma_tag_create(st->tag, OHCI_PAYLOAD_ALIGN, DMA_BOUNDARY_NONE, 0,
	    DMA_HIGHADDR_ANY, OHCI_PAYLOAD_TAG_MAX, 1, DMA_SEGSZ_MAX, 0,
	    "ohci-payload", &st->payload_tag) != 0)
		goto fail;
	return (0);
fail:
	ohci_tags_destroy(st);
	return (-1);
}

static void
ohci_rebuild(ohci_state_t *st, u32 mask)
{
	ohci_request_t	*request;
	u32		bulk, periodic, i;

	bulk = 0;
	periodic = 0;
	for (i = OHCI_MAX_REQ; i != 0; i--) {
		request = &st->requests[i - 1];
		if (!request->used) {
			continue;
		}
		if (request->periodic && (mask & OHCI_CTRL_PLE)) {
			request->ed->next = periodic;
			periodic = request->desc_dma.phys;
		} else if (!request->periodic && (mask & OHCI_CTRL_BLE)) {
			request->ed->next = bulk;
			bulk = request->desc_dma.phys;
		}
	}
	if (mask & OHCI_CTRL_PLE) {
		for (i = 0; i < 32; i++) {
			st->hcca->interrupt[i] = periodic;
		}
	}
	if ((mask & OHCI_CTRL_BLE) && !st->failed) {
		*(volatile u32 *)(st->regs + OHCI_BULK_CURRENT) = 0;
		*(volatile u32 *)(st->regs + OHCI_BULK_HEAD) = bulk;
		if (bulk) {
			*(volatile u32 *)(st->regs + OHCI_CMD) = OHCI_CMD_BLF;
		}
	}
}

static int
ohci_wait(volatile u32 *reg, u32 mask, u32 value, u32 limit)
{
	u64	deadline;
	u32	i;

	deadline = usb_now_ms() + limit / 1000;
	i = 0;
	while (!usb_wait_expired(deadline, &i)) {
		if ((*reg & mask) == value) return (0);
		__asm__ volatile("pause");
	}
	return (-1);
}

/* Removing an ED also requires retiring the controller's cached walk. */
static u32
ohci_schedule_pause(ohci_state_t *st, u32 mask)
{
	u64 deadline;
	u32 control, attempt;
	u16 frame, current;

	if (st->failed) {
		return (0);
	}
	control = *(volatile u32 *)(st->regs + OHCI_CONTROL);
	*(volatile u32 *)(st->regs + OHCI_CONTROL) = control & ~mask;
	frame = *(volatile u32 *)(st->regs + OHCI_FM_NUMBER);
	if ((control & OHCI_CTRL_HCFS) == OHCI_CTRL_OPERATIONAL) {
		deadline = usb_now_ms() + 100;
		attempt = 0;
		while (!usb_wait_expired(deadline, &attempt)) {
			current = *(volatile u32 *)(st->regs + OHCI_FM_NUMBER);
			if ((u16)(current - frame) >= 2) {
				return (control);
			}
			__asm__ volatile("pause" ::: "memory");
		}
	}
	/* A stopped or wedged controller cannot advance its frame clock. */
	if (pci_dma_quiesce(st->pci) != 0) {
		panic("OHCI: cannot retire DMA descriptors");
	}
	st->failed = 1;
	usb_controller_failed(&st->usb);
	return (control);
}

static void
ohci_schedule_resume(ohci_state_t *st, u32 control)
{
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
	if (!st->failed) {
		*(volatile u32 *)(st->regs + OHCI_CONTROL) = control;
	}
}

static int
ohci_transfer(ohci_state_t *st, usb_device_t *dev, usb_endpoint_t *ep,
    const usb_setup_t *setup, void *data, u32 *length, u32 timeout)
{
	dma_mem_t dma, payload;
	ohci_ed_t *ed;
	ohci_td_t *td;
	u64 td_phys, payload_phys, deadline;
	u32 info, i, count, cc, actual, control, schedule;
	u8 *payload_ptr;

	memset(&dma, 0, sizeof(dma));
	memset(&payload, 0, sizeof(payload));
	if (st->failed || *length > OHCI_PAYLOAD_MAX -
	    (setup != NULL ? OHCI_SETUP_BYTES : 0)) {
		return (-1);
	}
	count = setup != NULL ? ((*length != 0) ? 3 : 2) : 1;
	if (dma_mem_alloc(st->desc_tag, sizeof(*ed) + (count + 1) * sizeof(*td),
	    0, &dma) != 0) return (-1);
	if ((*length != 0 || setup != NULL) && dma_mem_alloc(st->payload_tag,
	    *length + (setup != NULL ? OHCI_SETUP_BYTES : 0), 0,
	    &payload) != 0) goto fail;
	ed = dma.virt;
	td = (ohci_td_t *)((u8 *)dma.virt + sizeof(*ed));
	td_phys = dma.phys + sizeof(*ed);
	payload_ptr = payload.virt;
	payload_phys = payload.phys;
	if (*length != 0 && (setup == NULL ||
	    (setup->bmRequestType & USB_DIR_IN) == 0))
		memcpy(payload_ptr + (setup != NULL ? OHCI_SETUP_BYTES : 0), data,
		    *length);
	if (setup != NULL) {
		memcpy(payload_ptr, setup, sizeof(*setup));
		info = OHCI_TD_DP_SETUP;
		td[0].info = info | OHCI_TD_T_DATA0 |
		    (OHCI_CC_NOTACCESSED << 28);
		td[0].cbp = (u32)payload_phys;
		td[0].be = (u32)(payload_phys + OHCI_SETUP_BYTES - 1);
		td[0].next = count > 1 ? td_phys + sizeof(*td) : td_phys +
		    2 * sizeof(*td);
		if (*length != 0) {
			info = (setup->bmRequestType & USB_DIR_IN) ? OHCI_TD_DP_IN :
			    OHCI_TD_DP_OUT;
			td[1].info = info | OHCI_TD_T_DATA1 | OHCI_TD_R |
			    (OHCI_CC_NOTACCESSED << 28);
			td[1].cbp = (u32)(payload_phys + OHCI_SETUP_BYTES);
			td[1].be = (u32)(payload_phys + OHCI_SETUP_BYTES +
			    *length - 1);
			td[1].next = td_phys + 2 * sizeof(*td);
		}
		info = (setup->bmRequestType & USB_DIR_IN) ? OHCI_TD_DP_OUT :
		    OHCI_TD_DP_IN;
		td[count - 1].info = info | OHCI_TD_T_DATA1 |
		    (OHCI_CC_NOTACCESSED << 28);
		td[count - 1].cbp = 0; td[count - 1].be = 0;
	} else {
		info = (ep->address & USB_DIR_IN) ? OHCI_TD_DP_IN : OHCI_TD_DP_OUT;
		td[0].info = info | OHCI_TD_R | (ep->toggle ? OHCI_TD_T_DATA1 :
		    OHCI_TD_T_DATA0) |
		    (OHCI_CC_NOTACCESSED << 28);
		td[0].cbp = (u32)payload_phys;
		td[0].be = (u32)(payload_phys + *length - 1);
		td[0].next = 0;
	}
	for (i = 0; i < count; i++)
		td[i].next = (u32)(td_phys + (i + 1) * sizeof(*td));
	ed->head = td_phys; ed->tail = td_phys + count * sizeof(*td);
	ed->next = 0;
	ed->info = dev->address | ((u32)(ep == NULL ? 0 : ep->address & 0xf) << 7) |
	    ((u32)(ep == NULL ? dev->max_packet_size0 : ep->max_packet_size) << 16);
	if (ep != NULL && (ep->address & USB_DIR_IN)) ed->info |= OHCI_ED_DIR_IN;
	if (dev->speed == USB_SPEED_LOW) ed->info |= OHCI_ED_SPEED;
	schedule = setup != NULL ? OHCI_CTRL_CLE : OHCI_CTRL_BLE;
	control = ohci_schedule_pause(st, schedule);
	if (st->failed) {
		goto fail;
	}
	if (setup != NULL) {
		*(volatile u32 *)(st->regs + OHCI_CTRL_CURRENT) = 0;
		*(volatile u32 *)(st->regs + OHCI_CTRL_HEAD) = (u32)dma.phys;
	} else {
		ed->next = *(volatile u32 *)(st->regs + OHCI_BULK_HEAD);
		*(volatile u32 *)(st->regs + OHCI_BULK_CURRENT) = 0;
		*(volatile u32 *)(st->regs + OHCI_BULK_HEAD) = (u32)dma.phys;
	}
	ohci_schedule_resume(st, control);
	*(volatile u32 *)(st->regs + OHCI_CMD) =
	    setup != NULL ? OHCI_CMD_CLF : OHCI_CMD_BLF;
	__asm__ volatile("sfence" ::: "memory");
	deadline = usb_now_ms() + (timeout ? timeout : 1000);
	i = 0;
	while (!usb_wait_expired(deadline, &i)) {
		if ((td[count - 1].info >> 28) != OHCI_CC_NOTACCESSED) break;
		__asm__ volatile("pause");
	}
	control = ohci_schedule_pause(st, schedule);
	if (schedule == OHCI_CTRL_CLE) {
		*(volatile u32 *)(st->regs + OHCI_CTRL_CURRENT) = 0;
		*(volatile u32 *)(st->regs + OHCI_CTRL_HEAD) = 0;
	} else {
		ohci_rebuild(st, schedule);
	}
	cc = OHCI_CC_NOERROR;
	for (i = 0; i < count; i++) {
		if ((td[i].info >> 28) != OHCI_CC_NOERROR) {
			cc = td[i].info >> 28;
			break;
		}
	}
	if (ep != NULL && cc == OHCI_CC_NOERROR) {
		ep->toggle = (ed->head >> 1) & 1;
	}
	actual = *length;
	i = setup != NULL;
	if (actual != 0 && td[i].cbp != 0) {
		if (td[i].cbp > td[i].be || td[i].be - td[i].cbp >= actual) {
			actual = 0;
			cc = OHCI_CC_NOTACCESSED;
		} else {
			actual -= td[i].be - td[i].cbp + 1;
		}
	}
	if (*length != 0 && ((setup != NULL &&
	    (setup->bmRequestType & USB_DIR_IN)) || (setup == NULL &&
	    (ep->address & USB_DIR_IN))))
		memcpy(data, payload_ptr + (setup != NULL ? OHCI_SETUP_BYTES : 0),
		    actual);
	*length = actual;
	if (cc != OHCI_CC_NOERROR && st->error_logs < 16) {
		st->error_logs++;
		printk("ohci: transfer failed cc=%u ep=%u addr=%u "
		    "head=%x tail=%x td0=%x last=%x ctl=%x cur=%x\n", cc,
		    ep == NULL ? 0 : ep->address & 0x0f, dev->address,
		    ed->head, ed->tail, td[0].info, td[count - 1].info,
		    *(volatile u32 *)(st->regs + OHCI_CONTROL),
		    *(volatile u32 *)(st->regs + (setup != NULL ?
		    OHCI_CTRL_CURRENT : OHCI_BULK_CURRENT)));
	}
	dma_mem_free(&payload); dma_mem_free(&dma);
	ohci_schedule_resume(st, control);
	return (cc == OHCI_CC_NOERROR ? 0 : -1);
fail:
	dma_mem_free(&payload); dma_mem_free(&dma); return (-1);
}

static int ohci_port_connected(void *arg, u8 port, u8 *speed)
{
	ohci_state_t *st; u32 value;
	st = arg; value = *(volatile u32 *)(st->regs + OHCI_RH_PORT + (port - 1) * 4);
	if (st->failed || (value & 1) == 0) {
		return (0);
	}
	*speed = (value & (1U << 9)) ? USB_SPEED_LOW : USB_SPEED_FULL;
	return (1);
}

static int
ohci_port_reset(void *arg, u8 port)
{
	ohci_state_t	*st;

	st = arg;
	*(volatile u32 *)(st->regs + OHCI_RH_PORT + (port - 1) * 4) = 1U << 4;
	return (0);
}

static int
ohci_port_finish(void *arg, u8 port)
{
	ohci_state_t	*st;
	u32		value;

	st = arg;
	value = *(volatile u32 *)(st->regs + OHCI_RH_PORT + (port - 1) * 4);
	return ((value & ((1U << 4) | 2)) == 2 ? 0 : -1);
}

static int ohci_noop(void *a, usb_device_t *d) { (void)a; (void)d; return (0); }
static int ohci_iface(void *a, usb_device_t *d, u8 i, u8 x)
{ (void)a; (void)d; (void)i; (void)x; return (0); }
static int
ohci_control(void *arg, usb_device_t *dev, const usb_setup_t *setup,
    void *buf, u32 *length, u32 timeout)
{
	return (ohci_transfer(arg, dev, NULL, setup, buf, length, timeout));
}
static int ohci_bulk(void *a, usb_device_t *d, usb_endpoint_t *e, void *b,
    u32 *n, u32 t) { return (ohci_transfer(a, d, e, NULL, b, n, t)); }
static int
ohci_submit(void *arg, usb_device_t *d, usb_endpoint_t *e, void *b,
    u32 n, usb_complete_t c, void *x)
{
	ohci_request_t	*request;
	ohci_state_t	*st;
	u32		info, i;

	st = arg;
	if (st->failed || n > OHCI_PAYLOAD_MAX) {
		return (-1);
	}
	for (i = 0; i < OHCI_MAX_REQ; i++) {
		if (st->requests[i].used && st->requests[i].dev == d &&
		    st->requests[i].ep == e)
			return (-1);
	}
	for (i = 0; i < OHCI_MAX_REQ; i++) if (!st->requests[i].used) {
		request = &st->requests[i];
		memset(request, 0, sizeof(*request));
		if (dma_mem_alloc(st->desc_tag,
		    sizeof(ohci_ed_t) + 2 * sizeof(ohci_td_t), 0,
		    &request->desc_dma) != 0 ||
		    (n && dma_mem_alloc(st->payload_tag, n, 0,
		    &request->payload_dma) != 0)) {
			dma_mem_free(&request->payload_dma);
			dma_mem_free(&request->desc_dma);
			return (-1);
		}
		request->ed = request->desc_dma.virt;
		if (n && (e->address & USB_DIR_IN) == 0) {
			memcpy(request->payload_dma.virt, b, n);
		}
		request->td = (ohci_td_t *)((u8 *)request->desc_dma.virt +
		    sizeof(ohci_ed_t));
		info = (e->address & USB_DIR_IN) ? OHCI_TD_DP_IN :
		    OHCI_TD_DP_OUT;
		request->td->info = info | OHCI_TD_R |
		    (e->toggle ? OHCI_TD_T_DATA1 : OHCI_TD_T_DATA0) |
		    (OHCI_CC_NOTACCESSED << 28);
		request->td->cbp = (u32)request->payload_dma.phys;
		request->td->be = n ? request->td->cbp + n - 1 : 0;
		request->td->next = (u32)(request->desc_dma.phys +
		    sizeof(ohci_ed_t) + sizeof(ohci_td_t));
		request->ed->info = d->address | ((u32)(e->address & 0x0f) << 7) |
		    ((u32)e->max_packet_size << 16) |
		    ((e->address & USB_DIR_IN) ? OHCI_ED_DIR_IN :
		    OHCI_ED_DIR_OUT);
		if (d->speed == USB_SPEED_LOW)
			request->ed->info |= OHCI_ED_SPEED;
		request->ed->head = request->td->next - sizeof(ohci_td_t);
		request->ed->tail = request->td->next;
		request->dev = d;
		request->ep = e;
		request->data = b;
		request->length = n;
		request->complete = c;
		request->arg = x;
		request->periodic = (e->attributes & 3) ==
		    USB_ENDPOINT_XFER_INT;
		request->used = 1;
		/* Prepend without modifying any ED the controller may own. */
		if (request->periodic) {
			request->ed->next = st->hcca->interrupt[0];
			__asm__ volatile("sfence" ::: "memory");
			for (i = 0; i < 32; i++) {
				st->hcca->interrupt[i] = request->desc_dma.phys;
			}
		} else {
			request->ed->next =
			    *(volatile u32 *)(st->regs + OHCI_BULK_HEAD);
			__asm__ volatile("sfence" ::: "memory");
			*(volatile u32 *)(st->regs + OHCI_BULK_HEAD) =
			    request->desc_dma.phys;
			*(volatile u32 *)(st->regs + OHCI_CMD) = OHCI_CMD_BLF;
		}
		return (0);
	}
	return (-1);
}
static void
ohci_poll(void *arg)
{
	ohci_request_t	completed;
	ohci_request_t	*request;
	ohci_state_t	*st;
	u32		status, value, i, cc, control, mask, actual;

	st = arg;
	if (__atomic_exchange_n(&st->busy, 1, __ATOMIC_ACQUIRE)) {
		return;
	}
	status = *(volatile u32 *)(st->regs + OHCI_INT_STATUS);
	status |= __atomic_exchange_n(&st->pending_status, 0,
	    __ATOMIC_ACQ_REL);
	*(volatile u32 *)(st->regs + OHCI_INT_STATUS) = status;
	if (status & OHCI_INT_UE)
		printk("ohci: poll status=%x rh=%x\n", status,
		    *(volatile u32 *)(st->regs + OHCI_RH_STATUS));
	if (status & OHCI_INT_RHSC) {
		for (i = 1; i <= st->ports; i++) {
			value = *(volatile u32 *)(st->regs + OHCI_RH_PORT +
			    (i - 1) * 4);
			if ((value & OHCI_PORT_CHANGE) == 0)
				continue;
			if ((value & OHCI_PORT_CSC) ||
			    ((value & OHCI_PORT_PESC) && !(value & 2) &&
			    st->usb.port[i - 1].phase == USB_PORT_ACTIVE)) {
				usb_controller_port_retry(&st->usb, i);
			}
			*(volatile u32 *)(st->regs + OHCI_RH_PORT +
			    (i - 1) * 4) = value & OHCI_PORT_CHANGE;
		}
	}
	for (i = 0; i < OHCI_MAX_REQ; i++) {
		request = &st->requests[i];
		if (!request->used || request->td == NULL)
			continue;
		cc = request->td->info >> 28;
		if (cc == OHCI_CC_NOTACCESSED)
			continue;
		mask = request->periodic ? OHCI_CTRL_PLE : OHCI_CTRL_BLE;
		control = ohci_schedule_pause(st, mask);
		completed = *request;
		memset(request, 0, sizeof(*request));
		ohci_rebuild(st, mask);
		actual = completed.length;
		if (completed.td->cbp != 0) {
			value = completed.td->be - completed.td->cbp;
			if (value >= actual) {
				cc = OHCI_CC_NOTACCESSED;
			} else {
				actual -= value + 1;
			}
		}
		if (cc == OHCI_CC_NOERROR) {
			completed.ep->toggle = (completed.ed->head >> 1) & 1;
			if (completed.ep->address & USB_DIR_IN) {
				memcpy(completed.data,
				    completed.payload_dma.virt, actual);
			}
		}
		dma_mem_free(&completed.payload_dma);
		dma_mem_free(&completed.desc_dma);
		ohci_schedule_resume(st, control);
		completed.complete(completed.dev, completed.data,
		    cc == OHCI_CC_NOERROR ? actual : 0,
		    cc == OHCI_CC_NOERROR ? 0 : -1, completed.arg);
	}
	__atomic_store_n(&st->busy, 0, __ATOMIC_RELEASE);
}
static int ohci_intr(void *arg)
{
	ohci_state_t *st = arg;
	u32 status;
	status = *(volatile u32 *)(st->regs + OHCI_INT_STATUS);
	if ((status & (OHCI_INT_WDH | OHCI_INT_UE | OHCI_INT_RHSC)) == 0)
		return (-1);
	*(volatile u32 *)(st->regs + OHCI_INT_STATUS) = status;
	__atomic_fetch_or(&st->pending_status, status, __ATOMIC_RELEASE);
	newbus_poll_dispatch(NB_POLL_IRQ);
	return (0);
}
static int
ohci_cancel(void *arg, usb_device_t *dev, usb_endpoint_t *ep)
{
	ohci_state_t *st;
	ohci_request_t *request;
	u32 control, i;
	int found;

	st = arg;
	found = 0;
	for (i = 0; i < OHCI_MAX_REQ; i++) {
		request = &st->requests[i];
		if (request->used && request->dev == dev &&
		    (ep == NULL || request->ep == ep)) {
			found = 1;
			break;
		}
	}
	if (!found) {
		return (0);
	}
	control = ohci_schedule_pause(st, OHCI_CTRL_PLE | OHCI_CTRL_BLE);
	for (i = 0; i < OHCI_MAX_REQ; i++) {
		request = &st->requests[i];
		if (!request->used || request->dev != dev ||
		    (ep != NULL && request->ep != ep)) {
			continue;
		}
		if ((request->td->info >> 28) == OHCI_CC_NOERROR) {
			request->ep->toggle = (request->ed->head >> 1) & 1;
		}
		request->used = 0;
	}
	ohci_rebuild(st, OHCI_CTRL_PLE | OHCI_CTRL_BLE);
	for (i = 0; i < OHCI_MAX_REQ; i++) {
		request = &st->requests[i];
		if (!request->used && request->dev == dev &&
		    (ep == NULL || request->ep == ep)) {
			dma_mem_free(&request->payload_dma);
			dma_mem_free(&request->desc_dma);
			memset(request, 0, sizeof(*request));
		}
	}
	ohci_schedule_resume(st, control);
	return (0);
}

static int
ohci_remove_device(void *arg, usb_device_t *dev)
{
	return (ohci_cancel(arg, dev, NULL));
}

static const usb_controller_ops_t ohci_ops = {
	.port_connected = ohci_port_connected,
	.reset_ms = 55,
	.max_bulk_size = OHCI_PAYLOAD_MAX,
	.port_reset = ohci_port_reset,
	.port_finish = ohci_port_finish,
	.update_ep0 = ohci_noop, .configure_device = ohci_noop,
	.configure_interface = ohci_iface, .cancel = ohci_cancel,
	.remove_device = ohci_remove_device, .control = ohci_control,
	.bulk=ohci_bulk, .bulk_submit=ohci_submit, .interrupt=ohci_submit,
};

static int ohci_pci_probe(pci_device_t *pdev, const pci_match_t *match)
{
	pci_bar_t	bar;
	ohci_state_t	*st;
	u32		i;
	int		slot, rid;
	(void)match; if (pci_read_bar(pdev, 0, &bar) != 0 || bar.is_io || bar.size < 0x100)
		return (-1);
	for (slot=0; slot<OHCI_MAX && ohci_states[slot]!=NULL; slot++);
	if (slot == OHCI_MAX || (st=kmem_calloc(1,sizeof(*st))) == NULL) return (-1);
	pci_enable_memory_space(pdev); pci_enable_bus_mastering(pdev); st->pci=pdev;
	st->nb_dev=pdev->nb_device; st->regs=pmap_map_mmio(bar.base,bar.size);
	if (st->regs == NULL) goto fail;
	st->ports = *(volatile u32 *)(st->regs + OHCI_RH_DESC_A) & 0xff;
	if (st->ports == 0 || st->ports > USB_MAX_PORTS) goto fail;
	printk("ohci: revision=%x ports=%u rhdesc=%x\n",
	    *(volatile u32 *)(st->regs + OHCI_REV), st->ports,
	    *(volatile u32 *)(st->regs + OHCI_RH_DESC_A));
	*(volatile u32 *)(st->regs + OHCI_CMD) = OHCI_CMD_RESET;
	if (ohci_wait((volatile u32 *)(st->regs + OHCI_CMD), OHCI_CMD_RESET, 0,
	    1000000) != 0) goto fail;
	if (ohci_tags_create(st) != 0) goto fail;
	if (dma_mem_alloc(st->hcca_tag, sizeof(ohci_hcca_t), 0,
	    &st->hcca_dma) != 0 || dma_mem_alloc(st->desc_tag,
	    2 * sizeof(ohci_ed_t), 0, &st->list_dma) != 0) goto fail;
	st->hcca=st->hcca_dma.virt; st->control_ed=st->list_dma.virt;
	st->bulk_ed=(ohci_ed_t *)((u8 *)st->list_dma.virt+sizeof(ohci_ed_t));
	for (i=0;i<32;i++) st->hcca->interrupt[i]=0;
	*(volatile u32 *)(st->regs + OHCI_HCCA)=(u32)st->hcca_dma.phys;
	*(volatile u32 *)(st->regs + OHCI_FM_INTERVAL) = OHCI_FI_DEFAULT |
	    (((OHCI_FI_DEFAULT - 210) * 6 / 7) << 16);
	*(volatile u32 *)(st->regs + OHCI_PERIODIC_START) =
	    (OHCI_FI_DEFAULT * 9) / 10;
	*(volatile u32 *)(st->regs + OHCI_CONTROL)=OHCI_CTRL_OPERATIONAL|OHCI_CTRL_PLE|
	    OHCI_CTRL_CLE|OHCI_CTRL_BLE;
	*(volatile u32 *)(st->regs + OHCI_INT_ENABLE)=OHCI_INT_WDH|OHCI_INT_UE|
	    OHCI_INT_RHSC|OHCI_INT_MIE;
	st->usb.bus_device = device_add_child(st->nb_dev, "usb", -1);
	if (st->usb.bus_device==NULL || usb_controller_init(&st->usb,&ohci_ops,st,
	    st->usb.bus_device,st->ports)!=0) goto fail;
	st->usb_initialized = 1;
	if (bus_setup_poll(st->nb_dev, NB_POLL_IRQ, ohci_poll, st,
	    &st->poll_cookie) != 0) {
		goto fail;
	}
	rid=0; st->irq_res=bus_alloc_resource_any(st->nb_dev,SYS_RES_IRQ,&rid,RF_ACTIVE);
	if (st->irq_res==NULL || bus_setup_intr(st->nb_dev,st->irq_res,ohci_intr,st,
	    &st->irq_cookie)!=0) goto fail;
	st->irq_intr_res = bus_intr_resource(st->irq_cookie);
	if (st->irq_intr_res == NULL) st->irq_intr_res = st->irq_res;
	pdev->driver_data = st;
	ohci_states[slot] = st;
	newbus_poll_dispatch(NB_POLL_IRQ);
	return (0);
fail:
	if (st->regs != NULL) {
		*(volatile u32 *)(st->regs + OHCI_INT_DISABLE) = 0xFFFFFFFF;
		*(volatile u32 *)(st->regs + OHCI_CONTROL) = 0;
	}
	if (st->irq_cookie != NULL) {
		if (bus_teardown_intr(st->nb_dev, st->irq_res,
		    st->irq_cookie) != 0) {
			panic("OHCI: cannot drain IRQ after failed attach");
		}
	}
	if (st->irq_res != NULL) {
		bus_release_resource(st->nb_dev, SYS_RES_IRQ,
		    st->irq_res->rid, st->irq_res);
	}
	if (st->poll_cookie != NULL) {
		if (bus_teardown_poll(st->nb_dev, st->poll_cookie) != 0) {
			panic("OHCI: cannot drain poll after failed attach");
		}
	}
	if (st->usb_initialized) {
		if (usb_controller_fini(&st->usb) != 0) {
			panic("OHCI: cannot release USB children after attach");
		}
	}
	if (st->usb.bus_device != NULL) {
		if (device_delete_child(st->nb_dev, st->usb.bus_device) != 0) {
			panic("OHCI: cannot release USB bus after attach");
		}
	}
	if (pci_dma_quiesce(st->pci) != 0) {
		panic("OHCI: cannot fence DMA after failed attach");
	}
	dma_mem_free(&st->list_dma);
	dma_mem_free(&st->hcca_dma);
	ohci_tags_destroy(st);
	kmem_free(st);
	return (-1);
}
static int
ohci_pci_remove(pci_device_t *pdev)
{
	ohci_state_t	*st;
	int		i;

	st = pdev->driver_data;
	if (st == NULL) {
		return (0);
	}
	*(volatile u32 *)(st->regs + OHCI_INT_DISABLE) = 0xFFFFFFFF;
	if (st->irq_cookie != NULL) {
		if (bus_teardown_intr(st->nb_dev, st->irq_res,
		    st->irq_cookie) != 0) {
			return (-1);
		}
		st->irq_cookie = NULL;
	}
	if (st->poll_cookie != NULL) {
		if (bus_teardown_poll(st->nb_dev, st->poll_cookie) != 0) {
			return (-1);
		}
		st->poll_cookie = NULL;
	}
	if (usb_controller_fini(&st->usb) != 0) {
		return (-1);
	}
	if (device_delete_child(st->nb_dev, st->usb.bus_device) != 0) {
		return (-1);
	}

	if (st->irq_res) bus_release_resource(st->nb_dev,SYS_RES_IRQ,
	    st->irq_res->rid,st->irq_res);
	*(volatile u32 *)(st->regs + OHCI_CONTROL) = 0;
	if (pci_dma_quiesce(st->pci) != 0) {
		panic("OHCI: cannot fence DMA during detach");
	}
	for(i=0;i<OHCI_MAX;i++) if(ohci_states[i]==st) ohci_states[i]=NULL;
	dma_mem_free(&st->list_dma); dma_mem_free(&st->hcca_dma);
	ohci_tags_destroy(st);
	kmem_free(st);
	return (0);
}

static const pci_match_t ohci_matches[]={{PCI_ANY_ID,PCI_ANY_ID,0x0c,0x03,0x10}};
static pci_driver_t ohci_driver={.name="ohci",.matches=ohci_matches,.match_count=1,
	.probe=ohci_pci_probe,.remove=ohci_pci_remove};
static devclass_t ohci_devclass={.name="ohci",.maxunit=OHCI_MAX};
PCI_DRIVER_MODULE(ohci,ohci_driver,ohci_devclass,NEWBUS_PASS_STORAGE,NEWBUS_ORDER_EARLY);
int
ohci_pci_register(void)
{
	return (0);
}
