#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdlib.h>

/* Unverified draft C; integration deferred */
/* TODO: Missing external boundaries require fail-fast during integration */
extern uint32 sub_80060CC8(uint32 x, uint32 y);
extern uint32 sub_8005E290(uint32 rectangle, uint32 source);
extern uint32 sub_8005DFE4(uint32 mode);
extern uint32 sub_8005DC2C(uint32 environment, uint32 x, uint32 y, uint32 width, uint32 height);
extern uint32 sub_8005E814(uint32 environment);
extern uint32 sub_800678A8(uint32 destination, uint32 source, uint32 size);
extern uint32 sub_80067908(uint32 mode);
extern uint32 sub_80067F98(uint32 mode);

extern uint32 sub_80068318(uint32 table);
extern uint32 sub_800634A8(uint32 buffer, uint32 size);
extern uint32 sub_80066B08(uint32 mode, uint32 start, uint32 end, uint32 callback1, uint32 callback2);
extern uint32 sub_8005B278(uint32 frames);
extern uint32 sub_8005CC48(uint32 matrix, uint32 input, uint32 output);
extern uint32 sub_8005EEB8(uint32 packet, uint32 enabled, uint32 dither, uint32 page, uint32 window);
extern void draft_gte_control(uint32 index, uint32 value);
extern void draft_gte_data(uint32 index, uint32 value);
extern void draft_gte_command(uint32 opcode);
extern uint32 draft_gte_read(uint32 index);
extern void nullsub_2(void);

uint32 sub_800130FC(uint32 format, sint32 mode, uint32 data)
{
    FUNCTION_MARKER(0x800130FC, "SLES_007.30");
    uint8 occupied[10][24] = {{0}};
    PSX_RECT rectangle;
    uint32 x, y, slot, i, j, chosen_x = 0, chosen_y = 0, handle, width;
    format = (uint16)format;
    mode = (uint16)mode;
    for (slot = 0; slot < r_u16(0x800716B4); ++slot)
    {
        sub_80011DC0(r_u16(0x800C0224 + 2 * slot), draft_local_address(&x, sizeof(x)), draft_local_address(&y, sizeof(y)));
        y -= 502;
        x /= 16;
        uint32 length = r_u8(0x800BF4EC + slot) ? 16 : 1;
        /* Registered CLUTs come from the two bounded palette allocators */
        if (y >= 10 || x >= 24 || length > 24 - x)
            abort();
        for (j = 0; j < length; ++j)
            occupied[y][x + j] = 1;
    }
    if (r_u16(0x800716B4) == 240)
        return 0;
    for (i = 0; i < 10; ++i)
    {
        if (format == 1)
        {
            uint32 empty = 0;
            for (j = 0; j < 16; ++j)
                if (!occupied[i][j])
                    ++empty;
            if (empty == 16 && !chosen_y)
            {
                chosen_y = i + 502;
                chosen_x = 0;
            }
        }
        else
        {
            for (j = 0; j < 24; ++j)
                if (!occupied[i][j] && !chosen_y)
                {
                    chosen_y = i + 502;
                    chosen_x = 16 * j;
                }
        }
    }
    if (!chosen_y)
        return 0;
    handle = sub_80060CC8(chosen_x, chosen_y);
    slot = r_u16(0x800716B4);
    w_u16(0x800AF1F4 + 2 * slot, 0xFFFF);
    w_u8(0x800BF4EC + slot, format);
    w_u16(0x800C0224 + 2 * r_u16(0x800716B4), handle);
    width = format ? 256 : 16;
    rectangle.x = chosen_x;
    rectangle.y = chosen_y;
    rectangle.w = width;
    rectangle.h = 1;
    if (!mode)
        for (i = 0; i < width; ++i)
            w_u16(data + 2 * i, r_u16(data + 2 * i) | 0x8000);
    sub_8005E290(draft_local_address(&rectangle, sizeof(rectangle)), data);
    sub_8005DFE4(0);
    slot = r_u16(0x800716B4);
    w_u16(0x800716B4, slot + 1);
    return slot;
}

