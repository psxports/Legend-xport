#include "audio.h"
#include "archive.h"
#include "camera.h"
#include "controls.h"
#include "devices.h"
#include "display.h"
#include "enemy.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "objects.h"
#include "stage_script.h"
#include "startup.h"

#include "psx_spu.h"
#include <stdlib.h>
#include <string.h>

static uint32 audio_delay_voice(void);
static uint32 audio_set_voice_pan(uint32 volume, uint32 pan);
static void audio_free_sample(uint32 sample_idx);
static uint32 audio_set_scaled_sound_distance(uint32 x, uint32 z, uint32 camera_x, uint32 camera_z);

MUSIC_STATE music;
uint32 sound_pan;
static uint32 sound_distance;

typedef struct SOUND_COMMAND
{
    uint16 kind, channel, sample, pitch, volume, pan;
} SOUND_COMMAND;

typedef struct SOUND_SAMPLE
{
    uint32 address, loop;
} SOUND_SAMPLE;

uint32 _SpuInit(uint32 mode);

static uint32 heap_records[81][2];
AUDIO_FADE audio_fade;
uint16 stage_sound_bank;
static SOUND_SAMPLE samples[80];
static SOUND_COMMAND commands[24];
static uint8 reserved[24];
static uint16 command_cursor, voice_cursor;
static SpuVoiceAttr attrib;
static SpuVolume paused_volume[24];

void audio_reset_sample_loops(uint32 start, uint32 count)
{
    FUNCTION_MARKER(0x800447B0, "SLES_007.30");
    for (uint32 i = (uint16)start; i < (uint32)(uint16)start + (uint16)count && i < 80; ++i)
    {
        samples[i].loop = 0xFFFFFFFF;
    }
    if (start == 66 && count == 80)
    {
        /* the stage reset also covers light colors and part of the spawn queue */
        for (uint32 i = 0; i < 3; ++i)
        {
            for (uint32 channel = 0; channel < 3; ++channel)
            {
                lighting.target[i].color[channel] = 0xFFFF;
            }
        }
        for (uint32 i = 0; i < 13; ++i)
        {
            memset(&enemy_queue.pending[i], 0xFF, sizeof(ENEMY_REQUEST));
        }
        enemy_queue.pending[13].slot = 0xFFFF;
        enemy_queue.pending[13].region = 0xFFFF;
        enemy_queue.pending[13].pos = 0xFFFF;
    }
}

uint32 audio_load_sound_bank(uint32 res, uint32 slot, uint32 count)
{
    FUNCTION_MARKER(0x80044528, "SLES_007.30");
    uint32 size = archive_get_res_size(res);
    uint32 result = archive_prepare_whole_res((uint16)res);
    if ((sint32)result < 0)
        return result;
    uint8 *data = archive_read_whole_res();
    uint32 offset = 0;
    for (uint32 i = 0; i < (uint16)count; ++i)
    {
        uint32 bytes;
        if (size - offset < 48 || (uint16)slot >= 80)
            abort();
        memcpy(&bytes, data + offset + 12, sizeof(bytes));
        if (bytes > size - offset - 48)
            abort();
        uint8 *src = data + offset + 48;
        SOUND_SAMPLE *sample = &samples[(uint16)slot];
        offset += 48 + bytes;
        uint32 allocation = SpuMalloc(bytes);
        if (sample->loop != 0xFFFFFFFF)
        {
            for (uint32 block = 0; block < bytes >> 4; ++block)
            {
                src[16 * block + 1] |= 2;
            }
            sample->loop += allocation;
        }
        if (allocation)
        {
            sample->address = allocation;
            SpuSetTransferStartAddr(allocation);
            SpuWrite(src, bytes);
            while (!SpuIsTransferCompleted(0))
            {
            }
        }
        ++slot;
    }
    return archive_release_whole_res();
}

uint32 audio_set_voice_pair_volume(uint16 first, uint16 second)
{
    uint16 volume0, volume1;
    FUNCTION_MARKER(0x800453A8, "SLES_007.30");
    volume0 = first << 6;
    volume1 = second << 6;
    attrib.mask = 3;
    attrib.voice = 64;
    attrib.volume.left = volume0;
    attrib.volume.right = volume0;
    SpuSetVoiceAttr(&attrib);
    audio_delay_voice();
    attrib.mask = 3;
    attrib.voice = 128;
    attrib.volume.left = volume1;
    attrib.volume.right = volume1;
    SpuSetVoiceAttr(&attrib);
    return audio_delay_voice();
}

