#include "projectiles.h"
#include "hd.h"
#include "animated_surface.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "ovl_gallery.h"
#include "player.h"
#include "startup.h"
#include "textures.h"

#include "xport.h"
#include <stdlib.h>

static uint32 projectiles_aim_at_nearest_player(const uint32 *pos, uint32 *target);

void projectiles_update_mesh(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x800399C0, "SLES_007.30");
    MESH *mesh = node->shot.mesh;
    COLLIDER *col;
    uint32 timer, vel, floor, region, i;
    uint32 x, z;
    collision_measure_player_distances(mesh->pos.axis, &nearby);
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    col = node->shot.col;
    if (col->mask)
    {
        if (!col->flags)
        {
            if (node->shot.damage & 0x4000)
            {
                player_play_impact_sound(700);
                animated_surface_spawn_burst_sequence(mesh->pos.axis, 3, 6, 1);
            }
            goto destroy;
        }
        vel = node->shot.vel.ux;
        node->shot.fall.gravity = 100;
        node->shot.reflected = 1;
        z = node->shot.vel.uz;
        node->shot.vel.ux = (sint32)(0 - vel) / 2;
        node->shot.vel.uz = (sint32)(0 - z) / 2;
    }
    timer = node->shot.timer;
    if (timer != 0xFFFF)
    {
        node->shot.timer = timer - 1;
        if (!timer)
        {
            if (node->shot.damage & 0x4000)
            {
                player_play_impact_sound(700);
                animated_surface_spawn_burst_sequence(mesh->pos.axis, 3, 6, 1);
            }
            goto destroy;
        }
    }
    mesh->pos.ux += node->shot.vel.ux;
    z = mesh->pos.uz;
    mesh->pos.uy += node->shot.vel.uy;
    z += node->shot.vel.uz;
    x = mesh->pos.ux;
    mesh->pos.uz = z;
    floor = ground_get_height(x, z, &node->shot.region);
    node->shot.floor = floor;
    collision_apply_gravity(&node->shot.fall, mesh->pos.axis, floor, 1);
    if (node->shot.fall.landed)
    {
        if (node->shot.flags & 4)
        {
            effects_request_scr_shake(8);
            game_frame.flash[0] = 64;
            game_frame.flash_step = 4;
            player_play_impact_sound(700);
            animated_surface_spawn_burst_sequence(mesh->pos.axis, 3, 7, 0);
            for (i = 0; i < 3; ++i)
            {
                effects_spawn_debris(mesh->pos.axis, 36, startup_next_random() & 4095, 1, 0, 50);
            }
            projectiles_spawn_attack_sphere(mesh->pos.axis, 2000, (uint8)node->shot.damage | 0xC000, 4, 20, 0, 0);
        }
        else
        {
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[1] = 5;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 2, 4);
        }
        goto destroy;
    }
    region = node->shot.region;
    if (region != 0xFFFF && ground_constrain_to_path(region, mesh->pos.axis))
    {
        if (node->shot.timer == 0xFFFF)
            node->shot.timer = 4;
    }
    billboards_align_ground_shadow(mesh->pos.axis, 500, &mesh->rot, node->shot.region, node->shot.shadow);
    if (node->shot.reflected)
        node->shot.col->mask = 0;
    else
    {
        node->shot.col->damage = node->shot.damage;
        node->shot.col->heading = node->shot.yaw;
        node->shot.col->strength = node->shot.strength;
        collision_register_attack(node->shot.col);
    }
    billboards_draw_model_shadow(node->shot.shadow);
    lighting_set_ground_light(node->shot.region);
    if (!(node->shot.damage & 0x4000))
    {
        mesh_render_draw_lit(mesh);
        return;
    }
    mesh_render_draw_flash(mesh, 255, (game_frame.number & 1) ? 0 : 128, 0);
    lighting_queue_point_light(mesh->pos.axis, 256, 128, 0);
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = 0;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 2, 4);
    return;

destroy:
    objects_release_mesh_projectile(node);
    objects_recycle(node);
    return;
}

static void projectiles_copy_vector(uint32 *dst, const uint32 *src)
{
    uint32 x = src[0], y = src[1], z = src[2], pad = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
    dst[3] = pad;
}

void projectiles_update_falling_rock(OBJECT *node)
{
    FUNCTION_MARKER(0x8003A9BC, "SLES_007.30");
    MESH *root = node->drop.root, *mesh = node->drop.mesh;
    COLLIDER *col;
    uint32 floor_height, volume, i, random, phase;
    audio_set_sound_distance(root->pos.ux, root->pos.uz);
    audio_update_sound_pan(root->pos.ux, root->pos.uz);
    if (node->drop.fall.landed)
    {
        audio_release_sound_voice(node->drop.voice);
        player_play_impact_sound(700);
        for (i = 0; i < 3; ++i)
        {
            random = startup_next_random();
            effects_spawn_debris(root->pos.axis, 36, ((sint16)root->rot.axis[1]) + (random & 1023) - 2560, 1, 0, 50);
        }
        objects_release_rolling_trap(node);
        objects_recycle(node);
        return;
    }
    floor_height = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    node->drop.floor = floor_height;
    collision_apply_gravity(&node->drop.fall, root->pos.axis, floor_height, 1);
    mesh->rot.axis[0] = mesh->rot.axis[0] - 128 & 4095;
    phase = game_frame.number & 7;
    mesh->rot.axis[1] = mesh->rot.axis[1] + 32 & 4095;
    if (!phase)
    {
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[1] = -20;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_spr_particle(root->pos.axis, geometry_workspace.vector.axis, 3, 7);
        effects_request_scr_shake(4);
        volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, node->drop.voice, 23, 500, volume, (uint16)sound_pan);
    }
    billboards_align_ground_shadow(root->pos.axis, 1500, &root->rot, node->drop.region, node->drop.shadow);
    phase = (game_frame.number & 1) << 10;
    col = node->drop.col;
    col->damage = 0x8008;
    col = node->drop.col;
    col->heading = root->rot.axis[1] + phase - 512 & 4095;
    col = node->drop.col;
    col->strength = 80;
    collision_register_attack(node->drop.col);
    billboards_draw_model_shadow(node->drop.shadow);
    floor_height = node->drop.floor;
    camera_add_target(root->pos.ux, root->pos.uz, floor_height, ((sint32)(root->pos.uy - floor_height) >> 1) + floor_height, 0);
    effects_add_radar_marker(root->pos.axis, 1);
    lighting_set_ground_light(node->drop.region);
    mesh_render_draw_vertex_lit(root);
}

void projectiles_update_falling_assembly(OBJECT *node)
{
    FUNCTION_MARKER(0x8003E6BC, "SLES_007.30");
    MESH *root = node->drop.root, *mesh = node->drop.mesh;
    COLLIDER *col;
    uint32 floor_height, volume, i, random, phase;
    audio_set_sound_distance(root->pos.ux, root->pos.uz);
    audio_update_sound_pan(root->pos.ux, root->pos.uz);
    if (node->drop.fall.landed)
    {
        audio_release_sound_voice(node->drop.voice);
        player_play_impact_sound(700);
        for (i = 0; i < 3; ++i)
        {
            random = startup_next_random();
            effects_spawn_debris(root->pos.axis, 36, ((sint16)root->rot.axis[1]) + (random & 1023) - 2560, 1, 0, 50);
        }
        objects_release_falling_assembly(node);
        objects_recycle(node);
        return;
    }
    floor_height = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    node->drop.floor = floor_height;
    collision_apply_gravity(&node->drop.fall, root->pos.axis, floor_height, 1);
    mesh->rot.axis[0] = mesh->rot.axis[0] - 128 & 4095;
    phase = game_frame.number & 7;
    mesh->rot.axis[1] = mesh->rot.axis[1] + 32 & 4095;
    if (!phase)
    {
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[1] = -20;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_spr_particle(root->pos.axis, geometry_workspace.vector.axis, 3, 7);
        effects_request_scr_shake(4);
        volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, node->drop.voice, 23, 500, volume, (uint16)sound_pan);
    }
    billboards_align_ground_shadow(root->pos.axis, 1500, &root->rot, node->drop.region, node->drop.shadow);
    phase = (game_frame.number & 1) << 10;
    col = node->drop.col;
    col->damage = 0x8008;
    col = node->drop.col;
    col->heading = root->rot.axis[1] + phase - 512 & 4095;
    col = node->drop.col;
    col->strength = 80;
    collision_register_attack(node->drop.col);
    billboards_draw_model_shadow(node->drop.shadow);
    floor_height = node->drop.floor;
    camera_add_target(root->pos.ux, root->pos.uz, floor_height, ((sint32)(root->pos.uy - floor_height) >> 1) + floor_height, 0);
    effects_add_radar_marker(root->pos.axis, 1);
    lighting_set_ground_light(node->drop.region);
    mesh_render_draw_lit(root);
    return;
}

