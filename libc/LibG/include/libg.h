/* !DEFINES!

$define %type struct libg_text_metrics as fields px, ascent, descent,
	line_height, cap_height, cell_w, row_height
$define %type libg_text_metrics_t as struct libg_text_metrics
$const LIBG_DEFAULT_MONOSPACE_FONT as installed static monospace fallback
$define %type struct libg_context as opaque record
$define %type libg_context_t as renderer, input and retained UI state
$define %type struct libg_image as opaque record
$define %type libg_image_t as struct libg_image
$define %type libg_present_fn as int (*)(void *, const struct srapi_region *)
$define %type struct libg_rect as fields x, y, width, height
$define %type libg_rect_t as struct libg_rect
$define %type struct libg_anim as fields from, to, current, start_ms,
	duration_ms, easing, active
$define %type libg_anim_t as struct libg_anim
$define %type struct libg_style as fields background, panel, panel_border, text,
	text_muted, control, control_hot, control_active, field, field_focus,
	accent, accent_hot, danger
$define %type libg_style_t as struct libg_style
$define %type struct libg_theme as fields layer, card, card_stroke, control,
	control_hot, control_pressed, control_disabled, text, text_secondary,
	text_disabled, accent, accent_text, stroke, focus, danger, success,
	acrylic, shadow, corner_control, corner_overlay, control_height,
	spacing, pad_button_x, pad_button_y
$define %type libg_theme_t as struct libg_theme
$define %type struct libg_thickness as fields left, top, right, bottom
$define %type libg_thickness_t as struct libg_thickness
$define %type struct libg_elem as opaque record
$define %type libg_elem_t as retained UI element
$define %type struct libg_window as opaque record
$define %type libg_window_t as registered Sprot window with its own UI context
$define %type libg_click_fn as void (*)(libg_elem_t *, void *)
$define %type struct libg_list_row as fields text, detail
$define %type libg_list_row_t as list title and secondary text
$define %type struct libg_list_model as fields rows, count, revision
$define %type libg_list_model_t as versioned application list snapshot
$define %type struct libg_binding as fields name, data, capacity, kind
$define %type libg_binding_t as named typed application data binding
$define %type struct libg_action as fields name, invoke
$define %type libg_action_t as named application event handler
$define %type libg_window_tick_fn as void (*)(libg_window_t *, uint64_t, void *)
$define %func libgDefaultStyle as procedure with args libg_style_t *
$define %func libgCreate as function with args srapi_device_t *, const
	libg_style_t *, libg_context_t **
$define %func libgCreateForImage as function with args srapi_image_t *, const
	libg_style_t *, libg_context_t **
$define %func libgCreateForTarget as function with args void *, uint32_t,
	uint32_t, uint32_t, libg_present_fn, void *, const libg_style_t *,
	libg_context_t **
$define %func libgResizeTarget as function with args libg_context_t *, void *,
	uint32_t, uint32_t, uint32_t
$define %func libgDestroy as procedure with args libg_context_t *
$define %func libgResetInput as procedure with args libg_context_t *
$define %func libgKeyCharacter as function with args uint32_t, uint32_t
$define %func libgBegin as function with args libg_context_t *, uint32_t
$define %func libgBeginOverlay as function with args libg_context_t *
$define %func libgHandleInput as function with args libg_context_t *, const
	struct srapi_input_event *
$define %func libgHandleText as function with args libg_context_t *, const
	char *, size_t
$define %func libgPresent as function with args libg_context_t *
$define %func libgWidth as function with args const libg_context_t *
$define %func libgHeight as function with args const libg_context_t *
$define %func libgSetStyle as procedure with args libg_context_t *, const
	libg_style_t *
$define %func libgGetStyle as procedure with args const libg_context_t *,
	libg_style_t *
$define %func libgMousePosition as procedure with args const libg_context_t *,
	int32_t *, int32_t *, uint32_t *
$define %func libgInvalidateAll as procedure with args libg_context_t *
$define %func libgValidate as procedure with args libg_context_t *
$define %func libgHostProcessInput as procedure with args libg_context_t *
$define %func libgInvalidateRect as procedure with args libg_context_t *,
	libg_rect_t
$define %func libgInvalidRect as function with args const libg_context_t *
$define %func libgClearInvalid as procedure with args libg_context_t *, uint32_t
$define %func libgNeedsPaint as function with args const libg_context_t *,
	libg_rect_t
$define %func libgRectIntersects as function with args libg_rect_t, libg_rect_t
$define %func libgRectContains as function with args libg_rect_t, int32_t,
	int32_t
$define %func libgFillRect as procedure with args libg_context_t *, libg_rect_t,
	uint32_t
$define %func libgStrokeRect as procedure with args libg_context_t *,
	libg_rect_t, uint32_t
$define %func libgStrokeRectWidth as procedure with args libg_context_t *,
	libg_rect_t, int32_t, uint32_t
$define %func libgLine as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, int32_t, uint32_t
$define %func libgFillCircle as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, uint32_t
$define %func libgStrokeCircle as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, uint32_t
$define %func libgSetClip as procedure with args libg_context_t *, libg_rect_t
$define %func libgGetClip as function with args const libg_context_t *,
	libg_rect_t *
$define %func libgClearClip as procedure with args libg_context_t *
$define %func libgSvgShape as procedure with args libg_context_t *, const
	svg_shape_t *, const double *
$define %func libgSvgDoc as procedure with args libg_context_t *, const
	svg_doc_t *, libg_rect_t
$define %func libgText as procedure with args libg_context_t *, int32_t,
	int32_t, const char *, uint32_t
$define %func libgTextPx as procedure with args libg_context_t *, int32_t,
	int32_t, const char *, uint32_t, int32_t
$define %func libgMeasureText as procedure with args libg_context_t *, const
	char *, int32_t, int32_t *, int32_t *
$define %func libgGlyphDraw as function with args libg_context_t *,
	const struct ttf_glyph *, int32_t, int32_t, uint32_t, uint32_t
$define %func libgTextMetrics as procedure with args libg_context_t *, int32_t,
	libg_text_metrics_t *
$define %func libgRowHeight as function with args libg_context_t *, int32_t
$define %func libgLineBoxHeight as function with args libg_context_t *, int32_t,
	int32_t
$define %func libgTextInRect as procedure with args libg_context_t *,
	libg_rect_t, const char *, uint32_t, int32_t
$define %func libgTextPair as procedure with args libg_context_t *, libg_rect_t,
	const char *, const char *, uint32_t, uint32_t, int32_t
$define %func libgSetFont as function with args libg_context_t *, const char *,
	int32_t
$define %func libgFontDefault as procedure with args const libg_context_t *,
	char *, size_t
$define %func libgFontSize as function with args const libg_context_t *
$define %func libgSetFontSize as procedure with args libg_context_t *, int32_t
$define %func libgSetMonospaceFont as function with args context, path, size
$define %func libgMonospaceFontSize as function with args context
$define %func libgSetMonospaceFontSize as procedure with args context, size
$define %func libgMonospaceFontRevision as function with args context
$define %func libgMonospaceText as procedure with args context, x, y, text,
	color
$define %func libgMonospaceTextPx as procedure with args context, x, y, text,
	color, size
$define %func libgMeasureMonospaceText as procedure with args context, text,
	size, width, height
$define %func libgMonospaceTextMetrics as procedure with args context, size,
	metrics
$define %func libgUtf8Decode as function with args const char *, uint32_t *
$define %func libgUtf8Encode as function with args uint32_t, char *
$define %func libgUtf8Prev as function with args const char *, size_t
$define %func libgPanel as procedure with args libg_context_t *, libg_rect_t
$define %func libgButton as function with args libg_context_t *, uint32_t,
	libg_rect_t, const char *
$define %func libgTextField as function with args libg_context_t *, uint32_t,
	libg_rect_t, char *, size_t
$define %func libgPasswordField as function with args libg_context_t *,
	uint32_t, libg_rect_t, char *, size_t
$define %func libgSlider as function with args libg_context_t *, uint32_t,
	libg_rect_t, int32_t, int32_t, int32_t *
$define %func libgScrollbar as function with args libg_context_t *, uint32_t,
	libg_rect_t, int, int32_t, int32_t, int32_t, int32_t *
$define %func libgScrollbarThickness as function with args void
$define %func libgAnimStart as procedure with args libg_anim_t *, int32_t,
	int32_t, uint32_t, uint32_t, uint64_t
$define %func libgAnimUpdate as function with args libg_anim_t *, uint64_t,
	int32_t *
$define %func libgLerp as function with args int32_t, int32_t, int32_t
$define %func libgBlendColor as function with args uint32_t, uint32_t, int32_t
$define %func libgImageProbe as function with args const void *, size_t
$define %func libgImageLoad as function with args const void *, size_t,
	libg_image_t **
$define %func libgImageLoadFile as function with args const char *, libg_image_t
	**
$define %func libgImageFree as procedure with args libg_image_t *
$define %func libgImageWidth as function with args const libg_image_t *
$define %func libgImageHeight as function with args const libg_image_t *
$define %func libgImageDraw as procedure with args libg_context_t *, const
	libg_image_t *, int32_t, int32_t
$define %func libgImageDrawScaled as procedure with args libg_context_t *, const
	libg_image_t *, libg_rect_t
$define %func libgImageDrawCover as procedure with args libg_context_t *, const
	libg_image_t *, libg_rect_t
$define %func libgImageStrerror as function with args int
$define %func libgThemeDark as procedure with args libg_theme_t *
$define %func libgThemeLight as procedure with args libg_theme_t *
$define %func libgSetTheme as procedure with args libg_context_t *, const
	libg_theme_t *
$define %func libgGetTheme as procedure with args const libg_context_t *,
	libg_theme_t *
$define %func libgFillRoundRect as procedure with args libg_context_t *,
	libg_rect_t, int32_t, uint32_t
$define %func libgStrokeRoundRect as procedure with args libg_context_t *,
	libg_rect_t, int32_t, uint32_t
$define %func libgElevation as procedure with args libg_context_t *,
	libg_rect_t, int32_t, int
$define %func libgAcrylic as procedure with args libg_context_t *, libg_rect_t,
	int32_t
$define %func libgFocusRing as procedure with args libg_context_t *,
	libg_rect_t, int32_t
$define %func libgTypeSize as function with args int
$define %func libgElemCreate as function with args libg_context_t *, int
$define %func libgElemDestroy as procedure with args libg_elem_t *
$define %func libgElemAddChild as procedure with args libg_elem_t *, libg_elem_t
	*
$define %func libgElemSetName as procedure with args libg_elem_t *, const char *
$define %func libgElemFind as function with args libg_elem_t *, const char *
$define %func libgElemSetText as procedure with args libg_elem_t *, const char *
$define %func libgElemTrySetText as function with args libg_elem_t *, const char
	*
$define %func libgElemText as function with args const libg_elem_t *
$define %func libgElemSetMargin as procedure with args libg_elem_t *,
	libg_thickness_t
$define %func libgElemSetPadding as procedure with args libg_elem_t *,
	libg_thickness_t
$define %func libgElemSetSize as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libgElemSetAlign as procedure with args libg_elem_t *, int, int
$define %func libgElemSetVisible as procedure with args libg_elem_t *, int
$define %func libgElemSetEnabled as procedure with args libg_elem_t *, int
$define %func libgElemEnabled as function with args const libg_elem_t *
$define %func libgElemVisible as function with args const libg_elem_t *
$define %func libgElemFocus as function with args libg_elem_t *
$define %func libgHostFocus as function with args const libg_context_t *
$define %func libgElemOnClick as procedure with args libg_elem_t *,
	libg_click_fn, void *
$define %func libgElemOnChange as procedure with args libg_elem_t *,
	libg_click_fn, void *
$define %func libgElemOnSubmit as procedure with args libg_elem_t *,
	libg_click_fn, void *
$define %type libg_paint_fn as application Canvas painter within its clip
$define %func libgCanvasOnPaint as procedure with args libg_elem_t *,
	libg_paint_fn, void *
$define %func libgElemSetMinSize as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libgTextBoxSetReadOnly as procedure with args libg_elem_t *, int
$define %func libgTextBoxSetMaxLength as procedure with args libg_elem_t *,
	size_t
$define %func libgTextBoxSelectAll as procedure with args libg_elem_t *
$define %func libgTextSetTone as procedure with args libg_elem_t *, int
$define %func libgElemSetSource as function with args libg_elem_t *, const char
	*
$define %func libgElemBounds as function with args const libg_elem_t *
$define %func libgStackSetOrient as procedure with args libg_elem_t *, int
$define %func libgStackSetSpacing as procedure with args libg_elem_t *, int32_t
$define %func libgGridSetColumns as procedure with args libg_elem_t *, int
$define %func libgGridSetRows as procedure with args libg_elem_t *, int
$define %func libgGridSetColumnSize as function with args libg_elem_t *, int,
	int32_t
$define %func libgGridSetRowSize as function with args libg_elem_t *, int,
	int32_t
$define %func libgGridPlace as procedure with args libg_elem_t *, int, int
$define %func libgDockSetSide as procedure with args libg_elem_t *, int
$define %func libgButtonSetStyle as procedure with args libg_elem_t *, int
$define %func libgSliderSetRange as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libgSliderValue as function with args const libg_elem_t *
$define %func libgSliderSetValue as procedure with args libg_elem_t *, int32_t
$define %func libgToggleChecked as function with args const libg_elem_t *
$define %func libgToggleSet as procedure with args libg_elem_t *, int
$define %func libgProgressSet as procedure with args libg_elem_t *, int32_t
$define %func libgListAdd as procedure with args libg_elem_t *, const char *
$define %func libgListSetRows as function with args libg_elem_t *, const
	libg_list_row_t *, size_t
$define %func libgListClear as procedure with args libg_elem_t *
$define %func libgListCount as function with args const libg_elem_t *
$define %func libgListText as function with args const libg_elem_t *, size_t
$define %func libgListSelected as function with args const libg_elem_t *
$define %func libgListSelect as procedure with args libg_elem_t *, int
$define %func libgListSetReorderable as function with args libg_elem_t *, int
$define %func libgListOnReorder as function with args libg_elem_t *,
	libg_click_fn, void *
$define %func libgListReorderIndices as function with args const libg_elem_t *,
	int *, int *
$define %func libgTabsSelect as procedure with args libg_elem_t *, int
$define %func libgTabsSelected as function with args const libg_elem_t *
$define %func libgHostSetRoot as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libgHostRoot as function with args const libg_context_t *
$define %func libgHostTick as procedure with args libg_context_t *
$define %func libgHostLayout as procedure with args libg_context_t *
$define %func libgLoadXml as function with args libg_context_t *, const char *,
	libg_elem_t **
$define %func libgLoadXmlFile as function with args libg_context_t *, const char
	*, libg_elem_t **
$define %func libgXmlBind as function with args libg_elem_t *, const
	libg_binding_t *, size_t, const libg_action_t *, size_t, void *
$define %func libgXmlRefresh as function with args libg_elem_t *
$define %func libgWindowOpen as function with args const char *, const char *,
	uint32_t, uint32_t, libg_window_t **
$define %func libgWindowContext as function with args const libg_window_t *
$define %func libgWindowRoot as function with args const libg_window_t *
$define %func libgWindowRun as function with args libg_window_t *,
	libg_window_tick_fn, void *
$define %func libgWindowStop as procedure with args libg_window_t *
$define %func libgWindowClose as procedure with args libg_window_t *

$define %func libgSetWindowState as procedure with args libg_context_t *,
	int, int

*/

