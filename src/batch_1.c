#include "psx.h"
#include "psx_spu.h"
#include "game_draft_signatures.h"
#include <stdlib.h>

uint32 sub_80011994(void)
{
    FUNCTION_MARKER(0x80011994, "SLES_007.30");
    return 0;
}

uint32 sub_80013A64(uint16 texture)
{
    uint32 packet, entry;
    FUNCTION_MARKER(0x80013A64, "SLES_007.30");
    packet = r_u32(0x80071680);
    w_u32(0x80071680, packet + 40);
    w_u8(packet + 3, 9);
    w_u8(packet + 7, 44);
    w_u16(packet + 16, 255);
    w_u16(packet + 26, 255);
    w_u16(packet + 32, 255);
    w_u16(packet + 34, 255);
    w_u8(packet + 20, 255);
    w_u8(packet + 29, 255);
    w_u8(packet + 36, 255);
    w_u8(packet + 37, 255);
    w_u16(packet + 8, 0);
    w_u16(packet + 10, 0);
    w_u16(packet + 18, 0);
    w_u16(packet + 24, 0);
    w_u8(packet + 12, 0);
    w_u8(packet + 13, 0);
    w_u8(packet + 21, 0);
    w_u8(packet + 28, 0);
    w_u16(packet + 22, r_u16(0x800AEE74 + 2 * texture));
    if (r_u8(0x800C020C + texture) != 2)
        w_u16(packet + 14, r_u16(0x800C0224 + 2 * r_u8(0x800AF768 + 40 * texture)));
    w_u8(packet + 7, (r_u8(packet + 7) & 0xFD) | 1);
    entry = r_u32(0x8007184C) + 9996;
    AddPrim(psx_addr(entry, 4), psx_addr(packet, 40));
    return r_u32(entry);
}

uint32 sub_800150E4(uint16 first, uint16 last)
{
    uint16 current = first, palette, candidate, count, mapped;
    uint32 descriptor;
    FUNCTION_MARKER(0x800150E4, "SLES_007.30");
    if (last < current)
        return 1;
    do
    {
        descriptor = 0x800C0564 + 16 * current;
        ++current;
        palette = 0;
        count = r_u16(0x800716B4);
        mapped = r_u16(descriptor + 2);
        candidate = 0;
        while (candidate < count)
        {
            if (r_u16(0x800C0224 + 2 * candidate) == mapped)
                palette = candidate;
            ++candidate;
        }
        mapped = sub_80011DDC(r_u16(0x800AF1F4 + 2 * palette), r_u8(0x800BF4EC + palette), 1);
        w_u16(descriptor + 2, r_u16(0x800C0224 + 2 * mapped));
    } while (current <= last);
    return 1;
}

uint32 sub_800183CC(sint16 x, sint16 y, uint32 texture, uint8 red, uint8 green, uint8 blue)
{
    uint32 mode[4] = {0}, sprite[5] = {0};
    uint32 descriptor = 0x800C0564 + 16 * texture;
    uint32 mode_address, sprite_address;
    FUNCTION_MARKER(0x800183CC, "SLES_007.30");
    mode_address = draft_local_address(mode, sizeof(mode));
    sprite_address = draft_local_address(sprite, sizeof(sprite));
    /* Link bytes are unused by immediate drawing */
    w_u8(sprite_address + 3, 4);
    w_u8(sprite_address + 7, 100);
    w_u8(sprite_address + 4, red);
    w_u8(sprite_address + 5, green);
    w_u8(sprite_address + 6, blue);
    sub_8005EEB8(mode_address, 1, 1, r_u16(descriptor), 0);
    sub_8005E57C(mode_address);
    w_u16(sprite_address + 8, x - r_u16(descriptor + 12));
    w_u16(sprite_address + 10, y - r_u16(descriptor + 14));
    w_u8(sprite_address + 12, r_u8(descriptor + 4));
    w_u8(sprite_address + 13, r_u8(descriptor + 6));
    w_u16(sprite_address + 16, r_u16(descriptor + 8) - 1);
    w_u16(sprite_address + 18, r_u16(descriptor + 10) - 1);
    w_u16(sprite_address + 14, r_u16(descriptor + 2));
    return sub_8005E57C(sprite_address);
}