uint32 projectiles_spawn_falling_rock(MESH *model, uint64 owner)
{
    FUNCTION_MARKER(0x80029A18, "SLES_007.30");
    uint32 vector[4];
    OBJECT *node;
    MESH *parent, *child;
    COLLIDER *collider;
    uint32 result;
    uint16 tile_data[4];
    tile_data[0] = 0xFFFF;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    result = startup_next_random();
    geometry_workspace.vertex.axis[1] = (uint16)(model->rot.axis[1] + (result & 2047) - 1024);
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    result = startup_next_random();
    geometry_workspace.vertex.axis[2] = (uint16)((result & 1023) + 3000);
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, vector);
    vector[0] += model->pos.ux;
    vector[1] += model->pos.uy;
    vector[2] += model->pos.uz;
    result = startup_next_random();
    vector[1] -= 7000 + ((result & 63) << 6);
    ground_get_height(vector[0], vector[2], tile_data);
    if (tile_data[0] == 0xFFFF)
        return 0xFFFF;
    node = objects_allocate();
    if (!node)
        return 41;
    node->kind = 41;
    parent = models_create_mesh();
    child = models_create_mesh();
    models_bind_mesh_model(35, child);
    models_set_mesh_rot_order(parent, 1);
    models_attach_mesh(parent, child, 0, (uint16)-825, 0);
    collider = collision_create_collider();
    node->drop.col = collider;
    collision_add_col_mesh(collider, child, 0);
    collider->attacker = 0xFFFF;
    collider->owner = owner;
    node->drop.fall.vel = 0;
    node->drop.fall.gravity = 150;
    node->drop.fall.landed = 0;
    parent->rot.axis[0] = 0;
    parent->rot.axis[2] = 0;
    parent->rot.axis[1] = startup_next_random() & 0xFFF;
    parent->pos.ux = vector[0];
    parent->pos.uy = vector[1];
    parent->pos.uz = vector[2];
    /* Native vector padding replaces the unwritten guest stack word */
    parent->pos.pad = 0;
    node->drop.root = parent;
    node->drop.mesh = child;
    node->drop.region = tile_data[0];
    result = audio_reserve_sound_voice();
    node->drop.voice = result;
    return result;
}

uint32 projectiles_spawn_homing(const uint32 *pos, uint32 yaw, uint32 mode, uint32 variant, COLLIDER *src_collider, uint64 owner, uint32 val, uint32 attach_mode)
{
    FUNCTION_MARKER(0x8002A270, "SLES_007.30");
    uint16 tile_data[4];
    OBJECT *node;
    MESH *mesh;
    COLLIDER *collider;
    uint32 result;
    tile_data[0] = 0xFFFF;
    node = objects_allocate();
    if (!node)
        return 51;
    node->kind = 51;
    node->magic.model = (MODEL_RESOURCE){0};
    mesh = models_create_mesh();
    projectiles_copy_vector(mesh->pos.axis, pos);
    node->magic.floor = ground_get_height(pos[0], pos[2], tile_data);
    node->magic.model.col_radius = 500;
    node->magic.model.radius = 500;
    node->magic.model.center_count = 1;
    node->magic.model.centers[0].axis[0] = 0;
    node->magic.model.centers[0].axis[1] = 0;
    node->magic.model.centers[0].axis[2] = 0;
    mesh->model = &node->magic.model;
    models_build_mesh_rot(mesh);
    collider = collision_create_collider();
    node->magic.col = collider;
    collision_add_col_mesh(collider, mesh, (uint8)attach_mode);
    if (src_collider)
    {
        collider->attacker = src_collider->attacker;
        collider->hits_players = src_collider->hits_players;
    }
    else
        collider->attacker = 0xFFFF;
    collider->owner = owner;
    node->magic.mesh = mesh;
    projectiles_copy_vector(node->magic.target.axis, pos);
    node->magic.yaw = yaw;
    node->magic.roll = 0;
    node->magic.pitch = 0;
    node->magic.voice = 0xFFFF;
    mode = (uint16)mode;
    if (!mode)
    {
        node->magic.speed = 200;
        node->magic.remaining = 30;
        node->magic.vertical = 0;
        node->magic.reflect = 1;
        node->magic.voice = audio_reserve_sound_voice();
        result = audio_queue_sound(1, node->magic.voice, 29, 500, 16000, 512);
    }
    else
    {
        result = 400;
        if (mode == 1)
        {
            node->magic.speed = 400;
            result = 30;
            node->magic.vertical = 0;
            node->magic.remaining = 30;
            node->magic.reflect = 0;
        }
    }
    node->magic.mode = mode;
    node->magic.variant = variant;
    node->magic.damage = val;
    node->magic.tick = 0;
    return result;
}

uint32 projectiles_spawn_ground_burst(const uint32 *pos, uint32 yaw, uint32 kind, uint32 angle, COLLIDER *owner, uint64 target)
{
    FUNCTION_MARKER(0x8002AB88, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 result;
    if (!node)
        return 53;
    node->kind = 53;
    result = pos[0];
    projectiles_copy_vector(node->burst.pos.axis, pos);
    node->burst.yaw = yaw;
    node->burst.tick = 0;
    node->burst.remaining = angle;
    node->src = collision_retain_collider(owner);
    node->burst.owner = target;
    node->burst.damage = kind;
    return result;
}

uint32 projectiles_spawn_enemy_arc(MESH *origin, uint32 yaw, uint32 flags, COLLIDER *src, uint64 owner, uint32 type)
{
    FUNCTION_MARKER(0x8002A7AC, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 i, z, input_z;
    if (!node)
        return 0;
    node->kind = type & 0xFFFF;
    node->origin = models_retain_origin(origin);
    const uint32 *pos = origin->pos.axis;
    node->arc.count = 1;
    node->arc.heading = yaw;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)yaw;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)6000;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, node->arc.end.axis);
    for (i = 0; i < 2; ++i)
    {
        node->arc.end.axis[i] += pos[i];
    }
    z = node->arc.end.uz;
    input_z = pos[2];
    node->src = collision_retain_collider(src);
    node->arc.owner = owner;
    node->arc.damage = flags;
    node->arc.age = 0;
    node->arc.end.uz = z + input_z;
    node->arc.voice = audio_reserve_sound_voice();
    return audio_queue_sound(1, node->arc.voice, 57, 800, 32000, 512);
}

uint32 projectiles_spawn_flame_jet(MESH *origin, uint32 yaw, uint32 flags, COLLIDER *src, uint64 owner, const uint16 *state)
{
    FUNCTION_MARKER(0x8002ACAC, "SLES_007.30");
    OBJECT *node = objects_allocate();
    if (!node)
        return 56;
    node->kind = 56;
    node->origin = models_retain_origin(origin);
    node->arc.count = 1;
    node->arc.heading = yaw;
    node->src = collision_retain_collider(src);
    node->arc.owner = owner;
    node->arc.damage = flags;
    node->arc.age = 0;
    node->arc.state = state;
    node->arc.voice = audio_reserve_sound_voice();
    return audio_queue_sound(1, node->arc.voice, 57, 600, 32000, 512);
}

