/* !DEFINES!

$define %type mtp_api as Telegram API request and response layer
$define %func mtp_send_init as function with args client
$define %func mtp_dispatch_result as function with args client, pending, reader
$define %func mtp_dispatch_error as function with args client, pending, int32_t, message
$define %func api_resend as function with args client, pending
$define %func mtp_resend_pending as function with args client
$define %func mtp_run_queued as function with args client
$define %func mtp_send_ping as function with args client
$define %func mtp_resend_request as function with args client, message id, error
$define %func mtp_send_get_password as function with args client
$define %func mtp_send_check_password as function with args client
$define %func api_verify_login as function with args client
$define %func api_confirm_login as function with args client, object
$define %func api_save_login as function with args client, user id, action

*/

/* !SPACE!

$space %internal api_send, api_parse_peer, api_parse_cache, api_parse_messages
$space %internal api_parse_dialogs, api_decode_collection, api_flood_seconds
$space %internal api_take_authorization, api_cache_find, api_cache_kind
$space %internal api_row_failed
$space %internal api_verify_login, api_confirm_login, api_save_login
$space %internal api_cache_avatar, api_live_message, api_live_object
$space %internal api_update_read
$space %internal api_update_delete, api_promote_dialog
$space %export mtp_send_init, mtp_dispatch_result, mtp_dispatch_error
$space %internal api_resend
$space %export mtp_resend_pending
$space %export mtp_run_queued, mtp_send_ping, mtp_resend_request
$space %export mtp_send_get_password, mtp_send_check_password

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

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "mtp_internal.h"

#define API_FLOOD_MAX_SEC	(24 * 60 * 60)
#define API_FLOOD_DEFAULT_SEC	30
#define API_RETRY_SALT		(1u << 0)
#define API_RETRY_CLOCK		(1u << 1)

static const char *const api_flood_prefix[] = {
	"FLOOD_WAIT_",
	"FLOOD_PREMIUM_WAIT_",
	"FLOOD_TEST_PHONE_WAIT_",
	"SLOWMODE_WAIT_",
	"TAKEOUT_INIT_DELAY_",
	"2FA_CONFIRM_WAIT_",
	"PHONE_PASSWORD_FLOOD_"
};

#define API_FLOOD_PREFIX_COUNT \
	(sizeof(api_flood_prefix) / sizeof(api_flood_prefix[0]))

static int
api_flood_seconds(int32_t code, const char *message)
{
	const char	*digits;
	size_t		len, i;
	long		value;

	if (message == NULL || message[0] == '\0') {
		return (code == 420 ? API_FLOOD_DEFAULT_SEC : 0);
	}
	for (i = 0; i < API_FLOOD_PREFIX_COUNT; i++) {
		len = strlen(api_flood_prefix[i]);
		if (strncmp(message, api_flood_prefix[i], len) != 0) {
			continue;
		}
		digits = message + len;
		if (*digits < '0' || *digits > '9') {
			return (API_FLOOD_DEFAULT_SEC);
		}
		value = 0;
		while (*digits >= '0' && *digits <= '9') {
			if (value > API_FLOOD_MAX_SEC) {
				break;
			}
			value = value * 10 + (*digits - '0');
			digits++;
		}
		if (value > API_FLOOD_MAX_SEC) {
			value = API_FLOOD_MAX_SEC;
		}
		return (value < 1 ? 1 : (int)value);
	}
	return (code == 420 ? API_FLOOD_DEFAULT_SEC : 0);
}

static int
api_parse_peer(mtp_reader_t *r, mtp_peer_t *peer)
{
	mtp_object_t	o;

	memset(peer, 0, sizeof(*peer));
	if (mtp_object_parse(r, &o) != 0) {
		return (-1);
	}
	if (strcmp(o.ctor->name, "peerUser") == 0) {
		peer->kind = MTP_PEER_USER;
		peer->id = mtp_object_i64(&o, "user_id", 0);
	} else if (strcmp(o.ctor->name, "peerChat") == 0) {
		peer->kind = MTP_PEER_CHAT;
		peer->id = mtp_object_i64(&o, "chat_id", 0);
	} else if (strcmp(o.ctor->name, "peerChannel") == 0) {
		peer->kind = MTP_PEER_CHANNEL;
		peer->id = mtp_object_i64(&o, "channel_id", 0);
	} else {
		return (-1);
	}
	return (peer->id == 0 ? -1 : 0);
}

static const mtp_peer_name_t *
api_cache_find(const mtp_client_t *c, const mtp_peer_t *peer)
{
	int	i;

	for (i = 0; i < c->name_count; i++) {
		if (c->names[i].kind == peer->kind && c->names[i].id == peer->id) {
			return (&c->names[i]);
		}
	}
	return (NULL);
}


struct api_peer_ctor {
	const char	*name;
	int32_t		kind;
	int		is_user;
	const char	*title_field;
};

static const struct api_peer_ctor api_peer_ctors[] = {
	{ "chat",		MTP_PEER_CHAT,		0, "title" },
	{ "chatForbidden",	MTP_PEER_CHAT,		0, "title" },
	{ "chatEmpty",		MTP_PEER_CHAT,		0, NULL },
	{ "channel",		MTP_PEER_CHANNEL,	0, "title" },
	{ "channelForbidden",	MTP_PEER_CHANNEL,	0, "title" },
	{ "user",		MTP_PEER_USER,		1, "first_name" },
	{ "userEmpty",		MTP_PEER_USER,		1, NULL }
};

#define API_PEER_CTOR_COUNT \
	(sizeof(api_peer_ctors) / sizeof(api_peer_ctors[0]))

static const struct api_peer_ctor *
api_cache_kind(const char *ctor, int users)
{
	size_t	i;

	for (i = 0; i < API_PEER_CTOR_COUNT; i++) {
		if (api_peer_ctors[i].is_user == users &&
		    strcmp(api_peer_ctors[i].name, ctor) == 0) {
			return (&api_peer_ctors[i]);
		}
	}
	return (NULL);
}


static void
api_row_failed(const mtp_reader_t *r, const char *what, uint32_t index,
    uint32_t count)
{
	char	why[MTP_MAX_ERROR];

	(void)mtp_reader_explain(r, why, sizeof(why));
	mtp_logf(MTP_LOG_ERROR, "%s: row %u of %u does not parse: %s", what,
	    (unsigned int)index + 1, (unsigned int)count, why);
}


static mtp_peer_name_t *
api_cache_slot(mtp_client_t *c, int32_t kind, int64_t id, int *out_fresh)
{
	int	i;

	*out_fresh = 0;
	for (i = 0; i < c->name_count; i++) {
		if (c->names[i].kind == kind && c->names[i].id == id) {
			return (&c->names[i]);
		}
	}
	if (c->name_count >= MTP_MAX_PEER_CACHE) {
		return (NULL);
	}
	*out_fresh = 1;
	return (&c->names[c->name_count]);
}


static int
api_rights_flag(const mtp_object_t *o, const char *slot, const char *field,
    int32_t *out_until)
{
	mtp_reader_t	r;
	mtp_object_t	rights;

	if (out_until != NULL) {
		*out_until = 0;
	}
	if (mtp_object_at(o, slot, &r) != 0 ||
	    mtp_object_parse(&r, &rights) != 0) {
		return (0);
	}
	if (out_until != NULL) {
		*out_until = mtp_object_i32(&rights, "until_date", 0);
	}
	return (mtp_object_has(&rights, field));
}

static void
api_parse_rights(mtp_peer_name_t *n, const mtp_object_t *o)
{
	mtp_peer_rights_t	*p;
	int32_t			until;

	p = &n->rights;
	if (o->ctor->id == MTP_ID_chatForbidden ||
	    o->ctor->id == MTP_ID_channelForbidden) {
		p->known = 1;
		p->forbidden = 1;
		return;
	}
	if (o->ctor->id != MTP_ID_chat && o->ctor->id != MTP_ID_channel) {
		return;
	}
	if (mtp_object_has(o, "min") && p->known) {
		return;
	}
	p->known = 1;
	p->forbidden = 0;
	p->creator = mtp_object_has(o, "creator");
	p->left = mtp_object_has(o, "left");
	p->deactivated = mtp_object_has(o, "deactivated");
	p->broadcast = mtp_object_has(o, "broadcast");
	p->can_post = api_rights_flag(o, "admin_rights", "post_messages", NULL);
	p->can_pin = api_rights_flag(o, "admin_rights", "pin_messages", NULL) ||
	    (p->broadcast && api_rights_flag(o, "admin_rights",
	    "edit_messages", NULL));
	p->change_info = api_rights_flag(o, "admin_rights", "change_info",
	    NULL);
	p->manage_topics = api_rights_flag(o, "admin_rights", "manage_topics",
	    NULL);
	p->banned = api_rights_flag(o, "banned_rights", "send_messages",
	    &until);
	p->banned_until = p->banned ? until : 0;
	p->restricted = api_rights_flag(o, "default_banned_rights",
	    "send_messages", NULL);
}

static int
api_cache_avatar(mtp_peer_name_t *n, const mtp_object_t *o)
{
	mtp_reader_t r;
	mtp_object_t photo;

	if (mtp_object_at(o, "photo", &r) != 0 ||
	    mtp_object_parse(&r, &photo) != 0) {
		return (0);
	}
	n->avatar.photo_id = mtp_object_i64(&photo, "photo_id", 0);
	n->avatar.dc_id = mtp_object_i32(&photo, "dc_id", 0);
	return (1);
}

static int
api_parse_cache(mtp_client_t *c, const mtp_object_t *root, const char *field,
    int users)
{
	const struct api_peer_ctor	*ck;
	mtp_peer_name_t			*n;
	mtp_reader_t			r;
	mtp_object_t			o;
	int64_t				id, access_hash;
	uint32_t			count, i;
	int				fresh, full_logged;

	if (mtp_object_vector(root, field, &r, &count) != 0) {
		return (-1);
	}
	full_logged = 0;
	for (i = 0; i < count; i++) {
		if (mtp_object_parse(&r, &o) != 0) {
			api_row_failed(&r, field, i, count);
			return (-1);
		}
		ck = api_cache_kind(o.ctor->name, users);
		if (ck == NULL) {
			mtp_logf(MTP_LOG_DEBUG, "%s: skipping %s", field,
			    o.ctor->name);
			continue;
		}
		id = mtp_object_i64(&o, "id", 0);
		if (id == 0) {
			mtp_logf(MTP_LOG_DEBUG, "%s: %s carries id 0, skipped",
			    field, o.ctor->name);
			continue;
		}

		n = api_cache_slot(c, ck->kind, id, &fresh);
		if (n == NULL) {
			if (!full_logged) {
				mtp_logf(MTP_LOG_INFO, "%s: peer cache full at "
				    "%d, %u unseen row(s) keep their id but "
				    "lose their name", field,
				    MTP_MAX_PEER_CACHE,
				    (unsigned int)(count - i));
				full_logged = 1;
			}
			continue;
		}
		if (fresh) {
			memset(n, 0, sizeof(*n));
			n->kind = ck->kind;
			n->id = id;
		}

		access_hash = mtp_object_i64(&o, "access_hash", 0);
		if (access_hash != 0) {
			n->access_hash = access_hash;
		}
		(void)api_cache_avatar(n, &o);
		if (mtp_object_has(&o, "forum")) {
			n->forum = 1;
		}
		if (!ck->is_user) {
			api_parse_rights(n, &o);
			if (mtp_object_has(&o, "username")) {
				(void)mtp_object_str(&o, "username",
				    n->username,
				    sizeof(n->username));
			}
		}
		if (ck->is_user) {
			mtp_reader_t status_r;
			mtp_object_t status;

			if (mtp_object_at(&o, "status", &status_r) == 0 &&
			    mtp_object_parse(&status_r, &status) == 0) {
				if (status.ctor->id == MTP_ID_userStatusOnline) {
					n->presence = 1;
					n->last_seen = 0;
				} else if (status.ctor->id == MTP_ID_userStatusOffline) {
					n->presence = 2;
					n->last_seen = mtp_object_i32(&status, "was_online", 0);
				}
			}
		}
		{
			char	title[MTP_MAX_NAME], last[MTP_MAX_NAME];

			title[0] = '\0';
			if (ck->title_field != NULL) {
				(void)mtp_object_str(&o, ck->title_field, title,
				    sizeof(title));
			}
			if (ck->is_user) {
				last[0] = '\0';
				(void)mtp_object_str(&o, "last_name", last, sizeof(last));
				if (last[0] != '\0') {
					snprintf(n->title, sizeof(n->title), "%s%s%s",
					    title, title[0] != '\0' ? " " : "", last);
					memcpy(title, n->title, sizeof(title));
				}
				(void)mtp_object_str(&o, "username", n->username,
				    sizeof(n->username));
				(void)mtp_object_str(&o, "phone", n->phone,
				    sizeof(n->phone));
			}
			if (title[0] == '\0' && ck->is_user) {
				(void)mtp_object_str(&o, "username", title,
				    sizeof(title));
				if (title[0] == '\0') {
					(void)mtp_object_str(&o, "last_name",
					    title, sizeof(title));
				}
			}
			if (title[0] != '\0') {
				memcpy(n->title, title, sizeof(n->title));
			}
		}
		if (fresh) {
			c->name_count++;
		}
	}
	return (r.error ? -1 : 0);
}

static int
api_parse_dialogs(mtp_client_t *c, const mtp_object_t *root)
{
	const mtp_peer_name_t	*n;
	mtp_reader_t		r, peer_r;
	mtp_object_t		o;
	mtp_dialog_t		*d;
	uint32_t		count, i, skipped;

	if (mtp_object_vector(root, "dialogs", &r, &count) != 0) {
		return (-1);
	}
	c->dialog_count = 0;
	skipped = 0;
	for (i = 0; i < count && c->dialog_count < MTP_MAX_DIALOGS; i++) {
		if (mtp_object_parse(&r, &o) != 0) {
			api_row_failed(&r, "dialogs", i, count);
			return (-1);
		}
		if (strcmp(o.ctor->name, "dialog") != 0) {
			mtp_logf(MTP_LOG_DEBUG, "dialogs: skipping %s",
			    o.ctor->name);
			skipped++;
			continue;
		}
		d = &c->dialogs[c->dialog_count];
		memset(d, 0, sizeof(*d));

		if (mtp_object_at(&o, "peer", &peer_r) != 0 ||
		    api_parse_peer(&peer_r, &d->peer) != 0) {
			mtp_logf(MTP_LOG_DEBUG, "dialogs: row %u of %u has no "
			    "usable peer, skipped", (unsigned int)i + 1,
			    (unsigned int)count);
			skipped++;
			continue;
		}
		d->top_message = mtp_object_i32(&o, "top_message", 0);
		d->unread_count = mtp_object_i32(&o, "unread_count", 0);
		d->pinned = mtp_object_has(&o, "pinned");
		d->read_inbox = mtp_object_i32(&o, "read_inbox_max_id", 0);
		d->read_outbox = mtp_object_i32(&o, "read_outbox_max_id", 0);
		{
			mtp_object_t notify;

			if (mtp_object_at(&o, "notify_settings", &peer_r) == 0 &&
			    mtp_object_parse(&peer_r, &notify) == 0) {
				d->muted = mtp_object_i32(&notify, "mute_until", 0) >
				    (int32_t)mtp_unix_time(c);
			}
		}
		n = api_cache_find(c, &d->peer);
		if (n != NULL) {
			d->peer.access_hash = n->access_hash;
			d->avatar = n->avatar;
			memcpy(d->title, n->title, sizeof(d->title));
		}
		c->dialog_count++;
	}
	if (skipped != 0) {
		mtp_logf(MTP_LOG_INFO, "dialogs: %u of %u row(s) skipped, %d "
		    "kept", (unsigned int)skipped, (unsigned int)count,
		    c->dialog_count);
	}
	return (r.error ? -1 : 0);
}

int
mtp_cache_result(mtp_client_t *c, const mtp_object_t *o)
{
	if (mtp_object_has(o, "chats") &&
	    api_parse_cache(c, o, "chats", 0) != 0) {
		return (MTP_ERR_PROTO);
	}
	if (mtp_object_has(o, "users") &&
	    api_parse_cache(c, o, "users", 1) != 0) {
		return (MTP_ERR_PROTO);
	}
	return (MTP_OK);
}

const mtp_peer_name_t *
mtp_cached_peer(const mtp_client_t *c, const mtp_peer_t *peer)
{
	if (c == NULL || peer == NULL) {
		return (NULL);
	}
	return (api_cache_find(c, peer));
}

static int
api_message(mtp_client_t *c, const mtp_object_t *o, mtp_message_t *m)
{
	const mtp_peer_name_t *n;
	mtp_reader_t r;
	mtp_object_t inner, photo;
	mtp_peer_t peer;
	const char *label;

	if (o->ctor->id != MTP_ID_message &&
	    o->ctor->id != MTP_ID_messageService &&
	    o->ctor->id != MTP_ID_updateShortMessage &&
	    o->ctor->id != MTP_ID_updateShortChatMessage) {
		return (-1);
	}
	memset(m, 0, sizeof(*m));
	m->id = mtp_object_i32(o, "id", 0);
	m->date = mtp_object_i32(o, "date", 0);
	m->out = mtp_object_has(o, "out");
	m->service = o->ctor->id == MTP_ID_messageService;
	m->edit_date = mtp_object_i32(o, "edit_date", 0);
	m->views = mtp_object_i32(o, "views", 0);
	(void)mtp_object_str(o, "message", m->text, sizeof(m->text));
	if (mtp_object_at(o, "from_id", &r) == 0 &&
	    api_parse_peer(&r, &peer) == 0) {
		m->from_id = peer.id;
		m->from_kind = peer.kind;
		n = api_cache_find(c, &peer);
		if (n != NULL) {
			snprintf(m->author, sizeof(m->author), "%s", n->title);
		}
	}
	if (o->ctor->id == MTP_ID_updateShortMessage ||
	    o->ctor->id == MTP_ID_updateShortChatMessage) {
		peer.kind = MTP_PEER_USER;
		peer.id = m->out ? c->self_id : mtp_object_i64(o,
		    o->ctor->id == MTP_ID_updateShortMessage ?
		    "user_id" : "from_id", 0);
		m->from_id = peer.id;
		m->from_kind = peer.kind;
		n = api_cache_find(c, &peer);
		if (n != NULL) {
			snprintf(m->author, sizeof(m->author), "%s", n->title);
		}
	}
	if (mtp_object_at(o, "reply_to", &r) == 0 &&
	    mtp_object_parse(&r, &inner) == 0) {
		m->reply_id = mtp_object_i32(&inner, "reply_to_msg_id", 0);
		m->topic_id = mtp_object_i32(&inner, "reply_to_top_id", 0);
		if (mtp_object_has(&inner, "forum_topic")) {
			if (m->topic_id == 0) {
				m->topic_id = m->reply_id;
			}
			/* A topic root routes a message without quoting it. */
			if (m->reply_id == m->topic_id) {
				m->reply_id = 0;
			}
		}
	}
	if (mtp_object_at(o, "fwd_from", &r) == 0 &&
	    mtp_object_parse(&r, &inner) == 0) {
		(void)mtp_object_str(&inner, "from_name", m->forwarded,
		    sizeof(m->forwarded));
		if (m->forwarded[0] == '\0') {
			snprintf(m->forwarded, sizeof(m->forwarded), "Forwarded");
		}
	}
	if (mtp_object_at(o, "media", &r) == 0 &&
	    mtp_object_parse(&r, &inner) == 0) {
		label = "Attachment";
		switch (inner.ctor->id) {
		case MTP_ID_messageMediaEmpty: label = ""; break;
		case MTP_ID_messageMediaPhoto:
			label = "Photo";
			if (mtp_object_at(&inner, "photo", &r) == 0 &&
			    mtp_object_parse(&r, &photo) == 0) {
				mtp_decode_photo(&photo, &m->photo);
			}
			break;
		case MTP_ID_messageMediaDocument: label = "File / video"; break;
		case MTP_ID_messageMediaWebPage: label = "Link"; break;
		case MTP_ID_messageMediaPoll: label = "Poll"; break;
		case MTP_ID_messageMediaContact: label = "Contact"; break;
		case MTP_ID_messageMediaGeo: label = "Location"; break;
		default: break;
		}
		snprintf(m->media_label, sizeof(m->media_label), "%s", label);
	}
	if (m->service && mtp_object_at(o, "action", &r) == 0 &&
	    mtp_object_parse(&r, &inner) == 0) {
		label = "Chat event";
		switch (inner.ctor->id) {
		case MTP_ID_messageActionChatCreate: label = "Group created"; break;
		case MTP_ID_messageActionChatEditTitle:
			label = "Chat renamed"; break;
		case MTP_ID_messageActionChatAddUser: label = "Member joined"; break;
		case MTP_ID_messageActionChatDeleteUser: label = "Member left"; break;
		case MTP_ID_messageActionPinMessage: label = "Message pinned"; break;
		case MTP_ID_messageActionPhoneCall: label = "Call"; break;
		case MTP_ID_messageActionTopicCreate: label = "Topic created"; break;
		case MTP_ID_messageActionTopicEdit: label = "Topic updated"; break;
		default: break;
		}
		snprintf(m->text, sizeof(m->text), "%s", label);
	}
	return (0);
}

