#include "display.h"
#include "hd.h"
#include "online.h"
#include "online_game.h"
#include "camera.h"
#include "xport.h"
#include "geometry.h"
#include "models.h"
#include "textures.h"

#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GAME_FRAME game_frame;

static uint64 frame_field;
static uint32 frame_remainder, catchup_steps;
static void display_init_clock(void);

static uint32 packets[2][FRAME_PACKET_BYTES / 4];
static uint32 tables[2][FRAME_OT_SIZE];

void display_init_frame_buffers(void)
{
    display_init_clock();
    if (!gpu_register_packet_range_at(packets, sizeof(packets), FRAME_PACKET_LINK) || !gpu_register_packet_range_at(tables, sizeof(tables), FRAME_OT_LINK))
        abort();
}

void display_check_packet_space(const uint8 *packet, uint32 bytes)
{
    if (bytes > FRAME_PACKET_BYTES || packet > game_frame.packet_end - bytes)
        abort();
}

void display_begin_frame(void)
{
    FUNCTION_MARKER(0x800139C0, "SLES_007.30");
    uint32 buffer = game_frame.buffer;
    if (buffer >= 2)
        abort();
    game_frame.active_draw = &game_frame.draw[1 - buffer];
    game_frame.active_disp = &game_frame.disp[buffer];
    game_frame.ordering_table = tables[buffer];
    game_frame.packet_cursor = (uint8 *)packets[buffer];
    game_frame.packet_end = game_frame.packet_cursor + FRAME_PACKET_BYTES;
    if (hd_latch())
        display_reset_clock();
    hd_begin();
}

uint32 display_draw_fade(void)
{
    uint8 *packet;
    uint8 *mode_packet;
    uint32 *ordering;
    uint32 result, color, page_idx, page;
    sint16 fade;
    FUNCTION_MARKER(0x8002F36C, "SLES_007.30");
    fade = (sint16)(game_frame.fade_level + game_frame.fade_step);
    game_frame.fade_level = fade;
    if (fade < 0)
    {
        game_frame.fade_level = 0;
        game_frame.fade_step = 0;
    }
    if ((sint16)game_frame.fade_level >= 256)
    {
        game_frame.fade_level = 255;
        game_frame.fade_step = 0;
    }
    result = ((sint16)game_frame.fade_level);
    if (!result)
        return result;
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    TILE *tile = (void *)packet;
    setTile(tile);
    tile->rgbc.code = 98;
    color = (uint8)game_frame.fade_level;
    tile->p[0].y = 0;
    tile->p[0].x = 0;
    tile->rgbc.r = color;
    color = (uint8)game_frame.fade_level;
    tile->w = 384;
    tile->rgbc.g = color;
    color = (uint8)game_frame.fade_level;
    tile->h = 251;
    tile->rgbc.b = color;
    ordering = game_frame.ordering_table;
    display_check_packet_space(game_frame.packet_cursor, 40);
    mode_packet = game_frame.packet_cursor;

    page_idx = game_frame.fade_blend;
    AddPrim(ordering, packet);
    page = game_frame.blend_pages[page_idx];
    game_frame.packet_cursor = mode_packet + 40;
    SetDrawMode((void *)(mode_packet), 1, 1, (uint16)(page), NULL);
    ordering = game_frame.ordering_table;
    AddPrim(ordering, mode_packet);
    result = *ordering;
    return result;
}

uint32 display_read_frame_counter(void)
{
    FUNCTION_MARKER(0x80048128, "SLES_007.30");
    uint64 now = xport_frame();
    return now > frame_field ? (uint32)(now - frame_field) : 0;
}

void display_resume_clock(void)
{
    FUNCTION_MARKER(0x800481B0, "SLES_007.30");
    psx_native_vblank_rebase();
    display_reset_clock();
}

void display_reset_clock(void)
{
    FUNCTION_MARKER(0x80048180, "SLES_007.30");
    hd_reset_history();
    catchup_steps = 0;
    frame_field = xport_frame();
    frame_remainder = 0;
}

static void display_init_clock(void)
{
    FUNCTION_MARKER(0x80048154, "SLES_007.30");
    // service SDK events without a second scanout
    psx_native_set_vblank_present(0);
    display_reset_clock();
}

