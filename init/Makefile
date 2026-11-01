TARGET ?= x86_64-elf
CC = clang
LD = ld.lld
SIZE = llvm-size

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fno-pic -fno-stack-protector \
          -nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
          -I../libc/native/include

LDFLAGS ?= -m elf_x86_64 -T linker.ld --oformat=elf64-x86-64 -nostdlib

INIT_BIN = init
HELLO_BIN = hello
OBJS = init.o
HELLO_OBJS = hello.o
NATIVE_LIB = ../libc/native/lib/libc.a
NATIVE_CRT = ../libc/native/lib/crt0.o
NATIVE_HEADERS = $(wildcard ../libc/native/include/*.h) \
                 ../src/kernel/api/io_abi.h ../src/kernel/api/con_abi.h
NATIVE_SOURCES = $(wildcard ../libc/native/src/*.c) \
                 ../libc/native/src/private.h

all: $(INIT_BIN) $(HELLO_BIN)

$(INIT_BIN): $(OBJS) $(NATIVE_CRT) $(NATIVE_LIB)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT) $(OBJS) $(NATIVE_LIB) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(HELLO_BIN): $(NATIVE_CRT) $(HELLO_OBJS) $(NATIVE_LIB)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(NATIVE_CRT) $(HELLO_OBJS) $(NATIVE_LIB) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

$(NATIVE_LIB): $(NATIVE_HEADERS) $(NATIVE_SOURCES)
	@$(MAKE) -C ../libc/native lib/libc.a

$(NATIVE_CRT): ../libc/native/crt/crt0.S
	@$(MAKE) -C ../libc/native lib/crt0.o

init.o: init.c $(NATIVE_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

hello.o: hello.c $(NATIVE_HEADERS)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(HELLO_OBJS) $(INIT_BIN) $(HELLO_BIN)

.PHONY: all clean
