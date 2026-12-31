#include "ovl_gallery.h"
#include "online_game.h"
#include "hd.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "controls.h"
#include "devices.h"
#include "display.h"
#include "effects.h"
#include "enemy.h"
#include "geometry.h"
#include "ground.h"
#include "hud.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "ovl_forest.h"
#include "player.h"
#include "projectiles.h"
#include "props.h"
#include "scenery.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"
#include "weather.h"

#include <string.h>

static uint32 gallery_spawn_shot(const uint32 *pos, const uint32 *target, uint32 player);
static uint32 gallery_pick_targets(void);
static uint32 gallery_draw_overlay(void);
static uint32 gallery_spawn_falling_target(uint32 region, uint32 offset, uint32 kind, uint32 reward);
static uint32 gallery_spawn_bouncing_target(uint32 first, uint32 first_offset, uint32 last, uint32 last_offset, uint32 reward);
static uint32 gallery_spawn_running_target(uint32 first, uint32 first_offset, uint32 last, uint32 last_offset, uint32 reward);

GALLERY gallery;

static uint32 gallery_load_extra_res(void)
{
    return models_load_skeletal(729, 730, 728, 451, 400, 400, 400, 26, 2);
}

static void gallery_init_camera(uint32 region, uint32 height, uint32 offset)
{
    uint32 angle = ground_place_on((uint16)region, 64, game_camera.pos.axis), y = game_camera.pos.uy;
    game_camera.rot[1] = (uint16)(5119 - angle & 4095);
    game_camera.rot[0] = (uint16)0;
    game_camera.rot[2] = (uint16)0;
    ground_place_on((uint16)region, offset, game_camera.pos.axis);
    game_camera.pos.uy = y + height;
    memcpy(game_camera.focus_offset, game_camera.rot, sizeof(game_camera.rot));
}

static uint32 gallery_init_player(uint32 region, uint32 player, uint32 lateral, uint32 height, uint32 offset)
{
    uint32 idx = (uint16)player, y;
    GALLERY_GUN *rec = &gallery.guns[idx];
    MESH *mesh, *weapon, *muzzle;
    rec->weapon = 0;
    rec->root = 0;
    if (!players[idx].active)
        return 0;
    rec->slot = player;
    mesh = models_create_mesh();
    rec->root = mesh;
    weapon = models_create_mesh();
    models_bind_mesh_model(488, weapon);
    rec->weapon = weapon;
    models_attach_mesh(mesh, weapon, 0, 0, 0);
    muzzle = models_create_mesh();
    models_bind_mesh_model(489, muzzle);
    rec->muzzle = muzzle;
    models_attach_mesh(weapon, muzzle, 0, (uint16)-170, 300);
    rec->region = region;
    ground_place_on(((sint16)region), 64, mesh->pos.axis);
    y = mesh->pos.uy;
    rec->heading = ground_get_region_heading(((sint16)region));
    rec->tile = 0xFFFF;
    ground_get_height(mesh->pos.ux, mesh->pos.uz, &rec->tile);
    ground_place_on(((sint16)region), offset, mesh->pos.axis);
    mesh->pos.uy = y;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)(rec->heading - 1024 & 4095);
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)lateral;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    mesh->pos.ux += geometry_workspace.vector.axis[0];
    mesh->pos.uz += geometry_workspace.vector.axis[2];
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[1] = rec->heading - 1024 & 4095;
    mesh->rot.axis[1] = 0;
    rec->rot.packed[1] = mesh->rot.packed[1];
    rec->rot.packed[0] = mesh->rot.packed[0];
    rec->floor = mesh->pos.uy;
    mesh->pos.uy += height;
    rec->x = 64 * idx + 160;
    rec->speed = 0;
    rec->y = 120;
    rec->latch = 0;
    rec->buttons = 0;
    rec->firing = 0;
    rec->cooldown = 0;
    return 120;
}

static uint32 gallery_setup(uint32 region, uint32 offset)
{
    stage_events.impact_delay = 0;
    uint32 i, first, last, result;
    display_initialize_trails();
    objects_init();
    audio_reset_sound_queue();
    game_frame.number = 0;
    game_frame.buffer = 0;
    game_frame.flash[0] = game_frame.flash[1] = game_frame.flash[2] = 0;
    game_frame.flash_step = 8;
    startup_seek_random(0);
    game_progress.timer_ticks = 0;
    stage_events.timer_running = 0;
    lighting_reset_stage_tint();
    if (players[0].active && players[1].active)
    {
        gallery_init_player(region, 0, (uint32)-500, (uint32)-1500, offset);
        gallery_init_player(region, 1, 500, (uint32)-1500, offset);
    }
    else
    {
        gallery_init_player(region, 0, 0, (uint32)-1500, offset);
        gallery_init_player(region, 1, 0, (uint32)-1500, offset);
    }
    camera_reset();
    gallery_init_camera((uint16)region, (uint32)-2000, offset + 15);
    camera_set_motion(768, 5, 0);
    camera_set_focus_motion(768, 5, 0);
    stage_events.controls_enabled = 1;
    stage_events.brightness = stage_events.game_over_tick = 0;
    stage_events.wind_speed = stage_events.wind_step = 0;
    game_frame.shake_offset = game_frame.shake_speed = game_frame.splashes = 0;
    hud_reset_pickup_messages();
    stage_events.delay = 0;
    stage_events.active_targets = 0;
    stage_events.particle_frame = 0;
    stage_events.brightness_step = 0;
    stage_events.show_results = 0;
    game_progress.final_blow_player = 0xFFFF;
    stage_events.gallery_frames = 0;
    for (i = 0; i < 16; ++i)
    {
        enemy_queue.occupied[i] = 0;
        enemy_queue.pending[i].slot = 0xFFFF;
    }
    ReadGeomOffset(&gallery.center_x, &gallery.center_y);
    result = ReadGeomScreen();
    first = ground.left[(uint16)region - 3].z;
    last = ground.left[(uint16)region + 3].z;
    gallery.proj = result;
    stage_events.exiting = 0;
    gallery.first_z = first;
    gallery.last_z = last;
    return result;
}

static uint32 gallery_cleanup_player(void)
{
    GALLERY_GUN *rec;
    uint32 i;
    for (i = 0; i < 2; ++i)
    {
        rec = &gallery.guns[i];
        if (rec->weapon)
        {
            models_release_mesh(rec->root);
            models_release_mesh(rec->weapon);
            models_release_mesh(rec->muzzle);
            rec->root = rec->weapon = rec->muzzle = NULL;
        }
    }
    return 2;
}

