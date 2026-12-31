#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include "psx.h"

typedef struct PLAYER_REWARDS
{
    uint32 gold, stars;
    uint16 shield_frames;
    uint8 high_score_state;
} PLAYER_REWARDS;

typedef struct GAME_PROGRESS
{
    uint16 stage;
    uint16 exit_reason;
    uint16 time_left, timer_ticks, weapon_timer;
    uint16 final_blow_player;
    uint16 override_strength;
    PLAYER_REWARDS rewards[2];
} GAME_PROGRESS;

extern GAME_PROGRESS game_progress;

uint8 campaign_get_stage_label(uint32 stage, uint8 *chapter, uint8 *part);
void campaign_reset_overlay_selection(void);
uint32 campaign_select_overlay(uint32 idx);
uint32 campaign_select_stage_overlay(void);
void campaign_begin_stage(uint32 stage);
uint32 campaign_advance_stage(void);
uint32 campaign_play_ending(void);
uint32 campaign_play_game_over(void);
uint32 campaign_save_music(void);
uint32 campaign_restore_music(void);
uint32 campaign_run(void);
uint32 campaign_initialize_stage(uint32 first_region);
uint32 campaign_run_action_stage(void);
uint32 campaign_update_stage_exit(void);
void campaign_update_stage_totals(void);
void campaign_clear_retained_texs(void);
uint32 campaign_release_players(void);
uint32 campaign_release_stage(void);
uint32 campaign_build_common_col_spheres(void);
uint32 campaign_load_common_models(void);
uint32 campaign_load_actor_bank11(void);
uint32 campaign_load_actor_banks5_and_6(void);
uint32 campaign_load_actor_bank13(void);
uint32 campaign_load_actor_bank7(void);
uint32 campaign_load_actor_bank8(void);
uint32 campaign_load_actor_bank9(void);
uint32 campaign_load_stage2_bank26(void);
uint32 campaign_load_stage6_bank26(void);
uint32 campaign_load_actor_bank3(void);
uint32 campaign_load_actor_bank4(void);

#endif
