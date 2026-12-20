#include "props.h"
#include "animated_surface.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "enemy.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "player.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"

#include <stdlib.h>

static void props_copy_carry_pos(uint32 *output, const uint32 *input)
{
    uint32 x = input[0], y = input[1], z = input[2], pad = input[3];
    output[0] = x;
    output[1] = y;
    output[2] = z;
    output[3] = pad;
}

static void props_follow_player(MESH *mesh, uint32 idx)
{
    PLAYER *player = &players[idx];
    uint32 first = player->rot.packed[0], second = player->rot.packed[1];
    uint32 y, z;
    mesh->rot.packed[0] = first;
    mesh->rot.packed[1] = second;
    mesh->rot.axis[1] = mesh->rot.axis[1] + 2048 & 4095;
    player_get_hands_midpoint(idx);
    y = geometry_workspace.vector.axis[1];
    z = geometry_workspace.vector.axis[2];
    mesh->pos.ux = geometry_workspace.vector.axis[0];
    mesh->pos.uy = y;
    mesh->pos.uz = z;
    mesh->pos.pad = geometry_workspace.vector.axis[3];
}

void props_update_breakable(OBJECT *node)
{
    PLAYER *player;
    PROXIMITY nearby;
    FUNCTION_MARKER(0x80033700, "SLES_007.30");
    MESH *mesh = node->prop.mesh;
    BODY *motion = node->prop.body;
    uint32 held = 0;
    COLLIDER *contact;
    uint32 region, idx, flash[4], height;
    uint32 heading, y, z;
    sint32 speed;
    if (motion->moved)
    {
        props_copy_carry_pos(mesh->pos.axis, motion->pos.axis);
        node->prop.state = 0;
    }
    if (node->prop.defense->mask)
    {
        effects_burst_breakable(mesh);
        objects_spawn_pickup(mesh->pos.axis, mesh->pos.axis, node->prop.reward & 127, 24);
        audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
        audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
        player_play_impact_sound(1100);
        objects_release_breakable(node);
        objects_recycle(node);
        return;
    }
    collision_measure_player_distances(mesh->pos.axis, &nearby);
    if (!node->prop.state)
    {
        objects_move_forward(mesh->pos.axis, (sint16)node->prop.heading, (sint16)node->prop.speed);
        audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
        audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
        height = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->prop.region);
        region = node->prop.region;
        node->prop.floor = height;
        if (region != 0xFFFF)
            ground_constrain_to_path(region, mesh->pos.axis);
        collision_apply_gravity(&node->prop.fall, mesh->pos.axis, node->prop.floor, 1);
        if (node->prop.fall.landed)
        {
            idx = ground_get_tile(node->prop.region)->region;
            mesh->rot.axis[1] = ground_get_region_heading(idx) - 1024 & 4095;
            node->prop.state = 1;
            node->prop.speed = 0;
        }
        contact = node->prop.attack;
        if (contact->mask)
        {
            contact->mask = 0;
            speed = (sint16)node->prop.speed;
            node->prop.fall.vel = -2000;
            heading = node->prop.heading;
            node->prop.speed = speed / 8;
            node->prop.heading = heading + 2048 & 4095;
        }
        billboards_align_ground_shadow(mesh->pos.axis, 1000, &mesh->rot, node->prop.region, node->prop.shadow);
        if ((sint32)node->prop.fall.vel > 0)
        {
            node->prop.attack->damage = 32770;
            node->prop.attack->heading = node->prop.heading;
            node->prop.attack->strength = 80;
            collision_register_attack(node->prop.attack);
        }
    }
    else if ((uint32)node->prop.state == 1)
    {
        if ((uint16)objects_mark_carry_range(mesh->pos.axis, &nearby, 1600))
        {
            if ((game_frame.number & 15) < 8)
            {
                props_copy_carry_pos(flash, mesh->pos.axis);
                flash[1] -= 1300;
                display_draw_depth_spr(flash, 192, 0, 40000, 128);
            }
            idx = (uint16)objects_find_carrier(mesh->pos.axis, &nearby, 1600);
            if (idx)
            {
                held = 1;
                players[idx - 1].holding = 1;
                node->prop.carrier = idx - 1;
                node->prop.state = 2;
            }
        }
    }
    else if ((uint32)node->prop.state == 2)
    {
        idx = node->prop.carrier;
        player = &players[idx];
        if (!player->holding)
        {
            node->prop.state = 0;
            node->prop.fall.vel = -1000;
            heading = player->rot.axis[1];
            contact = node->prop.attack;
            node->prop.speed = 160;
            node->prop.heading = heading;
            contact->attacker = idx;
        }
        else
        {
            uint32 first = player->rot.packed[0], second = player->rot.packed[1];
            mesh->rot.packed[0] = first;
            mesh->rot.packed[1] = second;
            mesh->rot.axis[1] = mesh->rot.axis[1] + 2048 & 4095;
            player_get_hands_midpoint(idx);
            y = geometry_workspace.vector.axis[1];
            z = geometry_workspace.vector.axis[2];
            mesh->pos.ux = geometry_workspace.vector.axis[0];
            mesh->pos.uy = y;
            mesh->pos.uz = z;
            mesh->pos.pad = geometry_workspace.vector.axis[3];
        }
        held = 1;
    }
    if (held)
    {
        node->prop.body->moved = 0;
        lighting_set_ground_light(node->prop.region);
        mesh_render_draw_vertex_lit(mesh);
        return;
    }
    props_copy_carry_pos(node->prop.body->pos.axis, mesh->pos.axis);
    node->prop.body->yaw = mesh->rot.axis[1];
    collision_register_body(node->prop.body);
    collision_register_defense(node->prop.defense);
    billboards_draw_ground_shadow(node->prop.shadow);
    if (nearby.distance[nearby.nearest] < 3000)
    {
        height = node->prop.floor;
        camera_add_target(mesh->pos.ux, mesh->pos.uz, height, ((sint32)(mesh->pos.uy - height) >> 1) + height, 0);
    }
    if (nearby.distance[nearby.nearest] < 6000)
        effects_add_radar_marker(mesh->pos.axis, 2);
    collision_add_object_target(&nearby);
    lighting_set_ground_light(node->prop.region);
    mesh_render_draw_vertex_lit(mesh);
    if (!(node->prop.reward & 128) && (uint16)objects_is_outside_region_range(node->prop.region, 15, 0))
    {
        objects_release_breakable(node);
        objects_recycle(node);
    }
}

