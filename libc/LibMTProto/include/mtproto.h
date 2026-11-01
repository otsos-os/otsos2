/* !DEFINES!

$define %type mtp_client as opaque MTProto connection and session state
$define %type mtp_config as connection parameters supplied by the caller
$define %type mtp_peer as resolved conversation identity
$define %type mtp_dialog as one chat list row
$define %type mtp_message as one decoded message
$define %type mtp_photo as downloadable Telegram photo location
$define %type mtp_avatar as small peer photo location
$define %type mtp_upload_status as asynchronous local file transfer progress
$define %func mtpSendFile as function with args client, peer, topic, reply,
    path, caption, photo
$define %func mtpUploadStatus as function with args client
$define %func mtpUploadBusy as function with args client
$define %func mtpCancelUpload as function with args client
$define %func mtpDialogVersion as function with args client
$define %func mtpRefreshVersion as function with args client
$define %func mtpDownloadAvatar as function with args client, peer, avatar
$define %type mtp_profile as user or chat profile
$define %type mtp_member as one group participant
$define %func mtpGetHistoryPage as function with args client, peer, topic, offset
$define %func mtpSearchMessages as function with args client, peer, topic, query
$define %func mtpSendReply as function with args client, peer, topic, reply, text
$define %func mtpEditMessage as function with args client, peer, id, text
$define %func mtpDeleteMessage as function with args client, peer, id, revoke
$define %func mtpGetProfile as function with args client, peer
$define %func mtpGetMembers as function with args client, peer, offset
$define %func mtpSetChatTitle as function with args client, peer, title
$define %func mtpSetMuted as function with args client, peer, muted
$define %func mtpSetPinned as function with args client, peer, pinned
$define %func mtpPinMessage as function with args client, peer, id, unpin
$define %func mtpJoinChat as function with args client, peer
$define %func mtpLeaveChat as function with args client, peer
$define %func mtpSearchPeers as function with args client, query
$define %func mtpDownloadPhoto as function with args client, photo
$define %type mtp_reply_cb as callback delivering one RPC result body
$define %func mtpCreate as function with args config, kqueue, out client
$define %func mtpDestroy as procedure with args client
$define %func mtpStep as function with args client
$define %func mtpTimeout as function with args client
$define %func mtpWatchFd as function with args client
$define %func mtpWatchFilter as function with args client
$define %func mtpState as function with args client
$define %func mtpError as function with args client
$define %func mtpIsAuthorized as function with args client
$define %func mtpSelfId as function with args client
$define %func mtpSendCode as function with args client, phone
$define %func mtpSignIn as function with args client, phone, code
$define %func mtpCheckPassword as function with args client, password
$define %func mtpPasswordNeeded as function with args client
$define %func mtpPasswordHint as function with args client
$define %func mtpPasswordBusy as function with args client
$define %func mtpPasswordReady as function with args client
$define %func mtpLogOut as function with args client
$define %func mtpGetDialogs as function with args client, limit
$define %func mtpGetHistory as function with args client, peer, limit, offset id
$define %func mtpSendMessage as function with args client, peer, text
$define %func mtpSendTopicMessage as function with args client, peer, topic id, text
$define %func mtpPeerCanWrite as function with args client, peer, topic id
$define %func mtpPeerById as function with args client, kind, id, out peer
$define %func mtpPeerCanPin as function with args client, peer
$define %func mtpWriteRestrictionText as function with args reason
$define %func mtpReadHistory as function with args client, peer, max id
$define %func mtpDialogCount as function with args client
$define %func mtpDialogAt as function with args client, index
$define %func mtpHistoryCount as function with args client
$define %func mtpHistoryAt as function with args client, index
$define %func mtpHistoryPeer as function with args client
$define %func mtpPendingCount as function with args client
$define %func mtpCodeHashPresent as function with args client
$define %func mtpIsReady as function with args client
$define %func mtpDcId as function with args client
$define %func mtpFloodWait as function with args client
$define %func mtpFloodRequest as function with args client
$define %func mtpResetCode as procedure with args client
$define %func mtpReconnect as function with args client
$define %func mtpStrerror as function with args int
$define %func mtpStateName as function with args int
$define %type mtp_log_callback as callback receiving one formatted trace line
$define %func mtpLogSet as procedure with args level, callback, context
$define %func mtpLogEnabled as function with args level

*/

