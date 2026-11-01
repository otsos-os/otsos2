#ifndef SWM_BACKEND_H
#define SWM_BACKEND_H

#include <srapi.h>

#include <stdint.h>

typedef struct swm_output swm_output_t;

int swm_output_create_default(swm_output_t **out);
void swm_output_destroy(swm_output_t *output);
uint32_t swm_output_width(const swm_output_t *output);
uint32_t swm_output_height(const swm_output_t *output);
srapi_device_t *swm_output_device(swm_output_t *output);
srapi_image_t *swm_output_backbuffer(swm_output_t *output);
int swm_output_present(swm_output_t *output, const struct srapi_region *region);

/*
 * The hardware cursor.
 *
 * The compositor used to draw the pointer into the frame it was about to
 * present, which made every mouse move a composition of everything the
 * pointer had swept over.  The display has a cursor plane of its own, so the
 * pointer belongs there instead: a move is then a commit of that plane alone
 * and the primary surface - the whole desktop - is not touched at all.
 *
 * These calls live in the backend rather than in SRAPI because SRAPI has no
 * cursor concept: it owns the primary buffer and nothing else.  They return
 * SRAPI_ERR_* so the caller can fall back to a software pointer on a display
 * that has no cursor plane.
 */
int swm_output_cursor_available(const swm_output_t *output);
int swm_output_cursor_image(swm_output_t *output, const uint32_t *pixels,
    uint32_t width, uint32_t height, int32_t hot_x, int32_t hot_y);
int swm_output_cursor_move(swm_output_t *output, int32_t x, int32_t y,
    int visible);
uint64_t swm_output_cursor_commits(const swm_output_t *output);

#endif