uint32 audio_pause_voices(void)
{
    FUNCTION_MARKER(0x80045208, "SLES_007.30");
    uint32 i;
    volatile uint32 delay;
    for (i = 0; i < 24; ++i)
    {
        attrib.mask = 3;
        attrib.voice = 1u << i;
        SpuGetVoiceAttr(&attrib);
        for (delay = 1; delay <= 500u; ++delay)
        {
        }
        paused_volume[i].left = attrib.volume.left;
        paused_volume[i].right = attrib.volume.right;
        attrib.mask = 3;
        attrib.voice = 1u << i;
        attrib.volume.left = 0;
        attrib.volume.right = 0;
        SpuSetVoiceAttr(&attrib);
        for (delay = 1; delay <= 500u; ++delay)
        {
        }
    }
    return i < 24;
}

uint32 audio_resume_voices(void)
{
    FUNCTION_MARKER(0x800452F4, "SLES_007.30");
    uint32 i;
    volatile uint32 delay;
    for (i = 0; i < 24; ++i)
    {
        attrib.mask = 3;
        attrib.voice = 1u << i;
        attrib.volume.left = paused_volume[i].left;
        attrib.volume.right = paused_volume[i].right;
        SpuSetVoiceAttr(&attrib);
        for (delay = 1; delay <= 500u; ++delay)
        {
        }
    }
    return i < 24;
}

static uint32 audio_delay_voice(void)
{
    FUNCTION_MARKER(0x80044A40, "SLES_007.30");
    uint32 count = 1;
    while (count < 50)
    {
        ++count;
    }
    return 0;
}

uint32 audio_reset_sound_queue(void)
{
    FUNCTION_MARKER(0x80044800, "SLES_007.30");
    uint32 idx = 0;
    do
    {
        uint32 slot = (uint16)idx++;
        reserved[slot] = 0;
        commands[slot].kind = 0;
    } while ((uint16)idx < 24);
    reserved[0] = 1;
    reserved[1] = 1;
    command_cursor = (uint16)0;
    voice_cursor = (uint16)0;
    return 1;
}

uint32 audio_free_samples(void)
{
    FUNCTION_MARKER(0x800446EC, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 80; ++i)
    {
        audio_free_sample(i);
    }
    stage_sound_bank = 0xFFFF;
    return 0xFFFFFFFF;
}

uint32 audio_set_sample_loop(uint32 sample_idx, uint32 sample_offset)
{
    FUNCTION_MARKER(0x8004477C, "SLES_007.30");
    uint32 result = (uint32)(((uint64)(sample_offset >> 2) * 0x24924925) >> 32) << 4;
    samples[(uint16)sample_idx].loop = result;
    return result;
}

uint32 audio_flush_sound_queue(uint32 delay_ticks)
{
    FUNCTION_MARKER(0x80044A5C, "SLES_007.30");
    uint32 i;
    delay_ticks = (uint16)delay_ticks;
    for (i = 0; i < 24; ++i)
    {
        SOUND_COMMAND *entry = &commands[i];
        uint32 kind = entry->kind, voice;
        if (kind < 1 || kind > 4)
            continue;
        voice = 1u << (entry->channel & 31u);
        if (kind == 1)
        {
            uint32 idx = entry->sample;
            if (idx >= 80)
                abort();
            attrib.mask = 65683;
            attrib.voice = voice;
            attrib.pitch = entry->pitch;
            attrib.addr = samples[idx].address;
            attrib.loop_addr = samples[idx].loop;
            audio_set_voice_pan(entry->volume, entry->pan);
            SpuSetVoiceAttr(&attrib);
            SpuSetKey(1, attrib.voice);
        }
        else if (kind == 2)
        {
            attrib.mask = 3;
            attrib.voice = voice;
            audio_set_voice_pan(entry->volume, entry->pan);
            SpuSetVoiceAttr(&attrib);
        }
        else if (kind == 3)
        {
            attrib.mask = 16;
            attrib.voice = voice;
            attrib.pitch = entry->pitch;
            SpuSetVoiceAttr(&attrib);
        }
        else
            SpuSetKey(0, voice);
        if (delay_ticks)
        {
            uint32 delay;
            for (delay = 0; delay < delay_ticks; ++delay)
            {
                audio_delay_voice();
            }
        }
        entry->kind = 0;
    }
    return 0;
}

uint32 audio_queue_sound(uint32 kind, uint32 channel, uint32 sample, uint32 pitch, uint32 volume, uint32 pan)
{
    FUNCTION_MARKER(0x8004486C, "SLES_007.30");
    uint32 idx;
    if (!(uint16)volume && (uint16)kind == 1)
        return 1;
    idx = command_cursor;
    command_cursor = (uint16)(idx + 1);
    SOUND_COMMAND *dst = &commands[idx];
    if (command_cursor == 24)
        command_cursor = (uint16)0;
    dst->kind = (uint16)kind;
    dst->channel = (uint16)channel;
    dst->sample = (uint16)sample;
    dst->pitch = (uint16)pitch;
    dst->volume = (uint16)volume;
    dst->pan = (uint16)pan;
    return 24;
}

static uint32 audio_set_voice_pan(uint32 volume, uint32 pan)
{
    FUNCTION_MARKER(0x800449B8, "SLES_007.30");
    uint32 product = volume * game_options.effects_volume;
    sint32 adjusted;
    uint32 result;
    sint32 left, right;
    adjusted = product + ((sint32)product < 0 ? 255 : 0);
    left = right = adjusted >> 8;
    if ((sint32)pan < 512)
    {
        product = right * pan;
        right = (sint32)(product + ((sint32)product < 0 ? 511 : 0)) >> 9;
    }
    result = 1023;
    if ((sint32)pan >= 513)
    {
        product = left * (1023 - pan);
        result = product + ((sint32)product < 0 ? 511 : 0);
        left = (sint32)result >> 9;
    }
    attrib.volume.left = (sint16)left;
    attrib.volume.right = (sint16)right;
    return result;
}

uint32 audio_find_sound_voice(void)
{
    FUNCTION_MARKER(0x800448F4, "SLES_007.30");
    uint32 attempts = 0, idx;
    do
    {
        voice_cursor = (uint16)(voice_cursor + 1);
        if (voice_cursor == 24)
            voice_cursor = (uint16)0;
        idx = voice_cursor;
        if (!reserved[idx])
            break;
        ++attempts;
    } while ((uint16)attempts != 32);
    return idx;
}

static void audio_free_sample(uint32 sample_idx)
{
    FUNCTION_MARKER(0x8004469C, "SLES_007.30");
    SOUND_SAMPLE *sample = &samples[(uint16)sample_idx];
    uint32 allocation = sample->address;
    if (allocation)
    {
        SpuFree(allocation);
        sample->address = 0;
    }
}

uint32 audio_free_stage_samples(void)
{
    FUNCTION_MARKER(0x80044734, "SLES_007.30");
    uint32 i;
    for (i = 66; i < 80; ++i)
    {
        audio_free_sample(i);
    }
    stage_sound_bank = 0xFFFF;
    return 0xFFFFFFFF;
}

uint32 audio_reserve_sound_voice(void)
{
    FUNCTION_MARKER(0x8004496C, "SLES_007.30");
    uint32 idx = (uint16)audio_find_sound_voice();
    reserved[idx] = 1;
    return idx;
}

void audio_release_sound_voice(uint32 channel)
{
    FUNCTION_MARKER(0x800449A0, "SLES_007.30");
    if ((uint16)channel >= 24)
        abort();
    reserved[(uint16)channel] = 0;
}

uint32 audio_init(void)
{
    uint32 sample;
    uint32 count;
    FUNCTION_MARKER(0x80045450, "SLES_007.30");
    _SpuInit(0);
    SpuInitMalloc(80, (char *)heap_records);
    game_options.master_volume = 128;
    game_options.cd_volume = 128;
    game_options.effects_volume = 122;
    audio_fade.master = 256;
    audio_fade.music = 256;
    audio_fade.master_step = (uint16)0;
    audio_fade.music_step = 0;
    audio_apply_volume();
    SpuSetTransferMode(0);
    attrib.mask = 0xFF9F;
    attrib.voice = 0xFFFFFF;
    attrib.volume.left = 0x3FFF;
    attrib.volume.right = 0x3FFF;
    attrib.pitch = 0x1000;
    attrib.a_mode = 1;
    attrib.s_mode = 1;
    attrib.volmode.left = 0;
    attrib.volmode.right = 0;
    attrib.r_mode = 3;
    attrib.ar = 0;
    attrib.dr = 0;
    attrib.sr = 0;
    attrib.rr = 0;
    sample = samples[0].address;
    attrib.sl = 15;
    attrib.addr = sample;
    SpuSetVoiceAttr(&attrib);
    count = 0;
    do
    {
        samples[count++].address = 0;
    } while (count < 80);
    stage_sound_bank = 0xFFFF;
    return 0xFFFFFFFF;
}

