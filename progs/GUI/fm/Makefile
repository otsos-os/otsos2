TARGET ?= x86_64-elf
CC ?= clang
LD ?= ld.lld
SIZE ?= llvm-size

ROOT = ../../..
PROGS_ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
LIBFM_DIR = $(ROOT)/libc/LibFM
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
SPROT_DIR = $(PROGS_ROOT)/GUI/sprot

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-I$(LIBFM_DIR)/include -I$(NATIVE_DIR)/include \
	-I$(LIBSRAPI_DIR)/include -I$(SPROT_DIR)/include -MMD -MP

NATIVE_CRT0 = $(NATIVE_DIR)/lib/crt0.o
NATIVE_SO = $(NATIVE_DIR)/lib/native.so
LIBSPROT = $(SPROT_DIR)/lib/libsprot.a
LIBSRAPI = $(LIBSRAPI_DIR)/lib/libsrapi.a

NATIVE_DYN_LDFLAGS = -m elf_x86_64 -pie --oformat=elf64-x86-64 \
                     -nostdlib -dynamic-linker /usr/lib/drld \
                     --export-dynamic

LIBFM = $(LIBFM_DIR)/lib/fm.so
LIBS = $(LIBFM) $(LIBSPROT) $(LIBSRAPI)

BIN = fm
SRC = src/main.c
OBJ = $(SRC:src/%.c=build/%.o)

.PHONY: all clean

all: $(BIN)

$(BIN): $(NATIVE_CRT0) $(OBJ) $(LIBS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(OBJ) $(LIBS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE     $@"
	@$(SIZE) $@

$(LIBFM):
	@$(MAKE) -C $(LIBFM_DIR)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build
	rm -f $(BIN)

-include $(OBJ:.o=.d)
