#ifndef BILLBOARDS_H
#define BILLBOARDS_H

#include "psx.h"
#include "geometry.h"

uint32 billboards_draw_scaled(const uint32 *pos, uint32 tex, uint32 x_scale, uint32 y_scale, uint32 blend, uint32 shade);
uint32 billboards_draw_shifted(const uint32 *pos, uint32 tex, uint32 x_shift, uint32 y_shift, uint32 blend, uint32 shade);
void billboards_draw_ground_shadow(const uint32 corners[4][4]);
void billboards_draw_model_shadow(const uint32 corners[4][4]);
uint32 billboards_align_ground_shadow(const uint32 *pos, uint32 size, GEOMETRY_VERTEX *rot, uint16 region, uint32 corners[4][4]);
uint32 billboards_draw_rotated_spr(uint32 x, uint32 y, uint32 bucket, uint32 spr, uint32 angle, uint32 dir);
uint32 billboards_draw_sized(const uint32 *pos, uint32 tex, uint32 width, uint32 height, uint32 semitransparency, uint32 shade, uint32 depth_bias);
uint32 billboards_draw_rotated(const uint32 *pos, uint32 tex, uint32 mode, SVECTOR *rot);
uint32 billboards_draw_flipped(const uint32 *pos, uint32 tex, uint32 scale_shift, uint32 blend, uint32 shade, uint32 flip);

#endif
