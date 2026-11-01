/* !DEFINES!

$define %type cache_options as application command and catalogue sources
$define %func cache_usage as function with args stream
$define %func cache_options as function with args argc, argv, options
$define %func cache_architecture as function with args package, architecture
$define %func cache_contains as function with args text, pattern
$define %func cache_query as function with args package, query, architecture
$define %func cache_write as function with args text
$define %func cache_same as function with args left, right
$define %func cache_search as function with args
	catalogue, options, architecture
$define %func cache_show as function with args
	catalogue, options, architecture
$define %func cache_policy as function with args
	catalogue, options, architecture
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal cache_usage, cache_options, cache_architecture
$space %internal cache_contains, cache_query, cache_write
$space %internal cache_same
$space %internal cache_search, cache_show, cache_policy
$space %export main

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

#include <pm_catalogue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct cache_options {
	char **sources, **arguments;
	const char *architecture, *command;
	size_t source_count;
	int count, names_only, all_versions;
};

static int
cache_usage(FILE *stream)
{
	return (fprintf(stream,
	    "Usage: apt-cache [OPTIONS] COMMAND [PACKAGE|TEXT...]\n"
	    "Commands: search, show, pkgnames, policy\n"
	    "  --with-source FILE   Query a Packages file (repeatable)\n"
	    "  --architecture ARCH  Select the package architecture\n"
	    "  --names-only         Search package names only\n"
	    "  --no-all-versions    Show the candidate version only\n"
	    "Search uses case-insensitive text; all terms must match.\n") < 0 ?
	    PKG_EIO : PKG_OK);
}

static int
cache_options(int argc, char **argv, struct cache_options *options)
{
	const char *argument;
	int i;

	memset(options, 0, sizeof(*options));
	options->all_versions = 1;
	options->sources = calloc((size_t)argc, sizeof(*options->sources));
	if (options->sources == NULL) {
		return (PKG_ENOMEM);
	}
	for (i = 1; i < argc; i++) {
		argument = argv[i];
		if (strcmp(argument, "--with-source") == 0) {
			if (++i == argc) {
				return (PKG_EINVAL);
			}
			options->sources[options->source_count++] = argv[i];
		} else if (strcmp(argument, "--architecture") == 0) {
			if (++i == argc || argv[i][0] == 0) {
				return (PKG_EINVAL);
			}
			options->architecture = argv[i];
		} else if (strcmp(argument, "--names-only") == 0) {
			options->names_only = 1;
		} else if (strcmp(argument, "--no-all-versions") == 0) {
			options->all_versions = 0;
		} else if (strcmp(argument, "--all-versions") == 0) {
			options->all_versions = 1;
		} else if (argument[0] == '-') {
			return (PKG_EINVAL);
		} else {
			options->command = argument;
			options->arguments = argv + i + 1;
			options->count = argc - i - 1;
			return (PKG_OK);
		}
	}
	return (PKG_EINVAL);
}

static int
cache_architecture(const struct pkg_package *package, const char *architecture)
{
	const char *arch;

	arch = pkg_package_field(package, PKG_ARCHITECTURE);
	return (strcmp(arch, architecture) == 0 || strcmp(arch, "all") == 0);
}

static int
cache_contains(const char *text, const char *pattern)
{
	size_t i, j;
	unsigned char a, b;

	for (i = 0;; i++) {
		for (j = 0; pattern[j] != 0; j++) {
			a = (unsigned char)text[i + j];
			b = (unsigned char)pattern[j];
			if (a == 0) {
				return (0);
			}
			if (a >= 'A' && a <= 'Z') {
				a += 'a' - 'A';
			}
			if (b >= 'A' && b <= 'Z') {
				b += 'a' - 'A';
			}
			if (a != b) {
				break;
			}
		}
		if (pattern[j] == 0) {
			return (1);
		}
		if (text[i] == 0) {
			return (0);
		}
	}
}

static int
cache_query(const struct pkg_package *package, const char *query,
    const char *architecture)
{
	struct pkg_slice name, arch;
	size_t i, start;

	i = 0;
	while (query[i] != 0 && query[i] != ':' && query[i] != '=') {
		i++;
	}
	name.data = query;
	name.size = i;
	if (!pkg_slice_equal(name, pkg_package_field(package, PKG_NAME))) {
		return (0);
	}
	if (query[i] == ':') {
		start = ++i;
		while (query[i] != 0 && query[i] != '=') {
			i++;
		}
		arch.data = query + start;
		arch.size = i - start;
		if (!pkg_slice_equal(arch,
		    pkg_package_field(package, PKG_ARCHITECTURE))) {
			return (0);
		}
	} else if (!cache_architecture(package, architecture)) {
		return (0);
	}
	return (query[i] != '=' || strcmp(query + i + 1,
	    pkg_package_field(package, PKG_VERSION)) == 0);
}

static int
cache_write(const char *text)
{
	size_t length;

	length = strlen(text);
	return (fwrite(text, 1, length, stdout) == length ? PKG_OK : PKG_EIO);
}

static int
cache_same(const struct pkg_package *left, const struct pkg_package *right)
{
	return (left != NULL &&
	    strcmp(pkg_package_field(left, PKG_NAME),
	    pkg_package_field(right, PKG_NAME)) == 0 &&
	    strcmp(pkg_package_field(left, PKG_VERSION),
	    pkg_package_field(right, PKG_VERSION)) == 0 &&
	    strcmp(pkg_package_field(left, PKG_ARCHITECTURE),
	    pkg_package_field(right, PKG_ARCHITECTURE)) == 0);
}

static int
cache_search(const struct pm_catalogue *catalogue,
    const struct cache_options *options, const char *architecture)
{
	const struct pkg_package *package;
	const char *name, *description, *previous, *newline;
	size_t i, length;
	int j, match, ret;

	previous = NULL;
	for (i = 0; i < catalogue->db.count; i++) {
		package = catalogue->sorted[i];
		if (!cache_architecture(package, architecture)) {
			continue;
		}
		name = pkg_package_field(package, PKG_NAME);
		if (previous != NULL && strcmp(name, previous) == 0) {
			continue;
		}
		previous = name;
		if (strcmp(options->command, "pkgnames") == 0) {
			if (options->count != 0 &&
			    strncmp(name, options->arguments[0],
			    strlen(options->arguments[0])) != 0) {
				continue;
			}
			if (printf("%s\n", name) < 0) {
				return (PKG_EIO);
			}
			continue;
		}
		description = pkg_package_field(package, PKG_DESCRIPTION);
		match = 1;
		for (j = 0; j < options->count; j++) {
			if (!cache_contains(name, options->arguments[j]) &&
			    (options->names_only || !cache_contains(description,
			    options->arguments[j]))) {
				match = 0;
				break;
			}
		}
		if (!match) {
			continue;
		}
		newline = strchr(description, '\n');
		length = newline == NULL ? strlen(description) :
		    (size_t)(newline - description);
		ret = printf("%s - ", name) < 0 ? PKG_EIO :
		    fwrite(description, 1, length, stdout) == length ?
		    PKG_OK : PKG_EIO;
		if (ret != PKG_OK || putchar('\n') == EOF) {
			return (PKG_EIO);
		}
	}
	return (PKG_OK);
}

static int
cache_show(const struct pm_catalogue *catalogue,
    const struct cache_options *options, const char *architecture)
{
	const struct pkg_package *package, *previous;
	size_t i, length;
	int j, found, any, ret;

	any = 0;
	for (j = 0; j < options->count; j++) {
		found = 0;
		previous = NULL;
		for (i = 0; i < catalogue->db.count; i++) {
			package = catalogue->sorted[i];
			if (!cache_query(package, options->arguments[j],
			    architecture) ||
			    cache_same(previous, package) ||
			    (!options->all_versions &&
			    package->pin_priority <= 0)) {
				continue;
			}
			previous = package;
			found = 1;
			any = 1;
			ret = cache_write(package->control);
			if (ret != PKG_OK) {
				return (ret);
			}
			length = strlen(package->control);
			if (length == 0 ||
			    package->control[length - 1] != '\n') {
				if (putchar('\n') == EOF) {
					return (PKG_EIO);
				}
			}
			if (putchar('\n') == EOF) {
				return (PKG_EIO);
			}
			if (!options->all_versions) {
				break;
			}
		}
		if (!found && fprintf(stderr,
		    "apt-cache: package not found: %s\n",
		    options->arguments[j]) < 0) {
			return (PKG_EIO);
		}
	}
	return (any ? PKG_OK : PKG_ENOTFOUND);
}

static int
cache_policy(const struct pm_catalogue *catalogue,
    const struct cache_options *options, const char *architecture)
{
	const struct pkg_package *package;
	const char *candidate;
	size_t i;
	int j;

	for (j = 0; j < options->count; j++) {
		candidate = "(none)";
		for (i = 0; i < catalogue->db.count; i++) {
			package = catalogue->sorted[i];
			if (package->pin_priority > 0 && cache_query(package,
			    options->arguments[j], architecture)) {
				candidate = pkg_package_field(package,
				    PKG_VERSION);
				break;
			}
		}
		if (printf("%s:\n  Candidate: %s\n  Version table:\n",
		    options->arguments[j], candidate) < 0) {
			return (PKG_EIO);
		}
		for (i = 0; i < catalogue->db.count; i++) {
			package = catalogue->sorted[i];
			if (cache_query(package, options->arguments[j],
			    architecture) &&
			    printf("     %s %d\n        %s\n",
			    pkg_package_field(package, PKG_VERSION),
			    (int)package->pin_priority, package->origin) < 0) {
				return (PKG_EIO);
			}
		}
	}
	return (PKG_OK);
}

int
main(int argc, char **argv)
{
	struct pm_config config;
	struct cache_options options;
	struct pm_catalogue catalogue;
	const char *architecture;
	size_t i;
	int ret;

	if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
	    strcmp(argv[1], "-h") == 0)) {
		ret = cache_usage(stdout);
		return (ret == PKG_OK && fflush(stdout) == 0 ? 0 : 1);
	}
	ret = cache_options(argc, argv, &options);
	if (ret == PKG_OK &&
	    strcmp(options.command, "search") != 0 &&
	    strcmp(options.command, "show") != 0 &&
	    strcmp(options.command, "pkgnames") != 0 &&
	    strcmp(options.command, "policy") != 0) {
		ret = PKG_EINVAL;
	}
	if (ret == PKG_OK &&
	    ((strcmp(options.command, "pkgnames") == 0 && options.count > 1) ||
	    (strcmp(options.command, "pkgnames") != 0 && options.count == 0))) {
		ret = PKG_EINVAL;
	}
	if (ret != PKG_OK) {
		cache_usage(stderr);
		free(options.sources);
		return (ret == PKG_EINVAL ? 2 : 1);
	}
	pm_catalogue_init(&catalogue);
	memset(&config, 0, sizeof(config));
	if (options.source_count == 0) {
		ret = pm_config_load(&config);
		if (ret == PKG_OK) {
			ret = pm_catalogue_load(&catalogue, &config);
		}
	} else {
		for (i = 0; i < options.source_count && ret == PKG_OK; i++) {
			ret = pm_catalogue_import(&catalogue,
			    options.sources[i], 500);
		}
		if (ret == PKG_OK) {
			ret = pm_catalogue_sort(&catalogue);
		}
	}
	architecture = options.architecture != NULL ? options.architecture :
	    config.architecture != NULL ? config.architecture : "amd64";
	if (ret == PKG_OK) {
		if (strcmp(options.command, "show") == 0) {
			ret = cache_show(&catalogue, &options, architecture);
		} else if (strcmp(options.command, "policy") == 0) {
			ret = cache_policy(&catalogue, &options, architecture);
		} else {
			ret = cache_search(&catalogue, &options, architecture);
		}
	}
	pm_catalogue_free(&catalogue);
	pm_config_free(&config);
	free(options.sources);
	if (fflush(stdout) != 0) {
		ret = PKG_EIO;
	}
	if (ret != PKG_OK) {
		fprintf(stderr, "apt-cache: %s\n", pkg_strerror(ret));
	}
	return (ret == PKG_OK ? 0 : 1);
}
