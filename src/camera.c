#include "camera.h"
#include "online_game.h"
#include "hd.h"
#include "archive.h"
#include "collision.h"
#include "controls.h"
#include "geometry.h"
#include "ground.h"
#include "models.h"
#include "ovl_gallery.h"
#include "player.h"

#include <stdlib.h>
#include <string.h>

static void camera_position(uint32 x, uint32 y, uint32 z);
static uint32 camera_step_focus(uint32 cur, uint32 target, uint32 *speed_address);
static uint32 camera_move(void);
static uint32 camera_step_offset(uint32 cur, uint32 target);
static void camera_set_focus_offset(uint32 x, uint32 y, uint32 z, uint32 mode);
static void camera_set_orbit(uint32 x, uint32 angle, uint32 z, uint32 mode);
static uint32 camera_set_anchor(MESH *target);
static uint32 camera_update_special(void);
static uint32 camera_create_regions(uint16 count);
static void camera_clear_targets(void);
static uint32 camera_update_targets(void);
static uint32 camera_update_yaw(const MESH *transform);
static uint32 camera_update_pitch(const MESH *transform);

GAME_CAMERA game_camera;
static GAME_CAMERA saved_camera;
uint8 track_players, snap_camera, snap_special_camera;

void camera_load_view_rot(void)
{
    uint32 words[5];
    memcpy(words, &game_camera.view, sizeof(words));
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, words[i]);
    }
}

void camera_restore(void)
{
    FUNCTION_MARKER(0x80022898, "SLES_007.30");
    uint32 x = game_camera.pos.ux, y = game_camera.pos.uy, z = game_camera.pos.uz;
    game_camera = saved_camera;
    camera_position(x, y, z);
}

static void camera_position(uint32 x, uint32 y, uint32 z)
{
    MESH *anchor;
    FUNCTION_MARKER(0x80020284, "SLES_007.30");
    anchor = game_camera.anchor;
    if (anchor)
    {
        game_camera.relative[0] = x - anchor->pos.ux;
        game_camera.relative[1] = y - anchor->pos.uy;
        game_camera.relative[2] = z - anchor->pos.uz;
    }
    else
    {
        game_camera.dst.ux = x;
        game_camera.dst.uy = y;
        game_camera.dst.uz = z;
    }
    game_camera.pos.ux = x;
    game_camera.pos.uy = y;
    game_camera.pos.uz = z;
    game_camera.arrived = (uint16)0;
}

uint32 camera_move_focus(void)
{
    FUNCTION_MARKER(0x800210E8, "SLES_007.30");
    uint32 result;
    result = camera_step_focus(game_camera.focus.ux, game_camera.focus_target.ux, &game_camera.aim.speed[0]);
    game_camera.focus.ux = result;
    result = camera_step_focus(game_camera.focus.uy, game_camera.focus_target.uy, &game_camera.aim.speed[1]);
    game_camera.focus.uy = result;
    result = camera_step_focus(game_camera.focus.uz, game_camera.focus_target.uz, &game_camera.aim.speed[2]);
    game_camera.focus.uz = result;
    return result;
}