/* !SPACE!

$space %export libgDefaultStyle
$space %export libgCreate
$space %export libgCreateForImage
$space %export libgCreateForTarget
$space %export libgResizeTarget
$space %export libgDestroy
$space %export libgResetInput
$space %export libgKeyCharacter
$space %export libgBegin
$space %export libgBeginOverlay
$space %export libgHandleInput
$space %export libgHandleText
$space %export libgPresent
$space %export libgWidth
$space %export libgHeight
$space %export libgSetStyle
$space %export libgGetStyle
$space %export libgMousePosition
$space %export libgInvalidateAll
$space %export libgValidate, libgHostProcessInput
$space %export libgInvalidateRect
$space %export libgInvalidRect
$space %export libgClearInvalid
$space %export libgNeedsPaint
$space %export libgRectIntersects
$space %export libgRectContains
$space %export libgFillRect
$space %export libgStrokeRect
$space %export libgStrokeRectWidth
$space %export libgLine
$space %export libgFillCircle
$space %export libgStrokeCircle
$space %export libgSetClip
$space %export libgGetClip
$space %export libgClearClip
$space %export libgSvgShape
$space %export libgSvgDoc
$space %export libgText
$space %export libgGlyphDraw
$space %export libgTextPx
$space %export libgMeasureText
$space %export libgTextMetrics
$space %export libgRowHeight
$space %export libgLineBoxHeight
$space %export libgTextInRect
$space %export libgTextPair
$space %export libgSetFont
$space %export libgFontDefault
$space %export libgFontSize
$space %export libgSetFontSize
$space %export libgSetMonospaceFont, libgMonospaceFontSize
$space %export libgSetMonospaceFontSize, libgMonospaceFontRevision
$space %export libgMonospaceText, libgMonospaceTextPx
$space %export libgMeasureMonospaceText, libgMonospaceTextMetrics
$space %export libgUtf8Decode
$space %export libgUtf8Encode
$space %export libgUtf8Prev
$space %export libgPanel
$space %export libgButton
$space %export libgTextField
$space %export libgPasswordField
$space %export libgSlider
$space %export libgScrollbar
$space %export libgScrollbarThickness
$space %export libgAnimStart
$space %export libgAnimUpdate
$space %export libgLerp
$space %export libgBlendColor
$space %export libgImageProbe
$space %export libgImageLoad
$space %export libgImageLoadFile
$space %export libgImageFree
$space %export libgImageWidth
$space %export libgImageHeight
$space %export libgImageDraw
$space %export libgImageDrawScaled
$space %export libgImageDrawCover
$space %export libgImageStrerror
$space %export libgThemeDark
$space %export libgThemeLight
$space %export libgSetTheme
$space %export libgGetTheme
$space %export libgFillRoundRect
$space %export libgStrokeRoundRect
$space %export libgElevation
$space %export libgAcrylic
$space %export libgFocusRing
$space %export libgTypeSize
$space %export libgElemCreate
$space %export libgElemDestroy
$space %export libgElemAddChild
$space %export libgElemSetName
$space %export libgElemFind
$space %export libgElemSetText
$space %export libgElemTrySetText
$space %export libgElemText
$space %export libgElemSetMargin
$space %export libgElemSetPadding
$space %export libgElemSetSize
$space %export libgElemSetAlign
$space %export libgElemSetVisible
$space %export libgElemSetEnabled
$space %export libgElemEnabled
$space %export libgElemVisible
$space %export libgElemFocus
$space %export libgHostFocus
$space %export libgElemOnClick
$space %export libgElemOnChange
$space %export libgElemOnSubmit
$space %export libgCanvasOnPaint
$space %export libgElemSetMinSize
$space %export libgTextBoxSetReadOnly
$space %export libgTextBoxSetMaxLength
$space %export libgTextBoxSelectAll
$space %export libgTextSetTone
$space %export libgElemSetSource
$space %export libgElemBounds
$space %export libgStackSetOrient
$space %export libgStackSetSpacing
$space %export libgGridSetColumns
$space %export libgGridSetRows
$space %export libgGridSetColumnSize
$space %export libgGridSetRowSize
$space %export libgGridPlace
$space %export libgDockSetSide
$space %export libgButtonSetStyle
$space %export libgSliderSetRange
$space %export libgSliderValue
$space %export libgSliderSetValue
$space %export libgToggleChecked
$space %export libgToggleSet
$space %export libgProgressSet
$space %export libgListAdd
$space %export libgListSetRows
$space %export libgListClear
$space %export libgListCount
$space %export libgListText
$space %export libgListSelected
$space %export libgListSelect
$space %export libgListSetReorderable, libgListOnReorder
$space %export libgListReorderIndices
$space %export libgTabsSelect
$space %export libgTabsSelected
$space %export libgHostSetRoot
$space %export libgHostRoot
$space %export libgHostTick
$space %export libgHostLayout
$space %export libgLoadXml
$space %export libgLoadXmlFile
$space %export libgXmlBind
$space %export libgXmlRefresh
$space %export libgWindowOpen
$space %export libgWindowContext
$space %export libgWindowRoot
$space %export libgWindowRun
$space %export libgWindowStop
$space %export libgWindowClose

$space %export libgSetWindowState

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

#ifndef LIBG_H
#define LIBG_H

#include <srapi.h>
#include <svg.h>
#include <stddef.h>
#include <stdint.h>

struct ttf_glyph;

#define LIBG_GLYPH_MONOCHROME 0x01u

#define LIBG_DEFAULT_FONT \
	"/usr/fonts/Google_Sans/Google_Sans/static/GoogleSans-Regular.ttf"
#define LIBG_DEFAULT_FONT_SIZE_EM 16
#define LIBG_DEFAULT_MONOSPACE_FONT \
	"/usr/fonts/Noto_Sans_Mono/static/NotoSansMono-Regular.ttf"

typedef struct libg_text_metrics {
	float px;
	int32_t ascent;
	int32_t descent;
	int32_t line_height;
	int32_t cap_height;
	int32_t cell_w;
	int32_t row_height;
} libg_text_metrics_t;

#define LIBG_VERSION_MAJOR 0
#define LIBG_VERSION_MINOR 2

#define LIBG_OK 0
#define LIBG_ERR_INVAL -1
#define LIBG_ERR_NOMEM -2
#define LIBG_ERR_DRIVER -3
#define LIBG_ERR_PARSE -4

#define LIBG_WIDGET_NONE 0x00000000U
#define LIBG_WIDGET_CLICKED 0x00000001U
#define LIBG_WIDGET_CHANGED 0x00000002U
#define LIBG_WIDGET_SUBMIT 0x00000004U
#define LIBG_WIDGET_HOT 0x00000008U
#define LIBG_WIDGET_ACTIVE 0x00000010U
#define LIBG_WIDGET_REORDERED 0x00000020U
#define LIBG_SCROLL_VERTICAL 0
#define LIBG_SCROLL_HORIZONTAL 1
#define LIBG_EASE_LINEAR 0
#define LIBG_EASE_IN 1
#define LIBG_EASE_OUT 2
#define LIBG_EASE_IN_OUT 3

#define LIBG_TYPE_CAPTION 0
#define LIBG_TYPE_BODY 1
#define LIBG_TYPE_BODY_STRONG 2
#define LIBG_TYPE_SUBTITLE 3
#define LIBG_TYPE_TITLE 4
#define LIBG_SIZE_AUTO (-1)
#define LIBG_SIZE_STAR (-2)
#define LIBG_KIND_WINDOW 1
#define LIBG_KIND_STACK 2
#define LIBG_KIND_GRID 3
#define LIBG_KIND_DOCK 4
#define LIBG_KIND_CANVAS 5
#define LIBG_KIND_SCROLL 6
#define LIBG_KIND_BUTTON 7
#define LIBG_KIND_TEXT 8
#define LIBG_KIND_TEXTBOX 9
#define LIBG_KIND_PASSWORD 10
#define LIBG_KIND_CHECK 11
#define LIBG_KIND_TOGGLE 12
#define LIBG_KIND_RADIO 13
#define LIBG_KIND_SLIDER 14
#define LIBG_KIND_PROGRESS 15
#define LIBG_KIND_LIST 16
#define LIBG_KIND_COMBO 17
#define LIBG_KIND_FLYOUT 18
#define LIBG_KIND_TOOLTIP 19
#define LIBG_KIND_DIALOG 20
#define LIBG_KIND_INFOBAR 21
#define LIBG_KIND_CMDBAR 22
#define LIBG_KIND_NAV 23
#define LIBG_KIND_TITLEBAR 24
#define LIBG_KIND_IMAGE 25
#define LIBG_KIND_SEPARATOR 26
#define LIBG_KIND_BORDER 27
#define LIBG_KIND_TABS 28
#define LIBG_KIND_TAB 29

#define LIBG_ORIENT_VERTICAL 0
#define LIBG_ORIENT_HORIZONTAL 1

#define LIBG_ALIGN_STRETCH 0
#define LIBG_ALIGN_START 1
#define LIBG_ALIGN_CENTER 2
#define LIBG_ALIGN_END 3

#define LIBG_DOCK_LEFT 0
#define LIBG_DOCK_TOP 1
#define LIBG_DOCK_RIGHT 2
#define LIBG_DOCK_BOTTOM 3
#define LIBG_DOCK_FILL 4

#define LIBG_BUTTON_STANDARD 0
#define LIBG_BUTTON_ACCENT 1
#define LIBG_BUTTON_SUBTLE 2
#define LIBG_TONE_DEFAULT 0
#define LIBG_TONE_SECONDARY 1
#define LIBG_TONE_ACCENT 2
#define LIBG_TONE_SUCCESS 3
#define LIBG_TONE_DANGER 4

#define LIBG_CORNER_CONTROL 4
#define LIBG_CORNER_SURFACE 8
#define LIBG_CONTROL_HEIGHT 32

typedef struct libg_context libg_context_t;
typedef struct libg_image libg_image_t;

typedef int (*libg_present_fn)(void *userdata,
			       const struct srapi_region *region);

typedef struct libg_rect {
	int32_t x;
	int32_t y;
	int32_t width;
	int32_t height;
} libg_rect_t;

typedef struct libg_anim {
	int32_t from;
	int32_t to;
	int32_t current;
	uint64_t start_ms;
	uint32_t duration_ms;
	uint32_t easing;
	int active;
} libg_anim_t;

typedef struct libg_style {
	uint32_t background;
	uint32_t panel;
	uint32_t panel_border;
	uint32_t text;
	uint32_t text_muted;
	uint32_t control;
	uint32_t control_hot;
	uint32_t control_active;
	uint32_t field;
	uint32_t field_focus;
	uint32_t accent;
	uint32_t accent_hot;
	uint32_t danger;
} libg_style_t;

typedef struct libg_theme {
	uint32_t layer;
	uint32_t card;
	uint32_t card_stroke;
	uint32_t control;
	uint32_t control_hot;
	uint32_t control_pressed;
	uint32_t control_disabled;
	uint32_t text;
	uint32_t text_secondary;
	uint32_t text_disabled;
	uint32_t accent;
	uint32_t accent_text;
	uint32_t stroke;
	uint32_t focus;
	uint32_t danger;
	uint32_t success;
	uint32_t acrylic;
	uint32_t shadow;
	int32_t corner_control;
	int32_t corner_overlay;
	int32_t control_height;
	int32_t spacing;
	int32_t pad_button_x;
	int32_t pad_button_y;
} libg_theme_t;

typedef struct libg_thickness {
	int32_t left;
	int32_t top;
	int32_t right;
	int32_t bottom;
} libg_thickness_t;

typedef struct libg_elem libg_elem_t;
typedef struct libg_window libg_window_t;

typedef void (*libg_click_fn)(libg_elem_t *elem, void *userdata);
typedef void (*libg_paint_fn)(libg_elem_t *elem, libg_context_t *ctx,
			    void *userdata);

/* XML bindings refer to application-owned values, never to widget storage. */
#define LIBG_BIND_STRING 1
#define LIBG_BIND_BOOL 2
#define LIBG_BIND_INT 3
#define LIBG_BIND_LIST 4

