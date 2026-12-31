#include "objects.h"
#include "animated_surface.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "enemy.h"
#include "geometry.h"
#include "ground.h"
#include "hud.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "ovl_arena.h"
#include "ovl_church.h"
#include "ovl_final.h"
#include "ovl_gallery.h"
#include "player.h"
#include "projectiles.h"
#include "props.h"
#include "scenery.h"
#include "stage_script.h"

#include <stdlib.h>
#include <string.h>

static void objects_release_pickup(OBJECT *node);
static void objects_release_floating_prop(OBJECT *node);
static void objects_release_fixed_body(OBJECT *node);
static uint32 objects_update_pickup(OBJECT *node);
static uint32 objects_mark_pickup_range(const uint32 *pos, const PROXIMITY *distances, uint32 threshold, uint32 flags);

static OBJECT pools[2][80];
static OBJECT *objects = pools[0];
static OBJECT *first_free, *first_active;
static uint16 active_count;

void objects_init(void)
{
    FUNCTION_MARKER(0x80032DFC, "SLES_007.30");
    memset(objects, 0, sizeof(pools[0]));
    first_active = NULL;
    first_free = objects;
    for (uint32 i = 0; i < 79; ++i)
    {
        objects[i].next = &objects[i + 1];
    }
    active_count = 0;
}

static OBJECT *objects_take_free(void)
{
    OBJECT *object = first_free;
    if (!object)
        return NULL;
    first_free = object->next;
    memset(object, 0, sizeof(*object));
    object->prev = NULL;
    object->next = first_active;
    if (first_active)
        first_active->prev = object;
    first_active = object;
    ++active_count;
    return object;
}

OBJECT *objects_allocate(void)
{
    FUNCTION_MARKER(0x80032EF0, "SLES_007.30");
    if (active_count >= 71)
        return NULL;
    return objects_take_free();
}

static OBJECT *objects_allocate_priority(void)
{
    FUNCTION_MARKER(0x80032F70, "SLES_007.30");
    return objects_take_free();
}

uint32 objects_recycle(OBJECT *object)
{
    FUNCTION_MARKER(0x80032FD0, "SLES_007.30");
    models_release_origin(object->origin);
    collision_release_collider(object->src);
    if (object->prev)
        object->prev->next = object->next;
    else
        first_active = object->next;
    if (object->next)
        object->next->prev = object->prev;
    uint32 result = active_count - 1;
    object->next = first_free;
    first_free = object;
    active_count = result;
    return result;
}

