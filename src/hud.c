#include "hud.h"
#include "hd.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "controls.h"
#include "devices.h"
#include "display.h"
#include "effects.h"
#include "geometry.h"
#include "ground.h"
#include "player.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"

#include <stdlib.h>

static uint32 hud_draw_stage_timer(void);
static uint32 hud_draw_radar(void);
static uint32 hud_draw_solid_tile(uint32 x, uint32 y, uint32 width, uint32 height, uint32 r, uint32 g, uint32 b, uint32 depth);
static void hud_draw_proximity_warning(void);
static void hud_draw_radar_marker(uint32 kind);
static uint32 hud_draw_opponent_health(uint32 icon, uint32 amount, uint32 maximum, uint32 x);
static void hud_draw_route_arrow(void);

uint32 hud_draw_number_label(uint32 x, sint16 y, const char *label, sint32 number)
{
    sint32 divisor = 10000, digit;
    uint32 cursor, result;
    FUNCTION_MARKER(0x80022274, "SLES_007.30");
    hud_draw_small_text((sint16)x, y, label);
    if (number < 0)
    {
        display_draw_spr((sint16)(x + 24), y, 1, 32);
        number = 0 - (uint32)number;
    }
    cursor = x + 32;
    do
    {
        digit = number / divisor;
        number %= divisor;
        divisor /= 10;
        result = display_draw_spr((sint16)cursor, y, 1, digit + 59);
        cursor += 8;
    } while (divisor);
    return result;
}

uint32 hud_draw_frame_meter(void)
{
    uint8 *packet;
    uint32 *entry;
    sint32 height;
    FUNCTION_MARKER(0x800481E0, "SLES_007.30");
    height = (sint32)(504 * display_read_frame_counter() * DISPLAY_FIELD) / DISPLAY_ACTION_STEP;
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    POLY_F4 *poly = (void *)packet;
    setPolyF4(poly);
    poly->rgbc.code = 40;
    if (height < 252)
    {
        poly->rgbc.r = 80;
        poly->rgbc.g = 80;
        poly->rgbc.b = 80 * ((game_frame.number & 8) != 0);
    }
    else
    {
        height -= 252;
        if (height < 252)
        {
            poly->rgbc.r = 255;
            poly->rgbc.g = 80;
        }
        else
        {
            height -= 252;
            poly->rgbc.r = 80;
            poly->rgbc.g = 255;
        }
        poly->rgbc.b = 80;
    }
    poly->p[2].y = height;
    poly->p[3].y = height;
    entry = game_frame.ordering_table;
    poly->p[0].x = 8;
    poly->p[2].x = 8;
    poly->p[0].y = 0;
    poly->p[1].x = 14;
    poly->p[1].y = 0;
    poly->p[3].x = 14;
    AddPrim(entry, poly);
    return *entry;
}

