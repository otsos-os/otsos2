/* !DEFINES!

$define %type uint32_t as compositor restart delay in milliseconds

$define %func event_change as function with args uint64_t ident, int16_t filter,
	uint16_t flags, uint32_t fflags, int64_t data
$define %func restart_later as function with args void
$define %func start_swm as function with args void
$define %func reap_children as function with args void
$define %func main as start with args int argc, char **argv, char **envp

*/

/* !SPACE!

$space %internal event_change
$space %internal restart_later
$space %internal start_swm
$space %internal reap_children
$space %export main

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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

#include <native.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define	INIT_SWM_PATH		"/usr/bin/swm"
#define	INIT_RESTART_TIMER	1
#define	RESTART_DELAY_MS	1000
#define	MAX_RESTART_MS	30000

static uint32_t	restart_delay;
static int	queue, swm_pid, restart_armed;

static int
event_change(uint64_t ident, int16_t filter, uint16_t flags, uint32_t fflags,
    int64_t data)
{
	struct kevent	change, receipt;

	memset(&change, 0, sizeof(change));
	memset(&receipt, 0, sizeof(receipt));
	change.ident = ident;
	change.filter = filter;
	change.flags = flags | EV_RECEIPT;
	change.fflags = fflags;
	change.data = data;
	if (eventWait(queue, &change, 1, &receipt, 1, 0) < 0) {
		return (-1);
	}
	return ((receipt.flags & EV_ERROR) && receipt.data == 0 ? 0 : -1);
}

static int
restart_later(void)
{
	if (restart_armed) {
		return (0);
	}
	if (event_change(INIT_RESTART_TIMER, EVFILT_TIMER, EV_ADD | EV_ONESHOT,
	    0, restart_delay) < 0) {
		fprintf(stderr, "init: cannot arm compositor restart timer\n");
		return (-1);
	}
	restart_armed = 1;
	if (restart_delay < MAX_RESTART_MS) {
		restart_delay *= 2;
		if (restart_delay > MAX_RESTART_MS) {
			restart_delay = MAX_RESTART_MS;
		}
	}
	return (0);
}

static int
start_swm(void)
{
	char	*argv[2];
	int	standard_io[IO_STANDARD_COUNT];

	if (swm_pid >= 0) {
		return (0);
	}
	argv[0] = (char *)INIT_SWM_PATH;
	argv[1] = NULL;
	if (ioGetStandards(standard_io) < 0) {
		return (-1);
	}
	swm_pid = procSpawnIo(INIT_SWM_PATH, argv, NULL, standard_io,
	    API_PROC_SPAWN_ABI_NATIVE);
	if (swm_pid < 0) {
		fprintf(stderr, "init: cannot start %s: %s\n", INIT_SWM_PATH,
		    strerror(errno));
		return (restart_later());
	}
	return (0);
}

static int
reap_children(void)
{
	int	pid, status;

	for (;;) {
		pid = procTryWait(&status);
		if (pid <= 0) {
			if (pid < 0 && errno == EINTR) {
				continue;
			}
			return (0);
		}
		if (pid == swm_pid) {
			fprintf(stderr, "init: %s exited with %d\n",
			    INIT_SWM_PATH, status);
			swm_pid = -1;
			if (restart_later() < 0) {
				return (-1);
			}
		}
	}
}

int
main(int argc, char **argv, char **envp)
{
	// switch personality
	personality(API_PERSONALITY_NATIVE);
	struct kevent	events[8];
	int		standard_io[IO_STANDARD_COUNT];
	int		i, count, log_handle;

	(void)argc;
	(void)argv;
	(void)envp;
	swm_pid = -1;
	restart_armed = 0;
	restart_delay = RESTART_DELAY_MS;
	log_handle = entityOpen(CON_LOG_PATH, ENTITY_ACCESS_WRITE);
	if (log_handle < 0) {
		return (1);
	}
	standard_io[IO_STANDARD_INPUT] = IO_HANDLE_CLOSED;
	standard_io[IO_STANDARD_OUTPUT] = log_handle;
	standard_io[IO_STANDARD_ERROR] = log_handle;
	if (ioSetStandards(standard_io) < 0) {
		(void)entityClose(log_handle);
		return (1);
	}
	(void)entityClose(log_handle);
	queue = eventKqueue();
	if (queue < 0 || event_change((uint64_t)procGetpid(), EVFILT_PROC,
	    EV_ADD | EV_CLEAR, NOTE_REAP, 0) < 0) {
		fprintf(stderr,
		    "init: cannot initialize process supervision\n");
		return (1);
	}
	if (start_swm() < 0) {
		return (1);
	}
	for (;;) {
		if (reap_children() < 0) {
			return (1);
		}
		count = eventWait(queue, NULL, 0, events, 8, -1);
		if (count < 0) {
			if (errno == EINTR) {
				continue;
			}
			fprintf(stderr,
			    "init: process supervision wait failed\n");
			return (1);
		}
		for (i = 0; i < count; i++) {
			if (events[i].filter == EVFILT_TIMER &&
			    events[i].ident == INIT_RESTART_TIMER) {
				restart_armed = 0;
				if (start_swm() < 0) {
					return (1);
				}
			}
		}
	}
}
