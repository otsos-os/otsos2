ROOT = ../..
BIN = install
SRC = src/main.c src/error.c src/geom.c src/walk.c src/plan.c src/scan.c \
	src/layout.c src/format.c src/copy.c src/boot.c src/verify.c \
	src/firmware.c src/ui.c src/ui_run.c

LIBDISK_DIR = $(ROOT)/libc/LibDisk
CPPFLAGS += -I$(LIBDISK_DIR)/include -I$(ROOT)/src

include ../GUI/xmlapp.mk

LIBDIRS += $(LIBDISK_DIR)
LIBS += $(LIBDISK_DIR)/lib/libdisk.a