static void camera_update_orbit(void)
{
    FUNCTION_MARKER(0x80020574, "SLES_007.30");
    MESH *target = game_camera.anchor;
    uint32 yaw;
    if (!target)
        return;
    geometry_workspace.vector.axis[1] = game_camera.height;
    geometry_workspace.vector.axis[0] = 0;
    geometry_workspace.vector.axis[2] = 0 - game_camera.distance;
    if (game_camera.follow_rot)
    {
        geometry_workspace.vertex.axis[0] = target->rot.axis[0];
        geometry_workspace.vertex.axis[1] = (uint16)(target->rot.axis[1] + game_camera.angle & 4095);
        geometry_workspace.vertex.axis[2] = target->rot.axis[2];
    }
    else
    {
        geometry_workspace.vertex.axis[0] = (uint16)0;
        yaw = target->rot.axis[1];
        geometry_workspace.vertex.axis[2] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)(yaw + game_camera.angle & 4095);
    }
    if ((uint32)target->rot_order == 0)
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    else if ((uint32)target->rot_order == 1)
        RotMatrixYXZ(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    else if ((uint32)target->rot_order == 2)
        geometry_rotate_xzy(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_rotate_long_vector(&geometry_workspace.matrix, geometry_workspace.vector.axis, game_camera.dst.axis);
}

void camera_update_subject_focus(void)
{
    FUNCTION_MARKER(0x800204C0, "SLES_007.30");
    MESH *item = game_camera.subject;
    if (!item)
        return;
    geometry_rotate_short_vector(&item->matrix, game_camera.focus_offset, game_camera.focus_target.axis);
    game_camera.focus_target.ux += item->pos.ux;
    game_camera.focus_target.uy += item->pos.uy;
    game_camera.focus_target.uz += item->pos.uz;
    game_camera.roll = (uint16)((uint32)(-((sint16)item->rot.axis[2]) >> (game_camera.roll_shift & 31u)));
}

uint32 camera_aim(void)
{
    FUNCTION_MARKER(0x80020CFC, "SLES_007.30");
    uint32 x = game_camera.focus.ux, y = game_camera.focus.uy, z = game_camera.focus.uz;
    uint32 prev_x = game_camera.pos.ux, prev_y, prev_z, result;
    game_camera.rot[0] = (uint16)0;
    game_camera.rot[1] = (uint16)0;
    game_camera.rot[2] = (uint16)0;
    MESH target = {0};
    target.pos.ux = x;
    target.proj.ux = x - prev_x;
    prev_y = game_camera.pos.uy;
    prev_z = game_camera.pos.uz;
    target.pos.uy = y;
    target.pos.uz = z;
    target.proj.uy = y - prev_y;
    target.proj.uz = z - prev_z;
    camera_update_yaw(&target);
    camera_build_view_matrix();
    models_project_mesh_pos(&target);
    camera_update_pitch(&target);
    result = game_camera.roll;
    game_camera.rot[2] = (uint16)result;
    hd_set_aim();
    return result;
}

void camera_set_motion(uint32 maximum, uint32 divisor, uint32 speed)
{
    FUNCTION_MARKER(0x8002043C, "SLES_007.30");
    game_camera.move.maximum = maximum;
    game_camera.move.divisor = divisor;
    game_camera.move.speed[0] = speed;
    game_camera.move.speed[1] = speed;
    game_camera.move.speed[2] = speed;
}

static uint32 camera_step_focus(uint32 cur, uint32 target, uint32 *speed_address)
{
    FUNCTION_MARKER(0x80020F8C, "SLES_007.30");
    uint32 maximum = game_camera.aim.maximum, difference = target - cur;
    uint32 acceleration = (sint32)maximum / 24, step, speed, mag;
    sint32 divisor;
    if (!acceleration)
        acceleration = 1;
    divisor = game_camera.aim.divisor;
    if (!divisor || divisor == -1 && difference == 0x80000000)
        abort();
    step = (sint32)difference / divisor;
    if ((sint32)step < (sint32)(0 - maximum))
        step = 0 - maximum;
    if ((sint32)step > (sint32)maximum)
        step = maximum;
    if (!step)
        step = difference;
    if ((sint32)step < 0)
    {
        mag = 0 - step;
        speed = *speed_address;
        if ((sint32)speed >= (sint32)mag)
            *speed_address = mag;
        else
        {
            speed += acceleration;
            *speed_address = speed;
            if ((sint32)maximum < (sint32)speed)
                *speed_address = maximum;
            if ((sint32)mag < (sint32)*speed_address)
                *speed_address = mag;
            step = 0 - *speed_address;
        }
    }
    /* The negative branch can produce a nonnegative wrapped step */
    if ((sint32)step >= 0)
    {
        speed = *speed_address;
        if ((sint32)speed >= (sint32)step)
            *speed_address = step;
        else
        {
            speed += acceleration;
            *speed_address = speed;
            if ((sint32)maximum < (sint32)speed)
                *speed_address = maximum;
            if ((sint32)step < (sint32)*speed_address)
                *speed_address = step;
            step = *speed_address;
        }
    }
    return cur + step;
}

void camera_build_view_matrix(void)
{
    FUNCTION_MARKER(0x800206D8, "SLES_007.30");
    uint32 column, row, yaw = game_camera.rot[1], roll, pitch;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    roll = game_camera.rot[2];
    pitch = game_camera.rot[0];
    geometry_workspace.vertex.axis[1] = (uint16)0;
    yaw &= 4095;
    roll &= 4095;
    pitch &= 4095;
    hd_set_view();
    game_camera.rot[2] = (uint16)roll;
    game_camera.rot[1] = (uint16)yaw;
    game_camera.rot[0] = (uint16)pitch;
    game_camera.rot[1] = (uint16)yaw;
    game_camera.rot[2] = (uint16)roll;
    geometry_workspace.vertex.axis[2] = (uint16)roll;
    SVECTOR roll_angle = {0, 0, (sint16)roll, 0};
    RotMatrix(&roll_angle, &game_camera.view);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[0] = game_camera.rot[0];
    geometry_workspace.vertex.axis[1] = game_camera.rot[1];
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    camera_load_view_rot();
    for (column = 0; column < 3; ++column)
    {
        for (row = 0; row < 3; ++row)
        {
            xport_gte_write_data(9 + row, (uint16)geometry_workspace.matrix.m[row][column]);
        }
        xport_gte_execute(0x49E012);
        for (row = 0; row < 3; ++row)
        {
            game_camera.view.m[row][column] = (sint16)xport_gte_read_data(9 + row);
        }
    }
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    game_camera.rot[1] = (uint16)(game_camera.rot[1] & 0xFFF);
    geometry_workspace.vertex.axis[1] = game_camera.rot[1];
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.camera_yaw);
}

void camera_set_focus_motion(uint32 maximum, uint32 divisor, uint32 speed)
{
    FUNCTION_MARKER(0x8002046C, "SLES_007.30");
    game_camera.aim.maximum = maximum;
    game_camera.aim.divisor = divisor;
    game_camera.aim.speed[0] = speed;
    game_camera.aim.speed[1] = speed;
    game_camera.aim.speed[2] = speed;
}

uint32 camera_update(void)
{
    FUNCTION_MARKER(0x800225C8, "SLES_007.30");
    camera_run_script();
    if (track_players)
        camera_update_targets();
    else
        camera_update_special();
    camera_update_orbit();
    camera_move();
    uint16 tile = (uint16)game_camera.dst.pad;
    game_camera.floor_height = ground_get_height(game_camera.pos.ux, game_camera.pos.uz, &tile);
    game_camera.dst.pad = game_camera.dst.pad & 0xFFFF0000 | tile;
    camera_update_subject_focus();
    camera_move_focus();
    return camera_aim();
}

uint32 camera_reset(void)
{
    FUNCTION_MARKER(0x80020124, "SLES_007.30");
    memset(&game_camera, 0, sizeof(game_camera));
    game_camera.follow_rot = 1;
    game_camera.move.maximum = game_camera.aim.maximum = 256;
    game_camera.move.divisor = game_camera.aim.divisor = 3;
    for (uint32 i = 0; i < 3; ++i)
    {
        game_camera.move.speed[i] = 256;
        game_camera.aim.speed[i] = 256;
    }
    game_camera.gallery_tile = 0xFFFF;
    return 0xFFFF;
}

