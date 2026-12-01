#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

static uint32 gameplay_project_vertex(void)
{
    draft_gte_data(0, r_u32(0x1F800020u));
    draft_gte_data(1, r_u32(0x1F800024u));
    draft_gte_command(0x180001u);
    return draft_gte_read(14);
}

uint32 sub_80016F80(uint32 position, uint32 texture, uint32 mode, uint32 rotation)
{
    FUNCTION_MARKER(0x80016F80u, "SLES_007.30");
    uint32 depth, item, packet, ordering, i, shift = mode & 31u;
    sint32 sum;
    w_u32(0x1F800030u, r_u32(position + 8) - r_u32(0x800BBFCCu));
    w_u32(0x1F800028u, r_u32(position) - r_u32(0x800BBFC4u));
    w_u32(0x1F80002Cu, r_u32(position + 4) - r_u32(0x800BBFC8u));
    sub_8005CC48(0x800BBFDCu, 0x1F800028u, 0x1F800028u);
    if (r_u32(0x1F800030u) > 39999u || r_u32(0x1F800028u) + 20000u > 40000u || r_u32(0x1F80002Cu) + 20000u > 40000u)
        return 0;
    if ((sint32)r_u32(0x1F800030u) < 32)
        w_u32(0x1F800030u, 32);
    depth = (uint32)((sint32)r_u32(0x1F800030u) >> 4);
    if (depth - 16u >= 2484u)
        return 0;
    item = 0x800C0564u + 16 * (uint16)texture;
    sub_8005D138(rotation, 0x1F800000u);
    for (i = 0; i < 5; ++i)
        draft_gte_control(i, r_u32(0x1F800000u + 4 * i));
    for (i = 0; i < 3; ++i)
        draft_gte_control(i + 5, r_u32(0x1F800028u + 4 * i));
    w_u16(0x1F800020u, (0u - (uint32)(sint32)(sint16)r_u16(item + 12)) << shift);
    packet = r_u32(0x80071680u);
    w_u32(0x80071680u, packet + 40);
    w_u16(0x1F800024u, 0);
    w_u16(0x1F800022u, (0u - (uint32)(sint32)(sint16)r_u16(item + 14)) << shift);
    i = gameplay_project_vertex();
    for (uint32 channel = 0; channel < 3; ++channel)
    {
        sum = (sint16)r_u16(0x800BF8E0u + 2 * channel) + (sint16)r_u16(0x800BF8E8u + 2 * channel) + (sint16)r_u16(0x800BF8F0u + 2 * channel);
        w_u8(packet + 4 + channel, (uint32)(sum < 0 ? sum + 3 : sum) >> 2);
    }
    w_u8(packet + 3, 9);
    w_u8(packet + 7, 0x2C);
    w_u32(packet + 8, i);
    w_u16(0x1F800020u, r_u16(0x1F800020u) + ((uint32)(sint32)(sint16)r_u16(item + 8) << shift));
    i = gameplay_project_vertex();
    w_u8(packet + 7, r_u8(packet + 7) & 0xFE);
    w_u32(packet + 16, i);
    w_u16(0x1F800022u, r_u16(0x1F800022u) + ((uint32)(sint32)(sint16)r_u16(item + 10) << shift));
    i = gameplay_project_vertex();
    w_u16(packet + 22, r_u16(item));
    w_u16(packet + 14, r_u16(item + 2));
    w_u32(packet + 32, i);
    w_u16(0x1F800020u, r_u16(0x1F800020u) - ((uint32)(sint32)(sint16)r_u16(item + 8) << shift));
    i = gameplay_project_vertex();
    w_u8(packet + 12, r_u8(item + 4));
    w_u8(packet + 13, r_u8(item + 6));
    w_u8(packet + 20, r_u8(item + 4) + r_u8(item + 8) - 1);
    w_u8(packet + 21, r_u8(item + 6));
    w_u8(packet + 28, r_u8(item + 4));
    w_u8(packet + 29, r_u8(item + 6) + r_u8(item + 10) - 1);
    w_u8(packet + 36, r_u8(item + 4) + r_u8(item + 8) - 1);
    w_u8(packet + 37, r_u8(item + 6) + r_u8(item + 10) - 1);
    w_u32(packet + 24, i);
    ordering = r_u32(0x8007184Cu) + 4 * depth;
    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(ordering) & 0xFFFFFFu));
    w_u32(ordering, (r_u32(ordering) & 0xFF000000u) | (packet & 0xFFFFFFu));
    return 1;
}

