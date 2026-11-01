CC = clang
ROOT = ../..
ARCHIVE = $(ROOT)/LibArchive
CRYPTO = $(ROOT)/LibCrypto
CFLAGS = -std=c11 -O1 -g -Wall -Wextra -Werror \
	-fsanitize=address,undefined -fno-omit-frame-pointer \
	-I../include -I$(ARCHIVE)/include -I$(CRYPTO)/include \
	-idirafter $(ROOT)/native/include
SRC = core.c ../src/version.c ../src/control.c ../src/relation.c \
	../src/database.c ../src/solver.c $(ARCHIVE)/src/inflate.c \
	$(ARCHIVE)/src/ar.c $(ARCHIVE)/src/tar.c \
	$(ARCHIVE)/src/gzip_stream.c $(ARCHIVE)/src/xz.c \
	$(CRYPTO)/src/sha256.c $(CRYPTO)/src/util.c

.PHONY: all check check-deb
all: build/pkg_tests build/deb_tests

build/pkg_tests: $(SRC) $(wildcard ../include/*.h) \
    $(wildcard $(ARCHIVE)/include/*.h)
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(SRC) -o $@

build/deb_tests: deb_test.c host_fault.c host_fault.h ../src/deb.c \
    $(filter-out core.c,$(SRC)) $(wildcard ../include/*.h)
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) deb_test.c host_fault.c ../src/deb.c \
	    $(filter-out core.c,$(SRC)) \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

# Host checks only; the normal OS build never runs these tests.
check: build/pkg_tests
	python3 fixtures.py
	./build/pkg_tests
	python3 run_archives.py

check-deb: build/deb_tests
	python3 run_deb.py