void objects_update(void)
{
    FUNCTION_MARKER(0x8003F008, "SLES_007.30");
    OBJECT *node, *next;
    players[0].interaction &= 1;
    players[1].interaction &= 1;
    players[0].bands >>= 8;
    players[1].bands >>= 8;
    node = first_active;
    collision_begin_target_frame();
    object_targets.sectors[2] = 0;
    object_targets.sectors[1] = 0;
    stage_events.boss_visible = 0;
    while (node)
    {
        next = node->next;
        switch (node->kind)
        {
            case 0:
                effects_update_spr_particle(node);
                break;
            case 1:
                effects_update_particle_emitter(node);
                break;
            case 4:
                effects_update_proj_quad(node);
                break;
            case 5:
                props_update_breakable(node);
                break;
            case 6:
                objects_update_pickup(node);
                break;
            case 7:
                effects_update_player_indicator(node);
                break;
            case 8:
                effects_update_swaying_spr(node);
                break;
            case 9:
                effects_update_shake_emitter(node);
                break;
            case 10:
                props_update_hinged_prop(node);
                break;
            case 11:
                gallery_update_ground_splash(node);
                break;
            case 12:
                props_update_hopping_spr(node);
                break;
            case 13:
                enemy_update(node);
                break;
            case 14:
                effects_update_falling_spr_emitter(node);
                break;
            case 15:
                effects_update_flame_spr(node);
                break;
            case 16:
                scenery_update_waterfall(node);
                break;
            case 17:
                scenery_update_water_drop(node);
                break;
            case 18:
                audio_update_ambient_sound(node);
                break;
            case 19:
                effects_update_light_spr(node);
                break;
            case 20:
                effects_update_face_fragment(node);
                break;
            case 21:
                props_update_rolling_trap(node);
                break;
            case 22:
                effects_update_debris(node);
                break;
            case 23:
                props_update_dropping_trap(node);
                break;
            case 24:
                props_update_floating_prop(node);
                break;
            case 25:
                props_update_fixed_body(node);
                break;
            case 26:
                props_update_walking_spr(node);
                break;
            case 27:
                effects_update_hit_spark(node);
                break;
            case 28:
                animated_surface_update_wave_surface(node);
                break;
            case 29:
                animated_surface_update_falling_trail_object(node);
                break;
            case 30:
                animated_surface_update_burst_sequence(node);
                break;
            case 31:
                projectiles_update_mesh(node);
                break;
            case 32:
                props_update_jumping_spr(node);
                break;
            case 33:
                effects_update_spr_fragment(node);
                break;
            case 34:
                audio_update_region_sound(node);
                break;
            case 35:
                effects_update_slot(node);
                break;
            case 36:
                gallery_update_falling_target(node);
                break;
            case 37:
                gallery_update_shot(node);
                break;
            case 38:
                gallery_update_wave(node);
                break;
            case 39:
                gallery_update_reward(node);
                break;
            case 40:
                gallery_update_bouncing_target(node);
                break;
            case 41:
                projectiles_update_falling_rock(node);
                break;
            case 42:
                arena_update_sky_glow(node);
                break;
            case 43:
                projectiles_update_attack_sphere(node);
                break;
            case 44:
                effects_update_particle_cloud(node);
                break;
            case 45:
                projectiles_update_reflecting(node);
                break;
            case 46:
                projectiles_update_spr_trail(node);
                break;
            case 47:
                projectiles_update_expanding_blast(node);
                break;
            case 48:
                projectiles_update_player_arc(node);
                break;
            case 49:
                props_update_falling_trap(node);
                break;
            case 50:
                props_update_oscillating_obstacle(node);
                break;
            case 51:
                projectiles_update_homing(node);
                break;
            case 52:
            case 63:
                projectiles_update_enemy_arc(node);
                break;
            case 53:
                projectiles_update_ground_burst(node);
                break;
            case 54:
                church_update_first_flare(node);
                break;
            case 55:
                effects_update_spinning_spr(node);
                break;
            case 56:
                projectiles_update_flame_jet(node);
                break;
            case 57:
                projectiles_update_falling_assembly(node);
                break;
            case 58:
                effects_update_respawn_bursts(node);
                break;
            case 59:
                effects_update_hud_particle(node);
                break;
            case 60:
                final_update_tremor_zone(node);
                break;
            case 61:
                final_update_second_flare(node);
                break;
            case 62:
                final_update_falling_trail_zone(node);
                break;
            case 64:
                gallery_update_running_target(node);
                break;
        }
        node = next;
    }
    stage_events.special_pending = 0;
    if (stage_events.active_targets)
    {
        game_progress.weapon_timer += 1;
    }
}

void objects_release(void)
{
    FUNCTION_MARKER(0x8003F638, "SLES_007.30");
    OBJECT *node = first_active;
    while (node)
    {
        OBJECT *next = node->next;
        switch (node->kind)
        {
            case 5:
                objects_release_breakable(node);
                break;
            case 6:
                objects_release_pickup(node);
                break;
            case 10:
            case 36:
                objects_release_hinged_prop(node);
                break;
            case 13:
                enemy_release(node);
                break;
            case 21:
            case 41:
                objects_release_rolling_trap(node);
                break;
            case 22:
                objects_release_debris(node);
                break;
            case 23:
            case 29:
                objects_release_dropping_trap(node);
                break;
            case 24:
                objects_release_floating_prop(node);
                break;
            case 25:
                objects_release_fixed_body(node);
                break;
            case 31:
                objects_release_mesh_projectile(node);
                break;
            case 35:
                objects_release_slot(node);
                break;
            case 37:
                objects_release_gallery_shot(node);
                break;
            case 39:
                objects_release_gallery_reward(node);
                break;
            case 40:
                objects_release_bouncing_target(node);
                break;
            case 43:
                objects_release_attack_sphere(node);
                break;
            case 45:
            case 51:
                objects_release_magic_projectile(node);
                break;
            case 47:
                objects_release_expanding_blast(node);
                break;
            case 49:
                objects_release_falling_trap(node);
                break;
            case 50:
                objects_release_oscillating_obstacle(node);
                break;
            case 57:
                objects_release_falling_assembly(node);
                break;
            case 64:
                objects_release_running_target(node);
                break;
            default:
                break;
        }
        models_release_origin(node->origin);
        collision_release_collider(node->src);
        node = next;
    }
    first_free = NULL;
    first_active = NULL;
    active_count = 0;
}