uint32 sub_80029F40(uint32 x, uint32 y, uint32 z, uint32 kind, uint32 glyph, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80029F40, "SLES_007.30");
    uint32 item = sub_80032EF0();
    if (!item)
        return 59u;
    w_u32(item + 8, 59u);
    w_u32(item + 12, (uint32)(sint32)(sint16)x);
    w_u32(item + 16, (uint32)(sint32)(sint16)y);
    w_u32(item + 32, (uint32)(sint32)(sint16)z);
    w_u16(item + 48, kind);
    w_u16(item + 52, red);
    w_u16(item + 54, green);
    w_u16(item + 56, blue);
    w_u16(item + 58, glyph);
    w_u16(item + 46, 0);
    w_u16(item + 44, 0);
    return (uint32)(sint32)(sint16)z;
}

uint32 sub_80044F58(uint32 volume)
{
    FUNCTION_MARKER(0x80044F58, "SLES_007.30");
    sint32 distance = (sint32)r_u32(0x800718A0u) >> 5;
    sint32 scaled;
    if (distance >= 1025)
        distance = 1024;
    scaled = (sint32)(volume * (1024u - (uint32)distance));
    scaled /= 512;
    if (scaled >= 16384)
        scaled = 16383;
    return (uint32)scaled;
}

uint32 sub_8003F814(uint32 actor, uint32 choice)
{
    FUNCTION_MARKER(0x8003F814, "SLES_007.30");
    uint32 offset = 32 * (uint16)actor + 2 * (uint16)choice;
    uint32 pitch = r_u16(0x800BF908u + offset), sound = r_u16(0x800AEA6Cu + offset), channel, volume;
    if (sound == 0xFFFFu)
        return 0xFFFFu;
    pitch = (uint16)(pitch + (sub_80011B8C() & 127u));
    channel = (uint16)sub_800448F4();
    volume = (uint16)sub_80044F58(32000);
    return sub_8004486C(1, channel, sound, pitch, volume, r_u16(0x80071A20u));
}

uint32 sub_8003F9B8(uint32 actor)
{
    FUNCTION_MARKER(0x8003F9B8, "SLES_007.30");
    return sub_8003F814((uint16)actor, (sub_80011B8C() & 3u) | 8u);
}

uint32 sub_80052FF0(uint32 actor, uint32 mask, uint32 latch_mask)
{
    FUNCTION_MARKER(0x80052FF0, "SLES_007.30");
    uint32 count;
    mask = (uint16)mask;
    if ((r_u16(actor + 226) & mask) != mask)
        return 0;
    count = r_u16(actor + 238);
    w_u16(actor + 228, r_u16(actor + 228) | latch_mask);
    w_u16(actor + 238, count + 1);
    return 1;
}

uint32 sub_80052078(uint32 actor, uint32 cone, uint32 maximum_distance)
{
    FUNCTION_MARKER(0x80052078, "SLES_007.30");
    uint32 kind = r_u8(actor + 240), result = kind, column, index = 0, chosen = 0;
    sint32 nearest = 1000000;
    if (!r_u16(0x800716E0))
        return result;
    result = r_u16(0x80071778) != 0;
    if (!result)
        return result;
    column = 4 * (uint16)(kind - 1);
    do
    {
        uint32 offset = 28 * index;
        sint32 distance = (sint32)r_u32(0x800C0414 + column + offset);
        index = (uint16)(index + 1);
        if (distance >= 9 && distance < (sint32)maximum_distance && distance < nearest)
        {
            uint32 heading = sub_80046B84(r_u32(0x800C0404 + offset) - r_u32(actor), r_u32(0x800C040C + offset) - r_u32(actor + 8), distance);
            sint32 delta = (sint16)sub_80046D0C((sint16)(r_u16(actor + 18) - heading));
            if (delta < 0)
                delta = -delta;
            if (delta < (sint16)cone)
            {
                nearest = distance;
                /* Preserve the selected flag and heading until the scan finishes */
                chosen = 0x10000 | (uint16)heading;
            }
        }
        result = index < r_u16(0x80071778);
    } while (result);
    if (chosen)
        w_u16(actor + 18, chosen);
    return result;
}

uint32 sub_80054184(uint32 actor)
{
    FUNCTION_MARKER(0x80054184, "SLES_007.30");
    static const uint16 commands[6][3] = {{0x83, 0xF080, 30}, {0x13, 0xF010, 31}, {0x82, 0xF080, 24}, {0x12, 0xF010, 28}, {0x80, 0xF080, 21}, {0x10, 0xF010, 26}};
    uint32 i, result = 0;
    w_u16(actor + 238, 0xFFFF);
    for (i = 0; i < 6; ++i)
    {
        result = (uint16)sub_80052FF0(actor, commands[i][0], commands[i][1]);
        if (result)
        {
            sub_80052078(actor, 768, 10000);
            return sub_800513CC(actor, commands[i][2]);
        }
    }
    return result;
}

