#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdlib.h>

/* Unverified draft C; integration deferred */
/* TODO: Missing external boundaries require fail-fast during integration */
extern uint32 sub_80038B08(uint32 node);
extern uint32 sub_800539C0(uint32 actor, uint32 bone);
extern void draft_gte_control(uint32 index, uint32 value);
extern void draft_gte_data(uint32 index, uint32 value);
extern void draft_gte_command(uint32 opcode);
extern uint32 draft_gte_read(uint32 index);

uint32 sub_80032FD0(uint32 node)
{
    FUNCTION_MARKER(0x80032FD0, "SLES_007.30");
    uint32 previous = r_u32(node), next = r_u32(node + 4u), free_head, result;
    if (previous)
        w_u32(previous + 4u, next);
    else
        w_u32(0x80071868u, next);
    if (next)
        w_u32(next, previous);
    free_head = r_u32(0x80071670u);
    result = r_u16(0x800718F0u) - 1u;
    w_u32(0x80071670u, node);
    w_u32(node + 4u, free_head);
    w_u16(0x800718F0u, result);
    return result;
}

uint32 sub_80034A2C(uint32 node)
{
    FUNCTION_MARKER(0x80034A2C, "SLES_007.30");
    uint32 direction = r_u16(node + 46u), texture, position[4], i, result;
    w_u32(node + 16u, r_u32(node + 16u) + 120u);
    if (direction == 0u)
    {
        texture = 200u;
        w_u16(node + 32u, r_u16(node + 32u) + 122u);
    }
    else if (direction == 1u)
    {
        texture = 201u;
        w_u16(node + 32u, r_u16(node + 32u) - 130u);
    }
    else if (direction < 4u)
    {
        texture = 202u;
        w_u16(node + 30u, r_u16(node + 30u) + 80u);
    }
    for (i = 0; i < 4u; ++i)
        position[i] = r_u32(node + 12u + 4u * i);
    if ((sint32)r_u32(node + 16u) < (sint32)r_u32(node + 36u))
    {
        /* Type 55 constructors restrict direction to 0..3 */
        if (direction >= 4u)
            abort();
        result = (uint16)sub_80016F80(draft_local_address(position, sizeof(position)), texture, 5u, node + 28u);
        if (result)
            return result;
    }
    i = r_u32(node + 40u);
    w_u16(i, r_u16(i) - 1u);
    return sub_80032FD0(node);
}

