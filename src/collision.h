#ifndef COLLISION_H
#define COLLISION_H

#include "psx.h"
#include "geometry.h"
#include "models.h"

struct ENEMY;

typedef struct BODY
{
    GEOMETRY_VECTOR pos;
    uint32 height, radius;
    uint16 yaw, flags, moved, bearing;
} BODY;

typedef struct COLLIDER
{
    GEOMETRY_VECTOR center;
    uint32 radius, count;
    MESH *parts[20];
    uint8 modes[20];
    uint64 identity, owner;
    uint32 mask, damage, references;
    uint16 heading, attacker, player, hits_players, flags, check, strength, contact;
} COLLIDER;

typedef struct FALL_STATE
{
    uint32 vel;
    uint16 gravity, landed;
} FALL_STATE;

typedef struct PROXIMITY
{
    GEOMETRY_VECTOR pos;
    sint32 distance[2];
    uint16 nearest;
} PROXIMITY;

typedef struct GRAB_TARGET
{
    struct ENEMY *enemy;
    PROXIMITY proximity;
} GRAB_TARGET;

typedef struct TARGETS
{
    PROXIMITY objects[8];
    uint16 sectors[3], bearing;
    uint32 approach[3];
    sint32 distance;
    uint16 count, prev_count, player, heading;
    GRAB_TARGET front[2], back[2];
} TARGETS;

extern COLLIDER *defenses[128];

extern uint16 defense_count;

extern TARGETS object_targets;

void collision_release_contact_storage(void *storage);
BODY *collision_create_body(void);
void collision_reset_bodies(void);
uint32 collision_register_body(BODY *body);
void collision_separate_bodies(void);
COLLIDER *collision_create_collider(void);
uint32 collision_add_col_mesh(COLLIDER *col, MESH *mesh, uint32 mode);
void collision_reset_colliders(void);
uint32 collision_register_attack(COLLIDER *col);
uint32 collision_register_defense(COLLIDER *col);
uint32 collision_measure_spatial_distance(uint32 dx, uint32 dy, uint32 dz);
uint32 collision_update_col_bounds(COLLIDER *col);
uint32 collision_resolve_hits(void);
COLLIDER *collision_retain_collider(COLLIDER *col);
void collision_release_collider(COLLIDER *col);
void collision_begin_target_frame(void);
void collision_measure_player_distances(const uint32 *pos, PROXIMITY *rec);
void collision_add_object_target(const PROXIMITY *rec);
void collision_aim_at_nearest_object(const uint32 *pos, uint32 *target);
void collision_select_front_target(struct ENEMY *enemy, const PROXIMITY *rec, uint16 idx);
void collision_select_back_target(struct ENEMY *enemy, const PROXIMITY *rec, uint16 idx);
uint32 collision_apply_actor_gravity(FALL_STATE *motion, uint32 *point, uint32 floor, uint32 effects);
uint32 collision_apply_gravity(FALL_STATE *state, uint32 *pos, uint32 floor_height, uint32 effects);
uint32 collision_apply_slow_gravity(FALL_STATE *motion, uint32 *point, uint32 floor, uint32 effects);

uint64 collision_identity(void);
void collision_restore_identity(uint64 value);
#endif
