#ifndef ONETOOL_LIBS_GUI_SWM_CURSOR_H
#define ONETOOL_LIBS_GUI_SWM_CURSOR_H

#include <swm/swm.h>

#include <stdint.h>

/*
 * Images a client may set as the pointer are capped by the protocol at 256x256;
 * the cursor plane's own framebuffer is built from the same bound, so one
 * staging array covers every shape.
 */
#define SWM_CURSOR_MAX_PIXELS	(256 * 256)

/*
 * A pointer shape as a small bitmap: 0 is transparent, 1 black, 2 white.  The
 * shapes live here and not in the renderer because two very different things
 * need them - the hardware cursor, which wants straight ARGB pixels to upload,
 * and the software fallback, which blends them into a frame.
 */
typedef struct swm_cursor_sprite {
	uint32_t	width;
	uint32_t	height;
	int32_t		hot_x;
	int32_t		hot_y;
	const uint8_t	*bits;
} swm_cursor_sprite_t;

const swm_cursor_sprite_t *swm_cursor_sprite(uint32_t type);

/* Straight ARGB rows of one sprite, for the cursor plane's framebuffer. */
void	swm_cursor_sprite_argb(const swm_cursor_sprite_t *sprite,
	    uint32_t *dst, int32_t pitch_px);

/*
 * Software fallback: blend a sprite, or a client's cursor image, into a frame
 * that is being composed.  Both clip to the target rectangle.
 */
void	swm_cursor_blend_sprite(uint32_t *pixels, int32_t pitch_px,
	    int32_t clip_x0, int32_t clip_y0, int32_t clip_x1, int32_t clip_y1,
	    int32_t mx, int32_t my, uint32_t type);
void	swm_cursor_blend_image(uint32_t *pixels, int32_t pitch_px,
	    int32_t clip_x0, int32_t clip_y0, int32_t clip_x1, int32_t clip_y1,
	    int32_t mx, int32_t my, const uint32_t *src, int32_t src_w,
	    int32_t src_h, int32_t src_pitch_px, int32_t hot_x, int32_t hot_y);

/* The screen rectangle the pointer covers, hot spot already subtracted. */
void	swm_cursor_rect(const swm_state_t *swm, swm_rect_t *out);

/*
 * Reports, once, that the pointer's appearance changed since the last call.
 * A software pointer needs it to know which pixels to redraw; the hardware
 * path uses it to decide whether to upload.
 */
int	swm_cursor_changed(swm_state_t *swm);

/*
 * Brings the pointer up to date: uploads the shape if it changed and commits
 * the plane at the current position.  Returns 1 when the cursor plane took it
 * and the compositor therefore has nothing to do, 0 when the pointer has to be
 * drawn into the frame (no plane, or the commit failed).
 */
int	swm_cursor_sync(swm_state_t *swm);
int	swm_cursor_hardware(const swm_state_t *swm);

#endif
