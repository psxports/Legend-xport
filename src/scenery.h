#ifndef SCENERY_H
#define SCENERY_H

#include "psx.h"
#include "models.h"
#include "objects.h"

void scenery_release(void);
uint32 scenery_register_texs(uint32 image);
uint32 scenery_decode_faces(MODEL_SURFACE *surface, const uint8 *data, uint32 size, const uint16 *texs, uint32 tex_count, uint32 world);
uint32 scenery_load(uint32 image);
void scenery_draw(void);
uint32 scenery_load_background(uint32 image, uint32 idx, sint32 mode);
uint32 scenery_draw_background(uint32 x, uint32 y, uint32 depth, uint32 tex);
uint32 scenery_show_startup_image(void);
uint32 scenery_fade_in_background(uint32 image);
uint32 scenery_spawn_waterfall(uint32 x0, uint32 y0, uint32 z0, uint32 x1, uint32 y1, uint32 z1, uint32 x2, uint32 y2, uint32 z2, uint32 x3, uint32 y3, uint32 z3, uint32 first, uint32 last);
uint32 scenery_update_water_drop(OBJECT *node);
uint32 scenery_update_waterfall(OBJECT *node);

#endif
