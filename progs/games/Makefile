TARGET ?= x86_64-elf
CC = clang
LD = ld.lld
SIZE = llvm-size

LIBC = ../../libc
CRT = $(LIBC)/native/lib/crt0.o
NATIVE = $(LIBC)/native/lib/native.so
GAME = $(LIBC)/LibGame/lib/game.so
GUI = $(LIBC)/LibG/lib/libg.a $(LIBC)/LibTTF/lib/libttf.a \
	$(LIBC)/LibSVG/lib/libsvg.a $(LIBC)/LibImage/lib/libimage.a \
	$(LIBC)/LibArchive/lib/libarchive.a ../GUI/sprot/lib/libsprot.a \
	$(LIBC)/LibSRAPI/lib/libsrapi.a

CFLAGS ?= --target=$(TARGET) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -MMD -MP \
	-I$(LIBC)/native/include -I$(LIBC)/LibGame/include \
	-I$(LIBC)/LibSRAPI/include
LDFLAGS ?= -m elf_x86_64 -pie --oformat=elf64-x86-64 -nostdlib \
	-dynamic-linker /usr/lib/drld --export-dynamic

ARCADE = pingpong tetris snake minesweeper
RACE = main drive cars track shaders render hud profile
RACE_OBJ = $(RACE:%=build/race/%.o)
GAMES = $(ARCADE:%=build/%) build/srace
OBJ = $(ARCADE:%=build/%.o) $(RACE_OBJ) build/gmng.o

.PHONY: all binaries clean
all:
	@$(MAKE) -C $(LIBC)/LibGame
	@$(MAKE) binaries

binaries: $(GAMES) build/gmng

$(ARCADE:%=build/%): build/%: build/%.o
build/srace: $(RACE_OBJ)
$(GAMES): $(CRT) $(GAME) $(NATIVE)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(CRT) $(filter build/%.o,$^) $(GAME) \
	    $(NATIVE) -o $@
	@$(SIZE) $@

build/gmng: build/gmng.o $(CRT) $(GUI) $(NATIVE)
	@echo "  LLD      $@"
	@$(LD) $(LDFLAGS) $(CRT) $< $(GUI) $(NATIVE) -o $@
	@$(SIZE) $@

build/gmng.o: CPPFLAGS += -I$(LIBC)/LibG/include -I$(LIBC)/LibSVG/include \
	-I../GUI/sprot/include

build/%.o: %/src/main.c Makefile
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

build/race/%.o: srace/src/%.c Makefile
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -Israce/include -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -f $(OBJ) $(OBJ:.o=.d) $(GAMES) build/gmng
