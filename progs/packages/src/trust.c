/* !DEFINES!

$define %func trust_error as function with args OpenPGP error
$define %func trust_same as function with args left key, right key
$define %func trust_merge as function with args destination, source
$define %func trust_load as function with args key paths, count, keyring
$define %func trust_paths as function with args
	config, repository, paths, count
$define %func pm_trust_inrelease as function with args
	config, repository, signed message, release text, signature result
$define %func pm_trust_detached as function with args
	config, repository, release text, detached signature, signature result

*/

/* !SPACE!

$space %internal trust_error, trust_same, trust_merge, trust_load, trust_paths
$space %export pm_trust_inrelease, pm_trust_detached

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
#include <pm_trust.h>

#include <libcrypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
trust_error(int error)
{
	switch (error) {
	case LOPGP_OK:
		return (PKG_OK);
	case LOPGP_EINVAL:
		return (PKG_EINVAL);
	case LOPGP_EFORMAT:
		return (PKG_EFORMAT);
	case LOPGP_EUNSUPPORTED:
		return (PKG_EUNSUPPORTED);
	case LOPGP_ENOMEM:
		return (PKG_ENOMEM);
	case LOPGP_EOVERFLOW:
		return (PKG_EOVERFLOW);
	case LOPGP_EVERIFY:
	case LOPGP_ENOKEY:
		return (PKG_EVERIFY);
	default:
		return (PKG_EVERIFY);
	}
}

static int
trust_same(const struct lopgp_key *left, const struct lopgp_key *right)
{
	return (left->fingerprint_size == right->fingerprint_size &&
	    lc_memeq(left->fingerprint, right->fingerprint,
	    left->fingerprint_size) == 1);
}

static int
trust_merge(struct lopgp_keyring *destination,
    struct lopgp_keyring *source)
{
	struct lopgp_key *keys;
	size_t i, j, count, bytes;
	int duplicate;

	if (source->count > SIZE_MAX - destination->count) {
		return (PKG_EOVERFLOW);
	}
	count = destination->count + source->count;
	if (count > SIZE_MAX / sizeof(*keys)) {
		return (PKG_EOVERFLOW);
	}
	bytes = count * sizeof(*keys);
	keys = realloc(destination->keys, bytes);
	if (keys == NULL) {
		return (PKG_ENOMEM);
	}
	destination->keys = keys;
	destination->capacity = count;
	for (i = 0; i < source->count; i++) {
		duplicate = 0;
		for (j = 0; j < destination->count; j++) {
			if (trust_same(&destination->keys[j],
			    &source->keys[i])) {
				duplicate = 1;
				break;
			}
		}
		if (!duplicate) {
			destination->keys[destination->count++] =
			    source->keys[i];
			memset(&source->keys[i], 0, sizeof(source->keys[i]));
		}
	}
	return (PKG_OK);
}

static int
trust_load(char *const *key_paths, size_t key_count,
    struct lopgp_keyring *keyring)
{
	struct lopgp_keyring parsed;
	char *data;
	size_t size, i;
	int ret;

	memset(keyring, 0, sizeof(*keyring));
	if (key_paths == NULL || key_count == 0) {
		return (PKG_EVERIFY);
	}
	for (i = 0; i < key_count; i++) {
		if (key_paths[i] == NULL || key_paths[i][0] != '/') {
			ret = PKG_EFORMAT;
			goto fail;
		}
		ret = pm_file_read_all(key_paths[i], &data, &size);
		if (ret != PKG_OK) {
			fprintf(stderr, "apt: trusted keyring %s: %s\n",
			    key_paths[i], pkg_strerror(ret));
			goto fail;
		}
		ret = lopgp_keyring_parse(data, size, &parsed);
		free(data);
		if (ret != LOPGP_OK) {
			ret = trust_error(ret);
			goto fail;
		}
		ret = trust_merge(keyring, &parsed);
		lopgp_keyring_free(&parsed);
		if (ret != PKG_OK) {
			goto fail;
		}
	}
	return (PKG_OK);

fail:
	lopgp_keyring_free(keyring);
	return (ret);
}

static int
trust_paths(const struct pm_config *config,
    const struct pm_repository *repository, char ***paths, size_t *count)
{
	const struct pm_trusted_key *trusted_key;
	char **result;
	size_t i;

	if (config == NULL || repository == NULL || paths == NULL ||
	    count == NULL || repository->key_count == 0 ||
	    repository->signed_by == NULL) {
		return (PKG_EVERIFY);
	}
	if (repository->key_count > SIZE_MAX / sizeof(*result)) {
		return (PKG_EOVERFLOW);
	}
	result = malloc(repository->key_count * sizeof(*result));
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	for (i = 0; i < repository->key_count; i++) {
		trusted_key = pm_config_key(config, repository->signed_by[i]);
		if (trusted_key == NULL) {
			free(result);
			return (PKG_EVERIFY);
		}
		result[i] = trusted_key->path;
	}
	*paths = result;
	*count = repository->key_count;
	return (PKG_OK);
}

int
pm_trust_inrelease(const struct pm_config *config,
    const struct pm_repository *repository, const void *message,
    size_t message_size, char **release, size_t *release_size,
    struct lopgp_result *result)
{
	struct lopgp_keyring keyring;
	uint8_t *text;
	char **key_paths;
	size_t key_count;
	int ret;

	if (message == NULL || release == NULL || release_size == NULL ||
	    result == NULL) {
		return (PKG_EINVAL);
	}
	*release = NULL;
	*release_size = 0;
	ret = trust_paths(config, repository, &key_paths, &key_count);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = trust_load(key_paths, key_count, &keyring);
	free(key_paths);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = lopgp_verify_cleartext(&keyring, message, message_size, &text,
	    release_size, result);
	lopgp_keyring_free(&keyring);
	if (ret != LOPGP_OK) {
		return (trust_error(ret));
	}
	*release = (char *)text;
	return (PKG_OK);
}

int
pm_trust_detached(const struct pm_config *config,
    const struct pm_repository *repository, const void *release,
    size_t release_size, const void *signature, size_t signature_size,
    struct lopgp_result *result)
{
	struct lopgp_keyring keyring;
	char **key_paths;
	size_t key_count;
	int ret;

	if (release == NULL || signature == NULL || result == NULL) {
		return (PKG_EINVAL);
	}
	ret = trust_paths(config, repository, &key_paths, &key_count);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = trust_load(key_paths, key_count, &keyring);
	free(key_paths);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = lopgp_verify_detached(&keyring, release, release_size, signature,
	    signature_size, result);
	lopgp_keyring_free(&keyring);
	return (trust_error(ret));
}
