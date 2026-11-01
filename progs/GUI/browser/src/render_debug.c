/* !DEFINES!
$define %func browser_debug_now as function with args void
$define %type browser_log_enabled as process diagnostic flag set by -log
$define %func browser_debug_init as procedure with args browser_state_t *, URL
$define %func browser_debug_begin as function with args state, stage, units
$define %func browser_debug_end as procedure with args state, stage, start
$define %func browser_debug_text as procedure with args state, start
$define %func browser_layout_create as function with args state, width, height,
	stage
$define %func debug_summary as procedure with args state, clock, label
$define %func debug_progress as procedure with args state, clock
$define %func debug_layout_phase as procedure with args state, phase, begin,
	units
*/
/* !SPACE!
$space %export browser_debug_now, browser_debug_init, browser_debug_begin
$space %export browser_log_enabled
$space %export browser_debug_end, browser_debug_text, browser_layout_create
$space %internal debug_summary, debug_progress, debug_layout_phase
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

#include <browser.h>
#include <stdio.h>
#include <string.h>

int browser_log_enabled;
static unsigned debug_next_id;

uint64_t
browser_debug_now(void)
{
	struct api_timeinfo time;

	if (!browser_log_enabled)
		return (0);
	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) == 0)
		return (time.uptime_sec * 1000000ULL + time.uptime_nsec / 1000);
	return (browser_now_ms() * 1000);
}

void
browser_debug_init(browser_state_t *st, const char *url)
{
	browser_render_debug_t *debug;

	if (!browser_log_enabled)
		return;
	debug = &st->render_debug;
	memset(debug, 0, sizeof(*debug));
	debug->id = ++debug_next_id;
	debug->page_us = browser_debug_now();
	snprintf(debug->url, sizeof(debug->url), "%s", url);
	fprintf(stderr, "[PAGE #%u %s] body ready\n", debug->id, debug->url);
	fflush(stderr);
}

uint64_t
browser_debug_begin(browser_state_t *st, const char *stage, size_t units)
{
	browser_render_debug_t *debug;
	uint64_t now;

	if (!browser_log_enabled)
		return (0);
	debug = &st->render_debug;
	now = browser_debug_now();
	fprintf(stderr, "[PAGE #%u] %s begin units=%lu (+%llu ms)\n", debug->id,
		stage, (unsigned long)units,
		(unsigned long long)((now - debug->page_us) / 1000));
	fflush(stderr);
	return (browser_debug_now());
}

void
browser_debug_end(browser_state_t *st, const char *stage, uint64_t start)
{
	uint64_t now;

	if (!browser_log_enabled)
		return;
	now = browser_debug_now();
	fprintf(stderr, "[PAGE #%u] %s end %llu us\n", st->render_debug.id,
		stage, (unsigned long long)(now - start));
	fflush(stderr);
}

static void
debug_summary(browser_state_t *st, uint64_t now, const char *label)
{
	browser_render_debug_t *debug;

	debug = &st->render_debug;
	fprintf(
	    stderr,
	    "[PAGE #%u layout #%u] %s tree=%llu ms "
	    "css.match=%llu us calls=%llu max=%llu us "
	    "text.measure=%llu us calls=%llu max=%llu us\n",
	    debug->id, debug->layout_id, label,
	    (unsigned long long)((now - debug->phase_us[HTML_PROFILE_TREE]) /
				 1000),
	    (unsigned long long)debug->css_us,
	    (unsigned long long)debug->css_calls,
	    (unsigned long long)debug->css_max_us,
	    (unsigned long long)debug->text_us,
	    (unsigned long long)debug->text_calls,
	    (unsigned long long)debug->text_max_us);
	fprintf(stderr,
		"[PAGE #%u layout #%u] layout.alloc=%llu us calls=%llu "
		"bytes=%llu max=%llu us\n",
		debug->id, debug->layout_id,
		(unsigned long long)debug->alloc_us,
		(unsigned long long)debug->alloc_calls,
		(unsigned long long)debug->alloc_bytes,
		(unsigned long long)debug->alloc_max_us);
	debug->report_us = now;
	fflush(stderr);
}

static void
debug_progress(browser_state_t *st, uint64_t now)
{
	if (now - st->render_debug.report_us >= 2000000ULL)
		debug_summary(st, now, "progress");
}

void
browser_debug_text(browser_state_t *st, uint64_t start)
{
	browser_render_debug_t *debug;
	uint64_t now, spent;

	if (!browser_log_enabled || st == NULL || !st->render_debug.active)
		return;
	debug = &st->render_debug;
	now = browser_debug_now();
	spent = now - start;
	debug->text_us += spent;
	debug->text_calls++;
	if (spent > debug->text_max_us)
		debug->text_max_us = spent;
	debug_progress(st, now);
}

static void
debug_layout_phase(void *userdata, enum html_profile_stage phase, int begin,
		   size_t units)
{
	static const char *names[] = {"css.parse", "css.match", "layout.tree"};
	browser_state_t *st;
	browser_render_debug_t *debug;
	uint64_t now, spent;

	st = userdata;
	debug = &st->render_debug;
	if (phase != HTML_PROFILE_CSS_MATCH && phase != HTML_PROFILE_ALLOC) {
		if (begin) {
			debug->phase_us[phase] =
			    browser_debug_begin(st, names[phase], units);
			debug->report_us = debug->phase_us[phase];
		} else {
			now = browser_debug_now();
			if (phase == HTML_PROFILE_TREE)
				debug_summary(st, now, "summary");
			browser_debug_end(st, names[phase],
					  debug->phase_us[phase]);
		}
		return;
	}
	now = browser_debug_now();
	if (begin) {
		debug->phase_us[phase] = now;
		return;
	}
	spent = now - debug->phase_us[phase];
	if (phase == HTML_PROFILE_CSS_MATCH) {
		debug->css_us += spent;
		debug->css_calls++;
		if (spent > debug->css_max_us)
			debug->css_max_us = spent;
	} else {
		debug->alloc_us += spent;
		debug->alloc_calls++;
		debug->alloc_bytes += units;
		if (spent > debug->alloc_max_us)
			debug->alloc_max_us = spent;
	}
	debug_progress(st, now);
}

html_layout_t *
browser_layout_create(browser_state_t *st, int32_t width, int32_t height,
		      const char *stage)
{
	html_layout_t *layout;
	browser_render_debug_t *debug;
	uint64_t start;

	if (!browser_log_enabled)
		return (html_layout_create_ex(st->doc, width, height,
					      browser_image_size, st,
					      browser_text_measure, st));
	debug = &st->render_debug;
	debug->layout_id++;
	debug->css_us = debug->css_max_us = debug->css_calls = 0;
	debug->text_us = debug->text_max_us = debug->text_calls = 0;
	debug->alloc_us = debug->alloc_max_us = debug->alloc_calls = 0;
	debug->alloc_bytes = 0;
	start = browser_debug_begin(st, stage, st->raw_html_len);
	debug->active = 1;
	layout = html_layout_create_profiled(
	    st->doc, width, height, browser_image_size, st,
	    browser_text_measure, st, debug_layout_phase, st);
	debug->active = 0;
	browser_debug_end(st, stage, start);
	return (layout);
}
