#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdint.h>
#include <stdlib.h>

/* Unverified draft; integration deferred */
/* TODO: Missing SDK and external adapters require fail-fast during integration */

extern void sub_800449A0(uint32 channel);
extern uint32 sub_8005D658(uint32 rotation, uint32 matrix);

uint32 sub_80034890(uint32 node)
{
    FUNCTION_MARKER(0x80034890, "SLES_007.30");
    uint32 result = (uint32)(sint32)(sint16)r_u16(0x80071808), coordinate = 8000, low, high, sample;
    sint32 center, lower, upper, sum, step;
    if (!result)
        return result;
    if ((sint16)r_u16(node + 16) >= 10)
        return 0;
    if (r_u8(0x800AFFB0))
    {
        coordinate = r_u16(0x800AFFCC);
        if (r_u8(0x800B00D0))
        {
            sum = (sint16)coordinate + (sint16)r_u16(0x800B00EC);
            coordinate = ((uint32)sum + ((uint32)sum >> 31)) >> 1;
        }
    }
    else if (r_u8(0x800B00D0))
        coordinate = r_u16(0x800B00EC);
    center = (sint16)coordinate;
    if (center == 8000)
        return 8000;
    lower = (sint16)r_u16(node + 12);
    if (center < lower)
        return 1;
    upper = (sint16)r_u16(node + 14);
    if (upper < center)
        return 1;
    low = coordinate - 8;
    if ((sint16)low < lower)
        low = (uint32)lower;
    high = coordinate + 8;
    if (upper < (sint16)high)
        high = (uint32)upper;
    step = (sint32)(sub_80011B8C() & 127) * (sint16)(high - low) / 128;
    sample = low + (uint32)step;
    if ((sint16)high < (sint16)sample)
        sample = high;
    return sub_80023500((uint32)(sint32)(sint16)sample, node + 16);
}

uint32 sub_8004F06C(uint32 amount, uint32 x)
{
    FUNCTION_MARKER(0x8004F06C, "SLES_007.30");
    uint32 height = (uint16)amount, packet, table, tag, top;
    sub_80017FB0((sint16)x, 232 - height, 1, 159);
    if (height)
    {
        packet = r_u32(0x80071680);
        w_u32(0x80071680, packet + 40);
        w_u8(packet + 3, 5);
        w_u8(packet + 7, 40);
        if (height < 16)
        {
            w_u8(packet + 4, 0);
            w_u8(packet + 5, 255);
        }
        else
        {
            w_u8(packet + 4, 255);
            w_u8(packet + 5, 0);
        }
        w_u8(packet + 6, 0);
        if (height == 64)
        {
            uint32 green = (r_u16(0x800719D0) & 7) < 4 ? 255 : 128;
            w_u8(packet + 4, 255);
            w_u8(packet + 5, green);
            w_u8(packet + 6, 0);
        }
        top = 233 - amount;
        w_u16(packet + 8, x - 1);
        w_u16(packet + 16, x - 1);
        table = r_u32(0x8007184C);
        w_u16(packet + 10, top);
        w_u16(packet + 14, top);
        w_u16(packet + 12, x + 2);
        w_u16(packet + 20, x + 2);
        tag = r_u32(packet);
        w_u16(packet + 18, 233);
        w_u16(packet + 22, 233);
        w_u32(packet, (tag & 0xFF000000) | (r_u32(table + 4) & 0xFFFFFF));
        w_u32(table + 4, (r_u32(table + 4) & 0xFF000000) | (packet & 0xFFFFFF));
    }
    return sub_80017FB0((sint16)x, 234, 1, 156);
}

