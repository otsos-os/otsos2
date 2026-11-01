/* !DEFINES!
$define %func main as start with args int, char **, char **
$define %func tclient_tick as procedure with args state
$define %func tclient_present as function with args surface, region
*/

/* !SPACE!
$space %internal client_surface, client_cleanup, client_sent_done
$space %export main, tclient_tick, tclient_present, tclient_now
$space %export tclient_damage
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

#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tclient.h"

uint64_t
tclient_now(void)
{
	struct api_timeinfo time;

	if (sysTimeInfo(&time) != 0) {
		return (0);
	}
	return (time.uptime_sec * 1000 + time.uptime_nsec / 1000000);
}

void
tclient_damage(tclient_state_t *st, libg_rect_t rect)
{
	libgInvalidateRect(st->ui, rect);
	if (st->dirty == 0) {
		st->dirty = 2;
	}
}

int
tclient_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t *surface;

	surface = userdata;
	if (region != NULL) {
		if (sprot_damage(surface, region->x, region->y,
		    region->width, region->height) != 0) {
			return (-1);
		}
	} else {
		return (0);
	}
	return (sprot_commit(surface));
}

static int
client_surface(tclient_state_t *st)
{
	sprot_window_options_t options;
	libg_style_t style;
	uint32_t width, height;

	st->conn = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (st->conn == NULL) {
		return (-1);
	}
	width = sprot_display_width(st->conn);
	height = sprot_display_height(st->conn);
	st->width = width > 80 && width < TCLIENT_WIDTH + 40 ?
	    (int)width - 40 : TCLIENT_WIDTH;
	st->height = height > 160 && height < TCLIENT_HEIGHT + 100 ?
	    (int)height - 100 : TCLIENT_HEIGHT;
	st->surface = sprot_create_surface(st->conn, st->width, st->height);
	if (st->surface == NULL) {
		return (-1);
	}
	sprot_window_options_init(&options);
	options.min_width = 400;
	options.min_height = 360;
	if (sprot_surface_id(st->surface) == 0 ||
	    sprot_set_role(st->surface, SPROT_SURFACE_ROLE_TOPLEVEL,
	    0, 20, 40) != 0 ||
	    sprot_set_window_options(st->surface, &options) != 0 ||
	    sprot_set_title(st->surface, "Telegram") != 0) {
		return (-1);
	}
	libgDefaultStyle(&style);
	style.background = TC_BG;
	style.panel = TC_PANEL;
	style.panel_border = 0xff2b4053U;
	style.text = TC_TEXT;
	style.text_muted = TC_MUTED;
	style.control = TC_INCOMING;
	style.control_hot = 0xff30495fU;
	style.control_active = 0xff3b6178U;
	style.field = TC_BG;
	style.field_focus = 0xff203f52U;
	style.accent = TC_ACCENT;
	if (libgCreateForTarget(sprot_surface_pixels(st->surface),
	    st->width, st->height, sprot_surface_stride(st->surface),
	    tclient_present, st->surface, &style, &st->ui) != LIBG_OK ||
	    tclient_ui_init(st) != 0) {
		return (-1);
	}
	return (sprot_set_visible(st->surface, 1));
}

static void
client_sent_done(tclient_state_t *st)
{
	tclient_draft_t *draft;

	if (!st->sent_busy || strcmp(mtpOperationName(st->mtp),
	    st->sent_edit ? "messages.editMessage" :
	    "messages.sendMessage") != 0) {
		return;
	}
	st->sent_busy = 0;
	if (mtpOperationError(st->mtp) != MTP_OK) {
		return;
	}
	for (draft = st->drafts; draft != NULL; draft = draft->next) {
		if (draft->peer.id == st->sent_peer.id &&
		    draft->peer.kind == st->sent_peer.kind &&
		    draft->topic == st->sent_topic &&
		    strcmp(draft->text, st->sent_text) == 0) {
			draft->text[0] = '\0';
			draft->context[0] = '\0';
			draft->reply = draft->edit = 0;
		}
	}
	if (st->selected.id == st->sent_peer.id &&
	    st->selected.kind == st->sent_peer.kind &&
	    st->selected_topic == st->sent_topic &&
	    strcmp(st->message, st->sent_text) == 0) {
		st->message[0] = st->context[0] = '\0';
		st->reply_id = st->edit_id = 0;
		st->selected_message.id = 0;
		st->history_bottom = 1;
	}
	st->reload_history = 1;
}

void
tclient_tick(tclient_state_t *st)
{
	const mtp_message_t *last;
	const mtp_profile_t *profile;
	uint64_t now;
	int ret, pending, authorized, state, code, password, flood;

	if (st->mtp == NULL) {
		return;
	}
	now = st->now_ms = tclient_now();
	ret = st->state_seen == MTP_STATE_FAILED &&
	    mtpState(st->mtp) == MTP_STATE_FAILED ? MTP_OK : mtpStep(st->mtp);
	if (ret != MTP_OK) {
		snprintf(st->status, sizeof(st->status), "%s", mtpError(st->mtp));
		st->dirty = 1;
	}
	state = mtpState(st->mtp);
	pending = mtpPendingCount(st->mtp);
	authorized = mtpIsAuthorized(st->mtp);
	code = mtpCodeHashPresent(st->mtp);
	password = mtpPasswordNeeded(st->mtp);
	flood = mtpFloodWait(st->mtp);
	if (pending != st->pending_seen && st->dirty == 0) {
		st->dirty = 2;
	}
	if (state != st->state_seen || authorized != st->auth_seen ||
	    code != st->code_seen ||
	    password != st->password_seen || flood != st->flood_shown) {
		st->dirty = 1;
		if (authorized && !st->auth_seen) {
			st->password[0] = st->code[0] = '\0';
			snprintf(st->status, sizeof(st->status), "Connected");
		} else if (authorized && state == MTP_STATE_CONNECT &&
		    state != st->state_seen) {
			snprintf(st->status, sizeof(st->status), "Reconnecting...");
		} else if (authorized && state == MTP_STATE_READY &&
		    state != st->state_seen) {
			snprintf(st->status, sizeof(st->status), "Connected");
		} else if (code && !st->code_seen) {
			snprintf(st->status, sizeof(st->status),
			    "Enter the code sent by Telegram");
		} else if (password && !st->password_seen) {
			snprintf(st->status, sizeof(st->status),
			    "Enter your cloud password");
		}
	}
	if (state == MTP_STATE_FAILED) {
		st->sent_busy = 0;
	}
	st->state_seen = state;
	st->pending_seen = pending;
	st->auth_seen = authorized;
	st->code_seen = code;
	st->password_seen = password;
	st->flood_shown = flood;
	if (mtpOperationVersion(st->mtp) != st->operation_version) {
		st->operation_version = mtpOperationVersion(st->mtp);
		client_sent_done(st);
		tclient_note(st, mtpOperationName(st->mtp),
		    mtpOperationError(st->mtp));
		st->want_dialogs = 1;
	}
	if (mtpUpdateVersion(st->mtp) != st->update_version) {
		st->update_version = mtpUpdateVersion(st->mtp);
		if (st->dirty == 0) {
			st->dirty = 2;
		}
	}
	if (mtpDialogVersion(st->mtp) != st->dialog_version) {
		st->dialog_version = mtpDialogVersion(st->mtp);
		tclient_dialogs_sync(st);
		tclient_damage(st, libgElemBounds(st->dialogs));
		tclient_damage(st, libgElemBounds(st->messages));
	}
	if (mtpRefreshVersion(st->mtp) != st->refresh_version) {
		st->refresh_version = mtpRefreshVersion(st->mtp);
		st->want_dialogs = st->reload_history = 1;
		st->want_topics = st->topics_open;
		st->want_profile = st->profile_open;
		st->read_id = 0;
	}
	if (mtpHistoryVersion(st->mtp) != st->history_seen) {
		st->history_seen = mtpHistoryVersion(st->mtp);
		tclient_damage(st, libgElemBounds(st->messages));
	}
	profile = mtpProfile(st->mtp);
	if (st->profile_open && profile != NULL &&
	    (profile->busy != st->profile_busy_seen ||
	    profile->loaded != st->profile_loaded_seen)) {
		st->profile_busy_seen = profile->busy;
		st->profile_loaded_seen = profile->loaded;
		tclient_damage(st, libgElemBounds(libgElemFind(st->root,
		    "profile_panel")));
	}
	tclient_media_tick(st, now);
	tclient_attachment_tick(st);
	if (!authorized || state != MTP_STATE_READY) {
		return;
	}
	if (st->want_profile && st->profile_open) {
		ret = mtpGetProfile(st->mtp, &st->profile_peer);
		if (ret == MTP_OK) {
			st->want_profile = 0;
			st->dirty = 1;
		} else if (ret != MTP_ERR_BUSY && ret != MTP_ERR_FLOOD &&
		    ret != MTP_ERR_NOTREADY) {
			st->want_profile = 0;
			tclient_note(st, "Profile", ret);
		}
	}
	if (st->search_pending && now >= st->search_due) {
		ret = mtpSearchPeers(st->mtp, st->search);
		if (ret == MTP_OK) {
			st->search_pending = 0;
			st->global_search = 1;
			snprintf(st->search_sent, sizeof(st->search_sent),
			    "%s", st->search);
		} else if (ret == MTP_ERR_BUSY || ret == MTP_ERR_FLOOD) {
			st->search_due = now + 250;
		} else {
			st->search_pending = 0;
			tclient_note(st, "Search", ret);
		}
	}
	if (st->want_topics) {
		ret = mtpGetForumTopics(st->mtp, &st->selected,
		    MTP_MAX_FORUM_TOPICS);
		if (ret == MTP_OK) {
			st->want_topics = 0;
		} else if (ret != MTP_ERR_BUSY) {
			tclient_note(st, "Topics", ret);
			st->want_topics = 0;
		}
	}
	if (st->selected.kind != MTP_PEER_EMPTY && !st->topics_open &&
	    (st->want_history || ((st->reload_history ||
	    now >= st->history_due) && now >= st->history_after))) {
		ret = st->query[0] != '\0' ? mtpSearchMessages(st->mtp,
		    &st->selected, st->selected_topic, st->query) :
		    mtpGetHistoryPage(st->mtp, &st->selected,
		    st->selected_topic, 0);
		if (ret == MTP_OK) {
			st->want_history = st->reload_history = 0;
			st->history_due = now + 15000;
			st->history_after = now + 500;
		} else if (ret != MTP_ERR_BUSY) {
			tclient_note(st, "History", ret);
			st->want_history = st->reload_history = 0;
		}
	}
	if ((!st->dialogs_asked || st->want_dialogs ||
	    now >= st->dialogs_due) && now >= st->dialogs_after) {
		ret = mtpGetDialogs(st->mtp, MTP_MAX_DIALOGS);
		if (ret == MTP_OK) {
			st->dialogs_asked = 1;
			st->want_dialogs = 0;
			st->dialogs_due = now + 30000;
			st->dialogs_after = now + 500;
		}
	}
	if (!st->history_bottom && !st->topics_open && !st->photo_open &&
	    st->history_scroll < 100) {
		tclient_load_more(st);
	}
	if (tclient_history_matches(st) && !st->topics_open &&
	    !st->photo_open && st->query[0] == '\0' && st->history_bottom &&
	    mtpHistoryCount(st->mtp) > 0) {
		last = mtpHistoryAt(st->mtp, mtpHistoryCount(st->mtp) - 1);
		if (last->id > st->read_id &&
		    mtpReadTopic(st->mtp, &st->selected,
		    st->selected_topic, last->id) == MTP_OK) {
			st->read_id = last->id;
		}
	}
}

static void
client_cleanup(tclient_state_t *st)
{
	tclient_draft_t *draft, *next;

	mtpDestroy(st->mtp);
	if (st->kq >= 0) {
		eventClose(st->kq);
	}
	tclient_media_clear(st);
	tclient_attachment_close(st);
	if (st->ui != NULL) {
		libgDestroy(st->ui);
	}
	if (st->surface != NULL) {
		sprot_destroy_surface(st->surface);
	}
	if (st->conn != NULL) {
		sprot_disconnect(st->conn);
	}
	for (draft = st->drafts; draft != NULL; draft = next) {
		next = draft->next;
		free(draft);
	}
	free(st);
}

int
main(int argc, char **argv, char **envp)
{
	tclient_state_t *st;
	sprot_event_t event;
	int ret, i, full;

	(void)envp;
	personality(0);
	st = calloc(1, sizeof(*st));
	if (st == NULL) {
		return (1);
	}
	st->kq = st->avatar_pending = st->preview_pending = -1;
	st->running = st->dirty = st->history_bottom = 1;
	ret = tclient_parse_args(argc, argv, st);
	if (ret != 0) {
		tclient_usage();
		free(st);
		return (ret > 0 ? 0 : 1);
	}
	tclient_trace_install(st);
	if (client_surface(st) != 0 || (st->kq = eventKqueue()) < 0) {
		fprintf(stderr, "tclient: window/XML initialization failed. "
		    "Install %s.\n", TCLIENT_XML);
		client_cleanup(st);
		return (1);
	}
	while (st->running) {
		ret = sprot_poll_event(st->conn, &event, 20);
		if (ret < 0) {
			break;
		}
		for (i = 0; ret > 0 && i < 64 && st->running; i++) {
			(void)tclient_event(st, &event);
			/* Repaint before hit testing subsequent input. */
			if (event.kind == SPROT_EVENT_SURFACE_CONFIGURE ||
			    i == 63 || !st->running) {
				break;
			}
			ret = sprot_poll_event(st->conn, &event, 0);
		}
		if (ret < 0 || !st->running) {
			break;
		}
		tclient_tick(st);
		if (st->dirty) {
			full = st->dirty == 1;
			st->dirty = 0;
			tclient_ui_sync(st);
			libgHostProcessInput(st->ui);
			if (full) {
				libgInvalidateAll(st->ui);
			}
			st->repaint = libgInvalidRect(st->ui);
			(void)libgBegin(st->ui, TC_BG);
			tclient_view_draw(st);
			libgClearClip(st->ui);
			if (libgPresent(st->ui) != LIBG_OK) {
				break;
			}
			libgValidate(st->ui);
		}
		if (desktopFileDialogNeedsPaint(st->file_dialog)) {
			(void)desktopFileDialogDraw(st->file_dialog);
		}
	}
	client_cleanup(st);
	return (0);
}
