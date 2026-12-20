#include "ovl_arena.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "ground.h"
#include "models.h"
#include "objects.h"
#include "ovl_forest.h"
#include "scenery.h"
#include "stage_script.h"
#include "textures.h"
#include "weather.h"

static uint32 arena_load_actor_bank14(void);
static uint32 arena_load_actor_bank15(void);
static uint32 arena_load_actor_bank12(void);
static uint32 arena_load_stage11_bank26(void);
static uint32 arena_spawn_sky_glow(uint32 region, uint32 angle_offset, uint32 scr_y);

static uint32 arena_load_res(void)
{
    models_load(748, 490, 300, 300, 300, 1);
    models_load(749, 491, 370, 370, 370, 1);
    models_build_col_spheres(490, 100, 100, 100);
    return models_build_col_spheres(491, 80, 80, 80);
}

static uint32 arena_init_sound(void)
{
    if ((sint16)stage_sound_bank != 2)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        stage_events.ambient_samples[1] = 66;
        stage_events.wind_sample = 67;
        stage_events.region_samples[1] = 68;
        stage_events.ambient_samples[2] = 69;
        audio_set_sample_loop(66, 0);
        audio_set_sample_loop(stage_events.wind_sample, 0);
        audio_set_sample_loop(stage_events.ambient_samples[2], 0);
        audio_load_sound_bank(169, 66, 4);
        stage_sound_bank = 2;
    }
    return 2;
}

/* Native helper for the repeated camera stores */
static void arena_init_camera(uint32 height)
{
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= height;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
}

/* Native helper for the repeated script stores */
static void arena_init_script(uint32 scene)
{
    uint32 count = ground.region_count;
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_script_begin(scene);
    stage_events.last_region = (uint16)(count - 1);
}

uint32 arena_begin_stage8(void)
{
    textures_reset_tex_counts();
    arena_init_sound();
    campaign_load_actor_bank4();
    campaign_load_actor_bank7();
    campaign_load_actor_bank11();
    arena_load_actor_bank14();
    arena_load_actor_bank15();
    arena_load_res();
    scenery_register_texs(750);
    textures_upload_tex_pages();
    scenery_load(750);
    ground_load(751, 0, 0);
    camera_load_regions(752);
    campaign_initialize_stage(1);
    arena_init_camera(8000);
    weather_initialize_rain();
    arena_init_script(8);
    forest_set_sky_height(0, 255, 96);
    effects_spawn_flame_spr((uint32)-90048, (uint32)-3236, 803, 1, 3, 5, 0, 0, 31);
    effects_spawn_flame_spr((uint32)-84104, (uint32)-4571, (uint32)-1257, 1, 3, 5, 0, 0, 31);
    effects_spawn_flame_spr((uint32)-76087, (uint32)-4574, (uint32)-1257, 1, 3, 5, 0, 0, 31);
    effects_spawn_flame_spr((uint32)-68124, (uint32)-4574, (uint32)-1257, 1, 3, 5, 0, 0, 31);
    audio_spawn_ambient_sound(0, 20, stage_events.ambient_samples[1], 1400, 23000);
    audio_spawn_region_sound(0, 20, 55, 850, 15000, 60);
    audio_spawn_ambient_sound(30, 72, stage_events.ambient_samples[2], 800, 15000);
    return audio_spawn_region_sound(30, 72, stage_events.region_samples[1], 800, 26000, 160);
}

uint32 arena_begin_stage9(void)
{
    textures_reset_tex_counts();
    arena_init_sound();
    campaign_load_actor_banks5_and_6();
    arena_load_actor_bank10();
    arena_load_actor_bank12();
    arena_load_actor_bank14();
    arena_load_actor_bank15();
    arena_load_res();
    scenery_register_texs(753);
    textures_upload_tex_pages();
    scenery_load(753);
    ground_load(754, 0, 0);
    camera_load_regions(755);
    campaign_initialize_stage(2);
    arena_init_camera(4000);
    weather_initialize_rain();
    arena_init_script(9);
    forest_set_sky_height(0, 255, 96);
    audio_spawn_ambient_sound(8, 57, stage_events.ambient_samples[2], 800, 15000);
    return audio_spawn_region_sound(8, 57, stage_events.region_samples[1], 800, 26000, 160);
}

