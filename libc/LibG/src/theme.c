/* !DEFINES!

$define %type libg_theme as WinUI token palette
$define %func libgThemeDark as procedure with args theme
$define %func libgThemeLight as procedure with args theme
$define %func libgSetTheme as procedure with args context, theme
$define %func libgGetTheme as procedure with args context, out
$define %func libgDefaultStyle as procedure with args style
$define %func libg_style_from_theme as procedure with args theme, style
$define %func libg_theme_from_style as procedure with args style, theme

*/

/* !SPACE!

$space %export libgThemeDark, libgThemeLight, libgSetTheme, libgGetTheme
$space %export libgDefaultStyle, libg_style_from_theme, libg_theme_from_style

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


#include <libg.h>
#include <string.h>

#include "libg_int.h"

void
libg_style_from_theme(const libg_theme_t *theme, libg_style_t *out)
{
	if (theme == NULL || out == NULL) {
		return;
	}
	out->background = theme->layer;
	out->panel = theme->card;
	out->panel_border = theme->card_stroke;
	out->text = theme->text;
	out->text_muted = theme->text_secondary;
	out->control = theme->control;
	out->control_hot = theme->control_hot;
	out->control_active = theme->control_pressed;
	out->field = 0xff1c1c1cU;
	out->field_focus = 0xff1c1c1cU;
	out->accent = theme->accent;
	out->accent_hot = theme->focus;
	out->danger = theme->danger;
}

void
libg_theme_from_style(const libg_style_t *style, libg_theme_t *out)
{
	if (style == NULL || out == NULL) {
		return;
	}
	out->layer = style->background;
	out->card = style->panel;
	out->card_stroke = style->panel_border;
	out->control = style->control;
	out->control_hot = style->control_hot;
	out->control_pressed = style->control_active;
	out->text = style->text;
	out->text_secondary = style->text_muted;
	out->accent = style->accent;
	out->focus = style->accent_hot;
	out->danger = style->danger;
	out->stroke = style->panel_border;
	if (out->corner_control == 0) {
		out->corner_control = LIBG_CORNER_CONTROL;
	}
	if (out->corner_overlay == 0) {
		out->corner_overlay = LIBG_CORNER_SURFACE;
	}
	if (out->control_height == 0) {
		out->control_height = LIBG_CONTROL_HEIGHT;
	}
	if (out->spacing == 0) {
		out->spacing = 8;
	}
}

void
libgThemeDark(libg_theme_t *out)
{
	if (out == NULL) {
		return;
	}
	memset(out, 0, sizeof(*out));
	out->layer = 0xff202020U;
	out->card = 0xff2c2c2cU;
	out->card_stroke = 0xff3f3f3fU;
	out->control = 0xff2e2e2eU;
	out->control_hot = 0xff323232U;
	out->control_pressed = 0xff292929U;
	out->control_disabled = 0xff282828U;
	out->text = 0xffffffffU;
	out->text_secondary = 0xffc5c5c5U;
	out->text_disabled = 0xff717171U;
	out->accent = 0xff0078d4U;
	out->accent_text = 0xffffffffU;
	out->stroke = 0xff3f3f3fU;
	out->focus = 0xff60cdffU;
	out->danger = 0xffff99a4U;
	out->success = 0xff6ccb5fU;
	out->acrylic = 0xcc1c1c1cU;
	out->shadow = 0x66000000U;
	out->corner_control = LIBG_CORNER_CONTROL;
	out->corner_overlay = LIBG_CORNER_SURFACE;
	out->control_height = LIBG_CONTROL_HEIGHT;
	out->spacing = 8;
	out->pad_button_x = 11;
	out->pad_button_y = 6;
}

void
libgThemeLight(libg_theme_t *out)
{
	if (out == NULL) {
		return;
	}
	memset(out, 0, sizeof(*out));
	out->layer = 0xfff3f3f3U;
	out->card = 0xffffffffU;
	out->card_stroke = 0xffe5e5e5U;
	out->control = 0xffffffffU;
	out->control_hot = 0xfff6f6f6U;
	out->control_pressed = 0xfff5f5f5U;
	out->control_disabled = 0xfff3f3f3U;
	out->text = 0xff1a1a1aU;
	out->text_secondary = 0xff5d5d5dU;
	out->text_disabled = 0xff9d9d9dU;
	out->accent = 0xff005fb8U;
	out->accent_text = 0xffffffffU;
	out->stroke = 0xffe5e5e5U;
	out->focus = 0xff005fb8U;
	out->danger = 0xffc42b1cU;
	out->success = 0xff0f7b0fU;
	out->acrylic = 0xccf3f3f3U;
	out->shadow = 0x33000000U;
	out->corner_control = LIBG_CORNER_CONTROL;
	out->corner_overlay = LIBG_CORNER_SURFACE;
	out->control_height = LIBG_CONTROL_HEIGHT;
	out->spacing = 8;
	out->pad_button_x = 11;
	out->pad_button_y = 6;
}

void
libgDefaultStyle(libg_style_t *out)
{
	libg_theme_t	theme;

	if (out == NULL) {
		return;
	}
	libgThemeDark(&theme);
	libg_style_from_theme(&theme, out);
}

void
libgSetTheme(libg_context_t *ctx, const libg_theme_t *theme)
{
	if (ctx == NULL || theme == NULL) {
		return;
	}
	ctx->theme = *theme;
	libg_style_from_theme(theme, &ctx->style);
	ctx->theme_generation++;
	/* The theme decides sizes as well as colours, so the tree is laid out
	 * again and every element is painted again. */
	ctx->host_layout_dirty = 1;
	libgInvalidateAll(ctx);
}

void
libgGetTheme(const libg_context_t *ctx, libg_theme_t *out)
{
	if (ctx == NULL || out == NULL) {
		return;
	}
	*out = ctx->theme;
}
