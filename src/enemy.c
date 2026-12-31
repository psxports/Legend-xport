#include "enemy.h"
#include "hd.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "controls.h"
#include "display.h"
#include "effects.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "player.h"
#include "projectiles.h"
#include "stage_script.h"
#include "startup.h"

#include <stdlib.h>

static uint32 enemy_defer_spawn(uint32 region, uint32 pos, uint32 kind, uint32 strength, uint32 id);

static uint32 enemy_select_target(ENEMY *actor, const PROXIMITY *rec)
{
    FUNCTION_MARKER(0x800591A4, "SLES_007.30");
    PLAYER *target = actor->target;
    uint32 result;
    if (target)
    {
        if (target->active)
            goto active;
    }
    target = &players[rec->nearest];
    actor->target = target;
    result = target->active;
    if (result)
    {
    active:
        result = target->active - 1;
        object_targets.player = result;
    }
    else
        object_targets.player = 0;
    return result;
}

static uint32 enemy_turn_angle(uint32 cur, uint32 target)
{
    FUNCTION_MARKER(0x80059224, "SLES_007.30");
    sint32 delta = (sint16)geometry_get_signed_angle((sint16)(target - cur));
    sint32 step = delta >> 2;
    if (!step && delta)
        step = delta < 0 ? -1 : 1;
    return cur + step & 0xFFF;
}

uint32 enemy_turn_to_target(ENEMY *actor, const PROXIMITY *rec, uint32 turn)
{
    FUNCTION_MARKER(0x80059288, "SLES_007.30");
    PLAYER *target;
    MESH *model;
    uint32 slot, target_x, target_z, model_x, model_z, result;
    target = actor->target;
    model = actor->skeleton->root;
    slot = target->active;
    target_x = target->pos.ux;
    target_z = target->pos.uz;
    slot = slot ? (uint16)(slot - 1) : rec->nearest;
    model_x = model->pos.ux;
    model_z = model->pos.uz;
    if (slot >= 2)
        abort();
    result = geometry_get_heading_from_delta(target_x - model_x, target_z - model_z, rec->distance[slot]);
    object_targets.heading = result;
    if ((uint16)turn)
    {
        result = enemy_turn_angle((sint16)model->rot.axis[1], (sint16)result);
        model->rot.axis[1] = result;
    }
    return result;
}

static uint32 enemy_get_approach_speed(ENEMY *actor, uint32 speed)
{
    FUNCTION_MARKER(0x80059830, "SLES_007.30");
    MESH *model = actor->skeleton->root;
    uint32 dx, dz;
    sint32 distance;
    dx = object_targets.approach[0] - model->pos.ux;
    dz = object_targets.approach[2] - model->pos.uz;
    distance = SquareRoot0(dx * dx + dz * dz);
    if (distance < 256)
        speed -= (sint32)speed >> 4;
    if (distance >= 769)
        speed += (sint32)speed >> 2;
    return speed;
}

static uint32 enemy_check_response(ENEMY *actor, const PROXIMITY *rec)
{
    FUNCTION_MARKER(0x800599FC, "SLES_007.30");
    PLAYER *target;
    uint32 threshold = 95 - 40 * ((sint16)game_options.difficulty);
    sint32 delta, limit;
    if (actor->pressure >= 151 && actor->behavior->flags & 1)
    {
        target = actor->target;
        if (target->active && target->attacking)
            return 1;
    }
    if ((uint8)game_frame.number >= 80 || !(actor->behavior->flags & 1))
        return 0;
    target = actor->target;
    if (!target->active || !target->attacking || rec->distance[(uint32)target->active - 1] >= 6000)
        return 0;
    delta = (sint16)geometry_get_signed_angle((sint16)(target->rot.axis[1] - (uint32)actor->skeleton->root->rot.axis[1]));
    if (delta < 0)
        delta = -delta;
    if (delta < 513)
        return 0;
    limit = (sint16)(threshold * stage_events.enemy_scale);
    limit /= 64;
    return limit < (sint32)(startup_next_random() & 127);
}

static void enemy_calculate_approach_point(const PLAYER *target, uint32 dir, uint32 distance, uint32 *vector)
{
    uint32 z;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)(dir << 9);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    vector[0] = 0;
    vector[1] = 0;
    vector[2] = distance;
    geometry_rotate_long_vector(&geometry_workspace.matrix, vector, vector);
    z = vector[2];
    vector[0] += target->pos.ux;
    vector[2] = z + target->pos.uz;
}

static uint32 enemy_is_valid_approach_point(uint32 *vector, uint16 *tile)
{
    uint32 idx, valid;
    ground_get_height(vector[0], vector[2], tile);
    idx = *tile;
    if (idx == 0xFFFF)
        return 0;
    const GROUND_TILE *entry = ground_get_tile(idx);
    valid = (uint32)entry->type - 1 >= 2;
    if (((sint16)stage_events.first_region) >= entry->region || entry->region >= (sint16)stage_events.last_region)
        return 0;
    return valid;
}

static uint32 enemy_choose_approach_point(ENEMY *actor, uint32 distance)
{
    FUNCTION_MARKER(0x80059318, "SLES_007.30");
    uint32 angle = object_targets.heading + 2048;
    MESH *model = actor->skeleton->root;
    uint32 base = ((angle & 0xFFF) >> 9) + ((angle & 511) >= 256) & 7, chosen = base;
    PLAYER *target = actor->target;
    if (target->active > 2)
        abort();
    uint32 mask = object_targets.sectors[target->active], other, count = 0, valid, result;
    uint32 vector_data[3];
    uint16 tile_data[4];
    uint32 *vector = vector_data;
    tile_data[0] = 0xFFFF;
    if (base < 5)
    {
        if (!(mask & 0xF0) && mask & 15)
            chosen = 6;
    }
    else if (!(mask & 15) && mask & 0xF0)
        base = 2;
    mask = object_targets.sectors[target->active];
    while (mask >> chosen & 1)
    {
        chosen = chosen + 1 & 7;
    }
    other = chosen + 1 & 7;
    do
    {
        enemy_calculate_approach_point(target, chosen, distance, vector);
        valid = enemy_is_valid_approach_point(vector, tile_data);
        if (!valid)
        {
            chosen = chosen - 1 & 7;
            enemy_calculate_approach_point(target, other, distance, vector);
            valid = enemy_is_valid_approach_point(vector, tile_data);
            if (valid)
                chosen = other;
            else
                other = other + 1 & 7;
        }
        ++count;
        if (count == 8)
        {
            count = 0;
            distance = (sint32)distance / 2;
        }
    } while (!valid && count < 8);
    object_targets.sectors[target->active] |= 1 << chosen;
    if (chosen != base)
    {
        if (base < chosen && chosen - base < 4 || base >= chosen && base - chosen >= 4)
            ++base;
        else
            --base;
        enemy_calculate_approach_point(target, base & 7, distance, vector);
    }
    object_targets.approach[0] = vector_data[0];
    object_targets.approach[1] = vector_data[1];
    object_targets.approach[2] = vector_data[2];
    /* The fourth original word is unused target padding */
    vector_data[0] -= model->pos.ux;
    vector_data[2] -= model->pos.uz;
    result = geometry_get_vector_len_xz(vector_data[0], vector_data[2]);
    object_targets.distance = result;
    result = geometry_get_heading_from_delta(vector_data[0], vector_data[2], result);
    object_targets.bearing = result;
    return result;
}

static uint32 enemy_decay_pressure(ENEMY *actor)
{
    FUNCTION_MARKER(0x80041160, "SLES_007.30");
    uint32 result = game_frame.number & 3;
    if (!result)
    {
        result = actor->pressure;
        if (result)
        {
            --result;
            actor->pressure = result;
        }
    }
    return result;
}

uint32 enemy_set_state(ENEMY *actor, uint32 state)
{
    FUNCTION_MARKER(0x8005915C, "SLES_007.30");
    uint16 idx = (uint16)(2 * state) / 2;
    if (idx >= 39)
        abort();
    const ENEMY_ACTION *desc = &actor->actions[idx];
    actor->state = state;
    actor->action = desc->action;
    return models_start_anim(&actor->anim, desc->clip);
}

static uint32 enemy_choose_attack(ENEMY *actor)
{
    FUNCTION_MARKER(0x800598CC, "SLES_007.30");
    const ENEMY_BEHAVIOR *table = actor->behavior;
    uint32 count = (table->flags & 128) ? 6 : 4;
    uint32 choice, result = actor->pressure < 150;
    if (!result)
        choice = table->preferred;
    else
    {
        choice = count * (startup_next_random() & 127) / 127;
        if (choice >= count)
            choice = count - 1;
        result = choice;
        if (choice == actor->choice)
        {
            result = ++choice;
            if (choice == count)
                choice = 0;
        }
    }
    actor->choice = choice;
    return result;
}

static uint32 enemy_idle(ENEMY *actor)
{
    FUNCTION_MARKER(0x800599B4, "SLES_007.30");
    enemy_set_state(actor, 0);
    actor->timer = (startup_next_random() & 127) + 16;
    return enemy_choose_attack(actor);
}

static uint32 enemy_get_front_grab_mask(ENEMY *actor, const PROXIMITY *rec, uint32 maximum_distance)
{
    FUNCTION_MARKER(0x80040ABC, "SLES_007.30");
    MESH *model = actor->skeleton->root;
    uint32 flags = 0, i;
    if (!(actor->behavior->flags & 16) || !actor->fall.landed)
        return 0;
    for (i = 0; i < 2; ++i)
    {
        PLAYER *player = &players[i];
        uint32 heading;
        sint32 delta, opposite;
        uint32 distance;
        if (!player->active)
            continue;
        distance = rec->distance[i];
        if ((sint32)distance >= (sint32)maximum_distance)
            continue;
        heading = geometry_get_heading_from_delta(player->pos.ux - model->pos.ux, player->pos.uz - model->pos.uz, distance);
        delta = (sint16)geometry_get_signed_angle(((sint16)(heading - model->rot.axis[1])));
        if (delta < 0)
            delta = -delta;
        opposite = (sint16)geometry_get_signed_angle(((sint16)(heading - (player->rot.axis[1] - 2048))));
        if (opposite < 0)
            opposite = -opposite;
        if ((sint16)delta < 768 && (sint16)opposite < 768)
        {
            flags |= 1u << i;
            player->interaction |= 8;
        }
    }
    return (uint16)flags;
}