#if 0 /* Replaced card or fullscreen I/O */
uint32 sub_8005A044(uint32 a1)
{
    uint32 x = r_u16(a1 + 10u), y = r_u16(a1 + 12u), width = r_u16(a1 + 14u), height = r_u16(a1 + 16u);
    uint32 display_width = r_u16(a1 + 8u), bytes, i;
    w_u16(0x80071A58u, r_u16(a1 + 4u));
    w_u16(0x80071A5Au, display_width);
    w_u16(0x80071A5Cu, x);
    w_u16(0x80071A5Eu, y);
    w_u16(0x80071A60u, width);
    w_u16(0x80071A62u, height);
    w_u32(0x80071A64u, r_u32(a1 + 20u));
    w_u16(0x80071A68u, r_u16(a1 + 28u));
    w_u32(0x80071A6Cu, 0);
    for (i = 0; i < 5u; ++i)
        w_u16(0x80071A88u + 2u * i, 0);
    sub_8005DC2C(0x80071AA4u, 0, 256, (uint32)(sint32)(sint16)display_width, 256);
    sub_8005DC2C(0x80071AB8u, 0, 0, (uint32)(sint32)(sint16)display_width, 256);
    w_u16(0x80071AACu, 0);
    w_u16(0x80071AAEu, 18);
    w_u16(0x80071AB0u, 0);
    w_u16(0x80071AB2u, 256);
    w_u16(0x80071AC0u, 0);
    w_u16(0x80071AC2u, 18);
    w_u16(0x80071AC4u, 0);
    w_u16(0x80071AC6u, 256);
    w_u8(0x80071AC9u, (sint16)r_u16(a1 + 4u) == 1);
    w_u8(0x80071AB5u, r_u8(0x80071AC9u));
    sub_80013894();
    sub_8005B278(0);
    sub_8005E814(0x80071AA4u + 20u * r_u16(0x80071A8Cu));
    w_u16(0x80071A70u, sub_8005A7A0(x));
    w_u16(0x80071A72u, y);
    w_u16(0x80071A74u, sub_8005A7A0(width));
    w_u16(0x80071A76u, height);
    w_u16(0x80071A78u, sub_8005A7A0(x));
    w_u16(0x80071A7Au, y + 256u);
    w_u16(0x80071A7Cu, sub_8005A7A0(width));
    w_u16(0x80071A7Eu, height);
    sub_800678A8(0x80071A80u, 0x80071A70u + (uint32)((sint32)(r_u16(0x80071A8Cu) << 16) >> 13), 8);
    w_u16(0x80071A84u, sub_8005A7A0(16));
    bytes = r_u32(a1 + 24u);
    if (!bytes)
        bytes = 132096u;
    w_u32(0x80071A94u, sub_80011A98(bytes));
    w_u32(0x80071A98u, sub_80011A98(bytes));
    bytes = r_u16(0x80071A58u) ? (uint32)((sint32)(sint16)height * 48) : (uint32)((sint32)(height << 16) >> 11);
    w_u32(0x80071A9Cu, sub_80011A98(bytes));
    w_u32(0x80071AA0u, sub_80011A98(bytes));
    sub_80067908(0);
    sub_80067F98(0);
    sub_80067BA4(sub_80059EE4);
    w_u32(0x80071534u, sub_80011A98(0x20000u));
    w_u32(0x80071538u, sub_80011A98(69632));
    sub_80068318(r_u32(0x80071538u));
    sub_800634A8(r_u32(0x80071534u), 64);
    return sub_80066B08((uint32)(sint32)(sint16)r_u16(0x80071A58u), 0, 0xFFFFFFFFu, 0, 0);
}
#endif