uint32 arena_begin_stage10(void)
{
    textures_reset_tex_counts();
    arena_init_sound();
    campaign_load_actor_bank9();
    arena_load_actor_bank10();
    campaign_load_actor_bank11();
    arena_load_actor_bank12();
    arena_load_actor_bank14();
    arena_load_actor_bank15();
    arena_load_actor_bank16();
    arena_load_res();
    scenery_register_texs(756);
    textures_upload_tex_pages();
    scenery_load(756);
    ground_load(757, 0, 0);
    camera_load_regions(758);
    campaign_initialize_stage(1);
    arena_init_camera(8000);
    weather_initialize_rain();
    arena_init_script(10);
    forest_set_sky_height(0, 255, 128);
    effects_spawn_flame_spr((uint32)-35775, (uint32)-3507, 5566, 1, 3, 5, 0, 0, 22);
    effects_spawn_flame_spr((uint32)-16929, (uint32)-4505, 5815, 1, 3, 5, 0, 0, 22);
    effects_spawn_flame_spr((uint32)-28015, (uint32)-4743, 7415, 1, 3, 5, 0, 0, 22);
    effects_spawn_flame_spr((uint32)-14628, (uint32)-2154, (uint32)-2184, 1, 3, 5, 0, 0, 22);
    effects_spawn_flame_spr(2210, (uint32)-5495, 5548, 1, 3, 5, 0, 0, ground.region_count);
    effects_spawn_flame_spr(15023, (uint32)-4335, 7239, 1, 3, 5, 0, 0, ground.region_count);
    effects_spawn_flame_spr(21224, (uint32)-4000, 5741, 1, 3, 5, 0, 0, ground.region_count);
    effects_spawn_flame_spr(29008, (uint32)-5294, 7214, 1, 3, 5, 0, 36, ground.region_count);
    effects_spawn_flame_spr(31897, (uint32)-5294, 8476, 1, 3, 5, 0, 36, ground.region_count);
    effects_spawn_flame_spr(39009, (uint32)-5294, 8476, 1, 3, 5, 0, 36, ground.region_count);
    effects_spawn_flame_spr(41897, (uint32)-5294, 7214, 1, 3, 5, 0, 36, ground.region_count);
    audio_spawn_ambient_sound(0, 50, stage_events.ambient_samples[1], 1400, 23000);
    return audio_spawn_region_sound(0, 50, 55, 850, 15000, 60);
}

uint32 arena_begin_stage11(void)
{
    textures_reset_tex_counts();
    arena_init_sound();
    campaign_load_actor_banks5_and_6();
    arena_load_actor_bank10();
    arena_load_stage11_bank26();
    scenery_register_texs(759);
    textures_upload_tex_pages();
    scenery_load(759);
    ground_load(760, 0, 0);
    camera_load_regions(761);
    campaign_initialize_stage(2);
    arena_init_camera(8000);
    arena_initialize_snow();
    arena_init_script(11);
    forest_set_sky_height(0, 255, 128);
    return arena_spawn_sky_glow(25, 90, 210);
}

static uint32 arena_load_actor_bank14(void)
{
    FUNCTION_MARKER(0x80049C08, "SLES_007.30");
    audio_reset_actor_sounds(14, 700);
    actor_sounds[14][1].sample = 6;
    actor_sounds[14][2].sample = 6;
    actor_sounds[14][4].sample = 9;
    actor_sounds[14][5].sample = 34;
    actor_sounds[14][0].sample = 5;
    actor_sounds[14][3].sample = 5;
    actor_sounds[14][6].sample = 47;
    models_reset_bone_scales();
    bone_scales[8][1] = 200;
    bone_scales[8][0] = 200;
    bone_scales[8][2] = 100;
    return models_load_skeletal(370, 371, 369, 282, 400, 400, 400, 14, 2);
}

static uint32 arena_load_actor_bank15(void)
{
    FUNCTION_MARKER(0x80049CD4, "SLES_007.30");
    audio_reset_actor_sounds(15, 700);
    /* The original also writes the preceding resource's fields */
    actor_sounds[14][1].sample = 6;
    actor_sounds[14][2].sample = 6;
    actor_sounds[15][4].sample = 9;
    actor_sounds[15][5].sample = 34;
    actor_sounds[14][0].sample = 5;
    actor_sounds[14][3].sample = 5;
    actor_sounds[15][6].sample = 47;
    models_reset_bone_scales();
    bone_scales[8][1] = 600;
    bone_scales[8][0] = 600;
    bone_scales[8][2] = 100;
    return models_load_skeletal(387, 388, 386, 297, 400, 400, 400, 15, 2);
}

