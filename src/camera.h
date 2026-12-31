#ifndef CAMERA_H
#define CAMERA_H

#include "psx.h"
#include "geometry.h"
#include "models.h"
#include "player.h"

typedef struct CAMERA_MOTION
{
    uint32 maximum, divisor, speed[3];
} CAMERA_MOTION;

typedef struct CAMERA_COMMAND
{
    uint32 opcode, args[4];
    uint16 *dst;
} CAMERA_COMMAND;

typedef struct GAME_CAMERA
{
    GEOMETRY_VECTOR pos, dst;
    uint32 delta[3];
    uint16 rot[4];
    MATRIX view, inverse;
    uint32 relative[3];
    MESH *anchor, *saved_anchor;
    uint32 distance, height;
    uint16 angle, detached, arrived, follow_rot;
    CAMERA_MOTION move, aim;
    const CAMERA_COMMAND *script;
    MESH *subject;
    uint16 focus_offset[4];
    GEOMETRY_VECTOR focus, focus_target;
    uint16 roll_shift, roll;
    uint32 floor_height;
    uint16 gallery_tile;
    const uint32 *special_origin, *special_target;
    uint32 orbit[3], aim_offset[3];
    uint16 special_yaw, orbit_angle, player_yaw;
} GAME_CAMERA;

extern GAME_CAMERA game_camera;

extern uint8 track_players, snap_camera, snap_special_camera;

void camera_load_view_rot(void);
uint32 camera_move_focus(void);
void camera_update_subject_focus(void);
uint32 camera_aim(void);
void camera_set_motion(uint32 maximum, uint32 divisor, uint32 speed);
void camera_build_view_matrix(void);
void camera_set_focus_motion(uint32 maximum, uint32 divisor, uint32 speed);
uint32 camera_update(void);
uint32 camera_reset(void);
void camera_run_script(void);
void camera_set_gallery_aim(uint32 slot);
void camera_update_gallery_aim(void);
void camera_build_inverse_view(void);
uint32 camera_set_subject(MESH *mesh);
uint32 camera_add_player_target(const PLAYER *player);
uint32 camera_end_special(const uint32 *origin);
void camera_release_regions(void);
uint32 camera_load_regions(uint32 res);
void camera_init_targets(void);
uint32 camera_add_target(uint32 x, uint32 z, uint32 y, uint32 focus_y, uint32 flags);

#endif
