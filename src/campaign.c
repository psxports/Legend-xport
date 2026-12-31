#include "campaign.h"
#include "archive.h"
#include "audio.h"
#include "camera.h"
#include "collision.h"
#include "controls.h"
#include "online.h"
#include "online_game.h"
#include "devices.h"
#include "display.h"
#include "effects.h"
#include "enemy.h"
#include "ground.h"
#include "hud.h"
#include "lighting.h"
#include "models.h"
#include "objects.h"
#include "ovl_arena.h"
#include "ovl_church.h"
#include "ovl_city.h"
#include "ovl_final.h"
#include "ovl_forest.h"
#include "ovl_gallery.h"
#include "ovl_menu.h"
#include "ovl_shop.h"
#include "ovl_map_credits.h"
#include "player.h"
#include "scenery.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"
#include "weather.h"

#include "xport.h"
#include <stdlib.h>

static uint32 campaign_show_stage_intro(void);
static uint32 campaign_load_axel_res(void);
static uint32 campaign_load_tara_res(void);
static uint32 campaign_load_karo_res(void);

GAME_PROGRESS game_progress;
static uint32 active_overlay;

typedef struct STAGE_DEFINITION
{
    uint16 overlay, splash;
    uint8 next, chapter, part;
    uint32 (*begin)(void);
} STAGE_DEFINITION;

static const STAGE_DEFINITION stages[] = {
    {154, 151, 1,   0, 0, forest_begin_stage0 },
    {154, 152, 2,   0, 1, forest_begin_stage1 },
    {154, 153, 7,   0, 2, forest_begin_stage2 },
    {160, 156, 4,   1, 0, city_begin_stage3   },
    {160, 157, 5,   1, 1, city_begin_stage4   },
    {160, 158, 6,   1, 2, city_begin_stage5   },
    {160, 159, 22,  1, 3, city_begin_stage6   },
    {162, 151, 3,   5, 0, gallery_run         },
    {168, 164, 9,   2, 0, arena_begin_stage8  },
    {168, 165, 10,  2, 1, arena_begin_stage9  },
    {168, 166, 11,  2, 2, arena_begin_stage10 },
    {168, 167, 23,  2, 3, arena_begin_stage11 },
    {174, 170, 13,  3, 0, church_begin_stage12},
    {174, 171, 14,  3, 1, church_begin_stage13},
    {174, 172, 15,  3, 2, church_begin_stage14},
    {174, 173, 16,  3, 3, church_begin_stage15},
    {182, 176, 17,  4, 0, final_begin_stage16 },
    {182, 177, 18,  4, 1, final_begin_stage17 },
    {182, 178, 19,  4, 2, final_begin_stage18 },
    {182, 179, 20,  4, 3, final_begin_stage19 },
    {182, 180, 21,  4, 4, final_begin_stage20 },
    {182, 181, 255, 4, 5, final_begin_stage21 },
    {162, 151, 8,   6, 0, gallery_run         },
    {162, 151, 12,  7, 0, gallery_run         },
};

uint8 campaign_get_stage_label(uint32 stage, uint8 *chapter, uint8 *part)
{
    FUNCTION_MARKER(0x8001496C, "SLES_007.30");
    if (stage >= sizeof(stages) / sizeof(stages[0]))
        abort();
    *chapter = stages[stage].chapter;
    *part = stages[stage].part;
    return *part;
}

void campaign_reset_overlay_selection(void)
{
    active_overlay = 0xFFFFFFFF;
}

uint32 campaign_select_overlay(uint32 idx)
{
    FUNCTION_MARKER(0x8004E4C8, "SLES_007.30");
    uint32 result = active_overlay;
    if (idx != active_overlay)
    {
        if (idx == 7)
        {
            menu_state = (MENU_STATE){0};
        }
        active_overlay = idx;
    }
    return result;
}

uint32 campaign_select_stage_overlay(void)
{
    FUNCTION_MARKER(0x80014A6C, "SLES_007.30");
    if (game_progress.stage >= 24)
        return 0;
    return campaign_select_overlay(stages[game_progress.stage].overlay);
}

void campaign_begin_stage(uint32 stage)
{
    if (stage >= 24 || stages[stage].overlay != active_overlay)
        abort();
    stages[stage].begin();
}

static void campaign_tick_stage_four(void)
{
    if (active_overlay != 160)
        abort();
    city_tick_stage4();
}

static uint32 campaign_show_stage_splash(uint32 stage)
{
    FUNCTION_MARKER(0x800149A8, "SLES_007.30");
    return scenery_fade_in_background(stages[(uint16)stage].splash);
}

uint32 campaign_advance_stage(void)
{
    FUNCTION_MARKER(0x80014B44, "SLES_007.30");
    game_progress.stage = stages[game_progress.stage].next;
    return game_progress.stage;
}

uint32 campaign_play_ending(void)
{
    FUNCTION_MARKER(0x80059C00, "SLES_007.30");
    return startup_play_movie("DATA/FINISH.STR");
}

