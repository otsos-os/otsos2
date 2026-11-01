/* !DEFINES!

$define %type struct desktop_record as fields arguments, path, icon, name,
	extension, id, order, abi, enabled
$define %type desktop_record_t as program launch and association settings
$define %type struct desktop_store as fields records, count, generation, handle,
	kind, loaded
$define %type desktop_store_t as generation-watched registry collection
$define %func desktopStoreOpen as function with args desktop_store_t *, int
$define %func desktopStoreRefresh as function with args desktop_store_t *
$define %func desktopStoreClose as procedure with args desktop_store_t *
$define %func desktopStoreSave as function with args desktop_store_t *,
	desktop_record_t *
$define %func desktopStoreRemove as function with args desktop_store_t *, const
	char *
$define %func desktopRecordValidate as function with args int, const
	desktop_record_t *
$define %func desktopRecordLaunch as function with args const desktop_record_t
	*, const char *
$define %func desktopAssociation as function with args const desktop_store_t *,
	const char *

*/

/* !SPACE!

$space %export desktopStoreOpen
$space %export desktopStoreRefresh
$space %export desktopStoreClose
$space %export desktopStoreSave
$space %export desktopStoreRemove
$space %export desktopRecordValidate
$space %export desktopRecordLaunch
$space %export desktopAssociation

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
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

#ifndef LIBDESKTOP_CONFIG_H
#define LIBDESKTOP_CONFIG_H

#include <native.h>
#include <stddef.h>
#include <stdint.h>

#define DESKTOP_STORE_PROGRAMS 0
#define DESKTOP_STORE_ASSOCIATIONS 1
#define DESKTOP_STORE_AUTOSTART 2

#define DESKTOP_KEY_CAP 32
#define DESKTOP_NAME_CAP 128
#define DESKTOP_PATH_CAP 512
#define DESKTOP_ARGS_CAP 1024
#define DESKTOP_EXT_CAP 64

typedef struct desktop_record {
	char arguments[DESKTOP_ARGS_CAP];
	char path[DESKTOP_PATH_CAP];
	char icon[DESKTOP_PATH_CAP];
	char name[DESKTOP_NAME_CAP];
	char extension[DESKTOP_EXT_CAP];
	char id[DESKTOP_KEY_CAP];
	uint32_t order, abi;
	int enabled;
} desktop_record_t;

typedef struct desktop_store {
	desktop_record_t *records;
	size_t count;
	uint64_t generation;
	int handle, kind, loaded;
} desktop_store_t;

int
desktopStoreOpen(desktop_store_t *store, int kind);
int
desktopStoreRefresh(desktop_store_t *store);
void
desktopStoreClose(desktop_store_t *store);
int
desktopStoreSave(desktop_store_t *store, desktop_record_t *record);
int
desktopStoreRemove(desktop_store_t *store, const char *id);
int
desktopRecordValidate(int kind, const desktop_record_t *record);
int
desktopRecordLaunch(const desktop_record_t *record, const char *file);
const desktop_record_t *
desktopAssociation(const desktop_store_t *store, const char *filename);

#endif