void objects_update_special_enemies(void)
{
    FUNCTION_MARKER(0x8003F5E0, "SLES_007.30");
    OBJECT *node = first_active;
    while (node)
    {
        OBJECT *next = node->next;
        if (node->kind == 13)
            player_draw_special_enemy(node);
        node = next;
    }
}

void objects_release_breakable(OBJECT *node)
{
    FUNCTION_MARKER(0x80033638, "SLES_007.30");
    models_release_mesh(node->prop.mesh);
    collision_release_contact_storage(node->prop.body);
    collision_release_collider(node->prop.attack);
    collision_release_collider(node->prop.defense);
}

static void objects_release_pickup(OBJECT *node)
{
    FUNCTION_MARKER(0x8003468C, "SLES_007.30");
    models_release_mesh(node->pickup.mesh);
}

void objects_release_hinged_prop(OBJECT *node)
{
    FUNCTION_MARKER(0x80034CE8, "SLES_007.30");
    models_release_mesh(node->prop.mesh);
    models_release_mesh(node->prop.child);
    collision_release_contact_storage(node->prop.body);
    collision_release_collider(node->prop.attack);
    collision_release_collider(node->prop.defense);
}

void objects_release_rolling_trap(OBJECT *node)
{
    FUNCTION_MARKER(0x800376A8, "SLES_007.30");
    models_release_mesh(node->drop.root);
    models_release_mesh(node->drop.mesh);
    collision_release_collider(node->drop.col);
}

void objects_release_debris(OBJECT *node)
{
    FUNCTION_MARKER(0x80037B5C, "SLES_007.30");
    models_release_mesh(node->debris.mesh);
}

void objects_release_dropping_trap(OBJECT *node)
{
    FUNCTION_MARKER(0x80037DC4, "SLES_007.30");
    models_release_mesh(node->drop.root);
    models_release_mesh(node->drop.mesh);
    collision_release_collider(node->drop.col);
}

static void objects_release_floating_prop(OBJECT *node)
{
    FUNCTION_MARKER(0x80038218, "SLES_007.30");
    models_release_mesh(node->floating.mesh);
}

static void objects_release_fixed_body(OBJECT *node)
{
    FUNCTION_MARKER(0x800386F4, "SLES_007.30");
    collision_release_contact_storage(node->fixed_body.body);
}

void objects_release_mesh_projectile(OBJECT *node)
{
    FUNCTION_MARKER(0x80039984, "SLES_007.30");
    models_release_mesh(node->shot.mesh);
    collision_release_collider(node->shot.col);
}

void objects_release_slot(OBJECT *node)
{
    FUNCTION_MARKER(0x80039E00, "SLES_007.30");
    models_release_skeleton(node->model_slot.skeleton);
}

void objects_release_gallery_shot(OBJECT *node)
{
    FUNCTION_MARKER(0x80039F04, "SLES_007.30");
    models_release_mesh(node->gallery.mesh);
    collision_release_collider(node->gallery.col);
}

void objects_release_gallery_reward(OBJECT *node)
{
    FUNCTION_MARKER(0x8003A4B4, "SLES_007.30");
    models_release_mesh(node->gallery.mesh);
}

void objects_release_bouncing_target(OBJECT *node)
{
    FUNCTION_MARKER(0x8003A630, "SLES_007.30");
    models_release_mesh(node->prop.mesh);
    models_release_mesh(node->prop.child);
    collision_release_contact_storage(node->prop.body);
    collision_release_collider(node->prop.defense);
}

uint32 objects_release_attack_sphere(OBJECT *node)
{
    FUNCTION_MARKER(0x8003AEA8, "SLES_007.30");
    models_release_mesh(node->magic.mesh);
    collision_release_collider(node->magic.col);
    return 0;
}

