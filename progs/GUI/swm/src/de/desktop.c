/* !DEFINES!

$define %type desktop_item_t as fields program, image, last_click_ms, x,
	y, custom_pos, selected, hovered, clicks
$define %type struct de_desktop as fields connection, surface, ui, programs,
	appearance, wallpaper, appearance_generation, appearance_handle,
	items, program_generation, width, height, item_count, dirty,
	programs_loaded, repaint, dragging, drag_index, drag_start_x,
	drag_start_y, drag_offset_x, drag_offset_y, mouse_x, mouse_y, menu_open,
	menu_target_idx, menu_x, menu_y, dialog_open, dialog_target_idx,
	dialog_buf, launch, launch_pending
$define %func desktop_present as function with args void *, const struct
	srapi_region *
$define %func desktop_cell_occupied as function with args struct de_desktop *,
	int32_t, int32_t, int
$define %func desktop_find_free_cell as procedure with args struct de_desktop *,
	int, int32_t *, int32_t *
$define %func desktop_appearance_refresh as function with args struct
	de_desktop *
$define %func layout_load as procedure with args struct de_desktop *
$define %func layout_save_item as procedure with args struct de_desktop *,
	desktop_item_t *
$define %func programs_load as function with args struct de_desktop *
$define %func desktop_delete_item as procedure with args struct de_desktop *,
	int
$define %func de_desktop_create as function with args sprot_connection_t *,
	uint32_t, uint32_t
$define %func de_desktop_destroy as procedure with args de_desktop_t *
$define %func de_desktop_surface as function with args de_desktop_t *
$define %func de_desktop_dirty as function with args de_desktop_t *
$define %func desktop_cell_rect as procedure with args const desktop_item_t *,
	libg_rect_t *
$define %func desktop_touch_item as procedure with args struct de_desktop *,
	const desktop_item_t *
$define %func de_desktop_handle_event as function with args de_desktop_t *,
	const sprot_event_t *
$define %func de_desktop_render as procedure with args de_desktop_t *
$define %func de_desktop_take_launch as function with args de_desktop_t *,
	desktop_record_t *
$define %func de_desktop_programs as function with args de_desktop_t *
$define %func de_desktop_program_name as function with args de_desktop_t *, int
$define %func de_desktop_program_path as function with args de_desktop_t *, int
$define %func de_desktop_program_icon as procedure with args de_desktop_t *,
	int, libg_context_t *, libg_rect_t
$define %func de_desktop_program as function with args de_desktop_t *, int
$define %func de_desktop_refresh as function with args de_desktop_t *

$define %func de_desktop_resize as function with args de_desktop_t *,
	uint32_t, uint32_t

*/

/* !SPACE!

$space %internal desktop_present
$space %internal desktop_cell_occupied
$space %internal desktop_find_free_cell
$space %internal desktop_appearance_refresh
$space %internal layout_load
$space %internal layout_save_item
$space %internal programs_load
$space %internal desktop_delete_item
$space %export de_desktop_create
$space %export de_desktop_destroy
$space %export de_desktop_surface
$space %export de_desktop_dirty
$space %internal desktop_cell_rect
$space %internal desktop_touch_item
$space %export de_desktop_handle_event
$space %export de_desktop_render
$space %export de_desktop_take_launch
$space %export de_desktop_programs
$space %export de_desktop_program_name
$space %export de_desktop_program_path
$space %export de_desktop_program_icon
$space %export de_desktop_program
$space %export de_desktop_refresh

$space %export de_desktop_resize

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

#include "desktop.h"
#include <desktop_view.h>
#include <limits.h>

#include <libg.h>
#include <native.h>
#include <sprot/client.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DE_DOUBLE_CLICK_MS 600

#define DE_COLOR_TEXT 0xffffffffU

#define DE_MENU_W 140
#define DE_MENU_H 64
#define DE_MENU_ITEM_H 28

#define DE_DLG_W 340
#define DE_DLG_H 120

struct de_desktop {
	sprot_connection_t *connection;
	sprot_surface_t *surface;
	libg_context_t *ui;
	desktop_store_t programs;
	desktop_appearance_t appearance;
	libg_image_t *wallpaper;
	uint64_t appearance_generation;
	int appearance_handle;
	desktop_item_t *items;
	uint64_t program_generation;
	uint32_t width;
	uint32_t height;
	int item_count;
	int dirty;
	int programs_loaded;
	/*
	 * Something small changed - a cell highlighted, an icon dragged.  The
	 * desktop is repainted only in the affected cells, which is what keeps a
	 * mouse movement from redrawing a whole screen of icons.
	 */
	int repaint;
	int dragging;
	int drag_index;
	int32_t drag_start_x;
	int32_t drag_start_y;
	int32_t drag_offset_x;
	int32_t drag_offset_y;
	int32_t mouse_x;
	int32_t mouse_y;

	int menu_open;
	int menu_target_idx;
	int32_t menu_x;
	int32_t menu_y;

	int dialog_open;
	int dialog_target_idx;
	char dialog_buf[DESKTOP_PATH_CAP];

	desktop_record_t launch;
	int launch_pending;
};

