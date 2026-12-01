#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include "game_save.h"
#include <stdlib.h>
extern CdlLOC *CdIntToPos(sint32 sector, CdlLOC *position);
extern uint32 sub_8005CBB8(uint32 value);
/* Unverified draft; integration deferred */
/* TODO: Missing SDK and ABI declarations need fail-fast adapters during integration */
extern void sub_800449A0(uint32 handle);
extern uint32 sub_80047864(uint32 first, uint32 second);
extern uint32 sub_80050250(void);
extern uint32 sub_80061B58(uint32 size);
extern uint32 sub_800623F8(uint32 address);
extern uint32 sub_80062488(uint32 mode);
extern uint32 sub_8005EEB8(uint32 packet, uint32 draw, uint32 dither, uint32 page, uint32 window);
extern uint32 sub_80060DB8(uint32 packet, uint32 primitive);

uint32 sub_80036AC8(uint32 a1)
{
    FUNCTION_MARKER(0x80036AC8, "SLES_007.30");
    uint32 owner = r_u16(0x800BC0CCu), local = a1 + 12u, result = 0xFFFFu;
    sint32 strength = 8, lower, current, upper;
    uint32 state;
    if (owner == 0xFFFFu)
        return result;
    lower = (sint16)r_u16(a1 + 12u);
    current = (sint32)r_u8(r_u32(0x80071704u) + 14u * owner + 9u);
    if (current < lower)
    {
        sint32 delta = lower - current;
        if (delta >= 9)
            delta = 8;
        strength = 8 - delta;
    }
    upper = (sint32)r_u8(local + 2u);
    if (upper < current)
    {
        sint32 delta = current - upper;
        if (delta >= 9)
            delta = 8;
        strength = 8 - delta;
    }
    result = 1u;
    state = r_u16(local + 4u);
    if (state == 0u && strength)
    {
        w_u16(local + 6u, sub_8004496C());
        w_u16(local + 16u, 0u);
        w_u16(local + 4u, 1u);
    }
    else if (state == 1u)
    {
        if (!strength)
        {
            sub_800449A0(r_u16(local + 6u));
            w_u16(local + 4u, 0u);
        }
        else
        {
            uint32 limit = r_u16(local + 14u), count = (uint16)(r_u16(local + 16u) + 1u);
            w_u16(local + 16u, count);
            result = count < limit;
            if (!result)
            {
                uint32 volume, random;
                w_u16(local + 16u, 0u);
                result = (sub_80011B8C() & 127u) < 65u;
                if (!result)
                {
                    volume = (uint16)((sint32)((uint32)strength * r_u16(local + 12u)) >> 3);
                    random = sub_80011B8C();
                    result = sub_8004486C(1u, r_u16(local + 6u), r_u16(local + 8u), (uint16)(r_u16(local + 10u) + (random & 63u)), volume, 512u);
                }
            }
        }
    }
    return result;
}

void sub_80019498(uint32 resource, uint32 bounds, uint32 x_scale, uint32 y_scale, uint32 z_scale)
{
    FUNCTION_MARKER(0x80019498, "SLES_007.30");
    sint32 minimum[3] = {100000, 100000, 100000}, maximum[3] = {-100000, -100000, -100000};
    uint32 vertices = r_u32(resource), count = r_u32(resource + 8), i, axis;
    uint32 scales[3] = {x_scale, y_scale, z_scale};
    static const uint8 corners[8][3] = {{0, 0, 0}, {0, 0, 1}, {1, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, 1, 1}, {1, 1, 1}, {1, 1, 0}};
    for (i = 0; i < count; ++i)
    {
        for (axis = 0; axis < 3u; ++axis)
        {
            sint32 coordinate = (sint32)((uint32)r_s16(vertices + 8 * i + 2 * axis) * scales[axis]) / 100;
            if (coordinate < minimum[axis])
                minimum[axis] = coordinate;
            if (maximum[axis] < coordinate)
                maximum[axis] = coordinate;
        }
    }
    for (i = 0; i < 8u; ++i)
        for (axis = 0; axis < 3u; ++axis)
            w_u32(bounds + 16 * i + 4 * axis, corners[i][axis] ? maximum[axis] : minimum[axis]);
}

