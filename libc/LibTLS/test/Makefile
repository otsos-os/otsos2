# Host build of the LibTLS/LibCrypto test suite.
#
# This is deliberately separate from the OS build: it compiles the same
# sources for the host with the host's libc so they can be run, and it
# links the oracle against OpenSSL, which the OS build never does.
#
# usage: make -C libc/LibTLS/test run
#
# The live half of the suite needs a server to talk to.  "make certs"
# generates the two certificates it is run against, and the three commands
# below are the servers it expects, on the ports the runs in the notes use:
#
#   build/srv-cert.pem  TLS 1.3 and TLS 1.2, ECDSA key, port 4443 and 4448
#   build/rsa-cert.pem  TLS 1.2, RSA key, port 4451
#
#   openssl s_server -accept 4443 -cert build/srv-cert.pem -key build/srv-key.pem -tls1_3 -www
#   openssl s_server -accept 4448 -cert build/srv-cert.pem -key build/srv-key.pem -tls1_2 -www
#   openssl s_server -accept 4451 -cert build/rsa-cert.pem -key build/rsa-key.pem -tls1_2 -www
#
# Both key types matter: a server signs its TLS 1.2 key exchange with the
# key in its certificate, so the ECDSA suites and the RSA suites exercise
# two different halves of the signature code.

CC		?= clang
ROOT		= ../../..
LIBCRYPTO	= $(ROOT)/libc/LibCrypto
LIBTLS		= $(ROOT)/libc/LibTLS
OPENSSL_INC	?= /usr/include
OPENSSL_LIB	?= /usr/lib/x86_64-linux-gnu

CFLAGS		= -O1 -g -Wall -Wextra -Wno-unused-parameter -I. \
		  -I$(LIBTLS)/include -I$(LIBCRYPTO)/include

CRYPTO_SRC	= $(wildcard $(LIBCRYPTO)/src/*.c)
TLS_SRC		= $(wildcard $(LIBTLS)/src/*.c)
TEST_SRC	= testutil.c tls_test.c tls_test_pki.c tls_test_net.c tls_main.c \
		  hostshim.c
# Every object depends on every header of both libraries: a changed limit in
# libtls.h has to rebuild the sources that read it, and a missing dependency
# here means silently testing the previous build.
HDRS		= $(wildcard $(LIBTLS)/include/*.h) \
		  $(wildcard $(LIBTLS)/src/*.h) \
		  $(wildcard $(LIBCRYPTO)/include/*.h) \
		  $(wildcard $(LIBCRYPTO)/src/*.h)
# The two libraries both have a rsa.c, so the objects are kept apart by
# directory rather than by file name.
CRYPTO_OBJ	= $(patsubst $(LIBCRYPTO)/src/%.c,build/crypto/%.o,$(CRYPTO_SRC))
TLS_OBJ		= $(patsubst $(LIBTLS)/src/%.c,build/tls/%.o,$(TLS_SRC))
LIB_OBJ		= $(CRYPTO_OBJ) $(TLS_OBJ)
TEST_OBJ	= $(patsubst %.c,build/test_%.o,$(TEST_SRC))

.PHONY: all run oracle certs clean

all: build/tls_test build/oracle

build:
	@mkdir -p build

build/crypto/%.o: $(LIBCRYPTO)/src/%.c $(HDRS)
	@mkdir -p build/crypto
	$(CC) $(CFLAGS) -c $< -o $@

build/tls/%.o: $(LIBTLS)/src/%.c $(HDRS)
	@mkdir -p build/tls
	$(CC) $(CFLAGS) -c $< -o $@

build/test_%.o: %.c testutil.h test.h $(HDRS) | build
	$(CC) $(CFLAGS) -c $< -o $@

build/tls_test: $(LIB_OBJ) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $@ $(LIB_OBJ) $(TEST_OBJ)

build/oracle: oracle.c | build
	$(CC) -O1 -g -Wall -Wextra -I$(OPENSSL_INC) -o $@ oracle.c \
	    -L$(OPENSSL_LIB) -lcrypto

# The test certificates, self-signed and short lived.  They are never
# committed: the live tests take the path to the bundle on the command
# line, and the local servers are started by hand.
certs: build/srv-cert.pem build/rsa-cert.pem

build/srv-cert.pem: | build
	openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 \
	    -keyout build/srv-key.pem -out $@ -days 30 -nodes \
	    -subj "/CN=localhost" \
	    -addext "subjectAltName=DNS:localhost,IP:127.0.0.1"

build/rsa-cert.pem: | build
	openssl req -x509 -newkey rsa:2048 \
	    -keyout build/rsa-key.pem -out $@ -days 30 -nodes \
	    -subj "/CN=localhost" \
	    -addext "subjectAltName=DNS:localhost,IP:127.0.0.1"

vectors: build/oracle gen.py
	python3 gen.py vectors
	LD_LIBRARY_PATH=$(OPENSSL_LIB) build/oracle gcm 30 > vectors/gcm.txt
	LD_LIBRARY_PATH=$(OPENSSL_LIB) build/oracle ecdh 12 > vectors/ecdh.txt
	LD_LIBRARY_PATH=$(OPENSSL_LIB) build/oracle sig 21 > vectors/sig.txt

run: build/tls_test vectors
	LD_LIBRARY_PATH=$(OPENSSL_LIB) build/tls_test vectors

clean:
	rm -rf build
