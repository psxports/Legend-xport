#include "effects.h"
#include "hd.h"
#include "animated_surface.h"
#include "audio.h"
#include "billboards.h"
#include "camera.h"
#include "collision.h"
#include "display.h"
#include "enemy.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "player.h"
#include "projectiles.h"
#include "props.h"
#include "startup.h"
#include "textures.h"

#include <stdlib.h>

static uint32 effects_spawn_swaying_spr(uint32 region, uint16 *counter);

uint32 effects_spawn_region_pair(sint16 first, sint16 second)
{
    OBJECT *node;
    FUNCTION_MARKER(0x80022FBC, "SLES_007.30");
    node = objects_allocate();
    if (node)
    {
        node->kind = 2;
        node->region.first = first;
        node->region.last = second;
    }
    return 2;
}

uint32 effects_spawn_proj_quad(const uint32 *pos, MATRIX *matrix, uint32 width, uint32 depth, uint32 center_x, uint16 center_y, uint32 center_z, uint16 parameter)
{
    OBJECT *node;
    uint32 words[4], corner, idx;
    FUNCTION_MARKER(0x80023008, "SLES_007.30");
    node = objects_allocate();
    if (!node)
        return 4;
    node->kind = 4;
    SetRotMatrix(matrix);
    for (corner = 0; corner < 4; ++corner)
    {
        geometry_workspace.vertex.axis[0] = (uint16)((corner & 1) ? (center_x + width) : (center_x - width));
        if (!corner)
            geometry_workspace.vertex.axis[1] = center_y;
        geometry_workspace.vertex.axis[2] = (uint16)(corner < 2 ? (center_z + depth) : (center_z - depth));
        geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, geometry_workspace.vector.axis);
        for (idx = 0; idx < 3; ++idx)
        {
            node->quad.corners[corner].axis[idx] = (uint16)geometry_workspace.vector.axis[idx];
        }
    }
    for (idx = 0; idx < 4; ++idx)
    {
        words[idx] = pos[idx];
    }
    for (idx = 0; idx < 4; ++idx)
    {
        node->quad.pos.axis[idx] = words[idx];
    }
    node->quad.lifetime = parameter;
    return words[0];
}

uint32 effects_spawn_shake_emitter(uint32 first_region, uint32 last_region)
{
    FUNCTION_MARKER(0x800235D8, "SLES_007.30");
    OBJECT *item = objects_allocate();
    if (item)
    {
        item->kind = 9;
        item->region.first = first_region;
        item->region.last = last_region;
        item->region.timer = 0;
    }
    return 9;
}

uint32 effects_update_shake_emitter(OBJECT *node)
{
    FUNCTION_MARKER(0x80034890, "SLES_007.30");
    uint32 result = ((sint16)game_frame.shake_speed), coord = 8000, low, high, sample;
    sint32 center;
    sint32 lower;
    sint32 upper;
    uint32 sum;
    uint32 step;
    if (!result)
        return result;
    if ((sint16)node->region.timer >= 10)
        return 0;
    if (players[0].active)
    {
        coord = players[0].region;
        if (players[1].active)
        {
            sum = (sint16)coord + (sint16)players[1].region;
            coord = (sum + (sum >> 31)) >> 1;
        }
    }
    else if (players[1].active)
        coord = players[1].region;
    center = (sint16)coord;
    if (center == 8000)
        return 8000;
    lower = (sint16)node->region.first;
    if (center < lower)
        return 1;
    upper = (sint16)node->region.last;
    if (upper < center)
        return 1;
    low = coord - 8;
    if ((sint16)low < lower)
        low = lower;
    high = coord + 8;
    if (upper < (sint16)high)
        high = upper;
    step = (sint32)(startup_next_random() & 127) * (sint16)(high - low) / 128;
    sample = low + step;
    if ((sint16)high < (sint16)sample)
        sample = high;
    return effects_spawn_swaying_spr(((sint16)sample), &node->region.timer);
}

uint32 effects_spawn_flame_spr(uint32 x, uint32 y, uint32 z, uint32 variant, uint32 x_scale, uint32 y_scale, uint32 timer, uint32 first_region, uint32 last_region)
{
    FUNCTION_MARKER(0x80026D8C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 result = 15;
    if (node)
    {
        node->kind = 15;
        node->flame.pos.ux = x;
        node->flame.pos.uy = y;
        node->flame.pos.uz = z;
        node->flame.variant = variant;
        node->flame.timer = timer;
        node->flame.xscale = x_scale;
        node->flame.yscale = y_scale;
        node->flame.first = first_region;
        node->flame.last = last_region;
        result = startup_next_random() & 15;
        node->flame.phase = result;
    }
    return result;
}

uint32 effects_update_flame_spr(OBJECT *node)
{
    FUNCTION_MARKER(0x80035D90, "SLES_007.30");
    uint32 shade = 128, tex = node->flame.variant ? 238 : 234;
    uint32 lifetime;
    sint32 region = -1, other;

    tex += node->flame.phase >> 3 & 3;
    lifetime = node->flame.timer;
    node->flame.phase += 3;
    if (lifetime)
    {
        uint32 remaining = node->flame.timer - 1;
        node->flame.timer = remaining;
        lifetime = node->flame.timer;
        if (lifetime < 128)
            shade = remaining;
        if (!lifetime)
            return objects_recycle(node);
    }
    else
    {
        if (players[0].active)
            region = (sint16)players[0].region;
        if (players[1].active)
        {
            other = (sint16)players[1].region;
            if (region < other)
                region = other;
        }
        if ((sint16)node->flame.last < region)
            return objects_recycle(node);
        if (region < (sint16)node->flame.first)
            return 1;
    }
    return billboards_draw_shifted(node->flame.pos.axis, (uint16)tex, node->flame.xscale, node->flame.yscale, 1, (uint16)shade + (node->flame.phase & 31));
}

uint32 effects_spawn_player_indicator(uint32 player)
{
    FUNCTION_MARKER(0x800234BC, "SLES_007.30");
    OBJECT *item = objects_allocate();
    if (!item)
        return 7;
    item->kind = 7;
    item->indicator.player = player;
    item->indicator.remaining = 160;
    return 160;
}

uint32 effects_update_player_indicator(OBJECT *node)
{
    FUNCTION_MARKER(0x800346B0, "SLES_007.30");
    uint32 vector[4];
    if (!players[node->indicator.player].active)
        return objects_recycle(node);
    const uint32 *src = players[node->indicator.player].pos.axis;
    uint32 phase, remaining;
    vector[0] = src[0];
    vector[1] = src[1] - 3000;
    vector[2] = src[2];
    vector[3] = src[3];
    phase = node->indicator.remaining & 31;
    node->indicator.remaining -= 1u;
    if (phase >= 16)
        phase = 32 - phase;
    display_draw_depth_spr(vector, (uint16)(node->indicator.player + 190), 0, 40000, 8 * phase + 16);
    remaining = node->indicator.remaining;
    return remaining ? remaining : objects_recycle(node);
}

uint32 effects_update_spinning_spr(OBJECT *node)
{
    FUNCTION_MARKER(0x80034A2C, "SLES_007.30");
    uint32 dir = node->falling.dir, tex, pos[4], i, result;
    node->falling.pos.uy += 120;
    if (dir == 0)
    {
        tex = 200;
        node->falling.rot.axis[2] += 122u;
    }
    else if (dir == 1)
    {
        tex = 201;
        node->falling.rot.axis[2] -= 130u;
    }
    else if (dir < 4)
    {
        tex = 202;
        node->falling.rot.axis[1] += 80u;
    }
    for (i = 0; i < 4; ++i)
    {
        pos[i] = node->falling.pos.axis[i];
    }
    if (node->falling.pos.y < (sint32)node->falling.floor)
    {
        /* Type 55 constructors restrict direction to 0..3 */
        if (dir >= 4)
            abort();
        result = (uint16)billboards_draw_rotated(pos, tex, 5, &node->falling.rot.val);
        if (result)
            return result;
    }
    --*node->falling.counter;
    return objects_recycle(node);
}

void effects_update_stage_shake(void)
{
    FUNCTION_MARKER(0x8004EC74, "SLES_007.30");
    sint32 inc = (sint16)game_frame.shake_speed, pos;
    if (!inc)
        return;
    pos = (sint16)(game_frame.shake_offset + inc);
    game_frame.shake_offset = pos;
    if (inc > 0)
    {
        if (pos >= inc)
            game_frame.shake_speed = 1 - inc;
    }
    else if (inc >= pos)
        game_frame.shake_speed = ~inc;
    if (!game_frame.shake_speed)
        game_frame.shake_offset = 0;
    SetGeomOffset(192, 120 + (sint16)game_frame.shake_offset);
}

void effects_spawn_spr_fragment(const uint32 *pos, uint32 kind)
{
    FUNCTION_MARKER(0x8002897C, "SLES_007.30");
    uint16 tile_data[4];
    OBJECT *node;
    uint32 result, y, z, pad;
    tile_data[0] = 0xFFFF;
    node = objects_allocate();
    if (!node)
        return;
    node->kind = 33;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    node->fragment.pos.ux = pos[0];
    node->fragment.pos.uy = y;
    node->fragment.pos.uz = z;
    node->fragment.pos.pad = pad;
    node->fragment.vertical = 0xFFFFFF00 - (startup_next_random() & 127);
    node->fragment.tex = (uint16)kind;
    node->fragment.floor = ground_get_height(pos[0], pos[2], tile_data);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    result = startup_next_random();
    geometry_workspace.vertex.axis[1] = (uint16)(result & 0xFFF);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    result = startup_next_random();
    geometry_workspace.vertex.axis[0] = (uint16)((result & 63) + 32);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, node->fragment.vel.axis);
}

