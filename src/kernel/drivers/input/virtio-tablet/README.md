# virtio-tablet PCI driver

BSD-2-Clause; the full license is included in each C source and header.

This is a modern virtio-input PCI driver for absolute pointing devices
(`1af4:1052`). That PCI ID is shared by keyboards and relative mice, so attach
also requires the advertised `ABS_X` and `ABS_Y` capabilities and valid axis
ranges. Multitouch devices that expose only `ABS_MT_*` are not claimed.

## Files

- `protocol.h`: little-endian virtio-input wire layout and constants.
- `tablet.h`: per-device configuration, reports, queues and lifetime state.
- `config.c`: selector queries, generation retries and capability validation.
- `queue.c`: event/status queues, DMA ownership and completion validation.
- `events.c`: absolute axes, five mouse buttons, wheel and report framing.
- `transport.c`: modern PCI transport, MSI-X/INTx, polling and reset recovery.
- `device.c`: newbus discovery, attach/detach, suspend/resume and interface.

The driver registers with newbus at the input pass. IRQs and timer/idle polling
use newbus resources. Both paths and lifecycle operations serialize through the
kernel lock with local interrupts masked. IRQ handling drains a bounded batch;
recovery runs through the polling hook. MSI-X uses one shared vector for both
queues and configuration; INTx and polling are fallbacks.

Both queues use the kernel DMA framework. The event queue stays populated with
writable eight-byte event buffers; the status queue accepts supported LED/SND
output events. Full-width completion IDs, ownership, lengths and ring distance
are checked before descriptor reuse. A confirmed device reset is required before
freeing DMA. If reset times out, bus mastering is disabled and allocations stay
quarantined until a later successful reset. Failed devices retry once per second.

## Input contract

`SYN_REPORT` publishes one coherent pointer report. Raw signed device ranges are
clamped and normalized to the inclusive range `0..65535`; the native event has
`API_INPUT_MOUSE_ABSOLUTE`. The kernel does not use display dimensions. LibSRAPI
and cursord convert normalized coordinates to pixels; SWM applies position
before button hit tests and keeps its existing relative-input path for PS/2.

Left/right/middle/side/extra, back/forward aliases and touch are supported.
Vertical wheel input supports `REL_WHEEL` and the older QEMU `BTN_GEAR_UP/DOWN`
encoding. The current mouse ABI has one vertical wheel axis; horizontal,
high-resolution wheel, pressure and multitouch events are not exported.

`SYN_DROPPED` releases published buttons, discards the incomplete frame and waits
for fresh X and Y before resuming. Virtio-input has no current-key-state query,
so a held button cannot be reconstructed until the device sends it again.
An unsupported event is counted and ignored; a malformed queue triggers reset.

The native entity interface is
`/Entity/Interface/Driver/virtio_tabletN/tablet` (not a POSIX `/dev` node).
Reads return `struct vt_info`, with version, byte size, identity, axis ranges,
interrupt mode, readiness and counters. Writes accept exactly one `vt_event`
at offset zero and reject output capabilities the device did not advertise.
Open interface handles prevent detach through the usual newbus lifetime checks.

## QEMU integration and validation

From `src`, `make virtio` uses GTK, virtio-gpu and `virtio-tablet-pci`. Activating
the tablet gives QEMU an absolute input handler while retaining the virtio-gpu
hardware cursor. The input driver neither draws nor replaces that cursor.

Build checks: kernel, SWM/LibSRAPI, cursord and the boot ISO. The host contract
harness exercises the actual config/report/queue sources with mocked hardware;
it does not boot the OS or emulate GTK. Run it with:

```
python3 tools/check_virtio_tablet.py
```

Runtime verification is performed by the user, as required by the project:

1. Boot with `make virtio`; check the `[VIRTIO_TABLET]` attach line.
2. Switch to the virtio-gpu display, start SWM and check cursor visibility,
   all screen edges, clicks, dragging and wheel scrolling.
3. Switch between QEMU display tabs and fbdev/virtio-gpu, then repeat SWM
   start/exit. Verify that relative mouse input still works without the tablet.
4. Where newbus controls permit it, exercise suspend/resume and detach/reprobe;
   held buttons must be released and input must recover.

GTK cursor visibility still requires verification in the user's QEMU session;
a successful build or host harness cannot establish that frontend behavior.
