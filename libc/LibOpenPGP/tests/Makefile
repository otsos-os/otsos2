CC = clang
ROOT = ../../..
OPENPGP = ..
CRYPTO = $(ROOT)/libc/LibCrypto
CFLAGS = -std=c11 -O1 -g -Wall -Wextra -Werror \
	-fsanitize=address,undefined -fno-omit-frame-pointer \
	-I$(OPENPGP)/include -I$(CRYPTO)/include
SRC = probe.c $(wildcard $(OPENPGP)/src/*.c) \
	$(CRYPTO)/src/sha1.c $(CRYPTO)/src/sha256.c \
	$(CRYPTO)/src/sha512.c $(CRYPTO)/src/util.c \
	$(CRYPTO)/src/bignum.c $(CRYPTO)/src/rsa.c
HDR = $(wildcard $(OPENPGP)/include/*.h) $(wildcard $(OPENPGP)/src/*.h) \
	$(CRYPTO)/include/libcrypto.h

.PHONY: all check
all: build/openpgp-probe

build/openpgp-probe: $(SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(SRC) -o $@

check: build/openpgp-probe
	python3 run.py

clean:
	rm -rf build
