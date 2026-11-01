/* !DEFINES!
$define %type de_tasks_t as process groups and numbered window selector
$define %func de_tasks_create as function with args sprot_connection_t *,
	sprot_surface_t *, de_desktop_t *, uint32_t, uint32_t
$define %func de_tasks_destroy as procedure with args de_tasks_t *
$define %func de_tasks_event as function with args de_tasks_t *, const
	sprot_event_t *
$define %func de_tasks_panel_event as procedure with args de_tasks_t *, const
	sprot_event_t *
$define %func de_tasks_draw_bar as procedure with args de_tasks_t *,
	libg_context_t *, libg_rect_t
$define %func de_tasks_poll as procedure with args de_tasks_t *, uint64_t
$define %func de_tasks_render as procedure with args de_tasks_t *
$define %func de_tasks_take_bar_dirty as function with args de_tasks_t *
$define %func de_tasks_dirty as function with args const de_tasks_t *
$define %func de_tasks_close_popup as procedure with args de_tasks_t *
$define %func de_tasks_resize as procedure with args de_tasks_t *, uint32_t,
	uint32_t
*/
/* !SPACE!
$space %export de_tasks_create
$space %export de_tasks_destroy
$space %export de_tasks_event
$space %export de_tasks_panel_event
$space %export de_tasks_draw_bar
$space %export de_tasks_poll
$space %export de_tasks_render
$space %export de_tasks_take_bar_dirty
$space %export de_tasks_dirty
$space %export de_tasks_close_popup
$space %export de_tasks_resize
*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#ifndef DE_TASKS_H
#define DE_TASKS_H

#include "desktop.h"

typedef struct de_tasks de_tasks_t;

de_tasks_t *
de_tasks_create(sprot_connection_t *connection, sprot_surface_t *panel,
    de_desktop_t *desk, uint32_t width, uint32_t height);
void
de_tasks_destroy(de_tasks_t *tasks);
int
de_tasks_event(de_tasks_t *tasks, const sprot_event_t *event);
void
de_tasks_panel_event(de_tasks_t *tasks, const sprot_event_t *event);
void
de_tasks_draw_bar(de_tasks_t *tasks, libg_context_t *context, libg_rect_t area);
void
de_tasks_poll(de_tasks_t *tasks, uint64_t now);
void
de_tasks_render(de_tasks_t *tasks);
int
de_tasks_take_bar_dirty(de_tasks_t *tasks);
int
de_tasks_dirty(const de_tasks_t *tasks);
void
de_tasks_close_popup(de_tasks_t *tasks);
void
de_tasks_resize(de_tasks_t *tasks, uint32_t width, uint32_t height);

#endif