uint32 effects_spawn_slot(ENEMY *image, uint32 slot, uint32 bone, uint32 xscale, uint32 yscale, uint32 zscale)
{
    FUNCTION_MARKER(0x80023F10, "SLES_007.30");
    OBJECT *node = objects_allocate();
    SKELETON *model;
    if (!node)
        return 0;
    node->kind = 35;
    model = models_create_skeleton(slot & 0xFFFF);
    node->model_slot.skeleton = model;
    node->model_slot.anim.bank = slot;
    node->model_slot.anim.track = model->track;
    models_attach_mesh(&image->skeleton->root[(uint16)bone], &model->root[1], 0, 0, 0);
    node->model_slot.offset[0] = ((sint32)(400 * xscale)) / 128;
    node->model_slot.offset[1] = ((sint32)(400 * yscale)) / 128;
    node->model_slot.offset[2] = ((sint32)(400 * zscale)) / 128;
    image->model_slot = &node->model_slot;
    node->model_slot.requested = 0;
    return models_start_anim(&node->model_slot.anim, 0);
}

uint32 effects_spawn_hud_particle(uint32 x, uint32 y, uint32 z, uint32 kind, uint32 glyph, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x80029F40, "SLES_007.30");
    OBJECT *item = objects_allocate();
    if (!item)
        return 59;
    item->kind = 59;
    item->particle.pos.ux = ((sint16)x);
    item->particle.pos.uy = ((sint16)y);
    item->particle.vel.uy = ((sint16)z);
    item->particle.period = kind;
    item->particle.color[0] = r;
    item->particle.color[1] = g;
    item->particle.color[2] = b;
    item->particle.variant = glyph;
    item->particle.timer = 0;
    item->particle.frame = 0;
    return ((sint16)z);
}

uint32 effects_spawn_sized_particle(const uint32 *pos, const uint32 *vel, uint32 size1, uint32 size2, uint32 type)
{
    FUNCTION_MARKER(0x80022F08, "SLES_007.30");
    OBJECT *item = objects_allocate();
    uint32 words[4], i;
    if (!item)
        return 1;
    item->kind = 1;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        item->particle.pos.axis[i] = words[i];
    }
    for (i = 0; i < 4; ++i)
    {
        words[i] = vel[i];
    }
    for (i = 0; i < 4; ++i)
    {
        item->particle.vel.axis[i] = words[i];
    }
    item->particle.period = size1;
    item->particle.scale = size2;
    item->particle.timer = type;
    return words[0];
}

static void effects_copy_vector(const uint32 *src, uint32 *dst)
{
    uint32 words[4], i;
    for (i = 0; i < 4; ++i)
    {
        words[i] = src[i];
    }
    for (i = 0; i < 4; ++i)
    {
        dst[i] = words[i];
    }
}

uint32 effects_add_radar_marker(const uint32 *pos, uint32 kind)
{
    FUNCTION_MARKER(0x8004E520, "SLES_007.30");
    if (game_frame.marker_count == 8)
        return 8;
    RADAR_MARKER *entry = &game_frame.markers[game_frame.marker_count++];
    entry->x = pos[0];
    entry->kind = (uint16)kind;
    entry->z = pos[2];
    return entry->kind;
}

uint32 effects_spawn_light_spr(const uint32 *pos, uint32 kind, uint32 angle, uint32 color)
{
    FUNCTION_MARKER(0x800271A4, "SLES_007.30");
    static const uint16 settings[5][5] = {
        {203, 4, 3, 5, 160},
        {207, 3, 3, 5, 160},
        {210, 4, 3, 5, 160},
        {214, 2, 3, 5, 160},
        {216, 6, 5, 5, 180},
    };
    OBJECT *item = objects_allocate();
    sint32 result;
    if (!item)
        return 19;
    item->kind = 19;
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        item->light_spr.pos.axis[axis] = pos[axis];
    }
    result = geometry_get_signed_angle(((sint16)(angle + game_camera.rot[1]))) << 16;
    item->light_spr.flip = result > 0 ? 0 : 1;
    item->light_spr.tick = 0;
    item->light_spr.lit = 0;
    if (color)
    {
        item->light_spr.lit = 1;
        item->light_spr.color[0] = color & 255;
        item->light_spr.color[1] = color >> 8 & 255;
        item->light_spr.color[2] = color >> 16 & 255;
    }
    kind &= 0xFFFF;
    if (kind >= 5)
        return kind << 2;
    item->light_spr.frame = settings[kind][0];
    item->light_spr.remaining = settings[kind][1];
    item->light_spr.period = settings[kind][2];
    item->light_spr.scale = settings[kind][3];
    item->light_spr.shade = settings[kind][4];
    item->light_spr.blend = 2;
    return kind == 3 ? 160 : 2;
}

