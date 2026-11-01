#ifndef ONETOOL_LIBS_GUI_SWM_RENDER_H
#define ONETOOL_LIBS_GUI_SWM_RENDER_H

#include <swm/swm.h>

void swm_damage_add(swm_state_t *swm, int32_t x, int32_t y,
    int32_t w, int32_t h);
void swm_damage_all(swm_state_t *swm);
void swm_damage_reset(swm_state_t *swm);
void swm_damage_surface(swm_state_t *swm, swm_surface_t *surface);

/*
 * Recomposites everything the damage list covers and returns how many
 * rectangles have to be presented, one atomic commit each.  The returned
 * rectangles are the damage list fused down to at most `max_rects`, which is
 * how the compositor trades a few extra scanout pixels for fewer commits.
 */
size_t swm_render_composite(swm_state_t *swm, srapi_image_t *image,
    uint32_t bg_color, swm_rect_t *out_rects, size_t max_rects);

#endif
