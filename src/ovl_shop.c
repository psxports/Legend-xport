#include "ovl_shop.h"
#include "hd.h"
#include "audio.h"
#include "camera.h"
#include "campaign.h"
#include "controls.h"
#include "devices.h"
#include "display.h"
#include "effects.h"
#include "hud.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "player.h"
#include "scenery.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"

#include <string.h>

static void shop_update_camera(void);

typedef struct SHOP_ITEM
{
    uint32 kind, quantity, price;
    const char *name;
} SHOP_ITEM;

static const SHOP_ITEM catalog[] = {
    {18, 2, 1200, "MAGIC GAUNTLETx0"},
    {17, 2, 1100, "DOUBLE SWORDx0"  },
    {11, 2, 900,  "SWORDx0"         },
    {16, 2, 1300, "CANNONx0"        },
    {15, 2, 1250, "KNIVES STICKx0"  },
    {13, 2, 1000, "HEAVY AXEx0"     },
    {12, 2, 2000, "LONG SWORDx0"    },
    {14, 2, 1150, "CROSSBOWx0"      },
    {4,  2, 1200, "MEDECINEx0"      },
    {5,  5, 2000, "EXTRA LIFEx0"    },
    {0,  5, 300,  "MEATx0"          },
    {1,  2, 250,  "APPLEx0"         },
    {2,  9, 200,  "FRUITx0"         },
    {3,  9, 210,  "WATERx0"         },
    {19, 9, 800,  "MAGIC PHIALx0"   },
    {6,  2, 1000, "MAGIC SHIELDx0"  },
};

enum
{
    SHOP_COUNT = sizeof(catalog) / sizeof(catalog[0])
};

static struct
{
    SHOP_ITEM items[SHOP_COUNT];
    uint32 pending[2];
    SKELETON *merchant;
    MESH *table;
    ANIMATION_STATE playback;
    uint16 anim, gesture_frames;
    uint8 gesture, ready;
} shop;

static const char *const shop_messages[] = {"SORRY", "TOO EXPENSIVE", "SOLD OUT", "BUY ITEM?"};

static void shop_play_select_sound(void)
{
    audio_queue_sound(1, 0, 66, 1024, 16000, 512);
}

static void shop_play_confirm_sound(void)
{
    audio_queue_sound(1, 1, 67, 1024, 16000, 512);
}

static void shop_play_purchase_sound(void)
{
    audio_queue_sound(1, 2, 72, 2048, 20000, 512);
}

static void shop_play_voice(uint32 sound)
{
    audio_queue_sound(1, 3, (uint16)sound, 1024, 30000, 512);
}

static void shop_draw_price(uint32 x, uint32 y, uint32 amount)
{
    uint32 divisor = 100000, i, count = 0, started = 0, digit;
    char text[8];
    sint32 left;
    for (i = 0; i < 6; ++i)
    {
        digit = amount / divisor;
        if (digit)
            started = 1;
        if (started || i == 5)
            text[count++] = (char)(digit + 48);
        amount -= digit * divisor;
        divisor /= 10;
    }
    text[count] = 0;
    left = (sint16)(x - 16 - 4 * count);
    hud_draw_small_text(left, ((sint16)y), text);
    display_draw_spr((uint32)(left + 8 * (sint32)count), (sint16)y + 9, 7, 298);
}

static void shop_draw_wallet(PLAYER *actor, uint32 x)
{
    shop_draw_price(((sint16)(x + 56)), 56, game_progress.rewards[(uint8)actor->active - 1].gold);
}

static void shop_draw_hud(void)
{
    if (players[0].active)
    {
        hd_anchor(HD_LEFT);
        hud_draw_player(&players[0], 20);
        shop_draw_wallet(&players[0], 20);
        hd_anchor(HD_CENTER);
    }
    if (players[1].active)
    {
        hd_anchor(HD_PLAYER_RIGHT);
        hud_draw_player(&players[1], 228);
        shop_draw_wallet(&players[1], 228);
        hd_anchor(HD_CENTER);
    }
}