uint32 sub_80045EF4(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80045EF4, "SLES_007.30");
    uint32 first_index = r_u16(a1), points = r_u32(0x80071934);
    uint32 point = points + 12 * first_index, top_z = r_u32(point + 8);
    uint32 remaining = top_z - a3, other_remaining = remaining;
    uint32 left_x, right_x, left_y, right_y, left_z = top_z, right_z = top_z;
    uint32 index, next, next_z, span, product, divisor, step_x, step_y;
    if ((sint32)remaining < 0)
        return (uint32)-1000000;
    left_x = r_u32(point);
    left_y = r_u32(point + 4);
    right_x = left_x;
    right_y = left_y;
    index = 3;
    while (remaining)
    {
        next = points + 12 * r_u16(a1 + 2 * index);
        next_z = r_u32(next + 8);
        span = left_z - next_z;
        if ((sint32)span < 0)
            return (uint32)-1000000;
        if ((sint32)span >= (sint32)remaining)
        {
            product = (r_u32(next) - left_x) * remaining;
            /* Span is positive here because it is at least the nonzero remainder */
            step_x = (sint32)product / (sint32)span;
            product = (r_u32(next + 4) - left_y) * remaining;
            step_y = (sint32)product / (sint32)span;
            remaining = 0;
            left_x += step_x;
            left_y += step_y;
        }
        else
        {
            remaining -= span;
            left_x = r_u32(next);
            left_y = r_u32(next + 4);
            left_z = next_z;
            if (!index)
                return (uint32)-1000000;
            --index;
        }
    }
    index = 1;
    if (other_remaining)
        points = r_u32(0x80071934);
    while (other_remaining)
    {
        next = points + 12 * r_u16(a1 + 2 * index);
        next_z = r_u32(next + 8);
        span = right_z - next_z;
        if ((sint32)span < 0)
            return (uint32)-1000000;
        if ((sint32)span >= (sint32)other_remaining)
        {
            product = (r_u32(next) - right_x) * other_remaining;
            /* Span is positive here because it is at least the nonzero remainder */
            step_x = (sint32)product / (sint32)span;
            product = (r_u32(next + 4) - right_y) * other_remaining;
            step_y = (sint32)product / (sint32)span;
            other_remaining = 0;
            right_x += step_x;
            right_y += step_y;
        }
        else
        {
            other_remaining -= span;
            right_x = r_u32(next);
            right_y = r_u32(next + 4);
            right_z = next_z;
            if (index == 3)
                return (uint32)-1000000;
            ++index;
        }
    }
    if ((sint32)left_x < (sint32)right_x)
    {
        if ((sint32)a2 < (sint32)left_x || (sint32)a2 > (sint32)right_x)
            return (uint32)-1000000;
        divisor = right_x - left_x;
        if (!divisor)
            return left_y;
        product = (right_y - left_y) * (a2 - left_x);
        if (divisor == 0xFFFFFFFF && product == 0x80000000)
            abort(); /* Original BREAK 6 */
        return left_y + (sint32)product / (sint32)divisor;
    }
    if ((sint32)a2 > (sint32)left_x || (sint32)a2 < (sint32)right_x)
        return (uint32)-1000000;
    divisor = left_x - right_x;
    if (!divisor)
        return left_y;
    product = (left_y - right_y) * (a2 - right_x);
    if (divisor == 0xFFFFFFFF && product == 0x80000000)
        abort(); /* Original BREAK 6 */
    return right_y + (sint32)product / (sint32)divisor;
}

