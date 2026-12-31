#ifndef OBJECTS_H
#define OBJECTS_H

#include "psx.h"
#include "collision.h"
#include "enemy.h"
#include "geometry.h"
#include "models.h"
#include "player.h"

typedef struct PARTICLE
{
    GEOMETRY_VECTOR pos, vel;
    uint16 frame, timer, period, scale, color[3], variant;
    sint16 offsets[8][3];
} PARTICLE;

typedef struct PROJECTED_QUAD
{
    GEOMETRY_VECTOR pos;
    GEOMETRY_VERTEX corners[4];
    uint16 lifetime;
} PROJECTED_QUAD;

typedef struct REGION_TIMER
{
    uint16 first, last, timer;
} REGION_TIMER;

typedef struct FALLING_SPRITE
{
    GEOMETRY_VECTOR pos;
    GEOMETRY_VERTEX rot;
    uint32 floor;
    uint16 *counter;
    uint16 step, dir;
} FALLING_SPRITE;

typedef struct LIGHT_SPRITE
{
    GEOMETRY_VECTOR pos;
    uint16 frame, remaining, tick, period, scale, shade, blend, flip, lit, color[3];
} LIGHT_SPRITE;

typedef struct SPRITE_TRAIL
{
    GEOMETRY_VECTOR pos;
    uint16 spr, blend, fade, flip, color[3];
} SPRITE_TRAIL;

typedef struct REGION_SOUND
{
    uint16 first, last, active, channel, sample, pitch, volume, period, tick;
} REGION_SOUND;

typedef struct SPRITE_SEQUENCE
{
    GEOMETRY_VECTOR pos;
    uint16 frame, tick, period, scale, tex;
} SPRITE_SEQUENCE;

typedef struct PLAYER_INDICATOR
{
    uint16 player, remaining;
} PLAYER_INDICATOR;

typedef struct FLARE
{
    uint16 initial, point, tick;
} FLARE;

typedef struct OBJECT
{
    struct OBJECT *prev, *next;
    uint32 kind;
    COLLIDER *src;
    MESH *origin;

    union
    {
        PARTICLE particle;
        ENEMY enemy;
        ATTACHMENT model_slot;

        struct
        {
            MESH *mesh;
            GEOMETRY_VECTOR pos;
            uint32 phase, roll_phase, depth_bias;
            uint16 mode, first, last;
        } floating;

        struct
        {
            GEOMETRY_VERTEX corners[4];
            GEOMETRY_VECTOR center;
            uint16 first, last, phase, drops, height[4], vel[4], countdown;
        } water;

        struct
        {
            GEOMETRY_VECTOR pos;
            uint32 vel;
            uint16 frame, *counter;
        } drop_spr;

        struct
        {
            GEOMETRY_VECTOR pos;
            uint16 timer, first, last, variant, phase, xscale, yscale;
        } flame;

        struct
        {
            uint16 region, scr_y, angle;
        } glow;

        struct
        {
            GEOMETRY_VECTOR pos, target;
            uint32 kind, floor;
            FALL_STATE fall;
            uint16 rot[3], region;
            MODEL_FACE face;
            GEOMETRY_VERTEX vertices[4], normals[4];
        } shard;

        struct
        {
            MESH *mesh, *child;
            SKELETON *skeleton;
            ANIMATION_STATE anim;
            BODY *body;
            COLLIDER *attack, *defense;
            FALL_STATE fall;
            GEOMETRY_VECTOR target;
            uint32 shadow[4][4], floor;
            uint16 region, state, carrier, heading, speed, reward, kind, initial_speed, tick;
        } prop;

        struct
        {
            MESH *mesh;
            COLLIDER *col;
            FALL_STATE fall;
            uint32 shadow[4][4], floor;
            GEOMETRY_VECTOR vel;
            uint16 region, reflected, damage, strength, yaw, timer, flags;
        } shot;

        struct
        {
            MESH *mesh;
            FALL_STATE fall;
            uint32 shadow[4][4], floor;
            GEOMETRY_VECTOR target;
            uint16 region, landed, timer, kind, count;
        } pickup;

        struct
        {
            MESH *mesh;
            COLLIDER *col;
            uint32 floor;
            GEOMETRY_VECTOR vel, target;
            uint16 region, arrived, reward, player;
        } gallery;

        struct
        {
            uint16 kind, count, interval, tick, first, last;
        } wave;

        struct
        {
            MESH *first, *second;
            uint32 growth;
            uint16 tick, damage;
            uint64 owner;
        } blast;

        struct
        {
            const uint16 *state;
            GEOMETRY_VECTOR step, target, end;
            uint64 owner;
            uint16 count, heading, age, damage, vertical, voice;
        } arc;

        struct
        {
            MESH *mesh;
            COLLIDER *col;
            BODY *contact;
            FALL_STATE fall;
            uint32 shadow[4][4], floor, phase, vel;
            uint16 region, timer, state, dir;
        } trap;

        struct
        {
            MESH *root, *mesh, *child;
            COLLIDER *col;
            FALL_STATE fall;
            uint32 shadow[4][4], floor;
            uint16 angles[3], region, active, offset, voice, trail;
        } drop;

        struct
        {
            GEOMETRY_VECTOR pos, target;
            uint32 shadow[4][4], floor;
            FALL_STATE fall;
            uint16 region, offset, state, tick, delay, spr;
        } walker;

        struct
        {
            MESH *mesh;
            FALL_STATE fall;
            uint32 floor;
            uint16 region, angle, renderer, lifetime, speed;
        } debris;

        struct
        {
            BODY *body;
            GEOMETRY_VECTOR pos;
        } fixed_body;

        struct
        {
            GEOMETRY_VECTOR pos, vel;
            uint32 vertical, floor;
            uint16 tex;
        } fragment;

        struct
        {
            MESH *mesh;
            MODEL_RESOURCE model;
            COLLIDER *col;
            GEOMETRY_VECTOR target;
            uint32 floor, duration, damage;
            uint16 pitch, yaw, roll, speed, vertical, remaining, mode, variant, tick, reflect, voice;
        } magic;

        struct
        {
            GEOMETRY_VECTOR pos;
            uint64 owner;
            uint16 yaw, remaining, tick, damage;
        } burst;

        struct
        {
            GEOMETRY_VECTOR pos, vel;
            uint32 vertical_vel, shade;
        } spark;

        FLARE flare;
        REGION_TIMER region;
        PROJECTED_QUAD quad;
        FALLING_SPRITE falling;
        LIGHT_SPRITE light_spr;
        SPRITE_TRAIL spr_trail;
        REGION_SOUND sound;
        SPRITE_SEQUENCE sequence;
        PLAYER_INDICATOR indicator;
    };
} OBJECT;

