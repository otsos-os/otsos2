TARGET ?= x86_64-elf
CC ?= clang
AR ?= llvm-ar

ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
LIBCRYPTO_DIR = $(ROOT)/libc/LibCrypto
TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -I$(NATIVE_DIR)/include -I$(LIBCRYPTO_DIR)/include

LIB = lib/libtls.a
SRC = src/error.c src/hash.c src/key_schedule.c src/cipher.c \
	src/asn1.c src/mp.c src/ec.c src/rsa.c src/signature.c \
	src/pem.c src/x509.c src/trust.c \
	src/messages.c src/conn.c src/session.c src/prf.c src/tls12.c
OBJ = $(SRC:src/%.c=build/%.o)
HDR = include/libtls.h src/libtls_int.h src/asn1_int.h src/mp_int.h \
	src/messages_int.h src/session_int.h

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@echo "  AR       $@"
	@rm -f $@
	@$(AR) rcs $@ $(OBJ)

build/%.o: src/%.c $(HDR)
	@mkdir -p build
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build
	rm -f $(LIB)