void objects_release_expanding_blast(OBJECT *node)
{
    FUNCTION_MARKER(0x8003B9E4, "SLES_007.30");
    models_release_mesh(node->blast.first);
    models_release_mesh(node->blast.second);
}

void objects_release_falling_trap(OBJECT *node)
{
    FUNCTION_MARKER(0x8003C3EC, "SLES_007.30");
    models_release_mesh(node->trap.mesh);
    collision_release_contact_storage(node->trap.contact);
    collision_release_collider(node->trap.col);
}

void objects_release_oscillating_obstacle(OBJECT *node)
{
    FUNCTION_MARKER(0x8003C7B8, "SLES_007.30");
    models_release_mesh(node->trap.mesh);
    collision_release_collider(node->trap.col);
}

void objects_release_falling_assembly(OBJECT *node)
{
    FUNCTION_MARKER(0x8003E668, "SLES_007.30");
    models_release_mesh(node->drop.root);
    models_release_mesh(node->drop.mesh);
    models_release_mesh(node->drop.child);
    collision_release_collider(node->drop.col);
}

void objects_release_running_target(OBJECT *node)
{
    FUNCTION_MARKER(0x8003EBD0, "SLES_007.30");
    collision_release_contact_storage(node->prop.body);
    collision_release_collider(node->prop.defense);
    models_release_skeleton(node->prop.skeleton);
}

uint32 objects_release_magic_projectile(OBJECT *node)
{
    FUNCTION_MARKER(0x8003B314, "SLES_007.30");
    models_release_mesh(node->magic.mesh);
    collision_release_collider(node->magic.col);
    if (node->magic.voice == 0xFFFF)
        return 0xFFFF;
    audio_release_sound_voice(node->magic.voice);
    return audio_queue_sound(4, node->magic.voice, 0, 0, 0, 0);
}

uint32 objects_move_forward(uint32 *pos, uint32 angle, uint32 speed)
{
    FUNCTION_MARKER(0x80031088, "SLES_007.30");
    uint32 result = angle;
    if ((uint16)speed)
    {
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)angle;
        geometry_workspace.vertex.axis[2] = (uint16)0;
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)speed;
        geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
        pos[0] += geometry_workspace.vector.axis[0];
        result = pos[2] + geometry_workspace.vector.axis[2];
        pos[2] = result;
    }
    return result;
}

uint32 objects_mark_carry_range(const uint32 *pos, const PROXIMITY *proximity, uint32 range)
{
    PLAYER *player;
    FUNCTION_MARKER(0x80032360, "SLES_007.30");
    uint32 i, distance, heading, result = 0;
    sint32 difference;
    for (i = 0; i < 2; ++i)
    {
        player = &players[i];
        if (!player->active)
            continue;
        distance = proximity->distance[i];
        if ((sint32)distance >= (sint32)range)
            continue;
        heading = geometry_get_heading_from_delta(pos[0] - player->pos.ux, pos[2] - player->pos.uz, distance);
        difference = (sint16)geometry_get_signed_angle(((sint16)(player->rot.axis[1] - heading)));
        if (difference < 0)
            difference = -difference;
        if (difference < 1024)
        {
            result = 1;
            player->interaction |= 4;
        }
    }
    return result;
}

uint32 objects_find_carrier(const uint32 *pos, const PROXIMITY *proximity, uint32 range)
{
    PLAYER *player;
    FUNCTION_MARKER(0x80033170, "SLES_007.30");
    uint32 i, distance, heading;
    sint32 difference;
    for (i = 0; i < 2; ++i)
    {
        player = &players[i];
        if (!player->active || player->state != 41 || !(player->interaction & 1))
            continue;
        distance = proximity->distance[i];
        if ((sint32)distance >= (sint32)range)
            continue;
        heading = geometry_get_heading_from_delta(pos[0] - player->pos.ux, pos[2] - player->pos.uz, distance);
        difference = (sint16)geometry_get_signed_angle(((sint16)(player->rot.axis[1] - heading)));
        if (difference < 0)
            difference = -difference;
        if (difference < 1024)
        {
            player->rot.axis[1] = heading;
            if ((uint32)player->anim.frame == 32)
            {
                player->interaction &= 0xFFFE;
                return i + 1;
            }
        }
    }
    return 0;
}