static uint32 arena_load_actor_bank12(void)
{
    FUNCTION_MARKER(0x80049A30, "SLES_007.30");
    audio_reset_actor_sounds(12, 700);
    actor_sounds[12][0].pitch = 1200;
    actor_sounds[12][2].pitch = 1200;
    actor_sounds[12][3].pitch = 1200;
    actor_sounds[12][4].sample = 60;
    actor_sounds[12][0].sample = 58;
    actor_sounds[12][1].sample = 59;
    actor_sounds[12][1].pitch = 700;
    actor_sounds[12][2].sample = 58;
    actor_sounds[12][3].sample = 58;
    actor_sounds[12][5].sample = 58;
    actor_sounds[12][5].pitch = 1300;
    actor_sounds[12][6].sample = 59;
    actor_sounds[12][6].pitch = 700;
    models_reset_bone_scales();
    bone_scales[1][1] = 200;
    bone_scales[1][0] = 200;
    bone_scales[1][2] = 200;
    bone_scales[2][1] = 200;
    bone_scales[2][0] = 200;
    bone_scales[2][2] = 200;
    bone_scales[3][1] = 200;
    bone_scales[3][0] = 200;
    bone_scales[3][2] = 200;
    return models_load_skeletal(328, 329, 327, 244, 370, 370, 370, 12, 2);
}

uint32 arena_load_actor_bank16(void)
{
    FUNCTION_MARKER(0x80049DA0, "SLES_007.30");
    audio_reset_actor_sounds(16, 700);
    actor_sounds[16][0].pitch = 1200;
    actor_sounds[16][1].pitch = 1200;
    actor_sounds[16][2].pitch = 1200;
    actor_sounds[16][3].pitch = 1200;
    actor_sounds[16][4].sample = 33;
    actor_sounds[16][0].sample = 35;
    actor_sounds[16][1].sample = 35;
    actor_sounds[16][2].sample = 35;
    actor_sounds[16][3].sample = 35;
    actor_sounds[16][4].pitch = 1300;
    models_reset_bone_scales();
    bone_scales[1][1] = 200;
    bone_scales[1][0] = 200;
    bone_scales[1][2] = 200;
    bone_scales[2][1] = 200;
    bone_scales[2][0] = 200;
    bone_scales[2][2] = 200;
    return models_load_skeletal(404, 405, 403, 312, 800, 800, 800, 16, 2);
}

static uint32 arena_load_stage11_bank26(void)
{
    FUNCTION_MARKER(0x8004A664, "SLES_007.30");
    audio_reset_actor_sounds(26, 700);
    actor_sounds[26][0].sample = 36;
    actor_sounds[26][1].sample = 36;
    actor_sounds[26][2].sample = 37;
    actor_sounds[26][3].sample = 37;
    actor_sounds[26][4].sample = 44;
    actor_sounds[26][5].sample = 48;
    actor_sounds[26][6].sample = 48;
    models_reset_bone_scales();
    bone_scales[1][1] = 300;
    bone_scales[1][0] = 300;
    bone_scales[1][2] = 300;
    bone_scales[2][1] = 300;
    bone_scales[2][0] = 300;
    bone_scales[2][2] = 300;
    return models_load_skeletal(595, 596, 594, 451, 500, 500, 500, 26, 2);
}

uint32 arena_load_actor_bank10(void)
{
    FUNCTION_MARKER(0x800498AC, "SLES_007.30");
    audio_reset_actor_sounds(10, 700);
    actor_sounds[10][0].sample = 39;
    actor_sounds[10][1].sample = 39;
    actor_sounds[10][2].sample = 40;
    actor_sounds[10][3].sample = 40;
    actor_sounds[10][4].sample = 41;
    actor_sounds[10][5].sample = 42;
    models_reset_bone_scales();
    bone_scales[2][1] = 200;
    bone_scales[2][0] = 200;
    bone_scales[2][2] = 200;
    bone_scales[3][1] = 200;
    bone_scales[3][0] = 200;
    bone_scales[3][2] = 200;
    bone_scales[9][1] = 200;
    bone_scales[9][0] = 200;
    return models_load_skeletal(294, 295, 293, 214, 400, 400, 400, 10, 2);
}

