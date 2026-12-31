#include "startup.h"
#include "hd.h"
#include "archive.h"
#include "audio.h"
#include "campaign.h"
#include "controls.h"
#include "online.h"
#include "devices.h"
#include "display.h"
#include "geometry.h"
#include "models.h"
#include "ovl_menu.h"
#include "scenery.h"
#include "textures.h"

#include "psx_gpu.h"
#include "psx_spu.h"
#include "xport.h"
#include <stdio.h>
#include <stdlib.h>

static void startup_run(void);
static uint32 startup_set_video_mode(uint32 mode);
static uint32 startup_init_music(void);
static void startup_init_random(void);
static uint32 startup_play_toka_logo(void);
static uint32 startup_play_intro(void);

/* select the shared native GPU and CD callback state */
const uint32 xport_gpu_graph_type_address = 0;

void xport_main(void)
{
    if (!devices_boot())
    {
        xport_set_exit_code(1);
        return;
    }
    startup_run();
}

static void startup_run(void)
{
    FUNCTION_MARKER(0x80014E3C, "SLES_007.30");
    ResetCallback();
    startup_init_devices();
    audio_init();
    startup_init();
    audio_reset_music_mix();
    audio_apply_volume();
    campaign_select_overlay(7);
    controls_load_settings();
#if !defined(AP_WEB)
    startup_play_toka_logo();
#endif
    for (;;)
    {
#if USE_NET
        if (!online_active())
#endif
            startup_play_intro();
        if ((menu_open() & 0xFFFF) != 0)
            campaign_run();
    }
}

uint32 startup_init_devices(void)
{
    DRAWENV *draw0;
    DRAWENV *draw1;
    DISPENV *disp0;
    DISPENV *disp1;
    FUNCTION_MARKER(0x80013CE8, "SLES_007.30");
    startup_set_video_mode(1);
    controls_init();
    ResetGraph(0);
    display_init_frame_buffers();
    SetGraphDebug(0);
    InitGeom();
    SetGeomOffset(192, 120);
    gte_write_h(400);
    draw0 = &game_frame.draw[0];
    disp0 = &game_frame.disp[0];
    draw1 = &game_frame.draw[1];
    disp1 = &game_frame.disp[1];
    SetDefDrawEnv(draw0, 0, 0, 384, 251);
    SetDefDispEnv(disp0, 0, 0, 384, 251);
    SetDefDrawEnv(draw1, 0, 251, 384, 251);
    SetDefDispEnv(disp1, 0, 251, 384, 251);
    game_frame.draw[0].isbg = 0;
    game_frame.draw[1].isbg = 0;
    game_frame.draw[0].r0 = 0;
    game_frame.draw[0].g0 = 0;
    game_frame.draw[0].b0 = 0;
    game_frame.draw[1].r0 = 0;
    game_frame.draw[1].g0 = 0;
    game_frame.draw[1].b0 = 0;
    game_frame.draw[0].dfe = 1;
    game_frame.draw[1].dfe = 1;
    game_frame.draw[0].dtd = 1;
    game_frame.draw[1].dtd = 1;
    game_frame.draw[0].tpage = GetTPage(0, 0, 320, 0);
    game_frame.draw[1].tpage = GetTPage(0, 0, 320, 0);
    game_frame.disp[0].screen.y = 20;
    game_frame.disp[1].screen.y = 20;
    game_frame.disp[0].screen.h = 251;
    game_frame.disp[1].screen.h = 251;
    SetDispMask(1);
    startup_clear_video_memory();
    PutDispEnv(disp0);
    hd_latch();
    hd_show_image(disp0);
    display_present(DISPLAY_FIELD);
    return 0;
}

static uint32 startup_set_video_mode(uint32 mode)
{
    uint32 prev;
    FUNCTION_MARKER(0x8005BF08, "SLES_007.30");
    prev = game_frame.video_mode;
    game_frame.video_mode = mode;
    return prev;
}

uint32 startup_clear_video_memory(void)
{
    PSX_RECT rect;
    FUNCTION_MARKER(0x80013894, "SLES_007.30");
    rect.x = 0;
    rect.y = 0;
    rect.w = 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 512;
    rect.y = 0;
    rect.w = 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 0;
    rect.y = 256;
    rect.w = 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 512;
    rect.y = 256;
    rect.w = 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    return DrawSync(0);
}

const uint32 xport_cd_ready_callback_address = 0;
const uint32 xport_cd_sync_callback_address = 0;
const uint32 xport_cd_status_address = 0;
const uint32 xport_cd_setloc_table_address = 0;

