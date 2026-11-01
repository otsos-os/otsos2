CC = clang
CFLAGS = -std=c11 -O1 -g -Wall -Wextra -Werror \
	-fsanitize=address,undefined -fno-omit-frame-pointer -I../include

SRC = dns_test.c ../src/dns.c
HDR = ../include/libdns.h

.PHONY: all check clean
all: build/dns-tests

build/dns-tests: $(SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(SRC) -o $@

check: build/dns-tests
	./build/dns-tests

clean:
	rm -rf build