uint32 sub_8003F008(void)
{
    FUNCTION_MARKER(0x8003F008, "SLES_007.30");
    uint32 count, source, destination, copy[4], i, node, next, result;
    w_u16(0x800AFFA8, r_u16(0x800AFFA8) & 1);
    w_u16(0x800B00C8, r_u16(0x800B00C8) & 1);
    w_u16(0x800AFFAA, r_u16(0x800AFFAA) >> 8);
    w_u16(0x800B00CA, r_u16(0x800B00CA) >> 8);
    w_u16(0x80071584, r_u16(0x80071778));
    while (r_u16(0x80071778))
    {
        count = (uint16)(r_u16(0x80071778) - 1);
        w_u16(0x80071778, count);
        source = 0x800C0404 + 28 * count;
        destination = 0x800BC0D4 + 28 * count;
        for (i = 0; i < 4; ++i)
            copy[i] = r_u32(source + 4 * i);
        for (i = 0; i < 4; ++i)
            w_u32(destination + 4 * i, copy[i]);
        for (i = 0; i < 3; ++i)
            copy[i] = r_u32(source + 16 + 4 * i);
        for (i = 0; i < 3; ++i)
            w_u32(destination + 16 + 4 * i, copy[i]);
    }
    node = r_u32(0x80071868);
    w_u16(0x80071778, 0);
    w_u32(0x80071648, 0);
    w_u32(0x8007164C, 0);
    w_u32(0x800C5D24, 1000000);
    w_u32(0x800C5D44, 1000000);
    w_u32(0x80071620, 0);
    w_u32(0x80071624, 0);
    w_u32(0x800C1B54, 1000000);
    w_u32(0x800C1B74, 1000000);
    w_u16(0x80071A02, 0);
    w_u16(0x80071A00, 0);
    w_u8(0x80071760, 0);
    while (node)
    {
        next = r_u32(node + 4);
        switch (r_u32(node + 8))
        {
            case 0:
                sub_8003302C(node);
                break;
            case 1:
                sub_80033104(node);
                break;
            case 4:
                sub_80033308(node);
                break;
            case 5:
                sub_80033700(node);
                break;
            case 6:
                sub_8003405C(node);
                break;
            case 7:
                sub_800346B0(node);
                break;
            case 8:
                sub_800347A4(node);
                break;
            case 9:
                sub_80034890(node);
                break;
            case 10:
                sub_80034D48(node);
                break;
            case 11:
                sub_80035724(node);
                break;
            case 12:
                sub_800357B8(node);
                break;
            case 13:
                sub_80041528(node);
                break;
            case 14:
                sub_80034B4C(node);
                break;
            case 15:
                sub_80035D90(node);
                break;
            case 16:
                sub_800360E8(node);
                break;
            case 17:
                sub_8003675C(node);
                break;
            case 18:
                sub_8003681C(node);
                break;
            case 19:
                sub_80036C7C(node);
                break;
            case 20:
                sub_80036DB4(node);
                break;
            case 21:
                sub_800376F0(node);
                break;
            case 22:
                sub_80037B80(node);
                break;
            case 23:
                sub_80037E0C(node);
                break;
            case 24:
                sub_800384B8(node);
                break;
            case 25:
                sub_80038718(node);
                break;
            case 26:
                sub_80038760(node);
                break;
            case 27:
                sub_80038B08(node);
                break;
            case 28:
                sub_80038E20(node);
                break;
            case 29:
                sub_800395B8(node);
                break;
            case 30:
                sub_800398F0(node);
                break;
            case 31:
                sub_800399C0(node);
                break;
            case 32:
                sub_80035AB4(node);
                break;
            case 33:
                sub_80038BC4(node);
                break;
            case 34:
                sub_80036AC8(node);
                break;
            case 35:
                sub_80039E24(node);
                break;
            case 36:
                sub_800353C8(node);
                break;
            case 37:
                sub_80039F40(node);
                break;
            case 38:
                sub_8003A194(node);
                break;
            case 39:
                sub_8003A4D8(node);
                break;
            case 40:
                sub_8003A684(node);
                break;
            case 41:
                sub_8003A9BC(node);
                break;
            case 42:
                sub_8003AC24(node);
                break;
            case 43:
                sub_8003AEE4(node);
                break;
            case 44:
                sub_8003AF78(node);
                break;
            case 45:
                sub_8003B4BC(node);
                break;
            case 46:
                sub_8003B900(node);
                break;
            case 47:
                sub_8003BA20(node);
                break;
            case 48:
                sub_8003C070(node);
                break;
            case 49:
                sub_8003C434(node);
                break;
            case 50:
                sub_8003C7F4(node);
                break;
            case 51:
                sub_8003CB64(node);
                break;
            case 52:
            case 63:
                sub_8003D16C(node);
                break;
            case 53:
                sub_8003CFF0(node);
                break;
            case 54:
                sub_8003D660(node);
                break;
            case 55:
                sub_80034A2C(node);
                break;
            case 56:
                sub_8003E2E8(node);
                break;
            case 57:
                sub_8003E6BC(node);
                break;
            case 58:
                sub_8003E924(node);
                break;
            case 59:
                sub_8003B198(node);
                break;
            case 60:
                sub_800369DC(node);
                break;
            case 61:
                sub_8003D688(node);
                break;
            case 62:
                sub_8003EA78(node);
                break;
            case 64:
                sub_8003EC18(node);
                break;
        }
        node = next;
    }
    result = r_u16(0x8007172C);
    w_u16(0x8007171C, 0);
    if (result)
    {
        result = r_u16(0x800715C8) + 1;
        w_u16(0x800715C8, result);
    }
    return result;
}

