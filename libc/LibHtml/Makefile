TARGET ?= x86_64-elf
CC ?= clang
AR ?= llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
LIBG_DIR = $(ROOT)/libc/LibG
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBCSS_DIR = $(ROOT)/libc/LibCSS
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -I$(NATIVE_DIR)/include -I$(LIBG_DIR)/include \
	-I$(LIBSVG_DIR)/include -I$(LIBCSS_DIR)/include \
	-I$(LIBSRAPI_DIR)/include

LIB = lib/libhtml.a
SRC = src/html_parser.c src/html_layout.c src/html_render.c
OBJ = $(SRC:src/%.c=build/%.o)
HDR = include/html.h $(LIBCSS_DIR)/include/css.h

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@echo "  AR       $@"
	@rm -f $@
	@$(AR) rcs $@ $(OBJ)

build/%.o: src/%.c $(HDR)
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build
	rm -f $(LIB)
