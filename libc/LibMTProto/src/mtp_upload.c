/* !DEFINES!
$define %type upload_mime_entry as extension and document MIME mapping
$define %func upload_release as procedure with args upload
$define %func upload_finish as procedure with args client, state, error, message
$define %func upload_matches as function with args client, pending
$define %func upload_retry as procedure with args client, message, delay, flood
$define %func upload_mime as procedure with args upload
$define %func upload_read as function with args client
$define %func upload_part as function with args client
$define %func upload_input_file as procedure with args writer, upload
$define %func upload_media as function with args client
$define %func mtpSendFile as function with args client, peer, topic, reply,
    path, caption, photo
$define %func mtpUploadStatus as function with args client
$define %func mtpUploadBusy as function with args client
$define %func mtpCancelUpload as function with args client
$define %func mtp_upload_step as function with args client
$define %func mtp_upload_result as function with args client, pending, object
$define %func mtp_upload_rpc_error as function with args client, pending,
    code, message, wait
$define %func mtp_upload_error as procedure with args client, pending, message
$define %func mtp_upload_fail as procedure with args client, error, message
$define %func mtp_upload_destroy as procedure with args client
*/
/* !SPACE!
$space %internal upload_release, upload_finish, upload_matches, upload_retry
$space %internal upload_mime, upload_read, upload_part, upload_input_file
$space %internal upload_media, upload_mime_entry
$space %export mtpSendFile, mtpUploadStatus, mtpUploadBusy, mtpCancelUpload
$space %export mtp_upload_step, mtp_upload_result, mtp_upload_rpc_error
$space %export mtp_upload_error, mtp_upload_fail, mtp_upload_destroy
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
#include <stdlib.h>
#include <string.h>

#include "mtp_internal.h"

#define UPLOAD_SMALL_LIMIT (10u * 1024u * 1024u)
#define UPLOAD_MAX_RETRIES 3

struct upload_mime_entry {
	const char *extension, *mime;
};

static const struct upload_mime_entry upload_mimes[] = { { "txt",
							     "text/plain" },
	{ "c", "text/plain" }, { "h", "text/plain" }, { "md", "text/markdown" },
	{ "json", "application/json" }, { "xml", "application/xml" },
	{ "html", "text/html" }, { "pdf", "application/pdf" },
	{ "zip", "application/zip" }, { "gz", "application/gzip" },
	{ "tar", "application/x-tar" }, { "7z", "application/x-7z-compressed" },
	{ "mp4", "video/mp4" }, { "webm", "video/webm" },
	{ "mkv", "video/x-matroska" }, { "mov", "video/quicktime" },
	{ "mp3", "audio/mpeg" }, { "ogg", "audio/ogg" }, { "wav", "audio/wav" },
	{ "flac", "audio/flac" }, { "gif", "image/gif" },
	{ "bmp", "image/bmp" }, { "svg", "image/svg+xml" } };

static void
upload_release(mtp_upload_t *upload)
{
	if (upload->handle >= 0) {
		(void)dataClose(upload->handle);
		upload->handle = -1;
	}
	if (upload->part != NULL) {
		lc_wipe(upload->part, MTP_UPLOAD_PART_SIZE);
		free(upload->part);
		upload->part = NULL;
	}
	upload->part_len = 0;
	lc_wipe(&upload->md5, sizeof(upload->md5));
	lc_wipe(upload->caption, sizeof(upload->caption));
}

static void
upload_finish(mtp_client_t *c, int state, int error, const char *message)
{
	c->upload.status.state = state;
	c->upload.status.error = error;
	snprintf(c->upload.status.message, sizeof(c->upload.status.message),
	    "%s", message != NULL ? message : mtpStrerror(error));
	c->upload.status.version++;
	upload_release(&c->upload);
}

int
mtpUploadBusy(const mtp_client_t *c)
{
	return (c != NULL &&
	    (c->upload.status.state == MTP_UPLOAD_PARTS ||
		c->upload.status.state == MTP_UPLOAD_SENDING));
}

const mtp_upload_status_t *
mtpUploadStatus(const mtp_client_t *c)
{
	return (c != NULL ? &c->upload.status : NULL);
}

void
mtp_upload_fail(mtp_client_t *c, int error, const char *message)
{
	if (mtpUploadBusy(c)) {
		upload_finish(c, MTP_UPLOAD_FAILED, error, message);
	}
}

void
mtp_upload_destroy(mtp_client_t *c)
{
	upload_release(&c->upload);
}

static int
upload_matches(const mtp_client_t *c, const mtp_pending_t *p)
{
	return (mtpUploadBusy(c) && p->aux == c->upload.file_id &&
	    (p->kind == MTP_REQ_SEND_MEDIA ||
		(p->kind == MTP_REQ_UPLOAD_PART &&
		    p->offset == c->upload.part_index)));
}

int
mtpCancelUpload(mtp_client_t *c)
{
	int i;

	if (c == NULL) {
		return (MTP_ERR_INVAL);
	}
	if (c->upload.status.state == MTP_UPLOAD_SENDING) {
		return (MTP_ERR_BUSY);
	}
	if (!mtpUploadBusy(c)) {
		return (MTP_OK);
	}
	for (i = 0; i < MTP_MAX_PENDING; i++) {
		if (c->pending[i].in_use && upload_matches(c, &c->pending[i])) {
			mtp_pending_clear(c, c->pending[i].msg_id);
		}
	}
	/* A queued part may still leave the transport after cancellation. */
	upload_finish(c, MTP_UPLOAD_CANCELLED, MTP_OK, "Upload cancelled");
	return (MTP_OK);
}