uint32 projectiles_spawn_falling_assembly(MESH *mesh, uint64 owner)
{
    FUNCTION_MARKER(0x8002AD78, "SLES_007.30");
    uint32 pos[4];
    OBJECT *node;
    MESH *first, *second, *third;
    COLLIDER *collider;
    uint32 result;
    uint16 tile[4];
    tile[0] = 0xFFFF;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    result = startup_next_random();
    geometry_workspace.vertex.axis[1] = (uint16)(mesh->rot.axis[1] + (result & 2047) - 1024);
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)((startup_next_random() & 1023) + 3500);
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, pos);
    pos[0] += mesh->pos.ux;
    pos[1] += mesh->pos.uy;
    pos[2] += mesh->pos.uz;
    pos[1] -= 7000 + (startup_next_random() & 63) * 64;
    ground_get_height(pos[0], pos[2], (uint16 *)tile);
    if (tile[0] == 0xFFFF)
        return 0xFFFF;
    node = objects_allocate();
    if (!node)
        return 57;
    node->kind = 57;
    first = models_create_mesh();
    second = models_create_mesh();
    third = models_create_mesh();
    models_set_mesh_rot_order(first, 1);
    models_bind_mesh_model(31, second);
    models_bind_mesh_model(32, third);
    models_attach_mesh(second, third, 0, (uint16)-650, 350);
    models_attach_mesh(first, second, 0, 0, 0);
    collider = collision_create_collider();
    node->drop.col = collider;
    collision_add_col_mesh(collider, second, 1);
    collider->attacker = 0xFFFF;
    collider->owner = owner;
    node->drop.fall.vel = 0;
    node->drop.fall.gravity = 150;
    node->drop.fall.landed = 0;
    first->rot.axis[0] = 0;
    first->rot.axis[2] = 0;
    first->rot.axis[1] = startup_next_random() & 4095;
    first->pos.ux = pos[0];
    first->pos.uy = pos[1];
    first->pos.uz = pos[2];
    /* Native vector padding replaces the unwritten guest stack word */
    first->pos.pad = 0;
    node->drop.root = first;
    node->drop.mesh = second;
    node->drop.child = third;
    node->drop.region = tile[0];
    node->drop.voice = audio_reserve_sound_voice();
    result = 0 - (startup_next_random() & 511);
    third->rot.axis[0] = result;
    return result;
}

uint32 projectiles_spawn_mesh(uint32 model, uint32 x, uint32 y, uint32 z, uint32 yaw, uint32 speed, uint32 gravity, COLLIDER *src_collider, uint64 owner, uint32 damage, uint32 strength, uint32 collider_flags, MESH *src_mesh, uint32 timer, uint32 flags)
{
    FUNCTION_MARKER(0x80028F48, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    COLLIDER *collider;
    uint32 result, column;
    if (!node)
        return 0;
    node->kind = 31;
    mesh = models_create_mesh();
    models_bind_mesh_model((uint16)model, mesh);
    node->shot.flags = flags;
    if (flags & 1)
    {
        geometry_workspace.vertex.axis[0] = (uint16)1024;
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)0;
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        SetRotMatrix(&src_mesh->matrix);
        for (column = 0; column < 3; ++column)
        {
            xport_gte_write_data(9, (uint16)geometry_workspace.matrix.m[0][column]);
            xport_gte_write_data(10, (uint16)geometry_workspace.matrix.m[1][column]);
            xport_gte_write_data(11, (uint16)geometry_workspace.matrix.m[2][column]);
            xport_gte_execute(0x49E012);
            mesh->matrix.m[0][column] = (sint16)xport_gte_read_data(9);
            mesh->matrix.m[1][column] = (sint16)xport_gte_read_data(10);
            mesh->matrix.m[2][column] = (sint16)xport_gte_read_data(11);
        }
    }
    else
    {
        mesh->matrix = src_mesh->matrix;
    }
    models_set_mesh_rot_order(mesh, 3);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)speed;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_rotate_short_vector(&mesh->matrix, &geometry_workspace.vertex.val, node->shot.vel.axis);
    if (flags & 8)
    {
        node->shot.vel.ux = node->shot.vel.x / 3;
        node->shot.vel.uz = node->shot.vel.z / 3;
    }
    geometry_workspace.vertex.axis[0] = (uint16)x;
    geometry_workspace.vertex.axis[1] = (uint16)y;
    geometry_workspace.vertex.axis[2] = (uint16)z;
    geometry_rotate_short_vector(&mesh->matrix, &geometry_workspace.vertex.val, mesh->pos.axis);
    mesh->pos.ux += src_mesh->pos.ux;
    mesh->pos.uy += src_mesh->pos.uy;
    mesh->pos.uz += src_mesh->pos.uz;
    if (flags & 2)
    {
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[1] = 0;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 3, 6);
        effects_spawn_light_spr(mesh->pos.axis, 1, (uint16)yaw + 2048 & 4095, 0xFFFFFF);
    }
    collider = collision_create_collider();
    node->shot.col = collider;
    collision_add_col_mesh(collider, mesh, (uint8)collider_flags);
    if (src_collider)
    {
        collider->attacker = src_collider->attacker;
        collider->hits_players = src_collider->hits_players;
    }
    else
        collider->attacker = 0xFFFF;
    collider->owner = owner;
    node->shot.yaw = yaw;
    node->shot.fall.vel = 0;
    node->shot.fall.gravity = gravity;
    node->shot.fall.landed = 0;
    node->shot.region = 0xFFFF;
    result = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->shot.region);
    node->shot.floor = result;
    node->shot.reflected = 0;
    node->shot.mesh = mesh;
    node->shot.damage = damage;
    node->shot.strength = strength;
    node->shot.timer = timer;
    return result;
}

static uint32 projectiles_play_attack_sound(uint32 sound, uint32 pitch, uint32 volume)
{
    uint32 channel = (uint16)audio_find_sound_voice();
    uint32 scaled = (uint16)audio_attenuate_volume(volume);
    return audio_queue_sound(1, channel, sound, pitch, scaled, (uint16)sound_pan);
}

uint32 projectiles_play_launch(void)
{
    FUNCTION_MARKER(0x8003FA6C, "SLES_007.30");
    projectiles_play_attack_sound(50, 1000, 32000);
    return projectiles_play_attack_sound(21, 1000, 32000);
}

uint32 projectiles_play_magic_launch(void)
{
    FUNCTION_MARKER(0x8003FB00, "SLES_007.30");
    return projectiles_play_attack_sound(56, 1000, 32000);
}

uint32 projectiles_play_attack_sound_sequence(void)
{
    FUNCTION_MARKER(0x8003FB58, "SLES_007.30");
    projectiles_play_attack_sound(24, 800, 32000);
    projectiles_play_attack_sound(24, 900, 32000);
    return projectiles_play_attack_sound(26, 2200, 5000);
}

uint32 projectiles_spawn_expanding_blast(const uint32 *pos, uint32 yaw, COLLIDER *src, uint64 owner)
{
    FUNCTION_MARKER(0x8002A560, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *first, *second;
    uint32 words[4], axis;
    if (!node)
        return 47;
    node->kind = 47;
    first = models_create_mesh();
    second = models_create_mesh();
    models_bind_mesh_model(28, first);
    models_bind_mesh_model(29, second);
    for (axis = 0; axis < 4; ++axis)
    {
        words[axis] = pos[axis];
    }
    for (axis = 0; axis < 4; ++axis)
    {
        first->pos.axis[axis] = words[axis];
    }
    for (axis = 0; axis < 4; ++axis)
    {
        words[axis] = pos[axis];
    }
    for (axis = 0; axis < 4; ++axis)
    {
        second->pos.axis[axis] = words[axis];
    }
    node->blast.first = first;
    node->blast.second = second;
    node->blast.tick = 0;
    node->blast.growth = 0;
    node->src = collision_retain_collider(src);
    node->blast.owner = owner;
    node->blast.damage = yaw;
    return words[0];
}

uint32 projectiles_spawn_player_arc(MESH *origin, uint32 yaw, uint32 flags, COLLIDER *src, uint64 owner)
{
    FUNCTION_MARKER(0x8002A658, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 axis, z, input_z;
    if (!node)
        return 0;
    node->kind = 48;
    node->origin = models_retain_origin(origin);
    const uint32 *pos = origin->pos.axis;
    node->arc.count = 1;
    node->arc.heading = yaw;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)yaw;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)6000;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, node->arc.end.axis);
    for (axis = 0; axis < 2; ++axis)
    {
        node->arc.end.axis[axis] += pos[axis];
    }
    z = node->arc.end.uz;
    input_z = pos[2];
    node->src = collision_retain_collider(src);
    node->arc.owner = owner;
    node->arc.damage = flags;
    node->arc.age = 0;
    node->arc.end.uz = z + input_z;
    node->arc.voice = audio_reserve_sound_voice();
    return audio_queue_sound(1, node->arc.voice, 57, 800, 32000, 512);
}

