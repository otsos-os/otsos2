TARGET ?= x86_64-elf
CC = clang
LD = ld.lld
SIZE = llvm-size

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fno-pic -fno-stack-protector -nostdlib -nostdinc \
          -fno-builtin -O0 -Wall -Wextra

LDFLAGS ?= -m elf_x86_64 -T ../init/linker.ld --oformat=elf64-x86-64 -nostdlib

YES_BIN = yes
YES_OBJS = yes.o

FETCH_BIN = fetch
FETCH_OBJS = fetch.o

DCERTS_BIN = dcerts
DCERTS_OBJS = dcerts.o

SHELL_BIN = sh
SHELL_OBJS = shell.o

OVEN_BIN = oven
OVEN_OBJS = oven.o

CURSORD_BIN = demons/cursord
CURSORD_OBJS = demons/cursord.o

POWERD_BIN = demons/powerd
POWERD_OBJS = demons/powerd.o

SRAPI_DEMO_BIN = srapi_demo
SRAPI_DEMO_OBJS = srapi_demo.o

SHMTEST_BIN = shmtest
SHMTEST_OBJS = shmtest.o

UDP_ECHO_BIN = udp_echo
UDP_ECHO_OBJS = udp_echo.o
TCP_ECHO_BIN = tcp_echo
TCP_ECHO_OBJS = tcp_echo.o
SEND_BIN = send
SEND_OBJS = send.o
SSHOT_BIN = sshot/sshot
SSHOT_OBJS = sshot/main.o

SSH_BIN = ssh/ssh
SSH_OBJS = ssh/main.o
DHCPC_BIN = dhcpc
DHCPC_OBJS = dhcpc.o
DHCPD_BIN = demons/dhcpd
DHCPD_OBJS = demons/dhcpd.o
X4SPROTD_BIN = demons/x4sprotd/x4sprotd

POSIX_HELLO_BIN = posix_hello
POSIX_HELLO_OBJS = posix_hello.o

YABOX_DIR = yabox
REGEDIT_DIR = regedit
REGEDIT_BIN = $(REGEDIT_DIR)/regedit
INSTALL_DIR = install
INSTALL_BIN = $(INSTALL_DIR)/install
PACKAGES_DIR = packages
DPKG_DEB_BIN = $(PACKAGES_DIR)/dpkg-deb
APT_CACHE_BIN = $(PACKAGES_DIR)/apt-cache
APT_BIN = $(PACKAGES_DIR)/apt
TOOLCHAIN_AS_DIR = toolchain/as
TOOLCHAIN_AS_BIN = $(TOOLCHAIN_AS_DIR)/as
TOOLCHAIN_LD_DIR = toolchain/ld
TOOLCHAIN_LD_BIN = $(TOOLCHAIN_LD_DIR)/ld

