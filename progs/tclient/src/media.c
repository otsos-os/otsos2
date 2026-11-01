/* !DEFINES!
$define %type tclient_avatar as cached small peer photo
$define %type tclient_preview as cached conversation photo thumbnail
$define %func tclient_avatar_image as function with args state, dialog
$define %func tclient_peer_avatar_image as function with args state, peer,
    avatar
$define %func tclient_preview_image as function with args state, photo
$define %func tclient_media_tick as procedure with args state, milliseconds
$define %func tclient_media_clear as procedure with args state
$define %func media_result as procedure with args state, milliseconds
$define %func media_avatar_start as function with args state, peer, avatar, time
$define %func media_preview_release as procedure with args state, slot
$define %func media_preview_store as procedure with args state, slot, image
*/

/* !SPACE!
$space %internal media_result, media_avatar_start
$space %internal media_preview_release, media_preview_store
$space %export tclient_avatar_image, tclient_media_tick, tclient_media_clear
$space %export tclient_peer_avatar_image, tclient_preview_image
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

#include <string.h>

#include "tclient.h"

libg_image_t *
tclient_avatar_image(tclient_state_t *st, const mtp_dialog_t *dialog)
{
	return (tclient_peer_avatar_image(st, &dialog->peer, &dialog->avatar));
}

libg_image_t *
tclient_peer_avatar_image(tclient_state_t *st, const mtp_peer_t *peer,
    const mtp_avatar_t *avatar)
{
	tclient_avatar_t *entry;
	int i, slot;

	if (avatar->photo_id == 0) {
		return (NULL);
	}
	slot = -1;
	for (i = 0; i < TC_AVATARS; i++) {
		entry = &st->avatars[i];
		if (entry->peer.kind == peer->kind &&
		    entry->peer.id == peer->id &&
		    entry->photo.photo_id == avatar->photo_id) {
			entry->used = ++st->avatar_serial;
			return (entry->image);
		}
		if (i != st->avatar_pending && (slot < 0 ||
		    entry->used < st->avatars[slot].used)) {
			slot = i;
		}
	}
	if (slot >= 0) {
		entry = &st->avatars[slot];
		libgImageFree(entry->image);
		memset(entry, 0, sizeof(*entry));
		entry->peer = *peer;
		entry->photo = *avatar;
		entry->used = ++st->avatar_serial;
	}
	return (NULL);
}

static void
media_preview_release(tclient_state_t *st, int slot)
{
	tclient_preview_t *entry;

	entry = &st->previews[slot];
	st->preview_bytes -= entry->bytes;
	libgImageFree(entry->image);
	memset(entry, 0, sizeof(*entry));
}

libg_image_t *
tclient_preview_image(tclient_state_t *st, const mtp_photo_t *photo)
{
	tclient_preview_t *entry;
	int i, slot;

	if (photo->id == 0) {
		return (NULL);
	}
	slot = -1;
	for (i = 0; i < TC_PREVIEWS; i++) {
		entry = &st->previews[i];
		if (entry->photo.id == photo->id) {
			entry->used = ++st->preview_serial;
			return (entry->image);
		}
		if (i != st->preview_pending && (slot < 0 ||
		    entry->used < st->previews[slot].used)) {
			slot = i;
		}
	}
	if (slot >= 0) {
		media_preview_release(st, slot);
		entry = &st->previews[slot];
		entry->photo = *photo;
		if (photo->preview_type[0] != '\0') {
			memcpy(entry->photo.type, photo->preview_type,
			    sizeof(entry->photo.type));
			entry->photo.width = photo->preview_width;
			entry->photo.height = photo->preview_height;
			entry->photo.size = photo->preview_size;
		}
		entry->used = ++st->preview_serial;
	}
	return (NULL);
}

static void
media_preview_store(tclient_state_t *st, int slot, libg_image_t *image)
{
	tclient_preview_t *entry;
	size_t bytes;
	int i, oldest;

	entry = &st->previews[slot];
	bytes = (size_t)libgImageWidth(image) * libgImageHeight(image) * 4u;
	if (bytes > TC_PREVIEW_BYTES) {
		libgImageFree(image);
		entry->retry = st->now_ms + 60000;
		return;
	}
	while (st->preview_bytes + bytes > TC_PREVIEW_BYTES) {
		oldest = -1;
		for (i = 0; i < TC_PREVIEWS; i++) {
			if (i != slot && st->previews[i].image != NULL &&
			    (oldest < 0 || st->previews[i].used <
			    st->previews[oldest].used)) {
				oldest = i;
			}
		}
		if (oldest < 0) {
			break;
		}
		media_preview_release(st, oldest);
	}
	entry->image = image;
	entry->bytes = bytes;
	entry->retry = 0;
	st->preview_bytes += bytes;
}

static void
media_result(tclient_state_t *st, uint64_t now)
{
	tclient_avatar_t *entry;
	const uint8_t *data;
	libg_image_t *image;
	size_t length;
	int ret, slot;

	if (mtpPhotoVersion(st->mtp) == st->photo_version) {
		return;
	}
	st->photo_version = mtpPhotoVersion(st->mtp);
	image = NULL;
	ret = LIBG_ERR_INVAL;
	if (mtpPhotoError(st->mtp)[0] == '\0') {
		data = mtpPhotoData(st->mtp, &length);
		ret = libgImageLoad(data, length, &image);
	}
	if (st->avatar_pending >= 0) {
		entry = &st->avatars[st->avatar_pending];
		entry->image = image;
		entry->retry = ret == LIBG_OK ? 0 : now + 60000;
		st->avatar_pending = -1;
		tclient_damage(st, libgElemBounds(st->dialogs));
		if (st->profile_open) {
			tclient_damage(st, libgElemBounds(libgElemFind(st->root,
			    "profile_avatar")));
		}
	} else if (st->preview_pending >= 0) {
		slot = st->preview_pending;
		if (ret == LIBG_OK) {
			media_preview_store(st, slot, image);
		} else {
			libgImageFree(image);
			st->previews[slot].retry = now + 60000;
		}
		st->preview_pending = -1;
		tclient_damage(st, libgElemBounds(st->messages));
		if (st->photo_open) {
			tclient_damage(st, libgElemBounds(st->photo_canvas));
		}
	} else if (st->photo_pending) {
		st->photo_pending = 0;
		if (st->photo_open && st->photo_loading.id ==
		    st->requested_photo.id) {
			libgImageFree(st->photo_image);
			st->photo_image = image;
			if (ret != LIBG_OK) {
				tclient_note(st, "Photo", MTP_ERR_UNSUPPORTED);
			}
			tclient_damage(st, libgElemBounds(st->photo_canvas));
		} else {
			libgImageFree(image);
		}
	} else {
		libgImageFree(image);
	}
}

static int
media_avatar_start(tclient_state_t *st, const mtp_peer_t *peer,
    const mtp_avatar_t *avatar, uint64_t now)
{
	tclient_avatar_t *entry;
	int i, ret;

	if (avatar->photo_id == 0 ||
	    tclient_peer_avatar_image(st, peer, avatar) != NULL) {
		return (0);
	}
	for (i = 0; i < TC_AVATARS; i++) {
		entry = &st->avatars[i];
		if (entry->peer.kind != peer->kind ||
		    entry->peer.id != peer->id ||
		    entry->photo.photo_id != avatar->photo_id ||
		    entry->retry > now) {
			continue;
		}
		ret = mtpDownloadAvatar(st->mtp, &entry->peer, &entry->photo);
		if (ret == MTP_OK) {
			st->avatar_pending = i;
		} else if (ret != MTP_ERR_BUSY && ret != MTP_ERR_FLOOD) {
			entry->retry = now + 60000;
		}
		return (1);
	}
	return (0);
}

void
tclient_media_tick(tclient_state_t *st, uint64_t now)
{
	const mtp_dialog_t *dialog;
	const mtp_profile_t *profile;
	const mtp_message_t *message;
	tclient_preview_t *preview;
	libg_rect_t area;
	int first, end, i, j, ret;

	media_result(st, now);
	if (!mtpIsReady(st->mtp) || !mtpIsAuthorized(st->mtp) ||
	    mtpPhotoBusy(st->mtp)) {
		return;
	}
	if (st->want_photo) {
		ret = mtpDownloadPhoto(st->mtp, &st->requested_photo);
		if (ret == MTP_OK) {
			st->want_photo = 0;
			st->photo_loading = st->requested_photo;
			st->photo_pending = 1;
		} else if (ret != MTP_ERR_BUSY && ret != MTP_ERR_FLOOD) {
			st->want_photo = 0;
			tclient_note(st, "Photo", ret);
		}
		return;
	}
	if (st->photo_open || st->confirm != 0) {
		return;
	}
	profile = mtpProfile(st->mtp);
	if (st->profile_open && profile != NULL &&
	    profile->peer.kind == st->profile_peer.kind &&
	    profile->peer.id == st->profile_peer.id &&
	    media_avatar_start(st, &profile->peer, &profile->avatar, now)) {
		return;
	}
	if (libgElemVisible(libgElemFind(st->root, "thread")) &&
	    !st->topics_open && tclient_history_matches(st)) {
		area = libgElemBounds(st->messages);
		for (i = 0; i < st->hit_count; i++) {
			if (st->hits[i].photo.width <= 0 ||
			    !libgRectIntersects(st->hits[i].photo, area)) {
				continue;
			}
			message = NULL;
			for (j = 0; j < mtpHistoryCount(st->mtp); j++) {
				if (mtpHistoryAt(st->mtp, j)->id ==
				    st->hits[i].id) {
					message = mtpHistoryAt(st->mtp, j);
					break;
				}
			}
			if (message == NULL ||
			    tclient_preview_image(st,
			    &message->photo) != NULL) {
				continue;
			}
			for (j = 0; j < TC_PREVIEWS; j++) {
				preview = &st->previews[j];
				if (preview->photo.id != message->photo.id ||
				    preview->retry > now) {
					continue;
				}
				ret = mtpDownloadPhoto(st->mtp,
				    &preview->photo);
				if (ret == MTP_OK) {
					st->preview_pending = j;
				} else if (ret != MTP_ERR_BUSY &&
				    ret != MTP_ERR_FLOOD) {
					preview->retry = now + 60000;
				}
				return;
			}
		}
	}
	if (!libgElemVisible(libgElemFind(st->root, "sidebar"))) {
		return;
	}
	area = libgElemBounds(st->dialogs);
	first = st->dialog_scroll / TC_ROW;
	end = (st->dialog_scroll + area.height) / TC_ROW + 1;
	for (i = first; i < end && i < st->dialog_count; i++) {
		dialog = st->dialog_rows[i];
		if (media_avatar_start(st, &dialog->peer,
		    &dialog->avatar, now)) {
			return;
		}
	}
}

void
tclient_media_clear(tclient_state_t *st)
{
	int i;

	for (i = 0; i < TC_AVATARS; i++) {
		libgImageFree(st->avatars[i].image);
	}
	memset(st->avatars, 0, sizeof(st->avatars));
	for (i = 0; i < TC_PREVIEWS; i++) {
		media_preview_release(st, i);
	}
	libgImageFree(st->photo_image);
	st->photo_image = NULL;
	st->avatar_pending = -1;
	st->preview_pending = -1;
	st->photo_pending = 0;
	st->want_photo = 0;
}
