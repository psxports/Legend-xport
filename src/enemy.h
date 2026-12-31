#ifndef ENEMY_H
#define ENEMY_H

#include "psx.h"
#include "collision.h"
#include "geometry.h"
#include "models.h"

struct OBJECT;
struct PLAYER;

typedef struct ATTACHMENT
{
    SKELETON *skeleton;
    ANIMATION_STATE anim;
    uint32 requested, offset[3];
} ATTACHMENT;

typedef struct ENEMY_ACTION
{
    uint16 action, clip;
} ENEMY_ACTION;

typedef struct ENEMY_BEHAVIOR
{
    uint16 flags;
    sint16 approach_speed, run_speed, range;
    uint16 preferred;
    sint16 distance[6];
    uint16 delay[6];
} ENEMY_BEHAVIOR;

typedef struct ENEMY
{
    SKELETON *skeleton;
    ATTACHMENT *model_slot;
    BODY *body;
    COLLIDER *defense, *attack;
    GEOMETRY_VECTOR dst;
    const ENEMY_ACTION *actions;
    const ENEMY_BEHAVIOR *behavior;
    struct PLAYER *holder, *target;
    GEOMETRY_VERTEX motion, slide;
    uint32 speed, slide_speed;
    FALL_STATE fall;
    ANIMATION_STATE anim;
    uint32 shadow[4][4], floor;
    uint16 region, state, action, visibility, timer, kind, health, max_health;
    uint16 flash, choice, pressure, camera_range, fire_timer, hit_strength, slot, held_ticks;
    uint8 detached, retreats;
    uint16 detach_speed;
    uint8 stump;
} ENEMY;

typedef struct SPAWN_OFFSET
{
    uint16 x, y, z;
} SPAWN_OFFSET;

typedef struct ENEMY_REQUEST
{
    uint16 slot, region, pos, kind, strength;
    SPAWN_OFFSET offset;
} ENEMY_REQUEST;

typedef struct ENEMY_QUEUE
{
    GEOMETRY_VECTOR boss_pos;
    SPAWN_OFFSET offset;
    ENEMY_REQUEST pending[16];
    uint8 occupied[16];
} ENEMY_QUEUE;

extern ENEMY_QUEUE enemy_queue;

uint32 enemy_turn_to_target(ENEMY *actor, const PROXIMITY *rec, uint32 turn);
uint32 enemy_set_state(ENEMY *actor, uint32 state);
uint32 enemy_play_taunt(uint32 actor);
uint32 enemy_release(struct OBJECT *node);
uint32 enemy_spawn(uint32 x, uint32 z, uint32 kind, uint32 strength, uint32 slot);
uint32 enemy_retry_spawn(void);
void enemy_update(struct OBJECT *node);

sint32 enemy_bind_config(ENEMY *actor);
#endif