static uint32 camera_step_pos(uint32 cur, uint32 target, uint32 *speed_address)
{
    FUNCTION_MARKER(0x800209E4, "SLES_007.30");
    uint32 maximum = game_camera.move.maximum, difference = target - cur;
    uint32 acceleration = (sint32)maximum / 24, step, speed, result, mag;
    sint32 divisor;
    if (!acceleration)
        acceleration = 1;
    divisor = game_camera.move.divisor;
    if (!divisor || divisor == -1 && difference == 0x80000000)
        abort();
    step = (sint32)difference / divisor;
    if (!step)
        step = difference;
    if ((sint32)step < (sint32)(0 - maximum))
        step = 0 - maximum;
    if ((sint32)step > (sint32)maximum)
        step = maximum;
    if ((sint32)step < 0)
    {
        mag = 0 - step;
        speed = *speed_address;
        if ((sint32)speed >= (sint32)mag)
            *speed_address = mag;
        else
        {
            speed += acceleration;
            *speed_address = speed;
            if ((sint32)maximum < (sint32)speed)
                *speed_address = maximum;
            if ((sint32)mag < (sint32)*speed_address)
                *speed_address = mag;
            step = 0 - *speed_address;
        }
    }
    /* The negative branch can produce a nonnegative wrapped step */
    if ((sint32)step >= 0)
    {
        speed = *speed_address;
        if ((sint32)speed >= (sint32)step)
            *speed_address = step;
        else
        {
            speed += acceleration;
            *speed_address = speed;
            if ((sint32)maximum < (sint32)speed)
                *speed_address = maximum;
            if ((sint32)step < (sint32)*speed_address)
                *speed_address = step;
            step = *speed_address;
        }
    }
    result = cur + step;
    if (result != target)
        game_camera.arrived = (uint16)0;
    return result;
}

static uint32 camera_move(void)
{
    FUNCTION_MARKER(0x80020B54, "SLES_007.30");
    uint32 old_x = game_camera.pos.ux, old_y = game_camera.pos.uy, old_z = game_camera.pos.uz;
    MESH *target = game_camera.anchor;
    uint32 result;
    game_camera.arrived = (uint16)1;
    if (target)
    {
        game_camera.relative[0] = camera_step_offset(game_camera.relative[0], game_camera.dst.ux);
        game_camera.relative[1] = camera_step_offset(game_camera.relative[1], game_camera.dst.uy);
        result = camera_step_offset(game_camera.relative[2], game_camera.dst.uz);
        game_camera.relative[2] = result;
        game_camera.pos.ux = target->pos.ux + game_camera.relative[0];
        game_camera.pos.uy = target->pos.uy + game_camera.relative[1];
        game_camera.pos.uz = target->pos.uz + result;
    }
    else
    {
        game_camera.pos.ux = camera_step_pos(game_camera.pos.ux, game_camera.dst.ux, &game_camera.move.speed[0]);
        game_camera.pos.uy = camera_step_pos(game_camera.pos.uy, game_camera.dst.uy, &game_camera.move.speed[1]);
        game_camera.pos.uz = camera_step_pos(game_camera.pos.uz, game_camera.dst.uz, &game_camera.move.speed[2]);
    }
    game_camera.delta[0] = game_camera.pos.ux - old_x;
    result = game_camera.pos.uy - old_y;
    game_camera.delta[1] = result;
    game_camera.delta[2] = game_camera.pos.uz - old_z;
    return result;
}

void camera_run_script(void)
{
    FUNCTION_MARKER(0x80020DD8, "SLES_007.30");
    const CAMERA_COMMAND *script = game_camera.script;
    uint32 a, b, c, d;
    if (!script)
        return;
    for (;;)
    {
        switch (script->opcode)
        {
            case 0:
                a = script->args[0];
                b = ((sint16)script->args[1]);
                c = script->args[2];
                d = (uint16)script->args[3];
                ++script;
                camera_set_orbit(a, b, c, d);
                game_camera.arrived = (uint16)0;
                break;
            case 1:
                a = ((sint16)script->args[0]);
                b = ((sint16)script->args[1]);
                c = ((sint16)script->args[2]);
                d = (uint16)script->args[3];
                ++script;
                camera_set_focus_offset(a, b, c, d);
                game_camera.arrived = (uint16)0;
                break;
            case 2:
                if (!game_camera.arrived)
                    return;
                ++script;
                break;
            case 3:
                game_camera.script = NULL;
                return;
            case 4:
                a = script->args[0];
                b = script->args[1];
                c = script->args[2];
                ++script;
                camera_set_motion(a, b, c);
                break;
            case 5:
                a = script->args[0];
                b = script->args[1];
                c = script->args[2];
                ++script;
                camera_set_focus_motion(a, b, c);
                break;
            case 6:
                b = (uint16)script->args[1];
                *script->dst = (uint16)b;
                ++script;
                break;
            case 7:
                if (script->args[0] == 1)
                {
                    if (!game_camera.detached)
                    {
                        game_camera.saved_anchor = game_camera.anchor;
                        camera_set_anchor(0);
                    }
                    game_camera.detached = (uint16)1;
                }
                else
                {
                    if (game_camera.detached)
                        camera_set_anchor(game_camera.saved_anchor);
                    game_camera.detached = (uint16)0;
                }
                ++script;
                break;
            case 8:
                game_camera.script = script + 1;
                return;
            default:
                /* Original unknown commands repeat without advancing */
                break;
        }
        game_camera.script = script;
    }
}