static void
api_history_insert(mtp_client_t *c, const mtp_message_t *m)
{
	int i;

	for (i = 0; i < c->history_count; i++) {
		if (c->history[i].id == m->id) {
			c->history[i] = *m;
			return;
		}
	}
	if (c->history_count == MTP_MAX_HISTORY) {
		return;
	}
	i = c->history_count;
	while (i > 0 && c->history[i - 1].id > m->id) {
		c->history[i] = c->history[i - 1];
		i--;
	}
	c->history[i] = *m;
	c->history_count++;
}

static int
api_parse_messages(mtp_client_t *c, const mtp_object_t *root,
    mtp_pending_t *pending)
{
	mtp_reader_t r, pr;
	mtp_object_t o;
	mtp_message_t m;
	mtp_peer_t peer;
	uint32_t count, i;
	int j;

	if (mtp_object_vector(root, "messages", &r, &count) != 0) {
		return (-1);
	}
	for (i = 0; i < count; i++) {
		if (mtp_object_parse(&r, &o) != 0) {
			return (-1);
		}
		if (api_message(c, &o, &m) != 0) {
			continue;
		}
		if (pending->kind == MTP_REQ_DIALOGS) {
			if (mtp_object_at(&o, "peer_id", &pr) != 0 ||
			    api_parse_peer(&pr, &peer) != 0) {
				continue;
			}
			for (j = 0; j < c->dialog_count; j++) {
				if (c->dialogs[j].peer.kind != peer.kind ||
				    c->dialogs[j].peer.id != peer.id ||
				    c->dialogs[j].top_message != m.id) {
					continue;
				}
				c->dialogs[j].date = m.date;
				c->dialogs[j].last_out = m.out;
				snprintf(c->dialogs[j].preview, MTP_MAX_NAME,
				    "%s%s%s", m.media_label,
				    m.media_label[0] != '\0' && m.text[0] != '\0' ?
				    ": " : "", m.text);
			}
		} else {
			api_history_insert(c, &m);
		}
	}
	if (pending->kind != MTP_REQ_DIALOGS) {
		if (pending->offset != 0 || c->history_count <= pending->aux) {
			c->history_more = count >= (uint32_t)pending->aux;
		}
		c->history_version++;
	}
	return (0);
}


