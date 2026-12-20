#ifndef GROUND_H
#define GROUND_H

#include "psx.h"

typedef struct GROUND_VERTEX
{
    uint32 x, y, z;
} GROUND_VERTEX;

typedef struct GROUND_TILE
{
    uint16 corners[4];
    uint8 type, region;
    uint16 color, angle;
} GROUND_TILE;

typedef struct PATH_POINT
{
    uint32 x, z;
} PATH_POINT;

typedef struct EDGE_POSITION
{
    uint32 x, z;
    uint16 angle, idx;
} EDGE_POSITION;

typedef struct GROUND_MAP
{
    uint32 min_x, max_x, min_z, max_z;
    uint32 columns, rows, width, depth;
    uint16 vertex_count, tile_count, region_count;
    uint32 candidate_count;
    GROUND_VERTEX *vertices;
    GROUND_TILE *tiles;
    uint32 *cells;
    uint16 *candidates, *headings;
    PATH_POINT *left, *right;
} GROUND_MAP;

extern GROUND_MAP ground;

const GROUND_TILE *ground_get_tile(uint32 idx);
uint16 ground_get_region_heading(uint32 idx);
void ground_release(void);
uint32 ground_load(uint32 res, uint32 reverse, uint32 rot);
uint32 ground_get_height(uint32 world_x, uint32 world_z, uint16 *idx);
uint32 ground_leave_blocked_tile(EDGE_POSITION *pos);
uint32 ground_constrain_to_path(uint32 tile, uint32 *point);
uint32 ground_interpolate_path(uint32 region, uint32 fraction, uint32 *pos);
uint32 ground_draw_region_boundaries(void);
uint32 ground_place_on(uint32 region, uint32 fraction, uint32 *pos);

#endif