/* !SPACE!

$space %export mtp_client_t, mtp_config_t, mtp_peer_t
$space %export mtp_dialog_t, mtp_message_t
$space %export mtpCreate, mtpDestroy, mtpStep, mtpTimeout
$space %export mtpWatchFd, mtpWatchFilter, mtpState, mtpError
$space %export mtpIsAuthorized, mtpSelfId
$space %export mtpSendCode, mtpSignIn, mtpLogOut
$space %export mtpCheckPassword, mtpPasswordNeeded, mtpPasswordHint
$space %export mtpPasswordBusy, mtpPasswordReady
$space %export mtpGetDialogs, mtpGetHistory, mtpSendMessage, mtpReadHistory
$space %export mtpSendTopicMessage, mtpPeerCanWrite, mtpWriteRestrictionText
$space %export mtpPeerById, mtpPeerCanPin
$space %export mtpDialogCount, mtpDialogAt
$space %export mtp_photo_t, mtp_profile_t, mtp_member_t
$space %export mtpGetHistoryPage, mtpSearchMessages, mtpHistoryBusy
$space %export mtpHistoryMore, mtpHistoryVersion, mtpHistoryTopic
$space %export mtpSendReply, mtpEditMessage, mtpDeleteMessage
$space %export mtpGetProfile, mtpProfile, mtpGetMembers, mtpMemberCount
$space %export mtpMemberAt, mtpSetChatTitle, mtpSetMuted, mtpSetPinned
$space %export mtpPinMessage, mtpJoinChat, mtpLeaveChat, mtpSearchPeers
$space %export mtpSearchPeerCount, mtpSearchPeerAt, mtpPeerTitle
$space %export mtpOperationVersion, mtpOperationError, mtpOperationName
$space %export mtpDownloadPhoto, mtpPhotoData, mtpPhotoBusy, mtpPhotoError
$space %export mtpPhotoVersion
$space %export mtp_avatar_t, mtpDownloadAvatar
$space %export mtp_upload_status_t, mtpSendFile, mtpUploadStatus
$space %export mtpUploadBusy, mtpCancelUpload
$space %export mtpDialogVersion, mtpRefreshVersion
$space %export mtpHistoryCount, mtpHistoryAt, mtpHistoryPeer
$space %export mtpPendingCount, mtpCodeHashPresent, mtpIsReady, mtpDcId
$space %export mtpFloodWait, mtpFloodRequest, mtpResetCode, mtpReconnect
$space %export mtpStrerror, mtpStateName
$space %export mtp_log_callback, mtpLogSet, mtpLogEnabled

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
 * SUBSTITUTE GOODS OR SERVICES; LOSS, USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */


#ifndef LIBMTPROTO_H
#define LIBMTPROTO_H

#include <stddef.h>
#include <stdint.h>

#define MTP_OK			0
#define MTP_ERR_INVAL		-1
#define MTP_ERR_NOMEM		-2
#define MTP_ERR_NET		-3
#define MTP_ERR_PROTO		-4
#define MTP_ERR_CRYPTO		-5
#define MTP_ERR_AUTH		-6
#define MTP_ERR_RPC		-7
#define MTP_ERR_BUSY		-8
#define MTP_ERR_TIMEOUT		-9
#define MTP_ERR_STORE		-10
#define MTP_ERR_UNSUPPORTED	-11
#define MTP_ERR_FLOOD		-12
#define MTP_ERR_NOTREADY	-13

#define MTP_STATE_IDLE		0
#define MTP_STATE_CONNECT	1
#define MTP_STATE_HANDSHAKE	2
#define MTP_STATE_INIT		3
#define MTP_STATE_READY		4
#define MTP_STATE_FAILED	5