uint32 campaign_play_game_over(void)
{
    FUNCTION_MARKER(0x80059C28, "SLES_007.30");
    return startup_play_movie("DATA/GAMEOVER.STR");
}

uint32 campaign_save_music(void)
{
    FUNCTION_MARKER(0x80014194, "SLES_007.30");
    music.saved_track = music.track;
    music.saved_repeats = music.repeats;
    return 4 * ((sint16)music.track);
}

uint32 campaign_restore_music(void)
{
    FUNCTION_MARKER(0x80014230, "SLES_007.30");
    uint32 result;
    music.track = music.saved_track;
    music.repeats = music.saved_repeats;
    do
    {
        result = archive_control_cd(3, 0, 0);
    } while (!result);
    return result;
}

uint32 campaign_run(void)
{
    FUNCTION_MARKER(0x80014BA0, "SLES_007.30");
    uint32 stage, result;
    game_progress.time_left = 99;
    game_progress.stage = 0;
    game_progress.override_strength = 0;
    players[0].weapon = 2;
    players[1].weapon = 2;
#if USE_NET
    if (!online_playing())
#endif
    {
        controls_poll_pads();
        if (pads[1].buttons == 134)
            hud_select_stage();
    }
    scenery_fade_in_background(5);
    player_reset_campaign();
#if USE_NET
    online_begin_campaign();
#endif
    textures_reset_tex_counts();
    audio_load_common_sounds();
    campaign_load_common_models();
    textures_upload_tex_pages();
    textures_retain_tex_counts();
    game_progress.exit_reason = 0;
    while ((players[0].active || players[1].active) && game_progress.stage != 255 && !game_progress.exit_reason)
    {
#if USE_NET
        if (online_game_loading())
            campaign_show_stage_splash(game_progress.stage);
        else
#endif
            campaign_show_stage_intro();
        campaign_select_stage_overlay();
        stage = game_progress.stage;
        if (stage == 7 || stage - 22 < 2)
            campaign_begin_stage(stage);
        else
            campaign_run_action_stage();
        if (players[0].eliminated)
        {
            players[0].active = 0;
            players[0].eliminated = 0;
        }
        if (players[1].eliminated)
        {
            players[1].active = 0;
            players[1].eliminated = 0;
        }
        if (players[0].active || players[1].active)
        {
            if (game_progress.exit_reason)
                continue;
            if ((uint32)game_progress.stage == 7 || game_progress.stage - 22u < 2 || (uint32)game_progress.stage == 15 || (uint32)game_progress.stage == 18)
                shop_visit();
        }
        if (!game_progress.exit_reason)
        {
            campaign_advance_stage();
#if USE_NET
            online_game_stage();
#endif
        }
    }
    campaign_clear_retained_texs();
    models_release_all();
    models_release_animations();
    audio_free_samples();
    models_release_morphs();
#if USE_NET
    if (online_playing())
    {
        online_end_campaign();
        return game_progress.stage;
    }
#endif
    if (game_progress.exit_reason == 2)
        campaign_play_game_over();
    if (game_progress.stage == 255)
        campaign_play_ending();
    if (game_progress.exit_reason == 2 || (result = game_progress.stage) == 255u)
    {
        campaign_select_overlay(11);
        return credits_show();
    }
    return result;
}

uint32 campaign_initialize_stage(uint32 first_region)
{
    FUNCTION_MARKER(0x8004B930, "SLES_007.30");
    uint32 i, val[3];
    display_initialize_trails();
    objects_init();
    audio_reset_sound_queue();
#if USE_NET
    online_game_restore_slot();
#endif
    player_init(&players[0], (uint16)first_region, 37);
    player_init(&players[1], (uint16)first_region + 1, 37);
    game_frame.radar_height = 64;
    game_frame.number = 0;
    game_frame.buffer = 0;
    game_frame.flash[0] = game_frame.flash[1] = game_frame.flash[2] = 0;
    game_frame.flash_step = 8;
    startup_seek_random(0);
    game_progress.timer_ticks = 0;
    stage_events.timer_running = 0;
    lighting_reset_stage_tint();
    camera_reset();
    for (i = 0; i < 3; ++i)
    {
        val[i] = players[0].pos.axis[i];
    }
    for (i = 0; i < 3; ++i)
    {
        game_camera.pos.axis[i] = val[i];
    }
    game_camera.pos.pad = players[0].pos.pad;
    for (i = 0; i < 3; ++i)
    {
        val[i] = players[0].pos.axis[i];
    }
    for (i = 0; i < 3; ++i)
    {
        game_camera.focus.axis[i] = val[i];
    }
    game_camera.focus.pad = players[0].pos.pad;
    camera_set_motion(768, 8, 0);
    camera_set_focus_motion(768, 8, 0);
    track_players = 1;
    stage_events.wind_interval = 600;
    camera_init_targets();
    game_camera.player_yaw = 0;
    stage_events.special_pending = 0;
    stage_events.hint_frame = 0;
    snap_camera = 0;
    stage_events.boundary_size = 0;
    object_targets.count = 0;
    stage_events.hint_delay = 0;
    stage_events.drift_intensity = 0;
    stage_events.wind_scroll = 0;
    stage_events.wind_tick = 0;
    stage_events.brightness = stage_events.game_over_tick = 0;
    stage_events.wind_speed = stage_events.wind_step = 0;
    game_frame.shake_offset = game_frame.shake_speed = game_frame.splashes = 0;
    hud_reset_pickup_messages();
    stage_events.delay = 0;
    stage_events.active_targets = 0;
    stage_events.special_active = 0;
    stage_events.player_mode = 0;
    stage_events.particle_frame = 0;
    stage_events.brightness_step = 0;
    stage_events.particle_step = 0;
    stage_events.wind_mode = 0;
    stage_events.controls_enabled = 1;
    stage_events.show_results = 0;
    stage_events.impact_delay = 0;
    game_progress.final_blow_player = 0xFFFF;
    stage_events.boss_visible = 0;
    for (i = 0; i < 16; ++i)
    {
        enemy_queue.occupied[i] = 0;
        enemy_queue.pending[i].slot = 0xFFFF;
    }
    stage_events.morph[1] = 0;
    stage_events.morph[0] = 0;
    stage_events.draw_extra_layer = 0;
    stage_events.exiting = 0;
    game_progress.weapon_timer = 0;
    return 0;
}