static void shop_draw_items(void)
{
    uint32 count = SHOP_COUNT, visible = (sint16)count < 9 ? count : 8;
    uint32 i, shade, offset = 0;
    sint32 base = (sint16)(184 - 20 * (visible - 1 & 7)), y = 120;
    for (i = 0; i < SHOP_COUNT; ++i)
    {
        shade = 64;
        if (players[0].active && players[0].pos.ux == i + 1)
            shade = 128;
        if (players[1].active && players[1].pos.ux == i + 1)
            shade = 128;
        if (!shop.items[i].quantity)
            display_draw_shaded_spr(base + (sint16)offset, ((sint16)y), 8, 297, shade, shade, shade);
        display_draw_shaded_spr(base + (sint16)offset, ((sint16)y), 8, (uint16)(i + 280), shade, shade, shade);
        offset += 40;
        if ((sint16)offset == 320)
        {
            offset = 0;
            y += 40;
        }
    }
    display_draw_spr(184, 40, 8, 296);
}

static void shop_init_camera(void)
{
    game_camera.pos.ux = -1000;
    game_camera.pos.uy = -1000;
    game_camera.rot[1] = (uint16)0;
    game_camera.rot[0] = (uint16)0;
    game_camera.rot[2] = (uint16)0;
    game_camera.pos.uz = -6000;
    camera_set_subject(&shop.merchant->root[2]);
}

static void shop_start_anim(uint32 anim)
{
    shop.anim = (uint16)anim;
    models_start_anim(&shop.playback, (uint16)anim);
}

static void shop_create_objects(void)
{
    shop.merchant = models_create_skeleton(3);
    MESH *root = shop.merchant->root;
    root[3].depth_bias = 32;
    root->rot.axis[1] = 2048;
    root->pos.ux = -768;
    shop.playback.bank = 3;
    shop.playback.trail = 0xFFFF;
    shop.playback.track = shop.merchant->track;
    shop_start_anim(0);
    shop.table = models_create_mesh();
    models_bind_mesh_model(130, shop.table);
}

static void shop_setup(void)
{
    objects_init();
    audio_reset_sound_queue();
    game_frame.number = 0;
    game_frame.buffer = 0;
    game_frame.flash[1] = 0;
    game_frame.flash[2] = 0;
    game_frame.flash[0] = 0;
    game_frame.flash_step = 8;
    startup_seek_random(0);
    lighting_reset_stage_tint();
    shop_create_objects();
    camera_reset();
    shop_init_camera();
    camera_set_motion(768, 5, 0);
    camera_set_focus_motion(768, 5, 0);
    game_frame.shake_offset = 0;
    game_frame.shake_speed = 0;
    stage_events.delay = 0;
}

static void shop_load_sound_bank(void)
{
    if ((sint16)stage_sound_bank != 6)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        audio_load_sound_bank(686, 66, 8);
        stage_sound_bank = 6;
    }
}

static void shop_set_gesture(uint32 gesture, uint32 duration)
{
    shop.gesture = (uint8)gesture;
    shop.gesture_frames = (uint16)duration;
}

static void shop_init(void)
{
    uint32 i;
    PLAYER *actor;
    textures_reset_tex_counts();
    shop_load_sound_bank();
    textures_load_spr_bank(687, 280, 1000);
    models_reset_bone_scales();
    models_load_skeletal(689, 690, 688, 119, 400, 400, 400, 3, 2);
    models_load(701, 130, 400, 400, 400, 1);
    textures_upload_tex_pages();
    shop_setup();
    stage_script_begin(24);
    shop.ready = 0;
    for (i = 0; i < 2; ++i)
    {
        actor = &players[i];
        actor->latch = 0;
        actor->buttons = 0;
        actor->pos.ux = 0;
        actor->state = 0;
        shop.pending[i] = 0;
        actor->weapon = 0;
    }
    shop_set_gesture(2, 60);
}

static void shop_cleanup(void)
{
    uint32 i;
    for (i = 119; i < 512; ++i)
    {
        models_release(i);
    }
    for (i = 3; i < 32; ++i)
    {
        models_release_anim_bank(i);
    }
    objects_release();
    models_release_mesh(shop.table);
    models_release_skeleton(shop.merchant);
}

static void shop_play_random_anim(void)
{
    static const uint8 gestures[] = {2, 5, 7, 5};
    shop_start_anim(gestures[startup_next_random() & 3]);
}

