/* !DEFINES!
$define %type browser_web as document JavaScript and Web API lifetime
$define %func browser_web_resize as procedure with args browser_state_t *
*/
/* !SPACE!
$space %export browser_web_init, browser_web_free, browser_web_scripts
$space %export browser_web_script_response, browser_web_tick
$space %export browser_web_dispatch, browser_web_click, browser_web_loaded
$space %export browser_web_resize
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

#ifndef _BROWSER_WEB_API_H
#define _BROWSER_WEB_API_H

#include <browser.h>
#include <js.h>

int
browser_web_init(browser_state_t *st);
void
browser_web_free(browser_state_t *st);
int
browser_web_scripts(browser_state_t *st);
int
browser_web_script_pending(const browser_state_t *st);
void
browser_web_script_response(browser_state_t *st, int success);
void
browser_web_tick(browser_state_t *st);
void
browser_web_loaded(browser_state_t *st);
void
browser_web_resize(browser_state_t *st);
int
browser_web_dispatch(browser_state_t *st, html_node_t *target,
		     const char *type);
int
browser_web_click(browser_state_t *st, int32_t x, int32_t y);
void
browser_relayout(browser_state_t *st);
int
browser_web_append_css(browser_state_t *st, const char *text, size_t length);

#endif