uint32 sub_80018790(sint16 x, sint16 y, uint32 bucket, uint32 image, uint8 red, uint8 green, uint8 blue)
{
    uint32 packet, mode, next_packet, entry, texture;
    uint32 descriptor = 0x800C0510 + 2 * image;
    FUNCTION_MARKER(0x80018790, "SLES_007.30");
    packet = r_u32(0x80071680);
    w_u32(0x80071680, packet + 40);
    w_u8(packet + 3, 4);
    w_u8(packet + 7, 100);
    w_u8(packet + 4, red);
    w_u8(packet + 5, green);
    w_u8(packet + 6, blue);
    w_u16(packet + 8, x);
    w_u16(packet + 16, 256);
    w_u8(packet + 12, 0);
    w_u8(packet + 13, 0);
    w_u16(packet + 10, y);
    w_u16(packet + 18, 256);
    texture = r_u16(descriptor);
    w_u16(packet + 14, r_u16(0x800C0224 + 2 * r_u8(0x800AF768 + 40 * texture)));
    entry = r_u32(0x8007184C) + 4 * bucket;
    mode = r_u32(0x80071680);
    AddPrim(psx_addr(entry, 4), psx_addr(packet, 40));
    texture = r_u16(descriptor);
    w_u32(0x80071680, mode + 40);
    sub_8005EEB8(mode, 1, 1, r_u16(0x800AEE74 + 2 * texture), 0);
    entry = r_u32(0x8007184C) + 4 * bucket;
    next_packet = r_u32(0x80071680);
    w_u32(0x80071680, next_packet + 40);
    AddPrim(psx_addr(entry, 4), psx_addr(mode, 40));
    packet = next_packet;
    w_u8(packet + 3, 4);
    w_u8(packet + 7, 100);
    w_u8(packet + 4, red);
    w_u8(packet + 5, green);
    w_u8(packet + 6, blue);
    w_u16(packet + 8, x + 256);
    w_u8(packet + 12, 0);
    w_u8(packet + 13, 0);
    entry = r_u32(0x8007184C) + 4 * bucket;
    w_u16(packet + 16, 64);
    w_u16(packet + 18, 256);
    w_u16(packet + 10, y);
    texture = r_u16(descriptor);
    mode = r_u32(0x80071680);
    w_u16(packet + 14, r_u16(0x800C0224 + 2 * r_u8(0x800AF768 + 40 * texture)));
    AddPrim(psx_addr(entry, 4), psx_addr(packet, 40));
    texture = r_u16(descriptor + 32);
    w_u32(0x80071680, mode + 40);
    sub_8005EEB8(mode, 1, 1, r_u16(0x800AEE74 + 2 * texture), 0);
    entry = r_u32(0x8007184C) + 4 * bucket;
    AddPrim(psx_addr(entry, 4), psx_addr(mode, 40));
    return r_u32(entry);
}

/* Shared geometry from the three original bounds renderers */
static sint32 bounds_project_corners(uint32 position, uint32 radius_address)
{
    uint32 words[4], index, y, z, camera_y, camera_z, negative_x, negative_z;
    for (index = 0; index < 4; ++index)
        words[index] = r_u32(position + 4 * index);
    for (index = 0; index < 4; ++index)
        w_u32(0x1F800028 + 4 * index, words[index]);
    w_u32(0x1F800028, r_u32(0x1F800028) - r_u32(0x800BBFC4));
    y = r_u32(0x1F80002C);
    camera_y = r_u32(0x800BBFC8);
    z = r_u32(0x1F800030);
    camera_z = r_u32(0x800BBFCC);
    w_u32(0x1F80002C, y - camera_y);
    w_u32(0x1F800030, z - camera_z);
    sub_8005CC48(0x800BBFDC, 0x1F800028, 0x1F800028);
    for (index = 0; index < 3; ++index)
        draft_gte_control(5 + index, r_u32(0x1F800028 + 4 * index));
    draft_gte_control(1, 0);
    draft_gte_control(3, 0);
    draft_gte_control(0, 4096);
    draft_gte_control(2, 4096);
    draft_gte_control(4, 4096);
    negative_x = 0 - r_u16(radius_address);
    w_u16(0x1F800020, negative_x);
    w_u16(0x1F800022, 0 - r_u16(radius_address));
    negative_z = 0 - r_u16(radius_address);
    w_u16(0x1F800024, negative_z);
    draft_gte_data(0, r_u32(0x1F800020));
    draft_gte_data(1, r_u32(0x1F800024));
    w_u16(0x1F800024, negative_z + 2 * r_u16(radius_address));
    draft_gte_data(2, r_u32(0x1F800020));
    draft_gte_data(3, r_u32(0x1F800024));
    w_u16(0x1F800020, negative_x + 2 * r_u16(radius_address));
    draft_gte_data(4, r_u32(0x1F800020));
    draft_gte_data(5, r_u32(0x1F800024));
    draft_gte_command(0x280030);
    draft_gte_command(0x158002D);
    return (sint32)draft_gte_read(7) >> 2;
}

