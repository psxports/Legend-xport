#ifndef EFFECTS_H
#define EFFECTS_H

#include "psx.h"
#include "collision.h"
#include "enemy.h"
#include "models.h"
#include "objects.h"

uint32 effects_spawn_shake_emitter(uint32 first_region, uint32 last_region);
uint32 effects_update_shake_emitter(OBJECT *node);
uint32 effects_spawn_flame_spr(uint32 x, uint32 y, uint32 z, uint32 variant, uint32 x_scale, uint32 y_scale, uint32 timer, uint32 first_region, uint32 last_region);
uint32 effects_update_flame_spr(OBJECT *node);
uint32 effects_spawn_player_indicator(uint32 player);
uint32 effects_update_player_indicator(OBJECT *node);
uint32 effects_update_spinning_spr(OBJECT *node);
void effects_update_stage_shake(void);
void effects_spawn_spr_fragment(const uint32 *pos, uint32 kind);
uint32 effects_spawn_slot(ENEMY *image, uint32 slot, uint32 bone, uint32 xscale, uint32 yscale, uint32 zscale);
uint32 effects_spawn_hud_particle(uint32 x, uint32 y, uint32 z, uint32 kind, uint32 glyph, uint32 r, uint32 g, uint32 b);
uint32 effects_spawn_sized_particle(const uint32 *pos, const uint32 *vel, uint32 size1, uint32 size2, uint32 type);
uint32 effects_add_radar_marker(const uint32 *pos, uint32 kind);
uint32 effects_spawn_light_spr(const uint32 *pos, uint32 kind, uint32 angle, uint32 color);
uint32 effects_spawn_colored_particle(const uint32 *pos, const uint32 *vel, uint32 size, uint32 count, uint32 r, uint32 g, uint32 b);
uint32 effects_start_special_camera(const uint32 *origin, const uint32 *target, uint32 x, uint32 y, uint32 z, uint32 look_x, uint32 look_y, uint32 look_z, uint32 angle);
uint32 effects_spawn_jumping_spr(const uint32 *pos);
uint32 effects_mark_distance_bands(const PROXIMITY *rec);
void effects_update_light_spr(OBJECT *node);
uint32 effects_request_scr_shake(uint32 effect);
uint32 effects_spawn_impact_dust(MESH *mesh, uint32 flags);
void effects_spawn_hit_spark(const uint32 *pos);
uint32 effects_update_hit_spark(OBJECT *node);
uint32 effects_spawn_particle_cloud(const uint32 *pos, uint32 vertical_vel, uint32 period, uint32 scale, uint32 kind, uint32 r, uint32 g, uint32 b);
uint32 effects_update_particle_cloud(OBJECT *node);
uint32 effects_update_hud_particle(OBJECT *node);
uint32 effects_update_spr_fragment(OBJECT *node);
uint32 effects_update_slot(OBJECT *node);
uint32 effects_spawn_respawn_bursts(const uint32 *pos, COLLIDER *owner, uint64 target);
uint32 effects_update_respawn_bursts(OBJECT *node);
uint32 effects_update_proj_quad(OBJECT *node);
uint32 effects_update_swaying_spr(OBJECT *node);
uint32 effects_spawn_falling_spr_emitter(uint32 first_region, uint32 last_region);
uint32 effects_update_falling_spr_emitter(OBJECT *node);
uint32 effects_draw_colored_billboard(const uint32 *pos, uint32 tex, uint32 scale, uint32 semitransparency, uint32 r, uint32 g, uint32 b);
uint32 effects_update_spr_particle(OBJECT *node);
uint32 effects_spawn_spr_particle(const uint32 *pos, const uint32 *vel, uint32 tex, uint32 frame_count);
uint32 effects_update_particle_emitter(OBJECT *node);
void effects_update_debris(OBJECT *node);
void effects_shatter_mesh(MESH *mesh, uint32 step);
void effects_burst_breakable(MESH *mesh);
uint32 effects_spawn_debris(const uint32 *pos, uint32 image, uint32 angle, uint32 renderer, uint32 lifetime, uint32 speed);
uint32 effects_play_scatter_sound(void);
uint32 effects_update_face_fragment(OBJECT *node);

#endif
