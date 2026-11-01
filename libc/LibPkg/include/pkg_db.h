/* !DEFINES!

$define %type pkg_package as owned Debian binary package metadata
$define %type pkg_db as indexed package version catalogue
$define %type pkg_request as package selection constraint
$define %type pkg_plan as proposed selected catalogue entries
$define %func pkg_db_init as procedure with args database
$define %func pkg_db_free as procedure with args database
$define %func pkg_db_truncate as procedure with args database, count
$define %func pkg_db_import as function with args database, bytes, size, origin
$define %func pkg_package_field as function with args package, field
$define %func pkg_package_matches as function with args package, relation, arch
$define %func pkg_solve as function with args
	database, requests, count, policy, plan
$define %func pkg_plan_free as procedure with args plan

*/

/* !SPACE!

$space %export pkg_db_init, pkg_db_free, pkg_db_truncate, pkg_db_import
$space %export pkg_package_field
$space %export pkg_package_matches, pkg_solve, pkg_plan_free

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef LIBPKG_DB_H
#define LIBPKG_DB_H

#include <pkg.h>

enum pkg_metadata_field {
	PKG_NAME,
	PKG_VERSION,
	PKG_ARCHITECTURE,
	PKG_DEPENDS,
	PKG_PRE_DEPENDS,
	PKG_RECOMMENDS,
	PKG_SUGGESTS,
	PKG_PROVIDES,
	PKG_CONFLICTS,
	PKG_BREAKS,
	PKG_REPLACES,
	PKG_FILENAME,
	PKG_SHA256,
	PKG_SHA512,
	PKG_DESCRIPTION,
	PKG_MAINTAINER,
	PKG_SECTION,
	PKG_PRIORITY,
	PKG_MULTI_ARCH,
	PKG_ESSENTIAL,
	PKG_INSTALLED_SIZE,
	PKG_SIZE,
	PKG_FIELD_COUNT
};

#define PKG_INSTALLED 0x0001u
#define PKG_AUTOMATIC 0x0002u
#define PKG_HELD 0x0004u

struct pkg_package {
	char *field[PKG_FIELD_COUNT];
	char *control;
	char *origin;
	char *storage;
	uint64_t archive_size;
	uint64_t installed_size;
	uint32_t flags;
	int32_t pin_priority;
};

struct pkg_db {
	struct pkg_package *packages;
	size_t count;
	size_t capacity;
};

enum pkg_request_action {
	PKG_REQUEST_INSTALL,
	PKG_REQUEST_REMOVE,
	PKG_REQUEST_UPGRADE
};

struct pkg_request {
	const char *name;
	const char *architecture;
	const char *version;
	enum pkg_request_action action;
};

struct pkg_solve_policy {
	const char *architecture;
	int allow_removal;
	int install_recommends;
	int allow_downgrade;
};

struct pkg_plan {
	uint8_t *selected;
	size_t count;
	size_t decisions;
};

void
pkg_db_init(struct pkg_db *db);
void
pkg_db_free(struct pkg_db *db);
void
pkg_db_truncate(struct pkg_db *db, size_t count);
int
pkg_db_import(struct pkg_db *db, const void *data, size_t size,
	      const char *origin);
const char *
pkg_package_field(const struct pkg_package *package,
		  enum pkg_metadata_field field);
int
pkg_package_matches(const struct pkg_package *package,
		    const struct pkg_relation *relation,
		    const char *architecture);
int
pkg_solve(const struct pkg_db *db, const struct pkg_request *requests,
	  size_t count, const struct pkg_solve_policy *policy,
	  struct pkg_plan *plan);
void
pkg_plan_free(struct pkg_plan *plan);

#endif
