#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdlib.h>
/* Unverified draft; integration deferred */
/* TODO: Missing SDK boundaries remain declarations for later fail-fast integration */
extern uint32 sub_8005D138(uint32 angles, uint32 matrix);
extern uint32 sub_8005CDA8(uint32 input, uint32 output);
extern void sub_8005CAC8(uint32 far_color, uint32 distance);
extern uint32 sub_8004A9E8(void);

void sub_800122F4(uint32 input, uint32 output, uint32 count)
{
    FUNCTION_MARKER(0x800122F4u, "SLES_007.30");
    count = (uint16)count;
    while (count)
    {
        uint32 value = r_u16(input);
        input += 2;
        --count;
        w_u16(output, value);
        output += 2;
    }
}

uint32 sub_80011DDC(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80011DDC, "SLES_007.30");
    uint8 occupied[10][24] = {{0}};
    uint32 i, row, column, x = 0, y = 0, packed, count, next_count;
    PSX_RECT rectangle;
    a1 = (uint16)a1;
    a2 = (uint16)a2;
    a3 = (uint16)a3;
    for (i = 0; (uint16)i < r_u16(0x800716B4); ++i)
    {
        sint32 position_x, position_y;
        uint32 mode, length;
        if (r_u16(0x800AF1F4 + 2 * (uint16)i) == a1 && r_u8(0x800BF4EC + (uint16)i) == a2 && r_u8(0x800BF7F0 + (uint16)i) == a3)
            return (uint16)i;
        sub_80011DC0(r_u16(0x800C0224 + 2 * (uint16)i), draft_local_address(&position_x, sizeof(position_x)), draft_local_address(&position_y, sizeof(position_y)));
        position_y -= 502;
        position_x /= 16;
        mode = r_u8(0x800BF4EC + (uint16)i);
        length = mode ? 16 : 1;
        /* Registered CLUTs come from the two bounded palette allocators */
        if ((uint32)position_y >= 10 || position_x < 0 || (uint32)position_x + length > 24)
            abort();
        for (column = 0; column < length; ++column)
            occupied[position_y][(uint32)position_x + column] = 1;
    }
    if (r_u16(0x800716B4) == 240)
        return 0;
    for (row = 0; row < 10; ++row)
    {
        if (a2 == 1)
        {
            uint32 empty = 0;
            for (column = 0; column < 16; ++column)
                if (!occupied[row][column])
                    ++empty;
            if (empty == 16 && !y)
            {
                y = row + 502;
                x = 0;
            }
        }
        else
        {
            for (column = 0; column < 24; ++column)
                if (!occupied[row][column] && !y)
                {
                    y = row + 502;
                    x = 16 * column;
                }
        }
    }
    if (!y)
        return 0;
    packed = GetClut(x, y);
    count = r_u16(0x800716B4);
    w_u8(0x800BF4EC + count, a2);
    next_count = r_u16(0x800716B4);
    w_u16(0x800AF1F4 + 2 * count, a1);
    w_u16(0x800C0224 + 2 * next_count, packed);
    w_u8(0x800BF7F0 + next_count, a3);
    rectangle.x = x;
    rectangle.y = y;
    rectangle.w = a2 ? 256 : 16;
    rectangle.h = 1;
    if (a2)
        sub_80011D78(a1, draft_local_address(&rectangle, sizeof(rectangle)));
    else
        sub_80011D3C(a1, draft_local_address(&rectangle, sizeof(rectangle)));
    count = r_u16(0x800716B4);
    w_u16(0x800716B4, count + 1);
    return count;
}

uint32 sub_80052B94(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80052B94, "SLES_007.30");
    static const uint16 offsets[] = {168, 336, 504, 672, 840, 1008, 1176, 1680, 1848, 2016, 2184};
    static const uint16 cleared_halfwords[] = {16, 20, 24, 28, 36, 40};
    uint32 result = r_u8(a1 + 240), model, capsule, target, i, type, handle, value, words[4];
    w_u32(a1 + 52, 0);
    w_u32(a1 + 56, 0);
    w_u32(a1 + 64, 0);
    w_u32(a1 + 60, 0);
    if (!result)
        return result;
    type = r_u8(a1 + 212);
    model = sub_8001F150(r_u16(0x80069A50 + 2 * type));
    type = r_u8(a1 + 212);
    w_u32(a1 + 52, model);
    if (type == 1)
        w_u32(r_u32(model) + 332, 0 - 32);
    capsule = sub_800471B4();
    w_u32(a1 + 56, capsule);
    w_u16(capsule + 26, 0);
    w_u32(r_u32(a1 + 56) + 16, 2000);
    w_u32(r_u32(a1 + 56) + 20, r_u16(0x80069A58 + 2 * r_u8(a1 + 212)));
    capsule = sub_800474F4();
    type = r_u8(a1 + 240);
    w_u32(a1 + 64, capsule);
    w_u16(capsule + 142, 0);
    w_u16(capsule + 138, type - 1);
    capsule = sub_800474F4();
    value = r_u32(a1 + 64);
    w_u32(a1 + 60, capsule);
    w_u32(capsule + 124, value);
    w_u16(capsule + 140, r_u8(a1 + 240) - 1);
    for (i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i)
        sub_80047534(capsule, r_u32(r_u32(a1 + 52)) + offsets[i], i < 2 ? 1 : 0);
    result = sub_8005129C((uint16)a2, 64, a1);
    handle = r_u32(a1 + 52);
    w_u16(a1 + 18, result);
    for (i = 0; i < sizeof(cleared_halfwords) / sizeof(cleared_halfwords[0]); ++i)
        w_u16(a1 + cleared_halfwords[i], 0);
    w_u16(a1 + 266, 0xFFFF);
    w_u16(a1 + 268, 0);
    w_u16(a1 + 264, 4);
    target = r_u32(handle);
    for (i = 0; i < 4; ++i)
        words[i] = r_u32(a1 + 4 * i);
    for (i = 0; i < 4; ++i)
        w_u32(target + 8 + 4 * i, words[i]);
    w_u16(a1 + 204, 0xFFFF);
    w_u8(a1 + 230, 1);
    w_u32(a1 + 32, 0);
    w_u32(a1 + 44, 0);
    w_u8(a1 + 245, 0);
    w_u16(a1 + 228, 0);
    w_u16(a1 + 232, 0);
    w_u32(a1 + 68, 0);
    w_u16(a1 + 72, 160);
    w_u16(a1 + 74, 0);
    w_u16(a1 + 242, 0);
    w_u8(a1 + 244, 0);
    w_u16(a1 + 278, 0);
    w_u16(a1 + 258, 0);
    w_u16(a1 + 236, 0);
    w_u32(a1 + 200, 0);
    w_u16(a1 + 234, 0);
    w_u16(a1 + 276, 0);
    w_u8(a1 + 281, 0);
    w_u16(a1 + 274, 0);
    value = r_u16(a1 + 246);
    w_u8(a1 + 218, 0);
    sub_800528E8(a1, value | 0x8000, 24);
    type = r_u8(a1 + 212);
    w_u8(a1 + 241, 64);
    handle = r_u32(a1 + 52);
    w_u16(a1 + 284, 0xFFFF);
    w_u16(a1 + 76, r_u16(0x80069A50 + 2 * type));
    value = r_u32(handle + 4);
    w_u16(a1 + 98, 0xFFFF);
    w_u32(a1 + 80, value);
    sub_800513CC(a1, (uint16)a3);
    return sub_800234BC(r_u8(a1 + 240) - 1);
}

