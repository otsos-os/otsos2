/* !DEFINES!

$define %func main as start with args count, arguments

*/

/* !SPACE!

$space %export main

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
#include <pm_release.h>
#include <pm_trust.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int
main(int argc, char **argv)
{
	struct lopgp_result signature;
	struct pm_trusted_key trusted_key;
	struct pm_repository repository;
	struct pm_config config;
	struct pm_release metadata;
	char *message, *release;
	char *signed_by[1];
	size_t message_size, release_size;
	time_t now;
	int ret;

	if (argc != 4) {
		return (2);
	}
	ret = pm_file_read_all(argv[2], &message, &message_size);
	if (ret != PKG_OK) {
		return (1);
	}
	trusted_key.name = "test-key";
	trusted_key.path = argv[1];
	memset(&repository, 0, sizeof(repository));
	repository.signed_by = signed_by;
	repository.key_count = 1;
	signed_by[0] = trusted_key.name;
	memset(&config, 0, sizeof(config));
	config.trusted_keys = &trusted_key;
	config.trusted_key_count = 1;
	ret = pm_trust_inrelease(&config, &repository, message,
	    message_size, &release, &release_size, &signature);
	free(message);
	if (ret == PKG_OK) {
		ret = pm_release_parse(release, release_size, &metadata);
	}
	if (ret == PKG_OK) {
		now = time(NULL);
		ret = now < 0 ? PKG_EIO :
		    pm_release_check(&metadata, argv[3], (int64_t)now, 0);
		pm_release_free(&metadata);
	}
	if (ret == PKG_OK &&
	    fwrite(release, 1, release_size, stdout) != release_size) {
		ret = PKG_EIO;
	}
	free(release);
	return (ret == PKG_OK ? 0 : 1);
}