static uint32 bounds_finish_packet(uint32 packet, uint32 radius_address, uint32 entry)
{
    uint32 twice_radius;
    w_u32(packet + 8, draft_gte_read(12));
    w_u32(packet + 12, draft_gte_read(13));
    w_u32(packet + 16, draft_gte_read(14));
    twice_radius = 2 * r_u16(radius_address);
    w_u16(0x1F800024, r_u16(0x1F800024) - twice_radius);
    draft_gte_data(0, r_u32(0x1F800020));
    draft_gte_data(1, r_u32(0x1F800024));
    draft_gte_command(0x180001);
    w_u32(packet + 20, draft_gte_read(14));
    AddPrim(psx_addr(entry, 4), psx_addr(packet, 28));
    return r_u32(entry);
}

void sub_8001E444(uint32 mesh)
{
    uint32 packet, ordering_table, shape;
    uint16 point;
    sint32 depth;
    FUNCTION_MARKER(0x8001E444, "SLES_007.30");
    packet = r_u32(0x80071680);
    ordering_table = r_u32(0x8007184C);
    do
    {
        shape = r_u32(mesh + 80);
        if (shape)
        {
            point = 0;
            if (r_u16(shape + 52))
            {
                do
                {
                    w_u8(packet + 3, 6);
                    w_u8(packet + 7, 76);
                    w_u8(packet + 5, 255);
                    w_u32(packet + 24, 0x55555555);
                    w_u8(packet + 4, 0);
                    w_u8(packet + 6, 0);
                    depth = bounds_project_corners(mesh + 100 + 16 * point, shape + 54);
                    ++point;
                    if ((uint32)depth - 16 < 0x9B4)
                    {
                        bounds_finish_packet(packet, shape + 54, ordering_table + 4 * (uint32)depth);
                        packet += 28;
                    }
                } while (point < r_u16(shape + 52));
            }
        }
        mesh = r_u32(mesh + 92);
    } while (mesh);
    w_u32(0x80071680, packet);
}

uint32 sub_8001E770(uint32 position)
{
    uint32 packet, ordering_table, result;
    sint32 depth;
    FUNCTION_MARKER(0x8001E770, "SLES_007.30");
    packet = r_u32(0x80071680);
    ordering_table = r_u32(0x8007184C);
    w_u8(packet + 3, 6);
    w_u8(packet + 7, 76);
    w_u32(packet + 24, 0x55555555);
    w_u8(packet + 4, 0);
    w_u8(packet + 5, 255);
    w_u8(packet + 6, 0);
    depth = bounds_project_corners(position, position + 16);
    result = (uint32)depth - 16 < 0x9B4;
    if (result)
    {
        result = bounds_finish_packet(packet, position + 16, ordering_table + 4 * (uint32)depth);
        packet += 28;
    }
    w_u32(0x80071680, packet);
    return result;
}

sint32 sub_8001EA14(uint32 meshes, sint16 red)
{
    uint32 packet, ordering_table, mesh, shape;
    uint16 mesh_index = 0, point;
    sint32 count, depth;
    FUNCTION_MARKER(0x8001EA14, "SLES_007.30");
    packet = r_u32(0x80071680);
    count = r_s32(meshes + 20);
    ordering_table = r_u32(0x8007184C);
    if (count > 0)
    {
        do
        {
            mesh = r_u32(meshes + 24 + 4 * mesh_index);
            shape = r_u32(mesh + 80);
            point = 0;
            if (r_u16(shape + 52))
            {
                do
                {
                    w_u8(packet + 3, 6);
                    w_u8(packet + 7, 76);
                    w_u32(packet + 24, 0x55555555);
                    w_u8(packet + 4, red ? 255 : 0);
                    w_u8(packet + 5, red ? 0 : 255);
                    w_u8(packet + 6, 0);
                    depth = bounds_project_corners(mesh + 100 + 16 * point, shape + 54);
                    ++point;
                    if ((uint32)depth - 16 < 0x9B4)
                    {
                        bounds_finish_packet(packet, shape + 54, ordering_table + 4 * (uint32)depth);
                        packet += 28;
                    }
                } while (point < r_u16(shape + 52));
            }
            ++mesh_index;
            count = r_s32(meshes + 20);
        } while (mesh_index < count);
        count = mesh_index;
    }
    w_u32(0x80071680, packet);
    return count;
}