uint32 hud_draw_pause_panel(void)
{
    uint8 *packet;
    uint8 *mode;
    uint32 *entry;
    FUNCTION_MARKER(0x8004BEC0, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    TILE *tile = (void *)packet;
    setTile(tile);
    tile->rgbc.code = 98;
    tile->p[0].x = 64;
    tile->p[0].y = 64;
    tile->w = 256;
    tile->h = 124;
    tile->rgbc.r = 128;
    tile->rgbc.g = 128;
    tile->rgbc.b = 128;
    entry = game_frame.ordering_table;
    display_check_packet_space(game_frame.packet_cursor, 40);
    mode = game_frame.packet_cursor;
    AddPrim(entry, tile);
    game_frame.packet_cursor = mode + 40;
    SetDrawMode((void *)(mode), 1, 1, (uint16)(game_frame.blend_pages[0]), NULL);
    entry = game_frame.ordering_table;
    AddPrim(entry, mode);
    return *entry;
}

void hud_draw_join_prompt(sint16 x)
{
    static const char *const prompts[] = {"Push Start", "Join In"};
    const char *prompt;
    sint16 draw_x;
    FUNCTION_MARKER(0x8004F844, "SLES_007.30");
    prompt = prompts[game_frame.number >> 5 & 1];
    draw_x = x - (((sint16)hud_get_small_text_len(prompt) >> 1) - 40);
    hud_draw_small_text(draw_x, 18, prompt);
}

static uint32 hud_draw_vertical_energy_bar(uint32 amount, uint32 x)
{
    FUNCTION_MARKER(0x8004F06C, "SLES_007.30");
    uint32 height = (uint16)amount;
    uint8 *packet;
    uint32 *table;
    uint32 top;
    display_draw_spr((sint16)x, 232 - height, 1, 159);
    if (height)
    {
        display_check_packet_space(game_frame.packet_cursor, 40);
        packet = game_frame.packet_cursor;
        game_frame.packet_cursor = packet + 40;
        POLY_F4 *poly = (void *)packet;
        setPolyF4(poly);
        poly->rgbc.code = 40;
        if (height < 16)
        {
            poly->rgbc.r = 0;
            poly->rgbc.g = 255;
        }
        else
        {
            poly->rgbc.r = 255;
            poly->rgbc.g = 0;
        }
        poly->rgbc.b = 0;
        if (height == 64)
        {
            uint32 g = (game_frame.number & 7) < 4 ? 255 : 128;
            poly->rgbc.r = 255;
            poly->rgbc.g = g;
            poly->rgbc.b = 0;
        }
        top = 233 - amount;
        poly->p[0].x = x - 1;
        poly->p[2].x = x - 1;
        table = game_frame.ordering_table;
        poly->p[0].y = top;
        poly->p[1].y = top;
        poly->p[1].x = x + 2;
        poly->p[3].x = x + 2;
        poly->p[2].y = 233;
        poly->p[3].y = 233;
        AddPrim(table + 1, packet);
    }
    return display_draw_spr((sint16)x, 234, 1, 156);
}

uint32 hud_draw_horizontal_gauge(uint32 x, uint32 y, uint32 amount, uint32 maximum, uint32 shade)
{
    FUNCTION_MARKER(0x8004E9E4, "SLES_007.30");
    uint32 fill;
    uint8 *packet;
    uint32 *table;
    uint32 right_x, left_x;
    sint32 color;
    amount = (uint16)amount;
    maximum = (uint16)maximum;
    if (!maximum)
        abort();
    fill = 72 * amount / maximum;
    if ((uint16)fill == 0 && amount)
        fill = 1;
    if ((uint16)fill >= 73)
        fill = 72;
    if ((uint16)fill != 72)
    {
        display_check_packet_space(game_frame.packet_cursor, 40);
        packet = game_frame.packet_cursor;
        game_frame.packet_cursor = packet + 40;
        POLY_G4 *poly = (void *)packet;
        setPolyG4(poly);
        poly->p[0].rgbc.code = 0x38;
        for (uint32 vertex = 0; vertex < 4; ++vertex)
        {
            poly->p[vertex].rgbc.r = 0;
            poly->p[vertex].rgbc.g = 0;
            poly->p[vertex].rgbc.b = (vertex & 1) ? 0 : 128;
        }
        left_x = x + fill + 4;
        right_x = left_x - (fill + 0xFFB8);
        poly->p[0].xy.y = y + 3;
        poly->p[1].xy.y = y + 3;
        table = game_frame.ordering_table;
        poly->p[0].xy.x = left_x;
        poly->p[2].xy.x = left_x;
        poly->p[2].xy.y = y + 8;
        poly->p[3].xy.y = y + 8;
        poly->p[1].xy.x = right_x;
        poly->p[3].xy.x = right_x;
        AddPrim(table + 1, packet);
    }
    color = (sint16)shade;
    return display_draw_shaded_spr((sint16)x, (sint16)y, 1, 155, color, color, color);
}

static uint32 hud_draw_player_energy(PLAYER *actor, uint32 scr_x)
{
    FUNCTION_MARKER(0x8004F1F8, "SLES_007.30");
    return hud_draw_vertical_energy_bar(actor->energy, (sint16)scr_x);
}

uint32 hud_draw_player(PLAYER *actor, uint32 scr_x)
{
    FUNCTION_MARKER(0x8004F220, "SLES_007.30");
    uint32 x = ((sint16)scr_x), i, glyph, visible = 0, timer, r, g, random;
    uint8 *packet;
    uint32 *tag;
    uint32 result, amount, shade = 128, phase;
    display_draw_spr(x + 30, 8, 1, 56);
    display_draw_spr(x + 38, 8, 1, actor->lives + 59);
    for (i = 0; i < 6; ++i)
    {
        glyph = (uint16)(actor->score[i] + 11);
        if (glyph >= 60)
            visible = 1;
        if (visible || i == 5)
            display_draw_spr(x + 8 * i + 62, 8, 1, glyph);
    }
    hud_draw_small_text(x, 40, character_names[actor->character]);
    display_draw_spr(x + 12, 40, 1, 4 * actor->character + actor->portrait + 115);
    if (game_progress.rewards[(uint8)actor->active - 1].shield_frames)
    {
        phase = game_frame.number & 31;
        if (phase >= 16)
            phase = 31 - phase;
        shade += 8 * phase;
    }
    hud_draw_horizontal_gauge((sint16)(x + 30), 24, actor->health, 72, (uint16)shade);
    if (!(game_frame.number & 3))
    {
        timer = game_progress.rewards[(uint8)actor->active - 1].shield_frames;
        if (timer)
        {
            r = 255;
            g = (timer >= 900) << 7;
            if (timer >= 1800)
                g = 255;
            if (timer >= 2700)
            {
                r = 0;
                g = 255;
            }
            for (i = 0; i < 2; ++i)
            {
                random = (9 * (startup_next_random() & 63)) >> 3;
                glyph = startup_next_random() & 1;
                effects_spawn_hud_particle(x + random + 30, 32, 0xFFFFFFFF, 2, glyph, r, g, 0);
            }
        }
    }
    display_draw_spr(x + 39, 51, 1, 199);
    display_draw_spr(x + 45, 38, 1, 28);
    display_draw_spr(x + 53, 40, 1, actor->charges + 59);
    if (actor->weapon)
    {
        amount = actor->uses;
        if (amount != 24)
        {
            display_check_packet_space(game_frame.packet_cursor, 40);
            packet = game_frame.packet_cursor;
            game_frame.packet_cursor = packet + 40;
            POLY_G4 *poly = (void *)packet;
            setPolyG4(poly);
            poly->p[0].rgbc.code = 56;
            for (uint32 vertex = 0; vertex < 4; ++vertex)
            {
                poly->p[vertex].rgbc.r = 0;
                poly->p[vertex].rgbc.g = 0;
                poly->p[vertex].rgbc.b = (vertex & 1) ? 0 : 128;
            }
            poly->p[0].xy.y = 43;
            poly->p[1].xy.y = 43;
            tag = game_frame.ordering_table + 1;
            poly->p[0].xy.x = x + amount + 82;
            poly->p[2].xy.x = x + amount + 82;
            poly->p[2].xy.y = 49;
            poly->p[3].xy.y = 49;
            poly->p[1].xy.x = x + 107;
            poly->p[3].xy.x = x + 107;
            AddPrim(tag, packet);
        }
        display_draw_spr(x + 65, 51, 1, 198);
    }
    result = actor->opponent_timer;
    if (result)
    {
        actor->opponent_timer -= 1;
        return hud_draw_opponent_health(actor->opponent, actor->opponent_health, actor->opponent_max, x);
    }
    return result;
}

void hud_draw_stage(void)
{
    FUNCTION_MARKER(0x80050E48, "SLES_007.30");

    sint32 mode;

    if (track_players)
    {
        if (stage_events.show_results)
        {
            campaign_update_stage_totals();
        }
        else
        {
            hud_draw_pickup_messages();
            hd_anchor(HD_RIGHT);
            hud_draw_radar();
            hd_anchor(HD_CENTER);
            if (players[0].active)
            {
                hd_anchor(HD_LEFT);
                hud_draw_player(&players[0], 30);
                hud_draw_player_energy(&players[0], 30);
            }
            if (players[1].active)
            {
                hd_anchor(HD_PLAYER_RIGHT);
                hud_draw_player(&players[1], 218);
                hd_anchor(HD_SCANOUT_RIGHT);
                hud_draw_player_energy(&players[1], 346);
            }
            hd_anchor(HD_CENTER);
            if (stage_events.boss_visible)
                hud_draw_opponent_health(stage_events.boss_kind, stage_events.boss_health, stage_events.boss_max, 128);
            hd_anchor(HD_TIMER);
            hud_draw_stage_timer();
            hd_anchor(HD_CENTER);
            if (!stage_events.game_over_tick)
            {
                mode = (sint16)stage_events.player_mode;
                if (mode == 2)
                {
                    hud_draw_proximity_warning();
                    mode = (sint16)stage_events.player_mode;
                }
                if (mode == 1)
                {
                    hd_anchor(HD_SCANOUT_RIGHT);
                    hud_draw_route_arrow();
                    hd_anchor(HD_CENTER);
                }
            }
        }
    }
    else
    {
        hud_draw_small_text(228, 239, "CLOSE-UP View");
        hud_draw_solid_tile(0, 0, 384, 16, 0, 0, 0, 1);
        hud_draw_solid_tile(0, 235, 384, 16, 0, 0, 0, 1);
    }
}

static uint32 hud_draw_stage_timer(void)
{
    FUNCTION_MARKER(0x8004F8BC, "SLES_007.30");
    uint32 tens, units;
    if (stage_events.timer_running)
    {
        game_progress.timer_ticks += 1;
        if (game_progress.timer_ticks == 512)
        {
            if (game_progress.time_left)
                game_progress.time_left -= 1;
            game_progress.timer_ticks = 0;
        }
    }
    tens = game_progress.time_left / 10;
    units = game_progress.time_left % 10;
    const SPRITE_DEFINITION *left = textures_get_spr_definition(tens + 245);
    const SPRITE_DEFINITION *right = textures_get_spr_definition(units + 245);
    sint32 span = 28 + left->origin_x - right->origin_x + right->width - 1;
    uint32 x = hd_scanout_width() / 2 - span / 2 + left->origin_x;
    if ((uint32)game_progress.time_left < 10)
    {
        display_draw_shaded_spr(x, 40, 1, tens + 245, 128, 0, 0);
        return display_draw_shaded_spr(x + 28, 40, 1, units + 245, 128, 0, 0);
    }
    display_draw_spr(x, 40, 1, tens + 245);
    return display_draw_spr(x + 28, 40, 1, units + 245);
}

static uint32 hud_draw_radar(void)
{
    FUNCTION_MARKER(0x8004E73C, "SLES_007.30");
    uint32 i;
    sint32 old_x, old_y, shade, height = game_frame.radar_height;
    if (height == 64 && !game_frame.marker_count)
        return 0;
    ReadGeomOffset(&old_x, &old_y);
    height = game_frame.radar_height;
    SetGeomOffset(320, height + 220);
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = 0;
    geometry_workspace.vector.axis[2] = 2720;
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 2720);
    geometry_workspace.vertex.axis[0] = (uint16)((game_camera.rot[0] & 0xFFF) - 640);
    if ((sint16)geometry_workspace.vertex.axis[0] < -639)
        geometry_workspace.vertex.axis[0] = (uint16)-640;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    if (game_frame.marker_count)
    {
        i = 0;
        do
        {
            const RADAR_MARKER *entry = &game_frame.markers[i];
            uint32 dx = entry->x - game_camera.focus.ux, dz = entry->z - game_camera.focus.uz, angle;
            uint32 distance = geometry_get_vector_len_xz(dx, dz);
            angle = geometry_get_heading_from_delta(dx, dz, distance);
            geometry_workspace.vertex.axis[1] = (uint16)0;
            geometry_workspace.vertex.axis[2] = (uint16)(angle - 4096 + game_camera.rot[1] & 0xFFF);
            RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
            geometry_load_rot(0);
            static const GEOMETRY_VERTEX marker[4] = {
                {.val = {-13, -13, 0, 0}},
                {.val = {0, -100, 0, 0}},
                {.val = {0, 6, 0, 0}},
                {.val = {13, -13, 0, 0}},
            };
            uint8 *packet = game_frame.packet_cursor;
            hud_draw_radar_marker(entry->kind);
            hd_record_panel(packet, entry, &geometry_workspace.vertex.val, 2720, marker);
            ++i;
        } while ((uint16)i < (uint32)game_frame.marker_count);
        height = game_frame.radar_height;
        if (height)
            game_frame.radar_height = height - 8;
    }
    else
    {
        height = game_frame.radar_height;
        if (height < 64)
            game_frame.radar_height = height + 8;
    }
    SetGeomOffset(old_x, old_y);
    height = game_frame.radar_height;
    shade = (sint16)(128 - 2 * height);
    display_draw_blended_spr(306, height + 204, 1, 163, shade, shade, shade, 1);
    height = game_frame.radar_height;
    shade = (sint16)(128 - 2 * height);
    return display_draw_shaded_spr(320, height + 220, 3, 162, shade, shade, shade);
}

