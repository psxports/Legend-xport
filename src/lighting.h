#ifndef LIGHTING_H
#define LIGHTING_H

#include "psx.h"
#include "geometry.h"

typedef struct SCENE_LIGHT
{
    uint16 pitch, yaw;
    uint16 color[3];
} SCENE_LIGHT;

typedef struct REGION_TINT
{
    uint16 first, last;
    uint16 low[3], high[3];
    uint16 phase, step;
} REGION_TINT;

typedef struct POINT_LIGHT
{
    GEOMETRY_VECTOR pos;
    uint16 color[3];
    uint16 active;
} POINT_LIGHT;

typedef struct SCENE_LIGHTING
{
    SCENE_LIGHT cur[3], target[3];
    sint16 output[3][3];
    uint16 bias[3];
    uint16 tint[7], target_tint[7];
    REGION_TINT region;
    MATRIX directions, colors;
    POINT_LIGHT points[4];
    uint32 object_pos[3];
    uint8 has_points, boost;
} SCENE_LIGHTING;

extern SCENE_LIGHTING lighting;

sint32 lighting_get_spr_shade(void);
uint32 lighting_set_region_tint(uint32 first_region, uint32 last_region, uint32 low_r, uint32 low_g, uint32 low_b, uint32 high_r, uint32 high_g, uint32 high_b, uint32 step);
uint32 lighting_reset_stage_tint(void);
uint32 lighting_update_scene_lights(void);
void lighting_update_fog_and_tint(void);
uint32 lighting_set_ground_light(uint32 region);
uint32 lighting_apply_scene_light(uint32 set_directions);
uint32 lighting_clear_point_lights(void);
void lighting_queue_point_light(const uint32 *pos, uint32 r, uint32 g, uint32 b);

#endif
