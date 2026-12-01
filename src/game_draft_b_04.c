#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdlib.h>
/* Unverified draft; integration deferred */
/* TODO: SDK declarations require future fail-fast adapters */
extern uint32 sub_8005D138(uint32 angles, uint32 matrix);
extern uint32 sub_8005D3C8(uint32 angles, uint32 matrix);
extern uint32 sub_8005D658(uint32 angles, uint32 matrix);
extern uint32 sub_8005CC48(uint32 matrix, uint32 input, uint32 output);
extern uint32 sub_8005CDA8(uint32 input, uint32 output);
extern void sub_800449A0(uint32 handle);
extern uint32 sub_80023B78(void);
extern uint32 sub_8005EEB8(uint32 packet, uint32 draw, uint32 dither, uint32 page, uint32 window);

static void b04_link(uint32 packet, uint32 slot, uint32 length)
{
    w_u32(packet, r_u32(slot) | (length << 24));
    w_u32(slot, packet & 0xFFFFFFu);
}

static void b04_rotate_columns(uint32 source, uint32 destination)
{
    uint32 col, row;
    for (col = 0; col != 3; ++col)
    {
        for (row = 0; row != 3; ++row)
            draft_gte_data(9 + row, (uint32)(sint32)(sint16)r_u16(source + 6 * row + 2 * col));
        draft_gte_command(0x49E012u);
        for (row = 0; row != 3; ++row)
            w_u16(destination + 6 * row + 2 * col, draft_gte_read(9 + row));
    }
}

static void render_unlit_mesh(uint32 object, uint32 *cleanup_hint)
{
    uint32 once = 1, visible = r_u16(object + 90), result = 0, i, geometry, parent, radius, depth;
    do
    {
        geometry = r_u32(object + 80);
        w_u16(object + 88, r_u16(object + 88) & 1u);
        switch (r_u16(object + 86))
        {
            case 0:
                sub_8005D138(object + 24, object + 32);
                break;
            case 1:
                sub_8005D3C8(object + 24, object + 32);
                break;
            case 2:
                sub_8005D658(object + 24, object + 32);
                break;
        }
        parent = r_u32(object + 96);
        if (parent)
        {
            for (i = 0; i != 5; ++i)
                draft_gte_control(i, r_u32(parent + 32 + 4 * i));
            for (i = 0; i != 3; ++i)
                draft_gte_control(5 + i, r_u32(parent + 8 + 4 * i));
            draft_gte_data(0, r_u32(object));
            draft_gte_data(1, r_u32(object + 4));
            draft_gte_command(0x480012u);
            for (i = 0; i != 3; ++i)
                w_u32(object + 8 + 4 * i, draft_gte_read(25 + i));
            b04_rotate_columns(object + 32, object + 32);
        }
        for (i = 0; i != 3; ++i)
            w_u32(0x1F800028u + 4 * i, r_u32(object + 8 + 4 * i) - r_u32(0x800BBFC4u + 4 * i));
        result = sub_8005CC48(0x800BBFDCu, 0x1F800028u, object + 64);
        if (cleanup_hint)
            *cleanup_hint = object + 64;
        if (geometry && visible)
        {
            depth = r_u32(object + 72);
            radius = r_u32(geometry + 16);
            result = depth - radius;
            if ((sint32)(depth + radius) >= 129)
            {
                result = (sint32)result < 20000;
                if (result)
                {
                    result = r_u16(object + 88);
                    if (result)
                    {
                        uint32 clip = sub_8001A694(object, radius) & 0xFFFFu;
                        result = once;
                        if (!clip)
                        {
                            if (once)
                            {
                                sub_8001B7A0(0);
                                once = 0;
                            }
                            w_u16(object + 88, r_u16(object + 88) | 2u);
                            for (i = 0; i != 5; ++i)
                                draft_gte_control(i, r_u32(0x800B7184u + 4 * i));
                            b04_rotate_columns(object + 32, 0x1F800000u);
                            for (i = 0; i != 5; ++i)
                                draft_gte_control(8 + i, r_u32(0x1F800000u + 4 * i));
                            for (i = 0; i != 5; ++i)
                                draft_gte_control(i, r_u32(0x800BBFDCu + 4 * i));
                            if (!r_u16(object + 84))
                            {
                                b04_rotate_columns(object + 32, 0x1F800000u);
                                for (i = 0; i != 5; ++i)
                                    draft_gte_control(i, r_u32(0x1F800000u + 4 * i));
                            }
                            uint32 normals = r_u32(geometry + 4);
                            sub_8005A7FC(r_u32(geometry), r_u32(geometry + 12), normals, r_u32(object + 164));
                            if (cleanup_hint)
                                *cleanup_hint = normals;
                        }
                    }
                }
            }
        }
        object = r_u32(object + 92);
    } while (object);
}

