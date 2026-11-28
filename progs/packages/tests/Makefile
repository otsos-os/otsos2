CC = clang
ROOT = ../../..
PKG = $(ROOT)/libc/LibPkg
ARCHIVE = $(ROOT)/libc/LibArchive
CRYPTO = $(ROOT)/libc/LibCrypto
OPENPGP = $(ROOT)/libc/LibOpenPGP
CFLAGS = -std=c11 -O1 -g -Wall -Wextra -Werror \
	-fsanitize=address,undefined -fno-omit-frame-pointer \
	-I../include -I$(PKG)/include -I$(ARCHIVE)/include \
	-I$(CRYPTO)/include -I$(OPENPGP)/include
SRC = ../src/dpkg_deb.c ../src/file.c $(wildcard $(PKG)/src/*.c) \
	$(ARCHIVE)/src/inflate.c $(ARCHIVE)/src/ar.c $(ARCHIVE)/src/tar.c \
	$(ARCHIVE)/src/gzip_stream.c $(ARCHIVE)/src/xz.c \
	$(CRYPTO)/src/sha256.c $(CRYPTO)/src/util.c
HDR = $(wildcard ../include/*.h) $(wildcard $(PKG)/include/*.h) \
	$(wildcard $(ARCHIVE)/include/*.h) $(CRYPTO)/include/libcrypto.h

RELEASE_SRC = release_probe.c ../src/release.c ../src/file.c \
	$(PKG)/src/control.c $(PKG)/tests/host_fault.c \
	$(CRYPTO)/src/sha256.c $(CRYPTO)/src/sha512.c $(CRYPTO)/src/util.c
CACHE_SRC = ../src/apt_cache.c ../src/catalogue.c ../src/config.c \
	../src/release.c ../src/file.c registry_host.c \
	$(PKG)/src/database.c $(PKG)/src/control.c $(PKG)/src/version.c \
	$(PKG)/src/relation.c $(CRYPTO)/src/sha256.c $(CRYPTO)/src/sha512.c \
	$(CRYPTO)/src/util.c
APT_SRC = ../src/apt.c ../src/catalogue.c ../src/config.c ../src/plan.c \
	../src/query.c ../src/release.c ../src/state.c ../src/file.c \
	registry_host.c apt_stub.c \
	$(PKG)/src/database.c $(PKG)/src/control.c $(PKG)/src/version.c \
	$(PKG)/src/relation.c $(PKG)/src/solver.c $(CRYPTO)/src/sha256.c \
	$(CRYPTO)/src/sha512.c $(CRYPTO)/src/util.c
TRUST_SRC = trust_probe.c ../src/trust.c ../src/file.c ../src/release.c \
	../src/config.c registry_host.c $(PKG)/src/control.c \
	$(wildcard $(OPENPGP)/src/*.c) \
	$(CRYPTO)/src/sha1.c $(CRYPTO)/src/sha256.c \
	$(CRYPTO)/src/sha512.c $(CRYPTO)/src/util.c \
	$(CRYPTO)/src/bignum.c $(CRYPTO)/src/rsa.c
HTTP_SRC = http_test.c ../src/http.c $(PKG)/tests/host_fault.c
UPDATE_SRC = update_test.c host_transaction.c ../src/update.c ../src/fetch.c \
	../src/http.c ../src/release.c \
	$(PKG)/src/control.c $(PKG)/src/database.c $(PKG)/src/relation.c \
	$(PKG)/src/version.c $(ARCHIVE)/src/inflate.c \
	$(ARCHIVE)/src/gzip_stream.c $(ARCHIVE)/src/xz.c \
	$(CRYPTO)/src/sha256.c $(CRYPTO)/src/sha512.c \
	$(CRYPTO)/src/util.c
ARCHIVE_TEST_SRC = archive_test.c ../src/archive.c ../src/fetch.c \
	../src/http.c ../src/release.c $(PKG)/src/control.c \
	$(PKG)/src/database.c $(PKG)/src/relation.c $(PKG)/src/version.c \
	$(CRYPTO)/src/sha256.c \
	$(CRYPTO)/src/sha512.c $(CRYPTO)/src/util.c
APPLY_TEST_SRC = apply_test.c host_transaction.c ../src/apply.c \
	../src/catalogue.c ../src/file.c ../src/release.c ../src/state.c \
	$(PKG)/src/control.c $(PKG)/src/database.c $(PKG)/src/deb.c \
	$(PKG)/src/relation.c $(PKG)/src/version.c \
	$(ARCHIVE)/src/inflate.c $(ARCHIVE)/src/ar.c $(ARCHIVE)/src/tar.c \
	$(ARCHIVE)/src/gzip_stream.c $(ARCHIVE)/src/xz.c \
	$(CRYPTO)/src/sha256.c $(CRYPTO)/src/sha512.c $(CRYPTO)/src/util.c

.PHONY: all check check-release check-cache check-apt check-trust check-http
.PHONY: check-update check-archive check-apply
all: build/dpkg-deb build/release-probe build/apt-cache build/trust-probe \
	build/http-tests build/update-tests build/archive-tests build/apt

build/archive-tests: $(ARCHIVE_TEST_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(ARCHIVE_TEST_SRC) -o $@

check-archive: build/archive-tests
	./build/archive-tests

build/apply-tests: $(APPLY_TEST_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) -D_XOPEN_SOURCE=700 -include sys/types.h \
		-idirafter $(ROOT)/libc/native/include $(APPLY_TEST_SRC) -o $@

check-apply: build/apply-tests
	python3 run_apply.py

build/dpkg-deb: $(SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(SRC) -o $@

check: build/dpkg-deb
	$(MAKE) -C $(PKG)/tests check-deb
	python3 run_cli.py

build/release-probe: $(RELEASE_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(RELEASE_SRC) \
		-Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

check-release: build/release-probe
	python3 run_release.py

build/apt-cache: $(CACHE_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L -include sys/types.h \
		-idirafter $(ROOT)/libc/native/include $(CACHE_SRC) -o $@

check-cache: build/apt-cache
	python3 run_cache.py

build/apt: $(APT_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L -include sys/types.h \
		-idirafter $(ROOT)/libc/native/include $(APT_SRC) -o $@

check-apt: build/apt
	python3 run_apt.py

build/trust-probe: $(TRUST_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L -include sys/types.h \
		-idirafter $(ROOT)/libc/native/include $(TRUST_SRC) -o $@

check-trust: build/trust-probe
	python3 run_trust.py

build/http-tests: $(HTTP_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) $(HTTP_SRC) \
		-Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

check-http: build/http-tests
	./build/http-tests

build/update-tests: $(UPDATE_SRC) $(HDR) Makefile
	mkdir -p build
	@echo "  CC       $@"
	@$(CC) $(CFLAGS) -D_XOPEN_SOURCE=700 -include sys/types.h \
		-idirafter $(ROOT)/libc/native/include $(UPDATE_SRC) -o $@

check-update: build/update-tests
	./build/update-tests

