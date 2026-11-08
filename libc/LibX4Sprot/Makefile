CC = clang
LD = ld.lld
AR = llvm-ar
MAKE ?= make

ROOT = ../..
NATIVE_DIR = ../native
SPROT_DIR = $(ROOT)/progs/GUI/sprot
LIBSRAPI_DIR = ../LibSRAPI
GLIBC_LIBDIR ?= /usr/lib/x86_64-linux-gnu
GLIBC_SO ?= $(GLIBC_LIBDIR)/libc.so.6

COMMON_FLAGS = -ffreestanding -fno-stack-protector -fno-builtin -O2 \
	-Wall -Wextra -Werror -MMD -MP -Iinclude
TRANSPORT_FLAGS = --target=x86_64-elf $(COMMON_FLAGS) -fPIC -nostdinc \
	-I$(NATIVE_DIR)/include
POSIX_FLAGS = --target=x86_64-linux-gnu $(COMMON_FLAGS) -std=c11 -fPIC \
	-D_GNU_SOURCE \
	-I$(SPROT_DIR)/include -I$(LIBSRAPI_DIR)/include
POSIX_FLAGS += -I../LibKeyMap/include
POSIX_LIBC = $(GLIBC_SO)
POSIX_LIBS = $(GLIBC_SO)

POSIX = lib/libx4sprotposix.so
TRANSPORT = lib/libx4sprottransport.a
TRANSPORT_OBJ = build/common/ring.o
POSIX_BUILD = build/glibc
POSIX_OBJ = $(POSIX_BUILD)/channel.o $(POSIX_BUILD)/display.o \
	$(POSIX_BUILD)/window.o $(POSIX_BUILD)/gc.o $(POSIX_BUILD)/draw.o \
	$(POSIX_BUILD)/screen.o $(POSIX_BUILD)/image.o \
	$(POSIX_BUILD)/pixmap.o $(POSIX_BUILD)/copy.o \
	$(POSIX_BUILD)/wire.o $(POSIX_BUILD)/extensions.o \
	$(POSIX_BUILD)/property.o $(POSIX_BUILD)/resource.o \
	$(POSIX_BUILD)/color.o $(POSIX_BUILD)/region.o $(POSIX_BUILD)/vector.o \
	$(POSIX_BUILD)/toolkit.o $(POSIX_BUILD)/xext.o $(POSIX_BUILD)/locale.o \
	$(POSIX_BUILD)/keyboard.o $(POSIX_BUILD)/keymap_translate.o \
	$(POSIX_BUILD)/font.o $(POSIX_BUILD)/text.o $(POSIX_BUILD)/cursor.o \
	$(POSIX_BUILD)/fallback.o $(POSIX_BUILD)/configure.o $(POSIX_BUILD)/xcb.o

.PHONY: all $(POSIX)
all: $(POSIX) $(TRANSPORT)

$(TRANSPORT): $(TRANSPORT_OBJ)
	@mkdir -p lib
	$(AR) rcs $@ $(TRANSPORT_OBJ)

$(POSIX): $(POSIX_OBJ) $(TRANSPORT) $(POSIX_LIBC) exports.xmap
	@mkdir -p lib
	$(LD) -m elf_x86_64 -shared -nostdlib --no-undefined \
	    -soname libx4sprotposix.so --version-script=exports.xmap $(POSIX_OBJ) \
	    $(TRANSPORT) \
	    $(POSIX_LIBS) -o $@

build/common/ring.o: src/common/ring.c include/x4sprot/protocol.h Makefile
	@mkdir -p $(dir $@)
	$(CC) $(TRANSPORT_FLAGS) -c $< -o $@

$(POSIX_BUILD)/channel.o: src/posix/channel.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(POSIX_FLAGS) -c $< -o $@

$(POSIX_BUILD)/keymap_translate.o: ../LibKeyMap/src/translate.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(POSIX_FLAGS) -c $< -o $@

$(POSIX_BUILD)/%.o: src/posix/%.c src/posix/xlib_internal.h Makefile
	@mkdir -p $(dir $@)
	$(CC) $(POSIX_FLAGS) -c $< -o $@

-include $(TRANSPORT_OBJ:.o=.d) $(POSIX_OBJ:.o=.d)