void sub_8001DEB0(uint32 object)
{
    FUNCTION_MARKER(0x8001DEB0, "SLES_007.30");
    render_unlit_mesh(object, 0);
}

void legend_render_unlit_for_region_check(uint32 object, uint32 *cleanup_hint)
{
    render_unlit_mesh(object, cleanup_hint);
}

void sub_800485D0(uint32 ordering)
{
    FUNCTION_MARKER(0x800485D0, "SLES_007.30");
    uint32 selected = r_u16(0x800717F8), bands, owner, level, height, offset = 0;
    uint32 top, length, scale, packet, tag;
    sint32 angle, span, y, start[3], end[3], i;
    if (selected == 0xFFFF)
        return;
    angle = r_u16(0x800BBFD4) & 0xFFF;
    bands = r_u32(0x800689A4 + 4 * selected);
    if (angle >= 0x801)
        angle = (sint16)(angle | 0xF000);
    angle = (angle >> 1) - (angle >> 2);
    if (angle < -96)
        angle = -96;
    if (angle >= 129)
        angle = 128;
    owner = r_u16(0x800BC0CC);
    level = owner == 0xFFFF ? 0 : r_u8(r_u32(0x80071704) + 14 * owner + 9);
    top = -angle - 96;
    length = r_u16(bands);
    height = r_u8(r_u32(0x80071A1C) + level);
    while ((uint16)length)
    {
        y = (sint16)top;
        span = (sint16)length;
        if (y >= (sint32)height)
            break;
        scale = r_u32(0x800718F4);
        for (i = 0; i != 3; ++i)
            start[i] = (sint16)((uint32)r_s16(bands + offset + 2 + 2 * i) * scale) >> 7;
        for (i = 0; i != 3; ++i)
            end[i] = (sint16)((uint32)r_s16(bands + offset + 8 + 2 * i) * scale) >> 7;
        if (y + span > 0)
        {
            if (y < 0)
            {
                sint32 skip = -y;
                /* Here span is positive and greater than skip */
                for (i = 0; i != 3; ++i)
                    start[i] += (end[i] - start[i]) * skip / span;
                length -= 0 - top;
                top = 0;
                y = 0;
                span = (sint16)length;
            }
            if ((sint32)height < y + span)
            {
                sint32 part = (sint16)(height - top);
                /* The clipping condition guarantees a positive span */
                for (i = 0; i != 3; ++i)
                    end[i] = start[i] + (end[i] - start[i]) * part / span;
                length = height - top;
            }
            if ((uint16)length)
            {
                packet = r_u32(0x80071680);
                w_u32(0x80071680, packet + 40);
                if (start[0] == end[0] && start[1] == end[1] && start[2] == end[2])
                {
                    w_u8(packet + 3, 3);
                    tag = r_u32(packet);
                    w_u8(packet + 7, 96);
                    w_u16(packet + 8, 0);
                    w_u16(packet + 10, top);
                    w_u16(packet + 12, 384);
                    w_u16(packet + 14, length);
                    for (i = 0; i != 3; ++i)
                        w_u8(packet + 4 + i, start[i]);
                }
                else
                {
                    w_u8(packet + 3, 8);
                    tag = r_u32(packet);
                    w_u8(packet + 7, 56);
                    w_u16(packet + 16, 384);
                    w_u16(packet + 8, 0);
                    w_u16(packet + 10, top);
                    w_u16(packet + 18, top);
                    w_u16(packet + 24, 0);
                    w_u16(packet + 26, top + length);
                    w_u16(packet + 32, 384);
                    w_u16(packet + 34, top + length);
                    for (i = 0; i != 3; ++i)
                        w_u8(packet + 4 + i, start[i]);
                    for (i = 0; i != 3; ++i)
                        w_u8(packet + 12 + i, start[i]);
                    for (i = 0; i != 3; ++i)
                        w_u8(packet + 20 + i, end[i]);
                    for (i = 0; i != 3; ++i)
                        w_u8(packet + 28 + i, end[i]);
                }
                w_u32(packet, (tag & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
                w_u32(ordering, (r_u32(ordering) & 0xFF000000) | (packet & 0xFFFFFF));
            }
        }
        offset = (offset + 14) & 0x1FFFF;
        top += length;
        length = r_u16(bands + offset);
    }
}

void sub_8003076C(void)
{
    FUNCTION_MARKER(0x8003076C, "SLES_007.30");
    uint32 counter = r_u16(0x80071744u), particles = r_u32(0x80071530u), packet, i, j, slot;
    uint32 camera_x, camera_z, angle_x, angle_z, page, total;
    sint32 fade = 64;
    if (!counter)
        return;
    if (counter == 1)
    {
        w_u16(0x80071A28u, sub_8004496C());
        sub_8004486C(1, r_u16(0x80071A28u), r_u8(0x80071998u), 1548, 16000, 512);
    }
    counter = r_u16(0x80071744u);
    if (counter < 64)
        fade = counter;
    total = r_u16(0x800718B0u);
    if ((sint32)total - 64 < (sint32)counter)
        fade = (sint32)total - (sint32)counter;
    counter = (uint16)(counter + 1);
    w_u16(0x80071744u, counter);
    if (fade >= 61 && r_u16(0x800715CCu) < 24)
    {
        sub_80023B78();
        sub_80023B78();
    }
    if (!(r_u16(0x80071744u) & 511u))
    {
        w_u16(0x8007155Cu, 170);
        w_u16(0x8007156Cu, 170);
        w_u16(0x8007158Cu, 170);
        w_u16(0x80071A50u, 8);
        sub_8004486C(1, sub_800448F4() & 0xFFFFu, 23, 1800, 16383, 512);
    }
    if (fade != 64)
        sub_8004486C(2, r_u16(0x80071A28u), 0, 0, (uint16)(fade * 200), 512);
    if (r_u16(0x80071744u) == r_u16(0x800718B0u))
    {
        counter = r_u16(0x80071A28u);
        w_u16(0x80071744u, 0);
        sub_800449A0(counter);
        sub_8004486C(4, r_u16(0x80071A28u), 0, 0, 0, 0);
    }
    camera_x = r_u32(0x800BC050u);
    camera_z = r_u32(0x800BC058u);
    w_u32(0x1F80002Cu, 0);
    w_u32(0x1F800028u, camera_x);
    w_u32(0x1F800030u, camera_z);
    sub_8005CC48(0x800AFE80u, 0x1F800028u, 0x1F800028u);
    camera_x = r_u32(0x1F800028u);
    w_u16(0x1F800022u, 0);
    w_u32(0x1F800028u, (sint32)camera_x >> 3);
    camera_z = r_u32(0x1F800030u);
    angle_z = r_u16(0x800BBFD8u);
    angle_x = r_u16(0x800BBFD4u);
    w_u32(0x1F800030u, (sint32)camera_z >> 3);
    w_u16(0x1F800024u, angle_z);
    w_u16(0x1F800020u, angle_x);
    sub_8005D138(0x1F800020u, 0x1F800000u);
    for (j = 0; j != 5; ++j)
        draft_gte_control(j, r_u32(0x1F800000u + 4 * j));
    packet = r_u32(0x80071680u);
    for (i = 0; i != 75; ++i, particles += 40, packet += 20)
    {
        uint32 color;
        w_u8(packet + 3, 4);
        w_u8(packet + 7, 34);
        draft_gte_control(5, r_u32(particles) - 256);
        draft_gte_control(6, r_u32(particles + 4) - 256);
        draft_gte_control(7, r_u32(particles + 8) + 256);
        for (j = 0; j != 6; ++j)
            draft_gte_data(j, r_u32(particles + 16 + 4 * j));
        draft_gte_command(0x280030u);
        color = 255u - (uint32)((sint32)r_u32(particles + 8) >> 1);
        if (color > (uint32)fade)
            color = fade;
        color >>= 1;
        w_u8(packet + 4, (uint8)color >> 1);
        w_u8(packet + 5, color);
        w_u8(packet + 6, color);
        w_u32(particles + 4, (r_u32(particles + 4) + 80u) & 511u);
        w_u32(particles + 8, (r_u32(particles + 8) - r_u32(0x1F800030u)) & 511u);
        w_u32(particles, (r_u32(particles) - r_u32(0x1F800028u)) & 511u);
        for (j = 0; j != 3; ++j)
            w_u32(packet + 8 + 4 * j, draft_gte_read(12 + j));
        slot = r_u32(0x8007184Cu) + 1024;
        w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(slot) & 0xFFFFFFu));
        w_u32(slot, (r_u32(slot) & 0xFF000000u) | (packet & 0xFFFFFFu));
    }
    page = r_u16(0x80071782u);
    w_u32(0x80071680u, packet + 40);
    sub_8005EEB8(packet, 1, 1, page, 0);
    slot = r_u32(0x8007184Cu) + 1024;
    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(slot) & 0xFFFFFFu));
    w_u32(slot, (r_u32(slot) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

uint32 sub_8002FC3C(void)
{
    FUNCTION_MARKER(0x8002FC3C, "SLES_007.30");
    uint32 particles = r_u32(0x80071530u), packet, i, j, uv[4], page, clut;
    uint32 camera_x, camera_y, camera_z, angle;
    sint32 brightness = (sint16)r_u16(0x8007188Cu), delta = (sint16)r_u16(0x800716E8u);
    if (!brightness && !delta)
        return 0;
    if (delta > 0)
    {
        w_u16(0x8007188Cu, brightness + delta);
        if ((sint16)(brightness + delta) >= 128)
        {
            w_u16(0x8007188Cu, 128);
            w_u16(0x800716E8u, 0);
        }
    }
    delta = (sint16)r_u16(0x800716E8u);
    if (delta < 0)
    {
        uint32 sum = r_u16(0x8007188Cu) + (uint32)delta;
        w_u16(0x8007188Cu, sum);
        if ((sint32)(sum << 16) <= 0)
        {
            w_u16(0x8007188Cu, 0);
            w_u16(0x800716E8u, 0);
        }
    }
    camera_x = (uint32)(sint32)r_s16(0x80071804u) + r_u32(0x800BC050u);
    camera_y = r_u32(0x800BC054u);
    camera_z = r_u32(0x800BC058u);
    w_u32(0x1F800028u, camera_x);
    w_u32(0x1F80002Cu, camera_y);
    w_u32(0x1F800030u, camera_z);
    sub_8005CC48(0x800AFE80u, 0x1F800028u, 0x1F800028u);
    w_u16(0x1F800022u, 0);
    w_u16(0x1F800020u, 0);
    camera_x = r_u32(0x1F800028u);
    camera_z = r_u32(0x1F800030u);
    w_u32(0x1F800028u, (sint32)camera_x >> 3);
    camera_y = r_u32(0x1F80002Cu);
    w_u32(0x1F800030u, (sint32)camera_z >> 4);
    angle = (r_u16(0x800719D0u) << 6) & 4095u;
    w_u32(0x1F80002Cu, (sint32)camera_y >> 3);
    w_u16(0x1F800024u, angle);
    sub_8005D138(0x1F800020u, 0x1F800000u);
    for (j = 0; j != 5; ++j)
        draft_gte_control(j, r_u32(0x1F800000u + 4 * j));
    clut = r_u16(0x800C1496u);
    page = r_u16(0x800C1494u) | r_u16(0x80071782u);
    uv[0] = r_u8(0x800C1498u);
    uv[1] = r_u8(0x800C149Au);
    uv[2] = uv[0] + r_u8(0x800C149Cu) - 1;
    uv[3] = uv[1] + r_u8(0x800C149Eu) - 1;
    packet = r_u32(0x80071680u);
    for (i = 0; i != 96; ++i, particles += 40)
    {
        sint32 difference;
        uint32 color, depth, slot;
        w_u8(packet + 3, 7);
        w_u8(packet + 7, 38);
        draft_gte_control(5, r_u32(particles) - 256);
        draft_gte_control(6, r_u32(particles + 4) - 256);
        draft_gte_control(7, 2 * r_u32(particles + 8) + 128);
        for (j = 0; j != 6; ++j)
            draft_gte_data(j, r_u32(particles + 16 + 4 * j));
        draft_gte_command(0x280030u);
        difference = (sint32)((uint32)brightness - (uint32)((sint32)r_u32(particles + 8) >> 2));
        color = difference < 0 ? 0 : (uint8)difference;
        color -= color >> 3;
        w_u8(packet + 4, color);
        w_u8(packet + 5, color);
        w_u8(packet + 6, color);
        camera_y = r_u32(particles + 4) + 1 + (i & 3);
        w_u32(particles + 4, camera_y);
        w_u32(particles + 4, (camera_y - r_u32(0x1F80002Cu)) & 511u);
        w_u32(particles + 8, (r_u32(particles + 8) - r_u32(0x1F800030u)) & 511u);
        camera_x = r_u32(0x1F800028u);
        w_u32(particles, (r_u32(particles) - (i & 3) - camera_x) & 511u);
        w_u16(packet + 14, clut);
        w_u16(packet + 22, page);
        w_u8(packet + 20, uv[2]);
        w_u8(packet + 28, uv[0]);
        w_u8(packet + 13, uv[1]);
        w_u8(packet + 21, uv[1]);
        w_u8(packet + 29, uv[3]);
        w_u8(packet + 12, uv[0]);
        depth = ((sint32)r_u32(particles + 8) >> 1) + 256;
        if ((sint32)depth < 2500)
        {
            for (j = 0; j != 3; ++j)
                w_u32(packet + 8 + 8 * j, draft_gte_read(12 + j));
            slot = r_u32(0x8007184Cu) + 4 * depth;
            w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(slot) & 0xFFFFFFu));
            w_u32(slot, (r_u32(slot) & 0xFF000000u) | (packet & 0xFFFFFFu));
            packet += 32;
        }
    }
    w_u32(0x80071680u, packet);
    return 0;
}

