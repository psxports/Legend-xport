#ifndef OVL_FINAL_H
#define OVL_FINAL_H

#include "psx.h"
#include "objects.h"

uint32 final_begin_stage16(void);
uint32 final_begin_stage17(void);
uint32 final_begin_stage18(void);
uint32 final_begin_stage19(void);
uint32 final_begin_stage20(void);
uint32 final_begin_stage21(void);
void final_update_tremor_zone(OBJECT *node);
uint32 final_update_second_flare(OBJECT *node);
void final_update_falling_trail_zone(OBJECT *node);

#endif