void sub_80020284(uint32 x, uint32 y, uint32 z)
{
    uint32 anchor;
    FUNCTION_MARKER(0x80020284, "SLES_007.30");
    anchor = r_u32(0x800BC02C);
    if (anchor)
    {
        w_u32(0x800BC01C, x - r_u32(anchor + 8));
        w_u32(0x800BC020, y - r_u32(anchor + 12));
        w_u32(0x800BC024, z - r_u32(anchor + 16));
    }
    else
    {
        w_u32(0x800BC040, x);
        w_u32(0x800BC044, y);
        w_u32(0x800BC048, z);
    }
    w_u32(0x800BBFC4, x);
    w_u32(0x800BBFC8, y);
    w_u32(0x800BBFCC, z);
    w_u16(0x800BC060, 0);
}

uint32 sub_80021240(uint32 slot, uint32 first, uint32 second, uint32 third, uint32 fourth, uint32 fifth, uint32 sixth)
{
    uint32 record;
    FUNCTION_MARKER(0x80021240, "SLES_007.30");
    record = r_u32(0x8007167C) + 28 * slot;
    w_u32(record, 1);
    w_u32(record + 4, first);
    w_u32(record + 8, second);
    w_u32(record + 12, third);
    w_u32(record + 16, fourth);
    w_u32(record + 20, fifth);
    w_u32(record + 24, sixth);
    return record;
}

uint32 sub_80022274(uint32 x, sint16 y, uint32 label, sint32 number)
{
    sint32 divisor = 10000, digit;
    uint32 cursor, result;
    FUNCTION_MARKER(0x80022274, "SLES_007.30");
    sub_8004EDD8((sint16)x, y, label);
    if (number < 0)
    {
        sub_80017FB0((sint16)(x + 24), y, 1, 32);
        number = (sint32)(0 - (uint32)number);
    }
    cursor = x + 32;
    do
    {
        digit = number / divisor;
        number %= divisor;
        divisor /= 10;
        result = sub_80017FB0((sint16)cursor, y, 1, digit + 59);
        cursor += 8;
    } while (divisor);
    return result;
}

uint32 sub_80022394(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x80022394, "SLES_007.30");
    record = r_u32(0x8007167C) + 28 * slot;
    while (!r_u32(record))
    {
        record -= 28;
        --slot;
    }
    return slot;
}

uint32 sub_800223D8(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x800223D8, "SLES_007.30");
    record = r_u32(0x8007167C) + 28 * slot;
    while (!r_u32(record))
    {
        record += 28;
        ++slot;
    }
    return slot;
}

uint32 sub_8002241C(uint32 first, uint32 second, uint32 position, sint32 duration)
{
    sint32 numerator;
    FUNCTION_MARKER(0x8002241C, "SLES_007.30");
    numerator = (sint32)((second - first) * position);
    /* Original division errors raise BREAK 7 or BREAK 6 */
    if (!duration)
        abort();
    if (duration == -1 && numerator == (-2147483647 - 1))
        abort();
    return first + (uint32)(numerator / duration);
}

uint32 sub_80022464(void)
{
    uint32 slot = 0, offset = 0, record, left, right, position, duration, base, left_record, right_record, field;
    FUNCTION_MARKER(0x80022464, "SLES_007.30");
    if (r_u16(0x80071728))
    {
        do
        {
            record = r_u32(0x8007167C) + offset;
            if (!r_u32(record))
            {
                left = sub_80022394(slot);
                right = sub_800223D8(slot);
                duration = right - left;
                position = slot - left;
                base = r_u32(0x8007167C);
                left_record = base + 28 * left;
                right_record = base + 28 * right;
                for (field = 0; field < 5; ++field)
                    w_u32(record + 4 + 4 * field,
                        sub_8002241C(r_u32(left_record + 4 + 4 * field), r_u32(right_record + 4 + 4 * field),
                            position, (sint32)duration));
                w_u32(record + 4, r_u32(left_record + 4));
                w_u32(record + 8, r_u32(left_record + 8));
                w_u32(record + 16, r_u32(left_record + 16));
                w_u32(record + 24, r_u32(left_record + 24));
            }
            ++slot;
            offset += 28;
        } while (slot < r_u16(0x80071728));
    }
    return 0;
}