static int
api_parse_forum_topics(mtp_client_t *c, const mtp_object_t *root)
{
	mtp_reader_t	r;
	mtp_object_t	o;
	mtp_forum_topic_t	*t;
	uint32_t	count, i;

	if (mtp_object_vector(root, "topics", &r, &count) != 0) {
		return (-1);
	}
	c->forum_topic_count = 0;
	for (i = 0; i < count && c->forum_topic_count < MTP_MAX_FORUM_TOPICS; i++) {
		if (mtp_object_parse(&r, &o) != 0 ||
		    o.ctor->id != MTP_ID_forumTopic) {
			return (-1);
		}
		t = &c->forum_topics[c->forum_topic_count++];
		memset(t, 0, sizeof(*t));
		t->id = mtp_object_i32(&o, "id", 0);
		if (t->id == 0) {
			c->forum_topic_count--;
			continue;
		}
		t->top_message = mtp_object_i32(&o, "top_message", 0);
			t->unread_count = mtp_object_i32(&o, "unread_count", 0);
			t->closed = mtp_object_has(&o, "closed");
			(void)mtp_object_str(&o, "title", t->title, sizeof(t->title));
	}
	return (r.error ? -1 : 0);
}

static int
api_decode_collection(mtp_client_t *c, mtp_pending_t *p, mtp_object_t *o)
{
	const char	*stage;
	int		ret;

	stage = "chats";
	ret = api_parse_cache(c, o, "chats", 0);
	if (ret == 0) {
		stage = "users";
		ret = api_parse_cache(c, o, "users", 1);
	}
	if (ret == 0) {
		if (p->kind == MTP_REQ_DIALOGS) {
			stage = "dialogs";
			ret = api_parse_dialogs(c, o);
			if (ret == 0) {
				ret = api_parse_messages(c, o, p);
			}
		} else {
			stage = "messages";
			ret = api_parse_messages(c, o, p);
		}
	}
	if (ret != 0) {
		mtp_logf(MTP_LOG_ERROR, "%s: the %s vector stopped the decode",
		    o->ctor->name, stage);
	}
	return (ret);
}

