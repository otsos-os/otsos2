TARGET ?= x86_64-elf
CC ?= clang
LD ?= ld.lld
SIZE ?= llvm-size

ROOT = ../../..
NATIVE_DIR = $(ROOT)/libc/native
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
LIBG_DIR = $(ROOT)/libc/LibG
LIBDESKTOP_DIR = $(ROOT)/libc/LibDesktop
LIBKEYMAP_DIR = $(ROOT)/libc/LibKeyMap
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBTTF_DIR = $(ROOT)/libc/LibTTF
LIBIMAGE_DIR = $(ROOT)/libc/LibImage
LIBARCHIVE_DIR = $(ROOT)/libc/LibArchive
LIBAS_DIR = $(ROOT)/progs/toolchain/as
LIBELF_DIR = $(ROOT)/libc/LibELF
LIBEMIT_DIR = $(ROOT)/libc/LibEmit
SPROT_DIR = ../sprot

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -MMD -MP \
	-Iinclude -I$(SPROT_DIR)/include -I$(NATIVE_DIR)/include \
	-I$(LIBSRAPI_DIR)/include -I$(LIBG_DIR)/include \
	-I$(LIBSVG_DIR)/include -I$(LIBIMAGE_DIR)/include \
	-I$(LIBARCHIVE_DIR)/include -I$(LIBDESKTOP_DIR)/include
CFLAGS += -I$(LIBKEYMAP_DIR)/include
LDFLAGS ?= -m elf_x86_64 -pie --oformat=elf64-x86-64 -nostdlib \
	-dynamic-linker /usr/lib/drld --export-dynamic

NATIVE_CRT0 = $(NATIVE_DIR)/lib/crt0.o
NATIVE_SO = $(NATIVE_DIR)/lib/native.so
LIBSRAPI = $(LIBSRAPI_DIR)/lib/libsrapi.a
LIBG = $(LIBG_DIR)/lib/libg.a
LIBDESKTOP = $(LIBDESKTOP_DIR)/lib/libdesktop.a
LIBKEYMAP = $(LIBKEYMAP_DIR)/lib/libkeymap.a
LIBSVG = $(LIBSVG_DIR)/lib/libsvg.a
LIBTTF = $(LIBTTF_DIR)/lib/libttf.a
LIBIMAGE = $(LIBIMAGE_DIR)/lib/libimage.a
LIBARCHIVE = $(LIBARCHIVE_DIR)/lib/libarchive.a
LIBAS = $(LIBAS_DIR)/lib/libas.a
LIBELF = $(LIBELF_DIR)/lib/libelf.a
LIBEMIT = $(LIBEMIT_DIR)/lib/libemit.a
LIBSPROT = $(SPROT_DIR)/lib/libsprot.a

SWM_BIN = swm
SWM_SRC = src/main.c src/autostart.c src/backend/srapi_drm.c src/buffer/buffer.c \
	src/cursor/cursor.c \
	src/interaction/interaction.c src/keyboard/keyboard.c \
	src/keyboard/config.c \
	src/protocol/protocol.c \
	src/render/render.c src/surface/surface.c src/window/window.c
SWM_OBJ = $(SWM_SRC:src/%.c=build/%.o)

DE_BIN = de
DE_SRC = src/de/de.c src/de/desktop.c src/de/tasks.c
DE_OBJ = $(DE_SRC:src/%.c=build/%.o)
DEP = $(SWM_OBJ:.o=.d) $(DE_OBJ:.o=.d)

.PHONY: all clean FORCE

all: $(SWM_BIN) $(DE_BIN)

$(NATIVE_CRT0) $(NATIVE_SO): FORCE
	@echo "  MAKE    native libc"
	@$(MAKE) -C $(NATIVE_DIR)

$(LIBSRAPI): FORCE
	@echo "  MAKE    LibSRAPI"
	@$(MAKE) -C $(LIBSRAPI_DIR)

$(LIBG): $(LIBSRAPI) $(LIBSVG) $(LIBTTF) FORCE
	@echo "  MAKE    LibG"
	@$(MAKE) -C $(LIBG_DIR)

$(LIBDESKTOP): FORCE
	@$(MAKE) -C $(LIBDESKTOP_DIR)

$(LIBKEYMAP): FORCE
	@$(MAKE) -C $(LIBKEYMAP_DIR)

$(LIBTTF): FORCE
	@echo "  MAKE    LibTTF"
	@$(MAKE) -C $(LIBTTF_DIR)

$(LIBSVG): FORCE
	@echo "  MAKE    LibSVG"
	@$(MAKE) -C $(LIBSVG_DIR)

$(LIBIMAGE): FORCE
	@echo "  MAKE    LibImage"
	@$(MAKE) -C $(LIBIMAGE_DIR)

$(LIBARCHIVE): FORCE
	@echo "  MAKE    LibArchive"
	@$(MAKE) -C $(LIBARCHIVE_DIR)

$(LIBAS): FORCE
	@echo "  MAKE    progs/toolchain/as"
	@$(MAKE) -C $(LIBAS_DIR)

$(LIBELF): FORCE
	@echo "  MAKE    LibELF"
	@$(MAKE) -C $(LIBELF_DIR)

$(LIBEMIT): FORCE
	@echo "  MAKE    LibEmit"
	@$(MAKE) -C $(LIBEMIT_DIR)

$(LIBSPROT): FORCE
	@echo "  MAKE    Sprot"
	@$(MAKE) -C $(SPROT_DIR)

$(SWM_BIN): $(NATIVE_CRT0) $(SWM_OBJ) $(LIBDESKTOP) $(LIBKEYMAP) \
	$(LIBSPROT) $(LIBSRAPI) \
	$(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(SWM_OBJ) $(LIBDESKTOP) $(LIBKEYMAP) \
	    $(LIBSPROT) \
	    $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) $(NATIVE_SO) -o $@
	@echo "  SIZE     $@"
	@$(SIZE) $@

$(DE_BIN): $(NATIVE_CRT0) $(DE_OBJ) $(LIBDESKTOP) $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) \
	$(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT) \
	$(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT0) $(DE_OBJ) $(LIBDESKTOP) $(LIBG) $(LIBTTF) $(LIBSVG) \
	    $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) \
	    $(LIBEMIT) $(NATIVE_SO) -o $@
	@echo "  SIZE     $@"
	@$(SIZE) $@

build/%.o: src/%.c Makefile
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(DEP)

clean:
	rm -rf build
	rm -f $(SWM_BIN) $(DE_BIN)
	$(MAKE) -C $(SPROT_DIR) clean

FORCE:

# The recovery layout belongs to the compositor, generated from its asset.
build/keyboard/us.inc: $(ROOT)/user/keymaps/us.kmap Makefile
	@mkdir -p build/keyboard
	@python3 -c 'import json, pathlib; print("\n".join( \
	    json.dumps(line + "\n") for line in \
	    pathlib.Path("$(ROOT)/user/keymaps/us.kmap").read_text().splitlines()))' > $@

build/keyboard/keyboard.o: build/keyboard/us.inc