void sub_80022898(void)
{
    uint32 x, y, z, offset, words[4], index;
    FUNCTION_MARKER(0x80022898, "SLES_007.30");
    x = r_u32(0x800BBFC4);
    y = r_u32(0x800BBFC8);
    z = r_u32(0x800BBFCC);
    for (offset = 0; offset < 256; offset += 16)
    {
        for (index = 0; index < 4; ++index)
            words[index] = r_u32(0x800BD28C + offset + 4 * index);
        for (index = 0; index < 4; ++index)
            w_u32(0x800BBFC4 + offset + 4 * index, words[index]);
    }
    for (index = 0; index < 3; ++index)
        words[index] = r_u32(0x800BD38C + 4 * index);
    for (index = 0; index < 3; ++index)
        w_u32(0x800BC0C4 + 4 * index, words[index]);
    sub_80020284(x, y, z);
}

uint32 sub_8002299C(uint16 resource)
{
    sint32 status;
    uint16 count;
    uint32 records;
    FUNCTION_MARKER(0x8002299C, "SLES_007.30");
    status = sub_8004E0A0(resource);
    if (status < 0)
        return status;
    sub_8004DD18(draft_local_address(&count, sizeof(count)), 2);
    records = sub_80011A98(28 * r_u16(0x80071728));
    w_u32(0x8007167C, records);
    sub_8002F0D4(records, 28 * r_u16(0x80071728));
    sub_8004DD18(r_u32(0x8007167C), 28 * count);
    sub_8004E20C();
    sub_80021240(r_u16(0x80071728) - 1, 6012, -3000, 0, 0, -1966, 384);
    return sub_80022464();
}

uint32 sub_80022FBC(sint16 first, sint16 second)
{
    uint32 node;
    FUNCTION_MARKER(0x80022FBC, "SLES_007.30");
    node = sub_80032EF0();
    if (node)
    {
        w_u32(node + 8, 2);
        w_u16(node + 12, first);
        w_u16(node + 14, second);
    }
    return 2;
}

uint32 sub_80023008(uint32 position, uint32 matrix, uint32 width, uint32 depth, uint32 center_x, uint16 center_y, uint32 center_z, uint16 parameter)
{
    uint32 node, words[4], corner, index, left, right, front, back;
    FUNCTION_MARKER(0x80023008, "SLES_007.30");
    node = sub_80032EF0();
    if (!node)
        return 4;
    w_u32(node + 8, 4);
    words[0] = r_u32(matrix);
    words[1] = r_u32(matrix + 4);
    draft_gte_control(0, words[0]);
    draft_gte_control(1, words[1]);
    words[0] = r_u32(matrix + 8);
    words[1] = r_u32(matrix + 12);
    words[2] = r_u32(matrix + 16);
    for (index = 0; index < 3; ++index)
        draft_gte_control(2 + index, words[index]);
    left = center_x - width;
    right = center_x + width;
    front = center_z + depth;
    back = center_z - depth;
    for (corner = 0; corner < 4; ++corner)
    {
        w_u16(0x1F800020, (corner & 1) ? right : left);
        if (!corner)
            w_u16(0x1F800022, center_y);
        w_u16(0x1F800024, corner < 2 ? front : back);
        sub_8005CDA8(0x1F800020, 0x1F800028);
        for (index = 0; index < 3; ++index)
            w_u16(node + 28 + 8 * corner + 2 * index, r_u16(0x1F800028 + 4 * index));
    }
    for (index = 0; index < 4; ++index)
        words[index] = r_u32(position + 4 * index);
    for (index = 0; index < 4; ++index)
        w_u32(node + 12 + 4 * index, words[index]);
    w_u16(node + 60, parameter);
    return words[0];
}

