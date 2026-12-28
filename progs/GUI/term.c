/* !DEFINES!

$define %type term_cell as terminal cell structure
$define %type terminal_app as font metrics, terminal grid and Con handles
$const TERM_INITIAL_WIDTH as the initial content width in pixels
$const TERM_INITIAL_HEIGHT as the initial content height in pixels

$define %func term_present as function with args void *userdata, const struct
	srapi_region *region
$define %func term_wait_surface as function with args sprot_connection_t
	*connection, sprot_surface_t *surface
$define %func term_init_colors as procedure with args struct terminal_app *app
$define %func term_dimensions as procedure with args width, height, metrics,
	cols, rows
$define %func term_sync_geometry as function with args struct terminal_app *app
$define %func term_open_window as function with args struct terminal_app *app
$define %func term_grid_create as function with args uint32_t cols, uint32_t
	rows, size_t *mapped_size
$define %func term_row as function with args struct terminal_app *app, uint32_t
	row
$define %func term_clear_line as procedure with args struct terminal_app *app,
	int row, int start_col, int end_col
$define %func term_clear_screen as procedure with args struct terminal_app *app,
	int mode
$define %func term_scroll_up as procedure with args struct terminal_app *app
$define %func term_scroll_down as procedure with args struct terminal_app *app
$define %func term_put_char as procedure with args struct terminal_app *app,
	uint32_t ch
$define %func term_handle_csi as procedure with args struct terminal_app *app,
	char final_char
$define %func term_process_byte as procedure with args struct terminal_app *app,
	unsigned char b
$define %func term_process_output as procedure with args struct terminal_app
	*app, const char *buf, size_t len
$define %func term_translate_key as function with args uint32_t key, uint32_t
	mods, char *out, size_t max_len
$define %func term_draw_cell as procedure with args struct terminal_app *app,
	uint32_t r, uint32_t c
$define %func term_draw_cursor as procedure with args struct terminal_app *app
$define %func term_render as procedure with args struct terminal_app *app
$define %func term_resize as function with args struct terminal_app *app,
	uint32_t width, uint32_t height, const libg_text_metrics_t *metrics
$define %func term_io_interest as function with args struct terminal_app *app,
	int16_t filter, uint16_t flags
$define %func term_write_arm as function with args struct terminal_app *app
$define %func term_io_events as function with args struct terminal_app *app
$define %func term_queue_input as function with args struct terminal_app *app,
	const void *data, size_t length
$define %func term_flush_input as function with args struct terminal_app *app
$define %func term_child_environment as function with args char **environment
$define %func term_handle_event as function with args struct terminal_app *app,
	const sprot_event_t *event
$define %func term_cleanup as procedure with args struct terminal_app *app
$define %func main as start with args int argc, char **arguments, char
	**environment

*/

