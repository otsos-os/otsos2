/* !DEFINES!

$define %type update_mock as repository response behavior
$define %func test_fail as procedure with args message
$define %func test_check as procedure with args condition, message
$define %func test_path as procedure with args output, root, suffix
$define %func test_write as procedure with args path, data
$define %func test_read as function with args path
$define %func test_absent as function with args path
$define %func test_response as function with args status, location, body,
	body size, output, output size
$define %func test_transport_body as function with args URL, body, size,
	status, location
$define %func test_release as function with args packages, size
$define %func test_config as procedure with args root, config, repository
$define %func test_lists as procedure with args root, metadata, packages
$define %func test_cleanup as procedure with args root
$define %func pm_transport_init as function with args transport, timeout,
	CA path
$define %func pm_transport_free as procedure with args transport
$define %func pm_transport_get as function with args transport, URL, data,
	size
$define %func pm_trust_inrelease as function with args config, repository,
	message, message size, release, release size, result
$define %func pm_trust_detached as function with args config, repository,
	release, release size, signature, signature size, result
$define %func pm_list_path as function with args lists, repository,
	component, architecture, path
$define %func dataOpen as function with args path, flags
$define %func dataClose as function with args handle
$define %func dataWriteFull as function with args handle, buffer, size
$define %func dataDir as function with args operation, path, new path
$define %func fsStat as function with args path, status
$define %func fsRename as function with args old path, new path
$define %func fsUnlink as function with args path
$define %func sysTimeInfo as function with args information
$define %func main as start with args void

*/

/* !SPACE!

$space %internal test_fail, test_check, test_path, test_write, test_read
$space %internal test_absent, test_response, test_transport_body
$space %internal test_release, test_config, test_lists, test_cleanup
$space %export pm_transport_init, pm_transport_free, pm_transport_get
$space %export pm_trust_inrelease, pm_trust_detached, pm_list_path
$space %export dataOpen, dataClose, dataWriteFull, dataDir
$space %export fsStat, fsRename, fsUnlink, sysTimeInfo, main

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES.
 */

#include <pm_catalogue.h>
#include <pm_transport.h>
#include <pm_trust.h>
#include <pm_update.h>

#include <libcrypto.h>
#include <native.h>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define TEST_NOW 1760000000ULL

enum update_mock {
	UPDATE_INRELEASE,
	UPDATE_REDIRECT,
	UPDATE_DETACHED,
	UPDATE_CYCLE
};

static const char test_packages[] =
	"Package: alpha\n"
	"Version: 1.0-1\n"
	"Architecture: amd64\n"
	"Filename: pool/main/a/alpha/alpha_1.0-1_amd64.deb\n"
	"Size: 1\n"
	"SHA256: 00000000000000000000000000000000"
	"00000000000000000000000000000000\n"
	"Description: Alpha package\n\n";

static enum update_mock test_mock;
static char *test_release_text;
static size_t test_release_size;
static int test_bad_index;
static int test_rename_count;
static int test_rename_fail;

static void
test_fail(const char *message)
{
	fprintf(stderr, "apt update test failed: %s\n", message);
	exit(1);
}

static void
test_check(int condition, const char *message)
{
	if (!condition) {
		test_fail(message);
	}
}

static void
test_path(char output[PATH_MAX], const char *root, const char *suffix)
{
	int length;

	length = snprintf(output, PATH_MAX, "%s%s", root, suffix);
	test_check(length >= 0 && length < PATH_MAX, "test path overflow");
}

static void
test_write(const char *path, const char *data)
{
	FILE *file;
	size_t size;

	file = fopen(path, "wb");
	test_check(file != NULL, "open test file");
	size = strlen(data);
	test_check(fwrite(data, 1, size, file) == size, "write test file");
	test_check(fclose(file) == 0, "close test file");
}

static char *
test_read(const char *path)
{
	FILE *file;
	char *data;
	long size;

	file = fopen(path, "rb");
	test_check(file != NULL, "read test file");
	test_check(fseek(file, 0, SEEK_END) == 0, "seek test file");
	size = ftell(file);
	test_check(size >= 0 && fseek(file, 0, SEEK_SET) == 0,
	    "size test file");
	data = malloc((size_t)size + 1);
	test_check(data != NULL, "allocate test file");
	test_check(fread(data, 1, (size_t)size, file) == (size_t)size,
	    "load test file");
	data[size] = 0;
	test_check(fclose(file) == 0, "close loaded file");
	return (data);
}

static int
test_absent(const char *path)
{
	struct stat status;

	return (stat(path, &status) != 0 && errno == ENOENT);
}

