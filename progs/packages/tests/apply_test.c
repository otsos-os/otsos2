/* !DEFINES!

$define %func test_fail as procedure with args message
$define %func test_check as procedure with args condition, message
$define %func test_read as function with args path, buffer, capacity
$define %func test_import as function with args database, text, flags, package
$define %func pm_archive_fetch as function with args config, package,
	transport, data, size
$define %func pm_transport_init as function with args transport, timeout, CA
$define %func pm_transport_free as procedure with args transport
$define %func ioGetStandard as function with args index
$define %func conGetSize as function with args handle, size
$define %func dataOpen as function with args path, flags
$define %func dataClose as function with args handle
$define %func dataWriteFull as function with args handle, data, size
$define %func dataDir as function with args operation, path, new path
$define %func fsStat as function with args path, status, flags
$define %func fsSetAttr as function with args path, attributes
$define %func fsRename as function with args old path, new path
$define %func fsUnlink as function with args path
$define %func fsLinkNew as function with args target, path, flags
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal test_fail, test_check, test_read, test_import
$space %export pm_archive_fetch, pm_transport_init, pm_transport_free
$space %export ioGetStandard, conGetSize
$space %export dataOpen, dataClose, dataWriteFull, dataDir
$space %export fsStat, fsSetAttr, fsRename, fsUnlink, fsLinkNew, main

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

#include <pm_apply.h>
#include <pm_archive.h>
#include <pm_file.h>
#include <pm_release.h>

#include <errno.h>
#include <fcntl.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static const char *test_archive_one;
static const char *test_archive_two;
static const char *test_fail_rename;

static void
test_fail(const char *message)
{
	fprintf(stderr, "apply test failed: %s\n", message);
	exit(1);
}

static void
test_check(int condition, const char *message)
{
	if (!condition) {
		test_fail(message);
	}
}

static size_t
test_read(const char *path, char *buffer, size_t capacity)
{
	FILE *stream;
	size_t size;

	stream = fopen(path, "rb");
	test_check(stream != NULL, "open result file");
	size = fread(buffer, 1, capacity - 1, stream);
	test_check(!ferror(stream) && fclose(stream) == 0, "read result file");
	buffer[size] = 0;
	return (size);
}

static int
test_import(struct pkg_db *database, const char *text, uint32_t flags,
    struct pkg_package **package)
{
	size_t initial;
	int ret;

	initial = database->count;
	ret = pkg_db_import(database, text, strlen(text), "test");
	if (ret == PKG_OK) {
		test_check(database->count == initial + 1, "one imported package");
		database->packages[initial].flags = flags;
		*package = &database->packages[initial];
	}
	return (ret);
}

int
pm_archive_fetch(const struct pm_config *config,
    const struct pkg_package *package, struct pm_transport *transport,
    unsigned char **data, size_t *size)
{
	const char *path, *version;
	char *bytes;
	int ret;

	(void)config;
	(void)transport;
	version = pkg_package_field(package, PKG_VERSION);
	path = strcmp(version, "1") == 0 ? test_archive_one : test_archive_two;
	ret = pm_file_read_all(path, &bytes, size);
	*data = (unsigned char *)bytes;
	return (ret);
}

int
pm_transport_init(struct pm_transport *transport, uint32_t timeout,
    const char *ca_path)
{
	(void)timeout;
	(void)ca_path;
	memset(transport, 0, sizeof(*transport));
	return (PKG_OK);
}

void
pm_transport_free(struct pm_transport *transport)
{
	(void)transport;
}

int
ioGetStandard(uint32_t index)
{
	if (index >= IO_STANDARD_COUNT) {
		errno = EBADF;
		return (-1);
	}
	return ((int)index);
}

int
conGetSize(int handle, struct api_con_size *size)
{
	struct winsize window;

	if (ioctl(handle, TIOCGWINSZ, &window) != 0) {
		return (-1);
	}
	size->cols = window.ws_col;
	size->rows = window.ws_row;
	size->xpixel = window.ws_xpixel;
	size->ypixel = window.ws_ypixel;
	return (0);
}

int
dataOpen(const char *path, int flags)
{
	int host_flags;

	host_flags = 0;
	if ((flags & API_OPEN_RW) == API_OPEN_RW) {
		host_flags |= O_RDWR;
	} else if (flags & API_OPEN_WRITE) {
		host_flags |= O_WRONLY;
	} else {
		host_flags |= O_RDONLY;
	}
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
dataWriteFull(int handle, const void *data, size_t size)
{
	const unsigned char *bytes;
	ssize_t written;
	size_t offset;

	bytes = data;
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
	if (operation == API_DATA_DIR_MKDIR) {
		return (mkdir(path, 0777));
	}
	if (operation == API_DATA_DIR_RMDIR) {
		return (rmdir(path));
	}
	if (operation == API_DATA_DIR_RENAME) {
		return (rename(path, new_path));
	}
	errno = EINVAL;
	return (-1);
}

int
fsStat(const char *path, struct api_fs_stat *status, uint32_t flags)
{
	struct stat host;
	int ret;

	ret = flags & API_FS_STAT_NOFOLLOW ? lstat(path, &host) :
	    stat(path, &host);
	if (ret != 0) {
		return (-1);
	}
	memset(status, 0, sizeof(*status));
	status->type = S_ISDIR(host.st_mode) ? API_FS_TYPE_DIR :
	    S_ISLNK(host.st_mode) ? API_FS_TYPE_LNK : API_FS_TYPE_REG;
	status->mode = (uint32_t)host.st_mode;
	status->uid = (uint32_t)host.st_uid;
	status->gid = (uint32_t)host.st_gid;
	status->size = (uint64_t)host.st_size;
	status->mount_id = (uint32_t)host.st_dev;
	return (0);
}

int
fsSetAttr(const char *path, const struct api_fs_attr *attributes)
{
	if ((attributes->mask & API_FS_ATTR_MODE) != 0 &&
	    chmod(path, attributes->mode & 07777) != 0) {
		return (-1);
	}
	return (0);
}

int
fsRename(const char *old_path, const char *new_path)
{
	if (test_fail_rename != NULL && strcmp(new_path, test_fail_rename) == 0) {
		test_fail_rename = NULL;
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
fsLinkNew(const char *target, const char *path, uint32_t flags)
{
	return (flags == API_LINK_SYMLINK ? symlink(target, path) :
	    link(target, path));
}

void	host_transaction_paths(const char *, const char *);

int
main(int argc, char **argv)
{
	static const char package_one[] =
	    "Package: apply-test\nVersion: 1\nArchitecture: amd64\n"
	    "Filename: pool/apply-test_1.deb\nSize: 1\nInstalled-Size: 512\n"
	    "SHA256: 00000000000000000000000000000000"
	    "00000000000000000000000000000000\n"
	    "SHA512: 0000000000000000000000000000000000000000000000000000000000000000"
	    "0000000000000000000000000000000000000000000000000000000000000000\n"
	    "Description: transaction test\n\n";
	static const char package_two[] =
	    "Package: apply-test\nVersion: 2\nArchitecture: amd64\n"
	    "Filename: pool/apply-test_2.deb\nSize: 1\nInstalled-Size: 512\n"
	    "SHA256: 00000000000000000000000000000000"
	    "00000000000000000000000000000000\n"
	    "SHA512: 0000000000000000000000000000000000000000000000000000000000000000"
	    "0000000000000000000000000000000000000000000000000000000000000000\n"
	    "Description: transaction test\n\n";
	struct pkg_package *available, *installed;
	struct pm_catalogue catalogue;
	struct pm_change change;
	struct pm_config config;
	struct pm_plan plan;
	char manual[4096], path[4096], special[4096], status[4096], text[4096];
	int handle, ret;

	if (argc != 5) {
		return (2);
	}
	test_check(pm_install_path_valid(
	    "usr/share/doc/name %?#\\sample"),
	    "filesystem path accepts ordinary Unix filename characters");
	test_check(!pm_install_path_valid("../escape") &&
	    !pm_install_path_valid("usr//escape") &&
	    !pm_install_path_valid("usr/\tescape"),
	    "filesystem path rejects traversal and control characters");
	test_check(pm_repository_path_valid("pool/main/package.deb") &&
	    !pm_repository_path_valid("pool/main/package:bad.deb"),
	    "repository path keeps URI delimiters restricted");
	test_archive_one = argv[3];
	test_archive_two = argv[4];
	memset(&config, 0, sizeof(config));
	config.root_path = argv[1];
	config.state_path = argv[2];
	host_transaction_paths(argv[1], argv[2]);
	config.timeout_seconds = 30;
	snprintf(path, sizeof(path), "%s/usr/bin/apply-test", argv[1]);
	snprintf(manual, sizeof(manual),
	    "%s/usr/share/man/man3/Locale::gettext.3pm.gz", argv[1]);
	snprintf(special, sizeof(special),
	    "%s/usr/share/doc/apply-test/name %%?#\\sample", argv[1]);
	snprintf(status, sizeof(status), "%s/status", argv[2]);

	pm_catalogue_init(&catalogue);
	test_check(test_import(&catalogue.db, package_one, 0, &available) ==
	    PKG_OK, "import version one");
	memset(&change, 0, sizeof(change));
	change.action = PM_CHANGE_INSTALL;
	change.package = available;
	memset(&plan, 0, sizeof(plan));
	plan.changes = &change;
	plan.count = 1;
	snprintf(text, sizeof(text), "%s/usr", argv[1]);
	test_check(mkdir(text, 0777) == 0, "create native usr directory");
	snprintf(text, sizeof(text), "%s/usr/bin", argv[1]);
	test_check(mkdir(text, 0777) == 0, "create native bin directory");
	handle = dataOpen(path, API_OPEN_WRITE | API_OPEN_CREATE |
	    API_OPEN_TRUNC);
	test_check(handle >= 0 && dataWriteFull(handle, "native\n", 7) == 0 &&
	    dataClose(handle) == 0, "create native conflicting file");
	ret = pm_apply_plan(&config, &catalogue, &plan);
	test_check(ret == PKG_ECONFLICT, "reject unowned file overwrite");
	test_read(path, text, sizeof(text));
	test_check(strcmp(text, "native\n") == 0,
	    "preserve unowned file without force");
	plan.flags = PM_PLAN_FORCE_OVERWRITE;
	ret = pm_apply_plan(&config, &catalogue, &plan);
	test_check(ret == PKG_OK, "install version one");
	plan.flags = 0;
	test_read(path, text, sizeof(text));
	test_check(strcmp(text, "one\n") == 0, "installed version one data");
	test_read(manual, text, sizeof(text));
	test_check(strcmp(text, "one\n") == 0,
	    "installed Debian path containing colons");
	test_read(special, text, sizeof(text));
	test_check(strcmp(text, "one\n") == 0,
	    "installed Debian path containing URI delimiters");
	test_read(status, text, sizeof(text));
	test_check(strstr(text, "Version: 1\n") != NULL,
	    "version one state");
	pm_catalogue_free(&catalogue);

	pm_catalogue_init(&catalogue);
	test_check(test_import(&catalogue.db, package_two, 0, &available) ==
	    PKG_OK, "import version two");
	test_read(status, text, sizeof(text));
	test_check(test_import(&catalogue.db, text, PKG_INSTALLED, &installed) ==
	    PKG_OK, "import installed version one");
	change.action = PM_CHANGE_UPGRADE;
	change.package = available;
	change.installed = installed;
	test_fail_rename = status;
	ret = pm_apply_plan(&config, &catalogue, &plan);
	test_check(ret == PKG_EIO, "injected state commit failure");
	test_read(path, text, sizeof(text));
	test_check(strcmp(text, "one\n") == 0, "upgrade rollback data");
	test_read(manual, text, sizeof(text));
	test_check(strcmp(text, "one\n") == 0,
	    "upgrade rollback preserves colon path");
	test_read(special, text, sizeof(text));
	test_check(strcmp(text, "one\n") == 0,
	    "upgrade rollback preserves URI delimiter path");
	test_read(status, text, sizeof(text));
	test_check(strstr(text, "Version: 1\n") != NULL,
	    "upgrade rollback state");

	ret = pm_apply_plan(&config, &catalogue, &plan);
	test_check(ret == PKG_OK, "upgrade version two");
	test_read(path, text, sizeof(text));
	test_check(strcmp(text, "two\n") == 0, "installed version two data");
	test_read(manual, text, sizeof(text));
	test_check(strcmp(text, "two\n") == 0,
	    "upgraded Debian path containing colons");
	test_read(special, text, sizeof(text));
	test_check(strcmp(text, "two\n") == 0,
	    "upgraded Debian path containing URI delimiters");
	pm_catalogue_free(&catalogue);

	pm_catalogue_init(&catalogue);
	test_read(status, text, sizeof(text));
	test_check(test_import(&catalogue.db, text, PKG_INSTALLED, &installed) ==
	    PKG_OK, "import installed version two");
	change.action = PM_CHANGE_REMOVE;
	change.package = NULL;
	change.installed = installed;
	ret = pm_apply_plan(&config, &catalogue, &plan);
	test_check(ret == PKG_OK, "remove package");
	test_check(access(path, F_OK) != 0 && errno == ENOENT,
	    "removed installed file");
	test_check(access(manual, F_OK) != 0 && errno == ENOENT,
	    "removed Debian path containing colons");
	test_check(access(special, F_OK) != 0 && errno == ENOENT,
	    "removed Debian path containing URI delimiters");
	test_read(status, text, sizeof(text));
	test_check(strstr(text, "Package: apply-test") == NULL,
	    "removed package state");
	pm_catalogue_free(&catalogue);
	printf("apt apply: install, rollback, upgrade and remove passed\n");
	return (0);
}
