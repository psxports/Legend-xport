#include "weather.h"
#include "audio.h"
#include "camera.h"
#include "display.h"
#include "geometry.h"
#include "ground.h"
#include "ovl_gallery.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"

#include <stdlib.h>

WEATHER_PARTICLE *weather;

WEATHER_PARTICLE *weather_allocate(uint32 count)
{
    WEATHER_PARTICLE *particles = calloc(count, sizeof(*particles));
    if (!particles)
        abort();
    return particles;
}

void weather_release(void)
{
    FUNCTION_MARKER(0x80030748, "SLES_007.30");
    free(weather);
    weather = NULL;
}

uint32 weather_initialize_rain(void)
{
    FUNCTION_MARKER(0x80030678, "SLES_007.30");
    uint32 i;
    weather = weather_allocate(75);
    for (i = 0; i < 75; ++i)
    {
        WEATHER_PARTICLE *node = &weather[i];
        uint16 size;
        node->pos.x = randPSX() & 511;
        node->pos.y = randPSX() & 511;
        node->pos.z = randPSX() & 511;
        node->vertices[0].axis[0] = 0xFFFE;
        node->vertices[0].axis[1] = 0xFFB0;
        size = (randPSX() & 7) + 3;
        node->vertices[0].axis[2] = size;
        node->vertices[1].axis[0] = 2;
        node->vertices[1].axis[1] = 0xFFB0;
        node->vertices[1].axis[2] = size;
        node->vertices[2].axis[2] = size;
    }
    return 0;
}

void weather_draw_sky_bands(uint32 *ordering)
{
    FUNCTION_MARKER(0x800485D0, "SLES_007.30");

    typedef struct SKY_BAND
    {
        uint16 len;
        sint16 start[3], end[3];
    } SKY_BAND;

    static const SKY_BAND gradients[7][6] = {
        {{424, {0, 0, 0}, {0, 0, 0}}, {0}},
        {{96, {0, 0, 32}, {0, 0, 32}}, {64, {0, 0, 32}, {64, 0, 64}}, {64, {64, 0, 64}, {64, 0, 128}}, {200, {0, 0, 32}, {0, 0, 32}}, {0}},
        {{224, {0, 0, 64}, {64, 64, 64}}, {200, {64, 64, 64}, {64, 64, 64}}, {0}},
        {{96, {128, 0, 0}, {128, 0, 0}}, {64, {128, 0, 0}, {128, 64, 0}}, {64, {128, 64, 0}, {240, 160, 128}}, {200, {240, 160, 128}, {240, 160, 128}}, {0}},
        {{96, {0, 0, 255}, {0, 0, 255}}, {64, {0, 0, 255}, {255, 255, 255}}, {264, {0, 0, 0}, {0, 0, 0}}, {0}},
        {{96, {255, 255, 255}, {255, 255, 255}}, {64, {255, 255, 255}, {0, 0, 255}}, {64, {0, 0, 255}, {0, 0, 0}}, {200, {0, 0, 0}, {0, 0, 0}}, {0}},
        {{96, {0, 0, 0}, {0, 0, 0}}, {64, {0, 0, 0}, {255, 0, 0}}, {64, {255, 0, 0}, {255, 255, 0}}, {64, {255, 255, 0}, {0, 0, 0}}, {200, {0, 0, 0}, {0, 0, 0}}, {0}},
    };
    const SKY_BAND *band;
    uint32 sel = stage_events.sky_bands, owner, level, height;
    uint32 top, len, scale;
    uint8 *packet;
    sint32 angle, span, y, start[3], end[3], i;
    if (sel == 0xFFFF)
        return;
    angle = game_camera.rot[0] & 0xFFF;
    if (sel >= 7)
        abort();
    band = gradients[sel];
    if (angle >= 0x801)
        angle = (sint16)(angle | 0xF000);
    angle = (angle >> 1) - (angle >> 2);
    if (angle < -96)
        angle = -96;
    if (angle >= 129)
        angle = 128;
    owner = game_camera.gallery_tile;
    level = owner == 0xFFFF ? 0 : ground_get_tile(owner)->region;
    top = -angle - 96;
    len = band->len;
    height = stage_events.sky_height[level];
    while ((uint16)len)
    {
        y = (sint16)top;
        span = (sint16)len;
        if (y >= (sint32)height)
            break;
        scale = stage_events.sky_scale;
        for (i = 0; i != 3; ++i)
        {
            start[i] = (sint16)(band->start[i] * scale) >> 7;
        }
        for (i = 0; i != 3; ++i)
        {
            end[i] = (sint16)(band->end[i] * scale) >> 7;
        }
        if (y + span > 0)
        {
            if (y < 0)
            {
                /* Here span is positive and greater than skip */
                for (i = 0; i != 3; ++i)
                {
                    start[i] += (end[i] - start[i]) * -y / span;
                }
                len -= 0 - top;
                top = 0;
                y = 0;
                span = (sint16)len;
            }
            if ((sint32)height < y + span)
            {
                /* The clipping condition guarantees a positive span */
                for (i = 0; i != 3; ++i)
                {
                    end[i] = start[i] + (end[i] - start[i]) * ((sint16)(height - top)) / span;
                }
                len = height - top;
            }
            if ((uint16)len)
            {
                display_check_packet_space(game_frame.packet_cursor, 40);
                packet = game_frame.packet_cursor;
                game_frame.packet_cursor = packet + 40;
                if (start[0] == end[0] && start[1] == end[1] && start[2] == end[2])
                {
                    TILE *tile = (void *)packet;
                    setTile(tile);
                    tile->rgbc.code = 96;
                    tile->p[0].x = 0;
                    tile->p[0].y = top;
                    tile->w = 384;
                    tile->h = len;
                    for (i = 0; i != 3; ++i)
                    {
                        ((uint8 *)&tile->rgbc)[i] = start[i];
                    }
                }
                else
                {
                    POLY_G4 *poly = (void *)packet;
                    setPolyG4(poly);
                    poly->p[0].rgbc.code = 56;
                    poly->p[1].xy.x = 384;
                    poly->p[0].xy.x = 0;
                    poly->p[0].xy.y = top;
                    poly->p[1].xy.y = top;
                    poly->p[2].xy.x = 0;
                    poly->p[2].xy.y = top + len;
                    poly->p[3].xy.x = 384;
                    poly->p[3].xy.y = top + len;
                    for (i = 0; i != 3; ++i)
                    {
                        ((uint8 *)&poly->p[0].rgbc)[i] = start[i];
                    }
                    for (i = 0; i != 3; ++i)
                    {
                        ((uint8 *)&poly->p[1].rgbc)[i] = start[i];
                    }
                    for (i = 0; i != 3; ++i)
                    {
                        ((uint8 *)&poly->p[2].rgbc)[i] = end[i];
                    }
                    for (i = 0; i != 3; ++i)
                    {
                        ((uint8 *)&poly->p[3].rgbc)[i] = end[i];
                    }
                }
                AddPrim(ordering, packet);
            }
        }
        ++band;
        top += len;
        len = band->len;
    }
}

