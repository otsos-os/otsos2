# AGENTS
* The agent must strictly adhere to the approved plan: it is forbidden to add, modify, or remove anything that was not explicitly specified in the plan.
## Project

otsos2 is a hobbyist x86-64 operating system built from scratch. It has a custom
kernel, a bespoke userspace syscall ABI, a vnode VFS, a custom NSFS
filesystem, and enough POSIX-compatible code to run a musl-linked C program. The
repository is primarily an OS kernel + a few small userspace programs, with a
vendored musl libc under `libc/musl`.

The root of the repo also contains an unrelated `ai.py` (a tiny PyTorch
sentiment-classifier demo) and a separate `BoredOS` directory — both should be
treated as independent projects and not as part of otsos2.

## Tech Stack

- C (kernel, userspace, native programs, ports)
- Zig (ELF loader: `src/userland/elf.zig`, panic helper: `src/kernel/panic.zig`)
- GAS/NASM assembly (boot, interrupts, GDT, context switch, syscalls)
- Clang / LLVM toolchain (`clang`, `ld.lld`, `nasm`, `llvm-size`)
- Custom Multiboot2-compatible BIOS/UEFI loaders + `tools/makeiso.py` and
  `xorriso` for ISO creation
- QEMU for testing (UEFI via OVMF, optional virtio-gpu)
- TOML for build-time Makefile configuration (`src/config.toml`)
- Registry hive DSL under `config/hives/`, compiled by `tools/hivec.py` into
  the `cmseed` boot module consumed by the runtime configuration manager
- musl libc (vendored, pre-configured for x86_64-linux-musl)

## Architecture

Monolithic kernel with the following rough layers:

1. Boot (`src/boot/boot.s`) — 32-bit protected mode, Multiboot2 entry point,
   identity/higher-half page tables, long mode switch, then `kmain()`.
2. Kernel core (`src/kernel/kernel.c`) — initializes core services, boot memory,
   interrupts, and newbus, then lets registered drivers attach by pass before
   loading `init`.
3. Memory management (`src/kernel/mm/*`) — bootmem discovery, segmented buddy
   physical allocator (`vm_phys`), page policy (`vm_page`), VM-page-backed UMA,
   kmem size-class/page-run facade, VM object/page/map/pager, page tables (`pmap`).
4. Process/threading (`src/kernel/process.c`, `thread.c`, `scheduler/scheduler.c`) —
   process table, threads, context switch, round-robin scheduler, signals, futex.
   Runnable threads sit on a single run queue (`thread_runq_*`), sleepers on
   hashed wait channels, and timed sleepers on a sorted deadline list
   (`thread.c`).
   Scheduler CPU accounting in `src/kernel/scheduler/cpu_account.c` stores cumulative
   user, kernel, idle and IRQ nanoseconds in `pcpu_t`. SYSCALL, exception and
   IRQ entry account before the BKL. Trap return uses the selected frame.
   `scheduler_cpu_idle()` preserves caller IRQ flags around interruptible HLT.
   Native `sysCpuStats()` reads online totals and optional per-CPU entries
   in one sysctl vector.
   LibDesktop samples totals for DE and Settings with `sysCpuUsage()`.
   `scheduler_time_snapshot()` supplies uptime and summed CPU idle time at one
   validated observation, including open intervals and retained per-CPU totals.
   Software tick clocks use per-CPU `scheduler_account_tick()` sampling instead
   of interval interpolation; this approximation runs on every local timer IRQ
   independently of the single owned system tick.
5. Drivers (`src/kernel/drivers/*`) — newbus-managed storage, filesystems,
   devfs nodes, input, UART, timers, RTC, watchdog, PMU, ACPI, PCI,
   network, DRM/KMS, and display backends.
6. Syscalls (`src/kernel/syscall.c`, `src/kernel/api/*`) — native ABI plus
   optional Linux/POSIX personality layer.
7. Entity manager (`src/kernel/entity/`) — data-oriented entity store with
   parallel SoA columns, per-process handle tables, and a native-only
   `/Entity` namespace.
8. Userspace (`init/`, `progs/`, `ports/`) — small freestanding programs loaded as
   Multiboot modules and copied into `/bin` by the kernel.

## Main Subsystems

### Kernel (`src/kernel/`)

- `kernel.c` — entry point `kmain()`, boot sequence, module extraction, status
  lines, and hand-off to userspace.
- `api/` — native syscall implementations (`data_*`, `proc_*`,
  `fs_*`, `mem_*`, `sys_*`, `drm_*`, `event_*`, `kusr_*`, `posix/*`).
- `io/` — common Entity I/O requests, providers, readiness, standard handles,
  and pipes.
  Native and POSIX transfers share a synchronous uio cursor. Regular NSFS
  files copy between filesystem blocks and user buffers directly. Entity I/O
  owns the file position. Each write retry starts with the original cursor
  and publishes progress only on success. Other providers retain a contiguous
  buffer per operation to preserve stream and datagram semantics.
- `api/posix/` — Linux-compatible syscall personality when process
  `personality == PERSONALITY_POSIX`.  Syscall numbers track Linux x86-64.
  Absolute paths in POSIX user images use /compat/linux first. VFS retries
  from the native root on ENOENT. Relative paths retain cwd or dirfd.
  Spawn keeps native drld and the initial ABI selection unchanged.
  POSIX sockets support AF_UNIX and AF_INET TCP/UDP; AF_INET routes through the
  native `net_endpoint_*` stack rather than a separate socket stack.
- `mm/` — memory ownership is `bootmem -> vm_phys -> vm_page -> UMA -> kmem`.
  `vm_phys.c` owns segmented buddy free runs; `vm_page.c` owns page references,
  wiring and paging queues; `uma.c` owns VM-page-backed slabs; `kmem.c` selects
  UMA size classes or direct contiguous page runs. `vm_object.c`, `vm_map.c` and
  `vm_pager.c` consume that stack and must not reintroduce an allocator beneath it.
  `vm_object` stores owned pages in a four-level radix tree; `vm_map` is a
  standalone RB-tree-backed address space
  Common TLB management lives in `mm/vm/tlb.*`.
- `mm/dma/` — the single kernel DMA framework inspired by FreeBSD `bus_dma(9)`
- `drivers/` — storage, filesystem, video, keyboard, timer, ACPI, power, PCI,
  watchdog, PMU. Early serial console setup goes through `console_early_init()`;
  UART's full driver attach is a newbus ISA module. UART probing uses a
  scratch-register probe; do not bring back the old loopback-only availability
  check.
- `drivers/audio/intel-hda/` checks PCI D0 before MMIO and uses GCAP for
  DMA limits and stream counts. `audio/hdaudio/` reads STATESTS after reset,
  polls CORB/RIRB with bounded waits and keeps a separate graph per codec.
  Enable stream interrupts only after registering the handler.