void camera_set_gallery_aim(uint32 slot)
{
    uint32 i, count = 0, x = 0, y = 0;
    for (i = 0; i < 2; ++i)
    {
        if (players[i].active && (slot >= 2 || slot == i))
        {
            ++count;
            x += gallery.guns[i].x - 192;
            y += gallery.guns[i].y - 120;
        }
    }
    memcpy(game_camera.rot, game_camera.focus_offset, sizeof(game_camera.rot));
    if (count)
    {
        game_camera.rot[1] = (uint16)(game_camera.rot[1] - ((sint16)((sint16)x / (sint32)count)) / 4);
        game_camera.rot[0] = (uint16)(game_camera.rot[0] + ((sint16)((sint16)y / (sint32)count)) / 4);
    }
}

void camera_update_gallery_aim(void)
{
    FUNCTION_MARKER(0x80022660, "SLES_007.30");
    uint32 slot = 2;
#if USE_NET
    slot = online_game_slot();
    if (slot < 2 && !players[slot].active)
        slot ^= 1;
#endif
    camera_set_gallery_aim(slot);
    camera_run_script();
}

void camera_build_inverse_view(void)
{
    FUNCTION_MARKER(0x800208F4, "SLES_007.30");
    geometry_workspace.vertex.axis[0] = (uint16)-game_camera.rot[0];
    geometry_workspace.vertex.axis[2] = (uint16)-game_camera.rot[2];
    geometry_workspace.vertex.axis[1] = (uint16)-game_camera.rot[1];
    SVECTOR inverse = {(sint16)-game_camera.rot[0], (sint16)-game_camera.rot[1], (sint16)-game_camera.rot[2], 0};
    RotMatrixYXZ(&inverse, &game_camera.inverse);
}

uint32 camera_set_subject(MESH *mesh)
{
    game_camera.subject = mesh;
    game_camera.focus_offset[0] = (uint16)0;
    game_camera.focus_offset[1] = (uint16)0;
    game_camera.focus_offset[2] = (uint16)0;
    game_camera.roll_shift = (uint16)8;
    return 8;
}

static uint32 camera_step_offset(uint32 cur, uint32 target)
{
    FUNCTION_MARKER(0x8002095C, "SLES_007.30");
    sint32 divisor = game_camera.move.divisor;
    uint32 difference = target - cur, minimum, step, result;

    /* Preserve the original BREAK boundaries before signed division */
    if (!divisor || divisor == -1 && difference == 0x80000000)
        abort();
    step = (sint32)difference / divisor;
    minimum = 0 - game_camera.move.maximum;
    if (!step)
        step = difference;
    if ((sint32)step < (sint32)minimum)
        step = minimum;
    if ((sint32)game_camera.move.maximum < (sint32)step)
        step = game_camera.move.maximum;
    result = cur + step;
    if (result != target)
        game_camera.arrived = (uint16)0;
    return result;
}

static void camera_set_focus_offset(uint32 x, uint32 y, uint32 z, uint32 mode)
{
    FUNCTION_MARKER(0x80020414, "SLES_007.30");
    game_camera.focus_offset[0] = (uint16)x;
    game_camera.focus_offset[1] = (uint16)y;
    game_camera.focus_offset[2] = (uint16)z;
    game_camera.roll_shift = (uint16)mode;
}

static void camera_set_orbit(uint32 x, uint32 angle, uint32 z, uint32 mode)
{
    FUNCTION_MARKER(0x800203EC, "SLES_007.30");
    game_camera.distance = x;
    game_camera.angle = (uint16)angle;
    game_camera.height = z;
    game_camera.follow_rot = (uint16)mode;
}

static uint32 camera_set_anchor(MESH *target)
{
    FUNCTION_MARKER(0x8002030C, "SLES_007.30");
    if (target)
    {
        game_camera.relative[0] = game_camera.pos.ux - target->pos.ux;
        game_camera.relative[1] = game_camera.pos.uy - target->pos.uy;
        game_camera.relative[2] = game_camera.pos.uz - target->pos.uz;
    }
    else
    {
        game_camera.dst.ux = game_camera.pos.ux;
        game_camera.dst.uy = game_camera.pos.uy;
        game_camera.dst.uz = game_camera.pos.uz;
        game_camera.dst.pad = game_camera.pos.pad;
    }
    game_camera.anchor = target;
    game_camera.arrived = (uint16)0;
    game_camera.follow_rot = (uint16)1;
    return 1;
}

static uint32 camera_approach_angle(uint32 cur, uint32 target)
{
    FUNCTION_MARKER(0x800211D8, "SLES_007.30");
    sint16 delta = (sint16)geometry_get_signed_angle(((sint16)(target - cur)));
    uint32 step = delta >> 4;
    if (step == 0 && delta != 0)
        step = delta < 0 ? -1 : 1;
    return ((sint16)(cur + step));
}

uint32 camera_add_player_target(const PLAYER *player)
{
    FUNCTION_MARKER(0x80052EE8, "SLES_007.30");
    uint32 offset[3], angle;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    angle = player->rot.axis[1];
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)angle;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = player->look_ahead;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, offset);
    offset[0] += player->pos.ux;
    offset[2] += player->pos.uz;
    camera_add_target(offset[0], offset[2], player->floor, player->pos.uy, 1);
    camera_add_target(offset[0], offset[2], player->floor, player->pos.uy, 1);
    return camera_add_target(offset[0], offset[2], player->floor, player->pos.uy, 1);
}

static uint32 camera_smooth_special_yaw(uint32 cur, uint32 target)
{
    FUNCTION_MARKER(0x80021170, "SLES_007.30");
    sint32 delta = (sint16)geometry_get_signed_angle(((sint16)(target - cur)));
    sint32 step = delta >> 3;
    if (!step && delta)
        step = delta < 0 ? -1 : 1;
    return ((sint16)(cur + step));
}