typedef struct libg_list_row {
	const char *text;
	const char *detail;
} libg_list_row_t;

typedef struct libg_list_model {
	const libg_list_row_t *rows;
	size_t count;
	uint64_t revision;
} libg_list_model_t;

typedef struct libg_binding {
	const char *name;
	void *data;
	size_t capacity;
	int kind;
} libg_binding_t;

typedef struct libg_action {
	const char *name;
	libg_click_fn invoke;
} libg_action_t;

typedef void (*libg_window_tick_fn)(libg_window_t *window, uint64_t now_ms,
				    void *userdata);

void
libgDefaultStyle(libg_style_t *out);
int
libgCreate(srapi_device_t *device, const libg_style_t *style,
	   libg_context_t **out);
int
libgCreateForImage(srapi_image_t *image, const libg_style_t *style,
		   libg_context_t **out);
/* Borrows pixels; NULL present selects a memory target without display I/O. */
int
libgCreateForTarget(void *pixels, uint32_t width, uint32_t height,
		    uint32_t pitch, libg_present_fn present, void *userdata,
		    const libg_style_t *style, libg_context_t **out);
int
libgResizeTarget(libg_context_t *ctx, void *pixels, uint32_t width,
		 uint32_t height, uint32_t pitch);
void
libgDestroy(libg_context_t *ctx);
void
libgResetInput(libg_context_t *ctx);
uint32_t
libgKeyCharacter(uint32_t usage, uint32_t modifiers);