uint32 sub_80030F8C(uint32 first, uint32 second, sint32 threshold)
{
    uint32 x, z;
    sint32 distance;
    FUNCTION_MARKER(0x80030F8C, "SLES_007.30");
    x = r_u32(second) - r_u32(first);
    z = r_u32(second + 8) - r_u32(first + 8);
    distance = (sint32)sub_8001F8A8(x, z);
    return threshold < distance;
}

uint32 sub_800453A8(uint16 first, uint16 second)
{
    uint16 first_volume, second_volume;
    FUNCTION_MARKER(0x800453A8, "SLES_007.30");
    first_volume = first << 6;
    second_volume = second << 6;
    w_u32(0x800C9E04, 3);
    w_u32(0x800C9E00, 64);
    w_u16(0x800C9E08, first_volume);
    w_u16(0x800C9E0A, first_volume);
    sub_800628B8(0x800C9E00);
    sub_80044A40();
    w_u32(0x800C9E04, 3);
    w_u32(0x800C9E00, 128);
    w_u16(0x800C9E08, second_volume);
    w_u16(0x800C9E0A, second_volume);
    sub_800628B8(0x800C9E00);
    return sub_80044A40();
}

void sub_800455B4(uint32 voice)
{
    FUNCTION_MARKER(0x800455B4, "SLES_007.30");
    sub_800621A8(0, 1u << (voice & 31));
}

uint32 sub_80048128(void)
{
    uint32 counter;
    FUNCTION_MARKER(0x80048128, "SLES_007.30");
    counter = sub_8005C154(0xF2000001);
    w_u32(0x80071568, counter);
    return counter;
}

uint32 sub_800481B0(void)
{
    FUNCTION_MARKER(0x800481B0, "SLES_007.30");
    sub_8005C1BC(0xF2000001);
    return sub_8005C154(0xF2000001);
}

uint32 sub_800481E0(void)
{
    uint32 counter, packet, entry;
    sint32 height;
    FUNCTION_MARKER(0x800481E0, "SLES_007.30");
    counter = sub_8005C154(0xF2000001);
    height = (sint32)(504 * counter) / 507;
    packet = r_u32(0x80071680);
    w_u32(0x80071680, packet + 40);
    w_u8(packet + 3, 5);
    w_u8(packet + 7, 40);
    if (height < 252)
    {
        w_u8(packet + 4, 80);
        w_u8(packet + 5, 80);
        w_u8(packet + 6, 80 * ((r_u16(0x800719D0) & 8) != 0));
    }
    else
    {
        height -= 252;
        if (height < 252)
        {
            w_u8(packet + 4, 255);
            w_u8(packet + 5, 80);
        }
        else
        {
            height -= 252;
            w_u8(packet + 4, 80);
            w_u8(packet + 5, 255);
        }
        w_u8(packet + 6, 80);
    }
    w_u16(packet + 18, height);
    w_u16(packet + 22, height);
    entry = r_u32(0x8007184C);
    w_u16(packet + 8, 8);
    w_u16(packet + 16, 8);
    w_u16(packet + 10, 0);
    w_u16(packet + 12, 14);
    w_u16(packet + 14, 0);
    w_u16(packet + 20, 14);
    AddPrim(psx_addr(entry, 4), psx_addr(packet, 40));
    return r_u32(entry);
}

void sub_800480FC(uint32 environment)
{
    FUNCTION_MARKER(0x800480FC, "SLES_007.30");
    if (environment)
    {
        sub_8005E814(environment);
        w_u32(0x800719F0, 0);
    }
}

uint32 sub_8004BEC0(void)
{
    uint32 packet, mode, entry;
    FUNCTION_MARKER(0x8004BEC0, "SLES_007.30");
    packet = r_u32(0x80071680);
    w_u32(0x80071680, packet + 40);
    w_u8(packet + 3, 3);
    w_u8(packet + 7, 98);
    w_u16(packet + 8, 64);
    w_u16(packet + 10, 64);
    w_u16(packet + 12, 256);
    w_u16(packet + 14, 124);
    w_u8(packet + 4, 128);
    w_u8(packet + 5, 128);
    w_u8(packet + 6, 128);
    entry = r_u32(0x8007184C);
    mode = r_u32(0x80071680);
    AddPrim(psx_addr(entry, 4), psx_addr(packet, 40));
    w_u32(0x80071680, mode + 40);
    sub_8005EEB8(mode, 1, 1, r_u16(0x80071780), 0);
    entry = r_u32(0x8007184C);
    AddPrim(psx_addr(entry, 4), psx_addr(mode, 40));
    return r_u32(entry);
}

