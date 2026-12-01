#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdint.h>
#include <stdlib.h>

/* Unverified draft C; integration deferred */
/* TODO: Missing external boundaries require fail-fast during integration */

void sub_80058678(void)
{
    FUNCTION_MARKER(0x80058678, "SLES_007.30");
    uint32 script = r_u32(0x8007165C), opcode, value, address, index, position, advance, a, b, c, d, e, f, g, h, i;
    for (;;)
    {
        opcode = r_u16(script);
        advance = 0;
        switch (opcode)
        {
            case 0:
                address = r_u32(script + 4);
                value = r_u16(script + 2);
                w_u16(address, value);
                advance = 8;
                break;
            case 1:
                address = r_u32(script + 4);
                value = r_u32(script + 8);
                w_u32(address, value);
                advance = 12;
                break;
            case 2:
                if (!r_u16(0x80071820))
                    w_u16(0x80071820, r_u16(script + 2) + 1);
                value = r_u16(0x80071820);
                if (value < 2)
                {
                    w_u16(0x80071820, 0);
                    advance = 4;
                }
                else
                {
                    w_u16(0x80071820, value - 1);
                    goto pause;
                }
                break;
            case 3:
                position = r_u8(0x800AFFB0) ? r_u16(0x800AFFCC) : 0;
                if (r_u8(0x800B00D0))
                {
                    sint32 other_position = r_s16(0x800B00EC);
                    if ((sint32)position < other_position)
                        position = other_position;
                }
                if (position < r_u16(script + 2))
                    goto pause;
                advance = 4;
                break;
            case 4:
            case 38:
            case 47:
                if (r_u16(0x80071774) != r_u16(script + 4) || r_u16(0x800717A0) != r_u16(script + 6))
                {
                    c = r_u16(0x80071774);
                    d = r_u16(0x800717A0);
                    a = r_u16(script + 4);
                    b = r_u16(script + 6);
                    w_u32(0x8007165C, script);
                    w_u16(0x80071664, c);
                    w_u16(0x8007169C, d);
                    w_u16(0x80071774, a);
                    w_u16(0x800717A0, b);
                    return;
                }
                if (opcode == 47)
                {
                    if (r_u16(0x800717FC) != 2)
                        goto pause;
                }
                else
                {
                    if (r_u16(0x8007172C))
                        goto pause;
                    if (opcode == 4 && r_u16(0x800716BC))
                        goto pause;
                    w_u16(0x800717A0, r_u16(0x8007169C));
                }
                advance = 8;
                break;
            case 5:
                goto pause;
            case 6:
                a = r_u16(script + 2);
                b = r_u16(script + 4);
                c = r_u16(script + 6);
                d = r_u16(script + 8);
                e = r_u16(script + 10);
                f = r_u16(script + 12);
                value = r_u16(script + 14);
                w_u16(0x800717D0, 1);
                w_u16(0x800719AC, a);
                w_u16(0x800715DC, b);
                w_u16(0x80071A54, c);
                w_u16(0x800719A0, d);
                w_u16(0x800715D0, e);
                w_u16(0x80071A4C, f);
                w_u16(0x80071A2C, value);
                advance = 16;
                break;
            case 7:
                a = r_u16(script + 4);
                b = r_u16(script + 6);
                w_u16(0x80071774, a);
                w_u16(0x800717A0, b);
                if (!b)
                    w_u16(0x800717A0, r_u16(0x80071728) - 1);
                advance = 8;
                break;
            case 8:
                if (r_u16(r_u32(script + 4)) != r_u16(script + 2))
                    goto pause;
                advance = 8;
                break;
            case 9:
                if (r_u32(r_u32(script + 4)) != r_u32(script + 8))
                    goto pause;
                advance = 12;
                break;
            case 10:
            case 11:
                index = 8 * r_u16(script + 2);
                a = r_u16(script + 4);
                w_u16(0x800BEFBA + index, a);
                if (opcode == 11)
                    w_u16(0x800C5D4E + index, a);
                b = r_u16(script + 6);
                w_u16(0x800BEFB8 + index, b);
                if (opcode == 11)
                    w_u16(0x800C5D4C + index, b);
                advance = 8;
                break;
            case 12:
            case 13:
                value = r_u32(script + 4);
                index = 8 * r_u16(script + 2);
                w_u16(0x800BEE70 + index, (uint8)value);
                if (opcode == 13)
                    w_u16(0x800C5CFC + index, (uint8)value);
                w_u16(0x800BEE72 + index, (uint8)(value >> 8));
                if (opcode == 13)
                    w_u16(0x800C5CFE + index, (uint8)(value >> 8));
                w_u16(0x800BEE74 + index, (uint8)(value >> 16));
                if (opcode == 13)
                    w_u16(0x800C5D00 + index, (uint8)(value >> 16));
                advance = 8;
                break;
            case 14:
                w_u32(0x800717D8, r_u16(script + 2));
                advance = 4;
                break;
            case 15:
                value = r_u16(script + 2);
                w_u32(0x800718F4, value);
                w_u32(0x800717D8, value);
                advance = 4;
                break;
            case 16:
                a = r_u8(script + 2);
                c = r_u32(script + 4);
                b = r_u16(script + 2) >> 8;
                sub_80023244(a, b, c);
                advance = 8;
                break;
            case 17:
            case 18:
                a = r_u8(script + 2);
                d = r_u32(script + 4);
                b = r_u16(script + 2) >> 8;
                sub_8002372C(a, b, opcode == 18, d);
                advance = 8;
                break;
            case 19:
                value = r_u16(script + 2);
                w_u16(0x80071744, 1);
                w_u16(0x800718B0, value);
                advance = 4;
                break;
            case 20:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                sub_80023D1C(a, b);
                advance = 4;
                break;
            case 21:
                advance = 4;
                break;
            case 22:
                e = r_u8(script + 6);
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                c = r_u8(script + 4);
                d = r_u8(script + 5);
                f = r_u8(script + 7);
                g = r_u8(script + 8);
                h = r_u8(script + 9);
                i = r_u8(script + 10);
                sub_80026D18(a, b, c, d, e, f, g, h, i);
                advance = 12;
                break;
            case 23:
                e = r_u16(script + 18);
                d = r_u16(script + 16);
                f = r_u16(script + 18);
                h = r_u16(script + 20);
                i = r_u16(script + 22);
                a = r_u32(script + 4);
                b = r_u32(script + 8);
                c = r_u32(script + 12);
                sub_80026D8C(a, b, c, d, e, f, 0, h, i);
                advance = 24;
                break;
            case 24:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                c = r_u16(script + 4);
                d = r_u16(script + 6);
                e = r_u32(script + 8);
                sub_80024074(a, b, c, d, e);
                advance = 12;
                break;
            case 25:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                sub_8002823C(a, b);
                advance = 4;
                break;
            case 26:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                sub_80028480(a, b);
                advance = 4;
                break;
            case 27:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                sub_800287AC(a, b);
                advance = 4;
                break;
            case 28:
                w_u16(0x800AFF8C, r_u8(script + 2));
                w_u16(0x800AFF8E, r_u16(script + 2) >> 8);
                advance = 4;
                break;
            case 29:
                w_u16(0x800B00AC, r_u8(script + 2));
                w_u16(0x800B00AE, r_u16(script + 2) >> 8);
                advance = 4;
                break;
            case 30:
                value = r_u8(0x800AFFB0) && r_s16(0x800AFF8C) != -1;
                if (r_u8(0x800B00D0) && r_s16(0x800B00AC) != -1)
                    value = 1;
                if (value)
                    goto pause;
                advance = 4;
                break;
            case 31:
            case 32:
            case 35:
                if (r_s16(0x8007192C) < 0)
                    goto pause;
                if (r_u32(0x800715B8))
                    w_u16(0x8007192C, opcode == 31 ? -32 : -16);
                if (r_u16(0x8007192C))
                    goto pause;
                if (opcode == 31)
                {
                    sub_80013FE8(r_u16(script + 2) & 127, 230, 0xFFFF);
                    w_u16(0x8007192C, 32);
                }
                else if (opcode == 32)
                {
                    sub_80014230();
                    w_u16(0x8007192C, 4);
                }
                else
                {
                    sub_80014194();
                    sub_80013FE8(r_u16(script + 2) & 127, 230, 0xFFFF);
                    w_u16(0x8007192C, 4);
                }
                advance = 4;
                break;
            case 33:
                w_u16(0x800717F8, r_u16(script + 2));
                advance = 4;
                break;
            case 34:
                value = r_u16(script + 2);
                w_u16(0x800718D4, 0);
                w_u16(0x80071904, 0);
                w_u16(0x80071558, value);
                advance = 4;
                break;
            case 36:
                w_u16(0x80071850, r_u16(script + 4));
                w_u16(0x80071852, r_u16(script + 8));
                w_u16(0x80071854, r_u16(script + 12));
                advance = 16;
                break;
            case 37:
                e = r_u32(script + 12);
                a = r_u16(script + 2);
                b = r_u16(script + 4);
                c = r_u16(script + 6);
                f = r_u32(script + 16);
                d = r_u32(script + 8);
                sub_80026B78(a, b, c, d, e, f);
                advance = 20;
                break;
            case 39:
                e = r_u16(script + 10);
                a = r_u16(script + 2);
                b = r_u16(script + 4);
                c = r_u16(script + 6);
                d = r_u16(script + 8);
                value = sub_800294B4(a, b, c, d, e);
                if (!value)
                    goto pause;
                advance = 12;
                break;
            case 40:
                value = r_u16(0x80071940);
                w_u16(0x80071764, 90);
                w_u16(0x80071950, value == 0);
                advance = 4;
                break;
            case 41:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                sub_8002A908(a, b);
                advance = 4;
                break;
            case 42:
            case 43:
                a = r_u8(script + 2);
                b = r_u16(script + 2) >> 8;
                sub_8002AA44(a, b, opcode == 43);
                advance = 4;
                break;
            case 44:
                value = r_u16(script + 2);
                sub_800451B8(256, 0, 256, 0);
                sub_80013FE8(value & 127, 230, 1);
                advance = 4;
                break;
            case 45:
                sub_800236DC(0, 80);
                advance = 4;
                break;
            case 46:
                if (r_u8(0x800AFFB0) && !r_u8(0x80071768))
                    w_u8(0x80071768, 1);
                if (r_u8(0x800B00D0) && !r_u8(0x80071769))
                    w_u8(0x80071769, 1);
                advance = 4;
                break;
            default:
                /* The original stalls permanently on an opcode outside 0..47 */
                for (;;)
                {
                }
        }
        script += advance;
    }
pause:
    w_u32(0x8007165C, script);
}

uint32 sub_800215EC(void)
{
    uint16 tile = 0xFFFF;
    uint32 query_x, query_z, divisor, focus_count, numerator, ground_y, focus_y, i, zone, terrain, base_angle, dx, dz, abs_x, abs_z;
    uint32 players, distance, target_angle, angle, width, height, base_x, base_z, result;
    FUNCTION_MARKER(0x800215EC, "SLES_007.30");
    divisor = r_u32(0x80071A08);
    if (divisor)
    {
        numerator = r_u32(0x800BF7E4);
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        ground_y = (uint32)((sint32)numerator / (sint32)divisor);
        focus_count = r_u32(0x80071738);
        numerator = r_u32(0x800AF01C);
        if (!focus_count || (focus_count == 0xFFFFFFFF && numerator == 0x80000000))
            abort();
        focus_y = (uint32)((sint32)numerator / (sint32)focus_count);
        numerator = r_u32(0x800BF7E0);
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        query_x = (uint32)((sint32)numerator / (sint32)divisor);
        numerator = r_u32(0x800BF7E8);
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        query_z = (uint32)((sint32)numerator / (sint32)divisor);
        w_u32(0x800BF7E4, ground_y);
        w_u32(0x800AF01C, focus_y);
    }
    w_u16(0x1F800020, 0);
    w_u16(0x1F800024, 0);
    w_u16(0x1F800022, 0 - r_u16(0x800BBFD6));
    sub_8005D138(0x1F800020, 0x1F800000);
    w_u32(0x1F800028, (uint32)((sint32)(r_u32(0x800AF674) + r_u32(0x800AF6E0)) >> 1));
    w_u32(0x1F800030, r_u32(0x800AF6B8));
    sub_8005CC48(0x1F800000, 0x1F800028, 0x1F800028);
    w_u32(0x800BF7E0, r_u32(0x1F800028) + r_u32(0x800BBFC4));
    w_u32(0x800BF7E8, r_u32(0x1F800030) + r_u32(0x800BBFCC));
    if (!divisor)
    {
        /* Valid gameplay supplies at least three camera contributions */
        abort();
    }
    sub_80046324(query_x, query_z, draft_local_address(&tile, sizeof(tile)));
    zone = tile == 0xFFFF ? 0 : r_u8(r_u32(0x80071704) + 14 * tile + 9);
    terrain = r_u32(0x8007167C) + 28 * zone;
    w_u32(0x800AF6C0, r_u32(terrain + 4));
    w_u32(0x800AF6C4, r_u32(terrain + 8));
    w_u32(0x800AF6C8, r_u32(terrain + 12));
    angle = r_u16(terrain + 16);
    w_u32(0x800BD1F8, r_u32(terrain + 20));
    base_angle = r_u16(r_u32(0x800716D0) + 2 * zone);
    w_u16(0x80071604, angle);
    w_u32(0x80071944, r_u32(terrain + 24));
    dx = r_u32(0x800AEEA0) - r_u32(0x800C9E40);
    dz = r_u32(0x800AEEA8) - r_u32(0x800C9E48);
    players = r_u8(0x800AFFB0) && r_u8(0x800B00D0) ? 2 : 1;
    abs_x = (sint32)dx < 0 ? 0 - dx : dx;
    abs_z = (sint32)dz < 0 ? 0 - dz : dz;
    target_angle = base_angle + angle;
    if (((sint32)abs_x >= 32 || (sint32)abs_z >= 32) && (sint32)players < (sint16)r_u16(0x800715A8))
    {
        distance = sub_8001F8A8(r_u32(0x800AEEA0) - r_u32(0x800C9E40), r_u32(0x800AEEA8) - r_u32(0x800C9E48));
        angle = sub_80046B84(dx, dz, distance);
        angle = sub_80046D0C((uint32)(sint32)(sint16)(angle + r_u16(0x80071604) - base_angle));
        if ((sint16)angle < -160)
            angle = (uint32)-160;
        if ((sint16)angle > 160)
            angle = 160;
        target_angle = base_angle + angle;
    }
    if (!r_u8(0x800716EC))
        w_u16(0x80071654, sub_800211D8(r_u16(0x80071654), (uint32)(sint32)(sint16)target_angle));
    else
        w_u16(0x80071654, target_angle);
    w_u32(0x800AF020, r_u32(0x800BF7E8));
    w_u32(0x800AF018, r_u32(0x800BF7E0));
    width = r_u32(0x800AF6E0) - r_u32(0x800AF674);
    w_u32(0x80071630, width);
    if (!r_u16(0x80071A30) && (sint32)width < 3000)
        w_u32(0x80071630, 3000);
    width = r_u32(0x80071630);
    height = (uint32)((sint32)(0 - width) >> 1) - width;
    height += (uint32)((sint32)height >> 2);
    if ((sint32)height < -7000)
        height = (uint32)-7000;
    if ((sint32)height < (sint32)r_u32(0x800AF6C4))
        w_u32(0x800AF6C4, height);
    w_u16(0x1F800020, 0);
    w_u16(0x1F800024, 0);
    w_u32(0x800BC040, r_u32(0x800BF7E0));
    w_u32(0x800BC044, r_u32(0x800BF7E4) + r_u32(0x800AF6C4));
    w_u32(0x800BC048, r_u32(0x800BF7E8));
    w_u16(0x1F800022, r_u16(0x80071654));
    sub_8005D138(0x1F800020, 0x1F800000);
    w_u16(0x1F800022, 0);
    w_u16(0x1F800020, r_u16(0x800AF6C0));
    w_u16(0x1F800024, r_u16(0x800AF6C8));
    width = r_u32(0x80071630);
    width += (uint32)((sint32)((uint32)((sint32)width >> 5) + width) >> 5) + (uint32)((sint32)width >> 5);
    w_u32(0x80071630, width);
    if ((sint32)width >= 12001)
    {
        width = 12000;
        w_u32(0x80071630, width);
    }
    if (r_s16(0x800AF6C0) < (sint32)width)
        w_u16(0x1F800020, width);
    sub_8005CDD8(0x1F800000, 0x1F800020, 0x1F800028);
    w_u32(0x800BC048, r_u32(0x800BC048) + r_u32(0x1F800030));
    w_u32(0x800BC040, r_u32(0x800BC040) + r_u32(0x1F800028));
    terrain = r_u32(0x80071954) + 8 * zone;
    base_x = r_u32(terrain);
    base_z = r_u32(terrain + 4);
    angle = r_u16(r_u32(0x800716D0) + 2 * zone);
    w_u16(0x1F800020, 0);
    w_u16(0x1F800024, 0);
    w_u16(0x1F800022, angle - 1024);
    sub_8005D138(0x1F800020, 0x1F800000);
    w_u32(0x1F800028, r_u32(0x800BC040) - base_x);
    w_u32(0x1F800030, r_u32(0x800BC048) - base_z);
    sub_8005CC48(0x1F800000, 0x1F800028, 0x1F800028);
    if ((sint32)r_u32(0x80071944) < (sint32)r_u32(0x1F800030))
    {
        w_u32(0x1F800030, r_u32(0x80071944));
        w_u16(0x1F800020, 0);
        w_u16(0x1F800024, 0);
        w_u16(0x1F800022, 1024 - r_u16(r_u32(0x800716D0) + 2 * zone));
        sub_8005D138(0x1F800020, 0x1F800000);
        sub_8005CC48(0x1F800000, 0x1F800028, 0x1F800028);
        w_u32(0x800BC040, r_u32(0x1F800028) + base_x);
        w_u32(0x800BC048, r_u32(0x1F800030) + base_z);
    }
    for (i = 0; i < 3; ++i)
        w_u32(0x1F800028 + 4 * i, r_u32(0x800BC040 + 4 * i) - r_u32(0x800BBFC4 + 4 * i));
    if ((sint32)sub_80047640(r_u32(0x1F800028), r_u32(0x1F80002C), r_u32(0x1F800030)) < 32)
        for (i = 0; i < 4; ++i)
            w_u32(0x800BC040 + 4 * i, r_u32(0x800BBFC4 + 4 * i));
    if (r_u8(0x800716EC))
        for (i = 0; i < 4; ++i)
            w_u32(0x800BBFC4 + 4 * i, r_u32(0x800BC040 + 4 * i));
    distance = r_u32(0x80071550) - r_u32(0x800716B0);
    if ((sint32)distance < 0)
        distance = 0 - distance;
    w_u32(0x800BC0B4, r_u32(0x800AF018));
    w_u32(0x800BC0B8, r_u32(0x800AF01C) + r_u32(0x800BD1F8));
    w_u32(0x800BC0B8, r_u32(0x800AF01C) + r_u32(0x800BD1F8) - (uint32)((sint32)distance >> 3) - (uint32)((sint32)distance >> 4));
    w_u32(0x800BC0BC, r_u32(0x800AF020));
    w_u32(0x1F800028, r_u32(0x800AF018) - r_u32(0x800BC0A4));
    w_u32(0x1F80002C, r_u32(0x800BC0B8) - r_u32(0x800BC0A8));
    w_u32(0x1F800030, r_u32(0x800AF020) - r_u32(0x800BC0AC));
    if ((sint32)sub_80047640(r_u32(0x1F800028), r_u32(0x1F80002C), r_u32(0x1F800030)) < 32)
        for (i = 0; i < 4; ++i)
            w_u32(0x800BC0B4 + 4 * i, r_u32(0x800BC0A4 + 4 * i));
    result = r_u8(0x800716EC);
    if (result)
    {
        for (i = 0; i < 4; ++i)
            w_u32(0x800BC0A4 + 4 * i, r_u32(0x800BC0B4 + 4 * i));
        result = r_u32(0x800BC0BC);
    }
    w_u32(0x80071A08, 0);
    w_u8(0x800716EC, 0);
    return result;
}