uint32 objects_play_break_sound(uint32 pitch)
{
    FUNCTION_MARKER(0x800327F0, "SLES_007.30");
    uint32 voice = (uint16)audio_find_sound_voice(), pan = (uint16)audio_attenuate_volume(16000);
    return audio_queue_sound(1, voice, 25, (uint16)pitch, pan, (uint16)sound_pan);
}

void objects_grant_pickup(PLAYER *actor, uint32 player, uint32 kind, uint32 count)
{
    FUNCTION_MARKER(0x80033CD8, "SLES_007.30");
    static const uint16 score[4] = {400, 200, 600, 300};
    static const uint8 weapon[8] = {2, 1, 3, 4, 5, 6, 7, 8};
    player &= 65535;
    kind &= 65535;
    if (kind <= 3)
        player_heal(player, kind ? 4 : 8);
    else if (kind <= 6)
        player_award_points(player, kind == 4 ? 150 : kind == 5 ? 250 : 500);
    else if (kind <= 10)
    {
        game_progress.rewards[player].gold += score[kind - 7];
    }
    else if (kind <= 18)
        player_equip_weapon(actor, weapon[kind - 11], (uint16)count);
    else if (kind == 19)
    {
        actor->charges += 1u;
        if ((uint32)actor->charges >= 10)
            actor->charges = 9;
    }
    else if (kind == 20)
    {
        ++game_progress.rewards[player].stars;
    }
}

static uint32 objects_check_pickup(const struct OBJECT *actor, const PROXIMITY *distances, uint32 limit)
{
    PLAYER *player;
    FUNCTION_MARKER(0x80033E98, "SLES_007.30");
    uint32 i, distance, angle;
    for (i = 0; i < 2; ++i)
    {
        player = &players[i];
        if (!player->active || player->state != 3 || !(player->interaction & 1))
            continue;
        distance = distances->distance[i];
        if ((sint32)distance >= (sint32)limit)
            continue;
        MESH *mesh = actor->pickup.mesh;
        angle = geometry_get_heading_from_delta(mesh->pos.ux - player->pos.ux, mesh->pos.uz - player->pos.uz, distance);
        geometry_get_signed_angle(((sint16)(player->rot.axis[1] - angle)));
        player->rot.axis[1] = angle;
        if ((uint32)player->anim.frame != 8)
            continue;
        objects_grant_pickup(player, i, actor->pickup.kind, actor->pickup.count);
        player->interaction &= 65534;
        hud_queue_pickup_message(player->character);
        hud_queue_pickup_message(actor->pickup.kind + 3);
        return i + 1;
    }
    return 0;
}

static uint32 objects_get_last_player_region_distance(uint32 region, uint32 unused, uint32 fallback)
{
    FUNCTION_MARKER(0x80032D0C, "SLES_007.30");
    uint32 i, difference = fallback, best = 32000;

    for (i = 0; i < 2; ++i)
    {
        if (!players[i].active)
            continue;
        difference = ((sint16)players[i].region) - ((sint16)region);
        if ((sint32)difference < 0)
            difference = 0 - difference;
        if ((sint16)difference < (sint16)best)
            best = difference;
    }
    /* The original returns the last active difference rather than the minimum */
    return ((sint16)difference);
}

uint32 objects_is_outside_region_range(uint32 region, uint32 threshold, uint32 fallback)
{
    FUNCTION_MARKER(0x80032D9C, "SLES_007.30");
    uint32 kind = ground_get_tile((uint16)region)->region;
    return (sint16)objects_get_last_player_region_distance(kind, threshold, fallback) >= (sint16)threshold;
}

static uint32 objects_get_pickup_heading(OBJECT *node)
{
    if (node->pickup.region == 0xFFFF)
        return node->pickup.mesh->rot.axis[1];
    uint32 dir = ground_get_tile(node->pickup.region)->region;
    return ground_get_region_heading(dir) - 512 + objects_get_pickup_definition(node->pickup.kind)->yaw & 4095;
}

static void objects_wrap_pickup_angles(MESH *mesh)
{
    uint32 x = mesh->rot.axis[0], z = mesh->rot.axis[2];
    mesh->rot.axis[0] = x & 4095;
    mesh->rot.axis[2] = z & 4095;
    mesh->rot.axis[1] &= 4095;
}

