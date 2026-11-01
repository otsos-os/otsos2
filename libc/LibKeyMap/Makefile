TARGET ?= x86_64-elf
CC = clang
AR = llvm-ar
NATIVE_DIR = ../native
CFLAGS ?= --target=$(TARGET) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -MMD -MP \
	-Iinclude -I$(NATIVE_DIR)/include

LIB = lib/libkeymap.a
OBJ = build/parse.o build/translate.o

.PHONY: all clean
all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@$(AR) rcs $@.new $(OBJ)
	@mv $@.new $@

build/%.o: src/%.c include/keymap.h Makefile
	@mkdir -p build
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -rf build
	rm -f $(LIB)