static void b04_read_local(void *destination, uint32 size)
{
    sub_8004DD18(draft_local_address(destination, size), size);
}

static void b04_remap_primitive(uint32 primitive, uint32 kind, const uint16 *textures, uint32 invalidate)
{
    uint32 flags = primitive + 3, texture, palette, previous, index;
    if (kind < 4)
    {
        switch (kind)
        {
            case 0:
                sub_80018E88(primitive);
                break;
            case 1:
                sub_80018E9C(primitive);
                break;
            case 2:
                sub_80018EB0(primitive);
                break;
            case 3:
                sub_80018EF4(primitive);
                break;
        }
        if (invalidate && (r_u8(flags) & 64))
        {
            static const uint32 offsets[4] = {7, 9, 15, 21};
            w_u16(flags + offsets[kind], 0xFFFFu);
        }
        w_u8(flags, r_u8(flags) & 63u);
        return;
    }
    previous = r_u16(flags + 7);
    index = previous & 31u;
    texture = textures ? textures[index] : r_u16(0u - 2146733792u + 2 * index);
    w_u16(flags + 7, r_u16(0u - 2146767244u + 2 * texture) | (invalidate ? previous & 192u : 0));
    if (r_u8(0u - 2146696692u + texture) != 2)
    {
        palette = r_u8(0u - 2146764952u + 40 * texture + r_u16(flags + 3));
        w_u16(flags + 3, r_u16(0u - 2146696668u + 2 * palette));
    }
    if (invalidate && (r_u8(flags) & 64))
        w_u16(flags + ((kind & 1) ? 21 : 19), 0xFFFFu);
    w_u8(flags, r_u8(flags) & (invalidate ? 60u : 252u));
    if (kind & 1)
        sub_80018F6C(primitive);
    else
        sub_80018F38(primitive);
    if (!invalidate)
        w_u8(flags, r_u8(flags) & 63u);
}

