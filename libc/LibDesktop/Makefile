TARGET ?= x86_64-elf
CC = clang
AR = llvm-ar
NATIVE_DIR = ../native
CFLAGS ?= --target=$(TARGET) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -MMD -MP \
	-Iinclude -I$(NATIVE_DIR)/include -I../LibFM/include \
	-I../LibG/include -I../LibSVG/include \
	-I../LibSRAPI/include \
	-I../../progs/GUI/sprot/include

LIB = lib/libdesktop.a
OBJ = build/config.o build/file_dialog.o build/appearance.o build/view.o

.PHONY: all clean
all: $(LIB)

$(LIB): $(OBJ)
	@mkdir -p lib
	@$(AR) rcs $@ $(OBJ)

build/%.o: src/%.c include/desktop_config.h Makefile
	@mkdir -p build
	@$(CC) $(CFLAGS) -c $< -o $@

build/file_dialog.o: include/desktop_dialog.h ../LibFM/include/fm.h

-include $(OBJ:.o=.d)

clean:
	rm -rf build
	rm -f $(LIB)
