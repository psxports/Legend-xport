#ifndef DISPLAY_H
#define DISPLAY_H

#include "psx.h"
#include "models.h"

typedef struct RADAR_MARKER
{
    uint32 x, z;
    uint16 kind;
} RADAR_MARKER;

typedef struct GAME_FRAME
{
    DRAWENV draw[2];
    DISPENV disp[2];
    DRAWENV *active_draw;
    DISPENV *active_disp;
    DISPENV *pending_disp;
    RADAR_MARKER markers[8];
    uint16 marker_count, splashes;
    uint16 flash[3], flash_step, shake_offset, shake_speed;
    sint16 radar_height;
    uint32 video_mode;
    uint32 *ordering_table;
    uint8 *packet_cursor;
    uint8 *packet_end;
    uint16 blend_pages[4];
    uint16 number;
    uint16 buffer;
    uint16 fade_level;
    sint16 fade_step;
    uint16 fade_blend;
} GAME_FRAME;

enum
{
    // original action step in PAL scanlines
    DISPLAY_FIELD = 314,
    DISPLAY_ACTION_STEP = 507,
    FRAME_OT_SIZE = 2500,
    FRAME_PACKET_BYTES = 120000,
    FRAME_PACKET_LINK = 0x740DC,
    FRAME_OT_LINK = 0xB71A4
};

extern GAME_FRAME game_frame;

void display_init_frame_buffers(void);
void display_check_packet_space(const uint8 *packet, uint32 bytes);
void display_begin_frame(void);
uint32 display_draw_fade(void);
uint32 display_read_frame_counter(void);
void display_reset_clock(void);
void display_resume_clock(void);
uint32 display_draw_scr_flash(void);
uint32 display_clear_framebuffers(void);
void display_set_frame_clear_color(uint32 enabled, uint32 r, uint32 g, uint32 b);
void display_present(uint32 lines);
void display_present_ordering_table(uint32 *ordering_table, uint32 lines);
uint32 display_draw_spr(uint32 x, uint32 y, uint32 depth, uint32 tex);
uint32 display_draw_shaded_spr(uint32 x, uint32 y, uint32 depth, uint32 tex, uint32 r, uint32 g, uint32 b);
uint32 display_draw_blended_spr(uint32 x, uint32 y, uint32 depth, uint32 tex, uint32 r, uint32 g, uint32 b, uint32 blend);
uint32 display_draw_depth_spr(const uint32 *pos, uint32 tex, uint32 near_depth, uint32 far_depth, uint32 shade);
void display_initialize_trails(void);
void display_release_trails(void);
uint16 display_create_trail(uint16 kind, uint32 decay);
void display_finish_trail(uint16 idx);
void display_append_trail(uint16 idx, MESH *mesh, uint16 shape);
void display_draw_trails(void);

#endif
