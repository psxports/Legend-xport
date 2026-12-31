#include "collision.h"
#include "audio.h"
#include "camera.h"
#include "display.h"
#include "effects.h"
#include "enemy.h"
#include "geometry.h"
#include "models.h"
#include "player.h"
#include "startup.h"

#include <stdlib.h>

static BODY *bodies[64];
static COLLIDER *attacks[128];
COLLIDER *defenses[128];
static uint16 body_count, attack_count;
uint16 defense_count;
static uint64 next_identity;

typedef struct CONTACT_RELEASE
{
    void *storage;
    struct CONTACT_RELEASE *next;
} CONTACT_RELEASE;

static CONTACT_RELEASE *pending;
static sint32 collecting;

void collision_release_contact_storage(void *storage)
{
    if (!collecting)
    {
        free(storage);
        return;
    }
    CONTACT_RELEASE *entry = malloc(sizeof(*entry));
    if (!entry)
        abort();
    entry->storage = storage;
    entry->next = pending;
    pending = entry;
}

static void collision_finish_contacts(void)
{
    collecting = 0;
    while (pending)
    {
        CONTACT_RELEASE *entry = pending;
        pending = entry->next;
        free(entry->storage);
        free(entry);
    }
}

static uint32 collision_get_radius_reduction(const BODY *collider)
{
    uint32 angle = collider->bearing - collider->yaw + 1024 & 4095;
    uint32 factor;
    uint32 product;
    sint32 adjusted;
    if (angle < 1024)
        factor = angle;
    else if (angle < 2048)
        factor = 2048 - angle;
    else if (angle < 3072)
        factor = angle - 2048;
    else
        factor = 4096 - angle;
    product = factor * collider->radius;
    adjusted = (sint32)product < 0 ? product + 1023 : product;
    return (sint32)((adjusted >> 10) + (uint32)(adjusted >> 12)) >> 1;
}

BODY *collision_create_body(void)
{
    FUNCTION_MARKER(0x800471B4, "SLES_007.30");
    BODY *result = calloc(1, sizeof(*result));
    if (!result)
        abort();
    result->moved = 0;
    return result;
}

void collision_reset_bodies(void)
{
    FUNCTION_MARKER(0x800471D8, "SLES_007.30");
    body_count = 0;
}

uint32 collision_register_body(BODY *body)
{
    FUNCTION_MARKER(0x800471E8, "SLES_007.30");
    uint32 count = body_count;
    body->moved = 0;
    if (count >= 64)
        return 0;
    body_count = count + 1;
    bodies[count] = body;
    return 4 * count;
}

static uint32 collision_separate_pair(BODY *first, BODY *second)
{
    FUNCTION_MARKER(0x80046D2C, "SLES_007.30");
    uint32 height_first = first->pos.uy, height_second = second->pos.uy, radius, distance, angle, penetration, dx, adjusted_radius = 0, result;
    if ((sint32)height_first < (sint32)height_second)
    {
        if ((sint32)second->height < (sint32)(height_second - height_first))
            return 1;
    }
    else
    {
        if ((sint32)first->height < (sint32)(height_first - height_second))
            return 1;
    }
    radius = first->radius + second->radius;
    distance = geometry_get_planar_distance(first->pos.ux - second->pos.ux, first->pos.uz - second->pos.uz);
    if ((sint32)radius < (sint32)distance)
        return 1;
    angle = geometry_get_heading_from_delta(second->pos.ux - first->pos.ux, second->pos.uz - first->pos.uz, distance) & 4095;
    first->bearing = angle;
    second->bearing = angle + 2048 & 4095;
    if (first->flags & 1)
    {
        radius -= collision_get_radius_reduction(first);
        adjusted_radius = 1;
    }
    if (second->flags & 1)
    {
        radius -= collision_get_radius_reduction(second);
        adjusted_radius = 1;
    }
    if (adjusted_radius && (sint32)radius < (sint32)distance)
        return 1;
    second->moved = 1;
    first->moved = 1;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    angle = second->bearing;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)angle;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    penetration = radius - distance;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)penetration;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    if (penetration & 0x8000)
        geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)(geometry_workspace.vertex.axis[2] + 8);
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    if ((first->flags | second->flags) & 128)
    {
        if (second->flags & 128)
        {
            dx = first->pos.ux;
            dx += geometry_workspace.vector.axis[0];
            first->pos.ux = dx;
            result = first->pos.uz;
            result += geometry_workspace.vector.axis[2];
            first->pos.uz = result;
        }
        else
        {
            dx = second->pos.ux;
            dx -= geometry_workspace.vector.axis[0];
            second->pos.ux = dx;
            result = second->pos.uz;
            result -= geometry_workspace.vector.axis[2];
            second->pos.uz = result;
        }
    }
    else
    {
        first->pos.ux += (sint32)geometry_workspace.vector.axis[0] >> 1;
        first->pos.uz += (sint32)geometry_workspace.vector.axis[2] >> 1;
        second->pos.ux -= (sint32)geometry_workspace.vector.axis[0] >> 1;
        result = (sint32)geometry_workspace.vector.axis[2] >> 1;
        second->pos.uz -= result;
    }
    return result;
}