- `drivers/newbus/` — FreeBSD-like driver model. Concrete drivers self-register
  with `DRIVER_MODULE`, `PCI_DRIVER_MODULE`, `ISA_DRIVER_MODULE`,
  `FIRMWARE_DRIVER_MODULE`, `PLATFORM_DRIVER_MODULE`, or
  `PSEUDO_DRIVER_MODULE`; attach ordering is controlled by pass/order. Keep
  `kernel.c`, `interrupts/handlers.c`, `drivers/newbus/nexus.c`, PCI core, DRM
  core, VFS core, and DevFS registries free of concrete driver enumeration.
  Drivers may also expose named I/O interfaces via
  `newbus_interface_register`/`newbus_interface_unregister`
  (`src/kernel/drivers/newbus/interface.c`); an interface is a per-device
  table of read/write/ioctl/stat callbacks. Each registered interface and
  each visible device gets a persistent entity: devices live at
  `/Entity/Interface/Driver/<devunit>` and interfaces at
  `/Entity/Interface/Driver/<devunit>/<iface>`. The namespace is
  native-ABI-only, is not mounted in VFS, and is invisible to the POSIX
  personality, which keeps using `/dev`. Entity handles to an interface pin
  it so a KOFO module cannot be unloaded while the entity is referenced.
  A driver may register an interface in any pass: the entity subsystem only
  comes up at `NEWBUS_PASS_CORE`, so a registration before that leaves the slot
  unbound and `newbus_entity_init()` sweeps the pending slots once entities
  exist. Do not "fix" an invisible interface by moving its driver to a later
  pass — that hides an ordering bug the sweep already solves.
  I/O on these entities goes through the entity arch ops table
  (`entity_arch_io_register`) and the native entity syscalls
  `entityRead`/`entityWrite`/`entitySeek`/`entityIoctl`.
  Nexus creates only generic buses (`firmware`, `platform`, `isa`, `pseudo`);
  PCI creates generic function children; drivers claim devices via probe.
  Resources and IRQs must flow through `bus_set_resource`,
  `bus_alloc_resource*`, and `bus_setup_intr`. `bus_setup_poll()` schedules
  callbacks on the kernel taskqueue worker in BKL-serialized batches. Pending
  event bits coalesce. Use `bus_setup_poll_irq()` only for bounded,
  non-blocking handlers that are safe in timer interrupt context.
  `bus_teardown_poll()` synchronously drains active callbacks and must run
  outside its callback without a spin mutex or critical section held.
  `kernel/workers/taskqueue.c` starts its worker after `userspace_jump()`
  claims the init thread. Before that, the boot GUI calls the bounded
  kernel_taskqueue_bootstrap service with no current thread and IRQs enabled,
  so deferred input works on the first-boot setup screen. Embedded task objects
  keep IRQ-side scheduling allocation-free.
  Registry keys under `SYSTEM.Newbus` are a policy/config overlay only:
  they may enable/disable drivers, buses, or devices and provide driver
  tunables, but must not become a concrete driver startup list or device
  discovery source.
  Linker-set registration depends on the `.newbus.drivers` section in
  `src/linker.ld`.
- `drivers/USB/` — USB transport-neutral core.  It owns standard descriptor
  parsing, endpoint contracts and USB-interface newbus children; host
  controllers and class drivers remain separate modules.  USB interfaces are
  dynamically enumerated, so their newbus drivers must support reprobe/hot-plug.
  HCI deferred IRQ handlers mark connection changes. The usb_service timer
  advances root-port debounce, reset, address recovery and bounded retries.
  The USB core assigns EHCI/OHCI root-port addresses. xHCI uses its own
  Address Device command. Only fully enumerated devices appear in ports[].
  USB diagnostics use printk without a dedicated file logger.
  The xHCI parent DMA tag must allow XHCI_XFER_SEGS for payload maps.
  Context and ring tags separately require a single segment.
- `drivers/net/usbnet.c` owns shared RNDIS, ECM and NCM transfers, queues,
  link state and netdev lifetime. Keep each TX batch until its final USB
  completion, including any terminating zero-length bulk OUT packet.
  `cdc_ether.c` binds CDC Union interfaces and negotiates NCM on data alt 0
  before enabling bulk endpoints. Alt 0 restores the advertised input size.
  `cdc_ncm.c` handles NTB16/32 framing. Normalize payload offsets modulo
  nonzero divisors and check the entire NDP chain before delivering frames.
- `drivers/net/rndis.c` negotiates RNDIS after attach through a deferred timer
  hook. Interrupt notifications and timed response reads share one pending
  command. Match the response type and request ID, using the actual USB
  transfer length. RNDIS queries without input data keep both input length
  and offset zero. An offset at the end of the message stalls QEMU usb-net.
  Arm RX before publishing the network interface. Drain pending transfers
  before restarting negotiation and drain the poll hook before detach.
- `sysctl/` provides FreeBSD-style named values and tables via `CALL_SYSCTL`.
  Built-in sources use `CTL_SOURCE`. Firmware metadata lives in `hw.firmware.*`.
- `drivers/firmware/` — the platform firmware driver. (uefi/bios abstraction)
- Firmware descriptors store physical table addresses. MM's `pmap_direct_map()`
  returns bounded views through the shared kernel direct map without changing
  page tables or cache attributes; ACPI caches/returns kernel
  virtual pointers, and SMBIOS/EFI consumers map physical ranges before reading.
  Never dereference firmware physical addresses through boot identity mappings:
  they are absent in process page tables. Multiboot anchors are retained as
  direct-map pointers while addresses reported by the firmware API stay physical.
- `drivers/acpi/` — ACPI tables plus a from-scratch AML interpreter.
- `drivers/pmu/` — CPU performance monitoring driver. Owns CPUID/MSR PMU
  detection, counter programming, per-CPU counter state, and `drivers_log`
  status lines. Trace code should consume it through the PMU API instead of
  programming processor counters directly.
- `drivers/fs/nsfs/` — installed and live root filesystem. Its 4 KiB blocks
  hold checksummed data and an indexed inode tree. Transactions pin a
  checkpoint, stage private changes and publish through alternating
  checkpoints. The disk format is documented in `drivers/fs/nsfs/FORMAT.md`.
  BIOS and UEFI have a read-only protocol implementation in the bootloader.
- `drivers/fs/hivefs/` — registry hive store and pack validator. It validates
  `cmseed` and exposes hives, keys, and values only through registry APIs.
- `drivers/fs/vfs/` — tiny vnode-based VFS; used by POSIX personality and devfs.
- `drivers/fs/posix/devfs.c` — device nodes: `/dev/null`, `/dev/zero`, `/dev/random`,
  `/dev/urandom`, `/dev/tty`, `/dev/console`, `/dev/fb0`, `/dev/ptmx`,
  `/dev/pts/*`. `/dev/fb0` is a root-only Linux fbdev-compatible character
  device backed by the boot linear framebuffer.
- `drivers/fs/posix/procfs.c` — read-only process/system metadata, mounted
  at `/proc` by its own newbus module. Static definitions dispatch checked
  process/thread/fd snapshots; open vnodes own byte/directory snapshots and
  validate Entity generations and credentials. Includes self/thread-self,
  status/comm, saved startup cmdline, known exe/cwd/root links, fd/fdinfo,
  task directories, version/meminfo/cpuinfo/mounts/filesystems. Process image
  metadata is immutable, shared on fork/copy/clone, replaced on successful
  exec and released on teardown. CPU descriptions are captured locally by
  PCPU attach. cwd remains shared; magic links, CPU-time accounting and
  complete maps/statm are outside this version.
- `drivers/fs/posix/sysfs/` — Linux-compatible metadata filesystem mounted
  at `/sys` by its own newbus module. Its private adapters read general
  PCI, CPU, network, block/NVMe, graphics, USB, ACPI/SMBIOS/EFI and physical
  memory metadata APIs. No subsystem registers sysfs objects or includes
  sysfs headers. Keep exported paths/attributes compatible with Linux;
  do not add an `otsos` namespace or advertise unsupported hardware controls.
  Namespace catalogs are atomically replaced and pinned by open vnodes.
  General registry identities distinguish replaced devices from reused slots.
  Native `/Entity` remains independent. Details and guest checks live in
  `src/kernel/drivers/fs/posix/sysfs/README.md`.