/* !SPACE!

$space %internal term_present
$space %internal term_wait_surface
$space %internal term_init_colors
$space %internal term_dimensions, term_sync_geometry, term_open_window
$space %internal term_grid_create
$space %internal term_row
$space %internal term_clear_line
$space %internal term_clear_screen
$space %internal term_scroll_up
$space %internal term_scroll_down
$space %internal term_put_char
$space %internal term_handle_csi
$space %internal term_process_byte
$space %internal term_process_output
$space %internal term_translate_key
$space %internal term_draw_cell
$space %internal term_draw_cursor
$space %internal term_render
$space %internal term_resize
$space %internal term_io_interest
$space %internal term_write_arm
$space %internal term_io_events
$space %internal term_queue_input
$space %internal term_flush_input
$space %internal term_child_environment
$space %internal term_handle_event
$space %internal term_cleanup
$space %export main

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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <libg.h>
#include <native.h>
#include <sprot/client.h>
#include <sprot/sprot.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TERM_INITIAL_WIDTH	640
#define TERM_INITIAL_HEIGHT	384
#define TERM_MAX_COLS		320
#define TERM_MAX_ROWS		160
#define TERM_PAD_X		4
#define TERM_PAD_Y		4
#define TERM_MAX_PARAMS		16
#define TERM_BLINK_INTERVAL	500
#define TERM_READ_BUF_SIZE	1024
#define TERM_OUTPUT_BATCH 8

#define TERM_FLAG_BOLD		0x01
#define TERM_FLAG_INVERSE	0x02
#define TERM_FLAG_UNDERLINE	0x04
#define TERM_FLAG_FAINT		0x08

#define ESC_STATE_NONE		0
#define ESC_STATE_ESC		1
#define ESC_STATE_CSI		2
#define ESC_STATE_OSC		3

#define KEY_A			0x0004
#define KEY_Z			0x001d
#define KEY_1			0x001e
#define KEY_2			0x001f
#define KEY_3			0x0020
#define KEY_4			0x0021
#define KEY_5			0x0022
#define KEY_6			0x0023
#define KEY_7			0x0024
#define KEY_8			0x0025
#define KEY_9			0x0026
#define KEY_0			0x0027
#define KEY_ENTER		0x0028
#define KEY_ESC			0x0029
#define KEY_BACKSPACE		0x002a
#define KEY_TAB			0x002b
#define KEY_SPACE		0x002c
#define KEY_MINUS		0x002d
#define KEY_EQUAL		0x002e
#define KEY_LEFTBRACE		0x002f
#define KEY_RIGHTBRACE		0x0030
#define KEY_BACKSLASH		0x0031
#define KEY_SEMICOLON		0x0033
#define KEY_APOSTROPHE		0x0034
#define KEY_GRAVE		0x0035
#define KEY_COMMA		0x0036
#define KEY_DOT			0x0037
#define KEY_SLASH		0x0038
#define KEY_CAPSLOCK		0x0039
#define KEY_F1			0x003a
#define KEY_F2			0x003b
#define KEY_F3			0x003c
#define KEY_F4			0x003d
#define KEY_F5			0x003e
#define KEY_F6			0x003f
#define KEY_F7			0x0040
#define KEY_F8			0x0041
#define KEY_F9			0x0042
#define KEY_F10			0x0043
#define KEY_F11			0x0044
#define KEY_F12			0x0045
#define KEY_INSERT		0x0049
#define KEY_HOME		0x004a
#define KEY_PAGEUP		0x004b
#define KEY_DELETE		0x004c
#define KEY_END			0x004d
#define KEY_PAGEDOWN		0x004e
#define KEY_RIGHT		0x004f
#define KEY_LEFT		0x0050
#define KEY_DOWN		0x0051
#define KEY_UP			0x0052
#define KEY_KP_SLASH		0x0054
#define KEY_KP_ASTERISK		0x0055
#define KEY_KP_MINUS		0x0056
#define KEY_KP_PLUS		0x0057
#define KEY_KP_ENTER		0x0058
#define KEY_KP_1		0x0059
#define KEY_KP_2		0x005a
#define KEY_KP_3		0x005b
#define KEY_KP_4		0x005c
#define KEY_KP_5		0x005d
#define KEY_KP_6		0x005e
#define KEY_KP_7		0x005f
#define KEY_KP_8		0x0060
#define KEY_KP_9		0x0061
#define KEY_KP_0		0x0062
#define KEY_KP_DOT		0x0063

#define MOD_LSHIFT		0x00000001
#define MOD_RSHIFT		0x00000002
#define MOD_LCTRL		0x00000004
#define MOD_RCTRL		0x00000008
#define MOD_LALT		0x00000010
#define MOD_RALT		0x00000020
#define MOD_CAPS		0x00000100
#define MOD_SHIFT		(MOD_LSHIFT | MOD_RSHIFT)
#define MOD_CTRL		(MOD_LCTRL | MOD_RCTRL)
#define MOD_ALT			(MOD_LALT | MOD_RALT)

struct term_cell {
	uint32_t	fg;
	uint32_t	bg;
	uint32_t	ch;
	uint8_t		flags;
};

struct terminal_app {
	libg_text_metrics_t font_metrics;
	uint64_t font_revision;
	struct api_con_create console;
	uint8_t *pending_input;
	size_t input_head, input_length, input_capacity;
	sprot_connection_t	*conn;
	sprot_surface_t		*surface;
	libg_context_t		*ui;
	struct term_cell	*cells;
	size_t			cells_size;
	uint32_t		width;
	uint32_t		height;
	uint32_t		cols;
	uint32_t		rows;
	uint32_t		pending_width, pending_height;
	int			size_dirty;
	int host_handle;
	int io_queue, write_armed, write_ready, read_ready;
	int child_handle;
	int			child_pid;
	int			running;
	int			dirty;
	int			focused;
	int			fullscreen;
	int			cursor_x;
	int			cursor_y;
	int			saved_x;
	int			saved_y;
	int			cursor_visible;
	int			cursor_blink_state;
	uint64_t		last_blink_time;
	int			cursor_only;
	int			prev_cursor_x;
	int			prev_cursor_y;
	int			prev_cursor_drawn;
	uint32_t		cur_fg;
	uint32_t		cur_bg;
	uint8_t			cur_flags;
	uint32_t		default_fg;
	uint32_t		default_bg;
	uint32_t		palette[16];
	uint32_t		utf8_value;
	uint32_t		utf8_min;
	uint8_t			utf8_left;
	int			esc_state;
	int			esc_params[TERM_MAX_PARAMS];
	int			esc_param_count;
	int			esc_private;
};

static int
term_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t	*surface;
	uint32_t	width, height;

	surface = (sprot_surface_t *)userdata;
	if (surface == NULL) {
		return (-1);
	}
	width = sprot_surface_width(surface);
	height = sprot_surface_height(surface);
	if (region != NULL) {
		if (sprot_damage(surface, region->x, region->y, region->width,
			    region->height) != 0) {
			return (-1);
		}
	} else if (sprot_damage(surface, 0, 0, width, height) != 0) {
		return (-1);
	}
	return (sprot_commit(surface));
}

static int
term_wait_surface(sprot_connection_t *connection, sprot_surface_t *surface)
{
	sprot_event_t	event;
	int		i, ret;

	for (i = 0; i < 100; i++) {
		if (sprot_surface_id(surface) != 0) {
			return (0);
		}
		ret = sprot_poll_event(connection, &event, 20);
		if (ret < 0) {
			return (-1);
		}
		if (ret == 0) {
			continue;
		}
		if (event.kind == SPROT_EVENT_SURFACE_CREATED &&
			sprot_surface_id(surface) != 0) {
			return (0);
		}
		if (event.kind == SPROT_EVENT_DISCONNECT) {
			return (-1);
		}
	}
	return (sprot_surface_id(surface) != 0 ? 0 : -1);
}

static void
term_init_colors(struct terminal_app *app)
{
	app->palette[0] = 0xff1e1e2eU;
	app->palette[1] = 0xfff38ba8U;
	app->palette[2] = 0xffa6e3a1U;
	app->palette[3] = 0xfff9e2afU;
	app->palette[4] = 0xff89b4faU;
	app->palette[5] = 0xffcba6f7U;
	app->palette[6] = 0xff89dcebU;
	app->palette[7] = 0xffcdd6f4U;
	app->palette[8] = 0xff585b70U;
	app->palette[9] = 0xffeba0acU;
	app->palette[10] = 0xff94e2d5U;
	app->palette[11] = 0xfff9e2afU;
	app->palette[12] = 0xff74c7ecU;
	app->palette[13] = 0xfff5c2e7U;
	app->palette[14] = 0xff94e2d5U;
	app->palette[15] = 0xffffffffU;

	app->default_fg = app->palette[7];
	app->default_bg = 0xff11111bU;
	app->cur_fg = app->default_fg;
	app->cur_bg = app->default_bg;
	app->cur_flags = 0;
}

static void
term_dimensions(uint32_t width, uint32_t height,
    const libg_text_metrics_t *metrics, uint32_t *cols, uint32_t *rows)
{
	*cols = width > 2 * TERM_PAD_X ?
	    (width - 2 * TERM_PAD_X) / (uint32_t)metrics->cell_w : 1;
	*rows = height > 2 * TERM_PAD_Y ?
	    (height - 2 * TERM_PAD_Y) / (uint32_t)metrics->line_height : 1;
	if (*cols == 0) {
		*cols = 1;
	} else if (*cols > TERM_MAX_COLS) {
		*cols = TERM_MAX_COLS;
	}
	if (*rows == 0) {
		*rows = 1;
	} else if (*rows > TERM_MAX_ROWS) {
		*rows = TERM_MAX_ROWS;
	}
}

static struct term_cell *
term_grid_create(uint32_t cols, uint32_t rows, size_t *mapped_size)
{
	struct mem_map_args args;
	size_t size;

	if (cols == 0 || rows == 0 || cols > TERM_MAX_COLS ||
		rows > TERM_MAX_ROWS) {
		return (NULL);
	}
	size = (size_t)cols * rows * sizeof(struct term_cell);
	size = (size + 4095) & ~(size_t)4095;
	memset(&args, 0, sizeof(args));
	args.length = size;
	args.prot = API_MAP_READ | API_MAP_WRITE;
	args.flags = API_MAP_PRIVATE | API_MAP_ANON;
	args.fd = -1;
	*mapped_size = size;
	return (memMap(&args));
}

static struct term_cell *
term_row(struct terminal_app *app, uint32_t row)
{
	return (app->cells + (size_t)row * app->cols);
}

static void
term_clear_line(struct terminal_app *app, int row, int start_col, int end_col)
{
	struct term_cell *line;
	int	c;

	if (row < 0 || row >= (int)app->rows) {
		return;
	}
	if (start_col < 0) {
		start_col = 0;
	}
	if (end_col > (int)app->cols) {
		end_col = (int)app->cols;
	}
	line = term_row(app, (uint32_t)row);
	for (c = start_col; c < end_col; c++) {
		line[c].ch = ' ';
		line[c].fg = app->cur_fg;
		line[c].bg = app->cur_bg;
		line[c].flags = 0;
	}
}

static void
term_clear_screen(struct terminal_app *app, int mode)
{
	int	r;

	if (mode == 0) {
		term_clear_line(app, app->cursor_y, app->cursor_x, app->cols);
		for (r = app->cursor_y + 1; r < (int)app->rows; r++) {
			term_clear_line(app, r, 0, app->cols);
		}
	} else if (mode == 1) {
		for (r = 0; r < app->cursor_y; r++) {
			term_clear_line(app, r, 0, app->cols);
		}
		term_clear_line(app, app->cursor_y, 0, app->cursor_x + 1);
	} else {
		for (r = 0; r < (int)app->rows; r++) {
			term_clear_line(app, r, 0, app->cols);
		}
		if (mode == 2 || mode == 3) {
			app->cursor_x = 0;
			app->cursor_y = 0;
		}
	}
}

static void
term_scroll_up(struct terminal_app *app)
{
	int	r;

	for (r = 0; r < (int)app->rows - 1; r++) {
		memcpy(term_row(app, r), term_row(app, r + 1),
			sizeof(struct term_cell) * app->cols);
	}
	term_clear_line(app, (int)app->rows - 1, 0, (int)app->cols);
}

static void
term_scroll_down(struct terminal_app *app)
{
	int	r;

	for (r = (int)app->rows - 1; r > 0; r--) {
		memcpy(term_row(app, r), term_row(app, r - 1),
			sizeof(struct term_cell) * app->cols);
	}
	term_clear_line(app, 0, 0, (int)app->cols);
}

static void
term_put_char(struct terminal_app *app, uint32_t ch)
{
	struct term_cell *cell;

	if (ch == '\r') {
		app->cursor_x = 0;
		return;
	}
	if (ch == '\n') {
		app->cursor_x = 0;
		app->cursor_y++;
		if (app->cursor_y >= (int)app->rows) {
			term_scroll_up(app);
			app->cursor_y = (int)app->rows - 1;
		}
		return;
	}
	if (ch == '\b') {
		if (app->cursor_x > 0) {
			app->cursor_x--;
		}
		return;
	}
	if (ch == '\t') {
		app->cursor_x = (app->cursor_x + 8) & ~7;
		if (app->cursor_x >= (int)app->cols) {
			app->cursor_x = (int)app->cols - 1;
		}
		return;
	}
	if (ch < 0x20 || (ch >= 0x7f && ch <= 0x9f)) {
		return;
	}

	if (app->cursor_x >= (int)app->cols) {
		app->cursor_x = 0;
		app->cursor_y++;
		if (app->cursor_y >= (int)app->rows) {
			term_scroll_up(app);
			app->cursor_y = (int)app->rows - 1;
		}
	}

	if (app->cursor_y >= 0 && app->cursor_y < (int)app->rows &&
		app->cursor_x >= 0 && app->cursor_x < (int)app->cols) {
		cell = &term_row(app, app->cursor_y)[app->cursor_x];
		cell->ch = ch;
		cell->fg = app->cur_fg;
		cell->bg = app->cur_bg;
		cell->flags = app->cur_flags;
		app->cursor_x++;
	}
}

static void
term_handle_csi(struct terminal_app *app, char final_char)
{
	struct term_cell *line;
	uint32_t rgb;
	int	p1, p2, i, p, j, value;

	p1 = app->esc_param_count > 0 ? app->esc_params[0] : 0;
	p2 = app->esc_param_count > 1 ? app->esc_params[1] : 0;

	switch (final_char) {
	case 'm':
		if (app->esc_param_count == 0) {
			app->cur_fg = app->default_fg;
			app->cur_bg = app->default_bg;
			app->cur_flags = 0;
			break;
		}
		for (i = 0; i < app->esc_param_count; i++) {
			p = app->esc_params[i];
			if (p == 0) {
				app->cur_fg = app->default_fg;
				app->cur_bg = app->default_bg;
				app->cur_flags = 0;
			} else if (p == 1) {
				app->cur_flags |= TERM_FLAG_BOLD;
			} else if (p == 2) {
				app->cur_flags |= TERM_FLAG_FAINT;
			} else if (p == 4) {
				app->cur_flags |= TERM_FLAG_UNDERLINE;
			} else if (p == 7) {
				app->cur_flags |= TERM_FLAG_INVERSE;
			} else if (p == 22) {
				app->cur_flags &= ~(TERM_FLAG_BOLD |
				    TERM_FLAG_FAINT);
			} else if (p == 24) {
				app->cur_flags &= ~TERM_FLAG_UNDERLINE;
			} else if (p == 27) {
				app->cur_flags &= ~TERM_FLAG_INVERSE;
			} else if (p >= 30 && p <= 37) {
				app->cur_fg =
					app->palette[p - 30 +
						     ((app->cur_flags &
							      TERM_FLAG_BOLD)
								     ? 8
								     : 0)];
			} else if ((p == 38 || p == 48) &&
			    i + 4 < app->esc_param_count &&
			    app->esc_params[i + 1] == 2) {
				i++;
				rgb = 0xff;
				for (j = 0; j < 3; j++) {
					value = app->esc_params[++i];
					rgb = (rgb << 8) |
					    (value > 255 ? 255 : value);
				}
				if (p == 38) {
					app->cur_fg = rgb;
				} else {
					app->cur_bg = rgb;
				}
			} else if (p == 39) {
				app->cur_fg = app->default_fg;
			} else if (p >= 40 && p <= 47) {
				app->cur_bg = app->palette[p - 40];
			} else if (p == 49) {
				app->cur_bg = app->default_bg;
			} else if (p >= 90 && p <= 97) {
				app->cur_fg = app->palette[p - 90 + 8];
			} else if (p >= 100 && p <= 107) {
				app->cur_bg = app->palette[p - 100 + 8];
			}
		}
		break;
	case 'H':
	case 'f':
		app->cursor_y = p1 > 0 ? p1 - 1 : 0;
		app->cursor_x = p2 > 0 ? p2 - 1 : 0;
		if (app->cursor_y >= (int)app->rows) {
			app->cursor_y = (int)app->rows - 1;
		}
		if (app->cursor_x >= (int)app->cols) {
			app->cursor_x = (int)app->cols - 1;
		}
		break;
	case 'A':
		app->cursor_y -= (p1 > 0 ? p1 : 1);
		if (app->cursor_y < 0) {
			app->cursor_y = 0;
		}
		break;
	case 'B':
		p = p1 > 0 ? p1 : 1;
		if (p >= (int)app->rows - app->cursor_y) {
			app->cursor_y = (int)app->rows - 1;
		} else {
			app->cursor_y += p;
		}
		break;
	case 'C':
		p = p1 > 0 ? p1 : 1;
		if (p >= (int)app->cols - app->cursor_x) {
			app->cursor_x = (int)app->cols - 1;
		} else {
			app->cursor_x += p;
		}
		break;
	case 'D':
		app->cursor_x -= (p1 > 0 ? p1 : 1);
		if (app->cursor_x < 0) {
			app->cursor_x = 0;
		}
		break;
	case 'G':
		app->cursor_x = p1 > 0 ? p1 - 1 : 0;
		if (app->cursor_x >= (int)app->cols) {
			app->cursor_x = (int)app->cols - 1;
		}
		break;
	case 'd':
		app->cursor_y = p1 > 0 ? p1 - 1 : 0;
		if (app->cursor_y >= (int)app->rows) {
			app->cursor_y = (int)app->rows - 1;
		}
		break;
	case 'J':
		term_clear_screen(app, p1);
		break;
	case 'K':
		if (p1 == 0) {
			term_clear_line(app, app->cursor_y, app->cursor_x,
				app->cols);
		} else if (p1 == 1) {
			term_clear_line(app, app->cursor_y, 0,
				app->cursor_x + 1);
		} else {
			term_clear_line(app, app->cursor_y, 0, app->cols);
		}
		break;
	case 'L':
		p = p1 > 0 ? p1 : 1;
		if (p > (int)app->rows) {
			p = (int)app->rows;
		}
		while (p-- > 0) {
			term_scroll_down(app);
		}
		break;
	case 'M':
		p = p1 > 0 ? p1 : 1;
		if (p > (int)app->rows) {
			p = (int)app->rows;
		}
		while (p-- > 0) {
			term_scroll_up(app);
		}
		break;
	case 'P':
		if (app->cursor_y < 0 || app->cursor_y >= (int)app->rows ||
			app->cursor_x < 0 || app->cursor_x >= (int)app->cols) {
			break;
		}
		p = p1 > 0 ? p1 : 1;
		if (p > (int)app->cols - app->cursor_x) {
			p = (int)app->cols - app->cursor_x;
		}
		line = term_row(app, app->cursor_y);
		memmove(&line[app->cursor_x], &line[app->cursor_x + p],
			sizeof(struct term_cell) *
				(app->cols - app->cursor_x - p));
		term_clear_line(app, app->cursor_y, app->cols - p, app->cols);
		break;
	case 's':
		app->saved_x = app->cursor_x;
		app->saved_y = app->cursor_y;
		break;
	case 'u':
		app->cursor_x = app->saved_x;
		app->cursor_y = app->saved_y;
		break;
	case 'h':
		if (app->esc_private && p1 == 25) {
			app->cursor_visible = 1;
		}
		break;
	case 'l':
		if (app->esc_private && p1 == 25) {
			app->cursor_visible = 0;
		}
		break;
	default:
		break;
	}
}

static void
term_process_byte(struct terminal_app *app, unsigned char b)
{
	int *param;
	int digit;

	if (app->esc_state == ESC_STATE_NONE) {
		if (app->utf8_left != 0) {
			if ((b & 0xc0) == 0x80) {
				app->utf8_value =
					(app->utf8_value << 6) | (b & 0x3f);
				if (--app->utf8_left == 0) {
					if (app->utf8_value < app->utf8_min ||
						app->utf8_value > 0x10ffff ||
						(app->utf8_value >= 0xd800 &&
							app->utf8_value <=
								0xdfff)) {
						app->utf8_value = 0xfffd;
					}
					term_put_char(app, app->utf8_value);
				}
				return;
			}
			app->utf8_left = 0;
			term_put_char(app, 0xfffd);
		}
		if (b == 0x1b) {
			app->esc_state = ESC_STATE_ESC;
		} else if (b < 0x80) {
			term_put_char(app, b);
		} else if (b >= 0xc2 && b <= 0xf4) {
			app->utf8_left = b < 0xe0 ? 1 : (b < 0xf0 ? 2 : 3);
			app->utf8_min =
				b < 0xe0 ? 0x80 : (b < 0xf0 ? 0x800 : 0x10000);
			app->utf8_value = b & (0x7f >> app->utf8_left);
		} else {
			term_put_char(app, 0xfffd);
		}
	} else if (app->esc_state == ESC_STATE_ESC) {
		if (b == '[') {
			app->esc_state = ESC_STATE_CSI;
			app->esc_param_count = 0;
			app->esc_private = 0;
			memset(app->esc_params, 0, sizeof(app->esc_params));
		} else if (b == ']') {
			app->esc_state = ESC_STATE_OSC;
		} else {
			app->esc_state = ESC_STATE_NONE;
		}
	} else if (app->esc_state == ESC_STATE_CSI) {
		if (b == '?') {
			app->esc_private = 1;
		} else if (b >= '0' && b <= '9') {
			if (app->esc_param_count == 0) {
				app->esc_param_count = 1;
			}
			param = &app->esc_params[app->esc_param_count - 1];
			digit = b - '0';
			if (*param <= (INT32_MAX - digit) / 10) {
				*param = *param * 10 + digit;
			} else {
				*param = INT32_MAX;
			}
		} else if (b == ';') {
			if (app->esc_param_count < TERM_MAX_PARAMS) {
				app->esc_param_count++;
			}
		} else if (b >= 0x40 && b <= 0x7e) {
			term_handle_csi(app, (char)b);
			app->esc_state = ESC_STATE_NONE;
		}
	} else if (app->esc_state == ESC_STATE_OSC) {
		if (b == 0x07 || b == 0x1b) {
			app->esc_state = ESC_STATE_NONE;
		}
	}
}

static void
term_process_output(struct terminal_app *app, const char *buf, size_t len)
{
	size_t	i;

	for (i = 0; i < len; i++) {
		term_process_byte(app, (unsigned char)buf[i]);
	}
	app->cursor_only = 0;
	app->dirty = 1;
}

static size_t
term_translate_key(uint32_t key, uint32_t mods, char *out, size_t max_len)
{
	int ctrl;

	if (out == NULL || max_len < 8) {
		return (0);
	}
	ctrl = (mods & MOD_CTRL) != 0;
	if (ctrl && key >= KEY_A && key <= KEY_Z) {
		out[0] = (char)(key - KEY_A + 1);
		return (1);
	}
	if (ctrl) {
		switch (key) {
		case KEY_2:
		case KEY_SPACE:
			out[0] = 0;
			return (1);
		case KEY_LEFTBRACE:
			out[0] = 0x1b;
			return (1);
		case KEY_BACKSLASH:
			out[0] = 0x1c;
			return (1);
		case KEY_RIGHTBRACE:
			out[0] = 0x1d;
			return (1);
		case KEY_6:
			out[0] = 0x1e;
			return (1);
		case KEY_MINUS:
		case KEY_SLASH:
			out[0] = 0x1f;
			return (1);
		default:
			break;
		}
	}
	/* Printable input arrives separately, already translated by SWM. */
	switch (key) {
	case KEY_ENTER:
	case KEY_KP_ENTER:
		out[0] = '\r';
		return (1);
	case KEY_ESC:
		out[0] = 0x1b;
		return (1);
	case KEY_BACKSPACE:
		out[0] = 0x7f;
		return (1);
	case KEY_TAB:
		out[0] = '\t';
		return (1);
	case KEY_F1:
		memcpy(out, "\033OP", 3);
		return (3);
	case KEY_F2:
		memcpy(out, "\033OQ", 3);
		return (3);
	case KEY_F3:
		memcpy(out, "\033OR", 3);
		return (3);
	case KEY_F4:
		memcpy(out, "\033OS", 3);
		return (3);
	case KEY_F5:
		memcpy(out, "\033[15~", 5);
		return (5);
	case KEY_F6:
		memcpy(out, "\033[17~", 5);
		return (5);
	case KEY_F7:
		memcpy(out, "\033[18~", 5);
		return (5);
	case KEY_F8:
		memcpy(out, "\033[19~", 5);
		return (5);
	case KEY_F9:
		memcpy(out, "\033[20~", 5);
		return (5);
	case KEY_F10:
		memcpy(out, "\033[21~", 5);
		return (5);
	case KEY_F12:
		memcpy(out, "\033[24~", 5);
		return (5);
	case KEY_UP:
		memcpy(out, "\033[A", 3);
		return (3);
	case KEY_DOWN:
		memcpy(out, "\033[B", 3);
		return (3);
	case KEY_RIGHT:
		memcpy(out, "\033[C", 3);
		return (3);
	case KEY_LEFT:
		memcpy(out, "\033[D", 3);
		return (3);
	case KEY_HOME:
		memcpy(out, "\033[H", 3);
		return (3);
	case KEY_END:
		memcpy(out, "\033[F", 3);
		return (3);
	case KEY_PAGEUP:
		memcpy(out, "\033[5~", 4);
		return (4);
	case KEY_PAGEDOWN:
		memcpy(out, "\033[6~", 4);
		return (4);
	case KEY_INSERT:
		memcpy(out, "\033[2~", 4);
		return (4);
	case KEY_DELETE:
		memcpy(out, "\033[3~", 4);
		return (4);
	default:
		return (0);
	}
}