uint32 sub_8002B358(uint32 image)
{
    FUNCTION_MARKER(0x8002B358, "SLES_007.30");
    uint16 skip, count16;
    uint32 count, bytes, allocation, cursor, vertices, i, j, entry;
    uint32 result = sub_8004E0A0((uint16)image);
    static const uint32 stride[8] = {12, 16, 20, 28, 24, 28, 24, 28};
    static const uint32 fields[6] = {0u - 2147018496u, 0u - 2147018476u, 0u - 2147018480u, 0u - 2147018468u, 0u - 2147018532u, 0u - 2147018464u};
    if ((sint32)result < 0)
        return result;
    b04_read_local(&skip, 2);
    if (skip)
        sub_8004DE84(2u * skip);
    b04_read_local(&count, 4);
    allocation = sub_80011A98(4 * count);
    w_u32(0x80071924u, allocation);
    sub_8004DD18(allocation, 4 * count);
    b04_read_local(&bytes, 4);
    allocation = sub_80011A98(bytes);
    w_u32(0x800716A4u, allocation);
    sub_8004DD18(allocation, bytes);
    cursor = r_u32(0x800716A4u);
    w_u16(0x1F800020u, 0);
    w_u16(0x1F800022u, 0);
    w_u16(0x1F800024u, 2048);
    sub_8005D138(0x1F800020u, 0x1F800000u);
    sub_8005CF68(0x1F800000u);
    for (i = 0; i != count; ++i)
    {
        uint32 vertex_count = r_u32(cursor + 24);
        vertices = cursor + 28;
        for (j = 0; j != vertex_count; ++j, vertices += 8)
        {
            sub_8005CDA8(vertices, 0x1F800028u);
            w_u16(vertices, 0u - r_u32(0x1F800028u));
            w_u16(vertices + 2, r_u32(0x1F80002Cu));
            w_u16(vertices + 4, r_u32(0x1F800030u));
        }
        cursor = vertices;
        while (r_u32(cursor) != 8)
        {
            uint32 header = r_u32(cursor), kind = header & 7u, n = header >> 16;
            cursor += 4;
            for (j = 0; j != n; ++j, cursor += stride[kind])
                b04_remap_primitive(cursor, kind, 0, 1);
        }
        cursor += 4;
    }
    for (i = 0; i != 6; ++i)
        sub_8004DD18(fields[i], 4);
    sub_8004DD18(0x80071618u, 4);
    sub_8004DD18(0x80071644u, 4);
    bytes = 4 * r_u32(0x80071618u) * r_u32(0x80071644u);
    allocation = sub_80011A98(bytes);
    bytes = 4 * r_u32(0x80071618u) * r_u32(0x80071644u);
    w_u32(0x800719B8u, allocation);
    sub_8004DD18(allocation, bytes);
    b04_read_local(&bytes, 4);
    bytes *= 2;
    allocation = sub_80011A98(bytes);
    w_u32(0x800717CCu, allocation);
    sub_8004DD18(allocation, bytes);
    b04_read_local(&count16, 2);
    allocation = sub_80011A98(8u * count16);
    w_u32(0x800717B8u, allocation);
    sub_8004DD18(allocation, 8u * count16);
    allocation = r_u32(0x800717B8u);
    for (i = 0; i != count16; ++i)
    {
        entry = allocation + 8 * i;
        sub_8005CDA8(entry, 0x1F800028u);
        w_u16(entry, 0u - 4 * r_u32(0x1F800028u));
        w_u16(entry + 2, 4 * r_u32(0x1F80002Cu));
        w_u16(entry + 4, 4 * r_u32(0x1F800030u));
    }
    sub_8004E20C();
    w_u32(0x80071580u, (uint32)-1000000);
    return (uint32)-1000000;
}

uint32 sub_80019BD4(uint32 image, uint32 slot, uint32 xscale, uint32 yscale, uint32 zscale, uint32 mode)
{
    FUNCTION_MARKER(0x80019BD4, "SLES_007.30");
    uint16 textures[64], texture_count, unexpected, vertex_count, normal_count, ignored;
    uint32 record = 0x800B0120u + 56 * (uint16)slot, vertices, normals = 0, bytes, primitives, cursor, result, i, j, radius = 0;
    static const uint32 stride[8] = {12, 16, 20, 28, 24, 28, 24, 28};
    uint32 scales[3] = {xscale, yscale, zscale};
    mode = (uint16)mode;
    result = r_u32(record + 12);
    if (result)
        return result;
    result = sub_8004E0A0((uint16)image);
    if ((sint32)result < 0)
        return result;
    b04_read_local(&texture_count, 2);
    /* Reject headers beyond the original local table */
    if (texture_count > 64)
        abort();
    if (texture_count)
        b04_read_local(textures, 2u * texture_count);
    result = sub_8004DD18(draft_local_address(&unexpected, sizeof(unexpected)), 2);
    if (unexpected)
    {
        sub_8004E20C();
        return result;
    }
    for (i = 0; i != texture_count; ++i)
        textures[i] = sub_800127C8(textures[i], 0xFFFFu);
    b04_read_local(&vertex_count, 2);
    vertices = sub_80011A98(8u * vertex_count);
    if (!vertices)
    {
        sub_8004E20C();
        return 0;
    }
    w_u16(0x1F800020u, 0);
    w_u16(0x1F800022u, 0);
    w_u16(0x1F800024u, 2048);
    sub_8005D138(0x1F800020u, 0x1F800000u);
    sub_8005CF68(0x1F800000u);
    sub_8004DD18(vertices, 8u * vertex_count);
    for (i = 0; i != vertex_count; ++i)
    {
        uint32 vertex = vertices + 8 * i;
        sint32 products[3], magnitude;
        sub_8005CDA8(vertex, 0x1F800028u);
        for (j = 0; j != 3; ++j)
            products[j] = (sint32)(scales[j] * r_u32(0x1F800028 + 4 * j));
        for (j = 0; j != 3; ++j)
            w_u32(0x1F800028 + 4 * j, products[j]);
        for (j = 0; j != 3; ++j)
            w_u32(0x1F800028 + 4 * j, products[j] / 128);
        w_u16(vertex, 0u - r_u16(0x1F800028));
        w_u16(vertex + 2, r_u16(0x1F80002C));
        w_u16(vertex + 4, r_u16(0x1F800030));
        for (j = 0; j != 3; ++j)
        {
            sint32 component = r_s16(vertex + 2 * j);
            magnitude = component < 0 ? -component : component;
            if (radius < (uint32)magnitude)
                radius = magnitude;
        }
    }
    b04_read_local(&normal_count, 2);
    if (mode)
    {
        normals = sub_80011A98(8u * normal_count);
        sub_8004DD18(normals, 8u * normal_count);
        for (i = 0; i != normal_count; ++i)
        {
            uint32 normal = normals + 8 * i;
            sub_8005CDA8(normal, 0x1F800028u);
            w_u16(normal, 0u - 4 * r_u32(0x1F800028u));
            w_u16(normal + 2, 4 * r_u32(0x1F80002Cu));
            w_u16(normal + 4, 4 * r_u32(0x1F800030u));
        }
    }
    else if ((uint16)(8u * normal_count))
        sub_8004DE84((uint16)(8u * normal_count));
    b04_read_local(&ignored, 2);
    b04_read_local(&bytes, 4);
    primitives = sub_80011A98(bytes);
    sub_8004DD18(primitives, bytes);
    sub_8004E20C();
    w_u32(record, vertices);
    w_u32(record + 4, normals);
    w_u32(record + 12, primitives);
    w_u32(record + 16, radius);
    w_u16(record + 52, 0);
    w_u32(record + 8, vertex_count);
    cursor = primitives;
    while (r_u32(cursor) != 8)
    {
        uint32 header = r_u32(cursor), kind = header & 7u, count = header >> 16;
        cursor += 4;
        for (i = 0; i != count; ++i, cursor += stride[kind])
            b04_remap_primitive(cursor, kind, textures, 0);
    }
    return (uint16)mode == 2 ? sub_80019000((uint16)slot) : 2;
}