uint32 sub_80017C8C(uint32 position, uint32 texture, uint32 near_depth, uint32 far_depth, uint32 shade)
{
    FUNCTION_MARKER(0x80017C8Cu, "SLES_007.30");
    uint32 depth, result, entry, packet, projected, bucket, tag, state, texture_page, i;
    w_u32(0x1F800030u, r_u32(position + 8u) - r_u32(0x800BBFCCu));
    w_u32(0x1F800028u, r_u32(position) - r_u32(0x800BBFC4u));
    w_u32(0x1F80002Cu, r_u32(position + 4u) - r_u32(0x800BBFC8u));
    sub_8005CC48(0x800BBFDCu, 0x1F800028u, 0x1F800028u);
    depth = r_u32(0x1F800030u);
    result = (sint32)depth < (sint32)near_depth;
    if (depth > 39999u)
        return result;
    result = (sint32)depth < (sint32)far_depth;
    if ((sint32)depth < (sint32)near_depth || (sint32)depth >= (sint32)far_depth)
        return result;
    result = r_u32(0x1F800028u) + 20000u > 40000u;
    if (result)
        return result;
    result = (sint32)depth < 32;
    if (r_u32(0x1F80002Cu) + 20000u > 40000u)
        return result;
    if ((sint32)depth < 32)
        w_u32(0x1F800030u, 32);
    entry = 0x800C0564u + 16u * (uint16)texture;
    draft_gte_control(5, 0);
    draft_gte_control(6, 0);
    draft_gte_control(7, 0);
    draft_gte_control(1, 0);
    draft_gte_control(3, 0);
    draft_gte_control(0, 4096);
    draft_gte_control(2, 4096);
    draft_gte_control(4, 4096);
    packet = r_u32(0x80071680u);
    w_u32(0x80071680u, packet + 40u);
    w_u16(0x1F800020u, r_u32(0x1F800028u));
    w_u16(0x1F800022u, r_u32(0x1F80002Cu));
    w_u16(0x1F800024u, r_u32(0x1F800030u));
    draft_gte_data(0, r_u32(0x1F800020u));
    draft_gte_data(1, r_u32(0x1F800024u));
    draft_gte_command(0x180001u);
    w_u8(packet + 3u, 4);
    w_u8(packet + 7u, 100);
    for (i = 0; i < 3u; ++i)
        w_u8(packet + 4u + i, shade);
    projected = draft_gte_read(14);
    w_u32(packet + 8u, projected);
    w_u16(packet + 8u, r_u16(packet + 8u) - r_u16(entry + 12u));
    w_u16(packet + 10u, r_u16(packet + 10u) - r_u16(entry + 14u));
    w_u8(packet + 12u, r_u8(entry + 4u));
    w_u8(packet + 13u, r_u8(entry + 6u));
    w_u16(packet + 16u, r_u16(entry + 8u) - 1u);
    w_u16(packet + 18u, r_u16(entry + 10u) - 1u);
    w_u16(packet + 14u, r_u16(entry + 2u));
    bucket = (uint32)(r_s16(0x1F800024u) >> 4);
    result = bucket - 16u < 2484u;
    if (!result)
        return result;
    tag = r_u32(0x8007184Cu) + 4u * bucket;
    state = r_u32(0x80071680u);
    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(tag) & 0xFFFFFFu));
    w_u32(tag, (r_u32(tag) & 0xFF000000u) | (packet & 0xFFFFFFu));
    w_u32(0x80071680u, state + 40u);
    /* The original call stores a null texture window in its fifth argument */
    texture_page = r_u16(entry);
    sub_8005EEB8(state, 1, 1, texture_page, 0);
    tag = r_u32(0x8007184Cu) + 4u * bucket;
    w_u32(state, (r_u32(state) & 0xFF000000u) | (r_u32(tag) & 0xFFFFFFu));
    result = (r_u32(tag) & 0xFF000000u) | (state & 0xFFFFFFu);
    w_u32(tag, result);
    return result;
}

