TARGET ?= x86_64-elf
CC ?= clang
AR ?= llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -I$(NATIVE_DIR)/include -I$(ROOT)/libc/LibCrypto/include

LIB = lib/libarchive.a
SRC = src/inflate.c src/zip.c src/ar.c src/tar.c src/gzip_stream.c \
    src/xz.c src/deflate.c
OBJ = $(SRC:src/%.c=build/%.o)
HDR = include/libarchive.h include/archive_stream.h \
	$(wildcard $(NATIVE_DIR)/include/*.h) \
	$(ROOT)/libc/LibCrypto/include/libcrypto.h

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