void collision_separate_bodies(void)
{
    FUNCTION_MARKER(0x800470FC, "SLES_007.30");
    uint32 i = 0;
    while ((uint16)i < body_count)
    {
        uint32 j = (uint16)(i + 1);
        while ((uint16)j < body_count)
        {
            collision_separate_pair(bodies[i], bodies[j]);
            ++j;
        }
        ++i;
    }
}

COLLIDER *collision_create_collider(void)
{
    FUNCTION_MARKER(0x800474F4, "SLES_007.30");
    COLLIDER *result = calloc(1, sizeof(*result));
    if (!result)
        abort();
    result->references = 1;
    result->identity = ++next_identity;
    result->player = 0xFFFF;
    result->mask = 0;
    result->count = 0;
    result->owner = 0;
    result->hits_players = 1;
    result->flags = 0;
    return result;
}

uint32 collision_add_col_mesh(COLLIDER *col, MESH *mesh, uint32 mode)
{
    FUNCTION_MARKER(0x80047534, "SLES_007.30");
    if (!mesh->model->center_count || col->count >= 20)
        return 0;
    col->modes[col->count] = mode;
    col->parts[col->count] = mesh;
    return ++col->count;
}

void collision_reset_colliders(void)
{
    FUNCTION_MARKER(0x80047590, "SLES_007.30");
    collecting = 1;
    attack_count = 0;
    defense_count = 0;
}

uint32 collision_register_attack(COLLIDER *col)
{
    FUNCTION_MARKER(0x800475A8, "SLES_007.30");
    uint32 active = col->count, count;
    col->radius = 0;
    col->mask = 0;
    col->flags = 0;
    if (!active)
        return 0;
    count = attack_count;
    if (count >= 128)
        return count + 1;
    attack_count = count + 1;
    attacks[count] = col;
    return 4 * count;
}

uint32 collision_register_defense(COLLIDER *col)
{
    FUNCTION_MARKER(0x800475F4, "SLES_007.30");
    uint32 result = col->count;
    col->radius = 0;
    col->mask = 0;
    col->contact = 0;
    if (result)
    {
        uint32 count = defense_count;
        result = count + 1;
        if (count < 128)
        {
            defense_count = result;
            result = count * 4;
            defenses[count] = col;
        }
    }
    return result;
}

