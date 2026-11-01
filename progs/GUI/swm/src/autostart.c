/* !DEFINES!

$define %func swm_autostart as procedure with args swm_state_t *

*/

/* !SPACE!

$space %export swm_autostart

*/

/*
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

#include <swm/swm.h>
#include <desktop_config.h>
#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <string.h>

void
swm_autostart(swm_state_t *swm)
{
	struct kevent change;
	desktop_store_t store;
	const desktop_record_t *record;
	size_t i;
	int pid;

	store.handle = -1;
	if (desktopStoreOpen(&store, DESKTOP_STORE_AUTOSTART) != 0) {
		fprintf(stderr, "swm: cannot read autostart: %s\n",
			strerror(errno));
		return;
	}
	for (i = 0; i < store.count; i++) {
		record = &store.records[i];
		if (!record->enabled) {
			continue;
		}
		pid = desktopRecordLaunch(record, NULL);
		if (pid < 0) {
			fprintf(stderr, "swm: cannot start %s: %s\n",
				record->path, strerror(errno));
			continue;
		}
		memset(&change, 0, sizeof(change));
		change.ident = (uint64_t)(uint32_t)pid;
		change.filter = EVFILT_PROC;
		change.flags = EV_ADD | EV_ONESHOT;
		change.fflags = NOTE_EXIT;
		if (eventWait(swm->kq, &change, 1, NULL, 0, 0) < 0) {
			fprintf(stderr,
				"swm: cannot watch autostart pid %d: %s\n", pid,
				strerror(errno));
		}
	}
	desktopStoreClose(&store);
}