uint32 sub_8004B930(uint32 a1)
{
    FUNCTION_MARKER(0x8004B930, "SLES_007.30");
    static const uint32 early[] = {0x800719D0, 0x800715E8, 0x8007156C, 0x8007155C, 0x8007158C};
    static const uint32 zero[] = {0x80071654, 0x800716C4, 0x80071724, 0x800716BC, 0x80071778, 0x80071820, 0x8007172C, 0x8007199C, 0x8007171C, 0x800718D4, 0x80071904, 0x80071558, 0x800717F4, 0x80071808, 0x800717AC, 0x80071744, 0x800715CC, 0x8007188C, 0x800716E8, 0x8007196C, 0x800717A8, 0x80071804, 0x80071678, 0x80071710, 0x80071A48, 0x80071684, 0x800715BC};
    uint32 i, value[3];
    sub_80031154();
    sub_80032DFC();
    sub_80044800();
    sub_80052B94(0x800AFEC0, (uint16)a1, 37);
    sub_80052B94(0x800AFFE0, (uint16)a1 + 1, 37);
    w_u32(0x80071A3C, sub_80011A98(128));
    w_u16(0x80071798, 64);
    w_u32(0x80071A1C, sub_80011A98(256));
    for (i = 0; i < sizeof(early) / sizeof(early[0]); ++i)
        w_u16(early[i], 0);
    w_u16(0x80071A50, 8);
    w_u16(0x8007198C, 0);
    w_u16(0x800719FC, 0);
    w_u16(0x80071750, 0);
    w_u16(0x80071828, 0);
    sub_8004B87C();
    sub_80020124();
    for (i = 0; i < 3; ++i)
        value[i] = r_u32(0x800AFEC0 + 4 * i);
    for (i = 0; i < 3; ++i)
        w_u32(0x800BBFC4 + 4 * i, value[i]);
    w_u32(0x800BBFD0, r_u32(0x800AFECC));
    for (i = 0; i < 3; ++i)
        value[i] = r_u32(0x800AFEC0 + 4 * i);
    for (i = 0; i < 3; ++i)
        w_u32(0x800BC0A4 + 4 * i, value[i]);
    w_u32(0x800BC0B0, r_u32(0x800AFECC));
    sub_8002043C(768, 8, 0);
    sub_8002046C(768, 8, 0);
    w_u8(0x800715E4, 1);
    w_u16(0x80071800, 600);
    w_u32(0x800BD1F4, 0);
    w_u32(0x800BD1FC, 0);
    w_u32(0x800BD1F8, 0);
    w_u32(0x80071A08, 0);
    w_u16(zero[0], 0);
    w_u8(0x800716EC, 0);
    for (i = 1; i < sizeof(zero) / sizeof(zero[0]); ++i)
        w_u16(zero[i], 0);
    w_u16(0x80071810, 1);
    w_u16(0x80071930, 0);
    w_u16(0x800717C4, 0);
    w_u16(0x80071A34, 0xFFFF);
    w_u8(0x80071760, 0);
    for (i = 0; i < 16; ++i)
    {
        w_u8(0x800C9D68 + i, 0);
        w_u16(0x800BEE88 + 18 * i, 0xFFFF);
    }
    w_u16(0x8007182C, 0);
    w_u16(0x8007176C, 0);
    w_u16(0x800719E4, 0);
    w_u16(0x80071A38, 0);
    w_u16(0x800715C8, 0);
    return 0;
}

uint32 sub_800129E8(void)
{
    FUNCTION_MARKER(0x800129E8u, "SLES_007.30");
    PSX_RECT rectangle;
    uint32 bitmap = sub_80011A98(128), slots = sub_80011A98(2048), i, id, offset = 0, file_offset, format, x, y, bytes;
    uint32 buffer;
    for (i = 0; i < 64u; ++i)
        w_u16(bitmap + 2u * i, 0);
    for (i = r_u16(0x80071600u); i < r_u16(0x80071720u); ++i)
    {
        id = r_u16(0x800AF684u + 2u * i);
        if (id == 0xFFFFu)
            continue;
        w_u16(slots + 2u * id, i);
        w_u16(bitmap + 2u * (id >> 4), r_u16(bitmap + 2u * (id >> 4)) | (1u << (id & 15u)));
    }
    sub_8004E0A0(796);
    for (id = 0; id < 1024u; ++id)
    {
        if (!(r_u16(bitmap + 2u * (id >> 4)) & (1u << (id & 15u))))
            continue;
        file_offset = r_u32(r_u32(0x80071650u) + 4u * id);
        format = r_u16(r_u32(r_u32(0x80071970u) + 4u * id));
        sub_8004DE84(file_offset - offset);
        sub_80012780(r_u8(0x800C04F4u + r_u16(slots + 2u * id)), &x, &y);
        offset = file_offset;
        rectangle.x = (sint16)x;
        rectangle.y = (sint16)y;
        rectangle.h = 256;
        if (format <= 2u)
        {
            bytes = 0x8000u << format;
            buffer = sub_80011A98(bytes);
            sub_8004DD18(buffer, bytes);
            offset = file_offset + bytes;
            rectangle.w = (sint16)(64u << format);
            if (!format)
                sub_800129B4(buffer);
        }
        else
        {
            /* Accepted texture metadata contains only formats zero and one */
            abort();
        }
        sub_8005E290(draft_local_address(&rectangle, sizeof(rectangle)), buffer);
        sub_8005DFE4(0);
        sub_80011AF8(buffer);
    }
    nullsub_2();
    sub_80011AF8(slots);
    return sub_80011AF8(bitmap);
}
