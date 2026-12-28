CC = clang
LD = ld.lld
TARGET ?= x86_64-elf
NATIVE = ../../libc/native
CRT = $(NATIVE)/lib/crt0.o
SO = $(NATIVE)/lib/native.so
OBJ = main.o library.o parse.o eval.o process.o editor.o highlight.o \
	environment.o
CFLAGS = --target=$(TARGET) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra -MMD -MP \
	-I$(NATIVE)/include

.PHONY: all clean
all: sh

sh: $(OBJ) $(CRT) $(SO)
	$(LD) -m elf_x86_64 -pie -nostdlib -dynamic-linker /usr/lib/drld \
	    --export-dynamic $(CRT) $(OBJ) $(SO) -o $@

$(CRT) $(SO) &:
	$(MAKE) -C $(NATIVE)

clean:
	rm -f sh $(OBJ) $(OBJ:.o=.d)

-include $(OBJ:.o=.d)
