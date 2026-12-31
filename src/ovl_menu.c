#include "ovl_menu.h"
#include "hd.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "campaign.h"
#include "controls.h"
#include "online.h"
#include "online_game.h"
#include "display.h"
#include "enemy.h"
#include "geometry.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "player.h"
#include "scenery.h"
#include "startup.h"
#include "textures.h"

#include "xport.h"
#if USE_NET
    #include <stdio.h>
    #include <string.h>
#endif

static uint32 menu_draw_panels(uint32 shade);
static uint32 menu_draw_panel_rows(void);
static uint32 menu_draw_mode_title(void);
static uint32 menu_draw_options_title(void);
static void menu_draw_option(const char *const *strings, uint32 y, const uint16 *values, uint32 r, uint32 g, uint32 b);
static void menu_center_label(uint32 y, const char *text, uint32 shade);
#if USE_NET
static void menu_online_label(uint32 y, const char *text, ONLINE_STYLE style);
static void menu_build_multiplayer(void);
#endif
static void menu_draw_high_score(uint32 x_argument, uint32 y_argument, uint32 idx);
static void menu_center_text(const char *text, uint32 y, uint32 r, uint32 g, uint32 b, uint32 flags);
static void menu_draw_small_text(uint32 x, uint32 y, const uint8 *text);
static void menu_draw_large_text(uint32 x, uint32 y, const uint8 *text);
static uint32 menu_draw_panel(uint32 x, uint32 y, uint32 shade);
static void menu_draw_options_help(uint32 idx);
static uint32 menu_cycle_option(uint16 *selection, uint32 count);
static uint32 menu_adjust_volume(uint32 *volume);
static uint32 menu_play_move_sound(void);
static uint32 menu_draw_character_label(uint32 idx, uint32 tex_offset);
static uint32 menu_draw_slider(uint32 y, uint32 val);
static uint32 menu_play_confirm_sound(void);
static uint32 menu_present(void);
static uint32 menu_run(void);

MENU_STATE menu_state;

#if USE_NET
enum
{
    MODE_MULTIPLAYER = 2,
    SPR_MULTIPLAYER = 206
};

static const sint16 mode_y[] = {128, 152, 176, 208};
static const uint16 mode_sprite[] = {2, 3, SPR_MULTIPLAYER, 4};
#else
static const sint16 mode_y[] = {128, 152, 184};
static const uint16 mode_sprite[] = {2, 3, 4};
#endif
enum
{
    MODE_COUNT = sizeof(mode_sprite) / sizeof(mode_sprite[0])
};

static const uint16 selection_sounds[] = {5, 6, 7};
static const sint16 option_y[] = {48, 64, 80, 96, 112, 136, 160, 184, 200};
static const uint8 option_first_label[] = {0, 3, 5, 7, 9, 10, 11, 12, 13};
static const char *const option_labels[] = {
    "LEVEL EASY",
    "LEVEL MEDIUM",
    "LEVEL HARD",
    "CAMERA CLASSIC",
    "CAMERA ARCADE",
    "MANUAL ENEMY LOCK",
    "AUTOMATIC ENEMY LOCK",
    "BLOOD",
    "NO BLOOD",
    "FX VOLUME",
    "CD VOLUME",
    "MASTER VOLUME",
    "SAVE AND LOAD",
    "PREVIOUS",
};

static const uint16 *const option_values[9] = {
    &game_options.difficulty,
    &game_options.arcade_camera,
    &game_options.auto_lock,
    &game_options.no_blood,
};

static uint32 menu_load_axel_preview(void)
{
    models_reset_bone_scales();
    return models_load_skeletal(62, 63, 61, 41, 400, 400, 400, 0, 2);
}

static uint32 menu_load_tara_preview(void)
{
    models_reset_bone_scales();
    return models_load_skeletal(92, 93, 91, 67, 360, 360, 360, 1, 2);
}

static uint32 menu_load_karo_preview(void)
{
    models_reset_bone_scales();
    return models_load_skeletal(124, 125, 123, 93, 400, 400, 400, 2, 2);
}

static void menu_reset(void)
{
    display_set_frame_clear_color(1, 0, 0, 0);
    game_frame.number = 0;
    game_frame.buffer = 0;
    display_reset_clock();
    game_frame.shake_offset = game_frame.shake_speed = game_frame.flash_step = 0;
    game_frame.flash[0] = game_frame.flash[1] = game_frame.flash[2] = 0;
    audio_set_fade(0, 0, 255, 0);
    audio_reset_sound_queue();
}

static sint32 menu_flash(uint32 vel, uint32 outward)
{
    uint32 frame = game_frame.number;
    if (!(frame & 15))
        audio_queue_sound(1, 1, 3, 1500, 26000, 512);
    if (frame & 1)
        display_set_frame_clear_color(1, 0, 0, 0);
    else
        display_set_frame_clear_color(1, 192, 255, 255);
    menu_state.panel_offset = (uint16)(menu_state.panel_offset + (outward ? vel : 0 - vel));
    if (!(frame & 1))
    {
        ++vel;
        game_frame.shake_speed = 3;
    }
    menu_draw_panels(128);
    menu_draw_panel_rows();
    return vel;
}

static void menu_burst(void)
{
    game_frame.shake_speed = 8;
    game_frame.flash[2] = 255;
    game_frame.flash[1] = 255;
    game_frame.flash[0] = 255;
    game_frame.flash_step = 4;
}