static uint32 hud_draw_solid_tile(uint32 x, uint32 y, uint32 width, uint32 height, uint32 r, uint32 g, uint32 b, uint32 depth)
{
    FUNCTION_MARKER(0x80018A9C, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 *ot;
    game_frame.packet_cursor = packet + 40;
    TILE *tile = (void *)packet;
    setTile(tile);
    tile->rgbc.code = 0x60;
    tile->rgbc.r = (uint16)r;
    tile->rgbc.g = (uint16)g;
    tile->rgbc.b = (uint16)b;
    ot = game_frame.ordering_table;

    ot += (uint16)depth;
    tile->p[0].x = x;
    tile->p[0].y = y;
    tile->w = width;
    tile->h = height;
    AddPrim(ot, packet);
    return *ot;
}

static void hud_draw_proximity_warning(void)
{
    FUNCTION_MARKER(0x80050134, "SLES_007.30");
    uint32 active = 0;
    sint32 frame;
    if (players[0].active)
        active = (players[0].bands & 3) != 0;
    if (players[1].active && players[1].bands & 3)
        active = 1;
    if (!active)
    {
        stage_events.hint_frame = 0;
        return;
    }
    frame = (sint16)stage_events.hint_frame;
    if (frame >= 31)
        return;
    if (frame == 0 || frame == 15)
        audio_queue_sound(1, 1, 2, 950, 24000, 512);
    if ((uint32)stage_events.hint_frame - 11 >= 4)
        display_draw_spr(290, 80, 1, 161);
    stage_events.hint_frame += 1;
}

static void hud_draw_radar_marker(uint32 kind)
{
    FUNCTION_MARKER(0x8004E570, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 i;
    kind = (uint16)kind;
    game_frame.packet_cursor = packet + 40;
    POLY_G4 *poly = (void *)packet;
    setPolyG4(poly);
    poly->p[0].rgbc.code = 0x38;
    if (kind <= 2)
    {
        for (i = 0; i < 3; ++i)
        {
            poly->p[i].rgbc.r = kind == 1 ? 255 : 0;
            poly->p[i].rgbc.g = kind == 0 ? 255 : 0;
            poly->p[i].rgbc.b = kind == 2 ? 255 : 0;
        }
        poly->p[3].rgbc.r = 255;
        poly->p[3].rgbc.g = 255;
        poly->p[3].rgbc.b = 255;
    }
    /* GTE vector registers consume the low halfword of each Z carrier */
    xport_gte_write_data(0, 0xFFF3FFF3);
    xport_gte_write_data(1, 0);
    xport_gte_write_data(2, 0xFF9C0000);
    xport_gte_write_data(3, 0);
    xport_gte_write_data(4, 0x00060000);
    xport_gte_write_data(5, 0);
    xport_gte_execute(0x280030);
    AddPrim((game_frame.ordering_table + 2), packet);
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    xport_gte_write_data(0, 0xFFF3000D);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    poly->p[3].xy.xy = xport_gte_read_data(14);
}

static uint32 hud_draw_opponent_health(uint32 icon, uint32 amount, uint32 maximum, uint32 x)
{
    FUNCTION_MARKER(0x8004EB88, "SLES_007.30");
    static const uint16 portraits[27] = {136, 128, 135, 130, 129, 132, 133, 131, 134, 127, 138, 141, 144, 153, 153, 148, 147, 146, 139, 140, 145, 150, 149, 142, 143, 152, 151};
    if ((uint16)amount || game_frame.number & 1)
        display_draw_spr((sint16)x + 16, 234, 1, portraits[(uint16)icon]);
    return hud_draw_horizontal_gauge((sint16)(x + 30), 224, (uint16)amount, (uint16)maximum, 128);
}

static uint32 hud_draw_stretched_spr(uint32 x, uint32 y, uint32 depth, uint32 extra_width, uint32 extra_height, uint32 flip, uint32 tex, uint32 shade)
{
    const SPRITE_DEFINITION *desc;
    FUNCTION_MARKER(0x800156A4, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 width, height;
    uint32 left, right, top, bottom, u, v, right_u, bottom_v;
    uint32 *ordering;
    uint32 result;
    game_frame.packet_cursor = packet + 40;
    desc = textures_get_spr_definition(tex);
    width = (sint16)desc->width - 1;
    height = (sint16)desc->height - 1;
    left = flip ? x + ((sint16)desc->origin_x) - width : x - ((sint16)desc->origin_x);
    left -= (sint32)extra_width >> 1;
    right = left + width + extra_width;
    POLY_FT4 *poly = (void *)packet;
    poly->p[1].xy.x = right;
    poly->p[3].xy.x = right;
    poly->p[0].xy.x = left;
    poly->p[2].xy.x = left;
    top = y - ((sint16)desc->origin_y) - ((sint32)extra_height >> 1);
    bottom = top + height + extra_height;
    poly->p[0].xy.y = top;
    poly->p[1].xy.y = top;
    poly->p[2].xy.y = bottom;
    poly->p[3].xy.y = bottom;
    u = desc->u;
    v = desc->v;
    right_u = u + width;
    bottom_v = v + height;
    poly->p[0].uv.u = flip ? right_u : u;
    poly->p[0].uv.v = v;
    poly->p[1].uv.u = flip ? u : right_u;
    poly->p[1].uv.v = v;
    poly->p[2].uv.u = flip ? right_u : u;
    poly->p[2].uv.v = bottom_v;
    poly->p[3].uv.u = flip ? u : right_u;
    poly->p[3].uv.v = bottom_v;
    setPolyFT4(poly);
    poly->rgbc.code = 44;
    poly->p[1].attr = desc->page;
    result = poly->rgbc.code;
    u = desc->clut;
    poly->rgbc.r = shade;
    poly->rgbc.g = shade;
    poly->rgbc.b = shade;
    poly->rgbc.code = result & 0xFC;
    poly->p[0].attr = u;
    if ((sint32)depth >= 2500)
        depth = 2499;
    ordering = game_frame.ordering_table + depth;
    AddPrim(ordering, packet);
    result = *ordering;
    return result;
}

void hud_draw_scrolling_sky_strip(uint32 depth)
{
    FUNCTION_MARKER(0x8004848C, "SLES_007.30");
    uint32 angle = game_camera.rot[0] & 4095, phase;
    sint32 half;
    sint32 bend;
    sint32 x;
    uint32 y;
    if (angle >= 2049)
        angle |= 0xF000;
    half = (sint16)angle >> 1;
    bend = half - (half >> 1);
    if (bend < -96)
        bend = -96;
    if (bend >= 129)
        bend = 128;
    y = (sint16)(stage_events.hud_effect_y - bend);
    x = -((game_camera.rot[1] & 4095) >> 5);
    phase = game_frame.number & 7;
    while (x < 384)
    {
        startup_next_random();
        hud_draw_stretched_spr(x, y, depth, 32, 80, 0, phase + 234, stage_events.sky_scale);
        phase = phase + 1 & 7;
        x = (sint16)(x + 64);
    }
}

static void hud_draw_route_arrow(void)
{
    FUNCTION_MARKER(0x8004FC14, "SLES_007.30");
    PLAYER *player = NULL;
    uint32 aligned = 0, phase, frame;
    uint8 *packet;
    uint32 i;
    uint32 target, camera_y, origin_x, origin_y, command, clut;
    sint32 heading, old_x, old_y, delay;
    if (players[0].active)
        player = &players[0];
    if (players[1].active && (!player || (sint16)player->region < (sint16)players[1].region))
        player = &players[1];
    if (!player)
        return;
    if (player->moving)
    {
        heading = (sint16)geometry_get_signed_angle((sint16)(ground_get_region_heading(((sint16)player->region)) - player->rot.axis[1]));
        if (heading < 0)
            heading = -heading;
        aligned = heading < 256;
    }
    if ((sint16)stage_events.last_region - (sint16)player->region < 2 || aligned)
    {
        stage_events.hint_delay = 0;
        return;
    }
    delay = (sint16)stage_events.hint_delay;
    if (delay < 32)
    {
        stage_events.hint_delay = delay + 1;
        stage_events.hint_frame = 0;
        return;
    }
    phase = stage_events.hint_frame + 1;
    stage_events.hint_frame = phase;
    frame = phase & 63;
    if (frame >= 36)
        return;
    if (frame >= 32)
        frame = 31;
    frame &= 15;
    if (frame == 1 && (sint16)phase >= 91)
        audio_queue_sound(1, 1, 0, 1024, 16000, 512);
    ReadGeomOffset(&old_x, &old_y);
    SetGeomOffset(290, 80);
    geometry_workspace.vertex.axis[0] = game_camera.rot[0];
    camera_y = game_camera.rot[1];
    target = ground_get_region_heading(((sint16)player->region));
    geometry_workspace.vertex.axis[2] = game_camera.roll;
    geometry_workspace.vertex.axis[1] = (uint16)(target - 1024 + camera_y & 4095);
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = 0;
    geometry_workspace.vector.axis[2] = 4080;
    geometry_load_rot(0);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 4080);
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    const SVECTOR angles = geometry_workspace.vertex.val;
    origin_x = textures_get_spr_definition(160)->origin_x;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    game_frame.packet_cursor = packet + 40;
    origin_y = textures_get_spr_definition(160)->origin_y;
    geometry_workspace.vertex.axis[0] = (uint16)(8 * (2 * frame - origin_x));
    geometry_workspace.vertex.axis[1] = (uint16)(0 - 8 * origin_y);
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = 44;
    poly->p[0].xy.xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + 8 * textures_get_spr_definition(160)->width);
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    poly->p[1].attr = textures_get_spr_definition(160)->page;
    poly->p[1].xy.xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + 8 * textures_get_spr_definition(160)->height);
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    command = poly->rgbc.code;
    clut = textures_get_spr_definition(160)->clut;
    poly->rgbc.code = command | 1;
    poly->p[0].attr = clut;
    poly->p[3].xy.xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - 8 * textures_get_spr_definition(160)->width);
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    for (i = 0; i < 4; ++i)
    {
        poly->p[i].uv.u = (uint8)textures_get_spr_definition(160)->u + (i & 1 ? (uint8)textures_get_spr_definition(160)->width - 1 : 0);
        poly->p[i].uv.v = (uint8)textures_get_spr_definition(160)->v + (i & 2 ? (uint8)textures_get_spr_definition(160)->height - 1 : 0);
    }
    poly->p[2].xy.xy = xport_gte_read_data(14);
    if (hd_enabled())
    {
        const SPRITE_DEFINITION *sprite = textures_get_spr_definition(160);
        GEOMETRY_VERTEX corners[4] = {0};
        for (i = 0; i < 4; ++i)
        {
            corners[i].axis[0] = 8 * (2 * frame - origin_x + (i & 1 ? sprite->width : 0));
            corners[i].axis[1] = 8 * ((i & 2 ? sprite->height : 0) - origin_y);
        }
        hd_record_panel(packet, sprite, &angles, 4080, corners);
    }
    AddPrim((game_frame.ordering_table + 1), packet);
    SetGeomOffset(old_x, old_y);
}