static uint32 arena_spawn_sky_glow(uint32 region, uint32 angle_offset, uint32 scr_y)
{
    FUNCTION_MARKER(0x80029C3C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    if (node)
    {
        node->kind = 42;
        node->glow.region = region;
        node->glow.angle = angle_offset;
        node->glow.scr_y = scr_y;
    }
    return 42;
}

uint32 arena_initialize_snow(void)
{
    FUNCTION_MARKER(0x8002F520, "SLES_007.30");
    uint32 i;
    weather = weather_allocate(96);
    for (i = 0; i < 96; ++i)
    {
        WEATHER_PARTICLE *node = &weather[i];
        node->pos.x = randPSX() & 511;
        node->pos.y = randPSX() & 511;
        node->pos.z = randPSX() & 511;
        node->vertices[0].axis[0] = -5 - ((uint32)randPSX() & 7);
        node->vertices[1].axis[0] = 5 + (randPSX() & 7);
        node->vertices[2].axis[0] = -5 - ((uint32)randPSX() & 7);
        node->vertices[0].axis[1] = -5 - ((uint32)randPSX() & 7);
        node->vertices[1].axis[1] = -5 - ((uint32)randPSX() & 7);
        node->vertices[2].axis[1] = 5 + (randPSX() & 7);
        node->vertices[0].axis[2] = randPSX() & 31;
        node->vertices[1].axis[2] = randPSX() & 31;
        node->vertices[2].axis[2] = randPSX() & 31;
    }
    return 0;
}

static uint32 arena_draw_scaled_spr(uint32 x, uint32 y, uint32 depth, uint32 scale, uint32 blend, uint32 spr, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8001599C, "SLES_007.30");
    const SPRITE_DEFINITION *desc = textures_get_spr_definition(spr);
    uint8 *packet;
    uint32 right, bottom, u, v, page;
    uint32 *order;
    sint32 product, low;
    uint32 width = (sint16)desc->width - 1;
    uint32 height = (sint16)desc->height - 1;
    product = ((sint16)desc->origin_x) * scale;
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    x -= product / 128;
    low = product = ((sint16)desc->origin_y) * scale;
    /* The original conditionally replaces LO before the following MFLO */
    if (product < 0)
        low = width * scale;
    y -= product / 128;
    product = low;
    if (product < 0)
        low = height * scale;
    right = x + product / 128;
    bottom = y + low / 128;
    POLY_FT4 *poly = (void *)packet;
    poly->p[2].xy.y = bottom;
    poly->p[3].xy.y = bottom;
    poly->p[0].xy.x = x;
    poly->p[0].xy.y = y;
    poly->p[1].xy.x = right;
    poly->p[1].xy.y = y;
    poly->p[2].xy.x = x;
    poly->p[3].xy.x = right;
    u = desc->u;
    v = desc->v;
    setPolyFT4(poly);
    poly->rgbc.code = 44;
    poly->p[0].uv.u = u;
    poly->p[0].uv.v = v;
    poly->p[1].uv.u = u + width;
    poly->p[1].uv.v = v;
    poly->p[2].uv.u = u;
    poly->p[2].uv.v = v + height;
    poly->p[3].uv.u = u + width;
    poly->p[3].uv.v = v + height;
    poly->rgbc.code = (uint16)blend ? 46 : 44;
    poly->p[1].attr = desc->page;
    page = desc->clut;
    poly->rgbc.r = r;
    poly->rgbc.g = g;
    poly->rgbc.b = b;
    poly->p[0].attr = page;
    if ((sint32)depth >= 2500)
        depth = 2499;
    if ((uint16)blend)
        poly->p[1].attr |= game_frame.blend_pages[(uint16)blend - 1];
    order = game_frame.ordering_table + depth;
    AddPrim(order, packet);
    return *order;
}

uint32 arena_update_sky_glow(OBJECT *node)
{
    FUNCTION_MARKER(0x8003AC24, "SLES_007.30");
    uint32 region = game_camera.gallery_tile, difference, angle;
    sint32 delta, intensity, horizontal, vertical;
    if (region == 0xFFFF)
        return 0xFFFF;
    difference = ground_get_tile(region)->region - node->glow.region;
    if ((uint16)(difference + 15) >= 31)
        return difference << 16;
    delta = (sint16)difference;
    if (delta < 0)
        delta = -delta;
    intensity = (sint16)(((sint16)(128 - 8 * delta)) * stage_events.sky_scale);
    intensity /= 128;
    horizontal = (sint16)((740 - game_camera.rot[1] & 4095) - 740);
    horizontal >>= 1;
    angle = game_camera.rot[0] & 4095;
    if (angle >= 2049)
        angle |= 0xF000;
    if ((uint32)(horizontal + 216) >= 433)
        return 0;
    vertical = (sint16)(((sint16)angle >> 1) + node->glow.angle);
    arena_draw_scaled_spr(192 - 3 * horizontal / 4, ((sint16)node->glow.scr_y) - 3 * vertical / 4, 48, 64, 4, 279, intensity, intensity, intensity);
    arena_draw_scaled_spr(192 - horizontal / 2, ((sint16)node->glow.scr_y) - vertical / 2, 48, 100, 4, 279, intensity, intensity, 0);
    return arena_draw_scaled_spr(192 - (sint16)(horizontal / 3), ((sint16)node->glow.scr_y) - (sint16)(vertical / 3), 48, 128, 4, 279, intensity, intensity / 2, 0);
}