int
mtpSendFile(mtp_client_t *c, const mtp_peer_t *peer, int32_t topic_id,
    int32_t reply_id, const char *path, const char *caption, int photo)
{
	struct api_fs_stat stat;
	mtp_upload_t *upload;
	const char *name;
	uint32_t version;
	int writing;

	if (c == NULL || peer == NULL || peer->kind == MTP_PEER_EMPTY ||
	    peer->id == 0 || path == NULL || path[0] == '\0' || topic_id < 0 ||
	    reply_id < 0 ||
	    (caption != NULL && strlen(caption) >= MTP_MAX_TEXT)) {
		return (MTP_ERR_INVAL);
	}
	if (mtpUploadBusy(c)) {
		return (MTP_ERR_BUSY);
	}
	if (!mtpIsReady(c) || !mtpIsAuthorized(c)) {
		return (MTP_ERR_NOTREADY);
	}
	if (mtp_flood_left(c) != 0) {
		return (MTP_ERR_FLOOD);
	}
	writing = mtpPeerCanWrite(c, peer, topic_id);
	if (writing != MTP_WRITE_OK && writing != MTP_WRITE_UNKNOWN) {
		return (MTP_ERR_AUTH);
	}
	name = strrchr(path, '/');
	name = name != NULL ? name + 1 : path;
	if (name[0] == '\0' || strlen(name) >= MTP_MAX_FILE_NAME) {
		return (MTP_ERR_INVAL);
	}
	upload = &c->upload;
	version = upload->status.version + 1;
	upload_release(upload);
	memset(upload, 0, sizeof(*upload));
	upload->handle = -1;
	upload->status.version = version;
	upload->status.peer = *peer;
	upload->status.topic_id = topic_id;
	upload->status.reply_id = reply_id;
	snprintf(upload->status.name, sizeof(upload->status.name), "%s", name);
	if (fsStat(path, &stat, 0) != 0 || stat.type != API_FS_TYPE_REG) {
		upload_finish(c, MTP_UPLOAD_FAILED, MTP_ERR_STORE,
		    "Choose a readable regular file");
		return (MTP_ERR_STORE);
	}
	if (stat.size == 0 || stat.size > MTP_MAX_UPLOAD_BYTES) {
		upload_finish(c, MTP_UPLOAD_FAILED, MTP_ERR_INVAL,
		    stat.size == 0 ? "Empty files cannot be sent"
				   : "File exceeds the 4000 part upload limit");
		return (MTP_ERR_INVAL);
	}
	upload->status.total = stat.size;
	upload->big = stat.size > UPLOAD_SMALL_LIMIT;
	upload->photo = photo != 0;
	upload->parts = (int32_t)((stat.size + MTP_UPLOAD_PART_SIZE - 1) /
	    MTP_UPLOAD_PART_SIZE);
	upload->handle = dataOpen(path, API_OPEN_READ);
	if (upload->handle < 0) {
		upload_finish(c, MTP_UPLOAD_FAILED, MTP_ERR_STORE,
		    "Cannot open the selected file");
		return (MTP_ERR_STORE);
	}
	upload->part = malloc(MTP_UPLOAD_PART_SIZE);
	if (upload->part == NULL) {
		upload_finish(c, MTP_UPLOAD_FAILED, MTP_ERR_NOMEM, NULL);
		return (MTP_ERR_NOMEM);
	}
	if (lc_random(&upload->file_id, sizeof(upload->file_id)) != 0 ||
	    lc_random(&upload->random_id, sizeof(upload->random_id)) != 0 ||
	    upload->file_id == 0 || upload->random_id == 0) {
		upload_finish(c, MTP_UPLOAD_FAILED, MTP_ERR_CRYPTO, NULL);
		return (MTP_ERR_CRYPTO);
	}
	lc_md5_init(&upload->md5);
	snprintf(upload->caption, sizeof(upload->caption), "%s",
	    caption != NULL ? caption : "");
	upload->status.state = MTP_UPLOAD_PARTS;
	snprintf(upload->status.message, sizeof(upload->status.message),
	    "Uploading...");
	mtp_logf(MTP_LOG_INFO, "upload: %s, %llu bytes, %d parts, %s", name,
	    (unsigned long long)stat.size, (int)upload->parts,
	    upload->photo ? "photo" : "document");
	return (MTP_OK);
}

