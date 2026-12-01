#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

static uint32 contact_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

uint32 sub_80047224(uint32 collision)
{
    FUNCTION_MARKER(0x80047224, "SLES_007.30");
    uint32 minimum[3] = {1000000, 1000000, 1000000};
    uint32 maximum[3] = {(uint32)-1000000, (uint32)-1000000, (uint32)-1000000};
    uint32 part = 0, vertex, mesh, model, axis, source, radius, value, high, low;
    uint32 extent, squared = 0, result, vertex_count, words[4];
    if ((sint32)r_u32(collision + 20) > 0)
    {
        do
        {
            mesh = r_u32(collision + 24 + 4 * part);
            model = r_u32(mesh + 80);
            for (axis = 0; axis < 3; ++axis)
                draft_gte_control(5 + axis, r_u32(mesh + 8 + 4 * axis));
            for (axis = 0; axis < 5; ++axis)
                draft_gte_control(axis, r_u32(mesh + 32 + 4 * axis));
            vertex_count = r_u16(model + 52);
            radius = r_s16(model + 54);
            vertex = 0;
            while (vertex < vertex_count)
            {
                source = model + 20 + 8 * vertex;
                draft_gte_data(0, r_u32(source));
                draft_gte_data(1, r_u32(source + 4));
                draft_gte_command(0x480012);
                for (axis = 0; axis < 3; ++axis)
                {
                    w_u32(0x1F800028 + 4 * axis, draft_gte_read(25 + axis));
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    value = r_u32(0x1F800028 + 4 * axis);
                    high = value + radius;
                    low = value - radius;
                    if ((sint32)maximum[axis] < (sint32)high)
                        maximum[axis] = high;
                    if ((sint32)low < (sint32)minimum[axis])
                        minimum[axis] = low;
                }
                /* The original copies the fourth scratch word without modifying it */
                for (axis = 0; axis < 4; ++axis)
                    words[axis] = r_u32(0x1F800028 + 4 * axis);
                for (axis = 0; axis < 4; ++axis)
                    w_u32(mesh + 100 + 16 * vertex + 4 * axis, words[axis]);
                vertex = (vertex + 1) & 65535;
                vertex_count = r_u16(model + 52);
            }
            part = (part + 1) & 65535;
        } while ((sint32)part < (sint32)r_u32(collision + 20));
    }
    for (axis = 0; axis < 3; ++axis)
    {
        w_u32(collision + 4 * axis, contact_half(maximum[axis] + minimum[axis]));
        extent = contact_half(maximum[axis] - minimum[axis]);
        squared += extent * extent;
    }
    result = sub_8005CBB8(squared);
    w_u32(collision + 16, result);
    return result;
}