uint32 sub_8004E130(uint16 resource, uint32 capacity)
{
    uint32 buffer, offset;
    FUNCTION_MARKER(0x8004E130, "SLES_007.30");
    sub_80011AF8(r_u32(0x8007166C));
    w_u32(0x80071824, capacity);
    buffer = sub_80011A98(capacity);
    offset = r_u32(0x800C5D68 + 4 * resource);
    w_u32(0x8007166C, buffer);
    sub_8004DCAC();
    w_u32(0x8007157C, r_u32(0x800C1CFC + 4 * resource));
    sub_8004DF80(offset);
    return 1;
}

uint32 sub_8004E1C8(uint32 previous_buffer)
{
    FUNCTION_MARKER(0x8004E1C8, "SLES_007.30");
    sub_80011AF8(previous_buffer);
    w_u32(0x80071824, 0x8000);
    w_u32(0x8007166C, sub_80011A98(0x8000));
    return sub_8004DCAC();
}

uint32 sub_8004E364(uint16 resource)
{
    sint32 offset;
    uint32 length, sector;
    FUNCTION_MARKER(0x8004E364, "SLES_007.30");
    sub_80011AF8(r_u32(0x8007166C));
    offset = r_s32(0x800C5D68 + 4 * resource);
    length = r_u32(0x800C1CFC + 4 * resource);
    sector = (uint32)(offset / 2048) + r_u32(0x800719E0);
    w_u32(0x800718FC, sector);
    if (length & 0x7FF)
        length = ((length >> 11) + 1) << 11;
    w_u32(0x8007157C, length);
    return 1;
}

uint32 sub_8004E408(uint32 capacity)
{
    FUNCTION_MARKER(0x8004E408, "SLES_007.30");
    w_u32(0x8007166C, sub_80011A98(capacity));
    return sub_8004DCAC();
}

uint32 sub_8004E438(uint32 destination, uint32 sectors)
{
    CdlLOC position;
    uint32 next;
    FUNCTION_MARKER(0x8004E438, "SLES_007.30");
    CdIntToPos((sint32)r_u32(0x800718FC), &position);
    while (!sub_8004DA84((uint8 *)&position, destination, sectors))
    {
    }
    next = sectors + r_u32(0x800718FC);
    w_u32(0x800718FC, next);
    return next;
}

void sub_8004F844(sint16 x)
{
    uint32 text_slot;
    sint16 width, draw_x;
    FUNCTION_MARKER(0x8004F844, "SLES_007.30");
    text_slot = 0x80068B40 + ((r_u16(0x800719D0) >> 3) & 4);
    width = sub_8004ED20(r_u32(text_slot));
    draw_x = x - ((width >> 1) - 40);
    sub_8004EDD8(draw_x, 18, r_u32(text_slot));
}

uint32 sub_8004FB24(void)
{
    uint16 selection;
    uint32 value, hundreds, tens, units;
    FUNCTION_MARKER(0x8004FB24, "SLES_007.30");
    selection = r_u16(0x800AFFCA);
    if (selection == 0xFFFF)
        return 0xFFFF;
    value = r_u8(r_u32(0x80071704) + 14 * selection + 9);
    hundreds = value / 100;
    tens = (value % 100) / 10;
    units = (value % 100) % 10;
    sub_80017FB0(8, 200, 1, hundreds + 59);
    sub_80017FB0(16, 200, 1, tens + 59);
    return sub_80017FB0(24, 200, 1, units + 59);
}

void sub_8005128C(void)
{
    FUNCTION_MARKER(0x8005128C, "SLES_007.30");
}

uint32 sub_80051C78(uint32 actor, uint32 player_offset)
{
    sint16 current, target, difference, index;
    uint32 table, angle;
    sint32 reverse;
    FUNCTION_MARKER(0x80051C78, "SLES_007.30");
    current = r_s16(actor + 268);
    target = r_s16(0x800AFFCC + player_offset);
    reverse = target < current;
    difference = reverse ? current - target : target - current;
    if (difference < 5)
        return 60;
    w_u32(actor + 32, 60);
    index = r_s16(actor + 268);
    table = r_u32(0x800716D0);
    w_u16(actor + 24, 0);
    w_u16(actor + 28, 0);
    angle = r_u16(table + 2 * index);
    if (reverse)
        angle += 2048;
    angle &= 0xFFF;
    w_u16(actor + 26, angle);
    return angle;
}