uint32 sub_8004B554(void)
{
    FUNCTION_MARKER(0x8004B554, "SLES_007.30");
    uint32 i;
    uint8 loaded[3] = {0};

    sub_80014F0C(17, 0, 1000);
    for (i = 0; i < 28; ++i)
        sub_80019BD4(i + 18, i, 400, 400, 400, 2);
    sub_80019BD4(46, 28, 400, 400, 400, 0);
    sub_80019BD4(47, 29, 400, 400, 400, 0);
    sub_80019BD4(48, 30, 400, 400, 400, 0);
    for (i = 0; i < 4; ++i)
        sub_80019BD4(49 + i, 31 + i, 400, 400, 400, 1);
    sub_80019BD4(53, 35, 400, 400, 400, 2);
    sub_80019648(35, 100, 100, 100);
    sub_80019BD4(54, 36, 300, 300, 300, 2);
    sub_80019648(36, 100, 100, 100);
    sub_80019BD4(55, 37, 300, 300, 300, 0);
    sub_80019BD4(56, 38, 600, 600, 600, 2);
    sub_80019BD4(57, 39, 300, 300, 300, 1);
    sub_80019648(39, 800, 200, 800);
    sub_80019BD4(58, 40, 600, 600, 600, 1);
    sub_80019648(40, 200, 200, 200);
    sub_8004B4F0();
    for (i = 0; i < 2; ++i)
    {
        uint32 object = 0x800AFEC0 + 288 * i, type;
        if (!r_u8(object + 240))
            continue;
        type = r_u8(object + 212);
        /* Menu and stage selection produce exactly three playable character types */
        if (type >= 3)
            abort();
        if (loaded[type])
            continue;
        if (type == 1)
            sub_8004AD78();
        else if (type == 2)
            sub_8004B164();
        else
            sub_8004A9E8();
        type = r_u8(object + 212);
        /* Resource loaders preserve the player's character type */
        if (type >= 3)
            abort();
        loaded[type] = 1;
    }
    return 2;
}

uint32 sub_80048BA8(uint32 a1)
{
    FUNCTION_MARKER(0x80048BA8, "SLES_007.30");
    sint32 weight, reference = -1, base, factors[3];
    uint32 i, axis, result;
    if (r_u16(a1 + 18))
    {
        uint32 value = (uint16)(r_u16(a1 + 16) + r_u16(a1 + 18));
        w_u16(a1 + 16, value);
        if (value & 0x8000)
        {
            uint32 step = r_u16(a1 + 18);
            w_u16(a1 + 16, 0);
            w_u16(a1 + 18, 0 - step);
        }
        if (r_s16(a1 + 16) >= 2040)
        {
            uint32 step = r_u16(a1 + 18);
            w_u16(a1 + 16, 2040);
            w_u16(a1 + 18, 0 - step);
        }
        weight = r_s16(a1 + 16) >> 3;
    }
    else
    {
        if (!(r_u16(0x800719D0) & 3))
            w_u16(a1 + 16, (uint8)sub_80011B8C());
        weight = r_s16(a1 + 16);
    }
    if (r_u8(0x800AFFB0))
        reference = r_s16(0x800AFFCC);
    if (r_u8(0x800B00D0) && reference < r_s16(0x800B00EC))
        reference = r_s16(0x800B00EC);
    result = 0xFFFF;
    if ((sint32)r_u16(a1 + 2) < reference)
        w_u16(a1, 0xFFFF);
    else
    {
        result = reference < (sint32)r_u16(a1);
        if (!result)
        {
            base = r_s16(a1 + 4);
            /* All three deltas use the first source component */
            for (axis = 0; axis < 3; ++axis)
                factors[axis] = r_s16(a1 + 4 + 2 * axis) + (sint32)((uint32)(r_s16(a1 + 10 + 2 * axis) - base) * (uint32)weight) / 256;
            for (i = 0; i < 3; ++i)
            {
                for (axis = 0; axis < 3; ++axis)
                {
                    sint32 initial = r_s16(0x800C5CFC + 8 * i + 2 * axis);
                    uint32 destination = 0x800BF8E0 + 8 * i + 2 * axis;
                    w_u16(destination, initial / 4 + (sint32)((uint32)factors[axis] * (uint32)initial) / 128);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    uint32 destination = 0x800BF8E0 + 8 * i + 2 * axis;
                    if (r_s16(destination) >= 256)
                        w_u16(destination, 255);
                }
            }
            result = 0;
        }
    }
    return result;
}

