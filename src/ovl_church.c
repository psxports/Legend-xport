#include "ovl_church.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "effects.h"
#include "ground.h"
#include "models.h"
#include "objects.h"
#include "ovl_arena.h"
#include "ovl_forest.h"
#include "scenery.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"
#include "weather.h"

static uint32 church_load_actor_bank19(void);
static uint32 church_load_actor_bank18(void);
static uint32 church_load_stage15_banks26_and_21(void);
static uint32 church_spawn_wave_surface(uint32 x0, uint32 y0, uint32 z0, uint32 x1, uint32 y1, uint32 z1, uint32 x2, uint32 y2, uint32 z2, uint32 x3, uint32 y3, uint32 z3, uint32 first, uint32 last);
static uint32 church_spawn_first_flare(void);

static uint32 church_init_sound(void)
{
    if ((sint16)stage_sound_bank != 3)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        stage_events.wind_sample = 66;
        stage_events.ambient_samples[3] = 67;
        audio_set_sample_loop(66, 0);
        audio_set_sample_loop(stage_events.ambient_samples[3], 0);
        audio_load_sound_bank(175, 66, 2);
        stage_sound_bank = 3;
    }
    return 3;
}

/* Native helper for the repeated camera stores */
static void church_init_camera(void)
{
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
}

/* Native helper for the repeated script stores */
static void church_init_script(uint32 scene)
{
    uint32 count = ground.region_count;
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_script_begin(scene);
    stage_events.last_region = (uint16)(count - 1);
}

uint32 church_begin_stage12(void)
{
    textures_reset_tex_counts();
    church_init_sound();
    campaign_load_actor_banks5_and_6();
    arena_load_actor_bank10();
    campaign_load_actor_bank11();
    church_load_actor_bank19();
    scenery_register_texs(762);
    textures_upload_tex_pages();
    scenery_load(762);
    ground_load(763, 0, 0);
    camera_load_regions(764);
    campaign_initialize_stage(1);
    church_init_camera();
    arena_initialize_snow();
    church_init_script(12);
    return forest_set_sky_height(0, 255, 224);
}

uint32 church_begin_stage13(void)
{
    textures_reset_tex_counts();
    church_init_sound();
    arena_load_actor_bank10();
    campaign_load_actor_bank13();
    church_load_actor_bank19();
    church_load_actor_bank20();
    scenery_register_texs(765);
    textures_upload_tex_pages();
    scenery_load(765);
    ground_load(766, 0, 0);
    camera_load_regions(767);
    campaign_initialize_stage(1);
    church_init_camera();
    weather_initialize_rain();
    church_init_script(13);
    forest_set_sky_height(0, 255, 96);
    effects_spawn_flame_spr(69653, (uint32)-4341, (uint32)-11868, 1, 3, 4, 0, 0, 40);
    effects_spawn_flame_spr(84003, (uint32)-3841, (uint32)-11868, 1, 3, 4, 0, 0, 40);
    effects_spawn_flame_spr(98433, (uint32)-3541, (uint32)-11868, 1, 3, 4, 0, 0, 40);
    effects_spawn_flame_spr(112763, (uint32)-3541, (uint32)-11868, 1, 3, 4, 0, 0, 40);
    effects_spawn_flame_spr(69555, (uint32)-4610, (uint32)-3321, 0, 3, 4, 0, 0, 40);
    effects_spawn_flame_spr(83955, (uint32)-4610, (uint32)-3321, 0, 3, 4, 0, 0, 40);
    effects_spawn_flame_spr(98355, (uint32)-4610, (uint32)-3321, 0, 3, 4, 0, 0, 40);
    return effects_spawn_flame_spr(112755, (uint32)-4610, (uint32)-3321, 0, 3, 4, 0, 0, 40);
}

uint32 church_begin_stage14(void)
{
    textures_reset_tex_counts();
    church_init_sound();
    arena_load_actor_bank10();
    arena_load_actor_bank16();
    church_load_actor_bank17();
    church_load_actor_bank18();
    church_load_actor_bank19();
    church_load_actor_bank20();
    models_load(768, 488, 128, 128, 128, 0);
    models_load(769, 489, 400, 400, 400, 0);
    models_build_col_spheres(489, 150, 150, 150);
    scenery_register_texs(770);
    textures_upload_tex_pages();
    scenery_load(770);
    ground_load(771, 0, 0);
    camera_load_regions(772);
    campaign_initialize_stage(3);
    church_init_camera();
    weather_initialize_rain();
    church_init_script(14);
    forest_set_sky_height(0, 255, 96);
    audio_spawn_ambient_sound(48, 83, stage_events.ambient_samples[3], 700, 13000);
    church_spawn_wave_surface(190908, 400, 8996, 248375, 400, 8996, 190908, 400, (uint32)-2704, 248375, 400, (uint32)-2704, 40, ground.region_count - 1);
    effects_spawn_flame_spr(127195, (uint32)-5632, (uint32)-4417, 0, 3, 4, 0, 0, 50);
    effects_spawn_flame_spr(131387, (uint32)-6098, (uint32)-584, 0, 3, 4, 0, 0, 50);
    effects_spawn_flame_spr(145632, (uint32)-3381, (uint32)-12292, 0, 3, 4, 0, 0, 50);
    effects_spawn_flame_spr(150484, (uint32)-3847, (uint32)-1663, 0, 3, 4, 0, 0, 50);
    effects_spawn_flame_spr(168921, (uint32)-5244, (uint32)-3694, 0, 3, 4, 0, 0, 50);
    return effects_spawn_flame_spr(188794, (uint32)-4157, (uint32)-2989, 0, 3, 4, 0, 0, 50);
}