static void
term_draw_cell(struct terminal_app *app, uint32_t r, uint32_t c)
{
	struct term_cell	*cell;
	libg_rect_t		rect;
	char			str[LIBG_UTF8_MAX + 1];
	uint32_t		fg, bg;
	int32_t			px, py, underline_y;

	if (r >= app->rows || c >= app->cols) {
		return;
	}
	cell = &term_row(app, r)[c];
	px = (int32_t)(TERM_PAD_X + c * app->font_metrics.cell_w);
	py = (int32_t)(TERM_PAD_Y + r * app->font_metrics.line_height);

	fg = cell->fg;
	bg = cell->bg;
	if ((cell->flags & TERM_FLAG_INVERSE) != 0) {
		fg = cell->bg;
		bg = cell->fg;
	}
	if (cell->flags & TERM_FLAG_FAINT) {
		fg = (fg & bg) + (((fg ^ bg) & 0xfefefefeU) >> 1);
	}

	rect.x = px;
	rect.y = py;
	rect.width = app->font_metrics.cell_w;
	rect.height = app->font_metrics.line_height;
	libgFillRect(app->ui, rect, bg);

	if (cell->ch > ' ') {
		str[libgUtf8Encode(cell->ch, str)] = '\0';
		libgMonospaceText(app->ui, px, py, str, fg);
	}
	if ((cell->flags & TERM_FLAG_UNDERLINE) != 0) {
		underline_y = py + app->font_metrics.ascent +
		    app->font_metrics.descent / 2;
		if (underline_y >= py + app->font_metrics.line_height) {
			underline_y = py + app->font_metrics.line_height - 1;
		}
		libgLine(app->ui, px, underline_y,
		    px + app->font_metrics.cell_w - 1, underline_y, fg);
	}
}

