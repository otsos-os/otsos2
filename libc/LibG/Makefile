TARGET ?= x86_64-elf
CC ?= clang
AR ?= llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
LIBIMAGE_DIR = $(ROOT)/libc/LibImage
LIBTTF_DIR = $(ROOT)/libc/LibTTF
LIBXML_DIR = $(ROOT)/libc/LibXML
SPROT_DIR = $(ROOT)/progs/GUI/sprot
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -Isrc -I$(LIBSVG_DIR)/include -I$(NATIVE_DIR)/include \
	-I$(LIBSRAPI_DIR)/include -I$(LIBIMAGE_DIR)/include \
	-I$(LIBTTF_DIR)/include -I$(LIBXML_DIR)/include \
	-I$(SPROT_DIR)/include

LIB = lib/libg.a
SRC = src/libg.c src/image.c src/scroll.c src/draw.c src/theme.c \
	src/tree.c src/layout.c src/control.c src/xmlui.c \
	src/list.c src/binding.c src/input.c src/window.c \
	$(LIBXML_DIR)/src/xml.c
OBJ = build/libg.o build/image.o build/scroll.o build/draw.o build/theme.o \
	build/tree.o build/layout.o build/control.o build/xmlui.o build/xml.o \
	build/list.o build/binding.o build/input.o build/window.o
HDR = include/libg.h include/libg_window_sprot.h include/font.h src/libg_int.h $(LIBXML_DIR)/include/xml.h

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@echo "  AR       $@"
	@rm -f $@
	@$(AR) rcs $@ $(OBJ)

build/xml.o: $(LIBXML_DIR)/src/xml.c $(HDR)
	@mkdir -p build
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.c $(HDR)
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build
	rm -f $(LIB)