int
libgBegin(libg_context_t *ctx, uint32_t clear_color);
int
libgBeginOverlay(libg_context_t *ctx);
int
libgHandleInput(libg_context_t *ctx, const struct srapi_input_event *event);
/* Committed UTF-8 text is independent of physical key/shortcut events. */
int
libgHandleText(libg_context_t *ctx, const char *utf8, size_t length);
/* Preserve control focus while a host window is inactive or modal-blocked. */
void
libgSetWindowState(libg_context_t *ctx, int active, int enabled);
/* Memory targets only finish frame bookkeeping; drawing already wrote pixels. */
int
libgPresent(libg_context_t *ctx);
uint32_t
libgWidth(const libg_context_t *ctx);
uint32_t
libgHeight(const libg_context_t *ctx);

void
libgSetStyle(libg_context_t *ctx, const libg_style_t *style);
void
libgGetStyle(const libg_context_t *ctx, libg_style_t *out);
void
libgMousePosition(const libg_context_t *ctx, int32_t *out_x, int32_t *out_y,
		  uint32_t *out_buttons);

/*
 * Partial repainting.
 *
 * A window is drawn again and again, but between two frames almost all of it is
 * unchanged - and an unchanged pixel does not have to be written a second time,
 * nor does the target have to be told about it.  LibG therefore keeps the
 * region that the last present changed; that region, plus whatever the program
 * invalidates, is what has to be repainted next time.
 *
 *   libgBegin(color)            erases the region that has to change
 *   libgBeginOverlay()          the program erases it itself, with
 *                               libgClearInvalid, when its background is not
 *                               one colour
 *   libgNeedsPaint(rect)        should this widget be drawn at all?
 *   libgInvalidateRect(rect)    something outside the drawing changed; this
 *                               area has to be repainted
 *   libgInvalidateAll()         everything changed
 *
 * A program that draws everything every frame still works and still looks
 * right; it just does more work than it has to, and reports more damage.  A
 * program that asks libgNeedsPaint before each part of its scene draws only
 * what changed.
 */