static int
api_send(mtp_client_t *c, const void *body, size_t len, int content,
    uint32_t kind, int64_t aux)
{
	mtp_pending_t	*p;
	uint8_t		*copy;
	int64_t		msg_id;
	int		ret;

	copy = NULL;
	if (kind != MTP_REQ_NONE && mtpPendingCount(c) >= MTP_MAX_PENDING) {
		return (MTP_ERR_BUSY);
	}
	if (kind != MTP_REQ_NONE) {
		copy = (uint8_t *)malloc(len);
		if (copy == NULL) {
			return (mtp_fail(c, MTP_ERR_NOMEM,
			    "out of memory for the pending RPC body"));
		}
		memcpy(copy, body, len);
	}
	ret = mtp_send_encrypted(c, body, len, content, &msg_id);
	if (ret != MTP_OK) {
		if (copy != NULL) {
			lc_wipe(copy, len);
			free(copy);
		}
		return (ret);
	}
	if (kind == MTP_REQ_NONE) {
		return (MTP_OK);
	}
	ret = mtp_pending_add(c, msg_id, kind, aux);
	if (ret != MTP_OK) {
		lc_wipe(copy, len);
		free(copy);
		return (ret);
	}
	p = mtp_pending_find(c, msg_id);
	p->body = copy;
	p->body_len = len;
	p->content = content;
	return (MTP_OK);
}

static int
api_resend(mtp_client_t *c, mtp_pending_t *p)
{
	int64_t		msg_id;
	int		ret;

	ret = mtp_send_encrypted(c, p->body, p->body_len, p->content, &msg_id);
	if (ret == MTP_ERR_BUSY) {
		p->resend = 1;
		return (MTP_OK);
	}
	if (ret != MTP_OK) {
		return (ret);
	}
	p->resend = 0;
	p->msg_id = msg_id;
	p->deadline = mtp_now_ms() + MTP_RPC_TIMEOUT_MS;
	return (MTP_OK);
}

int
mtp_resend_pending(mtp_client_t *c)
{
	int i;

	if (c->out_len != 0) {
		return (MTP_OK);
	}
	for (i = 0; i < MTP_MAX_PENDING; i++) {
		if (c->pending[i].in_use && c->pending[i].resend) {
			return (api_resend(c, &c->pending[i]));
		}
	}
	return (MTP_OK);
}

int
mtp_resend_request(mtp_client_t *c, int64_t bad_msg_id, int32_t error_code)
{
	mtp_pending_t	*p;
	uint32_t	retry;

	p = mtp_pending_find(c, bad_msg_id);
	if (p == NULL || p->body == NULL) {
		mtp_logf(MTP_LOG_DEBUG, "resend: no pending RPC body for "
		    "msg_id=%lld", (long long)bad_msg_id);
		return (MTP_OK);
	}
	/* Salt and clock corrections may each be needed for the same RPC. */
	retry = error_code == 48 ? API_RETRY_SALT : API_RETRY_CLOCK;
	if ((p->retries & retry) != 0) {
		if (p->resend) {
			return (MTP_OK);
		}
		return (mtp_fail(c, MTP_ERR_PROTO,
		    "DC%d rejected %s again after %s correction (error %d)",
		    mtp_dc_id(c->dc_index), mtp_log_req_name(p->kind),
		    error_code == 48 ? "salt" : "clock", (int)error_code));
	}
	p->retries |= retry;
	mtp_logf(MTP_LOG_INFO, "resend: %s after error %d (salt=%016llx)",
	    mtp_log_req_name(p->kind), (int)error_code,
	    (unsigned long long)c->server_salt);
	p->deadline = mtp_now_ms() + MTP_RPC_TIMEOUT_MS;
	return (api_resend(c, p));
}

int
mtp_api_send(mtp_client_t *c, const uint8_t *query, size_t query_len,
    uint32_t kind, int64_t aux)
{
	mtp_writer_t	w;
	uint8_t		body[MTP_MAX_REQUEST];

	if (c->init_done) {
		return (api_send(c, query, query_len, 1, kind, aux));
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_invokeWithLayer);
	mtp_write_i32(&w, MTP_LAYER);
	mtp_write_u32(&w, MTP_FN_initConnection);
	mtp_write_i32(&w, 0);
	mtp_write_i32(&w, c->cfg.api_id);
	mtp_write_string(&w, c->device_model);
	mtp_write_string(&w, c->system_version);
	mtp_write_string(&w, c->app_version);
	mtp_write_string(&w, c->lang_code);
	mtp_write_string(&w, "");
	mtp_write_string(&w, c->lang_code);
	mtp_write_raw(&w, query, query_len);
	if (w.overflow) {
		return (mtp_fail(c, MTP_ERR_INVAL, "invokeWithLayer envelope plus "
		    "a %u-byte query exceeds the %u-byte request buffer",
		    (unsigned int)query_len, (unsigned int)sizeof(body)));
	}
	mtp_logf(MTP_LOG_DEBUG, "invokeWithLayer(%d) + initConnection wrapping "
	    "%s", (int)MTP_LAYER, mtp_log_req_name(kind));
	return (api_send(c, body, w.len, 1, kind, aux));
}

int
mtp_send_init(mtp_client_t *c)
{
	uint8_t	body[4];
	mtp_writer_t	w;

	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_help_getNearestDc);
	return (mtp_api_send(c, body, w.len, MTP_REQ_INIT, 0));
}


int
mtp_send_get_password(mtp_client_t *c)
{
	uint8_t		body[4];
	mtp_writer_t	w;

	if (mtp_pending_kind(c, MTP_REQ_GET_PASSWORD) != NULL) {
		return (MTP_OK);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_account_getPassword);
	return (mtp_api_send(c, body, w.len, MTP_REQ_GET_PASSWORD, 0));
}


int
mtp_send_check_password(mtp_client_t *c)
{
	uint8_t		body[8 + 2 * (MTP_DH_PRIME_SIZE + 8)];
	mtp_writer_t	w;
	int		ret;

	if (mtp_pending_kind(c, MTP_REQ_CHECK_PASSWORD) != NULL) {
		return (MTP_OK);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_auth_checkPassword);
	ret = mtp_srp_write_check(c, &w);
	if (ret != MTP_OK) {
		return (ret);
	}
	if (w.overflow) {
		return (mtp_fail(c, MTP_ERR_INVAL, "auth.checkPassword does not "
		    "fit its %u-byte buffer", (unsigned int)sizeof(body)));
	}
	mtp_logf(MTP_LOG_INFO, "checkPassword: sending the SRP proof");
	return (mtp_api_send(c, body, w.len, MTP_REQ_CHECK_PASSWORD, 0));
}


static int
api_verify_login(mtp_client_t *c)
{
	mtp_writer_t w;
	uint8_t body[8];

	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_users_getFullUser);
	mtp_write_u32(&w, MTP_ID_inputUserSelf);
	return (mtp_api_send(c, body, w.len, MTP_REQ_VERIFY_LOGIN, 0));
}

static int
api_save_login(mtp_client_t *c, int64_t id, const char *what)
{
	if (id <= 0) {
		return (mtp_fail(c, MTP_ERR_PROTO, "authorization supplied no "
		    "user id"));
	}
	c->self_id = id;
	c->verify_login = 0;
	c->authorized = 1;
	c->password_needed = 0;
	mtp_srp_reset(c);
	mtp_logf(MTP_LOG_INFO, "%s: authorized as user %lld", what,
	    (long long)c->self_id);
	if (mtp_store_save(c) != MTP_OK) {
		return (mtp_fail(c, MTP_ERR_STORE, "signed in but cannot save the "
		    "record to %s", c->auth_path));
	}
	return (MTP_OK);
}

