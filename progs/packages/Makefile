TARGET ?= x86_64-elf
CC = clang
LD = ld.lld

ROOT = ../..
NATIVE = $(ROOT)/libc/native
PKG = $(ROOT)/libc/LibPkg
ARCHIVE = $(ROOT)/libc/LibArchive
CRYPTO = $(ROOT)/libc/LibCrypto
OPENPGP = $(ROOT)/libc/LibOpenPGP
TLS = $(ROOT)/libc/LibTLS
DNS = $(ROOT)/libc/LibDNS
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -Werror -MMD -MP \
	-Iinclude -I$(PKG)/include -I$(ARCHIVE)/include -I$(CRYPTO)/include \
	-I$(OPENPGP)/include -I$(TLS)/include -I$(DNS)/include \
	-I$(NATIVE)/include
LDFLAGS ?= -m elf_x86_64 -pie --oformat=elf64-x86-64 -nostdlib \
	-dynamic-linker /usr/lib/drld --export-dynamic

CRT0 = $(NATIVE)/lib/crt0.o
RUNTIME = $(NATIVE)/lib/native.so
LIBS = $(PKG)/lib/libpkg.a $(ARCHIVE)/lib/libarchive.a \
	$(OPENPGP)/lib/libopenpgp.a $(TLS)/lib/libtls.a \
	$(DNS)/lib/libdns.a $(CRYPTO)/lib/libcrypto.a
DEB_OBJ = build/src/dpkg_deb.o build/src/file.o
CACHE_OBJ = build/src/apt_cache.o build/src/catalogue.o build/src/config.o \
	build/src/file.o build/src/release.o
APT_OBJ = build/src/apt.o build/src/apply.o build/src/archive.o \
	build/src/catalogue.o \
	build/src/config.o \
	build/src/fetch.o build/src/file.o build/src/http.o build/src/plan.o \
	build/src/query.o \
	build/src/release.o build/src/state.o build/src/transport.o \
	build/src/trust.o build/src/update.o
OBJ = $(sort $(DEB_OBJ) $(CACHE_OBJ) $(APT_OBJ))

.PHONY: all clean FORCE
all: dpkg-deb apt-cache apt

$(CRT0) $(RUNTIME): FORCE
	@$(MAKE) -s --no-print-directory -C $(NATIVE)

$(PKG)/lib/libpkg.a: FORCE
	@$(MAKE) -s --no-print-directory -C $(PKG)

$(ARCHIVE)/lib/libarchive.a: FORCE
	@$(MAKE) -s --no-print-directory -C $(ARCHIVE) CC=$(CC) AR=llvm-ar

$(CRYPTO)/lib/libcrypto.a: FORCE
	@$(MAKE) -s --no-print-directory -C $(CRYPTO) CC=$(CC) AR=llvm-ar

$(OPENPGP)/lib/libopenpgp.a: FORCE
	@$(MAKE) -s --no-print-directory -C $(OPENPGP) CC=$(CC) AR=llvm-ar

$(TLS)/lib/libtls.a: FORCE
	@$(MAKE) -s --no-print-directory -C $(TLS) CC=$(CC) AR=llvm-ar

$(DNS)/lib/libdns.a: FORCE
	@$(MAKE) -s --no-print-directory -C $(DNS) CC=$(CC) AR=llvm-ar

dpkg-deb: $(CRT0) $(DEB_OBJ) $(LIBS) $(RUNTIME)
	@echo "  LD       $@"
	@$(LD) $(LDFLAGS) $(CRT0) $(DEB_OBJ) $(LIBS) $(RUNTIME) -o $@

apt-cache: $(CRT0) $(CACHE_OBJ) $(LIBS) $(RUNTIME)
	@echo "  LD       $@"
	@$(LD) $(LDFLAGS) $(CRT0) $(CACHE_OBJ) $(LIBS) $(RUNTIME) -o $@

apt: $(CRT0) $(APT_OBJ) $(LIBS) $(RUNTIME)
	@echo "  LD       $@"
	@$(LD) $(LDFLAGS) $(CRT0) $(APT_OBJ) $(LIBS) $(RUNTIME) -o $@

build/%.o: %.c Makefile
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -rf build
	rm -f dpkg-deb apt-cache apt

FORCE:
