#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

uint32 sub_80059C00(void)
{
    FUNCTION_MARKER(0x80059C00, "SLES_007.30");
    return sub_80059C50(0x8006A060);
}

uint32 sub_80059C28(void)
{
    FUNCTION_MARKER(0x80059C28, "SLES_007.30");
    return sub_80059C50(0x8006A080);
}

uint32 sub_80014194(void)
{
    FUNCTION_MARKER(0x80014194u, "SLES_007.30");
    uint32 selector, mode, position, state, offset;
    selector = r_u16(0x80071770);
    mode = r_u16(0x800715FC);
    position = r_u32(0x800715C4);
    state = r_u16(0x800717E0);
    offset = 4 * (uint32)(sint32)(sint16)selector;
    w_u32(0x80071984, r_u32(0x800AFCF0 + offset));
    w_u16(0x800716F4, selector);
    w_u16(0x800715A0, mode);
    w_u32(0x80071560, position);
    w_u16(0x8007177C, state);
    return offset;
}

uint32 sub_80014230(void)
{
    FUNCTION_MARKER(0x80014230u, "SLES_007.30");
    uint32 selector = r_u16(0x800716F4), mode = r_u16(0x800715A0);
    uint32 position = r_u32(0x80071560), state = r_u16(0x8007177C), result;
    w_u16(0x80071770, selector);
    w_u16(0x800715FC, mode);
    w_u32(0x800715C4, position);
    w_u16(0x800717E0, state);
    do
    {
        result = sub_80063C94(3, 0, 0);
    } while (!result);
    return result;
}

uint32 sub_80014B44(void)
{
    FUNCTION_MARKER(0x80014B44u, "SLES_007.30");
    uint32 stage = r_u16(0x80071594), result;
    uint16 offset = 0;
    while (r_u8(0x800685B0 + offset) != stage)
        offset = (uint16)(offset + 2);
    result = r_u8(0x800685B1 + offset);
    w_u16(0x80071594, result);
    return result;
}