static int
api_confirm_login(mtp_client_t *c, const mtp_object_t *o)
{
	mtp_object_t user;
	mtp_reader_t r;
	int64_t id;
	uint32_t count;

	if (!c->verify_login) {
		return (MTP_OK);
	}
	if (o->ctor->id != MTP_ID_users_userFull ||
	    mtp_object_at(o, "full_user", &r) != 0 ||
	    mtp_object_parse(&r, &user) != 0 ||
	    user.ctor->id != MTP_ID_userFull ||
	    mtp_object_vector(o, "users", &r, &count) != 0) {
		return (mtp_fail(c, MTP_ERR_PROTO, "Invalid self profile"));
	}
	id = mtp_object_i64(&user, "id", 0);
	while (count != 0 && mtp_object_parse(&r, &user) == 0) {
		if (user.ctor->id == MTP_ID_user &&
		    mtp_object_has(&user, "self") &&
		    mtp_object_i64(&user, "id", 0) == id) {
			return (api_save_login(c, id, "Login confirmed"));
		}
		count--;
	}
	return (mtp_fail(c, MTP_ERR_PROTO, "Cannot confirm the current user"));
}

static int
api_take_authorization(mtp_client_t *c, const mtp_object_t *o, const char *what)
{
	mtp_reader_t	user_r;
	mtp_object_t	user;

	if (o->ctor->id != MTP_ID_auth_authorization) {
		return (mtp_fail(c, MTP_ERR_PROTO, "%s returned %s, expected "
		    "auth.authorization", what, o->ctor->name));
	}
	if (mtp_object_at(o, "user", &user_r) != 0 ||
	    mtp_object_parse(&user_r, &user) != 0) {
		return (mtp_fail(c, MTP_ERR_PROTO, "auth.authorization has no "
		    "parsable user"));
	}
	if (strcmp(user.ctor->name, "user") != 0 &&
	    strcmp(user.ctor->name, "userEmpty") != 0) {
		return (mtp_fail(c, MTP_ERR_PROTO, "auth.authorization carries %s "
		    "where a user was expected", user.ctor->name));
	}
	return (api_save_login(c, mtp_object_i64(&user, "id", 0), what));
}

int
mtp_send_ping(mtp_client_t *c)
{
	mtp_writer_t	w;
	uint8_t		body[16];
	int64_t		ping_id;
	int		ret;

	ping_id = mtp_next_msg_id(c);
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, c->media_owner == NULL ?
	    MTP_FN_ping_delay_disconnect : MTP_FN_ping);
	mtp_write_i64(&w, ping_id);
	if (c->media_owner == NULL) {
		mtp_write_i32(&w, 60);
	}
	/* Both ping methods consume a content sequence number. */
	ret = api_send(c, body, w.len, 1, MTP_REQ_PING, 0);
	if (ret == MTP_OK) {
		c->ping_id = ping_id;
	}
	return (ret);
}


int
mtp_send_get_state(mtp_client_t *c)
{
	uint8_t		body[4];
	mtp_writer_t	w;

	if (mtp_pending_kind(c, MTP_REQ_GET_STATE) != NULL) {
		return (MTP_OK);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_updates_getState);
	mtp_logf(MTP_LOG_INFO, "getState: asking for the update baseline");
	return (mtp_api_send(c, body, w.len, MTP_REQ_GET_STATE, 0));
}

int
mtp_send_get_difference(mtp_client_t *c)
{
	uint8_t		body[32];
	mtp_writer_t	w;

	if (mtp_pending_kind(c, MTP_REQ_GET_DIFFERENCE) != NULL) {
		return (MTP_OK);
	}
	if (!c->upd_have_state) {
		return (mtp_send_get_state(c));
	}
	if (c->upd_difference_chain >= MTP_MAX_DIFFERENCE_CHAIN) {
		mtp_logf(MTP_LOG_ERROR, "getDifference: %d slices without an end, "
		    "giving up until the next update",
		    MTP_MAX_DIFFERENCE_CHAIN);
		c->upd_need_difference = 0;
		c->upd_difference_chain = 0;
		return (MTP_OK);
	}
	c->upd_need_difference = 0;
	c->upd_difference_chain++;
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_updates_getDifference);
	mtp_write_i32(&w, 0);
	mtp_write_i32(&w, c->upd_pts);
	mtp_write_i32(&w, c->upd_date);
	mtp_write_i32(&w, c->upd_qts);
	if (w.overflow) {
		return (mtp_fail(c, MTP_ERR_INVAL, "updates.getDifference does not "
		    "fit its %u-byte buffer", (unsigned int)sizeof(body)));
	}
	mtp_logf(MTP_LOG_INFO, "getDifference: pts=%d qts=%d date=%d (attempt %d)",
	    (int)c->upd_pts, (int)c->upd_qts, (int)c->upd_date,
	    c->upd_difference_chain);
	return (mtp_api_send(c, body, w.len, MTP_REQ_GET_DIFFERENCE, 0));
}

int
mtp_dispatch_error(mtp_client_t *c, mtp_pending_t *p, int32_t code,
    const char *message)
{
	int	dc_id, wait;

	mtp_logf(MTP_LOG_ERROR, "rpc_error on %s: %d %s",
	    mtp_log_req_name(p->kind), (int)code,
	    message != NULL ? message : "(no message)");
	wait = api_flood_seconds(code, message);
	if (!mtp_upload_rpc_error(c, p, code, message, wait)) {
		mtp_features_error(c, p, message);
	}
	if (wait > 0) {
		c->flood_until = mtp_now_ms() + (uint64_t)wait * 1000u;
		c->flood_kind = p->kind;
		if (p->kind == MTP_REQ_VERIFY_LOGIN) {
			return (mtp_fail(c, MTP_ERR_FLOOD,
			    "Login check rate limited. Reconnect after %d s", wait));
		}
		return (mtp_soft_fail(c, MTP_ERR_FLOOD, "%s is rate limited for "
		    "%d s (%s)", mtp_log_req_name(p->kind), wait,
		    message != NULL && message[0] != '\0' ? message : "420"));
	}
	if (p->kind == MTP_REQ_VERIFY_LOGIN) {
		if (!c->verify_login) {
			return (MTP_OK);
		}
		if (code != 401 || message == NULL ||
		    (strcmp(message, "AUTH_KEY_UNREGISTERED") != 0 &&
		    strcmp(message, "SESSION_PASSWORD_NEEDED") != 0)) {
			return (mtp_fail(c, MTP_ERR_RPC,
			    "Cannot confirm login (RPC %d)", (int)code));
		}
		c->verify_login = 0;
		if (mtp_send_get_password(c) != MTP_OK) {
			return (c->last_error);
		}
		return (mtp_soft_fail(c, MTP_ERR_AUTH,
		    "Login interrupted. Please enter your cloud password again"));
	}
	if (message != NULL && strncmp(message, "PHONE_MIGRATE_", 14) == 0 &&
	    code == 303) {
		if (message[14] < '0' || message[14] > '9') {
			return (mtp_fail(c, MTP_ERR_RPC, "server sent \"%s\", "
			    "which carries no DC id", message));
		}
		dc_id = message[14] - '0';
		c->migrate_to = mtp_dc_index_of(dc_id);
		if (c->migrate_to >= 0) {
			mtp_logf(MTP_LOG_INFO, "migrating from DC%d to DC%d, "
			    "re-handshaking there", mtp_dc_id(c->dc_index),
			    dc_id);
			c->dc_index = c->migrate_to;
			return (mtp_transport_open(c));
		}
		return (mtp_fail(c, MTP_ERR_RPC, "server redirects to DC%d, "
		    "which this build has no address for", dc_id));
	}
	if (message != NULL && strncmp(message, "SESSION_PASSWORD_NEEDED", 23) == 0) {
		c->password_needed = 1;
		mtp_srp_reset(c);
		if (mtp_send_get_password(c) != MTP_OK) {
			return (c->last_error);
		}
		return (mtp_soft_fail(c, MTP_ERR_AUTH, "this account has a cloud "
		    "password; fetching its SRP parameters"));
	}
	if (p->kind == MTP_REQ_CHECK_PASSWORD) {
		mtp_srp_reset(c);
		c->password_needed = 1;
		if (mtp_send_get_password(c) != MTP_OK) {
			return (c->last_error);
		}
		if (message != NULL &&
		    strncmp(message, "PASSWORD_HASH_INVALID", 21) == 0) {
			return (mtp_soft_fail(c, MTP_ERR_AUTH, "wrong cloud "
			    "password"));
		}
		return (mtp_soft_fail(c, MTP_ERR_RPC, "checkPassword rejected: "
		    "%d %s", (int)code,
		    message != NULL && message[0] != '\0' ? message : "unknown"));
	}
	if (p->kind == MTP_REQ_SEND_CODE || p->kind == MTP_REQ_SIGN_IN ||
	    p->kind == MTP_REQ_GET_PASSWORD) {
		return (mtp_soft_fail(c, MTP_ERR_RPC, "%s rejected: %d %s",
		    mtp_log_req_name(p->kind), (int)code,
		    message != NULL && message[0] != '\0' ? message : "unknown"));
	}
	return (mtp_soft_fail(c, MTP_ERR_RPC, "%s failed: %d %s",
	    mtp_log_req_name(p->kind), (int)code,
	    message != NULL ? message : "unknown"));
}