uint32 sub_8004BD40(void)
{
    FUNCTION_MARKER(0x8004BD40, "SLES_007.30");
    uint32 result, first_alive, second_alive;
    if (r_u16(0x80071888) == 1)
    {
        if (r_s16(0x8007194C) != 0)
            return 16;
        w_u16(0x800717A4, 16);
        result = r_u16(0x80071A38) | 1;
        w_u16(0x800716FC, 2);
        w_u16(0x80071A38, result);
        return result;
    }
    if (r_u16(0x800715BC) != 0)
    {
        sub_80017FB0(192, 140, 1, 257);
        sub_80017FB0(169, 86, 1, 255);
        sub_80017FB0(119, 98, 1, 256);
        w_u16(0x800715BC, r_u16(0x800715BC) + 1);
        result = 16;
        if (r_u16(0x800715BC) == 90)
        {
            w_u16(0x800717A4, 16);
            w_u16(0x800716FC, 2);
            result = 2;
        }
        return result;
    }
    first_alive = r_u8(0x800AFFB0) != 0 && r_u8(0x800AFFA7) == 0;
    second_alive = r_u8(0x800B00D0) != 0 && r_u8(0x800B00C7) == 0;
    result = 1;
    if (!(first_alive | second_alive))
    {
        w_u16(0x800715BC, 1);
        result = r_u16(0x80071A38) | 1;
        w_u16(0x80071888, 2);
        w_u16(0x80071A38, result);
    }
    return result;
}

uint32 sub_8004EEFC(uint32 x, uint32 y, uint32 text, uint32 red, uint32 green, uint32 blue, uint32 depth)
{
    FUNCTION_MARKER(0x8004EEFC, "SLES_007.30");
    uint32 character = r_u8(text++), texture, result = 0;
    /* Empty-text results are unused; formatter 50578 preserves its own result before calling */
    while (character)
    {
        texture = 0xFFFF;
        if (character - 65 < 26)
            texture = character + 4;
        if (character == 35)
            texture = 95;
        if (character == 46)
            texture = 96;
        if (character == 58)
            texture = 97;
        if (character == 44)
            texture = 96;
        if (character == 33)
            texture = 112;
        if (character == 63)
            texture = 113;
        if (character == 45)
            texture = 111;
        if (character - 48 < 10)
            texture = character + 51;
        result = (green & 0xFFFF) << 16;
        if ((uint16)texture != 0xFFFF)
            result = sub_80018214((sint16)x, (sint16)y, 1, texture, (sint16)red, (sint16)green, (sint16)blue, (uint16)depth);
        x += 16;
        character = r_u8(text++);
    }
    return result;
}

uint32 sub_800577EC(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x800577EC, "SLES_007.30");
    uint32 remaining, literal_offset, literals, bit_cursor, bits, bits_left = 16, index;
    uint8 palette[4], value;

    w_u16(destination, r_u16(source));
    destination += 2;
    w_u16(destination, r_u16(source + 2));
    remaining = r_u16(source + 8);
    literal_offset = r_u16(source + 4);
    destination += 2;
    palette[0] = r_u8(source + 10);
    literals = source + 14 + literal_offset;
    palette[1] = r_u8(source + 11);
    bit_cursor = source + 16;
    palette[2] = r_u8(source + 12);
    palette[3] = r_u8(source + 13);
    bits = r_u16(source + 14);
    if (!remaining)
        return 0;

    do
    {
        if (bits & 1)
        {
            value = r_u8(literals);
            ++literals;
        }
        else
        {
            for (index = 0; index < 3; ++index)
            {
                --bits_left;
                bits >>= 1;
                if (!bits_left)
                {
                    bits_left = 16;
                    bits = r_u16(bit_cursor);
                    bit_cursor += 2;
                }
                if (!(bits & 1))
                    break;
            }
            value = palette[index];
        }
        w_u8(destination, value);
        ++destination;
        --bits_left;
        bits >>= 1;
        if (!bits_left)
        {
            bits_left = 16;
            bits = r_u16(bit_cursor);
            bit_cursor += 2;
        }
        --remaining;
    } while (remaining);
    return 0;
}