uint32 church_begin_stage15(void)
{
    textures_reset_tex_counts();
    church_init_sound();
    arena_load_actor_bank16();
    church_load_actor_bank17();
    church_load_actor_bank18();
    church_load_stage15_banks26_and_21();
    scenery_register_texs(773);
    textures_upload_tex_pages();
    scenery_load(773);
    ground_load(774, 0, 0);
    camera_load_regions(775);
    campaign_initialize_stage(1);
    church_init_camera();
    weather_initialize_rain();
    church_init_script(15);
    forest_set_sky_height(0, 255, 96);
    effects_spawn_flame_spr((uint32)-22434, (uint32)-3414, (uint32)-351, 1, 3, 5, 0, 0, 100);
    effects_spawn_flame_spr((uint32)-11678, (uint32)-2307, 6880, 1, 3, 5, 0, 0, 100);
    effects_spawn_flame_spr(755, (uint32)-3268, 9977, 1, 3, 5, 0, 0, 100);
    effects_spawn_flame_spr(4899, (uint32)-1066, (uint32)-11602, 1, 3, 5, 0, 0, 100);
    return church_spawn_first_flare();
}

static uint32 church_load_actor_bank19(void)
{
    FUNCTION_MARKER(0x8004A02C, "SLES_007.30");
    audio_reset_actor_sounds(19, 700);
    actor_sounds[19][0].sample = 36;
    actor_sounds[19][1].sample = 36;
    actor_sounds[19][2].sample = 37;
    actor_sounds[19][3].sample = 37;
    actor_sounds[19][4].sample = 38;
    actor_sounds[19][5].sample = 35;
    actor_sounds[19][6].sample = 47;
    models_reset_bone_scales();
    return models_load_skeletal(460, 461, 459, 362, 400, 400, 400, 19, 2);
}

uint32 church_load_actor_bank20(void)
{
    FUNCTION_MARKER(0x8004A0D8, "SLES_007.30");
    audio_reset_actor_sounds(20, 700);
    actor_sounds[20][1].sample = 6;
    actor_sounds[20][2].sample = 6;
    actor_sounds[20][4].sample = 9;
    actor_sounds[20][5].sample = 34;
    actor_sounds[20][0].sample = 5;
    actor_sounds[20][3].sample = 5;
    actor_sounds[20][6].sample = 47;
    models_reset_bone_scales();
    return models_load_skeletal(477, 478, 476, 377, 400, 400, 400, 20, 2);
}

uint32 church_load_actor_bank17(void)
{
    FUNCTION_MARKER(0x80049E94, "SLES_007.30");
    audio_reset_actor_sounds(17, 700);
    actor_sounds[17][1].sample = 6;
    actor_sounds[17][2].sample = 6;
    actor_sounds[17][4].sample = 9;
    actor_sounds[17][5].sample = 34;
    actor_sounds[17][0].sample = 5;
    actor_sounds[17][3].sample = 5;
    actor_sounds[17][6].sample = 47;
    models_reset_bone_scales();
    bone_scales[8][1] = 800;
    bone_scales[8][0] = 800;
    bone_scales[8][2] = 100;
    return models_load_skeletal(426, 427, 425, 332, 400, 400, 400, 17, 2);
}

static uint32 church_load_actor_bank18(void)
{
    FUNCTION_MARKER(0x80049F60, "SLES_007.30");
    audio_reset_actor_sounds(18, 700);
    actor_sounds[18][1].sample = 6;
    actor_sounds[18][2].sample = 6;
    actor_sounds[18][4].sample = 9;
    actor_sounds[18][5].sample = 34;
    actor_sounds[18][0].sample = 5;
    actor_sounds[18][3].sample = 5;
    actor_sounds[18][6].sample = 47;
    models_reset_bone_scales();
    bone_scales[8][1] = 800;
    bone_scales[8][0] = 800;
    bone_scales[8][2] = 100;
    return models_load_skeletal(443, 444, 442, 347, 400, 400, 400, 18, 2);
}