static uint32 menu_show_scores(void)
{
    sint32 pos = -800;
    uint32 state = 0, timer = 0, i;
    sint32 y;
    menu_reset();
    game_frame.fade_level = 254;
    game_frame.fade_step = -16;
    game_frame.fade_blend = 2;
    while (game_frame.fade_level != 255 || game_frame.fade_step)
    {
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        menu_state.panel_offset = (uint16)((sint16)pos / -4);
        menu_draw_panels((uint16)((sint16)(pos + 800) * 64 / 800));
        y = (sint16)pos;
        for (i = 0; i < 10; ++i)
        {
            menu_draw_high_score((uint32)-16, y, i);
            y = (sint16)(y + 80);
        }
        if (state == 1)
        {
            if (timer)
                timer = (uint16)(timer - 1);
            if (timer == 1)
                game_frame.fade_step = 16;
        }
        else if (!state)
        {
            if ((sint16)pos)
                pos += 4;
            else
            {
                state = 1;
                timer = 180;
                menu_burst();
                audio_queue_sound(1, 1, 12, 1200, 32000, 512);
            }
        }
        if (pads[0].buttons & 0x800 && !game_frame.fade_level)
            game_frame.fade_step = 16;
        menu_present();
    }
    display_clear_framebuffers();
    audio_stop_all_voices();
    return audio_pause_music();
}

static uint32 menu_choose_mode(void)
{
    uint32 state = 0, selection = 0, idle = 0, done = 0, timer = 0, i;
    sint32 vel = 0, slide = 0;
    menu_reset();
#if USE_NET
    if (online_active())
    {
        state = 2;
        menu_state.panel_offset = 0;
    }
#endif
    game_frame.fade_step = 0;
    game_frame.fade_level = 0;
    menu_state.panel_offset = state == 2 ? 0 : 256;
    audio_queue_sound(1, 0, 2, 1500, 32000, 512);
    while (!done)
    {
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        switch (state)
        {
            case 0:
                vel = menu_flash(vel, 0);
                if ((sint16)menu_state.panel_offset <= 0)
                {
                    state = 1;
                    menu_burst();
                    menu_state.panel_offset = 0;
                    display_set_frame_clear_color(1, 0, 0, 0);
                    audio_queue_sound(4, 0, 0, 0, 0, 0);
                    audio_queue_sound(1, 1, 4, 1500, 20000, 512);
                    timer = 50;
                    slide = 384;
                    vel = 32;
                }
                break;
            case 1:
                menu_draw_panels(64);
                menu_draw_mode_title();
                menu_draw_panel((uint32)(-24 - slide), 8, 128);
                if ((sint16)timer)
                    timer = (uint16)(timer - 1);
                if ((sint16)timer == 1)
                {
                    audio_queue_sound(1, 0, 11, 1000, 32000, 512);
                    audio_play_music(13, 230, 65535);
                    audio_set_fade(0, 1, 0x8000, 0);
                }
                if (!(sint16)timer)
                {
                    slide -= vel;
                    if (!(game_frame.number & 1))
                        vel += 2;
                    if ((sint16)slide <= 0)
                    {
                        slide = 0;
                        state = 2;
                        timer = 25;
                        menu_burst();
                        audio_queue_sound(1, 1, 12, 900, 32000, 512);
                    }
                }
                break;
            case 2:
                if ((sint16)timer)
                {
                    timer = (uint16)(timer - 1);
                    if (!timer)
                        audio_queue_sound(1, 0, 9, 1000, 32000, 512);
                }
                menu_draw_panels(64);
#if USE_NET
                sint32 enter = selection == MODE_MULTIPLAYER && (pads[0].buttons & PADRdown);
                static uint16 previous_keys;
                uint16 menu_keys = pads[0].buttons & ~previous_keys;
                previous_keys = pads[0].buttons;
                sint32 was_open = online_active();
                sint32 network = online_menu(pads[0].buttons, enter && !was_open, menu_online_label);
                if (network || was_open)
                {
                    idle = 0;
                    if (network > 0)
                    {
                        selection = 1;
                        game_frame.number = 0;
                        menu_state.consumed = 0;
                        done = 1;
                    }
                    if (was_open != online_active() || network > 0 || (menu_keys & (PADstart | PADRdown | PADRup | PADRleft | PADRright)))
                        menu_play_confirm_sound();
                    else if (menu_keys & (PADLup | PADLdown | PADLleft | PADLright))
                        menu_play_move_sound();
                    break;
                }
#endif
                menu_draw_mode_title();
                menu_draw_panel((uint32)-24, 8, 128);
                for (i = 0; i < MODE_COUNT; ++i)
                {
                    /* MIPS supplies equal red, green and blue for each menu item */
                    uint32 shade = 48;
                    if (i == selection)
                    {
                        shade = game_frame.number & 63;
                        if (shade >= 32)
                            shade = 64 - shade;
                        shade = 2 * shade + 128;
                    }
                    display_draw_shaded_spr(192, mode_y[i], 125, mode_sprite[i], shade, shade, shade);
                }
                if (selection == 1 && pads[1].type != 65)
                    selection = 0;
                if (pads[0].buttons & 0x1000)
                {
                    idle = 0;
                    if ((uint16)selection)
                    {
                        --selection;
                        menu_play_move_sound();
                        menu_state.consumed = (uint16)(menu_state.consumed | 0x1000);
                        if ((uint16)selection == 1 && pads[1].type != 65)
                            selection = 0;
                    }
                }
                if (pads[0].buttons & 0x4000)
                {
                    idle = 0;
                    if ((uint16)selection < MODE_COUNT - 1)
                    {
                        ++selection;
                        menu_play_move_sound();
                        menu_state.consumed = (uint16)(menu_state.consumed | 0x4000);
                        if ((uint16)selection == 1 && pads[1].type != 65)
                            selection = 2;
                    }
                }
                i = idle;
                if (selection < MODE_COUNT && (pads[0].buttons & 0x40))
                {
                    timer = 100;
                    menu_play_confirm_sound();
                    state = 3;
                    menu_state.consumed = (uint16)(menu_state.consumed | 0x40);
                    idle = 0;
                    audio_set_fade(0x8000, (uint32)-16, 0x8000, 0);
                    i = 0;
                }
                idle = (uint16)(idle + 1);
                if (i >= 1801)
                {
                    audio_set_fade(0x8000, (uint32)-16, 0x8000, 0);
                    state = 4;
                    vel = 0;
                    audio_queue_sound(1, 0, 2, 1500, 32000, 512);
                    selection = 255;
                }
                break;
            case 3:
                if ((sint16)timer)
                {
                    timer = (uint16)(timer - 1);
                    if (!timer)
                    {
                        state = 4;
                        vel = 0;
                        audio_queue_sound(1, 0, 2, 1500, 32000, 512);
                    }
                }
                menu_draw_panels(64);
                menu_draw_mode_title();
                menu_draw_panel((uint32)-24, 8, 128);
                for (i = 0; i < MODE_COUNT; ++i)
                {
                    if (i != (uint16)selection || (game_frame.number & 15u) >= 8)
                        display_draw_spr(192, mode_y[i], 125, mode_sprite[i]);
                }
                break;
            case 4:
                vel = menu_flash(vel, 1);
                if ((sint16)menu_state.panel_offset >= 257)
                {
                    display_set_frame_clear_color(1, 0, 0, 0);
                    done = 1;
                }
                break;
        }
        menu_present();
        audio_update_music();
    }
    display_clear_framebuffers();
    audio_stop_all_voices();
    audio_pause_music();
    return selection == MODE_COUNT - 1 ? 2 : (uint16)selection;
}