void sub_80020574(void)
{
    FUNCTION_MARKER(0x80020574, "SLES_007.30");
    uint32 target = r_u32(0x800BC02C), rotation, yaw;
    if (!target)
        return;
    w_u32(0x1F80002C, r_u32(0x800BC038));
    w_u32(0x1F800028, 0);
    w_u32(0x1F800030, 0u - r_u32(0x800BC034));
    if (r_u16(0x800BC062))
    {
        w_u16(0x1F800020, r_u16(target + 24));
        w_u16(0x1F800022, (r_u16(target + 26) + r_u16(0x800BC03C)) & 4095);
        w_u16(0x1F800024, r_u16(target + 28));
    }
    else
    {
        w_u16(0x1F800020, 0);
        yaw = r_u16(target + 26);
        w_u16(0x1F800024, 0);
        w_u16(0x1F800022, (yaw + r_u16(0x800BC03C)) & 4095);
    }
    rotation = r_u16(target + 86);
    if (rotation == 0)
        sub_8005D138(0x1F800020, 0x1F800000);
    else if (rotation == 1)
        sub_8005D3C8(0x1F800020, 0x1F800000);
    else if (rotation == 2)
        sub_8005D658(0x1F800020, 0x1F800000);
    sub_8005CC48(0x1F800000, 0x1F800028, 0x800BC040);
}

uint32 sub_80046A28(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80046A28, "SLES_007.30");

    struct
    {
        uint32 x, z;
        uint16 angle, index;
    } position;

    uint32 descriptor = a1, changed = 0, carrier;
    if ((uint32)(r_u8(a1 + 8) - 1) < 2)
    {
        position.x = r_u32(a3);
        position.z = r_u32(a3 + 8);
        position.index = (uint16)a2;
        carrier = draft_local_address(&position, sizeof(position));
        sub_800468F0(carrier);
        w_u32(a3, position.x);
        w_u32(a3 + 8, position.z);
        changed = 1;
        descriptor = r_u32(0x80071704) + 14 * position.index;
    }
    if (r_s16(0x80071774) >= (sint32)r_u8(descriptor + 9))
    {
        position.x = r_u32(a3);
        position.z = r_u32(a3 + 8);
        position.index = (uint16)a2;
        sub_80046658(draft_local_address(&position, sizeof(position)));
        w_u32(a3, position.x);
        w_u32(a3 + 8, position.z);
        changed = 1;
    }
    if ((sint32)r_u8(descriptor + 9) >= r_s16(0x800717A0))
    {
        position.x = r_u32(a3);
        position.z = r_u32(a3 + 8);
        position.index = (uint16)a2;
        sub_800467A0(draft_local_address(&position, sizeof(position)));
        w_u32(a3, position.x);
        w_u32(a3 + 8, position.z);
    }
    return changed;
}

uint32 sub_80058484(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80058484, "SLES_007.30");
    uint32 animation, target, count, before, after, stride, result, index, model, vertices;
    sint32 frame, low, high, divisor, fraction;
    sub_80058100(a1);
    vertices = r_u16(a2 + 8);
    model = r_u32(a2);
    animation = r_u32(a1 + 4);
    frame = r_s16(a1 + 16);
    count = (uint16)(vertices - 1);
    target = model + 168;
    stride = 3 * (count + 1) + 1;
    before = sub_80057B0C(animation, frame, stride);
    after = sub_80057B74(animation, frame, stride);
    high = r_s16(after);
    if (frame >= high)
        before = after;
    low = r_s16(before);
    divisor = high - low;
    if (divisor == 0)
        divisor = 1;
    fraction = frame - low;
    result = sub_80057F3C(before + 2, after + 2, divisor, fraction, target, a1);
    before += 8;
    after += 8;
    for (index = 0; index < count; ++index)
    {
        sub_80057BC0(before, after, divisor, fraction, target);
        before += 6;
        after += 6;
        target += 168;
        result = index + 1 < count;
    }
    return result;
}