uint32 sub_8004E9E4(uint32 x, uint32 y, uint32 amount, uint32 maximum, uint32 shade)
{
    FUNCTION_MARKER(0x8004E9E4, "SLES_007.30");
    uint32 fill, packet, table, right_x, left_x, i, tag;
    sint32 color;
    static const uint8 zero_offsets[] = {4, 5, 12, 13, 14, 20, 21, 28, 29, 30};
    amount = (uint16)amount;
    maximum = (uint16)maximum;
    if (!maximum)
        abort();
    fill = 72 * amount / maximum;
    if ((uint16)fill == 0 && amount)
        fill = 1;
    if ((uint16)fill >= 73)
        fill = 72;
    if ((uint16)fill != 72)
    {
        packet = r_u32(0x80071680);
        w_u32(0x80071680, packet + 40);
        w_u8(packet + 3, 8);
        w_u8(packet + 7, 0x38);
        w_u8(packet + 6, 128);
        w_u8(packet + 22, 128);
        for (i = 0; i < sizeof(zero_offsets); ++i)
            w_u8(packet + zero_offsets[i], 0);
        left_x = x + fill + 4;
        right_x = left_x - (fill + 0xFFB8);
        w_u16(packet + 10, y + 3);
        w_u16(packet + 18, y + 3);
        table = r_u32(0x8007184C);
        w_u16(packet + 8, left_x);
        w_u16(packet + 24, left_x);
        w_u16(packet + 26, y + 8);
        w_u16(packet + 34, y + 8);
        tag = r_u32(packet);
        w_u16(packet + 16, right_x);
        w_u16(packet + 32, right_x);
        w_u32(packet, (tag & 0xFF000000) | (r_u32(table + 4) & 0xFFFFFF));
        w_u32(table + 4, (r_u32(table + 4) & 0xFF000000) | (packet & 0xFFFFFF));
    }
    color = (sint16)shade;
    return sub_800180D4((sint16)x, (sint16)y, 1, 155, color, color, color);
}

uint32 sub_80044DC8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80044DC8, "SLES_007.30");
    uint32 dx = a1 - r_u32(0x800BBFC4u), dz = a2 - r_u32(0x800BBFCCu);
    uint32 ax = (sint32)dx < 0 ? 0u - dx : dx, az = (sint32)dz < 0 ? 0u - dz : dz;
    sint32 distance = (sint32)r_u32(0x800718A0u), angle, sector;
    uint32 result;
    if (distance == 0 || distance >= 8192)
        result = 512u;
    else
    {
        uint32 magnitude = (sint32)ax < (sint32)az ? ax : az;
        sint32 scaled = (sint32)(magnitude << 10), ratio;
        if (distance == -1 && scaled == (sint32)0x80000000u)
            return draft_unknown_return("sub_80044DC8 division BREAK 6");
        ratio = scaled / distance;
        if (ratio >= 1024)
            ratio = 1023;
        angle = (sint32)r_u16(((sint32)ax < (sint32)az ? 0x800BC9C0u : 0x800BC1B4u) + 2u * (uint32)ratio);
        if ((sint32)dx >= 0)
        {
            if ((sint32)dz >= 0)
                angle = 2048 - angle;
        }
        else
        {
            if ((sint32)dz >= 0)
                angle += 2048;
            else
                angle = 4095 - angle;
        }
        sector = (sint32)((((uint32)angle - r_u16(0x800BBFD6u)) << 20) >> 21);
        if (sector < 512)
            result = (uint32)sector + 512u;
        else if (sector < 1024)
            result = 1535u - (uint32)sector;
        else if (sector < 1536)
            result = 1536u - (uint32)sector;
        else
            result = (uint32)sector - 1536u;
    }
    w_u32(0x80071A20u, result);
    return result;
}

uint32 sub_8001F9D0(uint32 a1)
{
    FUNCTION_MARKER(0x8001F9D0, "SLES_007.30");
    uint32 x = r_u32(a1 + 64u), z = r_u32(a1 + 72u), ax = (sint32)x < 0 ? 0u - x : x, az = (sint32)z < 0 ? 0u - z : z;
    sint32 length, ratio;
    uint32 result, angle, numerator;
    while ((sint32)ax >= 2049 || (sint32)az >= 2049)
    {
        ax = (uint32)((sint32)ax >> 1);
        az = (uint32)((sint32)az >> 1);
    }
    length = (sint32)sub_8005CBB8(ax * ax + az * az);
    result = (sint32)ax < (sint32)az;
    if (!length)
        return result;
    numerator = (result ? ax : az) << 10;
    if (length == -1 && numerator == 0x80000000u)
        abort();
    ratio = (sint32)numerator / length;
    if (ratio >= 1024)
        ratio = 1023;
    angle = r_u16((result ? 0x800BC9C0u : 0x800BC1B4u) + 2u * (uint32)ratio);
    if ((sint32)x <= 0)
    {
        result = 2048u;
        if ((sint32)z <= 0)
            angle = result - angle;
    }
    else
    {
        result = 4095u;
        if ((sint32)z <= 0)
            angle += 2048u;
        else
            angle = result - angle;
    }
    w_u16(0x800BBFD6u, angle);
    return result;
}