uint32 collision_measure_spatial_distance(uint32 dx, uint32 dy, uint32 dz)
{
    FUNCTION_MARKER(0x80047640, "SLES_007.30");
    if ((sint32)((sint32)dx < 0 ? 0 - dx : dx) >= 12001)
        dx = 12000;
    if ((sint32)((sint32)dy < 0 ? 0 - dy : dy) >= 12001)
        dy = 12000;
    if ((sint32)((sint32)dz < 0 ? 0 - dz : dz) >= 12001)
        dz = 12000;
    if ((sint32)dx < 12000 || (sint32)dz < 12000 || (sint32)dy < 12000)
        return SquareRoot0(dx * dx + dz * dz + dy * dy);
    return 24000;
}

static uint32 collision_halve_contact(uint32 val)
{
    return (sint32)(val + (val >> 31)) >> 1;
}

uint32 collision_update_col_bounds(COLLIDER *col)
{
    FUNCTION_MARKER(0x80047224, "SLES_007.30");
    uint32 minimum[3] = {1000000, 1000000, 1000000};
    uint32 maximum[3] = {(uint32)-1000000, (uint32)-1000000, (uint32)-1000000};
    uint32 part = 0, vertex, axis, radius, val, high, low;
    uint32 extent, sq = 0, result, words[4];
    if ((sint32)col->count > 0)
    {
        do
        {
            MESH *mesh = col->parts[part];
            MODEL_RESOURCE *model = mesh->model;
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_control(5 + axis, mesh->pos.axis[axis]);
            }
            SetRotMatrix(&mesh->matrix);
            radius = (sint16)model->col_radius;
            vertex = 0;
            while (vertex < (uint32)model->center_count)
            {
                models_load_mesh_vertex(&model->centers[vertex], 0);
                xport_gte_execute(0x480012);
                for (axis = 0; axis < 3; ++axis)
                {
                    geometry_workspace.vector.axis[axis] = xport_gte_read_data(25 + axis);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    val = geometry_workspace.vector.axis[axis];
                    high = val + radius;
                    low = val - radius;
                    if ((sint32)maximum[axis] < (sint32)high)
                        maximum[axis] = high;
                    if ((sint32)low < (sint32)minimum[axis])
                        minimum[axis] = low;
                }
                /* The original copies the fourth scratch word without modifying it */
                for (axis = 0; axis < 4; ++axis)
                {
                    words[axis] = geometry_workspace.vector.axis[axis];
                }
                for (axis = 0; axis < 4; ++axis)
                {
                    mesh->centers[vertex][axis] = words[axis];
                }
                vertex = vertex + 1 & 65535;
            }
            part = part + 1 & 65535;
        } while ((sint32)part < (sint32)col->count);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        col->center.axis[axis] = collision_halve_contact(maximum[axis] + minimum[axis]);
        extent = collision_halve_contact(maximum[axis] - minimum[axis]);
        sq += extent * extent;
    }
    result = SquareRoot0(sq);
    col->radius = result;
    return result;
}

static uint32 collision_spawn_hit_effect(const uint32 *pos, uint32 sound, uint32 kind)
{
    FUNCTION_MARKER(0x800476F4, "SLES_007.30");
    static const uint8 samples[16] = {12, 13, 14, 14, 16, 17, 18, 12, 19, 19, 16, 17, 56, 56, 56, 56};
    static const uint8 sprs[16] = {0, 1, 1, 0, 0, 3, 3, 1, 2, 1, 2, 1, 4, 4, 4, 4};
    uint32 grp = 0, color = 0, idx, effect, pitch, channel, i;
    uint32 result = kind & 15;
    if (result == 4)
        return result;
    result = (uint16)kind;
    if ((kind & 240) >> 4 == 4)
        return result;
    switch ((uint16)kind)
    {
        case 3:
        case 19:
        case 35:
        case 48:
        case 49:
        case 50:
        case 51:
            grp = 3;
            break;
        case 16:
            grp = 2;
            break;
        case 17:
        case 18:
        case 33:
        case 34:
            grp = 1;
            color = 0xFF8040;
            break;
    }
    idx = (uint16)(grp << 2 | startup_next_random() & 3);
    effects_spawn_light_spr(pos, sprs[idx], (sint16)sound, color);
    for (i = 0; i < 5; ++i)
    {
        effects_spawn_hit_spark(pos);
    }
    audio_set_sound_distance(pos[0], pos[2]);
    audio_update_sound_pan(pos[0], pos[2]);
    effect = samples[idx];
    pitch = (startup_next_random() & 255) + 600;
    channel = (uint16)audio_find_sound_voice();
    return audio_queue_sound(1, channel, effect, pitch, 31000, (uint16)sound_pan);
}