int
mtp_updates_is_container(uint32_t id)
{
	return (id == MTP_ID_updates || id == MTP_ID_updatesCombined ||
	    id == MTP_ID_updateShort || id == MTP_ID_updateShortMessage ||
	    id == MTP_ID_updateShortChatMessage ||
	    id == MTP_ID_updateShortSentMessage || id == MTP_ID_updatesTooLong);
}


static void
api_take_common_pts(mtp_client_t *c, const mtp_object_t *u)
{
	int32_t	pts, count;

	switch (u->ctor->id) {
	case MTP_ID_updateNewMessage:
	case MTP_ID_updateDeleteMessages:
	case MTP_ID_updateEditMessage:
	case MTP_ID_updateReadHistoryInbox:
	case MTP_ID_updateReadHistoryOutbox:
	case MTP_ID_updateReadMessagesContents:
	case MTP_ID_updateWebPage:
	case MTP_ID_updatePinnedMessages:
	case MTP_ID_updateFolderPeers:
	case MTP_ID_updateShortMessage:
	case MTP_ID_updateShortChatMessage:
	case MTP_ID_updateShortSentMessage:
		break;
	default:
		return;
	}
	pts = mtp_object_i32(u, "pts", 0);
	count = mtp_object_i32(u, "pts_count", 0);
	if (c->upd_have_state && count > 0 &&
	    (int64_t)pts - count > c->upd_pts) {
		c->upd_need_difference = 1;
		return;
	}
	if (pts > c->upd_pts) {
		c->upd_pts = pts;
	}
}

static void
api_update_presence(mtp_client_t *c, const mtp_object_t *u, int *changed)
{
	mtp_reader_t	r;
	mtp_object_t	status;
	int64_t		id;
	int		i;

	id = mtp_object_i64(u, "user_id", 0);
	if (id == 0 || mtp_object_at(u, "status", &r) != 0 ||
	    mtp_object_parse(&r, &status) != 0) {
		return;
	}
	for (i = 0; i < c->name_count; i++) {
		if (c->names[i].kind != MTP_PEER_USER || c->names[i].id != id) {
			continue;
		}
		c->names[i].presence =
		    status.ctor->id == MTP_ID_userStatusOnline ? 1 : 2;
		c->names[i].last_seen = mtp_object_i32(&status, "was_online", 0);
		*changed = 1;
		return;
	}
}


static void
api_promote_dialog(mtp_client_t *c, int index)
{
	mtp_dialog_t moved;

	if (c->dialogs[index].pinned) {
		return;
	}
	moved = c->dialogs[index];
	while (index > 0 && !c->dialogs[index - 1].pinned &&
	    c->dialogs[index - 1].date < moved.date) {
		c->dialogs[index] = c->dialogs[index - 1];
		index--;
	}
	c->dialogs[index] = moved;
}

static void
api_live_message(mtp_client_t *c, const mtp_peer_t *peer,
    const mtp_message_t *m, int unread)
{
	const mtp_peer_name_t *name;
	mtp_dialog_t *dialog;
	int i, index, fresh;

	index = -1;
	for (i = 0; i < c->dialog_count; i++) {
		if (c->dialogs[i].peer.kind == peer->kind &&
		    c->dialogs[i].peer.id == peer->id) {
			index = i;
			break;
		}
	}
	if (index < 0) {
		c->refresh_version++;
	} else {
		dialog = &c->dialogs[index];
		fresh = m->id > dialog->top_message;
		if (m->id >= dialog->top_message) {
			if (fresh && unread && !m->out &&
			    m->id > dialog->read_inbox) {
				dialog->unread_count++;
			}
			dialog->top_message = m->id;
			dialog->date = m->date;
			dialog->last_out = m->out;
			snprintf(dialog->preview, sizeof(dialog->preview),
			    "%s%s%s", m->media_label,
			    m->media_label[0] && m->text[0] ? ": " : "",
			    m->text);
			name = api_cache_find(c, peer);
			if (name != NULL) {
				dialog->peer.access_hash = name->access_hash;
				dialog->avatar = name->avatar;
				snprintf(dialog->title, sizeof(dialog->title),
				    "%s", name->title);
			}
			api_promote_dialog(c, index);
			c->dialog_version++;
		}
	}
	if (c->history_peer.kind == peer->kind &&
	    c->history_peer.id == peer->id && c->history_query[0] == '\0' &&
	    (c->history_topic == 0 || c->history_topic == m->topic_id ||
	    c->history_topic == m->id)) {
		if (c->history_count == MTP_MAX_HISTORY &&
		    m->id > c->history[c->history_count - 1].id) {
			memmove(&c->history[0], &c->history[1],
			    (MTP_MAX_HISTORY - 1) * sizeof(c->history[0]));
			c->history_count--;
		}
		api_history_insert(c, m);
		c->history_version++;
	}
}

static void
api_live_object(mtp_client_t *c, const mtp_object_t *o, int unread)
{
	mtp_message_t message;
	mtp_reader_t r;
	mtp_peer_t peer;

	memset(&peer, 0, sizeof(peer));
	if (api_message(c, o, &message) != 0) {
		c->refresh_version++;
		return;
	}
	if (o->ctor->id == MTP_ID_updateShortMessage) {
		peer.kind = MTP_PEER_USER;
		peer.id = mtp_object_i64(o, "user_id", 0);
	} else if (o->ctor->id == MTP_ID_updateShortChatMessage) {
		peer.kind = MTP_PEER_CHAT;
		peer.id = mtp_object_i64(o, "chat_id", 0);
	} else if (mtp_object_at(o, "peer_id", &r) != 0 ||
	    api_parse_peer(&r, &peer) != 0) {
		c->refresh_version++;
		return;
	}
	api_live_message(c, &peer, &message, unread);
}

static void
api_update_read(mtp_client_t *c, const mtp_object_t *u)
{
	mtp_reader_t r;
	mtp_peer_t peer;
	mtp_dialog_t *dialog;
	int32_t maximum;
	int i, inbox;

	memset(&peer, 0, sizeof(peer));
	inbox = u->ctor->id == MTP_ID_updateReadHistoryInbox ||
	    u->ctor->id == MTP_ID_updateReadChannelInbox;
	if (u->ctor->id == MTP_ID_updateReadChannelInbox ||
	    u->ctor->id == MTP_ID_updateReadChannelOutbox) {
		peer.kind = MTP_PEER_CHANNEL;
		peer.id = mtp_object_i64(u, "channel_id", 0);
	} else if (mtp_object_at(u, "peer", &r) != 0 ||
	    api_parse_peer(&r, &peer) != 0) {
		return;
	}
	maximum = mtp_object_i32(u, "max_id", 0);
	for (i = 0; i < c->dialog_count; i++) {
		dialog = &c->dialogs[i];
		if (dialog->peer.kind != peer.kind ||
		    dialog->peer.id != peer.id) {
			continue;
		}
		if (inbox && maximum >= dialog->read_inbox) {
			dialog->read_inbox = maximum;
			dialog->unread_count = mtp_object_i32(u,
			    "still_unread_count", dialog->unread_count);
		} else if (!inbox && maximum > dialog->read_outbox) {
			dialog->read_outbox = maximum;
		}
		c->dialog_version++;
		return;
	}
}