uint32 hud_draw_debug_region(void)
{
    uint16 selection;
    uint32 val, tens, units;
    FUNCTION_MARKER(0x8004FB24, "SLES_007.30");
    selection = players[0].tile;
    if (selection == 0xFFFF)
        return 0xFFFF;
    val = ground_get_tile(selection)->region;
    tens = val % 100 / 10;
    units = val % 100 % 10;
    display_draw_spr(8, 200, 1, val / 100 + 59);
    display_draw_spr(16, 200, 1, tens + 59);
    return display_draw_spr(24, 200, 1, units + 59);
}

uint32 hud_measure_text(const char *text)
{
    FUNCTION_MARKER(0x8004ED48, "SLES_007.30");
    sint16 width = 0;
    const char *cursor = text + 1;
    if (*text != 0)
    {
        do
        {
            width = (sint16)(width + 16);
        } while (*cursor++ != 0);
    }
    return width;
}

static uint32 hud_draw_text_character(uint32 x, uint32 y, uint32 character, uint32 r, uint32 g, uint32 b, uint32 depth)
{
    uint32 tex, result;
    tex = 0xFFFF;
    if (character - 65 < 26)
        tex = character + 4;
    if (character == 35)
        tex = 95;
    if (character == 46)
        tex = 96;
    if (character == 58)
        tex = 97;
    if (character == 44)
        tex = 96;
    if (character == 33)
        tex = 112;
    if (character == 63)
        tex = 113;
    if (character == 45)
        tex = 111;
    if (character - 48 < 10)
        tex = character + 51;
    result = (g & 0xFFFF) << 16;
    if ((uint16)tex != 0xFFFF)
        result = display_draw_blended_spr((sint16)x, (sint16)y, 1, tex, (sint16)r, (sint16)g, (sint16)b, (uint16)depth);
    return result;
}