static int
desktop_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t *surface;

	surface = (sprot_surface_t *)userdata;
	if (surface == NULL) {
		return (-1);
	}
	if (region == NULL) {
		/* Nothing was drawn, so nothing has to be presented. */
		return (0);
	}
	if (sprot_damage(surface, region->x, region->y, region->width,
		region->height) != 0) {
		return (-1);
	}
	return (sprot_commit(surface));
}

static int
desktop_cell_occupied(
    struct de_desktop *desk, int32_t x, int32_t y, int exclude_idx)
{
	return (desktopCellOccupied(desk->items, (size_t)desk->item_count,
	    x, y, (size_t)exclude_idx));
}

static void
desktop_find_free_cell(
    struct de_desktop *desk, int item_idx, int32_t *out_x, int32_t *out_y)
{
	desktopFindFreeCell(desk->items, (size_t)desk->item_count, desk->width,
	    desk->height, (size_t)item_idx, out_x, out_y);
}

static void
layout_load(struct de_desktop *desk)
{
	desktopItemsLayout(desk->items, (size_t)desk->item_count,
	    desk->width, desk->height);
}

static void
layout_save_item(struct de_desktop *desk, desktop_item_t *item)
{
	char key[80];
	struct api_reg_value values[2];
	uint32_t x, y;
	int reg;

	(void)desk;
	(void)snprintf(key, sizeof(key), "layout.%s", item->program.id);
	reg = regOpen("desktop", key, API_REG_OPEN_RW | API_REG_OPEN_CREATE, 1);
	if (reg < 0) {
		reg = regOpen("desktop", key, API_REG_OPEN_WRITE, 1);
	}
	if (reg >= 0) {
		x = (uint32_t)item->x;
		y = (uint32_t)item->y;
		memset(values, 0, sizeof(values));
		values[0].name = "X";
		values[0].type = API_REG_TYPE_U32;
		values[0].data = &x;
		values[0].size = sizeof(x);
		values[1].name = "Y";
		values[1].type = API_REG_TYPE_U32;
		values[1].data = &y;
		values[1].size = sizeof(y);
		(void)regSetMany(reg, values, 2);
		(void)regClose(reg);
	}
}

static int
programs_load(struct de_desktop *desk);

static void
desktop_delete_item(struct de_desktop *desk, int idx)
{
	char key[80];

	if (idx < 0 || idx >= desk->item_count) {
		return;
	}
	snprintf(key, sizeof(key), "layout.%s", desk->items[idx].program.id);
	if (desktopStoreRemove(&desk->programs, desk->items[idx].program.id) !=
	    0) {
		fprintf(stderr, "de: cannot remove desktop item: %s\n",
		    strerror(errno));
		return;
	}
	(void)regRemoveTree("desktop", key, 1);
	(void)programs_load(desk);
	desk->dirty = 1;
}

static int
programs_load(struct de_desktop *desk)
{
	desktop_item_t *items;
	size_t count, i, index;

	count = 0;
	for (i = 0; i < desk->programs.count; i++) {
		if (desk->programs.records[i].enabled &&
		    desk->programs.records[i].path[0] != '\0') {
			count++;
		}
	}
	if (count > INT_MAX) {
		errno = EOVERFLOW;
		return (-1);
	}
	items = count != 0 ? calloc(count, sizeof(*items)) : NULL;
	if (count != 0 && items == NULL) {
		return (-1);
	}
	index = 0;
	for (i = 0; i < desk->programs.count; i++) {
		if (!desk->programs.records[i].enabled ||
		    desk->programs.records[i].path[0] == '\0') {
			continue;
		}
		items[index].program = desk->programs.records[i];
		desktopItemImageLoad(&items[index++]);
	}
	for (i = 0; i < (size_t)desk->item_count; i++) {
		libgImageFree(desk->items[i].image);
	}
	free(desk->items);
	desk->items = items;
	desk->item_count = (int)count;
	desk->dragging = 0;
	desk->drag_index = -1;
	desk->menu_open = 0;
	desk->dialog_open = 0;
	layout_load(desk);

	desk->program_generation = desk->programs.generation;
	desk->programs_loaded = 1;
	desk->dirty = 1;
	return (0);
}