static uint32 camera_update_special(void)
{
    FUNCTION_MARKER(0x80021F28, "SLES_007.30");
    uint16 tile[4];
    const uint32 *pointer;
    uint32 x, y, z, kind, yaw, result;
    tile[0] = 0xFFFF;
    pointer = game_camera.special_origin;
    x = pointer[0];
    y = pointer[1];
    z = pointer[2];
    ground_get_height(x, z, (uint16 *)tile);
    kind = tile[0] == 0xFFFF ? 0 : ground_get_tile(tile[0])->region;
    yaw = ground_get_region_heading(kind) + game_camera.orbit_angle;
    if (snap_special_camera)
        game_camera.special_yaw = yaw;
    else
        game_camera.special_yaw = camera_smooth_special_yaw(((sint16)game_camera.special_yaw), ((sint16)yaw));
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    game_camera.dst.ux = x;
    geometry_workspace.vertex.axis[1] = game_camera.special_yaw;
    game_camera.dst.uy = y + game_camera.orbit[1];
    game_camera.dst.uz = z;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[0] = (uint16)game_camera.orbit[0];
    geometry_workspace.vertex.axis[2] = (uint16)game_camera.orbit[2];
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    game_camera.dst.ux += geometry_workspace.vector.axis[0];
    game_camera.dst.uz += geometry_workspace.vector.axis[2];
    if (snap_special_camera)
    {
        game_camera.pos.ux = game_camera.dst.ux;
        game_camera.pos.uy = game_camera.dst.uy;
        game_camera.pos.uz = game_camera.dst.uz;
        game_camera.pos.pad = game_camera.dst.pad;
    }
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = game_camera.special_yaw;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)game_camera.aim_offset[0];
    geometry_workspace.vertex.axis[1] = (uint16)game_camera.aim_offset[1];
    geometry_workspace.vertex.axis[2] = (uint16)game_camera.aim_offset[2];
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    pointer = game_camera.special_target;
    game_camera.focus_target.ux = pointer[0] + geometry_workspace.vector.axis[0];
    game_camera.focus_target.uy = pointer[1] + geometry_workspace.vector.axis[1];
    result = pointer[2] + geometry_workspace.vector.axis[2];
    game_camera.focus_target.uz = result;
    if (snap_special_camera)
    {
        game_camera.focus.ux = game_camera.focus_target.ux;
        game_camera.focus.uy = game_camera.focus_target.uy;
        result = game_camera.focus_target.uz;
        game_camera.focus.uz = result;
        game_camera.focus.pad = game_camera.focus_target.pad;
    }
    camera_clear_targets();
    snap_special_camera = 0;
    return result;
}

uint32 camera_end_special(const uint32 *origin)
{
    FUNCTION_MARKER(0x80022B24, "SLES_007.30");
    uint32 result = track_players;
    if (result)
        return result;
    if (origin && origin != game_camera.special_origin)
        return 1;
    track_players = 1;
    snap_camera = origin == 0;
    result = game_camera.special_yaw;
    game_camera.player_yaw = result;
    return result;
}

typedef struct CAMERA_POINT
{
    uint32 x, y, z;
} CAMERA_POINT;

typedef struct CAMERA_REGION
{
    uint32 key;
    CAMERA_POINT offset;
    uint32 angle, focus_offset, depth_limit;
} CAMERA_REGION;

static CAMERA_REGION *regions;
static uint32 region_count;

void camera_release_regions(void)
{
    free(regions);
    regions = NULL;
    region_count = 0;
}

static void camera_allocate_regions(uint32 count)
{
    if (!count || regions)
        abort();
    regions = calloc(count, sizeof(CAMERA_REGION));
    if (!regions)
        abort();
    region_count = count;
}

static uint32 camera_read_regions(uint32 count)
{
    uint32 result = 0;
    if (count > region_count)
        abort();
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 fields[7];
        result = archive_read_res(fields, sizeof(fields));
        regions[i].key = fields[0];
        regions[i].offset.x = fields[1];
        regions[i].offset.y = fields[2];
        regions[i].offset.z = fields[3];
        regions[i].angle = fields[4];
        regions[i].focus_offset = fields[5];
        regions[i].depth_limit = fields[6];
    }
    return result;
}

static CAMERA_REGION *camera_get_region(uint32 slot)
{
    if (slot >= region_count)
        abort();
    return &regions[slot];
}

static CAMERA_REGION *camera_set_key(uint32 slot, uint32 x, uint32 y, uint32 z, uint32 angle, uint32 focus_offset, uint32 depth_limit)
{
    FUNCTION_MARKER(0x80021240, "SLES_007.30");
    CAMERA_REGION *rec = camera_get_region(slot);
    rec->key = 1;
    rec->offset.x = x;
    rec->offset.y = y;
    rec->offset.z = z;
    rec->angle = angle;
    rec->focus_offset = focus_offset;
    rec->depth_limit = depth_limit;
    return rec;
}

static uint32 camera_get_prev_key(uint32 slot)
{
    FUNCTION_MARKER(0x80022394, "SLES_007.30");
    while (!camera_get_region(slot)->key)
    {
        --slot;
    }
    return slot;
}

static uint32 camera_get_next_key(uint32 slot)
{
    FUNCTION_MARKER(0x800223D8, "SLES_007.30");
    while (!camera_get_region(slot)->key)
    {
        ++slot;
    }
    return slot;
}

static uint32 camera_interpolate_val(uint32 first, uint32 second, uint32 pos, sint32 duration)
{
    sint32 numerator;
    FUNCTION_MARKER(0x8002241C, "SLES_007.30");
    numerator = (second - first) * pos;
    /* Original division errors raise BREAK 7 or BREAK 6 */
    if (!duration)
        abort();
    if (duration == -1 && numerator == -2147483647 - 1)
        abort();
    return first + numerator / duration;
}