uint32 projectiles_spawn_reflecting(const uint32 *pos, uint32 yaw, uint32 mode, uint32 variant, COLLIDER *src_collider, uint64 owner, uint32 flags, uint32 collider_flags)
{
    FUNCTION_MARKER(0x8002A00C, "SLES_007.30");
    uint16 region[4];
    OBJECT *node;
    MESH *mesh;
    COLLIDER *collider;
    uint32 i, words[4], result = 45;
    region[0] = 0xFFFF;
    node = objects_allocate();
    if (!node)
        return result;
    node->kind = 45;
    node->magic.model = (MODEL_RESOURCE){0};
    mesh = models_create_mesh();
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        mesh->pos.axis[i] = words[i];
    }
    node->magic.floor = ground_get_height(pos[0], pos[2], (uint16 *)region);
    node->magic.model.col_radius = 500;
    node->magic.model.radius = 500;
    node->magic.model.center_count = 1;
    node->magic.model.centers[0].axis[0] = 0;
    node->magic.model.centers[0].axis[1] = 0;
    node->magic.model.centers[0].axis[2] = 0;
    mesh->model = &node->magic.model;
    models_build_mesh_rot(mesh);
    collider = collision_create_collider();
    node->magic.col = collider;
    collision_add_col_mesh(collider, mesh, collider_flags & 0xFF);
    if (src_collider)
    {
        collider->attacker = src_collider->attacker;
        collider->hits_players = src_collider->hits_players;
    }
    else
        collider->attacker = 0xFFFF;
    collider->owner = owner;
    node->magic.mesh = mesh;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->magic.target.axis[i] = words[i];
    }
    node->magic.yaw = yaw;
    node->magic.roll = 0;
    node->magic.pitch = 0;
    node->magic.voice = 0xFFFF;
    mode = (uint16)mode;
    result = 400;
    if (mode == 0)
    {
        node->magic.speed = 400;
        node->magic.vertical = 0;
        node->magic.remaining = 30;
        node->magic.reflect = 0;
        result = 30;
    }
    else if (mode == 1 || mode == 2)
    {
        node->magic.speed = 400;
        node->magic.remaining = mode == 1 ? 120 : 60;
        node->magic.vertical = 0;
        node->magic.reflect = 1;
        node->magic.voice = audio_reserve_sound_voice();
        result = audio_queue_sound(1, node->magic.voice, 29, 500, 16000, 512);
    }
    node->magic.mode = mode;
    node->magic.variant = variant;
    node->magic.damage = flags;
    node->magic.tick = 0;
    return result;
}

static uint32 projectiles_project_homing(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    return xport_gte_read_data(14);
}

static uint32 projectiles_draw_flipped_color_billboard(const uint32 *pos, uint32 tex, uint32 scale_shift, uint32 blend, uint32 r, uint32 g, uint32 b, uint32 flip)
{
    const SPRITE_DEFINITION *metadata;
    FUNCTION_MARKER(0x80017828, "SLES_007.30");
    uint8 *packet;
    uint32 x, width, depth;
    uint32 shift = scale_shift & 31;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    depth = geometry_workspace.vector.axis[2];
    if (depth > 39999 || geometry_workspace.vector.axis[0] + 20000 > 40000 || geometry_workspace.vector.axis[1] + 20000 > 40000)
        return 0;
    if ((sint32)depth < 32)
        geometry_workspace.vector.axis[2] = 32;
    metadata = textures_get_spr_definition((uint16)tex);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    xport_gte_write_control(5, geometry_workspace.vector.axis[0]);
    xport_gte_write_control(6, geometry_workspace.vector.axis[1]);
    xport_gte_write_control(7, geometry_workspace.vector.axis[2]);
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    x = ((sint16)metadata->origin_x);
    if (!(uint16)flip)
        x = 0 - x;
    geometry_workspace.vertex.axis[0] = (uint16)(x << shift);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)((0 - (uint32)(sint32)(sint16)metadata->origin_y) << shift);
    x = projectiles_project_homing();
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = (uint16)blend ? 46 : 44;
    poly->rgbc.r = r;
    poly->rgbc.g = g;
    poly->rgbc.b = b;
    poly->p[0].xy.xy = x;
    width = (uint32)(sint32)(sint16)metadata->width << shift;
    geometry_workspace.vertex.axis[0] = (uint16)((uint16)flip ? (uint32)geometry_workspace.vertex.axis[0] - width : (uint32)geometry_workspace.vertex.axis[0] + width);
    x = projectiles_project_homing();
    poly->p[1].attr = metadata->page;
    if ((uint16)blend)
        poly->p[1].attr = metadata->page | game_frame.blend_pages[(uint16)blend - 1];
    poly->p[1].xy.xy = x;
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + ((uint32)(sint32)(sint16)metadata->height << shift));
    x = projectiles_project_homing();
    poly->p[0].attr = metadata->clut;
    poly->p[3].xy.xy = x;
    width = (uint32)(sint32)(sint16)metadata->width << shift;
    geometry_workspace.vertex.axis[0] = (uint16)((uint16)flip ? (uint32)geometry_workspace.vertex.axis[0] + width : (uint32)geometry_workspace.vertex.axis[0] - width);
    x = projectiles_project_homing();
    poly->p[0].uv.u = (uint8)metadata->u;
    poly->p[0].uv.v = (uint8)metadata->v;
    poly->p[1].uv.u = (uint8)metadata->u + (uint8)metadata->width - 1;
    poly->p[1].uv.v = (uint8)metadata->v;
    poly->p[2].uv.u = (uint8)metadata->u;
    poly->p[2].uv.v = (uint8)metadata->v + (uint8)metadata->height - 1;
    poly->p[3].uv.u = (uint8)metadata->u + (uint8)metadata->width - 1;
    poly->p[3].uv.v = (uint8)metadata->v + (uint8)metadata->height - 1;
    poly->p[2].xy.xy = x;
    depth = (sint32)geometry_workspace.vector.axis[2] >> 4;
    if (depth - 16 < 2484)
    {
        AddPrim((game_frame.ordering_table + depth), packet);
    }
    return 1;
}

static uint32 projectiles_spawn_spr_trail(const uint32 *pos, uint32 spr, uint32 flip, uint32 blend, uint32 fade, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8002A498, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 words[4], i;
    if (!node)
        return 46;
    node->kind = 46;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->spr_trail.pos.axis[i] = words[i];
    }
    node->spr_trail.spr = spr;
    node->spr_trail.flip = flip;
    node->spr_trail.blend = blend;
    node->spr_trail.fade = fade;
    node->spr_trail.color[0] = r;
    node->spr_trail.color[1] = g;
    node->spr_trail.color[2] = b;
    return words[0];
}

uint32 projectiles_update_spr_trail(OBJECT *node)
{
    FUNCTION_MARKER(0x8003B900, "SLES_007.30");
    uint32 fade = node->spr_trail.fade, colors[3], product, i, result;
    for (i = 0; i < 3; ++i)
    {
        product = node->spr_trail.color[i] * fade;
        if ((sint32)product < 0)
            product += 127;
        colors[i] = (uint16)(product >> 7);
    }
    projectiles_draw_flipped_color_billboard(node->spr_trail.pos.axis, node->spr_trail.spr, 5, node->spr_trail.blend, colors[0], colors[1], colors[2], node->spr_trail.flip);
    fade = node->spr_trail.fade;
    if (fade < 17)
        return objects_recycle(node);
    result = fade - 16;
    node->spr_trail.fade = result;
    return result;
}