static void
term_draw_cursor(struct terminal_app *app)
{
	libg_rect_t	cursor_rect;
	libg_rect_t	bar;

	if (!app->cursor_visible || !app->cursor_blink_state ||
		app->cursor_y < 0 || app->cursor_y >= (int)app->rows ||
		app->cursor_x < 0 || app->cursor_x >= (int)app->cols) {
		return;
	}
	cursor_rect.x = TERM_PAD_X + app->cursor_x * app->font_metrics.cell_w;
	cursor_rect.y = TERM_PAD_Y +
	    app->cursor_y * app->font_metrics.line_height;
	cursor_rect.width = app->font_metrics.cell_w;
	cursor_rect.height = app->font_metrics.line_height;

	if (app->focused) {
		bar.x = cursor_rect.x;
		bar.height = app->font_metrics.line_height < 2 ?
		    app->font_metrics.line_height : 2;
		bar.y = cursor_rect.y + app->font_metrics.line_height -
		    bar.height;
		bar.width = app->font_metrics.cell_w;
		libgFillRect(app->ui, bar, app->default_fg);
	} else {
		libgStrokeRect(app->ui, cursor_rect, app->palette[8]);
	}
}

static void
term_render(struct terminal_app *app)
{
	libg_rect_t rect;
	uint32_t r, c;

	if (app->cursor_only) {
		app->cursor_only = 0;
		if (app->prev_cursor_drawn) {
			term_draw_cell(app, (uint32_t)app->prev_cursor_y,
			    (uint32_t)app->prev_cursor_x);
		}
		term_draw_cell(app, (uint32_t)app->cursor_y,
		    (uint32_t)app->cursor_x);
	} else {
		rect.x = 0;
		rect.y = 0;
		rect.width = (int32_t)app->width;
		rect.height = (int32_t)app->height;
		libgFillRect(app->ui, rect, app->default_bg);
		for (r = 0; r < app->rows; r++) {
			for (c = 0; c < app->cols; c++) {
				term_draw_cell(app, r, c);
			}
		}
	}
	term_draw_cursor(app);
	app->prev_cursor_x = app->cursor_x;
	app->prev_cursor_y = app->cursor_y;
	app->prev_cursor_drawn = 1;
	(void)libgPresent(app->ui);
}