void
libgInvalidateAll(libg_context_t *ctx);
void
libgInvalidateRect(libg_context_t *ctx, libg_rect_t rect);
/* Retained hosts acknowledge damage after presenting a complete repaint. */
void
libgValidate(libg_context_t *ctx);
libg_rect_t
libgInvalidRect(const libg_context_t *ctx);
void
libgClearInvalid(libg_context_t *ctx, uint32_t color);
int
libgNeedsPaint(const libg_context_t *ctx, libg_rect_t rect);
int
libgRectIntersects(libg_rect_t a, libg_rect_t b);
int
libgRectContains(libg_rect_t rect, int32_t x, int32_t y);

void
libgFillRect(libg_context_t *ctx, libg_rect_t rect, uint32_t color);
void
libgStrokeRect(libg_context_t *ctx, libg_rect_t rect, uint32_t color);
/* Paints an inset frame; each pixel is covered once, including the corners. */
void
libgStrokeRectWidth(libg_context_t *ctx, libg_rect_t rect, int32_t width,
    uint32_t color);
void
libgLine(libg_context_t *ctx, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
	 uint32_t color);
void
libgFillCircle(libg_context_t *ctx, int32_t cx, int32_t cy, int32_t radius,
	       uint32_t color);
void
libgStrokeCircle(libg_context_t *ctx, int32_t cx, int32_t cy, int32_t radius,
		 uint32_t color);