uint32 projectiles_update_homing(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x8003CB64, "SLES_007.30");
    uint32 timer = node->magic.remaining;
    MESH *mesh;
    uint32 active, kind, spr, r, g, b, flip, angle;
    sint32 turn, vertical, speed;
    node->magic.remaining = timer - 1;
    if (!timer)
    {
        objects_release_magic_projectile(node);
        return objects_recycle(node);
    }
    collision_measure_player_distances(node->magic.mesh->pos.axis, &nearby);
    mesh = node->magic.mesh;
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    mesh = node->magic.mesh;
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    active = !(game_frame.number & 1);
    if (node->magic.col->mask)
    {
        if (!node->magic.reflect)
        {
            objects_release_magic_projectile(node);
            return objects_recycle(node);
        }
        angle = node->magic.yaw;
        node->magic.speed = 300;
        node->magic.yaw = angle + 2048 & 4095;
    }
    if (node->magic.reflect)
    {
        projectiles_aim_at_nearest_player(node->magic.mesh->pos.axis, node->magic.target.axis);
        geometry_get_elevation_between(node->magic.mesh->pos.axis, node->magic.target.axis);
        angle = gallery_get_heading_between(node->magic.mesh->pos.axis, node->magic.target.axis);
        if (!(game_frame.number & 1))
            node->magic.yaw = geometry_approach_angle((sint16)node->magic.yaw, (sint16)angle, 2);
        vertical = (sint16)node->magic.vertical;
        if (node->magic.target.y < node->magic.mesh->pos.y)
        {
            if (vertical >= -127)
                node->magic.vertical = vertical - 8;
        }
        else if (vertical < 128)
            node->magic.vertical = vertical + 8;
        turn = (sint16)geometry_get_signed_angle((sint16)(node->magic.yaw - angle));
        if (turn < 0)
            turn = -turn;
        if (turn < 1025)
        {
            speed = (sint16)(node->magic.speed + 32);
            node->magic.speed = speed;
            if (speed >= 301)
                node->magic.speed = 300;
        }
        else
        {
            speed = (sint16)node->magic.speed;
            if (speed >= 129)
                node->magic.speed = speed - 1;
        }
    }
    objects_move_forward(node->magic.mesh->pos.axis, (sint16)node->magic.yaw, (sint16)node->magic.speed);
    mesh = node->magic.mesh;
    mesh->pos.uy += (sint16)node->magic.vertical;
    kind = node->magic.mode;
    node->magic.tick += 1;
    if (!kind)
    {
        spr = (node->magic.tick >> 2 & 3) + 267;
        if (spr == 270)
            spr = 269;
        r = 0;
        g = 128;
        b = 0;
    }
    else if (kind == 1)
    {
        spr = 264;
        active = 1;
        r = 128;
        g = 0;
        b = 128;
    }
    else
    {
        /* Reviewed type 51 producers restrict modes to 0..1 */
        abort();
    }
    flip = (sint16)geometry_get_signed_angle((sint16)(node->magic.yaw + game_camera.rot[1])) <= 0;
    projectiles_draw_flipped_color_billboard(node->magic.mesh->pos.axis, spr, 5, 2, r, g, b, flip);
    if (!(game_frame.number & 1))
        projectiles_spawn_spr_trail(node->magic.mesh->pos.axis, spr, flip, 2, 128, r, g, b);
    if (active)
    {
        node->magic.col->damage = node->magic.damage;
        node->magic.col->heading = node->magic.yaw;
        node->magic.col->strength = 180;
        collision_register_attack(node->magic.col);
    }
    else
        node->magic.col->mask = 0;
    if (!(game_frame.number & 1))
    {
        if (node->magic.damage & 0x4000)
            lighting_queue_point_light(node->magic.mesh->pos.axis, 64, 256, 0);
        else
            lighting_queue_point_light(node->magic.mesh->pos.axis, 256, 64, 256);
    }
    if (nearby.distance[nearby.nearest] < 6000)
    {
        mesh = node->magic.mesh;
        return camera_add_target(mesh->pos.ux, mesh->pos.uz, node->magic.floor, node->magic.floor, 2);
    }
    return 2;
}

void projectiles_update_reflecting(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x8003B4BC, "SLES_007.30");
    uint32 timer = node->magic.remaining, active, kind, spr, flip, angle;
    MESH *mesh;
    sint32 turn, vertical, speed;
    node->magic.remaining = timer - 1;
    if (!timer)
    {
        objects_release_magic_projectile(node);
        objects_recycle(node);
        return;
    }
    collision_measure_player_distances(node->magic.mesh->pos.axis, &nearby);
    mesh = node->magic.mesh;
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    mesh = node->magic.mesh;
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    active = !(game_frame.number & 1);
    if (node->magic.col->mask)
    {
        if (!node->magic.reflect)
        {
            objects_release_magic_projectile(node);
            objects_recycle(node);
            return;
        }
        angle = node->magic.yaw;
        node->magic.speed = 300;
        node->magic.yaw = angle + 2048 & 4095;
    }
    if (node->magic.reflect)
    {
        collision_aim_at_nearest_object(node->magic.mesh->pos.axis, node->magic.target.axis);
        geometry_get_elevation_between(node->magic.mesh->pos.axis, node->magic.target.axis);
        angle = gallery_get_heading_between(node->magic.mesh->pos.axis, node->magic.target.axis);
        if (!(game_frame.number & 1))
            node->magic.yaw = geometry_approach_angle((sint16)node->magic.yaw, (sint16)angle, 2);
        vertical = (sint16)node->magic.vertical;
        if (node->magic.target.y < node->magic.mesh->pos.y)
        {
            if (vertical >= -127)
                node->magic.vertical = vertical - 8;
        }
        else if (vertical < 128)
            node->magic.vertical = vertical + 8;
        turn = (sint16)geometry_get_signed_angle((sint16)(node->magic.yaw - angle));
        if (turn < 0)
            turn = -turn;
        if (turn < 1025)
        {
            speed = (sint16)(node->magic.speed + 32);
            node->magic.speed = speed;
            if (speed >= 301)
                node->magic.speed = 300;
        }
        else
        {
            speed = (sint16)node->magic.speed;
            if (speed >= 129)
                node->magic.speed = speed - 1;
        }
    }
    objects_move_forward(node->magic.mesh->pos.axis, (sint16)node->magic.yaw, (sint16)node->magic.speed);
    mesh = node->magic.mesh;
    mesh->pos.uy += (sint16)node->magic.vertical;
    kind = node->magic.mode;
    node->magic.tick += 1;
    if (!kind)
    {
        spr = 264;
        active = 1;
    }
    else if (kind == 1)
        spr = (node->magic.tick >> 2 & 1) + 265;
    else if (kind == 2)
    {
        spr = (node->magic.tick >> 2 & 3) + 267;
        if (spr == 270)
            spr = 269;
    }
    else
    {
        /* Reviewed type 45 producers restrict modes to 0..2 */
        abort();
    }
    flip = (sint16)geometry_get_signed_angle((sint16)(node->magic.yaw + game_camera.rot[1])) <= 0;
    billboards_draw_flipped(node->magic.mesh->pos.axis, spr, 5, 2, 128, flip);
    if (!(game_frame.number & 1))
        projectiles_spawn_spr_trail(node->magic.mesh->pos.axis, spr, flip, 2, 128, 128, 128, 128);
    if (active)
    {
        node->magic.col->damage = node->magic.damage;
        node->magic.col->heading = node->magic.yaw;
        node->magic.col->strength = 180;
        collision_register_attack(node->magic.col);
    }
    else
        node->magic.col->mask = 0;
    if (!(game_frame.number & 1))
    {
        if (node->magic.damage & 0x4000)
            lighting_queue_point_light(node->magic.mesh->pos.axis, 256, 128, 0);
        else
            lighting_queue_point_light(node->magic.mesh->pos.axis, 64, 256, 256);
    }
}

