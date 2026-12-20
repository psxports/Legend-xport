#ifndef OVL_CHURCH_H
#define OVL_CHURCH_H

#include "psx.h"
#include "objects.h"

uint32 church_begin_stage12(void);
uint32 church_begin_stage13(void);
uint32 church_begin_stage14(void);
uint32 church_begin_stage15(void);
uint32 church_load_actor_bank20(void);
uint32 church_load_actor_bank17(void);
uint32 church_draw_flare(FLARE *state, const sint16 positions[8][3]);
uint32 church_update_first_flare(OBJECT *node);

#endif