void
libgSetClip(libg_context_t *ctx, libg_rect_t rect);
/* Return the current clip and whether an explicit clip is active. */
int
libgGetClip(const libg_context_t *ctx, libg_rect_t *rect);
void
libgClearClip(libg_context_t *ctx);
void
libgSvgShape(libg_context_t *ctx, const svg_shape_t *shape, const double m[6]);
void
libgSvgDoc(libg_context_t *ctx, const svg_doc_t *doc, libg_rect_t rect);

/*
 * Text is sized in pixels, and that is the only unit the API speaks.
 *
 * The renderer used to take a whole multiple of the context's default em,
 * which made the sizes a document actually asks for -- 1.5em of a 16 pixel
 * em is 24 pixels, a 12 pixel caption, everything CSS expresses -- impossible
 * to state, and left every caller that meant "a bit smaller" rounding and
 * guessing.  A size is a length; it is written as one.
 *
 * libgText draws at the context's default size (libgFontSize), which is what
 * a caller that has no opinion about size wants; libgTextPx is for callers
 * that do.  In both cases a size of zero or less asks for that same default,
 * so no caller is ever forced to guess it.
 */
void
libgText(libg_context_t *ctx, int32_t x, int32_t y, const char *text,
	 uint32_t color);
/* Draw a borrowed glyph bitmap at a baseline, returning its advance. */
int32_t
libgGlyphDraw(libg_context_t *ctx, const struct ttf_glyph *glyph,
    int32_t x, int32_t baseline, uint32_t color, uint32_t flags);
void
libgTextPx(libg_context_t *ctx, int32_t x, int32_t y, const char *text,
	   uint32_t color, int32_t size_px);
void
libgMeasureText(libg_context_t *ctx, const char *text, int32_t size_px,
		int32_t *out_w, int32_t *out_h);

void
libgTextMetrics(libg_context_t *ctx, int32_t size_px, libg_text_metrics_t *out);

int32_t
libgRowHeight(libg_context_t *ctx, int32_t size_px);

