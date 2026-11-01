/* !DEFINES!

$define %func swm_children_reap as function with args swm_state_t *swm
$define %func swm_start_de as function with args void
$define %func swm_de_watch as function with args swm_state_t *swm, int pid
$define %func swm_de_unwatch as procedure with args swm_state_t *swm
$define %func swm_de_restart as function with args swm_state_t *swm
$define %func swm_drain_protocol as function with args swm_state_t *swm
$define %func swm_poll_input as function with args swm_state_t *swm
$define %func swm_now_ms as function with args const swm_state_t *swm
$define %func swm_now_us as function with args const swm_state_t *swm
$define %func swm_stats_interval as procedure with args swm_state_t *swm,
	uint32_t now_ms
$define %func swm_deliver_frames as function with args swm_state_t *swm
$define %func swm_display_resize as function with args swm_state_t *swm
$define %func swm_run as function with args swm_state_t *swm
$define %func main as start with args void

*/

/* !SPACE!

$space %internal swm_children_reap
$space %internal swm_start_de
$space %internal swm_de_watch
$space %internal swm_de_unwatch
$space %internal swm_de_restart
$space %internal swm_drain_protocol
$space %internal swm_poll_input
$space %internal swm_now_ms
$space %internal swm_now_us
$space %internal swm_stats_interval
$space %internal swm_deliver_frames
$space %internal swm_display_resize
$space %internal swm_run
$space %export main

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

#include "backend/backend.h"
#include "cursor/cursor.h"
#include "interaction/interaction.h"
#include "keyboard/keyboard.h"
#include "protocol/protocol.h"
#include "render/render.h"
#include "surface/surface.h"
#include "window/window.h"

#include <native.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SWM_WAIT_MS 8
#define SWM_INPUT_BATCH 64
#define SWM_BACKGROUND 0xff101418U
#define SWM_DE_MAX_RESTARTS 3
#define SWM_DE_PATH "/usr/bin/de"

struct swm_frame_delivery {
	uint32_t sent;
	uint32_t dropped;
};

static int
swm_children_reap(swm_state_t *swm);

static int
swm_start_de(void)
{
	char *argv[2];

	argv[0] = (char *)SWM_DE_PATH;
	argv[1] = NULL;
	return (procSpawnNative(SWM_DE_PATH, argv, NULL));
}

static int
swm_de_watch(swm_state_t *swm, int pid)
{
	struct kevent change;
	int handle;

	handle = procOpen((uint32_t)pid);
	if (handle < 0) {
		return (-1);
	}

	memset(&change, 0, sizeof(change));
	change.ident = (uint64_t)(uint32_t)pid;
	change.filter = EVFILT_PROC;
	change.flags = EV_ADD | EV_ONESHOT;
	change.fflags = NOTE_EXIT;
	if (eventWait(swm->kq, &change, 1, NULL, 0, 0) < 0) {
		(void)procClose(handle);
		return (-1);
	}

	swm->de_pid = pid;
	swm->de_handle = handle;
	return (0);
}

static void
swm_de_unwatch(swm_state_t *swm)
{
	struct kevent change;

	if (swm->de_pid > 0 && swm->kq >= 0) {
		memset(&change, 0, sizeof(change));
		change.ident = (uint64_t)(uint32_t)swm->de_pid;
		change.filter = EVFILT_PROC;
		change.flags = EV_DELETE;
		(void)eventWait(swm->kq, &change, 1, NULL, 0, 0);
	}
	if (swm->de_handle >= 0) {
		(void)procClose(swm->de_handle);
		swm->de_handle = -1;
	}
	swm->de_pid = 0;
}

static int
swm_de_restart(swm_state_t *swm)
{
	int pid;

	swm_de_unwatch(swm);
	if (swm->de_restarts >= SWM_DE_MAX_RESTARTS) {
		fprintf(stderr, "swm: %s died %d times, giving up\n",
			SWM_DE_PATH, swm->de_restarts);
		return (-1);
	}
	swm->de_restarts++;
	pid = swm_start_de();
	if (pid < 0) {
		fprintf(stderr, "swm: cannot restart %s: %s\n", SWM_DE_PATH,
			strerror(errno));
		return (-1);
	}
	if (swm_de_watch(swm, pid) != 0) {
		fprintf(stderr, "swm: cannot watch %s: %s\n", SWM_DE_PATH,
			strerror(errno));
		(void)procKill((uint32_t)pid, 9);
		return (-1);
	}
	fprintf(stderr, "swm: restarted %s as pid %d\n", SWM_DE_PATH, pid);
	return (0);
}

static int
swm_drain_protocol(swm_state_t *swm)
{
	int ret;

	for (;;) {
		ret = swm_protocol_dispatch(swm);
		if (ret <= 0) {
			return (0);
		}
	}
}

static int
swm_poll_input(swm_state_t *swm)
{
	struct srapi_input_event events[SWM_INPUT_BATCH];
	srapi_device_t *device;
	int count, total;
	uint32_t i;

	device = swm_output_device(swm->output);
	if (device == NULL) {
		return (0);
	}
	total = 0;
	while (total < SWM_INPUT_BATCH) {
		count = srapiPollInput(device, events, SWM_INPUT_BATCH - total);
		if (count <= 0) {
			return (total);
		}
		for (i = 0; i < (uint32_t)count; i++) {
			swm_interaction_forward_input(swm, &events[i]);
		}
		total += count;
		if (swm->should_quit) {
			return (total);
		}
	}
	return (total);
}

static uint32_t
swm_now_ms(const swm_state_t *swm)
{
	struct api_timeinfo timeinfo;
	uint64_t now;

	memset(&timeinfo, 0, sizeof(timeinfo));
	if (sysTimeInfo(&timeinfo) != 0) {
		return ((uint32_t)(swm->frame_count * 16U));
	}
	now = timeinfo.uptime_sec * 1000ULL;
	now += timeinfo.uptime_nsec / 1000000ULL;
	return ((uint32_t)now);
}

static uint64_t
swm_now_us(const swm_state_t *swm)
{
	struct api_timeinfo timeinfo;

	memset(&timeinfo, 0, sizeof(timeinfo));
	if (sysTimeInfo(&timeinfo) != 0) {
		return (swm->frame_count * 16000ULL);
	}
	return (timeinfo.uptime_sec * 1000000ULL +
		timeinfo.uptime_nsec / 1000ULL);
}

/* Keep the interval counters and snapshots current. */
static void
swm_stats_interval(swm_state_t *swm, uint32_t now_ms)
{
	swm_stats_t *st;
	uint32_t elapsed;

	st = &swm->stats;
	if (st->report_ms == 0) {
		st->report_ms = now_ms;
		return;
	}
	elapsed = now_ms - st->report_ms;
	if (elapsed < 1000) {
		return;
	}
	st->report_ms = now_ms;
	st->report_primary_commits = st->primary_commits;
	st->report_primary_frames = st->primary_frames;
	st->report_cursor_commits = swm->cursor_plane_commits;
	st->composite_count = 0;
	st->composite_pixels = 0;
	st->composite_rects = 0;
	st->composite_us = 0;
	st->primary_pixels = 0;
}