static uint32 objects_update_pickup(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x8003405C, "SLES_007.30");
    MESH *mesh = node->pickup.mesh;
    uint32 result;
    GEOMETRY_VERTEX angles;
    uint32 effect_pos[4], i, x, z, retain;
    /* Skipped drawing retains the pickup radius when no player is active */
    collision_measure_player_distances(mesh->pos.axis, &nearby);
    if (!node->pickup.landed)
    {
        audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
        audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
        models_bind_mesh_model(objects_get_pickup_definition(node->pickup.kind)->airborne, mesh);
        switch ((uint32)node->pickup.kind)
        {
            case 0:
                mesh->rot.axis[1] += 200;
                mesh->rot.axis[0] += 100;
                break;
            case 1:
            case 7:
            case 8:
                mesh->rot.axis[1] += 400;
                break;
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 14:
            case 16:
            case 18:
            case 19:
            case 20:
                mesh->rot.axis[1] += 200;
                break;
            case 11:
            case 12:
            case 13:
            case 15:
            case 17:
                mesh->rot.axis[1] = objects_get_pickup_heading(node);
                mesh->rot.axis[2] += 400;
                break;
            default:
                mesh->rot.axis[1] = objects_get_pickup_heading(node);
                break;
        }
        x = mesh->pos.ux;
        z = mesh->pos.uz;
        objects_wrap_pickup_angles(mesh);
        result = ground_get_height(x, z, &node->pickup.region);
        node->pickup.floor = result;
        collision_apply_gravity(&node->pickup.fall, mesh->pos.axis, result, 1);
        geometry_approach_pos(mesh->pos.axis, node->pickup.target.axis, 8, 0);
        if (node->pickup.region != 0xFFFF && ground_constrain_to_path(node->pickup.region, mesh->pos.axis))
        {
            node->pickup.target.ux = mesh->pos.ux;
            node->pickup.target.uz = mesh->pos.uz;
        }
        angles.axis[1] = (uint16)objects_get_pickup_heading(node);
        billboards_align_ground_shadow(mesh->pos.axis, objects_get_pickup_definition(node->pickup.kind)->size, &angles, node->pickup.region, node->pickup.shadow);
        if (node->pickup.fall.landed)
        {
            mesh->rot.axis[1] = angles.axis[1];
            mesh->rot.axis[0] = angles.axis[0];
            mesh->rot.axis[2] = angles.axis[2];
            models_bind_mesh_model(objects_get_pickup_definition(node->pickup.kind)->landed, mesh);
            retain = node->pickup.count;
            node->pickup.landed = 1;
            if (!retain)
                goto destroy;
        }
    }
    else if (node->pickup.landed == 1)
    {
        if ((uint32)node->pickup.kind >= 11 && (uint32)node->pickup.kind < 19)
            game_progress.weapon_timer = 0;
        else if ((uint32)node->pickup.kind == 20)
            mesh->rot.axis[1] += 200;
        objects_wrap_pickup_angles(mesh);
        if ((uint16)objects_mark_pickup_range(mesh->pos.axis, &nearby, 1600, 2))
        {
            if ((game_frame.number & 31) < 16)
            {
                for (i = 0; i < 4; ++i)
                {
                    effect_pos[i] = mesh->pos.axis[i];
                }
                effect_pos[1] += 32 * (game_frame.number & 31) - 1774;
                display_draw_depth_spr(effect_pos, 192, 0, 40000, 128);
            }
            if ((uint16)objects_check_pickup(node, &nearby, 1600))
            {
                uint32 channel, volume;
                audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
                audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
                channel = (uint16)audio_find_sound_voice();
                volume = (uint16)audio_attenuate_volume(16000);
                audio_queue_sound(1, channel, 22, 3000, volume, (uint16)sound_pan);
                goto destroy;
            }
        }
        if (node->pickup.kind != 20)
            node->pickup.timer -= 1;
        if (!node->pickup.timer)
            goto destroy;
    }
    if (nearby.distance[nearby.nearest] < 3000)
        camera_add_target(mesh->pos.ux, mesh->pos.uz, node->pickup.floor, node->pickup.floor, 0);
    if (nearby.distance[nearby.nearest] < 6000)
        effects_add_radar_marker(mesh->pos.axis, 2);
    if (node->pickup.timer >= 51 || node->pickup.timer & 1)
    {
        billboards_draw_model_shadow(node->pickup.shadow);
        if (node->pickup.timer & 31)
        {
            lighting_set_ground_light(node->pickup.region);
            mesh_render_draw_vertex_lit(mesh);
        }
        else
            mesh_render_draw_flash(mesh, 196, 196, 196);
    }
    if (node->pickup.region == 0xFFFF)
        return 0;
    result = (uint16)objects_is_outside_region_range(node->pickup.region, 15, 0);
    if (!result)
        return result;
    mesh = node->pickup.mesh;