static void
upload_mime(mtp_upload_t *upload)
{
	const uint8_t *bytes;
	const char *extension, *mime;
	char lower[16];
	size_t i;

	bytes = upload->part;
	mime = "application/octet-stream";
	if (upload->part_len >= 3 && bytes[0] == 0xff && bytes[1] == 0xd8 &&
	    bytes[2] == 0xff) {
		mime = "image/jpeg";
	} else if (upload->part_len >= 8 &&
	    memcmp(bytes, "\x89PNG\r\n\x1a\n", 8) == 0) {
		mime = "image/png";
	} else if (upload->part_len >= 12 && memcmp(bytes, "RIFF", 4) == 0 &&
	    memcmp(bytes + 8, "WEBP", 4) == 0) {
		mime = "image/webp";
	} else {
		extension = strrchr(upload->status.name, '.');
		if (extension != NULL &&
		    strlen(extension + 1) < sizeof(lower)) {
			extension++;
			for (i = 0; extension[i] != '\0'; i++) {
				lower[i] =
				    extension[i] >= 'A' && extension[i] <= 'Z'
				    ? extension[i] + 'a' - 'A'
				    : extension[i];
			}
			lower[i] = '\0';
			for (i = 0;
			    i < sizeof(upload_mimes) / sizeof(upload_mimes[0]);
			    i++) {
				if (strcmp(lower, upload_mimes[i].extension) ==
				    0) {
					mime = upload_mimes[i].mime;
					break;
				}
			}
		}
	}
	snprintf(upload->mime, sizeof(upload->mime), "%s", mime);
}

static int
upload_read(mtp_client_t *c)
{
	mtp_upload_t *upload;
	uint64_t remaining;

	upload = &c->upload;
	if (upload->part_len != 0) {
		return (MTP_OK);
	}
	remaining = upload->status.total - upload->status.sent;
	upload->part_len = remaining > MTP_UPLOAD_PART_SIZE
	    ? MTP_UPLOAD_PART_SIZE
	    : (size_t)remaining;
	if (dataReadFull(upload->handle, upload->part, upload->part_len) != 0) {
		mtp_upload_fail(c, MTP_ERR_STORE,
		    "Cannot read the file; it may have changed during upload");
		return (MTP_ERR_STORE);
	}
	if (upload->part_index == 0) {
		upload_mime(upload);
		if (upload->photo && strcmp(upload->mime, "image/jpeg") != 0 &&
		    strcmp(upload->mime, "image/png") != 0 &&
		    strcmp(upload->mime, "image/webp") != 0) {
			mtp_upload_fail(c, MTP_ERR_UNSUPPORTED,
			    "Send this format as a file; photos need "
			    "JPEG/PNG/WebP");
			return (MTP_ERR_UNSUPPORTED);
		}
	}
	if (!upload->big) {
		lc_md5_update(&upload->md5, upload->part, upload->part_len);
	}
	return (MTP_OK);
}