uint32 hud_draw_text(uint32 x, uint32 y, const char *text, uint32 r, uint32 g, uint32 b, uint32 depth)
{
    FUNCTION_MARKER(0x8004EEFC, "SLES_007.30");
    uint32 character = (uint8)*text++, result = 0;
    while (character)
    {
        result = hud_draw_text_character(x, y, character, r, g, b, depth);
        x += 16;
        character = (uint8)*text++;
    }
    return result;
}

static const char *const pickup_messages[] = {
    "AXEL FOUND", "TARA FOUND", "KARO FOUND", "SOME MEAT", "AN APPLE", "SOME FRUITS", "SOME WINE", "A GEM", "A GEM", "A GOLDEN CUP", "GOLD", "GOLD", "GOLD COINS", "SILVER COINS", "A SWORD", "A LONG SWORD", "A HEAVY AXE", "A CROSSBOW", "A KNIVES STICK", "A CANNON", "A DOUBLE SWORD", "MAGIC GAUNTLETS", "A MAGIC PHIAL", "A MAGIC STAR", "2 SECONDS WON",
};

typedef struct PICKUP_NOTICE
{
    uint16 y;
    uint8 message, timer;
} PICKUP_NOTICE;

static PICKUP_NOTICE notices[8];
static uint16 notice_count;

