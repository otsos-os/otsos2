/* !DEFINES!

$define %type pv_app as photo viewer application state
$define %type pv_view as what the viewer currently shows
$define %type pv_source as which decoder produced the current photo

$define %func pv_window_open as function with args pv_app *
$define %func pv_window_close as procedure with args pv_app *
$define %func pv_window_resize as procedure with args pv_app *, uint32_t, uint32_t

$define %func pv_image_show as procedure with args pv_app *, const char *
$define %func pv_image_free as procedure with args pv_app *
$define %func pv_image_size as procedure with args const pv_app *, int32_t *, int32_t *
$define %func pv_file_dialog_open as procedure with args pv_app *
$define %func pv_file_dialog_tick as procedure with args pv_app *

$define %func pv_ui_draw as procedure with args pv_app *
$define %func pv_ui_invalidate as procedure with args pv_app *
$define %func pv_ui_hot_id as function with args const pv_app *
$define %func pv_ui_bar_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_file_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_menu_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_open_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_content_rect as procedure with args const pv_app *, libg_rect_t *
$define %func pv_ui_fit_rect as procedure with args const pv_app *, libg_rect_t *, int32_t, int32_t

$define %func pv_input_event as procedure with args pv_app *, const sprot_event_t *

*/

/* !SPACE!

$space %export pv_window_open, pv_window_close, pv_window_resize
$space %export pv_image_show, pv_image_free, pv_image_size
$space %export pv_ui_draw, pv_ui_bar_rect, pv_ui_file_rect, pv_ui_menu_rect
$space %export pv_ui_open_rect, pv_ui_content_rect
$space %export pv_ui_fit_rect, pv_ui_invalidate, pv_ui_hot_id
$space %export pv_input_event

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
 * 3. Neither the name of the otsos team nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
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

#ifndef OTSOS_GUI_PV_PV_H
#define OTSOS_GUI_PV_PV_H

#include <libg.h>
#include <desktop_dialog.h>
#include <native.h>
#include <sprot/client.h>
#include <sprot/sprot.h>
#include <svg.h>

#include <stddef.h>
#include <stdint.h>

#define PV_TITLE		"Photo"
#define PV_DEF_W		900
#define PV_DEF_H		620
#define PV_POS_X		72
#define PV_POS_Y		40

#define PV_PATH_MAX		512
#define PV_MSG_MAX		160
#define PV_MAX_FILE_BYTES	(64u * 1024u * 1024u)
#define PV_SURFACE_TRIES	100
#define PV_SURFACE_WAIT_MS	20
#define PV_POLL_MS		20

#define PV_BAR_H		30
#define PV_FILE_BTN_W		64
#define PV_MENU_W		168
#define PV_MENU_ITEM_H		28
#define PV_MENU_PAD		4
#define PV_VIEW_PAD		12

#define PV_ID_FILE		1
#define PV_ID_OPEN		2

#define PV_HOT_NONE		0
#define PV_HOT_FILE		1
#define PV_HOT_OPEN		2

#define PV_COLOR_BG		0xff808080U
#define PV_COLOR_BAR		0xff2b2b2bU
#define PV_COLOR_BAR_EDGE	0xff1e1e1eU
#define PV_COLOR_MENU		0xff2c2c2cU
#define PV_COLOR_MENU_EDGE	0xff444444U
#define PV_COLOR_TEXT		0xffffffffU
#define PV_COLOR_MUTED		0xffe2e2e2U
#define PV_COLOR_FIELD		0xff14161aU
#define PV_COLOR_FIELD_FOCUS	0xff243040U
#define PV_COLOR_ACCENT		0xff60cdffU

#define PV_MOD_SHIFT		0x00000003U
#define PV_MOD_CAPS		0x00000100U

#define PV_KEY_ENTER		0x0028U
#define PV_KEY_KP_ENTER		0x0058U
#define PV_KEY_ESCAPE		0x0029U
#define PV_KEY_BACKSPACE	0x002aU

typedef enum pv_view {
	PV_VIEW_EMPTY = 0,
	PV_VIEW_IMAGE,
	PV_VIEW_ERROR
} pv_view_t;

typedef enum pv_source {
	PV_SOURCE_NONE = 0,
	PV_SOURCE_RASTER,
	PV_SOURCE_VECTOR
} pv_source_t;

typedef struct pv_app {
	sprot_connection_t	*conn;
	sprot_surface_t		*surface;
	libg_context_t		*ui;
	libg_image_t		*raster;
	svg_doc_t		*vector;
	desktop_file_dialog_t *file_dialog;
	uint32_t		width;
	uint32_t		height;
	int32_t			image_w;
	int32_t			image_h;
	int32_t			mouse_x;
	int32_t			mouse_y;
	uint32_t		mouse_buttons;
	int			hot_id;
	int			running;
	int			dirty;
	int			base_dirty;
	int			menu_open;
	pv_view_t		view;
	pv_source_t		source;
	char			source_path[PV_PATH_MAX];
	char			message[PV_MSG_MAX];
} pv_app_t;

int	pv_window_open(pv_app_t *app);
void	pv_window_close(pv_app_t *app);
void	pv_window_resize(pv_app_t *app, uint32_t width, uint32_t height);

void	pv_image_show(pv_app_t *app, const char *path);
void	pv_image_free(pv_app_t *app);
void	pv_image_size(const pv_app_t *app, int32_t *out_w, int32_t *out_h);
void
pv_file_dialog_open(pv_app_t *app);
void
pv_file_dialog_tick(pv_app_t *app);

void	pv_ui_draw(pv_app_t *app);
void	pv_ui_invalidate(pv_app_t *app);
int	pv_ui_hot_id(const pv_app_t *app);
void	pv_ui_bar_rect(const pv_app_t *app, libg_rect_t *out);
void	pv_ui_file_rect(const pv_app_t *app, libg_rect_t *out);
void	pv_ui_menu_rect(const pv_app_t *app, libg_rect_t *out);
void	pv_ui_open_rect(const pv_app_t *app, libg_rect_t *out);
void	pv_ui_content_rect(const pv_app_t *app, libg_rect_t *out);
void	pv_ui_fit_rect(const pv_app_t *app, libg_rect_t *out, int32_t src_w,
	    int32_t src_h);

void	pv_input_event(pv_app_t *app, const sprot_event_t *event);

#endif