void props_update_hinged_prop(OBJECT *node)
{
    PLAYER *player;
    PROXIMITY nearby;
    FUNCTION_MARKER(0x80034D48, "SLES_007.30");
    MESH *mesh = node->prop.mesh, *child = node->prop.child;
    BODY *motion = node->prop.body;
    COLLIDER *contact;
    uint32 region, held = 0, idx, flash[4], result;
    uint32 heading;
    sint32 speed;
    if (motion->moved)
    {
        props_copy_carry_pos(mesh->pos.axis, motion->pos.axis);
        node->prop.state = 0;
    }
    if (node->prop.defense->mask)
    {
        audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
        audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
        player_play_impact_sound(1000);
        objects_play_break_sound(1000);
        geometry_workspace.vector.axis[1] = 5;
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_sized_particle(mesh->pos.axis, geometry_workspace.vector.axis, 5, 6, 3);
        effects_request_scr_shake(4);
        effects_shatter_mesh(mesh, 4);
        effects_shatter_mesh(child, 4);
        objects_spawn_pickup(mesh->pos.axis, mesh->pos.axis, node->prop.reward & 127, 24);
        objects_release_hinged_prop(node);
        objects_recycle(node);
        return;
    }
    collision_measure_player_distances(mesh->pos.axis, &nearby);
    if (!node->prop.state)
    {
        objects_move_forward(mesh->pos.axis, (sint16)node->prop.heading, (sint16)node->prop.speed);
        audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
        audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
        result = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->prop.region);
        region = node->prop.region;
        node->prop.floor = result;
        if (region != 0xFFFF)
            ground_constrain_to_path(region, mesh->pos.axis);
        collision_apply_gravity(&node->prop.fall, mesh->pos.axis, node->prop.floor, 1);
        if (node->prop.fall.landed)
        {
            idx = ground_get_tile(node->prop.region)->region;
            mesh->rot.axis[1] = ground_get_region_heading(idx) - 1024 & 4095;
            node->prop.speed = 0;
            node->prop.state = 1;
        }
        contact = node->prop.attack;
        if (contact->mask)
        {
            contact->mask = 0;
            speed = (sint16)node->prop.speed;
            node->prop.fall.vel = -2000;
            heading = node->prop.heading;
            node->prop.speed = speed / 8;
            node->prop.heading = heading + 2048 & 4095;
        }
        billboards_align_ground_shadow(mesh->pos.axis, 1300, &mesh->rot, node->prop.region, node->prop.shadow);
        if ((sint32)node->prop.fall.vel > 0)
        {
            node->prop.attack->damage = 32772;
            node->prop.attack->heading = node->prop.heading;
            node->prop.attack->strength = 80;
            collision_register_attack(node->prop.attack);
        }
    }
    else if ((uint32)node->prop.state == 1)
    {
        child->rot.axis[0] = game_frame.shake_speed << 6;
        if ((uint16)objects_mark_carry_range(mesh->pos.axis, &nearby, 1600))
        {
            if ((game_frame.number & 15) < 8)
            {
                props_copy_carry_pos(flash, mesh->pos.axis);
                flash[1] -= 1200;
                display_draw_depth_spr(flash, 192, 0, 40000, 128);
            }
            idx = (uint16)objects_find_carrier(mesh->pos.axis, &nearby, 1600);
            if (idx)
            {
                held = 1;
                players[idx - 1].holding = 1;
                node->prop.carrier = idx - 1;
                node->prop.state = 2;
            }
        }
    }
    else if ((uint32)node->prop.state == 2)
    {
        child->rot.axis[0] = game_frame.shake_speed << 6;
        idx = node->prop.carrier;
        player = &players[idx];
        if (!player->holding)
        {
            node->prop.state = 0;
            node->prop.fall.vel = -1000;
            node->prop.heading = player->rot.axis[1];
            node->prop.speed = player->state == 42 ? 160 : 0;
            node->prop.attack->attacker = idx;
        }
        else
            props_follow_player(mesh, idx);
        held = 1;
    }
    if (held)
    {
        node->prop.body->moved = 0;
        lighting_set_ground_light(node->prop.region);
        mesh_render_draw_lit(mesh);
        return;
    }
    props_copy_carry_pos(node->prop.body->pos.axis, mesh->pos.axis);
    node->prop.body->yaw = mesh->rot.axis[1];
    collision_register_body(node->prop.body);
    collision_register_defense(node->prop.defense);
    billboards_draw_ground_shadow(node->prop.shadow);
    if (nearby.distance[nearby.nearest] < 3000)
    {
        result = node->prop.floor;
        camera_add_target(mesh->pos.ux, mesh->pos.uz, result, ((sint32)(mesh->pos.uy - result) >> 1) + result, 0);
    }
    if (nearby.distance[nearby.nearest] < 6000)
        effects_add_radar_marker(mesh->pos.axis, 2);
    collision_add_object_target(&nearby);
    lighting_set_ground_light(node->prop.region);
    mesh_render_draw_lit(mesh);
    if (!(node->prop.reward & 128))
    {
        if (((uint16)objects_is_outside_region_range(node->prop.region, 15, 0)))
        {
            objects_release_hinged_prop(node);
            objects_recycle(node);
            return;
        }
    }
}

uint32 props_update_fixed_body(OBJECT *node)
{
    FUNCTION_MARKER(0x80038718, "SLES_007.30");
    BODY *motion = node->fixed_body.body;
    uint32 x = node->fixed_body.pos.ux, y = node->fixed_body.pos.uy, z = node->fixed_body.pos.uz, pad = node->fixed_body.pos.pad;
    motion->pos.ux = x;
    motion->pos.uy = y;
    motion->pos.uz = z;
    motion->pos.pad = pad;
    return collision_register_body(node->fixed_body.body);
}