static struct swm_frame_delivery
swm_deliver_frames(swm_state_t *swm)
{
	struct swm_frame_delivery result;
	sprot_body_frame_t body;
	swm_surface_t *surface;
	size_t i;
	uint32_t now;
	int has_wants;

	memset(&result, 0, sizeof(result));
	has_wants = 0;
	for (i = 0; i < swm->surface_count; i++) {
		if (swm->surfaces[i]->wants_frame &&
			swm->surfaces[i]->owner != NULL) {
			has_wants = 1;
			break;
		}
	}
	if (!has_wants) {
		return (result);
	}
	now = swm_now_ms(swm);
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!surface->wants_frame || surface->owner == NULL) {
			continue;
		}
		body.time_ms = now;
		body.serial = surface->frame_serial;
		if (swm_protocol_send_event_nb(swm, surface->owner->peer,
			    SPROT_EVT_SURFACE_FRAME, surface->id, body.serial,
			    &body, sizeof(body)) != 0) {
			result.dropped++;
			continue;
		}
		surface->wants_frame = 0;
		result.sent++;
	}
	return (result);
}

/*
 * Rebuild the output after the display mode changed.  The compositor keeps no
 * scanout-sized state of its own: the backbuffer belongs to the device and the
 * surfaces hold client pixels, so a fresh output plus a full damage pass is
 * enough.  The pointer is re-uploaded because its plane framebuffer was
 * created for the old mode.
 */
