/* !DEFINES!

$define %type pm_change_action as package transaction operation
$define %type pm_change as selected package and installed predecessor
$define %type pm_plan as dependency solution and concrete changes
$define %func pm_plan_build as function with args catalogue, requests, count,
	policy, plan
$define %func pm_plan_free as procedure with args plan

*/

/* !SPACE!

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

#ifndef PM_PLAN_H
#define PM_PLAN_H

#include <pm_catalogue.h>

#define PM_PLAN_FORCE_OVERWRITE 0x0001u

enum pm_change_action {
	PM_CHANGE_INSTALL,
	PM_CHANGE_UPGRADE,
	PM_CHANGE_DOWNGRADE,
	PM_CHANGE_REMOVE
};

struct pm_change {
	const struct pkg_package *package;
	const struct pkg_package *installed;
	enum pm_change_action action;
};

struct pm_plan {
	struct pkg_plan selection;
	struct pm_change *changes;
	size_t count;
	unsigned int flags;
};

int	pm_plan_build(const struct pm_catalogue *catalogue,
	    const struct pkg_request *requests, size_t count,
	    const struct pkg_solve_policy *policy, struct pm_plan *plan);
void	pm_plan_free(struct pm_plan *plan);

#endif