static int
upload_part(mtp_client_t *c)
{
	mtp_writer_t writer;
	mtp_pending_t *pending;
	mtp_upload_t *upload;
	uint8_t *body;
	size_t capacity;
	int ret;

	upload = &c->upload;
	ret = upload_read(c);
	if (ret != MTP_OK) {
		return (ret);
	}
	capacity = upload->part_len + 32;
	body = malloc(capacity);
	if (body == NULL) {
		mtp_upload_fail(c, MTP_ERR_NOMEM, NULL);
		return (MTP_ERR_NOMEM);
	}
	mtp_writer_init(&writer, body, capacity);
	mtp_write_u32(&writer,
	    upload->big ? MTP_FN_upload_saveBigFilePart
			: MTP_FN_upload_saveFilePart);
	mtp_write_i64(&writer, upload->file_id);
	mtp_write_i32(&writer, upload->part_index);
	if (upload->big) {
		mtp_write_i32(&writer, upload->parts);
	}
	mtp_write_bytes(&writer, upload->part, upload->part_len);
	ret = writer.overflow ? MTP_ERR_INVAL
			      : mtp_api_send(c, body, writer.len,
				    MTP_REQ_UPLOAD_PART, upload->file_id);
	lc_wipe(body, capacity);
	free(body);
	if (ret == MTP_OK) {
		pending = mtp_pending_kind(c, MTP_REQ_UPLOAD_PART);
		pending->offset = upload->part_index;
		pending->peer = upload->status.peer;
		pending->topic_id = upload->status.topic_id;
	}
	return (ret);
}

static void
upload_input_file(mtp_writer_t *writer, const mtp_upload_t *upload)
{
	mtp_write_u32(
	    writer, upload->big ? MTP_ID_inputFileBig : MTP_ID_inputFile);
	mtp_write_i64(writer, upload->file_id);
	mtp_write_i32(writer, upload->parts);
	mtp_write_string(writer, upload->status.name);
	if (!upload->big) {
		mtp_write_string(writer, upload->checksum);
	}
}

static int
upload_media(mtp_client_t *c)
{
	uint8_t body[MTP_MAX_TEXT + 1024];
	mtp_writer_t writer;
	mtp_pending_t *pending;
	mtp_upload_t *upload;
	uint8_t digest[LC_MD5_DIGEST_SIZE];
	long size;
	int ret, i;
	static const char hex[] = "0123456789abcdef";

	upload = &c->upload;
	if (!upload->checksum_done) {
		size = dataSeek(upload->handle, 0, API_SEEK_END);
		if (size < 0 || (uint64_t)size != upload->status.total) {
			mtp_upload_fail(c, MTP_ERR_STORE,
			    "The file changed during upload; select it again");
			return (MTP_ERR_STORE);
		}
		if (!upload->big) {
			lc_md5_final(&upload->md5, digest);
			for (i = 0; i < LC_MD5_DIGEST_SIZE; i++) {
				upload->checksum[i * 2] = hex[digest[i] >> 4];
				upload->checksum[i * 2 + 1] =
				    hex[digest[i] & 15];
			}
			upload->checksum[LC_MD5_DIGEST_SIZE * 2] = '\0';
			lc_wipe(digest, sizeof(digest));
		}
		upload->checksum_done = 1;
	}
	mtp_writer_init(&writer, body, sizeof(body));
	mtp_write_u32(&writer, MTP_FN_messages_sendMedia);
	mtp_write_i32(&writer,
	    upload->status.reply_id != 0 || upload->status.topic_id != 0 ? 1
									 : 0);
	mtp_write_peer(&writer, &upload->status.peer);
	if (upload->status.reply_id != 0 || upload->status.topic_id != 0) {
		mtp_write_u32(&writer, MTP_ID_inputReplyToMessage);
		mtp_write_i32(&writer, upload->status.topic_id != 0 ? 1 : 0);
		mtp_write_i32(&writer,
		    upload->status.reply_id != 0 ? upload->status.reply_id
						 : upload->status.topic_id);
		if (upload->status.topic_id != 0) {
			mtp_write_i32(&writer, upload->status.topic_id);
		}
	}
	mtp_write_u32(&writer,
	    upload->photo ? MTP_ID_inputMediaUploadedPhoto
			  : MTP_ID_inputMediaUploadedDocument);
	mtp_write_i32(&writer, upload->photo ? 0 : (1 << 4));
	upload_input_file(&writer, upload);
	if (!upload->photo) {
		mtp_write_string(&writer, upload->mime);
		mtp_write_u32(&writer, MTP_ID_vector);
		mtp_write_i32(&writer, 1);
		mtp_write_u32(&writer, MTP_ID_documentAttributeFilename);
		mtp_write_string(&writer, upload->status.name);
	}
	mtp_write_string(&writer, upload->caption);
	mtp_write_i64(&writer, upload->random_id);
	ret = writer.overflow ? MTP_ERR_INVAL
			      : mtp_api_send(c, body, writer.len,
				    MTP_REQ_SEND_MEDIA, upload->file_id);
	lc_wipe(body, sizeof(body));
	if (ret == MTP_OK) {
		pending = mtp_pending_kind(c, MTP_REQ_SEND_MEDIA);
		pending->peer = upload->status.peer;
		pending->topic_id = upload->status.topic_id;
		upload->status.state = MTP_UPLOAD_SENDING;
		snprintf(upload->status.message, sizeof(upload->status.message),
		    "Sending attachment...");
		upload->status.version++;
	}
	return (ret);
}