static int
swm_display_resize(swm_state_t *swm)
{
	swm_output_t *output;
	swm_surface_t *surface;
	size_t i;
	uint32_t width, height, state;
	int32_t work_width, work_height;
	int ret;

	swm_output_destroy(swm->output);
	swm->output = NULL;
	ret = swm_output_create_default(&output);
	if (ret != SRAPI_OK) {
		fprintf(stderr, "swm: cannot recreate output: %d\n", ret);
		return (-1);
	}
	swm->output = output;
	swm->display_w = swm_output_width(output);
	swm->display_h = swm_output_height(output);
	if (swm->display_w == 0 || swm->display_h == 0) {
		fprintf(stderr, "swm: output reports an empty mode\n");
		return (-1);
	}
	if (swm->mouse_x >= (int32_t)swm->display_w) {
		swm->mouse_x = (int32_t)swm->display_w - 1;
	}
	if (swm->mouse_y >= (int32_t)swm->display_h) {
		swm->mouse_y = (int32_t)swm->display_h - 1;
	}
	swm->cursor_hw_ok = swm_output_cursor_available(output);
	swm->cursor_plane_on = 0;
	swm->cursor_key_valid = 0;
	swm->cursor_generation++;
	swm->cursor_prev_valid = 0;
	for (i = 0; i < swm->client_count; i++) {
		swm->clients[i]->welcome_pending = 1;
	}
	swm_window_end_interaction(swm);
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!swm_surface_role_is_window(surface->role)) {
			continue;
		}
		if (surface->window.min_width > swm->display_w * 2u) {
			surface->window.min_width = swm->display_w * 2u;
		}
		if (surface->window.min_height > swm->display_h * 2u) {
			surface->window.min_height = swm->display_h * 2u;
		}
		if (surface->window.max_width > swm->display_w * 2u) {
			surface->window.max_width = swm->display_w * 2u;
		}
		if (surface->window.max_height > swm->display_h * 2u) {
			surface->window.max_height = swm->display_h * 2u;
		}
		state = surface == swm_window_focused(swm)
				? SPROT_SURFACE_STATE_FOCUSED
				: SPROT_SURFACE_STATE_NORMAL;
		width = surface->geometry_width != 0 ? surface->geometry_width
						     : surface->width;
		height = surface->geometry_height != 0
				 ? surface->geometry_height
				 : surface->height;
		if (surface->fullscreen) {
			width = swm->display_w;
			height = swm->display_h;
			state |= SPROT_SURFACE_STATE_FULLSCREEN;
		} else if (surface->maximized) {
			swm_surface_maximize_target(swm, &work_width,
				&work_height);
			width = (uint32_t)work_width;
			height = (uint32_t)work_height;
			state |= SPROT_SURFACE_STATE_MAXIMIZED;
		} else {
			if (width > swm->display_w * 2u) {
				width = swm->display_w * 2u;
			}
			if (height > swm->display_h * 2u) {
				height = swm->display_h * 2u;
			}
		}
		if (width != surface->width || height != surface->height) {
			swm_window_configure(swm, surface, width, height,
				state);
		}
		swm_window_keep_reachable(swm, surface);
	}
	swm_protocol_shell_changed(swm);
	swm_damage_all(swm);
	fprintf(stderr, "swm: display mode changed, %ux%u\n", swm->display_w,
		swm->display_h);
	return (0);
}