static int
term_resize(struct terminal_app *app, uint32_t width, uint32_t height,
    const libg_text_metrics_t *metrics)
{
	struct term_cell blank;
	struct term_cell *cells;
	void *pixels;
	size_t mapped_size, index, count;
	uint32_t new_cols, new_rows, old_cols, old_rows, row, shift;
	uint32_t copy_cols, copy_rows;
	int changed;

	if (width == 0 || height == 0 || metrics->cell_w <= 0 ||
	    metrics->line_height <= 0) {
		return (-1);
	}
	term_dimensions(width, height, metrics, &new_cols, &new_rows);
	old_cols = app->cols;
	old_rows = app->rows;
	changed = width != app->width || height != app->height ||
	    new_cols != old_cols || new_rows != old_rows ||
	    metrics->cell_w != app->font_metrics.cell_w ||
	    metrics->line_height != app->font_metrics.line_height ||
	    metrics->ascent != app->font_metrics.ascent ||
	    metrics->descent != app->font_metrics.descent;
	/* Keep the current prompt visible when the bottom rows disappear. */
	shift = app->cursor_y >= (int)new_rows
			? (uint32_t)app->cursor_y - new_rows + 1
			: 0;
	if (shift >= old_rows) {
		shift = old_rows - 1;
	}
	cells = app->cells;
	mapped_size = app->cells_size;
	if (new_cols != old_cols || new_rows != old_rows) {
		cells = term_grid_create(new_cols, new_rows, &mapped_size);
		if (cells == NULL) {
			return (-1);
		}
		memset(&blank, 0, sizeof(blank));
		blank.ch = ' ';
		blank.fg = app->cur_fg;
		blank.bg = app->cur_bg;
		count = (size_t)new_cols * new_rows;
		for (index = 0; index < count; index++) {
			cells[index] = blank;
		}
		copy_cols = new_cols < old_cols ? new_cols : old_cols;
		copy_rows = old_rows - shift;
		if (copy_rows > new_rows) {
			copy_rows = new_rows;
		}
		for (row = 0; row < copy_rows; row++) {
			memcpy(cells + (size_t)row * new_cols,
				term_row(app, row + shift),
				(size_t)copy_cols * sizeof(*cells));
		}
	}
	pixels = sprot_surface_pixels(app->surface);
	if (sprot_resize_surface(app->surface, width, height) != 0) {
		if (cells != app->cells) {
			(void)memUnmap(cells, mapped_size);
		}
		return (-1);
	}
	if (!changed && pixels == sprot_surface_pixels(app->surface) &&
		cells == app->cells) {
		return (0);
	}
	if (libgResizeTarget(app->ui, sprot_surface_pixels(app->surface), width,
		    height, sprot_surface_stride(app->surface)) != LIBG_OK) {
		if (cells != app->cells) {
			(void)memUnmap(cells, mapped_size);
		}
		app->running = 0;
		return (-1);
	}
	if (cells != app->cells) {
		(void)memUnmap(app->cells, app->cells_size);
		app->cells = cells;
		app->cells_size = mapped_size;
	}
	if (shift != 0) {
		app->cursor_y -= (int)shift;
		app->saved_y = app->saved_y > (int)shift
				       ? app->saved_y - (int)shift
				       : 0;
	}
	app->font_metrics = *metrics;
	app->width = width;
	app->height = height;
	app->cols = new_cols;
	app->rows = new_rows;
	if (app->cursor_x >= (int)app->cols) {
		app->cursor_x = (int)app->cols - 1;
	}
	if (app->cursor_y >= (int)app->rows) {
		app->cursor_y = (int)app->rows - 1;
	}
	if (app->saved_x >= (int)new_cols) {
		app->saved_x = (int)new_cols - 1;
	}
	if (app->saved_y >= (int)new_rows) {
		app->saved_y = (int)new_rows - 1;
	}
	if (changed) {
		app->size_dirty = 1;
	}
	app->cursor_only = 0;
	app->prev_cursor_drawn = 0;
	app->dirty = 1;
	return (0);
}

