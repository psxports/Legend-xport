#include "ovl_final.h"
#include "animated_surface.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "geometry.h"
#include "ground.h"
#include "models.h"
#include "objects.h"
#include "ovl_arena.h"
#include "ovl_church.h"
#include "ovl_forest.h"
#include "player.h"
#include "scenery.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"
#include "weather.h"

static uint32 final_spawn_second_flare(void);
static uint32 final_spawn_tremor_zone(uint32 first, uint32 last);
static uint32 final_spawn_falling_trail_zone(uint32 first, uint32 last);
static uint32 final_init_drifting_particles(void);

static uint32 final_load_actor_bank22(void)
{
    FUNCTION_MARKER(0x8004A184, "SLES_007.30");
    audio_reset_actor_sounds(22, 700);
    actor_sounds[22][0].sample = 31;
    actor_sounds[22][1].sample = 31;
    actor_sounds[22][2].sample = 32;
    actor_sounds[22][3].sample = 32;
    actor_sounds[22][4].sample = 33;
    actor_sounds[22][5].sample = 35;
    actor_sounds[22][6].sample = 47;
    models_reset_bone_scales();
    bone_scales[8][1] = 400;
    bone_scales[8][0] = 400;
    bone_scales[9][1] = 400;
    bone_scales[9][0] = 400;
    bone_scales[8][2] = 120;
    bone_scales[9][2] = 120;
    return models_load_skeletal(494, 495, 493, 392, 350, 350, 350, 22, 2);
}

static uint32 final_load_actor_bank23(void)
{
    FUNCTION_MARKER(0x8004A268, "SLES_007.30");
    audio_reset_actor_sounds(23, 450);
    actor_sounds[23][4].sample = 38;
    actor_sounds[23][0].sample = 36;
    actor_sounds[23][1].sample = 36;
    actor_sounds[23][2].sample = 37;
    actor_sounds[23][3].sample = 37;
    actor_sounds[23][4].pitch = 350;
    actor_sounds[23][5].sample = 36;
    actor_sounds[23][5].pitch = 350;
    actor_sounds[23][6].sample = 37;
    actor_sounds[23][6].pitch = 350;
    models_reset_bone_scales();
    return models_load_skeletal(509, 510, 508, 405, 300, 300, 300, 23, 2);
}

static uint32 final_load_actor_bank25(void)
{
    FUNCTION_MARKER(0x8004A328, "SLES_007.30");
    audio_reset_actor_sounds(25, 500);
    actor_sounds[25][0].sample = 36;
    actor_sounds[25][1].sample = 36;
    actor_sounds[25][2].sample = 37;
    actor_sounds[25][3].sample = 37;
    actor_sounds[25][4].sample = 38;
    actor_sounds[25][5].sample = 36;
    actor_sounds[25][6].sample = 37;
    models_reset_bone_scales();
    bone_scales[8][1] = 200;
    bone_scales[8][0] = 200;
    bone_scales[8][2] = 200;
    bone_scales[9][1] = 200;
    bone_scales[9][0] = 200;
    bone_scales[9][2] = 200;
    return models_load_skeletal(544, 545, 543, 436, 200, 200, 200, 25, 2);
}

static uint32 final_load_actor_bank24(void)
{
    FUNCTION_MARKER(0x8004A400, "SLES_007.30");
    audio_reset_actor_sounds(24, 500);
    actor_sounds[24][1].sample = 6;
    actor_sounds[24][2].sample = 6;
    actor_sounds[24][4].sample = 9;
    actor_sounds[24][5].sample = 34;
    actor_sounds[24][6].sample = 47;
    actor_sounds[24][0].sample = 5;
    actor_sounds[24][3].sample = 5;
    actor_sounds[24][7].sample = 5;
    actor_sounds[24][7].pitch = 350;
    models_reset_bone_scales();
    bone_scales[8][1] = 200;
    bone_scales[8][0] = 200;
    bone_scales[8][2] = 200;
    bone_scales[9][1] = 200;
    bone_scales[9][0] = 200;
    bone_scales[9][2] = 200;
    return models_load_skeletal(527, 528, 526, 421, 400, 400, 400, 24, 2);
}

