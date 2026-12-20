#include "ovl_forest.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "effects.h"
#include "ground.h"
#include "models.h"
#include "scenery.h"
#include "stage_script.h"
#include "textures.h"
#include "weather.h"

#include "xport.h"

/* FILE.DAT entry 154, loaded at 800C9E50 */
static uint32 forest_init_sound(void)
{
    uint32 result = ((sint16)stage_sound_bank);
    if (result)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        stage_events.rain_sample = 66;
        stage_events.ambient_samples[0] = 67;
        stage_events.ambient_samples[1] = 68;
        stage_events.region_samples[3] = 69;
        audio_set_sample_loop(66, 0);
        audio_set_sample_loop(stage_events.ambient_samples[0], 0);
        audio_set_sample_loop(stage_events.ambient_samples[1], 0);
        result = audio_load_sound_bank(155, 66, 4);
        stage_sound_bank = 0;
    }
    return result;
}

/* Original main-image helper 80048448 */
uint32 forest_set_sky_height(uint32 first, uint32 last, uint32 val)
{
    last &= 0xffff;
    while ((first & 0xffff) <= last)
    {
        stage_events.sky_height[(uint16)first] = val;
        ++first;
    }
    return 1;
}

uint32 forest_begin_stage0(void)
{
    textures_reset_tex_counts();
    forest_init_sound();
    campaign_load_actor_bank3();
    campaign_load_actor_bank4();
    scenery_register_texs(702);
    textures_upload_tex_pages();
    scenery_load(702);
    ground_load(703, 0, 0);
    camera_load_regions(704);
    campaign_initialize_stage(0);
    game_camera.pos.ux += 16000;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
    weather_initialize_rain();
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_script_begin(0);
    stage_events.last_region = (uint16)(ground.region_count - 1);
    effects_spawn_shake_emitter(39, 56);
    audio_spawn_ambient_sound(0, 1038, stage_events.ambient_samples[1], 1400, 23000);
    audio_spawn_region_sound(35, 80, stage_events.region_samples[3], 950, 13000, 120);
    return forest_set_sky_height(0, 255, 128);
}

static uint32 forest_begin_stage(uint32 stage)
{
    uint32 res = stage == 1 ? 706 : 709;
    textures_reset_tex_counts();
    forest_init_sound();
    campaign_load_actor_bank3();
    campaign_load_actor_bank4();
    if (stage == 1)
        campaign_load_actor_bank7();
    else
        campaign_load_actor_bank8();
    campaign_load_actor_bank9();
    if (stage == 2)
        campaign_load_stage2_bank26();
    models_load(705, 487, 128, 128, 128, 0);
    scenery_register_texs(res);
    textures_upload_tex_pages();
    scenery_load(res);
    ground_load(res + 1, 0, 0);
    camera_load_regions(res + 2);
    campaign_initialize_stage(stage == 1 ? 5 : 7);
    game_camera.pos.ux = game_camera.pos.ux;
    game_camera.pos.uz -= 8000;
    game_camera.pos.uy -= 8000;
    game_camera.dst.ux = game_camera.pos.ux;
    game_camera.dst.uy = game_camera.pos.uy;
    game_camera.dst.uz = game_camera.pos.uz;
    game_camera.dst.pad = game_camera.pos.pad;
    weather_initialize_rain();
    stage_script_begin(stage == 1 ? 1 : 2);
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_events.last_region = (uint16)(ground.region_count - 1);
    scenery_spawn_waterfall(98808, (uint32)-6098, 9751, 123787, (uint32)-6098, 9751, 98808, 37848, 9751, 123787, 37848, 9751, stage == 1 ? 38 : 0, stage == 1 ? 70 : 16);
    audio_spawn_ambient_sound(stage == 1 ? 44 : 0, stage == 1 ? 62 : 16, stage_events.ambient_samples[0], 1400, 28000);
    return forest_set_sky_height(0, 255, 128);
}

uint32 forest_begin_stage1(void)
{
    return forest_begin_stage(1);
}

uint32 forest_begin_stage2(void)
{
    return forest_begin_stage(2);
}