void sub_80049180(void)
{
    FUNCTION_MARKER(0x80049180, "SLES_007.30");
    static const uint32 values[7] = {0x80071564, 0x800716DC, 0x8007161C, 0x80071578, 0x800716F0, 0x8007162C, 0x800715EC};
    static const uint32 targets[7] = {0x800719A0, 0x800715D0, 0x80071A4C, 0x800719AC, 0x800715DC, 0x80071A54, 0x80071A2C};
    uint32 i, color[3];
    for (i = 0; i < 7; ++i)
    {
        sint32 value = r_s16(values[i]), target = r_s16(targets[i]);
        if (i == 6)
        {
            if (target < value)
            {
                w_u16(values[i], value - 1);
                w_u16(0x800717D0, 1);
            }
            value = r_s16(values[i]);
            if (value < target)
            {
                w_u16(values[i], value + 1);
                w_u16(0x800717D0, 1);
            }
            continue;
        }
        if (value < target)
        {
            w_u16(values[i], value + 1);
            if (i >= 3)
                w_u16(0x800717D0, 1);
        }
        value = r_s16(values[i]);
        if (target < value)
        {
            w_u16(values[i], value - 1);
            if (i >= 3)
                w_u16(0x800717D0, 1);
        }
        if (i == 2)
        {
            color[0] = r_u16(values[0]);
            color[1] = r_u16(values[1]);
            color[2] = r_u16(values[2]);
            draft_gte_control(21, 16 * color[0]);
            draft_gte_control(22, 16 * color[1]);
            draft_gte_control(23, 16 * color[2]);
        }
    }
    sub_8005CAC8(r_u16(0x80071964), 512);
}

uint32 sub_8001F44C(uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a9, uint32 a10)
{
    FUNCTION_MARKER(0x8001F44C, "SLES_007.30");
    uint16 count;
    uint32 size, data, positions, source, index;
    sub_8004E0A0((uint16)a1);
    sub_8004DD18(draft_local_address(&count, sizeof(count)), 2u);
    size = (uint16)(8u * count) | 2u;
    data = sub_80011A98(size);
    positions = sub_80011A98(8u * count);
    w_u16(data, count);
    source = r_u32(0x800B0120u + 56u * (uint16)a3);
    w_u32(0x80071570u + 4u * (uint16)a2, data);
    w_u32(0x80071694u + 4u * (uint16)a2, positions);
    if (size >= 3u)
        sub_8004DD18(data + 2u, size - 2u);
    sub_8004E20C();
    w_u16(0x1F800020u, 0u);
    w_u16(0x1F800022u, 0u);
    w_u16(0x1F800024u, 2048u);
    sub_8005D138(0x1F800020u, 0x1F800000u);
    sub_8005CF68(0x1F800000u);
    for (index = 0; index < count; ++index)
    {
        uint32 entry = data + 2u + 8u * index, original = source + 8u * (uint32)r_s16(entry), x, y, z;
        uint32 packed_xy = r_u32(original), packed_z = r_u32(original + 4u);
        w_u32(positions + 8u * index, packed_xy);
        w_u32(positions + 8u * index + 4u, packed_z);
        w_u16(0x1F800020u, r_u16(entry + 2u));
        w_u16(0x1F800022u, r_u16(entry + 4u));
        w_u16(0x1F800024u, r_u16(entry + 6u));
        sub_8005CDA8(0x1F800020u, 0x1F800028u);
        x = a4 * r_u32(0x1F800028u);
        y = a9 * r_u32(0x1F80002Cu);
        z = a10 * r_u32(0x1F800030u);
        w_u32(0x1F800028u, x);
        w_u32(0x1F80002Cu, y);
        w_u32(0x1F800030u, z);
        x = (uint32)((sint32)x / 128);
        y = (uint32)((sint32)y / 128);
        z = (uint32)((sint32)z / 128);
        w_u32(0x1F800028u, x);
        w_u32(0x1F80002Cu, y);
        w_u32(0x1F800030u, z);
        w_u16(entry + 2u, 0u - x);
        w_u16(entry + 4u, y);
        w_u16(entry + 6u, z);
    }
    return 0u;
}