static void shop_set_lighting(uint32 mode)
{
    uint32 color, x, yz, g, b;
    mode = (uint16)mode;
    if (mode > 1)
        return;
    color = mode ? 100 : 200;
    x = mode ? 80 : 160;
    yz = mode ? 66 : 132;
    g = mode ? 16 : 32;
    b = mode ? 32 : 64;
    lighting.target[0].color[0] = (uint16)color;
    lighting.target[0].color[1] = (uint16)color;
    lighting.target[0].color[2] = (uint16)color;
    lighting.target[1].color[0] = (uint16)x;
    lighting.target[1].color[1] = (uint16)yz;
    lighting.target[1].color[2] = (uint16)yz;
    lighting.target[2].color[1] = (uint16)g;
    lighting.target[2].color[0] = 0;
    lighting.target[2].color[2] = (uint16)b;
}

static void shop_advance_gesture(void)
{
    uint32 gesture = shop.gesture;
    if (gesture == 2)
    {
        shop_set_lighting(1);
        shop_play_random_anim();
    }
    else if (gesture == 4 || gesture == 6 || gesture == 8)
    {
        shop_set_lighting(0);
        shop_start_anim(gesture);
        shop_play_voice(gesture == 4 ? 69 : gesture == 6 ? 70 : 73);
    }
    shop_set_gesture(2, 60);
}

static void shop_update_merchant(void)
{
    if (shop.gesture_frames)
        shop.gesture_frames = (uint16)(shop.gesture_frames - 1);
    if (!shop.gesture_frames)
        shop_set_gesture(2, 60);
    if (!shop.anim)
    {
        if (shop.playback.frame == 30)
            shop_play_voice(68);
        if (shop.playback.finished)
        {
            shop_advance_gesture();
            shop.ready = 1;
            shop_set_lighting(1);
        }
    }
    else if ((uint32)shop.anim == 1)
    {
        if (shop.playback.frame == 10)
            shop_play_voice(71);
        if (shop.playback.finished && !game_frame.fade_step)
            game_frame.fade_step = 8;
    }
    else if ((uint32)shop.anim == 2 || (uint32)shop.anim >= 4 && (uint32)shop.anim <= 8)
    {
        if (shop.playback.finished)
            shop_advance_gesture();
    }
    models_pose_skeleton(&shop.playback, shop.merchant);
    models_advance_anim(&shop.playback);
    lighting_set_ground_light(0xFFFF);
    mesh_render_draw_vertex_lit(shop.merchant->root);
}

static void shop_draw_table(void)
{
    lighting_set_ground_light(0xFFFF);
    mesh_render_draw_lit(shop.table);
}

static void shop_draw_cursor(PLAYER *actor, uint32 player)
{
    uint32 selection = actor->pos.ux, count, pulse;
    uint32 x;
    uint32 y;
    if (!selection)
    {
        x = 184;
        y = 40;
    }
    else
    {
        count = SHOP_COUNT;
        if ((sint16)count >= 9)
            count = 8;
        x = (sint16)(184 - 20 * (count - 1 & 7) + 40 * (selection - 1 & 7));
        y = (sint32)selection < 9 ? 120 : 160;
    }
    pulse = game_frame.number & 31;
    if (pulse >= 16)
        pulse = 31 - pulse;
    pulse = (pulse + 16) * 4;
    display_draw_shaded_spr(x, y, 7, 2 * (uint16)player + 299, pulse, pulse, pulse);
}

static void shop_draw_description(PLAYER *actor, uint32 player)
{
    uint32 selection = actor->pos.ux;
    sint32 x = (uint16)player ? 280 : 88;
    char text[18];
    if (!selection)
        return;
    const SHOP_ITEM *entry = &shop.items[selection - 1];
    if (!entry->quantity)
        return;
    display_draw_spr(x, 198, 10, 2 * (uint16)player + 300);
    uint32 count = hud_get_small_text_len(entry->name);
    memcpy(text, entry->name, count + 1);
    text[count - 1] = (char)('0' + entry->quantity);
    hud_draw_small_text(x - 4 * (sint16)count, 203, text);
    shop_draw_price(x, 184, entry->price);
}

static void shop_draw_message(uint32 player, uint32 first, uint32 second)
{
    const char *text;
    sint32 x = (uint16)player ? 280 : 88;
    display_draw_spr(x, 198, 10, 2 * (uint16)player + 300);
    text = shop_messages[first];
    hud_draw_small_text(x - 4 * (sint16)hud_get_small_text_len(text), 184, text);
    text = shop_messages[second];
    hud_draw_small_text(x - 4 * (sint16)hud_get_small_text_len(text), 203, text);
}

