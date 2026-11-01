/* !DEFINES!

$define %type pv_format as the file format the magic bytes announce

$define %func pv_image_show as procedure with args pv_app *, const char *
$define %func pv_image_free as procedure with args pv_app *
$define %func pv_image_size as procedure with args const pv_app *, int32_t *, int32_t *
$define %func pv_format_sniff as function with args const uint8_t *, size_t
$define %func pv_file_read as function with args const char *, char **, size_t *

*/

/* !SPACE!

$space %export pv_image_show, pv_image_free, pv_image_size
$space %internal pv_format_sniff, pv_file_read
$space %internal pv_data_looks_like_svg, pv_skip_space
$space %internal pv_image_error, pv_image_show_raster, pv_image_show_svg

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

#include "pv.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum pv_format {
	PV_FORMAT_UNKNOWN = 0,
	PV_FORMAT_RASTER,
	PV_FORMAT_SVG
} pv_format_t;

static const char *
pv_skip_space(const char *p, const char *end)
{
	while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' ||
	    *p == '\n' || *p == '\f' || *p == '\v')) {
		p++;
	}
	return (p);
}


static int
pv_data_looks_like_svg(const uint8_t *data, size_t len)
{
	const char	*p, *end;
	size_t		 skip;

	if (data == NULL || len == 0) {
		return (0);
	}
	p = (const char *)data;
	end = p + len;
	if (len >= 3 && (uint8_t)p[0] == 0xef && (uint8_t)p[1] == 0xbb &&
	    (uint8_t)p[2] == 0xbf) {
		p += 3;
	}
	for (;;) {
		p = pv_skip_space(p, end);
		if (end - p >= 5 && strncmp(p, "<?xml", 5) == 0) {
			p += 5;
			while (p + 1 < end && !(p[0] == '?' && p[1] == '>')) {
				p++;
			}
			p = (p + 1 < end) ? p + 2 : end;
			continue;
		}
		if (end - p >= 4 && strncmp(p, "<!--", 4) == 0) {
			p += 4;
			while (p + 2 < end &&
			    !(p[0] == '-' && p[1] == '-' && p[2] == '>')) {
				p++;
			}
			p = (p + 2 < end) ? p + 3 : end;
			continue;
		}
		break;
	}
	p = pv_skip_space(p, end);
	if (end - p >= 4 && strncasecmp(p, "<svg", 4) == 0) {
		return (1);
	}
	if (end - p >= 9 && strncasecmp(p, "<!doctype", 9) == 0) {
		skip = 0;
		while (p + skip < end && p[skip] != '>') {
			skip++;
		}
		return (strncasecmp(p, "<!doctype svg", 13) == 0);
	}
	return (0);
}

static pv_format_t
pv_format_sniff(const uint8_t *data, size_t len)
{
	if (data == NULL || len == 0) {
		return (PV_FORMAT_UNKNOWN);
	}
	if (pv_data_looks_like_svg(data, len)) {
		return (PV_FORMAT_SVG);
	}
	if (libgImageProbe(data, len)) {
		return (PV_FORMAT_RASTER);
	}
	return (PV_FORMAT_UNKNOWN);
}


static int
pv_file_read(const char *path, char **out_data, size_t *out_len)
{
	struct api_fs_stat	st;
	char			*buf;
	size_t			 len;
	int			 handle, ret;

	*out_data = NULL;
	*out_len = 0;
	memset(&st, 0, sizeof(st));
	if (fsStat(path, &st, 0) != 0) {
		return (-1);
	}
	if (st.type == API_FS_TYPE_DIR) {
		errno = EISDIR;
		return (-1);
	}
	if (st.type != API_FS_TYPE_REG || st.size == 0) {
		errno = EINVAL;
		return (-1);
	}
	if (st.size > PV_MAX_FILE_BYTES) {
		errno = EFBIG;
		return (-1);
	}
	len = (size_t)st.size;
	buf = malloc(len + 1);
	if (buf == NULL) {
		return (-1);
	}
	handle = dataOpen(path, API_OPEN_READ);
	if (handle < 0) {
		free(buf);
		return (-1);
	}
	ret = dataReadFull(handle, buf, len);
	(void)dataClose(handle);
	if (ret != 0) {
		free(buf);
		return (-1);
	}
	buf[len] = '\0';
	*out_data = buf;
	*out_len = len;
	return (0);
}

void
pv_image_free(pv_app_t *app)
{
	if (app == NULL) {
		return;
	}
	if (app->raster != NULL) {
		libgImageFree(app->raster);
		app->raster = NULL;
	}
	if (app->vector != NULL) {
		svg_doc_free(app->vector);
		app->vector = NULL;
	}
	app->source = PV_SOURCE_NONE;
	app->image_w = 0;
	app->image_h = 0;
	app->source_path[0] = '\0';
}

void
pv_image_size(const pv_app_t *app, int32_t *out_w, int32_t *out_h)
{
	if (out_w != NULL) {
		*out_w = app != NULL ? app->image_w : 0;
	}
	if (out_h != NULL) {
		*out_h = app != NULL ? app->image_h : 0;
	}
}

static void
pv_image_error(pv_app_t *app, const char *message)
{
	app->view = PV_VIEW_ERROR;
	(void)snprintf(app->message, sizeof(app->message), "%s", message);
	pv_ui_invalidate(app);
}

static void
pv_image_show_svg(pv_app_t *app, char *data, size_t len, const char *path)
{
	svg_doc_t	*doc;

	doc = NULL;
	if (svg_parse(data, len, &doc) != 0 || doc == NULL) {
		pv_image_error(app, "Invalid image format");
		return;
	}

	if (doc->has_viewbox == 0 || doc->view_w <= 0.0 || doc->view_h <= 0.0) {
		svg_doc_free(doc);
		pv_image_error(app, "Invalid image format");
		return;
	}
	app->vector = doc;
	app->source = PV_SOURCE_VECTOR;
	app->image_w = (int32_t)doc->view_w;
	app->image_h = (int32_t)doc->view_h;
	app->view = PV_VIEW_IMAGE;
	(void)snprintf(app->source_path, sizeof(app->source_path), "%s", path);
	pv_ui_invalidate(app);
}

static void
pv_image_show_raster(pv_app_t *app, const char *data, size_t len, const char *path)
{
	libg_image_t	*image;

	image = NULL;
	if (libgImageLoad(data, len, &image) != LIBG_OK || image == NULL) {
		pv_image_error(app, "Invalid image format");
		return;
	}
	app->raster = image;
	app->source = PV_SOURCE_RASTER;
	app->image_w = libgImageWidth(image);
	app->image_h = libgImageHeight(image);
	app->view = PV_VIEW_IMAGE;
	(void)snprintf(app->source_path, sizeof(app->source_path), "%s", path);
	pv_ui_invalidate(app);
}

void
pv_image_show(pv_app_t *app, const char *path)
{
	char		*data;
	size_t		 len;
	pv_format_t	 format;

	if (app == NULL || path == NULL || path[0] == '\0') {
		return;
	}
	pv_image_free(app);
	app->message[0] = '\0';
	data = NULL;
	len = 0;
	if (pv_file_read(path, &data, &len) != 0) {
		(void)snprintf(app->message, sizeof(app->message),
		    "Cannot open %s", path);
		app->view = PV_VIEW_ERROR;
		pv_ui_invalidate(app);
		return;
	}
	format = pv_format_sniff((const uint8_t *)data, len);
	switch (format) {
	case PV_FORMAT_RASTER:
		pv_image_show_raster(app, data, len, path);
		break;
	case PV_FORMAT_SVG:
		pv_image_show_svg(app, data, len, path);
		break;
	default:
		pv_image_error(app, "Invalid image format");
		break;
	}
	free(data);
}
