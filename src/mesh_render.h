#ifndef MESH_RENDER_H
#define MESH_RENDER_H

#include "psx.h"
#include "geometry.h"
#include "models.h"

void mesh_render_draw_lit(MESH *mesh);
void mesh_render_draw_flash(MESH *mesh, uint32 r, uint32 g, uint32 b);
uint32 mesh_render_shade_triangle(RGBC *color, const GEOMETRY_VERTEX *first, const GEOMETRY_VERTEX *second, const GEOMETRY_VERTEX *third);
void mesh_render_apply_boosted_light_colors(void);
void mesh_render_draw_vertex_lit(MESH *object);
void mesh_render_draw_scaled_blend(MESH *mesh, uint32 blend, uint32 xscale, uint32 yscale, uint32 zscale, uint32 r, uint32 g, uint32 b);
void mesh_render_draw_lit_offset(MESH *mesh, uint32 offset);
void mesh_render_draw_flat_offset(MESH *mesh, uint32 offset);

#endif