typedef struct PICKUP_DEFINITION
{
    uint16 airborne, landed;
    sint16 size, yaw;
} PICKUP_DEFINITION;

void objects_init(void);
OBJECT *objects_allocate(void);
uint32 objects_recycle(OBJECT *object);
void objects_update(void);
void objects_release(void);
void objects_update_special_enemies(void);
void objects_release_breakable(OBJECT *node);
void objects_release_hinged_prop(OBJECT *node);
void objects_release_rolling_trap(OBJECT *node);
void objects_release_debris(OBJECT *node);
void objects_release_dropping_trap(OBJECT *node);
void objects_release_mesh_projectile(OBJECT *node);
void objects_release_slot(OBJECT *node);
void objects_release_gallery_shot(OBJECT *node);
void objects_release_gallery_reward(OBJECT *node);
void objects_release_bouncing_target(OBJECT *node);
uint32 objects_release_attack_sphere(OBJECT *node);
void objects_release_expanding_blast(OBJECT *node);
void objects_release_falling_trap(OBJECT *node);
void objects_release_oscillating_obstacle(OBJECT *node);
void objects_release_falling_assembly(OBJECT *node);
void objects_release_running_target(OBJECT *node);
uint32 objects_release_magic_projectile(OBJECT *node);
uint32 objects_move_forward(uint32 *pos, uint32 angle, uint32 speed);
uint32 objects_mark_carry_range(const uint32 *pos, const PROXIMITY *proximity, uint32 range);
uint32 objects_find_carrier(const uint32 *pos, const PROXIMITY *proximity, uint32 range);
uint32 objects_play_break_sound(uint32 pitch);
void objects_grant_pickup(PLAYER *actor, uint32 player, uint32 kind, uint32 count);
uint32 objects_is_outside_region_range(uint32 region, uint32 threshold, uint32 fallback);
const PICKUP_DEFINITION *objects_get_pickup_definition(uint16 kind);
uint32 objects_spawn_pickup(const uint32 *pos, const uint32 *target, uint32 model, uint32 count);

OBJECT *objects_first(void);
OBJECT *objects_staging(void);
void objects_install(uint32 count);
#endif