static int
term_sync_geometry(struct terminal_app *app)
{
	libg_text_metrics_t metrics;
	struct api_con_size ws;
	uint64_t revision;
	uint32_t width, height;

	revision = libgMonospaceFontRevision(app->ui);
	if (app->pending_width != 0 || revision != app->font_revision) {
		width = app->width;
		height = app->height;
		if (app->pending_width != 0) {
			width = app->pending_width;
			height = app->pending_height;
		}
		libgMonospaceTextMetrics(app->ui, 0, &metrics);
		if (term_resize(app, width, height, &metrics) != 0) {
			/* Keep the old grid until the new buffers are ready. */
			return (app->running ? 0 : -1);
		}
		app->pending_width = app->pending_height = 0;
		if (revision != app->font_revision) {
			app->font_revision = revision;
			app->cursor_only = 0;
			app->prev_cursor_drawn = 0;
			app->dirty = 1;
			libgInvalidateAll(app->ui);
		}
	}
	if (app->size_dirty) {
		ws.cols = (uint16_t)app->cols;
		ws.rows = (uint16_t)app->rows;
		ws.xpixel = (uint16_t)app->width;
		ws.ypixel = (uint16_t)app->height;
		if (conSetSize(app->console.control, &ws) == 0) {
			app->size_dirty = 0;
		}
	}
	return (0);
}

static int
term_io_interest(struct terminal_app *app, int16_t filter, uint16_t flags)
{
	struct kevent change, receipt;

	memset(&change, 0, sizeof(change));
	memset(&receipt, 0, sizeof(receipt));
	change.ident = (uint64_t)app->host_handle;
	change.filter = filter;
	change.flags = flags | EV_RECEIPT;
	if (eventWait(app->io_queue, &change, 1, &receipt, 1, 0) < 0) {
		return (-1);
	}
	return ((receipt.flags & EV_ERROR) && receipt.data == 0 ? 0 : -1);
}

static int
term_write_arm(struct terminal_app *app)
{
	if (app->write_armed || app->write_ready || app->input_length == 0) {
		return (0);
	}
	if (term_io_interest(app, EVFILT_WRITE, EV_ADD | EV_ONESHOT) < 0) {
		return (-1);
	}
	app->write_armed = 1;
	return (0);
}

static int
term_io_events(struct terminal_app *app)
{
	struct kevent events[2];
	int count, index;

	count = eventWait(app->io_queue, NULL, 0, events, 2, 0);
	if (count < 0) {
		return (errno == EINTR ? 0 : -1);
	}
	for (index = 0; index < count; index++) {
		if (events[index].filter == EVFILT_WRITE) {
			app->write_armed = 0;
			app->write_ready = 1;
		} else if (events[index].filter == EVFILT_READ) {
			app->read_ready = 1;
		}
	}
	return (0);
}