#define MTP_PEER_EMPTY		0
#define MTP_PEER_USER		1
#define MTP_PEER_CHAT		2
#define MTP_PEER_CHANNEL	3
#define MTP_WRITE_OK		0
#define MTP_WRITE_UNKNOWN	1
#define MTP_WRITE_NO_PEER	2
#define MTP_WRITE_FORBIDDEN	3
#define MTP_WRITE_LEFT		4
#define MTP_WRITE_DEACTIVATED	5
#define MTP_WRITE_BROADCAST	6
#define MTP_WRITE_BANNED	7
#define MTP_WRITE_RESTRICTED	8
#define MTP_WRITE_TOPIC_CLOSED	9

#define MTP_MAX_NAME		128
#define MTP_MAX_DIALOGS	256
#define MTP_MAX_HISTORY	512
#define MTP_HISTORY_PAGE	50
#define MTP_MAX_MEMBERS	200
#define MTP_MAX_PHOTO_REF	512
#define MTP_MAX_PHOTO_BYTES	(8u * 1024u * 1024u)
#define MTP_MAX_FORUM_TOPICS	100	/* Telegram messages.getForumTopics limit */
#define MTP_MAX_TEXT		4096
#define MTP_MAX_PHONE		32
#define MTP_MAX_ERROR		192

#define MTP_MAX_PASSWORD	128
#define MTP_MAX_FILE_NAME	256
#define MTP_MAX_UPLOAD_BYTES	(4000ull * 512ull * 1024ull)

#define MTP_UPLOAD_IDLE		0
#define MTP_UPLOAD_PARTS		1
#define MTP_UPLOAD_SENDING	2
#define MTP_UPLOAD_DONE		3
#define MTP_UPLOAD_FAILED	4
#define MTP_UPLOAD_CANCELLED	5

#define MTP_LOG_NONE		0
#define MTP_LOG_ERROR		1
#define MTP_LOG_INFO		2
#define MTP_LOG_DEBUG		3
#define MTP_LOG_TRACE		4

typedef struct mtp_client mtp_client_t;

typedef struct mtp_config {
	int32_t		api_id;
	const char	*api_hash;
	const char	*device_model;
	const char	*system_version;
	const char	*app_version;
	const char	*lang_code;
	const char	*auth_path;
	int		dc_index;
} mtp_config_t;

typedef struct mtp_peer {
	int32_t		kind;
	int64_t		id;
	int64_t		access_hash;
} mtp_peer_t;

typedef struct mtp_upload_status {
	mtp_peer_t	peer;
	uint64_t	total, sent;
	uint32_t	version;
	int32_t		topic_id, reply_id;
	int		state, error;
	char		name[MTP_MAX_FILE_NAME];
	char		message[MTP_MAX_ERROR];
} mtp_upload_status_t;

/*
 * Uploads one regular local file in acknowledged 512 KiB parts. Continue
 * calling mtpStep to transfer it and process other requests and updates.
 * The peer, topic, reply and caption are copied at start. photo selects
 * Telegram photo media for JPEG/PNG/WebP; zero sends a document.
 * Status and its strings remain owned by the client. Cancel is available
 * during the part transfer; a submitted sendMedia request cannot be undone.
 */
int	mtpSendFile(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t topic_id, int32_t reply_id, const char *path,
	    const char *caption, int photo);
const mtp_upload_status_t *mtpUploadStatus(const mtp_client_t *c);
int	mtpUploadBusy(const mtp_client_t *c);
int	mtpCancelUpload(mtp_client_t *c);

typedef struct mtp_avatar {
	int64_t		photo_id;
	int32_t		dc_id;
} mtp_avatar_t;

typedef struct mtp_dialog {
	mtp_peer_t	peer;
	mtp_avatar_t	avatar;
	char		title[MTP_MAX_NAME];
	char		preview[MTP_MAX_NAME];
	int32_t		top_message;
	int32_t		unread_count;
	int32_t		date;
	int		pinned;
	int		muted;
	int		last_out;
	int32_t		read_inbox;
	int32_t		read_outbox;
} mtp_dialog_t;