void display_present_pending_frame(DISPENV *environment)
{
    FUNCTION_MARKER(0x800480FC, "SLES_007.30");
    if (environment)
    {
        PutDispEnv(environment);
        game_frame.pending_disp = 0;
    }
}

uint32 display_draw_scr_flash(void)
{
    FUNCTION_MARKER(0x8002F0F8, "SLES_007.30");
    uint32 i, val, step, result;
    uint8 *packet;
    uint8 *mode_packet;
    uint32 *ordering;
    uint32 direct;
    for (i = 0; i < 3; ++i)
    {
        val = game_frame.flash[i];
        step = game_frame.flash_step;
        game_frame.flash[i] = step < val ? val - step : 0;
    }
    result = game_frame.flash[0] | game_frame.flash[2];
    if (!(game_frame.flash[1] | result))
        return result;
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    TILE *tile = (void *)packet;
    setTile(tile);
    tile->rgbc.code = 98;
    direct = game_frame.number;
    tile->w = 384;
    tile->p[0].x = 0;
    tile->p[0].y = 0;
    tile->h = 251;
    for (i = 0; i < 3; ++i)
    {
        if (direct)
            val = (uint8)game_frame.flash[i];
        else
        {
            val = (uint8)game_frame.flash[i] - (game_frame.flash[i] >> 3);
        }
        ((uint8 *)&tile->rgbc)[i] = val;
    }
    ordering = game_frame.ordering_table;
    display_check_packet_space(game_frame.packet_cursor, 40);
    mode_packet = game_frame.packet_cursor;
    game_frame.packet_cursor = mode_packet + 40;
    AddPrim(ordering, packet);
    SetDrawMode((void *)(mode_packet), 1, 1, (uint16)(game_frame.blend_pages[1]), NULL);
    ordering = game_frame.ordering_table;
    AddPrim(ordering, mode_packet);
    result = *ordering;
    return result;
}

uint32 display_clear_framebuffers(void)
{
    FUNCTION_MARKER(0x80013974, "SLES_007.30");
    PSX_RECT rect = {0, 0, 384, 502};
    ClearImage(&rect, 0, 0, 0);
    return DrawSync(0);
}

void display_set_frame_clear_color(uint32 enabled, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x80013B64, "SLES_007.30");
    game_frame.draw[0].isbg = (uint8)enabled;
    game_frame.draw[1].isbg = (uint8)enabled;
    game_frame.draw[0].r0 = (uint8)r;
    game_frame.draw[0].g0 = (uint8)g;
    game_frame.draw[0].b0 = (uint8)b;
    game_frame.draw[1].r0 = (uint8)r;
    game_frame.draw[1].g0 = (uint8)g;
    game_frame.draw[1].b0 = (uint8)b;
}

static void display_report_invalid_dma_chain(const char *name)
{
#if defined(_DEBUG)
    fprintf(stderr, "Invalid DMA chain: %s\n", name);
    fflush(stderr);
#endif
    abort();
}

void display_present(uint32 lines)
{
#if USE_NET
    online_game_poll();
#endif
    uint64 now;
    float fraction = xport_frame_fract(&now);
    if (now < frame_field || now - frame_field > 8)
    {
        display_reset_clock();
        fraction = xport_frame_fract(&now);
    }
    uint64 start = frame_field;
    uint32 remainder = frame_remainder;
    frame_remainder += lines;
    frame_field += frame_remainder / DISPLAY_FIELD;
    frame_remainder %= DISPLAY_FIELD;
    float due = (float)frame_remainder / DISPLAY_FIELD;

    // preserve every draw and transfer, coalesce only overdue swaps
    psx_native_poll_events();
    if ((now > frame_field || (now == frame_field && fraction >= due)) && lines <= 4 * DISPLAY_FIELD && catchup_steps < 2)
    {
        ++catchup_steps;
        return;
    }
    catchup_steps = 0;
    for (;;)
    {
        float elapsed = ((float)(now - start) + fraction) * DISPLAY_FIELD - remainder;
        float phase = elapsed / lines;
        hd_present(phase > 1 ? 1 : phase < 0 ? 0 : phase);
#if USE_NET
        if (!hd_enabled())
            online_after_scanout();
#endif
        uint64 previous = now;
        fraction = xport_frame_fract(&now);
        if (now < previous || now - previous > 8)
        {
            display_reset_clock();
            break;
        }
        if (now > frame_field || (now == frame_field && fraction >= due))
            break;
        psx_native_poll_events();
    }
}

