TARGET ?= x86_64-elf
CC = clang
LD = ld.lld

ROOT = ../..
NATIVE_DIR = ../native
LIBDESKTOP_DIR = ../LibDesktop
LIBG_DIR = ../LibG
LIBSRAPI_DIR = ../LibSRAPI
LIBSVG_DIR = ../LibSVG
LIBIMAGE_DIR = ../LibImage
LIBTTF_DIR = ../LibTTF
LIBARCHIVE_DIR = ../LibArchive
SPROT_DIR = $(ROOT)/progs/GUI/sprot

CFLAGS ?= --target=$(TARGET) -ffreestanding -fPIC -fvisibility=hidden \
	-fno-stack-protector -nostdlib -nostdinc -fno-builtin -O2 \
	-Wall -Wextra -Iinclude -Isrc -I$(NATIVE_DIR)/include \
	-I$(LIBDESKTOP_DIR)/include -I$(LIBG_DIR)/include \
	-I$(LIBSRAPI_DIR)/include -I$(LIBSVG_DIR)/include \
	-I$(SPROT_DIR)/include

LIB = lib/fm.so
SRC = src/view.c src/selection.c src/path.c src/format.c src/model.c \
	src/nav.c src/actions.c src/assoc.c src/child.c src/ui.c src/input.c
OBJ = $(SRC:src/%.c=build/%.o)
LIBS = $(LIBDESKTOP_DIR)/lib/libdesktop.a $(LIBG_DIR)/lib/libg.a \
	$(LIBTTF_DIR)/lib/libttf.a $(LIBSVG_DIR)/lib/libsvg.a \
	$(LIBIMAGE_DIR)/lib/libimage.a $(LIBARCHIVE_DIR)/lib/libarchive.a \
	$(SPROT_DIR)/lib/libsprot.a $(LIBSRAPI_DIR)/lib/libsrapi.a

.PHONY: all clean
all: $(LIB)

$(LIB): $(OBJ) $(LIBS) $(NATIVE_DIR)/lib/native.so
	@mkdir -p lib
	@echo "  SHARED   $@"
	@$(LD) -m elf_x86_64 -shared -Bsymbolic -soname fm.so -nostdlib \
	    --no-undefined --exclude-libs=ALL \
	    $(OBJ) $(LIBS) $(NATIVE_DIR)/lib/native.so -o $@

$(LIBDESKTOP_DIR)/lib/libdesktop.a:
	@$(MAKE) -C $(LIBDESKTOP_DIR)

build/%.o: src/%.c src/fm_internal.h include/fm.h
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -rf build
	rm -f $(LIB)