typedef struct mtp_photo {
	mtp_peer_t	peer;	/* Nonempty for a peer avatar location. */
	int64_t		id;
	int64_t		access_hash;
	size_t		reference_len;
	uint8_t		reference[MTP_MAX_PHOTO_REF];
	int32_t		dc_id;
	int32_t		width, height, size;
	char		type[8];
	int32_t		preview_width, preview_height, preview_size;
	char		preview_type[8];
} mtp_photo_t;

typedef struct mtp_profile {
	mtp_peer_t	peer;
	mtp_avatar_t	avatar;
	char		title[MTP_MAX_NAME];
	char		username[MTP_MAX_NAME];
	char		phone[MTP_MAX_PHONE];
	char		about[1024];
	int32_t		members, online, pinned_id;
	int		loaded, busy, can_manage, can_view_members;
	int		can_pin, members_known, online_known;
	int		left, broadcast, forum;
} mtp_profile_t;

typedef struct mtp_member {
	mtp_peer_t	peer;
	char		name[MTP_MAX_NAME];
	char		role[32];
} mtp_member_t;

typedef struct mtp_forum_topic {
	int32_t	id;
	int32_t	top_message;
	int32_t	unread_count;
	int	closed;
	char		title[MTP_MAX_NAME];
} mtp_forum_topic_t;

typedef struct mtp_message {
	int32_t		id;
	int32_t		date;
	int		out;
	int		service;
	int64_t		from_id;
	char		author[MTP_MAX_NAME];
	char		text[MTP_MAX_TEXT];
	mtp_photo_t	photo;
	int32_t		reply_id, topic_id, edit_date, views;
	int		from_kind;
	char		forwarded[MTP_MAX_NAME];
	char		media_label[MTP_MAX_NAME];
} mtp_message_t;

int	mtpGetHistoryPage(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t topic_id, int32_t offset_id);
int	mtpSearchMessages(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t topic_id, const char *query);
int	mtpHistoryBusy(const mtp_client_t *c);
int	mtpHistoryMore(const mtp_client_t *c);
uint32_t mtpHistoryVersion(const mtp_client_t *c);
int32_t mtpHistoryTopic(const mtp_client_t *c);
int	mtpSendReply(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t topic_id, int32_t reply_id, const char *text);
int	mtpEditMessage(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t id, const char *text);
int	mtpDeleteMessage(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t id, int revoke);
int	mtpReadTopic(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t topic_id, int32_t max_id);
int	mtpGetProfile(mtp_client_t *c, const mtp_peer_t *peer);
const mtp_profile_t *mtpProfile(const mtp_client_t *c);
int	mtpGetMembers(mtp_client_t *c, const mtp_peer_t *peer, int offset);
int	mtpMemberCount(const mtp_client_t *c);
const mtp_member_t *mtpMemberAt(const mtp_client_t *c, int index);
int	mtpSetChatTitle(mtp_client_t *c, const mtp_peer_t *peer,
	    const char *title);
int	mtpSetMuted(mtp_client_t *c, const mtp_peer_t *peer, int muted);
int	mtpSetPinned(mtp_client_t *c, const mtp_peer_t *peer, int pinned);
int	mtpPinMessage(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t id, int unpin);
int	mtpJoinChat(mtp_client_t *c, const mtp_peer_t *peer);
int	mtpLeaveChat(mtp_client_t *c, const mtp_peer_t *peer);
int	mtpSearchPeers(mtp_client_t *c, const char *query);
int	mtpSearchPeerCount(const mtp_client_t *c);
const mtp_dialog_t *mtpSearchPeerAt(const mtp_client_t *c, int index);
const char *mtpPeerTitle(const mtp_client_t *c, const mtp_peer_t *peer);
int	mtpPeerById(const mtp_client_t *c, int kind, int64_t id,
	    mtp_peer_t *out);
int	mtpPeerCanPin(const mtp_client_t *c, const mtp_peer_t *peer);
uint32_t mtpOperationVersion(const mtp_client_t *c);
int	mtpOperationError(const mtp_client_t *c);
const char *mtpOperationName(const mtp_client_t *c);
int	mtpDownloadAvatar(mtp_client_t *c, const mtp_peer_t *peer,
	    const mtp_avatar_t *avatar);