void hud_reset_pickup_messages(void)
{
    notice_count = 0;
}

static uint32 hud_remove_pickup_message(void)
{
    FUNCTION_MARKER(0x80050250, "SLES_007.30");
    if (notice_count >= 2)
    {
        for (uint32 i = 0; i < 7; ++i)
        {
            notices[i] = notices[i + 1];
        }
    }
    return --notice_count;
}

uint32 hud_queue_pickup_message(uint32 item)
{
    FUNCTION_MARKER(0x800502F4, "SLES_007.30");
    while (notice_count >= 8)
    {
        hud_remove_pickup_message();
    }
    if (notice_count)
    {
        sint32 last = (sint16)notices[notice_count - 1].y;
        if (last >= 195)
        {
            for (uint32 i = 0; i < notice_count; ++i)
            {
                notices[i].y = (uint16)(notices[i].y - (last - 194));
            }
        }
    }
    uint32 idx = notice_count;
    notices[idx].message = (uint8)item;
    notices[idx].timer = 96;
    ++notice_count;
    notices[idx].y = 210;
    return 2 * idx;
}

uint32 hud_draw_pickup_messages(void)
{
    FUNCTION_MARKER(0x80050414, "SLES_007.30");
    for (uint32 i = 0; i < notice_count; ++i)
    {
        PICKUP_NOTICE *notice = &notices[i];
        if (notice->message >= sizeof(pickup_messages) / sizeof(pickup_messages[0]))
            abort();
        const char *text = pickup_messages[notice->message];
        sint32 width = (sint16)hud_measure_text(text);
        uint32 color = notice->timer;
        hud_draw_text(192 - (width >> 1), (sint16)notice->y, text, color, color, color, 2);
        if (notice->timer)
        {
            --notice->timer;
            if (game_frame.number & 1)
                --notice->y;
        }
    }
    if (!notices[0].timer && notice_count)
        return hud_remove_pickup_message();
    return notices[0].timer;
}

const char *const character_names[] = {"Axel", "Tara", "Karo"};

uint32 hud_get_small_text_len(const char *text)
{
    FUNCTION_MARKER(0x8004ED20, "SLES_007.30");
    uint32 count = 0;
    while (*text++)
    {
        ++count;
    }
    return ((sint16)count);
}

void hud_draw_small_text(uint32 x, uint32 y, const char *text)
{
    uint32 character, glyph;
    FUNCTION_MARKER(0x8004EDD8, "SLES_007.30");
    character = (uint8)*text++;
    if (!character)
        return;
    do
    {
        glyph = 0xFFFF;
        if (character - 65 < 26)
            glyph = character - 65;
        if (character - 97 < 26)
            glyph = character - 64;
        switch (character)
        {
            case '#':
                glyph = 26;
                break;
            case '.':
                glyph = 27;
                break;
            case ':':
                glyph = 28;
                break;
            case ',':
                glyph = 29;
                break;
            case '!':
                glyph = 30;
                break;
            case '?':
                glyph = 31;
                break;
            case '%':
                glyph = 32;
                break;
        }
        if (character - 48 < 10)
            glyph = character + 11;
        if (glyph != 0xFFFF)
            display_draw_spr((sint16)x, (sint16)y, 1, glyph);
        x = (uint16)(x + 8);
        character = (uint8)*text++;
    } while (character);
}

static uint32 hud_play_cursor_sound(void)
{
    FUNCTION_MARKER(0x8004BFE4, "SLES_007.30");
    return audio_queue_sound(1, 1, 55, 1700, 20000, 512);
}

void hud_run_pause_menu(uint32 player)
{
    FUNCTION_MARKER(0x8004C7C4, "SLES_007.30");
    uint32 held = 0x800;
    uint16 *pad = &pads[(uint16)player].buttons;
    const char *first, *second;
    uint32 keys, width, half_width, brightness;
    uint16 state = 0, choice = 0, done = 0;
    display_set_frame_clear_color(1, 0, 0, 32);
    display_reset_clock();
    audio_pause_voices();
    audio_pause_music();
    hud_play_cursor_sound();
    do
    {
        controls_poll_pads();
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        keys = *pad;
        *pad = (uint16)(keys & ~held);
        held &= keys;
        if (state == 0)
        {
            first = "PAUSED";
            width = hud_measure_text(first);
            hud_draw_text(192 - ((sint32)width >> 1), 100, "PAUSED", 128, 128, 128, 0);
            keys = *pad;
            if (keys & 0x800)
            {
                done = 1;
                held = 0x800;
                hud_play_cursor_sound();
            }
            else if (keys & 0x100)
            {
                state = 1;
                held = 0x100;
                choice = 0;
                hud_play_cursor_sound();
            }
        }
        else if (state == 1)
        {
            brightness = choice == 0 ? 128 : 48;
            first = "CONTINUE";
            width = hud_measure_text(first);
            second = "QUIT";
            width += hud_measure_text(second) + 32;
            half_width = (sint32)(width << 16) >> 17;
            hud_draw_text(192 - half_width, 100, "CONTINUE", brightness, 0, 0, 0);
            brightness = choice == 1 ? 128 : 48;
            width = hud_measure_text("CONTINUE");
            hud_draw_text(width - half_width + 224, 100, "QUIT", brightness, 0, 0, 0);
            if (*pad & 0x8000)
            {
                choice = 0;
                held = 0xFFFF;
                hud_play_cursor_sound();
            }
            if (*pad & 0x2000)
            {
                choice = 1;
                held = 0xFFFF;
                hud_play_cursor_sound();
            }
            if (*pad & 0x40)
            {
                if (choice)
                {
                    state = 2;
                    held = 0xFFFF;
                    choice = 1;
                }
                else
                {
                    done = 1;
                    held = 0x840;
                }
                hud_play_cursor_sound();
            }
        }
        else if (state == 2)
        {
            first = "QUIT GAME?";
            width = hud_measure_text(first);
            hud_draw_text(192 - ((sint32)width >> 1), 100, "QUIT GAME?", 128, 128, 128, 0);
            first = "YES";
            width = hud_measure_text(first);
            second = "NO";
            width += hud_measure_text(second) + 32;
            half_width = (sint32)(width << 16) >> 17;
            brightness = choice == 0 ? 128 : 48;
            hud_draw_text(192 - half_width, 128, "YES", brightness, 0, 0, 0);
            brightness = choice == 1 ? 128 : 48;
            width = hud_measure_text("YES");
            hud_draw_text(width - half_width + 224, 128, "NO", brightness, 0, 0, 0);
            if (*pad & 0x8000)
            {
                choice = 0;
                held = 0xFFFF;
                hud_play_cursor_sound();
            }
            if (*pad & 0x2000)
            {
                choice = 1;
                held = 0xFFFF;
                hud_play_cursor_sound();
            }
            if (*pad & 0x40)
            {
                done = 1;
                held = 0xFFFF;
                hud_play_cursor_sound();
                if (!choice)
                    game_progress.exit_reason = 1;
            }
        }
        audio_flush_sound_queue(5);
        DrawSync(0);
        PutDispEnv(game_frame.active_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, 2 * DISPLAY_FIELD);
        game_frame.number += 1;
        game_frame.buffer ^= 1;
    } while (!done || held);
    audio_resume_music();
    audio_resume_voices();
    display_reset_clock();
    display_set_frame_clear_color(1, 0, 0, 0);
}