uint32 sub_8004AD78(void)
{
    FUNCTION_MARKER(0x8004AD78, "SLES_007.30");
    static const uint32 addresses[] = {0x800BF928, 0x800BF92A, 0x800BF92C, 0x800BF92E, 0x800AEA94, 0x800AEA8C, 0x800AEA92, 0x800AEA9C, 0x800AEA9A, 0x800AEA8E, 0x800AEA90, 0x800BF938, 0x800AEA9E, 0x800BF93A, 0x800AEAA0, 0x800BF93C, 0x800AEAA2, 0x800BF93E};
    static const uint16 values[] = {1200, 1200, 1200, 1200, 11, 7, 7, 7, 65, 8, 8, 1000, 21, 800, 8, 1000, 21, 800};
    static const uint32 locations[] = {0x800AFB1C, 0x800AFB1A, 0x800AFB18, 0x800AFB24, 0x800AFB22, 0x800AFB20, 0x800AFB4C, 0x800AFB4A, 0x800AFB48, 0x800AFB3C, 0x800AFB3A, 0x800AFB38, 0x800AFB44, 0x800AFB42, 0x800AFB40, 0x800AFB54, 0x800AFB52, 0x800AFB50};
    static const uint16 slots[] = {82, 84, 83, 85, 86, 87, 88, 89, 90, 91, 92};
    uint32 i;
    sub_800456A8(1, 700);
    for (i = 0; i != 18; ++i)
        w_u16(addresses[i], values[i]);
    sub_8001EE9C();
    for (i = 0; i != 18; ++i)
        w_u16(locations[i], i < 6 ? 300 : 200);
    sub_8001EEE8(90, 93, 89, 67, 360, 360, 360, 1, 2);
    for (i = 0; i != 11; ++i)
        sub_80019BD4(108 + i, slots[i], 360, 360, 360, 2);

    sub_8001F44C(119, 0, 67, 400, 400, 400);
    sub_8001F44C(120, 1, 69, 400, 400, 400);
    sub_80019648(82, 300, 300, 300);
    sub_80019648(84, 120, 120, 120);
    sub_80019648(83, 120, 120, 120);
    sub_80019648(85, 120, 120, 120);
    sub_80019648(87, 300, 300, 100);
    sub_80019648(88, 100, 100, 100);
    sub_80019648(89, 200, 200, 200);
    sub_80019648(90, 200, 200, 200);
    sub_80019648(91, 100, 100, 100);
    return sub_80019648(86, 100, 100, 100);
}