static uint32 gallery_unproject(uint32 x, uint32 y, uint32 z, uint32 *output)
{
    uint32 depth = z - game_camera.pos.uz, i;
    sint32 denominator = gallery.proj;
    sint32 product_x;
    sint32 product_y;
    uint32 proj_x;
    if (!depth)
        depth = 1;
    product_x = (x - gallery.center_x) * depth;
    if (!denominator || denominator == -1 && product_x == -2147483647 - 1)
        return devices_trap_division("overlay162 CA554 DIV BREAK");
    proj_x = product_x / denominator;
    product_y = (y - gallery.center_y) * depth;
    if (!denominator || denominator == -1 && product_y == -2147483647 - 1)
        return devices_trap_division("overlay162 CA554 DIV BREAK");
    geometry_workspace.vector.axis[2] = depth;
    geometry_workspace.vector.axis[0] = proj_x;
    geometry_workspace.vector.axis[1] = product_y / denominator;
    geometry_rotate_long_vector(&game_camera.inverse, geometry_workspace.vector.axis, output);
    for (i = 0; i < 3; ++i)
    {
        output[i] += game_camera.pos.axis[i];
    }
    return output[2];
}

static void gallery_update_player(uint32 player)
{
    static const uint32 directions[] = {0x8000, 0x2000, 0x1000, 0x4000};
    uint32 idx = (uint16)player, i, step, pulse;
    GALLERY_GUN *rec = &gallery.guns[idx];
    MESH *mesh, *weapon;
    uint16 *coord;
    sint32 delta;
    if (!players[idx].active)
        return;
    mesh = rec->root;
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    mesh = rec->root;
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    rec->buttons = pads[idx].buttons;
    if (!stage_events.controls_enabled)
        rec->buttons = 0;
    rec->buttons &= ~rec->latch;
    rec->latch &= pads[idx].buttons;
    weapon = rec->weapon;
    if (weapon->offset.axis[2])
        weapon->offset.axis[2] += 32;
    if (!rec->firing && rec->buttons & 0x80)
    {
        rec->firing = 1;
        weapon = rec->weapon;
        rec->latch |= 0x80;
        weapon->offset.axis[2] = (uint16)-256;
        projectiles_play_launch();
        rec->muzzle->flags = 0;
        gallery_spawn_shot(rec->muzzle->pos.axis, rec->target.axis, idx);
    }
    else if ((uint32)rec->firing == 1 && !(sint16)rec->weapon->offset.axis[2])
    {
        rec->firing = 0;
        rec->muzzle->flags = 1;
    }
    if (!(rec->buttons & 0xF000))
        rec->speed = 0;
    for (i = 0; i < 4; ++i)
    {
        if (!(rec->buttons & directions[i]))
            continue;
        step = rec->speed + 2;
        coord = i < 2 ? &rec->x : &rec->y;
        rec->speed = step;
        *coord = *coord + ((i & 1) ? step : 0 - step);
    }
    if ((sint16)rec->speed >= 8)
        rec->speed = 7;
    if ((sint16)rec->x < 10)
        rec->x = 10;
    if ((sint16)rec->x >= 361)
        rec->x = 360;
    if ((sint16)rec->y < 0)
        rec->y = 0;
    if ((sint16)rec->y >= 241)
        rec->y = 240;
    pulse = game_frame.number & 31;
    if (pulse >= 16)
        pulse = 31 - pulse;
    pulse = 4 * (pulse + 16);
#if USE_NET
    uint32 local = online_game_slot();
    if (local >= 2 || local == idx || !players[local].active)
#endif
        display_draw_shaded_spr(((sint16)rec->x), ((sint16)rec->y), 160, idx + 280, pulse, pulse, pulse);
    mesh = rec->root;
    mesh->rot.packed[1] = rec->rot.packed[1];
    mesh->rot.packed[0] = rec->rot.packed[0];
    delta = rec->x - 192;
    mesh = rec->root;
    mesh->rot.axis[1] = mesh->rot.axis[1] + delta + ((sint16)delta >> 1);
    delta = rec->y - 120;
    mesh = rec->root;
    mesh->rot.axis[0] = mesh->rot.axis[0] - delta - ((sint16)delta >> 2);
    lighting_set_ground_light(rec->tile);
    mesh_render_draw_vertex_lit(rec->root);
}

static uint32 gallery_init_sound(void)
{
    if ((sint16)stage_sound_bank != 5)
    {
        audio_free_stage_samples();
        audio_reset_sample_loops(66, 80);
        stage_events.rain_sample = 66;
        stage_events.region_samples[1] = 67;
        stage_events.ambient_samples[2] = 68;
        audio_set_sample_loop(66, 0);
        audio_set_sample_loop(stage_events.ambient_samples[2], 0);
        audio_load_sound_bank(163, 66, 3);
        stage_sound_bank = 5;
    }
    return 5;
}

static uint32 gallery_begin_stage(uint32 stage)
{
    uint32 i, map = stage == 7 ? 742 : stage == 22 ? 744 : 746;
    gte_write_h(256);
    textures_reset_tex_counts();
    gallery_init_sound();
    for (i = 0; i < 4; ++i)
    {
        models_build_col_spheres(i + 31, 200, 200, 200);
    }
    models_build_col_spheres(38, 150, 150, 150);
    textures_load_spr_bank(725, 280, 1000);
    models_load(726, 488, 400, 400, 400, 2);
    models_load(727, 489, 400, 400, 400, 2);
    models_build_col_spheres(489, 100, 100, 100);
    if (stage != 7)
        gallery_load_extra_res();
    scenery_register_texs(map);
    textures_upload_tex_pages();
    scenery_load(map);
    ground_load(map + 1, 0, 0);
    gallery_setup(20, stage == 7 ? 160 : 140);
    weather_initialize_rain();
    stage_events.first_region = 0;
    object_targets.count = 0;
    stage_script_begin(stage == 7 ? 7 : stage == 22 ? 22 : 23);
    stage_events.last_region = (uint16)(ground.region_count - 1);
    forest_set_sky_height(0, 255, 128);
    game_progress.time_left = 35;
    if (stage == 23)
    {
        audio_spawn_ambient_sound(0, 72, stage_events.ambient_samples[2], 800, 15000);
        return audio_spawn_region_sound(0, 72, stage_events.region_samples[1], 800, 26000, 160);
    }
    return 35;
}