static int
desktop_appearance_refresh(struct de_desktop *desk)
{
	desktop_appearance_t next;
	libg_image_t *image;
	uint64_t generation;

	if (desk->appearance_handle < 0) {
		desk->appearance_handle = regOpen("desktop", "",
		    API_REG_OPEN_READ, 1);
		if (desk->appearance_handle < 0) {
			return (-1);
		}
	}
	if (regGeneration(desk->appearance_handle, &generation) != 0) {
		return (-1);
	}
	if (generation == desk->appearance_generation) {
		return (0);
	}
	if (desktopAppearanceLoad(&next) != 0) {
		return (-1);
	}
	desk->appearance_generation = generation;
	if (strcmp(next.wallpaper, desk->appearance.wallpaper) == 0 &&
	    next.color == desk->appearance.color) {
		return (0);
	}
	if (strcmp(next.wallpaper, desk->appearance.wallpaper) != 0) {
		image = NULL;
		if (next.wallpaper[0] != '\0' &&
		    libgImageLoadFile(next.wallpaper, &image) != LIBG_OK) {
			fprintf(stderr, "de: cannot load wallpaper '%s'\n",
			    next.wallpaper);
		}
		libgImageFree(desk->wallpaper);
		desk->wallpaper = image;
	}
	desk->appearance = next;
	desk->dirty = 1;
	return (1);
}

de_desktop_t *
de_desktop_create(
    sprot_connection_t *connection, uint32_t width, uint32_t height)
{
	libg_style_t style;
	struct de_desktop *desk;

	if (connection == NULL || width == 0 || height == 0) {
		errno = EINVAL;
		return (NULL);
	}
	desk = (struct de_desktop *)calloc(1, sizeof(*desk));
	if (desk == NULL) {
		return (NULL);
	}
	desk->programs.handle = -1;
	desk->appearance_handle = -1;
	desk->appearance_generation = ~0ULL;
	desktopAppearanceDefault(&desk->appearance);
	desk->connection = connection;
	desk->width = width;
	desk->height = height;
	desk->drag_index = -1;
	desk->menu_target_idx = -1;
	desk->dialog_target_idx = -1;
	desk->surface = sprot_create_surface(connection, width, height);
	if (desk->surface == NULL) {
		free(desk);
		return (NULL);
	}
	if (sprot_surface_id(desk->surface) == 0 ||
	    sprot_set_role(
		desk->surface, SPROT_SURFACE_ROLE_DESKTOP, 0, 0, 0) != 0) {
		sprot_destroy_surface(desk->surface);
		free(desk);
		return (NULL);
	}
	libgDefaultStyle(&style);
	style.background = 0xff000000U | DESKTOP_BACKGROUND_DEFAULT;
	if (libgCreateForTarget(sprot_surface_pixels(desk->surface), width,
		height, sprot_surface_stride(desk->surface), desktop_present,
		desk->surface, &style, &desk->ui) != LIBG_OK) {
		sprot_destroy_surface(desk->surface);
		free(desk);
		return (NULL);
	}
	if (desktopStoreOpen(&desk->programs, DESKTOP_STORE_PROGRAMS) != 0 ||
	    programs_load(desk) != 0) {
		fprintf(stderr, "de: cannot load desktop programs: %s\n",
		    strerror(errno));
	}
	(void)desktop_appearance_refresh(desk);
	desk->dirty = 1;
	return (desk);
}

int
de_desktop_resize(de_desktop_t *desk, uint32_t width, uint32_t height)
{
	desktop_item_t *item;
	int32_t x, y;
	int i;

	if (desk == NULL || width == 0 || height == 0) {
		errno = EINVAL;
		return (-1);
	}
	if (width == desk->width && height == desk->height) {
		return (0);
	}
	if (sprot_resize_surface(desk->surface, width, height) != 0 ||
	    libgResizeTarget(desk->ui, sprot_surface_pixels(desk->surface),
		width, height,
		sprot_surface_stride(desk->surface)) != LIBG_OK) {
		return (-1);
	}
	desk->width = width;
	desk->height = height;
	desk->dragging = 0;
	desk->drag_index = -1;
	desk->menu_open = 0;
	for (i = 0; i < desk->item_count; i++) {
		item = &desk->items[i];
		if (item->x < 0 || item->y < 0 ||
		    item->x + DESKTOP_CELL_W > (int32_t)width ||
		    item->y + DESKTOP_CELL_H > (int32_t)height) {
			desktop_find_free_cell(desk, i, &x, &y);
			item->x = x;
			item->y = y;
		}
	}
	desk->dirty = 1;
	return (0);
}