uint32 sub_800524AC(uint32 actor)
{
    FUNCTION_MARKER(0x800524AC, "SLES_007.30");
    uint32 input = r_u16(actor + 226);
    sint32 direction = 1;
    if (input & 0x2000)
    {
        direction = (input & 0x1000) ? -512 : 0;
        if (input & 0x4000)
            direction += 512;
        direction &= 0xFFF;
        input = r_u16(actor + 226);
    }
    if (input & 0x8000)
    {
        direction = (input & 0x1000) ? -1536 : -2048;
        if (input & 0x4000)
            direction -= 512;
        direction &= 0xFFF;
    }
    input = r_u16(actor + 226);
    if (!(input & 0xA000))
    {
        if (input & 0x1000)
            direction = -1024;
        if (input & 0x4000)
            direction = 1024;
    }
    return (sint16)direction;
}

uint32 sub_800591A4(uint32 actor, uint32 record)
{
    FUNCTION_MARKER(0x800591A4, "SLES_007.30");
    uint32 target = r_u32(actor + 208), result;
    if (target)
    {
        result = r_u8(target + 240);
        if (result)
            goto active;
    }
    target = 0x800AFEC0 + 288 * r_u16(record + 24);
    w_u32(actor + 208, target);
    result = r_u8(target + 240);
    if (result)
    {
    active:
        result = r_u8(target + 240) - 1;
        w_u16(0x800718CC, result);
    }
    else
        w_u16(0x800718CC, 0);
    return result;
}

uint32 sub_80059224(uint32 current, uint32 target)
{
    FUNCTION_MARKER(0x80059224, "SLES_007.30");
    sint32 delta = (sint16)sub_80046D0C((sint16)(target - current));
    sint32 step = delta >> 2;
    if (!step && delta)
        step = delta < 0 ? -1 : 1;
    return (current + step) & 0xFFF;
}

uint32 sub_80059288(uint32 actor, uint32 record, uint32 turn)
{
    FUNCTION_MARKER(0x80059288, "SLES_007.30");
    uint32 root, target, model, slot, target_x, target_z, model_x, model_z, length, result;
    root = r_u32(actor);
    target = r_u32(actor + 208);
    model = r_u32(root);
    slot = r_u8(target + 240);
    target_x = r_u32(target);
    target_z = r_u32(target + 8);
    slot = (uint16)(slot - 1);
    model_x = r_u32(model + 8);
    model_z = r_u32(model + 16);
    length = r_u32(record + 16 + 4 * slot);
    result = sub_80046B84(target_x - model_x, target_z - model_z, length);
    w_u16(0x80071608, result);
    if ((uint16)turn)
    {
        result = sub_80059224(r_s16(model + 26), (sint16)result);
        w_u16(model + 26, result);
    }
    return result;
}

uint32 sub_80059830(uint32 actor, uint32 speed)
{
    FUNCTION_MARKER(0x80059830, "SLES_007.30");
    uint32 model = r_u32(r_u32(actor)), coordinate, origin, dx, dz;
    sint32 distance;
    coordinate = r_u32(0x800AF6D0);
    origin = r_u32(model + 8);
    dx = coordinate - origin;
    coordinate = r_u32(0x800AF6D8);
    origin = r_u32(model + 16);
    dz = coordinate - origin;
    distance = (sint32)sub_8005CBB8(dx * dx + dz * dz);
    if (distance < 256)
        speed -= (sint32)speed >> 4;
    if (distance >= 769)
        speed += (sint32)speed >> 2;
    return speed;
}

uint32 sub_800599FC(uint32 actor, uint32 record)
{
    FUNCTION_MARKER(0x800599FC, "SLES_007.30");
    uint32 target, active, model, target_angle, model_angle;
    uint32 threshold = 95 - 40 * (uint32)r_s16(0x800719C8);
    sint32 delta, limit;
    if (r_u16(actor + 232) >= 151 && (r_u16(0x80071794) & 1))
    {
        target = r_u32(actor + 208);
        if (r_u8(target + 240) && r_u16(target + 242))
            return 1;
    }
    if (r_u8(0x800719D0) >= 80 || !(r_u16(0x80071794) & 1))
        return 0;
    target = r_u32(actor + 208);
    active = r_u8(target + 240);
    if (!active || !r_u16(target + 242) || r_s32(record + 12 + 4 * active) >= 6000)
        return 0;
    model = r_u32(r_u32(actor));
    target_angle = r_u16(target + 18);
    model_angle = r_u16(model + 26);
    delta = (sint16)sub_80046D0C((sint16)(target_angle - model_angle));
    if (delta < 0)
        delta = -delta;
    if (delta < 513)
        return 0;
    limit = (sint16)(threshold * r_u16(0x800716F8));
    limit /= 64;
    return limit < (sint32)(sub_80011B8C() & 127);
}