static uint32 hud_get_high_score_rank(uint32 slot, uint32 *output)
{
    FUNCTION_MARKER(0x8004C020, "SLES_007.30");
    uint32 score = 0, i, rank = 0;
    for (i = 0; i < 6; ++i)
    {
        score = 10 * score - 48 + players[(uint16)slot].score[i];
    }
    *output = score;
    for (i = 0; i < 10; ++i)
    {
        if ((sint32)high_scores[9 - i].score < (sint32)score)
            rank = 10 - i;
    }
    return rank & 255;
}

static void hud_enter_high_score(uint32 slot, uint32 state, uint32 score)
{
    FUNCTION_MARKER(0x8004C0DC, "SLES_007.30");
    uint32 rank = state - 1 & 255, held = 0, cursor = 0, done = 0, i;
    HIGH_SCORE *entry = &high_scores[rank];
    PLAYER *player = &players[(uint16)slot];
    uint16 *pad = &pads[(uint16)slot].buttons;
    if (rank < 9)
    {
        for (i = 9; i > rank; --i)
        {
            high_scores[i] = high_scores[i - 1];
        }
    }
    entry->character = player->character;
    uint8 stage = (uint8)game_progress.stage;
    entry->score = score;
    entry->stage = stage;
    display_set_frame_clear_color(1, 0, 0, 32);
    display_reset_clock();
    audio_pause_voices();
    audio_pause_music();
    for (i = 0; i < 5; ++i)
    {
        entry->name[i] = '.';
    }
    do
    {
        const char *text;
        uint32 keys;
        sint32 width;
        uint8 *packet;
        uint32 phase;
        uint32 x;
        uint32 character;
        uint32 *ordering;
        controls_poll_pads();
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        keys = *pad;
        *pad = (uint16)(keys & ~held);
        held &= keys;
        text = "CONGRATULATIONS";
        width = hud_measure_text(text);
        hud_draw_text(192 - (width >> 1), 16, "CONGRATULATIONS", 128, 128, 128, 0);
        text = (uint16)slot ? "PLAYER 2" : "PLAYER 1";
        width = hud_measure_text(text);
        hud_draw_text(192 - (width >> 1), 32, (uint16)slot ? "PLAYER 2" : "PLAYER 1", 128, 128, 128, 0);
        text = "ENTER YOUR NAME";
        width = hud_measure_text(text);
        hud_draw_text(192 - (width >> 1), 64, "ENTER YOUR NAME", 128, 128, 128, 0);
        /* the original digit scan continues into the opponent byte */
        for (i = 0; i <= 6 && (character = i == 6 ? (uint8)player->opponent : player->score[i]) != 0; ++i)
        {
            hud_draw_text_character(176 + 16 * i, 104, character, 128, 128, 128, 0);
        }
        display_draw_spr(128, 180, 1, 4 * player->character + 118);
        for (i = 0; i < sizeof(entry->name) && entry->name[i]; ++i)
        {
            hud_draw_text_character(176 + 16 * i, 160, entry->name[i], 128, 128, 128, 0);
        }
        display_check_packet_space(game_frame.packet_cursor, 40);
        packet = game_frame.packet_cursor;
        game_frame.packet_cursor = packet + 40;
        POLY_F4 *poly = (void *)packet;
        setPolyF4(poly);
        poly->rgbc.code = 40;
        phase = game_frame.number & 63;
        if (phase >= 32)
            phase = 64 - phase;
        poly->rgbc.g = 2 * phase + 128;
        poly->rgbc.r = 0;
        poly->rgbc.b = 0;
        x = 16 * cursor + 176;
        ordering = game_frame.ordering_table + 8;
        poly->p[0].x = x;
        poly->p[2].x = x;
        poly->p[0].y = 160;
        poly->p[1].x = x + 16;
        poly->p[1].y = 160;
        poly->p[2].y = 176;
        poly->p[3].x = x + 16;
        poly->p[3].y = 176;
        AddPrim(ordering, packet);
        if (*pad & 0x8000 && cursor)
        {
            --cursor;
            hud_play_cursor_sound();
            held = 0x8000;
        }
        if (*pad & 0x2000 && cursor < 4)
        {
            ++cursor;
            hud_play_cursor_sound();
            held = 0x2000;
        }
        keys = *pad;
        character = entry->name[cursor];
        if (keys & 0x1000)
        {
            held = 0x1000;
            hud_play_cursor_sound();
            character = character == 46 ? 65 : character == 90 ? 46 : character + 1 & 255;
        }
        if (*pad & 0x4000)
        {
            held = 0x4000;
            hud_play_cursor_sound();
            character = character == 46 ? 90 : character == 65 ? 46 : character - 1 & 255;
        }
        if (*pad & 0x800)
        {
            held = 0x800;
            hud_play_cursor_sound();
            done = 1;
        }
        entry->name[cursor] = (uint8)character;
        audio_flush_sound_queue(5);
        DrawSync(0);
        PutDispEnv(game_frame.active_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, 2 * DISPLAY_FIELD);
        game_frame.number += 1;
        game_frame.buffer ^= 1;
    } while (!done || held);
    audio_resume_music();
    audio_resume_voices();
    display_reset_clock();
    display_set_frame_clear_color(1, 0, 0, 0);
}

