/* !DEFINES!

$define %type pm_config as owned userspace package settings
$define %func config_string as function with args handle, name, text
$define %func config_result as function with args result
$define %func config_repository as function with args name, repository
$define %func config_trusted_key as function with args name, trusted key
$define %func config_trusted_keys as function with args config
$define %func config_read as function with args config
$define %func pm_config_load as function with args config
$define %func pm_config_free as procedure with args config
$define %func pm_config_key as function with args config, name

*/

/* !SPACE!

$space %internal config_string, config_repository, config_trusted_key
$space %internal config_trusted_keys, config_read
$space %internal config_result
$space %export pm_config_load, pm_config_free, pm_config_key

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

#include <pm_config.h>
#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
config_result(int result)
{
	if (result >= 0) {
		return (PKG_OK);
	}
	switch (errno) {
	case ENOMEM:
		return (PKG_ENOMEM);
	case EOVERFLOW:
		return (PKG_EOVERFLOW);
	case ENOENT:
		return (PKG_ENOTFOUND);
	case EINVAL:
		return (PKG_EFORMAT);
	default:
		return (PKG_EIO);
	}
}

static int
config_string(int handle, const char *name, char **text)
{
	struct api_reg_value value;
	char *copy;
	ssize_t got;

	*text = NULL;
	memset(&value, 0, sizeof(value));
	value.name = name;
	got = regGet(handle, &value);
	if (got < 0) {
		return (config_result(-1));
	}
	if (value.type != API_REG_TYPE_STRING) {
		return (PKG_EFORMAT);
	}
	copy = calloc((size_t)value.bytes + 1, 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	value.data = copy;
	value.size = value.bytes;
	got = regGet(handle, &value);
	if (got < 0) {
		free(copy);
		return (config_result(-1));
	}
	if (value.type != API_REG_TYPE_STRING || got != value.bytes ||
	    value.bytes > value.size || memchr(copy, 0, value.bytes) != NULL) {
		free(copy);
		return (PKG_EFORMAT);
	}
	*text = copy;
	return (PKG_OK);
}

static int
config_repository(const char *name, struct pm_repository *repository)
{
	struct pkg_slice slice;
	char *key;
	size_t length;
	int handle, ret;

	memset(repository, 0, sizeof(*repository));
	slice.data = name;
	slice.size = strlen(name);
	ret = pkg_slice_copy(slice, &repository->name);
	if (ret < 0) {
		return (ret);
	}
	length = strlen(name);
	if (length > SIZE_MAX - sizeof("repositories.")) {
		return (PKG_EOVERFLOW);
	}
	key = malloc(length + sizeof("repositories."));
	if (key == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(key, "repositories.", sizeof("repositories.") - 1);
	memcpy(key + sizeof("repositories.") - 1, name, length + 1);
	handle = regOpen("packages", key, API_REG_OPEN_READ, 1);
	free(key);
	if (handle < 0) {
		return (config_result(-1));
	}
	ret = config_result(regGetBool(handle, "Enabled",
	    &repository->enabled));
	if (ret == 0) {
		ret = config_string(handle, "Uri", &repository->uri);
	}
	if (ret == 0) {
		ret = config_string(handle, "Suite", &repository->suite);
	}
	if (ret == 0) {
		ret = config_result(regGetStrings(handle, "Components",
		    &repository->components, &repository->component_count));
	}
	if (ret == 0) {
		ret = config_result(regGetStrings(handle, "Architectures",
		    &repository->architectures,
		    &repository->architecture_count));
	}
	if (ret == 0) {
		ret = config_result(regGetStrings(handle, "SignedBy",
		    &repository->signed_by, &repository->key_count));
	}
	regClose(handle);
	if (ret < 0) {
		return (ret);
	}
	if (repository->uri[0] == 0 || repository->suite[0] == 0 ||
	    repository->architecture_count == 0) {
		return (PKG_EFORMAT);
	}
	return (PKG_OK);
}

static int
config_trusted_key(const char *name, struct pm_trusted_key *trusted_key)
{
	struct pkg_slice slice;
	char *key;
	size_t length;
	int handle, ret;

	memset(trusted_key, 0, sizeof(*trusted_key));
	slice.data = name;
	slice.size = strlen(name);
	ret = pkg_slice_copy(slice, &trusted_key->name);
	if (ret < 0) {
		return (ret);
	}
	length = strlen(name);
	if (length > SIZE_MAX - sizeof("trust.keys.")) {
		return (PKG_EOVERFLOW);
	}
	key = malloc(length + sizeof("trust.keys."));
	if (key == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(key, "trust.keys.", sizeof("trust.keys.") - 1);
	memcpy(key + sizeof("trust.keys.") - 1, name, length + 1);
	handle = regOpen("packages", key, API_REG_OPEN_READ, 1);
	free(key);
	if (handle < 0) {
		return (config_result(-1));
	}
	ret = config_string(handle, "Keyring", &trusted_key->path);
	regClose(handle);
	if (ret == PKG_OK && trusted_key->path[0] != '/') {
		ret = PKG_EFORMAT;
	}
	return (ret);
}

static int
config_trusted_keys(struct pm_config *config)
{
	struct api_reg_entry entry;
	struct pm_trusted_key *grown;
	int handle, ret;

	handle = regOpen("packages", "trust.keys", API_REG_OPEN_READ, 1);
	if (handle < 0) {
		return (config_result(-1));
	}
	memset(&entry, 0, sizeof(entry));
	for (;;) {
		ret = regEnum(handle, &entry);
		if (ret <= 0) {
			ret = config_result(ret);
			break;
		}
		if (entry.kind == API_REG_KIND_KEY) {
			if (config->trusted_key_count >=
			    SIZE_MAX / sizeof(*grown)) {
				ret = PKG_EOVERFLOW;
				break;
			}
			grown = realloc(config->trusted_keys,
			    (config->trusted_key_count + 1) * sizeof(*grown));
			if (grown == NULL) {
				ret = PKG_ENOMEM;
				break;
			}
			config->trusted_keys = grown;
			ret = config_trusted_key(entry.name,
			    &grown[config->trusted_key_count++]);
			if (ret < 0) {
				break;
			}
		}
		entry.index++;
	}
	regClose(handle);
	return (ret < 0 ? ret : PKG_OK);
}

static int
config_read(struct pm_config *config)
{
	struct api_reg_entry entry;
	struct pm_repository *grown;
	int root, handle, ret;

	root = regOpen("packages", "", API_REG_OPEN_READ, 1);
	if (root < 0) {
		return (config_result(-1));
	}
	ret = config_result(regGeneration(root, &config->generation));
	regClose(root);
	if (ret < 0) {
		return (ret);
	}
	handle = regOpen("packages", "policy", API_REG_OPEN_READ, 1);
	if (handle < 0) {
		return (config_result(-1));
	}
	ret = config_string(handle, "Architecture", &config->architecture);
	if (ret == 0) {
		ret = config_result(regGetBool(handle, "InstallRecommends",
		    &config->solver.install_recommends));
	}
	if (ret == 0) {
		ret = config_result(regGetBool(handle, "AllowDowngrade",
		    &config->solver.allow_downgrade));
	}
	if (ret == 0) {
		ret = config_result(regGetU32(handle, "NetworkTimeoutSeconds",
		    &config->timeout_seconds));
	}
	regClose(handle);
	if (ret < 0) {
		return (ret);
	}
	if (config->architecture[0] == 0 ||
	    config->timeout_seconds == 0) {
		return (PKG_EFORMAT);
	}
	config->solver.architecture = config->architecture;
	handle = regOpen("packages", "trust", API_REG_OPEN_READ, 1);
	if (handle < 0) {
		return (config_result(-1));
	}
	ret = config_result(regGetBool(handle, "RequireSignature",
	    &config->require_signature));
	if (ret == 0) {
		ret = config_result(regGetBool(handle, "CheckValidUntil",
		    &config->check_valid_until));
	}
	regClose(handle);
	if (ret < 0) {
		return (ret);
	}
	ret = config_trusted_keys(config);
	if (ret < 0) {
		return (ret);
	}
	handle = regOpen("packages", "paths", API_REG_OPEN_READ, 1);
	if (handle < 0) {
		return (config_result(-1));
	}
	ret = config_string(handle, "State", &config->state_path);
	if (ret == 0) {
		ret = config_string(handle, "Lists", &config->lists_path);
	}
	if (ret == 0) {
		ret = config_string(handle, "Archives", &config->archives_path);
	}
	if (ret == 0) {
		ret = config_string(handle, "Root", &config->root_path);
	}
	regClose(handle);
	if (ret < 0) {
		return (ret);
	}
	if (config->state_path[0] != '/' ||
	    config->lists_path[0] != '/' || config->archives_path[0] != '/' ||
	    config->root_path[0] != '/') {
		return (PKG_EFORMAT);
	}
	handle = regOpen("packages", "repositories", API_REG_OPEN_READ, 1);
	if (handle < 0) {
		return (config_result(-1));
	}
	memset(&entry, 0, sizeof(entry));
	for (;;) {
		ret = regEnum(handle, &entry);
		if (ret <= 0) {
			ret = config_result(ret);
			break;
		}
		if (entry.kind == API_REG_KIND_KEY) {
			if (config->repository_count >=
			    SIZE_MAX / sizeof(*grown)) {
				ret = PKG_EOVERFLOW;
				break;
			}
			grown = realloc(config->repositories,
					(config->repository_count + 1) *
					    sizeof(*grown));
			if (grown == NULL) {
				ret = PKG_ENOMEM;
				break;
			}
			config->repositories = grown;
			ret = config_repository(
			    entry.name, &grown[config->repository_count++]);
			if (ret < 0) {
				break;
			}
		}
		entry.index++;
	}
	regClose(handle);
	return (ret < 0 ? ret : PKG_OK);
}

int
pm_config_load(struct pm_config *config)
{
	uint64_t generation;
	int handle, ret, result;

	if (config == NULL) {
		return (PKG_EINVAL);
	}
	memset(config, 0, sizeof(*config));
	for (;;) {
		ret = config_read(config);
		if (ret == PKG_ENOMEM || ret == PKG_EOVERFLOW) {
			pm_config_free(config);
			return (ret);
		}
		handle = regOpen("packages", "", API_REG_OPEN_READ, 1);
		if (handle < 0) {
			result = config_result(-1);
			pm_config_free(config);
			return (result);
		}
		result = config_result(regGeneration(handle, &generation));
		regClose(handle);
		if (result < 0) {
			pm_config_free(config);
			return (result);
		}
		if (generation == config->generation) {
			if (ret != PKG_OK) {
				pm_config_free(config);
			}
			return (ret);
		}
		pm_config_free(config);
	}
}

void
pm_config_free(struct pm_config *config)
{
	struct pm_repository *repository;
	struct pm_trusted_key *trusted_key;
	size_t i;

	for (i = 0; i < config->repository_count; i++) {
		repository = &config->repositories[i];
		free(repository->name);
		free(repository->uri);
		free(repository->suite);
		regFreeStrings(repository->components,
			       repository->component_count);
		regFreeStrings(repository->architectures,
			       repository->architecture_count);
		regFreeStrings(repository->signed_by, repository->key_count);
	}
	for (i = 0; i < config->trusted_key_count; i++) {
		trusted_key = &config->trusted_keys[i];
		free(trusted_key->name);
		free(trusted_key->path);
	}
	free(config->repositories);
	free(config->trusted_keys);
	free(config->architecture);
	free(config->state_path);
	free(config->lists_path);
	free(config->archives_path);
	free(config->root_path);
	memset(config, 0, sizeof(*config));
}

const struct pm_trusted_key *
pm_config_key(const struct pm_config *config, const char *name)
{
	size_t i;

	if (config == NULL || name == NULL) {
		return (NULL);
	}
	for (i = 0; i < config->trusted_key_count; i++) {
		if (strcmp(config->trusted_keys[i].name, name) == 0) {
			return (&config->trusted_keys[i]);
		}
	}
	return (NULL);
}