void display_present_ordering_table(uint32 *ordering_table, uint32 lines)
{
    const uint8 *base = game_frame.packet_end - FRAME_PACKET_BYTES;
    uint32 ot_link = gpu_packet_link((uintptr)game_frame.ordering_table);
    uint32 packet_link = gpu_packet_link((uintptr)base);
    uint32 address = gpu_packet_link((uintptr)ordering_table);
    uint32 nodes = 0;
    hd_begin_submission();
    while (address != 0xFFFFFF)
    {
        uint32 tag, count, idx = 0, packet[256];
        const uint32 *src;
        if (address & 3 || ++nodes > 65536)
            display_report_invalid_dma_chain("invalid packet chain");
        if (address - ot_link < FRAME_OT_SIZE * 4)
        {
            address = game_frame.ordering_table[(address - ot_link) / 4] & 0xFFFFFF;
            continue;
        }
        uint32 offset = address - packet_link;
        if (offset >= FRAME_PACKET_BYTES)
            display_report_invalid_dma_chain("packet link outside current frame");
        hd_select_face(offset);
        src = (const uint32 *)(base + offset);
        tag = *src++;
        count = tag >> 24;
        if (count > (FRAME_PACKET_BYTES - offset - 4) / 4)
            display_report_invalid_dma_chain("packet extends past frame buffer");
        /* Submit leading state and NOP commands before the primitive */
        while (idx < count)
        {
            uint32 command = src[idx] >> 24;
            if (command != 0 && (command < 0xE1 || command > 0xE6))
                break;
            packet[0] = 0x01000000;
            packet[1] = src[idx++];
            gpu_packet(packet);
        }
        if (idx < count)
        {
            uint32 remaining = count - idx;
            packet[0] = remaining << 24;
            memcpy(packet + 1, src + idx, remaining * 4);
            hd_prepare_polygon(packet);
            gpu_packet(packet);
        }
        address = tag & 0xFFFFFF;
    }
    hd_end();
    display_present(lines);
}

uint32 display_draw_immediate_spr(sint16 x, sint16 y, uint32 tex, uint8 r, uint8 g, uint8 b)
{
    DR_MODE mode = {0};
    SPRT spr = {0};
    const SPRITE_DEFINITION *desc = textures_get_spr_definition(tex);
    FUNCTION_MARKER(0x800183CC, "SLES_007.30");
    setSprt(&spr);
    spr.rgbc.r = r;
    spr.rgbc.g = g;
    spr.rgbc.b = b;
    SetDrawMode(&mode, 1, 1, desc->page, NULL);
    DrawPrim(&mode);
    spr.p[0].xy.x = x - desc->origin_x;
    spr.p[0].xy.y = y - desc->origin_y;
    spr.p[0].uv.u = desc->u;
    spr.p[0].uv.v = desc->v;
    spr.p[0].attr = desc->clut;
    spr.w = desc->width - 1;
    spr.h = desc->height - 1;
    DrawPrim(&spr);
    return 0;
}

uint32 display_draw_spr(uint32 x, uint32 y, uint32 depth, uint32 tex)
{
    const SPRITE_DEFINITION *desc;
    FUNCTION_MARKER(0x80017FB0, "SLES_007.30");
    uint8 *packet;
    uint32 *ordering;
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    SPRT *spr = (void *)(packet + 12);
    setSprt(spr);
    spr->rgbc.code = 101;
    desc = textures_get_spr_definition(tex);
    spr->p[0].xy.x = x - desc->origin_x;
    spr->p[0].xy.y = y - desc->origin_y;
    spr->p[0].uv.u = (uint8)desc->u;
    spr->p[0].uv.v = (uint8)desc->v;
    spr->w = desc->width - 1;
    spr->h = desc->height - 1;
    spr->p[0].attr = desc->clut;
    SetDrawMode((void *)(packet), 1, 1, (uint16)(desc->page), NULL);
    MargePrimNative((uint32 *)packet, (uint32 *)(packet + 12));
    ordering = game_frame.ordering_table + depth;
    AddPrim(ordering, packet);
    return *ordering;
}