void
de_desktop_destroy(de_desktop_t *desk)
{
	int i;

	if (desk == NULL) {
		return;
	}
	for (i = 0; i < desk->item_count; i++) {
		if (desk->items[i].image != NULL) {
			libgImageFree(desk->items[i].image);
			desk->items[i].image = NULL;
		}
	}
	free(desk->items);
	desktopStoreClose(&desk->programs);
	libgImageFree(desk->wallpaper);
	if (desk->appearance_handle >= 0) {
		(void)regClose(desk->appearance_handle);
	}
	if (desk->ui != NULL) {
		libgDestroy(desk->ui);
		desk->ui = NULL;
	}
	if (desk->surface != NULL) {
		sprot_destroy_surface(desk->surface);
		desk->surface = NULL;
	}
	free(desk);
}

sprot_surface_t *
de_desktop_surface(de_desktop_t *desk)
{
	if (desk == NULL) {
		return (NULL);
	}
	return (desk->surface);
}

int
de_desktop_dirty(de_desktop_t *desk)
{
	if (desk == NULL) {
		return (0);
	}
	return (desk->dirty || desk->repaint);
}

/* The screen rectangle one cell occupies, before it is clipped. */
static void
desktop_cell_rect(const desktop_item_t *item, libg_rect_t *out)
{
	out->x = item->x;
	out->y = item->y;
	out->width = DESKTOP_CELL_W;
	out->height = DESKTOP_CELL_H;
}

/*
 * Declares one cell as needing to be painted again.  Nothing is drawn here:
 * this only grows the region that the next frame has to repaint, which is what
 * turns "an icon is highlighted" into "one cell is damaged" instead of "the
 * whole desktop is damaged".
 */
static void
desktop_touch_item(struct de_desktop *desk, const desktop_item_t *item)
{
	libg_rect_t cell;

	if (desk == NULL || desk->ui == NULL || item == NULL) {
		return;
	}
	desktop_cell_rect(item, &cell);
	libgInvalidateRect(desk->ui, cell);
	desk->repaint = 1;
}