uint32 campaign_run_action_stage(void)
{
    FUNCTION_MARKER(0x8004CCA8, "SLES_007.30");
    uint32 stage = game_progress.stage, delay;
    sint32 fade;
    if (stage == 0 || stage == 3 || stage == 8 || stage == 12 || stage == 16 || stage == 19)
        game_progress.time_left = 99;
    campaign_begin_stage(stage);
    display_reset_clock();
    game_frame.fade_level = 254;
    game_frame.fade_step = -8;
    game_frame.fade_blend = 2;
    display_present(2 * DISPLAY_FIELD);
    display_set_frame_clear_color(1, 0, 0, 0);
    audio_set_fade(0, 1, 0, 2);
    fade = (sint16)game_frame.fade_level;
    stage_events.slow_disp = 0;
#if USE_NET
    online_game_action(1);
#endif
    while (fade != 255 || game_frame.fade_step)
    {
        controls_poll_pads();
        stage_script_run();
        lighting_update_scene_lights();
        lighting_update_fog_and_tint();
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        game_frame.marker_count = 0;
        collision_reset_bodies();
        collision_reset_colliders();
        lighting_clear_point_lights();
        if (stage_events.special_active)
            player_update_specials();
        else
            player_update();
        if (stage_events.special_active)
            objects_update_special_enemies();
        else
        {
            objects_update();
            enemy_retry_spawn();
        }
        if (!stage_events.special_active)
            ground_draw_region_boundaries();
        collision_separate_bodies();
        collision_resolve_hits();
        if (!stage_events.special_active)
            display_draw_trails();
        effects_update_stage_shake();
        if (!stage_events.special_active)
            scenery_draw();
        camera_update();
        if (game_progress.stage == 4)
            campaign_tick_stage_four();
        camera_build_view_matrix();
        hud_draw_stage();
#if USE_NET
        online_game_hud();
#endif
        display_draw_scr_flash();
        display_draw_fade();
        if (!stage_events.special_active)
        {
            weather_draw_rain();
            weather_draw_snow();
            weather_draw_drifting_particles();
            weather_update_wind();
            weather_draw_sky_bands(game_frame.ordering_table + 2499);
            if (stage_events.draw_extra_layer)
                hud_draw_scrolling_sky_strip(2498);
        }
        campaign_update_stage_exit();
        audio_update_music();
        audio_advance_fade(0);
        audio_flush_sound_queue(1);
        DrawSync(0);
        if (stage_events.pal_pending)
        {
            textures_upload_tinted_pals((sint16)lighting.tint[6], (sint16)lighting.tint[3], (sint16)lighting.tint[4], (sint16)lighting.tint[5]);
            stage_events.pal_pending = 0;
        }
        delay = stage_events.impact_delay;
        game_frame.pending_disp = game_frame.active_disp;
        if (delay)
            stage_events.impact_delay -= 1;
        PutDispEnv(game_frame.pending_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, delay ? 4 * DISPLAY_FIELD : stage_events.slow_disp ? 2 * DISPLAY_FIELD : DISPLAY_ACTION_STEP);
        game_frame.number += 1;
        game_frame.buffer ^= 1;
        hud_check_high_scores();
        if (!stage_events.exiting)
        {
            if (players[0].active && (pads[0].buttons & 0x800 || !pads[0].type))
                hud_run_pause_menu(0);
            if (players[1].active && (pads[1].buttons & 0x800 || !pads[1].type))
                hud_run_pause_menu(1);
        }
        fade = (sint16)game_frame.fade_level;
    }
#if USE_NET
    online_game_action(0);
#endif
    display_set_frame_clear_color(0, 0, 0, 0);
    campaign_release_stage();
    display_clear_framebuffers();
    audio_set_fade(0x8000, (uint32)-8, 0x8000, (uint32)-4);
    audio_advance_fade(2);
    audio_pause_music();
    return audio_stop_all_voices();
}

