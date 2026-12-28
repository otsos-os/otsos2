# Kernel ABI

## Overview

OTSOS userspace talks to the kernel through a small custom syscall table. The
CPU entry instruction is still x86-64 `syscall`

## Registers

| Register | Purpose |
|----------|---------|
| RAX | call number in, return value out |
| RDI | arg 1 |
| RSI | arg 2 |
| RDX | arg 3 |
| R10 | arg 4 |
| R8 | arg 5 |
| R9 | arg 6 |
| RCX | user RIP saved by CPU |
| R11 | user RFLAGS saved by CPU |

## Input Events

Native userspace receives direct input through kqueue `EVFILT_INPUT`.  The event
payload is `struct api_input_event` in the trailing `input` field of
`struct kevent`.

Mouse events use `type == API_INPUT_TYPE_MOUSE` and carry both accumulated
device coordinates (`x`, `y`) and packet deltas (`dx`, `dy`, `dz`).  Button
state is in `buttons`; movement/button/wheel/overflow state is in `flags`.

Keyboard events use `type == API_INPUT_TYPE_KEYBOARD` and carry normalized key
data in `key`, `raw`, `mods`, and `ch`.

If the shared input ring overflows for a subscriber, `flags` contains
`API_INPUT_FLAG_DROPPED` and `lost` reports how many events were skipped.

## Power Events

Native userspace receives ACPI power-button notifications through kqueue
`EVFILT_POWER` with `ident == POWER_EVENT_IDENT_SYSTEM`. A button event has
`fflags & NOTE_POWER_BUTTON` and `data` contains the number of button presses
since that knote last reported an event. Register with `EV_ADD | EV_CLEAR`.

The privileged `CALL_POWER_STATE` syscall takes one argument: use
`API_POWER_STATE_SHUTDOWN` or `API_POWER_STATE_REBOOT`. The syscall returns
`-API_ERR_PERM` unless the calling process has kusr privilege; successful
shutdown and reboot requests do not return.

## CPU accounting

Native `CALL_SYS_CPUSTATS` (0x508) takes a pointer to `struct api_cpu_stats`.
The libc call `sysCpuStats(&stats, entries, capacity)` supplies the header
and entry sizes. The kernel rejects unsupported sizes. Capacity is a count
of entries. Passing NULL and zero requests just the summary. The returned
`entry_count` is the smaller of capacity and `cpu_count`. Entries follow CPU
index order, and the summary covers all online CPUs even for a short buffer.
The call returns zero on success. Discard both outputs on error.

Each CPU accumulates nanoseconds in four mutually exclusive states. User
time covers execution in ring 3. Kernel time includes syscalls, synchronous
faults, software yields and kernel threads. Idle time covers scheduler waits.
IRQ time includes entry, lock contention and dispatch for hardware interrupts
including IPIs. The interrupt count excludes spurious interrupts, exceptions
and software yields. Syscalls include both personalities and both entry
instructions. A context switch counts a dispatch to a different thread,
including the first dispatch on a CPU. The global `runnable_threads` gauge
counts threads waiting on the run queue, excluding executing threads.

A time snapshot includes open intervals. The event counters and queue length
are independent observations. With `API_CPU_STATS_SAMPLED`, local timer ticks
sample the interrupted state. Short and interrupt-masked regions can be
missed, especially IRQ handlers. Event counters still count actual events.

Compare successive samples with matching online CPUs and accounting flags.
`sysCpuUsage(&before.total, &after.total)` returns hundredths of a percent
from 0 to 10000. It also accepts two counter sets for the same CPU. Busy
time is the sum of user, kernel and IRQ deltas. Divide by the sum of all
four deltas. A zero interval gives EAGAIN, decreasing counters give EINVAL
and an unrepresentable interval gives EOVERFLOW. For event rates, divide
the event delta by elapsed `uptime_ns` converted to seconds.