/* TODO: Overlay and SDK boundaries require fail-fast integration */
extern void draft_guest_call_void(uint32 address);
extern uint32 sub_8005C154(uint32 command);

extern void sub_800485D0(uint32), sub_8004848C(uint32), sub_8004C7C4(uint32);

uint32 sub_8004CCA8(void)
{
    FUNCTION_MARKER(0x8004CCA8, "SLES_007.30");
    uint32 overlay = 0, stage = r_u16(0x80071594), frame, buffer, delay;
    sint32 fade;
    switch (stage)
    {
        case 0:
            overlay = 0x800C9EFC;
            break;
        case 1:
            overlay = 0x800CA078;
            break;
        case 2:
            overlay = 0x800CA254;
            break;
        case 3:
            overlay = 0x800C9EC0;
            break;
        case 4:
            overlay = 0x800CA180;
            break;
        case 5:
            overlay = 0x800CA35C;
            break;
        case 6:
            overlay = 0x800CA5B8;
            break;
        case 8:
            overlay = 0x800C9F90;
            break;
        case 9:
            overlay = 0x800CA220;
            break;
        case 10:
            overlay = 0x800CA3AC;
            break;
        case 11:
            overlay = 0x800CA750;
            break;
        case 12:
            overlay = 0x800C9EDC;
            break;
        case 13:
            overlay = 0x800CA010;
            break;
        case 14:
        case 18:
            overlay = 0x800CA2B8;
            break;
        case 15:
            overlay = 0x800CA5F8;
            break;
        case 16:
            overlay = 0x800C9F14;
            break;
        case 17:
            overlay = 0x800CA050;
            break;
        case 19:
            overlay = 0x800CA614;
            break;
        case 20:
            overlay = 0x800CA968;
            break;
        case 21:
            overlay = 0x800CAAF0;
            break;
    }
    if (stage == 0 || stage == 3 || stage == 8 || stage == 12 || stage == 16 || stage == 19)
        w_u16(0x80071940, 99);
    if (overlay)
        draft_guest_call_void(overlay);
    sub_80048154();
    sub_8005B278(0);
    w_u16(0x8007194C, 254);
    w_u16(0x800717A4, (uint32)-8);
    w_u16(0x800716FC, 2);
    sub_8005B278(0);
    sub_80048180();
    sub_80013B64(1, 0, 0, 0);
    sub_800451B8(0, 1, 0, 2);
    fade = r_s16(0x8007194C);
    w_u8(0x80071544, 0);
    while (fade != 255 || r_s16(0x800717A4))
    {
        sub_80011BB8();
        sub_80058678();
        sub_80048EB8();
        sub_80049180();
        sub_800139C0();
        sub_8005E4D0(r_u32(0x8007184C), 2500);
        w_u16(0x800717C0, 0);
        sub_800471D8();
        sub_80047590();
        sub_8002B134();
        if (r_u16(0x8007199C))
            sub_800571F0();
        else
            sub_80056C28();
        if (r_u16(0x8007199C))
            sub_8003F5E0();
        else
        {
            sub_8003F008();
            sub_80026A88();
        }
        if (!r_u16(0x8007199C))
            sub_80030D84();
        sub_800470FC();
        sub_80047B68();
        if (!r_u16(0x8007199C))
            sub_8003220C();
        sub_8004EC74();
        if (!r_u16(0x8007199C))
            sub_8002B9B4();
        sub_800225C8();
        if (r_u16(0x80071594) == 4)
            draft_guest_call_void(0x800CA0B4);
        sub_800206D8();
        sub_80050E48();
        sub_8002F0F8();
        sub_8002F36C();
        if (!r_u16(0x8007199C))
        {
            sub_8003076C();
            sub_8002FC3C();
            sub_80030188();
            sub_8002F98C();
            sub_800485D0(r_u32(0x8007184C) + 9996);
            if (r_u16(0x800719E4))
                sub_8004848C(2498);
        }
        sub_8004BD40();
        sub_800140DC();
        sub_80045048(0);
        sub_80044A5C(1);
        sub_8005DFE4(0);
        if (r_u16(0x800717D0))
        {
            sub_80012330(r_s16(0x800715EC), r_s16(0x80071578), r_s16(0x800716F0), r_s16(0x8007162C));
            w_u16(0x800717D0, 0);
        }
        buffer = r_u32(0x800719D4);
        delay = r_u16(0x800717C4);
        w_u32(0x800719F0, buffer);
        if (delay)
        {
            sub_8005B278(4);
            w_u16(0x800717C4, r_u16(0x800717C4) - 1);
        }
        else if (r_u8(0x80071544))
            sub_8005B278(2);
        else
            while ((sint32)sub_8005C154(0xF2000001) < 507)
            {
            }
        sub_80048180();
        sub_8005E814(r_u32(0x800719F0));
        sub_8005E648(r_u32(0x800719CC));
        sub_8005E5D8(r_u32(0x8007184C) + 9996);
        frame = r_u16(0x800719D0);
        buffer = r_u16(0x800715E8);
        w_u16(0x800719D0, frame + 1);
        w_u16(0x800715E8, buffer ^ 1);
        sub_8004C720();
        if (!r_u16(0x80071A38))
        {
            if (r_u8(0x800AFFB0) && ((r_u16(0x80071790) & 0x800) || !r_u16(0x80071A24)))
                sub_8004C7C4(0);
            if (r_u8(0x800B00D0) && ((r_u16(0x80071792) & 0x800) || !r_u16(0x80071A26)))
                sub_8004C7C4(1);
        }
        fade = r_s16(0x8007194C);
    }
    sub_80013B64(0, 0, 0, 0);
    sub_8004BC4C();
    sub_80013974();
    sub_800451B8(0x8000, (uint32)-8, 0x8000, (uint32)-4);
    sub_80045048(2);
    sub_80013F80();
    return sub_800455DC();
}

