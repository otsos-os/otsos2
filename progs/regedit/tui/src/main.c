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

/* !DEFINES!

$define %type api_con_mode as saved console byte processing settings
$define %type api_key_event as a key decoded from the console stream
$define %type rt_state as regedit tui global state

$define %func rt_start_path as function with args rt_state_t *st, const char
	*text
$define %func rt_run as procedure with args rt_state_t *st
$define %func rt_store_select_screen as function with args rt_state_t *st
$define %func rt_main as function with args const char *path

*/

/* !SPACE!

$space %internal rt_start_path
$space %internal rt_run
$space %internal rt_store_select_screen
$space %export rt_main

*/

#include <errno.h>
#include <native.h>
#include <regedit/frontend.h>
#include <regedit/regedit.h>
#include <string.h>
#include "tui.h"

#define RT_STORE_COLOR_HEADER	36
#define RT_STORE_COLOR_SELECT	92

static rt_state_t	rt_state;

static int
rt_start_path(rt_state_t *st, const char *text)
{
	re_path_reset(&st->path);
	if (!text) {
		return (0);
	}
	errno = 0;
	if (re_path_parse(&st->path, text) != 0) {
		re_path_reset(&st->path);
		rt_status_fmt(st, "%s: %s", text, re_error(errno));
		return (-1);
	}
	return (0);
}

static void
rt_run(rt_state_t *st)
{
	struct api_key_event	ev;

	rt_screen_clear();
	rt_reload(st);
	if (st->path.hive[0] != '\0' && !st->loaded) {
		rt_status_fmt(st, "%s: %s", st->path.hive,
			re_error(errno != 0 ? errno : ENOENT));
		re_path_reset(&st->path);
		rt_reload(st);
	}
	if (st->status[0] == '\0') {
		rt_status(st, "F1 help, Enter open, Tab pane, Ctrl+Q quit");
	}
	while (!st->quit) {
		rt_draw(st);
		if (rt_key_read(&ev) <= 0) {
			st->quit = 1;
			break;
		}
		rt_dispatch(st, &ev);
	}
	rt_screen_reset();
	rt_screen_clear();
}

static int
rt_store_select_screen(rt_state_t *st)
{
	struct api_key_event	ev;
	const char		*items[2];
	int			sel;
	int			row;

	if (re_store_decided()) {
		return (0);
	}
	items[0] = "System    /conf/registry.hpk";
	items[1] = "Userspace /usr/conf/registry.hpk";
	sel = 0;
	row = 0;
	rt_screen_clear();
	for (;;) {
		rt_screen_home();
		rt_screen_color(RT_STORE_COLOR_HEADER);
		rt_screen_put(" regedit - select registry store\r\n");
		rt_screen_reset();
		rt_screen_put("\r\n");
		for (row = 0; row < 2; row++) {
			if (row == sel) {
				rt_screen_color(RT_STORE_COLOR_SELECT);
				rt_screen_put(" > ");
			} else {
				rt_screen_put("   ");
			}
			rt_screen_put(items[row]);
			rt_screen_put("\r\n");
			rt_screen_reset();
		}
		rt_screen_put("\r\nUp/Down choose, Enter confirm, Q quit\r\n");
		if (rt_key_read(&ev) <= 0) {
			st->quit = 1;
			break;
		}
		if (ev.key == RT_KEY_UP) {
			if (sel > 0) {
				sel--;
			}
			continue;
		}
		if (ev.key == RT_KEY_DOWN) {
			if (sel < 1) {
				sel++;
			}
			continue;
		}
		if (ev.key == RT_KEY_ENTER || ev.key == RT_KEY_KP_ENTER) {
			break;
		}
		if (ev.ch == 'q' || ev.ch == 'Q') {
			st->quit = 1;
			break;
		}
	}
	if (st->quit) {
		rt_screen_reset();
		rt_screen_clear();
		return (-1);
	}
	re_store_select(sel == 0 ? 0 : 1);
	rt_screen_reset();
	rt_screen_clear();
	return (0);
}

int
rt_main(const char *path)
{
	struct api_con_mode saved;
	int input;

	input = ioGetStandard(IO_STANDARD_INPUT);
	if (conEnterRaw(input, &saved) < 0) {
		return (RG_UNAVAILABLE);
	}
	memset(&rt_state, 0, sizeof(rt_state));
	rt_state.rows = RT_ROWS_MIN;
	rt_state.cols = RT_COLS_MIN;
	(void)conFlush(input, CON_FLUSH_INPUT);
	if (rt_store_select_screen(&rt_state) != 0) {
		(void)conRestoreMode(input, &saved);
		return (RG_OK);
	}
	(void)rt_start_path(&rt_state, path);
	rt_run(&rt_state);
	(void)conRestoreMode(input, &saved);
	return (RG_OK);
}
