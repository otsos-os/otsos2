/* !DEFINES!

$define %type fm_entry as one directory row (name, size, type, mode, mtime)
$define %type fm_sort_key as the column the listing is ordered by

$define %func fm_model_free as procedure with args fm_app *
$define %func fm_model_load as function with args fm_app *, const char *
$define %func fm_model_sort as procedure with args fm_app *
$define %func fm_model_select as procedure with args fm_app *, int
$define %func fm_model_visible_rows as function with args const fm_app *
$define %func fm_model_clamp_scroll as procedure with args fm_app *
$define %func fm_model_scroll_rows as procedure with args fm_app *, int32_t
$define %func fm_model_ensure_visible as procedure with args fm_app *, int
$define %func fm_model_row_at as function with args const fm_app *, int32_t,
    int32_t
$define %func fm_model_dirs_reload as function with args fm_app *
$define %func fm_entry_compare as function with args app, left, right
$define %func fm_model_read_dir as function with args fm_app *, const char *

*/

/* !SPACE!

$space %export fm_model_free, fm_model_load, fm_model_sort, fm_model_select
$space %export fm_model_visible_rows, fm_model_clamp_scroll
$space %export fm_model_scroll_rows, fm_model_ensure_visible, fm_model_row_at
$space %export fm_model_dirs_reload
$space %internal fm_entry_compare, fm_model_read_dir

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
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "fm_internal.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
fm_entry_compare(const fm_app_t *app, const fm_entry_t *a, const fm_entry_t *b)
{
	int order;

	if (a->type == API_FS_TYPE_DIR && b->type != API_FS_TYPE_DIR) {
		return (-1);
	}
	if (a->type != API_FS_TYPE_DIR && b->type == API_FS_TYPE_DIR) {
		return (1);
	}
	order = 0;
	{
		switch (app->sort_key) {
		case FM_SORT_SIZE:
			if (a->size < b->size) {
				order = -1;
			} else if (a->size > b->size) {
				order = 1;
			}
			break;
		case FM_SORT_TIME:
			if (a->mtime < b->mtime) {
				order = -1;
			} else if (a->mtime > b->mtime) {
				order = 1;
			}
			break;
		case FM_SORT_TYPE:
			order = strcmp(fm_type_label(a), fm_type_label(b));
			break;
		case FM_SORT_NAME:
		default:
			break;
		}
	}
	if (order == 0) {
		order = strcasecmp(a->name, b->name);
	}
	if (app->sort_desc != 0) {
		order = -order;
	}
	return (order);
}

void
fm_model_sort(fm_app_t *app)
{
	fm_entry_t entry;
	int i, j, gap;
	char selected[FM_NAME_MAX];

	if (app == NULL || app->entry_count < 2) {
		return;
	}
	selected[0] = '\0';
	if (app->selected >= 0 && app->selected < app->entry_count) {
		snprintf(selected, sizeof(selected), "%s",
		    app->entries[app->selected].name);
	}
	/* Each view supplies its own sort state. */
	for (gap = app->entry_count / 2; gap > 0; gap /= 2) {
		for (i = gap; i < app->entry_count; i++) {
			entry = app->entries[i];
			for (j = i; j >= gap &&
			    fm_entry_compare(
				app, &app->entries[j - gap], &entry) > 0;
			    j -= gap) {
				app->entries[j] = app->entries[j - gap];
			}
			app->entries[j] = entry;
		}
	}
	for (i = 0; selected[0] != '\0' && i < app->entry_count; i++) {
		if (strcmp(selected, app->entries[i].name) == 0) {
			fm_model_select(app, i);
			break;
		}
	}
	app->hovered = app->last_click_index = -1;
}

void
fm_model_free(fm_app_t *app)
{
	if (app == NULL) {
		return;
	}
	free(app->entries);
	app->entries = NULL;
	app->entry_count = 0;
	app->entry_cap = 0;
}