static void
api_update_delete(mtp_client_t *c, const mtp_object_t *u)
{
	mtp_reader_t r;
	int64_t channel;
	uint32_t count, i;
	int32_t id;
	int k;

	channel = mtp_object_i64(u, "channel_id", 0);
	if ((channel != 0 && (c->history_peer.kind != MTP_PEER_CHANNEL ||
	    c->history_peer.id != channel)) || (channel == 0 &&
	    c->history_peer.kind == MTP_PEER_CHANNEL) ||
	    mtp_object_vector(u, "messages", &r, &count) != 0) {
		return;
	}
	for (i = 0; i < count; i++) {
		id = mtp_read_i32(&r);
		if (r.error) {
			return;
		}
		for (k = 0; k < c->history_count; k++) {
			if (c->history[k].id == id) {
				memmove(&c->history[k], &c->history[k + 1],
				    (size_t)(c->history_count - k - 1) *
				    sizeof(c->history[0]));
				c->history_count--;
				c->history_version++;
				break;
			}
		}
	}
}

static void
api_update_one(mtp_client_t *c, const mtp_object_t *u, int *changed)
{
	mtp_reader_t r;
	mtp_object_t message;

	switch (u->ctor->id) {
	case MTP_ID_updateNewMessage:
	case MTP_ID_updateNewChannelMessage:
	case MTP_ID_updateEditMessage:
	case MTP_ID_updateEditChannelMessage:
		if (mtp_object_at(u, "message", &r) == 0 &&
		    mtp_object_parse(&r, &message) == 0) {
			api_live_object(c, &message,
			    u->ctor->id == MTP_ID_updateNewMessage ||
			    u->ctor->id == MTP_ID_updateNewChannelMessage);
		} else {
			c->refresh_version++;
		}
		*changed = 1;
		break;
	case MTP_ID_updateDeleteMessages:
	case MTP_ID_updateDeleteChannelMessages:
		api_update_delete(c, u);
		c->refresh_version++;
		*changed = 1;
		break;
	case MTP_ID_updateUserStatus:
		api_update_presence(c, u, changed);
		break;
	case MTP_ID_updateChannelTooLong:
		mtp_logf(MTP_LOG_INFO, "updateChannelTooLong for channel %lld, "
		    "forcing a refetch", (long long)mtp_object_i64(u,
		    "channel_id", 0));
		*changed = 1;
		c->refresh_version++;
		break;
	case MTP_ID_updateReadHistoryInbox:
	case MTP_ID_updateReadHistoryOutbox:
	case MTP_ID_updateReadChannelInbox:
	case MTP_ID_updateReadChannelOutbox:
		api_update_read(c, u);
		*changed = 1;
		break;
	case MTP_ID_updateDialogPinned:
	case MTP_ID_updatePinnedDialogs:
	case MTP_ID_updateNotifySettings:
	case MTP_ID_updateUserName:
	case MTP_ID_updateChannel:
		c->refresh_version++;
		*changed = 1;
		break;
	default:
		break;
	}
	api_take_common_pts(c, u);
}

static int
api_updates_vector(mtp_client_t *c, const mtp_object_t *o, int *changed)
{
	mtp_reader_t	r;
	mtp_object_t	u;
	uint32_t	count, i;

	if (mtp_object_vector(o, "updates", &r, &count) != 0) {
		return (-1);
	}
	(void)api_parse_cache(c, o, "chats", 0);
	(void)api_parse_cache(c, o, "users", 1);
	for (i = 0; i < count; i++) {
		if (mtp_object_parse(&r, &u) != 0) {
			char	why[MTP_MAX_ERROR];


			(void)mtp_reader_explain(&r, why, sizeof(why));
			mtp_logf(MTP_LOG_ERROR, "%s: member %u of %u does not "
			    "parse (%s), asking for the difference",
			    o->ctor->name, (unsigned int)i + 1,
			    (unsigned int)count, why);
			c->upd_need_difference = 1;
			return (-1);
		}
		api_update_one(c, &u, changed);
	}
	return (0);
}

int
mtp_dispatch_update(mtp_client_t *c, const mtp_object_t *o)
{
	mtp_reader_t	r;
	mtp_object_t	inner;
	int32_t		date, seq;
	int		changed;

	if (c == NULL || o == NULL || o->ctor == NULL) {
		return (MTP_ERR_INVAL);
	}
	changed = 0;
	switch (o->ctor->id) {
	case MTP_ID_updatesTooLong:
		mtp_logf(MTP_LOG_INFO, "updatesTooLong: the update sequence is "
		    "too far behind, asking for the difference");
		c->upd_need_difference = 1;
		break;
	case MTP_ID_updateShort:
		if (mtp_object_at(o, "update", &r) != 0 ||
		    mtp_object_parse(&r, &inner) != 0) {
			mtp_logf(MTP_LOG_ERROR, "updateShort carries no parsable "
			    "update, asking for the difference");
			c->upd_need_difference = 1;
			break;
		}
		api_update_one(c, &inner, &changed);
		date = mtp_object_i32(o, "date", 0);
		if (date > c->upd_date) {
			c->upd_date = date;
		}
		break;
	case MTP_ID_updateShortMessage:
	case MTP_ID_updateShortChatMessage:
		api_live_object(c, o, 1);
		changed = 1;
		api_take_common_pts(c, o);
		date = mtp_object_i32(o, "date", 0);
		if (date > c->upd_date) {
			c->upd_date = date;
		}
		break;
	case MTP_ID_updateShortSentMessage:
		changed = 1;
		c->refresh_version++;
		api_take_common_pts(c, o);
		break;
	case MTP_ID_updates:
	case MTP_ID_updatesCombined:
		(void)api_updates_vector(c, o, &changed);
		date = mtp_object_i32(o, "date", 0);
		if (date > c->upd_date) {
			c->upd_date = date;
		}

		seq = mtp_object_i32(o, "seq", 0);
		if (seq > c->upd_seq) {
			c->upd_seq = seq;
		}
		break;
	default:
		api_update_one(c, o, &changed);
		break;
	}
	if (changed) {
		c->update_version++;
	}
	return (MTP_OK);
}

static int
api_take_state(mtp_client_t *c, const mtp_object_t *state, const char *what)
{
	if (state->ctor->id != MTP_ID_updates_state) {
		return (mtp_soft_fail(c, MTP_ERR_PROTO, "%s carries %s where "
		    "updates.state was expected", what, state->ctor->name));
	}
	c->upd_pts = mtp_object_i32(state, "pts", c->upd_pts);
	c->upd_qts = mtp_object_i32(state, "qts", c->upd_qts);
	c->upd_date = mtp_object_i32(state, "date", c->upd_date);
	c->upd_seq = mtp_object_i32(state, "seq", c->upd_seq);
	c->upd_have_state = 1;
	mtp_logf(MTP_LOG_INFO, "%s: pts=%d qts=%d date=%d seq=%d", what,
	    (int)c->upd_pts, (int)c->upd_qts, (int)c->upd_date,
	    (int)c->upd_seq);
	return (MTP_OK);
}

static int
api_take_state_field(mtp_client_t *c, const mtp_object_t *o, const char *field,
    const char *what)
{
	mtp_reader_t	r;
	mtp_object_t	state;

	if (mtp_object_at(o, field, &r) != 0 ||
	    mtp_object_parse(&r, &state) != 0) {
		return (mtp_soft_fail(c, MTP_ERR_PROTO, "%s has no parsable %s",
		    what, field));
	}
	return (api_take_state(c, &state, what));
}


