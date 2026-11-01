/* !DEFINES!
$define %type tclient_state as XML host, conversation and asynchronous actions
$define %type tclient_draft as saved composer for a peer and forum topic
$define %type tclient_hit as visible message rectangle
$define %type tclient_avatar as bounded peer photo cache entry
$define %type tclient_preview as bounded conversation photo cache entry
$define %type tclient_file_send as captured attachment, caption and recipient
$define %func tclient_attachment_open as procedure with args state
$define %func tclient_attachment_reload as procedure with args state
$define %func tclient_attachment_clear as procedure with args state
$define %func tclient_attachment_close as procedure with args state
$define %func tclient_attachment_send as procedure with args state
$define %func tclient_attachment_tick as procedure with args state
$define %func tclient_attachment_sync as procedure with args state
$define %func tclient_attachment_draw as procedure with args state
$define %func tclient_attachment_locked as function with args state
$define %func tclient_avatar_image as function with args state, dialog
$define %func tclient_media_tick as procedure with args state, milliseconds
$define %func tclient_dialogs_sync as procedure with args state
$define %func tclient_damage as procedure with args state, rectangle
$define %func tclient_now as function with args void
$define %func tclient_ui_init as function with args state
$define %func tclient_ui_sync as procedure with args state
$define %func tclient_view_draw as procedure with args state
$define %func tclient_tick as procedure with args state
$define %func tclient_open_profile as procedure with args state, peer
$define %func tclient_peer_avatar_image as function with args state, peer,
    avatar
$define %func tclient_preview_image as function with args state, photo
*/

