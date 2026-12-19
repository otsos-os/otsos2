# Interrupt Management

OTSOS uses a unified IRQ core between x86 interrupt entry, interrupt
controllers, newbus resources, and device drivers.

## Entry And Vectors

`idt.asm` generates exception stubs for vectors 0 through 31 and IRQ stubs
for vectors 32 through 255, leaving vector 128 for the user `int 0x80` gate.
`idt.c` installs both generated tables and does not maintain a hand-written
list of entry symbols.

The ABI-stable trap frame lives in `trap.h`. Exception policy lives in
`exception.c`, IRQ descriptor/action lifecycle lives in `irq.c`, and
PIC/IOAPIC/LAPIC operations are isolated in `controller.c`.

In 64-bit mode the CPU saves `SS:RSP` even when an interrupt stays at CPL 0.
`registers_t` therefore always includes the full five-word return frame:
`RIP, CS, RFLAGS, RSP, SS`. The scheduler saves the value of `regs->rsp`,
including for a sleeping kernel continuation, and writes the next thread's
context into the same frame. `iretq` restores the target stack directly.
`err_code` remains an exception error code; it is not a stack-switch pointer.
Do not synthesize a three-word kernel return frame or save `&regs->rsp` as
the interrupted stack pointer.

After a switch, the outgoing thread is already available for migration and
its stack may be reused as soon as the BKL is dropped. Before unlocking,
the ASM epilogue calls `scheduler_return_frame()` and moves the complete
register frame to a separate, aligned per-CPU return stack. `smp_unlock()`
and the register pops therefore no longer use the outgoing thread's stack.
The final `iretq` restores the selected thread's own RSP. Returns without
a switch keep their original frame; they do not use the per-CPU stack.
The fallback run-queue selector also rejects threads running on another CPU.

The CPU aligns the interrupt stack to 16 bytes. The five return words,
two stub words and fifteen saved general registers preserve the alignment
required before calling a C handler. An additional `pushfq` would break
that ABI alignment; the interrupted flags are already in the CPU frame.

Timer IRQs may interrupt code that already owns the big kernel lock (BKL).
Their recursive lock entry must not switch threads: the outer continuation
still owns the lock, even if its thread has just been marked sleeping or dead.
`scheduler_switch()` rejects switches at BKL depth greater than one. Sleep
publication masks interrupts before setting `SLEEPING`; the explicit yield
runs only after releasing the outer BKL entries.

A fatal signal detected before a user return redirects execution to
`process_exit_signalled()` on the thread's kernel stack. This entry runs after
the interrupt epilogue has released the BKL, so it reacquires the BKL before
process teardown. Resource release must remain serialized with syscalls,
timer work and teardown on other CPUs.

The IRQ core allocates vectors dynamically. It permanently reserves vector 128
for the syscall gate, vector 48 for the LAPIC timer, and vector 255 for LAPIC
spurious interrupts. Dispatch uses a vector-to-descriptor table and never
assumes `vector == irq + 32`.

## Sources And Domains

An `irq_source_t` identifies an interrupt by domain, hardware IRQ, electrical
attributes, and allocated vector. Supported domains are:

- PIC legacy IRQs;
- IOAPIC GSIs;
- LAPIC local interrupts;
- MSI interrupts.

ISA sources pass through ACPI MADT Interrupt Source Override resolution before
registration. Overrides supply the GSI, polarity, and trigger mode. All MADT
IOAPIC entries are discovered and mapped, so routing is selected by GSI range
rather than by a fixed 24-entry controller.

PIC is used for ISA sources whose resolved GSI is outside all registered IOAPIC
ranges. IRQ7 and IRQ15 use PIC ISR checks for correct spurious interrupt
handling. Controller-specific route, mask, unmask, and EOI operations are
implemented behind the interrupt controller adapter.

## Actions And Lifecycle

`irq_request()` creates or joins a descriptor and `irq_release()` removes an
action. Shared registration requires every action to opt in and requires
compatible trigger, polarity, and per-CPU attributes.

The first action routes and unmasks the source. Removing the last action masks
the source, removes the vector mapping, and releases dynamically allocated
vectors. IOAPIC and LAPIC interrupts receive LAPIC EOI; PIC sources receive PIC
EOI.

Each descriptor tracks total, handled, and unhandled interrupts. Repeated
unhandled interrupts are rate-limited in logs and a sustained unhandled storm
masks non-per-CPU sources. `irq_stats_dump()` prints descriptor state and
counters.

## Newbus

Drivers obtain active `SYS_RES_IRQ` resources and register through
`bus_setup_intr()`. Resource flags describe ISA/GSI namespace, sharing,
trigger mode, and polarity. Newbus converts the resource to `irq_source_t` and
adapts the existing driver callback result to `IRQ_HANDLED` or `IRQ_NONE`.

Drivers must disable device interrupt generation, call `bus_teardown_intr()`,
then release the IRQ resource before destroying device state.

## Consumers

PIT and LAPIC timer register the same system tick action. Selecting LAPIC timer
releases and masks the PIT IRQ source, preventing duplicate ticks.

PS/2 keyboard and mouse, UART RX, virtio-net INTx, EHCI, OHCI, and xHCI use
newbus IRQ resources. Their former timer polling paths and private IRQ
registries are not part of interrupt delivery. Protocol timers, watchdog
servicing, and software recovery work remain timer events because they are not
hardware interrupt sources.