int32_t
libgLineBoxHeight(libg_context_t *ctx, int32_t size_px, int32_t pad);

/*
 * A run of text centred in a rect: only the vertical band of `rect` is used,
 * and the run is drawn left-aligned at rect.x, so a caller that has no width
 * to hand passes zero.  This is the shape a control wants, and doing it by
 * hand is how the fixed "14 pixels" offset it replaces got copied around.
 */
void
libgTextInRect(libg_context_t *ctx, libg_rect_t rect, const char *text,
	       uint32_t color, int32_t size_px);

/* A label row with a value row under it, both at the same size. */
void
libgTextPair(libg_context_t *ctx, libg_rect_t rect, const char *label,
	     const char *value, uint32_t label_color, uint32_t value_color,
	     int32_t size_px);

int
libgSetFont(libg_context_t *ctx, const char *path, int32_t size_px);
void
libgFontDefault(const libg_context_t *ctx, char *path, size_t cap);
int32_t
libgFontSize(const libg_context_t *ctx);
void
libgSetFontSize(libg_context_t *ctx, int32_t size_px);

int
libgSetMonospaceFont(libg_context_t *ctx, const char *path, int32_t size_px);
int32_t
libgMonospaceFontSize(const libg_context_t *ctx);
void
libgSetMonospaceFontSize(libg_context_t *ctx, int32_t size_px);
uint64_t
libgMonospaceFontRevision(const libg_context_t *ctx);
void
libgMonospaceText(libg_context_t *ctx, int32_t x, int32_t y,
	const char *text, uint32_t color);
void
libgMonospaceTextPx(libg_context_t *ctx, int32_t x, int32_t y,
	const char *text, uint32_t color, int32_t size_px);
void
libgMeasureMonospaceText(libg_context_t *ctx, const char *text,
	int32_t size_px, int32_t *out_w, int32_t *out_h);
void
libgMonospaceTextMetrics(libg_context_t *ctx, int32_t size_px,
	libg_text_metrics_t *out);

#define LIBG_UTF8_MAX 4
#define LIBG_UTF8_INVALID 0xFFFDU

size_t
libgUtf8Decode(const char *text, uint32_t *out_cp);
size_t
libgUtf8Encode(uint32_t cp, char out[LIBG_UTF8_MAX]);
size_t
libgUtf8Prev(const char *text, size_t offset);

void
libgPanel(libg_context_t *ctx, libg_rect_t rect);
uint32_t
libgButton(libg_context_t *ctx, uint32_t id, libg_rect_t rect,
	   const char *label);
uint32_t
libgTextField(libg_context_t *ctx, uint32_t id, libg_rect_t rect, char *buf,
	      size_t cap);
uint32_t
libgPasswordField(libg_context_t *ctx, uint32_t id, libg_rect_t rect, char *buf,
		  size_t cap);
uint32_t
libgSlider(libg_context_t *ctx, uint32_t id, libg_rect_t rect, int32_t min,
	   int32_t max, int32_t *value);

uint32_t
libgScrollbar(libg_context_t *ctx, uint32_t id, libg_rect_t rect, int axis,
	      int32_t visible, int32_t total, int32_t step, int32_t *value);
int32_t
libgScrollbarThickness(void);

void
libgAnimStart(libg_anim_t *anim, int32_t from, int32_t to, uint32_t duration_ms,
	      uint32_t easing, uint64_t now_ms);
int
libgAnimUpdate(libg_anim_t *anim, uint64_t now_ms, int32_t *out_val);
int32_t
libgLerp(int32_t a, int32_t b, int32_t progress_256);
uint32_t
libgBlendColor(uint32_t c1, uint32_t c2, int32_t alpha_256);
int
libgImageProbe(const void *data, size_t len);
int
libgImageLoad(const void *data, size_t len, libg_image_t **out);
int
libgImageLoadFile(const char *path, libg_image_t **out);
void
libgImageFree(libg_image_t *img);
int32_t
libgImageWidth(const libg_image_t *img);
int32_t
libgImageHeight(const libg_image_t *img);
void
libgImageDraw(libg_context_t *ctx, const libg_image_t *img, int32_t x,
	      int32_t y);
void
libgImageDrawScaled(libg_context_t *ctx, const libg_image_t *img,
		    libg_rect_t rect);
/* Fill the rectangle, preserving aspect ratio and cropping at the centre. */
void
libgImageDrawCover(libg_context_t *ctx, const libg_image_t *img,
		   libg_rect_t rect);
const char *
libgImageStrerror(int err);

void
libgThemeDark(libg_theme_t *out);
void
libgThemeLight(libg_theme_t *out);
void
libgSetTheme(libg_context_t *ctx, const libg_theme_t *theme);
void
libgGetTheme(const libg_context_t *ctx, libg_theme_t *out);

void
libgFillRoundRect(libg_context_t *ctx, libg_rect_t rect, int32_t radius,
		  uint32_t color);
void
libgStrokeRoundRect(libg_context_t *ctx, libg_rect_t rect, int32_t radius,
		    uint32_t color);
void
libgElevation(libg_context_t *ctx, libg_rect_t rect, int32_t radius, int level);
void
libgAcrylic(libg_context_t *ctx, libg_rect_t rect, int32_t radius);
void
libgFocusRing(libg_context_t *ctx, libg_rect_t rect, int32_t radius);

/*
 * The pixel size of a text role: caption, body, subtitle, title.  Text of a
 * given role is drawn with libgTextPx at this size, which is what the XML UI
 * path does for the elements it marks as headings.
 */
int32_t
libgTypeSize(int type);

