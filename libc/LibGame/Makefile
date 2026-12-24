TARGET ?= x86_64-elf
CC = clang
LD = ld.lld

ROOT = ../..
NATIVE = ../native/lib/native.so
LIB = lib/game.so
SRC = src/loop.c src/window.c src/draw.c src/scene.c src/save.c
OBJ = $(SRC:src/%.c=build/%.o)
LIBS = ../LibG/lib/libg.a ../LibTTF/lib/libttf.a ../LibSVG/lib/libsvg.a \
	../LibImage/lib/libimage.a ../LibArchive/lib/libarchive.a \
	$(ROOT)/progs/GUI/sprot/lib/libsprot.a ../LibSRAPI/lib/libsrapi.a \
	$(ROOT)/progs/toolchain/as/lib/libas.a ../LibELF/lib/libelf.a \
	../LibEmit/lib/libemit.a

CFLAGS ?= --target=$(TARGET) -ffreestanding -fPIC -fvisibility=hidden \
	-fno-stack-protector -nostdlib -nostdinc -fno-builtin -O2 \
	-Wall -Wextra -MMD -MP -Iinclude -I../native/include \
	-I../LibG/include -I../LibSVG/include -I../LibSRAPI/include \
	-I$(ROOT)/progs/GUI/sprot/include

.PHONY: all clean
all:
	@$(MAKE) -C $(ROOT)/progs game-libraries
	@$(MAKE) $(LIB)

$(LIB): $(OBJ) $(LIBS) $(NATIVE) Makefile
	@mkdir -p lib
	@echo "  SHARED   $@"
	@$(LD) -m elf_x86_64 -shared -Bsymbolic -soname game.so -nostdlib \
	    --no-undefined --exclude-libs=ALL $(OBJ) $(LIBS) $(NATIVE) -o $@

build/%.o: src/%.c Makefile
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -f $(OBJ) $(OBJ:.o=.d) $(LIB)