static uint32 menu_run_options(void)
{
    uint32 state = 0, done = 0, selection = 0, accepted = 0, i;
    uint32 vel = 0;
    menu_reset();
    menu_state.panel_offset = 256;
    game_frame.fade_step = 0;
    game_frame.fade_level = 0;
    audio_queue_sound(1, 0, 2, 1500, 32000, 512);
    do
    {
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        switch (state)
        {
            case 0:
                vel = menu_flash(vel, 0);
                if ((sint16)menu_state.panel_offset <= 0)
                {
                    state = 1;
                    menu_burst();
                    menu_state.panel_offset = 0;
                    display_set_frame_clear_color(1, 0, 0, 0);
                    audio_queue_sound(4, 0, 0, 0, 0, 0);
                    audio_queue_sound(1, 1, 4, 1500, 20000, 512);
                }
                break;
            case 1:
                menu_draw_panels(64);
                audio_play_music(13, 230, 65535);
                audio_set_fade(0, 1, 0x8000, 0);
                state = 2;
                break;
            case 2:
                menu_draw_panels(64);
                menu_draw_options_title();
                menu_draw_panel((uint32)-24, (uint32)-24, 128);
                for (i = 0; i < 9; ++i)
                {
                    uint32 r = 128, g = 128, b = 128;
                    if (i == (uint16)selection)
                    {
                        b = game_frame.number & 63;
                        if (b >= 32)
                            b = 64 - b;
                        b = 2 * b + 128;
                        r = g = 128 - (b >> 2);
                    }
                    if (i == 7)
                        menu_center_label(option_y[i], option_labels[12], b);
                    else
                        menu_draw_option(option_labels + option_first_label[i], option_y[i], option_values[i], b, r, g);
                }
                menu_draw_options_help((uint16)selection >= 7);
                menu_draw_slider(option_y[4] + ((sint16)menu_state.vertical_offset) + 11, (uint16)game_options.effects_volume);
                menu_draw_slider(option_y[5] + ((sint16)menu_state.vertical_offset) + 11, (uint16)game_options.cd_volume);
                menu_draw_slider(option_y[6] + ((sint16)menu_state.vertical_offset) + 11, (uint16)game_options.master_volume);
                if (pads[0].buttons & 0x1000 && (uint16)selection)
                {
                    --selection;
                    menu_play_move_sound();
                    menu_state.consumed = (uint16)(menu_state.consumed | 0x1000);
                }
                if (pads[0].buttons & 0x4000 && (uint16)selection < 8)
                {
                    ++selection;
                    menu_play_move_sound();
                    menu_state.consumed = (uint16)(menu_state.consumed | 0x4000);
                }
                switch ((uint16)selection)
                {
                    case 0:
                        menu_cycle_option(&game_options.difficulty, 3);
                        break;
                    case 1:
                        menu_cycle_option(&game_options.arcade_camera, 2);
                        break;
                    case 2:
                        menu_cycle_option(&game_options.auto_lock, 2);
                        break;
                    case 3:
                        menu_cycle_option(&game_options.no_blood, 2);
                        break;
                    case 4:
                        menu_adjust_volume(&game_options.effects_volume);
                        break;
                    case 5:
                        menu_adjust_volume(&game_options.cd_volume);
                        break;
                    case 6:
                        menu_adjust_volume(&game_options.master_volume);
                        break;
                    case 7:
                    case 8:
                        if (pads[0].buttons & 0x40)
                        {
                            accepted = 1;
                            menu_play_confirm_sound();
                        }
                        break;
                }
                if (pads[0].buttons & 0x10)
                {
                    accepted = 1;
                    selection = 8;
                }
                if (accepted)
                {
                    state = 3;
                    menu_state.consumed = (uint16)(menu_state.consumed | 0x50);
                    vel = 0;
                    audio_set_fade(0x8000, (uint32)-16, 0x8000, 0);
                    audio_queue_sound(1, 0, 2, 1500, 32000, 512);
                }
                break;
            case 3:
                vel = menu_flash(vel, 1);
                if ((sint16)menu_state.panel_offset >= 257)
                {
                    display_set_frame_clear_color(1, 0, 0, 0);
                    done = 1;
                }
                break;
        }
        menu_present();
        audio_update_music();
    } while (!done);
    display_clear_framebuffers();
    audio_stop_all_voices();
    audio_pause_music();
    return (uint16)selection;
}