static int
swm_run(swm_state_t *swm)
{
	struct kevent event;
	struct srapi_region region;
	swm_rect_t rects[1];
	srapi_image_t *backbuffer;
	uint64_t t0, t1;
	size_t count, i;
	uint32_t now_ms, reap_deadline;
	int changed, ret, reaped, present_pending;

	swm_damage_all(swm);
	changed = 1;
	reap_deadline = 0;
	present_pending = 0;
	while (!swm->should_quit) {
		memset(&event, 0, sizeof(event));
		ret = eventWait(swm->kq, NULL, 0, &event, 1, SWM_WAIT_MS);
		if (ret < 0) {
			if (errno == EINTR) {
				continue;
			}
			return (-1);
		}
		now_ms = swm_now_ms(swm);
		if ((ret > 0 && event.filter == EVFILT_PROC) ||
			(int32_t)(now_ms - reap_deadline) >= 0) {
			reaped = swm_children_reap(swm);
			if (reaped < 0) {
				return (-1);
			}
			changed |= reaped;
			swm_keyboard_refresh(swm);
			reap_deadline = now_ms + 1000;
		}
		if (ret > 0 && event.filter == EVFILT_DRM) {
			if (swm_display_resize(swm) != 0) {
				return (-1);
			}
			present_pending = 0;
			changed = 1;
		}
		if (ret > 0 && (event.fflags & NOTE_IPC_READ) != 0) {
			(void)swm_drain_protocol(swm);
			changed = 1;
		}
		if (ret > 0 &&
			(event.fflags & (NOTE_IPC_PEER | NOTE_IPC_HUP)) != 0) {
			swm_protocol_reap_clients(swm);
			changed = 1;
		}
		if (swm_poll_input(swm) > 0) {
			changed = 1;
		}
		if (present_pending) {
			ret = swm_output_present(swm->output, &region);
			if (ret == SRAPI_ERR_BUSY) {
				continue;
			}
			if (ret != SRAPI_OK) {
				return (-1);
			}
			present_pending = 0;
			swm->cursor_plane_on = 0;
			swm_damage_all(swm);
			changed = 1;
		}
		/*
		 * The pointer lives on its own plane, so the mouse is dealt
		 * with here, before the desktop: a move commits the plane and
		 * leaves the damage list empty, and the composite below then
		 * has nothing to do but notice that.
		 */
		(void)swm_cursor_sync(swm);
		swm_window_sync(swm);
		swm_protocol_shell_flush(swm);
		changed |= swm->damage.count != 0;
		if (!changed) {
			(void)swm_deliver_frames(swm);
			continue;
		}
		backbuffer = swm_output_backbuffer(swm->output);
		if (backbuffer == NULL) {
			return (-1);
		}
		t0 = swm_now_us(swm);
		count = swm_render_composite(swm, backbuffer, SWM_BACKGROUND,
			rects, SWM_PRESENT_RECT_MAX);
		t1 = swm_now_us(swm);
		for (i = 0; i < count; i++) {
			region.x = (uint32_t)rects[i].x;
			region.y = (uint32_t)rects[i].y;
			region.width = (uint32_t)rects[i].w;
			region.height = (uint32_t)rects[i].h;
			ret = swm_output_present(swm->output, &region);
			if (ret == SRAPI_ERR_BUSY) {
				present_pending = 1;
				break;
			}
			if (ret != SRAPI_OK) {
				return (-1);
			}
			swm->stats.primary_commits++;
			swm->stats.primary_pixels +=
				(uint64_t)rects[i].w * (uint64_t)rects[i].h;
		}
		if (present_pending) {
			continue;
		}
		if (count > 0) {
			swm->stats.primary_frames++;
			swm->stats.composite_count++;
			swm->stats.composite_us += t1 - t0;
			swm->frame_count++;
			if (swm->stats.primary_frames == 1) {
				/*
				 * Until the first frame is on screen the primary
				 * plane has no framebuffer at all, so the cursor
				 * commit that happened above this loop had
				 * nothing to blend the pointer into.  Committing
				 * the plane once more now that there is a frame
				 * puts the pointer on screen without waiting for
				 * the mouse to move.
				 */
				swm->cursor_plane_on = 0;
			}
		}
		/* A frame request can arrive after its commit was presented. */
		(void)swm_deliver_frames(swm);
		now_ms = swm_now_ms(swm);
		swm_stats_interval(swm, now_ms);
		changed = 0;
	}
	return (0);
}