static void props_get_scratch_vertex(uint32 idx)
{
    xport_gte_write_data(2 * idx, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(2 * idx + 1, geometry_workspace.vertex.packed[1]);
}

static uint32 props_draw_glow(void)
{
    FUNCTION_MARKER(0x8003823C, "SLES_007.30");
    static const sint16 tips[4][5] = {
        {0, 800, 0, 1000,  0    },
        {0, 800, 0, 0,     1000 },
        {0, 800, 0, -1000, 0    },
        {0, 800, 0, 0,     -1000},
    };
    uint32 i;
    uint8 *packet;
    uint8 *mode;
    uint32 *slot;
    uint32 depth, r = game_frame.number & 1 ? 160 : 80;
    for (i = 0; i < 4; ++i)
    {
        const sint16 *src = tips[i];
        display_check_packet_space(game_frame.packet_cursor, 68);
        packet = game_frame.packet_cursor;
        geometry_workspace.vertex.axis[0] = src[0];
        geometry_workspace.vertex.axis[1] = src[1];
        geometry_workspace.vertex.axis[2] = src[2];
        props_get_scratch_vertex(0);
        geometry_workspace.vertex.axis[1] = (uint16)416;
        geometry_workspace.vertex.axis[0] = src[3];
        geometry_workspace.vertex.axis[2] = src[4];
        props_get_scratch_vertex(1);
        geometry_workspace.vertex.axis[1] = (uint16)1184;
        props_get_scratch_vertex(2);
        xport_gte_execute(0x280030);
        POLY_G3 *poly = (void *)packet;
        setPolyG3(poly);
        poly->p[0].rgbc.code = 48;
        poly->p[0].rgbc.r = r;
        poly->p[0].rgbc.g = r + 224;
        poly->p[0].rgbc.b = 0;
        poly->p[1].rgbc.r = 0;
        poly->p[1].rgbc.g = 0;
        poly->p[1].rgbc.b = 0;
        poly->p[2].rgbc.r = 0;
        poly->p[2].rgbc.g = 0;
        poly->p[2].rgbc.b = 0;
        poly->p[0].rgbc.code = 50;
        xport_gte_execute(0x158002D);
        depth = (sint32)xport_gte_read_data(7) >> 2;
        if (depth - 16 < 2484)
        {
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            slot = game_frame.ordering_table + depth;
            setlen(packet, 6);
            mode = packet + 28;
            game_frame.packet_cursor = mode + 40;
            AddPrim((game_frame.ordering_table + depth), packet);
            SetDrawMode((void *)(mode), 1, 1, (uint16)(game_frame.blend_pages[1]), NULL);
            AddPrim((game_frame.ordering_table + depth), mode);
        }
    }
    return 0;
}

void props_update_floating_prop(OBJECT *node)
{
    FUNCTION_MARKER(0x800384B8, "SLES_007.30");
    MESH *mesh = node->floating.mesh;
    uint32 region = game_camera.gallery_tile, kind, state, y, z, pad, phase, renderer_offset;
    sint32 s, product;
    if (region == 0xFFFF)
        return;
    kind = ground_get_tile(region)->region;
    if (kind < node->floating.first || kind > node->floating.last)
        return;
    state = node->floating.mode;
    if (state > 1)
        return;
    y = node->floating.pos.uy;
    z = node->floating.pos.uz;
    pad = node->floating.pos.pad;
    mesh->pos.ux = node->floating.pos.ux;
    mesh->pos.uy = y;
    mesh->pos.uz = z;
    mesh->pos.pad = pad;
    node->floating.phase = node->floating.phase + (state ? 68 : 34) & 4095;
    phase = node->floating.phase;
    node->floating.roll_phase = node->floating.roll_phase + (state ? 40 : 20) & 4095;
    s = rsin(phase);
    if (!state)
    {
        mesh->pos.uy += ((sint32)((uint32)s * 700)) / 4096;
        s = rsin(node->floating.roll_phase);
        mesh->rot.axis[2] = s / 32;
        lighting.bias[0] = 0;
        lighting.bias[1] = 0;
        lighting.bias[2] = 0;
        renderer_offset = node->floating.depth_bias;
        lighting.boost = 0;
        mesh_render_draw_lit_offset(mesh, renderer_offset);
        return;
    }
    mesh->rot.axis[1] = s / 16 - 512;
    product = 190 * (uint32)rsin(node->floating.roll_phase);
    mesh->rot.axis[2] = product / 4096;
    mesh_render_draw_flat_offset(mesh, node->floating.depth_bias);
    if (mesh->flags & 2)
        props_draw_glow();
}

uint32 props_spawn_walking_spr(uint32 region, uint32 offset)
{
    FUNCTION_MARKER(0x800287AC, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 y, z, pad;
    sint32 sel = (sint16)region;
    if (!node)
        return 0;
    node->kind = 26;
    if (sel < 0)
        sel = 0;
    if (sel >= ground.region_count)
        sel = (sint16)(ground.region_count - 1);
    node->walker.fall.vel = 0;
    node->walker.fall.gravity = 100;
    node->walker.fall.landed = 0;
    ground_place_on(((sint16)sel), ((sint16)offset), node->walker.pos.axis);
    y = node->walker.pos.uy;
    z = node->walker.pos.uz;
    pad = node->walker.pos.pad;
    node->walker.target.ux = node->walker.pos.ux;
    node->walker.target.uy = y;
    node->walker.target.uz = z;
    node->walker.target.pad = pad;
    node->walker.region = 0xFFFF;
    node->walker.state = 0;
    node->walker.tick = 0;
    node->walker.offset = offset;
    return 0xFFFF;
}

uint32 props_spawn_floating_prop(void)
{
    FUNCTION_MARKER(0x800285B0, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    if (!node)
        return 24;
    node->kind = 24;
    mesh = models_create_mesh();
    models_bind_mesh_model(488, mesh);
    node->floating.pos.ux = 81778;
    node->floating.pos.uy = 17250;
    node->floating.pos.uz = 2930;
    node->floating.mesh = mesh;
    node->floating.first = 0;
    node->floating.last = 38;
    node->floating.phase = 0;
    node->floating.depth_bias = 0;
    node->floating.mode = 0;
    return 38;
}

void props_spawn_fixed_body(uint32 x, uint32 y, uint32 z, uint32 height)
{
    FUNCTION_MARKER(0x80028708, "SLES_007.30");
    OBJECT *node = objects_allocate();
    BODY *motion;
    if (!node)
        return;
    node->kind = 25;
    motion = collision_create_body();
    node->fixed_body.body = motion;
    motion->flags = 128;
    node->fixed_body.body->height = 20000;
    node->fixed_body.body->radius = ((sint16)height);
    motion = node->fixed_body.body;
    node->fixed_body.pos.ux = x;
    node->fixed_body.pos.uy = y;
    node->fixed_body.pos.uz = z;
    motion->yaw = 0;
}

uint32 props_spawn_swinging_prop(uint32 x, uint32 y, uint32 z, uint32 first, uint32 last)
{
    FUNCTION_MARKER(0x80028638, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    if (!node)
        return 24;
    node->kind = 24;
    mesh = models_create_mesh();
    models_bind_mesh_model(37, mesh);
    node->floating.mesh = mesh;
    node->floating.pos.ux = x;
    node->floating.pos.uy = y;
    node->floating.pos.uz = z;
    node->floating.first = first;
    node->floating.last = last;
    node->floating.phase = (startup_next_random() & 7) << 9;
    node->floating.roll_phase = (startup_next_random() & 7) << 9;
    node->floating.depth_bias = 0;
    node->floating.mode = 1;
    return 1;
}

uint32 props_spawn_enemy_at_pos(uint32 kind, uint32 strength, uint32 slot, uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x80026B78, "SLES_007.30");
    uint32 idx = stage_events.first_region + 1, count = ground.region_count, sel = idx;
    uint32 dx, dz, pos[4], px, pz;
    sint32 best = 10000000, distance;
    if ((uint16)idx < count)
    {
        do
        {
            uint32 slot_idx = (uint16)idx;
            dx = (sint32)(ground.left[slot_idx].x + ground.right[slot_idx].x) / 2 - x;
            if ((sint32)dx < 0)
                dx = 0 - dx;
            dz = (sint32)(ground.left[slot_idx].z + ground.right[slot_idx].z) / 2 - z;
            if ((sint32)dz < 0)
                dz = 0 - dz;
            distance = (sint32)(dx + dz) / 2;
            if (distance < best)
            {
                best = distance;
                sel = idx;
            }
            ++idx;
        } while ((uint16)idx < count);
    }
    ground_place_on((uint16)sel, 64, pos);
    px = (uint16)pos[0];
    pz = (uint16)pos[2];
    enemy_queue.offset.y = (uint16)(y - ((uint16)pos[1]));
    enemy_queue.offset.x = (uint16)(x - px);
    enemy_queue.offset.z = (uint16)(z - pz);
    return enemy_spawn(((sint16)sel), 64, (uint16)kind, (uint16)strength, (uint16)slot);
}

uint32 props_spawn_breakable(uint32 region, uint32 offset, uint32 effect)
{
    FUNCTION_MARKER(0x80023244, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    BODY *motion;
    COLLIDER *contact, *hitbox;
    uint32 result;
    if (!node)
        return 5;
    node->kind = 5;
    mesh = models_create_mesh();
    models_bind_mesh_model(38, mesh);
    models_set_mesh_rot_order(mesh, 1);
    motion = collision_create_body();
    node->prop.body = motion;
    motion->height = models_get_res(38)->radius;
    node->prop.body->radius = (sint32)models_get_res(38)->radius >> 2;
    node->prop.body->flags = 128;
    node->prop.attack = collision_create_collider();
    hitbox = collision_create_collider();
    node->prop.defense = hitbox;
    hitbox->owner = node->prop.attack->identity;
    collision_add_col_mesh(hitbox, mesh, 2);
    contact = node->prop.attack;
    collision_add_col_mesh(contact, mesh, 2);
    contact->attacker = 0xFFFF;
    node->prop.fall.vel = 0;
    node->prop.fall.gravity = 200;
    node->prop.fall.landed = 0;
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    result = ground_place_on((uint16)region, ((sint16)offset), mesh->pos.axis);
    mesh->rot.axis[1] = result - 1024 & 4095;
    mesh->pos.uy -= 8000;
    result = 8 * (startup_next_random() & 255);
    mesh->pos.uy -= result;
    node->prop.region = 0xFFFF;
    node->prop.state = 0;
    node->prop.mesh = mesh;
    node->prop.speed = 0;
    node->prop.reward = effect;
    return result;
}

uint32 props_spawn_hinged_prop(uint32 region, uint32 offset, uint32 kind, uint32 effect)
{
    FUNCTION_MARKER(0x8002372C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh, *child;
    BODY *motion;
    COLLIDER *contact, *hitbox;
    uint32 model, result;
    if (!node)
        return 0;
    node->kind = 10;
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
    node->prop.fall.gravity = 200;
    node->prop.fall.landed = 0;
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    result = ground_place_on(((sint16)region), ((sint16)offset), mesh->pos.axis);
    mesh->rot.axis[1] = result - 1024 & 4095;
    mesh->pos.uy -= 8000;
    result = 8 * (startup_next_random() & 255);
    mesh->pos.uy -= result;
    node->prop.region = 0xFFFF;
    node->prop.state = 0;
    node->prop.mesh = mesh;
    node->prop.child = child;
    node->prop.kind = kind;
    node->prop.speed = 0;
    node->prop.reward = effect;
    return result;
}

uint32 props_spawn_hopping_spr(uint32 region, uint32 offset)
{
    FUNCTION_MARKER(0x80023D1C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 y, z, pad;
    sint32 sel = (sint16)region;
    if (!node)
        return 12;
    node->kind = 12;
    if (sel < 0)
        sel = 0;
    if (sel >= ground.region_count)
        sel = (sint16)(ground.region_count - 1);
    node->walker.fall.vel = 0;
    node->walker.fall.gravity = 100;
    node->walker.fall.landed = 0;
    ground_place_on(((sint16)sel), ((sint16)offset), node->walker.pos.axis);
    y = node->walker.pos.uy;
    z = node->walker.pos.uz;
    pad = node->walker.pos.pad;
    node->walker.target.ux = node->walker.pos.ux;
    node->walker.target.uy = y;
    node->walker.target.uz = z;
    node->walker.target.pad = pad;
    node->walker.region = 0xFFFF;
    node->walker.state = 0;
    return 0xFFFF;
}

static void props_project_forest_spr(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
}

uint32 props_draw_billboard(const uint32 *pos, uint32 tex, uint32 scale, uint32 blend, uint32 shade)
{
    const SPRITE_DEFINITION *desc;
    FUNCTION_MARKER(0x80015B70, "SLES_007.30");
    uint8 *packet;
    uint32 shift = scale & 31, depth;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    if (geometry_workspace.vector.axis[2] > 39999 || geometry_workspace.vector.axis[0] + 20000 > 40000 || geometry_workspace.vector.axis[1] + 20000 > 40000)
        return 0;
    if ((sint32)geometry_workspace.vector.axis[2] < 32)
        geometry_workspace.vector.axis[2] = 32;
    desc = textures_get_spr_definition((uint16)tex);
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
    geometry_workspace.vertex.axis[0] = (uint16)((0 - (uint32)(sint32)(sint16)desc->origin_x) << shift);
    game_frame.packet_cursor = packet + 40;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)((0 - (uint32)(sint32)(sint16)desc->origin_y) << shift);
    props_project_forest_spr();
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = (uint16)blend ? 46 : 44;
    poly->rgbc.r = shade;
    poly->rgbc.g = shade;
    poly->rgbc.b = shade;
    poly->p[0].xy.xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + ((uint32)(sint32)(sint16)desc->width << shift));
    props_project_forest_spr();
    poly->p[1].attr = desc->page;
    if ((uint16)blend)
        poly->p[1].attr = desc->page | game_frame.blend_pages[(uint16)blend - 1];
    poly->p[1].xy.xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + ((uint32)(sint32)(sint16)desc->height << shift));
    props_project_forest_spr();
    poly->p[0].attr = desc->clut;
    poly->p[3].xy.xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - ((uint32)(sint32)(sint16)desc->width << shift));
    props_project_forest_spr();
    poly->p[0].uv.u = (uint8)desc->u;
    poly->p[0].uv.v = (uint8)desc->v;
    poly->p[1].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
    poly->p[1].uv.v = (uint8)desc->v;
    poly->p[2].uv.u = (uint8)desc->u;
    poly->p[2].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
    poly->p[3].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
    poly->p[3].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
    poly->p[2].xy.xy = xport_gte_read_data(14);
    depth = (sint32)geometry_workspace.vector.axis[2] >> 4;
    if (depth - 1 < 2499)
    {
        AddPrim((game_frame.ordering_table + depth), packet);
    }
    return 1;
}

static uint32 props_build_ground_shadow(const uint32 *pos, uint32 size, uint32 region, uint32 output[4][4])
{
    FUNCTION_MARKER(0x80032934, "SLES_007.30");
    uint16 local_region[4] = {(uint16)region, 0, 0, 0};
    uint32 x, z, result;
    output[0][0] = pos[0] - size;
    output[0][2] = size + pos[2];
    output[0][1] = ground_get_height(output[0][0], output[0][2], local_region);
    x = output[0][0];
    output[1][0] = size + pos[0];
    z = output[0][2];
    output[1][2] = size + pos[2];
    output[1][1] = ground_get_height(x, z, local_region);
    x = output[0][0];
    output[3][0] = pos[0] - size;
    z = output[0][2];
    output[3][2] = pos[2] - size;
    output[3][1] = ground_get_height(x, z, local_region);
    x = output[0][0];
    output[2][0] = size + pos[0];
    z = output[0][2];
    output[2][2] = pos[2] - size;
    result = ground_get_height(x, z, local_region);
    output[2][1] = result;
    return result;
}

uint32 props_update_hopping_spr(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x800357B8, "SLES_007.30");
    uint32 state = node->walker.state, floor_height, counter;
    uint32 region, rendered, result;
    sint32 kind, shade;
    if (!state)
    {
        geometry_approach_pos(node->walker.pos.axis, node->walker.target.axis, 80, 0);
        floor_height = ground_get_height(node->walker.pos.ux, node->walker.pos.uz, &node->walker.region);
        node->walker.floor = floor_height;
        collision_apply_gravity(&node->walker.fall, node->walker.pos.axis, floor_height, 0);
        props_build_ground_shadow(node->walker.pos.axis, 300, node->walker.region, node->walker.shadow);
        node->walker.spr = (sint32)node->walker.fall.vel < 0 ? 223 : 224;
        if (node->walker.fall.landed)
        {
            node->walker.state = 1;
            node->walker.delay = (startup_next_random() & 63) + 30;
            node->walker.tick = 0;
        }
    }
    else if (state == 1)
    {
        counter = node->walker.tick;
        node->walker.spr = counter < 30 ? 222 : (counter >> 5 & 1) + 225;
        node->walker.tick = counter + 1;
        collision_measure_player_distances(node->walker.pos.axis, &nearby);
        if (node->walker.tick >= node->walker.delay || nearby.distance[nearby.nearest] < 2000 || (sint16)game_frame.shake_speed)
        {
            region = node->walker.region;
            node->walker.fall.vel = -1200;
            kind = ground_get_tile(region)->region - 2;
            if (kind < 0)
                kind = 0;
            ground_interpolate_path(((sint16)kind), startup_next_random() & 127, node->walker.target.axis);
            node->walker.state = 0;
        }
    }
    billboards_draw_ground_shadow(node->walker.shadow);
    lighting_set_ground_light(node->walker.region);
    shade = lighting_get_spr_shade();
    shade += ((sint16)lighting.bias[0] + (sint16)lighting.bias[1] + (sint16)lighting.bias[2]) / 3;
    if (shade < 0)
        shade = 0;
    if (shade > 255)
        shade = 255;
    rendered = props_draw_billboard(node->walker.pos.axis, node->walker.spr, 4, 0, (uint16)shade);
    /* Sprite linking clears the cleanup fallback's low half */
    result = (uint16)objects_is_outside_region_range(node->walker.region, 15, (uint32)(rendered && ((uint32)((sint32)geometry_workspace.vector.axis[2] >> 4)) - 1 < 2499 ? 0 : 40));
    if (result)
        return objects_recycle(node);
    return result;
}

uint32 props_update_jumping_spr(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x80035AB4, "SLES_007.30");
    uint32 state = node->walker.state, floor_height, counter, rendered, result, region;
    sint32 kind, shade;
    if (!state)
    {
        geometry_approach_pos(node->walker.pos.axis, node->walker.target.axis, 80, 0);
        floor_height = ground_get_height(node->walker.pos.ux, node->walker.pos.uz, &node->walker.region);
        node->walker.floor = floor_height;
        collision_apply_gravity(&node->walker.fall, node->walker.pos.axis, floor_height, 0);
        props_build_ground_shadow(node->walker.pos.axis, 300, node->walker.region, node->walker.shadow);
        node->walker.spr = (sint32)node->walker.fall.vel < 0 ? 260 : 259;
        if (node->walker.fall.landed)
        {
            node->walker.state = 1;
            node->walker.delay = (startup_next_random() & 63) + 30;
            node->walker.tick = 0;
        }
    }
    else if (state == 1)
    {
        counter = node->walker.tick;
        node->walker.spr = 261;
        node->walker.tick = counter + 1;
        collision_measure_player_distances(node->walker.pos.axis, &nearby);
        if (node->walker.tick >= node->walker.delay || nearby.distance[nearby.nearest] < 2000 || (sint16)game_frame.shake_speed)
        {
            region = node->walker.region;
            node->walker.fall.vel = -1200;
            kind = ground_get_tile(region)->region - 2;
            if (kind < 0)
                kind = 0;
            ground_interpolate_path(((sint16)kind), startup_next_random() & 127, node->walker.target.axis);
            node->walker.state = 0;
        }
    }
    billboards_draw_ground_shadow(node->walker.shadow);
    lighting_set_ground_light(node->walker.region);
    shade = lighting_get_spr_shade();
    shade += ((sint16)lighting.bias[0] + (sint16)lighting.bias[1] + (sint16)lighting.bias[2]) / 3;
    if (shade < 0)
        shade = 0;
    if (shade > 255)
        shade = 255;
    rendered = props_draw_billboard(node->walker.pos.axis, node->walker.spr, 4, 0, (uint16)shade);
    /* Sprite linking clears the cleanup fallback's low half */
    result = (uint16)objects_is_outside_region_range(node->walker.region, 15, (uint32)(rendered && ((uint32)((sint32)geometry_workspace.vector.axis[2] >> 4)) - 1 < 2499 ? 0 : 40));
    if (result)
        return objects_recycle(node);
    return result;
}

