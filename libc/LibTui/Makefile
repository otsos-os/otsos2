TARGET ?= x86_64-elf
CC ?= clang
AR ?= llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -Isrc -I$(NATIVE_DIR)/include

LIB = lib/libtui.a
SRC = src/term.c src/draw.c src/win.c src/input.c src/list.c \
	src/dialog.c src/menu.c src/progress.c
OBJ = $(SRC:src/%.c=build/%.o)
HDR = include/tui.h src/tui_int.h $(wildcard $(NATIVE_DIR)/include/*.h) \
      $(ROOT)/src/kernel/api/io_abi.h $(ROOT)/src/kernel/api/con_abi.h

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