static uint32 enemy_get_back_grab_mask(ENEMY *actor, const PROXIMITY *rec, uint32 limit)
{
    FUNCTION_MARKER(0x80040E0C, "SLES_007.30");
    MESH *mesh = actor->skeleton->root;
    PLAYER *player;
    uint32 result = 0, i, distance, angle;
    sint32 first, second;
    if (!(actor->behavior->flags & 16) || !actor->fall.landed)
        return 0;
    for (i = 0; i < 2; ++i)
    {
        player = &players[i];
        if (!player->active)
            continue;
        distance = rec->distance[i];
        if ((sint32)distance >= (sint32)limit)
            continue;
        angle = geometry_get_heading_from_delta(player->pos.ux - mesh->pos.ux, player->pos.uz - mesh->pos.uz, distance);
        first = (sint16)geometry_get_signed_angle(((sint16)(angle - (mesh->rot.axis[1] - 2048))));
        second = (sint16)geometry_get_signed_angle(((sint16)(angle - (player->rot.axis[1] - 2048))));
        if (first < 0)
            first = -first;
        if (second < 0)
            second = -second;
        if ((sint16)first < 768 && (sint16)second < 768)
        {
            result |= 1u << i;
            player->interaction |= 16;
        }
    }
    return result;
}

static uint32 enemy_process_attack(ENEMY *actor, MESH *mesh)
{
    FUNCTION_MARKER(0x8003FDCC, "SLES_007.30");
    uint32 i, part, val, result, mode, angle, flags;
    MESH *bone;
    val = actor->anim.effect;
    if (val)
    {
        effects_spawn_impact_dust(mesh, val);
        actor->anim.effect = 0;
    }
    if (actor->anim.impulse)
    {
        actor->slide.axis[0] = 0;
        angle = mesh->rot.axis[1];
        actor->slide_speed = actor->anim.impulse;
        actor->slide.axis[2] = 0;
        actor->anim.impulse = 0;
        actor->slide.axis[1] = angle;
    }
    if (actor->anim.damage)
    {
        actor->attack->count = 0;
        val = actor->anim.hit_flags;
        angle = 16 * actor->anim.hit_angle;
        actor->attack->damage = actor->anim.damage;
        angle += mesh->rot.axis[1];
        actor->attack->heading = angle;
        actor->attack->attacker = 0xFFFF;
        actor->attack->strength = 80;
        for (i = 0; i < 4; ++i)
        {
            part = actor->anim.hit[i];
            if (part)
                collision_add_col_mesh(actor->attack, models_get_skeleton_bone(actor->skeleton, part), val & 255);
        }
        collision_register_attack(actor->attack);
    }
    result = actor->anim.launch;
    if (!result)
        return result;
    val = actor->kind;
    actor->anim.launch = 0;
    switch (val)
    {
        case 7:
            angle = mesh->rot.axis[1] + actor->anim.dir & 4095;
            bone = models_get_skeleton_bone(actor->skeleton, actor->anim.origin);
            projectiles_spawn_mesh(39, 109, 738, 218, angle, 200, 8, actor->attack, actor->defense->identity, 4, 80, 1, bone, actor->anim.lifetime, 0);
            return projectiles_play_launch();
        case 12:
            for (i = 0; i < 4; ++i)
            {
                projectiles_spawn_falling_rock(mesh, actor->defense->identity);
            }
            return 0;
        case 19:
            mode = actor->anim.variant;
            flags = actor->anim.projectile_damage;
            if (mode < 4)
            {
                angle = mesh->rot.axis[1] + actor->anim.dir & 4095;
                bone = models_get_skeleton_bone(actor->skeleton, actor->anim.origin);
                if (mode < 2)
                    projectiles_spawn_homing(bone->pos.axis, angle, mode, 0, actor->attack, actor->defense->identity, flags | (mode == 0 ? 0x4000 : 0), actor->anim.projectile_flags);
                else if (mode == 2)
                    projectiles_spawn_ground_burst(bone->pos.axis, angle, flags, 5, actor->attack, actor->defense->identity);
                else if (mode == 3)
                    projectiles_spawn_enemy_arc(bone, angle, flags, actor->attack, actor->defense->identity, 52);
            }
            return projectiles_play_magic_launch();
        case 20:
            mode = actor->anim.variant;
            if (!mode)
            {
                angle = mesh->rot.axis[1] + actor->anim.dir & 4095;
                bone = models_get_skeleton_bone(actor->skeleton, actor->anim.origin);
                return projectiles_spawn_flame_jet(bone, angle, actor->anim.projectile_damage, actor->attack, actor->defense->identity, &actor->state);
            }
            if (mode == 1)
            {
                for (i = 0; i < 2; ++i)
                {
                    projectiles_spawn_falling_assembly(mesh, actor->defense->identity);
                }
                return 0;
            }
            return 1;
        case 26:
            mode = actor->anim.variant;
            flags = actor->anim.projectile_damage;
            if (mode < 3)
            {
                angle = mesh->rot.axis[1] + actor->anim.dir & 4095;
                bone = models_get_skeleton_bone(actor->skeleton, actor->anim.origin);
                if (!mode)
                    projectiles_spawn_enemy_arc(bone, angle, flags, actor->attack, actor->defense->identity, 63);
                else if (mode == 1 || mode == 2)
                    projectiles_spawn_homing(bone->pos.axis, angle, mode == 1 ? 1 : 0, 0, actor->attack, actor->defense->identity, flags | (mode == 2 ? 0x4000 : 0), actor->anim.projectile_flags);
            }
            return projectiles_play_magic_launch();
        default:
            return 0;
    }
}

static void enemy_release_grab(ENEMY *actor)
{
    FUNCTION_MARKER(0x8003F7F4, "SLES_007.30");
    PLAYER *result = actor->holder;
    if (result)
    {
        result->holding = 0;
        actor->holder = 0;
    }
}

static uint32 enemy_face_special_player(ENEMY *actor, MESH *mesh)
{
    FUNCTION_MARKER(0x80040748, "SLES_007.30");
    PLAYER *player = &players[stage_events.special_player];
    uint32 x = player->pos.ux, z = player->pos.uz, distance, result;

    distance = geometry_get_vector_len_xz(x - mesh->pos.ux, z - mesh->pos.uz);
    result = geometry_get_heading_from_delta(x - mesh->pos.ux, z - mesh->pos.uz, distance);
    mesh->rot.axis[1] = result;
    return result;
}

static uint32 enemy_knock_down(MESH *mesh, ENEMY *actor, uint32 scale)
{
    FUNCTION_MARKER(0x8003FD5C, "SLES_007.30");
    sint32 mag = (sint16)scale;
    uint32 angle, state;
    if (mag < 0)
        mag = -mag;
    angle = actor->defense->heading;
    if (mag >= 1024)
    {
        angle = angle - 2048 & 4095;
        state = 14;
    }
    else
        state = 13;
    mesh->rot.axis[1] = angle;
    return enemy_set_state(actor, state);
}

static uint32 enemy_take_hit(MESH *mesh, ENEMY *actor, uint32 scale)
{
    FUNCTION_MARKER(0x8003FCC4, "SLES_007.30");
    audio_play_enemy_hurt(actor->anim.bank);
    return enemy_knock_down(mesh, actor, scale);
}

static void enemy_scatter_spr_fragments(ENEMY *actor)
{
    FUNCTION_MARKER(0x80040658, "SLES_007.30");
    const uint32 *mesh = actor->skeleton->root[1].pos.axis;
    effects_spawn_spr_fragment(mesh, 187);
    effects_spawn_spr_fragment(mesh, 188);
    effects_spawn_spr_fragment(mesh, 189);
    effects_spawn_spr_fragment(mesh, 187);
}

static uint32 enemy_apply_special_attack(ENEMY *actor)
{
    FUNCTION_MARKER(0x800407D8, "SLES_007.30");
    MESH *mesh;
    uint32 input, result;
    enemy_release_grab(actor);
    mesh = actor->skeleton->root;
    input = actor->behavior->flags;
    actor->defense->mask = 0;
    if (input & 128)
    {
        result = stage_events.boss_phase;
        if (!result)
            return result;
    }
    result = (uint32)stage_events.special_kind < 2;
    if ((uint32)stage_events.special_kind == 1)
    {
        result = actor->health;
        if (!result)
            return result;
        enemy_face_special_player(actor, mesh);
        actor->fire_timer = 60;
        actor->health = (uint32)actor->health < 17 ? 0 : (uint32)actor->health - 16;
        actor->defense->heading = mesh->rot.axis[1] + 2048 & 4095;
        if (actor->health)
            return enemy_take_hit(mesh, actor, 1024);
        if (actor->behavior->flags & 128)
        {
            stage_events.impact_delay = 60;
            game_progress.final_blow_player = stage_events.special_player;
            audio_pause_music();
            audio_play_enemy_death(actor->anim.bank);
            return enemy_set_state(actor, 15);
        }
        audio_play_enemy_death(actor->anim.bank);
        return enemy_knock_down(mesh, actor, 1024);
    }
    if ((uint32)stage_events.special_kind >= 2)
    {
        result = 2;
        if ((uint32)stage_events.special_kind != 2)
            return result;
        result = input & 256;
        if (actor->health && result)
        {
            mesh->pos.uy = actor->floor;
            actor->fall.vel = 0;
            enemy_set_state(actor, 26);
            result = (startup_next_random() & 63) + 180;
            actor->timer = result;
        }
    }
    else if (!stage_events.special_kind)
    {
        result = input & 512;
        if (actor->health && result)
        {
            mesh->pos.uy = actor->floor;
            actor->fall.vel = 0;
            result = enemy_set_state(actor, 37);
            actor->timer = 0;
        }
    }
    return result;
}

uint32 enemy_play_taunt(uint32 actor)
{
    FUNCTION_MARKER(0x8003F994, "SLES_007.30");
    return audio_play_actor_sound(actor & 0xFFFF, 7);
}

uint32 enemy_release(OBJECT *node)
{
    FUNCTION_MARKER(0x8003FC28, "SLES_007.30");
    uint32 idx;
    ATTACHMENT *child;
    collision_release_contact_storage(node->enemy.body);
    collision_release_collider(node->enemy.attack);
    collision_release_collider(node->enemy.defense);
    models_release_skeleton(node->enemy.skeleton);
    stage_events.active_targets = (uint16)(stage_events.active_targets - 1);
    idx = node->enemy.slot;
    if (idx != 1024)
        enemy_queue.occupied[idx] = 0;
    child = node->enemy.model_slot;
    if (child)
        child->requested = 1024;
    return idx;
}

