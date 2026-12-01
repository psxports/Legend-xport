#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

uint32 sub_80022F08(uint32 position, uint32 velocity, uint32 size1, uint32 size2, uint32 type)
{
    FUNCTION_MARKER(0x80022F08, "SLES_007.30");
    uint32 item = sub_80032EF0(), words[4], i;
    if (!item)
        return 1;
    w_u32(item + 8u, 1);
    for (i = 0; i < 4u; ++i)
        words[i] = r_u32(position + 4u * i);
    for (i = 0; i < 4u; ++i)
        w_u32(item + 12u + 4u * i, words[i]);
    for (i = 0; i < 4u; ++i)
        words[i] = r_u32(velocity + 4u * i);
    for (i = 0; i < 4u; ++i)
        w_u32(item + 28u + 4u * i, words[i]);
    w_u16(item + 48u, size1);
    w_u16(item + 50u, size2);
    w_u16(item + 46u, type);
    return words[0];
}

uint32 sub_8005915C(uint32 actor, uint32 state)
{
    FUNCTION_MARKER(0x8005915C, "SLES_007.30");
    uint32 descriptor = r_u32(actor + 36) + 2 * (uint16)(2 * state);
    w_u16(actor + 214, state);
    w_u16(actor + 216, r_u16(descriptor));
    return sub_80057A14(actor + 80, r_u16(descriptor + 2));
}

uint32 sub_800598CC(uint32 actor)
{
    FUNCTION_MARKER(0x800598CC, "SLES_007.30");
    uint32 table = r_u32(actor + 40);
    uint32 count = (r_u16(table) & 128) ? 6 : 4;
    uint32 choice, result = r_u16(actor + 232) < 150;
    if (!result)
        choice = r_u16(table + 8);
    else
    {
        choice = count * (sub_80011B8C() & 127) / 127;
        if (choice >= count)
            choice = count - 1;
        result = choice;
        if (choice == r_u16(actor + 230))
        {
            result = ++choice;
            if (choice == count)
                choice = 0;
        }
    }
    w_u16(actor + 230, choice);
    return result;
}

uint32 sub_800599B4(uint32 actor)
{
    FUNCTION_MARKER(0x800599B4, "SLES_007.30");
    sub_8005915C(actor, 0);
    w_u16(actor + 220, (sub_80011B8C() & 127) + 16);
    return sub_800598CC(actor);
}