libg_elem_t *
libgElemCreate(libg_context_t *ctx, int kind);
void
libgElemDestroy(libg_elem_t *elem);
void
libgElemAddChild(libg_elem_t *parent, libg_elem_t *child);
void
libgElemSetName(libg_elem_t *elem, const char *name);
libg_elem_t *
libgElemFind(libg_elem_t *root, const char *name);
void
libgElemSetText(libg_elem_t *elem, const char *text);
int
libgElemTrySetText(libg_elem_t *elem, const char *text);
const char *
libgElemText(const libg_elem_t *elem);
void
libgElemSetMargin(libg_elem_t *elem, libg_thickness_t m);
void
libgElemSetPadding(libg_elem_t *elem, libg_thickness_t p);
void
libgElemSetSize(libg_elem_t *elem, int32_t w, int32_t h);
void
libgElemSetAlign(libg_elem_t *elem, int halign, int valign);
void
libgElemSetVisible(libg_elem_t *elem, int visible);
void
libgElemSetEnabled(libg_elem_t *elem, int enabled);
int
libgElemEnabled(const libg_elem_t *elem);
int
libgElemVisible(const libg_elem_t *elem);
int
libgElemFocus(libg_elem_t *elem);
libg_elem_t *
libgHostFocus(const libg_context_t *ctx);
void
libgElemOnClick(libg_elem_t *elem, libg_click_fn fn, void *ud);
void
libgElemOnChange(libg_elem_t *elem, libg_click_fn fn, void *ud);
void
libgElemOnSubmit(libg_elem_t *elem, libg_click_fn fn, void *ud);
/*
 * The retained host clips Canvas painters to damage and ancestor viewports.
 * Invalidate the Canvas bounds when application-owned content changes.
 * Painters draw into ctx and preserve its clip; the host presents the frame.
 */
void
libgCanvasOnPaint(libg_elem_t *elem, libg_paint_fn fn, void *userdata);
void
libgElemSetMinSize(libg_elem_t *elem, int32_t w, int32_t h);
void
libgTextBoxSetReadOnly(libg_elem_t *elem, int readonly);
void
libgTextBoxSetMaxLength(libg_elem_t *elem, size_t length);
void
libgTextBoxSelectAll(libg_elem_t *elem);
void
libgTextSetTone(libg_elem_t *elem, int tone);
int
libgElemSetSource(libg_elem_t *elem, const char *path);
libg_rect_t
libgElemBounds(const libg_elem_t *elem);

void
libgStackSetOrient(libg_elem_t *elem, int orient);
void
libgStackSetSpacing(libg_elem_t *elem, int32_t spacing);
void
libgGridSetColumns(libg_elem_t *elem, int n);
void
libgGridSetRows(libg_elem_t *elem, int n);
int
libgGridSetColumnSize(libg_elem_t *elem, int index, int32_t size);
int
libgGridSetRowSize(libg_elem_t *elem, int index, int32_t size);
void
libgGridPlace(libg_elem_t *elem, int col, int row);
void
libgDockSetSide(libg_elem_t *elem, int side);
void
libgButtonSetStyle(libg_elem_t *elem, int style);
void
libgSliderSetRange(libg_elem_t *elem, int32_t min, int32_t max);
int32_t
libgSliderValue(const libg_elem_t *elem);
void
libgSliderSetValue(libg_elem_t *elem, int32_t value);
int
libgToggleChecked(const libg_elem_t *elem);
void
libgToggleSet(libg_elem_t *elem, int checked);
void
libgProgressSet(libg_elem_t *elem, int32_t value);
void
libgListAdd(libg_elem_t *elem, const char *item);
int
libgListSetRows(libg_elem_t *elem, const libg_list_row_t *rows, size_t count);
void
libgListClear(libg_elem_t *elem);
size_t
libgListCount(const libg_elem_t *elem);
const char *
libgListText(const libg_elem_t *elem, size_t index);
int
libgListSelected(const libg_elem_t *elem);
void
libgListSelect(libg_elem_t *elem, int index);
/* Reordering is opt-in and allocates state only for the enabled list. */
int
libgListSetReorderable(libg_elem_t *elem, int enabled);
int
libgListOnReorder(libg_elem_t *elem, libg_click_fn fn, void *userdata);
/*
 * Read the zero-based source and final destination in the reorder callback.
 * LibG moves its owned row snapshot and selects the moved row. A bound list
 * must move the corresponding application data and increment model.revision
 * in that callback; LibG never writes through the borrowed model.rows pointer.
 * XML ListView supports CanReorderItems="true" and Reordered="Action".
 */
int
libgListReorderIndices(const libg_elem_t *elem, int *from, int *to);
void
libgTabsSelect(libg_elem_t *elem, int index);
int
libgTabsSelected(const libg_elem_t *elem);

void
libgHostSetRoot(libg_context_t *ctx, libg_elem_t *root);
libg_elem_t *
libgHostRoot(const libg_context_t *ctx);
void
libgHostTick(libg_context_t *ctx);
void
libgHostLayout(libg_context_t *ctx);
/* Process and consume input before drawing application-owned canvases. */
void
libgHostProcessInput(libg_context_t *ctx);

int
libgLoadXml(libg_context_t *ctx, const char *xml, libg_elem_t **out);
int
libgLoadXmlFile(libg_context_t *ctx, const char *path, libg_elem_t **out);
int
libgXmlBind(libg_elem_t *root, const libg_binding_t *bindings,
	    size_t binding_count, const libg_action_t *actions,
	    size_t action_count, void *userdata);
int
libgXmlRefresh(libg_elem_t *root);

/* Sprot window hosting keeps the same tree and bindings across resizes. */
int
libgWindowOpen(const char *title, const char *xml_path, uint32_t width,
	       uint32_t height, libg_window_t **out);
libg_context_t *
libgWindowContext(const libg_window_t *window);
libg_elem_t *
libgWindowRoot(const libg_window_t *window);
int
libgWindowRun(libg_window_t *window, libg_window_tick_fn tick, void *userdata);
void
libgWindowStop(libg_window_t *window);
void
libgWindowClose(libg_window_t *window);

#endif