static void shop_draw_confirmation(PLAYER *actor, uint32 player)
{
    uint32 count, yes_shade = actor->combo ? 64 : 128;
    sint32 x = (uint16)player ? 280 : 88;
    display_draw_spr(x, 198, 10, 2 * (uint16)player + 300);
    count = hud_get_small_text_len(shop_messages[3]);
    hud_draw_small_text(x - 4 * (sint16)count, 184, shop_messages[3]);
    hud_draw_text(x - 48, 200, "YES", 0, yes_shade, 0, 0);
    hud_draw_text(x + 8, 200, "NO", 0, actor->combo ? 128 : 64, 0, 0);
}

static void shop_grant(PLAYER *actor, uint32 player, uint32 item)
{
    uint32 full = 0;
    item = (uint16)item;
    player = (uint16)player;
    if (item <= 4)
    {
        full = actor->health == 72;
        player_heal(player, item == 0 ? 8 : item == 4 ? 1000 : 4);
    }
    else if (item == 5)
    {
        if (actor->lives >= 9)
            full = 1;
        else
            actor->lives += 1;
    }
    else if (item == 6)
    {
        uint16 *shield = &game_progress.rewards[player].shield_frames;
        *shield = (uint16)(*shield + 900);
        if (*shield >= 3601)
        {
            *shield = 3600;
            full = 1;
        }
    }
    else if (item >= 11 && item <= 18)
    {
        full = actor->weapon != 0;
        actor->weapon = (item == 11 ? 2 : item == 12 ? 1 : item - 10);
        actor->uses = 24;
    }
    else if (item == 19)
    {
        actor->charges += 1;
        if (actor->charges >= 10)
        {
            actor->charges = 9;
            full = 1;
        }
    }
    shop_set_gesture(full ? 8 : 6, 150);
}

static void shop_update_player(uint32 player)
{
    PLAYER *actor, *other;
    uint32 step, buttons, state, selection;
    SHOP_ITEM *entry;
    player = (uint16)player;
    actor = &players[player];
    if (!actor->active)
        return;
    uint32 *wallet = &game_progress.rewards[player].gold;
    step = (sint32)shop.pending[player] / 4;
    if (!step && shop.pending[player])
        step = 1;
    *wallet -= step;
    shop.pending[player] -= step;
    buttons = pads[player].buttons;
    actor->buttons = buttons;
    actor->buttons = buttons & ~actor->latch;
    actor->latch &= buttons;
    state = actor->state;
    switch (state)
    {
        case 0:
            if (actor->buttons & 0x8000)
            {
                shop_play_select_sound();
                actor->pos.ux = actor->pos.ux ? actor->pos.ux - 1 : SHOP_COUNT;
                actor->buttons = 0;
                actor->latch |= 0x8000;
            }
            if (actor->buttons & 0x2000)
            {
                shop_play_select_sound();
                actor->pos.ux = actor->pos.ux == SHOP_COUNT ? 0 : actor->pos.ux + 1;
                actor->buttons = 0;
                actor->latch |= 0x2000;
            }
            if (actor->buttons & 0x1000)
            {
                shop_play_select_sound();
                actor->pos.ux = (sint32)actor->pos.ux < 8 ? 0 : actor->pos.ux - 8;
                actor->buttons = 0;
                actor->latch |= 0x1000;
            }
            if (actor->buttons & 0x4000)
            {
                shop_play_select_sound();
                selection = actor->pos.ux;
                if (!selection)
                    actor->pos.ux = 1;
                else if (SHOP_COUNT >= (sint32)(selection + 8))
                    actor->pos.ux = selection + 8;
                actor->buttons = 0;
                actor->latch |= 0x4000;
            }
            shop_draw_cursor(actor, player);
            shop_draw_description(actor, player);
            if (actor->buttons & 240)
            {
                shop_play_confirm_sound();
                selection = actor->pos.ux;
                actor->latch = 240;
                if (!selection)
                {
                    actor->state = 4;
                    *wallet -= shop.pending[player];
                    shop.pending[player] = 0;
                }
                else
                {
                    entry = &shop.items[selection - 1];
                    state = 1;
                    if (*wallet - shop.pending[player] < entry->price)
                    {
                        shop_set_gesture(4, 90);
                        state = 2;
                    }
                    else if (!entry->quantity)
                    {
                        shop_set_gesture(4, 90);
                        state = 3;
                    }
                    actor->state = state;
                    actor->combo = 0;
                }
            }
            break;
        case 1:
            shop_draw_cursor(actor, player);
            entry = &shop.items[actor->pos.ux - 1];
            if (!entry->quantity)
            {
                shop_set_gesture(8, 90);
                actor->state = 3;
                actor->combo = 0;
                break;
            }
            shop_draw_confirmation(actor, player);
            if (actor->buttons & 0x8000)
            {
                shop_play_select_sound();
                actor->latch = 0x8000;
                actor->combo = 0;
            }
            if (actor->buttons & 0x2000)
            {
                shop_play_select_sound();
                actor->latch = 0x2000;
                actor->combo = 1;
            }
            if (actor->buttons & 240)
            {
                actor->latch = 240;
                if (actor->combo)
                    shop_play_confirm_sound();
                else
                {
                    entry = &shop.items[actor->pos.ux - 1];
                    --entry->quantity;
                    shop.pending[player] += entry->price;
                    shop_grant(actor, player, entry->kind);
                    shop_play_purchase_sound();
                }
                actor->state = 0;
            }
            break;
        case 2:
        case 3:
            shop_draw_message(player, 0, state == 2 ? 1 : 2);
            actor->combo += 1;
            if (actor->combo >= 61)
                actor->state = 0;
            break;
        case 4:
            other = &players[(player ^ 1)];
            if (shop.ready && (!other->active || other->state == 4))
            {
                shop.ready = 0;
                shop_set_lighting(0);
                shop_start_anim(1);
            }
            break;
    }
}