int
de_desktop_handle_event(de_desktop_t *desk, const sprot_event_t *event)
{
	struct api_timeinfo ti;
	struct srapi_input_event ui_ev;
	desktop_item_t *item;
	uint64_t now_ms;
	int32_t mx, my, dx, dy, col, row, tx, ty;
	int hit_idx, i;

	if (desk == NULL || event == NULL) {
		return (0);
	}
	now_ms = 0;
	memset(&ti, 0, sizeof(ti));
	if (sysTimeInfo(&ti) == 0) {
		now_ms = ti.uptime_sec * 1000 + ti.uptime_nsec / 1000000;
	}

	if (desk->ui != NULL) {
		memset(&ui_ev, 0, sizeof(ui_ev));
		if (event->kind == SPROT_EVENT_POINTER_MOTION ||
		    event->kind == SPROT_EVENT_POINTER_ENTER) {
			ui_ev.type = SRAPI_INPUT_MOUSE;
			ui_ev.flags = SRAPI_MOUSE_MOVE | SRAPI_MOUSE_ABSOLUTE;
			ui_ev.x = event->u.pointer_motion.x;
			ui_ev.y = event->u.pointer_motion.y;
			(void)libgHandleInput(desk->ui, &ui_ev);
		} else if (event->kind == SPROT_EVENT_POINTER_BUTTON) {
			ui_ev.type = SRAPI_INPUT_MOUSE;
			ui_ev.flags = SRAPI_MOUSE_BUTTON | SRAPI_MOUSE_ABSOLUTE;
			ui_ev.x = desk->mouse_x;
			ui_ev.y = desk->mouse_y;
			if (event->u.pointer_button.button ==
			    SRAPI_MOUSE_LEFT) {
				if (event->u.pointer_button.state ==
				    SPROT_BUTTON_STATE_PRESSED) {
					ui_ev.buttons |= SRAPI_MOUSE_LEFT;
				}
			}
			(void)libgHandleInput(desk->ui, &ui_ev);
		} else if (event->kind == SPROT_EVENT_TEXT) {
			(void)libgHandleText(desk->ui, event->u.text.utf8,
			    event->u.text.length);
			desk->dirty = 1;
			return (1);
		} else if (event->kind == SPROT_EVENT_KEY) {
			ui_ev.type = SRAPI_INPUT_KEYBOARD;
			ui_ev.flags =
			    event->u.key.state == SPROT_KEY_STATE_PRESSED
			    ? SRAPI_KEY_PRESS
			    : SRAPI_KEY_RELEASE;
			ui_ev.key = event->u.key.scancode;
			ui_ev.mods = event->u.key.modifiers;
			(void)libgHandleInput(desk->ui, &ui_ev);
			if (desk->dialog_open) {
				desk->dirty = 1;
				return (1);
			}
		}
	}

	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER) {
		mx = event->u.pointer_motion.x;
		my = event->u.pointer_motion.y;
		desk->mouse_x = mx;
		desk->mouse_y = my;
		/*
		 * The menu and the dialog highlight the entry under the pointer,
		 * so while either is open the pointer moving over it does change
		 * its pixels - but only inside its own rectangle.
		 */
		if (desk->menu_open) {
			libg_rect_t mrect;

			mrect.x = desk->menu_x;
			mrect.y = desk->menu_y;
			mrect.width = DE_MENU_W;
			mrect.height = DE_MENU_H;
			libgInvalidateRect(desk->ui, mrect);
			desk->repaint = 1;
		}
		if (desk->dialog_open) {
			libg_rect_t drect;

			drect.x = ((int32_t)desk->width - DE_DLG_W) / 2;
			drect.y = ((int32_t)desk->height - DE_DLG_H) / 2;
			drect.width = DE_DLG_W;
			drect.height = DE_DLG_H;
			libgInvalidateRect(desk->ui, drect);
			desk->repaint = 1;
		}
		if (desk->dragging && desk->drag_index >= 0 &&
		    desk->drag_index < desk->item_count) {
			item = &desk->items[desk->drag_index];
			dx = mx - desk->drag_offset_x;
			dy = my - desk->drag_offset_y;
			if (dx < 4) {
				dx = 4;
			}
			if (dx + DESKTOP_CELL_W > (int32_t)desk->width - 4) {
				dx = (int32_t)desk->width - DESKTOP_CELL_W - 4;
			}
			if (dy < 4) {
				dy = 4;
			}
			if (dy + DESKTOP_CELL_H > (int32_t)desk->height - 4) {
				dy = (int32_t)desk->height - DESKTOP_CELL_H - 4;
			}
			if (item->x != dx || item->y != dy) {
				desktop_touch_item(desk, item);
				item->x = dx;
				item->y = dy;
				desktop_touch_item(desk, item);
			}
			return (1);
		}
		hit_idx = -1;
		for (i = 0; i < desk->item_count; i++) {
			item = &desk->items[i];
			if (mx >= item->x && mx < item->x + DESKTOP_CELL_W &&
			    my >= item->y && my < item->y + DESKTOP_CELL_H) {
				hit_idx = i;
				break;
			}
		}
		for (i = 0; i < desk->item_count; i++) {
			item = &desk->items[i];
			if (item->hovered != (i == hit_idx)) {
				item->hovered = (i == hit_idx);
				desktop_touch_item(desk, item);
			}
		}
		return (0);
	}

	if (event->kind == SPROT_EVENT_POINTER_BUTTON) {
		mx = desk->mouse_x;
		my = desk->mouse_y;

		if (desk->dialog_open) {
			if (event->u.pointer_button.state ==
			    SPROT_BUTTON_STATE_PRESSED) {
				int32_t dw, dh, dx0, dy0;

				dw = DE_DLG_W;
				dh = DE_DLG_H;
				dx0 = ((int32_t)desk->width - dw) / 2;
				dy0 = ((int32_t)desk->height - dh) / 2;
				if (mx < dx0 || mx >= dx0 + dw || my < dy0 ||
				    my >= dy0 + dh) {
					desk->dialog_open = 0;
					desk->dirty = 1;
					return (1);
				}
			}
			desk->dirty = 1;
			return (1);
		}

		if (desk->menu_open) {
			if (event->u.pointer_button.state ==
			    SPROT_BUTTON_STATE_PRESSED) {
				if (mx >= desk->menu_x &&
				    mx < desk->menu_x + DE_MENU_W &&
				    my >= desk->menu_y &&
				    my < desk->menu_y + DE_MENU_H) {
					if (my < desk->menu_y + 32) {
						desktop_delete_item(desk,
						    desk->menu_target_idx);
					} else {
						desk->dialog_open = 1;
						desk->dialog_target_idx =
						    desk->menu_target_idx;
						if (desk->dialog_target_idx >=
							0 &&
						    desk->dialog_target_idx <
							desk->item_count) {
							(void)strncpy(
							    desk->dialog_buf,
							    desk->items
								[desk->dialog_target_idx]
								    .program
								    .icon,
							    sizeof(
								desk->dialog_buf) -
								1);
						} else {
							desk->dialog_buf[0] =
							    '\0';
						}
					}
					desk->menu_open = 0;
					desk->dirty = 1;
					return (1);
				}
				desk->menu_open = 0;
				desk->dirty = 1;
			}
		}

		if (event->u.pointer_button.button == SRAPI_MOUSE_RIGHT) {
			if (event->u.pointer_button.state ==
			    SPROT_BUTTON_STATE_PRESSED) {
				hit_idx = -1;
				for (i = 0; i < desk->item_count; i++) {
					item = &desk->items[i];
					if (mx >= item->x &&
					    mx < item->x + DESKTOP_CELL_W &&
					    my >= item->y &&
					    my < item->y + DESKTOP_CELL_H) {
						hit_idx = i;
						break;
					}
				}
				if (hit_idx >= 0) {
					desk->menu_open = 1;
					desk->menu_target_idx = hit_idx;
					desk->menu_x = mx;
					desk->menu_y = my;
					if (desk->menu_x + DE_MENU_W >
					    (int32_t)desk->width - 8) {
						desk->menu_x =
						    (int32_t)desk->width -
						    DE_MENU_W - 8;
					}
					if (desk->menu_y + DE_MENU_H >
					    (int32_t)desk->height - 8) {
						desk->menu_y =
						    (int32_t)desk->height -
						    DE_MENU_H - 8;
					}
					for (i = 0; i < desk->item_count; i++) {
						if (desk->items[i].selected ==
						    (i == hit_idx)) {
							continue;
						}
						desk->items[i].selected =
						    (i == hit_idx);
						desktop_touch_item(
						    desk, &desk->items[i]);
					}
					/* The menu is drawn over the cells. */
					desk->dirty = 1;
					return (1);
				} else {
					if (desk->menu_open) {
						desk->menu_open = 0;
						desk->dirty = 1;
					}
				}
			}
			return (0);
		}

		if (event->u.pointer_button.button == SRAPI_MOUSE_LEFT) {
			if (event->u.pointer_button.state ==
			    SPROT_BUTTON_STATE_PRESSED) {
				hit_idx = -1;
				for (i = 0; i < desk->item_count; i++) {
					item = &desk->items[i];
					if (item->hovered) {
						hit_idx = i;
						break;
					}
				}
				if (hit_idx >= 0) {
					item = &desk->items[hit_idx];
					if (now_ms != 0 &&
					    item->last_click_ms != 0 &&
					    now_ms - item->last_click_ms <=
						DE_DOUBLE_CLICK_MS) {
						desk->launch = item->program;
						desk->launch_pending = 1;
						item->clicks = 0;
						item->last_click_ms = 0;
					} else {
						item->clicks = 1;
						item->last_click_ms = now_ms;
						desk->dragging = 1;
						desk->drag_index = hit_idx;
						desk->drag_start_x = item->x;
						desk->drag_start_y = item->y;
						desk->drag_offset_x =
						    desk->mouse_x - item->x;
						desk->drag_offset_y =
						    desk->mouse_y - item->y;
					}
					for (i = 0; i < desk->item_count; i++) {
						if (desk->items[i].selected ==
						    (i == hit_idx)) {
							continue;
						}
						desk->items[i].selected =
						    (i == hit_idx);
						desktop_touch_item(
						    desk, &desk->items[i]);
					}
					return (1);
				}
				for (i = 0; i < desk->item_count; i++) {
					if (desk->items[i].selected) {
						desk->items[i].selected = 0;
						desktop_touch_item(
						    desk, &desk->items[i]);
					}
				}
				return (1);
			} else {
				if (desk->dragging && desk->drag_index >= 0 &&
				    desk->drag_index < desk->item_count) {
					item = &desk->items[desk->drag_index];
					col = (item->x - DESKTOP_GRID_X +
						  DESKTOP_STEP_X / 2) /
					    DESKTOP_STEP_X;
					row = (item->y - DESKTOP_GRID_Y +
						  DESKTOP_STEP_Y / 2) /
					    DESKTOP_STEP_Y;
					if (col < 0) {
						col = 0;
					}
					if (row < 0) {
						row = 0;
					}
					tx = DESKTOP_GRID_X +
					    col * DESKTOP_STEP_X;
					ty = DESKTOP_GRID_Y +
					    row * DESKTOP_STEP_Y;
					if (tx + DESKTOP_CELL_W >
					    (int32_t)desk->width) {
						tx = (int32_t)desk->width -
						    DESKTOP_CELL_W - 4;
					}
					if (ty + DESKTOP_CELL_H >
					    (int32_t)desk->height) {
						ty = (int32_t)desk->height -
						    DESKTOP_CELL_H - 4;
					}
					if (!desktop_cell_occupied(desk, tx, ty,
						desk->drag_index)) {
						item->x = tx;
						item->y = ty;
					} else {
						item->x = desk->drag_start_x;
						item->y = desk->drag_start_y;
					}
					item->custom_pos = 1;
					layout_save_item(desk, item);
					desk->dragging = 0;
					desk->drag_index = -1;
					desktop_touch_item(desk, item);
					return (1);
				}
				desk->dragging = 0;
				desk->drag_index = -1;
			}
		}
	}
	return (0);
}

