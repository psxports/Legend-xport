#include "animated_surface.h"
#include "hd.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "campaign.h"
#include "collision.h"
#include "display.h"
#include "effects.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "player.h"
#include "props.h"
#include "startup.h"

static void animated_surface_draw_flat_mesh(MESH *mesh);

static uint32 animated_surface_get_wave_vertex(const GEOMETRY_VERTEX *corners, uint32 column, uint32 row, GEOMETRY_VERTEX *output)
{
    FUNCTION_MARKER(0x80038C60, "SLES_007.30");
    sint32 first[3], second[3], a, product, result = 0;
    uint32 i;
    for (i = 0; i < 3; ++i)
    {
        a = (sint16)corners[0].axis[i];
        product = (((sint16)corners[2].axis[i]) - a) * row;
        first[i] = (sint16)(a + (uint32)(product / 4));
    }
    for (i = 0; i < 3; ++i)
    {
        a = (sint16)corners[1].axis[i];
        product = (((sint16)corners[3].axis[i]) - a) * row;
        second[i] = (sint16)(a + (uint32)(product / 4));
    }
    for (i = 0; i < 3; ++i)
    {
        result = (uint32)first[i] + (uint32)(((sint32)((second[i] - first[i]) * column)) / 8);
        output->axis[i] = result;
    }
    return result;
}

