#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
extern CdlLOC *CdIntToPos(sint32 sector, CdlLOC *position);
#include <stdlib.h>
#include <stdio.h>

/* Unverified C draft; integration deferred */

uint32 sub_800125FC(uint32 format)
{
    uint8 occupied[20] = {0};
    uint16 requirements[3];
    uint32 packed_requirements;
    uint32 index = 0u;
    uint32 result;
    uint32 required;

    FUNCTION_MARKER(0x800125FC, "SLES_007.30");
    packed_requirements = r_u32(0x80071484);
    requirements[0] = (uint16)packed_requirements;
    requirements[1] = (uint16)(packed_requirements >> 16);
    requirements[2] = r_u16(0x80071488);

    while ((uint16)index < r_u16(0x80071720u))
    {
        uint32 type = r_u8(0x800C020Cu + (uint16)index);
        uint32 slot = r_u8(0x800C04F4u + (uint16)index);
        uint32 width;
        if (type < 3u)
        {
            width = 1u << type;
            /* Constructor and snapshot-restored slots belong to the two ten-slot banks */
            if (slot >= sizeof(occupied))
                abort();
            /* Trailing marks past slot nineteen affect only unused original locals */
            while (width != 0)
            {
                if (slot < sizeof(occupied))
                    occupied[slot] = 1;
                ++slot;
                --width;
            }
        }
        ++index;
    }
    format &= 0xFFFFu;
    /* Reviewed texture resources use only the three original formats */
    if (format >= 3u)
        abort();
    required = requirements[format];
    result = (uint16)sub_8001257C(occupied, required);
    if (result == 0xFFFFu)
    {
        result = (uint16)sub_8001257C(occupied + 10u, required);
        if (result != 0xFFFFu)
            return (uint16)(result + 10u);
    }
    return result;
}

uint32 sub_80013BAC(void)
{
    FUNCTION_MARKER(0x80013BACu, "SLES_007.30");
    DISPENV first;
    DISPENV second;
    PSX_RECT rectangle;
    uint32 index;
    uint32 value;
    uint32 image;
    SetDefDispEnv(&first, 0, 0, 640, 256);
    SetDefDispEnv(&second, 0, 256, 640, 256);
    index = 0u;
    value = r_u16(0x800BF292u);
    second.screen.h = 256;
    first.screen.h = 256;
    second.screen.y = (sint16)value;
    first.screen.y = (sint16)value;
    VSync(0);
    sub_8005E814(draft_local_address(&first, sizeof(first)));
    VSync(0);
    sub_8004E214(0u);
    image = sub_8004E308();
    rectangle.x = 0;
    rectangle.y = 256;
    rectangle.w = 640;
    rectangle.h = 256;
    sub_8005E290(draft_local_address(&rectangle, sizeof(rectangle)), image);
    DrawSync(0);
    sub_8004E2C0();
    VSync(0);
    sub_8005E814(draft_local_address(&second, sizeof(second)));
    VSync(0);
    do
    {
        VSync(0);
        ++index;
    } while ((uint16)index < 250u);
    sub_80013894();
    VSync(0);
    sub_8005E814(0x800BF288u);
    return (uint32)VSync(0);
}

uint32 sub_80014888(uint32 image)
{
    FUNCTION_MARKER(0x80014888u, "SLES_007.30");
    uint32 table;
    uint32 environment;
    uint32 count;
    uint32 result;
    sint32 active;
    w_u16(0x800719D0u, 0u);
    sub_80014848();
    w_u16(0x800715E8u, 0u);
    sub_800134E0(image & 0xFFFFu, 0u, 0u);
    w_u16(0x8007194Cu, 0xFEu);
    w_u16(0x800717A4u, 0xFFF0u);
    w_u16(0x800716FCu, 2u);
    do
    {
        sub_800139C0();
        table = r_u32(0x8007184Cu);
        ClearOTagR((uint32 *)psx_addr(table, 2500u * sizeof(uint32)), 2500);
        sub_800184C0(32u, 0u, 2499u, 0u);
        sub_8002F36C();
        DrawSync(0);
        VSync(0);
        environment = r_u32(0x800719CCu);
        PutDrawEnv((DRAWENV *)psx_addr(environment, sizeof(DRAWENV)));
        environment = r_u32(0x800719D4u);
        sub_8005E814(environment);
        table = r_u32(0x8007184Cu);
        DrawOTag((uint32 *)psx_addr(table + 9996u, sizeof(uint32)));
        count = r_u16(0x800719D0u);
        w_u16(0x800719D0u, count + 1u);
        result = r_u16(0x800715E8u);
        active = (sint16)r_u16(0x800717A4u);
        result ^= 1u;
        w_u16(0x800715E8u, result);
    } while (active != 0);
    return result;
}

uint32 sub_80014848(void)
{
    FUNCTION_MARKER(0x80014848u, "SLES_007.30");
    uint32 first;
    uint32 second;
    first = r_u16(0x800715B4u);
    second = r_u16(0x80071600u);
    w_u16(0x800716B4u, first);
    w_u16(0x80071720u, second);
    return first;
}

uint32 sub_80011AF8(uint32 address)
{
    FUNCTION_MARKER(0x80011AF8, "SLES_007.30");
    uint32 balance;
    uint32 size;
    balance = r_u32(0x80071674u);
    size = r_u32(address - 4u);
    w_u32(0x80071674u, balance + 8u + size);
    return sub_800118BC(address - 4u);
}

uint32 sub_8004E2C0(void)
{
    FUNCTION_MARKER(0x8004E2C0, "SLES_007.30");
    uint32 buffer;
    uint32 size;
    buffer = r_u32(0x8007166C);
    sub_80011AF8(buffer);
    size = r_u32(0x80071824);
    buffer = sub_80011A98(size);
    w_u32(0x8007166C, buffer);
    return sub_8004DCAC();
}

uint32 sub_8004E308(void)
{
    FUNCTION_MARKER(0x8004E308, "SLES_007.30");
    CdlLOC position;
    uint32 sector = r_u32(0x800718FC), bytes = r_u32(0x8007157C);
    CdIntToPos((sint32)sector, &position);
    if (!sub_8004DA84((uint8 *)&position, r_u32(0x8007166C), bytes >> 11))
    {
#if defined(_DEBUG)
        fprintf(stderr, "Unable to read DATA resource at sector %u (%u bytes)\n", sector, bytes);
#endif
        abort();
    }
    return r_u32(0x8007166C);
}
