#ifndef AUDIO_H
#define AUDIO_H

#include "psx.h"
#include "objects.h"

typedef struct ACTOR_SOUND
{
    uint16 sample, pitch;
} ACTOR_SOUND;

typedef struct MUSIC_STATE
{
    uint16 track_count, track, repeats, saved_track, saved_repeats;
    uint8 playing;
} MUSIC_STATE;

typedef struct AUDIO_FADE
{
    uint32 master, music;
    uint16 master_step, music_step;
} AUDIO_FADE;

extern ACTOR_SOUND actor_sounds[32][16];

extern MUSIC_STATE music;

extern uint32 sound_pan;

extern AUDIO_FADE audio_fade;

extern uint16 stage_sound_bank;

void audio_reset_sample_loops(uint32 start, uint32 count);
uint32 audio_load_sound_bank(uint32 res, uint32 slot, uint32 count);
uint32 audio_pause_voices(void);
uint32 audio_resume_voices(void);
uint32 audio_reset_sound_queue(void);
uint32 audio_free_samples(void);
uint32 audio_set_sample_loop(uint32 sample_idx, uint32 sample_offset);
uint32 audio_flush_sound_queue(uint32 delay_ticks);
uint32 audio_queue_sound(uint32 kind, uint32 channel, uint32 sample, uint32 pitch, uint32 volume, uint32 pan);
uint32 audio_find_sound_voice(void);
uint32 audio_free_stage_samples(void);
uint32 audio_reserve_sound_voice(void);
void audio_release_sound_voice(uint32 channel);
uint32 audio_init(void);
uint32 audio_set_fade(uint32 music, uint32 music_step, uint32 master, uint32 master_step);
uint32 audio_advance_fade(uint32 wait);
uint32 audio_apply_volume(void);
uint32 audio_stop_all_voices(void);
uint32 audio_load_common_sounds(void);
uint32 audio_reset_music_mix(void);
void audio_play_music(uint32 track_argument, uint32 volume_argument, uint32 repeats);
uint32 audio_pause_music(void);
uint32 audio_resume_music(void);
void audio_update_music(void);
uint32 audio_spawn_ambient_sound(uint32 first_region, uint32 last_region, uint32 sample, uint32 pitch, uint32 volume);
uint32 audio_update_ambient_sound(OBJECT *node);
uint32 audio_spawn_region_sound(uint32 first_region, uint32 last_region, uint32 sample, uint32 pitch, uint32 volume, uint32 period);
uint32 audio_update_region_sound(OBJECT *node);
void audio_reset_actor_sounds(uint16 bank, uint16 pitch);
uint32 audio_play_actor_sound(uint16 bank, uint16 choice);
uint32 audio_play_enemy_hurt(uint32 actor);
uint32 audio_play_enemy_idle(uint32 actor);
uint32 audio_play_enemy_death(uint32 actor);
uint32 audio_play_enemy_ready(uint32 actor);
uint32 audio_play_enemy_windup(uint32 actor);
uint32 audio_play_block_sound(void);
uint32 audio_update_sound_pan(uint32 x, uint32 z);
uint32 audio_set_sound_distance(uint32 src_x, uint32 src_z);
uint32 audio_attenuate_volume(uint32 volume);

#endif
