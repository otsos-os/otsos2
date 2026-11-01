TARGET ?= x86_64-elf
CC = clang
AR = llvm-ar

ROOT = ../..
NATIVE = $(ROOT)/libc/native
CRYPTO = $(ROOT)/libc/LibCrypto
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -Werror \
	-Iinclude -I$(CRYPTO)/include -I$(NATIVE)/include

LIB = lib/libopenpgp.a
SRC = $(sort $(wildcard src/*.c))
OBJ = $(SRC:src/%.c=build/%.o)
HDR = $(wildcard include/*.h) $(wildcard src/*.h) \
	$(CRYPTO)/include/libcrypto.h

.PHONY: all clean
all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@rm -f $@
	@echo "  AR       $@"
	@$(AR) rcs $@ $(OBJ)

build/%.o: src/%.c $(HDR) Makefile
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build lib