static uint32 menu_select_characters(uint32 mode)
{
    uint16 angle[4], speed[4];
    uint8 chosen[4], occupied[4], sel[2] = {0, 1}, latched[2] = {1, 1}, confirmed[2] = {0, 0};
    SKELETON *objects[3], *object;
    MESH *mesh;
    ANIMATION_STATE entities[3] = {0};
    uint32 targets[2][4];
    uint32 cancelled = 0, state = 0, fade = 128, wait = 0, i, player;
    mode = (uint16)mode;
    display_set_frame_clear_color(1, 0, 0, 0);
    game_frame.fade_level = 254;
    game_frame.fade_step = -16;
    game_frame.number = 0;
    game_frame.buffer = 0;
    display_reset_clock();
    game_frame.fade_blend = 2;
    game_frame.shake_offset = 0;
    game_frame.shake_speed = 0;
    game_frame.flash_step = 0;
    game_frame.flash[2] = 0;
    game_frame.flash[1] = 0;
    game_frame.flash[0] = 0;
    audio_set_fade(0, 0, 255, 0);
    audio_play_music(15, 230, 65535);
    audio_set_fade(0, 1, 0x8000, 0);
    audio_reset_sound_queue();
    for (i = 0; i < 3; ++i)
    {
        chosen[i] = 0;
        speed[i] = 0;
        angle[i] = 0;
        objects[i] = models_create_skeleton(i);
        mesh = objects[i]->root;
        if (i == 1)
            mesh[1].depth_bias = -32;
        entities[i].bank = (uint16)i;
        entities[i].track = objects[i]->track;
        entities[i].trail = 0xFFFF;
        models_start_anim(&entities[i], 0);
        mesh->rot.axis[1] = 2048;
        mesh->pos.ux = 2000 * i - 2000;
        mesh->pos.uy = 2000;
        mesh->pos.uz = 7000;
        occupied[i] = 0;
    }
    camera_reset();
    game_camera.rot[1] = (uint16)0;
    game_camera.rot[0] = (uint16)0;
    game_camera.rot[2] = (uint16)0;
    game_camera.pos.ux = 0;
    game_camera.pos.uy = 0;
    game_camera.pos.uz = -1000;
    lighting_reset_stage_tint();
    {
        static const SCENE_LIGHT menu_lights[] = {
            {512,          2816, {255, 200, 200}},
            {768,          2048, {200, 200, 132}},
            {(uint16)-256, 1280, {0, 32, 128}   },
        };
        for (i = 0; i < 3; ++i)
        {
            lighting.target[i] = lighting.cur[i] = menu_lights[i];
        }
        lighting.target_tint[0] = 64;
        lighting.tint[0] = 64;
        lighting.target_tint[1] = 64;
        lighting.tint[1] = 64;
        lighting.target_tint[2] = 64;
        lighting.tint[2] = 64;
    }
    if (mode == 1)
    {
        confirmed[1] = 1;
        targets[0][0] = 0;
        targets[0][1] = 2000;
        targets[0][2] = 6000;
    }
    else
    {
        targets[0][0] = -1000;
        targets[0][1] = 2000;
        targets[0][2] = 6000;
        targets[1][0] = 1000;
        targets[1][1] = 2000;
        targets[1][2] = 6000;
    }
    while (game_frame.fade_level != 255 || game_frame.fade_step)
    {
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        lighting_update_scene_lights();
        lighting_update_fog_and_tint();
        camera_build_view_matrix();
        for (player = 0; player < 2; ++player)
        {
            if (pads[player].buttons)
            {
                if (latched[player])
                    pads[player].buttons = 0;
            }
            else
                latched[player] = 0;
        }
#if USE_NET
        if (online_playing() && online_game_left())
        {
            cancelled = 1;
            break;
        }
#endif
        if (state == 1)
        {
            if (pads[0].buttons & 0x10 && !cancelled)
            {
                cancelled = 1;
                game_frame.fade_step = 16;
            }
            if (mode == 2 && pads[1].buttons & 0x10 && !cancelled)
            {
                cancelled = 1;
                game_frame.fade_step = 16;
            }
            for (player = 0; player < 2; ++player)
            {
                if (!confirmed[player] && !cancelled)
                {
                    uint32 keys = pads[player].buttons;
                    while (occupied[sel[player]])
                    {
                        sel[player] = (uint8)((sel[player] + 1) % 3);
                    }
                    if (keys & 0x8000)
                    {
                        do
                        {
                            sel[player] = sel[player] ? sel[player] - 1 : 2u;
                        } while (occupied[sel[player]]);
                        menu_play_move_sound();
                        latched[player] = 1;
                    }
                    if (keys & 0x2000)
                    {
                        do
                        {
                            sel[player] = sel[player] == 2 ? 0 : sel[player] + 1;
                        } while (occupied[sel[player]]);
                        menu_play_move_sound();
                        latched[player] = 1;
                    }
                    if (keys & 0x40)
                    {
                        confirmed[player] = 1;
                        occupied[sel[player]] = (uint8)(player + 1);
                        chosen[sel[player]] = 1;
                        latched[player] = 1;
                        menu_play_confirm_sound();
                        game_frame.shake_speed = 8;
                        speed[sel[player]] = 160;
                        audio_queue_sound(1, 1, 4, 2000, 10000, 512);
                        audio_queue_sound(1, 2, selection_sounds[sel[player]], 1000, 30000, 512);
                        game_frame.flash[0] = 128;
                        game_frame.flash[1] = 64;
                        game_frame.flash[2] = 0;
                        game_frame.flash_step = 16;
                    }
                    menu_draw_character_label(sel[player], player);
                }
            }
            if (confirmed[0] && confirmed[1])
            {
                wait = 250;
                state = 2;
                audio_set_fade(0x8000, (uint32)-8, 0x8000, 0);
            }
        }
        else if (state == 2)
        {
            if (fade)
                --fade;
            if (wait)
            {
                wait = (uint16)(wait - 1);
                if (wait == 150)
                    audio_queue_sound(1, 0, 10, 1000, 30000, 512);
                if (!wait)
                    game_frame.fade_step = 16;
            }
        }
        else if (!state && !game_frame.fade_level && !game_frame.fade_step)
        {
            state = 1;
            audio_queue_sound(1, 0, 8, 1000, 30000, 512);
        }
        if (fade)
        {
            sint32 y = (sint16)menu_state.vertical_offset;
            for (i = 0; i < 4; ++i)
            {
                display_draw_shaded_spr((i & 1) ? 192 : 0, y + (i >= 2 ? 128 : 0), 2499, 62 + i, fade, fade, fade);
            }
        }
        for (i = 0; i < 3; ++i)
        {
            uint32 x = 96 + 96 * i;
            angle[i] = (uint16)(angle[i] - speed[i] & 4095);
            billboards_draw_rotated_spr(x, 190, 2498, chosen[i] ? 203 : 198 + i, ((sint16)angle[i]), 1);
            billboards_draw_rotated_spr(x, 190, 2498, chosen[i] ? 202 : 201, ((sint16)angle[i]), (uint32)-1);
            if (!(game_frame.number & 1) && (sint16)speed[i] >= 33)
                speed[i] = (uint16)(speed[i] - 1);
        }
        for (i = 0; i < 3; ++i)
        {
            if (occupied[i])
            {
                object = objects[i];
                mesh = object->root;
                geometry_approach_pos(mesh->pos.axis, targets[(occupied[i] - 1u)], 128, 8);
                models_pose_skeleton(&entities[i], object);
                models_apply_anim_motion(mesh->pos.axis, &entities[i], ((sint16)mesh->rot.axis[1]));
                models_advance_anim(&entities[i]);
                lighting_set_ground_light(0xFFFFF);
                mesh_render_draw_vertex_lit(mesh);
            }
        }
        menu_present();
        audio_update_music();
    }
    display_clear_framebuffers();
    audio_stop_all_voices();
    audio_pause_music();
    for (i = 0; i < 3; ++i)
    {
        models_release_skeleton(objects[i]);
    }
    if (cancelled)
    {
#if USE_NET
        online_cancel_selection();
#endif
        return 0;
    }
    players[0].active = 1;
    players[0].weapon = 0;
    players[1].active = 0;
    players[0].character = sel[0];
    if (mode == 2)
    {
        players[1].active = 2;
        players[1].weapon = 0;
        players[1].character = sel[1];
    }
    return mode;
}