uint32 sub_80035D90(uint32 node)
{
    FUNCTION_MARKER(0x80035D90, "SLES_007.30");
    uint32 shade = 128, texture = r_u16(node + 34) ? 238 : 234;
    uint32 phase, lifetime;
    sint32 region = -1, other;

    texture += (r_u16(node + 36) >> 3) & 3;
    phase = r_u16(node + 36);
    lifetime = r_u16(node + 28);
    w_u16(node + 36, phase + 3);
    if (lifetime)
    {
        uint32 remaining = r_u16(node + 28) - 1;
        w_u16(node + 28, remaining);
        lifetime = r_u16(node + 28);
        if (lifetime < 128)
            shade = remaining;
        if (!lifetime)
            return sub_80032FD0(node);
    }
    else
    {
        if (r_u8(0x800AFFB0))
            region = r_s16(0x800AFFCC);
        if (r_u8(0x800B00D0))
        {
            other = r_s16(0x800B00EC);
            if (region < other)
                region = other;
        }
        if (r_s16(node + 32) < region)
            return sub_80032FD0(node);
        if (region < r_s16(node + 30))
            return 1;
    }
    return sub_80016358(node + 12, (uint16)texture, r_u16(node + 38), r_u16(node + 40), 1, (uint16)shade + (r_u16(node + 36) & 31));
}

uint32 sub_80012FBC(void)
{
    FUNCTION_MARKER(0x80012FBCu, "SLES_007.30");

    /* GP resolves to 0x80071474 */
    sint32 result;
    uint16 v2;
    sint32 v3;
    uint32 v4;
    sint32 v5;
    sint8 v6;
    sint32 v7;
    uint32 v8;
    sint16 v9[4];
    uint32 v10;
    uint32 v11;

    result = r_u8((uint32)((0x80071474u + 216)));
    v2 = 0;
    if (r_u8((uint32)((0x80071474u + 216))))
    {
        do
        {
            v3 = v2;
            sub_80012780(r_u8((uint32)((v2 - 2146708964))), &v10, &v11);
            v9[2] = 64;
            v9[3] = 256;
            v4 = (uint32)(4 * v2 - 2146708940);
            v9[0] = v10;
            v9[1] = v11;
            sub_8005E290(draft_local_address(v9, sizeof(v9)), r_u32((uint32)(v4)));
            sub_8005DFE4(0);
            ++v2;
            sub_80011AF8(r_u32((uint32)(v4)));
            w_u8((uint32)((r_u16((uint32)((0x80071474u + 396))) - 2146695948)), r_u8((uint32)((v3 - 2146708964))));
            v5 = r_u16((uint32)((0x80071474u + 396)));
            v6 = r_u8((uint32)((v3 - 2146708988)));
            v3 *= 2;
            w_u8((uint32)((v5 - 2146696692)), v6);
            v7 = r_u16((uint32)((0x80071474u + 396)));
            w_u16((uint32)((2 * v5 - 2146765180)), r_u16((uint32)((v3 - 2146656820))));
            w_u16((uint32)((0x80071474u + 396)), v7 + 1);
            w_u16((uint32)((2 * v7 - 2146767244)), r_u16((uint32)((v3 - 2146700096))));
            v8 = r_u8((uint32)((0x80071474u + 216)));
            result = v2 < v8;
        } while (v2 < v8);
    }
    w_u8((uint32)((0x80071474u + 216)), 0);
    return result;
}

uint32 sub_800468F0(uint32 position)
{
    FUNCTION_MARKER(0x800468F0, "SLES_007.30");
    uint32 region, angle, i, delta[4], result, x, z;
    do
    {
        region = r_u16(position + 10);
        w_u16(0x1F800020, 0);
        angle = r_u16(r_u32(0x80071704) + 14 * region + 12);
        w_u16(position + 8, angle);
        w_u16(0x1F800022, angle);
        w_u16(0x1F800024, 0);
        sub_8005D138(0x1F800020, 0x1F800000);
        for (i = 0; i < 5; ++i)
            draft_gte_control(i, r_u32(0x1F800000 + 4 * i));
        w_u16(0x1F800020, 0);
        w_u16(0x1F800022, 0);
        w_u16(0x1F800024, 32);
        sub_8005CDA8(0x1F800020, draft_local_address(delta, sizeof(delta)));
        x = r_u32(position) + delta[0];
        z = r_u32(position + 4);
        w_u32(position, x);
        z += delta[2];
        x = r_u32(position);
        w_u32(position + 4, z);
        sub_80046324(x, z, position + 10);
        region = r_u16(position + 10);
        result = (uint32)(r_u8(r_u32(0x80071704) + 14 * region + 8) - 1) < 2;
    } while (result);
    return result;
}