static uint32 collision_check_hit(COLLIDER *first, COLLIDER *second)
{
    FUNCTION_MARKER(0x80047864, "SLES_007.30");
    uint32 result, i = 0, j, a, b, count0, count1;
    sint32 radius = first->radius + second->radius;
    result = radius < (sint32)collision_measure_spatial_distance(first->center.ux - second->center.ux, first->center.uy - second->center.uy, first->center.uz - second->center.uz);
    if (result)
        return result;
    result = first->count;
    if ((sint32)result <= 0)
        return result;
    do
    {
        MESH *mesh0 = first->parts[i];
        MODEL_RESOURCE *model0 = mesh0->model;
        sint32 radius0 = (sint16)model0->col_radius;
        count0 = model0->center_count;
        j = 0;
        if ((sint32)second->count > 0)
            do
            {
                MESH *mesh1 = second->parts[j];
                MODEL_RESOURCE *model1 = mesh1->model;
                sint32 sum = radius0 + (sint16)model1->col_radius;
                count1 = model1->center_count;
                for (a = 0; a < count0; ++a)
                {
                    for (b = 0; b < count1; ++b)
                    {
                        const uint32 *p = mesh0->centers[a], *q = mesh1->centers[b];
                        if (sum >= ((sint32)collision_measure_spatial_distance(p[0] - q[0], p[1] - q[1], p[2] - q[2])))
                        {
                            second->mask |= 1u << (j & 31);
                            second->heading = first->heading;
                            second->damage = first->damage;
                            second->strength = first->strength;
                            second->attacker = first->attacker;
                            first->mask |= 1u << (i & 31);
                            first->flags |= second->flags;
                            if (first->modes[i] == 1)
                                second->contact |= 1;
                            return collision_spawn_hit_effect(q, (sint16)first->heading, first->modes[i] << 4 | second->modes[j]);
                        }
                    }
                }
                ++j;
            } while (((uint16)j) < (sint32)second->count);
        ++i;
        result = ((uint16)i) < (sint32)first->count;
    } while (result);
    return result;
}

uint32 collision_resolve_hits(void)
{
    FUNCTION_MARKER(0x80047B68, "SLES_007.30");
    uint32 i = 0;
    while ((uint16)i < attack_count)
    {
        COLLIDER *first = attacks[i];
        uint32 j = 0;
        collision_update_col_bounds(first);
        while ((uint16)j < defense_count)
        {
            COLLIDER *second = defenses[j];
            if (second->owner != first->identity && first->owner != second->identity && (second->player == 0xFFFF || first->hits_players))
            {
                if (!second->radius)
                    collision_update_col_bounds(second);
                collision_check_hit(first, second);
            }
            ++j;
        }
        ++i;
    }
    collision_finish_contacts();
    return 0;
}

COLLIDER *collision_retain_collider(COLLIDER *col)
{
    if (col)
        ++col->references;
    return col;
}

void collision_release_collider(COLLIDER *col)
{
    if (col && !--col->references)
        collision_release_contact_storage(col);
}

