#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

uint32 sub_80053A28(uint32 position, uint32 effect)
{
    FUNCTION_MARKER(0x80053A28, "SLES_007.30");
    uint32 channel, volume;
    w_u32(0x1F800028, 0);
    w_u32(0x1F80002C, 5);
    w_u32(0x1F800030, 0);
    sub_80022CC0(position, 0x1F800028, 3, 5);
    sub_8004EC38((uint16)effect >> 4);
    channel = (uint16)sub_800448F4();
    volume = (uint16)sub_80044F58(10000);
    return sub_8004486C(1, channel, (effect & 15) ? 43 : 1, 800, volume, r_u16(0x80071A20));
}

uint32 sub_800539C0(uint32 actor, uint32 bone)
{
    FUNCTION_MARKER(0x800539C0, "SLES_007.30");
    uint32 mode = r_u16(actor + 246);
    if (mode == 7)
        return (uint16)(bone - 8) < 2;
    if ((mode >= 1 && mode <= 6) || mode == 8)
        return (uint16)bone == 9;
    return 0;
}