uint32 sub_80053B00(uint32 a1)
{
    FUNCTION_MARKER(0x80053B00, "SLES_007.30");
    uint32 object, animation, mode, flags, bone, i, x, result, value;
    value = r_u16(a1 + 132);
    if (value)
    {
        sub_80032854(r_u32(r_u32(a1 + 52)), value);
        w_u16(a1 + 132, 0);
    }
    object = r_u32(a1 + 64);
    if (r_u32(object + 128))
    {
        if (r_u16(object + 146))
            w_u8(a1 + 281, r_u8(a1 + 281) | 1);
        w_u32(r_u32(a1 + 64) + 128, 0);
    }
    if (r_u16(a1 + 116))
    {
        x = r_u16(a1 + 18);
        flags = r_u16(a1 + 116);
        w_u16(a1 + 36, 0);
        w_u16(a1 + 40, 0);
        w_u16(a1 + 116, 0);
        w_u16(a1 + 38, x);
        w_u32(a1 + 44, flags);
    }
    if (r_u16(a1 + 118))
    {
        animation = r_u16(a1 + 246);
        if (animation == 4 || animation == 6 || animation == 8)
        {
            value = r_u16(a1 + 126);
            w_u16(a1 + 118, 0);
            if (value == 0xFFFF)
                w_u8(a1 + 281, r_u8(a1 + 281) | 1);
            mode = r_u16(a1 + 122);
            flags = 0;
            if (animation == 6)
            {
                flags = mode ? 7 : 3;
                if (mode)
                    w_u16(a1 + 128, r_u16(a1 + 128) | 0x4000);
                sub_80028F48(40, (uint32)-281, 937, 0, (r_u16(a1 + 18) + r_u16(a1 + 124)) & 4095, mode == 2 ? 384 : 256, mode == 2 ? 128 : 64, r_u32(a1 + 64), r_u32(a1 + 60), r_u16(a1 + 128), 250, r_u16(a1 + 130), 168 * r_u16(a1 + 120) + r_u32(r_u32(a1 + 52)), r_u16(a1 + 126), mode == 2 ? flags | 8 : flags);
                sub_8003FB58();
            }
            else if (animation == 4)
            {
                if (mode == 1)
                    w_u16(a1 + 128, r_u16(a1 + 128) | 0x4000);
                sub_80028F48(39, 109, (uint32)-273, 218, (r_u16(a1 + 18) + r_u16(a1 + 124)) & 4095, 400, 8, r_u32(a1 + 64), r_u32(a1 + 60), r_u16(a1 + 128), 250, r_u16(a1 + 130), 168 * r_u16(a1 + 120) + r_u32(r_u32(a1 + 52)), r_u16(a1 + 126), 0);
                sub_8003FA6C();
            }
            else
            {
                if (mode >= 3)
                {
                    if (mode == 3)
                    {
                        bone = 168 * r_u16(a1 + 120) + r_u32(r_u32(a1 + 52)) + 8;
                        sub_8002A560(bone, r_u16(a1 + 128) | 0xC000, r_u32(a1 + 64), r_u32(a1 + 60));
                    }
                    else
                    {
                        bone = 168 * r_u16(a1 + 120) + r_u32(r_u32(0x800AFEF4 + 288 * (r_u8(a1 + 240) - 1))) + 8;
                        sub_8002A658(bone, (r_u16(a1 + 18) + r_u16(a1 + 124)) & 4095, r_u16(a1 + 128), r_u32(a1 + 64), r_u32(a1 + 60));
                    }
                }
                else
                {
                    bone = 168 * r_u16(a1 + 120) + r_u32(r_u32(a1 + 52)) + 8;
                    sub_8002A00C(bone, (r_u16(a1 + 18) + r_u16(a1 + 124)) & 4095, mode, 0, r_u32(a1 + 64), r_u32(a1 + 60), r_u16(a1 + 128) | (mode == 1 ? 0xC000 : 0), r_u16(a1 + 130));
                }
                sub_8003FB00();
            }
        }
    }
    if (r_u16(a1 + 134))
    {
        sub_8003F9B8(r_u16(a1 + 76));
        w_u16(a1 + 134, 0);
    }
    if (r_u16(a1 + 110))
    {
        w_u32(r_u32(a1 + 64) + 20, 0);
        object = r_u32(a1 + 64);
        value = r_u16(a1 + 110);
        x = 16 * r_u16(a1 + 114);
        flags = r_u16(a1 + 112);
        w_u32(object + 132, value);
        w_u16(r_u32(a1 + 64) + 136, x + r_u16(a1 + 18));
        w_u16(r_u32(a1 + 64) + 146, 0);
        w_u16(r_u32(a1 + 64) + 148, 80);
        for (i = 0; i < 4; ++i)
        {
            x = r_u8(a1 + 106 + i);
            if (!x)
                continue;
            if ((uint16)sub_800539C0(a1, x))
                w_u16(r_u32(a1 + 64) + 146, r_u16(r_u32(a1 + 64) + 146) | 1);
            sub_80047534(r_u32(a1 + 64), 168 * r_u8(a1 + 106 + i) + r_u32(r_u32(a1 + 52)), flags & 0xFF);
        }
        return sub_800475A8(r_u32(a1 + 64));
    }
    result = r_u8(a1 + 281);
    if (result)
    {
        result = r_u16(a1 + 248);
        w_u8(a1 + 281, 0);
        if (result)
        {
            result = r_u16(a1 + 248) - 1;
            w_u16(a1 + 248, result);
        }
    }
    return result;
}

