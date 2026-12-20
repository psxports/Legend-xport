#include "lighting.h"
#include "display.h"
#include "geometry.h"
#include "ground.h"
#include "mesh_render.h"
#include "player.h"
#include "stage_script.h"
#include "startup.h"

static uint32 lighting_approach_val(uint32 cur, uint32 goal, uint32 frame_mask);

SCENE_LIGHTING lighting;

sint32 lighting_get_spr_shade(void)
{
    sint32 sum = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        for (uint32 light = 0; light < 3; ++light)
        {
            sum += lighting.output[light][axis];
        }
    }
    return sum / 12;
}

uint32 lighting_set_region_tint(uint32 first_region, uint32 last_region, uint32 low_r, uint32 low_g, uint32 low_b, uint32 high_r, uint32 high_g, uint32 high_b, uint32 step)
{
    FUNCTION_MARKER(0x80026D18, "SLES_007.30");
    lighting.region.first = (uint16)first_region;
    lighting.region.last = (uint16)last_region;
    lighting.region.low[0] = ((uint8)low_r);
    lighting.region.low[1] = ((uint8)low_g);
    lighting.region.phase = 0;
    lighting.region.low[2] = ((uint8)low_b);
    lighting.region.high[0] = ((uint8)high_r);
    lighting.region.high[1] = ((uint8)high_g);
    lighting.region.high[2] = ((uint8)high_b);
    lighting.region.step = ((uint8)step);
    return (uint8)low_b;
}

uint32 lighting_reset_stage_tint(void)
{
    FUNCTION_MARKER(0x8004B87C, "SLES_007.30");
    uint32 i;
    lighting.target_tint[6] = 128;
    lighting.tint[6] = 128;
    stage_events.fog_distance = 0xEA60;
    stage_events.color_mask = 1;
    stage_events.angle_mask = 2;
    for (i = 0; i < 6; ++i)
    {
        lighting.tint[i] = lighting.target_tint[i] = 0;
    }
    stage_events.pal_pending = 0;
    lighting.region.first = 0xFFFF;
    return 0xFFFF;
}

static uint32 lighting_apply_region_tint(REGION_TINT *region)
{
    FUNCTION_MARKER(0x80048BA8, "SLES_007.30");
    sint32 weight, reference = -1, base, factors[3];
    uint32 i, axis, result;
    if (region->step)
    {
        uint32 val = (uint16)(region->phase + region->step);
        region->phase = (uint16)val;
        if (val & 0x8000)
        {
            region->phase = (uint16)0;
            region->step = (uint16)-region->step;
        }
        if ((sint16)region->phase >= 2040)
        {
            region->phase = (uint16)2040;
            region->step = (uint16)-region->step;
        }
        weight = (sint16)region->phase >> 3;
    }
    else
    {
        if (!(game_frame.number & 3))
            region->phase = ((uint8)startup_next_random());
        weight = (sint16)region->phase;
    }
    if (players[0].active)
        reference = (sint16)players[0].region;
    if (players[1].active && reference < (sint16)players[1].region)
        reference = (sint16)players[1].region;
    result = 0xFFFF;
    if (region->last < reference)
        region->first = (uint16)0xFFFF;
    else
    {
        result = reference < region->first;
        if (!result)
        {
            base = (sint16)region->low[0];
            /* All three deltas use the first source component */
            for (axis = 0; axis < 3; ++axis)
            {
                factors[axis] = (sint16)region->low[axis] + (sint32)((uint32)((sint16)region->high[axis] - base) * (uint32)weight) / 256;
            }
            for (i = 0; i < 3; ++i)
            {
                for (axis = 0; axis < 3; ++axis)
                {
                    sint32 initial = (sint16)lighting.cur[i].color[axis];
                    sint16 *dst = &lighting.output[i][axis];
                    *dst = (sint16)(initial / 4 + (sint32)(factors[axis] * (uint32)initial) / 128);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    sint16 *dst = &lighting.output[i][axis];
                    if (*dst >= 256)
                        *dst = 255;
                }
            }
            result = 0;
        }
    }
    return result;
}