int
mtp_upload_step(mtp_client_t *c)
{
	int ret;

	if (c->upload.status.state != MTP_UPLOAD_PARTS || c->out_len != 0 ||
	    !mtpIsReady(c) || !mtpIsAuthorized(c) || mtp_flood_left(c) != 0 ||
	    mtp_now_ms() < c->upload.retry_at ||
	    mtp_pending_active(c, MTP_REQ_UPLOAD_PART) ||
	    mtp_pending_active(c, MTP_REQ_SEND_MEDIA)) {
		return (MTP_OK);
	}
	ret = c->upload.part_index < c->upload.parts ? upload_part(c)
						     : upload_media(c);
	if (ret != MTP_OK && ret != MTP_ERR_BUSY) {
		mtp_upload_fail(c, ret, mtpStrerror(ret));
	}
	return (ret);
}

static void
upload_retry(mtp_client_t *c, const char *message, uint64_t delay, int flood)
{
	mtp_upload_t *upload;

	upload = &c->upload;
	if (!flood && upload->retries >= UPLOAD_MAX_RETRIES) {
		mtp_upload_fail(c, MTP_ERR_RPC, message);
		return;
	}
	if (!flood) {
		upload->retries++;
	}
	upload->status.state = MTP_UPLOAD_PARTS;
	upload->retry_at = mtp_now_ms() + delay;
	snprintf(upload->status.message, sizeof(upload->status.message), "%s",
	    flood ? "Waiting for Telegram..." : "Retrying attachment...");
	upload->status.version++;
}

int
mtp_upload_rpc_error(mtp_client_t *c, mtp_pending_t *p, int32_t code,
    const char *message, int wait)
{
	if (!upload_matches(c, p)) {
		return (0);
	}
	if (wait > 0 || code >= 500) {
		upload_retry(c, message,
		    wait > 0 ? (uint64_t)wait * 1000
			     : (1000u << c->upload.retries),
		    wait > 0);
	} else {
		mtp_upload_fail(c, MTP_ERR_RPC, message);
	}
	return (1);
}

void
mtp_upload_error(mtp_client_t *c, mtp_pending_t *p, const char *message)
{
	if (upload_matches(c, p)) {
		mtp_upload_fail(c, MTP_ERR_RPC, message);
	}
}

int
mtp_upload_result(mtp_client_t *c, mtp_pending_t *p, const mtp_object_t *o)
{
	mtp_upload_t *upload;
	int ret;

	if (!upload_matches(c, p)) {
		return (MTP_OK);
	}
	upload = &c->upload;
	if (p->kind == MTP_REQ_UPLOAD_PART) {
		if (o->ctor->id == MTP_ID_boolFalse) {
			upload_retry(c, "Telegram rejected the file part",
			    1000u << upload->retries, 0);
			return (MTP_OK);
		}
		if (o->ctor->id != MTP_ID_boolTrue) {
			mtp_upload_fail(c, MTP_ERR_PROTO,
			    "Unexpected file part response from Telegram");
			return (MTP_OK);
		}
		upload->status.sent += upload->part_len;
		upload->part_index++;
		lc_wipe(upload->part, upload->part_len);
		upload->part_len = 0;
		upload->retries = 0;
		upload->retry_at = 0;
		snprintf(upload->status.message, sizeof(upload->status.message),
		    "Uploading...");
		upload->status.version++;
		return (MTP_OK);
	}
	if (!mtp_updates_is_container(o->ctor->id)) {
		mtp_upload_fail(c, MTP_ERR_PROTO,
		    "Unexpected sendMedia response from Telegram");
		return (MTP_OK);
	}
	ret = mtp_dispatch_update(c, o);
	if (ret != MTP_OK) {
		mtp_upload_fail(c, ret, "Cannot decode the sent attachment");
		return (ret);
	}
	upload_finish(c, MTP_UPLOAD_DONE, MTP_OK, "Attachment sent");
	c->refresh_version++;
	mtp_logf(MTP_LOG_INFO, "upload: attachment accepted");
	return (MTP_OK);
}
