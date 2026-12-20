#ifndef PLAYER_H
#define PLAYER_H

#include "psx.h"
#include "collision.h"
#include "geometry.h"
#include "models.h"

struct OBJECT;

typedef struct PLAYER
{
    GEOMETRY_VECTOR pos;
    GEOMETRY_VERTEX rot;
    SKELETON *skeleton;
    BODY *body;
    COLLIDER *defense, *attack;
    ANIMATION_STATE anim;
    uint32 holding, floor, speed, slide_speed, shadow[4][4];
    GEOMETRY_VERTEX motion, slide;
    FALL_STATE fall;
    uint16 path_region, path_pos, action, buttons, latch, bands, input_timer, combo, uses;
    uint16 surface, flash, fire_timer, protection, voice;
    uint8 score[6];
    uint16 lives, health, heading, hit_strength;
    uint8 portrait, moving, weapon_hit, eliminated;
    uint16 weapon, tile, look_ahead;
    uint8 charges, energy, input_count, inputs[7];
    uint16 state, interaction, attacking, region;
    uint16 opponent, opponent_timer, opponent_health, opponent_max;
    uint8 character, active, vulnerable;
} PLAYER;

extern PLAYER players[2];

void player_equip_weapon(PLAYER *actor, uint32 selector, uint32 uses);
uint32 player_heal(uint32 player_idx, uint32 amount);
uint32 player_award_points(uint32 player, uint32 amount);
uint32 player_get_hands_midpoint(uint32 player);
uint32 player_play_impact_sound(uint32 pitch);
uint32 player_update_specials(void);
void player_draw_special_enemy(struct OBJECT *node);
uint32 player_init(PLAYER *actor, uint32 region, uint32 state);
uint32 player_reset_campaign(void);
uint32 player_update(void);

#endif