static uint32 lighting_calculate_directions(void)
{
    FUNCTION_MARKER(0x8001F338, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 3; ++i)
    {
        sint32 angle0 = ((sint16)lighting.cur[i].yaw);
        sint32 cosine0 = rcos(angle0);
        sint32 sine0 = rsin(angle0);
        sint32 angle1 = ((sint16)lighting.cur[i].pitch);
        sint32 cosine1 = rcos(angle1);
        uint32 sine1 = rsin(angle1);
        lighting.directions.m[i][0] = (sint16)((sint32)((0u - sine0) * cosine1) / 4096);
        lighting.directions.m[i][1] = (sint16)(0 - sine1);
        lighting.directions.m[i][2] = (sint16)((sint32)(cosine0 * (uint32)cosine1) / 4096);
    }
    return 0;
}

uint32 lighting_update_scene_lights(void)
{
    FUNCTION_MARKER(0x80048EB8, "SLES_007.30");
    uint32 idx, result, mask;
    sint32 cur, target, sum = 0, strength;
    for (idx = 0; idx < 3; ++idx)
    {
        result = geometry_approach_angle((sint16)lighting.cur[idx].yaw, (sint16)lighting.target[idx].yaw, stage_events.angle_mask);
        cur = (sint16)lighting.cur[idx].pitch;
        target = (sint16)lighting.target[idx].pitch;
        mask = stage_events.angle_mask;
        lighting.cur[idx].yaw = (uint16)(result & 0xFFF);
        result = geometry_approach_angle(cur, target, mask);
        cur = (sint16)lighting.cur[idx].color[0];
        target = (sint16)lighting.target[idx].color[0];
        mask = stage_events.color_mask;
        lighting.cur[idx].pitch = (uint16)(result & 0xFFF);
        result = lighting_approach_val(cur, target, mask);
        cur = (sint16)lighting.cur[idx].color[1];
        target = (sint16)lighting.target[idx].color[1];
        mask = stage_events.color_mask;
        lighting.cur[idx].color[0] = (uint16)result;
        result = lighting_approach_val(cur, target, mask);
        cur = (sint16)lighting.cur[idx].color[2];
        target = (sint16)lighting.target[idx].color[2];
        mask = stage_events.color_mask;
        lighting.cur[idx].color[1] = (uint16)result;
        result = lighting_approach_val(cur, target, mask);
        lighting.cur[idx].color[2] = (uint16)result;
        for (uint32 channel = 0; channel < 3; ++channel)
        {
            lighting.output[idx][channel] = lighting.cur[idx].color[channel];
        }
        sum += (sint16)lighting.cur[idx].color[0] + (sint16)lighting.cur[idx].color[1] + (sint16)result;
    }
    if (lighting.region.first != 0xFFFF)
        lighting_apply_region_tint(&lighting.region);
    stage_events.sky_scale = lighting_approach_val(stage_events.sky_scale, stage_events.target_sky_scale, stage_events.color_mask);
    lighting_calculate_directions();
    strength = sum / 9 / 3;
    if (strength < 24)
        strength = 24;
    result = strength / 3;
    xport_gte_write_control(13, strength << 4);
    xport_gte_write_control(14, (strength / 2) << 4);
    xport_gte_write_control(15, result << 4);
    return result;
}

void lighting_update_fog_and_tint(void)
{
    FUNCTION_MARKER(0x80049180, "SLES_007.30");
    uint32 i, color[3];
    for (i = 0; i < 7; ++i)
    {
        sint32 val = (sint16)lighting.tint[i], target = (sint16)lighting.target_tint[i];
        if (i == 6)
        {
            if (target < val)
            {
                lighting.tint[i] = (uint16)(val - 1);
                stage_events.pal_pending = 1;
            }
            val = (sint16)lighting.tint[i];
            if (val < target)
            {
                lighting.tint[i] = (uint16)(val + 1);
                stage_events.pal_pending = 1;
            }
            continue;
        }
        if (val < target)
        {
            lighting.tint[i] = (uint16)(val + 1);
            if (i >= 3)
                stage_events.pal_pending = 1;
        }
        val = (sint16)lighting.tint[i];
        if (target < val)
        {
            lighting.tint[i] = (uint16)(val - 1);
            if (i >= 3)
                stage_events.pal_pending = 1;
        }
        if (i == 2)
        {
            color[0] = lighting.tint[0];
            color[1] = lighting.tint[1];
            color[2] = lighting.tint[2];
            xport_gte_write_control(21, 16 * color[0]);
            xport_gte_write_control(22, 16 * color[1]);
            xport_gte_write_control(23, 16 * color[2]);
        }
    }
    SetFogFar(stage_events.fog_distance, 512);
}

static uint32 lighting_apply_colors(void)
{
    FUNCTION_MARKER(0x8001B570, "SLES_007.30");
    uint32 column;
    sint32 r, g, b;
    for (column = 0; column < 3; ++column)
    {
        r = (sint16)((uint16)lighting.output[column][0] + lighting.bias[0]);
        g = (uint16)lighting.output[column][1];
        b = (uint16)lighting.output[column][2];
        g = (sint16)(g + lighting.bias[1]);
        b = (sint16)(b + lighting.bias[2]);
        if (r < 0)
            r = 0;
        if (g < 0)
            g = 0;
        if (b < 0)
            b = 0;
        if (r >= 256)
            r = 255;
        if (g >= 256)
            g = 255;
        if (b >= 256)
            b = 255;
        lighting.colors.m[0][column] = (sint16)(4 * r);
        lighting.colors.m[1][column] = (sint16)(4 * g);
        lighting.colors.m[2][column] = (sint16)(4 * b);
    }
    SetColorMatrix(&lighting.colors);
    /* SetColorMatrix preserves the false loop-condition value in MIPS v0 */
    return 0;
}

uint32 lighting_set_ground_light(uint32 region)
{
    FUNCTION_MARKER(0x80046278, "SLES_007.30");
    uint32 r = 16, g = 16, b = 16;
    region &= 0xFFFF;
    if (region != 0xFFFF)
    {
        uint32 color = ground_get_tile(region)->color;
        lighting.boost = (color & 0x8000) != 0;
        r = (color & 0x7FFF) >> 10;
        g = color >> 5 & 31;
        b = color & 31;
    }
    lighting.bias[0] = (uint16)(8 * r - 128);
    lighting.bias[1] = (uint16)(8 * g - 128);
    lighting.bias[2] = (uint16)(8 * b - 128);
    return 8 * b - 128;
}

uint32 lighting_apply_scene_light(uint32 set_directions)
{
    FUNCTION_MARKER(0x8001B7A0, "SLES_007.30");
    if (lighting.boost)
        mesh_render_apply_boosted_light_colors();
    else
        lighting_apply_colors();
    if ((uint16)set_directions)
    {
        SetLightMatrix(&lighting.directions);
    }
    return (uint16)set_directions;
}

static uint32 lighting_approach_val(uint32 cur, uint32 goal, uint32 frame_mask)
{
    FUNCTION_MARKER(0x8001F950, "SLES_007.30");
    sint16 val = (sint16)cur, target = (sint16)goal;
    if (!(game_frame.number & (uint16)frame_mask))
    {
        if (val < target)
            val = (sint16)(val + 1);
        if (target < val)
            val = (sint16)(val - 1);
    }
    return val;
}

uint32 lighting_clear_point_lights(void)
{
    FUNCTION_MARKER(0x8002B134, "SLES_007.30");
    uint32 i;
    lighting.has_points = 0;
    for (i = 0; i < 4; ++i)
    {
        lighting.points[i].active = 0;
    }
    return 0;
}

void lighting_queue_point_light(const uint32 *pos, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8002B178, "SLES_007.30");
    for (uint32 slot = 0; slot < 4; ++slot)
    {
        POINT_LIGHT *entry = &lighting.points[slot];
        if (entry->active)
            continue;
        entry->active = 1;
        for (uint32 axis = 0; axis < 4; ++axis)
        {
            entry->pos.axis[axis] = pos[axis];
        }
        entry->color[0] = (uint16)r;
        entry->color[1] = (uint16)g;
        entry->color[2] = (uint16)b;
        lighting.has_points = 1;
        return;
    }
}