uint32 audio_set_fade(uint32 music, uint32 music_step, uint32 master, uint32 master_step)
{
    FUNCTION_MARKER(0x800451B8, "SLES_007.30");
    if (music != 0x8000)
        audio_fade.music = music;
    audio_fade.music_step = (uint16)music_step;
    if (master != 0x8000)
        audio_fade.master = master;
    audio_fade.master_step = (uint16)master_step;
    return audio_apply_volume();
}

uint32 audio_advance_fade(uint32 wait)
{
    FUNCTION_MARKER(0x80045048, "SLES_007.30");
    uint32 val, changed, result;
    sint16 delta;
    wait = (uint16)wait;
    do
    {
        changed = 0;
        delta = audio_fade.master_step;
        if (delta)
        {
            val = audio_fade.master + delta;
            audio_fade.master = val;
            changed = 1;
            if ((sint32)val <= 0)
            {
                audio_fade.master = 0;
                audio_fade.master_step = (uint16)0;
            }
            if ((sint32)audio_fade.master >= 256)
            {
                audio_fade.master = 256;
                audio_fade.master_step = (uint16)0;
            }
        }
        delta = audio_fade.music_step;
        if (delta)
        {
            val = audio_fade.music + delta;
            audio_fade.music = val;
            changed = 1;
            if ((sint32)val <= 0)
            {
                audio_fade.music = 0;
                audio_fade.music_step = 0;
            }
            if ((sint32)audio_fade.music >= 256)
            {
                audio_fade.music = 256;
                audio_fade.music_step = 0;
            }
        }
        result = changed;
        if (changed)
            result = audio_apply_volume();
        if (!wait)
            break;
        audio_update_music();
        display_present(wait * DISPLAY_FIELD);
        result = wait;
        if (!audio_fade.music_step && !audio_fade.master_step)
            result = wait = 0;
    } while (result);
    return result;
}

uint32 audio_apply_volume(void)
{
    uint32 cd_scale;
    uint32 cd;
    uint32 volume;
    FUNCTION_MARKER(0x80044FB0, "SLES_007.30");
    cd_scale = audio_fade.music;
    volume = (uint32)((sint32)(game_options.master_volume * audio_fade.master) >> 8) << 6;
    cd = game_options.cd_volume;
    SpuCommonAttr common = {0};
    common.mask = 0xC3;
    common.mvol.left = (sint16)volume;
    common.mvol.right = (sint16)volume;
    volume = (uint32)((sint32)(cd * cd_scale) >> 8) << 7;
    common.cd.volume.left = (sint16)volume;
    common.cd.volume.right = (sint16)volume;
    SpuSetCommonAttr(&common);
    /* Original SpuSetCommonAttr leaves mask & 0x2000 in v0 for mask 0xC3 */
    return 0;
}

void audio_stop_voice_by_idx(uint32 voice)
{
    FUNCTION_MARKER(0x800455B4, "SLES_007.30");
    SpuSetKey(0, 1u << (voice & 31));
}

uint32 audio_stop_all_voices(void)
{
    FUNCTION_MARKER(0x800455DC, "SLES_007.30");
    return spu_set_key(0, 0xFFFFFF);
}

uint32 audio_load_common_sounds(void)
{
    FUNCTION_MARKER(0x80045604, "SLES_007.30");
    audio_reset_sample_loops(0, 80);
    audio_set_sample_loop(57, 0);
    audio_set_sample_loop(29, 0x1F18);
    audio_set_sample_loop(30, 0x2B34);
    audio_load_sound_bank(16, 0, 66);
    stage_events.rain_sample = 0;
    stage_events.ambient_samples[0] = 0;
    stage_events.ambient_samples[1] = 0;
    stage_events.wind_sample = 0;
    stage_events.region_samples[0] = 0;
    stage_events.region_samples[1] = 0;
    stage_events.ambient_samples[2] = 0;
    stage_events.ambient_samples[3] = 0;
    stage_sound_bank = 0xFFFF;
    return 0xFFFFFFFF;
}

