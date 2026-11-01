/* !DEFINES!
$define %func vt_normalize as function with args value, axis
$define %func vt_button as function with args code
$define %func vt_wheel as procedure with args report, delta
$define %func vt_publish as procedure with args state
$define %func vt_report_reset as procedure with args report
$define %func vt_event_apply as procedure with args state, event
$define %func vt_report_release as procedure with args state
*/
/* !SPACE!
$space %internal vt_normalize, vt_button, vt_wheel, vt_publish
$space %export vt_report_reset, vt_event_apply, vt_report_release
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

#include "tablet.h"
#include <kernel/drivers/input/input.h>
#include <kernel/drivers/mouse/mouse.h>
#include <kernel/drivers/timer.h>

static s32
vt_normalize(s32 value, const struct vt_absinfo *axis)
{
	s64 position, range;

	position = (s64)value - axis->min;
	range = (s64)axis->max - axis->min;
	if (position <= 0) {
		return (0);
	}
	if (position >= range) {
		return (API_INPUT_ABSOLUTE_MAX);
	}
	return ((s32)(position * API_INPUT_ABSOLUTE_MAX / range));
}

static u32
vt_button(u16 code)
{
	switch (code) {
	case VT_BTN_LEFT:
	case VT_BTN_TOUCH:
		return (MOUSE_BUTTON_LEFT);
	case VT_BTN_RIGHT:
		return (MOUSE_BUTTON_RIGHT);
	case VT_BTN_MIDDLE:
		return (MOUSE_BUTTON_MIDDLE);
	case VT_BTN_SIDE:
	case VT_BTN_BACK:
		return (MOUSE_BUTTON_X1);
	case VT_BTN_EXTRA:
	case VT_BTN_FORWARD:
		return (MOUSE_BUTTON_X2);
	default:
		return (0);
	}
}

static void
vt_wheel(struct vt_report *report, s32 delta)
{
	s64 wheel;

	wheel = (s64)report->wheel + delta;
	if (wheel > 32767) {
		wheel = 32767;
	} else if (wheel < -32767) {
		wheel = -32767;
	}
	report->wheel = (s32)wheel;
}

void
vt_report_reset(struct vt_report *report)
{
	memset(report, 0, sizeof(*report));
}

static void
vt_publish(struct vt_state *st)
{
	struct vt_report *report;
	s32 dx, dy;
	u32 flags;

	report = &st->report;
	if (report->seen != 3) {
		return;
	}
	dx = report->valid ? report->x - report->published_x : 0;
	dy = report->valid ? report->y - report->published_y : 0;
	flags = API_INPUT_MOUSE_ABSOLUTE;
	if (!report->valid || dx != 0 || dy != 0) {
		flags |= MOUSE_EVENT_MOVE;
	}
	if (report->buttons != report->published_buttons) {
		flags |= MOUSE_EVENT_BUTTON;
	}
	if (report->wheel != 0) {
		flags |= MOUSE_EVENT_WHEEL;
	}
	if (report->lost) {
		flags |= API_INPUT_FLAG_DROPPED;
	}
	if (flags != API_INPUT_MOUSE_ABSOLUTE) {
		input_event_mouse(timer_get_ticks(), report->x, report->y,
		    dx, dy, report->wheel, report->buttons, flags);
		st->info.reports++;
	}
	report->published_x = report->x;
	report->published_y = report->y;
	report->published_buttons = report->buttons;
	report->valid = 1;
	report->wheel = 0;
	report->lost = 0;
}

void
vt_report_release(struct vt_state *st)
{
	struct vt_report *report;

	report = &st->report;
	if (report->valid && report->published_buttons != 0) {
		input_event_mouse(timer_get_ticks(), report->published_x,
		    report->published_y, 0, 0, 0, 0,
		    API_INPUT_MOUSE_ABSOLUTE | MOUSE_EVENT_BUTTON |
		    API_INPUT_FLAG_DROPPED);
	}
	vt_report_reset(report);
}

void
vt_event_apply(struct vt_state *st, const struct vt_event *event)
{
	struct vt_report *report;
	u32 button;
	u16 code;

	report = &st->report;
	st->info.events++;
	if (event->type == VT_EV_SYN) {
		if (event->code == VT_SYN_DROPPED) {
			vt_report_release(st);
			report->dropping = 1;
			report->lost = 1;
			st->info.dropped++;
		} else if (event->code == VT_SYN_REPORT) {
			if (report->dropping) {
				report->dropping = 0;
			} else {
				vt_publish(st);
			}
		}
		return;
	}
	if (report->dropping) {
		return;
	}
	if (event->type >= VT_EVENT_TYPES ||
	    !vt_bit(st->config.events[event->type], event->code)) {
		st->info.malformed++;
		return;
	}
	switch (event->type) {
	case VT_EV_ABS:
		if (event->code == VT_ABS_X || event->code == VT_ABS_Y) {
			if (event->code == VT_ABS_X) {
				report->x = vt_normalize(event->value,
				    &st->config.axes[0]);
			} else {
				report->y = vt_normalize(event->value,
				    &st->config.axes[1]);
			}
			report->seen |= 1u << event->code;
		}
		break;
	case VT_EV_KEY:
		if (event->value < 0 || event->value > 2) {
			st->info.malformed++;
			break;
		}
		button = vt_button(event->code);
		if (button != 0) {
			if (event->value != 0) {
				report->keys[event->code / 8] |=
				    1u << (event->code % 8);
			} else {
				report->keys[event->code / 8] &=
				    ~(1u << (event->code % 8));
			}
			/* Aliased buttons remain down until every key is released. */
			report->buttons = 0;
			for (code = VT_BTN_LEFT; code <= VT_BTN_TOUCH; code++) {
				if (vt_bit(report->keys, code)) {
					report->buttons |= vt_button(code);
				}
			}
		} else if (event->value == 1 &&
		    (event->code == VT_BTN_GEAR_UP ||
		    event->code == VT_BTN_GEAR_DOWN)) {
			vt_wheel(report, event->code == VT_BTN_GEAR_UP ? 1 : -1);
		}
		break;
	case VT_EV_REL:
		if (event->code == VT_REL_WHEEL) {
			vt_wheel(report, event->value);
		}
		break;
	default:
		break;
	}
}
