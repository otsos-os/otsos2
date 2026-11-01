TARGET ?= x86_64-elf
CC ?= clang
LD ?= ld.lld
SIZE ?= llvm-size

ROOT = ../../..
PROGS_ROOT = ../..
NATIVE_DIR = $(ROOT)/libc/native
LIBHTML_DIR = $(ROOT)/libc/LibHtml
LIBG_DIR = $(ROOT)/libc/LibG
LIBSVG_DIR = $(ROOT)/libc/LibSVG
LIBCSS_DIR = $(ROOT)/libc/LibCSS
LIBJS_DIR = $(ROOT)/libc/LibJS
LIBIMAGE_DIR = $(ROOT)/libc/LibImage
LIBTTF_DIR = $(ROOT)/libc/LibTTF
LIBARCHIVE_DIR = $(ROOT)/libc/LibArchive
LIBSRAPI_DIR = $(ROOT)/libc/LibSRAPI
SPROT_DIR = $(PROGS_ROOT)/GUI/sprot
TOOLCHAIN_AS_DIR = $(PROGS_ROOT)/toolchain/as
LIBELF_DIR = $(ROOT)/libc/LibELF
LIBEMIT_DIR = $(ROOT)/libc/LibEmit
LIBTLS_DIR = $(ROOT)/libc/LibTLS
LIBCRYPTO_DIR = $(ROOT)/libc/LibCrypto
LIBDNS_DIR = $(ROOT)/libc/LibDNS

TARGET_CFLAGS ?= --target=$(TARGET)
CFLAGS ?= $(TARGET_CFLAGS) -ffreestanding -fPIE -fno-stack-protector \
	-nostdlib -nostdinc -fno-builtin -O2 -Wall -Wextra \
	-Iinclude -Iweb_api -I$(LIBJS_DIR)/include \
	-I$(NATIVE_DIR)/include -I$(LIBHTML_DIR)/include \
	-I$(LIBG_DIR)/include -I$(LIBSVG_DIR)/include \
	-I$(LIBCSS_DIR)/include -I$(LIBSRAPI_DIR)/include \
	-I$(LIBIMAGE_DIR)/include -I$(LIBARCHIVE_DIR)/include \
	-I$(LIBTLS_DIR)/include -I$(LIBCRYPTO_DIR)/include \
	-I$(LIBDNS_DIR)/include \
	-I$(SPROT_DIR)/include

NATIVE_CRT0 = $(NATIVE_DIR)/lib/crt0.o
NATIVE_SO = $(NATIVE_DIR)/lib/native.so
LIBHTML = $(LIBHTML_DIR)/lib/libhtml.a
LIBG = $(LIBG_DIR)/lib/libg.a
LIBSVG = $(LIBSVG_DIR)/lib/libsvg.a
LIBCSS = $(LIBCSS_DIR)/lib/libcss.a
LIBJS = $(LIBJS_DIR)/lib/libjs.a
LIBIMAGE = $(LIBIMAGE_DIR)/lib/libimage.a
LIBTTF = $(LIBTTF_DIR)/lib/libttf.a
LIBARCHIVE = $(LIBARCHIVE_DIR)/lib/libarchive.a
LIBSPROT = $(SPROT_DIR)/lib/libsprot.a
LIBSRAPI = $(LIBSRAPI_DIR)/lib/libsrapi.a
LIBAS = $(TOOLCHAIN_AS_DIR)/lib/libas.a
LIBELF = $(LIBELF_DIR)/lib/libelf.a
LIBEMIT = $(LIBEMIT_DIR)/lib/libemit.a
LIBTLS = $(LIBTLS_DIR)/lib/libtls.a
LIBCRYPTO = $(LIBCRYPTO_DIR)/lib/libcrypto.a
LIBDNS = $(LIBDNS_DIR)/lib/libdns.a

NATIVE_DYN_LDFLAGS = -m elf_x86_64 -pie --oformat=elf64-x86-64 \
                     -nostdlib -dynamic-linker /usr/lib/drld \
                     --export-dynamic

BIN = browser
SRC = src/main.c src/net.c src/tls.c src/ui.c src/loader.c src/svg.c \
      src/image.c src/resources.c src/render_debug.c src/response.c
OBJ = $(SRC:src/%.c=build/%.o)
WEB_SRC = web_api/dom.c web_api/events.c web_api/runtime.c web_api/mutation.c
OBJ += $(WEB_SRC:%.c=build/%.o)

.PHONY: all clean

all: $(BIN)

$(BIN): $(NATIVE_CRT0) $(OBJ) $(LIBHTML) $(LIBCSS) $(LIBJS) $(LIBG) $(LIBTTF) $(LIBSVG) \
    $(LIBIMAGE) $(LIBARCHIVE) $(LIBSPROT) $(LIBSRAPI) $(LIBAS) $(LIBELF) \
    $(LIBEMIT) $(LIBTLS) $(LIBCRYPTO) $(LIBDNS) $(NATIVE_SO)
	@echo "  LLD      $@"
	@$(LD) $(NATIVE_DYN_LDFLAGS) $(NATIVE_CRT0) $(OBJ) \
	    $(LIBHTML) $(LIBCSS) $(LIBJS) $(LIBG) $(LIBTTF) $(LIBIMAGE) $(LIBARCHIVE) \
	    $(LIBSVG) $(LIBSPROT) \
	    $(LIBSRAPI) \
	    $(LIBAS) $(LIBELF) $(LIBEMIT) \
	    $(LIBTLS) $(LIBCRYPTO) $(LIBDNS) \
	    $(NATIVE_SO) -o $@
	@echo "  SIZE    $@"
	@$(SIZE) $@

build/%.o: src/%.c Makefile include/browser.h $(LIBTLS_DIR)/include/libtls.h \
    $(LIBHTML_DIR)/include/html.h $(LIBARCHIVE_DIR)/include/libarchive.h
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

build/web_api/%.o: web_api/%.c Makefile web_api/web_api.h web_api/web_internal.h \
    include/browser.h $(LIBJS_DIR)/include/js.h $(LIBHTML_DIR)/include/html.h \
    $(LIBCSS_DIR)/include/css.h
	@mkdir -p $(dir $@)
	@echo "  CC       $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(LIBJS):
	$(MAKE) -C $(LIBJS_DIR)

$(LIBDNS):
	$(MAKE) -C $(LIBDNS_DIR)

clean:
	rm -rf build
	rm -f $(BIN)