void weather_draw_rain(void)
{
    FUNCTION_MARKER(0x8003076C, "SLES_007.30");
    WEATHER_PARTICLE *particles = weather;
    uint32 counter = stage_events.particle_frame;
    uint8 *packet;
    uint32 i, j;
    uint32 camera_x, camera_z, angle_x, angle_z, page;
    sint32 fade = 64;
    if (!counter)
        return;
    if (counter == 1)
    {
        stage_events.weather_voice = audio_reserve_sound_voice();
        audio_queue_sound(1, stage_events.weather_voice, stage_events.rain_sample, 1548, 16000, 512);
    }
    counter = stage_events.particle_frame;
    if (counter < 64)
        fade = counter;
    if (stage_events.particle_duration - 64 < (sint32)counter)
        fade = (sint32)(uint32)stage_events.particle_duration - (sint32)counter;
    counter = (uint16)(counter + 1);
    stage_events.particle_frame = (uint16)counter;
    if (fade >= 61 && game_frame.splashes < 24)
    {
        gallery_spawn_ground_splash();
        gallery_spawn_ground_splash();
    }
    if (!(stage_events.particle_frame & 511))
    {
        game_frame.flash[2] = 170;
        game_frame.flash[1] = 170;
        game_frame.flash[0] = 170;
        game_frame.flash_step = 8;
        audio_queue_sound(1, audio_find_sound_voice() & 0xFFFF, 23, 1800, 16383, 512);
    }
    if (fade != 64)
        audio_queue_sound(2, stage_events.weather_voice, 0, 0, (uint16)(fade * 200), 512);
    if (stage_events.particle_frame == stage_events.particle_duration)
    {
        stage_events.particle_frame = 0;
        audio_release_sound_voice(stage_events.weather_voice);
        audio_queue_sound(4, stage_events.weather_voice, 0, 0, 0, 0);
    }
    camera_x = game_camera.delta[0];
    camera_z = game_camera.delta[2];
    geometry_workspace.vector.axis[1] = 0;
    geometry_workspace.vector.axis[0] = camera_x;
    geometry_workspace.vector.axis[2] = camera_z;
    geometry_rotate_long_vector(&geometry_workspace.camera_yaw, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vector.axis[0] = (sint32)geometry_workspace.vector.axis[0] >> 3;
    angle_z = game_camera.rot[2];
    angle_x = game_camera.rot[0];
    geometry_workspace.vector.axis[2] = (sint32)geometry_workspace.vector.axis[2] >> 3;
    geometry_workspace.vertex.axis[2] = (uint16)angle_z;
    geometry_workspace.vertex.axis[0] = (uint16)angle_x;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_load_rot(0);
    display_check_packet_space(game_frame.packet_cursor, 1540);
    packet = game_frame.packet_cursor;
    for (i = 0; i != 75; ++i, ++particles, packet += 20)
    {
        uint32 color;
        POLY_F3 *poly = (void *)packet;
        setPolyF3(poly);
        poly->rgbc.code = 34;
        xport_gte_write_control(5, particles->pos.x - 256);
        xport_gte_write_control(6, particles->pos.y - 256);
        xport_gte_write_control(7, particles->pos.z + 256);
        for (j = 0; j != 6; ++j)
        {
            xport_gte_write_data(j, particles->vertices[j / 2].packed[j & 1]);
        }
        xport_gte_execute(0x280030);
        color = 255 - ((sint32)particles->pos.z >> 1);
        if (color > (uint32)fade)
            color = fade;
        color >>= 1;
        poly->rgbc.r = (uint8)color >> 1;
        poly->rgbc.g = color;
        poly->rgbc.b = color;
        particles->pos.y = particles->pos.y + 80 & 511;
        particles->pos.z = particles->pos.z - geometry_workspace.vector.axis[2] & 511;
        particles->pos.x = particles->pos.x - geometry_workspace.vector.axis[0] & 511;
        for (j = 0; j != 3; ++j)
        {
            poly->p[j].xy = xport_gte_read_data(12 + j);
        }
        AddPrim((game_frame.ordering_table + 256), packet);
    }
    page = game_frame.blend_pages[1];
    game_frame.packet_cursor = packet + 40;
    SetDrawMode((void *)(packet), 1, 1, (uint16)(page), NULL);
    AddPrim((game_frame.ordering_table + 256), packet);
}

uint32 weather_draw_snow(void)
{
    FUNCTION_MARKER(0x8002FC3C, "SLES_007.30");
    WEATHER_PARTICLE *particles = weather;
    uint8 *packet;
    uint32 i, j, uv[4], page, clut;
    uint32 camera_y, camera_z, angle;
    sint32 brightness = (sint16)stage_events.brightness, delta = (sint16)stage_events.brightness_step;
    if (!brightness && !delta)
        return 0;
    if (delta > 0)
    {
        stage_events.brightness = brightness + delta;
        if ((sint16)(brightness + delta) >= 128)
        {
            stage_events.brightness = 128;
            stage_events.brightness_step = 0;
        }
    }
    delta = (sint16)stage_events.brightness_step;
    if (delta < 0)
    {
        uint32 sum = stage_events.brightness + (uint32)delta;
        stage_events.brightness = sum;
        if ((sint32)(sum << 16) <= 0)
        {
            stage_events.brightness = 0;
            stage_events.brightness_step = 0;
        }
    }
    camera_y = game_camera.delta[1];
    camera_z = game_camera.delta[2];
    geometry_workspace.vector.axis[0] = ((sint16)stage_events.wind_speed) + game_camera.delta[0];
    geometry_workspace.vector.axis[1] = camera_y;
    geometry_workspace.vector.axis[2] = camera_z;
    geometry_rotate_long_vector(&geometry_workspace.camera_yaw, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vector.axis[0] = (sint32)geometry_workspace.vector.axis[0] >> 3;
    geometry_workspace.vector.axis[2] = (sint32)geometry_workspace.vector.axis[2] >> 4;
    angle = game_frame.number << 6 & 4095;
    geometry_workspace.vector.axis[1] = (sint32)geometry_workspace.vector.axis[1] >> 3;
    geometry_workspace.vertex.axis[2] = (uint16)angle;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_load_rot(0);
    clut = textures_get_spr_definition(243)->clut;
    page = textures_get_spr_definition(243)->page | game_frame.blend_pages[1];
    uv[0] = (uint8)textures_get_spr_definition(243)->u;
    uv[1] = (uint8)textures_get_spr_definition(243)->v;
    uv[2] = uv[0] + (uint8)textures_get_spr_definition(243)->width - 1;
    uv[3] = uv[1] + (uint8)textures_get_spr_definition(243)->height - 1;
    packet = game_frame.packet_cursor;
    for (i = 0; i != 96; ++i, ++particles)
    {
        sint32 difference;
        uint32 color, depth;
        display_check_packet_space(packet, 32);
        POLY_FT3 *poly = (void *)packet;
        setPolyFT3(poly);
        poly->rgbc.code = 38;
        xport_gte_write_control(5, particles->pos.x - 256);
        xport_gte_write_control(6, particles->pos.y - 256);
        xport_gte_write_control(7, 2 * particles->pos.z + 128);
        for (j = 0; j != 6; ++j)
        {
            xport_gte_write_data(j, particles->vertices[j / 2].packed[j & 1]);
        }
        xport_gte_execute(0x280030);
        difference = brightness - ((sint32)particles->pos.z >> 2);
        color = difference < 0 ? 0 : (uint8)difference;
        color -= color >> 3;
        poly->rgbc.r = color;
        poly->rgbc.g = color;
        poly->rgbc.b = color;
        particles->pos.y = particles->pos.y + 1 + (i & 3);
        particles->pos.y = particles->pos.y - geometry_workspace.vector.axis[1] & 511;
        particles->pos.z = particles->pos.z - geometry_workspace.vector.axis[2] & 511;
        particles->pos.x = particles->pos.x - (i & 3) - geometry_workspace.vector.axis[0] & 511;
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        poly->p[1].uv.u = uv[2];
        poly->p[2].uv.u = uv[0];
        poly->p[0].uv.v = uv[1];
        poly->p[1].uv.v = uv[1];
        poly->p[2].uv.v = uv[3];
        poly->p[0].uv.u = uv[0];
        depth = ((sint32)particles->pos.z >> 1) + 256;
        if ((sint32)depth < 2500)
        {
            for (j = 0; j != 3; ++j)
            {
                poly->p[j].xy.xy = xport_gte_read_data(12 + j);
            }
            AddPrim((game_frame.ordering_table + depth), packet);
            packet += 32;
        }
    }
    game_frame.packet_cursor = packet;
    return 0;
}

static uint32 weather_draw_wind(uint32 scroll, uint32 intensity)
{
    FUNCTION_MARKER(0x8002F634, "SLES_007.30");
    static const uint8 opacity[32] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 1, 2, 2, 1, 0, 1, 3, 2, 3, 1, 3, 1, 0, 1, 4, 3, 4, 3, 4, 1, 0};
    uint8 *packet = game_frame.packet_cursor;
    uint32 clut = textures_get_spr_definition(278)->clut;
    uint32 left_u = (uint8)textures_get_spr_definition(278)->u + 1, top_v = (uint8)textures_get_spr_definition(278)->v + 1;
    uint32 right_u = left_u + (uint8)textures_get_spr_definition(278)->width - 2;
    uint32 bottom_v = top_v + (uint8)textures_get_spr_definition(278)->height - 2;
    uint32 page = textures_get_spr_definition(278)->page | game_frame.blend_pages[3];
    uint32 angle = game_camera.rot[0] & 4095, row, column, table, a, b, c, d;
    sint32 pitch, height, yaw, x, y;
    stage_events.wind_scroll += scroll;
    if (angle >= 2049)
        angle |= 0xF000;
    pitch = (sint16)angle >> 2;
    height = pitch - (pitch >> 1);
    if (height < 0)
        height = 0;
    if ((sint16)height >= 65)
        height = 64;
    y = height + 32;
    intensity = (uint16)intensity;
    for (row = 0; row < 3; ++row)
    {
        angle = game_camera.rot[1] & 4095;
        if (angle >= 2049)
            angle |= 0xF000;
        yaw = (sint16)angle >> 1;
        x = 0 - (stage_events.wind_scroll + 12 * row + yaw - (yaw >> 1) & 63);
        for (column = 0; column < 7; ++column)
        {
            display_check_packet_space(packet, 52);
            POLY_GT4 *poly = (void *)packet;
            setPolyGT4(poly);
            poly->p[0].rgbc.code = 62;
            table = 8 * row + column;
            a = (opacity[table] * intensity) >> 2;
            b = (opacity[table + 1] * intensity) >> 2;
            c = (opacity[table + 8] * intensity) >> 2;
            d = (opacity[table + 9] * intensity) >> 2;
            if ((uint16)a || (uint16)b || (uint16)c || (uint16)d)
            {
                poly->p[3].rgbc.r = d;
                poly->p[3].rgbc.g = d;
                poly->p[3].rgbc.b = d;
                poly->p[0].rgbc.r = a;
                poly->p[0].rgbc.g = a;
                poly->p[0].rgbc.b = a;
                poly->p[1].rgbc.r = b;
                poly->p[1].rgbc.g = b;
                poly->p[1].rgbc.b = b;
                poly->p[2].rgbc.r = c;
                poly->p[2].rgbc.g = c;
                poly->p[2].rgbc.b = c;
                poly->p[0].attr = clut;
                poly->p[1].attr = page;
                poly->p[0].uv.u = left_u;
                poly->p[1].uv.u = right_u;
                poly->p[2].uv.u = left_u;
                poly->p[3].uv.u = right_u;
                poly->p[0].uv.v = top_v;
                poly->p[1].uv.v = top_v;
                poly->p[2].uv.v = bottom_v;
                poly->p[3].uv.v = bottom_v;
                poly->p[0].xy.x = x;
                poly->p[0].xy.y = y;
                poly->p[1].xy.x = x + 65;
                poly->p[1].xy.y = y;
                poly->p[2].xy.x = x;
                poly->p[2].xy.y = y + 75;
                poly->p[3].xy.x = x + 65;
                poly->p[3].xy.y = y + 75;
                AddPrim((game_frame.ordering_table + 8), packet);
                packet += 52;
            }
            x += 64;
        }
        y += 74;
    }
    game_frame.packet_cursor = packet;
    return 0;
}

uint32 weather_update_wind(void)
{
    FUNCTION_MARKER(0x8002F98C, "SLES_007.30");
    uint32 result, val;
    if (!stage_events.wind_mode && !stage_events.wind_speed && !stage_events.wind_step)
        return 0;
    if (!stage_events.wind_step)
    {
        if (!stage_events.wind_speed)
        {
            val = stage_events.wind_tick + 1;
            stage_events.wind_tick = val;
            result = (sint16)val < ((sint16)stage_events.wind_interval);
            if (result)
                return result;
            stage_events.wind_tick = 0;
            stage_events.wind_step = (startup_next_random() & 3) + 2;
            stage_events.wind_speed = 0;
            stage_events.weather_voice = audio_reserve_sound_voice();
            audio_queue_sound(1, stage_events.weather_voice, stage_events.wind_sample, 1124, 1, 512);
        }
        if (!stage_events.wind_step)
            goto render;
    }
    if (game_frame.number & 3)
        goto render;
    val = stage_events.wind_speed + stage_events.wind_step;
    stage_events.wind_speed = val;
    if ((sint16)val <= 0)
    {
        stage_events.wind_speed = 0;
        stage_events.wind_step = 0;
        audio_release_sound_voice(stage_events.weather_voice);
        audio_queue_sound(4, stage_events.weather_voice, 0, 0, 0, 0);
    }
    if ((sint16)stage_events.wind_speed >= 256)
    {
        stage_events.wind_speed = 255;
        stage_events.wind_step = -stage_events.wind_step;
    }
    result = ((sint16)stage_events.wind_speed) * 2;
    if (!stage_events.wind_speed)
        return result;
    audio_queue_sound(2, stage_events.weather_voice, 0, 0, (uint16)(96 * stage_events.wind_speed), 512);
    audio_queue_sound(3, stage_events.weather_voice, 0, (4u * ((sint16)stage_events.wind_speed) + 2248) >> 1 & 0xFFFE, 0, 0);
render:
    if (!stage_events.wind_speed)
        return 1;
    if ((sint16)stage_events.wind_mode == 1)
    {
        sint32 shade = (sint16)stage_events.wind_speed;
        return weather_draw_wind(((sint16)(shade / 15)), (uint16)((shade - (uint32)(shade >> 31)) >> 1));
    }
    return 0x88880000;
}

uint32 weather_draw_drifting_particles(void)
{
    FUNCTION_MARKER(0x80030188, "SLES_007.30");
    WEATHER_PARTICLE *particles = weather;
    uint32 intensity = ((sint16)stage_events.drift_intensity), val, i, j;
    uint8 *packet;
    uint32 page, clut, u0, v0, u1, v1, bucket, color, height;
    uint32 camera_y, camera_z, angle;
    if (!intensity && !stage_events.particle_step)
        return 0;
    if ((sint16)stage_events.particle_step > 0)
    {
        val = stage_events.drift_intensity + stage_events.particle_step;
        stage_events.drift_intensity = val;
        if ((sint16)val >= 128)
        {
            stage_events.drift_intensity = 128;
            stage_events.particle_step = 0;
        }
    }
    if ((sint16)stage_events.particle_step < 0)
    {
        val = stage_events.drift_intensity + stage_events.particle_step;
        stage_events.drift_intensity = val;
        if ((sint16)val <= 0)
        {
            stage_events.drift_intensity = 0;
            stage_events.particle_step = 0;
        }
    }
    camera_y = game_camera.delta[1];
    camera_z = game_camera.delta[2];
    geometry_workspace.vector.axis[0] = ((sint16)stage_events.wind_speed) + game_camera.delta[0];
    geometry_workspace.vector.axis[1] = camera_y;
    geometry_workspace.vector.axis[2] = camera_z;
    geometry_rotate_long_vector(&geometry_workspace.camera_yaw, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vector.axis[0] = (sint32)geometry_workspace.vector.axis[0] >> 3;
    geometry_workspace.vector.axis[2] = (sint32)geometry_workspace.vector.axis[2] >> 4;
    angle = game_frame.number << 6 & 4095;
    geometry_workspace.vector.axis[1] = (sint32)geometry_workspace.vector.axis[1] >> 3;
    geometry_workspace.vertex.axis[2] = (uint16)angle;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_load_rot(0);
    packet = game_frame.packet_cursor;
    page = textures_get_spr_definition(244)->page;
    clut = textures_get_spr_definition(244)->clut;
    if (stage_events.drift_intensity != 128)
        page |= game_frame.blend_pages[1];
    u0 = (uint8)textures_get_spr_definition(244)->u;
    v0 = (uint8)textures_get_spr_definition(244)->v;
    u1 = u0 + (uint8)textures_get_spr_definition(244)->width - 1;
    v1 = v0 + (uint8)textures_get_spr_definition(244)->height - 1;
    for (i = 0; i < 64; ++i, ++particles)
    {
        display_check_packet_space(packet, 32);
        POLY_FT3 *poly = (void *)packet;
        setPolyFT3(poly);
        poly->rgbc.code = 36;
        if (stage_events.drift_intensity != 128)
            poly->rgbc.code = 38;
        poly->rgbc.code &= 0xFE;
        xport_gte_write_control(5, particles->pos.x - 256);
        xport_gte_write_control(6, particles->pos.y - 256);
        xport_gte_write_control(7, 2 * particles->pos.z + 128);
        for (j = 0; j < 6; ++j)
        {
            xport_gte_write_data(j, particles->vertices[j / 2].packed[j & 1]);
        }
        xport_gte_execute(0x280030);
        particles->pos.y = particles->pos.y + 1 + (i & 3);
        particles->pos.y = particles->pos.y - geometry_workspace.vector.axis[1] & 511;
        particles->pos.z = particles->pos.z - geometry_workspace.vector.axis[2] & 511;
        particles->pos.x = particles->pos.x - (i & 3) - geometry_workspace.vector.axis[0] & 511;
        bucket = ((sint32)particles->pos.z >> 1) + 256;
        if ((sint32)bucket >= 2500)
            continue;
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        poly->p[0].uv.u = u0;
        poly->p[1].uv.u = u1;
        poly->p[2].uv.u = u0;
        poly->p[0].uv.v = v0;
        poly->p[1].uv.v = v0;
        poly->p[2].uv.v = v1;
        poly->p[0].xy.xy = xport_gte_read_data(12);
        poly->p[1].xy.xy = xport_gte_read_data(13);
        poly->p[2].xy.xy = xport_gte_read_data(14);
        color = intensity - ((sint32)particles->pos.z >> 2);
        if ((sint32)color < 0)
            color = 0;
        color = (uint8)color - ((uint8)color >> 3);
        height = ((sint16)(uint16)poly->p[0].xy.y);
        if ((sint32)height < 0)
            height = 0;
        if (height >= 256)
            height = 255;
        poly->rgbc.b = 0;
        poly->rgbc.r = ((255 - (height >> 1)) * color) >> 7;
        poly->rgbc.g = ((255 - height) * color) >> 7;
        AddPrim((game_frame.ordering_table + bucket), packet);
        packet += 32u;
    }
    game_frame.packet_cursor = packet;
    return 0;
}
