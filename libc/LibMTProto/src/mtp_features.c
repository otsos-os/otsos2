/* !DEFINES!
$define %type mtp_features as conversation actions, profiles and photo transfers
$define %func mtp_load_history as function with args client, peer, topic, offset,
    limit, query
$define %func mtpSendReply as function with args client, peer, topic, reply, text
$define %func mtp_features_result as function with args client, pending, object
$define %func mtp_features_error as procedure with args client, pending, message
$define %func mtp_features_step as function with args client
$define %func mtp_features_destroy as procedure with args client
$define %func mtp_decode_photo as procedure with args object, photo
$define %func mtpDownloadAvatar as function with args client, peer, avatar
*/
/* !SPACE!
$space %internal feature_gate, feature_send, feature_channel, feature_user
$space %internal feature_action, feature_profile, feature_members, feature_peers
$space %internal feature_photo_send, feature_photo_fail, feature_import_auth
$space %export mtp_load_history, mtpGetHistoryPage, mtpSearchMessages
$space %export mtpHistoryBusy, mtpHistoryMore, mtpHistoryVersion, mtpHistoryTopic
$space %export mtpSendReply, mtpEditMessage, mtpDeleteMessage, mtpReadTopic
$space %export mtpGetProfile, mtpProfile, mtpGetMembers, mtpMemberCount
$space %export mtpMemberAt, mtpSetChatTitle, mtpSetMuted, mtpSetPinned
$space %export mtpPinMessage, mtpJoinChat, mtpLeaveChat, mtpSearchPeers
$space %export mtpSearchPeerCount, mtpSearchPeerAt, mtpPeerTitle
$space %export mtpOperationVersion, mtpOperationError, mtpOperationName
$space %export mtpDownloadPhoto, mtpPhotoData, mtpPhotoBusy, mtpPhotoError
$space %export mtpPhotoVersion, mtp_decode_photo
$space %export mtpDownloadAvatar
$space %export mtp_features_result, mtp_features_error, mtp_features_step
$space %export mtp_features_destroy
*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#include "mtp_internal.h"

#define PHOTO_CHUNK	(128u * 1024u)
#define PHOTO_CONNECT	1
#define PHOTO_EXPORT	2
#define PHOTO_IMPORT	3
#define PHOTO_TRANSFER	4

static int
feature_gate(mtp_client_t *c, const mtp_peer_t *peer)
{
	if (c == NULL || (peer != NULL &&
	    (peer->kind == MTP_PEER_EMPTY || peer->id == 0))) {
		return (MTP_ERR_INVAL);
	}
	if (mtpFloodWait(c) != 0) {
		return (MTP_ERR_FLOOD);
	}
	if (!mtpIsReady(c) || !mtpIsAuthorized(c)) {
		return (MTP_ERR_NOTREADY);
	}
	return (MTP_OK);
}

static int
feature_send(mtp_client_t *c, mtp_writer_t *w, uint32_t kind,
    const mtp_peer_t *peer, int64_t aux)
{
	mtp_pending_t	*p;
	int		ret;

	if (w->overflow) {
		return (MTP_ERR_INVAL);
	}
	if ((kind == MTP_REQ_HISTORY || kind == MTP_REQ_TOPIC_HISTORY ||
	    kind == MTP_REQ_SEARCH_MESSAGES) ? mtpHistoryBusy(c) :
	    mtp_pending_kind(c, kind) != NULL) {
		return (MTP_ERR_BUSY);
	}
	ret = mtp_api_send(c, w->buf, w->len, kind, aux);
	if (ret == MTP_OK) {
		p = mtp_pending_find(c, c->last_msg_id);
		if (p != NULL && peer != NULL) {
			p->peer = *peer;
		}
	}
	return (ret);
}

static void
feature_channel(mtp_writer_t *w, const mtp_peer_t *peer)
{
	mtp_write_u32(w, MTP_ID_inputChannel);
	mtp_write_i64(w, peer->id);
	mtp_write_i64(w, peer->access_hash);
}

static void
feature_user(mtp_writer_t *w, const mtp_peer_t *peer, int64_t self)
{
	if (peer->id == self) {
		mtp_write_u32(w, MTP_ID_inputUserSelf);
	} else {
		mtp_write_u32(w, MTP_ID_inputUser);
		mtp_write_i64(w, peer->id);
		mtp_write_i64(w, peer->access_hash);
	}
}

int
mtp_load_history(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id,
    int32_t offset_id, int limit, const char *query)
{
	mtp_writer_t	w;
	mtp_pending_t	*p;
	uint8_t		body[512];
	uint32_t	kind;
	int		ret, changed;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || topic_id < 0 || offset_id < 0 || limit < 1 ||
	    limit > 100 || (query != NULL && strlen(query) >= MTP_MAX_NAME)) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	if (query == NULL) {
		query = "";
	}
	kind = query[0] != '\0' ? MTP_REQ_SEARCH_MESSAGES :
	    (topic_id != 0 ? MTP_REQ_TOPIC_HISTORY : MTP_REQ_HISTORY);
	changed = c->history_peer.kind != peer->kind ||
	    c->history_peer.id != peer->id || c->history_topic != topic_id ||
	    strcmp(c->history_query, query) != 0;
	if (mtpHistoryBusy(c) && !changed) {
		return (MTP_ERR_BUSY);
	}
	mtp_writer_init(&w, body, sizeof(body));
	if (kind == MTP_REQ_SEARCH_MESSAGES) {
		mtp_write_u32(&w, MTP_FN_messages_search);
		mtp_write_i32(&w, topic_id != 0 ? 2 : 0);
		mtp_write_peer(&w, peer);
		mtp_write_string(&w, query);
		if (topic_id != 0) {
			mtp_write_i32(&w, topic_id);
		}
		mtp_write_u32(&w, MTP_ID_inputMessagesFilterEmpty);
		mtp_write_i32(&w, 0);
		mtp_write_i32(&w, 0);
	} else {
		mtp_write_u32(&w, topic_id != 0 ? MTP_FN_messages_getReplies :
		    MTP_FN_messages_getHistory);
		mtp_write_peer(&w, peer);
		if (topic_id != 0) {
			mtp_write_i32(&w, topic_id);
		}
	}
	mtp_write_i32(&w, offset_id);
	if (kind != MTP_REQ_SEARCH_MESSAGES) {
		mtp_write_i32(&w, 0);
	}
	mtp_write_i32(&w, 0);
	mtp_write_i32(&w, limit);
	mtp_write_i32(&w, 0);
	mtp_write_i32(&w, 0);
	mtp_write_i64(&w, 0);
	if (changed) {
		ret = w.overflow ? MTP_ERR_INVAL :
		    mtp_api_send(c, w.buf, w.len, kind, limit);
		if (ret == MTP_OK) {
			mtp_pending_find(c, c->last_msg_id)->peer = *peer;
		}
	} else {
		ret = feature_send(c, &w, kind, peer, limit);
	}
	if (ret != MTP_OK) {
		return (ret);
	}
	if (changed) {
		c->history_count = 0;
		c->history_version++;
		c->history_generation++;
		c->history_more = 1;
	}
	c->history_peer = *peer;
	c->history_topic = topic_id;
	snprintf(c->history_query, sizeof(c->history_query), "%s", query);
	p = mtp_pending_find(c, c->last_msg_id);
	p->generation = c->history_generation;
	p->offset = offset_id;
	p->topic_id = topic_id;
	return (MTP_OK);
}

int
mtpGetHistoryPage(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id,
    int32_t offset_id)
{
	return (mtp_load_history(c, peer, topic_id, offset_id, MTP_HISTORY_PAGE,
	    c != NULL && offset_id != 0 ? c->history_query : ""));
}

int
mtpSearchMessages(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id,
    const char *query)
{
	return (mtp_load_history(c, peer, topic_id, 0, MTP_HISTORY_PAGE, query));
}

int
mtpHistoryBusy(const mtp_client_t *c)
{
	const mtp_pending_t *pending;
	int i;

	if (c == NULL) {
		return (0);
	}
	for (i = 0; i < MTP_MAX_PENDING; i++) {
		pending = &c->pending[i];
		if (pending->in_use && pending->generation ==
		    c->history_generation &&
		    (pending->kind == MTP_REQ_HISTORY ||
		    pending->kind == MTP_REQ_TOPIC_HISTORY ||
		    pending->kind == MTP_REQ_SEARCH_MESSAGES)) {
			return (1);
		}
	}
	return (0);
}

int
mtpHistoryMore(const mtp_client_t *c)
{
	return (c != NULL && c->history_more &&
	    c->history_count < MTP_MAX_HISTORY);
}

uint32_t
mtpHistoryVersion(const mtp_client_t *c)
{
	return (c != NULL ? c->history_version : 0);
}

int32_t
mtpHistoryTopic(const mtp_client_t *c)
{
	return (c != NULL ? c->history_topic : 0);
}

int
mtpSendReply(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id,
    int32_t reply_id, const char *text)
{
	mtp_writer_t	w;
	uint8_t		body[MTP_MAX_TEXT + 128];
	int64_t		random_id;
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || text == NULL || text[0] == '\0' ||
	    strlen(text) >= MTP_MAX_TEXT || topic_id < 0 || reply_id < 0) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	if (mtpPeerCanWrite(c, peer, topic_id) != MTP_WRITE_OK &&
	    mtpPeerCanWrite(c, peer, topic_id) != MTP_WRITE_UNKNOWN) {
		return (MTP_ERR_AUTH);
	}
	if (lc_random(&random_id, sizeof(random_id)) != 0) {
		return (MTP_ERR_CRYPTO);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_messages_sendMessage);
	mtp_write_i32(&w, (reply_id != 0 || topic_id != 0) ? 1 : 0);
	mtp_write_peer(&w, peer);
	if (reply_id != 0 || topic_id != 0) {
		mtp_write_u32(&w, MTP_ID_inputReplyToMessage);
		mtp_write_i32(&w, topic_id != 0 ? 1 : 0);
		mtp_write_i32(&w, reply_id != 0 ? reply_id : topic_id);
		if (topic_id != 0) {
			mtp_write_i32(&w, topic_id);
		}
	}
	mtp_write_string(&w, text);
	mtp_write_i64(&w, random_id);
	return (feature_send(c, &w, MTP_REQ_SEND_MSG, peer, reply_id));
}

int
mtpEditMessage(mtp_client_t *c, const mtp_peer_t *peer, int32_t id,
    const char *text)
{
	mtp_writer_t	w;
	uint8_t		body[MTP_MAX_TEXT + 64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || id <= 0 || text == NULL || text[0] == '\0' ||
	    strlen(text) >= MTP_MAX_TEXT) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_messages_editMessage);
	mtp_write_i32(&w, 1 << 11);
	mtp_write_peer(&w, peer);
	mtp_write_i32(&w, id);
	mtp_write_string(&w, text);
	return (feature_send(c, &w, MTP_REQ_EDIT_MESSAGE, peer, id));
}

int
mtpDeleteMessage(mtp_client_t *c, const mtp_peer_t *peer, int32_t id,
    int revoke)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || id <= 0) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	if (peer->kind == MTP_PEER_CHANNEL) {
		mtp_write_u32(&w, MTP_FN_channels_deleteMessages);
		feature_channel(&w, peer);
	} else {
		mtp_write_u32(&w, MTP_FN_messages_deleteMessages);
		mtp_write_i32(&w, revoke ? 1 : 0);
	}
	mtp_write_u32(&w, MTP_ID_vector);
	mtp_write_i32(&w, 1);
	mtp_write_i32(&w, id);
	return (feature_send(c, &w, MTP_REQ_DELETE_MESSAGE, peer, id));
}

int
mtpReadTopic(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id,
    int32_t max_id)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || max_id <= 0 || topic_id < 0) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	if (topic_id != 0) {
		mtp_write_u32(&w, MTP_FN_messages_readDiscussion);
		mtp_write_peer(&w, peer);
		mtp_write_i32(&w, topic_id);
	} else if (peer->kind == MTP_PEER_CHANNEL) {
		mtp_write_u32(&w, MTP_FN_channels_readHistory);
		feature_channel(&w, peer);
	} else {
		mtp_write_u32(&w, MTP_FN_messages_readHistory);
		mtp_write_peer(&w, peer);
	}
	mtp_write_i32(&w, max_id);
	ret = feature_send(c, &w, MTP_REQ_READ_HISTORY, peer, max_id);
	if (ret == MTP_OK) {
		mtp_pending_find(c, c->last_msg_id)->topic_id = topic_id;
	}
	return (ret);
}

int
mtpGetProfile(mtp_client_t *c, const mtp_peer_t *peer)
{
	mtp_writer_t	w;
	const mtp_peer_name_t	*n;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK) {
		return (ret);
	}
	mtp_writer_init(&w, body, sizeof(body));
	if (peer->kind == MTP_PEER_USER) {
		mtp_write_u32(&w, MTP_FN_users_getFullUser);
		feature_user(&w, peer, c->self_id);
	} else if (peer->kind == MTP_PEER_CHANNEL) {
		mtp_write_u32(&w, MTP_FN_channels_getFullChannel);
		feature_channel(&w, peer);
	} else {
		mtp_write_u32(&w, MTP_FN_messages_getFullChat);
		mtp_write_i64(&w, peer->id);
	}
	ret = feature_send(c, &w, MTP_REQ_PROFILE, peer, 0);
	if (ret == MTP_OK) {
		memset(&c->profile, 0, sizeof(c->profile));
		c->member_count = 0;
		c->member_peer = *peer;
		c->profile.peer = *peer;
		c->profile.busy = 1;
		n = mtp_cached_peer(c, peer);
		if (n != NULL) {
			c->profile.avatar = n->avatar;
			snprintf(c->profile.title, sizeof(c->profile.title),
			    "%s", n->title);
			c->profile.broadcast = n->rights.broadcast;
			c->profile.forum = n->forum;
		}
	}
	return (ret);
}

const mtp_profile_t *
mtpProfile(const mtp_client_t *c)
{
	return (c != NULL ? &c->profile : NULL);
}

int
mtpGetMembers(mtp_client_t *c, const mtp_peer_t *peer, int offset)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || offset < 0) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	if (peer->kind == MTP_PEER_CHAT) {
		return (mtpGetProfile(c, peer));
	}
	if (peer->kind != MTP_PEER_CHANNEL) {
		return (MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_channels_getParticipants);
	feature_channel(&w, peer);
	mtp_write_u32(&w, MTP_ID_channelParticipantsRecent);
	mtp_write_i32(&w, offset);
	mtp_write_i32(&w, MTP_MAX_MEMBERS);
	mtp_write_i64(&w, 0);
	ret = feature_send(c, &w, MTP_REQ_MEMBERS, peer, offset);
	if (ret == MTP_OK) {
		c->member_peer = *peer;
		c->member_count = 0;
	}
	return (ret);
}

int
mtpMemberCount(const mtp_client_t *c)
{
	return (c != NULL ? c->member_count : 0);
}

const mtp_member_t *
mtpMemberAt(const mtp_client_t *c, int index)
{
	return (c != NULL && index >= 0 && index < c->member_count ?
	    &c->members[index] : NULL);
}

int
mtpSetChatTitle(mtp_client_t *c, const mtp_peer_t *peer, const char *title)
{
	mtp_writer_t	w;
	uint8_t		body[MTP_MAX_NAME + 64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || title == NULL || title[0] == '\0' ||
	    strlen(title) >= MTP_MAX_NAME || peer->kind == MTP_PEER_USER) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	if (peer->kind == MTP_PEER_CHANNEL) {
		mtp_write_u32(&w, MTP_FN_channels_editTitle);
		feature_channel(&w, peer);
	} else {
		mtp_write_u32(&w, MTP_FN_messages_editChatTitle);
		mtp_write_i64(&w, peer->id);
	}
	mtp_write_string(&w, title);
	return (feature_send(c, &w, MTP_REQ_CHAT_TITLE, peer, 0));
}

int
mtpSetMuted(mtp_client_t *c, const mtp_peer_t *peer, int muted)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK) {
		return (ret);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_account_updateNotifySettings);
	mtp_write_u32(&w, MTP_ID_inputNotifyPeer);
	mtp_write_peer(&w, peer);
	mtp_write_u32(&w, MTP_ID_inputPeerNotifySettings);
	mtp_write_i32(&w, 1 << 2);
	mtp_write_i32(&w, muted ? INT32_MAX : 0);
	return (feature_send(c, &w, MTP_REQ_MUTE, peer, muted));
}

int
mtpSetPinned(mtp_client_t *c, const mtp_peer_t *peer, int pinned)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK) {
		return (ret);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_messages_toggleDialogPin);
	mtp_write_i32(&w, pinned ? 1 : 0);
	mtp_write_u32(&w, MTP_ID_inputDialogPeer);
	mtp_write_peer(&w, peer);
	return (feature_send(c, &w, MTP_REQ_PIN_CHAT, peer, pinned));
}

int
mtpPinMessage(mtp_client_t *c, const mtp_peer_t *peer, int32_t id, int unpin)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || id <= 0) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	if (!mtpPeerCanPin(c, peer)) {
		return (MTP_ERR_AUTH);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_messages_updatePinnedMessage);
	mtp_write_i32(&w, unpin ? 2 : 1);
	mtp_write_peer(&w, peer);
	mtp_write_i32(&w, id);
	return (feature_send(c, &w, MTP_REQ_PIN_MESSAGE, peer, id));
}

int
mtpJoinChat(mtp_client_t *c, const mtp_peer_t *peer)
{
	mtp_writer_t	w;
	uint8_t		body[32];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || peer->kind != MTP_PEER_CHANNEL) {
		return (ret != MTP_OK ? ret : MTP_ERR_UNSUPPORTED);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_channels_joinChannel);
	feature_channel(&w, peer);
	return (feature_send(c, &w, MTP_REQ_JOIN, peer, 0));
}

int
mtpLeaveChat(mtp_client_t *c, const mtp_peer_t *peer)
{
	mtp_writer_t	w;
	uint8_t		body[64];
	int		ret;

	ret = feature_gate(c, peer);
	if (ret != MTP_OK || peer->kind == MTP_PEER_USER) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	if (peer->kind == MTP_PEER_CHANNEL) {
		mtp_write_u32(&w, MTP_FN_channels_leaveChannel);
		feature_channel(&w, peer);
	} else {
		mtp_write_u32(&w, MTP_FN_messages_deleteChatUser);
		mtp_write_i32(&w, 0);
		mtp_write_i64(&w, peer->id);
		mtp_write_u32(&w, MTP_ID_inputUserSelf);
	}
	return (feature_send(c, &w, MTP_REQ_LEAVE, peer, 0));
}

int
mtpSearchPeers(mtp_client_t *c, const char *query)
{
	mtp_writer_t	w;
	uint8_t		body[256];
	int		ret;

	ret = feature_gate(c, NULL);
	if (ret != MTP_OK || query == NULL || strlen(query) >= MTP_MAX_NAME) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_contacts_search);
	mtp_write_i32(&w, 0);
	mtp_write_string(&w, query);
	mtp_write_i32(&w, 100);
	ret = feature_send(c, &w, MTP_REQ_SEARCH_PEERS, NULL, 0);
	if (ret == MTP_OK) {
		snprintf(c->search_query, sizeof(c->search_query), "%s", query);
		c->search_peer_count = 0;
	}
	return (ret);
}

int
mtpSearchPeerCount(const mtp_client_t *c)
{
	return (c != NULL ? c->search_peer_count : 0);
}

const mtp_dialog_t *
mtpSearchPeerAt(const mtp_client_t *c, int index)
{
	return (c != NULL && index >= 0 && index < c->search_peer_count ?
	    &c->search_peers[index] : NULL);
}

const char *
mtpPeerTitle(const mtp_client_t *c, const mtp_peer_t *peer)
{
	const mtp_peer_name_t	*n;

	n = mtp_cached_peer(c, peer);
	return (n != NULL && n->title[0] != '\0' ? n->title : "");
}

uint32_t
mtpOperationVersion(const mtp_client_t *c)
{
	return (c != NULL ? c->operation_version : 0);
}

int
mtpOperationError(const mtp_client_t *c)
{
	return (c != NULL ? c->operation_error : MTP_ERR_INVAL);
}

const char *
mtpOperationName(const mtp_client_t *c)
{
	return (c != NULL ? mtp_log_req_name(c->operation_kind) : "");
}

static void
feature_action(mtp_client_t *c, mtp_pending_t *p, int error)
{
	if (p->kind == MTP_REQ_SEND_MSG || p->kind == MTP_REQ_EDIT_MESSAGE ||
	    p->kind == MTP_REQ_DELETE_MESSAGE ||
	    (p->kind >= MTP_REQ_CHAT_TITLE && p->kind <= MTP_REQ_LEAVE)) {
		c->operation_kind = p->kind;
		c->operation_error = error;
		c->operation_version++;
	}
}

static int
feature_members(mtp_client_t *c, const mtp_object_t *o)
{
	const mtp_peer_name_t	*n;
	mtp_reader_t		r;
	mtp_object_t		member;
	mtp_member_t		*m;
	uint32_t		count, i;

	if (mtp_object_vector(o, "participants", &r, &count) != 0) {
		return (MTP_ERR_PROTO);
	}
	c->member_count = 0;
	for (i = 0; i < count && c->member_count < MTP_MAX_MEMBERS; i++) {
		if (mtp_object_parse(&r, &member) != 0) {
			return (MTP_ERR_PROTO);
		}
		m = &c->members[c->member_count];
		memset(m, 0, sizeof(*m));
		m->peer.kind = MTP_PEER_USER;
		m->peer.id = mtp_object_i64(&member, "user_id", 0);
		if (m->peer.id == 0) {
			continue;
		}
		n = mtp_cached_peer(c, &m->peer);
		if (n != NULL) {
			m->peer.access_hash = n->access_hash;
			snprintf(m->name, sizeof(m->name), "%s", n->title);
		}
		snprintf(m->role, sizeof(m->role), "%s",
		    strstr(member.ctor->name, "Creator") != NULL ? "Owner" :
		    (strstr(member.ctor->name, "Admin") != NULL ? "Admin" :
		    "Member"));
		c->member_count++;
	}
	return (MTP_OK);
}

static int
feature_profile(mtp_client_t *c, mtp_pending_t *p, const mtp_object_t *o)
{
	const mtp_peer_name_t	*n;
	mtp_reader_t		r;
	mtp_object_t		full, participants, photo;
	mtp_profile_t		*profile;

	if (p->peer.kind != c->profile.peer.kind ||
	    p->peer.id != c->profile.peer.id) {
		return (MTP_OK);
	}
	profile = &c->profile;
	profile->busy = 0;
	if (mtp_cache_result(c, o) != MTP_OK ||
	    mtp_object_at(o, p->peer.kind == MTP_PEER_USER ? "full_user" :
	    "full_chat", &r) != 0 || mtp_object_parse(&r, &full) != 0) {
		return (MTP_ERR_PROTO);
	}
	n = mtp_cached_peer(c, &p->peer);
	if (n != NULL) {
		profile->avatar = n->avatar;
		snprintf(profile->title, sizeof(profile->title), "%s", n->title);
		snprintf(profile->username, sizeof(profile->username), "%s",
		    n->username);
		snprintf(profile->phone, sizeof(profile->phone), "%s", n->phone);
		profile->can_manage = n->rights.creator || n->rights.change_info;
		profile->left = n->rights.left;
		profile->broadcast = n->rights.broadcast;
		profile->forum = n->forum;
	}
	(void)mtp_object_str(&full, "about", profile->about,
	    sizeof(profile->about));
	profile->members = mtp_object_i32(&full, "participants_count", 0);
	profile->online = mtp_object_i32(&full, "online_count", 0);
	profile->members_known = mtp_object_has(&full, "participants_count");
	profile->online_known = mtp_object_has(&full, "online_count");
	profile->can_pin = p->peer.kind == MTP_PEER_USER ?
	    (p->peer.id == c->self_id || mtp_object_has(&full,
	    "can_pin_message")) : mtpPeerCanPin(c, &p->peer);
	if (mtp_object_at(&full, p->peer.kind == MTP_PEER_USER ?
	    "profile_photo" : "chat_photo", &r) == 0 &&
	    mtp_object_parse(&r, &photo) == 0 &&
	    photo.ctor->id == MTP_ID_photo) {
		profile->avatar.photo_id = mtp_object_i64(&photo, "id", 0);
		profile->avatar.dc_id = mtp_object_i32(&photo, "dc_id", 0);
	}
	profile->pinned_id = mtp_object_i32(&full, "pinned_msg_id", 0);
	profile->can_view_members = p->peer.kind == MTP_PEER_CHAT ||
	    mtp_object_has(&full, "can_view_participants");
	if (mtp_object_at(&full, "participants", &r) == 0 &&
	    mtp_object_parse(&r, &participants) == 0) {
		c->member_peer = p->peer;
		if (feature_members(c, &participants) == MTP_OK) {
			profile->members = c->member_count;
			profile->members_known = 1;
		}
	}
	profile->loaded = 1;
	return (MTP_OK);
}

static int
feature_peers(mtp_client_t *c, const mtp_object_t *o)
{
	const mtp_peer_name_t	*n;
	mtp_reader_t		r;
	mtp_object_t		peer;
	mtp_dialog_t		*d;
	uint32_t		count, i;
	int		pass;

	if (mtp_cache_result(c, o) != MTP_OK) {
		return (MTP_ERR_PROTO);
	}
	c->search_peer_count = 0;
	for (pass = 0; pass < 2; pass++) {
		if (mtp_object_vector(o, pass == 0 ? "my_results" : "results",
		    &r, &count) != 0) {
			continue;
		}
		for (i = 0; i < count && c->search_peer_count < 128; i++) {
			if (mtp_object_parse(&r, &peer) != 0) {
				return (MTP_ERR_PROTO);
			}
			d = &c->search_peers[c->search_peer_count];
			memset(d, 0, sizeof(*d));
			d->peer.kind = peer.ctor->id == MTP_ID_peerUser ?
			    MTP_PEER_USER : (peer.ctor->id == MTP_ID_peerChat ?
			    MTP_PEER_CHAT : MTP_PEER_CHANNEL);
			d->peer.id = mtp_object_i64(&peer, "user_id",
			    mtp_object_i64(&peer, "chat_id",
			    mtp_object_i64(&peer, "channel_id", 0)));
			n = mtp_cached_peer(c, &d->peer);
			if (n == NULL) {
				continue;
			}
			d->peer.access_hash = n->access_hash;
			d->avatar = n->avatar;
			snprintf(d->title, sizeof(d->title), "%s", n->title);
			snprintf(d->preview, sizeof(d->preview), "%s%s",
			    n->username[0] != '\0' ? "@" : "", n->username);
			c->search_peer_count++;
		}
	}
	return (MTP_OK);
}

void
mtp_decode_photo(const mtp_object_t *o, mtp_photo_t *photo)
{
	mtp_reader_t	r, sizes;
	mtp_object_t	size;
	const uint8_t	*reference;
	size_t		length;
	uint32_t	count, i;
	int32_t		width, height, bytes;
	int		edge, preview_edge;

	memset(photo, 0, sizeof(*photo));
	if (o->ctor->id != MTP_ID_photo ||
	    mtp_object_at(o, "file_reference", &r) != 0) {
		return;
	}
	reference = mtp_read_bytes(&r, &length);
	if (reference == NULL || length > sizeof(photo->reference)) {
		return;
	}
	photo->id = mtp_object_i64(o, "id", 0);
	photo->access_hash = mtp_object_i64(o, "access_hash", 0);
	photo->dc_id = mtp_object_i32(o, "dc_id", 0);
	memcpy(photo->reference, reference, length);
	photo->reference_len = length;
	if (mtp_object_vector(o, "sizes", &sizes, &count) != 0) {
		photo->id = 0;
		return;
	}
	preview_edge = 0;
	for (i = 0; i < count; i++) {
		if (mtp_object_parse(&sizes, &size) != 0) {
			break;
		}
		if (size.ctor->id != MTP_ID_photoSize &&
		    size.ctor->id != MTP_ID_photoSizeProgressive) {
			continue;
		}
		width = mtp_object_i32(&size, "w", 0);
		height = mtp_object_i32(&size, "h", 0);
		bytes = mtp_object_i32(&size, "size", 0);
		if (width > 0 && width <= 2560 && height > 0 && height <= 2560 &&
		    bytes >= 0 && bytes <= (int32_t)MTP_MAX_PHOTO_BYTES) {
			if (width * height > photo->width * photo->height) {
				photo->width = width;
				photo->height = height;
				photo->size = bytes;
				(void)mtp_object_str(&size, "type", photo->type,
				    sizeof(photo->type));
			}
			edge = width > height ? width : height;
			if (preview_edge == 0 || (preview_edge > 320 &&
			    edge < preview_edge) || (edge <= 320 &&
			    edge > preview_edge)) {
				preview_edge = edge;
				photo->preview_width = width;
				photo->preview_height = height;
				photo->preview_size = bytes;
				(void)mtp_object_str(&size, "type",
				    photo->preview_type,
				    sizeof(photo->preview_type));
			}
		}
	}
	if (photo->type[0] == '\0') {
		photo->id = 0;
	}
}

static void
feature_photo_fail(mtp_client_t *c, const char *error)
{
	mtp_client_t	*owner;

	owner = c->media_owner != NULL ? c->media_owner : c;
	snprintf(owner->photo_error, sizeof(owner->photo_error), "%s", error);
	owner->photo_phase = 0;
	owner->photo_version++;
}

static int
feature_photo_send(mtp_client_t *c)
{
	mtp_writer_t	w;
	mtp_client_t	*connection;
	mtp_photo_t	*photo;
	uint8_t		body[MTP_MAX_PHOTO_REF + 96];

	photo = &c->requested_photo;
	connection = photo->dc_id == mtpDcId(c) ? c : c->media;
	if (connection == NULL || !mtpIsReady(connection) ||
	    mtp_pending_kind(connection, MTP_REQ_PHOTO_FILE) != NULL) {
		return (MTP_OK);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_upload_getFile);
	mtp_write_i32(&w, 0);
	if (photo->peer.kind != MTP_PEER_EMPTY) {
		mtp_write_u32(&w, MTP_ID_inputPeerPhotoFileLocation);
		mtp_write_i32(&w, 0);
		mtp_write_peer(&w, &photo->peer);
		mtp_write_i64(&w, photo->id);
	} else {
		mtp_write_u32(&w, MTP_ID_inputPhotoFileLocation);
		mtp_write_i64(&w, photo->id);
		mtp_write_i64(&w, photo->access_hash);
		mtp_write_bytes(&w, photo->reference, photo->reference_len);
		mtp_write_string(&w, photo->type);
	}
	mtp_write_i64(&w, (int64_t)c->photo_len);
	mtp_write_i32(&w, PHOTO_CHUNK);
	return (feature_send(connection, &w, MTP_REQ_PHOTO_FILE, NULL,
	    (int64_t)c->photo_len));
}

int
mtpDownloadAvatar(mtp_client_t *c, const mtp_peer_t *peer,
    const mtp_avatar_t *avatar)
{
	mtp_photo_t photo;

	if (peer == NULL || peer->kind == MTP_PEER_EMPTY || avatar == NULL) {
		return (MTP_ERR_INVAL);
	}
	memset(&photo, 0, sizeof(photo));
	photo.peer = *peer;
	photo.id = avatar->photo_id;
	photo.dc_id = avatar->dc_id;
	return (mtpDownloadPhoto(c, &photo));
}

int
mtpDownloadPhoto(mtp_client_t *c, const mtp_photo_t *photo)
{
	mtp_config_t	cfg;
	char		path[288];
	int		ret, index;

	ret = feature_gate(c, NULL);
	if (ret != MTP_OK || photo == NULL || photo->id == 0 ||
	    photo->reference_len > MTP_MAX_PHOTO_REF) {
		return (ret != MTP_OK ? ret : MTP_ERR_INVAL);
	}
	if (c->photo_phase != 0) {
		return (MTP_ERR_BUSY);
	}
	index = mtp_dc_index_of(photo->dc_id);
	if (index < 0) {
		return (MTP_ERR_UNSUPPORTED);
	}
	c->requested_photo = *photo;
	c->photo_len = 0;
	c->photo_error[0] = '\0';
	if (photo->dc_id == mtpDcId(c)) {
		c->photo_phase = PHOTO_TRANSFER;
		ret = feature_photo_send(c);
		if (ret != MTP_OK) {
			feature_photo_fail(c, mtpStrerror(ret));
		}
		return (ret);
	}
	if (c->media != NULL && mtpDcId(c->media) != photo->dc_id) {
		mtpDestroy(c->media);
		c->media = NULL;
	}
	if (c->media == NULL) {
		cfg = c->cfg;
		cfg.dc_index = index;
		snprintf(path, sizeof(path), "%s.media%d", c->auth_path,
		    photo->dc_id);
		cfg.auth_path = path;
		ret = mtpCreate(&cfg, c->kq, &c->media);
		if (ret != MTP_OK) {
			return (ret);
		}
		c->media->media_owner = c;
	} else if (mtpState(c->media) == MTP_STATE_FAILED) {
		ret = mtpReconnect(c->media);
		if (ret != MTP_OK) {
			return (ret);
		}
	}
	c->photo_phase = PHOTO_CONNECT;
	return (MTP_OK);
}

const uint8_t *
mtpPhotoData(const mtp_client_t *c, size_t *length)
{
	if (length != NULL) {
		*length = c != NULL ? c->photo_len : 0;
	}
	return (c != NULL ? c->photo_data : NULL);
}

int
mtpPhotoBusy(const mtp_client_t *c)
{
	return (c != NULL && c->photo_phase != 0);
}

const char *
mtpPhotoError(const mtp_client_t *c)
{
	return (c != NULL ? c->photo_error : "");
}

uint32_t
mtpPhotoVersion(const mtp_client_t *c)
{
	return (c != NULL ? c->photo_version : 0);
}

static int
feature_import_auth(mtp_client_t *c, const mtp_object_t *o)
{
	mtp_writer_t	w;
	mtp_reader_t	r;
	const uint8_t	*bytes;
	uint8_t		body[4096];
	size_t		length;

	if (c->media == NULL || mtp_object_at(o, "bytes", &r) != 0) {
		return (MTP_ERR_PROTO);
	}
	bytes = mtp_read_bytes(&r, &length);
	if (bytes == NULL || length > 4000) {
		return (MTP_ERR_PROTO);
	}
	mtp_writer_init(&w, body, sizeof(body));
	mtp_write_u32(&w, MTP_FN_auth_importAuthorization);
	mtp_write_i64(&w, mtp_object_i64(o, "id", 0));
	mtp_write_bytes(&w, bytes, length);
	c->photo_phase = PHOTO_IMPORT;
	return (feature_send(c->media, &w, MTP_REQ_IMPORT_AUTH, NULL, 0));
}

int
mtp_features_step(mtp_client_t *c)
{
	mtp_writer_t	w;
	uint8_t		body[16];
	int		ret;

	if (c->photo_phase != 0 && !mtpIsReady(c)) {
		feature_photo_fail(c, "Connection interrupted; retry the photo");
	}
	if (c->media != NULL) {
		ret = mtpStep(c->media);
		if (ret != MTP_OK && c->photo_phase != 0) {
			feature_photo_fail(c, mtpError(c->media));
		}
	}
	if (c->photo_phase == PHOTO_CONNECT && mtpIsReady(c->media)) {
		if (mtpIsAuthorized(c->media)) {
			c->photo_phase = PHOTO_TRANSFER;
		} else if (mtpIsReady(c)) {
			mtp_writer_init(&w, body, sizeof(body));
			mtp_write_u32(&w, MTP_FN_auth_exportAuthorization);
			mtp_write_i32(&w, mtpDcId(c->media));
			ret = feature_send(c, &w, MTP_REQ_EXPORT_AUTH, NULL, 0);
			if (ret == MTP_OK) {
				c->photo_phase = PHOTO_EXPORT;
			}
		}
	}
	if (c->photo_phase == PHOTO_IMPORT && mtpIsAuthorized(c->media)) {
		c->photo_phase = PHOTO_TRANSFER;
	}
	if (c->photo_phase == PHOTO_TRANSFER) {
		ret = feature_photo_send(c);
		if (ret != MTP_OK) {
			feature_photo_fail(c, mtpStrerror(ret));
		}
	}
	return (MTP_OK);
}

void
mtp_features_destroy(mtp_client_t *c)
{
	if (c->media != NULL) {
		mtpDestroy(c->media);
		c->media = NULL;
	}
	if (c->photo_data != NULL) {
		lc_wipe(c->photo_data, c->photo_cap);
		free(c->photo_data);
	}
}

void
mtp_features_error(mtp_client_t *c, mtp_pending_t *p, const char *message)
{
	mtp_upload_error(c, p, message);
	feature_action(c, p, MTP_ERR_RPC);
	if (p->kind == MTP_REQ_PROFILE) {
		c->profile.busy = 0;
	}
	if (p->kind == MTP_REQ_PHOTO_FILE || p->kind == MTP_REQ_EXPORT_AUTH ||
	    p->kind == MTP_REQ_IMPORT_AUTH) {
		feature_photo_fail(c, message != NULL ? message : "Photo failed");
	}
}

int
mtp_features_result(mtp_client_t *c, mtp_pending_t *p, const mtp_object_t *o)
{
	mtp_reader_t	r;
	mtp_object_t	updates;
	mtp_client_t	*owner;
	const uint8_t	*bytes;
	uint8_t		*data;
	size_t		length, capacity;
	int		ret, i;

	ret = MTP_OK;
	switch (p->kind) {
	case MTP_REQ_UPLOAD_PART:
	case MTP_REQ_SEND_MEDIA:
		return (mtp_upload_result(c, p, o));
	case MTP_REQ_PROFILE:
		return (feature_profile(c, p, o));
	case MTP_REQ_MEMBERS:
		if (p->peer.id != c->member_peer.id ||
		    p->peer.kind != c->member_peer.kind) {
			return (MTP_OK);
		}
		return (mtp_cache_result(c, o) != MTP_OK ? MTP_ERR_PROTO :
		    feature_members(c, o));
	case MTP_REQ_SEARCH_PEERS:
		return (feature_peers(c, o));
	case MTP_REQ_EXPORT_AUTH:
		ret = feature_import_auth(c, o);
		if (ret != MTP_OK) {
			feature_photo_fail(c, "Cannot authorize the photo server");
		}
		return (ret);
	case MTP_REQ_PHOTO_FILE:
		owner = c->media_owner != NULL ? c->media_owner : c;
		if (owner->photo_phase != PHOTO_TRANSFER) {
			return (MTP_OK);
		}
		if (o->ctor->id != MTP_ID_upload_file ||
		    mtp_object_at(o, "bytes", &r) != 0) {
			feature_photo_fail(c, "Unsupported photo server response");
			return (MTP_OK);
		}
		bytes = mtp_read_bytes(&r, &length);
		if (bytes == NULL || length > MTP_MAX_PHOTO_BYTES -
		    owner->photo_len || (size_t)p->aux != owner->photo_len) {
			feature_photo_fail(c, "Photo exceeds the 8 MiB limit");
			return (MTP_OK);
		}
		if (owner->photo_len + length > owner->photo_cap) {
			capacity = owner->photo_len + length;
			data = realloc(owner->photo_data, capacity);
			if (data == NULL) {
				feature_photo_fail(c, "Not enough memory for this photo");
				return (MTP_OK);
			}
			owner->photo_data = data;
			owner->photo_cap = capacity;
		}
		if (length != 0) {
			memcpy(owner->photo_data + owner->photo_len, bytes, length);
			owner->photo_len += length;
		}
		if (length < PHOTO_CHUNK || (owner->requested_photo.size > 0 &&
		    owner->photo_len >= (size_t)owner->requested_photo.size)) {
			owner->photo_phase = 0;
			owner->photo_version++;
		}
		return (MTP_OK);
	case MTP_REQ_READ_HISTORY:
		for (i = 0; i < c->dialog_count; i++) {
			if (c->dialogs[i].peer.kind == p->peer.kind &&
			    c->dialogs[i].peer.id == p->peer.id) {
				if (p->aux > c->dialogs[i].read_inbox) {
					c->dialogs[i].read_inbox = (int32_t)p->aux;
				}
				if (p->aux >= c->dialogs[i].top_message) {
					c->dialogs[i].unread_count = 0;
				}
			}
		}
		c->dialog_version++;
		c->update_version++;
		break;
	case MTP_REQ_DELETE_MESSAGE:
		if (c->history_peer.id == p->peer.id &&
		    c->history_peer.kind == p->peer.kind) {
			for (i = 0; i < c->history_count; i++) {
				if (c->history[i].id == p->aux) {
					memmove(&c->history[i], &c->history[i + 1],
					    (size_t)(c->history_count - i - 1) *
					    sizeof(c->history[0]));
					c->history_count--;
					c->history_version++;
					break;
				}
			}
		}
		c->refresh_version++;
		c->update_version++;
		break;
	case MTP_REQ_MUTE:
	case MTP_REQ_PIN_CHAT:
		for (i = 0; i < c->dialog_count; i++) {
			if (c->dialogs[i].peer.kind == p->peer.kind &&
			    c->dialogs[i].peer.id == p->peer.id) {
				if (p->kind == MTP_REQ_MUTE) {
					c->dialogs[i].muted = p->aux != 0;
				} else {
					c->dialogs[i].pinned = p->aux != 0;
				}
			}
		}
		c->dialog_version++;
		c->update_version++;
		break;
	default:
		if (mtp_updates_is_container(o->ctor->id)) {
			ret = mtp_dispatch_update(c, o);
		} else if (mtp_object_at(o, "updates", &r) == 0 &&
		    mtp_object_parse(&r, &updates) == 0) {
			ret = mtp_dispatch_update(c, &updates);
		}
		break;
	}
	feature_action(c, p, ret);
	return (ret);
}