static uint32 enemy_scatter_bones(ENEMY *actor)
{
    FUNCTION_MARKER(0x80040314, "SLES_007.30");
    ANIMATION_BANK *bank = models_get_anim_bank(actor->anim.bank);
    uint32 count = bank->bone_count, first = bank->first_model;
    MESH *bone = actor->skeleton->root + 1;
    uint32 idx = 0, angle;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = 5;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_spr_particle(bone->pos.axis, geometry_workspace.vector.axis, 4, 6);
    while (idx < count)
    {
        angle = startup_next_random() & 4095;
        effects_spawn_debris(bone->pos.axis, first + idx, angle, bank->mode - 1, 100, 25);
        ++bone;
        idx = (uint16)(idx + 1);
    }
    return effects_play_scatter_sound();
}

static uint32 enemy_draw_burning(ENEMY *actor)
{
    FUNCTION_MARKER(0x80040428, "SLES_007.30");
    uint32 offset = 40 * actor->anim.bank;
    MESH *bone = actor->skeleton->root + 1;
    uint32 count = models_get_anim_bank(actor->anim.bank)->bone_count, idx = 0;
    if (!count)
        return offset;
    do
    {
        billboards_draw_shifted(bone->pos.axis, (game_frame.number + idx & 3) + 234, 4, 4, 1, 128);
        if (idx + 2 < count)
            bone += 2;
        idx = (uint16)(idx + 2);
    } while (idx < count);
    return idx < count;
}

static uint32 enemy_draw_envelope(ENEMY *actor)
{
    FUNCTION_MARKER(0x800404EC, "SLES_007.30");
    sint32 min_x = 1000000, max_x = -1000000, min_z = 1000000, max_z = -1000000, min_y = 1000000;
    uint32 count = models_get_anim_bank(actor->anim.bank)->bone_count;
    MESH *mesh = actor->skeleton->root;
    uint32 idx = 0, xspan, zspan, height, pos[4];
    while (idx < count)
    {
        const uint32 *bone = mesh[idx + 1].pos.axis;
        sint32 x = bone[0], y = bone[1], z = bone[2];
        if (x < min_x)
            min_x = x;
        if (max_x < x)
            max_x = x;
        if (y < min_y)
            min_y = y;
        if (z < min_z)
            min_z = z;
        if (max_z < z)
            max_z = z;
        idx = (uint16)(idx + 1);
    }
    mesh = actor->skeleton->root;
    xspan = max_x - (uint32)min_x;
    if ((sint32)xspan < 0)
        xspan = 0 - xspan;
    zspan = max_z - (uint32)min_z;
    if ((sint32)zspan < 0)
        zspan = 0 - zspan;
    height = min_y - mesh->pos.uy;
    if ((sint32)height < 0)
        height = 0 - height;
    if ((sint32)xspan < (sint32)zspan)
        xspan = zspan;
    pos[0] = mesh->pos.ux;
    pos[1] = mesh->pos.uy;
    pos[2] = mesh->pos.uz;
    pos[3] = mesh->pos.pad;
    return billboards_draw_sized(pos, 186, xspan, height, 1, 128, 2000);
}

static uint32 enemy_choose_reward(void)
{
    FUNCTION_MARKER(0x800409E8, "SLES_007.30");
    static const uint16 rewards[16] = {7, 1, 8, 3, 4, 5, 6, 7, 8, 9, 10, 19, 2, 3, 6, 9};
    static const uint16 weapons[4] = {11, 17, 15, 17};
    if (game_progress.weapon_timer < 901)
        return rewards[startup_next_random() & 15];
    return weapons[startup_next_random() & 3];
}

static uint32 enemy_drop_pickup(MESH *mesh)
{
    FUNCTION_MARKER(0x80040A50, "SLES_007.30");
    if ((startup_next_random() & 63) < 33 && game_progress.weapon_timer < 901)
        return 1;
    return objects_spawn_pickup(mesh->pos.axis, mesh->pos.axis, (uint16)enemy_choose_reward(), 24);
}

static void enemy_detach_bone(ENEMY *actor, uint32 sel)
{
    FUNCTION_MARKER(0x800411A0, "SLES_007.30");
    uint16 first = (uint16)(sel - 1), used = 1, idx, entry;
    ANIMATION_BANK *bank = models_get_anim_bank(actor->anim.bank);
    uint32 count = bank->bone_count;
    uint16 storage[128];
    MESH *bone, *removed = NULL, *cur, *parent;
    if (first >= count || count >= 128)
        abort();
    storage[0] = first;
    actor->detached = first + 1;
    actor->stump = (uint8)bank->parents[first] + 1;
    for (idx = 0; idx < count; ++idx)
    {
        uint16 found = 0, len = used;
        for (entry = 0; entry < len; ++entry)
        {
            if (bank->parents[idx] == storage[entry])
                found = 1;
        }
        if (found)
        {
            storage[used] = idx;
            ++used;
        }
    }
    bone = actor->skeleton->root + 1;
    do
    {
        uint16 found = 0;
        cur = bone->next;
        for (entry = 0; entry < used; ++entry)
        {
            parent = &actor->skeleton->root[1 + storage[entry]];
            if (cur == parent && !found)
            {
                found = 1;
                removed = cur;
            }
        }
        if (found)
            bone->next = removed->next;
        else
            bone = bone->next;
    } while (bone);
    for (entry = 1; entry < used; ++entry)
    {
        parent = actor->skeleton->root;
        parent[1 + storage[entry - 1]].next = &parent[1 + storage[entry]];
    }
    actor->skeleton->root[1 + storage[used - 1]].next = NULL;
    actor->skeleton->root[1 + first].parent = NULL;
    actor->detach_speed = -128;
}

static void enemy_frame_boss_death(ENEMY *actor)
{
    FUNCTION_MARKER(0x8004148C, "SLES_007.30");
    MESH *mesh = actor->skeleton->root;
    if ((uint32)actor->kind == 20)
        effects_start_special_camera(mesh[2].pos.axis, mesh->pos.axis, -6000, -6000, 0, 0, -848, 0, 2288);
    else if ((uint32)actor->kind == 10 || (uint32)actor->kind == 11 || (uint32)actor->kind == 12 || (uint32)actor->kind == 25 || (uint32)actor->kind == 26)
        effects_start_special_camera(mesh[2].pos.axis, mesh->pos.axis, -3522, -5142, 0, 0, -848, 0, 2288);
}

/* Per-type constants and ordered collider attachments from 80024074 */
typedef struct SPAWN_CONFIG
{
    uint32 body_height, body_radius, range, gravity, model;
    const ENEMY_ACTION *actions;
    const ENEMY_BEHAVIOR *behavior;
    uint32 count;

    struct
    {
        uint16 idx, mode;
    } bones[15];
} SPAWN_CONFIG;

static const ENEMY_ACTION standard_actions[39] = {
    {0,  1 },
    {0,  2 },
    {0,  3 },
    {0,  4 },
    {1,  5 },
    {2,  6 },
    {3,  8 },
    {4,  7 },
    {5,  9 },
    {6,  10},
    {6,  10},
    {6,  10},
    {6,  13},
    {8,  14},
    {9,  15},
    {10, 16},
    {12, 17},
    {13, 18},
    {6,  19},
    {14, 20},
    {14, 21},
    {15, 22},
    {18, 23},
    {18, 24},
    {19, 25},
    {19, 26},
    {20, 27},
    {21, 28},
    {21, 29},
    {21, 30},
    {21, 31},
    {0,  0 },
    {0,  0 },
    {17, 32},
    {22, 0 },
    {23, 33},
    {18, 0 },
    {24, 15},
    {9,  15},
};

static const ENEMY_ACTION alternate_actions[39] = {
    {25, 0 },
    {30, 5 },
    {31, 6 },
    {0,  0 },
    {26, 1 },
    {0,  0 },
    {0,  0 },
    {0,  0 },
    {0,  0 },
    {6,  9 },
    {6,  10},
    {6,  9 },
    {6,  10},
    {27, 11},
    {28, 11},
    {28, 11},
    {28, 11},
    {0,  0 },
    {0,  0 },
    {0,  0 },
    {0,  0 },
    {15, 8 },
    {18, 7 },
    {18, 3 },
    {19, 12},
    {19, 12},
    {20, 7 },
    {21, 4 },
    {21, 13},
    {21, 4 },
    {21, 13},
    {0,  0 },
    {0,  0 },
    {0,  0 },
    {22, 3 },
    {23, 2 },
    {18, 3 },
    {24, 11},
    {0,  0 },
};

static const ENEMY_ACTION boss_actions[39] = {
    {0,  1 },
    {0,  2 },
    {0,  3 },
    {0,  4 },
    {1,  5 },
    {2,  6 },
    {0,  0 },
    {0,  0 },
    {5,  7 },
    {6,  8 },
    {6,  8 },
    {6,  8 },
    {6,  11},
    {8,  12},
    {9,  30},
    {10, 31},
    {12, 13},
    {13, 14},
    {6,  15},
    {14, 16},
    {14, 17},
    {15, 18},
    {18, 19},
    {18, 20},
    {19, 21},
    {19, 22},
    {20, 23},
    {21, 24},
    {21, 25},
    {21, 26},
    {21, 27},
    {21, 28},
    {21, 29},
    {0,  0 },
    {0,  0 },
    {0,  0 },
    {18, 0 },
    {24, 30},
    {0,  0 },
};

