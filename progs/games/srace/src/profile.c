/* !DEFINES!

$define %type profile as versioned Simple Race save record
$define %func race_load as procedure with args struct race *
$define %func race_save as procedure with args struct race *

*/

/* !SPACE!

$space %internal race_load, race_save

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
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

#include "srace.h"

#include <stdio.h>
#include <string.h>

#define PROFILE_V1	0x01335253U

_Static_assert(sizeof(struct profile) == 20, "Simple Race v1 record size");

void
race_load(struct race *race)
{
	struct profile	saved;

	if (gameLoad("srace", &saved, sizeof(saved)) == 0 &&
	    saved.tag == PROFILE_V1 && saved.model < MODELS) {
		race->profile = saved;
		return;
	}
	memset(&race->profile, 0, sizeof(race->profile));
	race->profile.tag = PROFILE_V1;
	race->modified = 1;
}

void
race_save(struct race *race)
{
	struct profile	*p;
	uint32_t	metres;

	p = &race->profile;
	metres = race_metres(&race->run);
	if (race->phase != GARAGE && metres > p->best[p->model]) {
		p->best[p->model] = metres;
		race->modified = 1;
	}
	if (!race->modified) {
		return;
	}
	race->save_error = gameSave("srace", p, sizeof(*p)) != 0;
	if (race->save_error) {
		fputs("srace could not save the profile\n", stderr);
	} else {
		race->modified = 0;
	}
}