int	mtpDownloadPhoto(mtp_client_t *c, const mtp_photo_t *photo);
const uint8_t *mtpPhotoData(const mtp_client_t *c, size_t *length);
int	mtpPhotoBusy(const mtp_client_t *c);
const char *mtpPhotoError(const mtp_client_t *c);
uint32_t mtpPhotoVersion(const mtp_client_t *c);

int	mtpCreate(const mtp_config_t *cfg, int kq, mtp_client_t **out);
void	mtpDestroy(mtp_client_t *c);

int	mtpStep(mtp_client_t *c);

int	mtpTimeout(mtp_client_t *c);

int	mtpWatchFd(const mtp_client_t *c);
int	mtpWatchFilter(const mtp_client_t *c);

int		mtpState(const mtp_client_t *c);
const char	*mtpError(const mtp_client_t *c);
int		mtpIsAuthorized(const mtp_client_t *c);
int64_t		mtpSelfId(const mtp_client_t *c);

int	mtpPendingCount(const mtp_client_t *c);

int	mtpCodeHashPresent(const mtp_client_t *c);

int	mtpIsReady(const mtp_client_t *c);

int	mtpDcId(const mtp_client_t *c);
int		mtpFloodWait(const mtp_client_t *c);
const char	*mtpFloodRequest(const mtp_client_t *c);

void	mtpResetCode(mtp_client_t *c);

int	mtpReconnect(mtp_client_t *c);

int	mtpSendCode(mtp_client_t *c, const char *phone);
int	mtpSignIn(mtp_client_t *c, const char *phone, const char *code);
int	mtpCheckPassword(mtp_client_t *c, const char *password);
int	mtpPasswordNeeded(const mtp_client_t *c);
const char *mtpPasswordHint(const mtp_client_t *c);
int	mtpPasswordBusy(const mtp_client_t *c);
int	mtpPasswordReady(const mtp_client_t *c);
int	mtpLogOut(mtp_client_t *c);

int	mtpGetDialogs(mtp_client_t *c, int limit);
int	mtpGetHistory(mtp_client_t *c, const mtp_peer_t *peer, int limit,
	    int32_t offset_id);
int	mtpSendMessage(mtp_client_t *c, const mtp_peer_t *peer,
	    const char *text);
int	mtpSendTopicMessage(mtp_client_t *c, const mtp_peer_t *peer,
	    int32_t topic_id, const char *text);
int	mtpGetForumTopics(mtp_client_t *c, const mtp_peer_t *peer, int limit);
int	mtpGetTopicHistory(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id, int limit);
int	mtpReadHistory(mtp_client_t *c, const mtp_peer_t *peer, int32_t max_id);

int			mtpDialogCount(const mtp_client_t *c);
const mtp_dialog_t	*mtpDialogAt(const mtp_client_t *c, int index);
int			mtpHistoryCount(const mtp_client_t *c);
const mtp_message_t	*mtpHistoryAt(const mtp_client_t *c, int index);
const mtp_peer_t	*mtpHistoryPeer(const mtp_client_t *c);
int			mtpForumTopicCount(const mtp_client_t *c);
const mtp_forum_topic_t *mtpForumTopicAt(const mtp_client_t *c, int index);
int			mtpPeerIsForum(const mtp_client_t *c, const mtp_peer_t *peer);
int			mtpPeerCanWrite(const mtp_client_t *c,
			    const mtp_peer_t *peer, int32_t topic_id);
const char		*mtpWriteRestrictionText(int reason);
const char	*mtpPeerPresence(const mtp_client_t *c, const mtp_peer_t *peer);
uint32_t	mtpUpdateVersion(const mtp_client_t *c);
uint32_t	mtpDialogVersion(const mtp_client_t *c);
uint32_t	mtpRefreshVersion(const mtp_client_t *c);

const char	*mtpStrerror(int err);
const char	*mtpStateName(int state);

typedef void (*mtp_log_callback)(void *ctx, int level, const char *line);

void	mtpLogSet(int level, mtp_log_callback callback, void *ctx);
int	mtpLogEnabled(int level);

#endif
