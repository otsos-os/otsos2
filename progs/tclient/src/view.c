/* !DEFINES!
$define %type conversation_view as wrapped message layout and canvas rendering
$define %func tclient_view_draw as procedure with args state
$define %func view_bottom as procedure with args state, area
$define %func view_photo_height as function with args photo, width
$define %func view_intersect as function with args area, bounds
*/

/* !SPACE!
$space %internal view_wrap, view_label, view_avatar, view_date, view_bar
$space %internal view_dialogs, view_topics, view_message, view_history
$space %internal view_layout, view_photo, view_clip
$space %internal view_bottom, view_photo_height
$space %internal view_intersect
$space %export tclient_view_draw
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

#include <stdio.h>
#include <string.h>

#include "tclient.h"

static libg_rect_t
view_intersect(libg_rect_t area, libg_rect_t bounds)
{
	libg_rect_t clip;
	int right, bottom;

	if (!libgRectIntersects(area, bounds)) {
		return ((libg_rect_t){0, 0, 0, 0});
	}
	clip.x = area.x > bounds.x ? area.x : bounds.x;
	clip.y = area.y > bounds.y ? area.y : bounds.y;
	right = area.x + area.width;
	if (right > bounds.x + bounds.width) {
		right = bounds.x + bounds.width;
	}
	bottom = area.y + area.height;
	if (bottom > bounds.y + bounds.height) {
		bottom = bounds.y + bounds.height;
	}
	clip.width = right - clip.x;
	clip.height = bottom - clip.y;
	return (clip);
}

static int
view_clip(tclient_state_t *st, libg_rect_t area)
{
	libg_rect_t clip;

	clip = view_intersect(area, st->repaint);
	if (clip.width <= 0 || clip.height <= 0) {
		return (0);
	}
	libgSetClip(st->ui, clip);
	return (1);
}

static int
view_wrap(tclient_state_t *st, const char *text, int x, int y, int width,
    uint32_t color, int pixels, int draw)
{
	char line[MTP_MAX_TEXT], glyph[8];
	size_t start, end, cursor, space, length, take;
	uint32_t cp;
	int used, glyph_w, lines, row;

	length = strlen(text);
	start = 0;
	lines = 0;
	row = libgRowHeight(st->ui, pixels) + 2;
	if (width < 8) {
		width = 8;
	}
	while (start < length) {
		cursor = start;
		space = start;
		used = 0;
		while (cursor < length && text[cursor] != '\n') {
			take = libgUtf8Decode(text + cursor, &cp);
			if (take == 0) {
				take = 1;
			}
			memcpy(glyph, text + cursor, take);
			glyph[take] = '\0';
			libgMeasureText(st->ui, glyph, pixels, &glyph_w, NULL);
			if (used + glyph_w > width && cursor > start) {
				break;
			}
			used += glyph_w;
			cursor += take;
			if (cp == ' ' || cp == '\t') {
				space = cursor;
			}
		}
		end = cursor;
		if (cursor < length && text[cursor] != '\n' && space > start) {
			end = space;
			cursor = space;
		}
		if (end == start && cursor < length && text[cursor] != '\n') {
			cursor++;
			end = cursor;
		}
		take = end - start;
		if (take >= sizeof(line)) {
			take = sizeof(line) - 1;
		}
		memcpy(line, text + start, take);
		line[take] = '\0';
		if (draw) {
			libgTextPx(st->ui, x, y + lines * row, line, color, pixels);
		}
		lines++;
		start = cursor;
		if (start < length && text[start] == '\n') {
			start++;
		}
	}
	return ((lines > 0 ? lines : 1) * row);
}

static void
view_label(tclient_state_t *st, const char *text, int x, int y, int width,
    uint32_t color, int pixels)
{
	char line[MTP_MAX_TEXT], glyph[8];
	size_t cursor, take, fit, length;
	int used, measured, ellipsis;

	if (width <= 0) {
		return;
	}
	libgMeasureText(st->ui, "...", pixels, &ellipsis, NULL);
	cursor = fit = 0;
	used = 0;
	length = strlen(text);
	while (cursor < length && text[cursor] != '\n' &&
	    text[cursor] != '\r') {
		take = libgUtf8Decode(text + cursor, NULL);
		if (take == 0 || cursor + take >= sizeof(line) - 4) {
			break;
		}
		memcpy(glyph, text + cursor, take);
		glyph[take] = '\0';
		libgMeasureText(st->ui, glyph, pixels, &measured, NULL);
		if (used + measured > width) {
			break;
		}
		used += measured;
		cursor += take;
		if (used + ellipsis <= width) {
			fit = cursor;
		}
	}
	if (cursor < length && text[cursor] != '\n' &&
	    text[cursor] != '\r') {
		memcpy(line, text, fit);
		if (ellipsis <= width) {
			memcpy(line + fit, "...", 4);
		} else {
			line[fit] = '\0';
		}
	} else {
		memcpy(line, text, cursor);
		line[cursor] = '\0';
	}
	libgTextPx(st->ui, x, y, line, color, pixels);
}

static void
view_avatar(tclient_state_t *st, const mtp_peer_t *peer,
    const mtp_avatar_t *avatar, const char *title, int x, int y, int size,
    libg_rect_t area)
{
	static const uint32_t colors[] = {
		0xff438caaU, 0xff806cb1U, 0xffbd7654U,
		0xff529b83U, 0xffac6488U, 0xff658ba8U
	};
	libg_image_t *image;
	libg_rect_t rect, span;
	char initial[8];
	size_t length;
	int w, h, row, edge, dy, pixels;

	image = tclient_peer_avatar_image(st, peer, avatar);
	if (image != NULL) {
		rect = (libg_rect_t){ x, y, size, size };
		for (row = 0; row < size; row++) {
			dy = 2 * row - size + 1;
			edge = 0;
			while ((2 * edge - size + 1) * (2 * edge - size + 1) +
			    dy * dy > size * size && edge < size / 2) {
				edge++;
			}
			span = (libg_rect_t){x + edge, y + row,
			    size - 2 * edge, 1};
			span = view_intersect(span, area);
			if (view_clip(st, span)) {
				libgImageDrawScaled(st->ui, image, rect);
			}
		}
		(void)view_clip(st, area);
		return;
	}
	length = libgUtf8Decode(title, NULL);
	if (length == 0) {
		initial[0] = '?';
		length = 1;
	} else {
		memcpy(initial, title, length);
	}
	initial[length] = '\0';
	pixels = size > 44 ? 36 : 20;
	libgFillCircle(st->ui, x + size / 2, y + size / 2, size / 2,
	    colors[(uint64_t)peer->id % 6]);
	libgMeasureText(st->ui, initial, pixels, &w, &h);
	libgTextPx(st->ui, x + size / 2 - w / 2, y + size / 2 - h / 2,
	    initial, 0xffffffffU, pixels);
}

static void
view_date(int32_t timestamp, char *buf, size_t capacity, int date)
{
	int days, year, month, count, leap;
	static const int months[] = {
		31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
	};

	if (!date) {
		snprintf(buf, capacity, "%02d:%02d", timestamp / 3600 % 24,
		    timestamp / 60 % 60);
		return;
	}
	days = timestamp / 86400;
	year = 1970;
	while (days >= 365) {
		leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
		if (days < 365 + leap) {
			break;
		}
		days -= 365 + leap;
		year++;
	}
	leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
	month = 0;
	while (month < 11) {
		count = months[month] + (month == 1 ? leap : 0);
		if (days < count) {
			break;
		}
		days -= count;
		month++;
	}
	snprintf(buf, capacity, "%02d.%02d.%04d", days + 1, month + 1, year);
}

static void
view_bar(tclient_state_t *st, libg_rect_t area, int total, int offset)
{
	libg_rect_t thumb;
	int height, travel, limit;

	limit = total - area.height;
	if (limit <= 0 || area.height <= 0) {
		return;
	}
	height = (int)((int64_t)area.height * area.height / total);
	if (height < 24) {
		height = 24;
	}
	if (height > area.height) {
		height = area.height;
	}
	travel = area.height - height;
	thumb = (libg_rect_t){ area.x + area.width - 8,
	    area.y + (int)((int64_t)travel * offset / limit), 4, height };
	libgFillRoundRect(st->ui, thumb, 2, 0xff536979U);
}

static void
view_dialogs(tclient_state_t *st)
{
	const mtp_dialog_t *dialog;
	libg_rect_t area, row, badge;
	char time[32], count[32];
	int total, i, visible, y, width, active, maximum;

	area = libgElemBounds(st->dialogs);
	if (area.width <= 0 || area.height <= 0) {
		return;
	}
	if (!view_clip(st, area)) {
		return;
	}
	total = visible = st->dialog_count;
	maximum = visible * TC_ROW - area.height;
	if (maximum < 0) {
		maximum = 0;
	}
	if (st->dialog_scroll > maximum) {
		st->dialog_scroll = maximum;
	}
	y = area.y - st->dialog_scroll;
	for (i = 0; i < total; i++) {
		dialog = st->dialog_rows[i];
		row = (libg_rect_t){area.x + 6, y + 2, area.width - 16, TC_ROW - 4};
		if (y + TC_ROW > area.y && y < area.y + area.height) {
			active = dialog->peer.kind == st->selected.kind &&
			    dialog->peer.id == st->selected.id;
			if (active || libgRectContains(row, st->mouse_x, st->mouse_y)) {
				libgFillRoundRect(st->ui, row, 10, active ?
				    0xff28506aU : 0xff213748U);
			}
			view_avatar(st, &dialog->peer, &dialog->avatar,
			    dialog->title,
			    row.x + 8, row.y + 11, 44, area);
			view_label(st, dialog->title, row.x + 62, row.y + 10,
			    row.width - (dialog->date > 0 ? 120 : 76),
			    TC_TEXT, 16);
			view_date(dialog->date, time, sizeof(time), 0);
			if (dialog->date > 0) {
				libgTextPx(st->ui, row.x + row.width - 48, row.y + 12,
				    time, TC_MUTED, 12);
			}
			width = 0;
			if (dialog->unread_count > 0) {
				snprintf(count, sizeof(count), "%d",
				    dialog->unread_count);
				libgMeasureText(st->ui, count, 12,
				    &width, NULL);
				width += 20;
			} else if (dialog->pinned) {
				width = 30;
			}
			view_label(st, dialog->preview, row.x + 62, row.y + 35,
			    row.width - 76 - width, TC_MUTED, 13);
			if (dialog->unread_count > 0) {
				snprintf(count, sizeof(count), "%d", dialog->unread_count);
				libgMeasureText(st->ui, count, 12, &width, NULL);
				badge = (libg_rect_t){row.x + row.width - width - 20,
				    row.y + 37, width + 12, 20};
				libgFillRoundRect(st->ui, badge, 10,
				    dialog->muted ? 0xff526779U : TC_ACCENT);
				libgTextPx(st->ui, badge.x + 6, badge.y + 2, count,
				    0xffffffffU, 12);
			} else if (dialog->pinned) {
				libgTextPx(st->ui, row.x + row.width - 32, row.y + 36,
				    "pin", TC_MUTED, 12);
			}
		}
		y += TC_ROW;
	}
	if (visible == 0) {
		view_label(st, st->search[0] ? "No chats found" :
		    "Your chats will appear here", area.x + 16, area.y + 24,
		    area.width - 32, TC_MUTED, 14);
	}
	view_bar(st, area, visible * TC_ROW, st->dialog_scroll);
	libgClearClip(st->ui);
}

static void
view_topics(tclient_state_t *st, libg_rect_t area)
{
	const mtp_forum_topic_t *topic;
	libg_rect_t row;
	char detail[80];
	int i, y, maximum;

	maximum = mtpForumTopicCount(st->mtp) * TC_ROW - area.height;
	if (maximum < 0) {
		maximum = 0;
	}
	if (st->topic_scroll > maximum) {
		st->topic_scroll = maximum;
	}
	y = area.y + 8 - st->topic_scroll;
	for (i = 0; i < mtpForumTopicCount(st->mtp); i++) {
		topic = mtpForumTopicAt(st->mtp, i);
		row = (libg_rect_t){area.x + 20, y, area.width - 40, TC_ROW - 8};
		if (libgRectIntersects(row, area)) {
			libgFillRoundRect(st->ui, row, 10,
			    libgRectContains(row, st->mouse_x, st->mouse_y) ?
			    0xff2d485fU : TC_INCOMING);
			view_label(st, topic->title, row.x + 18, row.y + 10,
			    row.width - 36, TC_TEXT, 16);
			snprintf(detail, sizeof(detail), "%d unread%s",
			    topic->unread_count, topic->closed ? "  /  Closed" : "");
			libgTextPx(st->ui, row.x + 18, row.y + 36, detail, TC_MUTED, 13);
		}
		y += TC_ROW;
	}
	if (mtpForumTopicCount(st->mtp) == 0) {
		view_label(st, st->want_topics || mtpPendingCount(st->mtp) > 0 ?
		    "Loading topics..." : "No topics available",
		    area.x + 24, area.y + 24, area.width - 48, TC_MUTED, 16);
	}
	view_bar(st, area, mtpForumTopicCount(st->mtp) * TC_ROW, st->topic_scroll);
}

static int
view_photo_height(const mtp_photo_t *photo, int width)
{
	int height;

	height = photo->width > 0 && photo->height > 0 ?
	    (int)((int64_t)photo->height * (width - 24) / photo->width) : 180;
	if (height < 96) {
		height = 96;
	}
	if (height > 320) {
		height = 320;
	}
	return (height);
}

static int
view_message_height(tclient_state_t *st, const mtp_message_t *m, int width)
{
	int h;

	h = 38;
	if (m->text[0] != '\0') {
		h += view_wrap(st, m->text, 0, 0, width - 28, TC_TEXT, 16, 0);
	}
	if (m->service) {
		return (h);
	}
	if (m->author[0] != '\0' && !m->out) {
		h += 24;
	}
	if (m->forwarded[0] != '\0') {
		h += 24;
	}
	if (m->reply_id != 0) {
		h += 46;
	}
	if (m->photo.id != 0) {
		h += view_photo_height(&m->photo, width) + 10;
	} else if (m->media_label[0] != '\0') {
		h += 28;
	}
	return (h);
}

static void
view_layout(tclient_state_t *st, libg_rect_t area)
{
	const mtp_message_t *m, *prev;
	int i, y, width, text_width, measured;
	int version_changed;

	version_changed = st->history_version != mtpHistoryVersion(st->mtp);
	if (!version_changed && st->history_width == area.width) {
		return;
	}
	y = 16;
	prev = NULL;
	for (i = 0; i < mtpHistoryCount(st->mtp); i++) {
		m = mtpHistoryAt(st->mtp, i);
		if (prev == NULL || prev->date / 86400 != m->date / 86400) {
			y += 38;
		}
		width = area.width * 4 / 5;
		if (width > 540) {
			width = 540;
		}
		if (m->photo.id != 0 && width > 400) {
			width = 400;
		}
		if (width < 60) {
			width = 60;
		}
		libgMeasureText(st->ui, m->text, 16, &text_width, NULL);
		libgMeasureText(st->ui, m->author, 14, &measured, NULL);
		if (measured > text_width) {
			text_width = measured;
		}
		if (m->photo.id == 0 && m->reply_id == 0 &&
		    m->forwarded[0] == '\0' && m->media_label[0] == '\0' &&
		    text_width + 30 < width) {
			width = text_width + 30;
			if (width < 180 && area.width >= 240) {
				width = 180;
			}
		}
		st->layout_y[i] = y;
		st->layout_w[i] = width;
		st->layout_h[i] = view_message_height(st, m, width);
		if (!st->history_bottom && m->id == st->anchor_id) {
			st->history_scroll = y - st->anchor_y;
		}
		y += st->layout_h[i] + 10;
		prev = m;
	}
	st->history_height = y + 16;
	st->history_width = area.width;
	st->history_version = mtpHistoryVersion(st->mtp);
}

static void
view_message(tclient_state_t *st, const mtp_message_t *m, libg_rect_t rect,
    int32_t read_outbox)
{
	const mtp_message_t *reply;
	tclient_hit_t *hit;
	libg_image_t *image;
	libg_rect_t card, fitted;
	char caption[256], time[32];
	int y, i, selected, width, height;

	y = rect.y + 10;
	selected = st->selected_message.id == m->id;
	libgFillRoundRect(st->ui, rect, 12, m->service ? TC_PANEL :
	    (m->out ? TC_OUTGOING : TC_INCOMING));
	if (selected) {
		libgStrokeRect(st->ui, rect, TC_ACCENT);
	}
	hit = &st->hits[st->hit_count++];
	memset(hit, 0, sizeof(*hit));
	hit->rect = rect;
	hit->id = m->id;
	if (m->author[0] != '\0' && !m->out && !m->service) {
		libgMeasureText(st->ui, m->author, 14, &width, NULL);
		if (width > rect.width - 28) {
			width = rect.width - 28;
		}
		hit->author = (libg_rect_t){rect.x + 14, y, width, 22};
		hit->sender.kind = m->from_kind;
		hit->sender.id = m->from_id;
		view_label(st, m->author, rect.x + 14, y, rect.width - 28,
		    libgRectContains(hit->author, st->mouse_x, st->mouse_y) ?
		    0xff8ed8ffU : TC_ACCENT, 14);
		y += 24;
	}
	if (m->forwarded[0] != '\0') {
		view_label(st, m->forwarded, rect.x + 14, y, rect.width - 28,
		    TC_MUTED, 13);
		y += 24;
	}
	if (m->reply_id != 0) {
		snprintf(caption, sizeof(caption), "Reply to message #%d", m->reply_id);
		for (i = 0; i < mtpHistoryCount(st->mtp); i++) {
			reply = mtpHistoryAt(st->mtp, i);
			if (reply->id == m->reply_id) {
				snprintf(caption, sizeof(caption), "%s: %s", reply->author,
				    reply->text[0] ? reply->text : reply->media_label);
				break;
			}
		}
		card = (libg_rect_t){rect.x + 12, y, rect.width - 24, 36};
		libgFillRoundRect(st->ui, card, 5, 0xff1b3041U);
		libgLine(st->ui, card.x + 2, y + 3, card.x + 2, y + 32, TC_ACCENT);
		view_label(st, caption, card.x + 10, y + 8, card.width - 20,
		    TC_MUTED, 13);
		hit->reply = card;
		hit->reply_id = m->reply_id;
		y += 46;
	}
	if (m->photo.id != 0) {
		card = (libg_rect_t){rect.x + 12, y, rect.width - 24,
		    view_photo_height(&m->photo, rect.width)};
		libgFillRoundRect(st->ui, card, 8, 0xff183849U);
		image = tclient_preview_image(st, &m->photo);
		if (image != NULL) {
			width = libgImageWidth(image);
			height = libgImageHeight(image);
			fitted.width = card.width;
			fitted.height = (int)((int64_t)height *
			    card.width / width);
			if (fitted.height > card.height) {
				fitted.height = card.height;
				fitted.width = (int)((int64_t)width *
				    card.height / height);
			}
			fitted.x = card.x + (card.width - fitted.width) / 2;
			fitted.y = card.y + (card.height - fitted.height) / 2;
			libgImageDrawScaled(st->ui, image, fitted);
		} else {
			width = card.x + card.width / 2;
			height = card.y + card.height / 2;
			libgLine(st->ui, width - 24, height + 10,
			    width - 4, height - 12, TC_ACCENT);
			libgLine(st->ui, width - 4, height - 12,
			    width + 20, height + 10, TC_ACCENT);
			libgFillCircle(st->ui, width + 14, height - 16,
			    5, TC_ACCENT);
			view_label(st, "Photo", card.x + 12, height + 24,
			    card.width - 24, TC_MUTED, 13);
		}
		hit->photo = card;
		y += card.height + 10;
	} else if (m->media_label[0] != '\0') {
		view_label(st, m->media_label, rect.x + 14, y, rect.width - 28,
		    TC_ACCENT, 14);
		y += 28;
	}
	(void)view_wrap(st, m->text, rect.x + 14, y, rect.width - 28,
	    m->service ? TC_MUTED : TC_TEXT, 16, 1);
	view_date(m->date, time, sizeof(time), 0);
	snprintf(caption, sizeof(caption), "%s%s%s", m->edit_date ?
	    "edited  " : "", time, m->out ? (m->id <= read_outbox ?
	    "  seen" : "  sent") : "");
	view_label(st, caption, rect.x + 14, rect.y + rect.height - 20,
	    rect.width - 28, TC_MUTED, 12);
}

static void
view_bottom(tclient_state_t *st, libg_rect_t area)
{
	uint32_t color;
	int x, y, i;

	if (st->history_bottom || st->history_height <= area.height ||
	    st->history_scroll >= st->history_height - area.height ||
	    area.width < 80 || area.height < 80) {
		return;
	}
	x = area.x + area.width - 42;
	y = area.y + area.height - 36;
	st->bottom_hit = (libg_rect_t){x - 22, y - 22, 44, 44};
	color = libgRectContains(st->bottom_hit, st->mouse_x, st->mouse_y) ?
	    0xff34576cU : 0xff253e50U;
	libgFillCircle(st->ui, x + 1, y + 2, 23, 0xff0b151eU);
	libgFillCircle(st->ui, x, y, 22, color);
	libgStrokeCircle(st->ui, x, y, 22, 0xff38576cU);
	for (i = 0; i < 2; i++) {
		libgLine(st->ui, x + i, y - 9, x + i, y + 8, TC_TEXT);
		libgLine(st->ui, x - 7, y + 1 + i, x, y + 8 + i, TC_TEXT);
		libgLine(st->ui, x, y + 8 + i, x + 7, y + 1 + i, TC_TEXT);
	}
}

static void
view_history(tclient_state_t *st, libg_rect_t area)
{
	const mtp_message_t *m, *prev;
	const mtp_dialog_t *dialog;
	libg_rect_t rect;
	char date[32];
	int i, y, maximum, anchor, read_outbox, w;

	memset(&st->bottom_hit, 0, sizeof(st->bottom_hit));
	if (!tclient_history_matches(st)) {
		st->hit_count = 0;
		libgTextPx(st->ui, area.x + 24, area.y + 24, "Loading messages...",
		    TC_MUTED, 16);
		return;
	}
	view_layout(st, area);
	maximum = st->history_height - area.height;
	if (maximum < 0) {
		maximum = 0;
	}
	if (st->history_bottom) {
		st->history_scroll = maximum;
	}
	if (st->history_scroll > maximum) {
		st->history_scroll = maximum;
	}
	if (st->history_scroll < 0) {
		st->history_scroll = 0;
	}
	read_outbox = 0;
	for (i = 0; i < mtpDialogCount(st->mtp); i++) {
		dialog = mtpDialogAt(st->mtp, i);
		if (dialog->peer.kind == st->selected.kind &&
		    dialog->peer.id == st->selected.id) {
			read_outbox = dialog->read_outbox;
			break;
		}
	}
	prev = NULL;
	anchor = 0;
	st->hit_count = 0;
	for (i = 0; i < mtpHistoryCount(st->mtp); i++) {
		m = mtpHistoryAt(st->mtp, i);
		y = area.y + st->layout_y[i] - st->history_scroll;
		rect = (libg_rect_t){area.x + (m->out ?
		    area.width - st->layout_w[i] - 20 : 20), y,
		    st->layout_w[i], st->layout_h[i]};
		if (prev == NULL || prev->date / 86400 != m->date / 86400) {
			view_date(m->date, date, sizeof(date), 1);
			libgMeasureText(st->ui, date, 13, &w, NULL);
			libgTextPx(st->ui, area.x + (area.width - w) / 2,
			    y - 28, date, TC_MUTED, 13);
		}
		if (libgRectIntersects(rect, area)) {
			if (!anchor) {
				st->anchor_id = m->id;
				st->anchor_y = st->layout_y[i] - st->history_scroll;
				anchor = 1;
			}
			view_message(st, m, rect, read_outbox);
		}
		prev = m;
	}
	if (mtpHistoryCount(st->mtp) == 0) {
		view_label(st, mtpHistoryBusy(st->mtp) ? "Loading messages..." :
		    (st->query[0] ? "No matching messages" : "No messages yet"),
		    area.x + 24, area.y + 24, area.width - 48, TC_MUTED, 16);
	}
	view_bar(st, area, st->history_height, st->history_scroll);
	view_bottom(st, area);
}

static void
view_photo(tclient_state_t *st)
{
	libg_rect_t area, rect;
	libg_image_t *image;
	const char *text;
	int width, height;

	area = libgElemBounds(st->photo_canvas);
	if (!view_clip(st, area)) {
		return;
	}
	image = st->photo_image != NULL ? st->photo_image :
	    tclient_preview_image(st, &st->requested_photo);
	if (image != NULL) {
		width = libgImageWidth(image);
		height = libgImageHeight(image);
		if (width > 0 && height > 0 && area.width > 40 && area.height > 40) {
			rect.width = area.width - 40;
			rect.height = (int)((int64_t)height * rect.width / width);
			if (rect.height > area.height - 40) {
				rect.height = area.height - 40;
				rect.width = (int)((int64_t)width * rect.height / height);
			}
			rect.x = area.x + (area.width - rect.width) / 2;
			rect.y = area.y + (area.height - rect.height) / 2;
			libgImageDrawScaled(st->ui, image, rect);
		}
	} else {
		text = (st->want_photo || mtpPhotoBusy(st->mtp)) ?
		    "Downloading photo..." :
		    (mtpPhotoError(st->mtp)[0] ? mtpPhotoError(st->mtp) :
		    "Could not decode this photo");
		(void)view_wrap(st, text, area.x + 32, area.y + 32,
		    area.width - 64, TC_MUTED, 16, 1);
	}
	libgClearClip(st->ui);
}

void
tclient_view_draw(tclient_state_t *st)
{
	mtp_avatar_t avatar;
	const mtp_profile_t *profile;
	const char *title;
	libg_elem_t *elem;
	libg_rect_t area, viewport, visible;

	if (!mtpIsAuthorized(st->mtp)) {
		return;
	}
	tclient_attachment_draw(st);
	if (st->photo_open) {
		view_photo(st);
		return;
	}
	elem = libgElemFind(st->root, "sidebar");
	if (libgElemVisible(elem)) {
		area = libgElemBounds(elem);
		if (view_clip(st, area)) {
			libgFillRect(st->ui, area, TC_PANEL);
			libgLine(st->ui, area.x + area.width - 1, area.y,
			    area.x + area.width - 1, area.y + area.height,
			    0xff30495fU);
		}
		view_dialogs(st);
	}
	elem = libgElemFind(st->root, "profile_panel");
	if (libgElemVisible(elem)) {
		if (view_clip(st, libgElemBounds(elem))) {
			libgFillRect(st->ui, libgElemBounds(elem), TC_PANEL);
		}
		profile = mtpProfile(st->mtp);
		memset(&avatar, 0, sizeof(avatar));
		if (profile != NULL && profile->peer.kind ==
		    st->profile_peer.kind &&
		    profile->peer.id == st->profile_peer.id) {
			avatar = profile->avatar;
		}
		title = mtpPeerTitle(st->mtp, &st->profile_peer);
		viewport = libgElemBounds(libgElemFind(st->root,
		    "profile_scroll"));
		area = libgElemBounds(libgElemFind(st->root, "profile_avatar"));
		visible = view_intersect(area, viewport);
		if (view_clip(st, visible)) {
			view_avatar(st, &st->profile_peer, &avatar, title,
			    area.x + (area.width - 96) / 2,
			    area.y + 10, 96, visible);
			libgClearClip(st->ui);
		}
		elem = libgElemFind(st->root, "about");
		area = libgElemBounds(elem);
		visible = view_intersect(area, viewport);
		if (libgElemVisible(elem) && profile != NULL &&
		    profile->peer.kind ==
		    st->profile_peer.kind &&
		    profile->peer.id == st->profile_peer.id &&
		    !st->want_profile && view_clip(st, visible)) {
			(void)view_wrap(st, profile->about, area.x, area.y,
			    area.width, TC_MUTED, 14, 1);
			libgClearClip(st->ui);
		}
	}
	if (!libgElemVisible(libgElemFind(st->root, "thread"))) {
		return;
	}
	area = libgElemBounds(st->messages);
	if (area.width <= 0 || area.height <= 0) {
		return;
	}
	if (!view_clip(st, area)) {
		return;
	}
	if (st->selected.kind == MTP_PEER_EMPTY) {
		libgTextPx(st->ui, area.x + 40, area.y + area.height / 2 - 36,
		    "Your conversations", TC_TEXT, 26);
		libgTextPx(st->ui, area.x + 40, area.y + area.height / 2 + 8,
		    "Choose a chat to start reading", TC_MUTED, 16);
	} else if (st->topics_open) {
		view_topics(st, area);
	} else {
		view_history(st, area);
	}
	libgClearClip(st->ui);
}
