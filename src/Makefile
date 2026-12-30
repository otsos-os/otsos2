TARGET ?= x86_64-elf
CC = clang
ZIG = zig
PYTHON ?= python3
LD = ld.lld
NM ?= llvm-nm
AS = nasm
QEMU = qemu-system-x86_64
XORRISO = xorriso
QEMU_GUI_OPTS ?= -display gtk
QEMU_NODISPLAY_OPTS ?= -display none
QEMU_MEM_OPTS ?= -m 1024

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fno-pic -fstack-protector-strong -g -O2 -fno-omit-frame-pointer -fno-builtin -mno-red-zone -mcmodel=kernel -mno-sse -mno-mmx -mno-sse2 -mno-avx -mno-80387 -I. -Ikernel -Ikernel/drivers/video
LDFLAGS ?= -m elf_x86_64 -T linker.ld -Map=../bin/kernel.map
NASM_FORMAT ?= elf64
ZIG_TARGET ?= x86_64-freestanding

.DEFAULT_GOAL := all

include kernel/kshell/kshell.mk
CFLAGS += $(KSHELL_DEFINES)

include kernel/drivers/disk/disk.mk
CFLAGS += $(DISK_DEFINES)

include kernel/drivers/disk/nvme/nvme.mk
CFLAGS += $(NVME_DEFINES)

include kernel/audio/audio.mk
CFLAGS += $(AUDIO_DEFINES)

KERNEL_BIN = ../bin/kernel.bin
ISO_IMAGE = ../otsos.iso
MAKEISO = ../tools/makeiso.py
DISK_IMG = ../bin/disk.img
PORTS_DIR = ../ports
PROGS_DIR = ../progs
MUSL_DIR = ../libc/musl
NATIVE_DIR = ../libc/native
MUSL_LIBC = $(MUSL_DIR)/lib/libc.a
MUSL_CRT1 = $(MUSL_DIR)/lib/crt1.o
YES_BIN = $(PROGS_DIR)/yes
FETCH_BIN = $(PROGS_DIR)/fetch
SHELL_BIN = $(PROGS_DIR)/sh/sh
OVEN_BIN = $(PROGS_DIR)/oven
REGEDIT_BIN = $(PROGS_DIR)/regedit/regedit
INSTALL_BIN = $(PROGS_DIR)/install/install
INSTALL_XML = $(PROGS_DIR)/install/install.xml
DPKG_DEB_BIN = $(PROGS_DIR)/packages/dpkg-deb
APT_CACHE_BIN = $(PROGS_DIR)/packages/apt-cache
APT_BIN = $(PROGS_DIR)/packages/apt
DCERTS_BIN = $(PROGS_DIR)/dcerts
CURSORD_BIN = $(PROGS_DIR)/demons/cursord
SRAPI_DEMO_BIN = $(PROGS_DIR)/srapi_demo
GAME_BINS = $(PROGS_DIR)/games/build
GMNG_DIR = $(PROGS_DIR)/games/gmng
GMNG_ART = $(patsubst gmng-art-%,$(GMNG_DIR)/art/%.svg,\
	$(filter gmng-art-%,$(MULTIBOOT_MODULES)))
LIBGAME_SO = ../libc/LibGame/lib/game.so
SWM_BIN = $(PROGS_DIR)/GUI/swm/swm
DE_BIN = $(PROGS_DIR)/GUI/swm/de
TERM_BIN = $(PROGS_DIR)/GUI/term
BROWSER_BIN = $(PROGS_DIR)/GUI/browser/browser
FM_BIN = $(PROGS_DIR)/GUI/fm/fm
LIBFM_SO = ../libc/LibFM/lib/fm.so
PV_BIN = $(PROGS_DIR)/GUI/pv/pv
NOTEPAD_BIN = $(PROGS_DIR)/GUI/notepad/notepad
NOTEPAD_XML = $(PROGS_DIR)/GUI/notepad/notepad.xml
SETTINGS_BIN = $(PROGS_DIR)/GUI/settings/settings
SETTINGS_XML = $(PROGS_DIR)/GUI/settings/settings.xml
ABOUT_BIN = $(PROGS_DIR)/GUI/about/about
ABOUT_XML = $(PROGS_DIR)/GUI/about/about.xml
TCLIENT_BIN = $(PROGS_DIR)/tclient/tclient
TCLIENT_XML = $(PROGS_DIR)/tclient/tclient.xml
SHMTEST_BIN = $(PROGS_DIR)/shmtest
UDP_ECHO_BIN = $(PROGS_DIR)/udp_echo
TCP_ECHO_BIN = $(PROGS_DIR)/tcp_echo
SEND_BIN = $(PROGS_DIR)/send
SSHOT_BIN = $(PROGS_DIR)/sshot/sshot
SSH_BIN = $(PROGS_DIR)/ssh/ssh
DHCPC_BIN = $(PROGS_DIR)/dhcpc
DHCPD_BIN = $(PROGS_DIR)/demons/dhcpd
POWERD_BIN = $(PROGS_DIR)/demons/powerd
POSIX_HELLO_BIN = $(PROGS_DIR)/posix_hello
MUSL_TEST_BIN = $(PROGS_DIR)/musl_test
TOOLCHAIN_AS_BIN = $(PROGS_DIR)/toolchain/as/as
TOOLCHAIN_LD_BIN = $(PROGS_DIR)/toolchain/ld/ld
LUA_BIN = $(PORTS_DIR)/lua/lua/lua
CPYTHON_DIR = $(PORTS_DIR)/cpython/cpython
CPYTHON_BIN = $(PORTS_DIR)/cpython/cpython/python
CPYTHON_STDLIB_ZIP = ../bin/python314.zip
DOOM_BIN = $(PORTS_DIR)/doom/doom
DOOM_WAD = $(PORTS_DIR)/doom/doom1.wad
TEST_WAV = /home/booga/Загрузки/test.wav
GOOGLE_SANS_TTF = ../user/fonts/Google_Sans/Google_Sans/static/GoogleSans-Regular.ttf
NOTO_SANS_MONO_TTF = ../user/fonts/Noto_Sans_Mono/static/NotoSansMono-Regular.ttf
PROGRAM_ICONS = $(wildcard ../user/icons/programs/*)
KEYMAP_FILES = $(wildcard ../user/keymaps/*.kmap)
MUSL_LDSO = $(MUSL_DIR)/lib/libc.so
LDSO_BIN = $(PORTS_DIR)/ld-musl-x86_64.so.1
NATIVE_LIBC = $(NATIVE_DIR)/lib/libc.a
NATIVE_CRT0 = $(NATIVE_DIR)/lib/crt0.o
NATIVE_SO = $(NATIVE_DIR)/lib/native.so
DLD_BIN = ../libc/LibExec/dld/drld
X4SPROT_DIR = ../libc/LibX4Sprot
X4SPROTD_BIN = $(PROGS_DIR)/demons/x4sprotd/x4sprotd
X4SPROT_POSIX_SO = $(X4SPROT_DIR)/lib/libx4sprotposix.so
X4SPROT_TRANSPORT = $(X4SPROT_DIR)/lib/libx4sprottransport.a
YABOX_DIR = $(PROGS_DIR)/yabox
YABOX_TOOLS = ls cat chmod touch pwd whoami rm mkdir rmdir cp mv mmod unzip \
	profile lse ecat wavplay ps cpus sysctl time mem color kusr drm
CMSEED_BIN = ../bin/cmseed
UCMSEED_BIN = ../bin/ucmseed
BOOT_HIVE = ../config/hives/BOOT.hive
KOFO_PACK = ../tools/kofo_pack.py
KOFO_KSYMTAB_GEN = ../tools/kofo_ksymtab.py
HELLO_DRIVER_KO = ../bin/hello-driver.ko
HELLO_DRIVER_KOFO = ../bin/hello-driver.kofo
KOFO_MODULE_CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fno-pic \
	-fno-stack-protector -g0 -O2 -fno-omit-frame-pointer \
	-fno-builtin -fno-asynchronous-unwind-tables -mno-red-zone \
	-mcmodel=large -mno-sse -mno-mmx -mno-sse2 -mno-avx \
	-mno-80387 -I. -Ikernel -Ikernel/drivers/video
HIVE_SOURCES := $(sort $(wildcard ../config/hives/*.hive))
USER_HIVE_SOURCES := $(sort $(wildcard ../config/hives/usr/*.hive))
LIBC_ENABLED := $(shell sh ../tools/toml_get.sh config.toml libc enabled true)
MULTIBOOT_MODULES := $(shell $(PYTHON) ../tools/hivec.py --list-boot-modules $(BOOT_HIVE))
DOOM_ENABLED := $(shell sh ../tools/toml_get.sh config.toml doom enabled true)
CPYTHON_ENABLED := $(if $(filter python,$(MULTIBOOT_MODULES)),true,false)
DRLD_ENABLED := $(if $(filter drld,$(MULTIBOOT_MODULES)),true,false)
NATIVE_SO_ENABLED := $(if $(filter native-so,$(MULTIBOOT_MODULES)),true,false)
YABOX_MODULES := $(filter $(YABOX_TOOLS),$(MULTIBOOT_MODULES))
YABOX_BINS := $(YABOX_MODULES:%=$(YABOX_DIR)/%)
ifeq ($(CPYTHON_ENABLED),false)
CPYTHON_BIN =
endif
ifeq ($(DOOM_ENABLED),false)
DOOM_BIN =
DOOM_WAD =
endif

BIOS_BUILD_DIR = ../bin/bootloader/bios
UEFI_BUILD_DIR = ../bin/bootloader/uefi
BIOS_STAGE2_AREA_SECTORS = 256
BIOS_STAGE1_MAX_SECTORS = 60
BIOS_STAGE1_CODE_MAX = 440
BIOS_LAYOUT_LBA = 257
BIOS_BOOTPACK_LBA = 258
BIOS_STAGE1_OBJ = $(BIOS_BUILD_DIR)/stage1.o
BIOS_STAGE1_ELF = $(BIOS_BUILD_DIR)/stage1.elf
BIOS_STAGE1_BIN = $(BIOS_BUILD_DIR)/stage1.bin
BIOS_STAGE2_ELF = $(BIOS_BUILD_DIR)/stage2.elf
BIOS_STAGE2_BIN = $(BIOS_BUILD_DIR)/stage2.bin
BIOS_BOOTPACK = $(BIOS_BUILD_DIR)/bootpack.tar
BIOS_LAYOUT_BIN = $(BIOS_BUILD_DIR)/layout.bin
BIOS_BOOT_IMAGE = $(BIOS_BUILD_DIR)/otsos-bios.img
BIOS_PAYLOAD_DIR = $(BIOS_BUILD_DIR)/payload
UEFI_BOOTX64 = $(UEFI_BUILD_DIR)/BOOTX64.EFI
UEFI_ESP_IMAGE = $(UEFI_BUILD_DIR)/otsos-uefi-esp.img
UEFI_PAYLOAD_DIR = $(UEFI_BUILD_DIR)/payload
UEFI_TRAMPOLINE_OBJ = $(UEFI_BUILD_DIR)/trampoline.obj
BIOS_OBJCOPY = llvm-objcopy
BIOS_CFLAGS = --target=i386-elf -m32 -ffreestanding -fno-pic \
	-fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables \
	-nostdinc -O2 -g -I.
UEFI_CFLAGS = --target=x86_64-windows -ffreestanding -fno-pic \
	-fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables \
	-mno-red-zone -nostdinc -O2 -g -I.
BIOS_STAGE2_OBJS = \
	$(BIOS_BUILD_DIR)/entry.o \
	$(BIOS_BUILD_DIR)/main.o \
	$(BIOS_BUILD_DIR)/disk.o \
	$(BIOS_BUILD_DIR)/console.o \
	$(BIOS_BUILD_DIR)/lib_string.o \
	$(BIOS_BUILD_DIR)/lib_bootpack.o \
	$(BIOS_BUILD_DIR)/lib_elf64.o \
	$(BIOS_BUILD_DIR)/lib_multiboot2.o \
	$(BIOS_BUILD_DIR)/lib_nsfsread.o \
	$(BIOS_BUILD_DIR)/lib_gptread.o
UEFI_LIB_OBJS = \
	$(UEFI_BUILD_DIR)/lib_string.obj \
	$(UEFI_BUILD_DIR)/lib_bootpack.obj \
	$(UEFI_BUILD_DIR)/lib_elf64.obj \
	$(UEFI_BUILD_DIR)/lib_multiboot2.obj \
	$(UEFI_BUILD_DIR)/lib_nsfsread.obj \
	$(UEFI_BUILD_DIR)/lib_gptread.obj

ifeq ($(LIBC_ENABLED),true)
ISO_MUSL_TEST_DEP = $(MUSL_TEST_BIN)
ISO_LUA_DEP = $(LUA_BIN)
ISO_LDSO_DEP = $(LDSO_BIN)
LIBC_DEPS = $(MUSL_LIBC) $(MUSL_CRT1)
else
ISO_MUSL_TEST_DEP =
ISO_LUA_DEP =
ISO_LDSO_DEP =
LIBC_DEPS =
endif
ifeq ($(CPYTHON_ENABLED),true)
ISO_CPYTHON_DEP = $(CPYTHON_BIN) $(CPYTHON_STDLIB_ZIP)
else
ISO_CPYTHON_DEP =
endif
ifeq ($(DRLD_ENABLED),true)
ISO_DRLD_DEP = $(DLD_BIN)
else
ISO_DRLD_DEP =
endif
ifeq ($(NATIVE_SO_ENABLED),true)
ISO_NATIVE_SO_DEP = $(NATIVE_SO)
else
ISO_NATIVE_SO_DEP =
endif
ifeq ($(DOOM_ENABLED),true)
ISO_DOOM_DEP = $(DOOM_BIN) $(DOOM_WAD)
else
ISO_DOOM_DEP =
endif

# object files
BOOT_O = ../bin/boot.o
KERNEL_O = ../bin/kernel.o
KERNEL_GUI_O = ../bin/kernel_gui.o
KERNEL_GUI_SCANF_O = ../bin/kernel_gui_scanf.o
STRING_O = ../bin/string.o
ITOA_O = ../bin/itoa.o
HARDWARE_O = ../bin/hardware.o
UART_O = ../bin/uart.o
STDIO_O = ../bin/stdio.o
KLOG_O = ../bin/klog.o
BOOTMEM_O = ../bin/bootmem.o
IDT_ASM_O = ../bin/idt_asm.o
IDT_C_O = ../bin/idt_c.o
PIC_O = ../bin/pic_c.o
IRQ_O = ../bin/irq_c.o
CONTROLLER_O = ../bin/interrupts_controller.o
HANDLERS_O = ../bin/handlers_c.o
EXCEPTION_O = ../bin/exception.o
PANIC_O = ../bin/panic.o
CONSOLE_O = ../bin/console_console.o
DISK_O = ../bin/disk.o
BIO_O = ../bin/bio.o
BLOCKDEV_O = ../bin/blockdev.o
GPT_O = ../bin/gpt.o
FAT32_O = ../bin/fat32.o
RAMDISK_O = ../bin/ramdisk.o
NSFS_VOLUME_O = ../bin/nsfs_volume.o
NSFS_TREE_O = ../bin/nsfs_tree.o
NSFS_TRANSACTION_O = ../bin/nsfs_transaction.o
NSFS_OBJECTS_O = ../bin/nsfs_objects.o
NSFS_VFS_O = ../bin/nsfs_vfs.o
HIVEFS_O = ../bin/hivefs.o
PTY_O = ../bin/console_pty.o
I8042_O = ../bin/i8042.o
INPUT_CORE_O = ../bin/input_core.o
PS2_O = ../bin/ps2.o
KEYBOARD_O = ../bin/keyboard.o
KEYMAP_O = ../bin/keymap.o
MOUSE_PS2_O = ../bin/mouse_ps2.o
FONT_O = ../bin/font.o
DRM_CORE_O = ../bin/drm_core.o
DRM_GEM_O = ../bin/drm_gem.o
DRM_OBJ_O = ../bin/drm_obj.o
DRM_AUTH_O = ../bin/drm_auth.o
DRM_INIT_O = ../bin/drm_init.o
DRM_MODES_O = ../bin/drm_modes.o
DRM_EDID_O = ../bin/drm_edid.o
DRM_FBDEV_O = ../bin/drm_fbdev.o
DRM_KMS_FB_O = ../bin/drm_kms_fb.o
DRM_KMS_PLANE_O = ../bin/drm_kms_plane.o
DRM_KMS_CRTC_O = ../bin/drm_kms_crtc.o
DRM_KMS_CONN_O = ../bin/drm_kms_conn.o
DRM_KMS_ATOMIC_O = ../bin/drm_kms_atomic.o
DRM_RAPI_O = ../bin/drm_rapi.o
RAPI_SURFACE_O = ../bin/rapi_surface.o
RAPI_DRAW_O = ../bin/rapi_draw.o
RAPI_TEXT_O = ../bin/rapi_text.o
RAPI_LAYOUT_O = ../bin/rapi_layout.o
RAPI_WIDGETS_O = ../bin/rapi_widgets.o
RAPI_DISPLAY_O = ../bin/rapi_display.o
RAPI_OBJ = $(RAPI_SURFACE_O) $(RAPI_DRAW_O) $(RAPI_TEXT_O) \
	$(RAPI_LAYOUT_O) $(RAPI_WIDGETS_O) $(RAPI_DISPLAY_O)
RAPI_HEADERS = kernel/drivers/video/drm/rapi/rapi.h \
	kernel/drivers/video/drm/rapi/internal.h
EVR_O = ../bin/evr.o
TIMER_O = ../bin/timer.o
EVENTTIMER_O = ../bin/eventtimer.o
PIT_O = ../bin/pit.o
APIC_TIMER_O = ../bin/apic_timer.o
LAPIC_O = ../bin/lapic.o
IOAPIC_O = ../bin/ioapic.o
STDLIB_O = ../bin/stdlib.o
KMEM_O = ../bin/kmem.o
UMA_O = ../bin/uma.o
DMA_O = ../bin/dma.o
DMA_TAG_O = ../bin/dma_tag.o
DMA_MEM_O = ../bin/dma_mem.o
DMA_MAP_O = ../bin/dma_map.o
DMA_BOUNCE_O = ../bin/dma_bounce.o
DMA_SYNC_O = ../bin/dma_sync.o
PMAP_O = ../bin/pmap.o
TLB_O = ../bin/tlb.o
VM_PHYS_O = ../bin/vm_phys.o
VM_PAGE_O = ../bin/vm_page.o
VM_MAP_O = ../bin/vm_map.o
VM_OBJECT_O = ../bin/vm_object.o
VM_PAGER_O = ../bin/vm_pager.o
WRITE_O = ../bin/write.o
READ_O = ../bin/read.o
OPEN_O = ../bin/open.o
CLOSE_O = ../bin/close.o
LSEEK_O = ../bin/lseek.o
WAIT_O = ../bin/wait.o
MMAP_O = ../bin/mmap.o
SHM_O = ../bin/shm.o
API_NET_O = ../bin/api_net.o
API_REG_O = ../bin/api_reg.o
API_TRACE_O = ../bin/api_trace.o
IPC_O = ../bin/ipc.o
API_IPC_O = ../bin/api_ipc_core.o

PIPE_O = ../bin/pipe.o
DATA_DIR_O = ../bin/data_dir.o
CLONE_O = ../bin/clone.o
SYSCALL_O = ../bin/syscall.o
KOFO_O = ../bin/kofo.o
KOFO_KSYMTAB_C = ../bin/kofo_ksymtab.c
KOFO_KSYMTAB_O = ../bin/kofo_ksymtab.o
ENTITY_O = ../bin/entity.o
ENTITY_HANDLE_O = ../bin/entity_handle.o
ENTITY_NS_O = ../bin/entity_ns.o
API_ENTITY_O = ../bin/api_entity.o
API_ENTITY_IO_O = ../bin/api_entity_io.o
IO_CORE_O = ../bin/io_core.o
IO_STREAM_O = ../bin/io_stream.o
IO_PIPE_O = ../bin/io_pipe.o
IO_PROVIDERS_O = ../bin/io_providers.o
IO_UIO_O = ../bin/io_uio.o
IO_USER_O = ../bin/io_user.o
IO_STANDARD_O = ../bin/io_standard.o
IO_REQUEST_O = ../bin/io_request.o
IO_OBJ = $(IO_CORE_O) $(IO_STREAM_O) $(IO_PIPE_O) $(IO_PROVIDERS_O) \
    $(IO_UIO_O) $(IO_USER_O) $(IO_STANDARD_O) $(IO_REQUEST_O)
CON_PROVIDER_O = ../bin/con_provider.o
CON_TERMIOS_O = ../bin/con_termios.o
POSIX_IO_ENTITY_O = ../bin/posix_io_entity.o
CTL_OBJ = ../bin/ctl_catalog.o ../bin/ctl_value.o ../bin/api_sysctl.o
UNAME_O = ../bin/uname.o
MEMINFO_O = ../bin/meminfo.o
CPUINFO_O = ../bin/cpuinfo.o
GDT_O = ../bin/gdt.o
GDT_ASM_O = ../bin/gdt_asm.o
PROCESS_O = ../bin/process.o
TASKQUEUE_O = ../bin/taskqueue.o
COPY_O = ../bin/proc_copy.o
SPAWN_O = ../bin/spawn.o
SESSION_O = ../bin/session.o
THREAD_O = ../bin/thread.o
APC_O = ../bin/apc.o
CHDIR_O = ../bin/chdir.o
GETCWD_O = ../bin/getcwd.o
LISTDIR_O = ../bin/listdir.o
FS_META_O = ../bin/fs_meta.o
MOUNT_O = ../bin/mount.o
PROCLIST_O = ../bin/proclist.o
ELF_O = ../bin/elf.o
USERSPACE_O = ../bin/userspace.o
USERSPACE_ASM_O = ../bin/userspace_asm.o
SYSCALL_ASM_O = ../bin/syscall_asm.o
USERADDR_O = ../bin/useraddr.o
SCHEDULER_O = ../bin/scheduler.o
CPU_ACCOUNT_O = ../bin/cpu_account.o
TRACE_O = ../bin/trace.o
TRACE_PMU_O = ../bin/trace_pmu.o
PMU_O = ../bin/pmu.o
ACPI_O = ../bin/acpi.o
ACPI_TABLES_O = ../bin/acpi_tables.o
ACPI_PRT_O = ../bin/acpi_prt.o
FW_HANDOFF_O = ../bin/fw_handoff.o
FW_SMBIOS_O = ../bin/fw_smbios.o
FW_RSDP_O = ../bin/fw_rsdp.o
FW_CORE_O = ../bin/fw_core.o
FW_API_O = ../bin/fw_api.o
FW_UEFI_O = ../bin/fw_uefi.o
FW_BIOS_O = ../bin/fw_bios.o
FW_BIOS_LEGACY_O = ../bin/fw_bios_legacy.o
AML_O = ../bin/aml.o
AML_BUS_O = ../bin/aml_bus.o
AML_OBJECT_O = ../bin/aml_object.o
AML_NAMESPACE_O = ../bin/aml_namespace.o
AML_PARSE_O = ../bin/aml_parse.o
AML_REGION_O = ../bin/aml_region.o
AML_EXEC_O = ../bin/aml_exec.o
AML_OP_O = ../bin/aml_op.o
AML_NAMED_O = ../bin/aml_named.o
AML_RESOURCE_O = ../bin/aml_resource.o
SMP_O = ../bin/smp.o
SMP_ASM_O = ../bin/smp_asm.o
PCPU_O = ../bin/pcpu.o
SYNC_O = ../bin/sync.o
SYNC_CRITICAL_O = ../bin/sync_critical.o
SYNC_SPINLOCK_O = ../bin/sync_spinlock.o
SYNC_MUTEX_O = ../bin/sync_mutex.o
SYNC_RWLOCK_O = ../bin/sync_rwlock.o
SYNC_WITNESS_O = ../bin/sync_witness.o
POWER_O = ../bin/power.o
POWER_CTRL_O = ../bin/power_controller.o
POWER_PBUTTON_O = ../bin/power_pbutton.o
NEWBUS_DEVICE_O = ../bin/newbus_device.o
NEWBUS_MODULE_O = ../bin/newbus_module.o
NEWBUS_ROOT_O = ../bin/newbus_root.o
NEWBUS_NEXUS_O = ../bin/newbus_nexus.o
NEWBUS_PLATFORM_O = ../bin/newbus_platform.o
NEWBUS_CONFIG_O = ../bin/newbus_config.o
NEWBUS_RESOURCE_O = ../bin/newbus_resource.o
NEWBUS_INTR_O = ../bin/newbus_intr.o
NEWBUS_POLL_O = ../bin/newbus_poll.o
NEWBUS_DEBUG_O = ../bin/newbus_debug.o
NEWBUS_INTERFACE_O = ../bin/newbus_interface.o
PCI_CORE_O = ../bin/pci_core.o
PCI_SCAN_O = ../bin/pci_scan.o
PCI_CONFIG_O = ../bin/pci_config.o
PCI_DEVICE_O = ../bin/pci_device.o
PCI_MSI_O = ../bin/pci_msi.o
PCI_BAR_O = ../bin/pci_bar.o
WATCHDOG_O = ../bin/watchdog.o
WATCHDOG_I6300ESB_O = ../bin/watchdog_i6300esb.o
WATCHDOG_ICH_TCO_O = ../bin/watchdog_ich_tco.o
KUSR_O = ../bin/kusr.o
KUSR_AUTH_O = ../bin/kusr_auth.o
CM_O = ../bin/cm.o
DRM_API_O = ../bin/drm_api.o
RESTRICT_O = ../bin/restrict.o
CRYPTO_UTIL_O = ../bin/crypto_util.o
CRYPTO_SHA256_O = ../bin/crypto_sha256.o
CRYPTO_HMAC_O = ../bin/crypto_hmac.o
CRYPTO_PBKDF2_O = ../bin/crypto_pbkdf2.o
CRYPTO_RNG_O = ../bin/crypto_rng.o
CRYPTO_CHACHA20_O = ../bin/crypto_chacha20.o

VIRTIO_HW_O = ../bin/virtio_hw.o
VIRTIO_QUEUE_O = ../bin/virtio_queue.o
VIRTIO_PCI_O = ../bin/virtio_pci.o
VIRTIO_GPU_CMDS_O = ../bin/virtio_gpu_cmds.o
VIRTIO_GPU_O = ../bin/virtio_gpu.o
VIRTIO_NET_O = ../bin/virtio_net.o
VIRTIO_TABLET_SRC = kernel/drivers/input/virtio-tablet
VIRTIO_TABLET_OBJ = ../bin/virtio_tablet_device.o \
	../bin/virtio_tablet_transport.o ../bin/virtio_tablet_config.o \
	../bin/virtio_tablet_queue.o ../bin/virtio_tablet_events.o

NETDEV_O = ../bin/netdev.o
NET_O = ../bin/net.o
UNIX_SOCK_O = ../bin/unix_sock.o
NET_ETHERNET_O = ../bin/net_ethernet.o
NET_ARP_O = ../bin/net_arp.o
NET_IPV4_O = ../bin/net_ipv4.o
NET_ICMP_O = ../bin/net_icmp.o
NET_UDP_O = ../bin/net_udp.o
NET_TCP_O = ../bin/net_tcp.o
NET_TCP_ENDPOINT_O = ../bin/net_tcp_endpoint.o
NET_ENDPOINT_O = ../bin/net_endpoint.o
NET_ENDPOINT_HASH_O = ../bin/net_endpoint_hash.o
NET_REASSEMBLY_O = ../bin/net_reassembly.o
NET_LOOPBACK_O = ../bin/net_loopback.o

EVENT_O = ../bin/event.o
EVENT_READ_O = ../bin/event_read.o
EVENT_WRITE_O = ../bin/event_write.o
EVENT_TIMER_O = ../bin/event_timer.o
EVENT_PROC_O = ../bin/event_proc.o
EVENT_SIGNAL_O = ../bin/event_signal.o
EVENT_USER_O = ../bin/event_user.o
EVENT_KBD_O = ../bin/event_kbd.o
EVENT_IPC_O = ../bin/event_ipc.o
EVENT_INPUT_O = ../bin/event_input.o
EVENT_ENTITY_O = ../bin/event_entity.o
EVENT_POWER_O = ../bin/event_power.o
EVENT_DRM_O = ../bin/event_drm.o
EVENT_POLL_O = ../bin/event_poll.o
EVENT_POLL_FILTER_O = ../bin/event_poll_filter.o
EVENT_IO_O = ../bin/event_io.o
POSIX_EPOLL_O = ../bin/posix_epoll.o
POSIX_DESCRIPTOR_O = ../bin/posix_descriptor.o
POSIX_READINESS_O = ../bin/posix_readiness.o

VFS_O = ../bin/vfs.o
VFS_BACK_O = ../bin/vfs_back.o
DEVFS_O = ../bin/devfs.o
PROCFS_O = ../bin/procfs.o
SYSFS_OBJ = ../bin/sysfs_catalog.o ../bin/sysfs_devices.o \
    ../bin/sysfs_cpu.o ../bin/sysfs_network.o ../bin/sysfs_block.o \
    ../bin/sysfs_graphics.o ../bin/sysfs_firmware.o ../bin/sysfs_usb.o \
    ../bin/sysfs_memory.o
LINK_O = ../bin/link.o
POSIX_O = ../bin/posix.o
POSIX_IO_O = ../bin/posix_io.o
POSIX_PROC_O = ../bin/posix_proc.o
POSIX_FS_O = ../bin/posix_fs.o
POSIX_SOCKET_O = ../bin/posix_socket.o
POSIX_MEM_O = ../bin/posix_mem.o
POSIX_SOCKET_O = ../bin/posix_socket.o
POSIX_SIGNAL_O = ../bin/posix_signal.o
SIGNAL_O = ../bin/signal.o
PROC_PID_O = ../bin/proc_pid.o
PROC_PERM_O = ../bin/proc_perm.o
THREAD_API_O = ../bin/thread_api.o
FUTEX_O = ../bin/futex.o
FUTEX_IO_O = ../bin/futex_io.o
SYS_O = ../bin/sys.o
API_TIME_O = ../bin/api_time.o
POWER_STATE_O = ../bin/power_state.o
INPUT_O = ../bin/input.o
USB_CORE_O = ../bin/usb_core.o
XHCI_O = ../bin/xhci.o
EHCI_O = ../bin/ehci.o
OHCI_O = ../bin/ohci.o
HID_CORE_O = ../bin/hid_core.o
USB_MOUSE_O = ../bin/usb_mouse.o
USB_KEYBOARD_O = ../bin/usb_keyboard.o
USB_RNDIS_O = ../bin/usb_rndis.o
USBNET_O = ../bin/usbnet.o
CDC_ETHER_O = ../bin/cdc_ether.o
CDC_NCM_O = ../bin/cdc_ncm.o

TIME_O = ../bin/time.o
CLOCKSOURCE_O = ../bin/clocksource.o
ET_CLOCKSOURCE_O = ../bin/et_clocksource.o
ACPI_PM_O = ../bin/acpi_pm.o
CMOS_RTC_O = ../bin/cmos_rtc.o

OBJ_NO_KSYMTAB = $(BOOT_O) $(KERNEL_O) $(STRING_O) $(ITOA_O) $(HARDWARE_O) $(UART_O) $(STDIO_O) $(BOOTMEM_O) $(IDT_ASM_O) $(IDT_C_O) $(PIC_O) $(IRQ_O) $(CONTROLLER_O) \
      $(KERNEL_GUI_O) $(KERNEL_GUI_SCANF_O) $(RAPI_OBJ) $(EVR_O) $(KLOG_O) \
      $(HANDLERS_O) $(EXCEPTION_O) $(PANIC_O) $(KMEM_O) $(UMA_O) $(DMA_O) $(DMA_TAG_O) $(DMA_MEM_O) $(DMA_MAP_O) $(DMA_BOUNCE_O) $(DMA_SYNC_O) $(PMAP_O) $(VM_PHYS_O) $(VM_PAGE_O) $(VM_MAP_O) $(VM_OBJECT_O)     $(VM_PAGER_O) $(DISK_OBJ) $(NVME_OBJ) $(DISK_O) $(BIO_O) $(BLOCKDEV_O) $(GPT_O) $(FAT32_O) $(RAMDISK_O) $(CONSOLE_O)  $(PTY_O) $(I8042_O) $(INPUT_CORE_O) $(PS2_O) $(KEYBOARD_O) $(KEYMAP_O) $(MOUSE_PS2_O) $(FONT_O)  $(DRM_CORE_O) $(DRM_GEM_O) $(DRM_OBJ_O) $(DRM_AUTH_O) $(DRM_INIT_O) $(DRM_MODES_O) $(DRM_EDID_O) $(DRM_FBDEV_O) $(DRM_KMS_FB_O) $(DRM_KMS_PLANE_O) $(DRM_KMS_CRTC_O) $(DRM_KMS_CONN_O) $(DRM_KMS_ATOMIC_O)        $(DRM_RAPI_O) $(TIMER_O) $(EVENTTIMER_O) $(PIT_O) $(APIC_TIMER_O) $(LAPIC_O) $(IOAPIC_O) $(STDLIB_O) $(WRITE_O) $(READ_O) $(OPEN_O) $(CLOSE_O) $(LSEEK_O) $(WAIT_O) $(MMAP_O) $(SHM_O) $(API_NET_O) $(API_REG_O) $(API_TRACE_O) $(IPC_O) $(API_IPC_O) $(PIPE_O) $(DATA_DIR_O) $(CLONE_O) $(SYSCALL_O) \
      $(KOFO_O) $(ENTITY_O) $(ENTITY_HANDLE_O) $(ENTITY_NS_O) $(API_ENTITY_O) $(API_ENTITY_IO_O) $(IO_OBJ) \
      $(CON_PROVIDER_O) $(CON_TERMIOS_O) $(POSIX_IO_ENTITY_O) \
      $(GDT_O) $(GDT_ASM_O) $(PROCESS_O) $(TASKQUEUE_O) $(COPY_O) $(SPAWN_O) $(SESSION_O) $(THREAD_O) $(APC_O) $(CHDIR_O) $(GETCWD_O) $(LISTDIR_O) $(FS_META_O) $(MOUNT_O) $(PROCLIST_O) $(ELF_O) $(USERSPACE_O) $(USERSPACE_ASM_O) $(SYSCALL_ASM_O) $(USERADDR_O) $(SCHEDULER_O) \
      $(CPU_ACCOUNT_O) \
      $(TRACE_O) $(TRACE_PMU_O) $(PMU_O) \
      $(UNAME_O) $(MEMINFO_O) $(CPUINFO_O) $(CTL_OBJ) \
      $(ACPI_O) $(ACPI_TABLES_O) $(ACPI_PRT_O) \
      $(FW_HANDOFF_O) $(FW_SMBIOS_O) $(FW_RSDP_O) $(FW_CORE_O) $(FW_API_O) \
      $(FW_UEFI_O) $(FW_BIOS_O) $(FW_BIOS_LEGACY_O) \
      $(AML_O) $(AML_BUS_O) $(AML_OBJECT_O) $(AML_NAMESPACE_O) $(AML_PARSE_O) $(AML_REGION_O) $(AML_EXEC_O) $(AML_OP_O) $(AML_NAMED_O) $(AML_RESOURCE_O) \
      $(SMP_O) $(SMP_ASM_O) $(PCPU_O) \
      $(SYNC_O) $(SYNC_CRITICAL_O) $(SYNC_SPINLOCK_O) $(SYNC_MUTEX_O) $(SYNC_RWLOCK_O) $(SYNC_WITNESS_O) \
      $(POWER_O) $(POWER_CTRL_O) $(POWER_PBUTTON_O) \
      $(NEWBUS_DEVICE_O) $(NEWBUS_MODULE_O) $(NEWBUS_ROOT_O) $(NEWBUS_NEXUS_O) $(NEWBUS_PLATFORM_O) $(NEWBUS_CONFIG_O) $(NEWBUS_RESOURCE_O) $(NEWBUS_INTR_O) $(NEWBUS_POLL_O) $(NEWBUS_DEBUG_O) $(NEWBUS_INTERFACE_O) \
      $(PCI_CORE_O) $(PCI_SCAN_O) $(PCI_CONFIG_O) $(PCI_DEVICE_O) $(PCI_MSI_O) $(PCI_BAR_O) \
      $(WATCHDOG_O) $(WATCHDOG_I6300ESB_O) $(WATCHDOG_ICH_TCO_O) \
      $(AUDIO_OBJ) \
      $(KSHELL_OBJ) \
      $(KUSR_O) $(KUSR_AUTH_O) $(CM_O) $(DRM_API_O) $(RESTRICT_O) \
      $(CRYPTO_UTIL_O) $(CRYPTO_SHA256_O) $(CRYPTO_HMAC_O) $(CRYPTO_PBKDF2_O) $(CRYPTO_RNG_O) $(CRYPTO_CHACHA20_O) \
       $(VIRTIO_HW_O) $(VIRTIO_QUEUE_O) $(VIRTIO_PCI_O) $(VIRTIO_GPU_CMDS_O) $(VIRTIO_GPU_O) $(VIRTIO_NET_O) $(VIRTIO_TABLET_OBJ) \
      $(NETDEV_O) $(NET_O) $(NET_ETHERNET_O) $(NET_ARP_O) $(NET_IPV4_O) $(NET_ICMP_O) $(NET_UDP_O) $(NET_TCP_O) $(NET_TCP_ENDPOINT_O) $(NET_ENDPOINT_O) $(NET_ENDPOINT_HASH_O) $(NET_REASSEMBLY_O) $(NET_LOOPBACK_O) $(UNIX_SOCK_O) \
      $(EVENT_O) $(EVENT_READ_O) $(EVENT_WRITE_O) $(EVENT_TIMER_O) \
      $(EVENT_PROC_O) $(EVENT_SIGNAL_O) $(EVENT_USER_O) \
      $(EVENT_KBD_O) $(EVENT_IPC_O) $(EVENT_INPUT_O) \
      $(EVENT_ENTITY_O) $(EVENT_POWER_O) $(EVENT_DRM_O) \
      $(EVENT_POLL_O) $(EVENT_POLL_FILTER_O) $(EVENT_IO_O) $(POSIX_EPOLL_O) \
      $(POSIX_DESCRIPTOR_O) $(POSIX_READINESS_O) \
      $(VFS_O) $(VFS_BACK_O) $(DEVFS_O) $(PROCFS_O) $(SYSFS_OBJ) \
      $(NSFS_VOLUME_O) $(NSFS_TREE_O) $(NSFS_TRANSACTION_O) \
      $(NSFS_OBJECTS_O) $(NSFS_VFS_O) $(HIVEFS_O) $(LINK_O) \
      $(POSIX_O) $(POSIX_IO_O) $(POSIX_PROC_O) $(POSIX_FS_O) \
      $(POSIX_MEM_O) $(POSIX_SOCKET_O) $(POSIX_SIGNAL_O) $(SIGNAL_O) \
      $(PROC_PID_O) $(PROC_PERM_O) $(THREAD_API_O) $(FUTEX_O) $(FUTEX_IO_O) $(SYS_O) \
      $(API_TIME_O) $(POWER_STATE_O)   \
      $(INPUT_O) \
       $(USB_CORE_O) $(XHCI_O) $(EHCI_O) $(OHCI_O) $(HID_CORE_O) \
       $(USB_MOUSE_O) $(USB_KEYBOARD_O) $(USBNET_O) $(USB_RNDIS_O) \
       $(CDC_ETHER_O) $(CDC_NCM_O) \
      $(TIME_O) $(CLOCKSOURCE_O) $(ET_CLOCKSOURCE_O) $(ACPI_PM_O) $(CMOS_RTC_O)

OBJ_NO_KSYMTAB += $(TLB_O)
OBJ = $(OBJ_NO_KSYMTAB) $(KOFO_KSYMTAB_O)

CORE_ABI_HEADERS = kernel/process.h kernel/thread.h kernel/entity/entity.h \
    kernel/api/io_abi.h kernel/mm/vm/pmap.h kernel/mm/vm/tlb.h \
    kernel/mm/vm/vm_map.h kernel/interrupts/irq.h
$(filter-out $(BOOT_O) $(IDT_ASM_O) $(GDT_ASM_O) $(USERSPACE_ASM_O) \
    $(SYSCALL_ASM_O) $(SMP_ASM_O) $(ELF_O),$(OBJ_NO_KSYMTAB)): \
    $(CORE_ABI_HEADERS)

.PHONY: all ask_version check_build_tools check_run_tools check_bios_run_tools kvm

all: check_build_tools ask_version $(ISO_IMAGE)

.PHONY: cmseed
cmseed: $(CMSEED_BIN)

check_build_tools:
	@set -e; \
	for tool in "$(CC)" "$(LD)" "$(NM)" "$(AS)" "$(ZIG)" "$(PYTHON)" \
		"$(BIOS_OBJCOPY)" "$(XORRISO)" llvm-size perl tar stat \
		truncate dd mformat mmd mcopy zip; do \
		if ! command -v "$$tool" >/dev/null 2>&1; then \
			echo "  MISSING $$tool"; \
			echo "  install missing tools to build"; \
			exit 1; \
		fi; \
	done

check_run_tools: check_build_tools
	@set -e; \
	for tool in "$(QEMU)" "$(OVMF)"; do \
		case "$$tool" in \
			/*) \
				if [ ! -e "$$tool" ]; then \
					echo "  MISSING $$tool"; \
					echo "  install OVMF to run"; \
					exit 1; \
				fi ;; \
			*) \
				if ! command -v "$$tool" >/dev/null 2>&1; then \
					echo "  MISSING $$tool"; \
					echo "  install missing tools to run"; \
					exit 1; \
				fi ;; \
		esac; \
	done

check_bios_run_tools: check_build_tools
	@set -e; \
	if ! command -v "$(QEMU)" >/dev/null 2>&1; then \
		echo "  MISSING $(QEMU)"; \
		echo "  install qemu to run"; \
		exit 1; \
	fi

ask_version:
	@set -e; \
	if [ -t 0 ]; then \
		printf "do you want to update kernel version? [y/N] "; \
		read ans; \
		case "$$ans" in \
			y|Y|yes|YES) \
				cur_ver=$$(sh ../tools/toml_get.sh config.toml os release "0.0.0"); \
				if [ -z "$$cur_ver" ]; then \
					echo "  VERSION failed to parse kernel version"; \
					exit 1; \
				fi; \
				IFS=.; set -- $$cur_ver; \
				major=$$1; minor=$$2; patch=$$3; \
				patch=$$((patch + 1)); \
				if [ $$patch -ge 10 ]; then \
					patch=0; \
					minor=$$((minor + 1)); \
				fi; \
				if [ $$minor -ge 10 ]; then \
					minor=0; \
					major=$$((major + 1)); \
				fi; \
				next_ver="$$major.$$minor.$$patch"; \
				sed -i 's/^release = "[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*"/release = "'"$$next_ver"'"/' config.toml; \
				sed -i 's/string Release = "[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*"/string Release = "'"$$next_ver"'"/' ../config/hives/SYSTEM.hive; \
				echo "  VERSION $$cur_ver -> $$next_ver";; \
			*) \
				echo "  VERSION unchanged";; \
		esac; \
	else \
		echo "  VERSION prompt skipped (non-interactive shell)"; \
	fi

INIT_BIN = ../init/init

.PHONY: $(INIT_BIN)
$(INIT_BIN):
	@echo "  MAKE    init"
	@$(MAKE) -C ../init

.PHONY: $(YES_BIN)
$(YES_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/yes"
	@$(MAKE) -C $(PROGS_DIR) yes LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(FETCH_BIN)
$(FETCH_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/fetch"
	@$(MAKE) -C $(PROGS_DIR) fetch LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SHELL_BIN)
$(SHELL_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/sh"
	@$(MAKE) -C $(PROGS_DIR) sh/sh LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(OVEN_BIN)
$(OVEN_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/oven"
	@$(MAKE) -C $(PROGS_DIR) oven LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(REGEDIT_BIN)
$(REGEDIT_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/regedit"
	@$(MAKE) -C $(PROGS_DIR) regedit/regedit LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(INSTALL_BIN)
$(INSTALL_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/install"
	@$(MAKE) -C $(PROGS_DIR) install/install LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(CURSORD_BIN)
.PHONY: packages-programs
$(DPKG_DEB_BIN) $(APT_CACHE_BIN) $(APT_BIN): packages-programs

packages-programs: $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/packages"
	@$(MAKE) -C $(PROGS_DIR)/packages

.PHONY: $(DCERTS_BIN)
$(DCERTS_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/dcerts"
	@$(MAKE) -C $(PROGS_DIR) dcerts LIBC_ENABLED=$(LIBC_ENABLED)

$(CURSORD_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/demons/cursord"
	@$(MAKE) -C $(PROGS_DIR) demons/cursord LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SRAPI_DEMO_BIN)
$(SRAPI_DEMO_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/srapi_demo"
	@$(MAKE) -C $(PROGS_DIR) srapi_demo LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: games
games: $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    games"
	@$(MAKE) -C $(PROGS_DIR) games LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SWM_BIN)
$(SWM_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/swm"
	@$(MAKE) -C $(PROGS_DIR) GUI/swm/swm LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(DE_BIN)
$(DE_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/de"
	@$(MAKE) -C $(PROGS_DIR) GUI/swm/de LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(TERM_BIN)
$(TERM_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/term"
	@$(MAKE) -C $(PROGS_DIR) GUI/term LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(BROWSER_BIN)
$(BROWSER_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/browser"
	@$(MAKE) -C $(PROGS_DIR) GUI/browser/browser LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(FM_BIN)
$(FM_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/fm"
	@$(MAKE) -C $(PROGS_DIR) GUI/fm/fm LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(LIBFM_SO)
$(LIBFM_SO): $(NATIVE_SO)
	@echo "  MAKE    LibFM"
	@$(MAKE) -C $(PROGS_DIR) $(LIBFM_SO) LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(PV_BIN)
$(PV_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/pv"
	@$(MAKE) -C $(PROGS_DIR) GUI/pv/pv LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(NOTEPAD_BIN)
$(NOTEPAD_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/GUI/notepad"
	@$(MAKE) -C $(PROGS_DIR) GUI/notepad/notepad LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(TCLIENT_BIN)
.PHONY: $(SETTINGS_BIN) $(ABOUT_BIN)
$(SETTINGS_BIN) $(ABOUT_BIN):
	@$(MAKE) -C $(PROGS_DIR) $(patsubst $(PROGS_DIR)/%,%,$@) \
	    LIBC_ENABLED=$(LIBC_ENABLED)

$(TCLIENT_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/tclient"
	@$(MAKE) -C $(PROGS_DIR) tclient/tclient LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SHMTEST_BIN)
$(SHMTEST_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/shmtest"
	@$(MAKE) -C $(PROGS_DIR) shmtest LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(UDP_ECHO_BIN)
$(UDP_ECHO_BIN): $(NATIVE_CRT0) $(NATIVE_LIBC)
	@echo "  MAKE    progs/udp_echo"
	@$(MAKE) -C $(PROGS_DIR) udp_echo LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(TCP_ECHO_BIN)
$(TCP_ECHO_BIN): $(NATIVE_CRT0) $(NATIVE_LIBC)
	@echo "  MAKE    progs/tcp_echo"
	@$(MAKE) -C $(PROGS_DIR) tcp_echo LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SEND_BIN)
$(SEND_BIN): $(NATIVE_CRT0) $(NATIVE_LIBC)
	@echo "  MAKE    progs/send"
	@$(MAKE) -C $(PROGS_DIR) send LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SSHOT_BIN)
$(SSHOT_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/sshot"
	@$(MAKE) -C $(PROGS_DIR) sshot/sshot LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(SSH_BIN)
$(SSH_BIN): $(NATIVE_CRT0) $(NATIVE_LIBC)
	@echo "  MAKE    progs/ssh"
	@$(MAKE) -C $(PROGS_DIR) ssh/ssh LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(DHCPC_BIN)
$(DHCPC_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/dhcpc"
	@$(MAKE) -C $(PROGS_DIR) dhcpc LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(DHCPD_BIN)
$(DHCPD_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/demons/dhcpd"
	@$(MAKE) -C $(PROGS_DIR) demons/dhcpd LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(POWERD_BIN)
$(POWERD_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/demons/powerd"
	@$(MAKE) -C $(PROGS_DIR) demons/powerd LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(YABOX_BINS)
$(YABOX_BINS) &: $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/yabox"
	@$(MAKE) -C $(YABOX_DIR) $(YABOX_MODULES)

.PHONY: $(POSIX_HELLO_BIN)
$(POSIX_HELLO_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/posix_hello"
	@$(MAKE) -C $(PROGS_DIR) posix_hello LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(TOOLCHAIN_AS_BIN)
$(TOOLCHAIN_AS_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/toolchain/as"
	@$(MAKE) -C $(PROGS_DIR) toolchain/as/as LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(TOOLCHAIN_LD_BIN)
$(TOOLCHAIN_LD_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/toolchain/ld"
	@$(MAKE) -C $(PROGS_DIR) toolchain/ld/ld LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(MUSL_TEST_BIN)
$(MUSL_TEST_BIN): $(LIBC_DEPS)
	@echo "  MAKE    progs/musl_test"
	@$(MAKE) -C $(PROGS_DIR) musl_test LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(LUA_BIN)
$(LUA_BIN): $(LIBC_DEPS)
	@echo "  MAKE    ports/lua"
	@$(MAKE) -C $(PORTS_DIR) lua LIBC_ENABLED=$(LIBC_ENABLED)

ifneq ($(CPYTHON_BIN),)
.PHONY: $(CPYTHON_BIN)
$(CPYTHON_BIN): $(LIBC_DEPS)
	@echo "  MAKE    ports/cpython"
	@$(MAKE) -C $(PORTS_DIR) cpython LIBC_ENABLED=$(LIBC_ENABLED) CPYTHON_ENABLED=$(CPYTHON_ENABLED)
endif

ifneq ($(DOOM_BIN),)
.PHONY: $(DOOM_BIN) $(DOOM_WAD)
$(DOOM_BIN) $(DOOM_WAD): $(LIBC_DEPS)
	@echo "  MAKE    ports/doom"
	@$(MAKE) -C $(PORTS_DIR) doom LIBC_ENABLED=$(LIBC_ENABLED) DOOM_ENABLED=$(DOOM_ENABLED)
endif


$(CPYTHON_STDLIB_ZIP): $(CPYTHON_BIN) Makefile
	@echo "  ZIP     python stdlib"
	@mkdir -p $(dir $@)
	@set -e; \
	zip_path=$$(cd "$$(dirname "$@")" && pwd)/$$(basename "$@"); \
	rm -f "$$zip_path"; \
	cd $(CPYTHON_DIR)/Lib; \
	test -f encodings/__init__.py; \
	zip -0 -q -r "$$zip_path" * \
		-x '__pycache__/' '__pycache__/*' '__pycache__/**' \
		-x '*/__pycache__/' '*/__pycache__/*' \
		-x 'test/*' 'test/**' \
		-x 'idlelib/*' 'idlelib/**' \
		-x 'tkinter/*' 'tkinter/**' \
		-x 'turtledemo/*' 'turtledemo/**' \
		-x 'ensurepip/*' 'ensurepip/**' \
		-x 'venv/*' 'venv/**'; \
	extra_dir=$$(dirname "$$zip_path")/python-stdlib-extra; \
	rm -rf "$$extra_dir"; \
	mkdir -p "$$extra_dir/lib-dynload"; \
	cd "$$extra_dir"; \
	zip -0 -q -r "$$zip_path" lib-dynload; \
	cd "$$(dirname "$$zip_path")"; \
	rm -rf "$$extra_dir"

.PHONY: $(DLD_BIN)
$(DLD_BIN):
	@echo "  MAKE    libc/LibExec/dld"
	@$(MAKE) -C ../libc/LibExec/dld

.PHONY: native-runtime
$(NATIVE_LIBC) $(NATIVE_SO) $(NATIVE_CRT0): native-runtime

native-runtime:
	@echo "  MAKE    native libc"
	@$(MAKE) -C $(NATIVE_DIR)

$(MUSL_LIBC):
	@echo "  MAKE    musl libc"
	@$(MAKE) -C $(MUSL_DIR)

$(MUSL_CRT1): $(MUSL_LIBC)
	@true

$(LDSO_BIN): $(MUSL_LDSO)
	@echo "  CP      $@"
	@cp $(MUSL_LDSO) $@

$(CMSEED_BIN): $(HIVE_SOURCES) ../tools/hivec.py
	@echo "  HIVE    $@"
	@$(PYTHON) ../tools/hivec.py -o $@ $(HIVE_SOURCES)

$(UCMSEED_BIN): $(USER_HIVE_SOURCES) ../tools/hivec.py
	@echo "  HIVE    $@"
	@$(PYTHON) ../tools/hivec.py -o $@ $(USER_HIVE_SOURCES)

$(HELLO_DRIVER_KO): kernel/drivers/hello.c kernel/drivers/newbus/newbus.h
	@mkdir -p $(dir $@)
	@echo "  CC      $<"
	@$(CC) $(KOFO_MODULE_CFLAGS) -c $< -o $@

$(HELLO_DRIVER_KOFO): $(HELLO_DRIVER_KO) $(KOFO_PACK)
	@echo "  KOFO    $@"
	@$(PYTHON) $(KOFO_PACK) --name hello-driver --version 0.1 \
	    --driver hello-driver --bus pseudo --class test --pass 110 \
	    --order 100 -o $@ $<

$(ISO_IMAGE): check_build_tools $(BIOS_BOOT_IMAGE) $(UEFI_ESP_IMAGE) $(MAKEISO)
	@echo "  ISO     $(ISO_IMAGE)"
	@$(PYTHON) $(MAKEISO) --output $(ISO_IMAGE) \
		--bios-image $(BIOS_BOOT_IMAGE) \
		--efi-image $(UEFI_ESP_IMAGE) \
		--xorriso $(XORRISO)

$(BIOS_BUILD_DIR):
	@mkdir -p $(BIOS_BUILD_DIR)

$(BIOS_BUILD_DIR)/entry.o: boot/bootloader/bios/entry.S boot/bootloader/bios/bios.h | $(BIOS_BUILD_DIR)
	@echo "  AS      $<"
	@$(CC) $(BIOS_CFLAGS) -x assembler-with-cpp -c $< -o $@

$(BIOS_BUILD_DIR)/%.o: boot/bootloader/bios/%.c boot/bootloader/bios/bios.h | $(BIOS_BUILD_DIR)
	@echo "  CC      $<"
	@$(CC) $(BIOS_CFLAGS) -c $< -o $@

$(BIOS_BUILD_DIR)/lib_%.o: boot/bootloader/lib/%.c | $(BIOS_BUILD_DIR)
	@echo "  CC      $<"
	@$(CC) $(BIOS_CFLAGS) -c $< -o $@

$(BIOS_BUILD_DIR)/main.o: boot/bootloader/lib/nsfsread.h
$(BIOS_BUILD_DIR)/lib_nsfsread.o: boot/bootloader/lib/nsfsread.h

$(BIOS_BUILD_DIR)/main.o $(BIOS_BUILD_DIR)/lib_multiboot2.o \
    $(UEFI_BUILD_DIR)/lib_multiboot2.obj: boot/bootloader/lib/multiboot2.h

$(BIOS_STAGE2_ELF): $(BIOS_STAGE2_OBJS) boot/bootloader/bios/linker.ld
	@echo "  LLD     $@"
	@$(LD) -m elf_i386 -T boot/bootloader/bios/linker.ld \
		$(BIOS_STAGE2_OBJS) -o $@

$(BIOS_STAGE2_BIN): $(BIOS_STAGE2_ELF)
	@echo "  OBJCOPY $@"
	@$(BIOS_OBJCOPY) -O binary $< $@

$(BIOS_STAGE1_BIN): boot/bootloader/bios/stage1.S $(BIOS_STAGE2_BIN) | $(BIOS_BUILD_DIR)
	@set -e; \
	size=$$(stat -c%s $(BIOS_STAGE2_BIN)); \
	sectors=$$(((size + 511) / 512)); \
	if [ $$sectors -gt $(BIOS_STAGE1_MAX_SECTORS) ]; then \
		echo "  BIOS    stage2 too large: $$sectors sectors"; \
		exit 1; \
	fi; \
	echo "  AS      boot/bootloader/bios/stage1.S"; \
	$(CC) $(BIOS_CFLAGS) -DSTAGE2_SECTORS=$$sectors \
		-x assembler-with-cpp -c boot/bootloader/bios/stage1.S \
		-o $(BIOS_STAGE1_OBJ); \
	$(LD) -m elf_i386 -Ttext 0x0 $(BIOS_STAGE1_OBJ) \
		-o $(BIOS_STAGE1_ELF); \
	$(BIOS_OBJCOPY) -O binary $(BIOS_STAGE1_ELF) $@; \
	stage1_size=$$(stat -c%s $@); \
	if [ $$stage1_size -ne 512 ]; then \
		echo "  BIOS    stage1 bad size: $$stage1_size"; \
		exit 1; \
	fi; \
	code_end=$$($(NM) $(BIOS_STAGE1_ELF) | \
	    awk '$$3 == "stage1_end" { print strtonum("0x" $$1) }'); \
	if [ -z "$$code_end" ] || [ $$code_end -gt $(BIOS_STAGE1_CODE_MAX) ]; \
	then \
		echo "  BIOS    stage1 code too large: $$code_end"; \
		exit 1; \
	fi

$(BIOS_BOOTPACK): Makefile config.toml $(CMSEED_BIN) $(UCMSEED_BIN) $(KERNEL_BIN) $(BIOS_STAGE1_BIN) $(BIOS_STAGE2_BIN) $(UEFI_BOOTX64) $(INIT_BIN) $(YES_BIN) $(FETCH_BIN) $(SHELL_BIN) $(YABOX_BINS) $(OVEN_BIN) $(REGEDIT_BIN) $(INSTALL_BIN) $(CURSORD_BIN) $(POWERD_BIN) $(SRAPI_DEMO_BIN) $(SWM_BIN) $(DE_BIN) $(BROWSER_BIN) $(FM_BIN) $(PV_BIN) $(NOTEPAD_BIN) $(NOTEPAD_XML) \
	$(SETTINGS_BIN) $(SETTINGS_XML) $(ABOUT_BIN) $(ABOUT_XML) $(TCLIENT_BIN) $(TCLIENT_XML) $(LIBFM_SO) $(SHMTEST_BIN) $(UDP_ECHO_BIN) $(TCP_ECHO_BIN) $(SEND_BIN) $(SSH_BIN) $(DHCPC_BIN) $(DHCPD_BIN) $(POSIX_HELLO_BIN) $(TOOLCHAIN_AS_BIN) $(TOOLCHAIN_LD_BIN) $(HELLO_DRIVER_KOFO) $(ISO_MUSL_TEST_DEP) $(ISO_LUA_DEP) $(ISO_CPYTHON_DEP) $(ISO_DOOM_DEP) $(ISO_LDSO_DEP) $(ISO_DRLD_DEP) $(ISO_NATIVE_SO_DEP) $(GOOGLE_SANS_TTF) $(PROGRAM_ICONS) | $(BIOS_BUILD_DIR)
	@rm -rf $(BIOS_PAYLOAD_DIR)
	@mkdir -p $(BIOS_PAYLOAD_DIR)
	@cp $(KERNEL_BIN) $(BIOS_PAYLOAD_DIR)/kernel
	@cp $(CMSEED_BIN) $(BIOS_PAYLOAD_DIR)/cmseed
	@cp $(UCMSEED_BIN) $(BIOS_PAYLOAD_DIR)/ucmseed
	@for m in $(MULTIBOOT_MODULES); do \
		src=""; \
		case $$m in \
			kernel) src=$(KERNEL_BIN);; \
			cmseed) src=$(CMSEED_BIN);; \
			ucmseed) src=$(UCMSEED_BIN);; \
			stage1) src=$(BIOS_STAGE1_BIN);; \
			stage2) src=$(BIOS_STAGE2_BIN);; \
			bootx64) src=$(UEFI_BOOTX64);; \
			init) src=$(INIT_BIN);; \
			yes) src=$(YES_BIN);; \
			fetch) src=$(FETCH_BIN);; \
			sh) src=$(SHELL_BIN);; \
			ls|cat|chmod|touch|pwd|whoami|rm|mkdir|rmdir|cp|mv|mmod|unzip|profile|lse|ecat|wavplay|ps|cpus|sysctl|time|mem|color|kusr|drm) src=$(YABOX_DIR)/$$m;; \
			oven) src=$(OVEN_BIN);; \
			regedit) src=$(REGEDIT_BIN);; \
			install) src=$(INSTALL_BIN);; \
			install-ui) src=$(INSTALL_XML);; \
			dpkg-deb) src=$(DPKG_DEB_BIN);; \
			apt-cache) src=$(APT_CACHE_BIN);; \
			apt) src=$(APT_BIN);; \
			dcerts) src=$(DCERTS_BIN);; \
			cursord) src=$(CURSORD_BIN);; \
			srapi_demo) src=$(SRAPI_DEMO_BIN);; \
			game-so) src=$(LIBGAME_SO);; \
			gmng|pingpong|tetris|snake|minesweeper|srace) \
				src=$(GAME_BINS)/$$m;; \
			gmng-ui) src=$(GMNG_DIR)/gmng.xml;; \
			gmng-card) src=$(GMNG_DIR)/card.xml;; \
			gmng-art-*) src=$(GMNG_DIR)/art/$${m#gmng-art-}.svg;; \
			icon-gmng-svg) src=../user/icons/programs/gmng.svg;; \
			swm) src=$(SWM_BIN);; \
			x4sprotd) src=$(X4SPROTD_BIN);; \
			x4sprot-posix) src=$(X4SPROT_POSIX_SO);; \
			de) src=$(DE_BIN);; \
			term) src=$(TERM_BIN);; \
			browser) src=$(BROWSER_BIN);; \
			fm) src=$(FM_BIN);; \
			fm-so) src=$(LIBFM_SO);; \
			pv) src=$(PV_BIN);; \
			notepad) src=$(NOTEPAD_BIN);; \
			notepad-ui) src=$(NOTEPAD_XML);; \
			settings) src=$(SETTINGS_BIN);; \
			settings-ui) src=$(SETTINGS_XML);; \
			keymap-*) src=../user/keymaps/$${m#keymap-}.kmap;; \
			about) src=$(ABOUT_BIN);; \
			about-ui) src=$(ABOUT_XML);; \
			tclient) src=$(TCLIENT_BIN);; \
			tclient-ui) src=$(TCLIENT_XML);; \
			shmtest) src=$(SHMTEST_BIN);; \
			udp_echo) src=$(UDP_ECHO_BIN);; \
			tcp_echo) src=$(TCP_ECHO_BIN);; \
			send) src=$(SEND_BIN);; \
			sshot) src=$(SSHOT_BIN);; \
			ssh) src=$(SSH_BIN);; \
			dhcpc) src=$(DHCPC_BIN);; \
			dhcpd) src=$(DHCPD_BIN);; \
			powerd) src=$(POWERD_BIN);; \
			posix_hello) src=$(POSIX_HELLO_BIN);; \
			as) src=$(TOOLCHAIN_AS_BIN);; \
			ld) src=$(TOOLCHAIN_LD_BIN);; \
			musl_test) src=$(MUSL_TEST_BIN);; \
			lua) src=$(LUA_BIN);; \
			python) src=$(CPYTHON_BIN);; \
			python-stdlib) src=$(CPYTHON_STDLIB_ZIP);; \
			doom) src=$(DOOM_BIN);; \
			doom-wad) src=$(DOOM_WAD);; \
			test-wav) src=$(TEST_WAV);; \
			google-sans) src=$(GOOGLE_SANS_TTF);; \
			noto-sans-mono) src=$(NOTO_SANS_MONO_TTF);; \
			icon-term-svg) src=../user/icons/programs/term.svg;; \
			icon-term-png) src=../user/icons/programs/term.png;; \
			icon-regedit-svg) src=../user/icons/programs/regedit.svg;; \
			icon-regedit-png) src=../user/icons/programs/regedit.png;; \
			icon-browser-svg) src=../user/icons/programs/browser.svg;; \
			icon-browser-png) src=../user/icons/programs/browser.png;; \
			icon-tclient-svg) src=../user/icons/programs/tclient.svg;; \
			icon-fm-svg) src=../user/icons/programs/fm.svg;; \
			icon-pv-svg) src=../user/icons/programs/pv.svg;; \
			icon-notepad-svg) src=../user/icons/programs/notepad.svg;; \
			icon-settings-svg) src=../user/icons/programs/settings.svg;; \
			icon-about-svg) src=../user/icons/programs/about.svg;; \
			icon-install-svg) src=../user/icons/programs/install.svg;; \
			icon-tclient-png) src=../user/icons/programs/tclient.png;; \
			ld-musl) src=$(LDSO_BIN);; \
			drld) src=$(DLD_BIN);; \
			native-so) src=$(NATIVE_SO);; \
			hello-driver) src=$(HELLO_DRIVER_KOFO);; \
		esac; \
		if [ -n "$$src" ] && [ -f "$$src" ]; then \
			cp "$$src" "$(BIOS_PAYLOAD_DIR)/$$m"; \
		fi; \
	done
	@echo "  TAR     $(BIOS_BOOTPACK)"
	@tar -cf $(BIOS_BOOTPACK) -C $(BIOS_PAYLOAD_DIR) .

$(BIOS_BOOTPACK): $(TERM_BIN) $(SSHOT_BIN)
$(BIOS_BOOTPACK): games $(GMNG_DIR)/gmng.xml $(GMNG_DIR)/card.xml $(GMNG_ART)
$(BIOS_BOOTPACK): $(INSTALL_XML)
$(BIOS_BOOTPACK): $(X4SPROTD_BIN) $(X4SPROT_POSIX_SO)

.PHONY: $(X4SPROT_TRANSPORT)
$(X4SPROT_TRANSPORT):
	@$(MAKE) -C $(X4SPROT_DIR) lib/libx4sprottransport.a

.PHONY: $(X4SPROTD_BIN)
$(X4SPROTD_BIN): $(X4SPROT_TRANSPORT) $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/demons/x4sprotd"
	@$(MAKE) -C $(PROGS_DIR) demons/x4sprotd/x4sprotd \
	    LIBC_ENABLED=$(LIBC_ENABLED)

.PHONY: $(X4SPROT_POSIX_SO)
$(X4SPROT_POSIX_SO): $(X4SPROT_TRANSPORT)
	@echo "  MAKE    libc/LibX4Sprot"
	@$(MAKE) -C $(X4SPROT_DIR) lib/libx4sprotposix.so
$(BIOS_BOOTPACK): $(NOTO_SANS_MONO_TTF)
$(BIOS_BOOTPACK): $(DPKG_DEB_BIN)
$(BIOS_BOOTPACK): $(APT_CACHE_BIN)
$(BIOS_BOOTPACK): $(APT_BIN)
$(BIOS_BOOTPACK): $(DCERTS_BIN)
$(BIOS_BOOTPACK): $(KEYMAP_FILES)

$(BIOS_LAYOUT_BIN): $(BIOS_BOOTPACK) | $(BIOS_BUILD_DIR)
	@set -e; \
	bytes=$$(stat -c%s $(BIOS_BOOTPACK)); \
	sectors=$$(((bytes + 511) / 512)); \
	echo "  LAYOUT  $(BIOS_LAYOUT_BIN)"; \
	perl -e 'print pack("V4", 0x3250424f, shift, shift, 0); print "\0" x (512 - 16)' \
		$$sectors $$bytes > $@

$(BIOS_BOOT_IMAGE): $(BIOS_STAGE1_BIN) $(BIOS_STAGE2_BIN) $(BIOS_LAYOUT_BIN) $(BIOS_BOOTPACK) | $(BIOS_BUILD_DIR)
	@set -e; \
	bytes=$$(stat -c%s $(BIOS_BOOTPACK)); \
	sectors=$$(((bytes + 511) / 512)); \
	final_size=$$((($(BIOS_BOOTPACK_LBA) + sectors) * 512)); \
	echo "  IMG     $(BIOS_BOOT_IMAGE)"; \
	rm -f $@; \
	dd if=$(BIOS_STAGE1_BIN) of=$@ bs=512 seek=0 conv=notrunc 2>/dev/null; \
	dd if=$(BIOS_STAGE2_BIN) of=$@ bs=512 seek=1 conv=notrunc 2>/dev/null; \
	dd if=$(BIOS_LAYOUT_BIN) of=$@ bs=512 seek=$(BIOS_LAYOUT_LBA) conv=notrunc 2>/dev/null; \
	dd if=$(BIOS_BOOTPACK) of=$@ bs=512 seek=$(BIOS_BOOTPACK_LBA) conv=notrunc 2>/dev/null; \
	truncate -s $$final_size $@; \
	total_sectors=$$((final_size / 512)); \
	part_sectors=$$((total_sectors - 1)); \
	perl -e 'open(my $$fh, "+<", shift) or die $$!; binmode $$fh; seek($$fh, 446, 0); print $$fh pack("C8VV", 0x80, 0x00, 0x01, 0x00, 0x83, 0xfe, 0xff, 0xff, 1, shift); close $$fh;' \
		$@ $$part_sectors

$(UEFI_BUILD_DIR):
	@mkdir -p $(UEFI_BUILD_DIR)

$(UEFI_BUILD_DIR)/trampoline.obj: boot/bootloader/uefi/trampoline.S | $(UEFI_BUILD_DIR)
	@echo "  AS      $<"
	@$(CC) $(UEFI_CFLAGS) -x assembler-with-cpp -c $< -o $@

$(UEFI_BUILD_DIR)/lib_%.obj: boot/bootloader/lib/%.c | $(UEFI_BUILD_DIR)
	@echo "  CC      $<"
	@$(CC) $(UEFI_CFLAGS) -c $< -o $@

$(UEFI_BUILD_DIR)/lib_nsfsread.obj: boot/bootloader/lib/nsfsread.h

$(UEFI_BOOTX64): boot/bootloader/uefi/main.zig $(UEFI_TRAMPOLINE_OBJ) $(UEFI_LIB_OBJS) | $(UEFI_BUILD_DIR)
	@echo "  ZIG     $@"
	@$(ZIG) build-exe boot/bootloader/uefi/main.zig \
		-target x86_64-uefi -O ReleaseSmall \
		-femit-bin=$@ $(UEFI_TRAMPOLINE_OBJ) $(UEFI_LIB_OBJS)

$(UEFI_ESP_IMAGE): $(UEFI_BOOTX64) $(BIOS_BOOTPACK) | $(UEFI_BUILD_DIR)
	@echo "  ESP     $(UEFI_ESP_IMAGE)"
	@rm -f $@
	@bytes=$$(( $$(stat -c%s $(UEFI_BOOTX64)) + $$(stat -c%s $(BIOS_BOOTPACK)) )); \
	image_size=$$(( ((bytes + 4 * 1024 * 1024 + 1048575) / 1048576) * 1048576 )); \
	if [ $$image_size -lt 16777216 ]; then image_size=16777216; fi; \
	truncate -s $$image_size $@
	@mformat -i $@ -v OTSOSUEFI ::
	@mmd -i $@ ::/EFI ::/EFI/BOOT ::/boot
	@mcopy -i $@ $(UEFI_BOOTX64) ::/EFI/BOOT/BOOTX64.EFI
	@mcopy -i $@ $(BIOS_BOOTPACK) ::/boot/bootpack.tar

$(KERNEL_BIN): $(OBJ) linker.ld
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(OBJ) -o $@

$(KOFO_KSYMTAB_C): $(OBJ_NO_KSYMTAB) $(KOFO_KSYMTAB_GEN)
	@echo "  KSYMTAB $@"
	@$(PYTHON) $(KOFO_KSYMTAB_GEN) --nm $(NM) -o $@ $(OBJ_NO_KSYMTAB)

$(KOFO_KSYMTAB_O): $(KOFO_KSYMTAB_C) kernel/kofo.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ENTITY_O): kernel/entity/entity.c kernel/entity/entity.h \
    kernel/drivers/newbus/newbus.h kernel/process.h kernel/smp/smp.h \
    kernel/drivers/timer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ENTITY_HANDLE_O): kernel/entity/entity_handle.c kernel/entity/entity.h \
    kernel/process.h kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ENTITY_NS_O): kernel/entity/entity_ns.c kernel/entity/entity.h \
    kernel/api/api.h kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_ENTITY_O): kernel/api/entity.c kernel/api/api.h kernel/entity/entity.h \
    kernel/process.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_ENTITY_IO_O): kernel/api/entity_io.c kernel/api/api.h \
    kernel/entity/entity.h kernel/process.h kernel/drivers/fs/vfs/vfs.h \
    kernel/net/endpoint.h kernel/ipc/ipc.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(BOOT_O): boot/boot.s linker.ld
	@echo "  AS      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IDT_ASM_O): kernel/interrupts/idt.asm
	@echo "  AS      $<"
	@$(AS) -f $(NASM_FORMAT) -g -F dwarf $< -o $@

$(KERNEL_O): kernel/kernel.c kernel/trace/trace.h kernel/cm/cm.h \
    kernel/drivers/fs/hivefs/hivefs.h kernel/drivers/video/drm/rapi/kernel_ui.h kernel/drivers/video/drm/rapi/rapi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IDT_C_O): kernel/interrupts/idt.c kernel/interrupts/idt.h kernel/interrupts/irq.h kernel/interrupts/pic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PIC_O): kernel/interrupts/pic.c kernel/interrupts/pic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IRQ_O): kernel/interrupts/irq.c kernel/interrupts/irq.h kernel/interrupts/controller.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CONTROLLER_O): kernel/interrupts/controller.c kernel/interrupts/controller.h kernel/interrupts/irq.h kernel/interrupts/apic/ioapic.h kernel/interrupts/apic/lapic.h kernel/interrupts/pic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EXCEPTION_O): kernel/interrupts/exception.c kernel/interrupts/exception.h kernel/interrupts/trap.h kernel/mm/vm/vm_map.h kernel/panic.h kernel/process.h kernel/smp/smp.h kernel/syscall.h kernel/trace/trace.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(HANDLERS_O): kernel/interrupts/handlers.c kernel/interrupts/entry.h kernel/interrupts/exception.h kernel/interrupts/irq.h kernel/interrupts/trap.h kernel/trace/trace.h kernel/smp/smp.h kernel/drivers/timer.h kernel/sync/sync.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PANIC_O): kernel/panic.c kernel/panic.h kernel/console/console.h \
    kernel/drivers/uart/uart.h kernel/drivers/video/drm/rapi/rapi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CONSOLE_O): kernel/console/console.c kernel/console/console.h \
    kernel/drivers/uart/uart.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NSFS_VOLUME_O): kernel/drivers/fs/nsfs/volume.c \
    kernel/drivers/fs/nsfs/nsfs.h kernel/drivers/fs/nsfs/format.h \
    kernel/drivers/disk/bio.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NSFS_TREE_O): kernel/drivers/fs/nsfs/tree.c \
    kernel/drivers/fs/nsfs/nsfs.h kernel/drivers/fs/nsfs/format.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NSFS_TRANSACTION_O): kernel/drivers/fs/nsfs/transaction.c \
    kernel/drivers/fs/nsfs/nsfs.h kernel/drivers/fs/nsfs/format.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NSFS_OBJECTS_O): kernel/drivers/fs/nsfs/objects.c \
    kernel/drivers/fs/nsfs/nsfs.h kernel/drivers/fs/nsfs/format.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NSFS_VFS_O): kernel/drivers/fs/nsfs/vfs.c \
    kernel/drivers/fs/nsfs/nsfs.h kernel/drivers/fs/nsfs/format.h \
    kernel/drivers/fs/vfs/back/vfs_back.h kernel/multiboot2.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(HIVEFS_O): kernel/drivers/fs/hivefs/hivefs.c \
    kernel/drivers/fs/hivefs/hivefs.h kernel/drivers/fs/vfs/vfs.h \
    kernel/drivers/fs/vfs/back/vfs_back.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@



$(PTY_O): kernel/console/pty.c kernel/console/pty.h \
    kernel/console/con.h kernel/console/termios.h kernel/io/io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(I8042_O): kernel/drivers/input/i8042.c kernel/drivers/input/i8042.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(INPUT_CORE_O): kernel/drivers/input/input.c kernel/drivers/input/input.h kernel/api/input_abi.h kernel/event/event.h \
	kernel/io/io.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(USB_CORE_O): kernel/drivers/USB/usb.c kernel/drivers/USB/usb.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(XHCI_O): kernel/drivers/USB/xhci.c kernel/drivers/USB/xhci.h kernel/drivers/USB/usb.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EHCI_O): kernel/drivers/USB/ehci.c kernel/drivers/USB/ehci.h kernel/drivers/USB/usb.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(OHCI_O): kernel/drivers/USB/ohci.c kernel/drivers/USB/ohci.h kernel/drivers/USB/usb.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(HID_CORE_O): kernel/drivers/HID/hid.c kernel/drivers/HID/hid.h kernel/drivers/USB/usb.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(USB_MOUSE_O): kernel/drivers/mouse/usb.c kernel/drivers/HID/hid.h kernel/drivers/USB/usb.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(USB_KEYBOARD_O): kernel/drivers/keyboard/usb.c kernel/drivers/HID/hid.h kernel/drivers/USB/usb.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

USBNET_HEADERS = kernel/drivers/net/usbnet.h kernel/drivers/USB/usb.h \
    kernel/net/net.h kernel/net/netdev/netdev.h kernel/net/ethernet.h \
    kernel/sync/sync.h

$(USBNET_O): kernel/drivers/net/usbnet.c $(USBNET_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CDC_ETHER_O): kernel/drivers/net/cdc_ether.c kernel/drivers/net/cdc_ncm.h \
    $(USBNET_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CDC_NCM_O): kernel/drivers/net/cdc_ncm.c kernel/drivers/net/cdc_ncm.h \
    $(USBNET_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(USB_RNDIS_O): kernel/drivers/net/rndis.c $(USBNET_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PS2_O): kernel/drivers/keyboard/ps2.c kernel/drivers/input/i8042.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KEYBOARD_O): kernel/drivers/keyboard/keyboard.c kernel/drivers/input/input.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KEYMAP_O): kernel/drivers/keyboard/keymap.c kernel/drivers/keyboard/keymap.h kernel/drivers/keyboard/keycodes.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(MOUSE_PS2_O): kernel/drivers/mouse/ps2.c kernel/drivers/mouse/mouse.h kernel/drivers/input/i8042.h kernel/drivers/input/input.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FONT_O): kernel/drivers/video/font.c kernel/drivers/video/font.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@



$(DRM_CORE_O): kernel/drivers/video/drm/drm.c kernel/drivers/video/drm/drm.h kernel/drivers/video/card/virtio-gpu/virtio-gpu.h kernel/drivers/uart/uart.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_GEM_O): kernel/drivers/video/drm/gem.c kernel/drivers/video/drm/gem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_OBJ_O): kernel/drivers/video/drm/object.c kernel/drivers/video/drm/object.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_AUTH_O): kernel/drivers/video/drm/auth.c kernel/drivers/video/drm/auth.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_INIT_O): kernel/drivers/video/drm/init.c kernel/drivers/video/drm/init.h \
	kernel/drivers/video/evr/evr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_MODES_O): kernel/drivers/video/drm/modes.c kernel/drivers/video/drm/drm.h \
    kernel/drivers/video/drm/kms/connector.h kernel/drivers/video/drm/kms/crtc.h \
    kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_EDID_O): kernel/drivers/video/drm/edid.c kernel/drivers/video/drm/edid.h \
    kernel/drivers/video/drm/drm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_FBDEV_O): kernel/drivers/video/drm/fbdev.c kernel/drivers/video/drm/fbdev.h kernel/drivers/video/drm/rapi/rapi.h \
	kernel/drivers/video/evr/evr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_KMS_FB_O): kernel/drivers/video/drm/kms/framebuffer.c kernel/drivers/video/drm/kms/framebuffer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_KMS_PLANE_O): kernel/drivers/video/drm/kms/plane.c kernel/drivers/video/drm/kms/plane.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_KMS_CRTC_O): kernel/drivers/video/drm/kms/crtc.c kernel/drivers/video/drm/kms/crtc.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_KMS_CONN_O): kernel/drivers/video/drm/kms/connector.c kernel/drivers/video/drm/kms/connector.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_KMS_ATOMIC_O): kernel/drivers/video/drm/kms/atomic.c kernel/drivers/video/drm/kms/atomic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@



$(DRM_RAPI_O): kernel/drivers/video/drm/rapi/rapi.c kernel/drivers/video/drm/rapi/rapi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(TIMER_O): kernel/drivers/timer.c kernel/drivers/timer.h kernel/drivers/eventtimer.h kernel/smp/pcpu.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENTTIMER_O): kernel/drivers/eventtimer.c kernel/drivers/eventtimer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PIT_O): kernel/drivers/timers/pit.c kernel/drivers/eventtimer.h kernel/interrupts/entry.h kernel/interrupts/irq.h kernel/interrupts/pic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(APIC_TIMER_O): kernel/drivers/timers/apic.c kernel/drivers/eventtimer.h kernel/interrupts/apic/lapic.h kernel/drivers/timer.h kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(LAPIC_O): kernel/interrupts/apic/lapic.c kernel/interrupts/apic/lapic.h kernel/drivers/timer.h kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IOAPIC_O): kernel/interrupts/apic/ioapic.c kernel/interrupts/apic/ioapic.h kernel/interrupts/apic/lapic.h kernel/drivers/acpi/acpi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(STDLIB_O): mlibc/stdlib.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KMEM_O): kernel/mm/kmem.c kernel/mm/kmem.h kernel/mm/uma.h kernel/mm/vm/vm_page.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(UMA_O): kernel/mm/uma.c kernel/mm/uma.h kernel/mm/vm/vm_page.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

DMA_HEADERS = kernel/mm/dma/dma.h kernel/mm/dma/dma_internal.h \
	kernel/sync/sync.h

$(DMA_O): kernel/mm/dma/dma.c $(DMA_HEADERS) kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DMA_TAG_O): kernel/mm/dma/dma_tag.c $(DMA_HEADERS) kernel/mm/kmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DMA_MEM_O): kernel/mm/dma/dma_mem.c $(DMA_HEADERS) kernel/mm/vm/vm_page.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DMA_MAP_O): kernel/mm/dma/dma_map.c $(DMA_HEADERS) kernel/mm/vm/pmap.h \
	kernel/mm/kmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DMA_BOUNCE_O): kernel/mm/dma/dma_bounce.c $(DMA_HEADERS) \
	kernel/mm/vm/vm_page.h kernel/mm/kmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DMA_SYNC_O): kernel/mm/dma/dma_sync.c $(DMA_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PMAP_O): kernel/mm/vm/pmap.c kernel/mm/vm/pmap.h kernel/mm/vm/vm_page.h \
	kernel/mm/kmem.h kernel/sync/sync.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(TLB_O): kernel/mm/vm/tlb.c kernel/mm/vm/tlb.h kernel/mm/vm/pmap.h \
	kernel/smp/smp.h kernel/smp/pcpu.h kernel/interrupts/irq.h \
	kernel/interrupts/apic/lapic.h kernel/panic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VM_PHYS_O): kernel/mm/vm/vm_phys.c kernel/mm/vm/vm_phys.h kernel/mm/vm/vm_page.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VM_PAGE_O): kernel/mm/vm/vm_page.c kernel/mm/vm/vm_page.h kernel/mm/vm/vm_phys.h kernel/bootmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VM_MAP_O): kernel/mm/vm/vm_map.c kernel/mm/vm/vm_map.h kernel/mm/vm/vm_object.h kernel/mm/vm/vm_pager.h kernel/mm/vm/vm_page.h kernel/mm/vm/pmap.h kernel/api/api.h kernel/api/shm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VM_OBJECT_O): kernel/mm/vm/vm_object.c kernel/mm/vm/vm_object.h kernel/mm/vm/vm_pager.h kernel/mm/vm/vm_page.h kernel/mm/kmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VM_PAGER_O): kernel/mm/vm/vm_pager.c kernel/mm/vm/vm_pager.h kernel/mm/vm/vm_page.h kernel/mm/kmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(WRITE_O): kernel/api/write.c kernel/io/io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(OPEN_O): kernel/api/open.c kernel/api/api.h kernel/drivers/fs/vfs/vfs.h kernel/entity/entity.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYSCALL_O): kernel/syscall.c kernel/api/api.h kernel/api/shm.h kernel/trace/trace.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KOFO_O): kernel/kofo.c kernel/kofo.h kernel/api/api.h kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(READ_O): kernel/api/read.c kernel/api/api.h kernel/io/io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CLOSE_O): kernel/api/close.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(LSEEK_O): kernel/api/lseek.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(WAIT_O): kernel/api/wait.c kernel/mm/vm/vm_map.h kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(MMAP_O): kernel/api/mmap.c kernel/api/api.h kernel/mm/vm/vm_map.h kernel/mm/vm/vm_object.h kernel/mm/vm/vm_page.h kernel/drivers/video/drm/gem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SHM_O): kernel/api/shm.c kernel/api/shm.h kernel/api/api.h kernel/mm/vm/vm_map.h kernel/mm/vm/vm_object.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_NET_O): kernel/api/net.c kernel/api/api.h kernel/net/endpoint.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_REG_O): kernel/api/reg.c kernel/api/api.h kernel/cm/cm.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_TRACE_O): kernel/api/trace.c kernel/api/api.h kernel/trace/trace.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IPC_O): kernel/ipc/ipc.c kernel/ipc/ipc.h kernel/api/api.h kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_IPC_O): kernel/api/ipc.c kernel/ipc/ipc.h kernel/api/api.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PIPE_O): kernel/api/pipe.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DATA_DIR_O): kernel/api/data_dir.c kernel/api/api.h kernel/drivers/fs/vfs/vfs.h kernel/other/restrict.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

../bin/ctl_%.o: kernel/sysctl/%.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

../bin/api_sysctl.o: kernel/api/sysctl.c kernel/api/api.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CTL_OBJ) $(UNAME_O) $(MEMINFO_O) $(CPUINFO_O) $(FW_API_O) $(KERNEL_O) \
    $(NEWBUS_DEVICE_O) $(ENTITY_NS_O) $(API_NET_O) $(API_TRACE_O) $(DRM_API_O) $(PROCLIST_O): \
    kernel/sysctl/sysctl.h kernel/api/sysctl_abi.h

$(UNAME_O): kernel/api/info.c kernel/api/api.h kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(MEMINFO_O): kernel/api/meminfo.c kernel/api/api.h kernel/mm/vm/vm_page.h kernel/mm/kmem.h kernel/bootmem.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CPUINFO_O): kernel/api/cpuinfo.c kernel/api/api.h kernel/smp/smp.h kernel/process.h kernel/thread.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CLONE_O): kernel/api/clone.c kernel/mm/vm/vm_map.h kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(GDT_O): kernel/gdt.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(GDT_ASM_O): kernel/gdt.asm
	@echo "  AS      $<"
	@$(AS) -f $(NASM_FORMAT) -g -F dwarf $< -o $@

$(PROCESS_O): kernel/process.c kernel/process.h kernel/api/posix/posix.h \
    kernel/mm/vm/vm_map.h kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(TASKQUEUE_O): kernel/workers/taskqueue.c kernel/workers/taskqueue.h kernel/process.h \
    kernel/event/event.h kernel/sync/sync.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(THREAD_O): kernel/thread.c kernel/thread.h kernel/process.h kernel/apc.h \
    kernel/futex.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(APC_O): kernel/apc.c kernel/apc.h kernel/thread.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(COPY_O): kernel/api/copy.c kernel/mm/vm/vm_map.h kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SPAWN_O): kernel/api/spawn.c kernel/mm/vm/vm_page.h kernel/api/auxv.h \
    kernel/api/posix/posix.h kernel/drivers/fs/vfs/vfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SESSION_O): kernel/api/session.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CHDIR_O): kernel/api/chdir.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(GETCWD_O): kernel/api/getcwd.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(LISTDIR_O): kernel/api/listdir.c kernel/drivers/fs/vfs/vfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FS_META_O): kernel/api/fs_meta.c kernel/api/api.h kernel/drivers/fs/vfs/vfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(MOUNT_O): kernel/api/mount.c kernel/api/api.h kernel/drivers/fs/vfs/vfs.h kernel/other/restrict.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PROCLIST_O): kernel/api/proclist.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(USERADDR_O): kernel/useraddr.c kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SCHEDULER_O): kernel/scheduler/scheduler.c kernel/scheduler/scheduler.h \
    kernel/process.h kernel/mm/vm/pmap.h kernel/gdt.h \
    kernel/interrupts/trap.h kernel/trace/trace.h kernel/cm/cm.h \
    kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CPU_ACCOUNT_O): kernel/scheduler/cpu_account.c kernel/scheduler/scheduler.h \
    kernel/time.h \
    kernel/interrupts/irq.h kernel/interrupts/trap.h kernel/sync/sync.h \
    kernel/smp/smp.h kernel/time/clocksource.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CPU_ACCOUNT_O) $(SCHEDULER_O) $(GDT_O) $(TLB_O) $(VM_MAP_O) $(UMA_O) \
    $(THREAD_O) $(SMP_O) $(CRYPTO_RNG_O) $(POSIX_PROC_O) $(PROCESS_O) \
    $(PROCFS_O) $(CPUINFO_O): kernel/smp/pcpu.h
$(SYSCALL_O): kernel/syscall.h
$(USERSPACE_O) $(CPUINFO_O) $(PROCESS_O) $(POSIX_PROC_O) $(CLONE_O) \
    $(COPY_O) $(SPAWN_O): kernel/scheduler/scheduler.h
$(SCHEDULER_O): kernel/time.h kernel/sync/sync.h
$(SCHEDULER_O) $(TIME_O): kernel/time/clocksource.h
$(SMP_O) $(EVENT_O) $(BIO_O) $(KEYBOARD_O) $(KERNEL_GUI_O) \
    $(KERNEL_O) $(PROCFS_O) $(HANDLERS_O): kernel/scheduler/scheduler.h \
    kernel/time.h

$(TRACE_O): kernel/trace/trace.c kernel/trace/trace.h kernel/cm/cm.h kernel/process.h kernel/thread.h kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(TRACE_PMU_O): kernel/trace/trace_pmu.c kernel/trace/trace.h kernel/drivers/pmu/pmu.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PMU_O): kernel/drivers/pmu/pmu.c kernel/drivers/pmu/pmu.h kernel/cm/cm.h kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ELF_O): userland/elf.zig kernel/mm/vm/vm_page.h
	@echo "  ZIG     $<"
	@$(ZIG) build-obj -femit-bin=$@ -target $(ZIG_TARGET) -mcpu=x86_64-sse-mmx-sse2-avx-avx2 -mcmodel=kernel -O ReleaseSafe --dep panic -Melf=userland/elf.zig -Mpanic=kernel/panic.zig

$(USERSPACE_O): userland/userspace.c userland/userspace.h kernel/process.h kernel/mm/vm/pmap.h kernel/mm/vm/vm_page.h kernel/gdt.h kernel/panic.h kernel/workers/taskqueue.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(USERSPACE_ASM_O): userland/userspace.asm
	@echo "  AS      $<"
	@$(AS) -f $(NASM_FORMAT) -g -F dwarf $< -o $@

$(ACPI_O): kernel/drivers/acpi/acpi.c kernel/drivers/acpi/acpi.h kernel/drivers/firmware/firmware.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ACPI_TABLES_O): kernel/drivers/acpi/tables.c kernel/drivers/acpi/acpi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

AML_HEADERS = kernel/drivers/acpi/aml.h kernel/drivers/acpi/amlint.h

$(AML_O): kernel/drivers/acpi/aml.c $(AML_HEADERS) kernel/drivers/acpi/acpi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_BUS_O): kernel/drivers/acpi/aml_bus.c kernel/drivers/acpi/aml.h kernel/drivers/acpi/prt.h kernel/drivers/acpi/acpi.h kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_OBJECT_O): kernel/drivers/acpi/aml_object.c $(AML_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_NAMESPACE_O): kernel/drivers/acpi/aml_namespace.c $(AML_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_PARSE_O): kernel/drivers/acpi/aml_parse.c $(AML_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_REGION_O): kernel/drivers/acpi/aml_region.c $(AML_HEADERS) kernel/pci/pci.h kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_EXEC_O): kernel/drivers/acpi/aml_exec.c $(AML_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_OP_O): kernel/drivers/acpi/aml_op.c $(AML_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_NAMED_O): kernel/drivers/acpi/aml_named.c $(AML_HEADERS) kernel/drivers/acpi/acpi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(AML_RESOURCE_O): kernel/drivers/acpi/aml_resource.c $(AML_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ACPI_PRT_O): kernel/drivers/acpi/prt.c kernel/drivers/acpi/prt.h kernel/drivers/acpi/aml.h kernel/drivers/acpi/acpi.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

FW_HEADERS = kernel/drivers/firmware/firmware.h kernel/drivers/newbus/newbus.h

$(ACPI_O) $(FW_HANDOFF_O) $(FW_SMBIOS_O) $(FW_UEFI_O) $(FW_BIOS_O) \
    $(FW_BIOS_LEGACY_O) ../bin/sysfs_firmware.o: kernel/mm/vm/pmap.h

$(FW_HANDOFF_O): kernel/drivers/firmware/handoff.c $(FW_HEADERS) kernel/multiboot2.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_SMBIOS_O): kernel/drivers/firmware/smbios.c $(FW_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_RSDP_O): kernel/drivers/firmware/rsdp.c $(FW_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_CORE_O): kernel/drivers/firmware/core.c $(FW_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_API_O): kernel/drivers/firmware/api.c $(FW_HEADERS) kernel/api/firmware_abi.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_UEFI_O): kernel/drivers/firmware/uefi/uefi.c $(FW_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_BIOS_O): kernel/drivers/firmware/bios/bios.c $(FW_HEADERS) kernel/drivers/firmware/bios/legacy.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FW_BIOS_LEGACY_O): kernel/drivers/firmware/bios/legacy.c $(FW_HEADERS) kernel/drivers/firmware/bios/legacy.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SMP_O): kernel/smp/smp.c kernel/smp/smp.h kernel/gdt.h kernel/interrupts/apic/lapic.h kernel/trace/trace.h kernel/cm/cm.h kernel/drivers/timer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SMP_ASM_O): kernel/smp/smp.asm
	@echo "  AS      $<"
	@$(AS) -f $(NASM_FORMAT) -g -F dwarf $< -o $@

$(PCPU_O): kernel/smp/pcpu.c kernel/smp/pcpu.h kernel/gdt.h kernel/interrupts/apic/lapic.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYNC_O): kernel/sync/sync.c kernel/sync/sync.h kernel/smp/pcpu.h kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYNC_CRITICAL_O): kernel/sync/critical.c kernel/sync/sync.h kernel/smp/pcpu.h kernel/interrupts/irq.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYNC_SPINLOCK_O): kernel/sync/spinlock.c kernel/sync/sync.h kernel/smp/pcpu.h kernel/interrupts/irq.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYNC_MUTEX_O): kernel/sync/mutex.c kernel/sync/sync.h kernel/smp/pcpu.h kernel/thread.h kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYNC_RWLOCK_O): kernel/sync/rwlock.c kernel/sync/sync.h kernel/thread.h kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYNC_WITNESS_O): kernel/sync/witness.c kernel/sync/sync.h kernel/smp/pcpu.h kernel/thread.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POWER_O): kernel/drivers/power/power.c kernel/drivers/power/power.h kernel/drivers/acpi/acpi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POWER_CTRL_O): kernel/drivers/power/controller.c kernel/drivers/power/power.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POWER_PBUTTON_O): kernel/drivers/power/pbutton.c kernel/drivers/power/pbutton.h kernel/drivers/acpi/acpi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_DEVICE_O): kernel/drivers/newbus/device.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_MODULE_O): kernel/drivers/newbus/module.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_ROOT_O): kernel/drivers/newbus/root.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_NEXUS_O): kernel/drivers/newbus/nexus.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_PLATFORM_O): kernel/drivers/newbus/platform.c kernel/drivers/newbus/newbus.h kernel/drivers/acpi/acpi.h kernel/drivers/firmware/firmware.h kernel/interrupts/apic/lapic.h kernel/interrupts/apic/ioapic.h kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_CONFIG_O): kernel/drivers/newbus/config.c kernel/drivers/newbus/newbus.h kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_RESOURCE_O): kernel/drivers/newbus/resource.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_INTR_O): kernel/drivers/newbus/intr.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_POLL_O): kernel/drivers/newbus/poll.c \
    kernel/drivers/newbus/newbus.h kernel/workers/taskqueue.h \
    kernel/event/event.h kernel/sync/sync.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_DEBUG_O): kernel/drivers/newbus/debug.c kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NEWBUS_INTERFACE_O): kernel/drivers/newbus/interface.c kernel/drivers/newbus/newbus.h kernel/entity/entity.h kernel/smp/smp.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PCI_CORE_O): kernel/pci/core/pci.c kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PCI_SCAN_O): kernel/pci/core/scan.c kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PCI_CONFIG_O): kernel/pci/core/config.c kernel/pci/pci.h kernel/pci/utils/io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PCI_DEVICE_O): kernel/pci/core/device.c kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PCI_MSI_O): kernel/pci/core/msi.c kernel/pci/pci.h kernel/cm/cm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PCI_BAR_O): kernel/pci/utils/bar.c kernel/pci/utils/bar.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(WATCHDOG_O): kernel/drivers/watchdog/watchdog.c kernel/drivers/watchdog/watchdog.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(WATCHDOG_I6300ESB_O): kernel/drivers/watchdog/devices/i6300esb.c kernel/drivers/watchdog/watchdog.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(WATCHDOG_ICH_TCO_O): kernel/drivers/watchdog/devices/ich_tco.c kernel/drivers/watchdog/watchdog.h kernel/pci/pci.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KUSR_O): kernel/other/kusr.c kernel/other/kusr.h kernel/cm/cm.h \
    kernel/crypto/crypto.h kernel/drivers/video/drm/rapi/kernel_ui.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KUSR_AUTH_O): kernel/api/kusr_auth.c kernel/api/api.h kernel/cm/cm.h kernel/process.h kernel/crypto/crypto.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CM_O): kernel/cm/cm.c kernel/cm/cm.h \
    kernel/drivers/fs/hivefs/hivefs.h kernel/drivers/fs/vfs/vfs.h \
    kernel/drivers/fs/vfs/back/vfs_back.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DRM_API_O): kernel/api/drm.c kernel/api/api.h kernel/drivers/video/drm/drm.h kernel/drivers/video/drm/gem.h kernel/drivers/video/drm/kms/atomic.h kernel/drivers/video/drm/rapi/rapi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RESTRICT_O): kernel/other/restrict.c kernel/other/restrict.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CRYPTO_UTIL_O): kernel/crypto/util/crypto_util.c kernel/crypto/util/crypto_util.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CRYPTO_SHA256_O): kernel/crypto/hash/sha256.c kernel/crypto/hash/sha256.h kernel/crypto/util/crypto_util.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CRYPTO_HMAC_O): kernel/crypto/hmac/hmac_sha256.c kernel/crypto/hmac/hmac_sha256.h kernel/crypto/hash/sha256.h kernel/crypto/util/crypto_util.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CRYPTO_PBKDF2_O): kernel/crypto/kdf/pbkdf2.c kernel/crypto/kdf/pbkdf2.h kernel/crypto/hmac/hmac_sha256.h kernel/crypto/util/crypto_util.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CRYPTO_RNG_O): kernel/crypto/rng/rng.c kernel/crypto/rng/rng.h kernel/crypto/hash/sha256.h kernel/crypto/util/crypto_util.h kernel/drivers/timer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CRYPTO_CHACHA20_O): kernel/crypto/cipher/chacha20.c kernel/crypto/cipher/chacha20.h kernel/crypto/util/crypto_util.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VIRTIO_HW_O): kernel/drivers/virtio/virtio_hw.c kernel/drivers/virtio/virtio_hw.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

../bin/virtio_tablet_%.o: $(VIRTIO_TABLET_SRC)/%.c \
	$(VIRTIO_TABLET_SRC)/tablet.h $(VIRTIO_TABLET_SRC)/protocol.h \
	kernel/drivers/virtio/virtio_hw.h \
	kernel/drivers/virtio/virtio_queue.h kernel/api/input_abi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VIRTIO_QUEUE_O): kernel/drivers/virtio/virtio_queue.c kernel/drivers/virtio/virtio_queue.h kernel/drivers/virtio/virtio_hw.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VIRTIO_PCI_O): kernel/drivers/virtio/virtio_pci.c kernel/drivers/virtio/virtio_pci.h kernel/drivers/virtio/virtio_hw.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VIRTIO_GPU_CMDS_O): kernel/drivers/video/card/virtio-gpu/virtio_gpu_cmds.c kernel/drivers/video/card/virtio-gpu/virtio_gpu_cmds.h kernel/drivers/virtio/virtio_hw.h kernel/drivers/virtio/virtio_queue.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VIRTIO_GPU_O): kernel/drivers/video/card/virtio-gpu/virtio-gpu.c kernel/drivers/video/card/virtio-gpu/virtio-gpu.h kernel/drivers/virtio/virtio_pci.h kernel/drivers/virtio/virtio_queue.h kernel/drivers/video/card/virtio-gpu/virtio_gpu_cmds.h kernel/drivers/video/drm/drm.h kernel/drivers/video/drm/kms/crtc.h kernel/drivers/video/drm/rapi/rapi.h \
	kernel/drivers/video/evr/evr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NETDEV_O): kernel/net/netdev/netdev.c kernel/net/netdev/netdev.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VIRTIO_NET_O): kernel/drivers/net/virtio-net/virtio_net.c kernel/drivers/net/virtio-net/virtio_net.h kernel/drivers/virtio/virtio_pci.h kernel/drivers/virtio/virtio_queue.h kernel/net/net.h kernel/net/netdev/netdev.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_O): kernel/net/net.c kernel/net/net.h kernel/net/netdev/netdev.h kernel/net/ethernet.h kernel/net/endpoint.h kernel/cm/cm.h kernel/api/errno.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_ETHERNET_O): kernel/net/ethernet.c kernel/net/ethernet.h kernel/net/net.h kernel/net/netdev/netdev.h kernel/net/arp.h kernel/net/ipv4.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_ARP_O): kernel/net/arp.c kernel/net/arp.h kernel/net/ethernet.h kernel/drivers/timer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_IPV4_O): kernel/net/ipv4.c kernel/net/ipv4.h kernel/net/icmp.h kernel/net/udp.h kernel/net/tcp.h kernel/net/arp.h kernel/net/ethernet.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_ICMP_O): kernel/net/icmp.c kernel/net/icmp.h kernel/net/ipv4.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_UDP_O): kernel/net/udp.c kernel/net/udp.h kernel/net/ipv4.h kernel/net/ethernet.h kernel/net/endpoint.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_TCP_O): kernel/net/tcp.c kernel/net/tcp.h kernel/net/ipv4.h kernel/net/ethernet.h kernel/net/endpoint.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_TCP_ENDPOINT_O): kernel/net/tcp_endpoint.c kernel/net/tcp_endpoint.h kernel/net/endpoint_internal.h kernel/net/endpoint.h kernel/net/tcp.h kernel/net/ipv4.h kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_ENDPOINT_O): kernel/net/endpoint.c kernel/net/endpoint.h kernel/net/endpoint_internal.h kernel/net/tcp_endpoint.h kernel/net/udp.h kernel/net/ipv4.h kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_ENDPOINT_HASH_O): kernel/net/endpoint_hash.c kernel/net/endpoint_hash.h kernel/net/endpoint_internal.h kernel/net/endpoint.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_REASSEMBLY_O): kernel/net/reassembly.c kernel/net/reassembly.h kernel/net/ipv4.h kernel/net/icmp.h kernel/drivers/timer.h kernel/time.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(NET_LOOPBACK_O): kernel/net/loopback.c kernel/net/loopback.h kernel/net/net.h kernel/net/netdev/netdev.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(UNIX_SOCK_O): kernel/drivers/net/unix_sock.c kernel/drivers/net/unix_sock.h kernel/drivers/fs/vfs/vfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@
$(SYSCALL_ASM_O): kernel/syscall_asm.asm
	@echo "  AS      $<"
	@$(AS) -f $(NASM_FORMAT) -g -F dwarf $< -o $@

$(EVENT_O): kernel/event/event.c kernel/event/event.h kernel/api/api.h kernel/trace/trace.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_READ_O): kernel/event/filter_read.c kernel/event/event.h kernel/net/endpoint.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_WRITE_O): kernel/event/filter_write.c kernel/event/event.h kernel/net/endpoint.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_TIMER_O): kernel/event/filter_timer.c kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_PROC_O): kernel/event/filter_proc.c kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_SIGNAL_O): kernel/event/filter_signal.c kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_USER_O): kernel/event/filter_user.c kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_KBD_O): kernel/event/filter_kbd.c kernel/event/event.h kernel/drivers/keyboard/keyboard.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_IPC_O): kernel/event/filter_ipc.c kernel/event/event.h kernel/ipc/ipc.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_INPUT_O): kernel/event/filter_input.c kernel/event/event.h kernel/drivers/input/input.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_ENTITY_O): kernel/event/filter_entity.c kernel/event/event.h \
    kernel/api/api.h kernel/entity/entity.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_POWER_O): kernel/event/filter_power.c kernel/event/event.h \
    kernel/drivers/power/pbutton.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_DRM_O): kernel/event/filter_drm.c kernel/event/event.h \
    kernel/drivers/video/drm/drm.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@









$(INPUT_O): kernel/api/input.c kernel/api/api.h \
    kernel/drivers/keyboard/keyboard.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VFS_O): kernel/drivers/fs/vfs/vfs.c kernel/drivers/fs/vfs/vfs.h \
    kernel/drivers/fs/vfs/back/vfs_back.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(VFS_BACK_O): kernel/drivers/fs/vfs/back/vfs_back.c \
    kernel/drivers/fs/vfs/back/vfs_back.h kernel/drivers/fs/vfs/vfs.h \
    kernel/drivers/fs/posix/devfs.h kernel/io/io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DEVFS_O): kernel/drivers/fs/posix/devfs.c kernel/drivers/fs/posix/devfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PROCFS_O): kernel/drivers/fs/posix/procfs.c \
    kernel/drivers/fs/vfs/vfs.h kernel/drivers/fs/vfs/back/vfs_back.h \
    kernel/drivers/newbus/newbus.h kernel/process.h kernel/thread.h \
    kernel/api/posix/posix.h kernel/smp/pcpu.h kernel/smp/smp.h \
    kernel/mm/vm/vm_phys.h kernel/mm/vm/vm_page.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

../bin/sysfs_%.o: kernel/drivers/fs/posix/sysfs/%.c \
    kernel/drivers/fs/posix/sysfs/internal.h \
    kernel/drivers/fs/vfs/vfs.h kernel/drivers/fs/vfs/back/vfs_back.h \
    kernel/drivers/newbus/newbus.h kernel/pci/pci.h \
    kernel/net/net.h kernel/net/netdev/netdev.h \
    kernel/drivers/disk/disk.h kernel/drivers/disk/nvme/nvme.h \
    kernel/drivers/USB/usb.h kernel/drivers/firmware/firmware.h \
    kernel/drivers/acpi/acpi.h kernel/drivers/video/drm/fbdev.h \
    kernel/smp/smp.h kernel/mm/vm/vm_phys.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

# Shared structure changes must also rebuild consumers of indirect headers.
$(OBJ): kernel/drivers/fs/vfs/vfs.h kernel/drivers/disk/disk.h \
    kernel/drivers/fs/vfs/back/vfs_back.h \
    kernel/drivers/USB/usb.h \
    kernel/entity/entity.h kernel/io/io.h kernel/io/uio.h kernel/sync/sync.h \
    kernel/pci/pci.h \
    kernel/net/net.h kernel/net/netdev/netdev.h kernel/process.h \
    kernel/thread.h kernel/api/posix/posix.h kernel/smp/pcpu.h

$(LINK_O): kernel/api/link.c kernel/api/api.h kernel/drivers/fs/vfs/vfs.h kernel/other/restrict.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_O): kernel/api/posix/posix.c kernel/api/posix/posix.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_IO_O): kernel/api/posix/posix_io.c kernel/api/posix/posix.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_PROC_O): kernel/api/posix/posix_proc.c kernel/api/posix/posix.h \
    kernel/cm/cm.h kernel/api/auxv.h kernel/futex.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_FS_O): kernel/api/posix/posix_fs.c kernel/api/posix/posix.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_MEM_O): kernel/api/posix/posix_mem.c kernel/api/posix/posix.h \
    kernel/api/shm.h kernel/mm/vm/vm_map.h kernel/mm/vm/vm_object.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_SOCKET_O): kernel/api/posix/posix_socket.c \
    kernel/api/posix/posix_socket.h kernel/api/posix/posix.h \
    kernel/drivers/fs/vfs/vfs.h kernel/net/endpoint.h kernel/api/errno.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@
$(POSIX_SIGNAL_O): kernel/api/posix/posix_signal.c kernel/api/posix/posix.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SIGNAL_O): kernel/api/signal.c kernel/api/signal.h kernel/process.h kernel/thread.h kernel/signal.h kernel/api/posix/posix.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PROC_PID_O): kernel/api/proc_pid.c kernel/api/api.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(PROC_PERM_O): kernel/api/proc_perm.c kernel/api/api.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(THREAD_API_O): kernel/api/thread_api.c kernel/api/api.h kernel/process.h \
    kernel/thread.h kernel/futex.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FUTEX_O): kernel/futex.c kernel/futex.h kernel/thread.h kernel/process.h \
    kernel/useraddr.h kernel/mm/vm/pmap.h kernel/mm/vm/vm_map.h \
    kernel/mm/vm/vm_object.h kernel/event/event.h kernel/drivers/timer.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FUTEX_IO_O): kernel/futex_io.c kernel/futex_io.h kernel/futex.h \
    kernel/event/event.h kernel/io/io.h kernel/entity/entity.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(SYS_O): kernel/api/sys.c kernel/api/api.h kernel/crypto/rng/rng.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@


$(STRING_O): mlibc/string.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ITOA_O): mlibc/itoa.s
	@echo "  AS      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(HARDWARE_O): mlibc/hardware.asm
	@echo "  AS      $<"
	@$(AS) -f $(NASM_FORMAT) -g -F dwarf $< -o $@ -D__x86_64__




$(DISK_O): kernel/drivers/disk/disk.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(BIO_O): kernel/drivers/disk/bio.c kernel/drivers/disk/bio.h \
    kernel/drivers/disk/disk.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(BLOCKDEV_O): kernel/drivers/disk/blockdev.c \
    kernel/drivers/disk/blockdev.h kernel/drivers/disk/disk.h \
    kernel/drivers/disk/bio.h kernel/drivers/disk/gpt.h \
    kernel/drivers/fs/nsfs/nsfs.h kernel/drivers/fs/nsfs/format.h \
    kernel/drivers/fs/fat32/fat32.h kernel/api/disk_abi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(GPT_O): kernel/drivers/disk/gpt.c kernel/drivers/disk/gpt.h \
    kernel/drivers/disk/disk.h kernel/drivers/disk/bio.h \
    kernel/drivers/disk/blockdev.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(FAT32_O): kernel/drivers/fs/fat32/fat32.c \
    kernel/drivers/fs/fat32/fat32.h kernel/drivers/disk/disk.h \
    kernel/drivers/disk/bio.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAMDISK_O): kernel/drivers/disk/ramdisk/ramdisk.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@


$(UART_O): kernel/drivers/uart/uart.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(STDIO_O): mlibc/stdio.c mlibc/stdio.h kernel/cm/cm.h \
    kernel/drivers/uart/uart.h kernel/mm/kmem.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KLOG_O): kernel/drivers/log/klog.c kernel/drivers/newbus/newbus.h \
    kernel/entity/entity.h mlibc/stdio.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(TIME_O): kernel/time.c kernel/time.h kernel/cm/cm.h kernel/sync/sync.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ACPI_PM_O): kernel/drivers/timers/acpi_pm.c kernel/drivers/acpi/acpi.h \
    kernel/drivers/newbus/newbus.h kernel/time.h kernel/time/clocksource.h \
    kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CLOCKSOURCE_O): kernel/time/clocksource.c kernel/time/clocksource.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ET_CLOCKSOURCE_O): kernel/time/et_clocksource.c kernel/time.h kernel/time/clocksource.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CMOS_RTC_O): kernel/drivers/rtc/cmos_rtc.c kernel/drivers/rtc/rtc.h kernel/time.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(API_TIME_O): kernel/api/time.c kernel/api/api.h kernel/time.h kernel/time/clocksource.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POWER_STATE_O): kernel/api/power_state.c kernel/api/api.h \
    kernel/drivers/power/power.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(BOOTMEM_O): kernel/bootmem.c kernel/bootmem.h kernel/multiboot.h kernel/multiboot2.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(DISK_IMG):
	@echo "  IMG     $(DISK_IMG)"
	@mkdir -p $(dir $(DISK_IMG))
	@dd if=/dev/zero of=$(DISK_IMG) bs=1M count=512 2>/dev/null

$(NVME_IMG):
	@echo "  IMG     $(NVME_IMG)"
	@mkdir -p $(dir $(NVME_IMG))
	@dd if=/dev/zero of=$(NVME_IMG) bs=1M count=$(NVME_IMG_MB) 2>/dev/null

OVMF ?= /usr/share/ovmf/OVMF.fd

run: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (UEFI)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device i6300esb -watchdog-action reset -smp 2 $(QEMU_MEM_OPTS)

run_ihda: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (UEFI, Intel HDA audio)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device intel-hda -device hda-duplex -device i6300esb -watchdog-action reset -smp 2 $(QEMU_MEM_OPTS)

run_nvme_disk: check_run_tools $(DISK_IMG)
	@echo "  RUN     QEMU (NVMe, disk)"
	@$(QEMU) -drive file=$(DISK_IMG),format=raw,if=none,id=nvme0 -device nvme,drive=nvme0,serial=nvme0,max_ioqpairs=8,msix_qsize=16 -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device i6300esb -watchdog-action reset -smp 2 $(QEMU_MEM_OPTS)

kvm: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU/KVM (UEFI)"
	@$(QEMU) -enable-kvm -cpu host,pmu=on -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device i6300esb -watchdog-action reset -smp 2 $(QEMU_MEM_OPTS)

run_nodis: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (UEFI, terminal)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_NODISPLAY_OPTS) -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

run_bios: check_bios_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (BIOS loader)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -device i6300esb -watchdog-action reset

virtio: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (virtio-gpu, virtio-tablet, virtio-net)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device virtio-gpu-pci -device virtio-tablet-pci -netdev user,id=net0 -device virtio-net-pci,netdev=net0,disable-legacy=on -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

run_usb: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (xHCI USB controller)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device qemu-xhci -device usb-kbd -device usb-mouse -netdev user,id=net0 -device usb-net,netdev=net0 -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

run_usb_ohci: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (OHCI USB controller)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device pci-ohci -device usb-kbd -device usb-mouse -netdev user,id=net0 -device usb-net,netdev=net0 -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

run_nvme: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (NVMe controller)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,if=none,id=nvme0 -device nvme,drive=nvme0,serial=nvme0,max_ioqpairs=8,msix_qsize=16 -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device i6300esb -watchdog-action reset -smp 2 $(QEMU_MEM_OPTS)

virtio_nodis: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (virtio-gpu, virtio-net, terminal)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_NODISPLAY_OPTS) -device virtio-gpu-pci -netdev user,id=net0 -device virtio-net-pci,netdev=net0,disable-legacy=on -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

virtio_udp: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (virtio-net, UDP echo hostfwd :10007 -> :7)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device virtio-gpu-pci -netdev user,id=net0,hostfwd=udp::10007-:7 -device virtio-net-pci,netdev=net0,disable-legacy=on -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

virtio_udp_nodis: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (virtio-net, terminal, UDP echo hostfwd :10007 -> :7)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_NODISPLAY_OPTS) -device virtio-gpu-pci -netdev user,id=net0,hostfwd=udp::10007-:7 -device virtio-net-pci,netdev=net0,disable-legacy=on -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

virtio_tcp: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (virtio-net, TCP echo hostfwd :10007 -> :7)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_GUI_OPTS) -device virtio-gpu-pci -netdev user,id=net0,hostfwd=tcp::10007-:7 -device virtio-net-pci,netdev=net0,disable-legacy=on -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)

virtio_tcp_nodis: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  RUN     QEMU (virtio-net, terminal, TCP echo hostfwd :10007 -> :7)"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) $(QEMU_NODISPLAY_OPTS) -device virtio-gpu-pci -netdev user,id=net0,hostfwd=tcp::10007-:7 -device virtio-net-pci,netdev=net0,disable-legacy=on -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS)
debug: check_run_tools $(ISO_IMAGE) $(DISK_IMG)
	@echo "  DEBUG   QEMU"
	@$(QEMU) -cdrom $(ISO_IMAGE) -drive file=$(DISK_IMG),format=raw,index=0,media=disk -serial stdio -bios $(OVMF) -d int,cpu_reset > debug.txt 2>&1 -no-reboot $(QEMU_GUI_OPTS) -device i6300esb -watchdog-action reset $(QEMU_MEM_OPTS) --smp 2

clean:
	@echo "  CLEAN"
	@rm -f ../bin/*.o ../bin/kernel.bin ../bin/kernel.map \
	    $(KOFO_KSYMTAB_C) $(HELLO_DRIVER_KO) $(HELLO_DRIVER_KOFO) \
	    $(CMSEED_BIN) $(ISO_IMAGE) $(DISK_IMG)
	@rm -rf $(BIOS_BUILD_DIR) $(UEFI_BUILD_DIR)

$(EVENT_POLL_O): kernel/event/poll.c kernel/event/poll.h kernel/event/event.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_POLL_FILTER_O): kernel/event/filter_poll.c kernel/event/poll.h \
    kernel/event/event.h kernel/drivers/fs/vfs/vfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_EPOLL_O): kernel/api/posix/epoll/epoll.c \
    kernel/api/posix/epoll/epoll.h kernel/event/event.h kernel/event/poll.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_DESCRIPTOR_O): kernel/api/posix/descriptor.c \
    kernel/api/posix/posix.h kernel/api/posix/epoll/epoll.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_READINESS_O): kernel/api/posix/readiness.c kernel/api/posix/posix.h \
    kernel/event/event.h kernel/event/poll.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVENT_IO_O): kernel/event/filter_io.c kernel/event/event.h \
    kernel/api/api.h kernel/drivers/fs/vfs/vfs.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_CORE_O): kernel/io/io.c kernel/io/io.h kernel/api/api.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_STREAM_O): kernel/io/stream.c kernel/io/stream.h kernel/io/io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_PIPE_O): kernel/io/pipe.c kernel/io/pipe.h kernel/io/stream.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_PROVIDERS_O): kernel/io/providers.c kernel/io/io.h kernel/io/pipe.h \
    kernel/futex_io.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_UIO_O): kernel/io/uio.c kernel/io/uio.h kernel/useraddr.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_USER_O): kernel/io/user.c kernel/io/io.h kernel/api/io_abi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_STANDARD_O): kernel/io/standard.c kernel/io/io.h kernel/process.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(IO_REQUEST_O): kernel/io/request.c kernel/io/io.h kernel/thread.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CON_PROVIDER_O): kernel/console/con.c kernel/console/con.h \
    kernel/console/termios.h kernel/api/con_abi.h kernel/io/stream.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(CON_TERMIOS_O): kernel/console/termios.c kernel/console/termios.h \
    kernel/api/con_abi.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(POSIX_IO_ENTITY_O): kernel/api/posix/io_entity.c \
    kernel/api/posix/io_entity.h kernel/io/io.h kernel/console/con.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_GUI_O): kernel/drivers/video/drm/rapi/kernel_ui.c kernel/drivers/video/drm/rapi/kernel_ui.h kernel/drivers/video/drm/rapi/rapi.h \
	kernel/drivers/input/input.h kernel/drivers/keyboard/keyboard.h \
	mlibc/stdio.h kernel/io/io.h kernel/event/event.h kernel/process.h \
	kernel/sync/sync.h kernel/drivers/timer.h kernel/apc.h \
	kernel/drivers/newbus/newbus.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_GUI_SCANF_O): kernel/drivers/video/drm/rapi/scanf.c kernel/drivers/video/drm/rapi/kernel_ui.h mlibc/stdio.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAPI_SURFACE_O): kernel/drivers/video/drm/rapi/surface.c $(RAPI_HEADERS) mlibc/mlibc.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAPI_DRAW_O): kernel/drivers/video/drm/rapi/draw.c $(RAPI_HEADERS) mlibc/mlibc.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAPI_TEXT_O): kernel/drivers/video/drm/rapi/text.c $(RAPI_HEADERS) \
	kernel/drivers/video/font.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAPI_LAYOUT_O): kernel/drivers/video/drm/rapi/layout.c $(RAPI_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAPI_WIDGETS_O): kernel/drivers/video/drm/rapi/widgets.c $(RAPI_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(RAPI_DISPLAY_O): kernel/drivers/video/drm/rapi/display.c $(RAPI_HEADERS) \
	kernel/drivers/video/evr/evr.h kernel/drivers/video/drm/auth.h \
	kernel/drivers/video/drm/drm.h kernel/drivers/video/drm/gem.h \
	kernel/drivers/video/drm/kms/crtc.h kernel/drivers/video/drm/kms/plane.h \
	kernel/drivers/video/drm/kms/framebuffer.h kernel/mm/vm/pmap.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(EVR_O): kernel/drivers/video/evr/evr.c kernel/drivers/video/evr/evr.h \
	kernel/drivers/newbus/newbus.h kernel/multiboot.h kernel/multiboot2.h \
	kernel/mm/vm/pmap.h mlibc/mlibc.h mlibc/stdio.h
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@