- VFS tracks canonical vnode paths and a filesystem-independent working
  directory, resolves relative symlink targets, and supplies mount-relative
  backend lookup plus filesystem metadata. POSIX openat/newfstatat use vnode
  paths instead of casting backend data; readlinkat and statfs/fstatfs consume
  these general VFS operations.
- VFS backends may return checked lookup errors and mandatory mount flags,
  and expose a general block-device requirement for metadata. Mount/type
  enumeration returns copied registry information. Directory entries can
  supply getdents64 inode values. Dynamic vnodes have size zero but full-file
  reads stream to EOF; no-mmap vnodes are rejected by both file-mapping
  adapters. Common vnode write checks report read-only policy.
- VFS owns working-directory and mount topology rules. Disk filesystems
  receive retained mount instances and explicit views through the common
  backend contract. The I/O execution scope pins the caller while SMP-safe
  work runs. NSFS open files retain inode identities across renames and unlink.
  Process-owned native mounts leave the namespace on process teardown.
- ACPI root discovery, AML, power management and metadata consumers share
  table enumeration and FADT auxiliary-table access. BIOS/UEFI vendor detection
  uses the common bounded SMBIOS record/string parser. Network configuration
  and external MTU writes use one interface setter and the same validation.
- `drivers/video/drm/` — minimal DRM: GEM buffers, KMS objects, primary/cursor
  planes, atomic commit, fbdev, RAPI raster adapters, and a virtio-gpu
  backend.  Display modes are owned by the driver: `drm_driver_t.get_modes`
  reports what the connector can drive (virtio-gpu asks the host for EDID and
  parses it with `drm/edid.c`; without EDID it reports the modes it can
  allocate), and `drm_driver_t.set_mode` programs a mode and updates the CRTC
  geometry.  `drm/modes.c` caches the list on the primary connector, picks the
  preferred mode, applies the `SYSTEM\Drm.Screen` policy, bumps
  `drm_mode_generation()` on every successful change and unbinds the plane
  framebuffers that no longer match the mode.  A driver that cannot change the
  mode (the firmware framebuffer) must not set `DRM_DRIVER_F_MODESET`; the
  core then rejects `DRM_OP_SET_MODE` instead of pretending.
- `drivers/video/drm/rapi/` — the shared kernel GUI library: surfaces, drawing,
  widgets, layout, focus, input dispatch, and black minimalist styling.
- `drivers/video/evr/` — early video render. RAPI uses it
  before DRM initialization and for an allocation-free panic screen. It
  contains pixel operations and backend setup, without terminal or widget
  policy. Preserve emergency rendering after an ordinary DRM handoff.
  BIOS and UEFI loaders emit complete 38-byte RGB framebuffer tags with the
  actual VBE/GOP channel bit ranges; EVR validates these before mapping.
  Newbus `mb1`/`mb2` fields contain physical addresses. EVR obtains bounded
  direct-map views with `pmap_direct_map()` before reading those structures.
- `net/` — polling Ethernet/ARP/IPv4/ICMP/UDP stack with a native TCP stream
  MVP; virtio-net supports modern PCI and legacy/transitional PCI I/O
  transports. The timer IRQ schedules network RX polling on the kernel
  taskqueue worker after the network subsystem has initialized.
  Virtio-net mirrors carrier changes to NETDEV_F_RUNNING and NET_IFF_RUNNING.
  Settings reads the latter via API_NET_CTL_GET_IFACE.
  TCP reserves sequence space on enqueue. Only the head segment's
  sent_bytes prefix is outstanding. ACKs must stay within that prefix,
  and forward progress resets the retransmission retry count.
- Con sends SIGWINCH only for a changed window size. Ignored signals must
  not interrupt I/O or event waits. The GUI terminal coalesces configure
  events and retries grid allocation and console size updates independently.
- `console/` — Con Entity stream sessions, PTYs, and retained termios line
  discipline. These streams do not render. Con sessions use archetype 22
  and the native `/Entity/Interface/Con` namespace, with Factory, Log, and
  per-session Host/Input/Output/Control endpoints. Userspace terminals render
  session output. Kernel logs are shown through RAPI.
- `event/` — kqueue-style event system (read, write, timer, proc, signal, user,
  keyboard, mouse, native IPC, power and DRM filters).  `EVFILT_DRM` reports
  display mode changes, edge-triggered on the DRM mode generation
  (`NOTE_DRM_MODE`, `data` = generation).
  Positive `kevent` timeouts arm the current thread's `sleep_target_ticks`;
  `time_tick()` wakes the waiter at its deadline.  A timed wait must never call
  `proc_sleep()` without arming and later clearing that deadline.
  Knotes live on two intrusive lists: the owning kqueue's list, and a
  per-filter list
- POSIX epoll lives in `kernel/api/posix/epoll/` and binds the neutral
  `EVFILT_POLL` kqueue filter to vnode readiness operations. Resource-owned
  sources in `kernel/event/poll.*` deliver pipe/socket/Con/PTY readiness;
  poll/select use temporary queues through `api/posix/readiness.c`.
  `api/posix/descriptor.c` distinguishes actual descriptor counts from entity
  memory pins and removes final-close interests via per-file reverse lists.
  Ownership, locking and runtime validation are documented in the epoll README.
- `ipc/` — named native IPC services and connected sessions with atomic
  messages, credentials, correlation IDs, bounded queues, backpressure, timed
  calls, handle lifecycle integration, and `EVFILT_IPC` readiness. Messages
  may transfer up to `IPC_MAX_HANDLES` entity capabilities; queued messages
  retain their entities, and receivers get process-local handles preserving
  the sender's access mask.  Readiness is delivered through
  `ipc_endpoint_t.watchers`, not by scanning process handle tables.
- `trace/` — kernel observability core: DTrace-like providers/probes, safe
  per-session programs with predicates/actions, per-session per-CPU buffers,
  kernel aggregations, PMU samples from `drivers/pmu`, and syscall/IRQ/
  scheduler/kqueue tracepoints. Runtime toggles live in the `SYSTEM` registry
  hive.
- `entity/` — data-oriented entity manager: `entity.c` (SoA store, IDs,
  refcounts), `entity_handle.c` (per-process handle tables), `entity_ns.c`
  (native `/Entity` namespace), plus `api/entity.c` syscall handlers and
  `api/entity_io.c` (archetype release hooks + IO helpers). Legacy
  `api_handle_t`/`api_object_t` tables are removed: native data/net/ipc/reg
  syscalls and the POSIX fd layer are backed by entity handles. kqueue ids
  and `EVFILT_ENTITY` are entity-aware; SHM segments and trace sessions are
  registered as entities (`ENTITY_ARCH_SHM`, `ENTITY_ARCH_TRACE`). GEM
  buffers, KOFO modules, newbus devices/interfaces, DRM KMS objects, Con sessions,
  processes and threads are registered as observable entities
  (`ENTITY_ARCH_GEM`, `ENTITY_ARCH_KOFO`, `ENTITY_ARCH_NB_INTERFACE`,
  `ENTITY_ARCH_NB_DEVICE`, `ENTITY_ARCH_DRM`, `ENTITY_ARCH_CON`,
  `ENTITY_ARCH_PTY`, `ENTITY_ARCH_PROCESS`, `ENTITY_ARCH_THREAD`). GEM, KOFO
  and newbus handles are entity kernel handles (pid 0) with raw-slot fallback
  before entity init. Handles are `(generation << 16) | slot`; entity IDs
  pack archetype/generation/index. Per-process handle snapshots stay dynamic; Entity I/O (read/write/seek/ioctl) is
  dispatched through per-archetype `entity_io_ops_t` tables registered with
  `entity_arch_io_register`; `api/entity_io.c` owns the dispatcher and the
  FILE/VNODE/PIPE handlers, `drivers/newbus/interface.c` owns the newbus
  handlers.
  Access policy is runtime-configurable via `SYSTEM.Entity.EnforceOwnership`.
  Handles carry per-handle properties (`entity_handle_props`); the only
  property today is `ENTITY_HANDLE_F_INHERIT` (`ENTITY_CTL_GET_FLAGS` /
  `ENTITY_CTL_SET_FLAGS`).  A new handle is NOT inheritable: `fork`/`clone`
  duplicate the whole table (`entity_handle_copy_all`), but an exec-like
  `spawn` keeps only inheritable handles (`entity_handle_copy_inheritable`,
  used through `api_inherit_handles`).  This is what keeps a spawned child
  from pinning an unrelated service endpoint; `posix_inherit_fds()` applies
  the same rule to POSIX fds via `FD_CLOEXEC`.