uint32 display_draw_shaded_spr(uint32 x, uint32 y, uint32 depth, uint32 tex, uint32 r, uint32 g, uint32 b)
{
    const SPRITE_DEFINITION *desc = textures_get_spr_definition(tex);
    FUNCTION_MARKER(0x800180D4, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 *table;
    game_frame.packet_cursor = packet + 40;
    SPRT *spr = (void *)(packet + 12);
    setSprt(spr);
    spr->rgbc.code = 100;
    spr->rgbc.r = r;
    spr->rgbc.g = g;
    spr->rgbc.b = b;
    spr->p[0].xy.x = x - desc->origin_x;
    spr->p[0].xy.y = y - desc->origin_y;
    spr->p[0].uv.u = (uint8)desc->u;
    spr->p[0].uv.v = (uint8)desc->v;
    spr->w = desc->width - 1;
    spr->h = desc->height - 1;
    spr->p[0].attr = desc->clut;
    SetDrawMode((void *)(packet), 1, 1, (uint16)(desc->page), NULL);
    MargePrimNative((uint32 *)packet, (uint32 *)(packet + 12));
    table = game_frame.ordering_table + depth;
    AddPrim(table, packet);
    return *table;
}

uint32 display_draw_blended_spr(uint32 x, uint32 y, uint32 depth, uint32 tex, uint32 r, uint32 g, uint32 b, uint32 blend)
{
    const SPRITE_DEFINITION *entry = textures_get_spr_definition(tex);
    FUNCTION_MARKER(0x80018214, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 page;
    uint32 *tag;
    blend = (uint16)blend;
    game_frame.packet_cursor = packet + 40;
    SPRT *spr = (void *)(packet + 12);
    setSprt(spr);
    spr->rgbc.code = 100;
    spr->rgbc.r = r;
    spr->rgbc.g = g;
    spr->rgbc.b = b;
    spr->rgbc.code = blend ? (uint8)spr->rgbc.code | 2 : (uint8)spr->rgbc.code & 0xFD;
    spr->p[0].xy.x = x - entry->origin_x;
    spr->p[0].xy.y = y - entry->origin_y;
    spr->p[0].uv.u = (uint8)entry->u;
    spr->p[0].uv.v = (uint8)entry->v;
    spr->w = entry->width - 1;
    spr->h = entry->height - 1;
    spr->p[0].attr = entry->clut;
    page = entry->page;
    if (blend)
        page |= game_frame.blend_pages[(uint16)blend - 1];
    SetDrawMode((void *)(packet), 1, 1, (uint16)(page), NULL);
    MargePrimNative((uint32 *)packet, (uint32 *)(packet + 12));
    tag = game_frame.ordering_table + depth;
    AddPrim(tag, packet);
    return *tag;
}

uint32 display_draw_depth_spr(const uint32 *pos, uint32 tex, uint32 near_depth, uint32 far_depth, uint32 shade)
{
    const SPRITE_DEFINITION *entry;
    FUNCTION_MARKER(0x80017C8C, "SLES_007.30");
    uint32 result;
    uint8 *packet;
    uint32 proj, bucket;
    uint32 *tag;
    uint8 *state;
    uint32 tex_page, i;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    result = (sint32)geometry_workspace.vector.axis[2] < (sint32)near_depth;
    if (geometry_workspace.vector.axis[2] > 39999)
        return result;
    result = (sint32)geometry_workspace.vector.axis[2] < (sint32)far_depth;
    if ((sint32)geometry_workspace.vector.axis[2] < (sint32)near_depth || (sint32)geometry_workspace.vector.axis[2] >= (sint32)far_depth)
        return result;
    result = geometry_workspace.vector.axis[0] + 20000 > 40000;
    if (result)
        return result;
    result = (sint32)geometry_workspace.vector.axis[2] < 32;
    if (geometry_workspace.vector.axis[1] + 20000 > 40000)
        return result;
    if ((sint32)geometry_workspace.vector.axis[2] < 32)
        geometry_workspace.vector.axis[2] = 32;
    entry = textures_get_spr_definition((uint16)tex);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    geometry_workspace.vertex.axis[0] = (uint16)geometry_workspace.vector.axis[0];
    geometry_workspace.vertex.axis[1] = (uint16)geometry_workspace.vector.axis[1];
    geometry_workspace.vertex.axis[2] = (uint16)geometry_workspace.vector.axis[2];
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    SPRT *spr = (void *)packet;
    setSprt(spr);
    spr->rgbc.code = 100;
    for (i = 0; i < 3; ++i)
    {
        ((uint8 *)&spr->rgbc)[i] = shade;
    }
    proj = xport_gte_read_data(14);
    spr->p[0].xy.xy = proj;
    spr->p[0].xy.x -= entry->origin_x;
    spr->p[0].xy.y -= entry->origin_y;
    spr->p[0].uv.u = (uint8)entry->u;
    spr->p[0].uv.v = (uint8)entry->v;
    spr->w = entry->width - 1;
    spr->h = entry->height - 1;
    spr->p[0].attr = entry->clut;
    bucket = (sint16)geometry_workspace.vertex.axis[2] >> 4;
    result = bucket - 16 < 2484;
    if (!result)
        return result;
    tag = game_frame.ordering_table + bucket;
    display_check_packet_space(game_frame.packet_cursor, 40);
    state = game_frame.packet_cursor;
    AddPrim(tag, packet);
    game_frame.packet_cursor = state + 40;
    /* The original call stores a null texture window in its fifth argument */
    tex_page = entry->page;
    SetDrawMode((void *)(state), 1, 1, (uint16)(tex_page), NULL);
    tag = game_frame.ordering_table + bucket;
    AddPrim(tag, state);
    result = *tag;
    return result;
}

typedef struct TRAIL_SAMPLE
{
    uint32 center[3];
    sint16 endpoints[2][3];
    uint32 width;
} TRAIL_SAMPLE;

typedef struct TRAIL
{
    TRAIL_SAMPLE *samples;
    uint16 head, tail, flags;
    uint32 decay;
} TRAIL;

static TRAIL trails[8];

static const sint16 trail_shapes[9][2][3] = {
    {{0, -800, 600},   {0, 800, -600}  },
    {{-750, -300, 0},  {750, -300, 0}  },
    {{0, 0, 0},        {0, 0, 0}       },
    {{-75, 115, 1825}, {-65, 103, -353}},
    {{-50, 96, 2725},  {-75, 96, -303} },
    {{-46, 150, 1790}, {-46, 150, -293}},
    {{-87, 96, 2390},  {-68, 96, -1940}},
    {{-62, 134, 1053}, {-65, 134, -137}},
    {{-62, 134, 1053}, {-65, 134, -137}},
};

void display_initialize_trails(void)
{
    FUNCTION_MARKER(0x80031154, "SLES_007.30");
    for (uint32 i = 0; i < 8; ++i)
    {
        free(trails[i].samples);
        trails[i].samples = NULL;
    }
}

static void display_release_trail(TRAIL *trail)
{
    FUNCTION_MARKER(0x8003118C, "SLES_007.30");
    free(trail->samples);
    trail->samples = NULL;
}

void display_release_trails(void)
{
    FUNCTION_MARKER(0x800311E4, "SLES_007.30");
    for (uint32 i = 0; i < 8; ++i)
    {
        display_release_trail(&trails[i]);
    }
}

uint16 display_create_trail(uint16 kind, uint32 decay)
{
    FUNCTION_MARKER(0x80031224, "SLES_007.30");
    for (uint16 i = 0; i < 8; ++i)
    {
        TRAIL *trail = &trails[i];
        if (!trail->samples)
        {
            trail->samples = malloc(32 * sizeof(TRAIL_SAMPLE));
            if (!trail->samples)
                return 0xFFFF;
            trail->flags = kind;
            trail->head = 0;
            trail->tail = 0;
            trail->decay = decay;
            return i;
        }
    }
    return 0xFFFF;
}

void display_finish_trail(uint16 idx)
{
    FUNCTION_MARKER(0x80031308, "SLES_007.30");
    if (idx == 0xFFFF)
        return;
    if (idx >= 8)
        abort();
    trails[idx].flags |= 128;
}

void display_append_trail(uint16 idx, MESH *mesh, uint16 shape)
{
    FUNCTION_MARKER(0x8003133C, "SLES_007.30");
    if (idx == 0xFFFF)
        return;
    if (idx >= 8 || shape >= 9 || !trails[idx].samples)
        abort();
    TRAIL *trail = &trails[idx];
    trail->head = trail->head + 1 & 31;
    if (trail->head == trail->tail)
        trail->tail = trail->tail + 1 & 31;
    TRAIL_SAMPLE *sample = &trail->samples[trail->head];
    uint32 points[2][3];
    SetRotMatrix(&mesh->matrix);
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            geometry_workspace.vertex.axis[j] = trail_shapes[shape][i][j];
        }
        geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, points[i]);
        for (uint32 j = 0; j < 3; ++j)
        {
            points[i][j] += mesh->pos.axis[j];
        }
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        sample->center[i] = (sint32)(points[0][i] + points[1][i]) >> 1;
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            sample->endpoints[i][j] = (sint16)(points[i][j] - (uint16)sample->center[j]);
        }
    }
    sample->width = 127;
}