uint32 sub_80011BB8(void)
{
    FUNCTION_MARKER(0x80011BB8u, "SLES_007.30");
    uint32 i, result, second, type0, type1;
    for (i = 0; i < 8u; ++i)
    {
        uint32 first = r_u8(0x80071634u + i), last = r_u8(0x8007163Cu + i);
        w_u8(0x80071834u + i, first);
        w_u8(0x8007183Cu + i, last);
    }
    w_u16(0x80071792u, 0u);
    w_u16(0x80071790u, 0u);
    for (i = 0; i < 2u; ++i)
    {
        w_u16(0x800BD1C8u + 8u * i, 0u);
        w_u16(0x800BD1CAu + 8u * i, 0u);
        w_u16(0x800BD1CCu + 8u * i, 0u);
        w_u16(0x800BD1CEu + 8u * i, 0u);
    }
    result = r_u8(0x80071834u);
    w_u16(0x80071A26u, 0u);
    w_u16(0x80071A24u, 0u);
    if (!result && r_u8(0x80071835u) == 65u)
    {
        uint32 high = r_u8(0x80071836u);
        w_u16(0x80071A24u, 65u);
        w_u16(0x80071790u, ~(r_u8(0x80071837u) | (high << 8)));
    }
    if (!r_u8(0x8007183Cu) && r_u8(0x8007183Du) == 65u)
    {
        uint32 high = r_u8(0x8007183Eu);
        w_u16(0x80071A26u, 65u);
        w_u16(0x80071792u, ~(r_u8(0x8007183Fu) | (high << 8)));
    }
    result = r_u16(0x80071790u);
    second = r_u16(0x80071792u);
    type0 = r_u16(0x80071A24u);
    type1 = r_u16(0x80071A26u);
    w_u16(0x80071660u, result);
    w_u16(0x800718D8u, result);
    w_u16(0x80071662u, second);
    w_u16(0x800718DAu, second);
    w_u16(0x8007160Cu, type0);
    w_u16(0x8007160Eu, type1);
    legend_save_input();
    return result;
}

uint32 sub_80044528(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80044528, "SLES_007.30");
    uint32 result = sub_8004E214((uint16)a1), data, offset = 0u, remaining = a3 - 1u;
    if ((sint32)result < 0)
        return result;
    data = sub_8004E308();
    if ((uint16)a3)
    {
        do
        {
            uint32 size = r_u32(data + offset + 12u), source = data + offset + 48u, allocation, table = 0x800BED30u + 4u * (uint16)a2;
            offset += 48u + size;
            allocation = sub_80061B58(size);
            if (r_u32(table) != 0xFFFFFFFFu)
            {
                uint32 i;
                for (i = 0; i < (size >> 4); ++i)
                    w_u8(source + 16u * i + 1u, r_u8(source + 16u * i + 1u) | 2u);
                w_u32(table, r_u32(table) + allocation);
            }
            if (allocation)
            {
                w_u32(0u - 2146767144u + 4u * (uint16)a2, allocation);
                sub_800623F8(allocation);
                sub_80062398(source, size);
                while (!sub_80062488(0u))
                {
                }
            }
            ++a2;
        } while ((uint16)remaining-- != 0u);
    }
    return sub_8004E2C0();
}

uint32 sub_8004DD18(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004DD18u, "SLES_007.30");
    uint32 buffer = r_u32(0x8007166Cu), requested = a2, file_remaining = r_u32(0x8007157Cu), result;
    result = (sint32)file_remaining < (sint32)requested;
    if (result)
        requested = file_remaining;
    while (requested)
    {
        uint32 valid = r_u32(0x8007159Cu), cursor = r_u32(0x80071814u), chunk;
        if (cursor == valid)
        {
            uint32 capacity = r_u32(0x80071824u);
            CdlLOC position;
            w_u32(0x80071814u, 0u);
            do
            {
                CdIntToPos((sint32)r_u32(0x800718FCu), &position);
            } while (!sub_8004DA84((uint8 *)&position, buffer, (uint32)((sint32)capacity / 2048)));
            w_u32(0x8007159Cu, capacity);
            w_u32(0x800718FCu, r_u32(0x800718FCu) + (uint32)((sint32)capacity / 2048));
            valid = capacity;
        }
        chunk = requested;
        cursor = r_u32(0x80071814u);
        if ((sint32)(valid - cursor) < (sint32)requested)
            chunk = valid - cursor;
        sub_8004DA38(buffer + cursor, a1, chunk);
        requested -= chunk;
        a1 += chunk;
        w_u32(0x80071814u, r_u32(0x80071814u) + chunk);
        w_u32(0x8007157Cu, r_u32(0x8007157Cu) - chunk);
        result = chunk + r_u32(0x800717E8u);
        w_u32(0x800717E8u, result);
    }
    return result;
}

uint32 sub_80050414(void)
{
    FUNCTION_MARKER(0x80050414, "SLES_007.30");
    uint32 i = 0, result;
    while ((uint16)i < r_u16(0x800717AC))
    {
        uint32 text = r_u32(0x80068A8C + 4 * r_u8(0x800715D4 + (uint16)i));
        sint32 width = (sint16)sub_8004ED48(text);
        uint32 coordinate = 0x800AFEA0 + 2 * (uint16)i, color = r_u8(0x80071A14 + (uint16)i);

        sub_8004EEFC(192 - (width >> 1), r_s16(coordinate), text, color, color, color, 2);
        color = r_u8(0x80071A14 + (uint16)i);
        if (color)
        {
            w_u8(0x80071A14 + (uint16)i, color - 1);
            if (r_u16(0x800719D0) & 1)
                w_u16(coordinate, r_u16(coordinate) - 1);
        }
        ++i;
    }
    result = r_u8(0x80071A14);
    if (!result)
    {
        result = r_u16(0x800717AC);
        if (result)
            return sub_80050250();
    }
    return result;
}

uint32 sub_80020F8C(uint32 current, uint32 target, uint32 speed_address)
{
    FUNCTION_MARKER(0x80020F8C, "SLES_007.30");
    uint32 maximum = r_u32(0x800BC07Cu), difference = target - current;
    uint32 acceleration = (uint32)((sint32)maximum / 24), step, speed, result, magnitude;
    sint32 divisor;
    if (!acceleration)
        acceleration = 1;
    divisor = r_s32(0x800BC080u);
    if (!divisor || (divisor == -1 && difference == 0x80000000u))
        abort();
    step = (uint32)((sint32)difference / divisor);
    if ((sint32)step < (sint32)(0u - maximum))
        step = 0u - maximum;
    if ((sint32)step > (sint32)maximum)
        step = maximum;
    if (!step)
        step = difference;
    if ((sint32)step < 0)
    {
        magnitude = 0u - step;
        speed = r_u32(speed_address);
        if ((sint32)speed >= (sint32)magnitude)
            w_u32(speed_address, magnitude);
        else
        {
            speed += acceleration;
            w_u32(speed_address, speed);
            if ((sint32)maximum < (sint32)speed)
                w_u32(speed_address, maximum);
            if ((sint32)magnitude < r_s32(speed_address))
                w_u32(speed_address, magnitude);
            step = 0u - r_u32(speed_address);
        }
    }
    /* The negative branch can produce a nonnegative wrapped step */
    if ((sint32)step >= 0)
    {
        speed = r_u32(speed_address);
        if ((sint32)speed >= (sint32)step)
            w_u32(speed_address, step);
        else
        {
            speed += acceleration;
            w_u32(speed_address, speed);
            if ((sint32)maximum < (sint32)speed)
                w_u32(speed_address, maximum);
            if ((sint32)step < r_s32(speed_address))
                w_u32(speed_address, step);
            step = r_u32(speed_address);
        }
    }
    result = current + step;
    return result;
}