uint32 sub_80030188(void)
{
    FUNCTION_MARKER(0x80030188, "SLES_007.30");
    uint32 intensity = (uint32)(sint32)r_s16(0x8007196Cu), particles = r_u32(0x80071530u), delta, value, i, j, packet;
    uint32 page, clut, u0, v0, u1, v1, depth, bucket, color, height, tag, result;
    uint32 camera_x, camera_y, camera_z, angle;
    delta = r_u16(0x800717A8u);
    if (!intensity && !delta)
        return 0;
    if ((sint16)delta > 0)
    {
        value = r_u16(0x8007196Cu) + delta;
        w_u16(0x8007196Cu, value);
        if ((sint16)value >= 128)
        {
            w_u16(0x8007196Cu, 128);
            w_u16(0x800717A8u, 0);
        }
    }
    delta = r_u16(0x800717A8u);
    if ((sint16)delta < 0)
    {
        value = r_u16(0x8007196Cu) + delta;
        w_u16(0x8007196Cu, value);
        if ((sint16)value <= 0)
        {
            w_u16(0x8007196Cu, 0);
            w_u16(0x800717A8u, 0);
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
    for (j = 0; j < 5u; ++j)
        draft_gte_control(j, r_u32(0x1F800000u + 4u * j));
    packet = r_u32(0x80071680u);
    page = r_u16(0x800C14A4u);
    clut = r_u16(0x800C14A6u);
    if (r_u16(0x8007196Cu) != 128u)
        page |= r_u16(0x80071782u);
    u0 = r_u8(0x800C14A8u);
    v0 = r_u8(0x800C14AAu);
    u1 = u0 + r_u8(0x800C14ACu) - 1u;
    v1 = v0 + r_u8(0x800C14AEu) - 1u;
    for (i = 0; i < 64u; ++i, particles += 40u)
    {
        w_u8(packet + 3u, 7);
        w_u8(packet + 7u, 36);
        if (r_u16(0x8007196Cu) != 128u)
            w_u8(packet + 7u, 38);
        w_u8(packet + 7u, r_u8(packet + 7u) & 0xFEu);
        draft_gte_control(5, r_u32(particles) - 256u);
        draft_gte_control(6, r_u32(particles + 4u) - 256u);
        draft_gte_control(7, 2u * r_u32(particles + 8u) + 128u);
        for (j = 0; j < 6u; ++j)
            draft_gte_data(j, r_u32(particles + 16u + 4u * j));
        draft_gte_command(0x280030u);
        value = r_u32(particles + 4u) + 1u + (i & 3u);
        w_u32(particles + 4u, value);
        w_u32(particles + 4u, (value - r_u32(0x1F80002Cu)) & 511u);
        w_u32(particles + 8u, (r_u32(particles + 8u) - r_u32(0x1F800030u)) & 511u);
        camera_x = r_u32(0x1F800028u);
        w_u32(particles, (r_u32(particles) - (i & 3u) - camera_x) & 511u);
        depth = r_u32(particles + 8u);
        bucket = (uint32)((sint32)depth >> 1) + 256u;
        if ((sint32)bucket >= 2500)
            continue;
        w_u16(packet + 14u, clut);
        w_u16(packet + 22u, page);
        w_u8(packet + 12u, u0);
        w_u8(packet + 20u, u1);
        w_u8(packet + 28u, u0);
        w_u8(packet + 13u, v0);
        w_u8(packet + 21u, v0);
        w_u8(packet + 29u, v1);
        w_u32(packet + 8u, draft_gte_read(12));
        w_u32(packet + 16u, draft_gte_read(13));
        w_u32(packet + 24u, draft_gte_read(14));
        depth = r_u32(particles + 8u);
        color = intensity - (uint32)((sint32)depth >> 2);
        if ((sint32)color < 0)
            color = 0;
        color = (uint8)color - ((uint8)color >> 3);
        height = (uint32)(sint32)(sint16)r_u16(packet + 10u);
        if ((sint32)height < 0)
            height = 0;
        if (height >= 256u)
            height = 255u;
        w_u8(packet + 6u, 0);
        w_u8(packet + 4u, ((255u - (height >> 1)) * color) >> 7);
        w_u8(packet + 5u, ((255u - height) * color) >> 7);
        tag = r_u32(0x8007184Cu) + 4u * bucket;
        w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(tag) & 0xFFFFFFu));
        w_u32(tag, (r_u32(tag) & 0xFF000000u) | (packet & 0xFFFFFFu));
        packet += 32u;
    }
    w_u32(0x80071680u, packet);
    result = 0;
    return result;
}

