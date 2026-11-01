/* !DEFINES!
$define %type fm_launcher as standalone window hosting one LibFM view
$define %func launcher_present as function with args surface, region
$define %func launcher_open as function with args launcher, path
$define %func launcher_resize as function with args launcher, width, height
$define %func launcher_close as procedure with args launcher
$define %func main as start with args int, char **, char **
*/
/* !SPACE!
$space %internal fm_launcher, launcher_present, launcher_open
$space %internal launcher_resize, launcher_close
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

#include <fm.h>
#include <srapi.h>
#include <native.h>
#include <sprot/client.h>
#include <sprot/sprot.h>
#include <stdio.h>
#include <string.h>

struct fm_launcher {
	sprot_connection_t *connection;
	sprot_surface_t *surface;
	fm_view_t *view;
	uint32_t width, height;
};

static int
launcher_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t *surface;

	surface = userdata;
	if (region == NULL) {
		return (0);
	}
	if (sprot_damage(surface, region->x, region->y, region->width,
		region->height) != 0) {
		return (-1);
	}
	return (sprot_commit(surface));
}

static int
launcher_open(struct fm_launcher *launcher, const char *path)
{
	fm_view_options_t options;
	sprot_window_options_t window_options;
	sprot_event_t event;
	uint32_t width, height, display;
	int i, ret;

	launcher->connection = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (launcher->connection == NULL) {
		return (-1);
	}
	width = 900;
	height = 560;
	display = sprot_display_width(launcher->connection);
	if (display > 40 && width > display - 40) {
		width = display - 40;
	}
	display = sprot_display_height(launcher->connection);
	if (display > 100 && height > display - 100) {
		height = display - 100;
	}
	launcher->surface =
	    sprot_create_surface(launcher->connection, width, height);
	if (launcher->surface == NULL) {
		return (-1);
	}
	for (i = 0; i < 100 && sprot_surface_id(launcher->surface) == 0; i++) {
		ret = sprot_poll_event(launcher->connection, &event, 20);
		if (ret < 0 ||
		    (ret > 0 && event.kind == SPROT_EVENT_DISCONNECT)) {
			return (-1);
		}
	}
	if (sprot_surface_id(launcher->surface) == 0 ||
	    sprot_set_role(launcher->surface, SPROT_SURFACE_ROLE_TOPLEVEL, 0,
		56, 36) != 0 ||
	    sprot_set_title(launcher->surface, "Files") != 0) {
		return (-1);
	}
	sprot_window_options_init(&window_options);
	window_options.min_width = 320;
	window_options.min_height = 240;
	if (sprot_set_window_options(launcher->surface, &window_options) != 0) {
		return (-1);
	}
	fmViewOptionsInit(&options, FM_VIEW_BROWSE);
	options.initial_path = path;
	if (fmViewCreateForTarget(sprot_surface_pixels(launcher->surface),
		width, height, sprot_surface_stride(launcher->surface),
		launcher_present, launcher->surface, &options,
		&launcher->view) != 0) {
		return (-1);
	}
	launcher->width = width;
	launcher->height = height;
	return (sprot_set_visible(launcher->surface, 1));
}

static int
launcher_resize(struct fm_launcher *launcher, uint32_t width, uint32_t height)
{
	void *pixels;

	if (width == 0 || height == 0) {
		return (0);
	}
	pixels = sprot_surface_pixels(launcher->surface);
	if (sprot_resize_surface(launcher->surface, width, height) != 0) {
		return (-1);
	}
	if (width == launcher->width && height == launcher->height &&
	    pixels == sprot_surface_pixels(launcher->surface)) {
		return (0);
	}
	if (fmViewResizeTarget(launcher->view,
		sprot_surface_pixels(launcher->surface), width, height,
		sprot_surface_stride(launcher->surface)) != 0) {
		return (-1);
	}
	launcher->width = width;
	launcher->height = height;
	return (0);
}

static void
launcher_close(struct fm_launcher *launcher)
{
	fmViewDestroy(launcher->view);
	if (launcher->surface != NULL) {
		sprot_destroy_surface(launcher->surface);
	}
	if (launcher->connection != NULL) {
		sprot_disconnect(launcher->connection);
	}
}

int
main(int argc, char **argv, char **envp)
{
	struct fm_launcher launcher;
	sprot_event_t event;
	int ret, result;

	(void)envp;
	personality(0);
	memset(&launcher, 0, sizeof(launcher));
	if (launcher_open(&launcher, argc > 1 ? argv[1] : "/") != 0) {
		fprintf(stderr, "fm: cannot open file-manager window\n");
		launcher_close(&launcher);
		return (1);
	}
	result = 0;
	for (;;) {
		ret = sprot_poll_event(launcher.connection, &event,
		    fmViewNeedsPaint(launcher.view) ? 0 : 20);
		if (ret < 0) {
			result = 1;
			break;
		}
		if (ret > 0) {
			if (event.kind == SPROT_EVENT_SURFACE_CLOSE ||
			    event.kind == SPROT_EVENT_DISCONNECT) {
				break;
			}
			if (event.kind == SPROT_EVENT_SURFACE_CONFIGURE) {
				if (launcher_resize(&launcher,
					event.u.configure.width,
					event.u.configure.height) != 0) {
					result = 1;
					break;
				}
			} else {
				(void)fmViewEvent(launcher.view, &event);
			}
		}
		(void)fmViewPoll(launcher.view, NULL, 0);
		if (fmViewNeedsPaint(launcher.view) &&
		    fmViewDraw(launcher.view) != 0) {
			result = 1;
			break;
		}
	}
	launcher_close(&launcher);
	return (result);
}