uint32 campaign_update_stage_exit(void)
{
    FUNCTION_MARKER(0x8004BD40, "SLES_007.30");
    uint32 result;
    if (game_progress.exit_reason == 1)
    {
        if ((sint16)game_frame.fade_level != 0)
            return 16;
        game_frame.fade_step = 16;
        result = stage_events.exiting | 1;
        game_frame.fade_blend = 2;
        stage_events.exiting = result;
        return result;
    }
    if (stage_events.game_over_tick != 0)
    {
        display_draw_spr(192, 140, 1, 257);
        display_draw_spr(169, 86, 1, 255);
        display_draw_spr(119, 98, 1, 256);
        stage_events.game_over_tick += 1;
        result = 16;
        if (stage_events.game_over_tick == 90)
        {
            game_frame.fade_step = 16;
            game_frame.fade_blend = 2;
            result = 2;
        }
        return result;
    }
    result = 1;
    if (!((players[0].active != 0 && players[0].eliminated == 0) | (players[1].active != 0 && players[1].eliminated == 0)))
    {
        stage_events.game_over_tick = 1;
        result = stage_events.exiting | 1;
        game_progress.exit_reason = 2;
        stage_events.exiting = result;
    }
    return result;
}

static uint32 campaign_show_stage_intro(void)
{
    FUNCTION_MARKER(0x800149DC, "SLES_007.30");
    uint8 chapter, part;
    campaign_get_stage_label(game_progress.stage, &chapter, &part);
    if (part == 0 && chapter < 5)
    {
        textures_reserve_map_pages(8);
        textures_save_map_sprs();
        campaign_select_overlay(11);
        world_map_show(chapter, part);
        textures_restore_map_pages();
        textures_restore_map_sprs();
    }
    return campaign_show_stage_splash(game_progress.stage);
}

typedef struct STAGE_TOTALS
{
    uint32 shown[3], targets[3];
    uint32 score, gold, stars;
} STAGE_TOTALS;

static STAGE_TOTALS totals[2];
static uint16 results_timer;

static uint32 campaign_draw_total_val(uint32 x, uint32 y, uint32 val)
{
    FUNCTION_MARKER(0x80050578, "SLES_007.30");
    char text[7];
    uint32 divisor = 100000, started = 0, i, digit;
    for (i = 0; i < 6; ++i)
    {
        digit = val / divisor;
        if (digit)
            started = 1;
        text[i] = (uint8)((started || i == 5) ? digit + 48 : 32);
        val %= divisor;
        divisor /= 10;
    }
    text[6] = 0;
    /* Empty text preserves the original formatter return value */
    if (!text[0])
        return 128;
    return hud_draw_text((sint16)x, (sint16)y, text, 128, 128, 128, 0);
}

static uint32 campaign_add_stage_bonus(uint32 *cur, uint32 target, uint32 *total, uint32 player)
{
    FUNCTION_MARKER(0x8005094C, "SLES_007.30");
    uint32 goal = target, prev = *cur, delta = goal - prev;
    uint32 divisor = 100000, val, digit, product, i;
    if (delta >= 151)
        delta = 150;
    *cur = prev + delta;
    val = delta + *total;
    *total = val;
    for (i = 0; i < 6; ++i)
    {
        digit = val / divisor;
        product = digit * divisor;
        players[(uint16)player].score[i] = digit + 48;
        divisor /= 10;
        val -= product;
    }
    return 0;
}

static uint32 campaign_draw_stage_totals(uint32 slide)
{
    FUNCTION_MARKER(0x80050664, "SLES_007.30");
    uint32 base = 80, player, spacing = 0, x;
    uint8 *packet;
    uint8 *mode;
    uint32 *ordering;
    uint32 i, tpage;
    if (players[0].active && players[1].active)
        base = 32;
    static const char *const labels[] = {"BONUS TIME:", "BONUS LIFE:", "FINAL BLOW:", " ", "TOTAL SCORE:", "TOTAL GOLD:"};
    for (i = 0; i < 6; ++i)
    {
        hud_draw_small_text((sint16)(base - slide), 112 + 16 * i, labels[i]);
    }
    for (player = 0; player < 2; ++player)
    {
        if (!players[player].active)
            continue;
        display_draw_spr(base + spacing + 144, 112 - ((sint16)slide + 8), 1, 4 * players[player].character + 118);
        x = (sint16)(base + spacing - slide + 96);
        spacing += 104;
        campaign_draw_total_val(x, 112, totals[player].shown[0]);
        campaign_draw_total_val(x, 128, totals[player].shown[1]);
        campaign_draw_total_val(x, 144, totals[player].shown[2]);
        campaign_draw_total_val(x, 176, totals[player].score);
        campaign_draw_total_val(x, 192, totals[player].gold);
    }
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    TILE *tile = (void *)packet;
    setTile(tile);
    tile->rgbc.code = 98;
    tile->w = 384;
    tile->h = 251;
    tile->rgbc.r = 32;
    tile->rgbc.g = 32;
    tile->rgbc.b = 0;
    ordering = game_frame.ordering_table;
    display_check_packet_space(game_frame.packet_cursor, 40);
    mode = game_frame.packet_cursor;
    tile->p[0].y = 0;
    tile->p[0].x = 0;
    AddPrim(ordering + 1, packet);
    tpage = game_frame.blend_pages[2];
    game_frame.packet_cursor = mode + 40;
    SetDrawMode((void *)(mode), 1, 1, (uint16)(tpage), NULL);
    ordering = game_frame.ordering_table;
    AddPrim(ordering + 1, mode);
    return *(ordering + 1);
}