int
main(void)
{
	swm_state_t swm;
	int de_pid, ret, run_ret;

	memset(&swm, 0, sizeof(swm));
	swm.ipc = -1;
	swm.kq = -1;
	swm.de_handle = -1;
	swm.next_cascade_x = 64;
	swm.next_cascade_y = 64;
	ret = swm_output_create_default(&swm.output);
	if (ret != SRAPI_OK) {
		fprintf(stderr, "swm: cannot initialize SRAPI (%d)\n", ret);
		return (1);
	}
	swm.display_w = swm_output_width(swm.output);
	swm.display_h = swm_output_height(swm.output);
	swm.mouse_x = (int32_t)swm.display_w / 2;
	swm.mouse_y = (int32_t)swm.display_h / 2;
	/*
	 * The pointer goes on the display's cursor plane when there is one; the
	 * software pointer is the fallback, not the plan.
	 */
	swm.cursor_hw_ok = swm_output_cursor_available(swm.output);
	if (!swm.cursor_hw_ok) {
		fprintf(stderr, "swm: no cursor plane, the pointer will be "
				"composited\n");
	}
	ret = swm_protocol_setup_service(&swm);
	if (ret != 0) {
		fprintf(stderr, "swm: cannot create Sprot service\n");
		swm_output_destroy(swm.output);
		return (1);
	}
	fprintf(stderr, "swm: ready on %ux%u\n", swm.display_w, swm.display_h);
	de_pid = swm_start_de();
	if (de_pid < 0) {
		fprintf(stderr, "swm: cannot start %s: %s\n", SWM_DE_PATH,
			strerror(errno));
		(void)eventClose(swm.kq);
		(void)entityClose(swm.ipc);
		swm_output_destroy(swm.output);
		return (1);
	}
	if (swm_de_watch(&swm, de_pid) != 0) {
		fprintf(stderr, "swm: cannot watch %s: %s\n", SWM_DE_PATH,
			strerror(errno));
		(void)procKill((uint32_t)de_pid, 9);
		(void)eventClose(swm.kq);
		(void)entityClose(swm.ipc);
		swm_output_destroy(swm.output);
		return (1);
	}
	run_ret = swm_keyboard_init(&swm);
	if (run_ret == 0) {
		swm_autostart(&swm);
		run_ret = swm_run(&swm);
	} else {
		fprintf(stderr, "swm: cannot initialize keyboard: %s\n",
			strerror(errno));
	}
	if (swm.de_handle >= 0 && swm.de_pid > 0) {
		int de_code;

		de_code = 0;
		if (procExitCode(swm.de_handle, &de_code) == 0) {
			(void)procKill((uint32_t)swm.de_pid, 9);
		}
	}
	swm_de_unwatch(&swm);
	swm_keyboard_close(&swm);
	free(swm.cursor_staging);
	swm_protocol_drop_all_clients(&swm);
	swm_surface_drop_all(&swm);
	if (swm.kq >= 0) {
		(void)eventClose(swm.kq);
	}
	if (swm.ipc >= 0) {
		(void)entityClose(swm.ipc);
	}
	swm_output_destroy(swm.output);
	return (run_ret == 0 ? 0 : 1);
}

static int
swm_children_reap(swm_state_t *swm)
{
	int pid, status, changed;

	changed = 0;
	while ((pid = procTryWait(&status)) > 0) {
		if (pid == swm->de_pid) {
			fprintf(stderr, "swm: %s exited with %d\n", SWM_DE_PATH,
				status);
			if (swm_de_restart(swm) != 0) {
				return (-1);
			}
			swm_damage_all(swm);
			changed = 1;
		} else {
			fprintf(stderr,
				"swm: autostart pid %d exited with %d\n", pid,
				status);
		}
	}
	return (changed);
}
