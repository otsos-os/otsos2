BIN = settings
SRC = src/main.c src/network.c src/display.c src/records.c src/files.c \
	src/keymaps.c src/customization.c
HDR = include/settings.h
include ../xmlapp.mk

LIBFM_DIR = $(ROOT)/libc/LibFM
LIBKEYMAP_DIR = $(ROOT)/libc/LibKeyMap
CFLAGS += -I$(SPROT_DIR)/include -I$(ROOT)/progs/GUI/swm/include
CFLAGS += -I$(LIBKEYMAP_DIR)/include
LIBS += $(LIBFM_DIR)/lib/fm.so $(LIBKEYMAP_DIR)/lib/libkeymap.a
LIBDIRS += $(LIBFM_DIR) $(LIBKEYMAP_DIR)
