#ifndef OVL_GALLERY_H
#define OVL_GALLERY_H

#include "psx.h"
#include "geometry.h"
#include "models.h"
#include "objects.h"

typedef struct GALLERY_GUN
{
    MESH *root, *weapon, *muzzle;
    GEOMETRY_VERTEX rot;
    GEOMETRY_VECTOR target;
    uint32 floor;
    uint16 slot, region, heading, tile, x, y, speed, buttons, latch, firing, cooldown;
} GALLERY_GUN;

typedef struct GALLERY
{
    GALLERY_GUN guns[2];
    sint32 center_x, center_y;
    uint32 proj, first_z, last_z;
} GALLERY;

extern GALLERY gallery;

uint32 gallery_run(void);
uint32 gallery_spawn_wave(uint32 kind, uint32 count, uint32 interval, uint32 first, uint32 last);
uint32 gallery_update_wave(OBJECT *node);
uint32 gallery_get_heading_between(const uint32 *first, const uint32 *last);
void gallery_update_shot(OBJECT *node);
void gallery_update_reward(OBJECT *node);
void gallery_update_bouncing_target(OBJECT *node);
void gallery_update_falling_target(OBJECT *node);
void gallery_update_running_target(OBJECT *node);
uint32 gallery_spawn_ground_splash(void);
uint32 gallery_update_ground_splash(OBJECT *node);

#endif