static int
term_queue_input(struct terminal_app *app, const void *data, size_t length)
{
	uint8_t *buffer;
	size_t required, capacity;

	if (length == 0) {
		return (0);
	}
	if (data == NULL || length > SIZE_MAX - app->input_length) {
		errno = EINVAL;
		return (-1);
	}
	required = app->input_length + length;
	if (app->input_head > app->input_capacity - app->input_length ||
		required > app->input_capacity - app->input_head) {
		if (app->input_length != 0) {
			memmove(app->pending_input,
				app->pending_input + app->input_head,
				app->input_length);
		}
		app->input_head = 0;
	}
	if (required > app->input_capacity) {
		capacity = app->input_capacity;
		if (capacity == 0) {
			capacity = 128;
		}
		while (capacity < required) {
			if (capacity > SIZE_MAX / 2) {
				capacity = required;
				break;
			}
			capacity *= 2;
		}
		buffer = realloc(app->pending_input, capacity);
		if (buffer == NULL) {
			return (-1);
		}
		app->pending_input = buffer;
		app->input_capacity = capacity;
	}
	memcpy(app->pending_input + app->input_head + app->input_length, data,
		length);
	app->input_length += length;
	app->write_ready = 1;
	return (term_write_arm(app));
}

static int
term_flush_input(struct terminal_app *app)
{
	ssize_t written;

	if (app->input_length == 0 || !app->write_ready) {
		return (0);
	}
	app->write_ready = 0;
	written = ioWriteFlags(app->host_handle,
		app->pending_input + app->input_head, app->input_length,
		IO_F_NONBLOCK);
	if (written < 0 && (errno == EAGAIN || errno == EINTR)) {
		return (term_write_arm(app));
	}
	if (written <= 0) {
		return (-1);
	}
	app->input_head += (size_t)written;
	app->input_length -= (size_t)written;
	if (app->input_length == 0) {
		app->input_head = 0;
	}
	return (term_write_arm(app));
}

static char **
term_child_environment(char **environment)
{
	char **copy;
	size_t count, index, used;

	count = 0;
	if (environment != NULL) {
		while (environment[count] != NULL) {
			if (count >= SIZE_MAX / sizeof(*copy) - 2) {
				errno = EINVAL;
				return (NULL);
			}
			count++;
		}
	}
	copy = malloc((count + 2) * sizeof(*copy));
	if (copy == NULL) {
		return (NULL);
	}
	used = 0;
	for (index = 0; index < count; index++) {
		if (strncmp(environment[index], "TERM=", 5) != 0) {
			copy[used++] = environment[index];
		}
	}
	copy[used++] = (char *)"TERM=xterm";
	copy[used] = NULL;
	return (copy);
}

static int
term_handle_event(struct terminal_app *app, const sprot_event_t *event)
{
	char	key_buf[16];
	size_t	len;

	if (event->kind == SPROT_EVENT_SURFACE_CLOSE) {
		app->running = 0;
		return (0);
	}
	if (event->kind == SPROT_EVENT_SURFACE_CONFIGURE) {
		app->focused = (event->u.configure.state &
				       SPROT_SURFACE_STATE_FOCUSED) != 0;
		app->fullscreen = (event->u.configure.state &
					  SPROT_SURFACE_STATE_FULLSCREEN) != 0;
		if (event->u.configure.width != 0 &&
			event->u.configure.height != 0) {
			app->pending_width = event->u.configure.width;
			app->pending_height = event->u.configure.height;
		}
		app->cursor_only = 0;
		app->dirty = 1;
		return (1);
	}
	if (event->kind == SPROT_EVENT_TEXT) {
		if (app->host_handle >= 0) {
			if (term_queue_input(app, event->u.text.utf8,
				    event->u.text.length) < 0) {
				app->running = 0;
			}
		}
		return (1);
	}
	if (event->kind == SPROT_EVENT_KEY &&
		event->u.key.state == SPROT_KEY_STATE_PRESSED) {
		if (event->u.key.scancode == KEY_F11) {
			(void)sprot_set_fullscreen(app->surface,
				!app->fullscreen);
			return (1);
		}
		len = term_translate_key(event->u.key.scancode,
			event->u.key.modifiers, key_buf, sizeof(key_buf));
		if (len > 0 && app->host_handle >= 0) {
			if (term_queue_input(app, key_buf, len) < 0) {
				app->running = 0;
			}
		}
		return (1);
	}
	return (0);
}

static void
term_cleanup(struct terminal_app *app)
{
	int handles[4];
	int index, code;

	if (app->io_queue >= 0) {
		(void)eventClose(app->io_queue);
		app->io_queue = -1;
	}
	if (app->console.control >= 0) {
		(void)conHangup(app->console.control);
	}
	if (app->child_handle >= 0) {
		code = 0;
		if (procExitCode(app->child_handle, &code) == 0) {
			(void)procKill((uint32_t)app->child_pid, 9);
		}
		(void)procClose(app->child_handle);
		app->child_handle = -1;
	}
	handles[0] = app->console.host;
	handles[1] = app->console.input;
	handles[2] = app->console.output;
	handles[3] = app->console.control;
	for (index = 0; index < 4; index++) {
		if (handles[index] >= 0) {
			(void)entityClose(handles[index]);
		}
	}
	app->console.host = app->console.input = app->console.output = -1;
	app->console.control = app->host_handle = -1;
	free(app->pending_input);
	app->pending_input = NULL;
	if (app->cells != NULL) {
		(void)memUnmap(app->cells, app->cells_size);
		app->cells = NULL;
		app->cells_size = 0;
	}
	if (app->ui != NULL) {
		libgDestroy(app->ui);
		app->ui = NULL;
	}
	if (app->surface != NULL) {
		sprot_destroy_surface(app->surface);
		app->surface = NULL;
	}
	if (app->conn != NULL) {
		sprot_disconnect(app->conn);
		app->conn = NULL;
	}
}

static int
term_open_window(struct terminal_app *app)
{
	libg_style_t style;
	int ret;

	app->conn = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (app->conn == NULL) {
		fputs("term: cannot connect to Sprot\n", stderr);
		return (-1);
	}

	app->surface = sprot_create_surface(app->conn, app->width, app->height);
	if (app->surface == NULL ||
		term_wait_surface(app->conn, app->surface) != 0) {
		fputs("term: cannot create surface\n", stderr);
		return (-1);
	}

	if (sprot_set_role(app->surface, SPROT_SURFACE_ROLE_TOPLEVEL, 0, 60,
		    60) != 0 ||
		sprot_set_title(app->surface, "Terminal") != 0 ||
		sprot_set_visible(app->surface, 1) != 0) {
		fputs("term: failed to configure window surface\n", stderr);
		return (-1);
	}

	libgDefaultStyle(&style);
	style.background = app->default_bg;
	ret = libgCreateForTarget(sprot_surface_pixels(app->surface),
	    app->width, app->height, sprot_surface_stride(app->surface),
	    term_present, app->surface, &style, &app->ui);
	if (ret != LIBG_OK || app->ui == NULL) {
		fputs("term: LibG initialization failed\n", stderr);
		return (-1);
	}

	libgMonospaceTextMetrics(app->ui, 0, &app->font_metrics);
	app->font_revision = libgMonospaceFontRevision(app->ui);
	term_dimensions(app->width, app->height, &app->font_metrics,
	    &app->cols, &app->rows);
	return (0);
}