uint32 props_update_walking_spr(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x80038760, "SLES_007.30");
    uint32 state = node->walker.state, counter, tex, height, rendered, result;
    sint32 kind, offset, shade;
    if (!state)
    {
        if (geometry_approach_pos(node->walker.pos.axis, node->walker.target.axis, 80, 64))
        {
            node->walker.tick += 1;
            tex = 230 - (node->walker.tick >> 1 & 3);
        }
        else
        {
            node->walker.tick = 0;
            node->walker.delay = (startup_next_random() & 63) + 30;
            node->walker.state = 1;
            tex = 231;
        }
        node->walker.spr = tex;
        height = ground_get_height(node->walker.pos.ux, node->walker.pos.uz, &node->walker.region);
        node->walker.floor = height;
        collision_apply_gravity(&node->walker.fall, node->walker.pos.axis, height, 0);
        props_build_ground_shadow(node->walker.pos.axis, 300, node->walker.region, node->walker.shadow);
    }
    else if (state == 1)
    {
        if (node->walker.tick < 16)
        {
            counter = node->walker.tick;
            node->walker.spr = 231;
            node->walker.tick = counter + 1;
        }
        if (node->walker.tick == 16)
        {
            node->walker.delay -= 1;
            node->walker.spr = (node->walker.delay >> 2 & 1) + 232;
            collision_measure_player_distances(node->walker.pos.axis, &nearby);
            if (!node->walker.delay || nearby.distance[nearby.nearest] < 2000 || (sint16)game_frame.shake_speed)
                node->walker.tick = 17;
        }
        if (node->walker.tick >= 17)
        {
            counter = node->walker.tick;
            node->walker.spr = 231;
            node->walker.tick = counter + 1;
            if (node->walker.tick == 32)
            {
                kind = ground_get_tile(node->walker.region)->region - 2;
                if (kind < 0)
                    kind = 0;
                offset = node->walker.offset - 16;
                offset = (sint16)(offset + (sint32)(startup_next_random() & 31));
                if (offset < 0)
                    offset = 0;
                if (offset >= 128)
                    offset = 127;
                node->walker.offset = offset;
                ground_interpolate_path(((sint16)kind), offset, node->walker.target.axis);
                node->walker.state = 0;
            }
        }
    }
    billboards_draw_ground_shadow(node->walker.shadow);
    lighting_set_ground_light(node->walker.region);
    shade = lighting_get_spr_shade();
    shade += ((sint16)lighting.bias[0] + (sint16)lighting.bias[1] + (sint16)lighting.bias[2]) / 3;
    if (shade < 0)
        shade = 0;
    if (shade > 255)
        shade = 255;
    rendered = props_draw_billboard(node->walker.pos.axis, node->walker.spr, 5, 0, (uint16)shade);
    /* Sprite linking clears the cleanup fallback's low half */
    result = (uint16)objects_is_outside_region_range(node->walker.region, 15, (uint32)(rendered && ((uint32)((sint32)geometry_workspace.vector.axis[2] >> 4)) - 1 < 2499 ? 0 : 40));
    if (result)
        return objects_recycle(node);
    return result;
}