static void menu_run_save_load(void)
{
    static const char save_label[] = "SAVE";
    static const char load_label[] = "LOAD";
    uint32 sel = 0, latch = 1, done = 0;
    game_frame.fade_level = 254;
    game_frame.fade_step = -16;
    game_frame.fade_blend = 2;
    audio_reset_sound_queue();
    while (!done || game_frame.fade_step)
    {
        uint32 keys = pads[0].buttons;
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        menu_center_label(90, save_label, sel == 0 ? 192 : 96);
        menu_center_label(126, load_label, sel == 1 ? 192 : 96);
        if (!keys)
            latch = 0;
        if (!done && !latch && !game_frame.fade_level)
        {
            if (keys & 0x5000)
            {
                sel ^= 1;
                latch = 1;
            }
            if (keys & 0x40)
            {
                sint32 result = sel ? controls_load_settings() : controls_save_settings();
                if (result < 0)
                    xport_message_error("Legend", sel ? "Load failed" : "Save failed");
                done = 1;
                game_frame.fade_step = 16;
            }
            if (keys & 0x10)
            {
                done = 1;
                game_frame.fade_step = 16;
            }
        }
        menu_present();
        audio_update_music();
    }
    display_clear_framebuffers();
    display_present(DISPLAY_FIELD);
}

uint32 menu_open(void)
{
    FUNCTION_MARKER(0x80014B18, "SLES_007.30");
    campaign_select_overlay(7);
    return (uint16)menu_run();
}

static uint32 menu_draw_panels(uint32 shade)
{
    sint32 color = (sint16)shade;
    sint32 left = -(sint16)menu_state.panel_offset;
    sint32 y = (sint16)menu_state.vertical_offset;
    sint32 right;
    display_draw_shaded_spr(left, y, 128, 6, color, color, color);
    display_draw_shaded_spr(left, y + 128, 128, 7, color, color, color);
    menu_state.left_edge = (uint16)-menu_state.panel_offset;
    right = (sint16)(menu_state.panel_offset + 192);
    menu_state.right_edge = (uint16)(menu_state.panel_offset + 177);
    display_draw_shaded_spr(right - 15, y, 128, 8, color, color, color);
    return display_draw_shaded_spr(right - 28, y + 128, 128, 9, color, color, color);
}

static uint32 menu_draw_panel_rows(void)
{
    static const struct
    {
        uint16 left, right, y;
    } rows[] = {
        {209, 30,    22 },
        {225, 44,    69 },
        {194, 12,    112},
        {167, 65521, 158},
        {173, 65529, 206},
    };

    uint32 i = 0;
    while (i < sizeof(rows) / sizeof(rows[0]))
    {
        sint32 x = menu_state.left_edge + rows[i].left;
        sint32 y = rows[i].y + menu_state.vertical_offset;
        sint32 end = (sint16)(menu_state.right_edge + rows[i].right);
        while ((sint16)x < end)
        {
            display_draw_spr((sint16)x, (sint16)y, 127, 12);
            display_draw_blended_spr((sint16)x, (sint16)y, 126, 11, 128, 128, 128, 2);
            y = y - 8 + (startup_next_random() & 15);
            x += 32;
        }
        ++i;
    }
    return (uint16)i;
}

static uint32 menu_draw_mode_title(void)
{
    return display_draw_spr(192, 24, 125, 10);
}

static uint32 menu_draw_options_title(void)
{
    return display_draw_spr(192, 38, 125, 5);
}

static void menu_draw_option(const char *const *strings, uint32 y, const uint16 *values, uint32 r, uint32 g, uint32 b)
{
    sint32 idx = values ? (sint16)*values : 0;
    menu_center_text(strings[idx], (sint16)y, (uint16)r, (uint16)g, (uint16)b, 0);
}

static void menu_center_label(uint32 y, const char *text, uint32 shade)
{
    shade = (uint16)shade;
    menu_center_text(text, (sint16)y, shade, shade, shade, 0);
}

