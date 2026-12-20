#ifndef GEOMETRY_H
#define GEOMETRY_H

#include "psx.h"

typedef union GEOMETRY_VERTEX
{
    SVECTOR val;
    uint16 axis[4];
    uint32 packed[2];
} GEOMETRY_VERTEX;

typedef union GEOMETRY_VECTOR
{
    VECTOR val;

    struct
    {
        sint32 x, y, z;
        uint32 pad;
    };

    struct
    {
        uint32 ux, uy, uz;
    };

    uint32 axis[4];
} GEOMETRY_VECTOR;

typedef struct GEOMETRY_WORKSPACE
{
    MATRIX matrix, camera_yaw;
    GEOMETRY_VERTEX vertex;
    GEOMETRY_VECTOR vector;
} GEOMETRY_WORKSPACE;

extern GEOMETRY_WORKSPACE geometry_workspace;

void geometry_load_rot(uint32 first);
uint32 *geometry_rotate_long_vector(MATRIX *matrix, const uint32 *input, uint32 *output);
uint32 *geometry_rotate_clamped_vector(const void *input, uint32 *output);
uint32 *geometry_rotate_short_vector(const MATRIX *matrix, const void *input, uint32 *output);
MATRIX *geometry_rotate_xzy(const SVECTOR *angles, MATRIX *matrix);
uint16 geometry_lookup_axis_angle(uint32 use_s, sint32 ratio);
uint32 geometry_load_angle_tables(void);
uint32 geometry_get_elevation_between(const uint32 *origin, const uint32 *target);
uint32 geometry_get_heading_from_delta(uint32 dx, uint32 dz, uint32 distance);
uint32 geometry_get_vector_len_xz(uint32 dx, uint32 dz);
uint32 geometry_approach_angle(uint32 cur, uint32 target, uint32 shift);
uint32 geometry_get_signed_angle(uint32 input);
uint32 geometry_level_ground_angle(uint32 cur, uint32 target);
uint32 geometry_get_planar_distance(uint32 x, uint32 z);
uint32 geometry_approach_pos(uint32 *pos, const uint32 *target, uint32 speed, uint32 threshold);
uint32 geometry_move_along_yaw(uint32 *pos, uint32 speed, uint16 yaw);

#endif
