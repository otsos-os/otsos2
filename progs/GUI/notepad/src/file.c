/* !DEFINES!

$define %func np_file_new as procedure with args np_app *
$define %func np_file_open as procedure with args np_app *, const char *
$define %func np_file_save as function with args np_app *, const char *
$define %func np_file_refresh as procedure with args np_app *
$define %func np_file_sync as procedure with args np_app *

*/

/* !SPACE!

$space %internal np_file_load_bytes, np_file_crlf, np_file_has_nul
$space %internal np_file_note, np_file_compose
$space %export np_file_new, np_file_open, np_file_save, np_file_refresh
$space %export np_file_sync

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
 * 3. Neither the name of the otsos team nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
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

/*
 * Files in and out of the document.
 *
 * A text file arrives with either kind of line ending and leaves with the one
 * this system uses, LF: the document holds LF internally, so a file that came
 * from the other kind of machine is normalised on the way in and comes back
 * with \r\n stripped rather than doubled.  That is a decision about the
 * *bytes*, so it lives here and nowhere else.
 *
 * The buffer is read into directly: the document is one fixed allocation of
 * the size of the largest file the notepad will hold, so opening an ordinary
 * file costs no allocation at all.
 */

#include "notepad.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
np_file_has_nul(const char *data, size_t len)
{
	return (memchr(data, '\0', len) != NULL);
}

/* Drops the CR of every CRLF pair, in place, and returns the new length. */
static size_t
np_file_crlf(char *data, size_t len)
{
	size_t	in, out;

	out = 0;
	for (in = 0; in < len; in++) {
		if (data[in] == '\r' && in + 1 < len && data[in + 1] == '\n') {
			continue;
		}
		data[out++] = data[in];
	}
	return (out);
}

static void
np_file_note(np_app_t *app, const char *text)
{
	np_ui_note(app, text);
}

void
np_file_new(np_app_t *app)
{
	np_doc_set(&app->doc, NULL, 0);
	app->path[0] = '\0';
	np_input_focus(app, NP_FOCUS_EDITOR);
	app->scroll_x = 0;
	app->scroll_y = 0;
	app->goal_active = 0;
	np_layout_build(app);
	np_view_caret_visible(app);
	np_file_note(app, "New file");
	np_file_refresh(app);
	app->dirty = 1;
}

void
np_file_open(np_app_t *app, const char *path)
{
	struct api_fs_stat	st;
	int			handle, ret;
	size_t			len;

	if (path == NULL || path[0] == '\0') {
		/* The caller asks for a name; a missing one is not a fault the
		 * user should have to decode from a message. */
		np_file_note(app, "No file name yet");
		return;
	}
	if (strlen(path) >= NP_PATH_MAX) {
		np_file_note(app, "That path is too long");
		return;
	}
	if (fsStat(path, &st, 0) != 0) {
		np_file_note(app, "No such file");
		return;
	}
	if (st.type != API_FS_TYPE_REG) {
		np_file_note(app, "That is not a regular file");
		return;
	}
	if (st.size > (uint64_t)app->doc.cap) {
		np_file_note(app, "File is larger than the 256 KB buffer");
		return;
	}
	handle = dataOpen(path, API_OPEN_READ);
	if (handle < 0) {
		np_file_note(app, "Cannot open for reading");
		return;
	}
	len = (size_t)st.size;
	if (len != 0) {
		ret = dataReadFull(handle, app->doc.text, len);
		if (ret != 0) {
			(void)dataClose(handle);
			np_file_note(app, "Read failed");
			return;
		}
	}
	(void)dataClose(handle);
	if (np_file_has_nul(app->doc.text, len)) {
		np_file_note(app, "That file is not text: it contains NUL bytes");
		return;
	}
	len = np_file_crlf(app->doc.text, len);
	np_doc_set(&app->doc, app->doc.text, len);
	snprintf(app->path, sizeof(app->path), "%s", path);
	app->scroll_x = 0;
	app->scroll_y = 0;
	app->goal_active = 0;
	np_input_focus(app, NP_FOCUS_EDITOR);
	np_layout_build(app);
	np_view_caret_visible(app);
	np_file_note(app, "Opened");
	np_file_refresh(app);
	app->dirty = 1;
}

int
np_file_save(np_app_t *app, const char *path)
{
	int	handle, ret;

	if (path == NULL || path[0] == '\0') {
		np_file_note(app, "No file name yet");
		return (-1);
	}
	if (strlen(path) >= NP_PATH_MAX) {
		np_file_note(app, "That path is too long");
		return (-1);
	}
	handle = dataOpen(path, API_OPEN_WRITE | API_OPEN_CREATE |
	    API_OPEN_TRUNC);
	if (handle < 0) {
		np_file_note(app, "Cannot open for writing");
		return (-1);
	}
	ret = 0;
	if (app->doc.len != 0) {
		ret = dataWriteFull(handle, app->doc.text, app->doc.len);
	}
	(void)dataClose(handle);
	if (ret != 0) {
		np_file_note(app, "Write failed");
		return (-1);
	}
	app->doc.modified = 0;
	snprintf(app->path, sizeof(app->path), "%s", path);
	np_input_focus(app, NP_FOCUS_EDITOR);
	np_file_note(app, "Saved");
	np_file_refresh(app);
	app->dirty = 1;
	return (0);
}

/*
 * The title and the status line are the same sentence told twice: what file,
 * whether it has been touched, where the caret is and how the editor is set
 * up.  Composing them together keeps them from disagreeing.
 */
static void
np_file_compose(const np_app_t *app, char *out, size_t cap)
{
	const char	*name;
	uint64_t	now;
	size_t		used;
	int32_t		line, col;

	name = app->path[0] != '\0' ? app->path : "untitled";
	np_layout_line_col(app, app->doc.caret, &line, &col);
	snprintf(out, cap, "%s%s  |  line %d, col %d  |  %d lines, %lu bytes"
	    "  |  %d px%s",
	    name, app->doc.modified ? " *" : "", (int)line + 1, (int)col + 1,
	    (int)app->lay.nlines, (unsigned long)app->doc.len,
	    (int)app->font_px, app->wrap_on ? ", wrap" : "");
	now = np_now_ms();
	if (app->msg[0] == '\0' || now >= app->note_until_ms) {
		return;
	}
	used = strlen(out);
	if (used + 4 < cap) {
		snprintf(out + used, cap - used, "  |  %s", app->msg);
	}
}

void
np_file_refresh(np_app_t *app)
{
	app->status_dirty = 1;
}

/* Publish the final state of an input burst, only changing the title once. */
void
np_file_sync(np_app_t *app)
{
	char	title[NP_PATH_MAX + 32];
	char	status[NP_MSG_MAX + NP_PATH_MAX + 64];
	const char	*name;

	if (!app->status_dirty) {
		return;
	}
	app->status_dirty = 0;
	if (app->surface != NULL) {
		name = app->path[0] != '\0' ? app->path : "untitled";
		snprintf(title, sizeof(title), "%s - %s%s", NP_TITLE, name,
		    app->doc.modified ? " *" : "");
		if (strcmp(app->title, title) != 0) {
			if (sprot_set_title(app->surface, title) == 0) {
				memcpy(app->title, title, strlen(title) + 1);
			} else {
				app->status_dirty = 1;
			}
		}
	}
	if (app->status == NULL) {
		return;
	}
	np_file_compose(app, status, sizeof(status));
	libgElemSetText(app->status, status);
}