uint32 effects_spawn_colored_particle(const uint32 *pos, const uint32 *vel, uint32 size, uint32 count, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x80022DD4, "SLES_007.30");
    OBJECT *item = objects_allocate();
    uint32 z, result;
    if (!item)
        return 0;
    item->kind = 0;
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        item->particle.pos.axis[axis] = pos[axis];
    }
    item->particle.pos.ux += (sint32)vel[0] >> 1;
    item->particle.pos.uz += (sint32)vel[2] >> 1;
    for (uint32 i = 0; i < 4; ++i)
    {
        item->particle.vel.axis[i] = vel[i];
    }
    z = item->particle.vel.uz;
    item->particle.period = size;
    item->particle.scale = count - 1;
    item->particle.color[0] = r;
    item->particle.color[1] = g;
    item->particle.color[2] = b;
    item->particle.timer = 0;
    item->particle.frame = 0;
    item->particle.vel.ux -= (sint32)item->particle.vel.ux >> 3;
    result = item->particle.vel.uy;
    item->particle.vel.uz = z - ((sint32)z >> 3);
    result -= 20;
    item->particle.vel.uy = result;
    return result;
}

uint32 effects_start_special_camera(const uint32 *origin, const uint32 *target, uint32 x, uint32 y, uint32 z, uint32 look_x, uint32 look_y, uint32 look_z, uint32 angle)
{
    FUNCTION_MARKER(0x80022C40, "SLES_007.30");
    track_players = 0;
    game_camera.special_origin = origin;
    game_camera.special_target = target;
    game_camera.orbit[0] = x;
    game_camera.orbit[1] = y;
    game_camera.special_yaw = 0;
    snap_special_camera = 1;
    game_camera.orbit[2] = z;
    game_camera.aim_offset[0] = look_x;
    game_camera.aim_offset[1] = look_y;
    game_camera.aim_offset[2] = look_z;
    game_camera.orbit_angle = angle;
    return 1;
}

uint32 effects_spawn_jumping_spr(const uint32 *pos)
{
    FUNCTION_MARKER(0x80023DF0, "SLES_007.30");
    OBJECT *node = objects_allocate();
    if (!node)
        return 32;
    node->kind = 32;
    node->walker.fall.vel = 0;
    node->walker.fall.gravity = 100;
    node->walker.fall.landed = 0;
    effects_copy_vector(pos, node->walker.pos.axis);
    effects_copy_vector(node->walker.pos.axis, node->walker.target.axis);
    node->walker.region = 0xFFFF;
    node->walker.state = 0;
    return 0xFFFF;
}

uint32 effects_mark_distance_bands(const PROXIMITY *rec)
{
    PLAYER *player;
    FUNCTION_MARKER(0x800322A4, "SLES_007.30");
    uint32 i;
    sint32 distance;
    for (i = 0; i < 2; ++i)
    {
        player = &players[i];
        if (!player->active)
            continue;
        distance = rec->distance[i];
        player->bands = player->bands | 1u << ((distance < 3000 ? 0 : distance < 6000 ? 1 : distance < 12000 ? 2 : 3u) | 8);
    }
    return 0;
}

void effects_update_light_spr(OBJECT *node)
{
    FUNCTION_MARKER(0x80036C7C, "SLES_007.30");
    uint32 tick, shade;
    billboards_draw_flipped(node->light_spr.pos.axis, node->light_spr.frame, node->light_spr.scale, node->light_spr.blend, node->light_spr.shade, node->light_spr.flip);
    node->light_spr.shade = (uint32)node->light_spr.shade < 8 ? 0 : (uint32)node->light_spr.shade - 8;
    tick = node->light_spr.tick;
    node->light_spr.tick = tick + 1;
    if (tick >= (uint32)node->light_spr.period)
    {
        node->light_spr.tick = 0;
        node->light_spr.remaining -= 1;
        node->light_spr.frame += 1;
        if (!node->light_spr.remaining)
            objects_recycle(node);
    }
    if (!node->light_spr.lit)
        return;
    shade = node->light_spr.shade;
    lighting_queue_point_light(node->light_spr.pos.axis, (sint32)(node->light_spr.color[0] * shade) / 128, (sint32)(node->light_spr.color[1] * shade) / 128, (sint32)(node->light_spr.color[2] * shade) / 128);
}

uint32 effects_request_scr_shake(uint32 effect)
{
    FUNCTION_MARKER(0x8004EC38, "SLES_007.30");
    sint32 cur = (sint16)game_frame.shake_speed;
    uint32 result;
    if (cur < 0)
        cur = -cur;
    result = cur < (sint16)effect;
    if (result)
        game_frame.shake_speed = effect;
    return result;
}

uint32 effects_spawn_impact_dust(MESH *mesh, uint32 flags)
{
    FUNCTION_MARKER(0x80032854, "SLES_007.30");
    uint32 channel, volume;
    flags &= 65535;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[1] = 5;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 3, 5);
    effects_request_scr_shake(flags >> 4);
    channel = (uint16)audio_find_sound_voice();
    volume = (uint16)audio_attenuate_volume(10000);
    return audio_queue_sound(1, channel, (flags & 15) ? 43 : 1, (flags & 15) ? 800 : 700, volume, (uint16)sound_pan);
}

void effects_spawn_hit_spark(const uint32 *pos)
{
    FUNCTION_MARKER(0x80028894, "SLES_007.30");
    OBJECT *item = objects_allocate();
    uint32 y, z, pad, random;
    if (!item)
        return;
    item->kind = 27;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    item->spark.pos.ux = pos[0];
    item->spark.pos.uy = y;
    item->spark.pos.uz = z;
    item->spark.pos.pad = pad;
    item->spark.vertical_vel = 0xFFFFFF00 - (startup_next_random() & 127);
    item->spark.shade = 128;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    random = startup_next_random();
    geometry_workspace.vertex.axis[1] = (uint16)(random & 0xFFF);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    random = startup_next_random();
    geometry_workspace.vertex.axis[0] = (uint16)((random & 63) + 32);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, item->spark.vel.axis);
}

uint32 effects_update_hit_spark(OBJECT *node)
{
    FUNCTION_MARKER(0x80038B08, "SLES_007.30");
    uint32 shade = (uint16)node->spark.shade, result;
    uint32 y = node->spark.pos.uy, vy = node->spark.vertical_vel;
    uint32 x = node->spark.pos.ux, vx = node->spark.vel.ux, z, vz;
    node->spark.pos.uy = y + vy;
    z = node->spark.pos.uz;
    vz = node->spark.vel.uz;
    node->spark.pos.ux = x + vx;
    vy = node->spark.vertical_vel;
    node->spark.pos.uz = z + vz;
    node->spark.vertical_vel = vy + 32;
    effects_draw_colored_billboard(node->spark.pos.axis, 242, 3, 2, shade, shade >> 1, shade >> 2);
    if ((sint32)node->spark.shade < 4)
        return objects_recycle(node);
    result = node->spark.shade - 4;
    node->spark.shade = result;
    return result;
}