static void menu_draw_high_score(uint32 x_argument, uint32 y_argument, uint32 idx)
{
    sint32 x = (sint16)x_argument, y = (sint16)y_argument;
    const HIGH_SCORE *item = &high_scores[(uint16)idx];
    sint32 shade;
    uint8 chapter, part;
    uint8 stage_text[] = "L:0-0";
    uint8 score_text[7] = {0};
    uint32 val, divisor, pos, started = 0;
    if ((uint16)(y_argument + 96) >= 353)
        return;
    shade = (sint16)(256 - y_argument);
    if (shade < 0)
        shade = 0;
    if (shade > 256)
        shade = 256;
    menu_draw_panel(x, y, (uint16)(shade >> 1));
    display_draw_spr(x + 142, y + 62, 120, 4 * item->character + 186);
    display_draw_blended_spr(x + 144, y + 64, 120, 4 * item->character + 186, 32, 32, 32, 1);
    menu_draw_small_text((sint16)(x_argument + 166), (sint16)(y_argument + 39), item->name);
    campaign_get_stage_label(item->stage, &chapter, &part);
    stage_text[2] = (uint8)(chapter + 48);
    stage_text[4] = (uint8)(part + 48);
    menu_draw_small_text((sint16)(x_argument + 214), (sint16)(y_argument + 39), stage_text);
    val = item->score;
    divisor = 100000;
    for (pos = 0; pos < 6; ++pos)
    {
        uint32 digit = val / divisor;
        if (digit)
            started = 1;
        score_text[pos] = (uint8)(started || pos == 5 ? digit + 48 : 32);
        val %= divisor;
        divisor /= 10;
    }
    menu_draw_large_text((sint16)(x_argument + 262), (sint16)(y_argument + 37), score_text);
}

static uint32 menu_measure_text(const char *text)
{
    uint32 width = 0, character;
    while ((character = (uint8)*text++) != 0u)
    {
        width += 8;
        if (character - 101 < 4)
            width += 8;
    }
    return ((sint16)width);
}

static void menu_draw_text(uint32 x, uint32 y, const char *text, uint32 r, uint32 g, uint32 b, uint32 flags)
{
    uint32 character, glyph, advance;
    while ((character = (uint8)*text++) != 0u)
    {
        glyph = 0xFFFF;
        advance = 8;
        if (character - 65 < 26)
            glyph = character - 52;
        switch (character)
        {
            case '.':
                glyph = 49;
                break;
            case ',':
                glyph = 50;
                break;
            case '!':
                glyph = 51;
                break;
            case '?':
                glyph = 53;
                break;
            case '-':
                glyph = 52;
                break;
        }
        if (character - 48 < 10)
            glyph = character - 9;
        if (character - 97 < 4)
            glyph = character - 43;
        if (character - 101 < 4)
        {
            glyph = character - 43;
            advance = 16;
        }
        if (glyph != 0xFFFF)
            display_draw_blended_spr((sint16)x, (sint16)y + (sint16)menu_state.vertical_offset, 16, glyph, (sint16)r, (sint16)g, (sint16)b, (uint16)flags);
        x += advance;
    }
}

static void menu_center_text(const char *text, uint32 y, uint32 r, uint32 g, uint32 b, uint32 flags)
{
    menu_draw_text(192 - (((sint16)menu_measure_text(text)) >> 1), (sint16)y, text, (uint16)r, (uint16)g, (uint16)b, (uint16)flags);
}

static void menu_draw_overlay_text(uint32 x, uint32 y, const uint8 *text, uint32 large)
{
    uint32 character, glyph;
    for (uint32 i = 0; i < 6 && (character = text[i]) != 0u; ++i)
    {
        glyph = 0xFFFF;
        if (character - 65 < 26)
            glyph = character + (large ? 75 : 6);
        if (!large && character - 97 < 26)
            glyph = character + 7;
        if (!large)
        {
            switch (character)
            {
                case '#':
                    glyph = 97;
                    break;
                case '.':
                    glyph = 98;
                    break;
                case ':':
                    glyph = 99;
                    break;
                case ',':
                    glyph = 100;
                    break;
                case '!':
                    glyph = 101;
                    break;
                case '?':
                    glyph = 102;
                    break;
                case '-':
                    glyph = 103;
                    break;
            }
            if (character - 48 < 10)
                glyph = character + 82;
        }
        else
        {
            switch (character)
            {
                case '#':
                    glyph = 166;
                    break;
                case '.':
                    glyph = 167;
                    break;
                case ':':
                    glyph = 168;
                    break;
                case ',':
                    glyph = 167;
                    break;
                case '!':
                    glyph = 183;
                    break;
                case '?':
                    glyph = 184;
                    break;
                case '-':
                    glyph = 182;
                    break;
            }
            if (character - 48 < 10)
                glyph = character + 122;
        }
        if (glyph != 0xFFFF)
        {
            display_draw_spr((sint16)x, (sint16)y, 1, glyph);
            display_draw_blended_spr((sint16)x + 2, (sint16)y + 2, 1, glyph, 32, 32, 32, 1);
        }
        x += large ? 16 : 8;
    }
}

static void menu_draw_small_text(uint32 x, uint32 y, const uint8 *text)
{
    menu_draw_overlay_text(x, y, text, 0);
}

static void menu_draw_large_text(uint32 x, uint32 y, const uint8 *text)
{
    menu_draw_overlay_text(x, y, text, 1);
}

#if USE_NET
static uint32 menu_online_pulse(void)
{
    uint32 phase = game_frame.number & 63;
    return 128 + 2 * (phase > 32 ? 64 - phase : phase);
}

static PSX_RECT menu_word_rect(const SPRITE_DEFINITION *word, uint16 width)
{
    return (PSX_RECT){(word->page & 15) * 64 + word->u / 2, (word->page & 16) * 16 + word->v, width / 2, 20};
}