- `kshell/` — optional kernel debug shell in a RAPI GUI window; runtime command
  metadata and prompt live in the `SYSTEM` registry hive.
- `crypto/` — SHA-256, HMAC-SHA256, PBKDF2, ChaCha20, RNG, plus `kusr`
  authentication.
- `interrupts/`, `gdt.c`, `time.c`, `futex.c`, `syscall.c`, `process.c`,
  `thread.c`, `scheduler/scheduler.c`, `panic.c`, `useraddr.c`.
  The interrupt subsystem has a logical IRQ core in `interrupts/irq.c` with
  dynamic vector allocation and PIC, IOAPIC/GSI, and LAPIC-local domains.
  Hardware drivers register through newbus `bus_setup_intr()`; the core owns
  shared-line dispatch, ACPI ISO routing, masking, EOI, statistics, and storm
  handling. Device interrupt delivery must not be added to timer poll hooks.

### Bootloader (`src/boot/`)

- `boot.s` — Multiboot2 header, graphical menu, PIT-based countdown, long mode
  setup, calls `kmain`. It is loaded by the custom BIOS/UEFI bootloaders.
- `boot/bootloader/bios/` — custom legacy BIOS loader in C/ASM, builds
  the BIOS El Torito image used by the hybrid ISO and `make run_bios`.
- `boot/bootloader/uefi/` — custom UEFI loader in Zig with a small ASM
  trampoline, builds the EFI image used by the hybrid ISO and `make run`.
- `boot/bootloader/lib/` — loader-agnostic helpers shared by BIOS and UEFI
  paths (bootpack, ELF64, Multiboot2, string).

### Minimal C library (`src/mlibc/`)

- Kernel-only C library: string, stdio, stdlib, hardware I/O, `kprintf`, `itoa`,
  and a small TOML parser. Kusr credential storage uses the CM registry.
- Simple mlibc routines may be written in Kato and compiled through
  `etc/kato/src/main.py` into generated C objects during the kernel build.

### ELF loader (`src/userland/`)

- `elf.zig` — ELF parsing/loading in Zig.
- `userspace.c` — address-space setup, user stack allocation, and prepared ELF
  process creation. Init remains unqueued until `userspace_jump()` claims it
  under CLI/thread_lock; its optional postclaim callback starts the kernel UI
  worker before loading init's CR3. Ordinary process/thread creation still
  publishes through the existing callers after full context initialization.
- `userspace.asm` — assembly to enter Ring 3.

### Userspace programs (`init/`, `progs/`, `ports/`)

- `init/init.c` — first userspace process. It starts `/usr/bin/swm` with
  three Entity standard handles and supervises it through kqueue process
  notifications and delayed restart timers. There is no per-TTY init hive
  or kernel terminal binding. Native and POSIX children inherit explicit
  standard streams through the spawn and descriptor adapters.
- `progs/sh/` 
  See progs/sh/README.md for syntax, editor keys and scripting limits.
- `progs/yes.c`, `fetch.c`, `udp_echo.c`, `tcp_echo.c`, `send.c`,
  `ssh/main.c`, `posix_hello.c`, `musl_test.c`, `demons/cursord.c` — small test/utility
  binaries and daemons. `dhcpc` is an IPC control client; `dhcpd` owns the
  DHCP lease lifecycle and publishes `system.network.dhcpd`.
- `progs/sshot/` captures the primary DRM plane through privileged
  `drmCapture` and saves PNGs in `/usr/share/screenshots/` with LibImage.
  `API_OPEN_CREATE | API_OPEN_EXCL` reserves a new name through VFS.
- `progs/oven.c` uses public `native.h` ABI structs and constants, with an
  explicit header dependency in its build rule. Do not copy `api_fs_stat`:
  its inode/link fields, nanoseconds and 256-byte name must fit the buffer
  passed to the kernel, including stat calls for parent directories.
- `progs/posix_hello.c` uses Linux x86-64 syscall numbers and expects the
  POSIX personality.
- `progs/musl_test.c` uses real musl headers and is statically linked against
  vendored musl.
- `progs/yabox/` contains native small utility programs such as `ls`, `cat`,
  `cp`, `mv`, `rm`, `mkdir`, `unzip`, and `profile`. The utility and bootpack
  Makefiles also list ps, cpus, sysctl, time, mem, color, kusr and drm.
  kusr authenticates in a child process and passes
  the requested argv directly to the selected executable.
- `progs/toolchain/` contains native OTSOS toolchain programs such as `as` and
  `ld`.
- `progs/regedit/` is the registry editor.
- `progs/GUI/browser/` is the native web browser. It uses LibHtml/LibCSS
  for documents and styles, LibG for rendering, LibTLS for HTTPS and LibJS
  for JavaScript. Browser-specific DOM, events, timers and other Web API
  bindings live in `progs/GUI/browser/web_api/`, separately from LibJS.
- `progs/games/` builds `/usr/bin/gmng` and games in `/usr/games/bin/`.
  LibG loads `gmng.xml`, `card.xml` and SVG artwork from `/usr/share/gmng/`.
  LibGame (`/usr/lib/game.so`) saves under `/usr/games/saves/<game>/`.
  Simple Race uses SRAPI's new offscreen device, FIXED4 positions and
  optional reciprocal depth test.
  prots/games it`s a mini games for otsos, gmng it`s a games launcher
- `progs/GUI/settings/` and `progs/GUI/about/` are native GUI applications.
- `progs/GUI/fm/` is the native graphical file manager (`/bin/fm`).
- `ports/lua/` — Lua interpreter port, uses musl's `Scrt1.o` and is dynamically
  linked as a PIE against shared `libc.so` (via `-pie -dynamic-linker /lib/ld-musl-x86_64.so.1`).
  Patched via `ports/lua/diff.patch`, set up by `ports/lua/setup.sh`.

### Vendored libc (`libc/musl/`)

- Configured for x86_64-linux-musl with shared libraries enabled.
- Builds both `lib/libc.a` (static) and `lib/libc.so` (shared + dynamic linker).
- The dynamic linker (`ld-musl-x86_64.so.1`) is `libc.so` itself (musl unified model).
- `lib/Scrt1.o` — PIE startup crt, used by dynamically linked programs.
- The kernel build optionally links `progs/musl_test` statically against it.
  Do not modify upstream musl unless you know what you are doing.

