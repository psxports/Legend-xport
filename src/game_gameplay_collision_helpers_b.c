#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

uint32 sub_800475A8(uint32 collision)
{
    FUNCTION_MARKER(0x800475A8, "SLES_007.30");
    uint32 active = r_u32(collision + 20), count;
    w_u32(collision + 16, 0);
    w_u32(collision + 128, 0);
    w_u16(collision + 144, 0);
    if (!active)
        return 0;
    count = r_u16(0x80071688);
    if (count >= 128)
        return count + 1;
    w_u16(0x80071688, count + 1);
    w_u32(0x800BF2C0 + 4 * count, collision);
    return 4 * count;
}