static void draft_59318_point(uint32 target, uint32 direction, uint32 distance, uint32 vector)
{
    uint32 x, z, origin;
    w_u16(0x1F800020, 0);
    w_u16(0x1F800022, direction << 9);
    w_u16(0x1F800024, 0);
    sub_8005D138(0x1F800020, 0x1F800000);
    w_u32(vector, 0);
    w_u32(vector + 4, 0);
    w_u32(vector + 8, distance);
    sub_8005CC48(0x1F800000, vector, vector);
    x = r_u32(vector);
    origin = r_u32(target);
    z = r_u32(vector + 8);
    w_u32(vector, x + origin);
    origin = r_u32(target + 8);
    w_u32(vector + 8, z + origin);
}

static uint32 draft_59318_valid(uint32 vector, uint32 tile)
{
    uint32 index, entry, kind, height, valid;
    sint32 lower;
    sub_80046324(r_u32(vector), r_u32(vector + 8), tile);
    index = r_u16(tile);
    if (index == 0xFFFF)
        return 0;
    entry = r_u32(0x80071704) + 14 * index;
    kind = r_u8(entry + 8);
    valid = (kind - 1) >= 2;
    height = r_u8(entry + 9);
    lower = r_s16(0x80071774);
    if (lower >= (sint32)height)
        return 0;
    if ((sint32)height >= r_s16(0x800717A0))
        return 0;
    return valid;
}

uint32 sub_80059318(uint32 actor, uint32 distance)
{
    FUNCTION_MARKER(0x80059318, "SLES_007.30");
    uint32 angle = r_u16(0x80071608) + 2048;
    uint32 model = r_u32(r_u32(actor));
    uint32 base = (((angle & 0xFFF) >> 9) + ((angle & 511) >= 256)) & 7, chosen = base;
    uint32 target = r_u32(actor + 208);
    uint32 mask_address = 0x800719FE + 2 * r_u8(target + 240), mask = r_u16(mask_address), other, count = 0, valid, result;
    uint32 vector_data[3];
    uint16 tile_data[4];
    uint32 vector = draft_local_address(vector_data, sizeof(vector_data)), tile = draft_local_address(tile_data, sizeof(tile_data));
    tile_data[0] = 0xFFFF;
    if (base < 5)
    {
        if (!(mask & 0xF0) && (mask & 15))
            chosen = 6;
    }
    else if (!(mask & 15) && (mask & 0xF0))
        base = 2;
    mask_address = 0x800719FE + 2 * r_u8(target + 240);
    mask = r_u16(mask_address);
    while ((mask >> chosen) & 1)
        chosen = (chosen + 1) & 7;
    other = (chosen + 1) & 7;
    do
    {
        draft_59318_point(target, chosen, distance, vector);
        valid = draft_59318_valid(vector, tile);
        if (!valid)
        {
            chosen = (chosen - 1) & 7;
            draft_59318_point(target, other, distance, vector);
            valid = draft_59318_valid(vector, tile);
            if (valid)
                chosen = other;
            else
                other = (other + 1) & 7;
        }
        ++count;
        if (count == 8)
        {
            count = 0;
            distance = (uint32)((sint32)distance / 2);
        }
    } while (!valid && count < 8);
    mask_address = 0x800719FE + 2 * r_u8(target + 240);
    w_u16(mask_address, r_u16(mask_address) | (1 << chosen));
    if (chosen != base)
    {
        if ((base < chosen && chosen - base < 4) || (base >= chosen && base - chosen >= 4))
            ++base;
        else
            --base;
        draft_59318_point(target, base & 7, distance, vector);
    }
    w_u32(0x800AF6D0, vector_data[0]);
    w_u32(0x800AF6D4, vector_data[1]);
    w_u32(0x800AF6D8, vector_data[2]);
    /* The fourth original word is unused target padding */
    vector_data[0] -= r_u32(model + 8);
    vector_data[2] -= r_u32(model + 16);
    result = sub_8001F8A8(vector_data[0], vector_data[2]);
    w_u32(0x80071860, result);
    result = sub_80046B84(vector_data[0], vector_data[2], result);
    w_u16(0x8007189C, result);
    return result;
}

