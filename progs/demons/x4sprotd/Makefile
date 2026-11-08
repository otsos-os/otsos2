CC = clang
LD = ld.lld

ROOT = ../../..
NATIVE_DIR = $(ROOT)/libc/native
X4SPROT_DIR = $(ROOT)/libc/LibX4Sprot
SPROT_DIR = $(ROOT)/progs/GUI/sprot
LIBG_DIR = $(ROOT)/libc/LibG
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBTTF_DIR = $(ROOT)/libc/LibTTF
LIBIMAGE_DIR = $(ROOT)/libc/LibImage
LIBARCHIVE_DIR = $(ROOT)/libc/LibArchive
LIBAS_DIR = $(ROOT)/progs/toolchain/as
LIBELF_DIR = $(ROOT)/libc/LibELF
LIBEMIT_DIR = $(ROOT)/libc/LibEmit

CFLAGS = --target=x86_64-elf -ffreestanding -fPIE -fno-stack-protector \
	-nostdinc -fno-builtin -O2 -Wall -Wextra -Werror -MMD -MP \
	-I$(NATIVE_DIR)/include -I$(X4SPROT_DIR)/include \
	-I$(SPROT_DIR)/include -I$(LIBG_DIR)/include \
	-I$(LIBSRAPI_DIR)/include -I$(LIBSVG_DIR)/include -I$(LIBSVG_DIR)/src \
	-I$(LIBTTF_DIR)/include -I$(ROOT)/libc/LibKeyMap/include \
	-idirafter /usr/include

BIN = x4sprotd
OBJ = build/main.o build/surface.o build/atoms.o build/copy.o build/x11.o \
	build/graphics.o build/input.o build/fonts.o build/cursors.o
TRANSPORT = $(X4SPROT_DIR)/lib/libx4sprottransport.a
LIBS = $(LIBG_DIR)/lib/libg.a $(LIBTTF_DIR)/lib/libttf.a \
	$(LIBSVG_DIR)/lib/libsvg.a $(LIBIMAGE_DIR)/lib/libimage.a \
	$(LIBARCHIVE_DIR)/lib/libarchive.a $(SPROT_DIR)/lib/libsprot.a \
	$(LIBSRAPI_DIR)/lib/libsrapi.a $(LIBAS_DIR)/lib/libas.a \
	$(LIBELF_DIR)/lib/libelf.a $(LIBEMIT_DIR)/lib/libemit.a

.PHONY: all
all: $(BIN)

$(BIN): $(OBJ) $(TRANSPORT) $(LIBS) $(NATIVE_DIR)/lib/crt0.o \
	$(NATIVE_DIR)/lib/native.so
	$(LD) -m elf_x86_64 -pie -nostdlib --no-undefined \
	    -dynamic-linker /usr/lib/drld $(NATIVE_DIR)/lib/crt0.o \
	    $(OBJ) $(TRANSPORT) $(LIBS) $(NATIVE_DIR)/lib/native.so -o $@

build/%.o: src/%.c src/daemon.h Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TRANSPORT):
	$(MAKE) -C $(X4SPROT_DIR) lib/libx4sprottransport.a

$(NATIVE_DIR)/lib/crt0.o $(NATIVE_DIR)/lib/native.so:
	$(MAKE) -C $(NATIVE_DIR)

$(LIBG_DIR)/lib/libg.a:
	$(MAKE) -C $(LIBG_DIR)
$(LIBTTF_DIR)/lib/libttf.a:
	$(MAKE) -C $(LIBTTF_DIR)
$(LIBSVG_DIR)/lib/libsvg.a:
	$(MAKE) -C $(LIBSVG_DIR)
$(LIBIMAGE_DIR)/lib/libimage.a:
	$(MAKE) -C $(LIBIMAGE_DIR)
$(LIBARCHIVE_DIR)/lib/libarchive.a:
	$(MAKE) -C $(LIBARCHIVE_DIR)
$(SPROT_DIR)/lib/libsprot.a:
	$(MAKE) -C $(SPROT_DIR)
$(LIBSRAPI_DIR)/lib/libsrapi.a:
	$(MAKE) -C $(LIBSRAPI_DIR)
$(LIBAS_DIR)/lib/libas.a:
	$(MAKE) -C $(LIBAS_DIR)
$(LIBELF_DIR)/lib/libelf.a:
	$(MAKE) -C $(LIBELF_DIR)
$(LIBEMIT_DIR)/lib/libemit.a:
	$(MAKE) -C $(LIBEMIT_DIR)

-include $(OBJ:.o=.d)
