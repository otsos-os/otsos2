/* !DEFINES!
$define %func tclient_ui_init as function with args state
$define %func tclient_ui_sync as procedure with args state
$define %func tclient_choose as procedure with args state, peer, topic
$define %func tclient_open_profile as procedure with args state, peer
$define %func ui_profile as procedure with args state, ready
$define %func tclient_action as procedure with args state, action
$define %func tclient_save_draft as procedure with args state
$define %func tclient_note as procedure with args state, action, result
*/

/* !SPACE!
$space %internal ui_elem, ui_text, ui_visible, ui_enabled, ui_draft
$space %internal ui_connect, ui_send, ui_confirm, ui_members
$space %internal ui_profile
$space %export tclient_ui_init, tclient_ui_sync, tclient_choose
$space %export tclient_action, tclient_note, tclient_save_draft
$space %export tclient_load_more, tclient_select_message
$space %export tclient_history_matches, tclient_matches
$space %export tclient_dialogs_sync
$space %export tclient_open_profile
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
#include <stdlib.h>
#include <string.h>

#include "tclient.h"

static libg_elem_t *
ui_elem(tclient_state_t *st, const char *name)
{
	return (libgElemFind(st->root, name));
}

static void
ui_text(tclient_state_t *st, const char *name, const char *text)
{
	libgElemSetText(ui_elem(st, name), text);
}

static void
ui_visible(tclient_state_t *st, const char *name, int visible)
{
	libgElemSetVisible(ui_elem(st, name), visible);
}

static void
ui_enabled(tclient_state_t *st, const char *name, int enabled)
{
	libgElemSetEnabled(ui_elem(st, name), enabled);
}

int
tclient_matches(const char *text, const char *query)
{
	const unsigned char *a, *b;
	unsigned char x, y;

	if (query[0] == '\0') {
		return (1);
	}
	while (*text != '\0') {
		a = (const unsigned char *)text;
		b = (const unsigned char *)query;
		while (*a != '\0' && *b != '\0') {
			x = *a;
			y = *b;
			if (x >= 'A' && x <= 'Z') {
				x += 'a' - 'A';
			}
			if (y >= 'A' && y <= 'Z') {
				y += 'a' - 'A';
			}
			if (x != y) {
				break;
			}
			a++;
			b++;
		}
		if (*b == '\0') {
			return (1);
		}
		text++;
	}
	return (0);
}

int
tclient_history_matches(const tclient_state_t *st)
{
	const mtp_peer_t *peer;

	peer = mtpHistoryPeer(st->mtp);
	return (peer != NULL && peer->id == st->selected.id &&
	    peer->kind == st->selected.kind &&
	    mtpHistoryTopic(st->mtp) == st->selected_topic && !st->want_history);
}

void
tclient_dialogs_sync(tclient_state_t *st)
{
	const mtp_dialog_t *dialog, *local;
	int i, j, duplicate;

	st->dialog_count = 0;
	for (i = 0; i < mtpDialogCount(st->mtp); i++) {
		dialog = mtpDialogAt(st->mtp, i);
		if (tclient_matches(dialog->title, st->search) ||
		    tclient_matches(dialog->preview, st->search)) {
			st->dialog_rows[st->dialog_count++] = dialog;
		}
	}
	if (!st->global_search || st->search[0] == '\0' ||
	    strcmp(st->search_sent, st->search) != 0) {
		return;
	}
	for (i = 0; i < mtpSearchPeerCount(st->mtp); i++) {
		dialog = mtpSearchPeerAt(st->mtp, i);
		duplicate = 0;
		for (j = 0; j < st->dialog_count; j++) {
			local = st->dialog_rows[j];
			if (local->peer.kind == dialog->peer.kind &&
			    local->peer.id == dialog->peer.id) {
				duplicate = 1;
				break;
			}
		}
		if (!duplicate && st->dialog_count < TC_DIALOG_ROWS) {
			st->dialog_rows[st->dialog_count++] = dialog;
		}
	}
}

static tclient_draft_t *
ui_draft(tclient_state_t *st, int create)
{
	tclient_draft_t *draft;

	if (st->selected.kind == MTP_PEER_EMPTY) {
		return (NULL);
	}
	for (draft = st->drafts; draft != NULL; draft = draft->next) {
		if (draft->peer.id == st->selected.id &&
		    draft->peer.kind == st->selected.kind &&
		    draft->topic == st->selected_topic) {
			return (draft);
		}
	}
	if (!create) {
		return (NULL);
	}
	draft = calloc(1, sizeof(*draft));
	if (draft != NULL) {
		draft->peer = st->selected;
		draft->topic = st->selected_topic;
		draft->next = st->drafts;
		st->drafts = draft;
	}
	return (draft);
}

void
tclient_save_draft(tclient_state_t *st)
{
	tclient_draft_t *draft;

	draft = ui_draft(st, 1);
	if (draft == NULL) {
		return;
	}
	snprintf(draft->text, sizeof(draft->text), "%s", st->message);
	snprintf(draft->context, sizeof(draft->context), "%s", st->context);
	draft->reply = st->reply_id;
	draft->edit = st->edit_id;
	snprintf(
	    draft->attachment, sizeof(draft->attachment), "%s", st->attachment);
	draft->attachment_size = st->attachment_size;
	draft->attachment_photo = st->attachment_photo;
}

void
tclient_open_profile(tclient_state_t *st, const mtp_peer_t *peer)
{
	mtp_peer_t resolved;
	int ret;

	if (peer == NULL || peer->kind == MTP_PEER_EMPTY || peer->id == 0) {
		return;
	}
	resolved = *peer;
	if (resolved.access_hash == 0) {
		ret = mtpPeerById(st->mtp, resolved.kind, resolved.id,
		    &resolved);
		if (ret != MTP_OK) {
			tclient_note(st, "Profile", ret);
			return;
		}
	}
	st->profile_peer = resolved;
	st->profile_open = st->want_profile = 1;
	st->member_count = -1;
	st->member_offset = 0;
	st->rename[0] = '\0';
	st->dirty = 1;
}

void
tclient_choose(tclient_state_t *st, const mtp_peer_t *peer, int32_t topic)
{
	tclient_draft_t *draft;

	tclient_save_draft(st);
	tclient_attachment_clear(st);
	st->selected = *peer;
	st->selected_topic = topic;
	st->selected_message.id = 0;
	st->profile_open = st->confirm = 0;
	st->want_profile = 0;
	st->hit_count = 0;
	memset(&st->bottom_hit, 0, sizeof(st->bottom_hit));
	st->query[0] = st->message[0] = st->context[0] = '\0';
	st->reply_id = st->edit_id = 0;
	st->read_id = 0;
	st->anchor_id = st->history_scroll = st->topic_scroll = 0;
	st->history_bottom = 1;
	st->topics_open = topic == 0 && mtpPeerIsForum(st->mtp, peer);
	st->want_topics = st->topics_open;
	st->want_history = !st->topics_open;
	st->reload_history = 0;
	st->history_width = 0;
	draft = ui_draft(st, 0);
	if (draft != NULL) {
		snprintf(st->message, sizeof(st->message), "%s", draft->text);
		snprintf(st->context, sizeof(st->context), "%s", draft->context);
		st->reply_id = draft->reply;
		st->edit_id = draft->edit;
		snprintf(st->attachment, sizeof(st->attachment), "%s",
		    draft->attachment);
		st->attachment_size = draft->attachment_size;
		st->attachment_photo = draft->attachment_photo;
		tclient_attachment_reload(st);
	}
	st->dirty = 1;
	tclient_ui_sync(st);
	(void)libgElemFocus(ui_elem(st, "compose"));
}

void
tclient_note(tclient_state_t *st, const char *action, int ret)
{
	const char *error;

	if (ret == MTP_OK) {
		snprintf(st->status, sizeof(st->status), "%s", action);
	} else if (ret == MTP_ERR_FLOOD) {
		snprintf(st->status, sizeof(st->status),
		    "Telegram asks you to wait %d seconds", mtpFloodWait(st->mtp));
	} else {
		error = mtpError(st->mtp);
		snprintf(st->status, sizeof(st->status), "%s: %s", action,
		    error[0] != '\0' && ret == MTP_ERR_RPC ? error :
		    mtpStrerror(ret));
	}
	st->dirty = 1;
}

static void
ui_connect(tclient_state_t *st)
{
	mtp_config_t cfg;
	char *end;
	long id;
	int i, ret;

	id = strtol(st->api_id, &end, 10);
	if (id <= 0 || id > 0x7fffffffL || *end != '\0' ||
	    strlen(st->api_hash) != 32) {
		tclient_note(st, "Enter a numeric API ID and a 32 digit API hash",
		    MTP_ERR_INVAL);
		return;
	}
	for (i = 0; i < 32; i++) {
		if (!((st->api_hash[i] >= '0' && st->api_hash[i] <= '9') ||
		    (st->api_hash[i] >= 'a' && st->api_hash[i] <= 'f') ||
		    (st->api_hash[i] >= 'A' && st->api_hash[i] <= 'F'))) {
			tclient_note(st, "API hash must contain hexadecimal digits",
			    MTP_ERR_INVAL);
			return;
		}
	}
	tclient_media_clear(st);
	tclient_attachment_close(st);
	mtpDestroy(st->mtp);
	st->mtp = NULL;
	memset(&cfg, 0, sizeof(cfg));
	cfg.api_id = id;
	cfg.api_hash = st->api_hash;
	cfg.device_model = "otsos tclient";
	cfg.system_version = "otsos";
	cfg.app_version = "2.0";
	cfg.lang_code = "en";
	cfg.auth_path = "/tclient.auth";
	st->dialogs_asked = st->auth_seen = 0;
	st->history_version = st->operation_version = st->photo_version = 0;
	st->update_version = st->dialog_version = st->refresh_version = 0;
	st->dialogs_due = st->history_due = 0;
	st->global_search = 0;
	st->file_send.busy = 0;
	st->upload_seen = 0;
	st->search_pending = st->search[0] != '\0';
	ret = mtpCreate(&cfg, st->kq, &st->mtp);
	tclient_note(st, "Connecting to Telegram...", ret);
}

static void
ui_send(tclient_state_t *st)
{
	int ret;

	if (st->sent_busy || st->selected.kind == MTP_PEER_EMPTY ||
	    st->topics_open) {
		return;
	}
	if (st->attachment[0] != '\0' && st->edit_id == 0) {
		tclient_attachment_send(st);
		return;
	}
	if (st->message[0] == '\0') {
		return;
	}
	ret = st->edit_id != 0 ? mtpEditMessage(st->mtp, &st->selected,
	    st->edit_id, st->message) : mtpSendReply(st->mtp, &st->selected,
	    st->selected_topic, st->reply_id, st->message);
	if (ret == MTP_OK) {
		st->sent_busy = 1;
		st->sent_edit = st->edit_id != 0;
		st->sent_peer = st->selected;
		st->sent_topic = st->selected_topic;
		snprintf(st->sent_text, sizeof(st->sent_text), "%s", st->message);
		tclient_save_draft(st);
	}
	tclient_note(st, st->edit_id != 0 ? "Saving message..." :
	    "Sending message...", ret);
}

static void
ui_confirm(tclient_state_t *st, int everyone)
{
	int ret;

	ret = MTP_ERR_INVAL;
	if (st->confirm == TC_CONFIRM_DELETE) {
		ret = mtpDeleteMessage(st->mtp, &st->selected,
		    st->selected_message.id, everyone);
	} else if (st->confirm == TC_CONFIRM_LEAVE) {
		ret = mtpLeaveChat(st->mtp, &st->profile_peer);
	} else if (st->confirm == TC_CONFIRM_LOGOUT) {
		ret = mtpLogOut(st->mtp);
	}
	if (ret == MTP_OK) {
		st->confirm = 0;
		st->selected_message.id = 0;
	}
	tclient_note(st, "Request sent", ret);
}

void
tclient_load_more(tclient_state_t *st)
{
	const mtp_message_t *first;
	int ret;

	if (!mtpIsReady(st->mtp) || !tclient_history_matches(st) ||
	    mtpHistoryBusy(st->mtp) ||
	    !mtpHistoryMore(st->mtp) || mtpHistoryCount(st->mtp) == 0) {
		return;
	}
	first = mtpHistoryAt(st->mtp, 0);
	ret = mtpGetHistoryPage(st->mtp, &st->selected, st->selected_topic,
	    first->id);
	if (ret != MTP_OK) {
		tclient_note(st, "Older messages", ret);
	}
	st->dirty = 1;
}

void
tclient_select_message(tclient_state_t *st, int32_t id, int photo)
{
	const mtp_message_t *message;
	int i;

	for (i = 0; i < mtpHistoryCount(st->mtp); i++) {
		message = mtpHistoryAt(st->mtp, i);
		if (message->id != id || message->service) {
			continue;
		}
		st->selected_message = *message;
		st->dirty = 1;
		if (photo && message->photo.id != 0) {
			tclient_action(st, "photo");
		}
		break;
	}
}

void
tclient_action(tclient_state_t *st, const char *name)
{
	const mtp_profile_t *profile;
	const mtp_dialog_t *dialog;
	const mtp_member_t *member;
	int ret, i, selected;

	ret = MTP_OK;
	profile = mtpProfile(st->mtp);
	st->dirty = 1;
	if (st->confirm != 0 && strcmp(name, "confirm") != 0 &&
	    strcmp(name, "confirm_everyone") != 0 &&
	    strcmp(name, "cancel_confirm") != 0) {
		return;
	}
	if (strcmp(name, "connect") == 0) {
		ui_connect(st);
	} else if (strcmp(name, "send_code") == 0) {
		tclient_note(st, "Requesting code...",
		    mtpSendCode(st->mtp, st->phone));
	} else if (strcmp(name, "login") == 0) {
		tclient_note(st, "Signing in...",
		    mtpSignIn(st->mtp, st->phone, st->code));
	} else if (strcmp(name, "password") == 0) {
		tclient_note(st, "Checking password...",
		    mtpCheckPassword(st->mtp, st->password));
	} else if (strcmp(name, "change_phone") == 0) {
		mtpResetCode(st->mtp);
		st->code[0] = st->password[0] = '\0';
	} else if (strcmp(name, "reconnect") == 0) {
		ret = mtpReconnect(st->mtp);
		if (ret == MTP_OK) {
			st->dialogs_asked = 0;
			st->sent_busy = 0;
			st->reload_history = 1;
		}
		tclient_note(st, "Reconnecting...", ret);
	} else if (strcmp(name, "send") == 0) {
		ui_send(st);
	} else if (strcmp(name, "attach") == 0) {
		tclient_attachment_open(st);
	} else if (strcmp(name, "remove_attachment") == 0) {
		if (!tclient_attachment_locked(st)) {
			tclient_attachment_clear(st);
			tclient_save_draft(st);
		}
	} else if (strcmp(name, "attachment_mode") == 0) {
		if (st->attachment_can_photo &&
		    !tclient_attachment_locked(st)) {
			st->attachment_photo = !st->attachment_photo;
			tclient_save_draft(st);
		}
	} else if (strcmp(name, "cancel_upload") == 0) {
		tclient_note(st, "Cancel upload", mtpCancelUpload(st->mtp));
	} else if (strcmp(name, "refresh") == 0) {
		st->want_dialogs = st->reload_history = 1;
		st->want_topics = st->topics_open;
	} else if (strcmp(name, "search_changed") == 0) {
		st->global_search = 0;
		st->search_pending = st->search[0] != '\0';
		st->search_due = tclient_now() + 350;
		st->dialog_scroll = 0;
	} else if (strcmp(name, "global_search") == 0) {
		st->search_pending = st->search[0] != '\0';
		st->search_due = 0;
	} else if (strcmp(name, "find") == 0) {
		st->want_history = 1;
		st->anchor_id = 0;
		st->history_bottom = 1;
	} else if (strcmp(name, "clear_find") == 0) {
		st->query[0] = '\0';
		st->want_history = st->history_bottom = 1;
		st->anchor_id = 0;
	} else if (strcmp(name, "bottom") == 0) {
		st->history_bottom = 1;
		st->anchor_id = 0;
	} else if (strcmp(name, "back") == 0) {
		if (st->selected_topic != 0) {
			tclient_choose(st, &st->selected, 0);
		} else {
			tclient_save_draft(st);
			memset(&st->selected, 0, sizeof(st->selected));
			st->profile_open = st->topics_open = 0;
		}
	} else if (strcmp(name, "topics") == 0) {
		tclient_choose(st, &st->selected, 0);
	} else if (strcmp(name, "profile") == 0) {
		if (st->profile_open &&
		    st->profile_peer.kind == st->selected.kind &&
		    st->profile_peer.id == st->selected.id) {
			st->profile_open = st->want_profile = 0;
		} else {
			tclient_open_profile(st, &st->selected);
		}
	} else if (strcmp(name, "close_profile") == 0) {
		st->profile_open = st->want_profile = 0;
	} else if (strcmp(name, "message_peer") == 0) {
		tclient_choose(st, &st->profile_peer, 0);
	} else if (strcmp(name, "members") == 0) {
		st->member_offset = 0;
		tclient_note(st, "Loading participants...",
		    mtpGetMembers(st->mtp, &st->profile_peer, 0));
	} else if (strcmp(name, "next_members") == 0) {
		st->member_offset += MTP_MAX_MEMBERS;
		tclient_note(st, "Loading participants...", mtpGetMembers(st->mtp,
		    &st->profile_peer, st->member_offset));
	} else if (strcmp(name, "member") == 0) {
		selected = libgListSelected(ui_elem(st, "member_list"));
		member = mtpMemberAt(st->mtp, selected);
		if (member != NULL) {
			tclient_open_profile(st, &member->peer);
		}
	} else if (strcmp(name, "cancel_context") == 0) {
		st->reply_id = st->edit_id = 0;
		st->context[0] = '\0';
	} else if (strcmp(name, "dismiss") == 0) {
		st->selected_message.id = 0;
	} else if (strcmp(name, "reply") == 0) {
		st->reply_id = st->selected_message.id;
		st->edit_id = 0;
		snprintf(st->context, sizeof(st->context), "Reply to %s: %s",
		    st->selected_message.author, st->selected_message.text);
		(void)libgElemFocus(ui_elem(st, "compose"));
	} else if (strcmp(name, "edit") == 0 && st->selected_message.out) {
		st->edit_id = st->selected_message.id;
		st->reply_id = 0;
		snprintf(st->message, sizeof(st->message), "%s",
		    st->selected_message.text);
		snprintf(st->context, sizeof(st->context), "Editing message");
		(void)libgElemFocus(ui_elem(st, "compose"));
	} else if (strcmp(name, "photo") == 0) {
		if (st->selected_message.photo.id == 0) {
			return;
		}
		if (st->requested_photo.id != st->selected_message.photo.id) {
			libgImageFree(st->photo_image);
			st->photo_image = NULL;
		}
		st->requested_photo = st->selected_message.photo;
		st->want_photo = st->photo_image == NULL &&
		    (!st->photo_pending || st->photo_loading.id !=
		    st->requested_photo.id);
		st->photo_open = 1;
	} else if (strcmp(name, "close_photo") == 0) {
		st->photo_open = st->want_photo = 0;
	} else if (strcmp(name, "cancel_confirm") == 0) {
		st->confirm = 0;
	} else if (st->sent_busy) {
		tclient_note(st, "Wait for the message to finish sending",
		    MTP_ERR_BUSY);
	} else if (strcmp(name, "delete") == 0) {
		st->confirm = TC_CONFIRM_DELETE;
	} else if (strcmp(name, "leave") == 0) {
		st->confirm = TC_CONFIRM_LEAVE;
	} else if (strcmp(name, "logout") == 0) {
		st->confirm = TC_CONFIRM_LOGOUT;
	} else if (strcmp(name, "confirm") == 0 ||
	    strcmp(name, "confirm_everyone") == 0) {
		ui_confirm(st, strcmp(name, "confirm_everyone") == 0);
	} else if (strcmp(name, "pin_message") == 0) {
		tclient_note(st, "Pin message", mtpPinMessage(st->mtp,
		    &st->selected, st->selected_message.id, 0));
	} else if (strcmp(name, "unpin_message") == 0 && profile != NULL) {
		tclient_note(st, "Unpin message", mtpPinMessage(st->mtp,
		    &st->profile_peer, profile->pinned_id, 1));
	} else if (strcmp(name, "rename") == 0) {
		tclient_note(st, "Rename chat", mtpSetChatTitle(st->mtp,
		    &st->profile_peer, st->rename));
	} else if (strcmp(name, "join") == 0) {
		tclient_note(st, "Join chat",
		    mtpJoinChat(st->mtp, &st->profile_peer));
	} else if (strcmp(name, "mute") == 0 || strcmp(name, "pin_chat") == 0) {
		for (i = 0; i < mtpDialogCount(st->mtp); i++) {
			dialog = mtpDialogAt(st->mtp, i);
			if (dialog->peer.id == st->profile_peer.id &&
			    dialog->peer.kind == st->profile_peer.kind) {
				ret = strcmp(name, "mute") == 0 ?
				    mtpSetMuted(st->mtp, &st->profile_peer,
				    !dialog->muted) :
				    mtpSetPinned(st->mtp, &st->profile_peer,
				    !dialog->pinned);
				tclient_note(st, "Updating chat...", ret);
				break;
			}
		}
	}
}

#define UI_ACTION(name) \
static void ui_on_##name(libg_elem_t *elem, void *data) \
{ \
	(void)elem; \
	tclient_action(data, #name); \
}
UI_ACTION(connect)
UI_ACTION(send_code)
UI_ACTION(login)
UI_ACTION(password)
UI_ACTION(change_phone)
UI_ACTION(reconnect)
UI_ACTION(send)
UI_ACTION(attach)
UI_ACTION(remove_attachment)
UI_ACTION(attachment_mode)
UI_ACTION(cancel_upload)
UI_ACTION(refresh)
UI_ACTION(search_changed)
UI_ACTION(global_search)
UI_ACTION(find)
UI_ACTION(clear_find)
UI_ACTION(bottom)
UI_ACTION(back)
UI_ACTION(topics)
UI_ACTION(profile)
UI_ACTION(close_profile)
UI_ACTION(message_peer)
UI_ACTION(members)
UI_ACTION(next_members)
UI_ACTION(member)
UI_ACTION(reply)
UI_ACTION(edit)
UI_ACTION(cancel_context)
UI_ACTION(dismiss)
UI_ACTION(close_photo)
UI_ACTION(delete)
UI_ACTION(leave)
UI_ACTION(logout)
UI_ACTION(confirm)
UI_ACTION(confirm_everyone)
UI_ACTION(cancel_confirm)
UI_ACTION(pin_message)
UI_ACTION(unpin_message)
UI_ACTION(rename)
UI_ACTION(join)
UI_ACTION(mute)
UI_ACTION(pin_chat)

int
tclient_ui_init(tclient_state_t *st)
{
	static const libg_action_t actions[] = {
#define UI_BIND(name) { #name, ui_on_##name },
		UI_BIND(connect) UI_BIND(send_code) UI_BIND(login) UI_BIND(
		    password) UI_BIND(change_phone) UI_BIND(reconnect)
		    UI_BIND(send) UI_BIND(attach) UI_BIND(
			remove_attachment) UI_BIND(attachment_mode)
			UI_BIND(cancel_upload) UI_BIND(refresh) UI_BIND(
			    search_changed) UI_BIND(global_search) UI_BIND(find)
			    UI_BIND(clear_find) UI_BIND(bottom) UI_BIND(
				back) UI_BIND(topics) UI_BIND(profile)
				UI_BIND(close_profile) UI_BIND(
				    message_peer) UI_BIND(members)
				    UI_BIND(next_members) UI_BIND(
					member) UI_BIND(reply) UI_BIND(edit)
					UI_BIND(cancel_context) UI_BIND(
					    dismiss) UI_BIND(close_photo)
					    UI_BIND(delete) UI_BIND(leave) UI_BIND(
						logout) UI_BIND(confirm)
						UI_BIND(confirm_everyone) UI_BIND(
						    cancel_confirm)
						    UI_BIND(pin_message) UI_BIND(
							unpin_message)
							UI_BIND(rename) UI_BIND(
							    join) UI_BIND(mute)
							    UI_BIND(pin_chat)
#undef UI_BIND
	};
	int count;

	if (libgLoadXmlFile(st->ui, TCLIENT_XML, &st->root) != LIBG_OK) {
		return (-1);
	}
	count = 0;
#define UI_STRING(field) \
	st->bindings[count++] = (libg_binding_t){ #field, st->field, \
	    sizeof(st->field), LIBG_BIND_STRING }
	UI_STRING(api_id);
	UI_STRING(api_hash);
	UI_STRING(phone);
	UI_STRING(code);
	UI_STRING(password);
	UI_STRING(message);
	UI_STRING(search);
	UI_STRING(query);
	UI_STRING(context);
	UI_STRING(rename);
	UI_STRING(status);
#undef UI_STRING
	if (libgXmlBind(st->root, st->bindings, count, actions,
	    sizeof(actions) / sizeof(actions[0]), st) != LIBG_OK) {
		return (-1);
	}
	st->dialogs = ui_elem(st, "dialogs");
	st->messages = ui_elem(st, "messages");
	st->photo_canvas = ui_elem(st, "photo_canvas");
	if (st->dialogs == NULL || st->messages == NULL ||
	    st->photo_canvas == NULL) {
		return (-1);
	}
	libgHostSetRoot(st->ui, st->root);
	(void)libgElemFocus(ui_elem(st, "api_id"));
	snprintf(st->status, sizeof(st->status), "Welcome to Telegram");
	return (0);
}

static void
ui_members(tclient_state_t *st)
{
	const mtp_member_t *member;
	int i;

	for (i = 0; i < mtpMemberCount(st->mtp); i++) {
		member = mtpMemberAt(st->mtp, i);
		st->member_rows[i].text = member->name;
		st->member_rows[i].detail = member->role;
	}
	(void)libgListSetRows(ui_elem(st, "member_list"), st->member_rows, i);
}

static void
ui_profile(tclient_state_t *st, int ready)
{
	const mtp_profile_t *profile;
	const mtp_dialog_t *dialog;
	const char *title, *presence;
	char info[256];
	int i, matches, loaded, human, broadcast, forum, in_dialogs;

	if (!st->profile_open) {
		return;
	}
	profile = mtpProfile(st->mtp);
	matches = profile != NULL && profile->peer.kind ==
	    st->profile_peer.kind && profile->peer.id == st->profile_peer.id;
	loaded = matches && profile->loaded && !st->want_profile;
	human = st->profile_peer.kind == MTP_PEER_USER;
	broadcast = matches && profile->broadcast;
	forum = mtpPeerIsForum(st->mtp, &st->profile_peer);
	title = matches && profile->title[0] != '\0' ? profile->title :
	    mtpPeerTitle(st->mtp, &st->profile_peer);
	ui_text(st, "profile_kind", human ? "Profile" :
	    (broadcast ? "Channel" : (forum ? "Forum" : "Group")));
	ui_text(st, "profile_title", title[0] != '\0' ? title : "Profile");
	presence = human ? mtpPeerPresence(st->mtp, &st->profile_peer) : "";
	ui_text(st, "profile_presence", st->want_profile ||
	    (matches && profile->busy) ? "Loading profile..." : presence);
	ui_visible(st, "profile_presence", human || !loaded);
	info[0] = '\0';
	if (loaded) {
		snprintf(info, sizeof(info), "%s%s%s%s",
		    profile->username[0] ? "@" : "", profile->username,
		    human && profile->phone[0] ? "  " : "",
		    human ? profile->phone : "");
	}
	ui_text(st, "profile_identity", info);
	ui_visible(st, "profile_identity", info[0] != '\0');
	ui_text(st, "message_peer", human ? "Message" : "Open chat");
	ui_enabled(st, "message_peer", ready);
	ui_text(st, "about_label", human ? "Bio" : "Description");
	ui_visible(st, "about_label", loaded && profile->about[0] != '\0');
	ui_visible(st, "about", loaded && profile->about[0] != '\0');
	info[0] = '\0';
	if (!human && loaded && profile->members_known) {
		if (profile->online_known && !broadcast) {
			snprintf(info, sizeof(info), "%d members, %d online",
			    profile->members, profile->online);
		} else {
			snprintf(info, sizeof(info), "%d %s", profile->members,
			    broadcast ? "subscribers" : "members");
		}
	}
	ui_text(st, "member_count", info);
	ui_visible(st, "member_count", info[0] != '\0');
	ui_text(st, "participants", broadcast ? "Subscribers" : "Participants");
	ui_visible(st, "member_tools", !human && loaded &&
	    profile->can_view_members);
	ui_visible(st, "member_list", !human && loaded &&
	    profile->can_view_members);
	ui_visible(st, "rename_row", !human && loaded && profile->can_manage);
	ui_visible(st, "join", loaded && profile->left &&
	    st->profile_peer.kind == MTP_PEER_CHANNEL);
	ui_visible(st, "leave", !human && loaded && !profile->left);
	ui_visible(st, "unpin_message", loaded && profile->pinned_id > 0 &&
	    profile->can_pin);
	ui_enabled(st, "next_members", ready &&
	    mtpMemberCount(st->mtp) == MTP_MAX_MEMBERS);
	ui_members(st);
	in_dialogs = 0;
	for (i = 0; i < mtpDialogCount(st->mtp); i++) {
		dialog = mtpDialogAt(st->mtp, i);
		if (dialog->peer.id == st->profile_peer.id &&
		    dialog->peer.kind == st->profile_peer.kind) {
			in_dialogs = 1;
			ui_text(st, "mute", dialog->muted ? "Unmute" : "Mute");
			ui_text(st, "pin_chat", dialog->pinned ? "Unpin chat" :
			    "Pin chat");
			break;
		}
	}
	ui_visible(st, "profile_chat_actions", in_dialogs);
}

void
tclient_ui_sync(tclient_state_t *st)
{
	const mtp_forum_topic_t *topic;
	char title[256];
	int auth, ready, selected, writing, compact, i, same_send, sidebar;

	tclient_dialogs_sync(st);
	auth = mtpIsAuthorized(st->mtp);
	ready = mtpIsReady(st->mtp);
	selected = st->selected.kind != MTP_PEER_EMPTY;
	compact = st->width < 760;
	ui_visible(st, "login_panel", !auth);
	ui_visible(st, "workspace", auth && !st->photo_open);
	ui_visible(st, "photo_panel", auth && st->photo_open);
	ui_enabled(st, "workspace", st->confirm == 0);
	ui_visible(st, "credentials", st->mtp == NULL);
	ui_visible(st, "phone_step", st->mtp != NULL &&
	    !mtpCodeHashPresent(st->mtp) && !mtpPasswordNeeded(st->mtp));
	ui_visible(st, "code_step", mtpCodeHashPresent(st->mtp) &&
	    !mtpPasswordNeeded(st->mtp));
	ui_visible(st, "password_step", mtpPasswordNeeded(st->mtp));
	ui_enabled(st, "send_code", ready && st->flood_shown == 0);
	ui_enabled(st, "sign_in", ready && st->flood_shown == 0);
	ui_enabled(st, "check_password", mtpPasswordReady(st->mtp) &&
	    !mtpPasswordBusy(st->mtp) && st->flood_shown == 0);
	ui_text(st, "password_hint", mtpPasswordHint(st->mtp));
	ui_visible(st, "reconnect", st->mtp != NULL && !ready);
	ui_visible(st, "sidebar", !compact || !selected);
	sidebar = st->width / 3;
	if (sidebar < 320) {
		sidebar = 320;
	}
	if (sidebar > 380) {
		sidebar = 380;
	}
	libgElemSetSize(ui_elem(st, "sidebar"), compact ? st->width :
	    sidebar, LIBG_SIZE_AUTO);
	ui_visible(st, "thread", (!compact || selected) &&
	    !(st->profile_open && st->width < 1000));
	ui_visible(st, "profile_panel", st->profile_open);
	libgElemSetSize(ui_elem(st, "profile_panel"),
	    st->width < 1000 ? st->width : 300, LIBG_SIZE_AUTO);
	ui_visible(st, "chat_header", selected);
	ui_visible(st, "find_row", selected && !st->topics_open);
	ui_visible(st, "composer_row", selected && !st->topics_open);
	ui_visible(st, "message_actions", selected &&
	    st->selected_message.id != 0 && !st->topics_open);
	ui_visible(st, "context_row", st->reply_id != 0 || st->edit_id != 0);
	ui_text(st, "list_title", st->search[0] ? "Search" : "Chats");
	snprintf(title, sizeof(title), "%s", mtpPeerTitle(st->mtp, &st->selected));
	if (st->selected_topic != 0) {
		for (i = 0; i < mtpForumTopicCount(st->mtp); i++) {
			topic = mtpForumTopicAt(st->mtp, i);
			if (topic->id == st->selected_topic) {
				snprintf(title, sizeof(title), "%s / %s",
				    mtpPeerTitle(st->mtp, &st->selected), topic->title);
			}
		}
	}
	ui_text(st, "chat_title", title[0] != '\0' ? title : "Conversation");
	ui_visible(st, "topics", selected &&
	    mtpPeerIsForum(st->mtp, &st->selected));
	writing = mtpPeerCanWrite(st->mtp, &st->selected, st->selected_topic);
	same_send = st->sent_busy && st->sent_peer.kind == st->selected.kind &&
	    st->sent_peer.id == st->selected.id &&
	    st->sent_topic == st->selected_topic;
	ui_enabled(st, "compose",
	    ready && !same_send && !tclient_attachment_locked(st) &&
		(writing == MTP_WRITE_OK || writing == MTP_WRITE_UNKNOWN));
	ui_enabled(st, "send",
	    ready && !st->sent_busy &&
		(st->attachment[0] == '\0' || st->edit_id != 0 ||
		    !mtpUploadBusy(st->mtp)) &&
		(writing == MTP_WRITE_OK || writing == MTP_WRITE_UNKNOWN));
	ui_enabled(st, "attach",
	    ready && !tclient_attachment_locked(st) && !same_send &&
		st->edit_id == 0 &&
		(writing == MTP_WRITE_OK || writing == MTP_WRITE_UNKNOWN));
	ui_text(st, "send",
	    st->sent_busy || tclient_attachment_locked(st)
		? "Sending..."
		: (st->edit_id != 0 ? "Save" : "Send"));
	ui_text(st, "chat_info", st->topics_open ? "Choose a topic" :
	    ((writing == MTP_WRITE_OK || writing == MTP_WRITE_UNKNOWN) ?
	    (st->selected.kind == MTP_PEER_USER ?
	    mtpPeerPresence(st->mtp, &st->selected) : "") :
	    mtpWriteRestrictionText(writing)));
	ui_enabled(st, "edit", st->selected_message.out && !st->sent_busy);
	ui_visible(st, "pin_message", mtpPeerCanPin(st->mtp, &st->selected));
	ui_enabled(st, "pin_message", ready);
	ui_visible(st, "confirm_dialog", st->confirm != 0);
	ui_visible(st, "confirm_everyone", st->confirm == TC_CONFIRM_DELETE &&
	    st->selected.kind != MTP_PEER_CHANNEL);
	ui_text(st, "confirm_text", st->confirm == TC_CONFIRM_DELETE ?
	    "Delete the selected message?" : (st->confirm == TC_CONFIRM_LEAVE ?
	    "Leave this chat? You may need an invitation to return." :
	    "Log out of your Telegram account?"));
	ui_text(st, "confirm", st->confirm == TC_CONFIRM_DELETE ? "Delete" :
	    (st->confirm == TC_CONFIRM_LEAVE ? "Leave" : "Log out"));
	ui_profile(st, ready);
	tclient_attachment_sync(st);
	if (st->flood_shown > 0) {
		snprintf(st->status, sizeof(st->status),
		    "Telegram asks you to wait %d seconds", st->flood_shown);
	}
}