uint32 sub_8004E73C(void)
{
    FUNCTION_MARKER(0x8004E73C, "SLES_007.30");
    uint32 list = r_u32(0x80071A3C), i;
    sint32 old_x, old_y, shade, height = r_s16(0x80071798);
    uint32 count;
    if (height == 64 && !r_u16(0x800717C0))
        return 0;
    ReadGeomOffset(&old_x, &old_y);
    height = r_s16(0x80071798);
    sub_8005D108(320, height + 220);
    w_u32(0x1F800028, 0);
    w_u32(0x1F80002C, 0);
    w_u32(0x1F800030, 2720);
    draft_gte_control(5, 0);
    draft_gte_control(6, 0);
    draft_gte_control(7, 2720);
    w_u16(0x1F800020, (r_u16(0x800BBFD4) & 0xFFF) - 640);
    if (r_s16(0x1F800020) < -639)
        w_u16(0x1F800020, (uint32)-640);
    w_u16(0x1F800020, 0);
    count = r_u16(0x800717C0);
    if (count)
    {
        i = 0;
        do
        {
            uint32 entry = list + 16 * i, dx = r_u32(entry) - r_u32(0x800BC0A4), dz = r_u32(entry + 8) - r_u32(0x800BC0AC), angle, j;
            uint32 distance = sub_8001F8A8(dx, dz);
            angle = sub_80046B84(dx, dz, distance);
            w_u16(0x1F800022, 0);
            w_u16(0x1F800024, (angle - 4096 + r_u16(0x800BBFD6)) & 0xFFF);
            sub_8005D138(0x1F800020, 0x1F800000);
            for (j = 0; j < 5; ++j)
                draft_gte_control(j, r_u32(0x1F800000 + 4 * j));
            sub_8004E570(r_u16(entry + 4));
            ++i;
            count = r_u16(0x800717C0);
        } while ((uint16)i < count);
        height = r_s16(0x80071798);
        if (height)
            w_u16(0x80071798, height - 8);
    }
    else
    {
        height = r_s16(0x80071798);
        if (height < 64)
            w_u16(0x80071798, height + 8);
    }
    sub_8005D108(old_x, old_y);
    height = r_s16(0x80071798);
    shade = (sint16)(128 - 2 * height);
    sub_80018214(306, height + 204, 1, 163, shade, shade, shade, 1);
    height = r_s16(0x80071798);
    shade = (sint16)(128 - 2 * height);
    return sub_800180D4(320, height + 220, 3, 162, shade, shade, shade);
}

uint32 sub_80044A5C(uint32 a1)
{
    FUNCTION_MARKER(0x80044A5C, "SLES_007.30");
    uint32 i;
    a1 = (uint16)a1;
    for (i = 0; i < 24u; ++i)
    {
        uint32 entry = 0u - 2146766808u + 12u * i, kind = r_u16(entry), voice;
        if (kind < 1u || kind > 4u)
            continue;
        voice = 1u << (r_u16(entry + 2u) & 31u);
        if (kind == 1u)
        {
            uint32 index = r_u16(entry + 4u);
            w_u32(0x800C9E04u, 65683u);
            w_u32(0x800C9E00u, voice);
            w_u16(0x800C9E14u, r_u16(entry + 6u));
            w_u32(0x800C9E1Cu, r_u32(0u - 2146767144u + 4u * index));
            w_u32(0x800C9E20u, r_u32(0x800BED30u + 4u * index));
            sub_800449B8(r_u16(entry + 8u), r_u16(entry + 10u));
            sub_80062368(0x800C9E00u);
        }
        else if (kind == 2u)
        {
            w_u32(0x800C9E04u, 3u);
            w_u32(0x800C9E00u, voice);
            sub_800449B8(r_u16(entry + 8u), r_u16(entry + 10u));
            sub_800628B8(0x800C9E00u);
        }
        else if (kind == 3u)
        {
            w_u32(0x800C9E04u, 16u);
            w_u32(0x800C9E00u, voice);
            w_u16(0x800C9E14u, r_u16(entry + 6u));
            sub_800628B8(0x800C9E00u);
        }
        else
            sub_800621A8(0u, voice);
        if (a1)
        {
            uint32 delay;
            for (delay = 0; delay < a1; ++delay)
                sub_80044A40();
        }
        w_u16(entry, 0u);
    }
    return 0u;
}