uint32 projectiles_update_expanding_blast(OBJECT *node)
{
    FUNCTION_MARKER(0x8003BA20, "SLES_007.30");
    uint32 tick = node->blast.tick, next_growth, scale, yscale, phase, pos[4], radius, width, product, i;
    sint32 shade;
    node->blast.tick = tick + 1;
    if (tick >= 31)
    {
        objects_release_expanding_blast(node);
        return objects_recycle(node);
    }
    next_growth = node->blast.growth + 128;
    shade = 256 - ((sint32)next_growth >> 4);
    scale = ((sint16)((node->blast.growth << 2) + 4096));
    yscale = ((sint16)((node->blast.growth << 1) + 4096));
    node->blast.growth = next_growth;
    if (shade < 0)
        shade = 0;
    mesh_render_draw_scaled_blend(node->blast.first, 1, scale, yscale, scale, shade, 0, 0);
    mesh_render_draw_scaled_blend(node->blast.second, 1, scale, yscale, scale, shade, 0, 0);
    phase = game_frame.number & 3;
    if (phase)
        return phase;
    product = models_get_res(29)->radius * scale;
    MESH *root = node->blast.first;
    for (i = 0; i < 4; ++i)
    {
        pos[i] = root->pos.axis[i];
    }
    radius = (sint32)product / 4096;
    projectiles_spawn_attack_sphere(pos, radius, node->blast.damage, 4, 2, node->src, node->blast.owner);
    pos[0] -= radius;
    pos[2] -= radius;
    width = radius << 1;
    product = width * (startup_next_random() & 255);
    pos[0] += (sint32)product / 256;
    product = width * (startup_next_random() & 255);
    pos[2] += (sint32)product / 256;
    effects_request_scr_shake(8);
    game_frame.flash[0] = 64;
    game_frame.flash_step = 4;
    player_play_impact_sound(700);
    return animated_surface_spawn_burst_sequence(pos, 2, 7, 0);
}

uint32 projectiles_update_ground_burst(OBJECT *node)
{
    FUNCTION_MARKER(0x8003CFF0, "SLES_007.30");
    uint32 pos[4], i, remaining, heading;
    uint16 region = 0xFFFF;
    if (!(node->burst.tick & 7))
    {
        for (i = 0; i < 4; ++i)
        {
            pos[i] = node->burst.pos.axis[i];
        }
        pos[1] = ground_get_height(pos[0], pos[2], (uint16 *)&region);
        effects_request_scr_shake(8);
        game_frame.flash[0] = 64;
        game_frame.flash_step = 4;
        player_play_impact_sound(700);
        animated_surface_spawn_burst_sequence(pos, 3, 7, 0);
        for (i = 0; i < 3; ++i)
        {
            effects_spawn_debris(pos, 36, startup_next_random() & 4095, 1, 0, 50);
        }
        projectiles_spawn_attack_sphere(pos, 1000, (uint8)node->burst.damage | 0xC000, 4, 20, node->src, node->burst.owner);
        remaining = (uint16)(node->burst.remaining - 1);
        node->burst.remaining = remaining;
        if (!remaining)
            return objects_recycle(node);
    }
    heading = ((sint16)node->burst.yaw);
    node->burst.tick += 1;
    return objects_move_forward(node->burst.pos.axis, heading, 160);
}

static uint32 projectiles_measure_distance(const uint32 *first, const uint32 *second)
{
    FUNCTION_MARKER(0x800465EC, "SLES_007.30");
    uint32 x = first[0] - second[0];
    uint32 z = first[2] - second[2];
    uint32 y = first[1] - second[1];
    return SquareRoot0(x * x + z * z + y * y);
}

static uint32 projectiles_aim_at_nearest_player(const uint32 *pos, uint32 *target)
{
    PLAYER *player;
    FUNCTION_MARKER(0x8003CA28, "SLES_007.30");
    uint32 idx, x, z, words[4], i;
    sint32 distance, best = 1000000;
    for (idx = 0; idx < 2; ++idx)
    {
        player = &players[idx];
        if (!player->active)
            continue;
        x = pos[0] - player->pos.ux;
        z = pos[2] - player->pos.uz;
        distance = SquareRoot0(x * x + z * z);
        if (distance >= best)
            continue;
        for (i = 0; i < 4; ++i)
        {
            words[i] = player->pos.axis[i];
        }
        for (i = 0; i < 4; ++i)
        {
            target[i] = words[i];
        }
        best = distance;
        target[1] -= 800;
    }
    return 2;
}

uint32 projectiles_spawn_attack_sphere(const uint32 *pos, uint32 radius, uint32 parameter, uint32 flags, uint32 lifetime, COLLIDER *owner, uint64 target)
{
    FUNCTION_MARKER(0x80029C98, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    COLLIDER *col;
    uint32 words[4], i, result;
    if (!node)
        return 43;
    node->kind = 43;
    node->magic.model = (MODEL_RESOURCE){0};
    mesh = models_create_mesh();
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        mesh->pos.axis[i] = words[i];
    }
    node->magic.model.center_count = 1;
    node->magic.model.col_radius = radius;
    node->magic.model.radius = radius;
    node->magic.model.centers[0].axis[0] = 0;
    node->magic.model.centers[0].axis[1] = 0;
    node->magic.model.centers[0].axis[2] = 0;
    mesh->model = &node->magic.model;
    models_build_mesh_rot(mesh);
    col = collision_create_collider();
    node->magic.col = col;
    collision_add_col_mesh(col, mesh, (uint8)flags);
    result = 0xFFFF;
    if (owner)
    {
        col->attacker = owner->attacker;
        result = owner->hits_players;
        col->hits_players = result;
    }
    else
        col->attacker = 0xFFFF;
    col->owner = target;
    node->magic.mesh = mesh;
    node->magic.damage = parameter;
    node->magic.duration = lifetime;
    return result;
}

uint32 projectiles_update_attack_sphere(OBJECT *node)
{
    FUNCTION_MARKER(0x8003AEE4, "SLES_007.30");
    uint32 remaining = node->magic.duration - 1, heading;
    COLLIDER *col;
    node->magic.duration = remaining;
    if (!remaining)
    {
        objects_release_attack_sphere(node);
        return objects_recycle(node);
    }
    col = node->magic.col;
    heading = ((game_frame.number & 1) << 11) - 1024 & 4095;
    col->damage = node->magic.damage;
    node->magic.col->heading = heading;
    node->magic.col->strength = 80;
    return collision_register_attack(node->magic.col);
}

static uint32 projectiles_draw_arc_seg(const uint32 *first, const uint32 *second, uint32 shade)
{
    FUNCTION_MARKER(0x8003BC58, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 i;
    uint32 endpoint;
    sint32 depth = 0;
    uint32 page;
    uint32 *entry;
    uint32 result;
    sint32 width;
    sint32 bucket;
    game_frame.packet_cursor = packet + 40;
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = 46;
    for (i = 0; i < 3; ++i)
    {
        ((uint8 *)&poly->rgbc)[i] = shade;
    }
    poly->p[0].uv.u = (uint8)textures_get_spr_definition(262)->u;
    poly->p[0].uv.v = (uint8)textures_get_spr_definition(262)->v;
    poly->p[1].uv.u = (uint8)textures_get_spr_definition(262)->u + (uint8)textures_get_spr_definition(262)->width - 1;
    poly->p[1].uv.v = (uint8)textures_get_spr_definition(262)->v;
    poly->p[2].uv.u = (uint8)textures_get_spr_definition(262)->u;
    poly->p[2].uv.v = (uint8)textures_get_spr_definition(262)->v + (uint8)textures_get_spr_definition(262)->height - 1;
    poly->p[3].uv.u = (uint8)textures_get_spr_definition(262)->u + (uint8)textures_get_spr_definition(262)->width - 1;
    poly->p[3].uv.v = (uint8)textures_get_spr_definition(262)->v + (uint8)textures_get_spr_definition(262)->height - 1;
    poly->p[0].attr = textures_get_spr_definition(262)->clut;
    page = textures_get_spr_definition(262)->page;
    width = game_frame.number & 1 ? 256 : -256;
    poly->p[1].attr = page;
    poly->p[1].attr = page | game_frame.blend_pages[1];
    for (endpoint = 0; endpoint < 2; ++endpoint)
    {
        const uint32 *pos = endpoint ? second : first;
        for (i = 0; i < 3; ++i)
        {
            geometry_workspace.vector.axis[i] = pos[i] - game_camera.pos.axis[i];
        }
        geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
        depth += geometry_workspace.vector.axis[2];
        for (i = 0; i < 3; ++i)
        {
            xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
        }
        camera_load_view_rot();
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)-width;
        geometry_workspace.vertex.axis[2] = (uint16)0;
        xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
        xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
        xport_gte_execute(0x180001);
        geometry_workspace.vertex.axis[1] = (uint16)width;
        poly->p[endpoint].xy.xy = xport_gte_read_data(14);
        xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
        xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
        xport_gte_execute(0x180001);
        poly->p[2].xy.xy = xport_gte_read_data(14);
    }
    bucket = depth >> 5;
    result = (uint32)(bucket - 16) < 0x9B4;
    if (result)
    {
        entry = game_frame.ordering_table + (uint32)bucket;
        AddPrim(entry, packet);
        result = *entry;
    }
    return result;
}