int
main(int argc, char **arguments, char **environment)
{
	struct terminal_app	app;
	struct api_timeinfo	ti;
	struct api_con_size ws;
	sprot_event_t		event;
	char *default_arguments[2];
	char **child_arguments, **child_environment;
	const char *program;
	char			read_buf[TERM_READ_BUF_SIZE];
	uint64_t		now_ms;
	ssize_t			nread;
	uint32_t abi;
	int standard_io[IO_STANDARD_COUNT];
	int ret, argument_index, output_batch, child_code;

	memset(&app, 0, sizeof(app));
	app.width = TERM_INITIAL_WIDTH + 2 * TERM_PAD_X;
	app.height = TERM_INITIAL_HEIGHT + 2 * TERM_PAD_Y;
	app.host_handle = -1;
	app.io_queue = -1;
	app.child_handle = -1;
	app.child_pid = -1;
	app.console.host = app.console.input = app.console.output = -1;
	app.console.control = -1;
	app.cursor_visible = 1;
	app.cursor_blink_state = 1;
	app.focused = 1;
	app.running = 1;

	term_init_colors(&app);
	if (term_open_window(&app) != 0) {
		term_cleanup(&app);
		return (1);
	}
	app.cells = term_grid_create(app.cols, app.rows, &app.cells_size);
	if (app.cells == NULL) {
		fputs("term: failed to allocate cell grid\n", stderr);
		term_cleanup(&app);
		return (1);
	}
	term_clear_screen(&app, 2);

	ws.cols = (uint16_t)app.cols;
	ws.rows = (uint16_t)app.rows;
	ws.xpixel = (uint16_t)app.width;
	ws.ypixel = (uint16_t)app.height;
	ret = conCreate(&ws, &app.console);
	if (ret != 0 || app.console.host < 0) {
		fputs("term: failed to create console session\n", stderr);
		term_cleanup(&app);
		return (1);
	}
	app.host_handle = app.console.host;
	app.io_queue = eventKqueue();
	if (app.io_queue < 0 ||
		term_io_interest(&app, EVFILT_READ, EV_ADD | EV_CLEAR) < 0) {
		fputs("term: cannot register console I/O readiness\n", stderr);
		term_cleanup(&app);
		return (1);
	}
	app.read_ready = 1;
	abi = API_PROC_SPAWN_ABI_NATIVE;
	argument_index = 1;
	if (argc > 1 && strcmp(arguments[1], "--posix") == 0) {
		abi = API_PROC_SPAWN_ABI_POSIX;
		argument_index++;
	} else if (argc > 1 && strcmp(arguments[1], "--native") == 0) {
		argument_index++;
	}
	default_arguments[0] = (char *)"/usr/bin/sh";
	default_arguments[1] = NULL;
	program = default_arguments[0];
	child_arguments = default_arguments;
	if (argc > argument_index) {
		program = arguments[argument_index];
		child_arguments = arguments + argument_index;
	} else if (argument_index > 1) {
		fputs("usage: term [--native|--posix] <program> [args...]\n",
			stderr);
		term_cleanup(&app);
		return (1);
	}
	child_environment = term_child_environment(environment);
	if (child_environment == NULL) {
		term_cleanup(&app);
		return (1);
	}
	standard_io[IO_STANDARD_INPUT] = app.console.input;
	standard_io[IO_STANDARD_OUTPUT] = app.console.output;
	standard_io[IO_STANDARD_ERROR] = app.console.output;
	app.child_pid = procSpawnIo(program, child_arguments, child_environment,
		standard_io, abi);
	free(child_environment);
	if (app.child_pid < 0) {
		fputs("term: failed to spawn program\n", stderr);
		term_cleanup(&app);
		return (1);
	}
	app.child_handle = procOpen((uint32_t)app.child_pid);
	if (app.child_handle < 0) {
		fputs("term: failed to retain child process\n", stderr);
		term_cleanup(&app);
		return (1);
	}
	if (conAttach(app.console.control, (uint32_t)app.child_pid, 0) < 0) {
		child_code = 0;
		if (procExitCode(app.child_handle, &child_code) != 1) {
			fputs("term: failed to attach program to console\n",
				stderr);
			term_cleanup(&app);
			return (1);
		}
	} else {
		(void)conSetForeground(app.console.control,
			(uint32_t)app.child_pid);
	}
	/* Only the child owns client stream handles after launch. The GUI owns
	 * the host and control handles, so final client close can report EOF.
	 */
	(void)entityClose(app.console.input);
	(void)entityClose(app.console.output);
	app.console.input = app.console.output = -1;

	app.dirty = 1;

	while (app.running) {
		if (libgBeginOverlay(app.ui) != LIBG_OK) {
			fputs("term: failed to update font geometry\n", stderr);
			app.running = 0;
			break;
		}
		while (app.running &&
			sprot_poll_event(app.conn, &event, 0) > 0) {
			(void)term_handle_event(&app, &event);
		}
		if (!app.running || term_sync_geometry(&app) != 0) {
			break;
		}

		if (term_io_events(&app) < 0) {
			app.running = 0;
			break;
		}
		for (output_batch = 0;
			app.read_ready && output_batch < TERM_OUTPUT_BATCH;
			output_batch++) {
			nread = ioReadFlags(app.host_handle, read_buf,
				sizeof(read_buf), IO_F_NONBLOCK);
			if (nread > 0) {
				term_process_output(&app, read_buf,
					(size_t)nread);
			} else if (nread == 0) {
				app.running = 0;
				break;
			} else if (errno == EAGAIN) {
				app.read_ready = 0;
				break;
			} else if (errno == EINTR) {
				break;
			} else {
				fputs("term: console output read failed\n",
					stderr);
				app.running = 0;
				break;
			}
		}
		if (app.running && term_flush_input(&app) < 0) {
			app.running = 0;
		}

		if (sysTimeInfo(&ti) == 0) {
			now_ms =
				ti.uptime_sec * 1000 + ti.uptime_nsec / 1000000;
			if (now_ms - app.last_blink_time >=
				TERM_BLINK_INTERVAL) {
				app.cursor_blink_state =
					!app.cursor_blink_state;
				app.last_blink_time = now_ms;
				if (!app.dirty) {
					app.cursor_only = 1;
				}
				app.dirty = 1;
			}
		}

		if (app.dirty) {
			term_render(&app);
			app.dirty = 0;
		}

		ret = sprot_poll_event(app.conn, &event, 16);
		if (ret > 0) {
			(void)term_handle_event(&app, &event);
		}
	}

	term_cleanup(&app);
	return (0);
}