uint32 sub_80012330(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80012330u, "SLES_007.30");
    uint32 output = sub_80011A98(7680u), i;
    PSX_RECT rectangle;
    for (i = 0; (uint16)i < r_u16(0x800716B4u); ++i)
    {
        uint32 image = r_u16(0x800AF1F4u + 2u * (uint16)i), x, y, base, source, destination, count;
        sub_80011DC0(r_u16(0x800C0224u + 2u * (uint16)i), draft_local_address(&x, sizeof(x)), draft_local_address(&y, sizeof(y)));
        y -= 502u;
        base = r_u32(0x800715ACu);
        if (r_u8(0x800BF4ECu + (uint16)i))
        {
            source = base + (image << 9) + 32u * r_u16(base) + 4u;
            count = 256u;
        }
        else
        {
            source = base + 32u * image + 4u;
            count = 16u;
        }
        destination = output + 2u * (384u * y + x);
        if (r_u8(0x800BF7F0u + (uint16)i))
            sub_800122F4(source, destination, count);
        else
        {
            sub_800121A4(source, destination, a1, (uint32)(sint32)(sint16)a2, (uint32)(sint32)(sint16)a3, (uint32)(sint32)(sint16)a4, count);
        }
    }
    rectangle.x = 0;
    rectangle.y = 502;
    rectangle.w = 384;
    rectangle.h = 10;
    sub_8005E290(draft_local_address(&rectangle, sizeof(rectangle)), output);
    DrawSync(0);
    return sub_80011AF8(output);
}

uint32 sub_800206D8(void)
{
    FUNCTION_MARKER(0x800206D8, "SLES_007.30");
    uint32 column, row, yaw = r_u16(0x800BBFD6u), roll, pitch;
    w_u16(0x1F800020u, 0u);
    roll = r_u16(0x800BBFD8u);
    pitch = r_u16(0x800BBFD4u);
    w_u16(0x1F800022u, 0u);
    yaw &= 4095;
    roll &= 4095;
    pitch &= 4095;
    w_u16(0x800BBFD8u, roll);
    w_u16(0x800BBFD6u, yaw);
    w_u16(0x800BBFD4u, pitch);
    w_u16(0x800BBFD6u, yaw);
    w_u16(0x800BBFD8u, roll);
    w_u16(0x1F800024u, roll);
    sub_8005D138(0x1F800020u, 0x800BBFDCu);
    w_u16(0x1F800024u, 0u);
    w_u16(0x1F800020u, r_u16(0x800BBFD4u));
    w_u16(0x1F800022u, r_u16(0x800BBFD6u));
    sub_8005D138(0x1F800020u, 0x1F800000u);
    for (row = 0; row < 5u; ++row)
        draft_gte_control(row, r_u32(0x800BBFDCu + 4u * row));
    for (column = 0; column < 3u; ++column)
    {
        for (row = 0; row < 3u; ++row)
            draft_gte_data(9u + row, r_u16(0x1F800000u + 6u * row + 2u * column));
        draft_gte_command(0x49E012u);
        for (row = 0; row < 3u; ++row)
            w_u16(0x800BBFDCu + 6u * row + 2u * column, draft_gte_read(9u + row));
    }
    w_u16(0x1F800020u, 0u);
    w_u16(0x1F800024u, 0u);
    w_u16(0x800BBFD6u, r_u16(0x800BBFD6u) & 0xFFFu);
    w_u16(0x1F800022u, r_u16(0x800BBFD6u));
    return sub_8005D138(0x1F800020u, 0x800AFE80u);
}