uint32 animated_surface_spawn_burst_sequence(const uint32 *pos, uint32 period, uint32 scale, uint32 kind)
{
    FUNCTION_MARKER(0x80028EA0, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 y, z, pad, tex;
    if (!node)
        return 30;
    node->kind = 30;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    node->sequence.pos.ux = pos[0];
    node->sequence.pos.uy = y;
    node->sequence.pos.uz = z;
    node->sequence.pos.pad = pad;
    node->sequence.scale = scale - 1;
    node->sequence.period = period;
    node->sequence.tick = 0;
    node->sequence.frame = 0;
    tex = (uint16)kind ? 180 : 174;
    node->sequence.tex = tex;
    return tex;
}

uint32 animated_surface_update_burst_sequence(OBJECT *node)
{
    FUNCTION_MARKER(0x800398F0, "SLES_007.30");
    uint32 counter, result;
    props_draw_billboard(node->sequence.pos.axis, (uint16)(node->sequence.tex + node->sequence.frame), node->sequence.scale, 0, 128);
    counter = (uint16)(node->sequence.tick + 1);
    node->sequence.tick = counter;
    result = counter;
    if ((uint32)node->sequence.period < counter)
    {
        node->sequence.tick = 0;
        node->sequence.frame += 1;
        result = 6;
        if (node->sequence.frame == 6)
            return objects_recycle(node);
    }
    return result;
}

void animated_surface_update_falling_trail_object(OBJECT *node)
{
    PROXIMITY nearby;
    FUNCTION_MARKER(0x800395B8, "SLES_007.30");
    MESH *mesh = node->drop.mesh, *root = node->drop.root;
    COLLIDER *col;
    uint32 floor, i, phase, heading;
    mesh->rot.axis[0] = mesh->rot.axis[0] - 128 & 4095;
    col = node->drop.col;
    if (col->mask)
        col->mask = 0;
    collision_measure_player_distances(root->pos.axis, &nearby);
    floor = ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    node->drop.floor = floor;
    collision_apply_gravity(&node->drop.fall, root->pos.axis, floor, 1);
    node->drop.angles[0] = 0;
    node->drop.angles[1] = root->rot.axis[1];
    node->drop.angles[2] = 0;
    geometry_move_along_yaw(root->pos.axis, 120, node->drop.angles[1]);
    if (!(game_frame.number & 3))
    {
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[1] = -20;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_spr_particle(root->pos.axis, geometry_workspace.vector.axis, 3, 6);
    }
    if (node->drop.fall.landed)
    {
        effects_request_scr_shake(8);
        game_frame.flash[0] = 128;
        game_frame.flash[1] = 64;
        game_frame.flash_step = 8;
        player_play_impact_sound(700);
        animated_surface_spawn_burst_sequence(root->pos.axis, 3, 7, 0);
        for (i = 0; i < 3; ++i)
        {
            effects_spawn_debris(root->pos.axis, 36, startup_next_random() & 4095, 1, 0, 50);
        }
        display_finish_trail(node->drop.trail);
        objects_release_dropping_trap(node);
        objects_recycle(node);
        return;
    }
    billboards_align_ground_shadow(root->pos.axis, 1500, &root->rot, node->drop.region, node->drop.shadow);
    phase = (game_frame.number & 1) << 10;
    col = node->drop.col;
    col->damage = 49160;
    heading = root->rot.axis[1] + phase - 512 & 4095;
    node->drop.col->heading = heading;
    node->drop.col->strength = 80;
    collision_register_attack(node->drop.col);
    billboards_draw_model_shadow(node->drop.shadow);
    if (nearby.distance[nearby.nearest] < 8000)
        effects_add_radar_marker(root->pos.axis, 1);
    phase = game_frame.number & 3;
    if (phase == 0 || phase == 2)
        mesh_render_draw_flash(root, 255, 64, 0);
    else
        animated_surface_draw_flat_mesh(root);
    display_append_trail(node->drop.trail, mesh, 1);
    if (game_progress.stage != 19)
        lighting_queue_point_light(root->pos.axis, 255, 128, 0);
}

uint32 animated_surface_spawn_falling_trail(const uint32 *pos, uint32 heading)
{
    FUNCTION_MARKER(0x80028C94, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *root, *mesh;
    COLLIDER *col;
    uint32 y, z, pad, channel, volume;
    if (!node)
        return 29;
    node->kind = 29;
    root = models_create_mesh();
    mesh = models_create_mesh();
    models_bind_mesh_model(489, mesh);
    models_set_mesh_rot_order(root, 1);
    models_attach_mesh(root, mesh, 0, (uint16)-825, 0);
    col = collision_create_collider();
    node->drop.col = col;
    collision_add_col_mesh(col, mesh, 0);
    col->attacker = 0xFFFF;
    node->drop.fall.vel = -4000 - (startup_next_random() & 1023);
    node->drop.fall.gravity = 150;
    node->drop.fall.landed = 0;
    root->rot.axis[0] = 0;
    root->rot.axis[2] = 0;
    root->rot.axis[1] = heading;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    root->pos.ux = pos[0];
    root->pos.uy = y;
    root->pos.uz = z;
    root->pos.pad = pad;
    node->drop.region = 0xFFFF;
    ground_get_height(root->pos.ux, root->pos.uz, &node->drop.region);
    node->drop.root = root;
    node->drop.mesh = mesh;
    node->drop.trail = display_create_trail(0, 10);
    audio_set_sound_distance(root->pos.ux, root->pos.uz);
    audio_update_sound_pan(root->pos.ux, root->pos.uz);
    channel = (uint16)audio_find_sound_voice();
    volume = (uint16)audio_attenuate_volume(12000);
    return audio_queue_sound(1, channel, 61, 1200, volume, (uint16)sound_pan);
}

static uint32 animated_surface_spawn_region_trail(uint32 region)
{
    FUNCTION_MARKER(0x80028E38, "SLES_007.30");
    uint32 pos[4] = {0, 0, 0, 0};
    uint32 heading = ground_place_on((uint16)region, 0, pos) + 1024 & 4095;
    uint32 random = startup_next_random();
    pos[2] += 2048 + (random & 2047);
    pos[1] += 2048;
    return animated_surface_spawn_falling_trail(pos, heading);
}

/* Native helper for the four projected bounds */
static sint32 animated_surface_overlaps(const POLY_GT4 *poly, uint32 vertical, sint32 limit)
{
    uint32 i;
    sint32 minimum = vertical ? poly->p[0].xy.y : poly->p[0].xy.x;
    sint32 maximum = minimum, val;
    for (i = 1; i < 4; ++i)
    {
        val = vertical ? poly->p[i].xy.y : poly->p[i].xy.x;
        if (val < minimum)
            minimum = val;
        if (val > maximum)
            maximum = val;
    }
    sint32 margin = vertical ? 0 : hd_margin();
    return minimum < limit + margin && maximum > -margin;
}

/* Native helper for the original packed vertex loads */

static void animated_surface_draw_flat_mesh(MESH *mesh)
{
    FUNCTION_MARKER(0x8001B824, "SLES_007.30");
    static const uint8 packet_sizes[6] = {20, 24, 28, 36, 32, 40};
    uint32 visible = mesh->visible;
    uint8 *packet = game_frame.packet_cursor;
    uint32 *ordering = game_frame.ordering_table;
    uint32 kind, i, radius, depth, prim;
    uint32 *tag;
    hd_begin_model(mesh);
    do
    {
        MODEL_RESOURCE *model = mesh->model;
        mesh->flags &= 1;
        models_transform_mesh(mesh);
        if (model && visible)
        {
            depth = mesh->proj.uz;
            radius = model->radius;
            if ((sint32)(depth + radius) >= 129)
            {
                if ((sint32)(depth - radius) < 20000)
                {
                    if (mesh->flags)
                    {
                        if (!((uint16)models_is_mesh_outside_view(mesh, radius)))
                        {
                            mesh->flags |= 2;
                            camera_load_view_rot();
                            if (!mesh->hidden)
                            {
                                models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                                geometry_load_rot(0);
                            }
                            hd_set_mesh(mesh, NULL);
                            const MODEL_SURFACE *surface = &model->surface;
                            for (kind = 0; kind < 6; ++kind)
                            {
                                const FACE_GROUP *grp = &surface->groups[kind];
                                for (prim = 0; prim < grp->count; ++prim)
                                {
                                    display_check_packet_space(packet, 52);
                                    uint32 *words = (uint32 *)packet;
                                    const MODEL_FACE *face = &grp->faces[prim];
                                    models_project_face_triangle(surface, face);
                                    if (kind < 4)
                                        words[1] = face->color[0].packed;
                                    else if (kind == 4)
                                        words[3] = face->tex[0].packed;
                                    else
                                        words[9] = words[9] & 0xFFFF0000 | face->tex[2].attribute;
                                    xport_gte_execute(0x1400006);
                                    if (hd_front_face(mesh, (sint32)xport_gte_read_data(24), face, surface->vertices, 3 + (kind & 1)))
                                    {
                                        xport_gte_execute(0x158002D);
                                        depth = (sint32)xport_gte_read_data(7) >> 2;
                                        if (depth - 16 < 2484)
                                        {
                                            for (i = 0; i < 3; ++i)
                                            {
                                                words[2 + (kind < 2 ? 1 : 2) * i] = xport_gte_read_data(12 + i);
                                            }
                                            if (kind & 1)
                                            {
                                                models_load_mesh_vertex(&surface->vertices[face->vertex[3]], 0);
                                                xport_gte_execute(0x180001);
                                                if (kind != 5)
                                                    words[kind == 1 ? 5 : 8] = xport_gte_read_data(14);
                                            }
                                            if (kind == 2)
                                            {
                                                words[3] = face->color[1].packed;
                                                words[5] = face->color[2].packed;
                                            }
                                            else if (kind == 3)
                                            {
                                                for (i = 0; i < 3; ++i)
                                                {
                                                    words[3 + 2 * i] = face->color[i + 1].packed;
                                                }
                                            }
                                            else if (kind == 4)
                                            {
                                                words[1] = face->color[0].packed;
                                                words[5] = face->tex[1].packed;
                                                words[7] = face->tex[2].packed;
                                            }
                                            else if (kind == 5)
                                            {
                                                words[1] = face->color[0].packed;
                                                words[3] = face->tex[0].packed;
                                                words[5] = face->tex[1].packed;
                                                words[8] = xport_gte_read_data(14);
                                                words[7] = words[7] & 0xFFFF0000 | face->tex[2].uv;
                                            }
                                            tag = ordering + depth;
                                            setlen(packet, packet_sizes[kind] / 4 - 1);
                                            hd_record_face(packet, mesh, face, surface->vertices, 3 + (kind & 1), 1);
                                            AddPrim(tag, packet);
                                            packet += packet_sizes[kind];
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        mesh = mesh->next;
    } while (mesh);
    game_frame.packet_cursor = packet;
    hd_end_model(HD_UNLIT, NULL);
}

uint32 animated_surface_update_wave_surface(OBJECT *node)
{
    FUNCTION_MARKER(0x80038E20, "SLES_007.30");
    uint32 region;
    sint32 kind;
    uint32 i;
    uint32 row;
    uint32 column;
    uint32 wave;
    uint32 phase;
    uint8 *packet;
    uint32 *ordering;
    uint32 clut, page;
    uint32 countdown, sel = 8000;
    GEOMETRY_VERTEX points[4] = {0};
    uint32 vel;
    sint32 color;
    sint32 depth;
    uint32 avg;
    sint32 target;
    node->water.phase = node->water.phase + 1 & 63;
    region = game_camera.gallery_tile;
    if (region == 0xFFFF)
        return 0xFFFF;
    kind = ground_get_tile(region)->region;
    if (kind < (sint16)node->water.first || (sint16)node->water.last < kind)
        return 1;
    geometry_workspace.vector.axis[2] = node->water.center.uz - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = node->water.center.ux - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = node->water.center.uy - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    camera_load_view_rot();
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
    }
    packet = game_frame.packet_cursor;
    ordering = game_frame.ordering_table;
    const MODEL_FACE *tex = models_get_res(488)->surface.groups[5].faces;
    clut = tex->tex[0].attribute;
    page = tex->tex[1].attribute;
    for (i = 0; i < 4; ++i)
    {
        node->water.height[i] += node->water.vel[i];
        if (((sint16)node->water.height[i]) < -1280)
        {
            vel = node->water.vel[i];
            node->water.height[i] = (uint16)-1280;
            node->water.vel[i] = 0 - vel;
        }
        if ((sint16)node->water.height[i] >= 0)
        {
            vel = node->water.vel[i];
            node->water.height[i] = 0;
            node->water.vel[i] = 0 - vel;
        }
    }
    phase = (uint8)node->water.phase & 63;
    for (row = 0; row < 4; ++row)
    {
        for (column = 0; column < 8; ++column)
        {
            animated_surface_get_wave_vertex(node->water.corners, column, row, &points[0]);
            animated_surface_get_wave_vertex(node->water.corners, column + 1, row, &points[1]);
            animated_surface_get_wave_vertex(node->water.corners, column, row + 1, &points[2]);
            wave = column + 2 * row;
            for (i = 0; i < 3; ++i)
            {
                points[i].axis[1] += node->water.height[wave + i & 3];
                xport_gte_write_data(2 * i, points[i].packed[0]);
                xport_gte_write_data(2 * i + 1, points[i].packed[1]);
            }
            xport_gte_execute(0x280030);
            animated_surface_get_wave_vertex(node->water.corners, column + 1, row + 1, &points[3]);
            xport_gte_execute(0x158002D);
            depth = (sint32)xport_gte_read_data(7) >> 2;
            if ((uint32)(depth + 199) >= 2499)
                continue;
            display_check_packet_space(packet, 52);
            POLY_GT4 *poly = (void *)packet;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            points[3].axis[1] += node->water.height[wave + 3 & 3];
            xport_gte_write_data(0, points[3].packed[0]);
            xport_gte_write_data(1, points[3].packed[1]);
            xport_gte_execute(0x180001);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            if (!hd_enabled() && (!animated_surface_overlaps(poly, 0, 384) || !animated_surface_overlaps(poly, 1, 256)))
                continue;
            setPolyGT4(poly);
            poly->p[0].rgbc.code = 60;
            for (i = 0; i < 3; ++i)
            {
                color = (-((sint16)node->water.height[wave + i & 3]) >> 3) + 64;
                poly->p[i].rgbc.r = color;
                poly->p[i].rgbc.g = color;
                poly->p[i].rgbc.b = ((sint16)color + ((uint32)(uint16)color >> 15)) >> 1;
            }
            color = (-((sint16)node->water.height[wave + 3 & 3]) >> 3) + 64;
            poly->p[0].attr = clut;
            poly->p[0].uv.v = 64;
            poly->p[1].uv.v = 64;
            poly->p[2].uv.v = 127;
            poly->p[3].uv.v = 127;
            poly->p[3].rgbc.r = color;
            poly->p[3].rgbc.g = color;
            poly->p[0].uv.u = phase;
            poly->p[1].uv.u = phase + 63;
            poly->p[2].uv.u = phase;
            poly->p[3].uv.u = phase + 63;
            poly->p[3].rgbc.b = ((sint16)color + ((uint32)(uint16)color >> 15)) >> 1;
            poly->p[1].attr = page;
            hd_record_water(packet, node, node->water.center.axis, node->water.corners, row, column, node->water.height);
            AddPrim((ordering + (uint32)(depth + 200)), packet);
            packet += 52;
        }
    }
    countdown = node->water.countdown;
    game_frame.packet_cursor = packet;
    node->water.countdown = countdown - 1;
    if (countdown)
        return countdown - 1;
    node->water.countdown = 2 * ((startup_next_random() & 127) + 30);
    if (players[0].active)
    {
        sel = players[0].region;
        if (players[1].active)
        {
            avg = (sint16)sel + (sint16)players[1].region;
            sel = (avg + (avg >> 31)) >> 1;
        }
    }
    else if (players[1].active)
        sel = players[1].region;
    if ((sint16)sel == 8000)
        return 8000;
    target = (sint16)(sel - 3 + (startup_next_random() & 7));
    if (target < (sint16)node->water.first + 5 || (sint16)node->water.last - 5 < target)
        return 1;
    return animated_surface_spawn_region_trail(target);
}
