/* !DEFINES!
$define %func attachment_name as function with args path
$define %func attachment_sent as procedure with args state
$define %func attachment_canvas as function with args state, name, rectangle
$define %func tclient_attachment_open as procedure with args state
$define %func tclient_attachment_reload as procedure with args state
$define %func tclient_attachment_clear as procedure with args state
$define %func tclient_attachment_close as procedure with args state
$define %func tclient_attachment_send as procedure with args state
$define %func tclient_attachment_tick as procedure with args state
$define %func tclient_attachment_sync as procedure with args state
$define %func tclient_attachment_draw as procedure with args state
$define %func tclient_attachment_locked as function with args state
*/
/* !SPACE!
$space %internal attachment_name, attachment_sent, attachment_canvas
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

#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <string.h>

#include "tclient.h"

static const char *
attachment_name(const char *path)
{
	const char *name;

	name = strrchr(path, '/');
	return (name != NULL ? name + 1 : path);
}

int
tclient_attachment_locked(const tclient_state_t *st)
{
	return (st->file_send.busy &&
	    st->file_send.peer.kind == st->selected.kind &&
	    st->file_send.peer.id == st->selected.id &&
	    st->file_send.topic == st->selected_topic);
}

void
tclient_attachment_clear(tclient_state_t *st)
{
	libgImageFree(st->attachment_image);
	st->attachment_image = NULL;
	st->attachment[0] = '\0';
	st->attachment_size = 0;
	st->attachment_photo = st->attachment_can_photo = 0;
	st->dirty = 1;
}

void
tclient_attachment_close(tclient_state_t *st)
{
	desktopFileDialogClose(st->file_dialog);
	st->file_dialog = NULL;
	libgImageFree(st->attachment_image);
	st->attachment_image = NULL;
}

void
tclient_attachment_reload(tclient_state_t *st)
{
	struct api_fs_stat stat;
	uint8_t header[12];
	ssize_t length;
	int handle;

	libgImageFree(st->attachment_image);
	st->attachment_image = NULL;
	st->attachment_can_photo = 0;
	if (st->attachment[0] == '\0') {
		st->attachment_size = 0;
		return;
	}
	if (fsStat(st->attachment, &stat, 0) != 0 ||
	    stat.type != API_FS_TYPE_REG) {
		st->attachment_size = 0;
		st->attachment_photo = 0;
		snprintf(st->status, sizeof(st->status),
		    "Attachment is unavailable");
		return;
	}
	st->attachment_size = stat.size;
	handle = dataOpen(st->attachment, API_OPEN_READ);
	if (handle < 0) {
		st->attachment_photo = 0;
		return;
	}
	length = dataRead(handle, header, sizeof(header));
	(void)dataClose(handle);
	st->attachment_can_photo =
	    (length >= 3 && header[0] == 0xff && header[1] == 0xd8 &&
		header[2] == 0xff) ||
	    (length >= 8 && memcmp(header, "\x89PNG\r\n\x1a\n", 8) == 0) ||
	    (length >= 12 && memcmp(header, "RIFF", 4) == 0 &&
		memcmp(header + 8, "WEBP", 4) == 0);
	if (!st->attachment_can_photo) {
		st->attachment_photo = 0;
	}
	if (st->attachment_can_photo && stat.size <= MTP_MAX_PHOTO_BYTES) {
		(void)libgImageLoadFile(st->attachment, &st->attachment_image);
	}
}

void
tclient_attachment_open(tclient_state_t *st)
{
	desktop_file_options_t options;
	int writing;

	if (st->file_dialog != NULL || tclient_attachment_locked(st) ||
	    !mtpIsReady(st->mtp) || !mtpIsAuthorized(st->mtp) ||
	    st->selected.kind == MTP_PEER_EMPTY || st->topics_open ||
	    st->photo_open || st->edit_id != 0) {
		return;
	}
	writing = mtpPeerCanWrite(st->mtp, &st->selected, st->selected_topic);
	if (writing != MTP_WRITE_OK && writing != MTP_WRITE_UNKNOWN) {
		return;
	}
	tclient_save_draft(st);
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Attach a file";
	options.initial_path = st->attachment_directory[0] != '\0'
	    ? st->attachment_directory
	    : "/";
	if (desktopFileDialogOpen(st->surface, &options, &st->file_dialog) != 0) {
		snprintf(st->status, sizeof(st->status), "Choose file: %s",
		    strerror(errno));
	} else {
		libgSetWindowState(st->ui, 0, 0);
	}
	st->buttons = st->drag = 0;
	st->dirty = 1;
}

void
tclient_attachment_send(tclient_state_t *st)
{
	const mtp_upload_status_t *status;
	uint32_t before;
	int ret;

	if (st->file_send.busy || st->attachment[0] == '\0' ||
	    st->edit_id != 0) {
		return;
	}
	status = mtpUploadStatus(st->mtp);
	before = status != NULL ? status->version : 0;
	ret = mtpSendFile(st->mtp, &st->selected, st->selected_topic,
	    st->reply_id, st->attachment, st->message, st->attachment_photo);
	if (ret != MTP_OK) {
		status = mtpUploadStatus(st->mtp);
		if (status != NULL && status->version != before) {
			snprintf(st->status, sizeof(st->status), "%s",
			    status->message);
			st->upload_seen = status->version;
			st->dirty = 1;
		} else {
			tclient_note(st, "Send attachment", ret);
		}
		return;
	}
	st->file_send.peer = st->selected;
	st->file_send.topic = st->selected_topic;
	st->file_send.reply = st->reply_id;
	st->file_send.photo = st->attachment_photo;
	st->file_send.busy = 1;
	snprintf(st->file_send.path, sizeof(st->file_send.path), "%s",
	    st->attachment);
	snprintf(st->file_send.caption, sizeof(st->file_send.caption), "%s",
	    st->message);
	tclient_save_draft(st);
	tclient_note(st, "Uploading attachment...", MTP_OK);
}

static void
attachment_sent(tclient_state_t *st)
{
	tclient_draft_t *draft;
	const tclient_file_send_t *sent;

	sent = &st->file_send;
	for (draft = st->drafts; draft != NULL; draft = draft->next) {
		if (draft->peer.kind != sent->peer.kind ||
		    draft->peer.id != sent->peer.id ||
		    draft->topic != sent->topic ||
		    strcmp(draft->attachment, sent->path) != 0 ||
		    draft->attachment_photo != sent->photo) {
			continue;
		}
		draft->attachment[0] = '\0';
		draft->attachment_size = 0;
		draft->attachment_photo = 0;
		if (draft->reply == sent->reply && draft->edit == 0 &&
		    strcmp(draft->text, sent->caption) == 0) {
			draft->text[0] = draft->context[0] = '\0';
			draft->reply = 0;
		}
	}
	if (st->selected.kind == sent->peer.kind &&
	    st->selected.id == sent->peer.id &&
	    st->selected_topic == sent->topic &&
	    strcmp(st->attachment, sent->path) == 0 &&
	    st->attachment_photo == sent->photo) {
		tclient_attachment_clear(st);
		if (st->reply_id == sent->reply && st->edit_id == 0 &&
		    strcmp(st->message, sent->caption) == 0) {
			st->message[0] = st->context[0] = '\0';
			st->reply_id = 0;
			st->selected_message.id = 0;
		}
		st->history_bottom = 1;
	}
	st->reload_history = st->want_dialogs = 1;
}

void
tclient_attachment_tick(tclient_state_t *st)
{
	const mtp_upload_status_t *status;
	char path[DESKTOP_FILE_PATH_MAX];
	char *slash;
	int result, error;

	if (st->file_dialog != NULL) {
		result =
		    desktopFileDialogPoll(st->file_dialog, path, sizeof(path));
		if (result != DESKTOP_FILE_PENDING) {
			error = errno;
			desktopFileDialogClose(st->file_dialog);
			st->file_dialog = NULL;
			libgSetWindowState(st->ui, 0, 1);
			st->buttons = st->drag = 0;
			if (result == DESKTOP_FILE_ACCEPTED) {
				snprintf(st->attachment, sizeof(st->attachment),
				    "%s", path);
				snprintf(st->attachment_directory,
				    sizeof(st->attachment_directory), "%s",
				    path);
				slash = strrchr(st->attachment_directory, '/');
				if (slash != NULL) {
					slash[slash == st->attachment_directory
						? 1
						: 0] = '\0';
				}
				st->attachment_photo = 1;
				tclient_attachment_reload(st);
				tclient_save_draft(st);
			} else if (result < 0) {
				snprintf(st->status, sizeof(st->status),
				    "Choose file: %s", strerror(error));
			}
			st->dirty = 1;
		}
	}
	status = mtpUploadStatus(st->mtp);
	if (status == NULL || status->version == st->upload_seen) {
		return;
	}
	st->upload_seen = status->version;
	if (st->dirty == 0) {
		st->dirty = 2;
	}
	if (status->state == MTP_UPLOAD_PARTS ||
	    status->state == MTP_UPLOAD_SENDING || !st->file_send.busy) {
		return;
	}
	st->file_send.busy = 0;
	if (status->state == MTP_UPLOAD_DONE) {
		attachment_sent(st);
	}
	snprintf(st->status, sizeof(st->status), "%s", status->message);
	st->dirty = 1;
}

void
tclient_attachment_sync(tclient_state_t *st)
{
	const mtp_upload_status_t *status;
	libg_elem_t *root;
	char text[512];
	uint64_t size;
	int visible, busy, photo, locked;

	root = st->root;
	visible = st->selected.kind != MTP_PEER_EMPTY && !st->topics_open &&
	    !st->photo_open && st->edit_id == 0 && st->attachment[0] != '\0';
	locked = tclient_attachment_locked(st);
	libgElemSetVisible(libgElemFind(root, "attachment_row"), visible);
	libgElemSetText(libgElemFind(root, "attachment_name"),
	    attachment_name(st->attachment));
	size = st->attachment_size;
	photo = st->attachment_photo;
	if (size < 1024 * 1024) {
		snprintf(text, sizeof(text), "%s, %llu KiB",
		    photo ? "Photo" : "File",
		    (unsigned long long)((size + 1023) / 1024));
	} else {
		snprintf(text, sizeof(text), "%s, %llu.%llu MiB",
		    photo ? "Photo" : "File",
		    (unsigned long long)(size / (1024 * 1024)),
		    (unsigned long long)(size % (1024 * 1024) * 10 /
			(1024 * 1024)));
	}
	libgElemSetText(libgElemFind(root, "attachment_info"), text);
	libgElemSetEnabled(libgElemFind(root, "remove_attachment"), !locked);
	libgElemSetVisible(
	    libgElemFind(root, "attachment_mode"), st->attachment_can_photo);
	libgElemSetEnabled(libgElemFind(root, "attachment_mode"), !locked);
	libgElemSetText(libgElemFind(root, "attachment_mode"),
	    photo ? "Send as file" : "Send as photo");
	status = mtpUploadStatus(st->mtp);
	busy = mtpUploadBusy(st->mtp);
	libgElemSetVisible(libgElemFind(root, "upload_row"), busy);
	libgElemSetVisible(libgElemFind(root, "cancel_upload"),
	    busy && status->state == MTP_UPLOAD_PARTS);
	if (busy) {
		snprintf(text, sizeof(text), "%s %s: %llu%%", status->message,
		    status->name,
		    (unsigned long long)(status->sent * 100 / status->total));
		libgElemSetText(libgElemFind(root, "upload_status"), text);
		libgInvalidateRect(st->ui,
		    libgElemBounds(libgElemFind(root, "upload_progress")));
	}
}

static int
attachment_canvas(tclient_state_t *st, const char *name, libg_rect_t *area)
{
	*area = libgElemBounds(libgElemFind(st->root, name));
	if (area->width <= 0 || area->height <= 0 ||
	    !libgRectIntersects(*area, st->repaint)) {
		return (0);
	}
	libgSetClip(st->ui, *area);
	return (1);
}

void
tclient_attachment_draw(tclient_state_t *st)
{
	const mtp_upload_status_t *status;
	libg_rect_t area, rect;
	int width, height;

	if (libgElemVisible(libgElemFind(st->root, "attachment_row")) &&
	    attachment_canvas(st, "attachment_preview", &area)) {
		libgFillRect(st->ui, area, TC_PANEL);
		if (st->attachment_image != NULL) {
			width = libgImageWidth(st->attachment_image);
			height = libgImageHeight(st->attachment_image);
			if ((int64_t)width * area.height >
			    (int64_t)height * area.width) {
				rect.width = area.width;
				rect.height =
				    (int)((int64_t)height * area.width / width);
			} else {
				rect.height = area.height;
				rect.width = (int)((int64_t)width *
				    area.height / height);
			}
			rect.x = area.x + (area.width - rect.width) / 2;
			rect.y = area.y + (area.height - rect.height) / 2;
			libgImageDrawScaled(st->ui, st->attachment_image, rect);
		} else {
			rect.x = area.x + area.width / 4;
			rect.y = area.y + 5;
			rect.width = area.width / 2;
			rect.height = area.height - 10;
			libgStrokeRect(st->ui, rect, TC_ACCENT);
			libgLine(st->ui, rect.x + 5, rect.y + 12,
			    rect.x + rect.width - 5, rect.y + 12, TC_MUTED);
			libgLine(st->ui, rect.x + 5, rect.y + 20,
			    rect.x + rect.width - 5, rect.y + 20, TC_MUTED);
		}
		libgClearClip(st->ui);
	}
	status = mtpUploadStatus(st->mtp);
	if (mtpUploadBusy(st->mtp) &&
	    attachment_canvas(st, "upload_progress", &area)) {
		libgFillRect(st->ui, area, TC_INCOMING);
		rect = area;
		rect.width =
		    (int)((uint64_t)area.width * status->sent / status->total);
		if (rect.width > 0) {
			libgFillRect(st->ui, rect, TC_ACCENT);
		}
		libgClearClip(st->ui);
	}
}