uint32 sub_80014378(void)
{
    FUNCTION_MARKER(0x80014378u, "SLES_007.30");
    uint32 old_position = 0u, offset = 0u, index, count, table;
    uint16 type, length;
    sub_8004E0A0(795u);
    sub_8004DD18(0x800719C0u, 2u);
    count = r_u16(0x800719C0u);
    table = sub_80011A98(4u * count);
    w_u32(0x80071650u, table);
    sub_8004DD18(table, 4u * r_u16(0x800719C0u));
    sub_8004E20C();
    table = sub_80011A98(4u * r_u16(0x800719C0u));
    w_u32(0x80071970u, table);
    sub_8004E0A0(795u);
    for (index = 0; (uint16)index < r_u16(0x800719C0u); ++index)
    {
        uint32 entry = 4u * (uint16)index, position = entry + r_u32(r_u32(0x80071650u) + entry) + 6u;
        sub_8004DE84(position - old_position);
        sub_8004DD18(draft_local_address(&type, sizeof(type)), 2u);
        old_position = position + 2u;
        w_u32(r_u32(0x80071650u) + entry, offset);
        if (type < 2u)
        {
            uint32 allocation;
            sub_8004DD18(draft_local_address(&length, sizeof(length)), 2u);
            allocation = sub_80011A98(2u * length + 4u);
            w_u16(allocation, type);
            w_u16(allocation + 2u, length);
            sub_8004DD18(allocation + 4u, 2u * length);
            old_position += 2u + 2u * length;
            w_u32(r_u32(0x80071970u) + entry, allocation);
            offset += type ? 0x10000u : 0x8000u;
        }
        else if (type < 4u)
        {
            uint32 allocation = sub_80011A98(2u);
            w_u16(allocation, type);
            w_u32(r_u32(0x80071970u) + entry, allocation);
            if (type == 2u)
                offset += 0x20000u;
        }
        sub_8004E20C();
    }
    return 0u;
}

uint32 sub_80057F3C(uint32 before, uint32 after, uint32 divisor, uint32 fraction, uint32 vector, uint32 state)
{
    FUNCTION_MARKER(0x80057F3C, "SLES_007.30");
    uint32 result, old_x, old_z, new_x, new_z, increment, coordinate, current_x, current_z, mode;
    sint32 difference, product, quotient, after_value, before_value, denominator = (sint32)divisor;

    after_value = r_s16(after + 2);
    before_value = r_s16(before + 2);
    difference = after_value - before_value;
    product = (sint32)(fraction * (uint32)difference);
    if (!denominator || (denominator == -1 && product == INT32_MIN))
        abort();
    quotient = product / denominator;
    w_u32(0x1F80002C, quotient);
    coordinate = r_u16(before + 2);
    increment = r_u16(0x1F80002C);
    w_u16(vector + 2, 0 - (coordinate + increment));

    after_value = r_s16(after);
    before_value = r_s16(before);
    difference = after_value - before_value;
    product = (sint32)(fraction * (uint32)difference);
    if (!denominator || (denominator == -1 && product == INT32_MIN))
        abort();
    w_u32(0x1F800028, product / denominator);
    after_value = r_s16(after + 4);
    before_value = r_s16(before + 4);
    difference = after_value - before_value;
    product = (sint32)(fraction * (uint32)difference);
    if (!denominator || (denominator == -1 && product == INT32_MIN))
        abort();
    w_u32(0x1F800030, product / denominator);

    increment = r_u16(0x1F800028);
    coordinate = r_u16(before);
    old_x = r_u16(state + 8);
    new_x = increment + coordinate;
    w_u16(state + 8, new_x);
    w_u16(state + 12, new_x);
    increment = r_u16(0x1F800030);
    coordinate = r_u16(before + 4);
    old_z = r_u16(state + 10);
    new_z = increment + coordinate;
    current_x = r_u16(state + 12);
    w_u16(state + 10, new_z);
    w_u16(state + 14, new_z);
    current_z = r_u16(state + 14);
    w_u16(state + 12, current_x - old_x);
    mode = r_u8(state + 21);
    result = current_z - old_z;
    w_u16(state + 14, result);
    if (mode)
    {
        w_u16(vector, 0);
        w_u16(vector + 4, 0);
    }
    else
    {
        increment = r_u16(0x1F800028);
        coordinate = r_u16(before);
        w_u16(vector, increment + coordinate);
        increment = r_u16(0x1F800030);
        coordinate = r_u16(before + 4);
        result = increment + coordinate;
        w_u16(vector + 4, result);
        w_u16(state + 12, 0);
        w_u16(state + 14, 0);
    }
    return result;
}