uint32 sub_8002897C(uint32 position, uint32 kind)
{
    FUNCTION_MARKER(0x8002897C, "SLES_007.30");
    uint16 tile_data[4];
    uint32 item, tile, result, x, y, z, pad;
    tile_data[0] = 0xFFFFu;
    item = sub_80032EF0();
    if (!item)
        return 33;
    w_u32(item + 8, 33);
    x = r_u32(position);
    y = r_u32(position + 4);
    z = r_u32(position + 8);
    pad = r_u32(position + 12);
    w_u32(item + 12, x);
    w_u32(item + 16, y);
    w_u32(item + 20, z);
    w_u32(item + 24, pad);
    result = sub_80011B8C();
    w_u32(item + 44, 0xFFFFFF00u - (result & 127u));
    w_u32(item + 48, (uint16)kind);
    tile = draft_local_address(tile_data, sizeof(tile_data));
    result = sub_80046324(r_u32(position), r_u32(position + 8), tile);
    w_u32(item + 52, result);
    w_u16(0x1F800020u, 0);
    result = sub_80011B8C();
    w_u16(0x1F800022u, result & 0xFFFu);
    w_u16(0x1F800024u, 0);
    sub_8005D138(0x1F800020u, 0x1F800000u);
    result = sub_80011B8C();
    w_u16(0x1F800020u, (result & 63u) + 32u);
    w_u16(0x1F800022u, 0);
    w_u16(0x1F800024u, 0);
    return sub_8005CDD8(0x1F800000u, 0x1F800020u, item + 28);
}

uint32 sub_80040ABC(uint32 actor, uint32 record, uint32 maximum_distance)
{
    FUNCTION_MARKER(0x80040ABC, "SLES_007.30");
    uint32 model = r_u32(r_u32(actor)), flags = 0, i;
    if (!(r_u16(0x80071794u) & 16u) || !r_u16(actor + 78))
        return 0;
    for (i = 0; i < 2; ++i)
    {
        uint32 player = 0x800AFEC0u + 288u * i, heading;
        sint32 delta, opposite;
        uint32 distance;
        if (!r_u8(player + 240))
            continue;
        distance = r_u32(record + 16 + 4u * i);
        if ((sint32)distance >= (sint32)maximum_distance)
            continue;
        heading = sub_80046B84(r_u32(player) - r_u32(model + 8), r_u32(player + 8) - r_u32(model + 16), distance);
        delta = (sint16)sub_80046D0C((uint32)(sint32)(sint16)(heading - r_u16(model + 26)));
        if (delta < 0)
            delta = -delta;
        opposite = (sint16)sub_80046D0C((uint32)(sint32)(sint16)(heading - (r_u16(player + 18) - 2048u)));
        if (opposite < 0)
            opposite = -opposite;
        if ((sint16)delta < 768 && (sint16)opposite < 768)
        {
            flags |= 1u << i;
            w_u16(player + 232, r_u16(player + 232) | 8u);
        }
    }
    return (uint16)flags;
}

static void draft_copy_record28(uint32 destination, uint32 source)
{
    uint32 a = r_u32(source), b = r_u32(source + 4), c = r_u32(source + 8), d = r_u32(source + 12);
    w_u32(destination, a);
    w_u32(destination + 4, b);
    w_u32(destination + 8, c);
    w_u32(destination + 12, d);
    a = r_u32(source + 16);
    b = r_u32(source + 20);
    c = r_u32(source + 24);
    w_u32(destination + 16, a);
    w_u32(destination + 20, b);
    w_u32(destination + 24, c);
}

uint32 sub_80040C7C(uint32 actor, uint32 record, uint32 index)
{
    FUNCTION_MARKER(0x80040C7C, "SLES_007.30");
    uint32 result, owner, destination;
    index = (uint16)index;
    owner = 0x80071648u + 4u * index;
    destination = 0x800C5D14u + 28u * index;
    if (r_u32(owner))
    {
        result = r_u32(destination + 16 + 4u * index);
        if ((sint32)r_u32(record + 16 + 4u * index) >= (sint32)result)
            return result;
    }
    w_u32(owner, actor);
    result = 28u * index;
    draft_copy_record28(destination, record);
    return result;
}

uint32 sub_80030FE0(uint32 record)
{
    FUNCTION_MARKER(0x80030FE0, "SLES_007.30");
    uint32 count = r_u16(0x80071778u), result = count < 8u;
    if (result)
    {
        w_u16(0x80071778u, count + 1u);
        result = 28u * count;
        draft_copy_record28(0x800C0404u + result, record);
    }
    return result;
}