uint32 effects_spawn_particle_cloud(const uint32 *pos, uint32 vertical_vel, uint32 period, uint32 scale, uint32 kind, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x80029DD4, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 y, z, pad, i;
    if (!node)
        return 0;
    node->kind = 44;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    node->particle.pos.ux = pos[0];
    node->particle.pos.uy = y;
    node->particle.pos.uz = z;
    node->particle.pos.pad = pad;
    node->particle.vel.uy = ((sint16)vertical_vel);
    node->particle.vel.ux = 0;
    node->particle.vel.uz = 0;
    node->particle.period = period;
    node->particle.scale = scale - 1;
    node->particle.color[0] = r;
    node->particle.color[1] = g;
    node->particle.color[2] = b;
    node->particle.variant = kind;
    node->particle.timer = 0;
    node->particle.frame = 0;
    for (i = 0; i < 8; ++i)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            node->particle.offsets[i][axis] = (sint16)((startup_next_random() & 511) - 256);
        }
    }
    return 0;
}

uint32 effects_update_particle_cloud(OBJECT *node)
{
    FUNCTION_MARKER(0x8003AF78, "SLES_007.30");
    uint32 kind = node->particle.variant, first = 270, count = 4, i, j, val, result, y, z;
    uint32 pos[4];
    if (kind == 1)
        first = 274;
    if (kind == 2 || kind == 3)
    {
        first = kind == 2 ? 265 : 268;
        count = 3;
    }
    for (i = 0; i < 8; ++i)
    {
        for (j = 0; j < 4; ++j)
        {
            pos[j] = node->particle.pos.axis[j];
        }
        for (j = 0; j < 3; ++j)
        {
            pos[j] += node->particle.offsets[i][j];
        }
        effects_draw_colored_billboard(pos, (uint16)(first + node->particle.frame), node->particle.scale, 2, node->particle.color[0], node->particle.color[1], node->particle.color[2]);
    }
    y = node->particle.pos.uy;
    node->particle.pos.ux += node->particle.vel.ux;
    z = node->particle.pos.uz + node->particle.vel.uz;
    node->particle.pos.uy = y + node->particle.vel.uy;
    node->particle.pos.uz = z;
    node->particle.color[0] = (uint32)node->particle.color[0] < 5 ? 0 : node->particle.color[0] - 4;
    for (i = 1; i < 3; ++i)
    {
        val = node->particle.color[i];
        node->particle.color[i] = val < 5 ? 0 : val - 4;
    }
    result = (uint16)(node->particle.timer + 1);
    node->particle.timer = result;
    if ((uint32)node->particle.period < result)
    {
        node->particle.frame += 1;
        result = node->particle.frame;
        node->particle.timer = 0;
        if (result == count)
            return objects_recycle(node);
    }
    return result;
}

uint32 effects_update_hud_particle(OBJECT *node)
{
    FUNCTION_MARKER(0x8003B198, "SLES_007.30");
    uint32 variant = node->particle.variant, tex = 270, frames = 4, result;
    if (variant == 1)
        tex = 274;
    if (variant == 2)
    {
        tex = 265;
        frames = 3;
    }
    if (variant == 3)
    {
        tex = 268;
        frames = 3;
    }
    display_draw_blended_spr(node->particle.pos.ux, node->particle.pos.uy, 1, tex + node->particle.frame, ((sint16)node->particle.color[0]), ((sint16)node->particle.color[1]), ((sint16)node->particle.color[2]), 2);
    node->particle.pos.uy += node->particle.vel.uy;
    if ((uint32)node->particle.color[0] < 17)
        node->particle.color[0] = 0;
    else
        node->particle.color[0] -= 16;
    if (node->particle.color[1] < 17)
        node->particle.color[1] = 0;
    else
        node->particle.color[1] -= 16;
    if (node->particle.color[2] < 17)
        node->particle.color[2] = 0;
    else
        node->particle.color[2] -= 16;
    result = (uint16)(node->particle.timer + 1);
    node->particle.timer = result;
    if ((uint32)node->particle.period < result)
    {
        node->particle.frame += 1;
        result = node->particle.frame;
        node->particle.timer = 0;
        if (result == frames)
            return objects_recycle(node);
    }
    return result;
}

uint32 effects_update_spr_fragment(OBJECT *node)
{
    FUNCTION_MARKER(0x80038BC4, "SLES_007.30");
    uint32 y = node->fragment.pos.uy, vel = node->fragment.vertical;
    uint32 x = node->fragment.pos.ux, xstep = node->fragment.vel.ux, z, zstep, tex, result;
    y += vel;
    x += xstep;
    node->fragment.pos.uy = y;
    z = node->fragment.pos.uz;
    zstep = node->fragment.vel.uz;
    node->fragment.pos.ux = x;
    vel = node->fragment.vertical;
    z += zstep;
    tex = node->fragment.tex;
    vel += 32;
    node->fragment.pos.uz = z;
    node->fragment.vertical = vel;
    props_draw_billboard(node->fragment.pos.axis, tex, 5, 0, 128);
    y = node->fragment.pos.uy;
    result = (sint32)node->fragment.floor < (sint32)y;
    if (result)
        return objects_recycle(node);
    return result;
}

uint32 effects_update_slot(OBJECT *node)
{
    FUNCTION_MARKER(0x80039E24, "SLES_007.30");
    MESH *mesh;
    uint32 requested = node->model_slot.requested, offset, val, result;
    if (requested == 1024)
    {
        objects_release_slot(node);
        return objects_recycle(node);
    }
    if (node->model_slot.anim.clip != requested)
        models_start_anim(&node->model_slot.anim, requested);
    models_pose_skeleton(&node->model_slot.anim, node->model_slot.skeleton);
    models_advance_anim(&node->model_slot.anim);
    mesh = node->model_slot.skeleton->root;
    offset = (uint16)node->model_slot.offset[0];
    val = mesh[1].offset.axis[0];
    mesh[1].offset.axis[0] = val + offset;
    mesh = node->model_slot.skeleton->root;
    offset = (uint16)node->model_slot.offset[1];
    val = mesh[1].offset.axis[1];
    mesh[1].offset.axis[1] = val + offset;
    mesh = node->model_slot.skeleton->root;
    result = mesh[1].offset.axis[2] + ((uint16)node->model_slot.offset[2]);
    mesh[1].offset.axis[2] = result;
    return result;
}

uint32 effects_spawn_respawn_bursts(const uint32 *pos, COLLIDER *owner, uint64 target)
{
    FUNCTION_MARKER(0x8002AFE8, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 words[4], i;
    if (!node)
        return 58;
    node->kind = 58;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->burst.pos.axis[i] = words[i];
    }
    node->burst.remaining = 5;
    node->burst.tick = 0;
    node->src = collision_retain_collider(owner);
    node->burst.owner = target;
    return 5;
}