uint32 audio_measure_sound_distance(uint32 x, uint32 z)
{
    return audio_set_scaled_sound_distance(x, z, game_camera.pos.ux, game_camera.pos.uz);
}

static uint32 audio_set_music_mix(uint8 *buffer)
{
    FUNCTION_MARKER(0x80063DE0, "SLES_007.30");
    CdMix((CdlATV *)buffer);
    return 1;
}

uint32 audio_reset_music_mix(void)
{
    FUNCTION_MARKER(0x80013FB4, "SLES_007.30");
    uint8 volume[8];
    volume[0] = 0xE6;
    volume[1] = 0;
    volume[2] = 0xE6;
    volume[3] = 0;
    return audio_set_music_mix(volume);
}

void audio_play_music(uint32 track_argument, uint32 volume_argument, uint32 repeats)
{
    FUNCTION_MARKER(0x80013FE8, "SLES_007.30");
    sint32 track = (sint16)track_argument;
    uint8 mode[8] = {1};
    uint8 mix[8] = {230, 0, 230, 0};
    if (track > 0 && track <= (sint16)music.track_count)
    {
        archive_control_cd(14, mode, 0);
        /* The original ignores its volume argument and fixes the CD mix at 230 */
        audio_set_music_mix(mix);
        music.track = track_argument;
        archive_control_cd(CdlPlay, 0, 0);
        music.playing = 1;
        music.repeats = repeats;
    }
}

uint32 audio_pause_music(void)
{
    FUNCTION_MARKER(0x80013F80, "SLES_007.30");
    uint32 result;
    do
    {
        result = archive_control_cd(9, NULL, NULL);
    } while (result == 0);
    music.playing = 0;
    return result;
}

uint32 audio_resume_music(void)
{
    FUNCTION_MARKER(0x80014294, "SLES_007.30");
    while (!archive_control_cd(3, 0, 0))
    {
    }
    music.playing = 1;
    return 1;
}

void audio_update_music(void)
{
    FUNCTION_MARKER(0x800140DC, "SLES_007.30");
    uint32 remaining;
    if (music.playing == 0 || (game_frame.number & 31u) != 31)
        return;
    if (!archive_is_music_finished())
        return;
    remaining = music.repeats;
    if (remaining != 0xFFFF)
        music.repeats = (uint16)(remaining - 1);
    remaining = music.repeats;
    if (remaining != 0)
        audio_play_music(((sint16)music.track), 230, remaining);
    else
        audio_pause_music();
}

uint32 audio_spawn_ambient_sound(uint32 first_region, uint32 last_region, uint32 sample, uint32 pitch, uint32 volume)
{
    FUNCTION_MARKER(0x80027094, "SLES_007.30");
    OBJECT *object = objects_allocate();
    if (object)
    {
        object->kind = 18;
        object->sound.first = first_region;
        object->sound.last = last_region;
        object->sound.active = 0;
        object->sound.sample = sample;
        object->sound.pitch = pitch;
        object->sound.volume = volume;
    }
    return 18;
}

uint32 audio_update_ambient_sound(OBJECT *node)
{
    FUNCTION_MARKER(0x8003681C, "SLES_007.30");
    uint32 region = game_camera.gallery_tile;
    sint32 kind;
    uint32 result;
    uint32 gain = 8;
    sint32 first, last, distance;
    if (region == 0xFFFF)
        return 0xFFFF;
    kind = ground_get_tile(region)->region;
    first = (sint16)node->sound.first;
    if (kind < first)
    {
        distance = first - kind;
        if (distance >= 9)
            distance = 8;
        gain = 8 - distance;
    }
    last = (uint8)node->sound.last;
    if (last < kind)
    {
        distance = kind - last;
        if (distance >= 9)
            distance = 8;
        gain = 8 - distance;
    }
    if (!node->sound.active)
    {
        if (gain)
        {
            node->sound.channel = audio_reserve_sound_voice();
            audio_queue_sound(1, node->sound.channel, node->sound.sample, node->sound.pitch, 1, 512);
            node->sound.active = 1;
        }
        return 1;
    }
    if ((uint32)node->sound.active != 1)
        return 1;
    if (gain)
        return audio_queue_sound(2, node->sound.channel, 0, 0, (gain * node->sound.volume) >> 3 & 0xFFFF, 512);
    audio_release_sound_voice(node->sound.channel);
    audio_queue_sound(4, node->sound.channel, 0, 0, 0, 0);
    result = node->sound.last & 0x400;
    node->sound.active = 0;
    return result ? objects_recycle(node) : result;
}

