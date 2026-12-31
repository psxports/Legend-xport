#include "player.h"
#include "online.h"
#include "hd.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "controls.h"
#include "display.h"
#include "effects.h"
#include "enemy.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "projectiles.h"
#include "stage_script.h"
#include "startup.h"

#include <stdlib.h>

static void player_drop_weapon(PLAYER *actor, uint32 unused, uint32 fallback);
static uint32 player_is_weapon_bone(PLAYER *actor, uint32 bone);
static uint32 player_start_special(PLAYER *player, uint32 action, uint32 fallback);
static uint32 player_draw_g_special(PLAYER *player);
static uint32 player_draw_fire_special(PLAYER *player);
static uint32 player_draw_b_special(PLAYER *player);
static uint32 player_set_state(PLAYER *actor, uint32 state);

typedef struct ATTACK_LINK
{
    sint16 state, frame;
    uint16 next, buttons, latch;
} ATTACK_LINK;

static const ATTACK_LINK attack_links[9][3][5] = {
    {
     {
            {21, 7, 22, 128, 128},
            {22, 16, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 21, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },       {
            {21, 16, 22, 128, 128},
            {22, 18, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 27, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },       {
            {21, 17, 22, 128, 128},
            {22, 21, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 26, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 28, 22, 128, 128},
            {22, 19, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 67, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },         {
            {21, 37, 22, 128, 128},
            {22, 26, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 21, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },                  {
            {21, 24, 22, 128, 128},
            {22, 18, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 24, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 11, 22, 128, 128},
            {22, 18, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 19, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },  {
            {21, 21, 22, 128, 128},
            {22, 12, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 25, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, {
            {21, 24, 22, 128, 128},
            {22, 15, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 34, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 18, 22, 128, 128},
            {22, 21, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 51, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },           {
            {21, 18, 22, 128, 128},
            {22, 25, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 24, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },                 {
            {21, 14, 22, 128, 128},
            {22, 19, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 21, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 15, 22, 128, 128},
            {22, 9, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 35, 25, 130, 128},
            {28, 18, 29, 18, 16},
        }, {
            {21, 16, 22, 128, 128},
            {22, 25, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 45, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },        {
            {21, 18, 22, 128, 128},
            {22, 13, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 31, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 18, 22, 128, 128},
            {22, 22, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 29, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },       {
            {21, 17, 22, 128, 128},
            {22, 14, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 39, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },       {
            {21, 20, 22, 128, 128},
            {22, 20, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 25, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 11, 22, 128, 128},
            {22, 15, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 34, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },         {
            {21, 11, 22, 128, 128},
            {22, 15, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 34, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },                  {
            {21, 11, 22, 128, 128},
            {22, 15, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 34, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 16, 22, 128, 128},
            {22, 24, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 31, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },  {
            {21, 21, 22, 128, 128},
            {22, 21, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 18, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, {
            {21, 17, 22, 128, 128},
            {22, 14, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 22, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
    {
     {
            {21, 13, 22, 128, 128},
            {22, 13, 23, 128, 128},
            {26, 18, 27, 16, 16},
            {24, 41, 25, 130, 128},
            {28, 18, 29, 18, 16},
        },           {
            {21, 10, 22, 128, 128},
            {22, 15, 23, 128, 128},
            {26, 12, 27, 16, 16},
            {24, 28, 25, 130, 128},
            {28, 21, 29, 18, 16},
        },                 {
            {21, 18, 22, 128, 128},
            {22, 18, 23, 128, 128},
            {26, 19, 27, 16, 16},
            {24, 37, 25, 130, 128},
            {28, 21, 29, 18, 16},
        }, },
};

static uint32 player_play_random_attack_sound(uint32 actor)
{
    FUNCTION_MARKER(0x8003F9B8, "SLES_007.30");
    return audio_play_actor_sound((uint16)actor, startup_next_random() & 3 | 8);
}

static uint32 player_latch_buttons(PLAYER *actor, uint32 mask, uint32 latch_mask)
{
    FUNCTION_MARKER(0x80052FF0, "SLES_007.30");
    mask = (uint16)mask;
    if ((actor->buttons & mask) != mask)
        return 0;
    actor->latch |= latch_mask;
    actor->combo += 1;
    return 1;
}

static uint32 player_lock_on_object(PLAYER *actor, uint32 cone, uint32 maximum_distance)
{
    FUNCTION_MARKER(0x80052078, "SLES_007.30");
    uint32 kind = actor->active, result = kind, column, idx = 0, chosen = 0;
    sint32 nearest = 1000000;
    if (!game_options.auto_lock)
        return result;
    result = object_targets.count != 0;
    if (!result)
        return result;
    column = (uint16)(kind - 1);
    if (column >= 2)
        abort();
    do
    {
        const PROXIMITY *entry = &object_targets.objects[idx];
        sint32 distance = entry->distance[column];
        idx = (uint16)(idx + 1);
        if (distance >= 9 && distance < (sint32)maximum_distance && distance < nearest)
        {
            uint32 heading = geometry_get_heading_from_delta(entry->pos.ux - actor->pos.ux, entry->pos.uz - actor->pos.uz, distance);
            sint32 delta = (sint16)geometry_get_signed_angle((sint16)(actor->rot.axis[1] - heading));
            if (delta < 0)
                delta = -delta;
            if (delta < (sint16)cone)
            {
                nearest = distance;
                /* Preserve the selected flag and heading until the scan finishes */
                chosen = 0x10000 | (uint16)heading;
            }
        }
        result = idx < object_targets.count;
    } while (result);
    if (chosen)
        actor->rot.axis[1] = chosen;
    return result;
}

static uint32 player_start_attack(PLAYER *actor)
{
    FUNCTION_MARKER(0x80054184, "SLES_007.30");
    static const uint16 commands[6][3] = {
        {0x83, 0xF080, 30},
        {0x13, 0xF010, 31},
        {0x82, 0xF080, 24},
        {0x12, 0xF010, 28},
        {0x80, 0xF080, 21},
        {0x10, 0xF010, 26},
    };
    uint32 i, result = 0;
    actor->combo = 0xFFFF;
    for (i = 0; i < 6; ++i)
    {
        result = (uint16)player_latch_buttons(actor, commands[i][0], commands[i][1]);
        if (result)
        {
            player_lock_on_object(actor, 768, 10000);
            return player_set_state(actor, commands[i][2]);
        }
    }
    return result;
}

static uint32 player_get_input_heading(PLAYER *actor)
{
    FUNCTION_MARKER(0x800524AC, "SLES_007.30");
    uint32 input = actor->buttons;
    sint32 dir = 1;
    if (input & 0x2000)
    {
        dir = (input & 0x1000) ? -512 : 0;
        if (input & 0x4000)
            dir += 512;
        dir &= 0xFFF;
        input = actor->buttons;
    }
    if (input & 0x8000)
    {
        dir = (input & 0x1000) ? -1536 : -2048;
        if (input & 0x4000)
            dir -= 512;
        dir &= 0xFFF;
    }
    input = actor->buttons;
    if (!(input & 0xA000))
    {
        if (input & 0x1000)
            dir = -1024;
        if (input & 0x4000)
            dir = 1024;
    }
    return (sint16)dir;
}

static uint32 player_process_attack(PLAYER *actor)
{
    FUNCTION_MARKER(0x80053B00, "SLES_007.30");
    COLLIDER *object;
    MESH *bone;
    uint32 mode, flags, i, x, result, val;
    val = actor->anim.effect;
    if (val)
    {
        effects_spawn_impact_dust(actor->skeleton->root, val);
        actor->anim.effect = 0;
    }
    object = actor->attack;
    if (object->mask)
    {
        if (object->check)
            actor->weapon_hit |= 1;
        actor->attack->mask = 0;
    }
    if (actor->anim.impulse)
    {
        actor->slide_speed = actor->anim.impulse;
        actor->slide.axis[0] = 0;
        actor->slide.axis[2] = 0;
        actor->anim.impulse = 0;
        actor->slide.axis[1] = actor->rot.axis[1];
    }
    if (actor->anim.launch)
    {
        if ((uint32)actor->weapon == 4 || (uint32)actor->weapon == 6 || (uint32)actor->weapon == 8)
        {
            actor->anim.launch = 0;
            if ((uint32)actor->anim.lifetime == 0xFFFF)
                actor->weapon_hit |= 1;
            mode = actor->anim.variant;
            if ((uint32)actor->weapon == 6)
            {
                flags = mode ? 7 : 3;
                if (mode)
                    actor->anim.projectile_damage |= 0x4000;
                projectiles_spawn_mesh(40, (uint32)-281, 937, 0, actor->rot.axis[1] + actor->anim.dir & 4095, mode == 2 ? 384 : 256, mode == 2 ? 128 : 64, actor->attack, actor->defense->identity, actor->anim.projectile_damage, 250, actor->anim.projectile_flags, models_get_skeleton_bone(actor->skeleton, actor->anim.origin), actor->anim.lifetime, mode == 2 ? flags | 8 : flags);
                projectiles_play_attack_sound_sequence();
            }
            else if ((uint32)actor->weapon == 4)
            {
                if (mode == 1)
                    actor->anim.projectile_damage |= 0x4000;
                projectiles_spawn_mesh(39, 109, (uint32)-273, 218, actor->rot.axis[1] + actor->anim.dir & 4095, 400, 8, actor->attack, actor->defense->identity, actor->anim.projectile_damage, 250, actor->anim.projectile_flags, models_get_skeleton_bone(actor->skeleton, actor->anim.origin), actor->anim.lifetime, 0);
                projectiles_play_launch();
            }
            else
            {
                if (mode >= 3)
                {
                    if (mode == 3)
                    {
                        bone = models_get_skeleton_bone(actor->skeleton, actor->anim.origin);
                        projectiles_spawn_expanding_blast(bone->pos.axis, actor->anim.projectile_damage | 0xC000, actor->attack, actor->defense->identity);
                    }
                    else
                    {
                        bone = models_get_skeleton_bone(players[actor->active - 1].skeleton, actor->anim.origin);
                        projectiles_spawn_player_arc(bone, actor->rot.axis[1] + actor->anim.dir & 4095, actor->anim.projectile_damage, actor->attack, actor->defense->identity);
                    }
                }
                else
                {
                    bone = models_get_skeleton_bone(actor->skeleton, actor->anim.origin);
                    projectiles_spawn_reflecting(bone->pos.axis, actor->rot.axis[1] + actor->anim.dir & 4095, mode, 0, actor->attack, actor->defense->identity, actor->anim.projectile_damage | (mode == 1 ? 0xC000 : 0), actor->anim.projectile_flags);
                }
                projectiles_play_magic_launch();
            }
        }
    }
    if (actor->anim.hit_started)
    {
        player_play_random_attack_sound(actor->anim.bank);
        actor->anim.hit_started = 0;
    }
    if (actor->anim.damage)
    {
        actor->attack->count = 0;
        object = actor->attack;
        x = 16 * actor->anim.hit_angle;
        flags = actor->anim.hit_flags;
        object->damage = actor->anim.damage;
        actor->attack->heading = x + actor->rot.axis[1];
        actor->attack->check = 0;
        actor->attack->strength = 80;
        for (i = 0; i < 4; ++i)
        {
            x = actor->anim.hit[i];
            if (!x)
                continue;
            if ((uint16)player_is_weapon_bone(actor, x))
                actor->attack->check |= 1;
            collision_add_col_mesh(actor->attack, models_get_skeleton_bone(actor->skeleton, actor->anim.hit[i]), flags & 0xFF);
        }
        return collision_register_attack(actor->attack);
    }
    result = actor->weapon_hit;
    if (result)
    {
        result = actor->uses;
        actor->weapon_hit = 0;
        if (result)
        {
            result = actor->uses - 1;
            actor->uses = result;
        }
    }
    return result;
}

static uint32 player_advance_combo(PLAYER *actor)
{
    FUNCTION_MARKER(0x8005302C, "SLES_007.30");
    uint32 i;
    if (actor->weapon >= 9 || actor->character >= 3)
        abort();
    for (i = 0; i < 5; ++i)
    {
        const ATTACK_LINK *link = &attack_links[actor->weapon][actor->character][i];
        if (actor->state != link->state)
            continue;
        player_latch_buttons(actor, link->buttons, link->latch);
        if ((sint16)actor->anim.frame == link->frame && actor->combo && !(actor->buttons & 0xF000))
        {
            uint32 result;
            player_lock_on_object(actor, 768, 10000);
            player_set_state(actor, link->next);
            result = actor->combo - 1;
            actor->combo = result;
            return result;
        }
    }
    return 0;
}

static void player_grab_front_enemy(PLAYER *actor)
{
    FUNCTION_MARKER(0x80040D64, "SLES_007.30");
    uint16 idx = actor->active - 1;
    if (idx >= 2)
        abort();
    GRAB_TARGET *choice = &object_targets.front[idx];
    ENEMY *target = choice->enemy;
    if (target && choice->proximity.distance[idx] < 2500)
    {
        choice->enemy = NULL;
        actor->holding = 1;
        target->holder = &players[idx];
        enemy_set_state(target, 6);
        target->held_ticks = 0;
    }
}

static void player_grab_back_enemy(PLAYER *actor)
{
    FUNCTION_MARKER(0x800410B8, "SLES_007.30");
    uint16 idx = actor->active - 1;
    if (idx >= 2)
        abort();
    GRAB_TARGET *choice = &object_targets.back[idx];
    ENEMY *target = choice->enemy;
    if (target && choice->proximity.distance[idx] < 2500)
    {
        choice->enemy = NULL;
        actor->holding = 1;
        target->holder = &players[idx];
        enemy_set_state(target, 7);
        target->held_ticks = 0;
    }
}

PLAYER players[2];

static void player_bind_weapon(PLAYER *actor, uint32 weapon)
{
    static const uint16 models[27][3] = {
        {56,  48,  47 },
        {82,  74,  73 },
        {108, 100, 99 },
        {58,  48,  47 },
        {84,  74,  73 },
        {110, 100, 99 },
        {57,  48,  47 },
        {83,  74,  73 },
        {109, 100, 99 },
        {59,  48,  47 },
        {85,  74,  73 },
        {111, 100, 99 },
        {60,  48,  47 },
        {86,  74,  73 },
        {112, 100, 99 },
        {61,  48,  47 },
        {87,  74,  73 },
        {113, 100, 99 },
        {62,  48,  47 },
        {88,  74,  73 },
        {114, 100, 99 },
        {63,  64,  47 },
        {89,  90,  73 },
        {115, 116, 99 },
        {65,  48,  66 },
        {91,  74,  92 },
        {117, 100, 118},
    };
    uint32 i;
    if (weapon >= 9 || actor->character >= 3)
        abort();
    for (i = 0; i < 3; ++i)
    {
        models_bind_mesh_model(models[weapon * 3 + actor->character][i], models_get_skeleton_bone(actor->skeleton, 9 - i));
    }
}

static void player_reset(PLAYER *actor)
{
    /* Reviewed playable weapon selectors are 0..8 */
    if (actor->weapon >= 9)
        abort();
    player_drop_weapon(actor, 0, 0);
}

static void player_drop_weapon(PLAYER *actor, uint32 unused, uint32 fallback)
{
    FUNCTION_MARKER(0x800527C8, "SLES_007.30");
    static const uint16 effects[9] = {0, 12, 11, 13, 14, 15, 16, 17, 18};
    uint32 kind = actor->weapon, effect;

    effect = kind < 9 ? effects[kind] : (uint16)fallback;
    actor->weapon = 0;
    if (effect)
        objects_spawn_pickup(actor->pos.axis, actor->pos.axis, effect, actor->uses);
    player_bind_weapon(actor, 0);
    actor->weapon_hit = 0;
}

static uint32 player_play_landing_impact(const uint32 *pos, uint32 effect)
{
    FUNCTION_MARKER(0x80053A28, "SLES_007.30");
    uint32 channel, volume;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = 5;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_spr_particle(pos, geometry_workspace.vector.axis, 3, 5);
    effects_request_scr_shake((uint16)effect >> 4);
    channel = (uint16)audio_find_sound_voice();
    volume = (uint16)audio_attenuate_volume(10000);
    return audio_queue_sound(1, channel, (effect & 15) ? 43 : 1, 800, volume, (uint16)sound_pan);
}

static uint32 player_is_weapon_bone(PLAYER *actor, uint32 bone)
{
    FUNCTION_MARKER(0x800539C0, "SLES_007.30");
    if ((uint32)actor->weapon == 7)
        return (uint16)(bone - 8) < 2;
    if ((uint32)actor->weapon >= 1 && (uint32)actor->weapon <= 6 || (uint32)actor->weapon == 8)
        return (uint16)bone == 9;
    return 0;
}

void player_equip_weapon(PLAYER *actor, uint32 selector, uint32 uses)
{
    FUNCTION_MARKER(0x800528E8, "SLES_007.30");
    uint32 weapon = selector & 0x7FFF, flagged = selector & 0x8000, result;
    if (!flagged)
        player_drop_weapon(actor, selector, uses);
    actor->weapon = weapon;
    player_bind_weapon(actor, weapon);
    if (!flagged && weapon)
    {
        player_set_state(actor, 38);
        result = actor->latch;
        actor->protection = 30;
        result |= 0xF000;
        actor->latch = result;
    }
    actor->weapon_hit = 0;
    actor->uses = uses;
}

uint32 player_move_toward(PLAYER *actor, const PLAYER *other)
{
    uint32 angle;
    sint32 reverse;
    FUNCTION_MARKER(0x80051C78, "SLES_007.30");
    reverse = (sint16)other->region < (sint16)actor->region;
    if ((sint16)(reverse ? (sint16)actor->region - (sint16)other->region : (sint16)other->region - (sint16)actor->region) < 5)
        return 60;
    actor->speed = 60;
    actor->motion.axis[0] = 0;
    actor->motion.axis[2] = 0;
    angle = ground_get_region_heading(((sint16)actor->region));
    if (reverse)
        angle += 2048;
    angle &= 0xFFF;
    actor->motion.axis[1] = angle;
    return angle;
}

uint32 player_has_object_in_cone(PLAYER *actor, sint16 angle_limit, sint32 distance_limit)
{
    uint16 slot = 0, player;
    uint32 heading;
    sint32 distance, mag;
    FUNCTION_MARKER(0x80052378, "SLES_007.30");
    player = actor->active - 1;
    if (!object_targets.count)
        return 0;
    if (player >= 2)
        abort();
    do
    {
        const PROXIMITY *rec = &object_targets.objects[slot];
        distance = rec->distance[player];
        if (distance >= 9 && distance < distance_limit)
        {
            heading = geometry_get_heading_from_delta(rec->pos.ux - actor->pos.ux, rec->pos.uz - actor->pos.uz, distance);
            mag = (sint16)geometry_get_signed_angle((sint16)(actor->rot.axis[1] - heading));
            if (mag < 0)
                mag = -mag;
            if (mag < angle_limit)
                return 1;
        }
        ++slot;
    } while (slot < object_targets.count);
    return 0;
}

sint32 player_get_path_dir(PLAYER *actor)
{
    sint32 mag;
    uint32 angle;
    FUNCTION_MARKER(0x8005275C, "SLES_007.30");
    angle = ground_get_region_heading(((sint16)actor->region));
    mag = (sint16)geometry_get_signed_angle((sint16)(angle - actor->rot.axis[1]));
    if (mag < 0)
        mag = -mag;
    return mag < 1024 ? 1 : -1;
}

uint32 player_heal(uint32 player_idx, uint32 amount)
{
    FUNCTION_MARKER(0x80052558, "SLES_007.30");
    players[(uint16)player_idx].health += amount;
    if (players[(uint16)player_idx].health >= 73)
        players[(uint16)player_idx].health = 72;
    return 72;
}

static uint32 player_apply_wind(PLAYER *player, uint32 region)
{
    FUNCTION_MARKER(0x800516E8, "SLES_007.30");
    uint16 yaw;
    uint32 kind;
    sint32 speed;
    region = (uint16)region;
    if (region == 0xFFFF)
        return 0xFFFF;
    speed = (sint16)stage_events.wind_speed / 5;
    kind = ground_get_tile(region)->region;
    yaw = ground_get_region_heading(kind) + 2048 & 4095;
    return geometry_move_along_yaw(player->pos.axis, speed, yaw);
}

static uint32 player_face_target(PLAYER *player, const GRAB_TARGET *choices)
{
    uint32 result = player->active - 1, idx;
    if (!game_options.auto_lock)
        return result;
    idx = (uint16)result;
    if (idx >= 2)
        abort();
    result = 8 * idx;
    if (!choices[idx].enemy)
        return result;
    const PROXIMITY *entry = &choices[idx].proximity;
    result = geometry_get_heading_from_delta(entry->pos.ux - player->pos.ux, entry->pos.uz - player->pos.uz, entry->distance[idx]);
    player->rot.axis[1] = result;
    return result;
}

static uint32 player_face_front_target(PLAYER *player)
{
    FUNCTION_MARKER(0x80052228, "SLES_007.30");
    return player_face_target(player, object_targets.front);
}

static uint32 player_face_back_target(PLAYER *player)
{
    FUNCTION_MARKER(0x800522D0, "SLES_007.30");
    return player_face_target(player, object_targets.back);
}

static uint32 player_draw_burning(PLAYER *player)
{
    FUNCTION_MARKER(0x800540C0, "SLES_007.30");
    uint32 idx = 0, result = 40 * player->anim.bank;
    uint32 count = models_get_anim_bank(player->anim.bank)->bone_count;
    uint32 phase;
    if (!count)
        return result;
    do
    {
        phase = (uint16)idx;
        idx += 2;
        billboards_draw_shifted(player->skeleton->root[phase + 1].pos.axis, (game_frame.number + phase & 3) + 234, 4, 4, 1, 128);
        result = (uint16)idx < count;
    } while (result);
    return result;
}

static uint32 player_start_camera(const uint32 *pos, const uint32 *target)
{
    FUNCTION_MARKER(0x80054414, "SLES_007.30");
    return effects_start_special_camera(pos, target, -3522, -3500, 0, 0, -1048, 0, 2288);
}

static uint32 player_inc_score_digit(uint32 player, uint32 digit, uint32 amount)
{
    FUNCTION_MARKER(0x800525B8, "SLES_007.30");
    uint32 remaining = amount;
    if (!remaining)
        return 0;
    do
    {
        players[(uint16)player].score[(uint16)digit] += 1;
        if (players[(uint16)player].score[(uint16)digit] == 58)
        {
            players[(uint16)player].score[(uint16)digit] = 48;
            if ((uint16)digit)
                player_inc_score_digit((uint16)player, (uint16)(digit - 1), 1);
        }
        --remaining;
    } while (remaining);
    return 0;
}

uint32 player_award_points(uint32 player, uint32 amount)
{
    FUNCTION_MARKER(0x8005267C, "SLES_007.30");
    sint32 val = amount, divisor = 100000;
    uint32 digit;
    for (digit = 0; digit < 6; ++digit)
    {
        sint32 quotient = val / divisor;
        if (quotient)
        {
            player_inc_score_digit((uint16)player, digit, quotient);
            val -= quotient * (uint32)divisor;
        }
        divisor /= 10;
    }
    return 0;
}

uint32 player_get_hands_midpoint(uint32 player)
{
    FUNCTION_MARKER(0x80051208, "SLES_007.30");
    MESH *mesh = players[(uint16)player].skeleton->root;
    uint32 i, result = 0;
    for (i = 0; i < 3; ++i)
    {
        result = (sint32)(mesh[8].pos.axis[i] + mesh[9].pos.axis[i]) >> 1;
        geometry_workspace.vector.axis[i] = result;
    }
    return result;
}

typedef struct COMBO
{
    uint16 len;
    sint16 inputs[7];
    uint16 action;
} COMBO;

static const COMBO combos[9][8] = {
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
    {
     {2, {64, 128}, 48},
     {2, {64, 16}, 49},
     {2, {64, 32}, 50},
     {4, {128, 128, 128, 128}, 32},
     {4, {128, 16, 32, 128}, 33},
     {4, {128, 16, 16, 128}, 34},
     {5, {32, 32, 128, 16, 128}, 35},
     {0},
     },
};

static uint32 player_play_combo_sound(uint32 character)
{
    FUNCTION_MARKER(0x80053714, "SLES_007.30");
    uint32 sound = (uint16)character == 1 ? 52 : 51;
    uint32 channel = (uint16)audio_find_sound_voice();
    return audio_queue_sound(1, channel, sound, 1000, 16000, 512);
}

static uint32 player_match_combo(PLAYER *player, uint32 unused)
{
    FUNCTION_MARKER(0x80053774, "SLES_007.30");
    const COMBO *table;
    sint32 count;
    uint32 idx;
    uint32 mismatch;
    uint32 action;
    uint32 allowed;
    if (player->weapon >= 9)
        abort();
    for (table = combos[player->weapon]; table->len; ++table)
    {
        mismatch = 0;
        count = player->input_count;
        if (count == (sint16)table->len)
        {
            for (idx = 0; (sint16)idx < count; ++idx)
            {
                if (player->inputs[idx] != table->inputs[idx])
                    mismatch = 1;
            }
            if (!mismatch)
            {
                player->input_count = 0;
                action = table->action;
                if (action - 48 < 2 || (sint16)action == 50)
                    return player_start_special(player, action, 0);
                allowed = 0;
                if ((sint16)action == 35)
                {
                    if ((uint32)player->energy == 64)
                    {
                        player->energy += 192;
                        allowed = 1;
                    }
                }
                else if ((uint32)player->energy >= 16)
                {
                    player->energy += 240;
                    allowed = 1;
                }
                if (allowed)
                {
                    player_play_combo_sound(player->character);
                    player->vulnerable = 0;
                    player_lock_on_object(player, 768, 10000);
                    return player_set_state(player, (uint16)action);
                }
            }
        }
    }
    return 0;
}

static uint32 player_start_special(PLAYER *player, uint32 action, uint32 fallback)
{
    FUNCTION_MARKER(0x8005353C, "SLES_007.30");
    const uint32 *effect;
    uint32 result = stage_events.special_active, sound, saved, channel, active;
    if (result)
        return result;
    result = stage_events.special_pending;
    if (result)
        return result;
    if ((uint16)action == 48)
        fallback = 3;
    else if ((uint16)action == 49)
        fallback = 2;
    else if ((uint16)action == 50)
        fallback = 1;
    if (player->charges < (uint16)fallback)
        return 1;
    player->charges -= fallback;
    player_drop_weapon(player, action, fallback);
    player_set_state(player, (uint16)action);
    player->vulnerable = 0;
    stage_events.special_active = 1;
    stage_events.slow_disp = 1;
    stage_events.special_tick = 0;
    active = player->active;
    stage_events.special_kind = action - 48;
    stage_events.special_player = active - 1;
    effect = players[active - 1].pos.axis;
    effects_start_special_camera(effect, effect, (uint32)-2610, 1050, 0, 0, (uint32)-2112, 0, (sint16)player->rot.axis[1] + 512 & 0xFFF);
    channel = audio_reserve_sound_voice();
    sound = stage_events.special_kind;
    stage_events.special_voice = channel;
    sound = (sound == 0 || sound == 2) ? 29 : 30;
    audio_queue_sound(1, stage_events.special_voice, sound, 800, 32000, 512);
    saved = (uint16)game_options.cd_volume;
    game_options.cd_volume = 0;
    stage_events.saved_cd_volume = saved;
    return audio_apply_volume();
}

uint32 player_play_impact_sound(uint32 pitch)
{
    FUNCTION_MARKER(0x8003278C, "SLES_007.30");
    uint32 channel = (uint16)audio_find_sound_voice();
    uint32 volume = (uint16)audio_attenuate_volume(16000);
    return audio_queue_sound(1, channel, 24, (uint16)pitch, volume, (uint16)sound_pan);
}

static void player_update_special(PLAYER *player)
{
    FUNCTION_MARKER(0x80056A5C, "SLES_007.30");
    if (!player->active || stage_events.special_active && (uint32)player->active - 1 == (stage_events.special_player ^ 1))
        return;
    stage_events.special_tick += 1;
    if ((uint32)stage_events.special_kind == 0)
        player_draw_g_special(player);
    else if ((uint32)stage_events.special_kind == 1)
        player_draw_fire_special(player);
    else if ((uint32)stage_events.special_kind == 2)
        player_draw_b_special(player);
    if (!(stage_events.special_tick & 3))
        player_play_impact_sound((startup_next_random() & 127) + 400);
    if (stage_events.special_tick == 100)
    {
        stage_events.special_active = 0;
        stage_events.slow_disp = 0;
        player_set_state(player, 0);
        camera_end_special(0);
        display_set_frame_clear_color(1, 0, 0, 0);
        stage_events.special_pending = 1;
        audio_release_sound_voice(stage_events.special_voice);
        audio_queue_sound(4, stage_events.special_voice, 0, 0, 0, 0);
        game_options.cd_volume = stage_events.saved_cd_volume;
        audio_apply_volume();
    }
    models_pose_skeleton(&player->anim, player->skeleton);
    models_advance_anim(&player->anim);
    camera_add_player_target(player);
}

uint32 player_update_specials(void)
{
    FUNCTION_MARKER(0x800571F0, "SLES_007.30");
    uint32 i;
    PLAYER *player;
    for (i = 0; i < 2; ++i)
    {
        PLAYER tmp = players[i];
        player_update_special(&tmp);
        players[i] = tmp;
    }
    for (i = 0; i < 2; ++i)
    {
        player = &players[i];
        if (player->active && player->active - 1 == stage_events.special_player)
        {
            lighting_set_ground_light(player->tile);
            mesh_render_draw_vertex_lit(player->skeleton->root);
        }
    }
    return 0;
}

void player_draw_special_enemy(OBJECT *node)
{
    FUNCTION_MARKER(0x800406B8, "SLES_007.30");
    SKELETON *desc = node->enemy.skeleton;
    MESH *mesh = desc->root;
    models_pose_skeleton(&node->enemy.anim, desc);
    lighting_set_ground_light(node->enemy.region);
    if (models_get_anim_bank(node->enemy.anim.bank)->mode == 2)
        mesh_render_draw_vertex_lit(mesh);
    else
        mesh_render_draw_lit(mesh);
}

static void player_get_special_variant_pos(MESH *mesh, PLAYER *player)
{
    uint32 x = player->pos.ux, y = player->pos.uy;
    uint32 z = player->pos.uz, pad = player->pos.pad;
    mesh->pos.ux = x;
    mesh->pos.uy = y;
    mesh->pos.uz = z;
    mesh->pos.pad = pad;
}

static uint32 player_draw_g_special(PLAYER *player)
{
    FUNCTION_MARKER(0x80056324, "SLES_007.30");
    uint32 counter = stage_events.special_tick, scale = (counter << 8) + 1024;
    MESH *mesh;
    uint32 enabled = 0, g = 0;
    game_camera.orbit_angle -= 48;
    game_camera.orbit[1] -= 96;
    game_camera.orbit[0] -= 64;
    mesh = models_create_mesh();
    models_bind_mesh_model(28, mesh);
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[1] = counter << 6;
    mesh->rot.axis[2] = 0;
    player_get_special_variant_pos(mesh, player);
    mesh_render_draw_scaled_blend(mesh, 1, scale, scale >> 1, scale, 64, 128, 64);
    models_bind_mesh_model(29, mesh);
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[1] = counter << 5;
    mesh->rot.axis[2] = 0;
    player_get_special_variant_pos(mesh, player);
    mesh_render_draw_scaled_blend(mesh, 1, scale, scale >> 1, scale, 64, 128, 64);
    models_release_mesh(mesh);
    counter = stage_events.special_tick;
    if (!(counter & 2))
    {
        enabled = 1;
        if (!(game_frame.number & 1))
            g = (uint16)(counter + 155);
    }
    display_set_frame_clear_color(enabled, 0, g, 0);
    if (stage_events.special_tick != 100)
        return 255;
    game_frame.flash[1] = 255;
    game_frame.flash[0] = 0;
    game_frame.flash[2] = 0;
    game_frame.flash_step = 4;
    return 4;
}

static uint32 player_draw_fire_special(PLAYER *player)
{
    FUNCTION_MARKER(0x8005653C, "SLES_007.30");
    MESH *mesh;
    uint32 counter, xscale, yscale, zscale, enabled = 0, color = 0;
    game_camera.orbit[1] -= 96;
    counter = stage_events.special_tick;
    game_camera.orbit[0] -= 64;
    if (counter < 50)
    {
        xscale = 4096;
        zscale = 4096;
        yscale = counter << 8;
    }
    else
    {
        xscale = (counter << 9) - 21504;
        yscale = 12800;
        zscale = 128;
    }
    counter = stage_events.special_tick;
    mesh = models_create_mesh();
    models_bind_mesh_model(28, mesh);
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    mesh->rot.axis[1] = counter << 6;
    player_get_special_variant_pos(mesh, player);
    mesh_render_draw_scaled_blend(mesh, 1, xscale, yscale, zscale, 128, 0, 0);
    models_bind_mesh_model(29, mesh);
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[1] = counter << 5;
    mesh->rot.axis[2] = 0;
    player_get_special_variant_pos(mesh, player);
    mesh_render_draw_scaled_blend(mesh, 1, xscale, yscale, zscale, 128, 64, 0);
    models_bind_mesh_model(30, mesh);
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[1] = counter << 7;
    mesh->rot.axis[2] = 0;
    player_get_special_variant_pos(mesh, player);
    mesh_render_draw_scaled_blend(mesh, 1, xscale, xscale, xscale, 128, 128, 0);
    models_release_mesh(mesh);
    counter = stage_events.special_tick;
    if (!(counter & 2))
    {
        enabled = 1;
        if (!(game_frame.number & 1))
            color = (uint16)(counter + 155);
    }
    display_set_frame_clear_color(enabled, color, color, 0);
    if (stage_events.special_tick != 100)
        return 255;
    game_frame.flash[0] = 255;
    game_frame.flash[1] = 0;
    game_frame.flash[2] = 0;
    game_frame.flash_step = 4;
    return 4;
}

static uint32 player_draw_b_special(PLAYER *player)
{
    FUNCTION_MARKER(0x800567C4, "SLES_007.30");
    MESH *mesh;
    uint32 random, tick, scale, narrow_scale, y, z, pad;
    uint32 pass, g, b, enabled, shade;
    game_camera.orbit[1] -= 48;
    game_camera.orbit[0] -= 96;
    game_camera.orbit_angle += 48;
    random = startup_next_random();
    tick = stage_events.special_tick;
    scale = (tick + (random & 15)) << 8;
    narrow_scale = scale / 3;
    mesh = models_create_mesh();
    for (pass = 0; pass < 3; ++pass)
    {
        models_bind_mesh_model(28 + pass, mesh);
        mesh->rot.axis[0] = 0;
        mesh->rot.axis[1] = tick << (uint32)(pass == 0 ? 6 : pass == 1 ? 5 : 7);
        mesh->rot.axis[2] = 0;
        y = player->pos.uy;
        z = player->pos.uz;
        pad = player->pos.pad;
        mesh->pos.ux = player->pos.ux;
        mesh->pos.uy = y;
        mesh->pos.uz = z;
        mesh->pos.pad = pad;
        g = pass == 1 ? 64 : 128;
        b = pass == 0 ? 255 : 128;
        mesh_render_draw_scaled_blend(mesh, 1, scale, pass == 2 ? scale : narrow_scale, scale, 0, g, b);
    }
    models_release_mesh(mesh);
    tick = stage_events.special_tick;
    enabled = 0;
    shade = 0;
    if (!(tick & 2))
    {
        enabled = 1;
        if (!(game_frame.number & 1))
            shade = tick + 155 & 0xFFFF;
    }
    display_set_frame_clear_color(enabled, shade, shade, shade);
    if (stage_events.special_tick == 100)
    {
        game_frame.flash[1] = 255;
        game_frame.flash[2] = 255;
        game_frame.flash[0] = 0;
        game_frame.flash_step = 4;
        return 4;
    }
    return 255;
}

static const struct
{
    uint16 action, clip;
} player_actions[] = {
    {0,  1  },
    {1,  2  },
    {2,  3  },
    {3,  4  },
    {4,  5  },
    {5,  6  },
    {0,  7  },
    {6,  8  },
    {6,  9  },
    {6,  10 },
    {6,  11 },
    {7,  12 },
    {8,  13 },
    {9,  14 },
    {10, 15 },
    {11, 16 },
    {12, 17 },
    {19, 18 },
    {6,  19 },
    {18, 20 },
    {18, 21 },
    {15, 22 },
    {15, 23 },
    {15, 24 },
    {15, 25 },
    {15, 26 },
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 31 },
    {15, 32 },
    {16, 33 },
    {16, 34 },
    {16, 35 },
    {16, 36 },
    {13, 37 },
    {14, 2  },
    {0,  0  },
    {20, 200},
    {21, 201},
    {22, 202},
    {23, 203},
    {24, 204},
    {25, 205},
    {26, 206},
    {27, 207},
    {28, 208},
    {29, 0  },
    {29, 0  },
    {29, 0  },
    {0,  39 },
    {1,  40 },
    {2,  41 },
    {3,  4  },
    {4,  42 },
    {5,  43 },
    {0,  7  },
    {6,  44 },
    {6,  45 },
    {6,  46 },
    {6,  47 },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 48 },
    {6,  49 },
    {18, 51 },
    {18, 52 },
    {15, 53 },
    {15, 54 },
    {15, 55 },
    {15, 56 },
    {15, 57 },
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 58 },
    {15, 59 },
    {16, 60 },
    {16, 61 },
    {16, 62 },
    {16, 63 },
    {13, 64 },
    {14, 40 },
    {17, 50 },
    {0,  66 },
    {1,  67 },
    {2,  68 },
    {3,  4  },
    {4,  69 },
    {5,  70 },
    {0,  7  },
    {6,  71 },
    {6,  72 },
    {6,  73 },
    {6,  74 },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 75 },
    {6,  76 },
    {18, 78 },
    {18, 79 },
    {15, 80 },
    {15, 81 },
    {15, 82 },
    {15, 83 },
    {15, 84 },
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 85 },
    {15, 86 },
    {16, 87 },
    {16, 88 },
    {16, 89 },
    {16, 90 },
    {13, 91 },
    {14, 67 },
    {17, 77 },
    {0,  93 },
    {1,  94 },
    {2,  95 },
    {3,  4  },
    {4,  96 },
    {5,  97 },
    {0,  7  },
    {6,  98 },
    {6,  99 },
    {6,  100},
    {6,  101},
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 102},
    {6,  103},
    {18, 105},
    {18, 106},
    {15, 107},
    {15, 108},
    {15, 109},
    {15, 110},
    {15, 111},
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 112},
    {15, 113},
    {16, 114},
    {16, 115},
    {16, 116},
    {16, 117},
    {13, 118},
    {14, 94 },
    {17, 104},
    {0,  120},
    {1,  121},
    {2,  122},
    {3,  4  },
    {4,  123},
    {5,  124},
    {0,  7  },
    {6,  125},
    {6,  126},
    {6,  127},
    {6,  128},
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 129},
    {6,  130},
    {18, 132},
    {18, 133},
    {15, 134},
    {15, 135},
    {15, 136},
    {15, 137},
    {15, 138},
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 139},
    {15, 140},
    {16, 141},
    {16, 142},
    {16, 143},
    {16, 144},
    {13, 145},
    {14, 121},
    {17, 131},
    {0,  147},
    {1,  148},
    {2,  149},
    {3,  4  },
    {4,  150},
    {5,  151},
    {0,  7  },
    {6,  152},
    {6,  153},
    {6,  154},
    {6,  155},
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 156},
    {6,  157},
    {18, 159},
    {18, 160},
    {15, 161},
    {15, 162},
    {15, 163},
    {15, 164},
    {15, 165},
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 166},
    {15, 167},
    {16, 168},
    {16, 169},
    {16, 170},
    {16, 171},
    {13, 172},
    {14, 148},
    {17, 158},
    {0,  174},
    {1,  175},
    {2,  176},
    {3,  4  },
    {4,  177},
    {5,  178},
    {0,  7  },
    {6,  179},
    {6,  180},
    {6,  181},
    {6,  182},
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 183},
    {6,  184},
    {18, 186},
    {18, 187},
    {15, 188},
    {15, 189},
    {15, 190},
    {15, 191},
    {15, 192},
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 193},
    {15, 194},
    {16, 195},
    {16, 196},
    {16, 197},
    {16, 198},
    {13, 199},
    {14, 175},
    {17, 185},
    {0,  210},
    {1,  211},
    {2,  212},
    {3,  4  },
    {4,  213},
    {5,  214},
    {0,  7  },
    {6,  215},
    {6,  216},
    {6,  217},
    {6,  218},
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 219},
    {6,  220},
    {18, 222},
    {18, 223},
    {15, 224},
    {15, 225},
    {15, 226},
    {15, 227},
    {15, 228},
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 229},
    {15, 230},
    {16, 231},
    {16, 232},
    {16, 233},
    {16, 234},
    {13, 235},
    {14, 211},
    {17, 221},
    {0,  237},
    {1,  238},
    {2,  239},
    {3,  4  },
    {4,  240},
    {5,  241},
    {0,  7  },
    {6,  242},
    {6,  243},
    {6,  244},
    {6,  245},
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {0,  0  },
    {19, 246},
    {6,  247},
    {18, 249},
    {18, 250},
    {15, 251},
    {15, 252},
    {15, 253},
    {15, 254},
    {15, 255},
    {15, 27 },
    {15, 28 },
    {15, 29 },
    {15, 30 },
    {15, 256},
    {15, 257},
    {30, 258},
    {30, 259},
    {30, 260},
    {30, 261},
    {13, 262},
    {14, 238},
    {17, 248},
};

static uint32 player_set_state(PLAYER *actor, uint32 state)
{
    FUNCTION_MARKER(0x800513CC, "SLES_007.30");
    static const uint16 base[] = {0, 207, 51, 129, 246, 90, 285, 168, 324};
    uint32 idx;
    actor->state = state;
    idx = (uint16)(2 * (state + (actor->weapon < 9 ? base[actor->weapon] : 0))) / 2;
    if (idx >= sizeof(player_actions) / sizeof(player_actions[0]))
        abort();
    actor->action = player_actions[idx].action;
    return models_start_anim(&actor->anim, player_actions[idx].clip);
}

uint32 player_init(PLAYER *actor, uint32 region, uint32 state)
{
    FUNCTION_MARKER(0x80052B94, "SLES_007.30");
    static const uint16 bones[] = {1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 13};
    static const uint16 radius[] = {600, 700, 700};
    uint32 i;
    actor->skeleton = NULL;
    actor->body = NULL;
    actor->attack = actor->defense = NULL;
    if (!actor->active)
        return 0;
    if (actor->character >= 3)
        abort();
    actor->skeleton = models_create_skeleton(actor->character);
    if (actor->character == 1)
        actor->skeleton->root[1].depth_bias = -32;
    actor->body = collision_create_body();
    actor->body->flags = 0;
    actor->body->height = 2000;
    actor->body->radius = radius[actor->character];
    actor->attack = collision_create_collider();
    actor->attack->hits_players = 0;
    actor->attack->attacker = actor->active - 1;
    actor->defense = collision_create_collider();
    actor->defense->owner = actor->attack->identity;
    actor->defense->player = actor->active - 1;
    for (i = 0; i < sizeof(bones) / sizeof(bones[0]); ++i)
    {
        collision_add_col_mesh(actor->defense, models_get_skeleton_bone(actor->skeleton, bones[i]), i < 2);
    }
    actor->rot.axis[1] = ground_place_on((uint16)region, 64, actor->pos.axis);
    actor->rot.axis[0] = actor->rot.axis[2] = 0;
    actor->motion.axis[0] = actor->motion.axis[2] = 0;
    actor->slide.axis[0] = actor->slide.axis[2] = 0;
    actor->tile = 0xFFFF;
    actor->region = 0;
    actor->surface = 4;
    for (i = 0; i < 4; ++i)
    {
        actor->skeleton->root->pos.axis[i] = actor->pos.axis[i];
    }
    actor->path_region = 0xFFFF;
    actor->speed = actor->slide_speed = 0;
    actor->moving = 0;
    actor->latch = actor->interaction = 0;
    actor->fall.vel = 0;
    actor->fall.gravity = 160;
    actor->fall.landed = 0;
    actor->attacking = actor->vulnerable = 0;
    actor->protection = actor->opponent_timer = actor->input_timer = 0;
    actor->holding = actor->bands = actor->look_ahead = 0;
    actor->weapon_hit = actor->fire_timer = actor->input_count = 0;
    player_equip_weapon(actor, actor->weapon | 0x8000, 24);
    actor->energy = 64;
    actor->voice = 0xFFFF;
    actor->anim.bank = actor->character;
    actor->anim.trail = 0xFFFF;
    actor->anim.track = actor->skeleton->track;
    player_set_state(actor, (uint16)state);
    return effects_spawn_player_indicator(actor->active - 1);
}

uint32 player_reset_campaign(void)
{
    FUNCTION_MARKER(0x800529F4, "SLES_007.30");
    uint32 i, j, active, kind, saved, result = 1;
    for (i = 0; i < 2; ++i)
    {
        PLAYER *object = &players[i];
        active = object->active;
        kind = object->character;
        saved = object->weapon;
        *object = (PLAYER){0};
        object->active = active;
        object->character = kind;
        object->weapon = saved;
        game_progress.rewards[i].stars = 0;
        game_progress.rewards[i].high_score_state = 0;
        game_progress.rewards[i].gold = 0;
        game_progress.rewards[i].shield_frames = 0;
        object->lives = 5;
        object->health = 72;
        for (j = 0; j < 6; ++j)
        {
            object->score[j] = 48;
        }
        object->charges = 3;
        object->uses = 0;
        object->eliminated = 0;
    }
    if (players[0].active)
    {
        result = 2;
    }
    return result;
}

static uint32 player_limit_separation(PLAYER *actor, uint32 slot)
{
    FUNCTION_MARKER(0x80051D38, "SLES_007.30");
    const PLAYER *other = &players[(uint16)slot ^ 1];
    uint32 result = other->active;
    uint32 x, z, distance, angle;
    if (!result)
        return result;
    x = actor->pos.ux + other->pos.ux;
    z = actor->pos.uz + other->pos.uz;
    x = (sint32)x / 2;
    z = (sint32)z / 2;
    distance = geometry_get_vector_len_xz(actor->pos.ux - x, actor->pos.uz - z);
    result = (sint32)distance < 3501;
    if (!result)
    {
        angle = geometry_get_heading_from_delta(actor->pos.ux - x, actor->pos.uz - z, distance);
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)(angle & 4095);
        geometry_workspace.vertex.axis[2] = (uint16)0;
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)3500;
        geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
        actor->pos.ux = x + geometry_workspace.vector.axis[0];
        result = z + geometry_workspace.vector.axis[2];
        actor->pos.uz = result;
    }
    return result;
}

static uint32 player_update_morph(PLAYER *actor)
{
    FUNCTION_MARKER(0x800542D4, "SLES_007.30");
    uint32 ticks = game_frame.number, val;
    if (!(ticks & 7))
    {
        val = (sint16)stage_events.morph[0];
        if (val)
            stage_events.morph[0] = val - 1;
    }
    if (!(game_frame.number & 1))
    {
        val = (sint16)stage_events.morph[1];
        if (val)
            stage_events.morph[1] = val - 1;
    }
    val = stage_events.morph[0] + ((sint32)(actor->skeleton->root[1].pos.uy - stage_events.morph_height[0]) >> 2);
    stage_events.morph[0] = val;
    if (val & 0x8000)
        stage_events.morph[0] = 0;
    if ((sint16)stage_events.morph[0] >= 129)
        stage_events.morph[0] = 128;
    val = stage_events.morph[1] + ((sint32)(actor->skeleton->root[1].pos.uy - stage_events.morph_height[1]) >> 2);
    stage_events.morph[1] = val;
    if (val & 0x8000)
        stage_events.morph[1] = 0;
    if ((sint16)stage_events.morph[1] >= 129)
        stage_events.morph[1] = 128;
    models_apply_morph(0, 67, (sint16)stage_events.morph[0]);
    return models_apply_morph(1, 69, (sint16)stage_events.morph[1]);
}

static uint32 player_update_one(PLAYER *actor, uint32 slot)
{
    FUNCTION_MARKER(0x80054454, "SLES_007.30");

    sint16 landing_effect;
    sint32 result;

    sint32 pushed_y;
    sint32 pushed_z;
    sint32 pushed_pad;
    sint16 hit_angle;
    uint32 base_damage;
    sint32 damage;
    sint32 guard_angle;
    uint8 condition;
    sint32 knockdown_angle;
    sint16 hurt_state;
    sint32 reaction_angle;
    uint32 reaction_roll;
    sint32 path_heading;

    sint32 reward_slot;
    sint16 next_state;
    sint32 combo_buttons;
    sint32 input_idx;
    sint16 pickup_state;
    sint16 carry_flags;
    sint32 dst;
    sint32 distance;
    sint16 bearing;
    sint16 cur_yaw;
    sint16 desired_yaw;
    sint16 walk_dir;
    sint32 grounded;
    sint16 dir;
    sint32 jump_frame;
    sint32 jump_phase;
    sint32 jump_time;
    sint16 air_dir;
    sint32 impulse;
    sint16 drift_dir;
    sint16 landing_dir;
    sint32 carry_region;
    sint16 throw_frame;
    sint32 leap_frame;
    uint32 respawn_y;
    sint32 shield_slot;
    sint32 score_slot;
    sint32 back_frame;
    sint32 back_phase;
    sint32 back_fall;
    sint32 front_frame;
    sint32 front_phase;
    sint32 front_fall;
    sint32 recoil_frame;
    sint16 recoil_heading;
    sint32 attack_speed;
    sint32 charge_frame;
    sint32 charge_time;
    sint32 glow;
    sint32 glow_phase;
    sint32 charge_state;
    sint32 voice;
    sint32 speed;
    sint32 momentum;
    sint32 tile;
    sint32 region_tile;
    sint32 surface_tile;

    uint32 rot_xy;

    uint32 rot_z;
    uint32 pos[3];
    uint32 route_x;

    uint32 route_z;

    slot = (uint16)slot;
    landing_effect = 1;
    result = actor->active;
    if (!actor->active)
        return result;
    if (actor->weapon)
        game_progress.weapon_timer = 0;
    audio_set_sound_distance(actor->pos.ux, actor->pos.uz);
    audio_update_sound_pan(actor->pos.ux, actor->pos.uz);
    if (!game_progress.time_left && actor->vulnerable)
    {
        if (actor->state != 15)
        {
            actor->fall.vel = 0;
            actor->pos.uy = actor->floor;
            player_reset(actor);
            player_set_state(actor, 15);
            audio_play_enemy_death(actor->anim.bank);
            if (!players[slot ^ 1].active)
                player_start_camera(players[slot].skeleton->root[2].pos.axis, players[slot].skeleton->root->pos.axis);
        }
        actor->lives = 0;
        actor->defense->mask = 0;
    }
    if (actor->body->moved)
    {
        pushed_y = actor->body->pos.uy;
        pushed_z = actor->body->pos.uz;
        pushed_pad = actor->body->pos.pad;
        actor->pos.ux = actor->body->pos.ux;
        actor->pos.uy = pushed_y;
        actor->pos.uz = pushed_z;
        actor->pos.pad = pushed_pad;
    }
    actor->flash = 0;
    if (!actor->defense->mask)
        goto read_controls;
    actor->flash = 0x7FFF;
    hit_angle = geometry_get_signed_angle(actor->defense->heading - actor->rot.axis[1]);
    base_damage = (uint8)actor->defense->damage;
    damage = base_damage;
    if (game_progress.rewards[slot].shield_frames)
    {
        damage = base_damage >> 1;
        if (!(base_damage >> 1))
            damage = 1;
    }
    actor->hit_strength = actor->defense->strength;
    if ((uint16)(actor->state - 17) >= 2 && (uint32)(actor->state - 45) >= 2)
        goto take_damage;
    guard_angle = hit_angle;
    if (hit_angle < 0)
        guard_angle = -hit_angle;
    if (guard_angle < 1025)
    {
    take_damage:
        if (damage < actor->health)
            actor->health -= damage;
        else
            actor->health = 0;
        actor->holding = 0;
        if (actor->health)
        {
            if ((actor->defense->damage & 0x8000) == 0 && actor->fall.landed)
            {
                audio_play_enemy_hurt(actor->anim.bank);
                reaction_angle = hit_angle;
                if (hit_angle < 0)
                    reaction_angle = -hit_angle;
                if (reaction_angle < 1024)
                {
                    hurt_state = 10;
                    actor->rot.axis[1] = actor->defense->heading & 0xFFF;
                }
                else
                {
                    actor->rot.axis[1] = actor->defense->heading + 2048 & 0xFFF;
                    reaction_roll = startup_next_random() & 0x7F;
                    if (reaction_roll < 0x2B)
                        player_set_state(actor, 7);
                    if (reaction_roll - 43 < 0x2B)
                        player_set_state(actor, 8);
                    if (reaction_roll < 0x56)
                        goto read_controls;
                    hurt_state = 9;
                }
            }
            else
            {
                player_drop_weapon(actor, damage, 65519);
                knockdown_angle = hit_angle;
                if (hit_angle < 0)
                    knockdown_angle = -hit_angle;
                if (knockdown_angle >= 1024)
                {
                    actor->rot.axis[1] = actor->defense->heading - 2048 & 0xFFF;
                    if ((actor->defense->damage & 0x4000) != 0)
                        actor->fire_timer = 60;
                    audio_play_enemy_hurt(actor->anim.bank);
                    hurt_state = 12;
                }
                else
                {
                    actor->rot.axis[1] = actor->defense->heading;
                    if ((actor->defense->damage & 0x4000) != 0)
                        actor->fire_timer = 60;
                    audio_play_enemy_hurt(actor->anim.bank);
                    hurt_state = 11;
                }
            }
            player_set_state(actor, hurt_state);
        }
        else
        {
            actor->fall.vel = 0;
            actor->pos.uy = actor->floor;
            player_drop_weapon(actor, damage, 65519);
            player_set_state(actor, 15);
            audio_play_enemy_death(actor->anim.bank);
            if (!players[slot ^ 1].active)
                player_start_camera(players[slot].skeleton->root[2].pos.axis, players[slot].skeleton->root->pos.axis);
        }
    }
    else
    {
        actor->rot.axis[1] = actor->defense->heading + 2048 & 0xFFF;
        if (!((uint16)(actor->state - 17) >= 2))
        {
            player_set_state(actor, 18);
            audio_play_block_sound();
        }
    }
read_controls:
    condition = stage_events.controls_enabled != 0;
    actor->buttons = pads[slot].buttons;
    if (!condition)
        actor->buttons = 0;
    actor->buttons &= ~actor->latch;
    actor->latch = (sint16)(actor->latch & pads[slot].buttons);
    actor->attacking = 0;
    actor->portrait = 0;
    if (((sint16)actor->path_region) != -1)
    {
        if (actor->state == 2)
            player_set_state(actor, 0);
        actor->buttons = 0x2000;
        actor->input_timer = 0;
        actor->vulnerable = 0;
        if (actor->surface == 5 && actor->state != 4)
            player_set_state(actor, 4);
    }
    actor->vulnerable = 1;
    if (actor->protection)
    {
        actor->vulnerable = 0;
        actor->protection -= 1;
    }
    if (actor->fall.landed)
    {
        if ((sint32)actor->slide_speed < 8)
            actor->slide_speed = 0;
        else
            actor->slide_speed = (sint32)actor->slide_speed - 8;
    }
    path_heading = (sint16)actor->region;
    actor->moving = 0;
    actor->speed = 0;
    path_heading = ground_get_region_heading(path_heading);
    actor->heading = path_heading;
    if (actor->input_timer)
        (--actor->input_timer);
    if ((uint32)(actor->state - 32) >= 2 && (uint32)(actor->state - 34) >= 2 && (game_frame.number & 0xF) == 0 && actor->energy < 0x40)
    {
        (++actor->energy);
    }
    actor->defense->flags = 0;
    player_process_attack(actor);
    reward_slot = slot;
    if (stage_events.show_results)
    {
        reward_slot = slot;
        if (stage_events.score_phase >= 3)
        {
            if (actor->state != 36)
                player_set_state(actor, 36);
            reward_slot = slot;
        }
    }
    if (game_progress.rewards[reward_slot].shield_frames)
        --game_progress.rewards[reward_slot].shield_frames;
    switch (actor->action)
    {
        case 0:
            if (actor->weapon && !actor->uses)
            {
                player_reset(actor);
                player_set_state(actor, 0);
            }
            if (actor->state == 6 && actor->anim.finished)
                player_set_state(actor, 0);
            if (!actor->fall.landed)
                goto integrate_motion;
            if (((sint16)actor->buttons & 0xF000) != 0)
            {
                if (actor->input_timer)
                {
                    next_state = 2;
                    actor->input_timer = 0;
                    actor->combo = 0;
                }
                else
                {
                    actor->input_timer = 16;
                    next_state = 1;
                }
                goto change_state;
            }
            combo_buttons = (sint16)actor->buttons & 0xF0;
            if (((sint16)actor->buttons & 0xA) == 10)
            {
                if (((sint16)actor->buttons & 0xF0) != 0 && actor->input_count < 7)
                {
                    input_idx = actor->input_count;
                    actor->input_count = input_idx + 1;
                    actor->inputs[input_idx] = combo_buttons;
                    actor->latch |= combo_buttons;
                }
                player_match_combo(actor, combo_buttons);
                goto integrate_motion;
            }
            actor->input_count = 0;
            if (((sint16)actor->buttons & 0x40) != 0)
            {
                next_state = 4;
                actor->input_timer = 0;
                actor->latch |= 0x40;
                goto change_state;
            }
            if (((sint16)actor->buttons & 0x20) == 0)
                goto check_guard;
            if (((sint16)actor->interaction & 2) != 0)
            {
                pickup_state = 3;
            }
            else
            {
                if (((sint16)actor->interaction & 4) == 0)
                {
                    if (((sint16)actor->interaction & 0x18) != 0)
                    {
                        player_reset(actor);
                        carry_flags = actor->interaction;
                        actor->input_timer = 0;
                        carry_flags |= 1u;
                        actor->interaction = carry_flags;
                        actor->latch |= 0x20;
                        if ((carry_flags & 0x10) != 0 && object_targets.front[slot].proximity.distance[slot] >= object_targets.back[slot].proximity.distance[slot])
                        {
                            next_state = 44;
                        }
                        else
                        {
                            next_state = 43;
                        }
                        goto change_state;
                    }
                check_guard:
                    if ((actor->buttons & 8) == 0)
                        goto check_attack;
                    actor->latch |= 8;
                    player_lock_on_object(actor, 768, 6000);
                    next_state = 17;
                    goto change_state;
                }
                player_reset(actor);
                pickup_state = 41;
            }
            actor->input_timer = 0;
            actor->latch |= 0x20;
            player_set_state(actor, pickup_state);
            actor->interaction |= 1;
        integrate_motion:
            if (!actor->portrait && actor->anim.damage)
                actor->portrait = 2;
            speed = actor->speed;
            if (speed)
            {
                geometry_move_along_yaw(actor->pos.axis, speed, actor->motion.axis[1]);
                actor->moving = 1;
            }
            momentum = actor->slide_speed;
            if (momentum)
            {
                geometry_move_along_yaw(actor->pos.axis, momentum, actor->slide.axis[1]);
                if (actor->fall.landed && (game_frame.number & 3) == 0)
                {
                    geometry_workspace.vector.axis[0] = 0;
                    geometry_workspace.vector.axis[1] = 5;
                    geometry_workspace.vector.axis[2] = 0;
                    effects_spawn_spr_particle(actor->pos.axis, geometry_workspace.vector.axis, 2, 5);
                }
                actor->moving = 1;
            }
            models_pose_skeleton(&actor->anim, actor->skeleton);
            if (stage_events.wind_speed)
            {
                player_apply_wind(actor, actor->tile);
            }
            if (models_apply_anim_motion(actor->pos.axis, &actor->anim, actor->rot.axis[1]))
                actor->moving = 1;
#if USE_NET
            if (!online_playing())
#endif
                player_limit_separation(actor, slot);
            ground_get_height(actor->pos.ux, actor->pos.uz, &actor->tile);
            tile = actor->tile;
            if (tile != 0xFFFF)
                ground_constrain_to_path(tile, actor->pos.axis);
            rot_xy = actor->rot.packed[0];
            rot_z = actor->rot.packed[1];
            actor->floor = billboards_align_ground_shadow(actor->pos.axis, 1000, &actor->rot, actor->tile, actor->shadow);
            if (!((sint16)actor->fall.landed))
            {
                if ((sint32)actor->fall.vel >= 0)
                {
                    actor->rot.packed[0] = rot_xy;
                    actor->rot.packed[1] = rot_z;
                }
                else
                {
                    actor->rot.axis[0] = geometry_level_ground_angle(rot_xy, 0);
                    actor->rot.axis[2] = geometry_level_ground_angle(rot_z, 0);
                }
            }
            collision_apply_actor_gravity(&actor->fall, actor->pos.axis, actor->floor, landing_effect);
            region_tile = actor->tile;
            if (region_tile == 0xFFFF)
            {
                actor->region = 0;
            }
            else
            {
                surface_tile = actor->tile;
                actor->region = ground_get_tile(region_tile)->region;
                actor->surface = ground_get_tile(surface_tile)->type;
            }
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                actor->body->pos.axis[axis] = actor->pos.axis[axis];
            }
            actor->body->yaw = actor->rot.axis[1];
            collision_register_body(actor->body);
            if (actor->vulnerable)
                collision_register_defense(actor->defense);
            else
                actor->defense->mask = 0;
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                actor->skeleton->root->pos.axis[axis] = actor->pos.axis[axis];
            }
            actor->skeleton->root->rot = actor->rot;
            models_advance_anim(&actor->anim);
            camera_add_player_target(actor);
            if (actor->look_ahead)
                actor->look_ahead -= 128;
            result = 1;
            if (actor->character == 1)
                return player_update_morph(actor);
            return result;
        case 1:
            dst = (sint16)actor->path_region;
            if (dst != -1)
            {
                if ((sint16)actor->region == dst)
                    goto finish_route;
                goto follow_route;
            }
            if ((actor->buttons & 0x40) != 0)
            {
                next_state = 4;
                actor->input_timer = 0;
                actor->latch |= 0x40;
                goto change_state;
            }
            walk_dir = player_get_input_heading(actor);
            if (walk_dir == 1)
                player_set_state(actor, 0);
            else
                actor->rot.axis[1] = geometry_level_ground_angle(actor->rot.axis[1], walk_dir + actor->heading & 0xFFF);
        check_attack:
            player_start_attack(actor);
            goto integrate_motion;
        case 2:
            actor->look_ahead = 1024;
            grounded = (sint16)actor->fall.landed;
            (++actor->combo);
            if (grounded)
            {
                if ((actor->buttons & 0x40) != 0)
                {
                    next_state = 5;
                    actor->latch |= 0x40;
                    goto change_state;
                }
            }
            dir = player_get_input_heading(actor);
            if (dir != 1)
                goto turn_from_input;
            if (actor->combo < 0x1F)
                next_state = 0;
            else
                next_state = 6;
            goto change_state;
        case 3:
            actor->vulnerable = 0;
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 4:
            jump_frame = actor->anim.frame;
            jump_phase = (uint32)jump_frame << 16;
            if ((uint32)(jump_frame - 26) >= 9)
                goto check_jump_height;
            if ((actor->buttons & 0x80) != 0)
            {
                actor->latch |= 0x80;
                player_lock_on_object(actor, 768, 10000);
                next_state = 19;
                goto change_state;
            }
            jump_phase = (uint32)jump_frame << 16;
        check_jump_height:
            jump_time = jump_phase >> 16;
            if (!(jump_phase >> 16 >= 19))
            {
                air_dir = player_get_input_heading(actor);
                if (air_dir != 1)
                    actor->rot.axis[1] = geometry_level_ground_angle(actor->rot.axis[1], air_dir + actor->heading & 0xFFF);
                if (jump_time == 18)
                {
                    impulse = -2700;
                    if (actor->surface == 5)
                        impulse = -3200;
                    actor->fall.vel = impulse;
                }
            }
            if ((uint16)(jump_frame - 18) >= 0xBu)
                goto check_landing;
            if ((sint16)jump_frame == 28 && (sint32)actor->fall.vel < 0)
                actor->anim.frame = 27;
            drift_dir = player_get_input_heading(actor);
            if (drift_dir != 1)
            {
                actor->rot.axis[1] = geometry_level_ground_angle(actor->rot.axis[1], drift_dir + actor->heading & 0xFFF);
                actor->speed = 100;
                actor->motion.axis[0] = 0;
                actor->motion.axis[2] = 0;
                actor->motion.axis[1] = drift_dir + actor->heading & 0xFFF;
                if (actor->surface == 5)
                {
                    actor->speed = 150;
                check_landing:;
                }
            }
            if ((uint16)(jump_frame - 29) < 0xBu)
            {
                if ((sint16)jump_frame == 34 && !actor->fall.landed)
                    actor->anim.frame = 33;
                landing_dir = player_get_input_heading(actor);
                if (landing_dir != 1)
                {
                    actor->rot.axis[1] = geometry_level_ground_angle(actor->rot.axis[1], landing_dir + actor->heading & 0xFFF);
                    actor->slide.axis[0] = 0;
                    actor->motion.axis[0] = 0;
                    actor->slide.axis[2] = 0;
                    actor->motion.axis[2] = 0;
                    actor->slide.axis[1] = (sint16)(landing_dir + actor->heading & 0xFFF);
                    actor->motion.axis[1] = actor->slide.axis[1];
                    if ((sint16)jump_frame == 39)
                        actor->slide_speed = 100;
                    else
                        actor->speed = 100;
                }
            }
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 5:
            leap_frame = actor->anim.frame;
            if ((uint32)(leap_frame - 8) < 9 && (actor->buttons & 0x80) != 0)
            {
                actor->latch |= 0x80;
                player_lock_on_object(actor, 768, 10000);
                next_state = 20;
                goto change_state;
            }
            actor->speed = 200;
            actor->slide.axis[0] = 0;
            actor->motion.axis[0] = 0;
            actor->slide.axis[2] = 0;
            actor->motion.axis[2] = 0;
            actor->slide.axis[1] = actor->rot.axis[1];
            actor->motion.axis[1] = actor->rot.axis[1];
            if ((sint16)leap_frame == 1)
            {
                actor->fall.vel = -2200;
            }
            if ((uint16)(leap_frame - 2) >= 7u)
                goto check_leap_fall;
            if ((sint16)leap_frame == 8)
            {
                if ((sint32)actor->fall.vel < 0)
                {
                    actor->anim.frame = 7;
                check_leap_fall:;
                }
            }
            if ((uint16)(leap_frame - 9) >= 0xCu)
                goto finish_leap;
            if ((sint16)leap_frame == 20)
            {
                if (!actor->fall.landed)
                {
                    actor->anim.frame = 19;
                finish_leap:;
                }
            }
            if (((sint32)((uint32)leap_frame << 16)) >> 16 >= 21)
            {
                actor->speed = 0;
                actor->slide_speed = 50;
            }
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 6:
            if (actor->state == 18)
                actor->defense->flags = 1;
            recoil_frame = (sint16)actor->anim.frame;
            if (recoil_frame < 8)
            {
                actor->vulnerable = 0;
                actor->portrait = 1;
            }
            if (recoil_frame == 2)
            {
                actor->slide.axis[0] = 0;
                actor->slide.axis[2] = 0;
                if (actor->state == 10)
                    recoil_heading = actor->rot.axis[1] & 0xFFF;
                else
                    recoil_heading = actor->rot.axis[1] + 2048 & 0xFFF;
                actor->slide.axis[1] = recoil_heading;
                actor->slide_speed = actor->hit_strength;
            }
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 7:
            front_frame = (sint16)actor->anim.frame;
            landing_effect = 0;
            actor->vulnerable = 0;
            if (front_frame < 8)
                actor->portrait = 1;
            front_phase = (uint32)front_frame << 16;
            if (front_frame >= 7)
            {
                if (front_frame < 43)
                {
                    actor->motion.axis[0] = 0;
                    actor->motion.axis[2] = 0;
                    actor->speed = 150;
                    actor->motion.axis[1] = actor->rot.axis[1] & 0xFFF;
                }
                front_phase = (uint32)front_frame << 16;
                if (front_frame == 43)
                {
                    actor->slide.packed[0] = actor->motion.packed[0];
                    actor->slide.packed[1] = actor->motion.packed[1];
                    actor->slide_speed = 100;
                    front_phase = 2818048;
                }
            }
            front_fall = (uint32)front_frame << 16;
            if (!(front_phase >> 16 != 22))
            {
                front_fall = (uint32)front_frame << 16;
                if (!actor->fall.landed)
                {
                    actor->anim.frame = 21;
                    front_fall = 1376256;
                }
            }
            if (front_fall >> 16 == 28 || front_fall >> 16 == 40)
                player_play_landing_impact(actor->pos.axis, 0x40);
            if (!actor->anim.finished)
                goto reset_recovery;
            if ((uint16)(++actor->combo) < 0xBu)
                goto integrate_motion;
            actor->combo = 0;
            if (!actor->health)
                goto begin_death;
            next_state = 13;
            goto change_state;
        case 8:
            back_frame = (sint16)actor->anim.frame;
            landing_effect = 0;
            actor->vulnerable = 0;
            if (back_frame < 8)
                actor->portrait = 1;
            back_phase = (uint32)back_frame << 16;
            if (back_frame >= 7)
            {
                if (back_frame < 43)
                {
                    actor->motion.axis[0] = 0;
                    actor->motion.axis[2] = 0;
                    actor->speed = 150;
                    actor->motion.axis[1] = actor->rot.axis[1] - 2048 & 0xFFF;
                }
                back_phase = (uint32)back_frame << 16;
                if (back_frame == 43)
                {
                    actor->slide.packed[0] = actor->motion.packed[0];
                    actor->slide.packed[1] = actor->motion.packed[1];
                    actor->slide_speed = 80;
                    back_phase = 2818048;
                }
            }
            back_fall = (uint32)back_frame << 16;
            if (!(back_phase >> 16 != 17))
            {
                back_fall = (uint32)back_frame << 16;
                if (!actor->fall.landed)
                {
                    actor->anim.frame = 16;
                    back_fall = 0x100000;
                }
            }
            if (back_fall >> 16 == 33 || back_fall >> 16 == 42)
                player_play_landing_impact(actor->pos.axis, 0x40);
            if (!actor->anim.finished)
                goto reset_recovery;
            if ((uint16)(++actor->combo) < 0xBu)
                goto integrate_motion;
            actor->combo = 0;
            if (actor->health)
            {
                next_state = 14;
                goto change_state;
            }
        begin_death:
            actor->state = 15;
            actor->action = 11;
            goto integrate_motion;
        case 9:
            actor->vulnerable = 0;
            if (!actor->anim.finished)
                goto integrate_motion;
            if (actor->health < 0xC && (startup_next_random() & 0x7F) >= 0x40)
            {
                player_set_state(actor, 16);
                actor->combo = 120;
                goto integrate_motion;
            }
            if (stage_events.player_mode == 2)
                stage_events.hint_frame = 0;
            next_state = 0;
            goto change_state;
        case 0xA:
            actor->vulnerable = 0;
            if (!actor->anim.finished)
                goto integrate_motion;
            if (stage_events.player_mode == 2)
                stage_events.hint_frame = 0;
            next_state = 0;
            goto change_state;
        case 0xB:
            actor->vulnerable = 0;
            if (actor->anim.finished)
            {
                camera_end_special(players[slot].skeleton->root[2].pos.axis);
                if ((uint16)(++actor->combo) >= 0x3Du)
                {
                    actor->health = 72;
                    if (actor->lives)
                    {
                        respawn_y = actor->pos.uy - 8000;
                        (--actor->lives);
                        actor->pos.uy = respawn_y;
                        player_set_state(actor, 0);
                        effects_spawn_player_indicator(actor->active - 1);
                        effects_spawn_respawn_bursts(actor->pos.axis, actor->attack, actor->defense->identity);
                        shield_slot = actor->active;
                        actor->protection = 90;
                        game_progress.rewards[shield_slot - 1].shield_frames = 0;
                    }
                    else
                    {
                        score_slot = actor->active;
                        actor->eliminated = 1;
                        if (!game_progress.rewards[score_slot - 1].high_score_state)
                            game_progress.rewards[score_slot - 1].high_score_state = 1;
                        if (players[actor->active - 1 ^ 1].active)
                            actor->active = 0;
                    }
                }
            }
            else
            {
            reset_recovery:
                actor->combo = 0;
            }
            goto integrate_motion;
        case 0xC:
            if (actor->combo)
                (--actor->combo);
            if ((actor->buttons & 0x8000) != 0)
            {
                actor->latch |= 0x8000;
                if (actor->combo < 0x11)
                    actor->combo = 0;
                else
                    actor->combo -= 16;
            }
            if ((actor->buttons & 0x2000) != 0)
            {
                actor->latch |= 0x2000;
                if (actor->combo < 0x11)
                    actor->combo = 0;
                else
                    actor->combo -= 16;
            }
            if (!actor->combo)
            {
                player_set_state(actor, 0);
                if (stage_events.player_mode == 2)
                    stage_events.hint_frame = 0;
            }
            goto integrate_motion;
        case 0xD:
            if (actor->state == 36 && actor->anim.frame == 12)
                enemy_play_taunt(actor->anim.bank);
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0xE:
            if ((sint16)actor->path_region == -1)
                goto integrate_motion;
            if ((sint16)actor->region != (sint16)actor->path_region)
                goto follow_route;
            actor->path_region = -1;
            next_state = 36;
            goto change_state;
        case 0xF:
            actor->attacking = 1;
            player_lock_on_object(actor, 768, 10000);
            player_advance_combo(actor);
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0x10:
            stage_events.player_protected |= 1;
            actor->vulnerable = 0;
            player_lock_on_object(actor, 768, 10000);
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0x11:
            if (!actor->anim.finished && !actor->buttons)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0x12:
            actor->attacking = 1;
            actor->motion.packed[0] = actor->rot.packed[0];
            actor->motion.packed[1] = actor->rot.packed[1];
            attack_speed = 200;
            if (actor->state == 19)
                attack_speed = 64;
            actor->speed = attack_speed;
            if (!actor->fall.landed)
                goto integrate_motion;
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0x13:
            actor->defense->flags = 1;
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0x14:
            if (!actor->holding)
            {
                next_state = 0;
                goto change_state;
            }
            next_state = 40;
            if (((sint16)actor->buttons & 0xF000) != 0)
                goto change_state;
            if (((sint16)actor->buttons & 0x80) == 0)
                goto integrate_motion;
            next_state = 42;
            actor->latch |= 0x80;
            goto change_state;
        case 0x15:
            carry_region = (sint16)actor->path_region;
            if (carry_region != -1)
            {
                if ((sint16)actor->region != carry_region)
                {
                follow_route:
                    ground_interpolate_path(actor->path_region, actor->path_pos, pos);
                    route_x = pos[0];
                    route_z = pos[2];
                    route_x -= actor->pos.ux;
                    route_z -= actor->pos.uz;
                    distance = geometry_get_vector_len_xz(route_x, route_z);
                    bearing = geometry_get_heading_from_delta(route_x, route_z, distance);
                    cur_yaw = actor->rot.axis[1];
                    desired_yaw = bearing & 0xFFF;
                    goto turn_player;
                }
            finish_route:
                actor->path_region = -1;
                goto integrate_motion;
            }
            if (!actor->holding)
            {
                next_state = 0;
                goto change_state;
            }
            dir = player_get_input_heading(actor);
            if (dir == 1)
            {
                next_state = 39;
                goto change_state;
            }
            goto turn_from_input;
        case 0x16:
            actor->vulnerable = 0;
            if (actor->anim.frame == 50)
            {
                if (!actor->holding)
                {
                    next_state = 0;
                    goto change_state;
                }
            }
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 39;
            goto change_state;
        case 0x17:
            throw_frame = actor->anim.frame;
            actor->attacking = 1;
            player_lock_on_object(actor, 768, 10000);
            if (throw_frame == 19)
                actor->holding = 0;
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 0;
            goto change_state;
        case 0x18:
            actor->vulnerable = 0;
            player_face_front_target(actor);
            if (actor->anim.frame == 11)
                player_grab_front_enemy(actor);
            if (!actor->anim.finished)
                goto integrate_motion;
            if (actor->holding)
                next_state = 39;
            else
                next_state = 0;
            goto change_state;
        case 0x19:
            actor->vulnerable = 0;
            if (!actor->holding)
            {
                player_face_back_target(actor);
                if (actor->anim.frame >= 0xB)
                    player_grab_back_enemy(actor);
            }
            if (!actor->anim.finished)
                goto integrate_motion;
            next_state = 45;
            goto change_state;
        case 0x1A:
            actor->defense->flags = 1;
            if (!actor->holding)
            {
                next_state = 0;
                goto change_state;
            }
            next_state = 46;
            if (((sint16)actor->buttons & 0xF000) != 0)
                goto change_state;
            if (((sint16)actor->buttons & 0x80) == 0)
                goto integrate_motion;
            next_state = 47;
            actor->latch |= 0x80;
            goto change_state;
        case 0x1B:
            actor->defense->flags = 1;
            if (actor->holding)
            {
                dir = player_get_input_heading(actor);
                if (dir != 1)
                {
                turn_from_input:
                    cur_yaw = actor->rot.axis[1];
                    desired_yaw = dir + actor->heading & 0xFFF;
                turn_player:
                    actor->rot.axis[1] = geometry_level_ground_angle(cur_yaw, desired_yaw);
                    goto integrate_motion;
                }
                next_state = 45;
            }
            else
            {
                next_state = 0;
            }
        change_state:
            player_set_state(actor, next_state);
            goto integrate_motion;
        case 0x1C:
            actor->attacking = 1;
            if (!actor->anim.finished)
                goto integrate_motion;
            actor->holding = 0;
            next_state = 0;
            goto change_state;
        case 0x1D:
            actor->vulnerable = 0;
            ++stage_events.special_tick;
            if (stage_events.special_tick != 120)
                goto integrate_motion;
            next_state = 0;
            stage_events.special_active = 0;
            stage_events.slow_disp = 0;
            goto change_state;
        case 0x1E:
            charge_frame = (sint16)actor->anim.frame;
            charge_time = charge_frame;
            if (charge_frame == 1)
            {
                actor->voice = audio_reserve_sound_voice();
                audio_queue_sound(1, actor->voice, 30, 1200, 32000, 512);
            }
            if (charge_frame >= 32)
                charge_time = 31;
            glow = 31 - charge_time;
            glow_phase = (uint32)(31 - charge_time) << 16;
            if ((game_frame.number & 3) == 0)
            {
                game_frame.flash[2] = 8 * glow;
                game_frame.flash[1] = 8 * glow;
                game_frame.flash[0] = 4 * glow;
                game_frame.flash_step = 32;
                glow_phase = (uint32)glow << 16;
            }
            if (glow_phase && (game_frame.number & 1) != 0)
                actor->flash = glow | (uint16)glow << 10 | 32 * glow;
            charge_state = actor->state;
            stage_events.player_protected |= 1;
            actor->vulnerable = 0;
            if (charge_state != 35)
                player_lock_on_object(actor, 768, 10000);
            if (!actor->anim.finished)
                goto integrate_motion;
            voice = actor->voice;
            if (voice != 0xFFFF)
            {
                audio_release_sound_voice(voice);
                audio_queue_sound(4, actor->voice, 0, 0, 0, 0);
                actor->voice = -1;
            }
            next_state = 0;
            goto change_state;
        default:
            goto integrate_motion;
    }
}

uint32 player_update(void)
{
    FUNCTION_MARKER(0x80056C28, "SLES_007.30");

    stage_events.player_protected = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        PLAYER tmp = players[i];
        player_update_one(&tmp, i);
        players[i] = tmp;
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        PLAYER *actor = &players[i];
        if (actor->active)
        {
            MESH *root = actor->skeleton->root;
            lighting_set_ground_light(actor->tile);
            if (actor->character == 1)
            {
                stage_events.morph_height[0] = root[1].pos.uy;
                stage_events.morph_height[1] = root[1].pos.uy;
            }
            if (actor->fire_timer)
            {
                uint32 phase = game_frame.number >> 1 & 1;
                --actor->fire_timer;
                mesh_render_draw_flash(root, phase ? 16 : 192, phase ? 0 : 32, 0);
                player_draw_burning(actor);
            }
            else
            {
                if (!(actor->protection & 1))
                {
                    if (actor->flash)
                        mesh_render_draw_flash(root, actor->flash >> 7 & 248, actor->flash >> 2 & 248, 8 * (actor->flash & 31));
                    else
                        mesh_render_draw_vertex_lit(root);
                }
                if (!hd_enabled())
                    billboards_draw_ground_shadow(actor->shadow);
                if (actor->weapon == 8 && !(game_frame.number & 3))
                {
                    uint32 color, size, variant;
                    const uint32 *pos = root[9].pos.axis;
                    for (uint32 axis = 0; axis < 4; ++axis)
                    {
                        geometry_workspace.vector.axis[axis] = pos[axis];
                    }
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        geometry_workspace.vector.axis[axis] -= 127;
                    }
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        geometry_workspace.vector.axis[axis] += (uint8)startup_next_random();
                    }
                    color = startup_next_random() & 3;
                    size = startup_next_random() & 1 | 4;
                    variant = startup_next_random() & 1;
                    static const uint8 colors[4][3] = {
                        {64,  96,  128},
                        {128, 96,  64 },
                        {64,  128, 96 },
                        {96,  128, 64 },
                    };
                    effects_spawn_particle_cloud(geometry_workspace.vector.axis, -20, 4, size, variant, colors[color][0], colors[color][1], colors[color][2]);
                }
            }
            if (actor->anim.trail != 0xFFFF)
                display_append_trail(actor->anim.trail, models_get_skeleton_bone(actor->skeleton, actor->anim.trail_bone), actor->anim.trail_shape);
            if (actor->character == 1)
                player_update_morph(actor);
        }
    }
    return 0;
}