static const ENEMY_BEHAVIOR enemy_behaviors[27] = {
    {7035, 70,  200, 3000, 2, {5000, 4500, 2750, 2400, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  150, 3000, 1, {4800, 2000, 3600, 2400, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {3963, 55,  180, 3000, 2, {4800, 2000, 3600, 2400, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  150, 3000, 2, {5800, 2000, 3600, 1900, 0, 0},       {20, 12, 12, 14, 0, 0} },
    {7035, 25,  100, 3000, 1, {4800, 1500, 1400, 2000, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  100, 3000, 2, {4800, 1500, 2000, 2200, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {2943, 25,  50,  3000, 2, {4800, 4500, 2000, 4200, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  100, 3000, 3, {7000, 6000, 6500, 2400, 0, 0},       {20, 15, 12, 10, 0, 0} },
    {770,  70,  250, 3000, 1, {6000, 3500, 3000, 3000, 0, 0},       {20, 15, 12, 10, 0, 0} },
    {770,  50,  250, 3000, 3, {7000, 2500, 7000, 2000, 0, 0},       {20, 15, 12, 10, 0, 0} },
    {427,  40,  180, 3000, 2, {4800, 4000, 2000, 2400, 3500, 2400}, {10, 8, 12, 14, 14, 14}},
    {427,  40,  180, 3000, 4, {4800, 3600, 1500, 2400, 3500, 2400}, {10, 8, 12, 14, 14, 14}},
    {427,  55,  200, 3000, 4, {6000, 4500, 3500, 3000, 4000, 4400}, {8, 8, 8, 8, 8, 8}     },
    {7035, 50,  120, 3000, 2, {4800, 1500, 4000, 3500, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  120, 3000, 2, {4800, 4000, 3000, 3600, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {523,  50,  120, 3000, 0, {4800, 4000, 3000, 2600, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  120, 3000, 3, {5000, 4000, 5500, 3600, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  120, 3000, 3, {5000, 4000, 4000, 3600, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 30,  80,  3000, 2, {4800, 4000, 2000, 3000, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 50,  120, 3000, 1, {4800, 4500, 3000, 4800, 0, 0},       {5, 4, 6, 7, 0, 0}     },
    {171,  110, 160, 5000, 3, {4300, 5000, 3000, 5000, 8000, 4000}, {4, 4, 4, 4, 4, 4}     },
    {7035, 80,  200, 3000, 1, {4000, 3500, 3000, 3500, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {6955, 70,  200, 3000, 0, {4000, 2500, 3300, 3500, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {7035, 60,  200, 3000, 0, {4000, 3500, 2500, 4000, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {6779, 80,  200, 2000, 1, {4000, 4500, 2500, 3500, 0, 0},       {10, 8, 12, 14, 0, 0}  },
    {427,  70,  200, 3000, 0, {6000, 4500, 3500, 3000, 3000, 4400}, {4, 4, 4, 4, 4, 4}     },
    {427,  55,  200, 3000, 4, {6000, 4500, 3000, 2000, 4000, 4400}, {4, 4, 4, 4, 4, 4}     },
};

static const SPAWN_CONFIG spawn_configs[27] = {
    {2000, 600,  6000, 160, 3,  standard_actions,  &enemy_behaviors[0],  11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 0 */
    {2000, 700,  6000, 160, 4,  standard_actions,  &enemy_behaviors[1],  11, {{1, 1}, {2, 1}, {3, 0}, {4, 1}, {5, 1}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 1 */
    {2000, 1000, 6000, 160, 5,  standard_actions,  &enemy_behaviors[2],  11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 2 */
    {2000, 1200, 6000, 160, 7,  standard_actions,  &enemy_behaviors[3],  11, {{1, 1}, {2, 1}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 3 */
    {2000, 800,  6000, 160, 8,  standard_actions,  &enemy_behaviors[4],  11, {{1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1}, {7, 1}, {10, 1}, {11, 1}, {12, 1}, {13, 1}}                                    }, /* Type 4 */
    {2000, 800,  7000, 160, 9,  standard_actions,  &enemy_behaviors[5],  11, {{1, 1}, {2, 1}, {3, 0}, {4, 1}, {5, 1}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 5 */
    {2000, 900,  7000, 160, 10, standard_actions,  &enemy_behaviors[6],  11, {{1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 1}, {7, 1}, {10, 2}, {11, 2}, {12, 2}, {13, 2}}                                    }, /* Type 6 */
    {2000, 900,  7000, 160, 11, standard_actions,  &enemy_behaviors[7],  11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 7 */
    {2000, 1200, 7000, 160, 12, standard_actions,  &enemy_behaviors[8],  11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {8, 0}, {9, 0}, {12, 0}, {13, 0}, {16, 0}, {17, 0}}                                    }, /* Type 8 */
    {2000, 900,  7000, 160, 13, alternate_actions, &enemy_behaviors[9],  11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {8, 0}, {9, 0}, {12, 0}, {13, 0}, {16, 0}, {17, 0}}                                    }, /* Type 9 */
    {2000, 800,  7000, 160, 26, boss_actions,      &enemy_behaviors[10], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 10 */
    {2000, 800,  7000, 160, 26, boss_actions,      &enemy_behaviors[11], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 11 */
    {2000, 1200, 9000, 160, 26, boss_actions,      &enemy_behaviors[12], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 12 */
    {2000, 600,  6000, 160, 14, standard_actions,  &enemy_behaviors[13], 11, {{1, 1}, {2, 1}, {3, 0}, {4, 1}, {5, 1}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 13 */
    {2000, 600,  6000, 160, 15, standard_actions,  &enemy_behaviors[14], 11, {{1, 1}, {2, 1}, {3, 0}, {4, 1}, {5, 1}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 14 */
    {2000, 1200, 7000, 160, 16, standard_actions,  &enemy_behaviors[15], 2,  {{1, 0}, {2, 0}}                                                                                                                }, /* Type 15 */
    {2000, 800,  6000, 160, 17, standard_actions,  &enemy_behaviors[16], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 16 */
    {2000, 800,  6000, 160, 18, standard_actions,  &enemy_behaviors[17], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 17 */
    {2000, 600,  6000, 160, 19, standard_actions,  &enemy_behaviors[18], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 18 */
    {2000, 600,  7000, 160, 20, standard_actions,  &enemy_behaviors[19], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 19 */
    {2000, 2000, 9000, 300, 26, boss_actions,      &enemy_behaviors[20], 14, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {11, 0}, {12, 0}, {13, 0}, {14, 0}, {15, 0}, {16, 0}}          }, /* Type 20 */
    {2000, 1200, 6000, 160, 22, standard_actions,  &enemy_behaviors[21], 11, {{1, 1}, {2, 1}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 21 */
    {2000, 1200, 7000, 160, 23, standard_actions,  &enemy_behaviors[22], 12, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                            }, /* Type 22 */
    {2000, 800,  6000, 160, 24, standard_actions,  &enemy_behaviors[23], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 1}, {7, 1}, {10, 0}, {11, 0}, {12, 1}, {13, 1}}                                    }, /* Type 23 */
    {2000, 700,  6000, 160, 25, standard_actions,  &enemy_behaviors[24], 11, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}}                                    }, /* Type 24 */
    {2000, 1200, 9000, 160, 26, boss_actions,      &enemy_behaviors[25], 11, {{1, 1}, {2, 1}, {3, 0}, {4, 1}, {5, 1}, {6, 1}, {7, 1}, {10, 1}, {11, 1}, {12, 1}, {13, 1}}                                    }, /* Type 25 */
    {2000, 1200, 9000, 160, 27, boss_actions,      &enemy_behaviors[26], 15, {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {10, 0}, {11, 0}, {12, 0}, {13, 0}, {16, 0}, {17, 0}, {18, 0}, {19, 0}}}, /* Type 26 */
};

ENEMY_QUEUE enemy_queue;

uint32 enemy_spawn(uint32 x, uint32 z, uint32 kind, uint32 strength, uint32 slot)
{
    FUNCTION_MARKER(0x80024074, "SLES_007.30");
    OBJECT *item;
    ENEMY *actor;
    BODY *collider;
    COLLIDER *defense;
    MESH *model;
    uint32 entry_mode, type, facing = 1024;
    uint32 state, idx, spawn_count, difficulty;
    ANIMATION_TRACK *frame_data;
    kind = (uint16)kind;
    slot = (uint16)slot;
    if (game_progress.override_strength)
        strength = 2;
    if (slot != 1024 && slot >= 16)
        abort();
    if (stage_events.active_targets == 3 || slot != 1024 && enemy_queue.occupied[slot])
        return enemy_defer_spawn(((sint16)x), ((sint16)z), kind, (uint16)strength, slot);
    item = objects_allocate();
    if (!item)
        return 0;
    actor = &item->enemy;
    spawn_count = stage_events.active_targets;
    item->kind = 13;
    stage_events.active_targets = (uint16)(spawn_count + 1);
    *actor = (ENEMY){0};
    entry_mode = kind >> 7;
    type = kind & 127;
    collider = collision_create_body();
    actor->body = collider;
    collider->flags = 0;
    actor->attack = collision_create_collider();
    defense = collision_create_collider();
    difficulty = game_options.difficulty;
    actor->defense = defense;
    defense->owner = actor->attack->identity;
    if (!difficulty)
    {
        strength = (uint16)strength >> 1;
        if (!strength)
            strength = 1;
    }
    if (players[0].active && players[1].active)
    {
        strength += (uint16)strength / 3;
        if ((uint16)strength >= 289)
            strength = 288;
    }
    actor->model_slot = 0;
    actor->retreats = 0;
    actor->detached = 0;
    if (type >= 27)
        abort();
    {
        const SPAWN_CONFIG *config = &spawn_configs[type];
        actor->body->height = config->body_height;
        actor->body->radius = config->body_radius;
        if (type == 20)
            facing = 2048;
        actor->camera_range = config->range;
        actor->fall.gravity = config->gravity;
        actor->skeleton = models_create_skeleton(config->model);
        for (idx = 0; idx < config->count; ++idx)
        {
            uint32 bone = config->bones[idx].idx;
            if (bone >= actor->skeleton->count)
                abort();
            collision_add_col_mesh(defense, &actor->skeleton->root[bone], config->bones[idx].mode);
        }
        actor->anim.bank = config->model;
        actor->actions = config->actions;
        actor->behavior = config->behavior;
        if (type == 20)
            stage_events.boss_phase = 0;
        if (type == 2 || type == 20)
            effects_spawn_slot(actor, type == 2 ? 6 : 21, 2, 0, type == 2 ? (uint32)-250 : (uint32)-290, 0);
        if (type == 10 || type == 11 || type == 12 || type == 25 || type == 26)
            stage_events.boss_phase = 0;
    }
    model = actor->skeleton->root;
    if ((sint16)x < 0)
        x = 0;
    if ((sint16)x >= ground.region_count)
        x = ground.region_count - 1;
    actor->kind = type;
    frame_data = actor->skeleton->track;
    actor->anim.trail = 0xFFFF;
    actor->fall.vel = 0;
    actor->fall.landed = 0;
    actor->slide_speed = 0;
    actor->fire_timer = 0;
    actor->max_health = strength;
    actor->health = strength;
    actor->pressure = 0;
    actor->holder = 0;
    actor->anim.track = frame_data;
    model->rot.axis[0] = 0;
    model->rot.axis[2] = 0;
    if (actor->kind == 26)
    {
        model->rot.axis[1] = 2048;
        uint32 px = enemy_queue.boss_pos.ux, py = enemy_queue.boss_pos.uy, pz = enemy_queue.boss_pos.uz;
        model->pos.ux = px;
        model->pos.uy = py;
        model->pos.uz = pz;
        model->pos.pad = enemy_queue.boss_pos.pad;
    }
    else
    {
        uint32 heading = ground_place_on(((sint16)x), ((sint16)z), model->pos.axis);
        model->rot.axis[1] = facing + heading & 4095;
    }
    actor->region = 0xFFFF;
    actor->target = 0;
    actor->timer = 0;
    actor->slot = slot;
    if (slot != 1024)
        enemy_queue.occupied[slot] = 1;
    if (entry_mode == 0)
        return enemy_idle(actor);
    if (entry_mode == 1)
        return enemy_set_state(actor, 21);
    if (entry_mode >= 2 && entry_mode <= 5)
    {
        uint32 px = model->pos.ux, py = model->pos.uy;
        uint32 pz = model->pos.uz, padding = model->pos.pad;
        actor->dst.ux = px;
        actor->dst.uy = py;
        actor->dst.uz = pz;
        actor->dst.pad = padding;
        state = entry_mode == 2 ? 34 : 35;
        if (entry_mode == 5)
            model->pos.uy -= 6000;
        else
        {
            model->pos.ux += ((sint16)enemy_queue.offset.x);
            model->pos.uy += ((sint16)enemy_queue.offset.y);
            model->pos.uz += ((sint16)enemy_queue.offset.z);
            if (entry_mode == 3)
                actor->fall.vel = -4000;
            if (entry_mode == 4)
                actor->fall.vel = -5500;
        }
        return enemy_set_state(actor, state);
    }
    return 640;
}

static uint32 enemy_defer_spawn(uint32 region, uint32 pos, uint32 kind, uint32 strength, uint32 id)
{
    FUNCTION_MARKER(0x80023E84, "SLES_007.30");
    for (uint32 idx = 0; idx < 16; ++idx)
    {
        ENEMY_REQUEST *entry = &enemy_queue.pending[idx];
        if (entry->slot != 0xFFFF)
            continue;
        entry->slot = (uint16)id;
        entry->region = (uint16)region;
        entry->pos = (uint16)pos;
        entry->kind = (uint16)kind;
        entry->strength = (uint16)strength;
        entry->offset = enemy_queue.offset;
        return entry->offset.x | (uint32)entry->offset.y << 16;
    }
    return 0;
}

uint32 enemy_retry_spawn(void)
{
    FUNCTION_MARKER(0x80026A88, "SLES_007.30");
    uint32 i, id, result;
    if (stage_events.active_targets >= 3)
        return 0;
    for (i = 0; i < 16; ++i)
    {
        ENEMY_REQUEST *item = &enemy_queue.pending[i];
        id = item->slot;
        if (id == 0xFFFF || id != 1024 && enemy_queue.occupied[id])
            continue;
        enemy_queue.offset = item->offset;
        result = enemy_spawn(((sint16)item->region), ((sint16)item->pos), item->kind, item->strength, id);
        item->slot = 0xFFFF;
        return result;
    }
    return 0;
}

static sint32 enemy_get_angle_distance(uint32 angle)
{
    sint32 distance = (sint16)geometry_get_signed_angle((sint16)angle);
    return distance < 0 ? -distance : distance;
}

static void enemy_copy_vector(uint32 *dst, const uint32 *src)
{
    uint32 x = src[0], y = src[1], z = src[2], pad = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
    dst[3] = pad;
}

void enemy_update(OBJECT *node)
{
    FUNCTION_MARKER(0x80041528, "SLES_007.30");

    PROXIMITY proximity;
    PROXIMITY *rec = &proximity;
    ENEMY *actor = &node->enemy;
    MESH *mesh = actor->skeleton->root, *target;
    const ENEMY_BEHAVIOR *table;
    COLLIDER *col;
    ATTACHMENT *child;
    uint32 state, kind, val, damage, hit_player, random, flags;
    uint32 speed, idx, old_rot[2], countdown, mask, vector[3];
    sint32 turn, distance, frame, limit, height, sel_player;
    uint16 shadow = 1, ground_effect = 1, landing_effect = 1;
    uint8 region_update = 1, obstacle_update = 1, hit_tests = 0;
    uint8 gravity_update = 1, proximity_update = 1, alternate_gravity = 0, preserve_rot = 0;

    table = actor->behavior;
    actor->flash = 0;
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    if (actor->body->moved)
        enemy_copy_vector(mesh->pos.axis, actor->body->pos.axis);
    if (stage_events.special_pending)
        enemy_apply_special_attack(actor);
    col = actor->defense;
    if (col->mask)
    {
        actor->flash = 0x7FFF;
        if (actor->state == 26)
        {
            col->damage |= 0x8000;
            enemy_scatter_spr_fragments(actor);
        }
        actor->hit_strength = actor->defense->strength;
        if (actor->visibility & 2)
        {
            actor->pressure += 10 * game_options.difficulty + 25 + ((64 - (sint16)stage_events.enemy_scale) >> 1);
            col = actor->defense;
            damage = (uint8)col->damage;
            turn = (sint16)geometry_get_signed_angle((sint16)(col->heading - mesh->rot.axis[1]));
            if ((uint32)(actor->state - 17) < 2)
                damage >>= 4;
            hit_player = actor->defense->attacker;
            if (hit_player == 0xFFFF)
            {
                damage >>= 1;
                if (!(uint16)damage)
                    damage = 1;
            }
            if (damage < actor->health)
                actor->health -= damage;
            else
                actor->health = 0;
            if (hit_player < 2 && damage)
            {
                if (!(actor->behavior->flags & 0x80))
                {
                    PLAYER *hud = &players[hit_player];
                    hud->opponent = actor->kind;
                    hud->opponent_timer = 45;
                    hud->opponent_health = actor->health;
                    hud->opponent_max = actor->max_health;
                }
                player_award_points(hit_player, 50);
            }
            if (actor->defense->damage & 0x4000 && damage)
                actor->fire_timer = 60;
            if (!actor->health)
            {
                enemy_release_grab(actor);
                audio_play_enemy_death(actor->anim.bank);
                if (actor->behavior->flags & 0x80 || (enemy_drop_pickup(mesh), (actor->behavior->flags & 0x80)))
                {
                    actor->defense->damage &= 0x7FFF;
                    actor->fall.landed = 1;
                    val = actor->defense->attacker;
                    stage_events.impact_delay = 60;
                    game_progress.final_blow_player = val;
                    audio_pause_music();
                }
                if (actor->behavior->flags & 4 && (startup_next_random() & 127) >= 64)
                {
                    enemy_scatter_bones(actor);
                    goto remove_item;
                }
                if (!actor->detached && actor->defense->contact && actor->behavior->flags & 0x1000 && !game_options.no_blood)
                {
                    switch (startup_next_random() & 7)
                    {
                        case 0:
                            enemy_detach_bone(actor, 3);
                            break;
                        case 1:
                            enemy_detach_bone(actor, 2);
                            break;
                        case 2:
                            enemy_detach_bone(actor, 4);
                            break;
                        case 3:
                            enemy_detach_bone(actor, 5);
                            break;
                    }
                }
                if (!(actor->defense->damage & 0x8000) && actor->fall.landed)
                {
                    if ((startup_next_random() & 127) < 64 && (turn < 0 ? -turn : turn) >= 1024 && actor->behavior->flags & 0x800)
                    {
                        actor->timer = 32;
                        enemy_set_state(actor, 16);
                    }
                    else
                        enemy_set_state(actor, 15);
                }
                else
                    enemy_knock_down(mesh, actor, turn);
            }
            else if (damage)
            {
                if (!(actor->defense->damage & 0x8000) && actor->fall.landed)
                {
                    audio_play_enemy_hurt(actor->anim.bank);
                    if ((turn < 0 ? -turn : turn) < 1024)
                    {
                        mesh->rot.axis[1] = actor->defense->heading & 4095;
                        enemy_set_state(actor, 12);
                        enemy_release_grab(actor);
                    }
                    else
                    {
                        mesh->rot.axis[1] = actor->defense->heading + 2048 & 4095;
                        random = startup_next_random() & 127;
                        if (random < 43)
                            enemy_set_state(actor, 9);
                        if (random - 43 < 43)
                            enemy_set_state(actor, 10);
                        if (random >= 86)
                            enemy_set_state(actor, 11);
                    }
                }
                else
                {
                    enemy_release_grab(actor);
                    enemy_take_hit(mesh, actor, turn);
                }
            }
            else
            {
                enemy_release_grab(actor);
                audio_play_block_sound();
                mesh->rot.axis[1] = actor->defense->heading + 2048 & 4095;
                enemy_set_state(actor, 18);
            }
        }
    }
    if (actor->fall.landed)
        actor->slide_speed = (sint32)actor->slide_speed < 8 ? 0 : actor->slide_speed - 8;
    col = actor->defense;
    actor->speed = 0;
    actor->visibility = 3;
    col->flags = 0;
    collision_measure_player_distances(mesh->pos.axis, rec);
    enemy_select_target(actor, rec);
    enemy_process_attack(actor, mesh);
    child = actor->model_slot;
    if (child)
    {
        if (actor->kind == 2)
        {
            child->requested = 0;
            kind = actor->state;
            if (kind >= 9 && kind < 13)
                actor->model_slot->requested = 1;
            else if (kind == 35)
                actor->model_slot->requested = 2;
        }
        if (actor->kind == 20)
        {
            actor->model_slot->requested = 2;
            kind = actor->state;
            if (kind >= 9 && kind < 13)
                actor->model_slot->requested = 1;
            else if (kind == 35)
                actor->model_slot->requested = 2;
            else if (kind == 39)
                actor->model_slot->requested = 0;
        }
    }
    kind = actor->state;
    if ((kind - 9 < 2 || kind == 11) && actor->holder && (uint32)(actor->holder->state - 45) < 2)
        actor->action = 7;
    if (actor->behavior->flags & 0x80)
    {
        val = actor->health;
        stage_events.boss_kind = (uint8)actor->kind;
        stage_events.boss_health = val;
        val = actor->max_health;
        stage_events.boss_visible |= 1;
        stage_events.boss_max = val;
    }
    state = actor->action;
    switch (state)
    {
        case 0:
            enemy_decay_pressure(actor);
            enemy_turn_to_target(actor, rec, 1);
            enemy_choose_approach_point(actor, actor->behavior->distance[actor->choice]);
            hit_tests = 1;
            turn = (sint16)geometry_get_signed_angle((sint16)(mesh->rot.axis[1] - object_targets.bearing));
            distance = turn < 0 ? -turn : turn;
            val = distance < 512 ? 0 : distance >= 1537 ? 1 : turn < 0 ? 2 : 3;
            if (actor->state != val)
                enemy_set_state(actor, val);
            table = actor->behavior;
            if (table->distance[actor->choice] + table->range < proximity.distance[(sint16)object_targets.player])
            {
                if ((startup_next_random() & 127) >= 64 && actor->behavior->flags & 2)
                {
                    val = 4;
                    goto change_state;
                }
                if (actor->behavior->flags & 0x400)
                {
                    vector[0] = object_targets.approach[0];
                    vector[1] = object_targets.approach[1];
                    vector[2] = object_targets.approach[2];
                    actor->dst.ux = vector[0];
                    actor->dst.uy = vector[1];
                    actor->dst.uz = vector[2];
                    actor->fall.vel = -2000;
                    val = 35;
                    goto change_state;
                }
            }
            if (enemy_check_response(actor, rec))
            {
                val = (startup_next_random() & 127) < 33 ? ((startup_next_random() & 127) < 64 ? 20 : 19) : 17;
                goto change_state;
            }
            if (actor->health < 12 && actor->behavior->flags & 64 && actor->retreats < 2 && proximity.distance[(sint16)object_targets.player] < 4000)
            {
                if (enemy_get_angle_distance(mesh->rot.axis[1] - actor->target->rot.axis[1]) >= 1801 && (startup_next_random() & 127) >= 65)
                {
                    enemy_set_state(actor, 33);
                    ++actor->retreats;
                    break;
                }
            }
            speed = (sint16)enemy_get_approach_speed(actor, actor->behavior->approach_speed);
            if (!geometry_approach_pos(mesh->pos.axis, object_targets.approach, speed, 512) && enemy_get_angle_distance(mesh->rot.axis[1] - object_targets.heading) < 64)
            {
                actor->timer = 0;
                val = (uint8)actor->target->vulnerable ? 36 : ((startup_next_random() & 127) < 64 ? 23 : 22);
                goto change_state;
            }
            if (--actor->timer)
                break;
            if (actor->behavior->range < proximity.distance[(sint16)object_targets.player] && actor->behavior->flags & 8)
            {
                actor->timer = 60;
                enemy_set_state(actor, 5);
                enemy_play_taunt(actor->anim.bank);
                break;
            }
            goto reset_countdown;
        case 1:
            enemy_decay_pressure(actor);
            enemy_turn_to_target(actor, rec, 1);
            actor->motion.axis[0] = 0;
            actor->motion.axis[1] = mesh->rot.axis[1];
            table = actor->behavior;
            actor->motion.axis[2] = 0;
            sel_player = (sint16)object_targets.player;
            actor->speed = table->run_speed;
            if (proximity.distance[sel_player] < actor->behavior->range)
                goto slow_idle;
            break;
        case 2:
            enemy_turn_to_target(actor, rec, 0);
            hit_tests = 1;
            if (proximity.distance[(sint16)object_targets.player] < 2500 || actor->anim.finished)
                goto idle_clear;
            break;
        case 3:
            actor->fall.landed = 0;
            mesh->rot.axis[1] = actor->holder->rot.axis[1] + 2048 & 4095;
            proximity_update = 0;
            player_get_hands_midpoint((uint32)(actor->holder - players));
            vector[0] = geometry_workspace.vector.axis[0];
            vector[1] = geometry_workspace.vector.axis[1];
            vector[2] = geometry_workspace.vector.axis[2];
            mesh->pos.ux = vector[0];
            mesh->pos.uy = vector[1];
            mesh->pos.uz = vector[2];
            mesh->pos.pad = geometry_workspace.vector.axis[3];
            mesh->pos.uy -= 128;
            obstacle_update = region_update = gravity_update = 0;
            countdown = actor->held_ticks;
            actor->held_ticks = countdown + 1;
            if (countdown >= 211 && actor->holder)
                actor->holder->holding = 0;
            if (!actor->holder->holding)
            {
                actor->holder = 0;
                actor->fall.vel = -200;
                enemy_set_state(actor, 38);
                audio_play_enemy_hurt(actor->anim.bank);
                actor->anim.frame = 7;
            }
            break;
        case 4:
            actor->fall.landed = 1;
            vector[0] = actor->holder->rot.packed[0];
            vector[1] = actor->holder->rot.packed[1];
            mesh->rot.packed[0] = vector[0];
            mesh->rot.packed[1] = vector[1];
            geometry_workspace.vertex.axis[0] = (uint16)0;
            val = actor->holder->skeleton->root[1].offset.axis[1];
            geometry_workspace.vertex.axis[2] = (uint16)800;
            geometry_workspace.vertex.axis[1] = (uint16)(val + 1700);
            geometry_rotate_short_vector(&actor->holder->skeleton->root->matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
            enemy_copy_vector(mesh->pos.axis, actor->holder->skeleton->root->pos.axis);
            mesh->pos.ux += geometry_workspace.vector.axis[0];
            mesh->pos.uy += geometry_workspace.vector.axis[1];
            mesh->pos.uz += geometry_workspace.vector.axis[2];
            proximity_update = obstacle_update = region_update = gravity_update = 0;
            preserve_rot = 1;
            countdown = actor->held_ticks;
            actor->held_ticks = countdown + 1;
            if (countdown >= 211 && actor->holder)
                actor->holder->holding = 0;
            if (!actor->holder->holding)
            {
                actor->holder = 0;
                goto idle_clear;
            }
            break;
        case 5:
            hit_tests = 1;
            if (!actor->timer || !--actor->timer)
                goto idle_clear;
            break;
        case 6:
            frame = (sint16)actor->anim.frame;
            hit_tests = 1;
            if (frame < 8)
                actor->visibility = 0;
            if (frame == 2)
            {
                actor->slide.axis[1] = mesh->rot.axis[1] + (actor->state == 12 ? 0 : 2048) & 4095;
                actor->slide_speed = actor->hit_strength;
            }
            if (actor->state == 18)
                actor->defense->flags = 1;
            if (actor->anim.finished)
                goto idle_clear;
            break;
        case 7:
            actor->visibility = 1;
            if (actor->anim.finished)
            {
                val = 7;
                goto change_state;
            }
            break;
        case 8:
        case 9:
        case 28:
            landing_effect = 0;
            frame = (sint16)actor->anim.frame;
            actor->visibility = state == 28 && !actor->health ? 0 : game_frame.number & 1;
            if (frame == 2)
                actor->timer = 0;
            limit = state == 8 ? 43 : state == 9 ? 44 : 31;
            if (frame >= (state == 28 ? 3 : 7) && frame < limit)
            {
                actor->motion.axis[0] = 0;
                actor->motion.axis[2] = 0;
                val = mesh->rot.axis[1];
                if (state == 9)
                    kind = actor->state;
                if (state == 8 || state == 28)
                    actor->speed = 100;
                actor->motion.axis[1] = val - (state == 8 ? 0 : 2048) & 4095;
                if (state == 9)
                    actor->speed = kind == 38 ? 80 : 100;
            }
            if (frame == limit)
            {
                actor->slide.packed[0] = actor->motion.packed[0];
                actor->slide.packed[1] = actor->motion.packed[1];
                actor->slide_speed = state == 8 ? 100 : 80;
            }
            if (frame == (state == 8 ? 29 : state == 9 ? 35 : 10) && !actor->fall.landed)
                actor->anim.frame = --frame;
            if (state == 9 && actor->state == 38 && !(game_frame.number & 1) && frame < 44)
            {
                actor->attack->count = 0;
                actor->attack->damage = 32770;
                val = mesh->rot.axis[1];
                actor->attack->heading = val + 2048;
                actor->attack->attacker = 0xFFFF;
                actor->attack->strength = 80;
                collision_add_col_mesh(actor->attack, &mesh[2], 0);
                collision_add_col_mesh(actor->attack, &mesh[3], 0);
                collision_register_attack(actor->attack);
            }
            if (actor->anim.finished)
            {
                val = actor->health;
                ++actor->timer;
                if (!val)
                    goto dying;
                if (actor->timer >= 11)
                {
                    val = state == 8 ? 24 : 25;
                    goto change_state;
                }
            }
            break;
        case 10:
        case 16:
            if (state == 10)
            {
                shadow = 0;
                ground_effect = 1;
                actor->visibility = game_frame.number & 1;
                if (actor->behavior->flags & 0x80 && actor->anim.frame == 3)
                    enemy_frame_boss_death(actor);
            }
            else if (actor->behavior->flags & 0x80)
                obstacle_update = 0;
            if (actor->kind == 25)
            {
                countdown = actor->anim.frame;
                if (state == 10)
                    actor->visibility = 0;
                if (state == 10)
                    stage_events.controls_enabled = 0;
                if (countdown - (state == 10 ? 101 : 161) >= (state == 10 ? 149 : 89u))
                {
                    display_set_frame_clear_color(1, 0, 0, 0);
                    stage_events.sky_bands = 6;
                    stage_events.slow_disp = 0;
                }
                else
                {
                    stage_events.slow_disp = 1;
                    if (game_frame.number & 1)
                    {
                        display_set_frame_clear_color(1, 255, state == 10 ? 128 : 255, state == 10 ? 0 : 255);
                        stage_events.sky_bands = 0xFFFF;
                    }
                    else
                    {
                        display_set_frame_clear_color(1, 0, 0, 0);
                        stage_events.sky_bands = 6;
                        game_frame.flash[1] = 128;
                        if (state == 16)
                            game_frame.flash[2] = 128;
                        game_frame.flash[0] = 128;
                        game_frame.flash_step = 64;
                    }
                    if (state == 10 && !(game_frame.number & 7))
                    {
                        geometry_workspace.vector.axis[1] = -120;
                        geometry_workspace.vector.axis[0] = 0;
                        geometry_workspace.vector.axis[2] = 0;
                        effects_spawn_colored_particle(mesh->pos.axis, geometry_workspace.vector.axis, 6, 6, 0, 128, 0);
                    }
                }
                if (state == 10 && actor->anim.frame == 105)
                {
                    stage_events.boss_phase = 2;
                    vector[0] = mesh->pos.ux;
                    vector[1] = mesh->pos.uy;
                    vector[2] = mesh->pos.uz;
                    enemy_queue.boss_pos.ux = vector[0];
                    enemy_queue.boss_pos.uy = vector[1];
                    enemy_queue.boss_pos.uz = vector[2];
                    enemy_queue.boss_pos.pad = mesh->pos.pad;
                }
            }
            if (state == 16)
            {
                enemy_decay_pressure(actor);
                hit_tests = 1;
            }
            if (actor->anim.finished)
            {
                if (state == 10)
                {
                    if (actor->kind == 26)
                    {
                        camera_end_special(0);
                        enemy_scatter_bones(actor);
                        goto remove_item;
                    }
                    actor->state = 39;
                    actor->action = 11;
                    actor->timer = 1;
                    break;
                }
                actor->target = 0;
                enemy_idle(actor);
                if (actor->behavior->flags & 0x80)
                {
                    stage_events.boss_phase = (uint16)(stage_events.boss_phase | 1);
                    camera_end_special(mesh->pos.axis);
                }
            }
            break;
        case 11:
            shadow = ground_effect = proximity_update = 0;
            actor->visibility = game_frame.number & 1;
            val = actor->timer + 1;
            actor->timer = val;
            if (!(val & 1))
                break;
            countdown = actor->timer >> 3;
            if (countdown >= 9)
                countdown = 8;
            actor->flash = 2 * (8 - countdown);
            if (actor->flash)
                break;
            if (actor->behavior->flags & 0x80 && actor->kind != 25)
                camera_end_special(0);
            goto remove_item;
        case 12:
            actor->timer -= 1u;
            actor->visibility = game_frame.number & 1;
            if (!actor->timer)
            {
                val = 14;
                goto change_state;
            }
            break;
        case 13:
            actor->defense->flags = 1;
            enemy_turn_to_target(actor, rec, 1);
            if (!actor->anim.finished)
                break;
            actor->target = 0;
            enemy_idle(actor);
            if (actor->pressure >= 151)
            {
                val = actor->choice + 27;
                goto change_state;
            }
            break;
        case 14:
            flags = game_frame.number & 1;
            actor->defense->flags = 1;
            actor->visibility = flags;
            enemy_turn_to_target(actor, rec, 1);
            actor->motion.axis[0] = 0;
            actor->motion.axis[2] = 0;
            val = mesh->rot.axis[1];
            actor->motion.axis[1] = val;
            actor->motion.axis[1] = val + ((uint32)actor->state == 19 ? -1024 : 1024);
            actor->speed = 160;
            if (actor->anim.finished)
            {
                actor->slide.packed[0] = actor->motion.packed[0];
                actor->slide.packed[1] = actor->motion.packed[1];
                actor->slide_speed = 120;
                actor->target = 0;
                enemy_idle(actor);
                if (actor->pressure >= 151)
                {
                    val = actor->choice + 27;
                    goto change_state;
                }
            }
            break;
        case 15:
            enemy_decay_pressure(actor);
            if ((sint16)actor->anim.frame == 39)
                actor->anim.frame = 0;
            if (actor->kind != 26)
            {
                if (actor->region == 0xFFFF)
                    break;
                distance = (sint16)(actor->target->region - ground_get_tile(actor->region)->region);
                if ((distance < 0 ? -distance : distance) >= 4)
                    break;
            }
            if (actor->behavior->flags & 0x80)
            {
                obstacle_update = 0;
                if (actor->anim.frame != 38)
                    break;
                kind = actor->kind;
                actor->state = 40;
                actor->action = 16;
                switch (kind)
                {
                    case 10:
                        effects_start_special_camera(mesh->pos.axis, mesh->pos.axis, -3522, -1878, 0, 0, -2624, 0, 2288);
                        val = 16;
                        break;
                    case 11:
                        effects_start_special_camera(mesh->pos.axis, mesh->pos.axis, -3570, -3302, 0, 0, -2768, 0, 2417);
                        val = 17;
                        break;
                    case 12:
                        effects_start_special_camera(mesh->pos.axis, mesh->pos.axis, -3570, -230, 0, 0, -3152, 0, (sint16)mesh->rot.axis[1]);
                        val = 18;
                        break;
                    case 20:
                        effects_start_special_camera(mesh->pos.axis, mesh[19].pos.axis, -8530, -678, 0, 0, 688, 0, 2865);
                        val = 19;
                        break;
                    case 25:
                        effects_start_special_camera(mesh->pos.axis, mesh[1].pos.axis, -3570, -2614, 0, 0, -400, 0, 2241);
                        val = 20;
                        break;
                    case 26:
                        effects_start_special_camera(mesh->pos.axis, mesh[1].pos.axis, -4354, -4006, 0, 0, -400, 0, 2241);
                        val = 21;
                        break;
                    default:
                        goto frame_tail;
                }
                audio_play_music(val, 230, 1);
            }
            else
            {
                actor->state = 40;
                actor->action = 16;
            }
            break;
        case 17:
            enemy_turn_to_target(actor, rec, 1);
            hit_tests = 1;
            if (!actor->anim.finished)
                break;
            if ((startup_next_random() & 127) >= 101)
                goto idle_clear;
            val = (startup_next_random() & 127) < 64 ? 20 : 19;
            goto change_state;
        case 18:
            hit_tests = 1;
            frame = (sint16)actor->anim.frame;
            if ((uint32)actor->state == 22 && frame == 2)
                audio_play_enemy_ready(actor->anim.bank);
            if (actor->state == 23 && frame == 2)
                audio_play_enemy_windup(actor->anim.bank);
            enemy_turn_to_target(actor, rec, 0);
            if (enemy_get_angle_distance(mesh->rot.axis[1] - object_targets.heading) >= 257)
                goto idle_clear;
            if (actor->target->vulnerable)
            {
                ++actor->timer;
                limit = (uint16)(actor->behavior->delay[actor->choice] - game_options.difficulty);
                if ((sint16)enemy_get_angle_distance(mesh->rot.axis[1] - actor->target->rot.axis[1]) < 1024)
                    limit *= 5;
                limit = (uint16)((uint16)(limit + 10 * (stage_events.active_targets - 1)) * (sint16)stage_events.enemy_scale) >> 6;
                if (actor->timer >= (uint32)limit)
                {
                    val = actor->choice + 27;
                    goto change_state;
                }
            }
            else
            {
                actor->timer = 0;
                if (actor->state == 36 && !stage_events.player_protected)
                {
                    val = (startup_next_random() & 127) < 64 ? 23 : 22;
                    goto change_state;
                }
            }
            break;
        case 19:
            hit_tests = 1;
            if (enemy_check_response(actor, rec))
            {
                val = (startup_next_random() & 127) < 65 ? ((startup_next_random() & 127) < 64 ? 20 : 19) : 17;
                goto change_state;
            }
            if (!actor->anim.finished)
                break;
            if (actor->health < 16 && (startup_next_random() & 127) >= 64 && actor->behavior->flags & 32)
            {
                enemy_set_state(actor, 8);
                actor->timer = 120;
                break;
            }
            goto idle_clear;
        case 20:
            enemy_draw_envelope(actor);
            countdown = --actor->timer;
            if (countdown < 90)
            {
                if (!(countdown & (countdown < 20 ? 1 : countdown < 40 ? 3 : countdown < 60 ? 7 : countdown < 80 ? 15 : 31)))
                    actor->flash = 0x7FFF;
            }
            if (actor->timer)
                break;
            enemy_scatter_spr_fragments(actor);
            goto idle_clear;
        case 21:
            frame = (sint16)actor->anim.frame;
            if (actor->behavior->flags & 0x80 && actor->choice >= 4 && frame < 60)
                actor->visibility = !(game_frame.number & 3);
            if (actor->pressure < 151 || stage_events.player_protected)
            {
                if (frame < 20 && enemy_check_response(actor, rec))
                {
                    val = (startup_next_random() & 127) < 65 ? ((startup_next_random() & 127) < 64 ? 20 : 19) : 17;
                    goto change_state;
                }
            }
            else
            {
                if (frame < 40)
                    actor->visibility = !(game_frame.number & 3);
                if (frame == 40)
                    actor->pressure >>= 1;
            }
            if (frame < 40 || actor->behavior->flags & 0x80)
                enemy_turn_to_target(actor, rec, 1);
            shadow = 2;
            if (actor->anim.finished && actor->fall.landed)
                goto idle_clear;
            break;
        case 22:
            enemy_decay_pressure(actor);
            enemy_turn_to_target(actor, rec, 1);
            region_update = gravity_update = 0;
            if (actor->region != 0xFFFF && (sint16)(actor->target->region - ground_get_tile(actor->region)->region) >= -2)
                ++actor->timer;
            if (actor->timer >= 91 || stage_events.active_targets == 1)
            {
                actor->fall.vel = -1800;
                val = 35;
                goto change_state;
            }
            break;
        case 23:
            enemy_turn_to_target(actor, rec, 1);
            geometry_approach_pos(mesh->pos.axis, actor->dst.axis, 120, 256);
            region_update = 0;
            if (actor->behavior->flags & 0x400)
                alternate_gravity = 1;
            if (!actor->fall.landed)
                break;
            idx = actor->slot;
            if (idx != 1024)
            {
                enemy_queue.occupied[idx] = 0;
                actor->slot = 1024;
            }
            goto idle;
        case 24:
            actor->visibility = 0;
            if ((sint16)actor->anim.frame == 35 && !actor->fall.landed)
                actor->anim.frame = 34;
            mesh->rot.axis[1] = mesh->rot.axis[1] + 4 * actor->timer & 4095;
            actor->timer += 1u;
            if (actor->timer >= 60)
                actor->fall.gravity = 100;
            else
            {
                actor->fall.vel = 0;
                actor->fall.landed = 0;
                actor->fall.gravity = 0;
                mesh->pos.uy = actor->floor - ((uint32)actor->timer << 6);
            }
            if (actor->timer & 1)
                actor->flash = 512;
            height = mesh->pos.y;
            mesh->pos.uy = actor->floor;
            if (!(actor->timer & 3))
            {
                geometry_workspace.vector.axis[1] = -120;
                geometry_workspace.vector.axis[0] = 0;
                geometry_workspace.vector.axis[2] = 0;
                effects_spawn_colored_particle(mesh->pos.axis, geometry_workspace.vector.axis, 6, 6, 0, 128, 0);
            }
            mesh->pos.uy = height;
            if (!actor->fall.landed)
                break;
            geometry_workspace.vector.axis[1] = -8;
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_colored_particle(mesh->pos.axis, geometry_workspace.vector.axis, 6, 6, 0, 128, 0);
            effects_spawn_jumping_spr(mesh->pos.axis);
            goto remove_item;
        case 25:
        case 26:
            enemy_decay_pressure(actor);
            if (!(actor->anim.frame & 7) && (startup_next_random() & 127) >= 101)
                audio_play_enemy_idle(actor->anim.bank);
            enemy_turn_to_target(actor, rec, 0);
            enemy_choose_approach_point(actor, actor->behavior->distance[actor->choice]);
            if (state == 25 && object_targets.distance < 2000)
            {
                geometry_get_signed_angle((sint16)(mesh->rot.axis[1] - object_targets.heading));
                enemy_turn_to_target(actor, rec, 1);
                speed = (sint16)enemy_get_approach_speed(actor, actor->behavior->approach_speed);
                if (!geometry_approach_pos(mesh->pos.axis, object_targets.approach, speed, 1024) && enemy_get_angle_distance(mesh->rot.axis[1] - object_targets.heading) < 64)
                {
                    actor->timer = 0;
                    val = (uint8)actor->target->vulnerable ? 36 : ((startup_next_random() & 127) < 64 ? 23 : 22);
                    goto change_state;
                }
                goto dec_countdown;
            }
            if (enemy_get_angle_distance(mesh->rot.axis[1] - object_targets.bearing) >= 1537)
            {
                val = state == 25 && object_targets.distance < 4001 ? 1 : 2;
                goto change_state;
            }
            val = enemy_turn_angle((sint16)mesh->rot.axis[1], (sint16)object_targets.bearing);
            distance = state == 25 ? object_targets.distance : 0;
            mesh->rot.axis[1] = val;
            if (state == 25)
            {
                if (distance >= 4001)
                {
                    val = 4;
                    goto change_state;
                }
                speed = (sint16)enemy_get_approach_speed(actor, actor->behavior->approach_speed);
                geometry_approach_pos(mesh->pos.axis, object_targets.approach, speed, 1024);
                break;
            }
            actor->motion.axis[0] = 0;
            actor->motion.axis[1] = mesh->rot.axis[1];
            table = actor->behavior;
            actor->motion.axis[2] = 0;
            actor->speed = table->run_speed;
            table = actor->behavior;
            if (object_targets.distance < table->range)
                goto slow_idle;
            goto dec_countdown;
        case 27:
            val = 14;
            goto turn_around;
        case 30:
            if (actor->anim.finished)
            {
                val = 0;
                goto turn_around;
            }
            break;
        case 31:
            if (!(actor->anim.frame & 7) && (startup_next_random() & 127) >= 101)
                audio_play_enemy_idle(actor->anim.bank);
            if (actor->anim.finished)
            {
                val = 4;
                goto turn_around;
            }
            break;
        default:
            break;
    }
    goto frame_tail;
turn_around:
    mesh->rot.axis[1] = mesh->rot.axis[1] + 2048 & 4095;
change_state:
    enemy_set_state(actor, val);
    goto frame_tail;
dying:
    actor->state = 39;
    actor->action = 11;
    goto frame_tail;
slow_idle:
    actor->slide.packed[0] = mesh->rot.packed[0];
    actor->slide.packed[1] = mesh->rot.packed[1];
    actor->slide_speed = actor->behavior->run_speed / 2;
    goto idle;
dec_countdown:
    if (--actor->timer)
        goto frame_tail;
reset_countdown:
    actor->timer = 63;
    enemy_choose_attack(actor);
    goto frame_tail;
idle_clear:
    actor->target = 0;
idle:
    enemy_idle(actor);
frame_tail:
    speed = actor->speed;
    if (speed)
        geometry_move_along_yaw(mesh->pos.axis, speed, actor->motion.axis[1]);
    speed = actor->slide_speed;
    if (speed)
    {
        geometry_move_along_yaw(mesh->pos.axis, speed, actor->slide.axis[1]);
        if (actor->fall.landed && !(game_frame.number & 3))
        {
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[1] = 5;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 2, 5);
        }
    }
    models_pose_skeleton(&actor->anim, actor->skeleton);
    models_apply_anim_motion(mesh->pos.axis, &actor->anim, (sint16)mesh->rot.axis[1]);
    ground_get_height(mesh->pos.ux, mesh->pos.uz, &actor->region);
    idx = actor->region;
    if (idx != 0xFFFF && region_update)
        ground_constrain_to_path(idx, mesh->pos.axis);
    old_rot[0] = mesh->rot.packed[0];
    old_rot[1] = mesh->rot.packed[1];
    actor->floor = billboards_align_ground_shadow(mesh->pos.axis, 1000, &mesh->rot, actor->region, actor->shadow);
    if (!actor->fall.landed)
    {
        if ((sint32)actor->fall.vel >= 0)
        {
            mesh->rot.packed[0] = old_rot[0];
            mesh->rot.packed[1] = old_rot[1];
        }
        else
        {
            mesh->rot.axis[0] = geometry_level_ground_angle((sint16)old_rot[0], 0);
            mesh->rot.axis[2] = geometry_level_ground_angle((sint16)old_rot[1], 0);
        }
    }
    if (preserve_rot)
    {
        mesh->rot.packed[0] = old_rot[0];
        mesh->rot.packed[1] = old_rot[1];
    }
    if (gravity_update)
    {
        if (alternate_gravity)
            collision_apply_slow_gravity(&actor->fall, mesh->pos.axis, actor->floor, landing_effect);
        else
            collision_apply_actor_gravity(&actor->fall, mesh->pos.axis, actor->floor, landing_effect);
    }
    if (obstacle_update)
    {
        enemy_copy_vector(actor->body->pos.axis, mesh->pos.axis);
        actor->body->yaw = mesh->rot.axis[1];
        collision_register_body(actor->body);
    }
    else
        actor->body->moved = 0;
    models_advance_anim(&actor->anim);
    if (proximity_update)
        collision_add_object_target(rec);
    if (hit_tests)
    {
        mask = enemy_get_front_grab_mask(actor, rec, 4000);
        if ((uint16)mask)
        {
            if (mask & 1)
                collision_select_front_target(actor, rec, 0);
            if (mask & 2)
                collision_select_front_target(actor, rec, 1);
        }
        mask = enemy_get_back_grab_mask(actor, rec, 4000);
        if ((uint16)mask)
        {
            if (mask & 1)
                collision_select_back_target(actor, rec, 0);
            if (mask & 2)
                collision_select_back_target(actor, rec, 1);
        }
    }
    if (proximity.distance[proximity.nearest] < (sint16)actor->camera_range && shadow | ground_effect)
    {
        if (shadow)
            effects_mark_distance_bands(rec);
        if (ground_effect)
            camera_add_target(mesh->pos.ux, mesh->pos.uz, actor->floor, ((sint32)(mesh->pos.uy - actor->floor) >> 1) + actor->floor, 0);
    }
    if (proximity.distance[proximity.nearest] < 9000)
        effects_add_radar_marker(mesh->pos.axis, 1);
    if (!hd_enabled())
        billboards_draw_ground_shadow(actor->shadow);
    lighting_set_ground_light(actor->region);
    if (actor->fire_timer)
    {
        flags = game_frame.number >> 1 & 1;
        --actor->fire_timer;
        mesh_render_draw_flash(mesh, flags ? 16 : 192, flags ? 0 : 32, 0);
        enemy_draw_burning(actor);
    }
    else if (actor->flash)
    {
        val = actor->flash;
        mesh_render_draw_flash(mesh, val >> 7 & 248, val >> 2 & 248, 8 * (val & 31));
    }
    else if (models_get_anim_bank(actor->anim.bank)->mode == 2)
        mesh_render_draw_vertex_lit(mesh);
    else
        mesh_render_draw_lit(mesh);
    val = actor->anim.trail;
    if (val != 0xFFFF)
    {
        target = models_get_skeleton_bone(actor->skeleton, actor->anim.trail_bone);
        display_append_trail(val, target, actor->anim.trail_shape);
    }
    idx = actor->detached;
    if (idx)
    {
        if (!(game_frame.number & 7))
        {
            effects_spawn_light_spr(models_get_skeleton_bone(actor->skeleton, idx)->pos.axis, 2, (sint16)mesh->rot.axis[1], 0);
            effects_spawn_light_spr(models_get_skeleton_bone(actor->skeleton, actor->stump)->pos.axis, 2, (sint16)mesh->rot.axis[1], 0);
            idx = actor->detached;
        }
        target = models_get_skeleton_bone(actor->skeleton, idx);
        height = target->pos.uy + (sint16)actor->detach_speed;
        actor->detach_speed += 16;
        if ((sint32)actor->floor < height)
            height = actor->floor;
        models_get_skeleton_bone(actor->skeleton, actor->detached)->pos.uy = height;
        target = models_get_skeleton_bone(actor->skeleton, actor->detached);
        if (models_get_anim_bank(actor->anim.bank)->mode == 2)
            mesh_render_draw_vertex_lit(target);
        else
            mesh_render_draw_lit(target);
    }
    if (actor->visibility)
        collision_register_defense(actor->defense);
    else
        actor->defense->mask = 0;
    return;
remove_item:
    enemy_release(node);
    objects_recycle(node);
}

sint32 enemy_bind_config(ENEMY *actor)
{
    if (actor->kind >= 27 || spawn_configs[actor->kind].model != actor->anim.bank)
        return 0;
    actor->actions = spawn_configs[actor->kind].actions;
    actor->behavior = spawn_configs[actor->kind].behavior;
    return 1;
}