uint32 audio_spawn_region_sound(uint32 first_region, uint32 last_region, uint32 sample, uint32 pitch, uint32 volume, uint32 period)
{
    FUNCTION_MARKER(0x80027114, "SLES_007.30");
    OBJECT *item = objects_allocate();
    if (item)
    {
        item->kind = 34;
        item->sound.first = first_region;
        item->sound.last = last_region;
        item->sound.active = 0;
        item->sound.sample = sample;
        item->sound.pitch = pitch;
        item->sound.volume = volume;
        item->sound.period = period;
    }
    return 34;
}

uint32 audio_update_region_sound(OBJECT *node)
{
    FUNCTION_MARKER(0x80036AC8, "SLES_007.30");
    uint32 owner = game_camera.gallery_tile, result = 0xFFFF;
    sint32 strength = 8, lower, cur, upper;
    if (owner == 0xFFFF)
        return result;
    lower = (sint16)node->sound.first;
    cur = ground_get_tile(owner)->region;
    if (cur < lower)
    {
        sint32 delta = lower - cur;
        if (delta >= 9)
            delta = 8;
        strength = 8 - delta;
    }
    upper = ((uint8)node->sound.last);
    if (upper < cur)
    {
        sint32 delta = cur - upper;
        if (delta >= 9)
            delta = 8;
        strength = 8 - delta;
    }
    result = 1;
    if ((uint32)node->sound.active == 0 && strength)
    {
        node->sound.channel = audio_reserve_sound_voice();
        node->sound.tick = 0;
        node->sound.active = 1;
    }
    else if ((uint32)node->sound.active == 1)
    {
        if (!strength)
        {
            audio_release_sound_voice(node->sound.channel);
            node->sound.active = 0;
        }
        else
        {
            uint32 limit = node->sound.period, count = (uint16)(node->sound.tick + 1);
            node->sound.tick = count;
            result = count < limit;
            if (!result)
            {
                uint32 volume, random;
                node->sound.tick = 0;
                result = (startup_next_random() & 127) < 65;
                if (!result)
                {
                    volume = (uint16)((sint32)((uint32)strength * node->sound.volume) >> 3);
                    random = startup_next_random();
                    result = audio_queue_sound(1, node->sound.channel, node->sound.sample, (uint16)(node->sound.pitch + (random & 63)), volume, 512);
                }
            }
        }
    }
    return result;
}

ACTOR_SOUND actor_sounds[32][16];

void audio_reset_actor_sounds(uint16 bank, uint16 pitch)
{
    FUNCTION_MARKER(0x800456A8, "SLES_007.30");
    if (bank >= 32)
        abort();
    for (uint32 i = 0; i < 16; ++i)
    {
        actor_sounds[bank][i].sample = 0xFFFF;
        actor_sounds[bank][i].pitch = pitch;
    }
}

uint32 audio_play_actor_sound(uint16 bank, uint16 choice)
{
    FUNCTION_MARKER(0x8003F814, "SLES_007.30");
    if (bank >= 32 || choice >= 16)
        abort();
    const ACTOR_SOUND *sound = &actor_sounds[bank][choice];
    if (sound->sample == 0xFFFF)
        return 0xFFFF;
    uint16 pitch = sound->pitch + (startup_next_random() & 127);
    uint16 channel = audio_find_sound_voice();
    uint16 volume = audio_attenuate_volume(32000);
    return audio_queue_sound(1, channel, sound->sample, pitch, volume, (uint16)sound_pan);
}

uint32 audio_play_enemy_hurt(uint32 actor)
{
    FUNCTION_MARKER(0x8003F8D0, "SLES_007.30");
    uint32 choice = startup_next_random() & 3;
    return audio_play_actor_sound((uint16)actor, choice);
}

uint32 audio_play_enemy_idle(uint32 actor)
{
    FUNCTION_MARKER(0x8003F904, "SLES_007.30");
    return audio_play_actor_sound((uint16)actor, 0);
}

uint32 audio_play_enemy_death(uint32 actor)
{
    FUNCTION_MARKER(0x8003F928, "SLES_007.30");
    return audio_play_actor_sound((uint16)actor, 4);
}