static int
test_response(unsigned int status, const char *location, const void *body,
    size_t body_size, unsigned char **output, size_t *output_size)
{
	const char *reason;
	char header[512];
	unsigned char *data;
	int header_size;

	reason = status == 200 ? "OK" : status == 302 ? "Found" :
	    status == 404 ? "Not Found" : "Error";
	if (location == NULL) {
		header_size = snprintf(header, sizeof(header),
		    "HTTP/1.1 %u %s\r\nContent-Length: %zu\r\n\r\n",
		    status, reason, body_size);
	} else {
		header_size = snprintf(header, sizeof(header),
		    "HTTP/1.1 %u %s\r\nLocation: %s\r\n"
		    "Content-Length: %zu\r\n\r\n", status, reason, location,
		    body_size);
	}
	if (header_size < 0 || (size_t)header_size >= sizeof(header) ||
	    body_size > SIZE_MAX - (size_t)header_size) {
		return (PKG_EOVERFLOW);
	}
	data = malloc((size_t)header_size + body_size);
	if (data == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(data, header, (size_t)header_size);
	memcpy(data + header_size, body, body_size);
	*output = data;
	*output_size = (size_t)header_size + body_size;
	return (PKG_OK);
}

static int
test_transport_body(const struct pm_url *url, const void **body, size_t *size,
    unsigned int *status, const char **location)
{
	static char damaged[sizeof(test_packages) - 1];

	*body = "";
	*size = 0;
	*status = 200;
	*location = NULL;
	if (strstr(url->path, "/InRelease.redirect") != NULL) {
		*body = test_release_text;
		*size = test_release_size;
	} else if (strstr(url->path, "/InRelease") != NULL) {
		if (test_mock == UPDATE_DETACHED) {
			*status = 404;
		} else if (test_mock == UPDATE_CYCLE) {
			*status = 302;
			*location = "InRelease";
		} else if (test_mock == UPDATE_REDIRECT) {
			*status = 302;
			*location = "InRelease.redirect";
		} else {
			*body = test_release_text;
			*size = test_release_size;
		}
	} else if (strstr(url->path, "/Release.gpg") != NULL) {
		*body = "test signature";
		*size = strlen(*body);
	} else if (strstr(url->path, "/Release") != NULL) {
		*body = test_release_text;
		*size = test_release_size;
	} else if (strstr(url->path, "/Packages") != NULL ||
	    strstr(url->path, "/by-hash/SHA256/") != NULL) {
		if (test_bad_index) {
			memcpy(damaged, test_packages, sizeof(damaged));
			damaged[0] ^= 1;
			*body = damaged;
		} else {
			*body = test_packages;
		}
		*size = sizeof(test_packages) - 1;
	} else {
		*status = 404;
	}
	return (PKG_OK);
}

static char *
test_release(const void *packages, size_t size)
{
	lc_sha256_ctx context;
	uint8_t digest[32];
	char hex[65];
	char *release;
	size_t capacity, i;
	int length;

	lc_sha256_init(&context);
	lc_sha256_update(&context, packages, size);
	lc_sha256_final(&context, digest);
	for (i = 0; i < sizeof(digest); i++) {
		snprintf(hex + i * 2, 3, "%02x", digest[i]);
	}
	capacity = 1024;
	release = malloc(capacity);
	test_check(release != NULL, "allocate Release");
	length = snprintf(release, capacity,
	    "Origin: Test\nLabel: Test\nSuite: stable\nCodename: stable\n"
	    "Components: main\nArchitectures: amd64\n"
	    "Date: Wed, 08 Oct 2025 00:00:00 UTC\n"
	    "Valid-Until: Tue, 08 Oct 2030 00:00:00 UTC\n"
	    "Acquire-By-Hash: yes\nSHA256:\n %s %zu "
	    "main/binary-amd64/Packages\n", hex, size);
	test_check(length >= 0 && (size_t)length < capacity,
	    "format Release");
	test_release_size = (size_t)length;
	return (release);
}

static void
test_config(const char *root, struct pm_config *config,
    struct pm_repository *repository)
{
	static char *components[] = { "main" };
	static char *architectures[] = { "amd64" };
	static char lists[PATH_MAX];

	memset(config, 0, sizeof(*config));
	memset(repository, 0, sizeof(*repository));
	test_path(lists, root, "/lists");
	repository->name = "test";
	repository->uri = "https://repo.test/debian";
	repository->suite = "stable";
	repository->components = components;
	repository->component_count = 1;
	repository->architectures = architectures;
	repository->architecture_count = 1;
	repository->enabled = 1;
	config->repositories = repository;
	config->repository_count = 1;
	config->root_path = (char *)root;
	config->lists_path = lists;
	config->timeout_seconds = 30;
	config->check_valid_until = 1;
}

static void
test_lists(const char *root, const char *metadata, const char *packages)
{
	char path[PATH_MAX];
	char *data;

	test_path(path, root, "/lists/test/InRelease");
	data = test_read(path);
	test_check(strcmp(data, metadata) == 0, "stored InRelease");
	free(data);
	test_path(path, root,
	    "/lists/test/main/binary-amd64/Packages");
	data = test_read(path);
	test_check(strcmp(data, packages) == 0, "stored Packages");
	free(data);
}

static void
test_cleanup(const char *root)
{
	static const char *const files[] = {
	    "/lists/test/main/binary-amd64/Packages",
	    "/lists/test/main/binary-amd64/Packages.new",
	    "/lists/test/main/binary-amd64/Packages.old",
	    "/lists/test/InRelease", "/lists/test/InRelease.new",
	    "/lists/test/InRelease.old", "/lists/test/Release",
	    "/lists/test/Release.new", "/lists/test/Release.old",
	    "/lists/test/Release.gpg", "/lists/test/Release.gpg.new",
	    "/lists/test/Release.gpg.old"
	};
	static const char *const directories[] = {
	    "/lists/test/main/binary-amd64", "/lists/test/main",
	    "/lists/test", "/lists"
	};
	char path[PATH_MAX];
	size_t i;

	for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
		test_path(path, root, files[i]);
		(void)unlink(path);
	}
	for (i = 0; i < sizeof(directories) / sizeof(directories[0]); i++) {
		test_path(path, root, directories[i]);
		(void)rmdir(path);
	}
	(void)rmdir(root);
}

