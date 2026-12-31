#ifndef ONLINE_H
#define ONLINE_H

#include "xport.h"

#if USE_NET
typedef enum ONLINE_STYLE
{
    ONLINE_HEADING,
    ONLINE_OPTION,
    ONLINE_SELECTED,
    ONLINE_VALUE,
    ONLINE_HINT,
    ONLINE_MESSAGE,
    ONLINE_LOCAL,
    ONLINE_PARTNER
} ONLINE_STYLE;

typedef void (*ONLINE_LABEL)(uint32 y, const char *text, ONLINE_STYLE style);
sint32 online_menu(uint16 keys, sint32 enter, ONLINE_LABEL label);
void online_after_scanout(void);
sint32 online_active(void);
void online_begin_campaign(void);
void online_exchange(void);
void online_cancel_selection(void);
sint32 online_playing(void);
void online_end_campaign(void);
void online_close(void);
void online_status(const char *title);
void online_wait(void);
sint32 online_save_stage(const char *stage);
#endif

#endif