static uint32 gallery_cleanup(void)
{
    uint32 i;
    gte_write_h(400);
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
    display_release_trails();
    gallery_cleanup_player();
    weather_release();
    return campaign_build_common_col_spheres();
}

uint32 gallery_run(void)
{
    uint32 stage = game_progress.stage;
    if (stage == 7 || stage == 22 || stage == 23)
        gallery_begin_stage(stage);
    display_reset_clock();
    game_frame.fade_level = 254;
    game_frame.fade_step = -8;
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
        collision_reset_bodies();
        collision_reset_colliders();
        lighting_clear_point_lights();
        objects_update();
        camera_build_inverse_view();
        gallery_pick_targets();
        gallery_update_player(0);
        gallery_update_player(1);
        game_camera.gallery_tile = gallery.guns[0].tile;
        collision_separate_bodies();
        collision_resolve_hits();
        display_draw_trails();
        effects_update_stage_shake();
        scenery_draw();
        camera_update_gallery_aim();
        camera_build_view_matrix();
        gallery_draw_overlay();
#if USE_NET
        online_game_hud();
#endif
        display_draw_scr_flash();
        display_draw_fade();
        weather_draw_rain();
        weather_draw_snow();
        weather_draw_sky_bands(game_frame.ordering_table + 2499);
        campaign_update_stage_exit();
        audio_update_music();
        audio_advance_fade(0);
        audio_flush_sound_queue(1);
        DrawSync(0);
        if (stage_events.pal_pending)
        {
            textures_upload_tinted_pals(((sint16)lighting.tint[6]), ((sint16)lighting.tint[3]), ((sint16)lighting.tint[4]), ((sint16)lighting.tint[5]));
            stage_events.pal_pending = 0;
        }
        uint32 delay = stage_events.impact_delay;
        game_frame.pending_disp = game_frame.active_disp;
        if (delay)
            stage_events.impact_delay -= 1;
        PutDispEnv(game_frame.pending_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, delay ? 4 * DISPLAY_FIELD : DISPLAY_ACTION_STEP);
        ++game_frame.number;
        game_frame.buffer ^= 1;
        hud_check_high_scores();
        if (!stage_events.exiting)
        {
            if (players[0].active && (pads[0].buttons & 0x800 || !pads[0].type))
                hud_run_pause_menu(0);
            if (players[1].active && (pads[1].buttons & 0x800 || !pads[1].type))
                hud_run_pause_menu(1);
        }
    }
    display_set_frame_clear_color(0, 0, 0, 0);
    gallery_cleanup();
    display_clear_framebuffers();
    audio_set_fade(0x8000, (uint32)-8, 0x8000, (uint32)-4);
    audio_advance_fade(2);
    audio_pause_music();
    return audio_stop_all_voices();
}

static uint32 gallery_spawn_shot(const uint32 *pos, const uint32 *target, uint32 player)
{
    FUNCTION_MARKER(0x800293B0, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    COLLIDER *col;
    uint32 a, b, c, d;
    if (!node)
        return 37;
    node->kind = 37;
    mesh = models_create_mesh();
    models_bind_mesh_model(489, mesh);
    mesh->rot_order = 1;
    b = pos[1];
    c = pos[2];
    d = pos[3];
    mesh->pos.ux = pos[0];
    mesh->pos.uy = b;
    mesh->pos.uz = c;
    mesh->pos.pad = d;
    node->gallery.mesh = mesh;
    col = collision_create_collider();
    node->gallery.col = col;
    collision_add_col_mesh(col, mesh, 1);
    col->attacker = player;
    col->hits_players = 0;
    node->gallery.region = 0xFFFF;
    node->gallery.floor = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->gallery.region);
    a = target[0];
    b = target[1];
    c = target[2];
    d = target[3];
    node->gallery.target.ux = a;
    node->gallery.target.uy = b;
    node->gallery.target.uz = c;
    node->gallery.target.pad = d;
    node->gallery.arrived = 0;
    return a;
}

static uint32 gallery_is_in_bounds(uint32 x, uint32 y, uint32 depth, const uint32 *pos, uint32 radius)
{
    FUNCTION_MARKER(0x80047CAC, "SLES_007.30");
    uint32 i, half, xy;
    if ((sint32)depth < (sint32)pos[2])
        return 0;
    for (i = 0; i < 3; ++i)
    {
        geometry_workspace.vector.axis[i] = pos[i] - game_camera.pos.axis[i];
    }
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
    }
    half = (0 - radius) & 0xFFFF;
    xport_gte_write_data(0, half | half << 16);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    xy = xport_gte_read_data(14);
    if ((sint32)x < (sint16)xy || (sint32)y < (sint16)(xy >> 16))
        return 0;
    half = radius & 0xFFFF;
    xport_gte_write_data(0, half | half << 16);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    xy = xport_gte_read_data(14);
    return (sint16)xy >= (sint32)x && (sint16)(xy >> 16) >= (sint32)y;
}

static uint32 gallery_pick_mesh(GALLERY_GUN *rec, COLLIDER *col)
{
    uint32 result, i, j, count, radius;
    result = (uint16)gallery_is_in_bounds(((sint16)rec->x), ((sint16)rec->y), rec->target.uz, col->center.axis, col->radius);
    if (!result)
        return result;
    result = col->count;
    if ((sint32)result <= 0)
        return result;
    i = 0;
    do
    {
        MESH *mesh = col->parts[i];
        MODEL_RESOURCE *model = mesh->model;
        count = model->center_count;
        radius = ((sint16)model->col_radius);
        for (j = 0; j < count; ++j)
        {
            const uint32 *box = mesh->centers[j];
            if ((uint16)gallery_is_in_bounds(((sint16)rec->x), ((sint16)rec->y), rec->target.uz, box, radius))
                gallery_unproject(((sint16)rec->x), ((sint16)rec->y), box[2], rec->target.axis);
        }
        i = (uint16)(i + 1);
    } while ((sint32)i < (sint32)col->count);
    return i;
}

