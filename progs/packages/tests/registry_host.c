/* !DEFINES!

$define %func registry_failure as function with args error
$define %func regOpen as function with args hive, key, flags, which
$define %func regClose as function with args handle
$define %func regGeneration as function with args handle, generation
$define %func regGet as function with args handle, value
$define %func regGetBool as function with args handle, name, value
$define %func regGetU32 as function with args handle, name, value
$define %func regGetStrings as function with args handle, name, items, count
$define %func regFreeStrings as procedure with args items, count
$define %func regEnum as function with args handle, entry

*/

/* !SPACE!

$space %internal registry_failure
$space %export regOpen, regClose, regGeneration, regGet, regGetBool
$space %export regGetU32, regGetStrings, regFreeStrings, regEnum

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

/* Only the host test binary links this registry syscall emulator. */
#include <native.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static int
registry_failure(int error)
{
	errno = error;
	return (-1);
}

int
regOpen(const char *hive, const char *key, uint32_t flags, uint32_t which)
{
	static const char *const keys[] = {
		"", "policy", "trust", "paths", "repositories",
		"repositories.test", "trust.keys", "trust.keys.test-key"
	};
	size_t i;

	if (getenv("PM_TEST_LISTS") == NULL) {
		return (registry_failure(ENOENT));
	}
	if (strcmp(hive, "packages") != 0 || flags != API_REG_OPEN_READ ||
	    which != 1) {
		return (registry_failure(EINVAL));
	}
	for (i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
		if (strcmp(key, keys[i]) == 0) {
			return ((int)i + 1);
		}
	}
	return (registry_failure(ENOENT));
}

int
regClose(int handle)
{
	return (handle >= 1 && handle <= 8 ? 0 : registry_failure(EBADF));
}

int
regGeneration(int handle, uint64_t *generation)
{
	static unsigned int calls;

	if (handle != 1) {
		return (registry_failure(EBADF));
	}
	*generation = getenv("PM_TEST_CHANGE") != NULL && calls++ > 0 ? 2 : 1;
	return (0);
}

ssize_t
regGet(int handle, struct api_reg_value *value)
{
	const char *text;
	size_t size;

	text = NULL;
	if (handle == 2 && strcmp(value->name, "Architecture") == 0) {
		text = "amd64";
	} else if (handle == 4) {
		if (strcmp(value->name, "Lists") == 0) {
			text = getenv("PM_TEST_LISTS");
		} else if (strcmp(value->name, "State") == 0 &&
		    getenv("PM_TEST_STATE") != NULL) {
			text = getenv("PM_TEST_STATE");
		} else if (strcmp(value->name, "Root") == 0 ||
		    strcmp(value->name, "State") == 0 ||
		    strcmp(value->name, "Archives") == 0) {
			text = "/";
		}
	} else if (handle == 6) {
		if (strcmp(value->name, "Uri") == 0) {
			text = "https://mirror.example/debian";
		} else if (strcmp(value->name, "Suite") == 0) {
			text = "trixie";
		}
	} else if (handle == 8 && strcmp(value->name, "Keyring") == 0) {
		text = getenv("PM_TEST_KEYRING");
	}
	if (text == NULL) {
		return (registry_failure(ENOENT));
	}
	size = strlen(text);
	value->type = getenv("PM_TEST_BAD_TYPE") != NULL ?
	    API_REG_TYPE_U32 : API_REG_TYPE_STRING;
	value->bytes = (uint32_t)size;
	if (value->data != NULL) {
		if (value->size < size) {
			return (registry_failure(ERANGE));
		}
		memcpy(value->data, text, size);
	}
	return ((ssize_t)size);
}

int
regGetBool(int handle, const char *name, int *value)
{
	if (handle == 2 && strcmp(name, "AllowDowngrade") == 0) {
		*value = 0;
	} else if ((handle == 2 && strcmp(name, "InstallRecommends") == 0) ||
	    (handle == 3 && (strcmp(name, "RequireSignature") == 0 ||
	    strcmp(name, "CheckValidUntil") == 0)) ||
	    (handle == 6 && strcmp(name, "Enabled") == 0)) {
		*value = 1;
	} else {
		return (registry_failure(ENOENT));
	}
	return (0);
}

int
regGetU32(int handle, const char *name, uint32_t *value)
{
	if (handle != 2 || strcmp(name, "NetworkTimeoutSeconds") != 0) {
		return (registry_failure(ENOENT));
	}
	*value = 30;
	return (0);
}

int
regGetStrings(int handle, const char *name, char ***items, size_t *count)
{
	const char *text;
	char **result;

	if (handle != 6) {
		return (registry_failure(EBADF));
	}
	text = strcmp(name, "Components") == 0 ? "main" :
	    strcmp(name, "Architectures") == 0 ? "amd64" :
	    strcmp(name, "SignedBy") == 0 ? "test-key" : NULL;
	if (text == NULL) {
		return (registry_failure(ENOENT));
	}
	result = malloc(sizeof(*result));
	if (result == NULL) {
		return (registry_failure(ENOMEM));
	}
	result[0] = strdup(text);
	if (result[0] == NULL) {
		free(result);
		return (registry_failure(ENOMEM));
	}
	*items = result;
	*count = 1;
	return (0);
}

void
regFreeStrings(char **items, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++) {
		free(items[i]);
	}
	free(items);
}

int
regEnum(int handle, struct api_reg_entry *entry)
{
	if (handle == 7) {
		if (getenv("PM_TEST_KEYRING") == NULL || entry->index != 0) {
			return (0);
		}
		entry->kind = API_REG_KIND_KEY;
		memcpy(entry->name, "test-key", sizeof("test-key"));
		return (1);
	}
	if (handle != 5) {
		return (registry_failure(EBADF));
	}
	if (entry->index != 0) {
		return (0);
	}
	entry->kind = API_REG_KIND_KEY;
	memcpy(entry->name, "test", sizeof("test"));
	return (1);
}