uint32 audio_play_enemy_ready(uint32 actor)
{
    FUNCTION_MARKER(0x8003F94C, "SLES_007.30");
    return audio_play_actor_sound((uint16)actor, 5);
}

uint32 audio_play_enemy_windup(uint32 actor)
{
    FUNCTION_MARKER(0x8003F970, "SLES_007.30");
    return audio_play_actor_sound((uint16)actor, 6);
}

uint32 audio_play_block_sound(void)
{
    FUNCTION_MARKER(0x8003F9F0, "SLES_007.30");
    uint32 sound = (startup_next_random() & 127) >= 65 ? 27 : 28;
    uint32 channel = (uint16)audio_find_sound_voice();
    uint32 volume = (uint16)audio_attenuate_volume(32000);
    return audio_queue_sound(1, channel, sound, 1024, volume, (uint16)sound_pan);
}

static uint32 audio_set_scaled_sound_distance(uint32 x, uint32 z, uint32 camera_x, uint32 camera_z)
{
    uint32 distance;
    sint32 delta_x, delta_z;
    FUNCTION_MARKER(0x80044D38, "SLES_007.30");
    delta_x = (sint32)(x - camera_x) >> 2;
    delta_z = (sint32)(z - camera_z) >> 2;
    if ((delta_x < 0 ? -delta_x : delta_x) >= 12001)
        delta_x = 12000;
    if ((delta_z < 0 ? -delta_z : delta_z) >= 12001)
        delta_z = 12000;
    if (delta_x >= 12000 && delta_z >= 12000)
        sound_distance = 16384;
    else
    {
        distance = geometry_get_vector_len_xz(delta_x, delta_z);
        sound_distance = distance;
        if ((sint32)distance >= 16385)
            sound_distance = 16384;
    }
    return 16384;
}

uint32 audio_update_sound_pan(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80044DC8, "SLES_007.30");
    uint32 dx = x - game_camera.pos.ux, dz = z - game_camera.pos.uz;
    uint32 ax = (sint32)dx < 0 ? 0 - dx : dx, az = (sint32)dz < 0 ? 0 - dz : dz;
    sint32 distance = sound_distance, angle, sector;
    uint32 result;
    if (distance == 0 || distance >= 8192)
        result = 512;
    else
    {
        uint32 mag = (sint32)ax < (sint32)az ? ax : az;
        sint32 scaled = mag << 10, ratio;
        if (distance == -1 && scaled == -2147483647 - 1)
            return devices_trap_division("audio_update_sound_pan division BREAK 6");
        ratio = scaled / distance;
        if (ratio >= 1024)
            ratio = 1023;
        angle = geometry_lookup_axis_angle((sint32)ax < (sint32)az, ratio);
        if ((sint32)dx >= 0)
        {
            if ((sint32)dz >= 0)
                angle = 2048 - angle;
        }
        else
        {
            if ((sint32)dz >= 0)
                angle += 2048;
            else
                angle = 4095 - angle;
        }
        sector = (((uint32)angle - game_camera.rot[1]) << 20) >> 21;
        if (sector < 512)
            result = sector + 512u;
        else if (sector < 1024)
            result = 1535u - sector;
        else if (sector < 1536)
            result = 1536u - sector;
        else
            result = sector - 1536u;
    }
    sound_pan = result;
    return result;
}

uint32 audio_set_sound_distance(uint32 src_x, uint32 src_z)
{
    FUNCTION_MARKER(0x80044CC0, "SLES_007.30");
    uint32 x = src_x - game_camera.pos.ux, y = src_z - game_camera.pos.uz;
    if ((sint32)x >= 12000 && (sint32)y >= 12000)
        sound_distance = 0x4000;
    else
    {
        sound_distance = geometry_get_vector_len_xz(x, y);
        if ((sint32)sound_distance >= 16385)
            sound_distance = 0x4000;
    }
    return 0x4000;
}

uint32 audio_attenuate_volume(uint32 volume)
{
    FUNCTION_MARKER(0x80044F58, "SLES_007.30");
    sint32 distance = (sint32)sound_distance >> 5;
    sint32 scaled;
    if (distance >= 1025)
        distance = 1024;
    scaled = volume * (1024u - distance);
    scaled /= 512;
    if (scaled >= 16384)
        scaled = 16383;
    return scaled;
}