uint32 projectiles_update_player_arc(OBJECT *node)
{
    FUNCTION_MARKER(0x8003C070, "SLES_007.30");
    uint32 age = node->arc.age, i, words[4], idx = 0, heading, color, result;
    uint32 pos[4], prev[4], random, count;
    sint32 turn, vertical;
    node->arc.age = age + 1;
    if (age > 60)
    {
        audio_release_sound_voice(node->arc.voice);
        audio_queue_sound(4, node->arc.voice, 0, 0, 0, 0);
        return objects_recycle(node);
    }
    for (i = 0; i < 4; ++i)
    {
        words[i] = node->arc.end.axis[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->arc.target.axis[i] = words[i];
    }
    const uint32 *src = node->origin->pos.axis;
    for (i = 0; i < 4; ++i)
    {
        pos[i] = src[i];
    }
    heading = node->arc.heading;
    collision_aim_at_nearest_object(pos, node->arc.target.axis);
    random = startup_next_random();
    count = node->arc.count;
    node->arc.vertical = (random & 63) - 31;
    if (count)
    {
        do
        {
            for (i = 0; i < 4; ++i)
            {
                prev[i] = pos[i];
            }
            turn = (sint16)geometry_get_signed_angle(((sint16)(gallery_get_heading_between(prev, node->arc.target.axis) - heading)));
            if (turn < -256)
                turn = -256;
            if (turn > 256)
                turn = 256;
            heading += turn;
            geometry_workspace.vertex.axis[0] = (uint16)0;
            geometry_workspace.vertex.axis[1] = (uint16)heading;
            geometry_workspace.vertex.axis[2] = (uint16)0;
            RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
            geometry_workspace.vertex.axis[0] = (uint16)0;
            geometry_workspace.vertex.axis[1] = (uint16)0;
            geometry_workspace.vertex.axis[2] = (uint16)512;
            geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, pos);
            for (i = 0; i < 3; ++i)
            {
                pos[i] += prev[i];
            }
            pos[1] += ((sint16)node->arc.vertical);
            vertical = (sint16)node->arc.vertical;
            if (node->arc.target.y < (sint32)pos[1])
            {
                if (vertical >= -127)
                    node->arc.vertical = vertical - 128;
            }
            else if (vertical < 128)
                node->arc.vertical = vertical + 128;
            color = startup_next_random() & 63 | 64;
            projectiles_draw_arc_seg(prev, pos, color);
            effects_draw_colored_billboard(pos, 279, 4, 2, color >> 1, color >> 1, color);
            if ((sint32)projectiles_measure_distance(pos, node->arc.target.axis) < 512)
            {
                node->arc.count = idx + 1;
                effects_draw_colored_billboard(pos, 279, 5, 2, 128, 128, 128);
                idx = 1000;
                if (!(game_frame.number & 1))
                    projectiles_spawn_attack_sphere(pos, 1000, node->arc.damage, 3, 2, node->src, node->arc.owner);
            }
            ++idx;
        } while ((uint16)idx < node->arc.count);
    }
    result = node->arc.count < 32;
    if (result)
    {
        result = node->arc.count + 2;
        node->arc.count = result;
    }
    return result;
}

uint32 projectiles_update_enemy_arc(OBJECT *node)
{
    FUNCTION_MARKER(0x8003D16C, "SLES_007.30");
    uint32 limit = node->kind == 63 ? 20 : 30;
    uint32 age = node->arc.age, i, words[4], idx = 0, heading, color, result;
    uint32 pos[4], prev[4], random, count;
    sint32 turn, vertical;
    node->arc.age = age + 1;
    if (age > limit)
    {
        audio_release_sound_voice(node->arc.voice);
        audio_queue_sound(4, node->arc.voice, 0, 0, 0, 0);
        return objects_recycle(node);
    }
    for (i = 0; i < 4; ++i)
    {
        words[i] = node->arc.end.axis[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->arc.target.axis[i] = words[i];
    }
    const uint32 *src = node->origin->pos.axis;
    for (i = 0; i < 4; ++i)
    {
        pos[i] = src[i];
    }
    heading = node->arc.heading;
    projectiles_aim_at_nearest_player(pos, node->arc.target.axis);
    random = startup_next_random();
    count = node->arc.count;
    node->arc.vertical = (random & 63) - 31;
    if (count)
    {
        do
        {
            for (i = 0; i < 4; ++i)
            {
                prev[i] = pos[i];
            }
            turn = (sint16)geometry_get_signed_angle(((sint16)(gallery_get_heading_between(prev, node->arc.target.axis) - heading)));
            if (turn < -256)
                turn = -256;
            if (turn > 256)
                turn = 256;
            heading += turn;
            geometry_workspace.vertex.axis[0] = (uint16)0;
            geometry_workspace.vertex.axis[1] = (uint16)heading;
            geometry_workspace.vertex.axis[2] = (uint16)0;
            RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
            geometry_workspace.vertex.axis[0] = (uint16)0;
            geometry_workspace.vertex.axis[1] = (uint16)0;
            geometry_workspace.vertex.axis[2] = (uint16)512;
            geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, pos);
            for (i = 0; i < 3; ++i)
            {
                pos[i] += prev[i];
            }
            pos[1] += ((sint16)node->arc.vertical);
            vertical = (sint16)node->arc.vertical;
            if (node->arc.target.y < (sint32)pos[1])
            {
                if (vertical >= -127)
                    node->arc.vertical = vertical - 128;
            }
            else if (vertical < 128)
                node->arc.vertical = vertical + 128;
            color = startup_next_random() & 63 | 64;
            projectiles_draw_arc_seg(prev, pos, color);
            if (node->kind == 52)
                effects_draw_colored_billboard(pos, 279, 4, 2, color, color >> 1, color >> 2);
            else
                effects_draw_colored_billboard(pos, 279, 4, 2, color >> 3, color, color >> 3);
            if ((sint32)projectiles_measure_distance(pos, node->arc.target.axis) < 512)
            {
                node->arc.count = idx + 1;
                effects_draw_colored_billboard(pos, 279, 5, 2, 128, 128, 128);
                idx = 1000;
                if (!(game_frame.number & 1))
                    projectiles_spawn_attack_sphere(pos, 1000, node->arc.damage, 3, 2, node->src, node->arc.owner);
            }
            ++idx;
        } while ((uint16)idx < node->arc.count);
    }
    result = node->arc.count < 32;
    if (result)
    {
        result = node->arc.count + 2;
        node->arc.count = result;
    }
    return result;
}