uint32 sub_800121A4(uint32 input, uint32 output, uint32 saturation, uint32 redmin, uint32 greenmin, uint32 bluemin, uint32 count)
{
    FUNCTION_MARKER(0x800121A4u, "SLES_007.30");
    uint32 remaining = count - 1u, result = bluemin << 16;
    if ((uint16)count)
    {
        do
        {
            uint32 pixel = r_u16(input), flag = pixel & 0x8000u;
            sint32 red = pixel & 31u, green = (pixel >> 5) & 31u, blue = (pixel >> 10) & 31u;
            input += 2u;
            if (flag)
            {
                sint32 average = (red + green + blue) / 3;
                blue = (sint32)((uint32)(blue - average) * saturation) / 128 + average;
                green = (sint32)((uint32)(green - average) * saturation) / 128 + average;
                red = (sint32)((uint32)(red - average) * saturation) / 128 + average;
                if (blue < (sint16)bluemin)
                    blue = (sint16)bluemin;
                if (red < (sint16)redmin)
                    red = (sint16)redmin;
                if (green < (sint16)greenmin)
                    green = (sint16)greenmin;
                if (blue >= 32)
                    blue = 31;
                if (green >= 32)
                    green = 31;
                if (red >= 32)
                    red = 31;
            }
            w_u16(output, flag | ((uint32)blue << 10) | ((uint32)green << 5) | (uint32)red);
            output += 2u;
            result = (uint16)remaining;
        } while ((uint16)remaining-- != 0u);
    }
    return result;
}

uint32 sub_80047B68(void)
{
    FUNCTION_MARKER(0x80047B68, "SLES_007.30");
    uint32 i = 0;
    while ((uint16)i < r_u16(0x80071688))
    {
        uint32 first = r_u32(0x800BF2C0 + 4 * (uint16)i), j = 0;
        sub_80047224(first);
        while ((uint16)j < r_u16(0x80071668))
        {
            uint32 second = r_u32(0x800BEFD0 + 4 * (uint16)j);
            if (r_u32(second + 124) != first && r_u32(first + 124) != second && (r_u16(second + 140) == 0xFFFF || r_u16(first + 142)))
            {
                if (!r_u32(second + 16))
                    sub_80047224(second);
                sub_80047864(first, second);
            }
            ++j;
        }
        ++i;
    }
    return 0;
}

uint32 sub_800180D4(uint32 x, uint32 y, uint32 depth, uint32 texture, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x800180D4, "SLES_007.30");
    uint32 packet = r_u32(0x80071680u), descriptor = 0x800C0564u + 16u * texture, table, result;
    w_u32(0x80071680u, packet + 40u);
    w_u8(packet + 15u, 4u);
    w_u8(packet + 19u, 100u);
    w_u8(packet + 16u, red);
    w_u8(packet + 17u, green);
    w_u8(packet + 18u, blue);
    w_u16(packet + 20u, x - r_u16(descriptor + 12u));
    w_u16(packet + 22u, y - r_u16(descriptor + 14u));
    w_u8(packet + 24u, r_u8(descriptor + 4u));
    w_u8(packet + 25u, r_u8(descriptor + 6u));
    w_u16(packet + 28u, r_u16(descriptor + 8u) - 1u);
    w_u16(packet + 30u, r_u16(descriptor + 10u) - 1u);
    w_u16(packet + 26u, r_u16(descriptor + 2u));
    sub_8005EEB8(packet, 1u, 1u, r_u16(descriptor), 0u);
    sub_80060DB8(packet, packet + 12u);
    table = r_u32(0x8007184Cu) + 4u * depth;
    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(table) & 0xFFFFFFu));
    result = (r_u32(table) & 0xFF000000u) | (packet & 0xFFFFFFu);
    w_u32(table, result);
    return result;
}

uint32 sub_80057514(uint32 a1)
{
    FUNCTION_MARKER(0x80057514, "SLES_007.30");
    uint32 item = 0x800BFD08u + 40u * (uint16)a1, result = 40u * (uint16)a1;
    if (!r_u32(item))
    {
        uint32 count, size, data, table, i;
        uint16 kind;
        sub_8004DD18(draft_local_address(&count, sizeof(count)), 4u);
        sub_8004DD18(draft_local_address(&size, sizeof(size)), 4u);
        sub_8004DD18(draft_local_address(&kind, sizeof(kind)), 2u);
        data = sub_80011A98(size);
        table = sub_80011A98(4u * count);
        sub_8004DD18(data, size);
        w_u32(item + 4u, table);
        w_u16(item + 20u, kind);
        w_u32(item, count);
        for (i = 0; (uint16)i < count; ++i)
        {
            w_u32(r_u32(item + 4u) + 4u * (uint16)i, data);
            sint32 first = (sint16)r_u16(data + 4u), second = (sint16)r_u16(data + 6u);
            data += 2u * (uint32)(first / 2 + second / 2 + 7);
        }
        result = 0u;
    }
    return result;
}