static void menu_build_multiplayer(void)
{
    // bank 9 stores complete words in 8-bit colour, with 134 spare pixels after ONE PLAYER
    const SPRITE_DEFINITION *one = textures_get_spr_definition(2);
    const SPRITE_DEFINITION *options = textures_get_spr_definition(4);
    SPRITE_DEFINITION *multi = textures_get_spr_definition(SPR_MULTIPLAYER);
    PSX_RECT src = menu_word_rect(one, 122), opt = menu_word_rect(options, 80);
    uint32 player_data[122 * 20 / 4], option_data[80 * 20 / 4], output[134 * 20 / 4] = {0};
    StoreImage(&src, player_data);
    StoreImage(&opt, option_data);
    DrawSync(0);

    // the two missing letters use the same highlight, face and bevel indices
    static const char mu[][31] = {
        "WWrb brr   brr    rWWWr rWWWr",
        "###bb###r b###r   r~##b r~##b",
        "###b#Bo##b#Bo##b   r##b  r##b",
        "b###Bod###Bod##r   r##b  r##d",
        "b##B  b##B  b##r  r+#o   r##d",
        "d##o  d##o  r##b r+#b    r##o",
        "d##d  d##d  W##b r##r   W+##o",
        "d##d  d##d  b##b  b#~WWW~b##o",
        "d##o  d##o  ##b    b####bb##o",
        "dooo  dooo  bbb     oooo oooo",
    };
    static const uint8 palette[256] = {
        ['W'] = 92,
        ['r'] = 202,
        ['b'] = 200,
        ['#'] = 216,
        ['B'] = 203,
        ['o'] = 198,
        ['d'] = 199,
        ['~'] = 217,
        ['+'] = 219,
    };
    for (uint32 y = 0; y < 20; ++y)
    {
        uint8 *row = (uint8 *)output + y * 134;
        const uint8 *player = (const uint8 *)player_data + y * 122;
        const uint8 *settings = (const uint8 *)option_data + y * 80;
        if (y >= 5 && y < 15)
        {
            const char *line = mu[y - 5];
            for (uint32 x = 0; line[x]; ++x)
            {
                row[1 + x] = palette[(uint8)line[x]];
            }
        }
        // take L and PLAYER from ONE PLAYER and TI from OPTIONS
        if (y < 15)
        {
            uint32 left = y >= 9 && y <= 10 ? 8 : 9;
            memcpy(row + 31, player + 62, left);
            uint32 skip = y >= 8 ? 3 : 0;
            memcpy(row + 40 + skip, settings + 25 + skip, 20 - skip);
        }
        memcpy(row + 59, player + 47, 74);
    }
    *multi = *one;
    multi->u = 122;
    multi->width = 134;
    multi->origin_x = 66;
    PSX_RECT dst = menu_word_rect(multi, 134);
    LoadImagePSX(&dst, output);
    DrawSync(0);
}

static void menu_online_label(uint32 y, const char *text, ONLINE_STYLE style)
{
    if (style == ONLINE_HEADING)
    {
        static char previous[32];
        static uint64 entered;
        if (strcmp(previous, text))
        {
            snprintf(previous, sizeof(previous), "%s", text);
            entered = xport_frame();
        }
        uint64 elapsed = xport_frame() - entered;
        sint32 slide = elapsed < 8 ? (8 - (sint32)elapsed) * (8 - (sint32)elapsed) * 6 : 0;
        menu_draw_panel(-24 - slide, -24, 128);
        uint32 length = (uint32)strlen(text);
        if (length > 13)
        {
            menu_draw_text(208 - (sint32)menu_measure_text(text) / 2 - slide, y + 3, text, 160, 140, 112, 0);
            return;
        }
        sint32 x = 208 - 8 * (sint32)length - slide;
        for (uint32 i = 0; i < length; i += 6)
        {
            menu_draw_large_text(x + i * 16, y + menu_state.vertical_offset, (const uint8 *)text + i);
        }
        return;
    }
    if (style == ONLINE_SELECTED)
    {
        uint32 red = menu_online_pulse(), other = 128 - (red >> 2);
        menu_center_text(text, y, red, other, other, 0);
    }
    else if (style == ONLINE_LOCAL || style == ONLINE_PARTNER)
    {
        menu_draw_text(44, y, text, style == ONLINE_LOCAL ? 176 : 108, 144, style == ONLINE_LOCAL ? 94 : 178, 0);
    }
    else if (style == ONLINE_VALUE)
        menu_center_text(text, y, 176, 150, 100, 0);
    else
        menu_center_label(y, text, style == ONLINE_MESSAGE ? 184 : style == ONLINE_HINT ? 110 : 128);
}
#endif

static uint32 menu_draw_panel(uint32 x, uint32 y, uint32 shade)
{
    uint32 color = ((sint16)shade);
    display_draw_shaded_spr(((sint16)x), (sint16)y + (sint16)menu_state.vertical_offset, 126, 0, color, color, color);
    return display_draw_shaded_spr((sint16)x + 160, (sint16)y + (sint16)menu_state.vertical_offset + 33, 126, 1, color, color, color);
}

static void menu_draw_options_help(uint32 idx)
{
    static const char options_help[] = "SELECT OPTION - LEFT RIGHT CHANGE";
    static const char saves_help[] = "SELECT L1 SAVE - SELECT R1 LOAD";
    if ((game_frame.number & 63u) >= 9)
        menu_center_text(idx ? saves_help : options_help, 216, 128, 128, 128, 0);
}

static uint32 menu_cycle_option(uint16 *selection, uint32 count)
{
    uint32 result;
    sint32 val;
    if (pads[0].buttons & 0x8000)
    {
        menu_play_move_sound();
        menu_state.consumed = (uint16)(menu_state.consumed | 0x8000);
        val = (sint16)*selection;
        *selection = (uint16)(val ? val - 1 : (sint32)count - 1);
    }
    result = pads[0].buttons & 0x2000;
    if (result)
    {
        menu_play_move_sound();
        menu_state.consumed = (uint16)(menu_state.consumed | 0x2000);
        val = (sint16)*selection;
        result = val + 1;
        *selection = (uint16)(val < (sint32)(count & 65535) - 1 ? result : 0);
    }
    return result;
}