void campaign_update_stage_totals(void)
{
    FUNCTION_MARKER(0x80050A08, "SLES_007.30");
    uint32 phase = stage_events.score_phase, player, i, time, val, saved;
    uint32 complete = 0, changed = 0;
    if (phase == 0)
    {
        time = 25 * game_progress.time_left;
        for (player = 0; player < 2; ++player)
        {
            PLAYER *actor = &players[player];
            for (i = 0; i < 3; ++i)
            {
                totals[player].shown[i] = 0;
            }
            for (i = 0; i < 3; ++i)
            {
                totals[player].targets[i] = 0;
            }
            if (!actor->active)
                continue;
            totals[player].targets[0] = time;
            totals[player].targets[1] = 10 * actor->health;
            totals[player].targets[2] = player == game_progress.final_blow_player ? 10000 : 0;
            totals[player].score = 0;
            for (i = 0; i < 6; ++i)
            {
                val = 10 * totals[player].score;
                totals[player].score = val;
                totals[player].score = val - 48 + actor->score[i];
            }
            val = game_progress.rewards[player].gold;
            saved = game_progress.rewards[player].stars;
            totals[player].gold = val;
            totals[player].stars = saved;
        }
        phase = stage_events.score_phase;
        results_timer = 256;
        stage_events.score_phase = (uint16)(phase + 1);
        return;
    }
    if (phase == 1)
    {
        results_timer -= 32;
        saved = results_timer;
        if (!saved)
            stage_events.score_phase = (uint16)(stage_events.score_phase + 1);
        campaign_draw_stage_totals((sint16)saved);
        return;
    }
    if (phase == 2)
    {
        if (!(game_frame.number & 1))
        {
            complete = 1;
            for (player = 0; player < 2; ++player)
            {
                if (!players[player].active)
                    continue;
                for (i = 0; i < 3; ++i)
                {
                    if (totals[player].shown[i] == totals[player].targets[i])
                        continue;
                    changed = 1;
                    complete = 0;
                    campaign_add_stage_bonus(&totals[player].shown[i], totals[player].targets[i], &totals[player].score, player);
                }
            }
        }
        if (changed)
            audio_queue_sound(1, 1, 53, 800, 24000, 512);
        if (complete)
        {
            phase = stage_events.score_phase;
            results_timer = 0;
            stage_events.score_phase = (uint16)(phase + 1);
        }
        campaign_draw_stage_totals(0);
        return;
    }
    if (phase == 3)
    {
        results_timer += 1;
        if (results_timer == 90)
            stage_events.score_phase = 4;
        campaign_draw_stage_totals(0);
    }
}

void campaign_clear_retained_texs(void)
{
    FUNCTION_MARKER(0x80014878, "SLES_007.30");
    /* Runtime GP 80071474 plus original offsets 140 and 18C */
    tex_bank.saved_pals = 0;
    tex_bank.saved_pages = 0;
}

uint32 campaign_release_stage(void)
{
    FUNCTION_MARKER(0x8004BC4C, "SLES_007.30");
    uint32 i;
    scenery_release();
    ground_release();
    for (i = 119; i < 512; ++i)
    {
        models_release(i);
    }
    for (i = 3; i < 32; ++i)
    {
        models_release_anim_bank(i);
    }
    objects_release();
    campaign_release_players();
    camera_release_regions();
    display_release_trails();
    weather_release();
    for (i = 0; i < 2; ++i)
    {
        players[i].portrait = 0;
        players[i].opponent_timer = 0;
    }
    return 0;
}

uint32 campaign_build_common_col_spheres(void)
{
    FUNCTION_MARKER(0x8004B4F0, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        models_build_col_spheres(i + 31, 200, 200, 200);
    }
    return models_build_col_spheres(38, 200, 200, 200);
}