static uint32 shop_run(void)
{
    shop_init();
    display_reset_clock();
    game_frame.fade_level = 254;
    game_frame.fade_step = -16;
    game_frame.fade_blend = 2;
    display_present(2 * DISPLAY_FIELD);
    display_set_frame_clear_color(1, 0, 0, 0);
    audio_set_fade(0, 1, 0, 2);
    while ((sint16)game_frame.fade_level != 255 || game_frame.fade_step)
    {
        controls_poll_pads();
        stage_script_run();
        lighting_update_scene_lights();
        lighting_update_fog_and_tint();
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        lighting_clear_point_lights();
        objects_update();
        shop_update_merchant();
        if (shop.ready)
        {
            shop_draw_items();
            shop_update_player(0);
            shop_update_player(1);
        }
        effects_update_stage_shake();
        shop_draw_table();
        shop_update_camera();
        camera_build_view_matrix();
        shop_draw_hud();
        display_draw_scr_flash();
        display_draw_fade();
        audio_update_music();
        audio_advance_fade(0);
        audio_flush_sound_queue(1);
        DrawSync(0);
        if (stage_events.pal_pending)
        {
            textures_upload_tinted_pals(((sint16)lighting.tint[6]), ((sint16)lighting.tint[3]), ((sint16)lighting.tint[4]), ((sint16)lighting.tint[5]));
            stage_events.pal_pending = 0;
        }
        game_frame.pending_disp = game_frame.active_disp;
        PutDispEnv(game_frame.pending_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, DISPLAY_ACTION_STEP);
        game_frame.buffer ^= 1;
        ++game_frame.number;
    }
    display_set_frame_clear_color(0, 0, 0, 0);
    shop_cleanup();
    display_clear_framebuffers();
    audio_set_fade(0x8000, (uint32)-8, 0x8000, (uint32)-4);
    audio_advance_fade(2);
    audio_pause_music();
    return audio_stop_all_voices();
}

uint32 shop_visit(void)
{
    FUNCTION_MARKER(0x80014AE0, "SLES_007.30");
    scenery_fade_in_background(684);
    campaign_select_overlay(685);
    memcpy(shop.items, catalog, sizeof(catalog));
    return shop_run();
}

static void shop_update_camera(void)
{
    FUNCTION_MARKER(0x800227FC, "SLES_007.30");
    camera_update_subject_focus();
    camera_move_focus();
    game_camera.roll = (uint16)0;
    camera_aim();
    camera_run_script();
}