### Native libc (`libc/native/`)

- Native C runtime for the native userspace ABI, separate from musl and separate from
  POSIX compatibility.
- Public API uses kernel-native names: `io*`, `con*`, `data*`, `fs*`, `proc*`,
  `event*`, `sys*`, `drm*`.
- Source files are split by subsystem (`data.c`, `fs.c`, `proc.c`,
  `event.c`, `sys.c`, `drm.c`, etc.); do not collapse them into one wrapper
  file.
- `ioRead`/`ioWrite` and typed requests operate on Entity handles. Standard
  streams contain three actual process-local Entity handles; `-1` means
  closed. `ioGetStandard()` returns a borrowed handle, which callers must
  not close unless intentionally closing that standard stream.
- Con mode, size, foreground group, and session controls use `con*` helpers
  on a Control handle. Interactive native programs such as SSH save an
  `api_con_mode`, enter raw mode, and restore it before exit. `conReadKey`
  decodes UTF-8/ANSI stream input; raw hardware input remains a separate API.
- Native shared memory uses process-local entity handles. `shmGet()` creates or
  opens a segment, `shmMap()` maps it, `shmCtl()` provides `STAT`/`RMID`, and
  `shmClose()` releases the handle. SHM handles can be transferred through
  native IPC capability slots; raw SysV SHM ids remain internal to the POSIX
  personality.
- `stdio` is buffered
- Builds `lib/crt0.o`, static `lib/libc.a` and shared `lib/native.so`.
  Native GUI programs use the shared runtime through the `/lib/drld` linker.
- Keep POSIX-only work on musl / personality layer; do not blur the two.

### Native archive library (`libc/LibArchive`)

- Small native userspace archive library built on top of `libc/native`.
- Can work with archive formats such as ZIP (for decompression and
  compression) for now.
- Own streaming ar, ustar/GNU/PAX tar, gzip and XZ/LZMA2 readers also exist.
  Tar supports incremental feed/finish and entry BEGIN/DATA/END callbacks.
  XZ checksum support includes CRC32, CRC64 and SHA256 through LibCrypto.
  Zstd, bzip2, legacy LZMA, XZ filter chains and concatenated compressed streams
  are unfinished. Decoder allocations have no artificial memory limits.

### Native package library (`libc/LibPkg`)

- Own Debian version/control/relation parsers, catalogue storage, iterative SAT
  dependency selection and `.deb` streaming through caller-owned read
  callbacks. It does not open files or read the registry.
- Configuration belongs to `progs/packages`, in the userspace `packages`
  registry hive. Repositories are `packages.repositories`, with policy,
  trust and paths in their respective keys. Keep resource-limit knobs out of
  this configuration, as the user requested.
- apt reads indexes up to the signed I/O count limit per call and handles
  short reads. Regular NSFS files need no transfer-sized kernel buffer.
- LibImage writes PNG chunk headers, payloads and CRCs with ioWritev,
  including the empty IEND payload. sshot uses this writer.
- packages.paths.Root defaults to /compat/linux. apt creates that directory
  before staging. Existing registry hives retain their configured Root.
- `progs/packages` uses the library for signed repository updates, archive
  verification, staged extraction, installed status, per-package file
  manifests, upgrades and removal. These paths commit through NSFS
  transactions. Maintainer scripts and conffile merging remain to be built.
- Repository-relative paths and installed archive paths have separate
  validators. Repository paths reject URI delimiters and escapes; archive paths
  follow filesystem naming rules while still rejecting absolute paths, empty
  components, `.`/`..` traversal and control characters.
- `apt` prints download and installed-size deltas before changes, asks for
  confirmation unless `-y`/`--yes` is supplied, and renders transaction
  progress from archive download/extraction work through the final commit.
  `--force-overwrite` allows a change transaction to replace existing files
  that are not owned by the package database.
- NSFS transactions include package files, manifests, and installed status.
  Repository updates publish the verified indexes together in another
  transaction.
- `libc/LibPkg/README.md` describes the API, supported formats and host checks.

### Native OpenPGP library (`libc/LibOpenPGP`)

- Parses binary and ASCII-armored OpenPGP packet streams, v4 RSA public keys
  and subkeys, detached signatures and clear-signed messages.
- Verifies SHA-1/SHA-256/SHA-384/SHA-512 RSA PKCS#1 signatures using only
  LibCrypto. Host interoperability checks cover Debian trixie InRelease with
  RSA-4096, GnuPG output comparison, armor CRC24 and damaged signatures.
- It has no registry, file, network or trust-policy access. `progs/packages`
  owns trusted-key selection, repository policy and I/O.
- The bootpack installs `/bin/dcerts`, not CA roots or Debian OpenPGP keys.
  `dcerts --tls` installs the pinned TLS root-bundle sample, then
  `dcerts --dpgp` downloads the trixie archive/security keys over verified TLS
  and validates their pinned fingerprints. The userspace registry maps the
  `debian-archive` SignedBy name to the installed keyring path.
- EdDSA OpenPGP signatures, v5/v6 keys and self-signature/revocation policy are
  not implemented yet. A Debian InRelease containing multiple signatures is
  accepted when at least one supported signature matches a trusted RSA key.

### Native crypto library (`libc/LibCrypto`)

- Small native userspace crypto library built on top of `libc/native`, not
  POSIX/OpenSSL.
- Builds `lib/libcrypto.a` and exports a compact SSH-oriented primitive set:
  random bytes, secure wipe, constant-time memory equality, SHA-256, SHA-512,
  HMAC-SHA256, IETF ChaCha20, original 64-bit nonce/counter ChaCha20 for SSH
  packet ciphers, Poly1305, RFC8439 ChaCha20-Poly1305, Curve25519/X25519, and
  Ed25519 signature verification.
- Its generic 32-bit-limb big integer reserves one reduction limb and accepts
  RSA moduli through 4096 bits; changing that capacity changes its native ABI
  with no legacy compatibility structure.
- Poly1305 is used by the SSH transport MAC path; keep its final
  reduction/serialization compatible with RFC Poly1305 vectors before
  debugging higher-level SSH packet authentication failures.
- Keep new primitives freestanding and native-ABI friendly.  Do not add POSIX
  file/socket dependencies here.

- LibMTProto embeds LibCrypto big integers by value. Keep its object files
  dependent on `libcrypto.h` and relink tclient after an ABI change.
  If the connection drops while waiting for auth.checkPassword, verify
  login on the same auth key using inputUserSelf. Never replay the proof
  across reconnects or infer authorization from the connection state.
  Keep one content-related ping outstanding at a time. The main session
  uses ping_delay_disconnect with a 60-second delay and media uses ping.
  Match both message and ping IDs before retiring the request.

### Native SSH library (`libc/LibSSH`)

- Native userspace SSH protocol library built on top of `libc/native` and
  `libc/LibCrypto`; it is intended to support a real native SSH client rather
  than a POSIX port.

### Graphical keyboard layouts (`libc/LibKeyMap`)

SWM manages layouts in userspace, delivers UTF-8 through Sprot, and reads the
layout order and switch shortcut from the user registry.
LibKeyMap loads `.kmap` files and translates physical keys and modifiers to
Unicode.
Sprot exposes a generation-checked snapshot of SWM's selected keymap.

### X11 compatibility

LibX4Sprot connects POSIX X11 clients to native x4sprotd through SHM.
Xlib and XCB share the connection, request sequences and resource allocator.
Rendering uses Sprot, LibG and LibTTF; SWM starts the daemon through autostart.