uint32 campaign_load_common_models(void)
{
    FUNCTION_MARKER(0x8004B554, "SLES_007.30");
    uint32 i;
    uint8 loaded[3] = {0};

    textures_load_spr_bank(17, 0, 1000);
    for (i = 0; i < 28; ++i)
    {
        models_load(i + 18, i, 400, 400, 400, 2);
    }
    models_load(46, 28, 400, 400, 400, 0);
    models_load(47, 29, 400, 400, 400, 0);
    models_load(48, 30, 400, 400, 400, 0);
    for (i = 0; i < 4; ++i)
    {
        models_load(49 + i, 31 + i, 400, 400, 400, 1);
    }
    models_load(53, 35, 400, 400, 400, 2);
    models_build_col_spheres(35, 100, 100, 100);
    models_load(54, 36, 300, 300, 300, 2);
    models_build_col_spheres(36, 100, 100, 100);
    models_load(55, 37, 300, 300, 300, 0);
    models_load(56, 38, 600, 600, 600, 2);
    models_load(57, 39, 300, 300, 300, 1);
    models_build_col_spheres(39, 800, 200, 800);
    models_load(58, 40, 600, 600, 600, 1);
    models_build_col_spheres(40, 200, 200, 200);
    campaign_build_common_col_spheres();
    for (i = 0; i < 2; ++i)
    {
        PLAYER *object = &players[i];
        uint32 type;
        if (!object->active)
            continue;
        type = object->character;
        /* Menu and stage selection produce exactly three playable character types */
        if (type >= 3)
            abort();
        if (loaded[type])
            continue;
        if (type == 1)
            campaign_load_tara_res();
        else if (type == 2)
            campaign_load_karo_res();
        else
            campaign_load_axel_res();
        type = object->character;
        /* Resource loaders preserve the player's character type */
        if (type >= 3)
            abort();
        loaded[type] = 1;
    }
    return 2;
}

static uint32 campaign_load_axel_res(void)
{
    FUNCTION_MARKER(0x8004A9E8, "SLES_007.30");
    static const uint8 bones[] = {14, 12, 13, 15};
    static const uint32 slots[] = {56, 58, 57, 59, 60, 61, 62, 63, 64, 65, 66};
    uint32 i;
    audio_reset_actor_sounds(0, 700);
    actor_sounds[0][1].sample = 6;
    actor_sounds[0][2].sample = 6;
    actor_sounds[0][4].sample = 10;
    actor_sounds[0][7].sample = 20;
    actor_sounds[0][0].sample = 5;
    actor_sounds[0][3].sample = 5;
    actor_sounds[0][8].sample = 3;
    actor_sounds[0][8].pitch = 900;
    actor_sounds[0][9].sample = 21;
    actor_sounds[0][9].pitch = 800;
    actor_sounds[0][10].sample = 4;
    actor_sounds[0][10].pitch = 900;
    actor_sounds[0][11].sample = 21;
    actor_sounds[0][11].pitch = 800;
    models_reset_bone_scales();
    bone_scales[8][2] = 300;
    bone_scales[8][1] = 300;
    bone_scales[8][0] = 300;
    bone_scales[9][2] = 300;
    bone_scales[9][1] = 300;
    bone_scales[9][0] = 300;
    for (i = 0; i < sizeof(bones); ++i)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            bone_scales[bones[i]][axis] = 200;
        }
    }
    models_load_skeletal(60, 63, 59, 41, 400, 400, 400, 0, 2);
    for (i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i)
    {
        models_load(78 + i, slots[i], 400, 400, 400, 2);
    }
    models_build_col_spheres(56, 300, 300, 300);
    models_build_col_spheres(58, 120, 120, 120);
    models_build_col_spheres(57, 120, 120, 120);
    models_build_col_spheres(59, 120, 120, 120);
    models_build_col_spheres(61, 300, 300, 100);
    models_build_col_spheres(62, 100, 100, 100);
    models_build_col_spheres(63, 200, 200, 200);
    models_build_col_spheres(64, 200, 200, 200);
    models_build_col_spheres(65, 100, 100, 100);
    return models_build_col_spheres(60, 100, 100, 100);
}

static uint32 campaign_load_tara_res(void)
{
    FUNCTION_MARKER(0x8004AD78, "SLES_007.30");
    static const uint8 bones[] = {8, 9, 14, 12, 13, 15};
    static const uint16 slots[] = {82, 84, 83, 85, 86, 87, 88, 89, 90, 91, 92};
    uint32 i;
    audio_reset_actor_sounds(1, 700);
    actor_sounds[1][0].pitch = 1200;
    actor_sounds[1][1].pitch = 1200;
    actor_sounds[1][2].pitch = 1200;
    actor_sounds[1][3].pitch = 1200;
    actor_sounds[1][4].sample = 11;
    actor_sounds[1][0].sample = 7;
    actor_sounds[1][3].sample = 7;
    actor_sounds[1][8].sample = 7;
    actor_sounds[1][7].sample = 65;
    actor_sounds[1][1].sample = 8;
    actor_sounds[1][2].sample = 8;
    actor_sounds[1][8].pitch = 1000;
    actor_sounds[1][9].sample = 21;
    actor_sounds[1][9].pitch = 800;
    actor_sounds[1][10].sample = 8;
    actor_sounds[1][10].pitch = 1000;
    actor_sounds[1][11].sample = 21;
    actor_sounds[1][11].pitch = 800;
    models_reset_bone_scales();
    for (i = 0; i < sizeof(bones); ++i)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            bone_scales[bones[i]][axis] = i < 2 ? 300 : 200;
        }
    }
    models_load_skeletal(90, 93, 89, 67, 360, 360, 360, 1, 2);
    for (i = 0; i != 11; ++i)
    {
        models_load(108 + i, slots[i], 360, 360, 360, 2);
    }

    models_load_morph(119, 0, 67, 400, 400, 400);
    models_load_morph(120, 1, 69, 400, 400, 400);
    models_build_col_spheres(82, 300, 300, 300);
    models_build_col_spheres(84, 120, 120, 120);
    models_build_col_spheres(83, 120, 120, 120);
    models_build_col_spheres(85, 120, 120, 120);
    models_build_col_spheres(87, 300, 300, 100);
    models_build_col_spheres(88, 100, 100, 100);
    models_build_col_spheres(89, 200, 200, 200);
    models_build_col_spheres(90, 200, 200, 200);
    models_build_col_spheres(91, 100, 100, 100);
    return models_build_col_spheres(86, 100, 100, 100);
}