static uint32 camera_fill_regions(void)
{
    FUNCTION_MARKER(0x80022464, "SLES_007.30");
    for (uint32 slot = 0; slot < ground.region_count; ++slot)
    {
        CAMERA_REGION *rec = camera_get_region(slot);
        if (!rec->key)
        {
            uint32 left = camera_get_prev_key(slot);
            uint32 right = camera_get_next_key(slot);
            sint32 duration = right - left;
            uint32 pos = slot - left;
            const CAMERA_REGION *a = camera_get_region(left), *b = camera_get_region(right);
            rec->offset.x = camera_interpolate_val(a->offset.x, b->offset.x, pos, duration);
            rec->offset.y = camera_interpolate_val(a->offset.y, b->offset.y, pos, duration);
            rec->offset.z = camera_interpolate_val(a->offset.z, b->offset.z, pos, duration);
            rec->angle = camera_interpolate_val(a->angle, b->angle, pos, duration);
            rec->focus_offset = camera_interpolate_val(a->focus_offset, b->focus_offset, pos, duration);
            rec->offset.x = a->offset.x;
            rec->offset.y = a->offset.y;
            rec->angle = a->angle;
            rec->depth_limit = a->depth_limit;
        }
    }
    return 0;
}

uint32 camera_load_keys(uint16 res)
{
    sint32 status;
    uint16 count;
    FUNCTION_MARKER(0x8002299C, "SLES_007.30");
    status = archive_select_res(res);
    if (status < 0)
        return status;
    archive_read_res(&count, 2);
    camera_allocate_regions(ground.region_count);
    camera_read_regions(count);
    archive_finish_res_read();
    camera_set_key(ground.region_count - 1, 6012, -3000, 0, 0, -1966, 384);
    return camera_fill_regions();
}

uint32 camera_init_default_regions(void)
{
    return camera_create_regions(ground.region_count);
}

static uint32 camera_create_regions(uint16 count)
{
    FUNCTION_MARKER(0x80022A70, "SLES_007.30");
    camera_allocate_regions(count);
    camera_set_key(0, 7024, -3000, 0, 0, -1966, 1024);
    camera_set_key(ground.region_count - 1, 7024, -3000, 0, 0, -1966, 1024);
    return camera_fill_regions();
}

uint32 camera_load_regions(uint32 res)
{
    FUNCTION_MARKER(0x8002292C, "SLES_007.30");
    uint16 count;
    uint32 result = archive_select_res((uint16)res);
    if ((sint32)result < 0)
        return result;
    archive_read_res(&count, 2);
    camera_allocate_regions(count);
    result = camera_read_regions(count);
    archive_finish_res_read();
    return result;
}

typedef struct CAMERA_SAMPLE
{
    uint32 x, y, z, w;
} CAMERA_SAMPLE;

static struct
{
    CAMERA_POINT center, focus, world_left, world_right, offset;
    CAMERA_SAMPLE left, right, nearest, farthest;
    uint32 count, focus_count;
    uint32 min_x, max_x, min_z, max_z;
    uint32 width, depth_limit, focus_offset;
    uint16 angle_count, zone_angle;
} targets;

static void camera_clear_targets(void)
{
    targets.count = 0;
}

void camera_init_targets(void)
{
    targets.focus_offset = 0;
    camera_clear_targets();
}