static uint32 final_load_stage21_bank26(void)
{
    FUNCTION_MARKER(0x8004A828, "SLES_007.30");
    audio_reset_actor_sounds(26, 700);
    actor_sounds[26][1].sample = 6;
    actor_sounds[26][2].sample = 6;
    actor_sounds[26][4].sample = 44;
    actor_sounds[26][5].sample = 34;
    actor_sounds[26][6].sample = 34;
    actor_sounds[26][0].sample = 5;
    actor_sounds[26][3].sample = 5;
    actor_sounds[26][7].sample = 5;
    actor_sounds[26][7].pitch = 500;
    models_reset_bone_scales();
    return models_load_skeletal(645, 646, 644, 451, 400, 400, 400, 26, 2);
}

static uint32 final_load_actor_bank27(void)
{
    FUNCTION_MARKER(0x8004A8E4, "SLES_007.30");
    audio_reset_actor_sounds(27, 600);
    actor_sounds[27][1].sample = 6;
    actor_sounds[27][2].sample = 6;
    actor_sounds[27][4].sample = 44;
    actor_sounds[27][0].sample = 5;
    actor_sounds[27][3].sample = 5;
    actor_sounds[27][5].sample = 34;
    models_reset_bone_scales();
    bone_scales[8][2] = 300;
    bone_scales[8][1] = 300;
    bone_scales[8][0] = 300;
    bone_scales[9][2] = 300;
    bone_scales[9][1] = 300;
    bone_scales[9][0] = 300;
    bone_scales[14][2] = 300;
    bone_scales[14][1] = 300;
    bone_scales[14][0] = 300;
    bone_scales[15][2] = 300;
    bone_scales[15][1] = 300;
    bone_scales[15][0] = 300;
    return models_load_skeletal(662, 663, 661, 466, 400, 400, 400, 27, 2);
}

static uint32 final_init_sound(void)
{
    if ((sint16)stage_sound_bank != 4)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        stage_events.rain_sample = 66;
        stage_events.wind_sample = 67;
        stage_events.ambient_samples[0] = 68;
        stage_events.ambient_samples[3] = 69;
        audio_set_sample_loop(66, 0);
        audio_set_sample_loop(stage_events.wind_sample, 0);
        audio_set_sample_loop(stage_events.ambient_samples[0], 0);
        audio_set_sample_loop(stage_events.ambient_samples[3], 0);
        audio_load_sound_bank(183, 66, 4);
        stage_sound_bank = 4;
    }
    return 4;
}

static void final_init_camera(void)
{
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
}

static void final_init_script(uint32 scene)
{
    uint32 count = ground.region_count;
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_script_begin(scene);
    stage_events.last_region = (uint16)(count - 1);
}

uint32 final_begin_stage16(void)
{
    textures_reset_tex_counts();
    final_init_sound();
    campaign_load_actor_banks5_and_6();
    arena_load_actor_bank10();
    campaign_load_actor_bank13();
    final_load_actor_bank22();
    final_load_actor_bank23();
    scenery_register_texs(776);
    textures_upload_tex_pages();
    scenery_load(776);
    ground_load(777, 0, 0);
    camera_load_regions(778);
    campaign_initialize_stage(1);
    final_init_camera();
    weather_initialize_rain();
    final_init_script(16);
    return forest_set_sky_height(0, 255, 160);
}