/* Native helpers for the four repeated packet and projection blocks */
static void projectiles_build_flame_packet(POLY_FT4 *poly, const SPRITE_DEFINITION *desc, uint32 tail)
{
    uint32 page;
    setPolyFT4(poly);
    poly->rgbc.code = 44;
    poly->rgbc.r = 128;
    poly->rgbc.g = 128;
    poly->rgbc.b = 128;
    poly->p[0].uv.u = (uint8)desc->u + 16;
    poly->p[0].uv.v = (uint8)desc->v + 8;
    page = (uint8)desc->width;
    poly->p[1].uv.u = (uint8)desc->u + page - 17;
    poly->p[1].uv.v = (uint8)desc->v + 8;
    poly->p[2].uv.u = (uint8)desc->u + 16;
    page = (uint8)desc->height;
    poly->p[2].uv.v = (uint8)desc->v + page - 17;
    page = (uint8)desc->width;
    poly->p[3].uv.u = (uint8)desc->u + page - 17;
    page = (uint8)desc->height;
    poly->p[3].uv.v = (uint8)desc->v + page - 17;
    if (tail)
    {
        UV first = poly->p[0].uv;
        poly->p[0].uv = poly->p[2].uv;
        poly->p[2].uv = poly->p[3].uv;
        poly->p[3].uv = poly->p[1].uv;
        poly->p[1].uv = first;
    }
    poly->p[0].attr = desc->clut;
    page = desc->page;
    poly->p[1].attr = page | game_frame.blend_pages[1];
}

static void projectiles_project_flame(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
}

static void projectiles_draw_flame_seg(const uint32 *first, uint32 old_width, const uint32 *second, uint32 new_width, uint32 idx, uint32 count, uint32 yaw)
{
    FUNCTION_MARKER(0x8003D6B0, "SLES_007.30");
    const SPRITE_DEFINITION *desc = textures_get_spr_definition(234 + ((uint16)idx + game_frame.number & 7));
    uint32 tail = (uint16)idx == (uint32)((uint16)count - 1);
    uint8 *packet;
    uint32 face, i, old_offset[4], new_offset[4], dx, dz, x, z;
    sint32 depth = 0;
    for (face = 0; face < 4; ++face)
    {
        display_check_packet_space(game_frame.packet_cursor, 40);
        packet = game_frame.packet_cursor;
        game_frame.packet_cursor += sizeof(POLY_FT4);
        POLY_FT4 *poly = (void *)packet;
        projectiles_build_flame_packet(poly, desc, tail);
        hd_filter_packet(packet);
        if (!face)
        {
            if (tail)
                new_width = 0;
            geometry_workspace.vertex.axis[0] = (uint16)0;
            geometry_workspace.vertex.axis[1] = (uint16)yaw;
            geometry_workspace.vertex.axis[2] = (uint16)0;
            RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
            geometry_workspace.vertex.axis[0] = (uint16)((sint16)old_width / 2);
            geometry_workspace.vertex.axis[1] = (uint16)0;
            geometry_workspace.vertex.axis[2] = (uint16)0;
            geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, old_offset);
            geometry_workspace.vertex.axis[0] = (uint16)((uint16)new_width >> 1);
            geometry_workspace.vertex.axis[1] = (uint16)0;
            geometry_workspace.vertex.axis[2] = (uint16)0;
            geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, new_offset);
            for (i = 0; i < 3; ++i)
            {
                geometry_workspace.vector.axis[i] = first[i] - game_camera.pos.axis[i];
            }
            geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
            depth = geometry_workspace.vector.axis[2];
            for (i = 0; i < 3; ++i)
            {
                xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
            }
            camera_load_view_rot();
        }
        geometry_workspace.vertex.axis[0] = (uint16)0;
        if (face & 1)
        {
            geometry_workspace.vertex.axis[2] = (uint16)0;
            geometry_workspace.vertex.axis[1] = (uint16)old_width;
        }
        else
        {
            geometry_workspace.vertex.axis[1] = (uint16)(0 - old_width);
            geometry_workspace.vertex.axis[2] = (uint16)0;
        }
        projectiles_project_flame();
        geometry_workspace.vertex.axis[1] = (uint16)0;
        x = (uint16)old_offset[0];
        z = (uint16)old_offset[2];
        geometry_workspace.vertex.axis[0] = (uint16)(face < 2 ? 0 - x : x);
        geometry_workspace.vertex.axis[2] = (uint16)(face < 2 ? 0 - z : z);
        poly->p[0].xy.xy = xport_gte_read_data(14);
        projectiles_project_flame();
        poly->p[2].xy.xy = xport_gte_read_data(14);
        dx = (uint16)second[0] - (uint16)first[0];
        geometry_workspace.vertex.axis[1] = (uint16)(face & 1 ? new_width : 0 - new_width);
        geometry_workspace.vertex.axis[0] = (uint16)dx;
        dz = (uint16)second[2] - (uint16)first[2];
        geometry_workspace.vertex.axis[2] = (uint16)dz;
        projectiles_project_flame();
        x = (uint16)new_offset[0];
        z = (uint16)new_offset[2];
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[0] = (uint16)(face < 2 ? dx - x : dx + x);
        geometry_workspace.vertex.axis[2] = (uint16)(face < 2 ? dz - z : dz + z);
        poly->p[1].xy.xy = xport_gte_read_data(14);
        projectiles_project_flame();
        poly->p[3].xy.xy = xport_gte_read_data(14);
        if (!face)
            depth >>= 4;
        if ((uint32)depth - 16 < 0x9B4)
        {
            AddPrim((game_frame.ordering_table + (uint32)depth), packet);
        }
    }
}

uint32 projectiles_update_flame_jet(OBJECT *node)
{
    FUNCTION_MARKER(0x8003E2E8, "SLES_007.30");
    uint32 rise = (startup_next_random() & 63) + 100;
    MESH *mesh = node->origin->skeleton->root;
    uint32 age = node->arc.age, pos[4], prev[4], i, idx = 0;
    uint32 radius = 400, old_radius, taper, result, cur, heading;
    node->arc.age = age + 1;
    if (age >= 61 || node->origin->skeleton->retired || (uint32)*node->arc.state - 27 >= 6)
    {
        audio_release_sound_voice(node->arc.voice);
        audio_queue_sound(4, node->arc.voice, 0, 0, 0, 0);
        return objects_recycle(node);
    }
    const uint32 *src = node->origin->pos.axis;
    for (i = 0; i < 4; ++i)
    {
        pos[i] = src[i];
    }
    pos[1] += 200;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    heading = mesh->rot.axis[1];
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)heading;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)384;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, node->arc.step.axis);
    taper = node->arc.count;
    taper -= taper >> 2;
    if (node->arc.count)
    {
        do
        {
            for (i = 0; i < 4; ++i)
            {
                prev[i] = pos[i];
            }
            pos[0] += node->arc.step.ux;
            pos[1] += node->arc.step.uy + ((sint16)rise);
            rise -= 10;
            pos[2] += node->arc.step.uz;
            old_radius = radius;
            radius += (uint16)idx < (uint16)taper ? 50 : (uint32)-100;
            projectiles_draw_flame_seg(prev, ((sint16)old_radius), pos, (uint16)radius, (uint16)idx, node->arc.count, ((sint16)mesh->rot.axis[1]));
            if (!(game_frame.number & 1) && (game_frame.number >> 1 & 15) == (uint16)idx)
            {
                geometry_workspace.vector.axis[0] = 0;
                geometry_workspace.vector.axis[1] = 0;
                geometry_workspace.vector.axis[2] = 0;
                effects_spawn_spr_particle(pos, geometry_workspace.vector.axis, 4, 5);
            }
            cur = idx++;
            if ((game_frame.number & 1) == (cur & 1))
                projectiles_spawn_attack_sphere(pos, ((sint16)radius), (uint8)node->arc.damage | 0xC000, 4, 2, node->src, node->arc.owner);
        } while ((uint16)idx < node->arc.count);
    }
    if (node->arc.count < 24)
        node->arc.count += 1;
    if (!(game_frame.number & 1))
        lighting_queue_point_light(pos, 256, 128, 32);
    result = game_frame.number & 7;
    if (!result)
    {
        effects_request_scr_shake(8);
        game_frame.flash[0] = 128;
        game_frame.flash_step = 8;
        return player_play_impact_sound(500);
    }
    return result;
}