void
de_desktop_render(de_desktop_t *desk)
{
	libg_rect_t rect, mrect, item_rect, drect,
	    in_rect, btn_rect;
	desktop_item_t *item;
	uint32_t state;
	int i;

	if (desk == NULL || desk->ui == NULL || !de_desktop_dirty(desk)) {
		return;
	}
	(void)libgBeginOverlay(desk->ui);
	if (desk->dirty) {
		/* Something structural: the whole desktop is drawn again. */
		desk->dirty = 0;
		libgInvalidateAll(desk->ui);
	}
	desk->repaint = 0;
	/*
	 * The popup menu and the dialog float above the cells, so when either is
	 * open its rectangle is part of what has to be painted - and, because it
	 * is only as large as itself, everything else on the desktop stays as it
	 * is.
	 */
	if (desk->menu_open) {
		mrect.x = desk->menu_x;
		mrect.y = desk->menu_y;
		mrect.width = DE_MENU_W;
		mrect.height = DE_MENU_H;
		libgInvalidateRect(desk->ui, mrect);
	}
	if (desk->dialog_open) {
		drect.x = ((int32_t)desk->width - DE_DLG_W) / 2;
		drect.y = ((int32_t)desk->height - DE_DLG_H) / 2;
		drect.width = DE_DLG_W;
		drect.height = DE_DLG_H;
		libgInvalidateRect(desk->ui, drect);
	}

	/*
	 * Only what changed is erased; the cells that are the same as before are
	 * not touched at all, neither erased nor redrawn.
	 */
	libgSetClip(desk->ui, libgInvalidRect(desk->ui));
	desktopBackgroundDraw(desk->ui, &desk->appearance, desk->wallpaper,
	    (libg_rect_t){0, 0, (int32_t)desk->width, (int32_t)desk->height});
	for (i = 0; i < desk->item_count; i++) {
		item = &desk->items[i];
		rect.x = item->x;
		rect.y = item->y;
		rect.width = DESKTOP_CELL_W;
		rect.height = DESKTOP_CELL_H;
		if (!libgNeedsPaint(desk->ui, rect)) {
			continue;
		}
		desktopItemDraw(desk->ui, item, rect);
	}

	if (desk->menu_open) {
		libgFillRoundRect(desk->ui, mrect, 8, 0xf020242cU);
		libgStrokeRoundRect(desk->ui, mrect, 8, 0xff3b4252U);

		item_rect.x = desk->menu_x + 4;
		item_rect.y = desk->menu_y + 4;
		item_rect.width = DE_MENU_W - 8;
		item_rect.height = 24;
		if (desk->mouse_x >= item_rect.x &&
		    desk->mouse_x < item_rect.x + item_rect.width &&
		    desk->mouse_y >= item_rect.y &&
		    desk->mouse_y < item_rect.y + item_rect.height) {
			libgFillRoundRect(desk->ui, item_rect, 4, 0x40e06c75U);
		}
		libgText(desk->ui, item_rect.x + 8, item_rect.y + 5, "Delete",
		    0xffe06c75U);

		item_rect.y += 28;
		if (desk->mouse_x >= item_rect.x &&
		    desk->mouse_x < item_rect.x + item_rect.width &&
		    desk->mouse_y >= item_rect.y &&
		    desk->mouse_y < item_rect.y + item_rect.height) {
			libgFillRoundRect(desk->ui, item_rect, 4, 0x400078d4U);
		}
		libgText(desk->ui, item_rect.x + 8, item_rect.y + 5,
		    "Change ICO", 0xffffffffU);
	}

	if (desk->dialog_open) {
		libgFillRoundRect(desk->ui, drect, 10, 0xf81c2028U);
		libgStrokeRoundRect(desk->ui, drect, 10, 0xff0078d4U);

		libgText(desk->ui, drect.x + 16, drect.y + 14,
		    "Change Icon Path (.svg / .png):", 0xffffffffU);

		in_rect.x = drect.x + 16;
		in_rect.y = drect.y + 42;
		in_rect.width = DE_DLG_W - 32;
		in_rect.height = 28;
		state = libgTextField(desk->ui, 999, in_rect, desk->dialog_buf,
		    sizeof(desk->dialog_buf));

		btn_rect.x = drect.x + DE_DLG_W - 90;
		btn_rect.y = drect.y + 80;
		btn_rect.width = 74;
		btn_rect.height = 26;
		state = libgButton(desk->ui, 1000, btn_rect, "Apply");
		if ((state & LIBG_WIDGET_CLICKED) != 0) {
			if (desk->dialog_target_idx >= 0 &&
			    desk->dialog_target_idx < desk->item_count) {
				desktop_record_t changed;

				item = &desk->items[desk->dialog_target_idx];
				changed = item->program;
				snprintf(changed.icon, sizeof(changed.icon),
				    "%s", desk->dialog_buf);
				if (desktopStoreSave(
					&desk->programs, &changed) == 0) {
					item->program = changed;
					desktopItemImageLoad(item);
				} else {
					fprintf(stderr,
					    "de: cannot change icon: %s\n",
					    strerror(errno));
				}
			}
			desk->dialog_open = 0;
			desk->dirty = 1;
		}

		btn_rect.x = drect.x + DE_DLG_W - 172;
		state = libgButton(desk->ui, 1001, btn_rect, "Cancel");
		if ((state & LIBG_WIDGET_CLICKED) != 0) {
			desk->dialog_open = 0;
			desk->dirty = 1;
		}
	}

	libgClearClip(desk->ui);
	(void)libgPresent(desk->ui);
}

