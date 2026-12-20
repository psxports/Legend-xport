#ifndef PROJECTILES_H
#define PROJECTILES_H

#include "psx.h"
#include "collision.h"
#include "models.h"
#include "objects.h"

void projectiles_update_mesh(OBJECT *node);
void projectiles_update_falling_rock(OBJECT *node);
void projectiles_update_falling_assembly(OBJECT *node);
uint32 projectiles_spawn_falling_rock(MESH *model, uint64 owner);
uint32 projectiles_spawn_homing(const uint32 *pos, uint32 yaw, uint32 mode, uint32 variant, COLLIDER *src_collider, uint64 owner, uint32 val, uint32 attach_mode);
uint32 projectiles_spawn_ground_burst(const uint32 *pos, uint32 yaw, uint32 kind, uint32 angle, COLLIDER *owner, uint64 target);
uint32 projectiles_spawn_enemy_arc(MESH *origin, uint32 yaw, uint32 flags, COLLIDER *src, uint64 owner, uint32 type);
uint32 projectiles_spawn_flame_jet(MESH *origin, uint32 yaw, uint32 flags, COLLIDER *src, uint64 owner, const uint16 *state);
uint32 projectiles_spawn_falling_assembly(MESH *mesh, uint64 owner);
uint32 projectiles_spawn_mesh(uint32 model, uint32 x, uint32 y, uint32 z, uint32 yaw, uint32 speed, uint32 gravity, COLLIDER *src_collider, uint64 owner, uint32 damage, uint32 strength, uint32 collider_flags, MESH *src_mesh, uint32 timer, uint32 flags);
uint32 projectiles_play_launch(void);
uint32 projectiles_play_magic_launch(void);
uint32 projectiles_play_attack_sound_sequence(void);
uint32 projectiles_spawn_expanding_blast(const uint32 *pos, uint32 yaw, COLLIDER *src, uint64 owner);
uint32 projectiles_spawn_player_arc(MESH *origin, uint32 yaw, uint32 flags, COLLIDER *src, uint64 owner);
uint32 projectiles_spawn_reflecting(const uint32 *pos, uint32 yaw, uint32 mode, uint32 variant, COLLIDER *src_collider, uint64 owner, uint32 flags, uint32 collider_flags);
uint32 projectiles_update_spr_trail(OBJECT *node);
uint32 projectiles_update_homing(OBJECT *node);
void projectiles_update_reflecting(OBJECT *node);
uint32 projectiles_update_expanding_blast(OBJECT *node);
uint32 projectiles_update_ground_burst(OBJECT *node);
uint32 projectiles_spawn_attack_sphere(const uint32 *pos, uint32 radius, uint32 parameter, uint32 flags, uint32 lifetime, COLLIDER *owner, uint64 target);
uint32 projectiles_update_attack_sphere(OBJECT *node);
uint32 projectiles_update_player_arc(OBJECT *node);
uint32 projectiles_update_enemy_arc(OBJECT *node);
uint32 projectiles_update_flame_jet(OBJECT *node);

#endif