static uint32 gallery_pick_targets(void)
{
    GALLERY_GUN *rec;
    uint32 player, first, i;
#if USE_NET
    uint32 local = online_game_slot();
    GAME_CAMERA saved;
    if (local < 2)
        saved = game_camera;
#endif
    for (player = 0; player < 2; ++player)
    {
        if (!players[player].active)
            continue;
#if USE_NET
        // both peers unproject each shot through the shooter's own view
        if (local < 2)
        {
            camera_set_gallery_aim(player);
            camera_build_view_matrix();
            camera_build_inverse_view();
        }
#endif
        first = gallery.first_z;
        rec = &gallery.guns[player];
        gallery_unproject(((sint16)rec->x), ((sint16)rec->y), ((sint32)(10000 * (gallery.last_z - first) * ((sint16)rec->x))) / 384 / 10000 + first, rec->target.axis);
        for (i = 0; i < defense_count; ++i)
        {
            COLLIDER *col = defenses[i];
            if (!col->radius)
                collision_update_col_bounds(col);
            gallery_pick_mesh(rec, col);
        }
    }
#if USE_NET
    if (local < 2)
    {
        game_camera = saved;
        camera_build_view_matrix();
    }
#endif
    return 0;
}

static uint32 gallery_draw_hud(PLAYER *actor, uint32 x)
{
    FUNCTION_MARKER(0x8004F690, "SLES_007.30");
    uint32 i, digit, started = 0;
    sint32 left = (sint16)x;
    display_draw_spr(left + 30, 192, 1, 56);
    display_draw_spr(left + 38, 192, 1, actor->lives + 59);
    for (i = 0; i < 6; ++i)
    {
        digit = (uint16)(actor->score[i] + 11);
        if (digit >= 60)
            started = 1;
        if (started || i == 5)
            display_draw_spr(left + 62 + 8 * (sint32)i, 192, 1, digit);
    }
    hud_draw_small_text(left, 224, character_names[actor->character]);
    display_draw_spr(left + 12, 224, 1, 4 * actor->character + actor->portrait + 115);
    hud_draw_horizontal_gauge((sint16)(x + 30), 208, actor->health, 72, 128);
    display_draw_spr(left + 39, 235, 1, 199);
    display_draw_spr(left + 45, 222, 1, 28);
    return display_draw_spr(left + 53, 224, 1, actor->charges + 59);
}

static uint32 gallery_update_countdown(void)
{
    FUNCTION_MARKER(0x8004F9F0, "SLES_007.30");
    uint32 first, second;
    if (stage_events.timer_running)
    {
        game_progress.timer_ticks += 1;
        if (game_progress.timer_ticks == 30)
        {
            if (game_progress.time_left)
                game_progress.time_left -= 1;
            game_progress.timer_ticks = 0;
        }
    }
    first = game_progress.time_left / 10;
    second = game_progress.time_left - 10 * first;
    if ((uint32)game_progress.time_left < 10)
    {
        display_draw_shaded_spr(164, 40, 1, first + 245, 128, 0, 0);
        return display_draw_shaded_spr(192, 40, 1, second + 245, 128, 0, 0);
    }
    display_draw_spr(164, 40, 1, first + 245);
    return display_draw_spr(192, 40, 1, second + 245);
}

static uint32 gallery_draw_result(void)
{
    FUNCTION_MARKER(0x80050FFC, "SLES_007.30");
    char line[32];
    const char *src;
    uint32 r, g, b, count, result = stage_events.gallery_frames;
    sint32 y, width;
    if (!result)
        return result;
    r = ((uint32)game_frame.number & 1) << 7;
    g = ((uint32)game_frame.number & 2) << 6;
    b = ((uint32)game_frame.number & 4) << 5;
    static const char *const messages[] = {
        "3BONUS STAGE||PERFECT TIME|",
        "3BONUS STAGE||OUT OF TIME|",
        "4BONUS STAGE||WATCH OUT|AND BE GOOD!|",
    };
    src = messages[stage_events.gallery_message];
    y = 110 - 8 * (uint16)(*src++ - 48);
    while (*src)
    {
        count = 0;
        while (*src != '|')
        {
            line[count++] = *src++;
        }
        ++src;
        line[count] = 0;
        width = (sint16)hud_measure_text(line);
        hud_draw_text((sint16)(192 - width / 2), (sint16)y, line, r, g, b, 0);
        y += 16;
    }
    result = stage_events.gallery_frames - 1;
    stage_events.gallery_frames = (uint16)result;
    return result;
}

static uint32 gallery_draw_overlay(void)
{
    FUNCTION_MARKER(0x80051174, "SLES_007.30");
    hud_draw_pickup_messages();
    gallery_draw_result();
    if (stage_events.show_results)
        campaign_update_stage_totals();
    else
    {
        if (players[0].active)
        {
            hd_anchor(HD_LEFT);
            gallery_draw_hud(&players[0], 20);
            hd_anchor(HD_CENTER);
        }
        if (players[1].active)
        {
            hd_anchor(HD_PLAYER_RIGHT);
            gallery_draw_hud(&players[1], 228);
            hd_anchor(HD_CENTER);
        }
    }
    return gallery_update_countdown();
}

