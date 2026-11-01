/* !DEFINES!
$define %type fm_view_t as owned file-manager view in a borrowed GUI context
$define %type fm_view_options_t as browsing and item-selection settings
$define %type fm_present_fn as borrowed window target presentation callback
$define %func fmViewOptionsInit as procedure with args options, mode
$define %func fmViewCreate as function with args context, options, out view
$define %func fmViewEvent as function with args view, event
$define %func fmViewDraw as function with args view
$define %func fmViewNeedsPaint as function with args view
$define %func fmViewPoll as function with args view, path, capacity
$define %func fmViewDestroy as procedure with args view
$define %func fmViewCreateForTarget as function with args pixels, width,
    height, stride, present, userdata, options, out view
$define %func fmViewResizeTarget as function with args view, pixels, width,
    height, stride
*/
/* !SPACE!
$space %export fm_view_t, fm_view_options_t
$space %export fm_present_fn, fmViewCreateForTarget, fmViewResizeTarget
$space %export fmViewOptionsInit, fmViewCreate, fmViewEvent, fmViewDraw
$space %export fmViewNeedsPaint, fmViewPoll, fmViewDestroy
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

#ifndef LIBFM_H
#define LIBFM_H

#include <stddef.h>
#include <stdint.h>
#include <sprot/client.h>

typedef struct libg_context libg_context_t;
typedef struct fm_app fm_view_t;
struct srapi_region;
typedef int (*fm_present_fn)(void *, const struct srapi_region *);

#define FM_VIEW_BROWSE 0
#define FM_VIEW_OPEN 1
#define FM_VIEW_SAVE 2
#define FM_VIEW_DIRECTORY 3
#define FM_VIEW_CONFIRM_REPLACE 1u
#define FM_VIEW_SHOW_HIDDEN 2u
#define FM_VIEW_PENDING 0
#define FM_VIEW_ACCEPTED 1
#define FM_VIEW_CANCELLED 2
#define FM_VIEW_PATH_MAX 512

#define FM_API __attribute__((visibility("default")))

typedef struct fm_view_options {
	const char *title, *initial_path, *default_name;
	const char *patterns, *filter_name, *default_extension;
	uint32_t flags;
	int mode;
} fm_view_options_t;

FM_API void
fmViewOptionsInit(fm_view_options_t *options, int mode);
FM_API int
fmViewCreate(
    libg_context_t *context, const fm_view_options_t *options, fm_view_t **out);
/* Standalone hosts lend window pixels; the view owns its GUI context. */
FM_API int
fmViewCreateForTarget(void *pixels, uint32_t width, uint32_t height,
    uint32_t stride, fm_present_fn present, void *userdata,
    const fm_view_options_t *options, fm_view_t **out);
FM_API int
fmViewResizeTarget(fm_view_t *view, void *pixels, uint32_t width,
    uint32_t height, uint32_t stride);
FM_API int
fmViewEvent(fm_view_t *view, const sprot_event_t *event);
/* The context and its target stay owned by the caller until destroy. */
FM_API int
fmViewDraw(fm_view_t *view);
FM_API int
fmViewNeedsPaint(const fm_view_t *view);
FM_API int
fmViewPoll(fm_view_t *view, char *path, size_t capacity);
FM_API void
fmViewDestroy(fm_view_t *view);

#endif