uint32 hud_check_high_scores(void)
{
    FUNCTION_MARKER(0x8004C720, "SLES_007.30");
    uint32 idx = 0, argument;
    do
    {
        uint32 slot = (uint16)idx;
        if (game_progress.rewards[slot].high_score_state == 1)
        {
            uint32 result = hud_get_high_score_rank(slot, &argument) & 0xFF;
            if (result != 0)
                hud_enter_high_score(slot, result, argument);
            game_progress.rewards[slot].high_score_state = 2;
        }
        ++idx;
    } while ((uint16)idx < 2);
    return 0;
}

static const char *const stage_labels[] = {
    "LEVEL FORET1", "LEVEL FORET2", "LEVEL FORET3", "LEVEL VILLE1", "LEVEL VILLE2", "LEVEL VILLE3", "LEVEL VILLE4", "LEVEL BONUS1", "LEVEL ARENE1", "LEVEL ARENE2", "LEVEL ARENE3", "LEVEL ARENE4", "LEVEL EGLISE1", "LEVEL EGLISE2", "LEVEL EGLISE3", "LEVEL EGLISE4", "LEVEL FINAL1", "LEVEL FINAL2", "LEVEL FINAL3", "LEVEL FINAL4", "LEVEL FINAL5", "LEVEL FINAL6", "LEVEL BONUS2", "LEVEL BONUS3",
};

static const char *const weapon_labels[] = {
    "ARME POING",
    "ARME LONGUE EPEE",
    "ARME EPEE",
    "ARME HACHE",
    "ARME ARBALETTE",
    "ARME BATON",
    "ARME CANON",
    "ARME SABRE",
    "ARME GANT",
};

static const char *const enemy_labels[] = {
    "NMI NORMAL",
    "NMI FAIBLE",
};

static const char *const player_labels[] = {
    "P1:AXEL P2:NONE",
    "P1:TINA P2:NONE",
    "P1:KARO P2:NONE",
    "P1:AXEL P2:TINA",
    "P1:AXEL P2:KARO",
    "P1:KARO P2:TINA",
};

static void hud_draw_stage_select_text(const char *const *table, uint32 selection, uint32 y)
{
    const char *text = table[(uint16)selection];
    hud_draw_text(((sint16)(192 - ((sint32)hud_measure_text(text) >> 1))), y, text, 128, 128, 128, 2);
}

uint32 hud_select_stage(void)
{
    FUNCTION_MARKER(0x8004D35C, "SLES_007.30");
    static const char *const *const tables[4] = {stage_labels, weapon_labels, enemy_labels, player_labels};
    static const uint32 maximum[4] = {23, 8, 1, 5};
    uint32 values[4] = {0, 0, 0, 0}, row = 0, held = 0, pulse, i, buffer, frame;
    textures_reset_tex_counts();
    textures_load_spr_bank(17, 0, 1000);
    textures_upload_tex_pages();
    audio_reset_sound_queue();
    game_frame.fade_level = 254;
    game_frame.fade_step = -64;
    game_frame.number = 0;
    game_frame.buffer = 0;
    display_reset_clock();
    game_frame.fade_blend = 2;
    display_set_frame_clear_color(1, 0, 0, 0);
    audio_set_fade(256, 0, 256, 0);
    while (((sint16)game_frame.fade_level) != 255 || game_frame.fade_step)
    {
        controls_poll_pads();
        if (pads[0].buttons)
        {
            if (held)
                pads[0].buttons = 0;
        }
        else
            held = 0;
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        pulse = game_frame.number & 63;
        if (pulse >= 32)
            pulse = 64 - pulse;
        hud_draw_solid_tile(0, ((sint16)(20 * row + 79)), 384, 18, (uint16)(pulse + 64), 0, 0, 16);
        for (i = 0; i < 4; ++i)
        {
            hud_draw_stage_select_text(tables[i], values[i], 80 + 20 * i);
        }
        if (pads[0].buttons & 0x1000)
        {
            held = 1;
            if ((uint16)row)
                --row;
        }
        if (pads[0].buttons & 0x4000)
        {
            held = 1;
            if ((uint16)row != 3)
                ++row;
        }
        if (pads[0].buttons & 0x10)
        {
            held = 1;
            if ((uint16)row < 4 && (uint16)values[row])
                --values[row];
        }
        if (pads[0].buttons & 0x40)
        {
            held = 1;
            if ((uint16)row < 4 && (uint16)values[row] < maximum[row])
                ++values[row];
        }
        if (!game_frame.fade_step && pads[0].buttons & 0x800)
            game_frame.fade_step = 8;
        display_draw_fade();
        DrawSync(0);
        PutDispEnv(game_frame.active_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, DISPLAY_FIELD);
        buffer = game_frame.buffer;
        frame = game_frame.number;
        game_frame.buffer = buffer ^ 1;
        game_frame.number = frame + 1;
    }
    display_set_frame_clear_color(0, 0, 0, 0);
    display_clear_framebuffers();
    game_progress.stage = values[0];
    game_progress.override_strength = values[2];
    players[0].weapon = values[1];
    players[1].weapon = values[1];
    players[0].active = 1;
    players[1].active = 0;
    switch (values[3])
    {
        case 0:
        case 1:
        case 2:
            players[0].character = values[3];
            break;
        case 3:
            players[1].character = 1;
            players[0].character = 0;
            players[1].active = 2;
            break;
        case 4:
            players[0].character = 0;
            players[1].character = 2;
            players[1].active = 2;
            break;
        case 5:
            players[0].character = 2;
            players[1].character = 1;
            players[1].active = 2;
            break;
    }
    audio_set_fade(0x8000, (uint32)-16, 0x8000, (uint32)-16);
    audio_advance_fade(1);
    return 0;
}
