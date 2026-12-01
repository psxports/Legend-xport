#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

extern uint32 sub_8005CDD8(uint32 matrix, uint32 input, uint32 output);

static uint32 collision_radius_reduction(uint32 collider)
{
    uint32 angle = (r_u16(collider + 30) - r_u16(collider + 24) + 1024) & 4095;
    uint32 factor, product, adjusted, sum;
    if (angle < 1024)
        factor = angle;
    else if (angle < 2048)
        factor = 2048 - angle;
    else if (angle < 3072)
        factor = angle - 2048;
    else
        factor = 4096 - angle;
    product = factor * r_u32(collider + 20);
    adjusted = (sint32)product < 0 ? product + 1023 : product;
    sum = (uint32)((sint32)adjusted >> 10) + (uint32)((sint32)adjusted >> 12);
    return (sint32)sum >> 1;
}

uint32 sub_80046D2C(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x80046D2C, "SLES_007.30");
    uint32 height_first = r_u32(first + 4), height_second = r_u32(second + 4), difference, radius, distance, angle, penetration, dx, dz, first_flags, second_flags, adjusted_radius = 0, result;
    if ((sint32)height_first < (sint32)height_second)
    {
        difference = height_second - height_first;
        if ((sint32)r_u32(second + 16) < (sint32)difference)
            return 1;
    }
    else
    {
        difference = height_first - height_second;
        if ((sint32)r_u32(first + 16) < (sint32)difference)
            return 1;
    }
    radius = r_u32(first + 20) + r_u32(second + 20);
    distance = sub_80046570(r_u32(first) - r_u32(second), r_u32(first + 8) - r_u32(second + 8));
    if ((sint32)radius < (sint32)distance)
        return 1;
    angle = sub_80046B84(r_u32(second) - r_u32(first), r_u32(second + 8) - r_u32(first + 8), distance) & 4095;
    w_u16(first + 30, angle);
    w_u16(second + 30, (angle + 2048) & 4095);
    if (r_u16(first + 26) & 1)
    {
        radius -= collision_radius_reduction(first);
        adjusted_radius = 1;
    }
    if (r_u16(second + 26) & 1)
    {
        radius -= collision_radius_reduction(second);
        adjusted_radius = 1;
    }
    if (adjusted_radius && (sint32)radius < (sint32)distance)
        return 1;
    w_u16(second + 28, 1);
    w_u16(first + 28, 1);
    w_u16(0x1F800020, 0);
    angle = r_u16(second + 30);
    w_u16(0x1F800024, 0);
    w_u16(0x1F800022, angle);
    sub_8005D138(0x1F800020, 0x1F800000);
    penetration = radius - distance;
    w_u16(0x1F800020, 0);
    w_u16(0x1F800024, penetration);
    w_u16(0x1F800022, 0);
    if (penetration & 0x8000)
        w_u16(0x1F800024, 0);
    w_u16(0x1F800024, r_u16(0x1F800024) + 8);
    sub_8005CDD8(0x1F800000, 0x1F800020, 0x1F800028);
    first_flags = r_u16(first + 26);
    second_flags = r_u16(second + 26);
    if ((first_flags | second_flags) & 128)
    {
        if (second_flags & 128)
        {
            dx = r_u32(first);
            dx += r_u32(0x1F800028);
            w_u32(first, dx);
            result = r_u32(first + 8);
            result += r_u32(0x1F800030);
            w_u32(first + 8, result);
        }
        else
        {
            dx = r_u32(second);
            dx -= r_u32(0x1F800028);
            w_u32(second, dx);
            result = r_u32(second + 8);
            result -= r_u32(0x1F800030);
            w_u32(second + 8, result);
        }
    }
    else
    {
        dx = r_u32(0x1F800028);
        w_u32(first, r_u32(first) + ((sint32)dx >> 1));
        dz = r_u32(0x1F800030);
        w_u32(first + 8, r_u32(first + 8) + ((sint32)dz >> 1));
        dx = r_u32(0x1F800028);
        w_u32(second, r_u32(second) - ((sint32)dx >> 1));
        dz = r_u32(0x1F800030);
        result = (sint32)dz >> 1;
        w_u32(second + 8, r_u32(second + 8) - result);
    }
    return result;
}