static uint32 menu_adjust_volume(uint32 *volume)
{
    uint32 changed = 0;
    if (!(game_frame.number & 1))
    {
        if (pads[0].buttons & 0x8000)
        {
            changed = 1;
            if (*volume)
                --*volume;
        }
        if (pads[0].buttons & 0x2000)
        {
            changed = 1;
            if ((sint32)*volume < 128)
                ++*volume;
        }
    }
    return changed ? audio_apply_volume() : 0;
}

void menu_draw_label(uint32 x, uint32 y, const char *text, uint32 shade)
{
    shade &= 65535;
    menu_draw_text(((sint16)x), ((sint16)y), text, shade, shade, shade, 0);
}

static uint32 menu_play_move_sound(void)
{
    return audio_queue_sound(1, 2, 0, 1024, 16000, 512);
}

static void menu_update_shake(void)
{
    sint32 vel = (sint16)game_frame.shake_speed;
    sint32 pos;
    if (!vel)
        return;
    pos = (sint16)(game_frame.shake_offset + vel);
    game_frame.shake_offset = (uint16)pos;
    if (vel > 0)
    {
        if (pos >= vel)
            game_frame.shake_speed = (uint16)(1 - vel);
    }
    else if (pos <= vel)
        game_frame.shake_speed = (uint16)~vel;
    if (!game_frame.shake_speed)
        game_frame.shake_offset = 0;
}

static uint32 menu_draw_character_label(uint32 idx, uint32 tex_offset)
{
    uint32 phase = game_frame.number & 63;
    uint32 shade = 64 + 2 * (phase < 32 ? phase : 64 - phase);
    return display_draw_shaded_spr(((sint16)(96 * (idx & 65535) + 96)), (sint16)menu_state.vertical_offset + 190, 2497, (tex_offset & 65535) + 204, shade, shade, shade);
}

static uint32 menu_link_overlay_bar(uint8 *packet, uint32 offset)
{
    uint32 *slot = game_frame.ordering_table + offset / 4;
    AddPrim(slot, packet);
    return *slot;
}

static uint32 menu_draw_slider(uint32 y, uint32 val)
{
    sint32 product = (sint16)(((sint16)val) * 126u);
    sint32 width = product / 128;
    for (uint32 i = 0; i < 2; ++i)
    {
        display_check_packet_space(game_frame.packet_cursor, 40);
        uint8 *packet = game_frame.packet_cursor;
        POLY_F4 *poly = (void *)packet;
        sint32 left = 127 + i, right = 257 - i;
        uint32 top = y + i, bottom = y + 10 - i;
        game_frame.packet_cursor += 40;
        setPolyF4(poly);
        setRGB0(poly, i ? 160 : 0, i ? 32 : 0, 0);
        setXY4(poly, left, top, right, top, left, bottom, right, bottom);
        menu_link_overlay_bar(packet, 480 - 4 * i);
    }
    if (!width)
        return (product < 0 ? product + 127 : product);
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    POLY_G4 *poly = (void *)packet;
    game_frame.packet_cursor += 40;
    setPolyG4(poly);
    for (uint32 i = 0; i < 4; ++i)
    {
        poly->p[i].rgbc.r = (i & 1) ? 255 : 0;
        poly->p[i].rgbc.g = 255;
        poly->p[i].rgbc.b = 0;
        poly->p[i].xy.x = (sint16)(129 + ((i & 1) ? width : 0));
        poly->p[i].xy.y = (sint16)(y + ((i & 2) ? 8 : 2));
    }
    return menu_link_overlay_bar(packet, 472);
}

static uint32 menu_play_confirm_sound(void)
{
    return audio_queue_sound(1, 3, 1, 1024, 16000, 512);
}

static uint32 menu_present(void)
{
    uint32 held, keys;
    hd_set_menu();
    menu_update_shake();
    menu_state.vertical_offset = game_frame.shake_offset;
    display_draw_scr_flash();
    display_draw_fade();
    DrawSync(0);
    PutDispEnv(game_frame.active_disp);
    PutDrawEnv(game_frame.active_draw);
    display_present_ordering_table(game_frame.ordering_table + 2499, DISPLAY_FIELD);
    ++game_frame.number;
    game_frame.buffer ^= 1;
    controls_poll_pads();
    held = menu_state.consumed;
    keys = pads[0].buttons;
    pads[0].buttons = (uint16)(keys & ~held);
    menu_state.consumed = (uint16)(keys & held);
    audio_advance_fade(0);
    return audio_flush_sound_queue(1);
}

static uint32 menu_run(void)
{
    uint32 choice, next;
    sint16 saved_height;
    scenery_fade_in_background(5);
    audio_reset_sample_loops(0, 80);
    audio_set_sample_loop(2, 0);
    audio_load_sound_bank(8, 0, 13);
    textures_reset_tex_counts();
    textures_load_spr_bank(9, 0, 1000);
    textures_load_spr_bank(10, 68, 1000);
    menu_load_axel_preview();
    menu_load_tara_preview();
    menu_load_karo_preview();
    textures_upload_tex_pages();
#if USE_NET
    menu_build_multiplayer();
#endif
    saved_height = game_frame.disp[0].screen.h;
    game_frame.disp[1].screen.h = 240;
    game_frame.disp[0].screen.h = 240;
    menu_state.consumed = 0;
    do
    {
        next = (uint16)(menu_choose_mode() + 1);
        if (next == 3)
        {
            while ((uint16)menu_run_options() == 7)
            {
                menu_run_save_load();
            }
            next = 0;
        }
        choice = next;
        if ((uint16)(next - 1) < 2)
        {
#if USE_NET
            if (online_playing())
            {
                online_game_select();
                if (online_game_loading())
                {
                    choice = 2;
                    continue;
                }
            }
#endif
            choice = (uint16)menu_select_characters(next);
        }
    } while (!choice);
    if (choice == 256)
        menu_show_scores();
    game_frame.disp[1].screen.h = saved_height;
    game_frame.disp[0].screen.h = saved_height;
    models_release_all();
    models_release_animations();
    audio_free_samples();
    return choice == 256 ? 0 : choice;
}
