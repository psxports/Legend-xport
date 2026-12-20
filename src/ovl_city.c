#include "ovl_city.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "ground.h"
#include "models.h"
#include "ovl_forest.h"
#include "props.h"
#include "scenery.h"
#include "stage_script.h"
#include "textures.h"
#include "weather.h"

static uint32 city_init_sound(void)
{
    if ((sint16)stage_sound_bank != 1)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        stage_events.region_samples[0] = 66;
        stage_events.region_samples[2] = 67;
        audio_load_sound_bank(161, 66, 2);
        stage_sound_bank = 1;
    }
    return 1;
}

uint32 city_begin_stage3(void)
{
    textures_reset_tex_counts();
    city_init_sound();
    campaign_load_actor_bank3();
    campaign_load_actor_banks5_and_6();
    campaign_load_actor_bank8();
    campaign_load_actor_bank13();
    scenery_register_texs(712);
    textures_upload_tex_pages();
    scenery_load(712);
    ground_load(713, 0, 0);
    camera_load_regions(714);
    campaign_initialize_stage(1);
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
    weather_initialize_rain();
    stage_script_begin(3);
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_events.last_region = (uint16)(ground.region_count - 1);
    props_spawn_swinging_prop((uint32)-13227, (uint32)-5342, 928, 0, 58);
    props_spawn_swinging_prop((uint32)-2893, (uint32)-1154, (uint32)-5116, 0, 58);
    props_spawn_swinging_prop(6000, (uint32)-3896, 1079, 0, 58);
    props_spawn_swinging_prop(13209, (uint32)-3874, 1122, 0, 58);
    props_spawn_swinging_prop(27241, 680, (uint32)-4857, 38, 78);
    props_spawn_swinging_prop(45848, 4198, (uint32)-10720, 38, 78);
    forest_set_sky_height(0, 255, 128);
    return audio_spawn_region_sound(7, 64, stage_events.region_samples[2], 950, 13000, 200);
}

uint32 city_tick_stage4(void)
{
    uint32 region = game_camera.gallery_tile, kind, amplitude = 0, result = 0xFFFF;
    sint32 product;
    if (region != 0xFFFF)
    {
        kind = ground_get_tile(region)->region;
        result = kind < 44;
        if (kind - 35 < 31)
        {
            amplitude = kind < 44 ? 8 * (kind - 35) : 64;
            result = 65;
            if (kind >= 57)
            {
                result = 65 - kind;
                amplitude = 8 * result;
            }
        }
    }
    if (amplitude)
    {
        product = amplitude * rsin(16 * game_frame.number);
        result = product / 4096;
        game_camera.roll = (uint16)result;
    }
    else
        game_camera.roll = (uint16)0;
    return result;
}

uint32 city_begin_stage4(void)
{
    textures_reset_tex_counts();
    city_init_sound();
    campaign_load_actor_bank3();
    campaign_load_actor_bank7();
    campaign_load_actor_bank9();
    campaign_load_actor_bank11();
    models_load(715, 488, 128, 128, 128, 1);
    scenery_register_texs(716);
    textures_upload_tex_pages();
    scenery_load(716);
    ground_load(717, 0, 0);
    camera_load_regions(718);
    campaign_initialize_stage(5);
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
    weather_initialize_rain();
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_script_begin(4);
    stage_events.last_region = (uint16)(ground.region_count - 1);
    props_spawn_floating_prop();
    props_spawn_fixed_body(113490, 14294, (uint32)-13983, 1100);
    props_spawn_fixed_body(142393, 14294, (uint32)-13993, 1100);
    audio_spawn_region_sound(9, 26, stage_events.region_samples[0], 850, 10000, 120);
    audio_spawn_region_sound(37, 65, stage_events.region_samples[0], 850, 20000, 120);
    return forest_set_sky_height(0, 255, 128);
}

uint32 city_begin_stage5(void)
{
    textures_reset_tex_counts();
    city_init_sound();
    campaign_load_actor_banks5_and_6();
    campaign_load_actor_bank7();
    campaign_load_actor_bank9();
    campaign_load_actor_bank11();
    scenery_register_texs(719);
    textures_upload_tex_pages();
    scenery_load(719);
    ground_load(720, 0, 0);
    camera_load_regions(721);
    campaign_initialize_stage(1);
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
    weather_initialize_rain();
    stage_script_begin(5);
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_events.last_region = (uint16)(ground.region_count - 1);
    props_spawn_swinging_prop(176199, 10031, (uint32)-5596, 0, ground.region_count);
    props_spawn_swinging_prop(185599, 10337, (uint32)-15651, 0, ground.region_count);
    effects_spawn_flame_spr(189184, 9594, (uint32)-4940, 1, 2, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(193800, 9637, (uint32)-4984, 0, 2, 4, 0, 0, ground.region_count);
    props_spawn_swinging_prop(198408, 10337, (uint32)-15695, 0, ground.region_count);
    props_spawn_swinging_prop(214954, 10337, (uint32)-14514, 0, ground.region_count);
    props_spawn_swinging_prop(230630, 10687, (uint32)-5639, 0, ground.region_count);
    return forest_set_sky_height(0, 255, 128);
}

uint32 city_begin_stage6(void)
{
    textures_reset_tex_counts();
    city_init_sound();
    campaign_load_actor_bank3();
    campaign_load_actor_bank4();
    campaign_load_actor_bank7();
    campaign_load_stage6_bank26();
    scenery_register_texs(722);
    textures_upload_tex_pages();
    scenery_load(722);
    ground_load(723, 0, 0);
    camera_load_regions(724);
    campaign_initialize_stage(1);
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
    weather_initialize_rain();
    stage_script_begin(6);
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_events.last_region = (uint16)(ground.region_count - 1);
    effects_spawn_flame_spr(240497, 11225, (uint32)-1058, 1, 3, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(251634, 11225, (uint32)-1058, 0, 3, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(262834, 11225, (uint32)-1058, 1, 3, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(274097, 11225, (uint32)-1058, 0, 3, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(285297, 11225, (uint32)-1058, 1, 3, 4, 0, 0, ground.region_count);
    effects_spawn_flame_spr(256398, 14781, (uint32)-749, 1, 5, 5, 0, 0, ground.region_count);
    return forest_set_sky_height(0, 255, 128);
}