uint32 final_begin_stage17(void)
{
    textures_reset_tex_counts();
    final_init_sound();
    campaign_load_actor_bank4();
    campaign_load_actor_bank8();
    campaign_load_actor_bank11();
    final_load_actor_bank22();
    final_load_actor_bank23();
    scenery_register_texs(779);
    textures_upload_tex_pages();
    scenery_load(779);
    ground_load(780, 0, 0);
    camera_load_regions(781);
    campaign_initialize_stage(1);
    final_init_camera();
    weather_initialize_rain();
    final_init_script(17);
    forest_set_sky_height(0, 255, 160);
    effects_spawn_flame_spr((uint32)-4618, (uint32)-3529, 3247, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(3970, (uint32)-2211, 5097, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(8698, (uint32)-2211, 5097, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(17323, (uint32)-4292, 3276, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(26710, (uint32)-5206, 1911, 1, 2, 4, 0, 0, ground.region_count);
    return effects_spawn_flame_spr(24782, (uint32)-2211, (uint32)-5668, 1, 2, 4, 0, 0, ground.region_count);
}

uint32 final_begin_stage18(void)
{
    textures_reset_tex_counts();
    final_init_sound();
    campaign_load_actor_bank8();
    arena_load_actor_bank10();
    church_load_actor_bank20();
    final_load_actor_bank22();
    final_load_actor_bank24();
    scenery_register_texs(782);
    textures_upload_tex_pages();
    scenery_load(782);
    ground_load(783, 0, 0);
    camera_load_regions(784);
    campaign_initialize_stage(1);
    final_init_camera();
    weather_initialize_rain();
    final_init_script(18);
    forest_set_sky_height(0, 255, 160);
    effects_spawn_flame_spr((uint32)-39951, (uint32)-1573, 1112, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-25455, (uint32)-836, 1112, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-19431, 42, 3969, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-14210, 185, 4031, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-6383, (uint32)-766, 1112, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-11183, (uint32)-466, 1112, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(3252, (uint32)-1366, 1002, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(12816, (uint32)-1966, 1112, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(22416, (uint32)-2566, 1112, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(28678, (uint32)-2357, 3934, 1, 2, 4, 0, 0, ground.region_count);
    return effects_spawn_flame_spr(33789, (uint32)-2214, 4031, 1, 2, 4, 0, 0, ground.region_count);
}

uint32 final_begin_stage19(void)
{
    textures_reset_tex_counts();
    final_init_sound();
    church_load_actor_bank20();
    final_load_actor_bank25();
    final_load_actor_bank24();
    models_load(785, 489, 400, 400, 400, 0);
    models_build_col_spheres(489, 150, 150, 150);
    scenery_register_texs(786);
    textures_upload_tex_pages();
    scenery_load(786);
    ground_load(787, 0, 0);
    camera_load_regions(788);
    campaign_initialize_stage(2);
    final_init_camera();
    arena_initialize_snow();
    final_init_script(19);
    forest_set_sky_height(0, 255, 160);
    audio_spawn_ambient_sound(12, 21, stage_events.ambient_samples[3], 500, 13000);
    final_spawn_falling_trail_zone(12, 21);
    final_spawn_second_flare();
    effects_spawn_flame_spr((uint32)-33217, (uint32)-2744, 6728, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-25194, (uint32)-1210, (uint32)-3497, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-25213, (uint32)-2744, 6838, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-25194, (uint32)-1210, (uint32)-3497, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-17326, (uint32)-710, 7584, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-18793, (uint32)-710, (uint32)-915, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-4307, (uint32)-2744, 11638, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr((uint32)-20412, (uint32)-2744, 11528, 1, 2, 4, 0, 0, ground.region_count);
    return effects_spawn_flame_spr((uint32)-27652, (uint32)-2744, 11638, 1, 2, 4, 0, 0, ground.region_count);
}

uint32 final_begin_stage20(void)
{
    textures_reset_tex_counts();
    final_init_sound();
    church_load_actor_bank17();
    church_load_actor_bank20();
    final_load_actor_bank22();
    final_load_actor_bank23();
    final_load_actor_bank24();
    scenery_register_texs(789);
    textures_upload_tex_pages();
    scenery_load(789);
    ground_load(790, 0, 0);
    camera_load_regions(791);
    campaign_initialize_stage(4);
    final_init_camera();
    final_init_drifting_particles();
    final_init_script(20);
    forest_set_sky_height(0, 255, 200);
    audio_spawn_ambient_sound(24, 58, stage_events.ambient_samples[0], 1400, 30000);
    audio_spawn_ambient_sound(24, 58, stage_events.ambient_samples[3], 500, 13000);
    return final_spawn_tremor_zone(24, 58);
}

uint32 final_begin_stage21(void)
{
    textures_reset_tex_counts();
    final_init_sound();
    final_load_actor_bank22();
    final_load_actor_bank23();
    final_load_actor_bank24();
    final_load_stage21_bank26();
    final_load_actor_bank27();
    scenery_register_texs(792);
    textures_upload_tex_pages();
    scenery_load(792);
    ground_load(793, 0, 0);
    camera_load_regions(794);
    campaign_initialize_stage(6);
    final_init_camera();
    weather_initialize_rain();
    final_init_script(21);
    forest_set_sky_height(0, 255, 160);
    audio_spawn_ambient_sound(0, ground.region_count, stage_events.ambient_samples[0], 1400, 30000);
    audio_spawn_ambient_sound(0, ground.region_count, stage_events.ambient_samples[3], 500, 13000);
    final_spawn_tremor_zone(0, ground.region_count);
    effects_spawn_flame_spr(237517, (uint32)-1110, (uint32)-3736, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(250407, (uint32)-1110, (uint32)-3736, 1, 2, 4, 0, 0, ground.region_count);
    return effects_spawn_flame_spr(256758, (uint32)-1110, (uint32)-3736, 1, 2, 4, 0, 0, ground.region_count);
}

static uint32 final_spawn_second_flare(void)
{
    FUNCTION_MARKER(0x8002AC70, "SLES_007.30");
    OBJECT *node = objects_allocate();
    if (node)
    {
        node->kind = 61;
        node->flare.initial = 0;
        node->flare.tick = 0;
        node->flare.point = 0;
    }
    return 61;
}

static uint32 final_spawn_tremor_zone(uint32 first, uint32 last)
{
    FUNCTION_MARKER(0x8002B06C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 result = 60;
    if (node)
    {
        node->kind = 60;
        node->region.first = first;
        node->region.last = last;
        result = (startup_next_random() & 255) + 30;
        node->region.timer = result;
    }
    return result;
}

static uint32 final_spawn_falling_trail_zone(uint32 first, uint32 last)
{
    FUNCTION_MARKER(0x8002B0D0, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 result = 62;
    if (node)
    {
        node->kind = 62;
        node->region.first = first;
        node->region.last = last;
        result = (startup_next_random() & 255) + 30;
        node->region.timer = result;
    }
    return result;
}

static uint32 final_init_drifting_particles(void)
{
    FUNCTION_MARKER(0x8003008C, "SLES_007.30");
    uint32 i;
    weather = weather_allocate(64);
    for (i = 0; i < 64; ++i)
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
        node->vertices[0].axis[2] = 0;
        node->vertices[1].axis[2] = 0;
        node->vertices[2].axis[2] = 0;
    }
    return 0;
}

void final_update_tremor_zone(OBJECT *node)
{
    FUNCTION_MARKER(0x800369DC, "SLES_007.30");
    uint32 region = game_camera.gallery_tile, kind, timer;
    if (region == 0xFFFF)
        return;
    kind = ground_get_tile(region)->region;
    if ((sint32)kind < (sint16)node->region.first || kind > (uint8)node->region.last)
        return;
    timer = node->region.timer;
    node->region.timer = timer - 1;
    if (timer)
        return;
    node->region.timer = (startup_next_random() & 255) + 30;
    effects_request_scr_shake(8);
    game_frame.flash[0] = 64;
    game_frame.flash_step = 8;
    audio_queue_sound(1, ((uint16)audio_find_sound_voice()), 24, 500, 16000, 512);
}

uint32 final_update_second_flare(OBJECT *node)
{
    FUNCTION_MARKER(0x8003D688, "SLES_007.30");
    static const sint16 points[8][3] = {
        {-9185, -874,  12813},
        {-575,  -1859, 8212 },
        {5502,  -881,  10025},
        {9235,  -2630, 9999 },
        {16038, -2694, 7663 },
        {21214, -874,  12813},
        {26008, 400,   12799},
        {26008, 400,   12799},
    };
    return church_draw_flare(&node->flare, points);
}

void final_update_falling_trail_zone(OBJECT *node)
{
    FUNCTION_MARKER(0x8003EA78, "SLES_007.30");
    uint32 region = game_camera.gallery_tile, kind, timer, player, heading;
    uint32 pos[4];
    PROXIMITY distances;
    if (region == 0xFFFF)
        return;
    kind = ground_get_tile(region)->region;
    if ((sint32)kind < (sint16)node->region.first || kind > (uint8)node->region.last)
        return;
    timer = node->region.timer;
    node->region.timer = timer - 1;
    if (timer)
        return;
    node->region.timer = (startup_next_random() & 255) + 60;
    static const sint32 origins[4][3] = {
        {-19947, 1945, 8916 },
        {-11947, 1945, 10516},
        {-8747,  1945, 10516},
        {-16747, 1945, -683 },
    };
    const sint32 *origin = origins[startup_next_random() & 3];
    pos[0] = (uint32)origin[0] + 512;
    pos[1] = origin[1];
    pos[2] = origin[2];
    /* The constructor copies a fourth position word that is not a coordinate */
    pos[3] = 0;
    collision_measure_player_distances(pos, &distances);
    player = distances.nearest;
    heading = geometry_get_heading_from_delta(players[player].pos.ux - pos[0], players[player].pos.uz - pos[2], distances.distance[player]);
    pos[1] += 2048;
    animated_surface_spawn_falling_trail(pos, ((sint16)heading));
}