uint32 gallery_spawn_wave(uint32 kind, uint32 count, uint32 interval, uint32 first, uint32 last)
{
    FUNCTION_MARKER(0x800294B4, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 active;
    if (!node)
        return 0;
    active = stage_events.active_targets;
    node->kind = 38;
    node->wave.kind = kind;
    node->wave.count = count;
    node->wave.interval = interval;
    node->wave.tick = 0;
    node->wave.first = first;
    node->wave.last = last;
    stage_events.active_targets = (uint16)(active + 1);
    return 1;
}

static uint32 gallery_choose_reward(void)
{
    FUNCTION_MARKER(0x8003A160, "SLES_007.30");
    static const uint16 rewards[16] = {1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 19, 2, 3, 6, 9};
    return rewards[startup_next_random() & 15];
}

uint32 gallery_update_wave(OBJECT *node)
{
    FUNCTION_MARKER(0x8003A194, "SLES_007.30");
    uint32 coord, span, kind, side, first_height, last_height, reward, result, limit, random;
    limit = node->wave.interval;
    node->wave.tick += 1;
    if (node->wave.tick < limit)
    {
        result = game_progress.time_left;
        if (result)
            return result;
    }
    result = node->wave.count;
    node->wave.tick = 0;
    if (!result || !game_progress.time_left)
    {
        objects_recycle(node);
        result = stage_events.active_targets - 1;
        stage_events.active_targets = (uint16)result;
        return result;
    }
    span = (uint16)(node->wave.last - node->wave.first);
    node->wave.count -= 1;
    random = startup_next_random() & 31;
    coord = node->wave.first + ((uint16)(span * random) >> 5);
    kind = node->wave.kind;
    if (!kind)
    {
        first_height = (startup_next_random() & 63) + 24;
        side = startup_next_random() & 1;
        reward = gallery_choose_reward();
        return gallery_spawn_falling_target((uint16)coord, first_height, side, (uint16)reward);
    }
    if (kind == 1 || kind == 3)
    {
        side = (startup_next_random() & 127) < 65;
        first_height = (startup_next_random() & 63) + 24;
        last_height = (startup_next_random() & 63) + 24;
        reward = (uint16)gallery_choose_reward();
        if (kind == 1)
        {
            if (side)
                return gallery_spawn_bouncing_target(node->wave.last + 2, first_height, node->wave.first, last_height, reward);
            return gallery_spawn_bouncing_target(node->wave.first - 2, first_height, node->wave.last, last_height, reward);
        }
        if (side)
            return gallery_spawn_running_target(node->wave.last + 2, first_height, node->wave.first, last_height, reward);
        return gallery_spawn_running_target(node->wave.first - 2, first_height, node->wave.last, last_height, reward);
    }
    if (kind == 2)
    {
        side = (startup_next_random() & 127) < 65;
        reward = (uint16)gallery_choose_reward();
        return gallery_spawn_bouncing_target((side ? node->wave.last : node->wave.first), 128, (uint16)coord, 8, reward);
    }
    return 3;
}

static uint32 gallery_spawn_falling_target(uint32 region, uint32 offset, uint32 kind, uint32 reward)
{
    FUNCTION_MARKER(0x80023948, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh, *child;
    BODY *motion;
    COLLIDER *contact, *hitbox;
    uint32 model, result, count;
    if (!node)
        return 0;
    node->kind = 36;
    mesh = models_create_mesh();
    child = models_create_mesh();
    models_set_mesh_rot_order(mesh, 1);
    models_bind_mesh_model((uint16)(2 * kind + 31), mesh);
    models_bind_mesh_model(2 * kind + 32 & 0xFFFE, child);
    models_attach_mesh(mesh, child, 0, (uint16)-650, 350);
    motion = collision_create_body();
    model = 2 * (uint16)kind + 31;
    node->prop.body = motion;
    motion->height = models_get_res(model)->radius;
    node->prop.body->radius = models_get_res(model)->radius;
    node->prop.body->flags = 129;
    node->prop.attack = collision_create_collider();
    hitbox = collision_create_collider();
    node->prop.defense = hitbox;
    hitbox->owner = node->prop.attack->identity;
    collision_add_col_mesh(hitbox, mesh, 1);
    collision_add_col_mesh(hitbox, child, 1);
    contact = node->prop.attack;
    collision_add_col_mesh(contact, mesh, 1);
    collision_add_col_mesh(contact, child, 1);
    contact->attacker = 0xFFFF;
    node->prop.fall.vel = 0;
    node->prop.fall.gravity = 10;
    node->prop.fall.landed = 0;
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    result = ground_place_on(((sint16)region), ((sint16)offset), mesh->pos.axis);
    mesh->rot.axis[1] = result - 1024 & 4095;
    mesh->pos.uy -= 8000;
    result = 8 * (startup_next_random() & 255);
    count = stage_events.active_targets + 1;
    mesh->pos.uy -= result;
    node->prop.region = 0xFFFF;
    node->prop.state = 0;
    node->prop.mesh = mesh;
    node->prop.child = child;
    node->prop.kind = kind;
    node->prop.speed = 0;
    node->prop.reward = reward;
    stage_events.active_targets = (uint16)count;
    return result;
}

static uint32 gallery_spawn_bouncing_target(uint32 first, uint32 first_offset, uint32 last, uint32 last_offset, uint32 reward)
{
    FUNCTION_MARKER(0x80029688, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh, *child;
    BODY *motion;
    COLLIDER *col;
    uint32 result, active;
    if (!node)
        return 40;
    node->kind = 40;
    mesh = models_create_mesh();
    models_set_mesh_rot_order(mesh, 1);
    child = models_create_mesh();
    models_set_mesh_rot_order(child, 2);
    models_bind_mesh_model(38, child);
    models_attach_mesh(mesh, child, 0, 0, 0);
    child->rot.axis[2] = 1024;
    motion = collision_create_body();
    node->prop.body = motion;
    motion->height = models_get_res(38)->radius;
    node->prop.body->radius = (sint32)models_get_res(38)->radius >> 2;
    node->prop.body->flags = 128;
    col = collision_create_collider();
    node->prop.defense = col;
    collision_add_col_mesh(col, child, 2);
    node->prop.fall.vel = 0;
    node->prop.fall.gravity = 170;
    node->prop.fall.landed = 0;
    ground_place_on((uint16)first, ((sint16)first_offset), mesh->pos.axis);
    ground_place_on((uint16)last, ((sint16)last_offset), node->prop.target.axis);
    mesh->pos.uy -= 3000;
    mesh->rot.axis[1] = gallery_get_heading_between(mesh->pos.axis, node->prop.target.axis);
    node->prop.region = 0xFFFF;
    node->prop.mesh = mesh;
    node->prop.child = child;
    node->prop.reward = reward;
    result = (startup_next_random() & 63) + 64;
    active = stage_events.active_targets;
    node->prop.speed = result;
    stage_events.active_targets = (uint16)(active + 1);
    return result;
}

static uint32 gallery_spawn_running_target(uint32 first, uint32 first_offset, uint32 last, uint32 last_offset, uint32 reward)
{
    FUNCTION_MARKER(0x80029844, "SLES_007.30");
    OBJECT *node = objects_allocate();
    SKELETON *actor;
    BODY *motion;
    COLLIDER *col;
    MESH *mesh;
    uint32 i, result;
    if (!node)
        return 0;
    node->kind = 64;
    actor = models_create_skeleton(26);
    node->prop.skeleton = actor;
    motion = collision_create_body();
    node->prop.body = motion;
    motion->height = 2000;
    node->prop.body->radius = 600;
    node->prop.body->flags = 0;
    col = collision_create_collider();
    node->prop.defense = col;
    if (actor->count < 13)
        abort();
    for (i = 0; i < 12; ++i)
    {
        collision_add_col_mesh(col, &actor->root[i + 1], 0);
    }
    actor = node->prop.skeleton;
    node->prop.anim.bank = 26;
    node->prop.anim.track = actor->track;
    node->prop.anim.trail = 0xFFFF;
    mesh = node->prop.skeleton->root;
    node->prop.fall.vel = 0;
    node->prop.fall.landed = 0;
    node->prop.fall.gravity = 320;
    ground_place_on((uint16)first, ((sint16)first_offset), mesh->pos.axis);
    ground_place_on((uint16)last, ((sint16)last_offset), node->prop.target.axis);
    mesh->rot.axis[1] = gallery_get_heading_between(mesh->pos.axis, node->prop.target.axis);
    node->prop.region = 0xFFFF;
    node->prop.reward = reward;
    result = 2 * ((startup_next_random() & 63) + 64);
    node->prop.initial_speed = result;
    node->prop.speed = result;
    node->prop.tick = 0;
    node->prop.state = 0;
    models_start_anim(&node->prop.anim, 1);
    result = stage_events.active_targets + 1;
    stage_events.active_targets = (uint16)result;
    return result;
}

uint32 gallery_get_heading_between(const uint32 *first, const uint32 *last)
{
    FUNCTION_MARKER(0x80046C98, "SLES_007.30");
    uint32 x = last[0] - first[0], z = last[2] - first[2];
    uint32 distance = SquareRoot0(x * x + z * z);
    return (uint16)geometry_get_heading_from_delta(x, z, distance);
}

static uint32 gallery_get_axis_angle(uint32 first, uint32 last, sint32 distance)
{
    uint32 a = (sint32)first < 0 ? 0 - first : first;
    uint32 b = (sint32)last < 0 ? 0 - last : last;
    uint32 use_s = (sint32)a < (sint32)b;
    sint32 numerator = ((sint32)a < (sint32)b ? a : b) << 10, ratio;
    if (!distance || distance == -1 && numerator == -2147483647 - 1)
        abort();
    ratio = numerator / distance;
    if (ratio >= 1024)
        ratio = 1023;
    return geometry_lookup_axis_angle(use_s, ratio);
}

static uint32 gallery_aim_mesh(const uint32 *pos, const uint32 *target, GEOMETRY_VERTEX *angles, uint32 speed)
{
    FUNCTION_MARKER(0x8001FDE0, "SLES_007.30");
    uint32 x = target[0] - pos[0], y = target[1] - pos[1], z = target[2] - pos[2];
    uint32 vector[3], angle;
    sint32 distance = SquareRoot0(x * x + y * y + z * z);
    if ((sint32)speed >= distance)
        return 0;
    angle = gallery_get_axis_angle(x, z, distance);
    if ((sint32)x < 0)
        angle = (sint32)z > 0 ? 4095 - angle : angle + 2048;
    else if ((sint32)z <= 0)
        angle = 2048 - angle;
    angles->axis[1] = angle;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)-angles->axis[1];
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    vector[0] = x;
    vector[1] = y;
    vector[2] = z;
    geometry_rotate_long_vector(&geometry_workspace.matrix, vector, vector);
    vector[0] += pos[0];
    vector[1] += pos[1];
    vector[2] += pos[2];
    z = vector[2] - pos[2];
    y = vector[1] - pos[1];
    angle = gallery_get_axis_angle(y, z, distance);
    if ((sint32)y < 0)
    {
        if ((sint32)z <= 0)
            angle = 2048 - angle;
    }
    else
        angle = (sint32)z > 0 ? 4095 - angle : angle + 2048;
    angles->axis[0] = angle;
    return 1;
}

static void gallery_move_mesh(MESH *mesh, uint32 *vel, uint32 speed)
{
    uint32 i, heading;
    geometry_workspace.vertex.axis[0] = mesh->rot.axis[0];
    heading = mesh->rot.axis[1];
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)heading;
    RotMatrixYXZ(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)speed;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, vel);
    for (i = 0; i < 3; ++i)
    {
        mesh->pos.axis[i] += vel[i];
    }
}