static uint32 church_load_stage15_banks26_and_21(void)
{
    FUNCTION_MARKER(0x8004A740, "SLES_007.30");
    audio_reset_actor_sounds(26, 700);
    actor_sounds[26][0].sample = 63;
    actor_sounds[26][2].sample = 63;
    actor_sounds[26][1].sample = 64;
    actor_sounds[26][3].sample = 64;
    actor_sounds[26][4].sample = 62;
    actor_sounds[26][4].pitch = 600;
    actor_sounds[26][5].sample = 62;
    actor_sounds[26][6].sample = 62;
    models_reset_bone_scales();
    models_load_skeletal(612, 613, 611, 451, 400, 400, 400, 26, 2);
    return models_load_skeletal(638, 639, 637, 475, 400, 400, 400, 21, 2);
}

static uint32 church_spawn_wave_surface(uint32 x0, uint32 y0, uint32 z0, uint32 x1, uint32 y1, uint32 z1, uint32 x2, uint32 y2, uint32 z2, uint32 x3, uint32 y3, uint32 z3, uint32 first, uint32 last)
{
    FUNCTION_MARKER(0x80028A94, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 i;
    if (!node)
        return 28;
    node->kind = 28;
    node->water.center.ux = (sint32)(x0 + x1 + x2 + x3) >> 2;
    node->water.center.uy = (sint32)(y0 + y1 + y2 + y3) >> 2;
    node->water.center.uz = (sint32)(z0 + z1 + z2 + z3) >> 2;
    node->water.first = first;
    node->water.last = last;
    node->water.phase = 0;
    node->water.corners[1].axis[0] = x1 - (uint16)node->water.center.ux;
    node->water.corners[0].axis[0] = x0 - (uint16)node->water.center.ux;
    node->water.corners[2].axis[0] = x2 - (uint16)node->water.center.ux;
    node->water.corners[3].axis[0] = x3 - (uint16)node->water.center.ux;
    node->water.corners[0].axis[1] = y0 - (uint16)node->water.center.uy;
    node->water.corners[1].axis[1] = y1 - (uint16)node->water.center.uy;
    node->water.corners[2].axis[1] = y2 - (uint16)node->water.center.uy;
    node->water.corners[3].axis[1] = y3 - (uint16)node->water.center.uy;
    node->water.corners[0].axis[2] = z0 - (uint16)node->water.center.uz;
    node->water.corners[1].axis[2] = z1 - (uint16)node->water.center.uz;
    node->water.corners[2].axis[2] = z2 - (uint16)node->water.center.uz;
    node->water.corners[3].axis[2] = z3 - (uint16)node->water.center.uz;
    for (i = 0; i < 4; ++i)
    {
        node->water.height[i] = 0 - (startup_next_random() & 255);
        node->water.vel[i] = 0 - ((startup_next_random() & 15) + 2);
    }
    node->water.countdown = 128;
    return 128;
}

static uint32 church_spawn_first_flare(void)
{
    FUNCTION_MARKER(0x8002AC34, "SLES_007.30");
    OBJECT *node = objects_allocate();
    if (node)
    {
        node->kind = 54;
        node->flare.initial = 0;
        node->flare.tick = 0;
        node->flare.point = 0;
    }
    return 54;
}

uint32 church_draw_flare(FLARE *state, const sint16 positions[8][3])
{
    FUNCTION_MARKER(0x8003D538, "SLES_007.30");
    uint32 pos[3];
    const sint16 *point = positions[state->point];
    uint32 tex, fade, result;
    pos[0] = point[0];
    pos[1] = point[1];
    pos[2] = point[2];
    tex = (state->tick >> 2) + 270;
    fade = (uint16)(16 - state->tick);
    effects_draw_colored_billboard(pos, 279, 4, 2, (uint16)(4 * fade), (uint16)(2 * fade), fade);
    effects_draw_colored_billboard(pos, tex, 5, 2, (uint16)(10 * fade), (uint16)(8 * fade), (uint16)(2 * fade));
    result = (uint16)(state->tick + 1);
    state->tick = result;
    if (result == 16)
    {
        state->tick = 0;
        result = startup_next_random() & 7;
        state->point = result;
    }
    return result;
}

uint32 church_update_first_flare(OBJECT *node)
{
    FUNCTION_MARKER(0x8003D660, "SLES_007.30");
    static const sint16 points[8][3] = {
        {-7714, 57,    7280 },
        {-2914, 543,   4562 },
        {-9314, 543,   -1837},
        {8285,  543,   6162 },
        {19302, -1306, 1362 },
        {22593, -2103, 5715 },
        {22851, -2866, -8289},
        {22851, -2866, -8289},
    };
    return church_draw_flare(&node->flare, points);
}