uint32 startup_init(void)
{
    FUNCTION_MARKER(0x80014644, "SLES_007.30");
    CdInit();
    CdSetDebug(0);
    startup_init_music();
    game_frame.blend_pages[0] = GetTPage(0, 0, 0, 0);
    game_frame.blend_pages[1] = GetTPage(0, 1, 0, 0);
    game_frame.blend_pages[2] = GetTPage(0, 2, 0, 0);
    game_frame.blend_pages[3] = GetTPage(0, 3, 0, 0);
    models_init();
    models_initialize_animations();
    startup_init_random();
    startup_seek_random((uint8)xport_frame());
    game_options.difficulty = 1;
    game_options.arcade_camera = 0;
    game_options.auto_lock = 1;
    game_options.no_blood = 1;
    controls_reset_high_scores();
    archive_load_res_directory();
    archive_init_res_buffer();
#if 0
    scenery_show_startup_image();
    scenery_fade_in_background(4u);
    display_present(50 * DISPLAY_FIELD);
#endif
    geometry_load_angle_tables();
    textures_load_pal_bank();
    textures_load_tex_info();
    tex_bank.saved_pages = 0;
    tex_bank.saved_pals = 0;
    display_set_frame_clear_color(1, 0, 0, 0);
    campaign_reset_overlay_selection();
    return 0xFFFFFFFF;
}

static uint32 startup_init_music(void)
{
    uint8 parameter[8];
    uint32 result;
    uint32 idx;
    CdlLOC toc[100];
    FUNCTION_MARKER(0x80013ECC, "SLES_007.30");
    parameter[0] = 5;
    archive_control_cd(14, parameter, NULL);
    /* Mounted Legend TOC contains 23 tracks plus the leadout entry */
    result = CdGetToc(toc);
    music.track_count = (uint16)result;
    result = ((sint16)(uint16)result);
    idx = 1;
    if ((sint32)result > 1)
    {
        do
        {
            result = CdPosToInt(&toc[idx]);
            CdIntToPos(result + 26, &toc[idx]);
            ++idx;
            result = ((uint16)idx) < ((sint16)music.track_count);
        } while (result != 0);
    }
    music.playing = 0;
    return result;
}

uint8 *startup_build_iso_path(const uint8 *name, uint8 *path)
{
    uint32 read_idx;
    uint32 write_idx;
    uint8 *result;
    FUNCTION_MARKER(0x8004DB50, "SLES_007.30");
    read_idx = 0;
    path[0] = 92;
    write_idx = 1;
    if (name[0] != 0)
    {
        do
        {
            path[(uint16)write_idx] = name[(uint16)read_idx];
            ++read_idx;
            ++write_idx;
        } while (name[(uint16)read_idx] != 0);
    }
    path[(uint16)write_idx] = 59;
    path[(uint16)(write_idx + 1)] = 49;
    result = path + (uint16)(write_idx + 2);
    *result = 0;
    return result;
}

static uint16 random_values[256];
static uint16 random_cursor;

static void startup_init_random(void)
{
    srandPSX(0);
    for (uint32 i = 0; i < 256; ++i)
    {
        random_values[i] = (uint16)randPSX();
    }
}

void startup_seek_random(uint8 pos)
{
    random_cursor = pos;
}

uint32 startup_next_random(void)
{
    FUNCTION_MARKER(0x80011B8C, "SLES_007.30");
    uint32 result = random_values[(uint8)random_cursor];
    ++random_cursor;
    return result;
}

uint32 startup_play_funsoft_logo(void)
{
    FUNCTION_MARKER(0x80059BB0, "SLES_007.30");
#if !defined(AP_WEB)
    return startup_play_movie("DATA/FUNSOFT.STR");
#else
    return 1;
#endif
}

static uint32 startup_play_toka_logo(void)
{
    FUNCTION_MARKER(0x80059B88, "SLES_007.30");
    return startup_play_movie("DATA/TOKA.STR");
}

static uint32 startup_play_intro(void)
{
    FUNCTION_MARKER(0x80059BD8, "SLES_007.30");
    return startup_play_movie("DATA/INTRO.STR");
}

uint32 startup_play_movie(const char *path)
{
    sint32 result;
    if (devices_should_skip_movies())
        return 1;
    FUNCTION_MARKER(0x80059C50, "SLES_007.30");
    gpu_set_raster(1);
    result = xport_fmv_play(path);
    display_resume_clock();
    /* Native STR playback temporarily owns the shared CD source */
    if (!archive_init())
        return 3;
    startup_clear_video_memory();
    /* Legend enables its display once at startup and keeps it enabled */
    SetDispMask(1);
    audio_fade.master = 0;
    audio_fade.master_step = (uint16)0;
    return result < 0 ? 3 : 1;
}

uint8 startup_random_position(void)
{
    return (uint8)random_cursor;
}