uint32 sub_80052378(uint32 actor, sint16 angle_limit, sint32 distance_limit)
{
    uint16 slot = 0, player;
    uint32 record, heading, x, z;
    sint32 distance, magnitude;
    sint16 difference, turn;
    FUNCTION_MARKER(0x80052378, "SLES_007.30");
    player = r_u8(actor + 240) - 1;
    if (!r_u16(0x80071778))
        return 0;
    do
    {
        record = 0x800C0404 + 28 * slot;
        distance = r_s32(record + 16 + 4 * player);
        if (distance >= 9 && distance < distance_limit)
        {
            x = r_u32(record) - r_u32(actor);
            z = r_u32(record + 8) - r_u32(actor + 8);
            heading = sub_80046B84(x, z, distance);
            difference = r_u16(actor + 18) - heading;
            turn = sub_80046D0C(difference);
            magnitude = turn;
            if (magnitude < 0)
                magnitude = -magnitude;
            if (magnitude < angle_limit)
                return 1;
        }
        ++slot;
    } while (slot < r_u16(0x80071778));
    return 0;
}

sint32 sub_8005275C(uint32 actor)
{
    sint16 index, difference, turn;
    sint32 magnitude;
    uint32 angle;
    FUNCTION_MARKER(0x8005275C, "SLES_007.30");
    index = r_s16(actor + 268);
    angle = r_u16(r_u32(0x800716D0) + 2 * index);
    difference = angle - r_u16(actor + 18);
    turn = sub_80046D0C(difference);
    magnitude = turn;
    if (magnitude < 0)
        magnitude = -magnitude;
    return magnitude < 1024 ? 1 : -1;
}

uint32 sub_80059BB0(void)
{
    FUNCTION_MARKER(0x80059BB0, "SLES_007.30");
#if !defined(AP_WEB)
    return sub_80059C50(0x8006A020);
#else
#if 0
    return sub_80059C50(0x8006A020);
#endif
    return 1;
#endif
}

void sub_8005B218(void)
{
    FUNCTION_MARKER(0x8005B218, "SLES_007.30");
    /* The linked constructor count is zero */
}

uint32 sub_80022A68(void)
{
    uint16 count = r_u16(0x80071728);
    return sub_80022A70(count);
}

uint32 sub_80022A70(uint16 count)
{
    uint32 records;
    FUNCTION_MARKER(0x80022A70, "SLES_007.30");
    records = sub_80011A98(28 * count);
    count = r_u16(0x80071728);
    w_u32(0x8007167C, records);
    sub_8002F0D4(records, 28 * count);
    sub_80021240(0, 7024, -3000, 0, 0, -1966, 1024);
    sub_80021240(r_u16(0x80071728) - 1, 7024, -3000, 0, 0, -1966, 1024);
    return sub_80022464();
}

uint32 sub_80044D28(uint32 x, uint32 z)
{
    uint32 camera_x = r_u32(0x800BBFC4);
    uint32 camera_z = r_u32(0x800BBFCC);
    return sub_80044D38(x, z, camera_x, camera_z);
}

uint32 sub_80044D38(uint32 x, uint32 z, uint32 camera_x, uint32 camera_z)
{
    uint32 distance;
    sint32 delta_x, delta_z, magnitude;
    FUNCTION_MARKER(0x80044D38, "SLES_007.30");
    delta_x = (sint32)(x - camera_x) >> 2;
    delta_z = (sint32)(z - camera_z) >> 2;
    magnitude = delta_x < 0 ? -delta_x : delta_x;
    if (magnitude >= 12001)
        delta_x = 12000;
    magnitude = delta_z < 0 ? -delta_z : delta_z;
    if (magnitude >= 12001)
        delta_z = 12000;
    if (delta_x >= 12000 && delta_z >= 12000)
        w_u32(0x800718A0, 16384);
    else
    {
        distance = sub_8001F8A8(delta_x, delta_z);
        w_u32(0x800718A0, distance);
        if ((sint32)distance >= 16385)
            w_u32(0x800718A0, 16384);
    }
    return 16384;
}
