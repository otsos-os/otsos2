# Shared build rules for native applications hosted by LibG XML windows.
TARGET ?= x86_64-elf
CC = clang
LD = ld.lld
SIZE = llvm-size
ROOT ?= ../../..
NATIVE_DIR = $(ROOT)/libc/native
LIBG_DIR = $(ROOT)/libc/LibG
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBTTF_DIR = $(ROOT)/libc/LibTTF
LIBIMAGE_DIR = $(ROOT)/libc/LibImage
LIBARCHIVE_DIR = $(ROOT)/libc/LibArchive
LIBDESKTOP_DIR = $(ROOT)/libc/LibDesktop
SPROT_DIR = $(ROOT)/progs/GUI/sprot
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
LIBAS_DIR = $(ROOT)/progs/toolchain/as
LIBELF_DIR = $(ROOT)/libc/LibELF
LIBEMIT_DIR = $(ROOT)/libc/LibEmit

CFLAGS ?= --target=$(TARGET) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -MMD -MP \
	-Iinclude -I$(NATIVE_DIR)/include -I$(LIBG_DIR)/include \
	-I$(LIBSVG_DIR)/include -I$(LIBSRAPI_DIR)/include \
	-I$(LIBTTF_DIR)/include -I$(LIBDESKTOP_DIR)/include
LDFLAGS ?= -m elf_x86_64 -pie --oformat=elf64-x86-64 -nostdlib \
	-dynamic-linker /usr/lib/drld --export-dynamic
CRT = $(NATIVE_DIR)/lib/crt0.o
NATIVE = $(NATIVE_DIR)/lib/native.so
LIBS = $(LIBDESKTOP_DIR)/lib/libdesktop.a $(LIBG_DIR)/lib/libg.a \
	$(LIBTTF_DIR)/lib/libttf.a $(LIBSVG_DIR)/lib/libsvg.a \
	$(LIBIMAGE_DIR)/lib/libimage.a $(LIBARCHIVE_DIR)/lib/libarchive.a \
	$(SPROT_DIR)/lib/libsprot.a $(LIBSRAPI_DIR)/lib/libsrapi.a \
	$(LIBAS_DIR)/lib/libas.a $(LIBELF_DIR)/lib/libelf.a \
	$(LIBEMIT_DIR)/lib/libemit.a
OBJ = $(SRC:src/%.c=build/%.o)
LIBDIRS = $(NATIVE_DIR) $(LIBSRAPI_DIR) $(LIBSVG_DIR) $(LIBTTF_DIR) \
	$(LIBIMAGE_DIR) $(LIBARCHIVE_DIR) $(LIBG_DIR) $(LIBDESKTOP_DIR) \
	$(SPROT_DIR) $(LIBAS_DIR) $(LIBELF_DIR) $(LIBEMIT_DIR)

.PHONY: all clean libraries
all: $(BIN)

libraries:
	@for dir in $(LIBDIRS); do $(MAKE) -C $$dir || exit $$?; done

$(BIN): libraries $(OBJ)
	@$(LD) $(LDFLAGS) $(CRT) $(OBJ) $(LIBS) $(NATIVE) -o $@
	@$(SIZE) $@

build/%.o: src/%.c $(HDR) Makefile $(ROOT)/progs/GUI/xmlapp.mk
	@mkdir -p build
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -rf build
	rm -f $(BIN)