MUSL_DIR = ../libc/musl
MUSL_LIBC = $(MUSL_DIR)/lib/libc.a
MUSL_CRT1 = $(MUSL_DIR)/lib/crt1.o
NATIVE_DIR = ../libc/native
LIBSRAPI_DIR = ../libc/LibSRAPI
LIBHTML_DIR = ../libc/LibHtml
LIBG_DIR = ../libc/LibG
LIBGAME_DIR = ../libc/LibGame
LIBDESKTOP_DIR = ../libc/LibDesktop
LIBFM_DIR = ../libc/LibFM
LIBSVG_DIR = ../libc/LibSVG
LIBCSS_DIR = ../libc/LibCSS
LIBJS_DIR = ../libc/LibJS
LIBIMAGE_DIR = ../libc/LibImage
LIBTTF_DIR = ../libc/LibTTF
LIBARCHIVE_DIR = ../libc/LibArchive
LIBELF_DIR = ../libc/LibELF
LIBEMIT_DIR = ../libc/LibEmit
LIBSSH_DIR = ../libc/LibSSH
LIBCRYPTO_DIR = ../libc/LibCrypto
LIBTLS_DIR = ../libc/LibTLS
LIBDNS_DIR = ../libc/LibDNS
LIBOPENPGP_DIR = ../libc/LibOpenPGP
LIBMTPROTO_DIR = ../libc/LibMTProto
LIBDISK_DIR = ../libc/LibDisk
SPROT_DIR = GUI/sprot
SWM_DIR = GUI/swm
BROWSER_DIR = GUI/browser
BROWSER_BIN = $(BROWSER_DIR)/browser
FM_DIR = GUI/fm
FM_BIN = $(FM_DIR)/fm
PV_DIR = GUI/pv
PV_BIN = $(PV_DIR)/pv
NOTEPAD_DIR = GUI/notepad
NOTEPAD_BIN = $(NOTEPAD_DIR)/notepad
SETTINGS_DIR = GUI/settings
SETTINGS_BIN = $(SETTINGS_DIR)/settings
ABOUT_DIR = GUI/about
ABOUT_BIN = $(ABOUT_DIR)/about
TCLIENT_DIR = tclient
TCLIENT_BIN = $(TCLIENT_DIR)/tclient
NATIVE_LIBC = $(NATIVE_DIR)/lib/libc.a
NATIVE_SO = $(NATIVE_DIR)/lib/native.so
NATIVE_CRT0 = $(NATIVE_DIR)/lib/crt0.o
NATIVE_HDR = $(wildcard $(NATIVE_DIR)/include/*.h) \
             ../src/kernel/api/io_abi.h ../src/kernel/api/con_abi.h
LIBSRAPI = $(LIBSRAPI_DIR)/lib/libsrapi.a
LIBG = $(LIBG_DIR)/lib/libg.a
LIBGAME = $(LIBGAME_DIR)/lib/game.so
LIBDESKTOP = $(LIBDESKTOP_DIR)/lib/libdesktop.a
LIBFM = $(LIBFM_DIR)/lib/fm.so
LIBSVG = $(LIBSVG_DIR)/lib/libsvg.a
LIBCSS = $(LIBCSS_DIR)/lib/libcss.a
LIBJS = $(LIBJS_DIR)/lib/libjs.a
LIBIMAGE = $(LIBIMAGE_DIR)/lib/libimage.a
LIBTTF = $(LIBTTF_DIR)/lib/libttf.a
LIBARCHIVE = $(LIBARCHIVE_DIR)/lib/libarchive.a
LIBHTML = $(LIBHTML_DIR)/lib/libhtml.a
LIBAS = $(TOOLCHAIN_AS_DIR)/lib/libas.a
LIBELF = $(LIBELF_DIR)/lib/libelf.a
LIBEMIT = $(LIBEMIT_DIR)/lib/libemit.a
LIBSSH = $(LIBSSH_DIR)/lib/libssh.a
LIBCRYPTO = $(LIBCRYPTO_DIR)/lib/libcrypto.a
LIBTLS = $(LIBTLS_DIR)/lib/libtls.a
LIBDNS = $(LIBDNS_DIR)/lib/libdns.a
LIBOPENPGP = $(LIBOPENPGP_DIR)/lib/libopenpgp.a
LIBMTPROTO = $(LIBMTPROTO_DIR)/lib/libmtproto.a
LIBSPROT = $(SPROT_DIR)/lib/libsprot.a
SWM_BIN = $(SWM_DIR)/swm
DE_BIN = $(SWM_DIR)/de
TERM_BIN = GUI/term
TERM_OBJS = GUI/term.o
NATIVE_DYN_LDFLAGS = -m elf_x86_64 -pie --oformat=elf64-x86-64 \
                     -nostdlib -dynamic-linker /usr/lib/drld \
                     --export-dynamic
MUSL_TEST_BIN = musl_test
MUSL_TEST_OBJS = musl_test.o
LIBC_ENABLED ?= true

ifeq ($(LIBC_ENABLED),true)
ALL_TARGETS = $(YES_BIN) $(FETCH_BIN) $(SHELL_BIN) $(OVEN_BIN) $(CURSORD_BIN) $(POWERD_BIN) $(SRAPI_DEMO_BIN) $(SWM_BIN) $(DE_BIN) $(TERM_BIN) $(BROWSER_BIN) $(FM_BIN) $(PV_BIN) $(NOTEPAD_BIN) $(TCLIENT_BIN) $(SHMTEST_BIN) $(UDP_ECHO_BIN) $(TCP_ECHO_BIN) $(SEND_BIN) $(SSH_BIN) $(DHCPC_BIN) $(DHCPD_BIN) $(POSIX_HELLO_BIN) yabox $(REGEDIT_BIN) $(INSTALL_BIN) $(TOOLCHAIN_AS_BIN) $(TOOLCHAIN_LD_BIN) $(MUSL_TEST_BIN)
else
ALL_TARGETS = $(YES_BIN) $(FETCH_BIN) $(SHELL_BIN) $(OVEN_BIN) $(CURSORD_BIN) $(POWERD_BIN) $(SRAPI_DEMO_BIN) $(SWM_BIN) $(DE_BIN) $(TERM_BIN) $(BROWSER_BIN) $(FM_BIN) $(PV_BIN) $(NOTEPAD_BIN) $(TCLIENT_BIN) $(SHMTEST_BIN) $(UDP_ECHO_BIN) $(TCP_ECHO_BIN) $(SEND_BIN) $(SSH_BIN) $(DHCPC_BIN) $(DHCPD_BIN) $(POSIX_HELLO_BIN) yabox $(REGEDIT_BIN) $(INSTALL_BIN) $(TOOLCHAIN_AS_BIN) $(TOOLCHAIN_LD_BIN)
endif

all: $(ALL_TARGETS) $(X4SPROTD_BIN) $(DCERTS_BIN) $(SETTINGS_BIN) $(ABOUT_BIN) $(DPKG_DEB_BIN) \
	$(APT_CACHE_BIN) $(APT_BIN) $(SSHOT_BIN) games

.PHONY: games game-libraries
game-libraries: export CC := $(CC)
game-libraries: export LD := $(LD)
game-libraries: $(NATIVE_CRT0) $(NATIVE_SO) $(LIBG) $(LIBTTF) $(LIBSVG) \
    $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) \
    $(LIBELF) $(LIBEMIT)

$(LIBGAME): game-libraries
	@$(MAKE) -C $(LIBGAME_DIR) lib/game.so

games: $(LIBGAME)
	@$(MAKE) -C games binaries

.PHONY: $(X4SPROTD_BIN)
$(X4SPROTD_BIN): $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBSRAPI)
	@$(MAKE) -C demons/x4sprotd

.PHONY: $(SETTINGS_BIN) $(ABOUT_BIN)
$(SETTINGS_BIN) $(ABOUT_BIN):
	@$(MAKE) -C $(dir $@)

$(LIBDESKTOP): $(NATIVE_SO) FORCE
	@$(MAKE) -C $(LIBDESKTOP_DIR)

$(LIBFM): $(LIBDESKTOP) $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) \
    $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(NATIVE_SO) FORCE
	@echo "  MAKE    LibFM"
	@$(MAKE) -C $(LIBFM_DIR)

$(FM_BIN) $(PV_BIN) $(NOTEPAD_BIN) $(TCLIENT_BIN): $(LIBFM) $(LIBDESKTOP)

$(YES_BIN): $(NATIVE_CRT0) $(YES_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(YES_OBJS) $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(FETCH_BIN): $(NATIVE_CRT0) $(FETCH_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(FETCH_OBJS) $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

.PHONY: native-runtime
$(NATIVE_LIBC) $(NATIVE_SO) $(NATIVE_CRT0): native-runtime

native-runtime:
	@echo "  MAKE    native libc"
	@$(MAKE) -C $(NATIVE_DIR)

$(LIBSRAPI): FORCE
	@echo "  MAKE    LibSRAPI"
	@$(MAKE) -C $(LIBSRAPI_DIR)

$(LIBSVG): FORCE
	@echo "  MAKE    LibSVG"
	@$(MAKE) -C $(LIBSVG_DIR)

$(LIBCSS): FORCE
	@echo "  MAKE    LibCSS"
	@$(MAKE) -C $(LIBCSS_DIR)

$(LIBJS): FORCE
	@echo "  MAKE    LibJS"
	@$(MAKE) -C $(LIBJS_DIR)

$(LIBARCHIVE): FORCE
	@echo "  MAKE    LibArchive"
	@$(MAKE) -C $(LIBARCHIVE_DIR)

$(LIBIMAGE): $(LIBARCHIVE) FORCE
	@echo "  MAKE    LibImage"
	@$(MAKE) -C $(LIBIMAGE_DIR)

$(LIBTTF): FORCE
	@echo "  MAKE    LibTTF"
	@$(MAKE) -C $(LIBTTF_DIR)

$(LIBG): $(LIBSRAPI) $(LIBSVG) $(LIBIMAGE) $(LIBTTF) FORCE
	@echo "  MAKE    LibG"
	@$(MAKE) -C $(LIBG_DIR)

$(LIBHTML): $(LIBCSS) $(LIBG) $(LIBSRAPI) FORCE
	@echo "  MAKE    LibHtml"
	@$(MAKE) -C $(LIBHTML_DIR)

$(LIBSPROT): FORCE
	@echo "  MAKE    Sprot"
	@$(MAKE) -C $(SPROT_DIR)

$(LIBAS): FORCE
	@echo "  MAKE    progs/toolchain/as"
	@$(MAKE) -C $(TOOLCHAIN_AS_DIR) lib/libas.a

$(LIBELF): FORCE
	@echo "  MAKE    LibELF"
	@$(MAKE) -C $(LIBELF_DIR)

$(LIBEMIT): FORCE
	@echo "  MAKE    LibEmit"
	@$(MAKE) -C $(LIBEMIT_DIR)

$(LIBCRYPTO): FORCE
	@echo "  MAKE    LibCrypto"
	@$(MAKE) -C $(LIBCRYPTO_DIR)

$(LIBTLS): $(LIBCRYPTO) FORCE
	@echo "  MAKE    LibTLS"
	@$(MAKE) -C $(LIBTLS_DIR)

$(LIBDNS): FORCE
	@echo "  MAKE    LibDNS"
	@$(MAKE) -C $(LIBDNS_DIR)

$(LIBOPENPGP): $(LIBCRYPTO) FORCE
	@echo "  MAKE    LibOpenPGP"
	@$(MAKE) -C $(LIBOPENPGP_DIR)

$(DCERTS_BIN): $(NATIVE_CRT0) $(DCERTS_OBJS) $(LIBOPENPGP) $(LIBTLS) \
    $(LIBDNS) $(LIBCRYPTO) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(DCERTS_OBJS) \
	    $(LIBOPENPGP) $(LIBTLS) $(LIBDNS) $(LIBCRYPTO) $(NATIVE_SO) \
	    -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(LIBSSH): $(LIBCRYPTO) FORCE
	@echo "  MAKE    LibSSH"
	@$(MAKE) -C $(LIBSSH_DIR)

$(LIBMTPROTO): $(LIBCRYPTO) $(LIBARCHIVE) FORCE
	@echo "  MAKE    LibMTProto"
	@$(MAKE) -C $(LIBMTPROTO_DIR)

$(SHELL_BIN): $(NATIVE_CRT0) $(SHELL_OBJS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(SHELL_OBJS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(OVEN_BIN): $(NATIVE_CRT0) $(OVEN_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(OVEN_OBJS) $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(CURSORD_BIN): $(NATIVE_CRT0) $(CURSORD_OBJS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(CURSORD_OBJS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(POWERD_BIN): $(NATIVE_CRT0) $(POWERD_OBJS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(POWERD_OBJS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(SRAPI_DEMO_BIN): $(NATIVE_CRT0) $(SRAPI_DEMO_OBJS) $(LIBG) $(LIBTTF) \
    $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) \
    $(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(SRAPI_DEMO_OBJS) \
	    $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) \
	    $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

.PHONY: $(SWM_BIN) $(DE_BIN)
$(SWM_BIN) $(DE_BIN): $(NATIVE_CRT0) $(NATIVE_SO) $(LIBSPROT) \
    $(LIBSRAPI) $(LIBG) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE)
	@echo "  MAKE    progs/GUI/swm"
	@$(MAKE) -C $(SWM_DIR) $(notdir $@)

$(SHMTEST_BIN): $(NATIVE_CRT0) $(SHMTEST_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(SHMTEST_OBJS) $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(UDP_ECHO_BIN): $(NATIVE_CRT0) $(UDP_ECHO_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(UDP_ECHO_OBJS) \
	    $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(TCP_ECHO_BIN): $(NATIVE_CRT0) $(TCP_ECHO_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(TCP_ECHO_OBJS) \
	    $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(SEND_BIN): $(NATIVE_CRT0) $(SEND_OBJS) $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(SEND_OBJS) \
	    $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(SSHOT_BIN): $(NATIVE_CRT0) $(SSHOT_OBJS) $(LIBIMAGE) $(LIBARCHIVE) \
    $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(SSHOT_OBJS) \
	    $(LIBIMAGE) $(LIBARCHIVE) $(NATIVE_SO) -o $@
	@$(SIZE) $@

$(SSH_BIN): $(NATIVE_CRT0) $(SSH_OBJS) $(LIBSSH) $(LIBCRYPTO) \
    $(NATIVE_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(SSH_OBJS) $(LIBSSH) \
	    $(LIBCRYPTO) $(NATIVE_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(DHCPC_BIN): $(NATIVE_CRT0) $(DHCPC_OBJS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(DHCPC_OBJS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(DHCPD_BIN): $(NATIVE_CRT0) $(DHCPD_OBJS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(DHCPD_OBJS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(POSIX_HELLO_BIN): $(POSIX_HELLO_OBJS)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(POSIX_HELLO_OBJS) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

yabox: $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/yabox"
	@$(MAKE) -C $(YABOX_DIR)

.PHONY: $(REGEDIT_BIN)
$(REGEDIT_BIN): $(NATIVE_CRT0) $(NATIVE_SO) $(LIBG) $(LIBSVG) $(LIBSPROT) \
    $(LIBTTF) $(LIBIMAGE) $(LIBARCHIVE) $(LIBSRAPI) \
    $(LIBAS) $(LIBELF) $(LIBEMIT)
	@echo "  MAKE    progs/regedit"
	@$(MAKE) -C $(REGEDIT_DIR)

.PHONY: $(INSTALL_BIN)
$(INSTALL_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/install"
	@$(MAKE) -C $(INSTALL_DIR)

.PHONY: $(TOOLCHAIN_AS_BIN)
.PHONY: packages-programs
$(DPKG_DEB_BIN) $(APT_CACHE_BIN) $(APT_BIN): packages-programs

packages-programs: $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/packages"
	@$(MAKE) -C $(PACKAGES_DIR)

$(TOOLCHAIN_AS_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/toolchain/as"
	@$(MAKE) -C $(TOOLCHAIN_AS_DIR)

.PHONY: $(TOOLCHAIN_LD_BIN)
$(TOOLCHAIN_LD_BIN): $(NATIVE_CRT0) $(NATIVE_SO)
	@echo "  MAKE    progs/toolchain/ld"
	@$(MAKE) -C $(TOOLCHAIN_LD_DIR)

$(MUSL_LIBC):
	@echo "  MAKE    musl libc"
	@$(MAKE) -C $(MUSL_DIR)

$(MUSL_CRT1): $(MUSL_LIBC)
	@true

$(MUSL_TEST_BIN): $(MUSL_CRT1) $(MUSL_TEST_OBJS) $(MUSL_LIBC)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(MUSL_CRT1) $(MUSL_TEST_OBJS) $(MUSL_LIBC) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

%.o: %.c
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

yes.o fetch.o shmtest.o: %.o: %.c $(NATIVE_HDR)
	@echo "  CC      $< (native I/O)"
	@$(CC) $(CFLAGS) -I$(NATIVE_DIR)/include -c $< -o $@

oven.o: oven.c $(NATIVE_HDR)
	@echo "  CC      $< (native ABI)"
	@$(CC) $(CFLAGS) -I$(NATIVE_DIR)/include -c $< -o $@

shell.o: shell.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include -c $< -o $@

udp_echo.o: udp_echo.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -I$(NATIVE_DIR)/include -c $< -o $@

tcp_echo.o: tcp_echo.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -I$(NATIVE_DIR)/include -c $< -o $@

send.o: send.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -I$(NATIVE_DIR)/include -c $< -o $@

sshot/main.o: sshot/main.c Makefile $(NATIVE_HDR) \
    $(LIBIMAGE_DIR)/include/libimage.h
	@echo "  CC      $< (LibImage)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include \
	    -I$(LIBIMAGE_DIR)/include -c $< -o $@

ssh/main.o: ssh/main.c $(NATIVE_HDR) $(LIBSSH_DIR)/include/libssh.h \
    $(LIBCRYPTO_DIR)/include/libcrypto.h
	@echo "  CC      $< (LibSSH)"
	@$(CC) $(CFLAGS) -I$(NATIVE_DIR)/include \
	    -I$(LIBSSH_DIR)/include -I$(LIBCRYPTO_DIR)/include \
	    -c $< -o $@

dcerts.o: dcerts.c $(NATIVE_HDR) $(LIBCRYPTO_DIR)/include/libcrypto.h \
    $(LIBTLS_DIR)/include/libtls.h $(LIBDNS_DIR)/include/libdns.h \
    $(LIBOPENPGP_DIR)/include/openpgp.h
	@echo "  CC      $< (standalone certificate installer)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include \
	    -I$(LIBCRYPTO_DIR)/include -I$(LIBTLS_DIR)/include \
	    -I$(LIBDNS_DIR)/include -I$(LIBOPENPGP_DIR)/include \
	    -c $< -o $@

dhcpc.o: dhcpc.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include -c $< -o $@

demons/dhcpd.o: demons/dhcpd.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include -c $< -o $@

demons/cursord.o: demons/cursord.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include -c $< -o $@

demons/powerd.o: demons/powerd.c $(NATIVE_HDR)
	@echo "  CC      $< (native libc)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include -c $< -o $@

srapi_demo.o: srapi_demo.c $(NATIVE_HDR) $(LIBSRAPI_DIR)/include/srapi.h \
    $(LIBG_DIR)/include/libg.h $(LIBG_DIR)/include/font.h
	@echo "  CC       $< (LibSRAPI/LibG)"
	@$(CC) $(CFLAGS) -fPIE -I$(NATIVE_DIR)/include \
	    -I$(LIBSRAPI_DIR)/include -I$(LIBG_DIR)/include \
	    -I$(LIBSVG_DIR)/include \
	    -c $< -o $@

GUI/term.o: GUI/term.c $(NATIVE_HDR) $(LIBSRAPI_DIR)/include/srapi.h \
    $(LIBG_DIR)/include/libg.h $(SPROT_DIR)/include/sprot/client.h \
    $(SPROT_DIR)/include/sprot/sprot.h
	@echo "  CC       $< (GUI terminal)"
	@$(CC) $(CFLAGS) -fPIE -Iinclude -I$(NATIVE_DIR)/include \
	    -I$(LIBSRAPI_DIR)/include -I$(LIBG_DIR)/include \
	    -I$(LIBSVG_DIR)/include -I$(SPROT_DIR)/include \
	    -c $< -o $@

$(TERM_BIN): $(NATIVE_CRT0) $(TERM_OBJS) $(LIBG) $(LIBTTF) $(LIBSVG) \
    $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) \
    $(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(TERM_OBJS) \
	    $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) \
	    $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(BROWSER_BIN): $(LIBHTML) $(LIBCSS) $(LIBJS) $(LIBG) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) $(LIBTLS) $(NATIVE_SO) $(NATIVE_CRT0) FORCE
	@echo "  MAKE    browser"
	@$(MAKE) -C $(BROWSER_DIR)

$(TCLIENT_BIN): $(LIBMTPROTO) $(LIBCRYPTO) $(LIBARCHIVE) $(LIBG) $(LIBSVG) $(LIBIMAGE) $(LIBSPROT) $(LIBSRAPI) $(NATIVE_SO) $(NATIVE_CRT0) FORCE
	@echo "  MAKE    tclient"
	@$(MAKE) -C $(TCLIENT_DIR)

$(FM_BIN): $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO) $(NATIVE_CRT0) FORCE
	@echo "  MAKE    fm"
	@$(MAKE) -C $(FM_DIR)

$(PV_BIN): $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO) $(NATIVE_CRT0) FORCE
	@echo "  MAKE    pv"
	@$(MAKE) -C $(PV_DIR)

$(NOTEPAD_BIN): $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO) $(NATIVE_CRT0) FORCE
	@echo "  MAKE    notepad"
	@$(MAKE) -C $(NOTEPAD_DIR)

musl_test.o: musl_test.c
	@echo "  CC      $< (musl)"
	@$(CC) $(TARGET_CFLAGS) -O2 -g -fno-pic -fno-stack-protector \
	    -I$(MUSL_DIR)/arch/x86_64 -I$(MUSL_DIR)/arch/generic \
	    -I$(MUSL_DIR)/obj/include -I$(MUSL_DIR)/include -c $< -o $@

clean:
	rm -f $(YES_OBJS) $(YES_BIN) $(FETCH_OBJS) $(FETCH_BIN) \
	    $(DCERTS_OBJS) $(DCERTS_BIN) $(SHELL_OBJS) $(SHELL_BIN) \
	    $(OVEN_OBJS) $(OVEN_BIN) $(CURSORD_OBJS) $(CURSORD_BIN) \
	    $(POWERD_OBJS) $(POWERD_BIN) $(SRAPI_DEMO_OBJS) \
	    $(SRAPI_DEMO_BIN) $(TERM_OBJS) $(TERM_BIN) $(SHMTEST_OBJS) \
	    $(SHMTEST_BIN) $(UDP_ECHO_OBJS) $(UDP_ECHO_BIN) \
	    $(TCP_ECHO_OBJS) $(TCP_ECHO_BIN) $(SEND_OBJS) $(SEND_BIN) \
	    $(SSHOT_OBJS) $(SSHOT_BIN) \
	    $(SSH_OBJS) $(SSH_BIN) $(DHCPC_OBJS) $(DHCPC_BIN) \
	    $(DHCPD_OBJS) $(DHCPD_BIN) $(POSIX_HELLO_OBJS) \
	    $(POSIX_HELLO_BIN) $(MUSL_TEST_OBJS) $(MUSL_TEST_BIN)
	$(MAKE) -C $(YABOX_DIR) clean
	$(MAKE) -C $(REGEDIT_DIR) clean
	$(MAKE) -C $(INSTALL_DIR) clean
	$(MAKE) -C $(LIBDISK_DIR) clean
	$(MAKE) -C $(TOOLCHAIN_AS_DIR) clean
	$(MAKE) -C $(TOOLCHAIN_LD_DIR) clean
	$(MAKE) -C $(LIBSRAPI_DIR) clean
	$(MAKE) -C $(LIBSVG_DIR) clean
	$(MAKE) -C $(LIBCSS_DIR) clean
	$(MAKE) -C $(LIBJS_DIR) clean
	$(MAKE) -C $(LIBIMAGE_DIR) clean
	$(MAKE) -C $(LIBARCHIVE_DIR) clean
	$(MAKE) -C $(LIBG_DIR) clean
	$(MAKE) -C $(LIBGAME_DIR) clean
	$(MAKE) -C games clean
	$(MAKE) -C $(LIBHTML_DIR) clean
	$(MAKE) -C $(LIBTLS_DIR) clean
	$(MAKE) -C $(SWM_DIR) clean
	$(MAKE) -C $(BROWSER_DIR) clean
	$(MAKE) -C $(FM_DIR) clean
	$(MAKE) -C $(PV_DIR) clean
	$(MAKE) -C $(NOTEPAD_DIR) clean

.PHONY: all clean yabox FORCE
