#ifndef ANIMATED_SURFACE_H
#define ANIMATED_SURFACE_H

#include "psx.h"
#include "objects.h"

uint32 animated_surface_spawn_burst_sequence(const uint32 *pos, uint32 period, uint32 scale, uint32 kind);
uint32 animated_surface_update_burst_sequence(OBJECT *node);
void animated_surface_update_falling_trail_object(OBJECT *node);
uint32 animated_surface_spawn_falling_trail(const uint32 *pos, uint32 heading);
uint32 animated_surface_update_wave_surface(OBJECT *node);

#endif