static int
fm_model_read_dir(fm_app_t *app, const char *path)
{
	struct api_dirent batch[FM_DIRENT_BATCH];
	struct api_fs_stat st;
	fm_entry_t *entry;
	fm_entry_t *grown;
	char full[FM_PATH_MAX];
	uint32_t offset;
	int cap, got, i;

	app->entry_count = 0;
	offset = 0;
	for (;;) {
		got = fsListdirAt(path, offset, batch, FM_DIRENT_BATCH);
		if (got < 0) {
			return (-1);
		}
		if (got == 0) {
			break;
		}
		for (i = 0; i < got; i++) {
			if (strcmp(batch[i].name, ".") == 0 ||
			    strcmp(batch[i].name, "..") == 0) {
				continue;
			}
			if (app->entry_count >= FM_MAX_ENTRIES) {
				break;
			}
			if (app->entry_count >= app->entry_cap) {
				cap = app->entry_cap == 0 ? 32
							  : app->entry_cap * 2;
				if (cap > FM_MAX_ENTRIES) {
					cap = FM_MAX_ENTRIES;
				}
				grown = (fm_entry_t *)realloc(app->entries,
				    (size_t)cap * sizeof(fm_entry_t));
				if (grown == NULL) {
					return (-1);
				}
				app->entries = grown;
				app->entry_cap = cap;
			}
			entry = &app->entries[app->entry_count];
			memset(entry, 0, sizeof(*entry));
			(void)snprintf(entry->name, sizeof(entry->name), "%s",
			    batch[i].name);
			entry->type = batch[i].type;
			if (fm_path_join(
				full, sizeof(full), path, entry->name) == 0 &&
			    fsStat(full, &st, 0) == 0) {
				entry->size = st.size;
				entry->mtime = st.mtime;
				entry->mode = st.mode;
				if (st.type != 0) {
					entry->type = (uint8_t)st.type;
				}
			}
			if (fm_picker_matches(app, entry->name, entry->type)) {
				app->entry_count++;
			}
		}
		offset += (uint32_t)got;
		if ((int)got < FM_DIRENT_BATCH ||
		    app->entry_count >= FM_MAX_ENTRIES) {
			break;
		}
	}
	return (app->entry_count);
}

int
fm_model_load(fm_app_t *app, const char *path)
{
	fm_entry_t *previous;
	int count, capacity, selected, hovered;
	int32_t scroll;

	if (app == NULL || path == NULL) {
		errno = EINVAL;
		return (-1);
	}
	previous = app->entries;
	count = app->entry_count;
	capacity = app->entry_cap;
	selected = app->selected;
	hovered = app->hovered;
	scroll = app->scroll_y;
	app->entries = NULL;
	app->entry_count = app->entry_cap = 0;
	if (fm_model_read_dir(app, path) < 0) {
		free(app->entries);
		app->entries = previous;
		app->entry_count = count;
		app->entry_cap = capacity;
		app->selected = selected;
		app->hovered = hovered;
		app->scroll_y = scroll;
		return (-1);
	}
	free(previous);
	app->selected = app->hovered = -1;
	app->scroll_y = 0;
	fm_model_sort(app);
	return (app->entry_count);
}

void
fm_model_select(fm_app_t *app, int index)
{
	if (app == NULL) {
		return;
	}
	if (index < 0 || index >= app->entry_count) {
		app->selected = -1;
	} else {
		app->selected = index;
	}
	fm_picker_selected(app);
}

int
fm_model_visible_rows(const fm_app_t *app)
{
	int32_t height;

	if (app == NULL || app->row_h <= 0) {
		return (0);
	}
	height = fm_ui_list_height(app);
	if (height <= 0) {
		return (0);
	}
	return ((int)(height / app->row_h));
}

