/* !DEFINES!

$define %func pm_apply_plan as function with args config, catalogue, plan

*/

/* !SPACE!

$space %export pm_apply_plan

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

#ifndef PM_APPLY_H
#define PM_APPLY_H

#include <pm_plan.h>

/* Prepare the archives, then publish the plan in a filesystem transaction. */
int	pm_apply_plan(const struct pm_config *config,
	    const struct pm_catalogue *catalogue, const struct pm_plan *plan);

#endif
