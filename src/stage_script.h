#ifndef STAGE_SCRIPT_H
#define STAGE_SCRIPT_H

#include "psx.h"

typedef struct STAGE_EVENTS
{
    uint16 enemy_scale;
    uint16 timer_running;
    uint16 controls_enabled;
    uint16 show_results;
    uint16 score_phase;
    uint16 gallery_message;
    uint16 gallery_frames;
    uint16 color_mask;
    uint16 angle_mask;
    uint16 wind_mode;
    uint16 fog_distance;
    uint16 brightness_step;
    uint16 hud_effect_y;
    uint16 draw_extra_layer;
    uint16 particle_step;
    uint16 pal_pending;
    uint16 game_over_tick, exiting, brightness;
    uint8 sky_height[256];
    uint8 rain_sample, wind_sample, ambient_samples[4], region_samples[4];
    uint16 weather_voice, wind_tick, wind_interval, wind_scroll, drift_intensity, hint_delay;
    uint16 hint_frame, wind_speed, wind_step, morph[2];
    uint32 morph_height[2];
    uint16 special_active, special_pending, special_player, special_kind, special_tick;
    uint16 special_voice, saved_cd_volume, impact_delay, boss_health, boss_max;
    uint8 slow_disp, player_protected, boss_kind, boss_visible;
    uint16 boss_phase;
    uint16 active_targets;
    uint16 boundary_size;
    uint16 delay;
    uint16 first_region;
    uint16 last_region;
    uint16 prev_first;
    uint16 prev_last;
    uint16 sky_bands;
    uint16 particle_frame;
    uint16 particle_duration;
    uint16 player_mode;
    uint32 cull_threshold;
    uint32 sky_scale;
    uint32 target_sky_scale;
} STAGE_EVENTS;

extern STAGE_EVENTS stage_events;

void stage_script_begin(uint32 scene);
void stage_script_run(void);

uint32 stage_script_position(void);
sint32 stage_script_seek(uint32 index);
#endif
