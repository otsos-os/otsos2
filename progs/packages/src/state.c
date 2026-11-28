/* !DEFINES!

$define %func state_path as function with args state directory, path
$define %func state_value as function with args package, name, value
$define %func state_flags as function with args package
$define %func pm_state_check as function with args catalogue, configuration
$define %func pm_state_load as function with args catalogue, config

*/

/* !SPACE!

$space %internal state_path, state_value, state_flags
$space %export pm_state_load, pm_state_check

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

#include <pm_file.h>
#include <pm_state.h>
#include <stdlib.h>
#include <string.h>

static int
state_path(const char *state, char **path)
{
	size_t length;
	char *result;

	if (state == NULL || state[0] != '/' || path == NULL) {
		return (PKG_EINVAL);
	}
	length = strlen(state);
	while (length > 1 && state[length - 1] == '/') {
		length--;
	}
	if (length > SIZE_MAX - sizeof("/status")) {
		return (PKG_EOVERFLOW);
	}
	result = malloc(length + sizeof("/status"));
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(result, state, length);
	memcpy(result + length, "/status", sizeof("/status"));
	*path = result;
	return (PKG_OK);
}

static int
state_value(const struct pkg_package *package, const char *name, char **value)
{
	struct pkg_slice paragraph;
	struct pkg_field field;
	int ret;

	*value = NULL;
	paragraph.data = package->control;
	paragraph.size = strlen(package->control);
	ret = pkg_field_get(paragraph, name, &field);
	if (ret != PKG_ITEM) {
		return (ret == PKG_DONE ? PKG_ENOTFOUND : ret);
	}
	return (pkg_field_text(&field, value));
}

static int
state_flags(struct pkg_package *package)
{
	char *status, *automatic;
	int ret;

	status = NULL;
	automatic = NULL;
	ret = state_value(package, "Status", &status);
	if (ret != PKG_OK) {
		return (ret == PKG_ENOTFOUND ? PKG_EFORMAT : ret);
	}
	if (strcmp(status, "install ok installed") == 0) {
		package->flags = PKG_INSTALLED;
	} else if (strcmp(status, "hold ok installed") == 0) {
		package->flags = PKG_INSTALLED | PKG_HELD;
	} else {
		ret = PKG_EFORMAT;
	}
	free(status);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = state_value(package, "Auto-Installed", &automatic);
	if (ret == PKG_OK) {
		if (strcmp(automatic, "yes") == 0) {
			package->flags |= PKG_AUTOMATIC;
		} else if (strcmp(automatic, "no") != 0) {
			ret = PKG_EFORMAT;
		}
		free(automatic);
	} else if (ret == PKG_ENOTFOUND) {
		ret = PKG_OK;
	}
	package->pin_priority = 100;
	return (ret);
}

int
pm_state_load(struct pm_catalogue *catalogue, const struct pm_config *config)
{
	char *path, *text;
	size_t size, initial, i;
	int ret;

	if (catalogue == NULL || config == NULL) {
		return (PKG_EINVAL);
	}
	path = NULL;
	text = NULL;
	ret = state_path(config->state_path, &path);
	if (ret == PKG_OK) {
		ret = pm_file_read_all(path, &text, &size);
	}
	free(path);
	if (ret == PKG_ENOTFOUND) {
		return (PKG_OK);
	}
	if (ret != PKG_OK) {
		return (ret);
	}
	initial = catalogue->db.count;
	ret = pkg_db_import(&catalogue->db, text, size, "installed");
	free(text);
	for (i = initial; ret == PKG_OK && i < catalogue->db.count; i++) {
		ret = state_flags(&catalogue->db.packages[i]);
	}
	if (ret != PKG_OK) {
		pkg_db_truncate(&catalogue->db, initial);
		return (ret);
	}
	free(catalogue->sorted);
	catalogue->sorted = NULL;
	return (pm_catalogue_sort(catalogue));
}

int
pm_state_check(const struct pm_catalogue *planned,
    const struct pm_config *config)
{
	struct pm_catalogue	current;
	const struct pkg_package	*entry;
	size_t			i, installed;
	int			error;

	pm_catalogue_init(&current);
	error = pm_state_load(&current, config);
	installed = 0;
	for (i = 0; error == PKG_OK && i < planned->db.count; i++) {
		entry = &planned->db.packages[i];
		if ((entry->flags & PKG_INSTALLED) == 0) {
			continue;
		}
		if (installed >= current.db.count ||
		    strcmp(entry->control,
		    current.db.packages[installed].control) != 0 ||
		    entry->flags != current.db.packages[installed].flags) {
			error = PKG_ECONFLICT;
			break;
		}
		installed++;
	}
	if (error == PKG_OK && installed != current.db.count) {
		error = PKG_ECONFLICT;
	}
	pm_catalogue_free(&current);
	return (error);
}