void gallery_update_shot(OBJECT *node)
{
    FUNCTION_MARKER(0x80039F40, "SLES_007.30");
    MESH *mesh = node->gallery.mesh;
    COLLIDER *col;
    uint32 y, z, pad, floor;
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    if (node->gallery.col->mask || node->gallery.arrived || (sint32)node->gallery.floor < mesh->pos.y)
    {
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[1] = 5;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 2, 4);
        objects_release_gallery_shot(node);
        objects_recycle(node);
        return;
    }
    if (gallery_aim_mesh(mesh->pos.axis, node->gallery.target.axis, &mesh->rot, 600))
        gallery_move_mesh(mesh, node->gallery.vel.axis, 600);
    else
    {
        y = node->gallery.target.uy;
        z = node->gallery.target.uz;
        pad = node->gallery.target.pad;
        mesh->pos.ux = node->gallery.target.ux;
        mesh->pos.uy = y;
        mesh->pos.uz = z;
        mesh->pos.pad = pad;
        node->gallery.arrived = 1;
    }
    floor = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->gallery.region);
    col = node->gallery.col;
    node->gallery.floor = floor;
    col->damage = 8;
    node->gallery.col->heading = mesh->rot.axis[1];
    node->gallery.col->strength = 160;
    collision_register_attack(node->gallery.col);
    lighting_set_ground_light(node->gallery.region);
    mesh_render_draw_vertex_lit(mesh);
}