uint32 effects_update_respawn_bursts(OBJECT *node)
{
    FUNCTION_MARKER(0x8003E924, "SLES_007.30");
    uint32 tick = node->burst.tick + 1, pos[4], remaining, i;
    sint16 region[4];
    region[0] = -1;
    node->burst.tick = tick;
    if (tick & 3)
        return tick & 3;
    for (i = 0; i < 4; ++i)
    {
        pos[i] = node->burst.pos.axis[i];
    }
    pos[1] = ground_get_height(pos[0], pos[2], (uint16 *)region);
    pos[0] -= 2048;
    pos[0] += startup_next_random() & 4095;
    pos[2] -= 2048;
    pos[2] += startup_next_random() & 4095;
    effects_request_scr_shake(8);
    game_frame.flash[0] = 64;
    game_frame.flash_step = 4;
    player_play_impact_sound(600);
    animated_surface_spawn_burst_sequence(pos, 3, 7, 0);
    projectiles_spawn_attack_sphere(pos, 2000, 0xC002, 4, 20, node->src, node->burst.owner);
    remaining = (uint16)(node->burst.remaining - 1);
    node->burst.remaining = remaining;
    if (!remaining)
        return objects_recycle(node);
    return remaining;
}

uint32 effects_update_proj_quad(OBJECT *node)
{
    FUNCTION_MARKER(0x80033308, "SLES_007.30");
    uint32 i;
    uint8 *packet;
    uint32 depth;
    uint32 result, last_v;
    if (node->quad.lifetime >= 31 || game_frame.number & 1)
    {
        for (i = 0; i < 3; ++i)
        {
            geometry_workspace.vector.axis[i] = node->quad.pos.axis[i] - game_camera.pos.axis[i];
        }
        geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
        for (i = 0; i < 3; ++i)
        {
            xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
        }
        camera_load_view_rot();
        for (i = 0; i < 6; ++i)
        {
            xport_gte_write_data(i, node->quad.corners[i / 2].packed[i & 1]);
        }
        xport_gte_execute(0x280030);
        display_check_packet_space(game_frame.packet_cursor, 40);
        packet = game_frame.packet_cursor;
        POLY_FT4 *poly = (void *)packet;
        setPolyFT4(poly);
        poly->rgbc.code = 44;
        poly->rgbc.r = 3;
        poly->rgbc.g = 3;
        poly->rgbc.b = 6;
        poly->p[0].uv.u = (uint8)textures_get_spr_definition(154)->u;
        poly->p[0].uv.v = (uint8)textures_get_spr_definition(154)->v;
        poly->p[1].uv.u = (uint8)textures_get_spr_definition(154)->u + (uint8)textures_get_spr_definition(154)->width - 1;
        poly->p[1].uv.v = (uint8)textures_get_spr_definition(154)->v;
        poly->p[2].uv.u = (uint8)textures_get_spr_definition(154)->u;
        poly->p[2].uv.v = (uint8)textures_get_spr_definition(154)->v + (uint8)textures_get_spr_definition(154)->height - 1;
        poly->p[3].uv.u = (uint8)textures_get_spr_definition(154)->u + (uint8)textures_get_spr_definition(154)->width - 1;
        last_v = (uint8)textures_get_spr_definition(154)->v + (uint8)textures_get_spr_definition(154)->height - 1;
        poly->rgbc.code |= 3;
        poly->p[3].uv.v = last_v;
        poly->p[0].attr = textures_get_spr_definition(154)->clut;
        poly->p[1].attr = textures_get_spr_definition(154)->page | game_frame.blend_pages[2];
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        if (depth - 34 < 0x1186)
        {
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_write_data(0, node->quad.corners[3].packed[0]);
            xport_gte_write_data(1, node->quad.corners[3].packed[1]);
            xport_gte_execute(0x180001);

            game_frame.packet_cursor = packet + 40;
            AddPrim((game_frame.ordering_table + ((depth - 32) >> 1)), packet);
            poly->p[3].xy.xy = xport_gte_read_data(14);
        }
    }
    result = (uint16)(node->quad.lifetime - 1);
    node->quad.lifetime = result;
    return result ? result : objects_recycle(node);
}

uint32 effects_update_swaying_spr(OBJECT *node)
{
    FUNCTION_MARKER(0x800347A4, "SLES_007.30");
    uint32 pos[4], oscillator, result, i;
    node->falling.pos.uy += 40;
    for (i = 0; i < 4; ++i)
    {
        pos[i] = node->falling.pos.axis[i];
    }
    pos[0] -= (sint16)node->falling.rot.axis[2] >> 1;
    oscillator = node->falling.rot.axis[2] + node->falling.step;
    node->falling.rot.axis[2] = oscillator;
    if ((uint16)(oscillator + 511) >= 1023)
        node->falling.step = -node->falling.step;
    if (node->falling.pos.y < (sint32)node->falling.floor)
    {
        result = (uint16)billboards_draw_rotated(pos, 193, 5, &node->falling.rot.val);
        if (result)
            return result;
    }
    --*node->falling.counter;
    return objects_recycle(node);
}

uint32 effects_spawn_falling_spr_emitter(uint32 first_region, uint32 last_region)
{
    FUNCTION_MARKER(0x800236DC, "SLES_007.30");
    OBJECT *node = objects_allocate();
    if (node)
    {
        node->kind = 14;
        node->region.first = first_region;
        node->region.last = last_region;
        node->region.timer = 0;
    }
    return 14;
}