static int
api_take_difference(mtp_client_t *c, const mtp_object_t *o)
{
	mtp_reader_t	r;
	mtp_object_t	u;
	uint32_t	count, i;
	int		changed, ret;

	changed = 0;
	switch (o->ctor->id) {
	case MTP_ID_updates_differenceEmpty:
		c->upd_date = mtp_object_i32(o, "date", c->upd_date);
		c->upd_seq = mtp_object_i32(o, "seq", c->upd_seq);
		c->upd_have_state = 1;
		c->upd_difference_chain = 0;
		mtp_logf(MTP_LOG_DEBUG, "getDifference: nothing was missed");
		return (MTP_OK);
	case MTP_ID_updates_differenceTooLong:
		c->upd_pts = mtp_object_i32(o, "pts", c->upd_pts);
		c->upd_have_state = 1;
		c->upd_difference_chain = 0;
		c->update_version++;
		c->refresh_version++;
		mtp_logf(MTP_LOG_INFO, "getDifference: too long, resuming at "
		    "pts=%d and reloading", (int)c->upd_pts);
		return (MTP_OK);
	case MTP_ID_updates_difference:
	case MTP_ID_updates_differenceSlice:
		break;
	default:
		return (mtp_soft_fail(c, MTP_ERR_PROTO, "getDifference returned "
		    "%s, expected updates.difference*", o->ctor->name));
	}

	(void)api_parse_cache(c, o, "chats", 0);
	(void)api_parse_cache(c, o, "users", 1);
	if (mtp_object_vector(o, "new_messages", &r, &count) == 0 && count != 0) {
		changed = 1;
		mtp_logf(MTP_LOG_INFO, "getDifference: %u new message(s)",
		    (unsigned int)count);
		for (i = 0; i < count; i++) {
			if (mtp_object_parse(&r, &u) != 0) {
				c->refresh_version++;
				break;
			}
			api_live_object(c, &u, 1);
		}
	}
	if (mtp_object_vector(o, "other_updates", &r, &count) == 0) {
		for (i = 0; i < count; i++) {
			if (mtp_object_parse(&r, &u) != 0) {
				mtp_logf(MTP_LOG_ERROR, "getDifference: "
				    "other_updates row %u of %u does not parse",
				    (unsigned int)i + 1, (unsigned int)count);
				break;
			}
			api_update_one(c, &u, &changed);
		}
	}
	if (o->ctor->id == MTP_ID_updates_difference) {
		ret = api_take_state_field(c, o, "state", "getDifference");
		c->upd_difference_chain = 0;
	} else {
		ret = api_take_state_field(c, o, "intermediate_state",
		    "getDifference");
		if (ret == MTP_OK) {
			c->upd_need_difference = 1;
		}
	}
	if (changed) {
		c->update_version++;
	}
	return (ret);
}

int
mtp_dispatch_result(mtp_client_t *c, mtp_pending_t *p, mtp_reader_t *r)
{
	mtp_object_t	o;

	if (mtp_object_parse(r, &o) != 0) {
		char	why[MTP_MAX_ERROR];

		(void)mtp_reader_explain(r, why, sizeof(why));
		return (mtp_fail(c, MTP_ERR_PROTO, "%s: reply does not parse: %s",
		    mtp_log_req_name(p->kind), why));
	}
	mtp_logf(MTP_LOG_DEBUG, "result: %s -> %s", mtp_log_req_name(p->kind),
	    o.ctor->name);
	switch (p->kind) {
	case MTP_REQ_INIT:
		c->init_done = 1;
		mtp_set_state(c, MTP_STATE_READY, "initConnection accepted");
		c->next_ping = mtp_now_ms();
		return (c->verify_login ? api_verify_login(c) : MTP_OK);
	case MTP_REQ_VERIFY_LOGIN:
		return (api_confirm_login(c, &o));
	case MTP_REQ_SEND_CODE:
		if (o.ctor->id != MTP_ID_auth_sentCode) {
			return (mtp_fail(c, MTP_ERR_PROTO, "sendCode returned %s, "
			    "expected auth.sentCode", o.ctor->name));
		}
		(void)mtp_object_str(&o, "phone_code_hash", c->code_hash,
		    sizeof(c->code_hash));
		if (c->code_hash[0] == '\0') {
			return (mtp_fail(c, MTP_ERR_PROTO, "auth.sentCode carried "
			    "no phone_code_hash, so signIn cannot be built"));
		}
		mtp_logf(MTP_LOG_INFO, "sendCode: accepted, code hash received");
		return (MTP_OK);
	case MTP_REQ_SIGN_IN:
		return (api_take_authorization(c, &o, "signIn"));
	case MTP_REQ_IMPORT_AUTH:
		return (api_take_authorization(c, &o, "importAuthorization"));
	case MTP_REQ_CHECK_PASSWORD:
		return (api_take_authorization(c, &o, "checkPassword"));
	case MTP_REQ_GET_PASSWORD:
		if (mtp_srp_take_params(c, &o) != MTP_OK) {
			return (c->last_error);
		}
		c->password_needed = 1;
		return (MTP_OK);
	case MTP_REQ_DIALOGS:
		if (o.ctor->id != MTP_ID_messages_dialogs &&
		    o.ctor->id != MTP_ID_messages_dialogsSlice) {
			return (mtp_soft_fail(c, MTP_ERR_PROTO, "getDialogs "
			    "returned %s, expected messages.dialogs[Slice]",
			    o.ctor->name));
		}
		if (api_decode_collection(c, p, &o) != 0) {
			return (mtp_soft_fail(c, MTP_ERR_PROTO,
			    "cannot decode the %s collection", o.ctor->name));
		}
		mtp_logf(MTP_LOG_INFO, "getDialogs: %u dialogs, %u names cached",
		    (unsigned int)c->dialog_count, (unsigned int)c->name_count);
		c->dialog_version++;
		return (MTP_OK);
	case MTP_REQ_HISTORY:
	case MTP_REQ_TOPIC_HISTORY:
	case MTP_REQ_SEARCH_MESSAGES:
		if (p->generation != c->history_generation ||
		    p->peer.id != c->history_peer.id ||
		    p->peer.kind != c->history_peer.kind) {
			return (MTP_OK);
		}
		if (api_decode_collection(c, p, &o) != 0) {
			return (mtp_soft_fail(c, MTP_ERR_PROTO,
			    "Cannot decode message history"));
		}
		return (MTP_OK);
	case MTP_REQ_FORUM_TOPICS:
		if (o.ctor->id != MTP_ID_messages_forumTopics ||
		    api_parse_cache(c, &o, "chats", 0) != 0 ||
		    api_parse_cache(c, &o, "users", 1) != 0 ||
		    api_parse_forum_topics(c, &o) != 0) {
			return (mtp_soft_fail(c, MTP_ERR_PROTO,
			    "cannot decode messages.forumTopics"));
		}
		mtp_logf(MTP_LOG_INFO, "getForumTopics: %u topics",
		    (unsigned int)c->forum_topic_count);
		return (MTP_OK);
	case MTP_REQ_SEND_MSG:
		if (!mtp_updates_is_container(o.ctor->id)) {
			return (mtp_soft_fail(c, MTP_ERR_PROTO, "sendMessage "
			    "returned %s, which is not an Updates constructor",
			    o.ctor->name));
		}
		mtp_logf(MTP_LOG_INFO, "sendMessage: accepted, server answered %s",
		    o.ctor->name);
		return (mtp_features_result(c, p, &o));
	case MTP_REQ_GET_STATE:
		return (api_take_state(c, &o, "getState"));
	case MTP_REQ_GET_DIFFERENCE:
		return (api_take_difference(c, &o));
	case MTP_REQ_LOGOUT:
		mtp_store_forget(c);
		return (MTP_OK);
	default:
		return (mtp_features_result(c, p, &o));
	}
}

int
mtp_run_queued(mtp_client_t *c)
{
	uint32_t	kind;

	kind = c->queued_kind;
	c->queued_kind = MTP_REQ_NONE;
	if (kind != MTP_REQ_NONE) {
		mtp_logf(MTP_LOG_INFO, "replaying deferred %s now that the "
		    "session is ready", mtp_log_req_name(kind));
	}
	switch (kind) {
	case MTP_REQ_DIALOGS:
		return (mtpGetDialogs(c, c->queued_i32));
	case MTP_REQ_HISTORY:
		return (mtpGetHistory(c, &c->queued_peer, c->queued_i32,
		    c->queued_i32b));
	case MTP_REQ_FORUM_TOPICS:
		return (mtpGetForumTopics(c, &c->queued_peer, c->queued_i32));
	case MTP_REQ_SEND_MSG:
		return (c->queued_i32 > 0 ?
		    mtpSendTopicMessage(c, &c->queued_peer, c->queued_i32,
		    c->queued_text) :
		    mtpSendMessage(c, &c->queued_peer, c->queued_text));
	case MTP_REQ_READ_HISTORY:
		return (mtpReadHistory(c, &c->queued_peer, c->queued_i32));
	default:
		return (MTP_OK);
	}
}