uint32 props_spawn_rolling_trap(uint32 region, uint32 offset)
{
    FUNCTION_MARKER(0x8002823C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *root, *mesh;
    COLLIDER *col;
    uint32 heading, floor_height;
    if (!node)
        return 0;
    node->kind = 21;
    root = models_create_mesh();
    mesh = models_create_mesh();
    models_bind_mesh_model(35, mesh);
    models_set_mesh_rot_order(root, 1);
    models_attach_mesh(root, mesh, 0, (uint16)-825, 0);
    col = collision_create_collider();
    node->drop.col = col;
    collision_add_col_mesh(col, mesh, 0);
    col->attacker = 0xFFFF;
    node->drop.fall.vel = 0;
    node->drop.fall.gravity = 200;
    node->drop.fall.landed = 0;
    root->rot.axis[0] = 0;
    root->rot.axis[2] = 0;
    heading = ground_place_on((uint16)region, ((sint16)offset), root->pos.axis);
    root->rot.axis[1] = heading - 1024 & 4095;
    root->pos.uy -= 8000;
    node->drop.region = 0xFFFF;
    floor_height = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    node->drop.active = 0;
    node->drop.root = root;
    node->drop.mesh = mesh;
    node->drop.offset = offset;
    return floor_height;
}

uint32 props_spawn_dropping_trap(uint32 region, uint32 offset)
{
    FUNCTION_MARKER(0x80028480, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *root, *mesh;
    COLLIDER *col;
    uint32 heading, floor_height;
    if (!node)
        return 23;
    node->kind = 23;
    root = models_create_mesh();
    mesh = models_create_mesh();
    models_bind_mesh_model(35, mesh);
    models_set_mesh_rot_order(root, 1);
    models_attach_mesh(root, mesh, 0, (uint16)-825, 0);
    col = collision_create_collider();
    node->drop.col = col;
    collision_add_col_mesh(col, mesh, 0);
    col->attacker = 0xFFFF;
    node->drop.fall.vel = 0;
    node->drop.fall.gravity = 150;
    node->drop.fall.landed = 0;
    root->rot.axis[0] = 0;
    root->rot.axis[2] = 0;
    heading = ground_place_on((uint16)region, ((sint16)offset), root->pos.axis);
    root->rot.axis[1] = heading - 1024 & 4095;
    root->pos.uy -= 12000;
    node->drop.region = 0xFFFF;
    floor_height = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    node->drop.active = 0;
    node->drop.root = root;
    node->drop.mesh = mesh;
    return floor_height;
}

static void props_spawn_dropping_dust(const uint32 *pos)
{
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = -20;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_spr_particle(pos, geometry_workspace.vector.axis, 3, 7);
}

static uint32 props_get_dropping_heading(uint32 region)
{
    uint32 kind = ground_get_tile((uint16)region)->region;
    return ground_get_region_heading(kind);
}

void props_update_rolling_trap(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x800376F0, "SLES_007.30");
    MESH *root = node->drop.root, *mesh = node->drop.mesh;
    COLLIDER *col = node->drop.col;
    uint32 region, heading, i, volume, floor_height, shake;
    if (col->mask)
        col->mask = 0;
    collision_measure_player_distances(root->pos.axis, &nearby);
    if (!node->drop.active)
    {
        /* Dormant traps wait for an active player */
        if (!players[0].active && !players[1].active)
            return;
        if (!objects_is_outside_region_range(node->drop.region, 3, 0))
        {
            node->drop.active = 1;
            node->drop.voice = audio_reserve_sound_voice();
        }
        return;
    }
    if (node->drop.active != 1)
        return;
    audio_set_sound_distance(root->pos.ux, root->pos.uz);
    audio_update_sound_pan(root->pos.ux, root->pos.uz);
    floor_height = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    region = node->drop.region;
    node->drop.floor = floor_height;
    if (region != 0xFFFF && ground_constrain_to_path(region, root->pos.axis))
    {
        audio_release_sound_voice(node->drop.voice);
        player_play_impact_sound(700);
        for (i = 0; i < 5; ++i)
        {
            uint32 random = startup_next_random();
            effects_spawn_debris(root->pos.axis, 36, ((sint16)root->rot.axis[1]) + (random & 1023) - 2560, 1, 0, 50);
        }
        objects_release_rolling_trap(node);
        objects_recycle(node);
        return;
    }
    collision_apply_gravity(&node->drop.fall, root->pos.axis, node->drop.floor, 1);
    heading = props_get_dropping_heading(node->drop.region) + 1024 & 4095;
    root->rot.axis[1] = heading;
    if ((sint16)node->drop.offset >= 64)
        root->rot.axis[1] = heading + 2048 & 4095;
    if (node->drop.fall.landed)
    {
        mesh->rot.axis[0] = mesh->rot.axis[0] - 128 & 4095;
        node->drop.angles[0] = 0;
        node->drop.angles[1] = root->rot.axis[1];
        node->drop.angles[2] = 0;
        geometry_move_along_yaw(root->pos.axis, 150, node->drop.angles[1]);
        if (!(game_frame.number & 3))
        {
            props_spawn_dropping_dust(root->pos.axis);
            effects_request_scr_shake(4);
        }
        if (!(game_frame.number & 7))
        {
            volume = (uint16)audio_attenuate_volume(16000);
            audio_queue_sound(1, node->drop.voice, 23, 500, volume, (uint16)sound_pan);
        }
    }
    billboards_align_ground_shadow(root->pos.axis, 1500, &root->rot, node->drop.region, node->drop.shadow);
    shake = (game_frame.number & 1) << 10;
    node->drop.col->damage = 0x8008;
    heading = root->rot.axis[1] + shake - 512 & 4095;
    node->drop.col->heading = heading;
    node->drop.col->strength = 80;
    collision_register_attack(node->drop.col);
    billboards_draw_ground_shadow(node->drop.shadow);
    camera_add_target(root->pos.ux, root->pos.uz, node->drop.floor, root->pos.uy, 0);
    effects_add_radar_marker(root->pos.axis, 1);
    lighting_set_ground_light(node->drop.region);
    mesh_render_draw_vertex_lit(root);
}

void props_update_dropping_trap(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x80037E0C, "SLES_007.30");
    MESH *root = node->drop.root, *mesh = node->drop.mesh;
    COLLIDER *col = node->drop.col;
    uint32 region, heading, i, floor_height, shake;
    if (col->mask)
        col->mask = 0;
    collision_measure_player_distances(root->pos.axis, &nearby);
    if (!node->drop.active)
    {
        /* Dormant traps wait for an active player */
        if (!players[0].active && !players[1].active)
            return;
        if (!objects_is_outside_region_range(node->drop.region, 10, 0))
        {
            node->drop.active = 1;
            node->drop.trail = display_create_trail(5, 8);
            audio_queue_sound(1, ((uint16)audio_find_sound_voice()), 26, 1800, 16000, 512);
        }
        return;
    }
    if (node->drop.active != 1)
        return;
    audio_set_sound_distance(root->pos.ux, root->pos.uz);
    audio_update_sound_pan(root->pos.ux, root->pos.uz);
    node->drop.floor = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    region = node->drop.region;
    if (region != 0xFFFF)
        ground_constrain_to_path(region, root->pos.axis);
    collision_apply_gravity(&node->drop.fall, root->pos.axis, node->drop.floor, 1);
    heading = props_get_dropping_heading(node->drop.region) + 2048 & 4095;
    root->rot.axis[1] = heading;
    node->drop.angles[0] = 0;
    node->drop.angles[1] = root->rot.axis[1];
    node->drop.angles[2] = 0;
    geometry_move_along_yaw(root->pos.axis, 300, node->drop.angles[1]);
    if (!(game_frame.number & 3))
        props_spawn_dropping_dust(root->pos.axis);
    if (node->drop.fall.landed)
    {
        effects_request_scr_shake(8);
        game_frame.flash[0] = 128;
        game_frame.flash_step = 8;
        player_play_impact_sound(700);
        animated_surface_spawn_burst_sequence(root->pos.axis, 3, 7, 0);
        for (i = 0; i < 5; ++i)
        {
            effects_spawn_debris(root->pos.axis, 36, startup_next_random() & 4095, 1, 0, 50);
        }
        display_finish_trail(node->drop.trail);
        objects_release_dropping_trap(node);
        objects_recycle(node);
        return;
    }
    billboards_align_ground_shadow(root->pos.axis, 1500, &root->rot, node->drop.region, node->drop.shadow);
    shake = (game_frame.number & 1) << 10;
    node->drop.col->damage = 0xC008;
    heading = root->rot.axis[1] + shake - 512 & 4095;
    node->drop.col->heading = heading;
    node->drop.col->strength = 80;
    collision_register_attack(node->drop.col);
    billboards_draw_ground_shadow(node->drop.shadow);
    floor_height = node->drop.floor;
    camera_add_target(root->pos.ux, root->pos.uz, floor_height, ((sint32)(root->pos.uy - floor_height) >> 2) + floor_height, 0);
    effects_add_radar_marker(root->pos.axis, 1);
    lighting_set_ground_light(node->drop.region);
    if (game_frame.number & 3)
        mesh_render_draw_vertex_lit(root);
    else
        mesh_render_draw_flash(root, 255, 0, 0);
    display_append_trail(node->drop.trail, mesh, 0);
    lighting_queue_point_light(root->pos.axis, 255, 128, 0);
}