static void display_link_trail_packet(uint8 *packet, uint32 *entry)
{
    AddPrim(entry, packet);
}

static void display_draw_trail(TRAIL *trail)
{
    FUNCTION_MARKER(0x8003160C, "SLES_007.30");
    uint32 head, idx, count = 0, parity, i, endpoint;
    uint32 xy[2][2], depth[2], kind;
    uint8 *packet;
    uint32 result;
    const SPRITE_DEFINITION *desc;
    uint32 decay_step, decay_val, decay_remaining = 30, color;
    uint32 code;
    sint32 product, bucket, g, dec;
    idx = trail->tail;
    head = trail->head;
    if (trail->flags & 128 && idx == head)
    {
        display_release_trail(trail);
        return;
    }
    if (idx == head)
        return;
    decay_step = trail->decay;
    decay_val = 30 * decay_step;
    do
    {
        idx = idx + 1 & 31;
        TRAIL_SAMPLE *sample = &trail->samples[idx];
        for (i = 0; i < 3; ++i)
        {
            geometry_workspace.vector.axis[i] = sample->center[i] - game_camera.pos.axis[i];
        }
        geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
        for (i = 0; i < 3; ++i)
        {
            xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
        }
        parity = count & 1;
        depth[parity] = geometry_workspace.vector.axis[2];
        for (endpoint = 0; endpoint < 2; ++endpoint)
        {
            for (i = 0; i < 3; ++i)
            {
                product = sample->endpoints[endpoint][i] * sample->width;
                geometry_workspace.vertex.axis[i] = (uint16)(product >> 7);
            }
            if (endpoint)
                xy[0][parity] = xport_gte_read_data(14);
            xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
            xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
            xport_gte_execute(0x180001);
        }
        xy[1][parity] = xport_gte_read_data(14);
        if (count)
        {
            bucket = (sint32)(depth[0] + depth[1]) >> 5;
            if ((uint32)(bucket - 16) < 0x9B4)
            {
                kind = trail->flags & 127;
                if (kind < 6)
                {
                    display_check_packet_space(game_frame.packet_cursor, 40);
                    packet = game_frame.packet_cursor;
                    game_frame.packet_cursor = packet + 40;
                    if (kind < 3)
                    {
                        POLY_F4 *poly = (void *)packet;
                        setPolyF4(poly);
                        poly->rgbc.code = 40;
                        if (kind == 0)
                        {
                            color = 2 * sample->width;
                            g = color - 2 * (255 - color);
                            poly->rgbc.r = color;
                            poly->rgbc.g = g < 0 ? 0 : g;
                            poly->rgbc.b = 0;
                        }
                        else
                        {
                            poly->rgbc.r = 0;
                            if (kind == 1)
                            {
                                color = (uint8)sample->width;
                                poly->rgbc.b = 0;
                                poly->rgbc.g = 2 * color;
                            }
                            else
                            {
                                poly->rgbc.g = 0;
                                poly->rgbc.b = 2 * (uint8)sample->width;
                            }
                        }
                        poly->p[0].xy = xy[0][parity ^ 1];
                        poly->p[1].xy = xy[0][parity];
                        poly->p[2].xy = xy[1][parity ^ 1];
                        poly->p[3].xy = xy[1][parity];
                        poly->rgbc.code |= 2;
                    }
                    else
                    {
                        POLY_FT4 *poly = (void *)packet;
                        setPolyFT4(poly);
                        poly->rgbc.code = 44;
                        poly->rgbc.r = (uint8)sample->width;
                        code = poly->rgbc.code | 2;
                        poly->rgbc.g = (uint8)sample->width;
                        color = (uint8)sample->width;
                        poly->rgbc.code = code & 0xFE;
                        poly->rgbc.b = color;
                        desc = textures_get_spr_definition(164 + (kind - 3));
                        poly->p[0].uv.u = (uint8)desc->u + 1;
                        poly->p[0].uv.v = (uint8)desc->v + 1;
                        color = (uint8)desc->width;
                        poly->p[1].uv.u = (uint8)desc->u + color - 2;
                        poly->p[1].uv.v = (uint8)desc->v + 1;
                        poly->p[2].uv.u = (uint8)desc->u + 1;
                        color = (uint8)desc->height;
                        poly->p[2].uv.v = (uint8)desc->v + color - 1;
                        color = (uint8)desc->width;
                        poly->p[3].uv.u = (uint8)desc->u + color - 2;
                        color = (uint8)desc->height;
                        poly->p[3].uv.v = (uint8)desc->v + color - 1;
                        poly->p[0].xy.xy = xy[0][parity ^ 1];
                        poly->p[1].xy.xy = xy[0][parity];
                        poly->p[2].xy.xy = xy[1][parity ^ 1];
                        poly->p[3].xy.xy = xy[1][parity];
                        poly->p[0].attr = desc->clut;
                        poly->p[1].attr = desc->page | game_frame.blend_pages[1];
                    }
                    if (hd_enabled())
                    {
                        float points[4][3];
                        for (uint32 j = 0; j < 4; ++j)
                        {
                            const TRAIL_SAMPLE *end = &trail->samples[(idx - 1 + (j & 1)) & 31];
                            for (i = 0; i < 3; ++i)
                            {
                                points[j][i] = (sint32)(end->center[i] - sample->center[i]) + end->endpoints[j >> 1][i] * (end->width / 128.0f);
                            }
                        }
                        hd_record_trail(packet, sample, sample->center, points);
                    }
                    display_link_trail_packet(packet, game_frame.ordering_table + bucket);
                    if (kind < 3)
                    {
                        display_check_packet_space(game_frame.packet_cursor, 40);
                        uint8 *mode_packet = game_frame.packet_cursor;
                        game_frame.packet_cursor = mode_packet + 40;
                        SetDrawMode((DR_MODE *)mode_packet, 1, 1, game_frame.blend_pages[1], NULL);
                        display_link_trail_packet(mode_packet, game_frame.ordering_table + bucket);
                    }
                }
            }
        }
        ++count;
        dec = (sint32)decay_val / 32;
        if (!dec)
            dec = 1;
        if (decay_remaining)
        {
            decay_val -= decay_step;
            --decay_remaining;
        }
        result = sample->width - dec;
        sample->width = result;
        if ((sint32)result <= 0)
            sample->width = 0;
    } while (idx != head);
    idx = trail->tail + 1 & 31;
    if (!trail->samples[idx].width)
        trail->tail = idx;
}

void display_draw_trails(void)
{
    FUNCTION_MARKER(0x8003220C, "SLES_007.30");
    camera_load_view_rot();
    for (uint32 i = 0; i < 8; ++i)
    {
        if (trails[i].samples)
            display_draw_trail(&trails[i]);
    }
}