static uint32 effects_spawn_swaying_spr(uint32 region, uint16 *counter)
{
    FUNCTION_MARKER(0x80023500, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 random, result;
    sint32 oscillator;
    if (!node)
        return 8;
    node->kind = 8;
    random = startup_next_random();
    ground_place_on((uint16)region, (random & 63) + 32, node->falling.pos.axis);
    node->falling.floor = node->falling.pos.uy;
    random = startup_next_random();
    node->falling.rot.axis[0] = 0;
    node->falling.rot.axis[1] = 0;
    node->falling.pos.uy = node->falling.pos.uy - 5000 - 16 * (random & 127);
    oscillator = 2 * (startup_next_random() & 255) - 256;
    node->falling.rot.axis[2] = oscillator;
    node->falling.step = oscillator < 0 ? 16 : -16;
    node->falling.counter = counter;
    result = *counter + 1;
    *counter = result;
    return result;
}

static uint32 effects_spawn_spinning_spr(uint32 region, uint16 *counter)
{
    FUNCTION_MARKER(0x80023628, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 random, result;
    if (!node)
        return 55;
    node->kind = 55;
    random = startup_next_random();
    ground_place_on((uint16)region, (random & 63) + 32, node->falling.pos.axis);
    node->falling.floor = node->falling.pos.uy;
    random = startup_next_random();
    node->falling.rot.axis[0] = 0;
    node->falling.rot.axis[1] = 0;
    node->falling.rot.axis[2] = 0;
    node->falling.counter = counter;
    node->falling.pos.uy = node->falling.pos.uy - 5000 - 16 * (random & 127);
    node->falling.dir = startup_next_random() & 3;
    result = *counter + 1;
    *counter = result;
    return result;
}

uint32 effects_update_falling_spr_emitter(OBJECT *node)
{
    FUNCTION_MARKER(0x80034B4C, "SLES_007.30");
    uint32 result = ((sint16)game_frame.shake_speed), coord = 8000, low, high, sample;
    sint32 center;
    sint32 lower;
    sint32 upper;
    uint32 sum;
    uint32 step;
    if (!result)
        return result;
    if ((sint16)node->region.timer >= 10)
        return 0;
    if (players[0].active)
    {
        coord = players[0].region;
        if (players[1].active)
        {
            sum = (sint16)coord + (sint16)players[1].region;
            coord = (sum + (sum >> 31)) >> 1;
        }
    }
    else if (players[1].active)
        coord = players[1].region;
    center = (sint16)coord;
    if (center == 8000)
        return 8000;
    lower = (sint16)node->region.first;
    if (center < lower)
        return 1;
    upper = (sint16)node->region.last;
    if (upper < center)
        return 1;
    low = coord - 8;
    if ((sint16)low < lower)
        low = lower;
    high = coord + 8;
    if (upper < (sint16)high)
        high = upper;
    step = (sint32)(startup_next_random() & 127) * (sint16)(high - low) / 128;
    sample = low + step;
    if ((sint16)high < (sint16)sample)
        sample = high;
    return effects_spawn_spinning_spr(((sint16)sample), &node->region.timer);
}

static uint32 effects_project_particle(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    return xport_gte_read_data(14);
}

uint32 effects_draw_colored_billboard(const uint32 *pos, uint32 tex, uint32 scale, uint32 semitransparency, uint32 r, uint32 g, uint32 b)
{
    const SPRITE_DEFINITION *desc;
    FUNCTION_MARKER(0x80016B84, "SLES_007.30");
    uint8 *packet;
    uint32 xy, depth;
    uint32 shift = scale & 31;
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
    geometry_workspace.vertex.axis[0] = (uint16)((0u - ((sint16)desc->origin_x)) << shift);
    game_frame.packet_cursor = packet + 40;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)((0u - ((sint16)desc->origin_y)) << shift);
    xy = effects_project_particle();
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = (uint16)semitransparency ? 46 : 44;
    poly->rgbc.r = r;
    poly->rgbc.g = g;
    poly->rgbc.b = b;
    poly->p[0].xy.xy = xy;
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + ((uint32)(sint32)(sint16)desc->width << shift));
    xy = effects_project_particle();
    poly->p[1].attr = desc->page;
    if ((uint16)semitransparency)
        poly->p[1].attr |= game_frame.blend_pages[(uint16)semitransparency - 1];
    poly->p[1].xy.xy = xy;
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + ((uint32)(sint32)(sint16)desc->height << shift));
    xy = effects_project_particle();
    poly->p[0].attr = desc->clut;
    poly->p[3].xy.xy = xy;
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - ((uint32)(sint32)(sint16)desc->width << shift));
    xy = effects_project_particle();
    poly->p[0].uv.u = (uint8)desc->u;
    poly->p[0].uv.v = (uint8)desc->v;
    poly->p[1].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
    poly->p[1].uv.v = (uint8)desc->v;
    poly->p[2].uv.u = (uint8)desc->u;
    poly->p[2].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
    poly->p[3].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
    poly->p[3].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
    poly->p[2].xy.xy = xy;
    if (hd_enabled())
    {
        GEOMETRY_VERTEX corners[4] = {0};
        for (uint32 i = 0; i < 4; ++i)
        {
            corners[i].axis[0] = (i & 1 ? desc->width : 0) - desc->origin_x;
            corners[i].axis[1] = (i & 2 ? desc->height : 0) - desc->origin_y;
        }
        hd_set_billboard(pos, NULL);
        hd_scale_billboard((float)(1u << shift), (float)(1u << shift));
        hd_record_quad(packet, pos, tex, corners);
    }
    depth = (sint32)geometry_workspace.vector.axis[2] >> 4;
    if (depth - 1 < 2499)
    {
        AddPrim((game_frame.ordering_table + depth), packet);
    }
    return 1;
}

uint32 effects_update_spr_particle(OBJECT *node)
{
    FUNCTION_MARKER(0x8003302C, "SLES_007.30");
    uint32 result = (uint16)effects_draw_colored_billboard(node->particle.pos.axis, (uint16)(node->particle.frame + 167), node->particle.scale, 4, node->particle.color[0], node->particle.color[1], node->particle.color[2]);
    uint32 tick, z;
    if (!result)
        return objects_recycle(node);
    tick = (uint16)(node->particle.timer + 1);
    node->particle.timer = tick;
    node->particle.pos.ux += node->particle.vel.ux;
    z = node->particle.pos.uz;
    node->particle.pos.uy += node->particle.vel.uy;
    result = (uint32)node->particle.period < tick;
    node->particle.pos.uz = z + node->particle.vel.uz;
    if (result)
    {
        node->particle.timer = 0;
        node->particle.frame += 1;
        result = 7;
        if (node->particle.frame == 7)
            return objects_recycle(node);
    }
    return result;
}

uint32 effects_spawn_spr_particle(const uint32 *pos, const uint32 *vel, uint32 tex, uint32 frame_count)
{
    FUNCTION_MARKER(0x80022CC0, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 words[4], i, result, z;
    if (!node)
        return 0;
    node->kind = 0;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->particle.pos.axis[i] = words[i];
    }
    node->particle.pos.ux += (sint32)vel[0] >> 1;
    node->particle.pos.uz += (sint32)vel[2] >> 1;
    for (i = 0; i < 4; ++i)
    {
        words[i] = vel[i];
    }
    for (i = 0; i < 4; ++i)
    {
        node->particle.vel.axis[i] = words[i];
    }
    z = node->particle.vel.uz;
    node->particle.scale = frame_count - 1;
    node->particle.period = tex;
    node->particle.color[2] = 128;
    node->particle.color[1] = 128;
    node->particle.color[0] = 128;
    node->particle.timer = 0;
    node->particle.frame = 0;
    node->particle.vel.ux -= (sint32)node->particle.vel.ux >> 3;
    result = node->particle.vel.uy;
    node->particle.vel.uz = z - ((sint32)z >> 3);
    result -= 20;
    node->particle.vel.uy = result;
    return result;
}

uint32 effects_update_particle_emitter(OBJECT *node)
{
    FUNCTION_MARKER(0x80033104, "SLES_007.30");
    uint32 result = game_frame.number & 1;
    if (result)
    {
        effects_spawn_spr_particle(node->particle.pos.axis, node->particle.vel.axis, node->particle.period, node->particle.scale);
        result = (uint16)(node->particle.timer - 1);
        node->particle.timer = result;
        if (!result)
            return objects_recycle(node);
    }
    return result;
}

