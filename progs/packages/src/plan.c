/* !DEFINES!

$define %func plan_same as function with args left, right
$define %func plan_selected as function with args catalogue, selection,
	installed
$define %func plan_installed as function with args catalogue, package
$define %func plan_add as function with args plan, action, package, installed
$define %func pm_plan_build as function with args catalogue, requests, count,
	policy, plan
$define %func pm_plan_free as procedure with args plan

*/

/* !SPACE!

$space %internal plan_same, plan_selected, plan_installed, plan_add
$space %export pm_plan_build, pm_plan_free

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

#include <pm_plan.h>
#include <stdlib.h>
#include <string.h>

static int
plan_same(const struct pkg_package *left, const struct pkg_package *right)
{
	return (strcmp(pkg_package_field(left, PKG_NAME),
	    pkg_package_field(right, PKG_NAME)) == 0 &&
	    strcmp(pkg_package_field(left, PKG_ARCHITECTURE),
	    pkg_package_field(right, PKG_ARCHITECTURE)) == 0);
}

static const struct pkg_package *
plan_selected(const struct pm_catalogue *catalogue,
    const struct pkg_plan *selection, const struct pkg_package *installed)
{
	size_t i;

	for (i = 0; i < catalogue->db.count; i++) {
		if (selection->selected[i] &&
		    plan_same(&catalogue->db.packages[i], installed)) {
			return (&catalogue->db.packages[i]);
		}
	}
	return (NULL);
}

static const struct pkg_package *
plan_installed(const struct pm_catalogue *catalogue,
    const struct pkg_package *package)
{
	size_t i;

	for (i = 0; i < catalogue->db.count; i++) {
		if ((catalogue->db.packages[i].flags & PKG_INSTALLED) != 0 &&
		    plan_same(&catalogue->db.packages[i], package)) {
			return (&catalogue->db.packages[i]);
		}
	}
	return (NULL);
}

static int
plan_add(struct pm_plan *plan, enum pm_change_action action,
    const struct pkg_package *package, const struct pkg_package *installed)
{
	struct pm_change *grown;

	if (plan->count >= SIZE_MAX / sizeof(*grown)) {
		return (PKG_EOVERFLOW);
	}
	grown = realloc(plan->changes, (plan->count + 1) * sizeof(*grown));
	if (grown == NULL) {
		return (PKG_ENOMEM);
	}
	plan->changes = grown;
	grown[plan->count].action = action;
	grown[plan->count].package = package;
	grown[plan->count].installed = installed;
	plan->count++;
	return (PKG_OK);
}

int
pm_plan_build(const struct pm_catalogue *catalogue,
    const struct pkg_request *requests, size_t count,
    const struct pkg_solve_policy *policy, struct pm_plan *plan)
{
	const struct pkg_package *package, *selected, *installed;
	enum pm_change_action action;
	size_t i;
	int comparison, ret;

	if (catalogue == NULL || policy == NULL || plan == NULL) {
		return (PKG_EINVAL);
	}
	memset(plan, 0, sizeof(*plan));
	ret = pkg_solve(&catalogue->db, requests, count, policy,
	    &plan->selection);
	for (i = 0; ret == PKG_OK && i < catalogue->db.count; i++) {
		package = &catalogue->db.packages[i];
		if ((package->flags & PKG_INSTALLED) == 0) {
			continue;
		}
		selected = plan_selected(catalogue, &plan->selection, package);
		if (selected == NULL) {
			ret = plan_add(plan, PM_CHANGE_REMOVE, NULL, package);
			continue;
		}
		comparison = pkg_version_compare(
		    pkg_package_field(selected, PKG_VERSION),
		    pkg_package_field(package, PKG_VERSION));
		if (comparison == 0) {
			continue;
		}
		action = comparison > 0 ? PM_CHANGE_UPGRADE :
		    PM_CHANGE_DOWNGRADE;
		ret = plan_add(plan, action, selected, package);
	}
	for (i = 0; ret == PKG_OK && i < catalogue->db.count; i++) {
		package = &catalogue->db.packages[i];
		if (!plan->selection.selected[i] ||
		    (package->flags & PKG_INSTALLED) != 0) {
			continue;
		}
		installed = plan_installed(catalogue, package);
		if (installed == NULL) {
			ret = plan_add(plan, PM_CHANGE_INSTALL, package, NULL);
		}
	}
	if (ret != PKG_OK) {
		pm_plan_free(plan);
	}
	return (ret);
}

void
pm_plan_free(struct pm_plan *plan)
{
	if (plan == NULL) {
		return;
	}
	pkg_plan_free(&plan->selection);
	free(plan->changes);
	memset(plan, 0, sizeof(*plan));
}
