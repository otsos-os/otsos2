TARGET ?= x86_64-elf
CC ?= clang
AR ?= llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -Isrc -I$(NATIVE_DIR)/include

LIB = lib/libjs.a
SRC = src/js_value.c src/js_parser.c src/js_eval.c src/js_builtin.c \
	src/js_extra.c src/js_json.c src/js_regex.c src/js_time.c
OBJ = $(SRC:src/%.c=build/%.o)
HDR = include/js.h src/js_internal.h

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@echo "  AR       $@"
	@$(AR) rcs $@ $(OBJ)

build/%.o: src/%.c $(HDR)
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	@echo "  CLEAN    LibJS"
	@rm -rf build
	@rm -f $(LIB)