uint32 sub_80030E5C(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80030E5C, "SLES_007.30");
    sint32 dx = (sint32)(r_u32(a2) - r_u32(a1)), dz = (sint32)(r_u32(a2 + 8u) - r_u32(a1 + 8u));
    uint32 distance = 0u, x, z;
    sint32 step = (sint32)a3;
    if (a4)
        distance = sub_8001F8A8((uint32)dx, (uint32)dz);
    if (dx)
    {
        if (dz)
            step = (sint32)((uint32)step - (uint32)(step >> 4));
        if (dx > 0 && step < dx)
            dx = step;
        if (dx < 0 && step < (sint32)(0u - (uint32)dx))
            dx = (sint32)(0u - (uint32)step);
    }
    if (dz > 0 && step < dz)
        dz = step;
    if (dz < 0 && step < (sint32)(0u - (uint32)dz))
        dz = (sint32)(0u - (uint32)step);
    x = r_u32(a1) + (uint32)dx;
    z = r_u32(a1 + 8u);
    w_u32(a1, x);
    w_u32(a1 + 8u, z + (uint32)dz);
    return a4 ? (sint32)a4 < (sint32)distance : 1u;
}

uint32 sub_80012CB0(uint32 a1)
{
    FUNCTION_MARKER(0x80012CB0u, "SLES_007.30");
    uint32 buffer = sub_80011A98(0x8000u), allocation = r_u8(0x800C04F4u + (uint16)a1), index = r_u8(0x8007154Cu);
    uint32 x, y;
    PSX_RECT rectangle;
    a1 = (uint16)a1;
    w_u8(0x800BD21Cu + index, r_u8(0x800C04F4u + a1));
    w_u32(0x800BD234u + 4u * index, buffer);
    index = r_u8(0x8007154Cu);
    w_u8(0x800BD204u + index, r_u8(0x800C020Cu + a1));
    w_u16(0x800C9DCCu + 2u * index, r_u16(0x800AF684u + 2u * a1));
    w_u16(0x800BF4C0u + 2u * r_u8(0x8007154Cu), r_u16(0x800AEE74u + 2u * a1));
    sub_80012780(allocation, &x, &y);
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = 64;
    rectangle.h = 256;
    sub_8005E2F0(draft_local_address(&rectangle, sizeof(rectangle)), r_u32(0x800BD234u + 4u * r_u8(0x8007154Cu)));
    DrawSync(0);
    index = r_u8(0x8007154Cu) + 1u;
    w_u8(0x8007154Cu, index);
    return index;
}

extern uint32 sub_8005CA28(uint32 angle);
extern uint32 sub_8005C958(uint32 angle);

uint32 sub_8001F338(void)
{
    FUNCTION_MARKER(0x8001F338, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 3u; ++i)
    {
        uint32 angle0 = (uint32)(sint32)(sint16)r_u16(0x800C5D4Eu + 8u * i);
        uint32 cosine0 = sub_8005CA28(angle0), sine0 = sub_8005C958(angle0);
        uint32 angle1 = (uint32)(sint32)(sint16)r_u16(0x800C5D4Cu + 8u * i);
        uint32 cosine1 = sub_8005CA28(angle1), sine1 = sub_8005C958(angle1);
        w_u16(0x800B7184u + 6u * i, (uint32)((sint32)((0u - sine0) * cosine1) / 4096));
        w_u16(0x800B7186u + 6u * i, 0u - sine1);
        w_u16(0x800B7188u + 6u * i, (uint32)((sint32)(cosine0 * cosine1) / 4096));
    }
    return 0u;
}

uint32 sub_80046B84(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80046B84, "SLES_007.30");
    uint32 ax = (sint32)a1 < 0 ? 0 - a1 : a1, az = (sint32)a2 < 0 ? 0 - a2 : a2;
    sint32 ratio, numerator;
    uint32 angle;
    if (!a3)
        return 0;
    numerator = (sint32)(((sint32)ax < (sint32)az ? ax : az) << 10);
    if (a3 == 0xFFFFFFFF && numerator == (sint32)0x80000000)
        abort(); /* Original BREAK 6 */
    ratio = numerator / (sint32)a3;
    if (ratio >= 1024)
        ratio = 1023;
    angle = r_u16(((sint32)ax < (sint32)az ? 0x800BC9C0 : 0x800BC1B4) + 2 * (uint32)ratio);
    if ((sint32)a1 < 0)
    {
        if ((sint32)a2 <= 0)
            angle += 2048;
        else
            angle = 4095 - angle;
    }
    else if ((sint32)a2 <= 0)
        angle = 2048 - angle;
    return (sint16)angle;
}
