/* !DEFINES!
$define %type browser_image_job as bounded parallel image request
*/
/* !SPACE!
$space %export browser_images_init, browser_images_abort
$space %export browser_images_pending, browser_images_poll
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

#include <browser.h>
#include <stdio.h>
#include <string.h>

#define IMAGE_JOB_TIMEOUT_MS 20000

void
browser_images_init(browser_state_t *st)
{
	unsigned i;

	for (i = 0; i < BROWSER_IMAGE_JOBS; i++) {
		browser_loader_init(&st->image_jobs[i].loader, st->kq);
	}
	st->image_jobs_ready = 1;
}

void
browser_images_abort(browser_state_t *st)
{
	unsigned i;

	if (!st->image_jobs_ready)
		return;
	for (i = 0; i < BROWSER_IMAGE_JOBS; i++) {
		browser_loader_reset(&st->image_jobs[i].loader);
		st->image_jobs[i].active = 0;
	}
	st->image_jobs_started = 0;
}

int
browser_images_pending(const browser_state_t *st)
{
	unsigned i;

	for (i = 0; i < BROWSER_IMAGE_JOBS; i++) {
		if (st->image_jobs[i].active)
			return (1);
	}
	return (0);
}

static const char *
image_source(const html_node_t *root, int index)
{
	const html_node_t *node;
	const char *source;
	unsigned visited;
	int seen;

	node = root;
	visited = 0;
	seen = 0;
	while (node != NULL && ++visited <= BROWSER_MAX_NODES) {
		if (node->tag == HTML_TAG_IMG) {
			source = html_node_get_attr(node, "src");
			if (source && *source && seen++ == index)
				return (source);
		}
		if (node->first_child) {
			node = node->first_child;
			continue;
		}
		while (node != root && node->next_sibling == NULL)
			node = node->parent;
		if (node == root)
			break;
		node = node->next_sibling;
	}
	return (NULL);
}

static void
image_start(browser_state_t *st, browser_image_job_t *job)
{
	const char *source;
	char url[BROWSER_MAX_URL];
	unsigned i;
	int duplicate;

	while (st->img_next < BROWSER_MAX_IMAGES) {
		source = image_source(st->doc->root, st->img_next++);
		if (source == NULL) {
			st->img_next = BROWSER_MAX_IMAGES;
			return;
		}
		browser_image_key(st, source, url, sizeof(url));
		if (!*url || browser_image_cached(st, url))
			continue;
		duplicate = 0;
		for (i = 0; i < BROWSER_IMAGE_JOBS; i++) {
			if (st->image_jobs[i].active &&
			    strcmp(st->image_jobs[i].url, url) == 0)
				duplicate = 1;
		}
		if (duplicate)
			continue;
		browser_loader_reset(&job->loader);
		if (browser_loader_start(&job->loader, url) != 0) {
			browser_image_note(st, url, NULL);
			continue;
		}
		strcpy(job->url, url);
		job->active = 1;
		job->deadline = browser_now_ms() + IMAGE_JOB_TIMEOUT_MS;
		return;
	}
}

static int
image_finish(browser_state_t *st, browser_image_job_t *job)
{
	browser_loader_t *ld;
	libg_image_t *image;
	size_t offset, length;
	int status;

	ld = &job->loader;
	image = NULL;
	status = browser_http_status(ld->response, ld->response_len);
	if (ld->state == BROWSER_LOAD_DONE && status >= 200 && status < 300) {
		offset =
		    browser_http_body_offset(ld->response, ld->response_len);
		if (offset <= ld->response_len) {
			length = ld->response_len - offset;
			if (length && length <= BROWSER_MAX_IMAGE_BYTES) {
				if (libgImageLoad(ld->response + offset, length,
						  &image) != LIBG_OK) {
					image = NULL;
				}
			}
		}
	}
	browser_image_note(st, job->url, image);
	if (image != NULL)
		st->images_loaded++;
	job->active = 0;
	browser_loader_reset(ld);
	return (image != NULL);
}

int
browser_images_poll(browser_state_t *st)
{
	browser_image_job_t *job;
	unsigned i;
	int changed;

	if (!st->image_jobs_ready || !st->image_jobs_started ||
	    st->doc == NULL || st->pending_nav)
		return (0);
	changed = 0;
	for (i = 0; i < BROWSER_IMAGE_JOBS; i++) {
		job = &st->image_jobs[i];
		if (!job->active)
			image_start(st, job);
		if (!job->active)
			continue;
		if (browser_now_ms() >= job->deadline)
			browser_loader_abort(&job->loader);
		else
			(void)browser_loader_step(&job->loader);
		if (job->loader.state == BROWSER_LOAD_DONE ||
		    job->loader.state == BROWSER_LOAD_ERROR) {
			changed |= image_finish(st, job);
			image_start(st, job);
		}
	}
	if (changed) {
		if (st->layout != NULL && st->layout->images_estimated > 0)
			browser_relayout(st);
		st->dirty_flags |=
		    BROWSER_DIRTY_VIEWPORT | BROWSER_DIRTY_HEADER;
	}
	return (browser_images_pending(st));
}