uint32 props_spawn_falling_trap(uint32 region, uint32 offset)
{
    FUNCTION_MARKER(0x8002A908, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    BODY *contact;
    COLLIDER *col;
    uint32 heading;
    if (!node)
        return 49;
    node->kind = 49;
    mesh = models_create_mesh();
    models_bind_mesh_model(490, mesh);
    contact = collision_create_body();
    node->trap.contact = contact;
    contact->height = mesh->model->radius;
    contact->radius = (sint32)mesh->model->radius >> 2;
    contact->flags = 128;
    col = collision_create_collider();
    node->trap.col = col;
    collision_add_col_mesh(col, mesh, 1);
    col->attacker = 0xFFFF;
    node->trap.fall.vel = 0;
    node->trap.fall.gravity = 200;
    node->trap.fall.landed = 0;
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    heading = ground_place_on((uint16)region, ((sint16)offset), mesh->pos.axis);
    mesh->rot.axis[1] = heading - 3072 & 4095;
    mesh->pos.uy -= 8000;
    node->trap.mesh = mesh;
    node->trap.region = 0xFFFF;
    node->trap.floor = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->trap.region);
    node->trap.timer = 100;
    node->trap.state = 0;
    return 100;
}

uint32 props_update_falling_trap(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x8003C434, "SLES_007.30");
    MESH *mesh = node->trap.mesh;
    uint32 mode, timer, i;
    BODY *contact;
    COLLIDER *col;
    uint32 result, words[4], heading;
    collision_measure_player_distances(mesh->pos.axis, &nearby);
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    if (!node->trap.state)
    {
        timer = (uint16)(node->trap.timer - 1);
        node->trap.timer = timer;
        if (timer)
            return timer;
        node->trap.state = 1;
        node->trap.fall.vel = 0;
        node->trap.fall.landed = 0;
        return 1;
    }
    if ((uint32)node->trap.state == 1)
    {
        collision_apply_gravity(&node->trap.fall, mesh->pos.axis, node->trap.floor, 0);
        if (node->trap.fall.landed)
        {
            node->trap.state = 2;
            effects_spawn_impact_dust(mesh, 193);
            node->trap.timer = 0;
            player_play_impact_sound(700);
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[1] = -20;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 3, 7);
            for (i = 0; i < 3; ++i)
            {
                effects_spawn_debris(mesh->pos.axis, 36, startup_next_random() & 4095, 1, 0, 50);
            }
        }
        mode = 1;
    }
    else if ((uint32)node->trap.state == 2)
    {
        timer = node->trap.timer;
        node->trap.timer = timer + 1;
        if (timer >= 61)
        {
            node->trap.timer = 0;
            node->trap.state = 3;
        }
        mode = 2;
    }
    else if ((uint32)node->trap.state == 3)
    {
        mesh->pos.uy -= 100;
        timer = (uint16)(node->trap.timer + 1);
        node->trap.timer = timer;
        if (timer == 80)
        {
            node->trap.state = 0;
            node->trap.timer = (uint8)startup_next_random() + 127;
        }
        mode = 2;
    }
    else
    {
        /* Type 49 construction and transitions restrict states to 0..3 */
        abort();
    }
    billboards_align_ground_shadow(mesh->pos.axis, 2000, &mesh->rot, node->trap.region, node->trap.shadow);
    mesh->rot.axis[2] = 0;
    mesh->rot.axis[0] = 0;
    if (mode == 2)
    {
        contact = node->trap.contact;
        for (i = 0; i < 4; ++i)
        {
            words[i] = mesh->pos.axis[i];
        }
        for (i = 0; i < 4; ++i)
        {
            contact->pos.axis[i] = words[i];
        }
        node->trap.contact->yaw = mesh->rot.axis[1];
        collision_register_body(node->trap.contact);
    }
    if (mode == 1)
    {
        heading = ((game_frame.number & 1) << 11) - 1024 & 4095;
        col = node->trap.col;
        col->damage = 0x8002;
        node->trap.col->heading = heading;
        node->trap.col->strength = 80;
        collision_register_attack(node->trap.col);
    }
    billboards_draw_ground_shadow(node->trap.shadow);
    if (nearby.distance[nearby.nearest] < 6000 && mode == 1)
    {
        uint32 floor_height = node->trap.floor;
        camera_add_target(mesh->pos.ux, mesh->pos.uz, floor_height, ((sint32)(mesh->pos.uy - floor_height) >> 1) + floor_height, 2);
    }
    lighting_set_ground_light(node->trap.region);
    mesh_render_draw_lit(mesh);
    result = objects_is_outside_region_range(node->trap.region, 15, 0);
    if ((uint16)result)
    {
        objects_release_falling_trap(node);
        return objects_recycle(node);
    }
    return result;
}