/* TODO: GTE adapters require fail-fast integration */
static void draft_5a7fc_link(uint32 packet, uint32 tag, uint32 words)
{
    uint32 previous = r_u32(tag);
    w_u32(packet, previous | (words << 24));
    w_u32(tag, packet & 0xFFFFFF);
}

void sub_8005A7FC(uint32 vertices, uint32 records, uint32 normals, uint32 depth_bias)
{
    FUNCTION_MARKER(0x8005A7FC, "SLES_007.30");
    static const uint32 record_size[6] = {12, 16, 20, 28, 24, 28};
    uint32 packet = r_u32(0x80071680), ordering = r_u32(0x8007184C);
    sint32 kind = r_s16(records), remaining = r_s16(records + 2) - 1;
    sint32 category;
    records += 4;
    for (category = 0; category < 6; ++category)
    {
        if (kind != category)
            continue;
        if (category == 0)
            draft_gte_data(6, 0x30969696);
        if (category == 1)
            draft_gte_data(6, 0x38969696);
        if (category == 4)
            draft_gte_data(6, 0x34969696);
        if (category == 5)
            draft_gte_data(6, 0x3C969696);
        do
        {
            uint32 packed, index[4], normal_words[4], xy[3], colors[3], i, depth, tag, uv1, uv2, uv3, uv4;
            uint32 fourth_xy, fourth_color, vertex0, vertex1, normal0, normal1, color;
            uint32 triangle = category == 0 || category == 2 || category == 4;
            sint64 depth_sum;
            packed = r_u32(records + (category < 2 ? 4 : category == 2 ? 12 : 16));
            index[2] = (uint32)r_s16(records + (category < 2 ? 8 : category == 2 ? 16 : 20)) * 8;
            index[1] = (packed >> 16) * 8;
            index[0] = (packed & 65535) * 8;
            for (i = 0; i < 3; ++i)
            {
                draft_gte_data(2 * i, r_u32(vertices + index[i]));
                draft_gte_data(2 * i + 1, r_u32(vertices + index[i] + 4));
            }
            draft_gte_command(0x280030);
            if (category < 4)
            {
                normal_words[0] = r_u32(normals + index[0]);
                normal_words[1] = r_u32(normals + index[0] + 4);
                if (category < 2)
                {
                    normal_words[2] = r_u32(normals + index[1]);
                    normal_words[3] = r_u32(normals + index[1] + 4);
                }
                else
                    color = r_u32(records);
            }
            else
            {
                uv1 = r_u32(records + 4);
                uv2 = r_u32(records + 8);
                if (category == 4)
                    uv3 = r_s16(records + 12);
                w_u32(packet + 12, uv1);
                w_u32(packet + 24, uv2);
            }
            draft_gte_command(0x1400006);
            if (category == 4)
                w_u16(packet + 36, uv3);
            if (category == 5)
                normal_words[0] = r_u32(normals + index[0]);
            if ((sint32)draft_gte_read(24) <= 0)
                goto next_record;
            draft_gte_command(0x158002D);
            if (category == 5)
                normal_words[1] = r_u32(normals + index[0] + 4);
            depth_sum = (sint64)(sint32)draft_gte_read(7) + (sint32)depth_bias;
            if (depth_sum < INT32_MIN || depth_sum > INT32_MAX)
                abort();
            depth = depth_sum;
            if ((sint32)depth < 67 || (sint32)(depth & ~3) >= 10000)
                goto next_record;
            tag = ordering + (depth & ~3);
            if (category < 2 || category >= 4)
            {
                for (i = 0; i < 3; ++i)
                    w_u32(packet + (category < 2 ? 8 + 8 * i : 8 + 12 * i), draft_gte_read(12 + i));
                if (category == 4)
                {
                    for (i = 0; i < 4; ++i)
                        draft_gte_data(i, r_u32(normals + index[i / 2] + 4 * (i & 1)));
                }
                else
                {
                    draft_gte_data(0, normal_words[0]);
                    draft_gte_data(1, normal_words[1]);
                    if (category == 5)
                    {
                        draft_gte_data(2, r_u32(normals + index[1]));
                        draft_gte_data(3, r_u32(normals + index[1] + 4));
                    }
                    else
                    {
                        draft_gte_data(2, normal_words[2]);
                        draft_gte_data(3, normal_words[3]);
                    }
                }
                draft_gte_data(4, r_u32(normals + index[2]));
                draft_gte_data(5, r_u32(normals + index[2] + 4));
                draft_gte_command(0xF80416);
                if (category == 0 || category == 4)
                {
                    draft_5a7fc_link(packet, tag, category == 0 ? 6 : 9);
                    for (i = 0; i < 3; ++i)
                        w_u32(packet + (category == 0 ? 4 + 8 * i : 4 + 12 * i), draft_gte_read(20 + i));
                }
                else if (category == 1)
                {
                    index[3] = (uint32)r_s16(records + 10) * 8;
                    for (i = 0; i < 3; ++i)
                        w_u32(packet + 4 + 8 * i, draft_gte_read(20 + i));
                    draft_gte_data(0, r_u32(vertices + index[3]));
                    draft_gte_data(1, r_u32(vertices + index[3] + 4));
                    draft_gte_command(0x180001);
                    w_u32(packet + 32, draft_gte_read(14));
                    draft_gte_data(0, r_u32(normals + index[3]));
                    draft_gte_data(1, r_u32(normals + index[3] + 4));
                    draft_gte_command(0xE80413);
                    draft_5a7fc_link(packet, tag, 8);
                    w_u32(packet + 28, draft_gte_read(22));
                }
                else
                {
                    uv4 = r_u32(records + 12);
                    index[3] = (uint32)r_s16(records + 22) * 8;
                    w_u16(packet + 36, uv4);
                    w_u16(packet + 48, uv4 >> 16);
                    vertex1 = r_u32(vertices + index[3] + 4);
                    vertex0 = r_u32(vertices + index[3]);
                    for (i = 0; i < 3; ++i)
                        colors[i] = draft_gte_read(20 + i);
                    draft_gte_data(0, vertex0);
                    draft_gte_data(1, vertex1);
                    draft_gte_command(0x180001);
                    for (i = 0; i < 3; ++i)
                        w_u32(packet + 4 + 12 * i, colors[i]);
                    normal1 = r_u32(normals + index[3] + 4);
                    normal0 = r_u32(normals + index[3]);
                    fourth_xy = draft_gte_read(14);
                    draft_gte_data(0, normal0);
                    draft_gte_data(1, normal1);
                    draft_gte_command(0xE80413);
                    w_u32(packet + 44, fourth_xy);
                    draft_5a7fc_link(packet, tag, 12);
                    w_u32(packet + 40, draft_gte_read(22));
                }
            }
            else
            {
                for (i = 0; i < 3; ++i)
                    xy[i] = draft_gte_read(12 + i);
                draft_gte_data(0, normal_words[0]);
                draft_gte_data(1, normal_words[1]);
                draft_gte_data(6, color);
                draft_gte_command(0xE80413);
                for (i = 0; i < 3; ++i)
                    w_u32(packet + 8 + 8 * i, xy[i]);
                for (i = 1; i < 3; ++i)
                {
                    normal0 = r_u32(normals + index[i]);
                    normal1 = r_u32(normals + index[i] + 4);
                    color = r_u32(records + 4 * i);
                    fourth_color = draft_gte_read(22);
                    draft_gte_data(0, normal0);
                    draft_gte_data(1, normal1);
                    draft_gte_data(6, color);
                    draft_gte_command(0xE80413);
                    if (category == 3 && i == 2)
                        index[3] = (uint32)r_s16(records + 22) * 8;
                    w_u32(packet + 4 + 8 * (i - 1), fourth_color);
                }
                if (category == 2)
                {
                    draft_5a7fc_link(packet, tag, 6);
                    w_u32(packet + 20, draft_gte_read(22));
                }
                else
                {
                    vertex0 = r_u32(vertices + index[3]);
                    vertex1 = r_u32(vertices + index[3] + 4);
                    fourth_color = draft_gte_read(22);
                    draft_gte_data(0, vertex0);
                    draft_gte_data(1, vertex1);
                    draft_gte_command(0x180001);
                    w_u32(packet + 20, fourth_color);
                    normal1 = r_u32(normals + index[3] + 4);
                    normal0 = r_u32(normals + index[3]);
                    color = r_u32(records + 12);
                    fourth_xy = draft_gte_read(14);
                    draft_gte_data(0, normal0);
                    draft_gte_data(1, normal1);
                    draft_gte_data(6, color);
                    draft_gte_command(0xE80413);
                    w_u32(packet + 32, fourth_xy);
                    draft_5a7fc_link(packet, tag, 8);
                    w_u32(packet + 28, draft_gte_read(22));
                }
            }
            packet += category >= 4 ? 52 : triangle ? 28 : 36;
        next_record:
            records += record_size[category];
        } while (remaining-- > 0);
        if (category < 5)
        {
            kind = r_s16(records);
            remaining = r_s16(records + 2) - 1;
            records += 4;
        }
    }
    w_u32(0x80071680, packet);
}
