/* !DEFINES!

$define %func apt_usage as procedure with args stream
$define %func apt_moo as function with args count
$define %func apt_list_result as function with args package, argument
$define %func apt_search_result as function with args package, argument
$define %func apt_show_result as function with args package, argument
$define %func apt_query as function with args config, command, arguments,
	count
$define %func apt_change_package as function with args change
$define %func apt_size_add as function with args total, value
$define %func apt_format_size as procedure with args size, text
$define %func apt_print_summary as function with args plan
$define %func apt_print_plan as function with args plan
$define %func apt_confirm as function with args confirmed
$define %func apt_plan as function with args config, command, arguments,
	count, simulate, assume yes, force overwrite
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal apt_usage, apt_moo, apt_list_result, apt_search_result
$space %internal apt_show_result, apt_query
$space %internal apt_change_package, apt_size_add, apt_format_size
$space %internal apt_print_summary, apt_print_plan, apt_confirm, apt_plan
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

#include <native.h>
#include <pm_config.h>
#include <pm_apply.h>
#include <pm_plan.h>
#include <pm_query.h>
#include <pm_state.h>
#include <pm_update.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
apt_usage(FILE *stream)
{
	static const char usage[] =
	    "Usage: apt COMMAND [ARGUMENT...]\n"
	    "Commands:\n"
	    "  update              Download repository metadata\n"
	    "  list [PATTERN...]   List candidate packages\n"
	    "  search TERM...      Search names and descriptions\n"
	    "  show PACKAGE...     Show package metadata\n"
	    "  install PACKAGE...  Install packages and dependencies\n"
	    "  remove PACKAGE...   Remove packages\n"
	    "  upgrade             Upgrade installed packages\n"
	    "  moo [moo [moo]]     Show the apt cow\n"
	    "Options for changes:\n"
	    "  -s, --simulate      Resolve and print without changing files\n"
	    "  -y, --yes           Assume yes to the confirmation prompt\n"
	    "  --force-overwrite   Force overwriting existing files\n";

	(void)fwrite(usage, 1, sizeof(usage) - 1, stream);
}

static int
apt_moo(size_t count)
{
	static const char cow_one[] =
	    "                 (__)\n"
	    "                 (oo)\n"
	    "           /------\\/\n"
	    "          / |    ||\n"
	    "         *  /\\---/\\\n"
	    "            ~~   ~~\n";
	static const char cow_two[] =
	    "                 (__)\n"
	    "         _______~(..)~\n"
	    "           ,----\\(oo)\n"
	    "          /|____|,'\n"
	    "         * /\\  /\\\n"
	    "wWwWwWwWwWwWwWwWwWwWwWwWwWwWw\n";
	static const char cow_three[] =
	    "                     \\_/\n"
	    "   m00h  (__)       -(_)-\n"
	    "      \\  ~Oo~___     / \\\n"
	    "         (..)  |\\\n"
	    "___________|_|_|_____________\n";
	static const char message[] =
	    "...\"Have you mooed today?\"...\n";
	const char *cow;
	size_t length;

	if (count == 1) {
		cow = cow_one;
	} else if (count == 2) {
		cow = cow_two;
	} else {
		cow = cow_three;
	}
	length = strlen(cow);
	if (fwrite(cow, 1, length, stdout) != length ||
	    fwrite(message, 1, sizeof(message) - 1, stdout) !=
	    sizeof(message) - 1) {
		return (PKG_EIO);
	}
	return (PKG_OK);
}

static int
apt_list_result(const struct pkg_package *package, void *argument)
{
	(void)argument;
	return (printf("%s %s %s\n", pkg_package_field(package, PKG_NAME),
	    pkg_package_field(package, PKG_VERSION),
	    pkg_package_field(package, PKG_ARCHITECTURE)) < 0 ?
	    PKG_EIO : PKG_OK);
}

static int
apt_search_result(const struct pkg_package *package, void *argument)
{
	const char *description, *newline;
	size_t length;

	(void)argument;
	description = pkg_package_field(package, PKG_DESCRIPTION);
	if (description == NULL) {
		description = "";
	}
	newline = strchr(description, '\n');
	length = newline == NULL ? strlen(description) :
	    (size_t)(newline - description);
	if (printf("%s - ", pkg_package_field(package, PKG_NAME)) < 0 ||
	    fwrite(description, 1, length, stdout) != length ||
	    fputc('\n', stdout) == EOF) {
		return (PKG_EIO);
	}
	return (PKG_OK);
}

static int
apt_show_result(const struct pkg_package *package, void *argument)
{
	size_t length;

	(void)argument;
	length = strlen(package->control);
	if (fwrite(package->control, 1, length, stdout) != length ||
	    (length != 0 && package->control[length - 1] != '\n' &&
	    fputc('\n', stdout) == EOF) || fputc('\n', stdout) == EOF) {
		return (PKG_EIO);
	}
	return (PKG_OK);
}

static int
apt_query(const struct pm_config *config, const char *command,
    char **arguments, size_t count)
{
	const struct pkg_package *package;
	struct pm_catalogue catalogue;
	size_t i;
	int ret;

	pm_catalogue_init(&catalogue);
	ret = pm_catalogue_load(&catalogue, config);
	if (ret != PKG_OK) {
		pm_catalogue_free(&catalogue);
		return (ret);
	}
	if (strcmp(command, "list") == 0) {
		ret = pm_query_list(&catalogue, arguments, count,
		    config->architecture, apt_list_result, NULL);
	} else if (strcmp(command, "search") == 0) {
		ret = count == 0 ? PKG_EINVAL :
		    pm_query_search(&catalogue, arguments, count, 0,
		    config->architecture, apt_search_result, NULL);
	} else if (strcmp(command, "show") == 0) {
		ret = count == 0 ? PKG_EINVAL : PKG_OK;
		for (i = 0; ret == PKG_OK && i < count; i++) {
			package = pm_query_candidate(&catalogue, arguments[i],
			    config->architecture);
			ret = package == NULL ? PKG_ENOTFOUND :
			    apt_show_result(package, NULL);
		}
	} else {
		ret = PKG_EINVAL;
	}
	pm_catalogue_free(&catalogue);
	return (ret);
}

static const struct pkg_package *
apt_change_package(const struct pm_change *change)
{
	return (change->package != NULL ? change->package : change->installed);
}

static int
apt_size_add(uint64_t *total, uint64_t value)
{
	if (UINT64_MAX - *total < value) {
		return (PKG_EOVERFLOW);
	}
	*total += value;
	return (PKG_OK);
}

static void
apt_format_size(uint64_t size, char text[32])
{
	static const char *const units[] = {
		"B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB"
	};
	uint64_t divisor, quotient, remainder;
	size_t unit;
	unsigned int tenth;

	divisor = 1;
	unit = 0;
	while (unit + 1 < sizeof(units) / sizeof(units[0]) &&
	    size / divisor >= 1024) {
		divisor *= 1024;
		unit++;
	}
	if (unit == 0) {
		(void)snprintf(text, 32, "%llu B", (unsigned long long)size);
		return;
	}
	quotient = size / divisor;
	remainder = size % divisor;
	tenth = (unsigned int)(remainder / (divisor / 10));
	if (tenth > 9) {
		tenth = 9;
	}
	(void)snprintf(text, 32, "%llu.%u %s",
	    (unsigned long long)quotient, tenth, units[unit]);
}

static int
apt_print_summary(const struct pm_plan *plan)
{
	const struct pm_change *change;
	char download_text[32], space_text[32];
	uint64_t added, download, removed, difference;
	size_t counts[4];
	size_t i;
	int ret;

	memset(counts, 0, sizeof(counts));
	added = 0;
	download = 0;
	removed = 0;
	for (i = 0; i < plan->count; i++) {
		change = &plan->changes[i];
		counts[change->action]++;
		if (change->package != NULL) {
			ret = apt_size_add(&download,
			    change->package->archive_size);
			if (ret == PKG_OK) {
				ret = apt_size_add(&added,
				    change->package->installed_size);
			}
			if (ret != PKG_OK) {
				return (ret);
			}
		}
		if (change->installed != NULL) {
			ret = apt_size_add(&removed,
			    change->installed->installed_size);
			if (ret != PKG_OK) {
				return (ret);
			}
		}
	}
	if (printf("%zu upgraded, %zu newly installed, %zu downgraded, "
	    "%zu to remove.\n", counts[PM_CHANGE_UPGRADE],
	    counts[PM_CHANGE_INSTALL], counts[PM_CHANGE_DOWNGRADE],
	    counts[PM_CHANGE_REMOVE]) < 0) {
		return (PKG_EIO);
	}
	if (download != 0) {
		apt_format_size(download, download_text);
		if (printf("Need to get %s of archives.\n", download_text) < 0) {
			return (PKG_EIO);
		}
	}
	if (added >= removed) {
		difference = added - removed;
		apt_format_size(difference, space_text);
		return (printf("After this operation, %s of additional disk "
		    "space will be used.\n", space_text) < 0 ?
		    PKG_EIO : PKG_OK);
	}
	difference = removed - added;
	apt_format_size(difference, space_text);
	return (printf("After this operation, %s of disk space will be "
	    "freed.\n", space_text) < 0 ? PKG_EIO : PKG_OK);
}

static int
apt_print_plan(const struct pm_plan *plan)
{
	static const char *const headings[] = {
	    "The following NEW packages will be installed:",
	    "The following packages will be upgraded:",
	    "The following packages will be DOWNGRADED:",
	    "The following packages will be REMOVED:"
	};
	const struct pkg_package *package;
	size_t action, i, count;

	for (action = 0; action < sizeof(headings) / sizeof(headings[0]);
	    action++) {
		count = 0;
		for (i = 0; i < plan->count; i++) {
			if ((size_t)plan->changes[i].action == action) {
				count++;
			}
		}
		if (count == 0) {
			continue;
		}
		if (printf("%s\n", headings[action]) < 0) {
			return (PKG_EIO);
		}
		for (i = 0; i < plan->count; i++) {
			if ((size_t)plan->changes[i].action != action) {
				continue;
			}
			package = apt_change_package(&plan->changes[i]);
			if (printf("  %s (%s)\n",
			    pkg_package_field(package, PKG_NAME),
			    pkg_package_field(package, PKG_VERSION)) < 0) {
				return (PKG_EIO);
			}
		}
	}
	return (apt_print_summary(plan));
}

static int
apt_confirm(int *confirmed)
{
	char answer[32];
	char *start, *end;

	if (confirmed == NULL) {
		return (PKG_EINVAL);
	}
	*confirmed = 0;
	for (;;) {
		if (printf("Do you want to continue? [Y/n] ") < 0 ||
		    fflush(stdout) != 0) {
			return (PKG_EIO);
		}
		if (fgets(answer, sizeof(answer), stdin) == NULL) {
			return (printf("\nAbort.\n") < 0 ? PKG_EIO : PKG_OK);
		}
		start = answer;
		while (*start == ' ' || *start == '\t') {
			start++;
		}
		end = start + strlen(start);
		while (end != start && (end[-1] == '\n' || end[-1] == '\r' ||
		    end[-1] == ' ' || end[-1] == '\t')) {
			*--end = 0;
		}
		if (*start == 0 || ((start[0] == 'y' || start[0] == 'Y') &&
		    start[1] == 0) || strcmp(start, "yes") == 0 ||
		    strcmp(start, "YES") == 0) {
			*confirmed = 1;
			return (PKG_OK);
		}
		if (((start[0] == 'n' || start[0] == 'N') && start[1] == 0) ||
		    strcmp(start, "no") == 0 || strcmp(start, "NO") == 0) {
			return (printf("Abort.\n") < 0 ? PKG_EIO : PKG_OK);
		}
		if (printf("Please answer yes or no.\n") < 0) {
			return (PKG_EIO);
		}
	}
}

static int
apt_plan(const struct pm_config *config, const char *command,
    char **arguments, size_t count, int simulate, int assume_yes,
    int force_overwrite)
{
	struct pkg_solve_policy policy;
	struct pm_catalogue catalogue;
	struct pkg_request *requests;
	struct pm_plan plan;
	size_t i, request_count;
	int confirmed, ret;

	if ((strcmp(command, "install") == 0 ||
	    strcmp(command, "remove") == 0) && count == 0) {
		return (PKG_EINVAL);
	}
	pm_catalogue_init(&catalogue);
	memset(&plan, 0, sizeof(plan));
	requests = NULL;
	ret = pm_catalogue_load(&catalogue, config);
	if (ret == PKG_OK) {
		ret = pm_state_load(&catalogue, config);
	}
	request_count = count;
	if (ret == PKG_OK && strcmp(command, "upgrade") == 0) {
		request_count = 0;
		for (i = 0; i < catalogue.db.count; i++) {
			if (catalogue.db.packages[i].flags & PKG_INSTALLED) {
				request_count++;
			}
		}
	}
	if (ret == PKG_OK && request_count != 0) {
		requests = calloc(request_count, sizeof(*requests));
		if (requests == NULL) {
			ret = PKG_ENOMEM;
		}
	}
	if (ret == PKG_OK && strcmp(command, "upgrade") == 0) {
		request_count = 0;
		for (i = 0; i < catalogue.db.count; i++) {
			if (!(catalogue.db.packages[i].flags & PKG_INSTALLED)) {
				continue;
			}
			requests[request_count].name = pkg_package_field(
			    &catalogue.db.packages[i], PKG_NAME);
			requests[request_count].architecture = pkg_package_field(
			    &catalogue.db.packages[i], PKG_ARCHITECTURE);
			requests[request_count].action = PKG_REQUEST_UPGRADE;
			request_count++;
		}
	} else if (ret == PKG_OK) {
		for (i = 0; i < request_count; i++) {
			requests[i].name = arguments[i];
			requests[i].action = strcmp(command, "remove") == 0 ?
			    PKG_REQUEST_REMOVE : PKG_REQUEST_INSTALL;
		}
	}
	policy = config->solver;
	policy.allow_removal = strcmp(command, "remove") == 0;
	if (ret == PKG_OK) {
		ret = pm_plan_build(&catalogue, requests, request_count,
		    &policy, &plan);
	}
	if (ret == PKG_OK && force_overwrite) {
		plan.flags |= PM_PLAN_FORCE_OVERWRITE;
	}
	if (ret == PKG_OK) {
		ret = apt_print_plan(&plan);
	}
	confirmed = assume_yes;
	if (ret == PKG_OK && !simulate && plan.count != 0 && !confirmed) {
		ret = apt_confirm(&confirmed);
	}
	if (ret == PKG_OK && !simulate && plan.count != 0 && confirmed) {
		ret = pm_apply_plan(config, &catalogue, &plan);
	}
	pm_plan_free(&plan);
	free(requests);
	pm_catalogue_free(&catalogue);
	return (ret);
}

int
main(int argc, char **argv)
{
	struct pm_config config;
	char **arguments;
	size_t count, i, moo_count, write;
	int ret, assume_yes, change, force_overwrite, simulate;

	if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
	    strcmp(argv[1], "-h") == 0)) {
		apt_usage(stdout);
		return (0);
	}
	if (argc >= 2 && strcmp(argv[1], "moo") == 0) {
		moo_count = (size_t)argc - 1;
		for (i = 1; i < (size_t)argc; i++) {
			if (strcmp(argv[i], "moo") != 0) {
				apt_usage(stderr);
				return (2);
			}
		}
		return (apt_moo(moo_count) == PKG_OK ? 0 : 1);
	}
	change = argc >= 2 && (strcmp(argv[1], "install") == 0 ||
	    strcmp(argv[1], "remove") == 0 ||
	    strcmp(argv[1], "upgrade") == 0);
	if (argc < 2 || (strcmp(argv[1], "update") == 0 && argc != 2) ||
	    (strcmp(argv[1], "update") != 0 &&
	    strcmp(argv[1], "list") != 0 &&
	    strcmp(argv[1], "search") != 0 &&
	    strcmp(argv[1], "show") != 0 && !change)) {
		apt_usage(stderr);
		return (2);
	}
	arguments = argv + 2;
	count = (size_t)(argc - 2);
	simulate = 0;
	assume_yes = 0;
	force_overwrite = 0;
	write = 0;
	for (i = 0; change && i < count; i++) {
		if (strcmp(arguments[i], "-s") == 0 ||
		    strcmp(arguments[i], "--simulate") == 0) {
			simulate = 1;
		} else if (strcmp(arguments[i], "-y") == 0 ||
		    strcmp(arguments[i], "--yes") == 0) {
			assume_yes = 1;
		} else if (strcmp(arguments[i], "--force-overwrite") == 0) {
			force_overwrite = 1;
		} else {
			arguments[write++] = arguments[i];
		}
	}
	if (change) {
		count = write;
	}
	if (strcmp(argv[1], "upgrade") == 0 && count != 0) {
		apt_usage(stderr);
		return (2);
	}
	ret = pm_config_load(&config);
	if (ret != PKG_OK) {
		fprintf(stderr, "apt: configuration: %s\n", pkg_strerror(ret));
		return (1);
	}
	ret = strcmp(argv[1], "update") == 0 ? pm_update_run(&config) :
	    change ? apt_plan(&config, argv[1], arguments, count, simulate,
	    assume_yes, force_overwrite) :
	    apt_query(&config, argv[1], arguments, count);
	pm_config_free(&config);
	if (ret != PKG_OK) {
		fprintf(stderr, "apt: %s: %s\n", argv[1],
		    pkg_strerror(ret));
		return (1);
	}
	return (0);
}