/* !SPACE!
$space %export tclient_state_t, tclient_draft_t, tclient_hit_t
$space %export tclient_preview_t
$space %export tclient_ui_init, tclient_ui_sync, tclient_view_draw
$space %export tclient_choose, tclient_save_draft, tclient_note
$space %export tclient_action, tclient_load_more, tclient_select_message
$space %export tclient_event, tclient_tick, tclient_present
$space %export tclient_parse_args, tclient_usage, tclient_trace_install
$space %export tclient_trace, tclient_matches, tclient_history_matches
$space %export tclient_avatar_image, tclient_media_tick, tclient_media_clear
$space %export tclient_dialogs_sync, tclient_damage, tclient_now
$space %export tclient_open_profile, tclient_peer_avatar_image
$space %export tclient_preview_image
$space %export tclient_file_send_t
$space %export tclient_attachment_open, tclient_attachment_reload
$space %export tclient_attachment_clear, tclient_attachment_close
$space %export tclient_attachment_send, tclient_attachment_tick
$space %export tclient_attachment_sync, tclient_attachment_draw
$space %export tclient_attachment_locked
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

#ifndef TCLIENT_H
#define TCLIENT_H

#include <libg.h>
#include <desktop_dialog.h>
#include <mtproto.h>
#include <sprot/client.h>

#define TCLIENT_WIDTH	1120
#define TCLIENT_HEIGHT	760
#define TCLIENT_XML	"/usr/share/tclient/tclient.xml"
#define TC_BG		0xff101b26U
#define TC_PANEL	0xff172635U
#define TC_INCOMING	0xff213448U
#define TC_OUTGOING	0xff26566bU
#define TC_TEXT		0xffe8f1f7U
#define TC_MUTED	0xff9dafbfU
#define TC_ACCENT	0xff53b8edU
#define TC_ROW		72
#define TC_AVATARS	128
#define TC_PREVIEWS	32
#define TC_PREVIEW_BYTES	(32u * 1024u * 1024u)
#define TC_DIALOG_ROWS	(MTP_MAX_DIALOGS + 128)

#define TC_CONFIRM_DELETE	1
#define TC_CONFIRM_LEAVE	2
#define TC_CONFIRM_LOGOUT	3

typedef struct tclient_draft {
	struct tclient_draft	*next;
	mtp_peer_t		peer;
	int32_t			topic, reply, edit;
	char			text[MTP_MAX_TEXT];
	char			context[MTP_MAX_NAME];
	char attachment[DESKTOP_FILE_PATH_MAX];
	uint64_t attachment_size;
	int attachment_photo;
} tclient_draft_t;

typedef struct tclient_file_send {
	mtp_peer_t peer;
	char path[DESKTOP_FILE_PATH_MAX], caption[MTP_MAX_TEXT];
	int32_t topic, reply;
	int photo, busy;
} tclient_file_send_t;

typedef struct tclient_hit {
	mtp_peer_t	sender;
	libg_rect_t	rect, photo, reply, author;
	int32_t		reply_id;
	int32_t		id;
} tclient_hit_t;

typedef struct tclient_avatar {
	libg_image_t	*image;
	mtp_peer_t	peer;
	mtp_avatar_t	photo;
	uint64_t	used, retry;
} tclient_avatar_t;

typedef struct tclient_preview {
	mtp_photo_t	photo;
	libg_image_t	*image;
	uint64_t	used, retry;
	size_t		bytes;
} tclient_preview_t;

typedef struct tclient_state {
	sprot_connection_t	*conn;
	sprot_surface_t		*surface;
	libg_context_t		*ui;
	libg_elem_t		*root, *dialogs, *messages, *photo_canvas;
	libg_image_t		*photo_image;
	libg_image_t *attachment_image;
	desktop_file_dialog_t *file_dialog;
	mtp_client_t		*mtp;
	tclient_draft_t		*drafts;
	tclient_file_send_t file_send;
	mtp_peer_t		selected, sent_peer, profile_peer;
	mtp_message_t		selected_message;
	mtp_photo_t		requested_photo, photo_loading;
	libg_rect_t		repaint, bottom_hit;
	const mtp_dialog_t	*dialog_rows[TC_DIALOG_ROWS];
	libg_binding_t		bindings[12];
	libg_list_row_t		member_rows[MTP_MAX_MEMBERS];
	tclient_hit_t		hits[MTP_MAX_HISTORY];
	tclient_avatar_t	avatars[TC_AVATARS];
	tclient_preview_t	previews[TC_PREVIEWS];
	size_t			preview_bytes;
	int			kq, running, dirty, verbose;
	int			width, height, mouse_x, mouse_y;
	uint32_t		buttons;
	int			dialogs_asked, want_history, want_topics;
	int			want_dialogs, reload_history;
	int			profile_open, photo_open, topics_open;
	int			global_search, confirm;
	int			search_pending, dialog_count, want_photo;
	int			avatar_pending, preview_pending, photo_pending;
	int			want_profile;
	int			profile_busy_seen, profile_loaded_seen;
	int			sent_busy, sent_edit, sent_topic;
	int			dialog_scroll, history_scroll, topic_scroll;
	int			history_height, history_width, history_bottom;
	int			layout_y[MTP_MAX_HISTORY];
	int			layout_h[MTP_MAX_HISTORY];
	int			layout_w[MTP_MAX_HISTORY];
	int			drag, drag_y, drag_start, member_offset;
	int			anchor_y, anchor_id, hit_count, member_count;
	int			state_seen, pending_seen, auth_seen, code_seen;
	int			password_seen, flood_shown, read_id;
	int32_t			selected_topic, reply_id, edit_id;
	uint32_t		update_version, history_version;
	uint32_t		operation_version, photo_version;
	uint32_t		dialog_version, refresh_version, history_seen;
	uint32_t upload_seen;
	uint64_t		now_ms, search_due, dialogs_due, history_due;
	uint64_t		avatar_serial, dialogs_after, history_after;
	uint64_t		preview_serial;
	uint64_t attachment_size;
	int attachment_photo, attachment_can_photo;
	char attachment[DESKTOP_FILE_PATH_MAX];
	char attachment_directory[DESKTOP_FILE_PATH_MAX];
	char			api_id[16], api_hash[64];
	char			phone[MTP_MAX_PHONE], code[32];
	char			password[MTP_MAX_PASSWORD];
	char			message[MTP_MAX_TEXT], sent_text[MTP_MAX_TEXT];
	char			search[MTP_MAX_NAME], query[MTP_MAX_NAME];
	char			search_sent[MTP_MAX_NAME];
	char			context[MTP_MAX_NAME], rename[MTP_MAX_NAME];
	char			status[MTP_MAX_ERROR];
} tclient_state_t;

uint64_t tclient_now(void);
void	tclient_damage(tclient_state_t *st, libg_rect_t rect);
void	tclient_dialogs_sync(tclient_state_t *st);
libg_image_t *tclient_avatar_image(tclient_state_t *st,
	    const mtp_dialog_t *dialog);
libg_image_t *tclient_peer_avatar_image(tclient_state_t *st,
	    const mtp_peer_t *peer, const mtp_avatar_t *avatar);
libg_image_t *tclient_preview_image(tclient_state_t *st,
	    const mtp_photo_t *photo);
void	tclient_media_tick(tclient_state_t *st, uint64_t now);
void	tclient_media_clear(tclient_state_t *st);
void
tclient_attachment_open(tclient_state_t *st);
void
tclient_attachment_reload(tclient_state_t *st);
void
tclient_attachment_clear(tclient_state_t *st);
void
tclient_attachment_close(tclient_state_t *st);
void
tclient_attachment_send(tclient_state_t *st);
void
tclient_attachment_tick(tclient_state_t *st);
void
tclient_attachment_sync(tclient_state_t *st);
void
tclient_attachment_draw(tclient_state_t *st);
int
tclient_attachment_locked(const tclient_state_t *st);
int	tclient_present(void *userdata, const struct srapi_region *region);
int	tclient_ui_init(tclient_state_t *st);
void	tclient_ui_sync(tclient_state_t *st);
void	tclient_view_draw(tclient_state_t *st);
void	tclient_choose(tclient_state_t *st, const mtp_peer_t *peer,
	    int32_t topic);
void	tclient_open_profile(tclient_state_t *st, const mtp_peer_t *peer);
void	tclient_save_draft(tclient_state_t *st);
void	tclient_note(tclient_state_t *st, const char *action, int ret);
void	tclient_action(tclient_state_t *st, const char *name);
void	tclient_load_more(tclient_state_t *st);
void	tclient_select_message(tclient_state_t *st, int32_t id, int photo);
int	tclient_event(tclient_state_t *st, const sprot_event_t *event);
void	tclient_tick(tclient_state_t *st);
int	tclient_matches(const char *text, const char *query);
int	tclient_history_matches(const tclient_state_t *st);
int	tclient_parse_args(int argc, char **argv, tclient_state_t *st);
void	tclient_usage(void);
void	tclient_trace_install(tclient_state_t *st);
void	tclient_trace(const tclient_state_t *st, const char *fmt, ...);

#endif