int
de_desktop_take_launch(de_desktop_t *desk, desktop_record_t *out)
{
	if (desk == NULL || out == NULL || !desk->launch_pending) {
		return (0);
	}
	*out = desk->launch;
	desk->launch_pending = 0;
	memset(&desk->launch, 0, sizeof(desk->launch));
	return (1);
}

int
de_desktop_programs(de_desktop_t *desk)
{
	if (desk == NULL) {
		return (0);
	}
	return (desk->item_count);
}

const char *
de_desktop_program_name(de_desktop_t *desk, int idx)
{
	if (desk == NULL || idx < 0 || idx >= desk->item_count) {
		return ("");
	}
	return (desk->items[idx].program.name);
}

const char *
de_desktop_program_path(de_desktop_t *desk, int idx)
{
	if (desk == NULL || idx < 0 || idx >= desk->item_count) {
		return ("");
	}
	return (desk->items[idx].program.path);
}

void
de_desktop_program_icon(
    de_desktop_t *desk, int idx, libg_context_t *ui, libg_rect_t rect)
{
	if (desk == NULL || ui == NULL || idx < 0 || idx >= desk->item_count) {
		return;
	}
	desktopItemIconDraw(ui, &desk->items[idx], rect);
}

const desktop_record_t *
de_desktop_program(de_desktop_t *desk, int index)
{
	if (desk == NULL || index < 0 || index >= desk->item_count) {
		return (NULL);
	}
	return (&desk->items[index].program);
}

int
de_desktop_refresh(de_desktop_t *desk)
{
	int result, appearance_changed;

	if (desk == NULL) {
		return (0);
	}
	appearance_changed = desktop_appearance_refresh(desk);
	if (desk->dragging) {
		return (0);
	}
	if (desk->programs.handle < 0) {
		if (desktopStoreOpen(&desk->programs, DESKTOP_STORE_PROGRAMS) !=
		    0) {
			return (-1);
		}
	} else if ((result = desktopStoreRefresh(&desk->programs)) < 0) {
		return (-1);
	}
	if (desk->programs_loaded &&
	    desk->program_generation == desk->programs.generation) {
		return (appearance_changed > 0 ? 1 : 0);
	}
	return (programs_load(desk) == 0 ? 1 : -1);
}
