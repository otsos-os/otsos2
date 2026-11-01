TARGET ?= x86_64-elf
CC = clang
AR = llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
ARCHIVE_DIR = $(ROOT)/libc/LibArchive
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -I$(NATIVE_DIR)/include -I$(ARCHIVE_DIR)/include

LIB = lib/libpkg.a
SRC = $(sort $(wildcard src/*.c))
OBJ = $(SRC:src/%.c=build/%.o)
HDR = $(wildcard include/*.h) $(wildcard src/*.h) \
	$(wildcard $(ARCHIVE_DIR)/include/*.h) \
	$(wildcard $(NATIVE_DIR)/include/*.h)

.PHONY: all clean
all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@rm -f $@
	@echo "  AR       $@"
	@$(AR) rcs $@ $(OBJ)

build/%.o: src/%.c $(HDR)
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build lib