static sint32 collision_project_bounds_corners(const uint32 *pos, uint16 radius)
{
    uint32 words[4], idx, camera_z, negative_x, negative_z;
    for (idx = 0; idx < 4; ++idx)
    {
        words[idx] = pos[idx];
    }
    for (idx = 0; idx < 4; ++idx)
    {
        geometry_workspace.vector.axis[idx] = words[idx];
    }
    geometry_workspace.vector.axis[0] -= game_camera.pos.ux;
    camera_z = game_camera.pos.uz;
    geometry_workspace.vector.axis[1] -= game_camera.pos.uy;
    geometry_workspace.vector.axis[2] -= camera_z;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    for (idx = 0; idx < 3; ++idx)
    {
        xport_gte_write_control(5 + idx, geometry_workspace.vector.axis[idx]);
    }
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    negative_x = -radius;
    geometry_workspace.vertex.axis[0] = (uint16)negative_x;
    geometry_workspace.vertex.axis[1] = (uint16)-radius;
    negative_z = -radius;
    geometry_workspace.vertex.axis[2] = (uint16)negative_z;
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    geometry_workspace.vertex.axis[2] = (uint16)(negative_z + 2 * radius);
    xport_gte_write_data(2, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(3, geometry_workspace.vertex.packed[1]);
    geometry_workspace.vertex.axis[0] = (uint16)(negative_x + 2 * radius);
    xport_gte_write_data(4, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(5, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x280030);
    xport_gte_execute(0x158002D);
    return (sint32)xport_gte_read_data(7) >> 2;
}

static uint32 collision_finish_bounds_packet(LINE_F4 *line, uint16 radius, uint32 *entry)
{
    line->p[0].xy = xport_gte_read_data(12);
    line->p[1].xy = xport_gte_read_data(13);
    line->p[2].xy = xport_gte_read_data(14);
    geometry_workspace.vertex.axis[2] = (uint16)(geometry_workspace.vertex.axis[2] - 2 * radius);
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    line->p[3].xy = xport_gte_read_data(14);
    AddPrim(entry, line);
    return *entry;
}

void collision_draw_mesh_bounds(MESH *mesh)
{
    MODEL_RESOURCE *shape;
    uint8 *packet;
    uint32 *ordering_table;
    uint16 point;
    uint32 depth;
    FUNCTION_MARKER(0x8001E444, "SLES_007.30");
    packet = game_frame.packet_cursor;
    ordering_table = game_frame.ordering_table;
    do
    {
        shape = mesh->model;
        if (shape)
        {
            point = 0;
            if (shape->center_count)
            {
                do
                {
                    display_check_packet_space(packet, 28);
                    LINE_F4 *line = (void *)packet;
                    setLineF4(line);
                    line->rgbc.g = 255;
                    line->rgbc.r = 0;
                    line->rgbc.b = 0;
                    depth = collision_project_bounds_corners(mesh->centers[point], shape->col_radius);
                    ++point;
                    if (depth - 16 < 0x9B4)
                    {
                        collision_finish_bounds_packet(line, shape->col_radius, ordering_table + depth);
                        packet += 28;
                    }
                } while (point < shape->center_count);
            }
        }
        mesh = mesh->next;
    } while (mesh);
    game_frame.packet_cursor = packet;
}

uint32 collision_draw_body_bounds(const uint32 *pos, uint16 radius)
{
    uint8 *packet;
    uint32 *ordering_table;
    uint32 result;
    uint32 depth;
    FUNCTION_MARKER(0x8001E770, "SLES_007.30");
    packet = game_frame.packet_cursor;
    ordering_table = game_frame.ordering_table;
    display_check_packet_space(packet, 28);
    LINE_F4 *line = (void *)packet;
    setLineF4(line);
    line->rgbc.r = 0;
    line->rgbc.g = 255;
    line->rgbc.b = 0;
    depth = collision_project_bounds_corners(pos, radius);
    result = depth - 16 < 0x9B4;
    if (result)
    {
        result = collision_finish_bounds_packet(line, radius, ordering_table + depth);
        packet += 28;
    }
    game_frame.packet_cursor = packet;
    return result;
}

sint32 collision_draw_col_bounds(const COLLIDER *meshes, sint16 r)
{
    MESH *mesh;
    MODEL_RESOURCE *shape;
    uint8 *packet;
    uint32 *ordering_table;
    uint16 mesh_idx = 0, point;
    sint32 count;
    uint32 depth;
    FUNCTION_MARKER(0x8001EA14, "SLES_007.30");
    packet = game_frame.packet_cursor;
    count = meshes->count;
    ordering_table = game_frame.ordering_table;
    if (count > 0)
    {
        do
        {
            mesh = meshes->parts[mesh_idx];
            shape = mesh->model;
            point = 0;
            if (shape->center_count)
            {
                do
                {
                    display_check_packet_space(packet, 28);
                    LINE_F4 *line = (void *)packet;
                    setLineF4(line);
                    line->rgbc.r = r ? 255 : 0;
                    line->rgbc.g = r ? 0 : 255;
                    line->rgbc.b = 0;
                    depth = collision_project_bounds_corners(mesh->centers[point], shape->col_radius);
                    ++point;
                    if (depth - 16 < 0x9B4)
                    {
                        collision_finish_bounds_packet(line, shape->col_radius, ordering_table + depth);
                        packet += 28;
                    }
                } while (point < shape->center_count);
            }
            ++mesh_idx;
            count = meshes->count;
        } while (mesh_idx < count);
        count = mesh_idx;
    }
    game_frame.packet_cursor = packet;
    return count;
}

TARGETS object_targets;

void collision_begin_target_frame(void)
{
    object_targets.prev_count = object_targets.count;
    object_targets.count = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        object_targets.front[i].enemy = NULL;
        object_targets.front[i].proximity.distance[i] = 1000000;
        object_targets.back[i].enemy = NULL;
        object_targets.back[i].proximity.distance[i] = 1000000;
    }
}

void collision_measure_player_distances(const uint32 *pos, PROXIMITY *rec)
{
    FUNCTION_MARKER(0x80051F74, "SLES_007.30");
    for (uint32 i = 0; i < 4; ++i)
    {
        rec->pos.axis[i] = pos[i];
    }
    rec->distance[1] = 1000000;
    rec->distance[0] = 1000000;
    rec->nearest = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        PLAYER *player = &players[i];
        if (player->active)
            rec->distance[i] = geometry_get_planar_distance(pos[0] - player->pos.ux, pos[2] - player->pos.uz);
    }
    if (rec->distance[1] < rec->distance[0])
        rec->nearest = 1;
}