static uint32 gallery_spawn_reward(const uint32 *pos, uint32 reward, uint32 player)
{
    FUNCTION_MARKER(0x80029554, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    uint32 y, z, pad, result;
    if (!node)
        return 39;
    node->kind = 39;
    mesh = models_create_mesh();
    models_bind_mesh_model(objects_get_pickup_definition((uint16)reward)->airborne, mesh);
    mesh->rot_order = 1;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    mesh->pos.ux = pos[0];
    mesh->pos.uy = y;
    mesh->pos.uz = z;
    mesh->pos.pad = pad;
    node->gallery.mesh = mesh;
    node->gallery.reward = reward;
    node->gallery.player = player;
    y = game_camera.pos.uy;
    z = game_camera.pos.uz;
    node->gallery.target.ux = game_camera.pos.ux;
    node->gallery.target.uy = y;
    node->gallery.target.uz = z;
    node->gallery.target.pad = game_camera.pos.pad;
    node->gallery.target.uy += 500;
    node->gallery.target.ux = node->gallery.target.ux + ((uint16)player ? 1000 : (uint32)-1000);
    result = stage_events.active_targets + 1;
    stage_events.active_targets = (uint16)result;
    return result;
}

void gallery_update_reward(OBJECT *node)
{
    FUNCTION_MARKER(0x8003A4D8, "SLES_007.30");
    MESH *mesh = node->gallery.mesh;
    uint32 player;
    if (gallery_aim_mesh(mesh->pos.axis, node->gallery.target.axis, &mesh->rot, 500))
    {
        gallery_move_mesh(mesh, node->gallery.vel.axis, 500);
        lighting_set_ground_light(0xFFFF);
        mesh_render_draw_vertex_lit(mesh);
    }
    else
    {
        player = node->gallery.player;
        objects_grant_pickup(&players[player], player, node->gallery.reward, 24);
        stage_events.active_targets = (uint16)(stage_events.active_targets - 1);
        objects_release_gallery_reward(node);
        objects_recycle(node);
    }
}

static void gallery_burst_target(const uint32 *pos, MESH *child)
{
    geometry_workspace.vector.axis[1] = 5;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_sized_particle(pos, geometry_workspace.vector.axis, 5, 6, 3);
    player_play_impact_sound(1100);
    effects_request_scr_shake(4);
    effects_shatter_mesh(child, 4);
}

void gallery_update_bouncing_target(OBJECT *node)
{
    FUNCTION_MARKER(0x8003A684, "SLES_007.30");
    BODY *motion = node->prop.body;
    MESH *mesh = node->prop.mesh, *child = node->prop.child;
    uint32 y, z, pad, channel, volume, floor_height, score, distance, moving;
    if (motion->moved)
    {
        y = motion->pos.uy;
        z = motion->pos.uz;
        pad = motion->pos.pad;
        mesh->pos.ux = motion->pos.ux;
        mesh->pos.uy = y;
        mesh->pos.uz = z;
        mesh->pos.pad = pad;
    }
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    if (node->prop.defense->mask)
    {
        gallery_burst_target(mesh->pos.axis, child);
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, channel, 22, 3000, volume, (uint16)sound_pan);
        gallery_spawn_reward(mesh->pos.axis, node->prop.reward, node->prop.defense->attacker);
        objects_release_bouncing_target(node);
        objects_recycle(node);
        score = game_progress.time_left;
        stage_events.active_targets = (uint16)(stage_events.active_targets - 1);
        game_progress.time_left = score + 2;
        hud_queue_pickup_message(24);
        return;
    }
    child->rot.axis[1] += 128;
    floor_height = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->prop.region);
    node->prop.floor = floor_height;
    collision_apply_gravity(&node->prop.fall, mesh->pos.axis, floor_height, 1);
    if (node->prop.fall.landed)
        node->prop.fall.vel = -2024 - 4 * (startup_next_random() & 511);
    moving = 0;
    if (game_progress.time_left)
    {
        distance = node->prop.speed;
        moving = geometry_approach_pos(mesh->pos.axis, node->prop.target.axis, distance, distance);
    }
    if (moving)
    {
        billboards_align_ground_shadow(mesh->pos.axis, 1000, &mesh->rot, node->prop.region, node->prop.shadow);
        motion = node->prop.body;
        y = mesh->pos.uy;
        z = mesh->pos.uz;
        pad = mesh->pos.pad;
        motion->pos.ux = mesh->pos.ux;
        motion->pos.uy = y;
        motion->pos.uz = z;
        motion->pos.pad = pad;
        node->prop.body->yaw = mesh->rot.axis[1];
        collision_register_body(node->prop.body);
        collision_register_defense(node->prop.defense);
        billboards_draw_model_shadow(node->prop.shadow);
        lighting_set_ground_light(node->prop.region);
        mesh_render_draw_vertex_lit(mesh);
    }
    else
    {
        gallery_burst_target(mesh->pos.axis, child);
        objects_release_bouncing_target(node);
        objects_recycle(node);
        stage_events.active_targets = (uint16)(stage_events.active_targets - 1);
    }
}

static void gallery_burst_falling_target(MESH *mesh, MESH *child)
{
    player_play_impact_sound(1000);
    objects_play_break_sound(1000);
    geometry_workspace.vector.axis[1] = 5;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_sized_particle(mesh->pos.axis, geometry_workspace.vector.axis, 5, 6, 3);
    effects_request_scr_shake(4);
    effects_shatter_mesh(mesh, 4);
    effects_shatter_mesh(child, 4);
}

void gallery_update_falling_target(OBJECT *node)
{
    FUNCTION_MARKER(0x800353C8, "SLES_007.30");
    BODY *motion = node->prop.body;
    MESH *mesh = node->prop.mesh, *child = node->prop.child;
    uint32 y, z, pad, channel, volume, floor_height, region, score;
    if (motion->moved)
    {
        y = motion->pos.uy;
        z = motion->pos.uz;
        pad = motion->pos.pad;
        mesh->pos.ux = motion->pos.ux;
        mesh->pos.uy = y;
        mesh->pos.uz = z;
        mesh->pos.pad = pad;
    }
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    if (node->prop.defense->mask)
    {
        gallery_burst_falling_target(mesh, child);
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, channel, 22, 3000, volume, (uint16)sound_pan);
        gallery_spawn_reward(mesh->pos.axis, node->prop.reward, node->prop.defense->attacker);
        objects_release_hinged_prop(node);
        objects_recycle(node);
        score = game_progress.time_left;
        stage_events.active_targets = (uint16)(stage_events.active_targets - 1);
        game_progress.time_left = score + 2;
        hud_queue_pickup_message(24);
        return;
    }
    mesh->rot.axis[1] += 64;
    floor_height = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->prop.region);
    region = node->prop.region;
    node->prop.floor = floor_height;
    if (region != 0xFFFF)
        ground_constrain_to_path(region, mesh->pos.axis);
    collision_apply_gravity(&node->prop.fall, mesh->pos.axis, node->prop.floor, 1);
    if (!(sint16)node->prop.fall.landed && game_progress.time_left)
    {
        billboards_align_ground_shadow(mesh->pos.axis, 1300, &mesh->rot, node->prop.region, node->prop.shadow);
        motion = node->prop.body;
        y = mesh->pos.uy;
        z = mesh->pos.uz;
        pad = mesh->pos.pad;
        motion->pos.ux = mesh->pos.ux;
        motion->pos.uy = y;
        motion->pos.uz = z;
        motion->pos.pad = pad;
        node->prop.body->yaw = mesh->rot.axis[1];
        collision_register_body(node->prop.body);
        collision_register_defense(node->prop.defense);
        billboards_draw_model_shadow(node->prop.shadow);
        lighting_set_ground_light(node->prop.region);
        mesh_render_draw_lit(mesh);
    }
    else
    {
        gallery_burst_falling_target(mesh, child);
        objects_release_hinged_prop(node);
        objects_recycle(node);
        stage_events.active_targets = (uint16)(stage_events.active_targets + 0xFFFF);
    }
}

