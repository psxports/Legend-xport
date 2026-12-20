#ifndef PROPS_H
#define PROPS_H

#include "psx.h"
#include "objects.h"

void props_update_breakable(OBJECT *node);
void props_update_hinged_prop(OBJECT *node);
uint32 props_update_fixed_body(OBJECT *node);
void props_update_floating_prop(OBJECT *node);
uint32 props_spawn_walking_spr(uint32 region, uint32 offset);
uint32 props_spawn_floating_prop(void);
void props_spawn_fixed_body(uint32 x, uint32 y, uint32 z, uint32 height);
uint32 props_spawn_swinging_prop(uint32 x, uint32 y, uint32 z, uint32 first, uint32 last);
uint32 props_spawn_enemy_at_pos(uint32 kind, uint32 strength, uint32 slot, uint32 x, uint32 y, uint32 z);
uint32 props_spawn_breakable(uint32 region, uint32 offset, uint32 effect);
uint32 props_spawn_hinged_prop(uint32 region, uint32 offset, uint32 kind, uint32 effect);
uint32 props_spawn_hopping_spr(uint32 region, uint32 offset);
uint32 props_draw_billboard(const uint32 *pos, uint32 tex, uint32 scale, uint32 blend, uint32 shade);
uint32 props_update_hopping_spr(OBJECT *node);
uint32 props_update_jumping_spr(OBJECT *node);
uint32 props_update_walking_spr(OBJECT *node);
uint32 props_spawn_rolling_trap(uint32 region, uint32 offset);
uint32 props_spawn_dropping_trap(uint32 region, uint32 offset);
void props_update_rolling_trap(OBJECT *node);
void props_update_dropping_trap(OBJECT *node);
uint32 props_spawn_falling_trap(uint32 region, uint32 offset);
uint32 props_update_falling_trap(OBJECT *node);
uint32 props_spawn_oscillating_obstacle(uint32 region, uint32 offset, uint32 variant);
uint32 props_update_oscillating_obstacle(OBJECT *node);

#endif