### Native image library (`libc/LibImage`)

- LibG image helpers support JPEG in addition to PNG; decoding lives in LibImage.
- LibG supports memory targets and rectangular frames of arbitrary thickness.

### Native SVG library (`libc/LibSVG`)

- Parse-only SVG geometry library.

### Native CSS library (`libc/LibCSS`)

- Generic stylesheet parsing, selector matching and cascade through a host
  node interface. Used by LibHtml layout and browser DOM selector queries.

### Native HTML library (`libc/LibHtml`)

- HTML document tree, parsing, mutation helpers, layout and LibG rendering
  glue. The embedder supplies text/image callbacks and handles scripts.

### Native JavaScript library (`libc/LibJS`)

- Minimal freestanding JavaScript interpreter, independent of the browser
  and Web API. Builds `lib/libjs.a`; public embedding API is `include/js.h`.
- Hosts supply native functions and object property hooks; execution and
  memory limits are configurable. JavaScript support is partial.

### Dynamic linking support

- The kernel already handles `PT_INTERP` in both `spawn.c` (`api_proc_spawn`)
  and `posix_proc.c` (`posix_execve`):
  - Loads the main ELF via `elf_load_full`.
  - If `li.interp_off != 0`, reads the interpreter path from the ELF.
  - Loads the interpreter binary from the filesystem at `ELF_INTERP_BASE` (0x40000000).
  - Sets `aux.at_base = ELF_INTERP_BASE` and entry point to interpreter entry.
  - The dynamic linker (musl's `libc.so`) performs symbol resolution and jumps
    to the program's `_start`.
- The dynamic linker is installed as a multiboot module `ld-musl` →
  `/lib/ld-musl-x86_64.so.1` (copied from `libc.so`).
- Programs using dynamic linking must be built as PIE (`-pie`), linked against
  musl's `Scrt1.o` and `-lc` (shared), with `-dynamic-linker /lib/ld-musl-x86_64.so.1`.
- `libc/LibExec/dld` contains experimental native `drld`, a small C runtime
  loader built against `libc/native` and installed as `drld` →
  `/lib/drld`.  It is intended for simple ELF64 `.so` linking via native
  syscalls, not as a full musl `ld.so` replacement yet.

### Configuration

- `src/config.toml` — build-time Makefile input for feature toggles and the
  version bump prompt. The kernel does not load it as runtime config.
- `config/hives/*.hive` — source DSL for initial registry hives. These files
  are compiled by `tools/hivec.py` into `../bin/cmseed`, which is copied into
  the bootpack as module `cmseed`. The kernel loads it into the registry
  store, and `kernel/cm/` reads runtime settings through registry APIs.
- `BOOT.Modules.*.Dest` in `config/hives/BOOT.hive` maps Multiboot module
  names to filesystem destinations. The Makefile asks `tools/hivec.py` for the
  module names when building the bootpack, and the kernel reads the same keys
  at runtime to install modules into the live NSFS root.
- The `ld-musl` module in `[modules]` provides the musl dynamic linker at
  `/lib/ld-musl-x86_64.so.1` for dynamically linked programs.

### Tooling / scripts

- `add_copyright.sh` — prepends the BSD-2-Clause copyright header to `.c`,
  `.h`, `.s` files.
- `tools/toml_get.sh` — helper used by Makefiles to read `config.toml` values.
- `tools/modules.pl` — legacy extractor for old `[modules]` TOML configs; do
  not use it for new bootpack module wiring.
- `tools/hivec.py` — compiles registry hive DSL files into the binary `cmseed`
  hive pack.  The format is little-endian and table-based: HPK contains HIVE
  blobs, and each HIVE contains node/value/string/data tables plus CRC32.
- `tools/makeiso.py` — small `xorriso` wrapper that creates the hybrid
  BIOS+UEFI ISO from the BIOS disk image and EFI system partition image.

## Repository Structure

- `src/` — kernel, bootloader, mlibc, userland ELF loader.
- `src/kernel/cm/` — configuration manager API over the registry hive store.
- `config/hives/` — source registry hive DSL used to build the initial
  `cmseed` boot module.
- `init/` — first userspace process (`init`) and `hello` test.
- `progs/` — native OTSOS userspace programs and native toolchain utilities.
- `ports/` — third-party ports such as Lua and CPython.
- `libc/musl/` — vendored musl libc source + prebuilt objects.
- `bin/` — build artifacts (objects, `kernel.bin`, `disk.img`, `.map`).
- `tools/` — helper scripts for the build.
- `add_copyright.sh` — license header script.
- `ddps.md` — project-specific C coding style (DDPS / FreeBSD-like).
- `readme.md` — short human-oriented description.
- `src/kernel/abi.md` — native syscall register ABI.
- `src/mlibc/spec.md` — mlibc overview.

## Important Entry Points

- `src/boot/boot.s:457` — `start` label, earliest boot code.
- `src/kernel/kernel.c:310` — `kmain()` — kernel main.
- `src/kernel/syscall.c:60` — `syscall_init()` — syscall/sysret setup.
- `src/kernel/syscall.c:86` — `syscall_handler()` — dispatch.
- `src/kernel/api/posix/posix.c:160` — `posix_syscall_handler()` — POSIX
  personality dispatch.
- `src/kernel/drivers/newbus/` — driver module registry, generic bus tree,
  resource tables, IRQ dispatch, and poll hooks.
- `src/userland/userspace.c:56` — `userspace_init()` — enable Ring 3.
- `src/userland/userspace.c:139` — `userspace_load_elf()` — create a process.
- `init/init.c:250` — `_start()` — first userspace process.
- `src/kernel/scheduler/scheduler.c` — `scheduler_tick()` — timer-driven preemption.
- `src/kernel/trace/trace.c` — `trace_init()` — profiling/tracing core.
- `src/kernel/drivers/fs/nsfs/vfs.c` — NSFS root mount and VFS adapter.
- `src/kernel/drivers/video/drm/drm.c` — DRM core.
- `src/kernel/api/api.h` — native syscall structs and constants.
- `src/kernel/api/posix/posix.h` — POSIX syscall numbers and structs.
- `src/kernel/syscall.h` — native syscall numbers (`CALL_*`).

## Development Workflow

Build from `src/`:

```bash
cd src
make          # interactive version prompt; builds kernel + init + ports + ISO
make run      # QEMU with UEFI + GUI, using the custom loader
make run_nodis # QEMU with UEFI, no display
make run_bios # QEMU BIOS mode, same hybrid ISO
make virtio   # QEMU with virtio-gpu
make debug    # QEMU with `-d int,cpu_reset`
make clean
```

The Makefile expects: `clang`, `ld.lld`, `nasm`, `zig`, `xorriso`, `mtools`,
`python3`, `llvm-size`, `qemu-system-x86_64`, and OVMF at
`/usr/share/ovmf/OVMF.fd`.

The current GUI/Entity migration permits compilation and static analysis only.
Do not launch QEMU, guest programs, host runtime tests, or test executables.
Do not commit, reset, broadly revert files, or bump versions. Preserve unrelated
changes and dirty Lua/CPython submodules.

## Conventions

### Style (DDPS)

- Read `ddps.md` before writing any C code.
- Every new source/header requires accurate `!DEFINES!` and `!SPACE!`
  manifests and the full project BSD-2-Clause license from `LICENSE`.
  An SPDX identifier or abbreviated copyright notice is insufficient.
- For existing files, inspect original Git HEAD. If HEAD had no manifests,
  do not add them. Update existing manifests accurately.
- Preserve each existing license's original Git HEAD position relative to
  manifests and other header content, including licenses before manifests.
  These explicit exceptions override generic header placement in `ddps.md`.
- Hard tabs for indentation, 80-column limit, K&R braces (`if (...) {`),
  function opening brace on its own line.
- Function declaration style: return type on its own line, then function name and
  args. Example: `void\nfoo(int x)`.
- Local variables declared at the top of the block, sorted by size (largest
  first), grouped by semantic purpose. No mid-block declarations.
- No space between `*` and pointer variable name: `char *str;`.
- Use `return (value);` form.
- Avoid complex initializers in declaration blocks.

### Naming and file organization

- Headers: `<kernel/...>` for kernel headers, `<mm/...>` for memory headers,
  `<mlibc/...>` for mlibc, `<userland/...>` for userland.
- Include paths are set via `-I. -Ikernel -Ikernel/drivers/video` in the main
  Makefile.
- Kernel modules are usually one `.c` + `.h` pair per logical unit; larger
  subsystems (DRM, POSIX) get subdirectories.
- Public API is declared in headers; implementation files are named after the
  subsystem (e.g., `kernel/api/write.c` implements `api_data_write`).

### Critical invariants

- Syscall adapters copyin/copyout/copyinstr into trusted kernel buffers;
  user range checks only prove canonical bounds. copyout_process needs the
  target CR3 active; page copies take the map lock only for bounded
  resident-page access, faults run outside it; futexes prefault atomic
  user_load32 under the wait interlock.
- VFS owns all DAC (search, open, exec, namespace, metadata); backends apply
  creation credentials inside the inode-creation transaction. User signals
  go through process_signal_user (process_send_signal = kernel-generated);
  observation handles grant no parent wait rights.
- Teardown waits until no CPU runs its threads; in-flight I/O defers
  retirement until cancellation unwinds. Death clears wait/deadline
  memberships; wakeups never revive dead threads. User APC targets carry
  thread + owner Entity generations.
- getdents uses the common I/O position transaction: dup, fork and lseek
  share the open-description position.
- USB cancel means the transfers can never touch DMA buffers or callbacks
  again; detach blocks submissions first. HCI IRQs only ack and dispatch
  NB_POLL_IRQ; callbacks run via newbus deferred poll hooks drained
  synchronously before teardown.
- DMA backing frees only after acked reset/stop or a successful PCI DMA
  fence. BIO deadlines ask for cancellation — never fake completion.
  Sync BIO callers keep stack and buffers until the driver finishes.

- Synchronous IPC correlation IDs are kernel-assigned, distinct from message
  IDs, valid only while a call awaits its first reply; late/duplicate
  replies drop before taking queue capacity.
- Virtio PCI common configuration 64-bit queue addresses are written as two
  32-bit accesses. VirtualBox rejects or mishandles a single 64-bit MMIO store
  even though QEMU accepts it.
- Do not touch `kernel.c` boot order without understanding the memory-map and
  Multiboot module layout. Driver startup belongs in newbus modules, not in
  `kernel.c`.
- Do not add concrete driver calls or lists to `nexus.c`, `kernel.c`, IRQ
  handlers, PCI core, DRM core, VFS core, or DevFS init. Add or update a module
  in the driver implementation and let it probe through the generic bus/resource
  APIs.
- Do not derive interrupt vectors from IRQ or GSI numbers. Obtain vectors from
  the IRQ core; vector 48 is reserved for the LAPIC timer, 128 for `int 0x80`,
  and 255 for LAPIC spurious interrupts.
- NSFS transactions are bound to one mount and one thread. Metadata
  publication is serialized per volume, with concurrent preparation of
  independent writes. POSIX callers use VFS through the personality layer.
- POSIX personality is opt-in per process via `CALL_PERSONALITY` (`0xFFFF`);
  default is `PERSONALITY_POSIX`.
- POSIX `vfork`/`clone3(CLONE_VM | CLONE_VFORK)` is emulated in
  `api/posix/posix_proc.c`; do not add Unix-specific process state to the core
  process model.  The temporary child shares the parent's CR3 without owning
  it, and the POSIX layer releases the parent after child `execve` or exit.
- **Children are matched by parent entity id, never by ppid.** 
- **Three notification mechanisms.**  Synchronous
  (`procWait`/`procWaitHandle`), asynchronous (`kernel/apc.c` exit upcall, and `kqueue`.
- **User APCs: normal vs special.**  A normal user APC is delivered only in an
  alertable wait (`apcAlert`), so its handler runs at a moment the program
  chose and need not be async-signal-safe.  A special user APC is delivered at
  any return to user mode and is as dangerous as a signal handler -- handlers
  must do nothing but set a flag and call `apcReturn()`.  `apcReturn()`
  restores the interrupted frame whole, `rax` included, so an interrupted
  syscall still reports its own result.
-Newbus devices/interfaces are entities
  bound under `/Entity/Interface/Driver/...`; do not mount them in VFS and do
  not expose them to POSIX syscalls. POSIX programs use `/dev`.
- `/Entity` is the native-ABI-only entity namespace; it is not mounted in VFS
  and must stay invisible to the POSIX personality. Entity syscalls live in
  the `0xD00` block and are implemented in `kernel/api/entity.c`.
- Do not reintroduce per-subsystem handle/object tables; new resources must
  register an archetype and go through `entity_io_*` / `entity_handle_*`.
- POSIX `mremap(2)` is implemented in `api/posix/posix_mem.c` on top of
  VMA clipping/relocation helpers in `mm/vm/vm_map.c`; `MREMAP_DONTUNMAP`
  deliberately returns `EINVAL` because its Linux userfaultfd semantics are not
  modeled yet.
- `src/config.toml` is build-time only. Runtime kernel settings must go through
  `kernel/cm/` and the registry hives.
- Scheduler policy lives under `SYSTEM.Scheduler`
- The system tick is owned, not per-CPU.  Every CPU's local timer accounts
  its own tick in `pcpu_t.ticks`, but only the CPU whose count raises the
  shared `timer_ticks` (see `timer_tick()`) runs the system-wide tick duties:
  timekeeping, kqueue/IPC timers, RNG, and newbus poll dispatch. Deferred poll
  callbacks run on the kernel taskqueue worker. Only callbacks explicitly
  registered through `bus_setup_poll_irq()` execute from the timer interrupt.
  Never let every CPU increment the shared tick, or uptime and every deadline
  scale with the CPU count.
- **Display mode policy lives under `SYSTEM.Drm.Screen`:** `AutoResize`
  (bool) picks the connector's preferred mode -- the monitor's native timing
  from EDID, or the largest mode inside the system default bound when the
  display states none.  With `AutoResize` off, `Width`/`Height` (u32) are
  used, and an unsupported size keeps the current mode.  The consumer
  (`CM_CONSUMER_DRM`) is refreshed after CM initializes and on demand. A
  mode change bumps the mode generation, wakes `EVFILT_DRM`, and makes RAPI
  refresh its rendering target and layout. Mode changes must go
  through `drm_mode_set()`; never write CRTC/plane properties directly to
  fake a modeset.
- Kernel logs, kusr password setup, panic, and the optional debug shell use
  RAPI GUI screens. First-boot setup must succeed before starting init.
  Do not restore TTY switching, `SYSTEM.Console` terminal policy, or a text
  console renderer. Con/PTY termios remains stream discipline only.
- Keyboard policy lives under `SYSTEM.Input.Keyboard.PreferredDriver` and
  accepts `auto`, `ps2`, or `usb`. The input consumer switches only registered
  drivers; hardware sources continue to be drained while inactive without
  publishing their events. Refresh it with `API_REG_CONSUMER_INPUT`.
- Wheel input uses positive values for up and negative values for down.
  SWM forwards the wheel delta unchanged as Sprot `pointer_axis.dy`;
  GUI scroll offsets must decrease for positive wheel deltas and increase
  for negative ones
- Relative mouse hardware publishes `dx`/`dy`; display-space pointer position
  belongs to the compositor, which integrates and clamps those deltas to its
  output.  Sprot pointer coordinates are absolute within the target surface
  and DE/LibG marks them with `SRAPI_MOUSE_ABSOLUTE`.  Do not make the kernel
  input layer depend on DRM dimensions.
- Network stack policy lives under `NETWORK.Stack`: `Enabled`, `PollHz`
  (1-1000),
  and `DefaultTtl` (1-255). Interface keys may set `Mtu`; Ethernet interfaces
  are limited to IPv4 minimum MTU 68 and the lower of 1500 or the driver's
  advertised maximum.
  Network settings are cached by `CM_CONSUMER_NET` and never read from poll or
  packet hot paths.
- **Privilege model:** native `kusr_auth` and POSIX `euid == 0` are treated as
  the same root privilege inside the kernel (`proc_has_privilege()`).  Init and
  kernel processes start as root; children inherit credentials on fork/clone/
  copy/spawn.  Non-root / non-kusr processes are blocked from `/conf` and from
  dangerous syscalls (kmeminfo, DRM master ops, privileged input control). POSIX
  programs can drop or swap credentials via `setuid`/`setgid` (syscalls 105/106).
- `/dev/fb0` follows the same root privilege check in its vnode operations and
  native open path; POSIX mode is `0600`, and POSIX `mmap()` maps the device via
  a device-backed VM object.
  GEM mappings retain their backing through `vm_object_create_owned()` and
  pass a physical base to the device pager. Concrete release callbacks stay
  in the API adapter; VM releases them outside its object locks. GEM Entities
  retain backing until their final handle or observation pin is released.
- **DMA goes through `mm/dma` and nowhere else.**
- Witness lock stacks are maintained even while runtime Witness diagnostics are
  disabled, because `SYSTEM.Sync.Witness` may be enabled after early boot locks
  have already been acquired.

## Dependencies Between Modules

- `boot.s` → `kernel.c` (`kmain`)
- `kernel.c` → memory (`mm/*`), interrupts (`idt`), timer core, newbus,
  userspace, kshell, CM registry, crypto, syscalls. Concrete drivers attach via
  newbus passes instead of direct boot calls.
- `syscall.c` → `api/*` handlers; for `PERSONALITY_POSIX` it delegates to
  `posix_syscall_handler()`.
- `process.c`/`thread.c`/`scheduler/scheduler.c` → each other, `mm/vm/pmap.h`, `interrupts/trap.h`.
- `userspace.c` → `elf.zig`, `pmap`, `vm_page`, `vm_map`, `vm_object`,
  `process`, `thread`, `gdt`.
- `api` layer → Entity I/O, VFS/devfs, Con/PTY, DRM, process/thread,
  memory, and time.
- `drivers/fs/vfs` exposes backend registration; concrete filesystem/devfs
  modules register themselves through newbus.
- `drivers/video/drm` exposes driver registration; display backends register
  themselves through newbus or their parent bus.
- `kshell` → RAPI, keyboard input, and CM.
- `crypto` → `drivers/timer` for RNG entropy; `kusr` → `crypto` for
  PBKDF2/HMAC auth.


## Things Every Agent Should Know

- Kernel data allocations (bootmem, kmem heap, vm_page metadata, GEM
  buffers) are accessed through the direct map at `DMAP_BASE`
  (`0xFFFF800000000000`), which maps physical memory 0-64GB with 2MB huge
  pages; it is built statically in `src/boot/boot.s` (PML4[256]) before long
  mode. `KERNEL_VMA` (`0xFFFFFFFF80000000`) is only the kernel image mapping
  (phys 0-2GB). Phys->VA for kernel data: `phys + DMAP_BASE`; VA->phys:
  `va - DMAP_BASE`. Kernel image addresses (e.g. `&kernel_end`) still use
  `KERNEL_VMA`. `pmap_table_ptr()`, `bootmem_alloc()`, direct kmem page runs,
  physical page zero/copy helpers and the Zig ELF loader's `phys_to_ptr()`
  (`src/userland/elf.zig`) must all use `DMAP_BASE`; the old
  `KERNEL_VMA`-based data mapping wraps for phys >= 2GB and silently
  aliases the identity map on machines with more than 2GB RAM.
- The entity store uses an AoSoA layout: metadata is SoA columns inside
  blocks of `ENTITY_BLOCK_ENTRIES`
- `entity_create()` and `entity_attach()` reset every data/i32 column for
  the selected slot before publishing a new generation. Release hooks need
  the old payload until teardown completes, but a reused slot must never
  inherit old backing pointers, offsets or readiness interest lists. Native
  FILE entities own a path in data[1]; POSIX FILE entities leave it zero.
- otsos2 is a single-address-space kernel during boot; userspace processes get
  their own page tables via `pmap_create()`.
- The kernel is loaded at `0xFFFFFFFF80000000` (higher half) after the bootloader
  sets up identity + higher-half mappings. See `src/linker.ld`.
- Userspace programs are loaded at `0x400000` and use a stack at
  `0x00007FFFFFFFFFF0`. See `init/linker.ld`.
- The kernel.c copies Multiboot modules (`init`, `yes`, `sh`, `fetch`,
  `posix_hello`, `send`, optional `musl_test`) into `/bin/` on the root
  filesystem before starting `init`. These are not on disk; they come from the
  ISO.
- The bootpack also carries `cmseed`, generated from `config/hives/*.hive`.
  The `hivefs_cmseed` newbus firmware module validates it and initializes
  `kernel/cm/` early. Registry keys and values are accessed through the CM API.
- `config.toml` changes can affect build-time feature flags, but not runtime
  kernel settings or bootpack module destinations.
- `libc/musl` is vendored and pre-built. Do not run its `configure` again unless
  you want to rebuild `config.mak` from scratch; instead edit `config.mak` if
  needed.
## Notes

- The native syscall ABI is documented in `src/kernel/abi.md`: RAX = number,
  RDI/RSI/RDX = first three args, syscall/sysret, returns in RAX. POSIX
  personality uses Linux x86-64 calling convention (R10/R8/R9 for args 4–6).
- There is no CI. LibPkg has explicit host test targets, but the native package
  manager is unfinished. The build is Makefile-based.


- The interrupt subsystem now separates the ABI-stable trap frame (`interrupts/trap.h`), exception policy (`interrupts/exception.c`), IDT gate/stub installation (`interrupts/idt.*`), and IRQ controller adapter (`interrupts/controller.c`). IRQ source selection uses registered IOAPIC GSI ranges; PIC/IOAPIC/LAPIC EOI and masking stay behind the controller adapter.
- The interrupt assembly exports generated exception and IRQ stub tables. Vector 48 remains LAPIC timer, 49 yield, 128 syscall, and 255 spurious; dynamic vectors are allocated by `interrupts/irq.c`.

If someone changes in otsos please update this file.
Follow the existing codebase, do not redesign it. 