void collision_add_object_target(const PROXIMITY *rec)
{
    FUNCTION_MARKER(0x80030FE0, "SLES_007.30");
    if (object_targets.count < 8)
        object_targets.objects[object_targets.count++] = *rec;
}

void collision_aim_at_nearest_object(const uint32 *pos, uint32 *target)
{
    FUNCTION_MARKER(0x8003B384, "SLES_007.30");
    sint32 best = 1000000;
    for (uint32 i = 0; i < object_targets.prev_count; ++i)
    {
        const PROXIMITY *entry = &object_targets.objects[i];
        uint32 x = pos[0] - entry->pos.ux, z = pos[2] - entry->pos.uz;
        sint32 distance = SquareRoot0(x * x + z * z);
        if (distance < best)
        {
            for (uint32 j = 0; j < 4; ++j)
            {
                target[j] = entry->pos.axis[j];
            }
            best = distance;
            target[1] -= 800;
        }
    }
}

static void collision_select_grab_target(GRAB_TARGET *target, ENEMY *enemy, const PROXIMITY *rec, uint16 idx)
{
    if (target->enemy && rec->distance[idx] >= target->proximity.distance[idx])
        return;
    target->enemy = enemy;
    target->proximity = *rec;
}

void collision_select_front_target(ENEMY *enemy, const PROXIMITY *rec, uint16 idx)
{
    FUNCTION_MARKER(0x80040C7C, "SLES_007.30");
    collision_select_grab_target(&object_targets.front[idx], enemy, rec, idx);
}