static uint32 campaign_load_karo_res(void)
{
    FUNCTION_MARKER(0x8004B164, "SLES_007.30");
    static const uint16 model_slots[] = {108, 110, 109, 111, 112, 113, 114, 115, 116, 117, 118};
    uint32 idx;

    audio_reset_actor_sounds(2, 700);
    actor_sounds[2][1].sample = 6;
    actor_sounds[2][2].sample = 6;
    actor_sounds[2][4].sample = 10;
    actor_sounds[2][7].sample = 20;
    actor_sounds[2][0].sample = 5;
    actor_sounds[2][3].sample = 5;
    actor_sounds[2][8].sample = 3;
    actor_sounds[0][8].pitch = 700;
    actor_sounds[2][9].sample = 21;
    actor_sounds[0][9].pitch = 700;
    actor_sounds[2][10].sample = 4;
    actor_sounds[0][10].pitch = 700;
    actor_sounds[2][11].sample = 21;
    actor_sounds[0][11].pitch = 700;

    models_reset_bone_scales();
    bone_scales[8][2] = 300;
    bone_scales[8][1] = 300;
    bone_scales[8][0] = 300;
    bone_scales[9][2] = 300;
    bone_scales[9][1] = 300;
    bone_scales[9][0] = 300;
    bone_scales[14][2] = 200;
    bone_scales[14][1] = 200;
    bone_scales[14][0] = 200;
    bone_scales[12][2] = 200;
    bone_scales[12][1] = 200;
    bone_scales[12][0] = 200;
    bone_scales[13][2] = 200;
    bone_scales[13][1] = 200;
    bone_scales[13][0] = 200;
    bone_scales[15][2] = 200;
    bone_scales[15][1] = 200;
    bone_scales[15][0] = 200;

    models_load_skeletal(122, 125, 121, 93, 400, 400, 400, 2, 2);
    for (idx = 0; idx < 11; ++idx)
    {
        models_load(140 + idx, model_slots[idx], 400, 400, 400, 2);
    }

    models_build_col_spheres(108, 300, 300, 300);
    models_build_col_spheres(110, 120, 120, 120);
    models_build_col_spheres(109, 120, 120, 120);
    models_build_col_spheres(111, 120, 120, 120);
    models_build_col_spheres(113, 300, 300, 100);
    models_build_col_spheres(114, 100, 100, 100);
    models_build_col_spheres(115, 200, 200, 200);
    models_build_col_spheres(116, 200, 200, 200);
    models_build_col_spheres(117, 100, 100, 100);
    return models_build_col_spheres(112, 100, 100, 100);
}

uint32 campaign_release_players(void)
{
    FUNCTION_MARKER(0x80051484, "SLES_007.30");
    for (uint32 idx = 0; idx < 2; ++idx)
    {
        PLAYER *player = &players[idx];
        if (player->skeleton)
            models_release_skeleton(player->skeleton);
        if (player->body)
            collision_release_contact_storage(player->body);
        if (player->attack)
            collision_release_collider(player->attack);
        if (player->defense)
            collision_release_collider(player->defense);
        player->skeleton = NULL;
        player->body = NULL;
        player->attack = player->defense = NULL;
    }
    return 0;
}

uint32 campaign_load_actor_bank11(void)
{
    FUNCTION_MARKER(0x80049990, "SLES_007.30");
    audio_reset_actor_sounds(11, 700);
    actor_sounds[11][0].sample = 36;
    actor_sounds[11][1].sample = 36;
    actor_sounds[11][2].sample = 37;
    actor_sounds[11][3].sample = 37;
    actor_sounds[11][4].sample = 38;
    actor_sounds[11][7].sample = 54;
    models_reset_bone_scales();
    return models_load_skeletal(311, 312, 310, 229, 350, 350, 350, 11, 2);
}

