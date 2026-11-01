/* !DEFINES!

$define %func test_fail as procedure with args name
$define %func test_check as procedure with args condition, name
$define %func digest_hex as procedure with args bytes, size, output
$define %func response_set as procedure with args status, body, size
$define %func pm_transport_get as function with args transport, URL, data,
	size
$define %func main as start with args void

*/

/* !SPACE!

$space %internal test_fail, test_check, digest_hex, response_set
$space %export pm_transport_get, main

*/

#include <pm_archive.h>

#include <libcrypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *mock_response;
static size_t mock_response_size;

static void
test_fail(const char *name)
{
	fprintf(stderr, "archive test failed: %s\n", name);
	exit(1);
}

static void
test_check(int condition, const char *name)
{
	if (!condition) {
		test_fail(name);
	}
}

static void
digest_hex(const unsigned char *bytes, size_t size, char *output)
{
	static const char digits[] = "0123456789abcdef";
	size_t i;

	for (i = 0; i < size; i++) {
		output[i * 2] = digits[bytes[i] >> 4];
		output[i * 2 + 1] = digits[bytes[i] & 15];
	}
	output[size * 2] = 0;
}

static void
response_set(unsigned int status, const void *body, size_t size)
{
	char header[128];
	int length;

	free(mock_response);
	length = snprintf(header, sizeof(header),
	    "HTTP/1.1 %u Result\r\nContent-Length: %zu\r\n\r\n",
	    status, size);
	test_check(length > 0 && (size_t)length < sizeof(header),
	    "response header");
	mock_response_size = (size_t)length + size;
	mock_response = malloc(mock_response_size);
	test_check(mock_response != NULL, "response allocation");
	memcpy(mock_response, header, (size_t)length);
	memcpy(mock_response + length, body, size);
}

int
pm_transport_get(struct pm_transport *transport, const struct pm_url *url,
    unsigned char **data, size_t *size)
{
	(void)transport;
	test_check(strcmp(url->host, "repo.test") == 0, "repository host");
	test_check(strcmp(url->path, "/debian/pool/a.deb") == 0,
	    "archive URL");
	*data = malloc(mock_response_size);
	if (*data == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(*data, mock_response, mock_response_size);
	*size = mock_response_size;
	return (PKG_OK);
}

int
main(void)
{
	static const unsigned char archive[] = "native deb bytes";
	struct pm_repository repository;
	struct pm_transport transport;
	struct pkg_package package;
	struct pm_config config;
	unsigned char sha256[LC_SHA256_DIGEST_SIZE];
	unsigned char sha512[LC_SHA512_DIGEST_SIZE];
	unsigned char *data;
	char sha256_text[LC_SHA256_DIGEST_SIZE * 2 + 1];
	char sha512_text[LC_SHA512_DIGEST_SIZE * 2 + 1];
	size_t size;
	int ret;

	memset(&repository, 0, sizeof(repository));
	memset(&transport, 0, sizeof(transport));
	memset(&package, 0, sizeof(package));
	memset(&config, 0, sizeof(config));
	repository.name = "debian";
	repository.uri = "https://repo.test/debian";
	config.repositories = &repository;
	config.repository_count = 1;
	config.lists_path = "/var/lib/pkg/lists";
	package.origin = "/var/lib/pkg/lists/debian/main/binary-amd64/Packages";
	package.field[PKG_FILENAME] = "pool/a.deb";
	package.archive_size = sizeof(archive) - 1;
	lc_sha256(archive, sizeof(archive) - 1, sha256);
	lc_sha512(archive, sizeof(archive) - 1, sha512);
	digest_hex(sha256, sizeof(sha256), sha256_text);
	digest_hex(sha512, sizeof(sha512), sha512_text);
	package.field[PKG_SHA256] = sha256_text;
	package.field[PKG_SHA512] = sha512_text;
	response_set(200, archive, sizeof(archive) - 1);
	ret = pm_archive_fetch(&config, &package, &transport, &data, &size);
	test_check(ret == PKG_OK && size == sizeof(archive) - 1 &&
	    memcmp(data, archive, size) == 0, "verified archive");
	free(data);
	package.field[PKG_SHA512] = "";
	ret = pm_archive_fetch(&config, &package, &transport, &data, &size);
	test_check(ret == PKG_OK, "SHA256-only archive metadata");
	free(data);
	package.field[PKG_SHA512] = sha512_text;

	mock_response[mock_response_size - 1] ^= 1;
	ret = pm_archive_fetch(&config, &package, &transport, &data, &size);
	test_check(ret == PKG_EVERIFY, "damaged archive");
	response_set(404, "missing", 7);
	ret = pm_archive_fetch(&config, &package, &transport, &data, &size);
	test_check(ret == PKG_ENOTFOUND, "HTTP status");
	package.origin = "/var/lib/pkg/lists/other/main/binary-amd64/Packages";
	ret = pm_archive_fetch(&config, &package, &transport, &data, &size);
	test_check(ret == PKG_EFORMAT, "unknown origin");
	package.origin = "/var/lib/pkg/lists/debian/main/binary-amd64/Packages";
	package.field[PKG_FILENAME] = "../escape.deb";
	ret = pm_archive_fetch(&config, &package, &transport, &data, &size);
	test_check(ret == PKG_EFORMAT, "unsafe filename");

	free(mock_response);
	printf("apt archive: URL, size and strong digest checks passed\n");
	return (0);
}