void effects_update_debris(OBJECT *node)
{
    FUNCTION_MARKER(0x80037B80, "SLES_007.30");
    MESH *mesh = node->debris.mesh;
    uint32 visible = 1, floor_height, region, lifetime, tick;
    EDGE_POSITION edge_pos = {0};
    if (!node->debris.fall.landed)
    {
        geometry_move_along_yaw(mesh->pos.axis, node->debris.speed, node->debris.angle);
        mesh->rot.axis[0] = mesh->rot.axis[0] + 128 & 4095;
        tick = game_frame.number;
        mesh->rot.axis[1] = mesh->rot.axis[1] + 76 & 4095;
        if (!(tick & 7))
        {
            geometry_workspace.vector.axis[0] = 0;
            geometry_workspace.vector.axis[1] = 5;
            geometry_workspace.vector.axis[2] = 0;
            effects_spawn_spr_particle(mesh->pos.axis, geometry_workspace.vector.axis, 2, 4);
        }
    }
    audio_set_sound_distance(mesh->pos.ux, mesh->pos.uz);
    audio_update_sound_pan(mesh->pos.ux, mesh->pos.uz);
    floor_height = ground_get_height(mesh->pos.ux, mesh->pos.uz, &node->debris.region);
    node->debris.floor = floor_height;
    collision_apply_gravity(&node->debris.fall, mesh->pos.axis, floor_height, 1);
    if (node->debris.fall.landed)
    {
        lifetime = node->debris.lifetime;
        if (!lifetime)
        {
            objects_release_debris(node);
            objects_recycle(node);
            return;
        }
        lifetime = (uint16)(lifetime - 1);
        node->debris.lifetime = lifetime;
        if (lifetime < 30)
            visible = lifetime & 1;
    }
    region = node->debris.region;
    if (region != 0xFFFF && (uint32)(ground_get_tile(region)->type - 1) < 2)
    {
        edge_pos.x = mesh->pos.ux;
        edge_pos.z = mesh->pos.uz;
        /* The callee writes the low angle halfword before reading it */
        edge_pos.idx = node->debris.region;
        ground_leave_blocked_tile(&edge_pos);
        mesh->pos.ux = edge_pos.x;
        mesh->pos.uz = edge_pos.z;
    }
    lighting_set_ground_light(node->debris.region);
    if (!visible)
        return;
    if (node->debris.renderer)
        mesh_render_draw_vertex_lit(mesh);
    else
        mesh_render_draw_lit(mesh);
}

static void effects_copy_debris_pos(uint32 *output, const uint32 *input)
{
    uint32 x = input[0], y = input[1], z = input[2], pad = input[3];
    output[0] = x;
    output[1] = y;
    output[2] = z;
    output[3] = pad;
}

static uint32 effects_center_debris_polygon(uint32 *pos, GEOMETRY_VERTEX *vertices, GEOMETRY_VERTEX *normals, const GEOMETRY_VERTEX *const *src_vertices, const GEOMETRY_VERTEX *const *src_normals, uint32 count)
{
    uint32 axis, i, first = 0, second;
    sint32 sum;
    for (axis = 0; axis < 3; ++axis)
    {
        sum = 0;
        for (i = 0; i < count; ++i)
        {
            sum += (sint16)src_vertices[i]->axis[axis];
        }
        geometry_workspace.vector.axis[axis] = sum / (sint32)count + pos[axis];
    }
    for (i = 0; i < count; ++i)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            vertices[i].axis[axis] = (uint16)pos[axis] + src_vertices[i]->axis[axis] - (uint16)geometry_workspace.vector.axis[axis];
        }
    }
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        pos[axis] = geometry_workspace.vector.axis[axis];
    }
    for (i = 0; i < count; ++i)
    {
        first = src_normals[i]->packed[0];
        second = src_normals[i]->packed[1];
        normals[i].packed[0] = first;
        normals[i].packed[1] = second;
    }
    return first;
}

static uint32 effects_center_triangle_fragment(uint32 *pos, GEOMETRY_VERTEX *vertices, GEOMETRY_VERTEX *normals, const GEOMETRY_VERTEX *v0, const GEOMETRY_VERTEX *v1, const GEOMETRY_VERTEX *v2, const GEOMETRY_VERTEX *n0, const GEOMETRY_VERTEX *n1, const GEOMETRY_VERTEX *n2)
{
    FUNCTION_MARKER(0x8002738C, "SLES_007.30");
    const GEOMETRY_VERTEX *points[3] = {v0, v1, v2}, *lights[3] = {n0, n1, n2};
    return effects_center_debris_polygon(pos, vertices, normals, points, lights, 3);
}

static uint32 effects_center_quad_fragment(uint32 *pos, GEOMETRY_VERTEX *vertices, GEOMETRY_VERTEX *normals, const GEOMETRY_VERTEX *v0, const GEOMETRY_VERTEX *v1, const GEOMETRY_VERTEX *v2, const GEOMETRY_VERTEX *v3, const GEOMETRY_VERTEX *n0, const GEOMETRY_VERTEX *n1, const GEOMETRY_VERTEX *n2, const GEOMETRY_VERTEX *n3)
{
    FUNCTION_MARKER(0x800275C0, "SLES_007.30");
    const GEOMETRY_VERTEX *points[4] = {v0, v1, v2, v3}, *lights[4] = {n0, n1, n2, n3};
    return effects_center_debris_polygon(pos, vertices, normals, points, lights, 4);
}