uint32 campaign_load_actor_banks5_and_6(void)
{
    FUNCTION_MARKER(0x800495B0, "SLES_007.30");
    static const uint16 values[7] = {36, 36, 37, 37, 38, 35, 47};
    uint32 i;
    audio_reset_actor_sounds(5, 700);
    for (i = 0; i < 7; ++i)
    {
        actor_sounds[5][i].sample = values[i];
    }
    models_reset_bone_scales();
    models_load_skeletal(219, 220, 218, 149, 400, 400, 400, 5, 2);
    return models_load_skeletal(236, 237, 235, 164, 400, 400, 400, 6, 2);
}

uint32 campaign_load_actor_bank13(void)
{
    FUNCTION_MARKER(0x80049B5C, "SLES_007.30");
    audio_reset_actor_sounds(13, 700);
    actor_sounds[13][0].sample = 45;
    actor_sounds[13][1].sample = 46;
    actor_sounds[13][2].sample = 46;
    actor_sounds[13][3].sample = 46;
    actor_sounds[13][4].sample = 46;
    models_reset_bone_scales();
    bone_scales[1][1] = 200;
    bone_scales[1][0] = 200;
    bone_scales[1][2] = 200;
    return models_load_skeletal(349, 350, 348, 263, 400, 400, 400, 13, 2);
}

uint32 campaign_load_actor_bank7(void)
{
    FUNCTION_MARKER(0x80049694, "SLES_007.30");
    static const uint16 values[7] = {31, 31, 32, 32, 33, 35, 47};
    uint32 i;
    audio_reset_actor_sounds(7, 700);
    for (i = 0; i < 7; ++i)
    {
        actor_sounds[7][i].sample = values[i];
    }
    models_reset_bone_scales();
    return models_load_skeletal(243, 244, 242, 169, 400, 400, 400, 7, 2);
}

static void campaign_configure_forest_sounds(ACTOR_SOUND *sounds, uint16 fourth)
{
    sounds[1].sample = 6;
    sounds[2].sample = 6;
    sounds[4].sample = fourth;
    sounds[5].sample = 34;
    sounds[0].sample = 5;
    sounds[3].sample = 5;
    sounds[6].sample = 47;
}

uint32 campaign_load_actor_bank8(void)
{
    FUNCTION_MARKER(0x80049740, "SLES_007.30");
    audio_reset_actor_sounds(8, 700);
    campaign_configure_forest_sounds(actor_sounds[8], 9);
    models_reset_bone_scales();
    return models_load_skeletal(260, 261, 259, 184, 400, 400, 400, 8, 2);
}

uint32 campaign_load_actor_bank9(void)
{
    FUNCTION_MARKER(0x800497EC, "SLES_007.30");
    audio_reset_actor_sounds(9, 700);
    campaign_configure_forest_sounds(actor_sounds[9], 9);
    models_reset_bone_scales();
    bone_scales[9][1] = 300;
    bone_scales[9][0] = 300;
    return models_load_skeletal(277, 278, 276, 199, 400, 400, 400, 9, 2);
}

uint32 campaign_load_stage2_bank26(void)
{
    FUNCTION_MARKER(0x8004A4F4, "SLES_007.30");
    audio_reset_actor_sounds(26, 700);
    campaign_configure_forest_sounds(actor_sounds[26], 44);
    models_reset_bone_scales();
    bone_scales[9][1] = 300;
    bone_scales[9][0] = 400;
    return models_load_skeletal(561, 562, 560, 451, 400, 400, 400, 26, 2);
}

uint32 campaign_load_stage6_bank26(void)
{
    FUNCTION_MARKER(0x8004A5B8, "SLES_007.30");
    audio_reset_actor_sounds(26, 700);
    campaign_configure_forest_sounds(actor_sounds[26], 44);
    models_reset_bone_scales();
    return models_load_skeletal(578, 579, 577, 451, 400, 400, 400, 26, 2);
}

uint32 campaign_load_actor_bank3(void)
{
    FUNCTION_MARKER(0x8004944C, "SLES_007.30");
    audio_reset_actor_sounds(3, 700);
    actor_sounds[3][0].sample = 36;
    actor_sounds[3][1].sample = 36;
    actor_sounds[3][2].sample = 37;
    actor_sounds[3][3].sample = 37;
    actor_sounds[3][4].sample = 38;
    actor_sounds[3][5].sample = 49;
    actor_sounds[3][6].sample = 48;
    models_reset_bone_scales();
    bone_scales[3][1] = 300;
    return models_load_skeletal(185, 186, 184, 119, 400, 400, 400, 3, 2);
}

uint32 campaign_load_actor_bank4(void)
{
    FUNCTION_MARKER(0x80049504, "SLES_007.30");
    audio_reset_actor_sounds(4, 700);
    actor_sounds[4][1].sample = 6;
    actor_sounds[4][2].sample = 6;
    actor_sounds[4][4].sample = 9;
    actor_sounds[4][5].sample = 34;
    actor_sounds[4][0].sample = 5;
    actor_sounds[4][3].sample = 5;
    actor_sounds[4][6].sample = 47;
    models_reset_bone_scales();
    return models_load_skeletal(202, 203, 201, 134, 400, 400, 400, 4, 2);
}
