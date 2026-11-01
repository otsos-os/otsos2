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

/* !DEFINES!

$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s64 as 64 bit signed
$define %type knote as per-kqueue filter state
$define %type kevent as one returned event

$define %func filt_drm_attach as function with args knote *
$define %func filt_drm_detach as procedure with args knote *
$define %func filt_drm_event as function with args knote *, u32
$define %func filt_drm_touch as procedure with args knote *, kevent *

*/

/* !SPACE!

$space %internal filt_drm_attach, filt_drm_detach
$space %internal filt_drm_event, filt_drm_touch
$space %export filter_drm_ops

*/

#include <drm/drm.h>
#include <kernel/event/event.h>
#include <mlibc/mlibc.h>

/*
 * EVFILT_DRM reports display mode changes.
 *
 * The filter is edge-triggered on the DRM mode generation: a knote remembers
 * the generation it last reported, so a consumer that was not waiting when
 * the mode changed still learns about it on its next scan, and it learns
 * once.  This mirrors EVFILT_POWER and needs no notification from the
 * modeset path itself.
 */
static int
filt_drm_attach(knote_t *kn)
{
	kn->fpriv = (u64)drm_mode_generation();
	return (0);
}

static void
filt_drm_detach(knote_t *kn)
{
	(void)kn;
}

static int
filt_drm_event(knote_t *kn, u32 nevents)
{
	u32	generation;

	generation = drm_mode_generation();
	if ((u32)kn->fpriv == generation) {
		return (0);
	}
	if (nevents == 0) {
		return (1);
	}

	kn->fpriv = (u64)generation;
	kn->fflags = NOTE_DRM_MODE;
	kn->data = (s64)generation;
	return (1);
}

static void
filt_drm_touch(knote_t *kn, struct kevent *kev)
{
	(void)kn;
	(void)kev;
}

const filter_ops_t filter_drm_ops = {
	.filter	= EVFILT_DRM,
	.name	= "drm",
	.attach	= filt_drm_attach,
	.detach	= filt_drm_detach,
	.event	= filt_drm_event,
	.touch	= filt_drm_touch,
};