static uint32 effects_spawn_face_fragment(const uint32 *pos, uint32 type, const MODEL_FACE *prim, const GEOMETRY_VERTEX *vertices, const GEOMETRY_VERTEX *normals)
{
    FUNCTION_MARKER(0x80027884, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 kind = type & 7, count, i, idx;
    const GEOMETRY_VERTEX *points[4], *lights[4];
    if (!node)
        return 20;
    node->kind = 20;
    effects_copy_debris_pos(node->shard.target.axis, pos);
    node->shard.target.ux -= 2048;
    idx = startup_next_random() & 4095;
    node->shard.target.ux += idx;
    node->shard.target.uz -= 2048;
    idx = startup_next_random() & 4095;
    node->shard.target.uz += idx;
    effects_copy_debris_pos(node->shard.pos.axis, pos);
    idx = startup_next_random() & 1023;
    node->shard.fall.gravity = 100;
    node->shard.fall.vel = -1000 - idx;
    node->shard.fall.landed = 0;
    node->shard.rot[0] = 0;
    node->shard.rot[2] = 0;
    node->shard.rot[1] = 0;
    node->shard.kind = type;
    node->shard.face = *prim;
    node->shard.region = 0xFFFF;
    if (kind > 5)
        return kind << 2;
    count = kind < 3 ? 3 : 4;
    for (i = 0; i < count; ++i)
    {
        idx = prim->vertex[i];
        points[i] = &vertices[idx];
        lights[i] = &normals[prim->n];
    }
    if (count == 3)
        return effects_center_triangle_fragment(node->shard.pos.axis, node->shard.vertices, node->shard.normals, points[0], points[1], points[2], lights[0], lights[1], lights[2]);
    return effects_center_quad_fragment(node->shard.pos.axis, node->shard.vertices, node->shard.normals, points[0], points[1], points[2], points[3], lights[0], lights[1], lights[2], lights[3]);
}

void effects_shatter_mesh(MESH *mesh, uint32 step)
{
    FUNCTION_MARKER(0x80027F08, "SLES_007.30");
    static const uint32 kinds[6] = {0, 3, 1, 4, 2, 5};
    MODEL_RESOURCE *model = mesh->model;
    if (!model)
        return;
    for (uint32 kind = 0; kind < 6; ++kind)
    {
        const FACE_GROUP *grp = &model->surface.groups[kind];
        for (uint32 i = 0; i < grp->count; i += (uint16)step)
        {
            effects_spawn_face_fragment(mesh->pos.axis, kinds[kind], &grp->faces[i], model->surface.vertices, model->normals);
        }
    }
}

void effects_burst_breakable(MESH *mesh)
{
    FUNCTION_MARKER(0x8003368C, "SLES_007.30");
    geometry_workspace.vector.axis[1] = 5;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[2] = 0;
    effects_spawn_sized_particle(mesh->pos.axis, geometry_workspace.vector.axis, 5, 6, 3);
    effects_request_scr_shake(4);
    effects_shatter_mesh(mesh, 2);
}

uint32 effects_spawn_debris(const uint32 *pos, uint32 image, uint32 angle, uint32 renderer, uint32 lifetime, uint32 speed)
{
    FUNCTION_MARKER(0x8002837C, "SLES_007.30");
    OBJECT *node = objects_allocate();
    MESH *mesh;
    uint32 words[4], i;
    if (!node)
        return 22;
    node->kind = 22;
    mesh = models_create_mesh();
    models_bind_mesh_model((uint16)image, mesh);
    models_set_mesh_rot_order(mesh, 1);
    node->debris.fall.gravity = 100;
    node->debris.fall.landed = 0;
    node->debris.fall.vel = -2000 - (sint32)(startup_next_random() & 1023);
    mesh->rot.axis[0] = 0;
    mesh->rot.axis[2] = 0;
    mesh->rot.axis[1] = 0;
    for (i = 0; i < 4; ++i)
    {
        words[i] = pos[i];
    }
    for (i = 0; i < 4; ++i)
    {
        mesh->pos.axis[i] = words[i];
    }
    node->debris.region = 0xFFFF;
    node->debris.mesh = mesh;
    node->debris.angle = angle;
    node->debris.renderer = renderer;
    node->debris.lifetime = lifetime;
    node->debris.speed = speed;
    return 0xFFFF;
}

uint32 effects_play_scatter_sound(void)
{
    FUNCTION_MARKER(0x800326FC, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 3; ++i)
    {
        uint32 channel = (uint16)audio_find_sound_voice();
        uint32 pitch = (uint16)((startup_next_random() & 255) + 2500);
        uint32 volume = (uint16)audio_attenuate_volume(16000);
        audio_queue_sound(1, channel, 23, pitch, volume, (uint16)sound_pan);
    }
    return i < 3;
}

static void effects_light_debris(uint32 color)
{
    xport_gte_write_data(6, color);
    xport_gte_execute(0xE80413);
}

uint32 effects_update_face_fragment(OBJECT *node)
{
    FUNCTION_MARKER(0x80036DB4, "SLES_007.30");
    static const uint32 sizes[6] = {20, 28, 32, 24, 36, 40};
    static const uint32 opcodes[6] = {32, 48, 36, 40, 56, 44};
    uint32 floor_height;
    uint8 *packet;
    uint32 kind, depth;
    uint32 *link;
    uint32 i, stride, len;
    geometry_approach_pos(node->shard.pos.axis, node->shard.target.axis, 25, 0);
    floor_height = ground_get_height(node->shard.pos.ux, node->shard.pos.uz, &node->shard.region);
    node->shard.floor = floor_height;
    collision_apply_gravity(&node->shard.fall, node->shard.pos.axis, floor_height, 0);
    if (node->shard.fall.landed)
        return objects_recycle(node);
    if (!(game_frame.number & 7))
    {
        geometry_workspace.vector.axis[0] = 0;
        geometry_workspace.vector.axis[1] = 5;
        geometry_workspace.vector.axis[2] = 0;
        effects_spawn_spr_particle(node->shard.pos.axis, geometry_workspace.vector.axis, 2, 4);
    }
    geometry_workspace.vector.axis[0] = node->shard.pos.ux - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = node->shard.pos.uy - game_camera.pos.uy;
    geometry_workspace.vector.axis[2] = node->shard.pos.uz - game_camera.pos.uz;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
    }
    camera_load_view_rot();
    display_check_packet_space(game_frame.packet_cursor, 52);
    packet = game_frame.packet_cursor;
    uint32 *words = (uint32 *)packet;
    const MODEL_FACE *prim = &node->shard.face;
    lighting_set_ground_light(node->shard.region);
    lighting_apply_scene_light(0);
    kind = node->shard.kind & 7;
    if (kind > 5)
    {
        game_frame.packet_cursor = packet;
        return kind << 2;
    }
    for (i = 0; i < 6; ++i)
    {
        xport_gte_write_data(i, node->shard.vertices[i / 2].packed[i & 1]);
    }
    xport_gte_execute(0x280030);
    if (kind == 2)
        words[3] = prim->tex[0].packed;
    if (kind == 5)
        words[9] = prim->vertex[0] | (uint32)prim->vertex[1] << 16;
    xport_gte_execute(0x158002D);
    depth = (sint32)xport_gte_read_data(7) >> 2;
    if (depth - 16 >= 2484)
    {
        game_frame.packet_cursor = packet;
        return 0;
    }
    stride = kind == 0 || kind == 3 ? 4 : 8;
    words[2] = xport_gte_read_data(12);
    words[(8 + stride) / 4] = xport_gte_read_data(13);
    words[(8 + 2 * stride) / 4] = xport_gte_read_data(14);
    if (kind >= 3)
    {
        xport_gte_write_data(0, node->shard.vertices[3].packed[0]);
        xport_gte_write_data(1, node->shard.vertices[3].packed[1]);
        xport_gte_execute(0x180001);
        if (kind == 5)
        {
            words[3] = prim->tex[0].packed;
            words[5] = prim->tex[1].packed;
        }
        words[(8 + 3 * stride) / 4] = xport_gte_read_data(14);
    }
    xport_gte_write_data(0, node->shard.normals[0].packed[0]);
    xport_gte_write_data(1, node->shard.normals[0].packed[1]);
    effects_light_debris(prim->color[0].packed);
    if (kind == 1 || kind == 4)
    {
        words[1] = xport_gte_read_data(22);
        effects_light_debris(prim->color[1].packed);
        words[3] = xport_gte_read_data(22);
        effects_light_debris(prim->color[2].packed);
        if (kind == 4)
        {
            words[5] = xport_gte_read_data(22);
            effects_light_debris(prim->color[3].packed);
        }
    }
    else if (kind == 2)
    {
        words[5] = prim->tex[1].packed;
        words[7] = prim->tex[2].packed;
    }
    else if (kind == 5)
        words[7] = prim->tex[2].packed;
    len = sizes[kind] / 4 - 1;
    link = game_frame.ordering_table + depth;
    setlen(packet, len);
    AddPrim((game_frame.ordering_table + depth), packet);
    words[kind == 1 ? 5 : kind == 4 ? 7 : 1] = xport_gte_read_data(22);
    packet[7] = opcodes[kind];
    game_frame.packet_cursor = packet + sizes[kind];
    return opcodes[kind];
}
