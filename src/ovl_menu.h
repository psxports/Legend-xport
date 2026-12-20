#ifndef OVL_MENU_H
#define OVL_MENU_H

#include "psx.h"

typedef struct MENU_STATE
{
    uint16 panel_offset, vertical_offset;
    uint16 left_edge, right_edge;
    uint16 consumed;
} MENU_STATE;

extern MENU_STATE menu_state;

uint32 menu_open(void);

#endif