destroy:
    models_release_mesh(mesh);
    return objects_recycle(node);
}

const PICKUP_DEFINITION *objects_get_pickup_definition(uint16 kind)
{
    static const PICKUP_DEFINITION definitions[21] = {
        {0,  0,  1000, 0   },
        {1,  1,  600,  0   },
        {2,  2,  800,  -128},
        {3,  3,  800,  2048},
        {4,  4,  800,  256 },
        {5,  5,  800,  0   },
        {6,  6,  800,  0   },
        {8,  7,  1000, 0   },
        {10, 9,  1000, 0   },
        {11, 11, 800,  0   },
        {12, 12, 800,  0   },
        {14, 13, 800,  0   },
        {16, 15, 800,  0   },
        {18, 17, 800,  0   },
        {19, 19, 800,  0   },
        {21, 20, 800,  0   },
        {22, 22, 800,  3300},
        {24, 23, 800,  0   },
        {25, 25, 800,  -700},
        {26, 26, 800,  0   },
        {27, 27, 800,  0   },
    };
    if (kind >= 21)
        abort();
    return &definitions[kind];
}

uint32 objects_spawn_pickup(const uint32 *pos, const uint32 *target, uint32 model, uint32 count)
{
    FUNCTION_MARKER(0x800233BC, "SLES_007.30");
    OBJECT *node = objects_allocate_priority();
    MESH *mesh;
    uint32 words[4], i;
    if (!node)
        return 6;
    node->kind = 6;
    mesh = models_create_mesh();
    node->pickup.mesh = mesh;
    models_set_mesh_rot_order(mesh, 1);
    node->pickup.timer = 1000;
    node->pickup.region = 0xFFFF;
    node->pickup.fall.vel = -2000;
    node->pickup.landed = 0;
    node->pickup.kind = model;
    node->pickup.fall.gravity = 100;
    node->pickup.fall.landed = 0;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        mesh->pos.axis[i] = words[i];
    }
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    mesh->rot.axis[1] = 0;
    for (i = 0; i < 4; ++i)
    {
        words[i] = target[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->pickup.target.axis[i] = words[i];
    }
    node->pickup.count = count;
    return words[0];
}

static uint32 objects_mark_pickup_range(const uint32 *pos, const PROXIMITY *distances, uint32 threshold, uint32 flags)
{
    FUNCTION_MARKER(0x800324A0, "SLES_007.30");
    uint32 idx, result = 0;
    for (idx = 0; idx < 2; ++idx)
    {
        PLAYER *player = &players[idx];
        uint32 distance, heading;
        if (!player->active)
            continue;
        distance = distances->distance[idx];
        if ((sint32)distance >= (sint32)threshold)
            continue;
        heading = geometry_get_heading_from_delta(pos[0] - player->pos.ux, pos[2] - player->pos.uz, distance);
        geometry_get_signed_angle(((sint16)(player->rot.axis[1] - heading)));
        result |= 1;
        player->interaction |= flags;
    }
    return result;
}

OBJECT *objects_first(void)
{
    return first_active;
}

OBJECT *objects_staging(void)
{
    return pools[objects == pools[0]];
}

void objects_install(uint32 count)
{
    objects = objects_staging();
    active_count = (uint16)count;
    first_active = count ? objects : NULL;
    first_free = count < 80 ? objects + count : NULL;
    for (uint32 i = 0; i < 80; ++i)
    {
        objects[i].prev = i && i < count ? objects + i - 1 : NULL;
        objects[i].next = i + 1 == count || i == 79 ? NULL : objects + i + 1;
    }
}
