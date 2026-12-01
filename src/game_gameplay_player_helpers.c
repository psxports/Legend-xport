#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

uint32 sub_800525B8(uint32 player, uint32 digit, uint32 amount)
{
    FUNCTION_MARKER(0x800525B8, "SLES_007.30");
    uint32 remaining = amount, address;
    if (!remaining)
        return 0;
    address = 0x800AFFBA + 288 * (uint16)player + (uint16)digit;
    do
    {
        w_u8(address, r_u8(address) + 1);
        if (r_u8(address) == 58)
        {
            w_u8(address, 48);
            if ((uint16)digit)
                sub_800525B8((uint16)player, (uint16)(digit - 1), 1);
        }
        --remaining;
    } while (remaining);
    return 0;
}

uint32 sub_8005267C(uint32 player, uint32 amount)
{
    FUNCTION_MARKER(0x8005267C, "SLES_007.30");
    sint32 value = (sint32)amount, divisor = 100000;
    uint32 digit;
    for (digit = 0; digit < 6; ++digit)
    {
        sint32 quotient = value / divisor;
        if (quotient)
        {
            sub_800525B8((uint16)player, digit, (uint32)quotient);
            value = (sint32)((uint32)value - (uint32)quotient * (uint32)divisor);
        }
        divisor /= 10;
    }
    return 0;
}

uint32 sub_80051208(uint32 player)
{
    FUNCTION_MARKER(0x80051208, "SLES_007.30");
    uint32 mesh = r_u32(r_u32(0x800AFEF4 + 288 * (uint16)player));
    uint32 i, result = 0;
    for (i = 0; i < 3; ++i)
    {
        uint32 sum = r_u32(mesh + 0x548 + 4 * i) + r_u32(mesh + 0x5F0 + 4 * i);
        result = (sint32)sum >> 1;
        w_u32(0x1F800028 + 4 * i, result);
    }
    return result;
}

uint32 sub_80051B14(uint32 motion, uint32 position, uint32 floor, uint32 effects)
{
    FUNCTION_MARKER(0x80051B14, "SLES_007.30");
    sint32 acceleration = r_s16(motion + 4);
    uint32 velocity;
    uint32 height, result;
    w_u16(motion + 6, 0);
    velocity = r_u32(motion) + acceleration / 4;
    w_u32(motion, velocity);
    height = r_u32(position + 4) + ((sint32)velocity >> 3);
    w_u32(position + 4, height);
    result = (sint32)height < (sint32)floor;
    if ((sint32)r_u32(motion) > 0 && !result)
    {
        w_u32(position + 4, floor);
        if ((sint32)r_u32(motion) >= 1025 && (uint16)effects)
        {
            uint32 force, channel, volume;
            w_u32(0x1F80002C, 5);
            w_u32(0x1F800028, 0);
            w_u32(0x1F800030, 0);
            sub_80022F08(position, 0x1F800028, 5, 5, 3);
            sub_8004EC38(4);
            force = r_u32(motion) << 2;
            if ((sint32)force >= 16001)
                force = 16000;
            channel = (uint16)sub_800448F4();
            volume = (uint16)sub_80044F58(force);
            sub_8004486C(1, channel, 1, 800, volume, r_u16(0x80071A20));
        }
        result = 1;
        w_u32(motion, 0);
        w_u16(motion + 6, 1);
    }
    return result;
}