uint32 props_spawn_oscillating_obstacle(uint32 region, uint32 offset, uint32 variant)
{
    FUNCTION_MARKER(0x8002AA44, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    COLLIDER *col;
    uint32 heading, result;
    if (!node)
        return 50;
    node->kind = 50;
    mesh = models_create_mesh();
    models_bind_mesh_model(491, mesh);
    col = collision_create_collider();
    node->trap.col = col;
    collision_add_col_mesh(col, mesh, 1);
    col->attacker = 0xFFFF;
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    heading = ground_place_on((uint16)region, ((sint16)offset), mesh->pos.axis) - 1024 & 4095;
    mesh->rot.axis[1] = heading;
    if ((uint16)variant)
        mesh->rot.axis[1] = heading + 1024;
    mesh->pos.uy -= mesh->model->radius;
    node->trap.mesh = mesh;
    node->trap.region = 0xFFFF;
    node->trap.floor = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->trap.region);
    node->trap.vel = 8192;
    node->trap.phase = 0;
    node->trap.dir = 1;
    result = startup_next_random() & 1;
    if (result)
    {
        result = 0 - node->trap.vel;
        node->trap.dir = 0;
        node->trap.vel = result;
    }
    return result;
}

uint32 props_update_oscillating_obstacle(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x8003C7F4, "SLES_007.30");
    MESH *mesh = node->trap.mesh;
    COLLIDER *col;
    uint32 vel;
    uint32 angle, channel, volume, result, heading;
    collision_measure_player_distances(mesh->pos.axis, &nearby);
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    angle = geometry_get_signed_angle((sint16)mesh->rot.axis[2]);
    vel = node->trap.vel + ((sint16)angle < 0 ? 128 : (uint32)-128);
    vel -= ((sint16)angle) >> 2;
    node->trap.vel = vel;
    node->trap.phase += vel;
    mesh->rot.axis[2] = (sint32)node->trap.phase >> 8;
    heading = ((game_frame.number & 1) << 11) - 1024 & 4095;
    col = node->trap.col;
    col->damage = 0x8002;
    node->trap.col->heading = heading;
    node->trap.col->strength = 80;
    collision_register_attack(node->trap.col);
    lighting_set_ground_light(node->trap.region);
    mesh_render_draw_lit(mesh);
    if ((uint16)(angle - 1) < 399 && node->trap.dir && (sint32)node->trap.vel < 0 || (uint16)(angle + 399) < 399 && !node->trap.dir && (sint32)node->trap.vel > 0)
    {
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(32000);
        audio_queue_sound(1, channel, 1, 300, volume, (uint16)sound_pan);
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(32000);
        audio_queue_sound(1, channel, 21, 300, volume, (uint16)sound_pan);
        node->trap.dir ^= 1;
    }
    result = objects_is_outside_region_range(node->trap.region, 15, 0);
    if ((uint16)result)
    {
        objects_release_oscillating_obstacle(node);
        return objects_recycle(node);
    }
    return result;
}
