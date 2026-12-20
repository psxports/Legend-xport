#ifndef OVL_ARENA_H
#define OVL_ARENA_H

#include "psx.h"
#include "objects.h"

uint32 arena_begin_stage8(void);
uint32 arena_begin_stage9(void);
uint32 arena_begin_stage10(void);
uint32 arena_begin_stage11(void);
uint32 arena_load_actor_bank16(void);
uint32 arena_load_actor_bank10(void);
uint32 arena_initialize_snow(void);
uint32 arena_update_sky_glow(OBJECT *node);

#endif