uint32 camera_add_target(uint32 x, uint32 z, uint32 y, uint32 focus_y, uint32 flags)
{
    FUNCTION_MARKER(0x80021288, "SLES_007.30");

    uint32 result;

    if (!targets.count)
    {
        targets.center.x = 0;
        targets.center.y = 0;
        targets.center.z = 0;
        targets.focus.y = 0;
        targets.min_z = 1000000;
        targets.min_x = 1000000;
        targets.max_z = -1000000;
        targets.max_x = -1000000;
        targets.angle_count = 0;
        targets.focus_count = 0;
    }
    targets.center.x += x;
    targets.center.y += y;
    targets.center.z += z;
    targets.focus.y += focus_y;
    targets.count += 1;
    targets.focus_count += 1;
    geometry_workspace.vector.axis[0] = x - game_camera.pos.ux;
    geometry_workspace.vector.axis[2] = z - game_camera.pos.uz;
    geometry_workspace.vector.axis[1] = y - game_camera.pos.uy;
    geometry_rotate_long_vector(&geometry_workspace.camera_yaw, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    if ((flags & 2) == 0)
        ++targets.angle_count;
    if ((sint32)geometry_workspace.vector.axis[0] < (sint32)targets.min_x)
    {
        targets.left.x = geometry_workspace.vector.axis[0];
        targets.left.y = geometry_workspace.vector.axis[1];
        targets.left.z = geometry_workspace.vector.axis[2];
        targets.left.w = geometry_workspace.vector.axis[3];
        targets.min_x = geometry_workspace.vector.axis[0];
        if ((flags & 2) == 0)
        {
            targets.world_left.x = x;
            targets.world_left.y = y;
            targets.world_left.z = z;
        }
    }
    if ((sint32)targets.max_x < (sint32)geometry_workspace.vector.axis[0])
    {
        targets.right.x = geometry_workspace.vector.axis[0];
        targets.right.y = geometry_workspace.vector.axis[1];
        targets.right.z = geometry_workspace.vector.axis[2];
        targets.right.w = geometry_workspace.vector.axis[3];
        targets.max_x = geometry_workspace.vector.axis[0];
        if ((flags & 2) == 0)
        {
            targets.world_right.x = x;
            targets.world_right.y = y;
            targets.world_right.z = z;
        }
    }
    if ((sint32)geometry_workspace.vector.axis[2] < (sint32)targets.min_z)
    {
        targets.nearest.x = geometry_workspace.vector.axis[0];
        targets.nearest.y = geometry_workspace.vector.axis[1];
        targets.nearest.z = geometry_workspace.vector.axis[2];
        targets.nearest.w = geometry_workspace.vector.axis[3];
        targets.min_z = geometry_workspace.vector.axis[2];
    }
    result = (sint32)targets.max_z < (sint32)geometry_workspace.vector.axis[2];
    if ((sint32)targets.max_z < (sint32)geometry_workspace.vector.axis[2])
    {
        result = geometry_workspace.vector.axis[2];
        targets.farthest.x = geometry_workspace.vector.axis[0];
        targets.farthest.y = geometry_workspace.vector.axis[1];
        targets.farthest.z = geometry_workspace.vector.axis[2];
        targets.farthest.w = geometry_workspace.vector.axis[3];
        targets.max_z = geometry_workspace.vector.axis[2];
    }
    return result;
}

static uint32 camera_update_targets(void)
{
    uint16 tile = 0xFFFF;
    uint32 query_x, query_z, divisor, focus_count, numerator, ground_y, focus_y, i, zone, base_angle, dx, dz;
    uint32 distance, target_angle, angle, width, height, base_x, base_z, result;
    FUNCTION_MARKER(0x800215EC, "SLES_007.30");
#if USE_NET
    // use the local fighter for framing, keeping scripted cameras and shared stage bounds
    uint32 slot = online_game_slot();
    if (slot < 2)
    {
        if (!players[slot].active)
            slot ^= 1;
        if (players[slot].active)
        {
            camera_clear_targets();
            camera_add_player_target(&players[slot]);
        }
    }
#endif
    divisor = targets.count;
    if (divisor)
    {
        numerator = targets.center.y;
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        ground_y = (sint32)numerator / (sint32)divisor;
        focus_count = targets.focus_count;
        numerator = targets.focus.y;
        if (!focus_count || focus_count == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        focus_y = (sint32)numerator / (sint32)focus_count;
        numerator = targets.center.x;
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        query_x = (sint32)numerator / (sint32)divisor;
        numerator = targets.center.z;
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        query_z = (sint32)numerator / (sint32)divisor;
        targets.center.y = ground_y;
        targets.focus.y = focus_y;
    }
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)-game_camera.rot[1];
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vector.axis[0] = (sint32)(targets.left.x + targets.right.x) >> 1;
    geometry_workspace.vector.axis[2] = targets.nearest.z;
    geometry_rotate_long_vector(&geometry_workspace.matrix, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    targets.center.x = geometry_workspace.vector.axis[0] + game_camera.pos.ux;
    targets.center.z = geometry_workspace.vector.axis[2] + game_camera.pos.uz;
    if (!divisor)
    {
        /* require a camera contribution before querying terrain */
        abort();
    }
    ground_get_height(query_x, query_z, (uint16 *)&tile);
    zone = tile == 0xFFFF ? 0 : ground_get_tile(tile)->region;
    const CAMERA_REGION *terrain = camera_get_region(zone);
    targets.offset = terrain->offset;
    angle = (uint16)terrain->angle;
    targets.focus_offset = terrain->focus_offset;
    base_angle = ground_get_region_heading(zone);
    targets.zone_angle = (uint16)angle;
    targets.depth_limit = terrain->depth_limit;
    dx = targets.world_right.x - targets.world_left.x;
    dz = targets.world_right.z - targets.world_left.z;
    target_angle = base_angle + angle;
    if (((sint32)((sint32)dx < 0 ? 0 - dx : dx) >= 32 || (sint32)((sint32)dz < 0 ? 0 - dz : dz) >= 32) && (sint32)(uint32)(players[0].active && players[1].active ? 2 : 1) < (sint16)targets.angle_count)
    {
        distance = geometry_get_vector_len_xz(targets.world_right.x - targets.world_left.x, targets.world_right.z - targets.world_left.z);
        angle = geometry_get_heading_from_delta(dx, dz, distance);
        angle = geometry_get_signed_angle(((sint16)(angle + targets.zone_angle - base_angle)));
        if ((sint16)angle < -160)
            angle = -160;
        if ((sint16)angle > 160)
            angle = 160;
        target_angle = base_angle + angle;
    }
    if (!snap_camera)
        game_camera.player_yaw = camera_approach_angle(game_camera.player_yaw, ((sint16)target_angle));
    else
        game_camera.player_yaw = target_angle;
    targets.focus.z = targets.center.z;
    targets.focus.x = targets.center.x;
    width = targets.right.x - targets.left.x;
    targets.width = width;
    if (!game_options.arcade_camera && (sint32)width < 3000)
        targets.width = 3000;
    height = ((sint32)(0 - targets.width) >> 1) - targets.width;
    height += (sint32)height >> 2;
    if ((sint32)height < -7000)
        height = -7000;
    if ((sint32)height < (sint32)targets.offset.y)
        targets.offset.y = height;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    game_camera.dst.ux = targets.center.x;
    game_camera.dst.uy = targets.center.y + targets.offset.y;
    game_camera.dst.uz = targets.center.z;
    geometry_workspace.vertex.axis[1] = game_camera.player_yaw;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[0] = ((uint16)targets.offset.x);
    geometry_workspace.vertex.axis[2] = ((uint16)targets.offset.z);
    width = targets.width;
    width += ((sint32)(((sint32)width >> 5) + width) >> 5) + ((sint32)width >> 5);
    targets.width = width;
    if ((sint32)width >= 12001)
    {
        width = 12000;
        targets.width = width;
    }
    if ((sint16)targets.offset.x < (sint32)width)
        geometry_workspace.vertex.axis[0] = (uint16)width;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    game_camera.dst.uz += geometry_workspace.vector.axis[2];
    game_camera.dst.ux += geometry_workspace.vector.axis[0];
    base_x = ground.right[zone].x;
    base_z = ground.right[zone].z;
    angle = ground_get_region_heading(zone);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)(angle - 1024);
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vector.axis[0] = game_camera.dst.ux - base_x;
    geometry_workspace.vector.axis[2] = game_camera.dst.uz - base_z;
    geometry_rotate_long_vector(&geometry_workspace.matrix, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    if ((sint32)targets.depth_limit < (sint32)geometry_workspace.vector.axis[2])
    {
        geometry_workspace.vector.axis[2] = targets.depth_limit;
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)(1024 - ground_get_region_heading(zone));
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        geometry_rotate_long_vector(&geometry_workspace.matrix, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
        game_camera.dst.ux = geometry_workspace.vector.axis[0] + base_x;
        game_camera.dst.uz = geometry_workspace.vector.axis[2] + base_z;
    }
    for (i = 0; i < 3; ++i)
    {
        geometry_workspace.vector.axis[i] = game_camera.dst.axis[i] - game_camera.pos.axis[i];
    }
    if ((sint32)collision_measure_spatial_distance(geometry_workspace.vector.axis[0], geometry_workspace.vector.axis[1], geometry_workspace.vector.axis[2]) < 32)
    {
        for (i = 0; i < 4; ++i)
        {
            game_camera.dst.axis[i] = game_camera.pos.axis[i];
        }
    }
    if (snap_camera)
    {
        for (i = 0; i < 4; ++i)
        {
            game_camera.pos.axis[i] = game_camera.dst.axis[i];
        }
    }
    distance = targets.min_z - targets.max_z;
    if ((sint32)distance < 0)
        distance = 0 - distance;
    game_camera.focus_target.ux = targets.focus.x;
    game_camera.focus_target.uy = targets.focus.y + targets.focus_offset;
    game_camera.focus_target.uy = targets.focus.y + targets.focus_offset - ((sint32)distance >> 3) - ((sint32)distance >> 4);
    game_camera.focus_target.uz = targets.focus.z;
    geometry_workspace.vector.axis[0] = targets.focus.x - game_camera.focus.ux;
    geometry_workspace.vector.axis[1] = game_camera.focus_target.uy - game_camera.focus.uy;
    geometry_workspace.vector.axis[2] = targets.focus.z - game_camera.focus.uz;
    if ((sint32)collision_measure_spatial_distance(geometry_workspace.vector.axis[0], geometry_workspace.vector.axis[1], geometry_workspace.vector.axis[2]) < 32)
    {
        for (i = 0; i < 4; ++i)
        {
            game_camera.focus_target.axis[i] = game_camera.focus.axis[i];
        }
    }
    result = snap_camera;
    if (result)
    {
        for (i = 0; i < 4; ++i)
        {
            game_camera.focus.axis[i] = game_camera.focus_target.axis[i];
        }
        result = game_camera.focus_target.uz;
    }
    targets.count = 0;
    snap_camera = 0;
    return result;
}

static uint32 camera_update_yaw(const MESH *transform)
{
    FUNCTION_MARKER(0x8001F9D0, "SLES_007.30");
    uint32 x = transform->proj.ux, z = transform->proj.uz, ax = (sint32)x < 0 ? 0 - x : x, az = (sint32)z < 0 ? 0 - z : z;
    sint32 len, ratio;
    uint32 result, angle, numerator;
    while ((sint32)ax >= 2049 || (sint32)az >= 2049)
    {
        ax = (sint32)ax >> 1;
        az = (sint32)az >> 1;
    }
    len = SquareRoot0(ax * ax + az * az);
    result = (sint32)ax < (sint32)az;
    if (!len)
        return result;
    numerator = (result ? ax : az) << 10;
    if (len == -1 && numerator == 0x80000000)
        abort();
    ratio = (sint32)numerator / len;
    if (ratio >= 1024)
        ratio = 1023;
    angle = geometry_lookup_axis_angle(result, ratio);
    if ((sint32)x <= 0)
    {
        result = 2048;
        if ((sint32)z <= 0)
            angle = result - angle;
    }
    else
    {
        result = 4095;
        if ((sint32)z <= 0)
            angle += 2048;
        else
            angle = result - angle;
    }
    game_camera.rot[1] = (uint16)angle;
    return result;
}

static uint32 camera_update_pitch(const MESH *transform)
{
    FUNCTION_MARKER(0x8001FB5C, "SLES_007.30");
    uint32 y = transform->proj.uy, z = transform->proj.uz, ay = y, az = z, root, quotient, angle, result;
    if ((sint32)ay < 0)
        ay = 0 - ay;
    if ((sint32)az < 0)
        az = 0 - az;
    while ((sint32)ay >= 2049 || (sint32)az >= 2049)
    {
        ay = (sint32)ay >> 1;
        az = (sint32)az >> 1;
    }
    root = SquareRoot0(ay * ay + az * az);
    result = (sint32)ay < (sint32)az;
    if (!root)
        return result;
    quotient = (result ? ay : az) << 10;
    if (root == 0xFFFFFFFF && quotient == 0x80000000)
        abort();
    quotient = (sint32)quotient / (sint32)root;
    angle = geometry_lookup_axis_angle(result, (sint32)quotient >= 1024 ? 1023 : (sint32)quotient);
    if ((sint32)y >= 0)
    {
        result = 2048;
        if ((sint32)z <= 0)
            angle = result - angle;
    }
    else
    {
        result = 4095;
        if ((sint32)z <= 0)
            angle += 2048;
        else
            angle = result - angle;
    }
    game_camera.rot[0] = (uint16)angle;
    return result;
}
