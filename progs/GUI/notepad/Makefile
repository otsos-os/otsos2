TARGET ?= x86_64-elf
CC ?= clang
LD ?= ld.lld
SIZE ?= llvm-size

ROOT = ../../..
PROGS_ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
LIBG_DIR = $(ROOT)/libc/LibG
LIBDESKTOP_DIR = $(ROOT)/libc/LibDesktop
LIBFM_DIR = $(ROOT)/libc/LibFM
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBTTF_DIR = $(ROOT)/libc/LibTTF
LIBIMAGE_DIR = $(ROOT)/libc/LibImage
LIBARCHIVE_DIR = $(ROOT)/libc/LibArchive
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
LIBXML_DIR = $(ROOT)/libc/LibXML
SPROT_DIR = $(PROGS_ROOT)/GUI/sprot
TOOLCHAIN_AS_DIR = $(PROGS_ROOT)/toolchain/as
LIBELF_DIR = $(ROOT)/libc/LibELF
LIBEMIT_DIR = $(ROOT)/libc/LibEmit

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -I$(NATIVE_DIR)/include -I$(LIBG_DIR)/include \
	-I$(LIBDESKTOP_DIR)/include \
	-I$(LIBXML_DIR)/include -I$(LIBSVG_DIR)/include \
	-I$(LIBSRAPI_DIR)/include -I$(SPROT_DIR)/include

NATIVE_CRT0 = $(NATIVE_DIR)/lib/crt0.o
NATIVE_SO = $(NATIVE_DIR)/lib/native.so
LIBG = $(LIBG_DIR)/lib/libg.a
LIBSVG = $(LIBSVG_DIR)/lib/libsvg.a
LIBTTF = $(LIBTTF_DIR)/lib/libttf.a
LIBIMAGE = $(LIBIMAGE_DIR)/lib/libimage.a
LIBARCHIVE = $(LIBARCHIVE_DIR)/lib/libarchive.a
LIBSPROT = $(SPROT_DIR)/lib/libsprot.a
LIBSRAPI = $(LIBSRAPI_DIR)/lib/libsrapi.a
LIBAS = $(TOOLCHAIN_AS_DIR)/lib/libas.a
LIBELF = $(LIBELF_DIR)/lib/libelf.a
LIBEMIT = $(LIBEMIT_DIR)/lib/libemit.a

NATIVE_DYN_LDFLAGS = -m elf_x86_64 -pie --oformat=elf64-x86-64 \
                     -nostdlib -dynamic-linker /usr/lib/drld \
                     --export-dynamic

# LibXML has no archive of its own: LibG builds the parser into itself, and
# the loader that reads notepad.xml lives there.  Only its headers are needed.
LIBDESKTOP = $(LIBDESKTOP_DIR)/lib/libdesktop.a
LIBFM = $(LIBFM_DIR)/lib/fm.so
LIBS = $(LIBDESKTOP) $(LIBFM) $(LIBG) $(LIBTTF) $(LIBSVG) $(LIBIMAGE) $(LIBARCHIVE) \
	$(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) $(LIBEMIT)

BIN = notepad
SRC = src/main.c src/ui.c src/input.c src/doc.c src/layout.c src/view.c \
	src/file.c
OBJ = $(SRC:src/%.c=build/%.o)

.PHONY: all clean

all: $(BIN)

$(BIN): $(NATIVE_CRT0) $(OBJ) $(LIBS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(OBJ) $(LIBS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE     $@"
	@$(SIZE) $@

build/%.o: src/%.c include/notepad.h
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(LIBDESKTOP):
	@$(MAKE) -C $(LIBDESKTOP_DIR)

$(LIBFM):
	@$(MAKE) -C $(LIBFM_DIR)

-include $(OBJ:.o=.d)

clean:
	rm -rf build
	rm -f $(BIN)