void collision_select_back_target(ENEMY *enemy, const PROXIMITY *rec, uint16 idx)
{
    FUNCTION_MARKER(0x80040FD0, "SLES_007.30");
    collision_select_grab_target(&object_targets.back[idx], enemy, rec, idx);
}

uint32 collision_apply_actor_gravity(FALL_STATE *motion, uint32 *point, uint32 floor, uint32 effects)
{
    FUNCTION_MARKER(0x800519E4, "SLES_007.30");
    uint32 vel = motion->vel + ((sint16)motion->gravity);
    uint32 result, force, sound, channel;
    motion->landed = 0;
    motion->vel = vel;
    point[1] += (sint32)vel >> 3;
    result = (sint32)point[1] < (sint32)floor;
    if ((sint32)motion->vel > 0 && !result)
    {
        point[1] = floor;
        result = 1;
        if ((sint32)motion->vel >= 1025 && (uint16)effects)
        {
            geometry_workspace.vector.axis[1] = 5;
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_sized_particle(point, geometry_workspace.vector.axis, 5, 5, 3);
            effects_request_scr_shake(4);
            force = motion->vel << 2;
            if ((sint32)force >= 16001)
                force = 16000;
            channel = (uint16)audio_find_sound_voice();
            sound = (uint16)audio_attenuate_volume(force);
            audio_queue_sound(1, channel, 1, 800, sound, (uint16)sound_pan);
        }
        motion->vel = 0;
        motion->landed = 1;
    }
    return result;
}

uint32 collision_apply_gravity(FALL_STATE *state, uint32 *pos, uint32 floor_height, uint32 effects)
{
    FUNCTION_MARKER(0x800325CC, "SLES_007.30");
    uint32 vel = state->vel + ((sint16)state->gravity);
    uint32 result, volume, channel;
    state->landed = 0;
    state->vel = vel;
    pos[1] += (sint32)vel >> 3;
    result = (sint32)pos[1] < (sint32)floor_height;
    if ((sint32)state->vel <= 0 || result)
        return result;
    pos[1] = floor_height;
    if ((sint32)state->vel >= 2049 && (uint16)effects)
    {
        geometry_workspace.vector.axis[1] = 5;
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_sized_particle(pos, geometry_workspace.vector.axis, 5, 5, 3);
        effects_request_scr_shake(4);
        volume = state->vel << 2;
        if ((sint32)volume >= 16001)
            volume = 16000;
        channel = (uint16)audio_find_sound_voice();
        volume = (uint16)audio_attenuate_volume(volume);
        audio_queue_sound(1, channel, 1, 800, volume, (uint16)sound_pan);
    }
    state->vel = 0;
    state->landed = 1;
    return 1;
}

uint32 collision_apply_slow_gravity(FALL_STATE *motion, uint32 *point, uint32 floor, uint32 effects)
{
    FUNCTION_MARKER(0x80051B14, "SLES_007.30");
    uint32 result;
    motion->landed = 0;
    motion->vel += ((sint16)motion->gravity) / 4;
    point[1] += (sint32)motion->vel >> 3;
    result = (sint32)point[1] < (sint32)floor;
    if ((sint32)motion->vel > 0 && !result)
    {
        point[1] = floor;
        if ((sint32)motion->vel >= 1025 && (uint16)effects)
        {
            uint32 force, channel, volume;
            geometry_workspace.vector.axis[1] = 5;
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_sized_particle(point, geometry_workspace.vector.axis, 5, 5, 3);
            effects_request_scr_shake(4);
            force = motion->vel << 2;
            if ((sint32)force >= 16001)
                force = 16000;
            channel = (uint16)audio_find_sound_voice();
            volume = (uint16)audio_attenuate_volume(force);
            audio_queue_sound(1, channel, 1, 800, volume, (uint16)sound_pan);
        }
        result = 1;
        motion->vel = 0;
        motion->landed = 1;
    }
    return result;
}

uint64 collision_identity(void)
{
    return next_identity;
}

void collision_restore_identity(uint64 value)
{
    next_identity = value;
}