void
fm_model_clamp_scroll(fm_app_t *app)
{
	int32_t content, visible, maximum;

	if (app == NULL) {
		return;
	}
	content = (int32_t)app->entry_count * app->row_h;
	visible = fm_ui_list_height(app);
	if (visible < 0) {
		visible = 0;
	}
	maximum = content - visible;
	if (maximum < 0) {
		maximum = 0;
	}
	if (app->scroll_y > maximum) {
		app->scroll_y = maximum;
	}
	if (app->scroll_y < 0) {
		app->scroll_y = 0;
	}
}

void
fm_model_scroll_rows(fm_app_t *app, int32_t rows)
{
	if (app == NULL || app->row_h <= 0) {
		return;
	}
	app->scroll_y += rows * app->row_h;
	fm_model_clamp_scroll(app);
	app->dirty = 1;
}

void
fm_model_ensure_visible(fm_app_t *app, int index)
{
	int32_t visible, top, bottom, row_top, row_bottom;

	if (app == NULL || app->row_h <= 0 || index < 0) {
		return;
	}
	visible = fm_ui_list_height(app);
	top = app->scroll_y;
	bottom = top + visible;
	row_top = (int32_t)index * app->row_h;
	row_bottom = row_top + app->row_h;
	if (row_top < top) {
		app->scroll_y = row_top;
	} else if (row_bottom > bottom) {
		app->scroll_y = row_bottom - visible;
	}
	fm_model_clamp_scroll(app);
}

int
fm_model_row_at(const fm_app_t *app, int32_t x, int32_t y)
{
	int32_t list_x, list_w, top, height;
	int first, offset, index;

	if (app == NULL || app->row_h <= 0) {
		return (-1);
	}
	list_x = fm_ui_sidebar_width(app);
	list_w = (int32_t)app->width - list_x - FM_SCROLLBAR_W;
	top = fm_ui_list_top();
	height = fm_ui_list_height(app);
	if (x < list_x || x >= list_x + list_w || y < top ||
	    y >= top + height) {
		return (-1);
	}
	first = app->scroll_y / app->row_h;
	offset = app->scroll_y % app->row_h;
	index = first + (y - top + offset) / app->row_h;
	if (index < 0 || index >= app->entry_count) {
		return (-1);
	}
	return (index);
}

int
fm_model_dirs_reload(fm_app_t *app)
{
	struct api_dirent batch[FM_DIRENT_BATCH];
	fm_dirref_t *dir;
	fm_dirref_t hold;
	uint32_t offset;
	int got, i, j;

	if (app == NULL) {
		errno = EINVAL;
		return (-1);
	}
	app->dir_count = 0;
	offset = 0;
	for (;;) {
		got = fsListdirAt("/", offset, batch, FM_DIRENT_BATCH);
		if (got < 0) {
			return (-1);
		}
		if (got == 0) {
			break;
		}
		for (i = 0; i < got; i++) {
			if (batch[i].type != API_FS_TYPE_DIR) {
				continue;
			}
			if (strcmp(batch[i].name, ".") == 0 ||
			    strcmp(batch[i].name, "..") == 0) {
				continue;
			}
			if (app->dir_count >= FM_MAX_DIRS) {
				break;
			}
			dir = &app->dirs[app->dir_count];
			memset(dir, 0, sizeof(*dir));
			(void)snprintf(
			    dir->name, sizeof(dir->name), "%s", batch[i].name);
			if (fm_path_join(dir->path, sizeof(dir->path), "/",
				dir->name) != 0) {
				continue;
			}
			app->dir_count++;
		}
		offset += (uint32_t)got;
		if ((int)got < FM_DIRENT_BATCH ||
		    app->dir_count >= FM_MAX_DIRS) {
			break;
		}
	}
	for (i = 1; i < app->dir_count; i++) {
		hold = app->dirs[i];
		j = i - 1;
		while (j >= 0 && strcasecmp(app->dirs[j].name, hold.name) > 0) {
			app->dirs[j + 1] = app->dirs[j];
			j--;
		}
		app->dirs[j + 1] = hold;
	}
	return (app->dir_count);
}
