#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdlib.h>

uint32 legend_player_reset(uint32 actor)
{
    /* Reviewed playable weapon selectors are 0..8 */
    if (r_u16(actor + 246) >= 9)
        abort();
    return sub_800527C8(actor, 0, 0);
}

uint32 sub_800527C8(uint32 actor, uint32 unused, uint32 fallback)
{
    FUNCTION_MARKER(0x800527C8, "SLES_007.30");
    static const uint16 effects[9] = {0, 12, 11, 13, 14, 15, 16, 17, 18};
    uint32 kind = r_u16(actor + 246), effect, character, result;

    effect = kind < 9 ? effects[kind] : (uint16)fallback;
    w_u16(actor + 246, 0);
    if (effect)
        sub_800233BC(actor, actor, effect, r_u16(actor + 248));
    character = 2 * r_u8(actor + 212);
    sub_8001A2FC(r_u16(0x800693FC + character), r_u32(r_u32(actor + 52)) + 1512);
    sub_8001A2FC(r_u16(0x8006946C + character), r_u32(r_u32(actor + 52)) + 1344);
    result = sub_8001A2FC(r_u16(0x80069434 + character), r_u32(r_u32(actor + 52)) + 1176);
    w_u8(actor + 281, 0);
    return result;
}