int
pm_transport_init(struct pm_transport *transport, uint32_t timeout,
	const char *ca_path)
{
	(void)ca_path;
	memset(transport, 0, sizeof(*transport));
	transport->timeout_seconds = timeout;
	return (timeout == 0 ? PKG_EINVAL : PKG_OK);
}

void
pm_transport_free(struct pm_transport *transport)
{
	memset(transport, 0, sizeof(*transport));
}

int
pm_transport_get(struct pm_transport *transport, const struct pm_url *url,
    unsigned char **data, size_t *size)
{
	const void *body;
	const char *location;
	size_t body_size;
	unsigned int status;
	int ret;

	(void)transport;
	ret = test_transport_body(url, &body, &body_size, &status, &location);
	if (ret != PKG_OK) {
		return (ret);
	}
	return (test_response(status, location, body, body_size, data, size));
}

int
pm_trust_inrelease(const struct pm_config *config,
    const struct pm_repository *repository, const void *message,
    size_t message_size, char **release, size_t *release_size,
    struct lopgp_result *result)
{
	(void)config;
	(void)repository;
	memset(result, 0, sizeof(*result));
	*release = malloc(message_size + 1);
	if (*release == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(*release, message, message_size);
	(*release)[message_size] = 0;
	*release_size = message_size;
	return (PKG_OK);
}

int
pm_trust_detached(const struct pm_config *config,
    const struct pm_repository *repository, const void *release,
    size_t release_size, const void *signature, size_t signature_size,
    struct lopgp_result *result)
{
	(void)config;
	(void)repository;
	(void)release;
	(void)release_size;
	memset(result, 0, sizeof(*result));
	return (signature_size == strlen("test signature") &&
	    memcmp(signature, "test signature", signature_size) == 0 ?
	    PKG_OK : PKG_EVERIFY);
}

int
pm_list_path(const char *lists, const char *repository, const char *component,
    const char *architecture, char **path)
{
	size_t size;
	int length;

	size = strlen(lists) + strlen(repository) + strlen(component) +
	    strlen(architecture) + sizeof("///binary-/Packages");
	*path = malloc(size);
	if (*path == NULL) {
		return (PKG_ENOMEM);
	}
	length = snprintf(*path, size, "%s/%s/%s/binary-%s/Packages", lists,
	    repository, component, architecture);
	if (length < 0 || (size_t)length >= size) {
		free(*path);
		*path = NULL;
		return (PKG_EOVERFLOW);
	}
	return (PKG_OK);
}

int
dataOpen(const char *path, int flags)
{
	int host_flags;

	host_flags = flags & API_OPEN_WRITE ? O_WRONLY : O_RDONLY;
	if (flags & API_OPEN_CREATE) {
		host_flags |= O_CREAT;
	}
	if (flags & API_OPEN_TRUNC) {
		host_flags |= O_TRUNC;
	}
	return (open(path, host_flags, 0666));
}

int
dataClose(int handle)
{
	return (close(handle));
}

int
dataWriteFull(int handle, const void *buffer, size_t size)
{
	const unsigned char *bytes;
	ssize_t written;
	size_t offset;

	bytes = buffer;
	offset = 0;
	while (offset < size) {
		written = write(handle, bytes + offset, size - offset);
		if (written <= 0) {
			return (-1);
		}
		offset += (size_t)written;
	}
	return (0);
}

int
dataDir(uint32_t operation, const char *path, const char *new_path)
{
	(void)new_path;
	if (operation != API_DATA_DIR_MKDIR) {
		errno = EINVAL;
		return (-1);
	}
	return (mkdir(path, 0777));
}

int
fsStat(const char *path, struct api_fs_stat *status, uint32_t flags)
{
	struct stat host;
	int ret;

	ret = (flags & API_FS_STAT_NOFOLLOW) != 0 ?
	    lstat(path, &host) : stat(path, &host);
	if (ret != 0) {
		return (-1);
	}
	memset(status, 0, sizeof(*status));
	status->type = S_ISDIR(host.st_mode) ? API_FS_TYPE_DIR :
	    API_FS_TYPE_REG;
	status->size = (uint64_t)host.st_size;
	status->mount_id = (uint32_t)host.st_dev;
	return (0);
}

int
fsRename(const char *old_path, const char *new_path)
{
	test_rename_count++;
	if (test_rename_fail != 0 && test_rename_count == test_rename_fail) {
		errno = EIO;
		return (-1);
	}
	return (rename(old_path, new_path));
}

int
fsUnlink(const char *path)
{
	return (unlink(path));
}

int
sysTimeInfo(struct api_timeinfo *information)
{
	memset(information, 0, sizeof(*information));
	information->wall_sec = TEST_NOW;
	return (0);
}

void	host_transaction_paths(const char *, const char *);
void	host_transaction_reject_commit(void);

int
main(void)
{
	struct pm_repository repository;
	struct pm_config config;
	char template[] = "/tmp/otsos-pkg-update-XXXXXX";
	char path[PATH_MAX], temporary[PATH_MAX];
	char *root, *data;
	int ret;

	root = mkdtemp(template);
	test_check(root != NULL, "create temporary directory");
	test_release_text = test_release(test_packages,
	    sizeof(test_packages) - 1);
	host_transaction_paths(root, NULL);
	test_config(root, &config, &repository);
	test_mock = UPDATE_REDIRECT;
	host_transaction_reject_commit();
	ret = pm_update_run(&config);
	test_check(ret == PKG_EIO, "publish reports commit failure");
	ret = pm_update_run(&config);
	test_check(ret == PKG_OK, "redirect/by-hash update");
	test_lists(root, test_release_text, test_packages);

	test_path(path, root, "/lists/test/InRelease");
	test_write(path, "old metadata");
	test_path(path, root,
	    "/lists/test/main/binary-amd64/Packages");
	test_write(path, "old packages");
	test_bad_index = 1;
	ret = pm_update_run(&config);
	test_check(ret == PKG_EVERIFY, "reject wrong index digest");
	test_path(path, root, "/lists/test/InRelease");
	data = test_read(path);
	test_check(strcmp(data, "old metadata") == 0,
	    "metadata unchanged after digest failure");
	free(data);
	test_path(temporary, root, "/lists/test/InRelease.new");
	test_check(test_absent(temporary), "remove failed metadata stage");
	test_bad_index = 0;

	test_rename_count = 0;
	test_rename_fail = 4;
	ret = pm_update_run(&config);
	test_check(ret == PKG_EIO, "report commit rename failure");
	test_rename_fail = 0;
	test_path(path, root, "/lists/test/InRelease");
	data = test_read(path);
	test_check(strcmp(data, "old metadata") == 0,
	    "rollback metadata after rename failure");
	free(data);
	test_path(path, root,
	    "/lists/test/main/binary-amd64/Packages");
	data = test_read(path);
	test_check(strcmp(data, "old packages") == 0,
	    "rollback packages after rename failure");
	free(data);

	test_mock = UPDATE_CYCLE;
	ret = pm_update_run(&config);
	test_check(ret == PKG_EVERIFY, "reject redirect cycle");

	test_mock = UPDATE_DETACHED;
	ret = pm_update_run(&config);
	test_check(ret == PKG_OK, "detached Release update");
	test_path(path, root, "/lists/test/Release");
	data = test_read(path);
	test_check(strcmp(data, test_release_text) == 0, "stored Release");
	free(data);
	test_path(path, root, "/lists/test/Release.gpg");
	data = test_read(path);
	test_check(strcmp(data, "test signature") == 0,
	    "stored Release signature");
	free(data);

	free(test_release_text);
	test_cleanup(root);
	printf("apt update: redirect, by-hash, verification and "
	    "rollback passed\n");
	return (0);
}