uint32 sub_8004F220(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004F220, "SLES_007.30");
    uint32 x = (uint32)(sint32)(sint16)a2, i, glyph, visible = 0, timer, red, green, random, packet, tag, result, amount, shade = 128, phase, packet_tag;
    static const uint8 zero_offsets[] = {4, 5, 12, 13, 14, 20, 21, 28, 29, 30};
    sub_80017FB0(x + 30, 8, 1, 56);
    sub_80017FB0(x + 38, 8, 1, r_u16(a1 + 208) + 59);
    for (i = 0; i < 6; ++i)
    {
        glyph = (uint16)(r_u8(a1 + 250 + i) + 11);
        if (glyph >= 60)
            visible = 1;
        if (visible || i == 5)
            sub_80017FB0(x + 8 * i + 62, 8, 1, glyph);
    }
    sub_8004EDD8(x, 40, r_u32(0x80068AF0 + 4 * r_u8(a1 + 212)));
    sub_80017FB0(x + 12, 40, 1, 4 * r_u8(a1 + 212) + r_u8(a1 + 213) + 115);
    timer = r_u16(0x80071A42 + 2 * r_u8(a1 + 240));
    if (timer)
    {
        phase = r_u16(0x800719D0) & 31;
        if (phase >= 16)
            phase = 31 - phase;
        shade += 8 * phase;
    }
    sub_8004E9E4((sint16)(x + 30), 24, r_u16(a1 + 210), 72, (uint16)shade);
    if (!(r_u16(0x800719D0) & 3))
    {
        timer = r_u16(0x80071A42 + 2 * r_u8(a1 + 240));
        if (timer)
        {
            red = 255;
            green = (timer >= 900) << 7;
            if (timer >= 1800)
                green = 255;
            if (timer >= 2700)
            {
                red = 0;
                green = 255;
            }
            for (i = 0; i < 2; ++i)
            {
                random = (9 * (sub_80011B8C() & 63)) >> 3;
                glyph = sub_80011B8C() & 1;
                sub_80029F40(x + random + 30, 32, 0xFFFFFFFF, 2, glyph, red, green, 0);
            }
        }
    }
    sub_80017FB0(x + 39, 51, 1, 199);
    sub_80017FB0(x + 45, 38, 1, 28);
    sub_80017FB0(x + 53, 40, 1, r_u8(a1 + 280) + 59);
    if (r_u16(a1 + 246))
    {
        amount = r_u16(a1 + 248);
        if (amount != 24)
        {
            packet = r_u32(0x80071680);
            w_u32(0x80071680, packet + 40);
            w_u8(packet + 3, 8);
            w_u8(packet + 7, 56);
            w_u8(packet + 6, 128);
            w_u8(packet + 22, 128);
            for (i = 0; i < sizeof(zero_offsets); ++i)
                w_u8(packet + zero_offsets[i], 0);
            w_u16(packet + 10, 43);
            w_u16(packet + 18, 43);
            tag = r_u32(0x8007184C) + 4;
            w_u16(packet + 8, x + amount + 82);
            w_u16(packet + 24, x + amount + 82);
            w_u16(packet + 26, 49);
            w_u16(packet + 34, 49);
            packet_tag = r_u32(packet);
            w_u16(packet + 16, x + 107);
            w_u16(packet + 32, x + 107);
            w_u32(packet, (packet_tag & 0xFF000000) | (r_u32(tag) & 0xFFFFFF));
            w_u32(tag, (r_u32(tag) & 0xFF000000) | (packet & 0xFFFFFF));
        }
        sub_80017FB0(x + 65, 51, 1, 198);
    }
    result = r_u16(a1 + 258);
    if (result)
    {
        amount = r_u16(a1 + 256);
        glyph = r_u16(a1 + 260);
        result = r_u16(a1 + 258);
        timer = r_u16(a1 + 262);
        w_u16(a1 + 258, result - 1);
        return sub_8004EB88(amount, glyph, timer, x);
    }
    return result;
}