uint32 sub_8001B570(void)
{
    FUNCTION_MARKER(0x8001B570, "SLES_007.30");
    uint32 column, source;
    sint32 red, green, blue;
    for (column = 0; column < 3; ++column)
    {
        source = 0x800BF8E0 + 8 * column;
        red = (sint16)(r_u16(source) + r_u16(0x80071858));
        green = r_u16(source + 2);
        blue = r_u16(source + 4);
        green = (sint16)(green + r_u16(0x8007185A));
        blue = (sint16)(blue + r_u16(0x8007185C));
        if (red < 0)
            red = 0;
        if (green < 0)
            green = 0;
        if (blue < 0)
            blue = 0;
        if (red >= 256)
            red = 255;
        if (green >= 256)
            green = 255;
        if (blue >= 256)
            blue = 255;
        w_u16(0x800B7164 + 2 * column, 4 * red);
        w_u16(0x800B716A + 2 * column, 4 * green);
        w_u16(0x800B7170 + 2 * column, 4 * blue);
    }
    sub_8005CF98(0x800B7164);
    /* SetColorMatrix preserves the false loop-condition value in MIPS v0 */
    return 0;
}

uint32 sub_80017FB0(uint32 x, uint32 y, uint32 depth, uint32 texture)
{
    FUNCTION_MARKER(0x80017FB0u, "SLES_007.30");
    uint32 packet, descriptor, ordering;
    uint32 result;
    packet = r_u32(0x80071680);
    w_u32(0x80071680, packet + 40);
    w_u8(packet + 15, 4);
    w_u8(packet + 19, 101);
    descriptor = 0x800C0564 + 16 * texture;
    w_u16(packet + 20, x - r_u16(descriptor + 12));
    w_u16(packet + 22, y - r_u16(descriptor + 14));
    w_u8(packet + 24, r_u8(descriptor + 4));
    w_u8(packet + 25, r_u8(descriptor + 6));
    w_u16(packet + 28, r_u16(descriptor + 8) - 1);
    w_u16(packet + 30, r_u16(descriptor + 10) - 1);
    w_u16(packet + 26, r_u16(descriptor + 2));
    sub_8005EEB8(packet, 1, 1, r_u16(descriptor), 0);
    sub_80060DB8(packet, packet + 12);
    ordering = 4 * depth + r_u32(0x8007184C);
    w_u32(packet, (r_u32(packet) & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
    result = (r_u32(ordering) & 0xFF000000) | (packet & 0xFFFFFF);
    w_u32(ordering, result);
    return result;
}

void sub_8004DF80(uint32 amount)
{
    uint32 valid, cursor, available, remaining, position, whole, remainder, sector, length, buffer;
    sint32 sectors;
    FUNCTION_MARKER(0x8004DF80, "SLES_007.30");
    if (amount)
    {
        valid = r_u32(0x8007159C);
        cursor = r_u32(0x80071814);
        available = valid - cursor;
        if ((sint32)available < (sint32)amount)
        {
            remaining = amount - available;
            position = r_u32(0x800717E8);
            w_u32(0x80071814, available + cursor);
            position += available;
            w_u32(0x800717E8, position);
            sectors = (sint32)remaining / 2048;
            whole = (uint32)sectors << 11;
            remainder = remaining - whole;
            sector = r_u32(0x800718FC);
            w_u32(0x800717E8, whole + position);
            w_u32(0x800718FC, (uint32)sectors + sector);
            if (remainder)
            {
                length = r_u32(0x8007157C);
                w_u32(0x8007157C, 100000);
                buffer = sub_80011A98(remainder);
                sub_8004DD18(buffer, remainder);
                sub_80011AF8(buffer);
                w_u32(0x8007157C, length);
            }
        }
        else
        {
            position = r_u32(0x800717E8);
            w_u32(0x80071814, amount + cursor);
            w_u32(0x800717E8, amount + position);
        }
    }
}

uint32 sub_80052EE8(uint32 a1)
{
    FUNCTION_MARKER(0x80052EE8, "SLES_007.30");
    uint32 offset[3], result, angle;
    w_u16(0x1F800020, 0);
    angle = r_u16(a1 + 18);
    w_u16(0x1F800024, 0);
    w_u16(0x1F800022, angle);
    sub_8005D138(0x1F800020, 0x1F800000);
    w_u16(0x1F800020, 0);
    w_u16(0x1F800022, 0);
    w_u16(0x1F800024, r_u16(a1 + 276));
    sub_8005CDD8(0x1F800000, 0x1F800020, draft_local_address(offset, sizeof(offset)));
    offset[0] += r_u32(a1);
    offset[2] += r_u32(a1 + 8);
    sub_80021288(offset[0], offset[2], r_u32(a1 + 48), r_u32(a1 + 4), 1);
    sub_80021288(offset[0], offset[2], r_u32(a1 + 48), r_u32(a1 + 4), 1);
    result = sub_80021288(offset[0], offset[2], r_u32(a1 + 48), r_u32(a1 + 4), 1);
    return result;
}

uint32 sub_80057A14(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80057A14, "SLES_007.30");
    uint32 model, trail, metadata, animation, destination, frame_count, vertices;

    model = r_u16(a1);
    trail = r_u16(a1 + 22);
    metadata = 0x800BFD08 + 40 * model;
    animation = r_u32(r_u32(metadata + 4) + 4 * (uint16)a2);
    if (trail != 0xFFFF)
    {
        sub_80031308(trail);
        w_u16(a1 + 22, 0xFFFF);
    }
    destination = r_u32(a1 + 4);
    w_u16(a1 + 2, a2);
    w_u16(a1 + 16, 0);
    frame_count = r_u16(animation);
    w_u16(a1 + 22, 0xFFFF);
    w_u8(a1 + 20, 0);
    w_u16(a1 + 26, 0);
    w_u16(a1 + 24, 0);
    w_u8(a1 + 21, 0);
    w_u16(a1 + 28, 4096);
    w_u16(a1 + 34, 0);
    w_u16(a1 + 40, 0);
    w_u16(a1 + 42, 0);
    w_u16(a1 + 8, 0);
    w_u16(a1 + 10, 0);
    w_u16(a1 + 56, 0);
    w_u16(a1 + 58, 0);
    w_u16(a1 + 18, frame_count);
    sub_800577EC(animation, destination);
    destination = r_u32(a1 + 4);
    vertices = r_u16(metadata + 8);
    return sub_80057954(destination, vertices);
}

void sub_80013FE8(uint32 track_argument, uint32 volume_argument, uint32 repeats)
{
    FUNCTION_MARKER(0x80013FE8u, "SLES_007.30");
    sint32 track = (sint16)track_argument;
    uint8 mode[8] = {1};
    uint8 mix[8] = {230, 0, 230, 0};
    if (track > 0 && track <= r_s16(0x80071610u))
    {
        sub_80063C94(14, draft_local_address(mode, sizeof(mode)), 0);
        /* The original ignores its volume argument and fixes the CD mix at 230 */
        sub_80063DE0(mix);
        w_u16(0x80071770u, track_argument);
        w_u16(0x800715FCu, 230);
        w_u32(0x800715C4u, 0);
        sub_80063C94(CdlPlay, 0, 0);
        w_u8(0x80071540u, 1);
        w_u16(0x800717E0u, repeats);
    }
}

uint32 sub_80032DFC(void)
{
    FUNCTION_MARKER(0x80032DFCu, "SLES_007.30");
    uint32 i, base;
    w_u32(0x80071718u, sub_80011A98(26560u));
    for (i = 0; i < 80u; ++i)
        sub_8002F0D4(r_u32(0x80071718u) + 332u * i, 332u);
    base = r_u32(0x80071718u);
    w_u32(0x80071868u, 0);
    w_u32(0x80071670u, base);
    for (i = 0; i < 79u; ++i)
        w_u32(base + 332u * i + 4u, base + 332u * i + 332u);
    base = r_u32(0x80071718u);
    w_u16(0x800718F0u, 0);
    w_u32(base + 26232u, 0);
    return base;
}