void gallery_update_running_target(OBJECT *node)
{
    FUNCTION_MARKER(0x8003EC18, "SLES_007.30");
    BODY *motion;
    MESH *mesh;
    uint32 y, z, pad, channel, volume, floor_height, score, finished, phase, distance;
    if (node->prop.tick != 2047)
        node->prop.tick += 1;
    motion = node->prop.body;
    mesh = node->prop.skeleton->root;
    if (motion->moved)
    {
        y = motion->pos.uy;
        z = motion->pos.uz;
        pad = motion->pos.pad;
        mesh->pos.ux = motion->pos.ux;
        mesh->pos.uy = y;
        mesh->pos.uz = z;
        mesh->pos.pad = pad;
    }
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    if (node->prop.state != 1 && node->prop.defense->mask)
    {
        geometry_workspace.vector.axis[1] = 5;
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_sized_particle(mesh->pos.axis, geometry_workspace.vector.axis, 5, 6, 3);
        effects_request_scr_shake(4);
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, channel, 22, 3000, volume, (uint16)sound_pan);
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, channel, 9, 800, volume, (uint16)sound_pan);
        gallery_spawn_reward(mesh->pos.axis, node->prop.reward, node->prop.defense->attacker);
        score = game_progress.time_left;
        node->prop.fall.vel = -3000;
        game_progress.time_left = score + 2;
        hud_queue_pickup_message(24);
        node->prop.state = 1;
        models_start_anim(&node->prop.anim, 5);
    }
    if ((uint32)node->prop.state == 1)
    {
        finished = node->prop.anim.finished;
        node->prop.speed = 0;
        if (finished)
            goto cleanup;
    }
    else if ((uint32)node->prop.state == 2)
    {
        finished = node->prop.anim.finished;
        node->prop.speed = 0;
        if (finished)
        {
            node->prop.state = 0;
            node->prop.tick = 2047;
            models_start_anim(&node->prop.anim, 1);
        }
    }
    else if ((uint32)node->prop.state == 3)
    {
        finished = node->prop.fall.landed;
        node->prop.speed = node->prop.initial_speed >> 1;
        if ((sint16)finished)
        {
            node->prop.state = 0;
            node->prop.tick = 2047;
            models_start_anim(&node->prop.anim, 1);
        }
    }
    else if (!node->prop.state)
    {
        phase = node->prop.tick & 31;
        node->prop.speed = node->prop.initial_speed;
        if (!phase && (uint8)startup_next_random() >= 201)
        {
            if ((uint8)startup_next_random() >= 129)
            {
                node->prop.state = 2;
                models_start_anim(&node->prop.anim, 3);
            }
            else
            {
                node->prop.state = 3;
                models_start_anim(&node->prop.anim, 4);
                node->prop.fall.vel = -3000;
            }
        }
    }
    floor_height = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->prop.region);
    node->prop.floor = floor_height;
    collision_apply_gravity(&node->prop.fall, mesh->pos.axis, floor_height, 1);
    if (!game_progress.time_left)
        goto cleanup;
    distance = node->prop.speed;
    if (!geometry_approach_pos(mesh->pos.axis, node->prop.target.axis, distance, distance))
        goto cleanup;
    billboards_align_ground_shadow(mesh->pos.axis, 1000, &mesh->rot, node->prop.region, node->prop.shadow);
    collision_register_defense(node->prop.defense);
    billboards_draw_model_shadow(node->prop.shadow);
    models_pose_skeleton(&node->prop.anim, node->prop.skeleton);
    models_apply_anim_motion(mesh->pos.axis, &node->prop.anim, ((sint16)mesh->rot.axis[1]));
    models_advance_anim(&node->prop.anim);
    lighting_set_ground_light(node->prop.region);
    mesh_render_draw_vertex_lit(mesh);
    return;
cleanup:
    objects_release_running_target(node);
    objects_recycle(node);
    stage_events.active_targets = (uint16)(stage_events.active_targets - 1);
}

uint32 gallery_spawn_ground_splash(void)
{
    FUNCTION_MARKER(0x80023B78, "SLES_007.30");
    uint32 region = 8000, sum;
    OBJECT *node;
    uint32 first, last, result, count;
    sint32 span, product;
    if (players[0].active)
    {
        region = players[0].region;
        if (players[1].active)
        {
            sum = ((sint16)region) + ((sint16)players[1].region);
            region = (sum + (sum >> 31)) >> 1;
        }
    }
    else if (players[1].active)
        region = players[1].region;
    result = ((sint16)region);
    if (result == 8000)
        return result;
    node = objects_allocate();
    if (!node)
        return 11;
    node->kind = 11;
    first = region - 6;
    if ((sint16)first < 0)
        first = 0;
    last = region + 6;
    if ((sint16)last >= ground.region_count)
        last = ground.region_count - 1;
    span = (sint16)(last - first);
    product = (sint32)(startup_next_random() & 127) * span;
    region = first + product / 128;
    if ((sint16)region >= ground.region_count)
        region = ground.region_count - 1;
    result = startup_next_random();
    ground_place_on(((sint16)region), (result & 63) + 32, node->flame.pos.axis);
    count = game_frame.splashes;
    result = node->flame.pos.uy - 100;
    node->flame.timer = 0;
    node->flame.pos.uy = result;
    game_frame.splashes = count + 1;
    return result;
}

uint32 gallery_update_ground_splash(OBJECT *node)
{
    FUNCTION_MARKER(0x80035724, "SLES_007.30");
    uint32 result = (uint16)props_draw_billboard(node->flame.pos.axis, (uint16)(node->flame.timer + 194), 4, 0, 128);
    if (result)
    {
        result = node->flame.timer + 1;
        node->flame.timer = result;
        result = ((sint16)result);
        if (result != 4)
            return result;
    }
    objects_recycle(node);
    result = game_frame.splashes - 1;
    game_frame.splashes = result;
    return result;
}
