#include "psx.h"
#include "psx_spu.h"
#include "xport_trace.h"
#include "xport.h"
#include <stdlib.h>
#include <string.h>

/* Native staging occupies the area above the game's heap limit */
enum
{
    LEGEND_CD_STAGING = 0x801FE000u
};

static uint8 mode_byte;
static sint32 reading;
static uint32 pending_bytes;
static uint32 next_sector;
extern sint32 CdControlBPSX(uint8 command, uint8 *parameter, uint8 *result);
extern sint32 CD_getsector(uint32 destination, uint32 words);

static CdlCB music_previous_ready;
static sint32 music_track;
static uint8 music_ended;

static void music_ready(uint8 status, uint8 *result)
{
    if (status == CdlDataEnd && music_track)
        music_ended = 1;
    else if (music_previous_ready)
        music_previous_ready(status, result);
}

static sint32 music_play(void)
{
    sint32 track = r_u16(0x80071770u);
    CdlCB previous = CdReadyCallback(music_ready);
    if (previous != music_ready)
        music_previous_ready = previous;
    music_ended = 0;
    music_track = track;
    /* Every Play restarts the extracted track as requested by the user */
    if (!CdPlay(0, &track, 0))
    {
        CdReadyCallback(music_previous_ready);
        music_track = 0;
        xport_message_error("Legend", "Cannot open the selected MUSIC track");
        abort();
    }
    return 1;
}

sint32 legend_music_finished(void)
{
    return music_track && music_ended;
}

/* Original CdSetDebug swaps the image's diagnostic level */
uint32 legend_cd_set_debug(uint32 level)
{
    uint32 previous = r_u32(0x800700B4u);
    w_u32(0x800700B4u, level);
    return previous;
}

sint32 legend_cd_control(uint8 command, uint8 *parameter, uint8 *result)
{
    if (command == CdlPlay && !parameter)
    {
        sint32 ok = music_play();
        if (result)
            result[0] = ok ? CdlComplete : CdlDiskError;
        return ok;
    }
    sint32 ok = CdControlBPSX(command, parameter, result);
    if (ok && parameter && (command == 2 || command == 6 || command == 21 || command == 22 || command == 27))
        next_sector = (uint32)CdPosToInt((CdlLOC *)parameter);
    if (ok && command == 14u && parameter)
        mode_byte = parameter[0];
    if (command == 2u || command == 6u || command == 27u || command == 9u || command == 8u)
        pending_bytes = 0u;
    if (command == 6u || command == 27u)
        reading = ok;
    else if (command == 9u || command == 8u)
        reading = 0;
    return ok;
}

sint32 legend_cd_control_b(uint8 command, uint8 *parameter, uint8 *result)
{
    return legend_cd_control(command, parameter, result);
}

sint32 legend_cd_ready(sint32 mode, uint8 *result)
{
    sint32 status = CdlNoIntr;
    if (mode != 0 && mode != 1)
        status = CdlDiskError;
    else if (reading)
    {
        uint32 bytes = (mode_byte & 0x20u) ? 2340u : 2048u;
        if (!pending_bytes)
        {
            /* Polling reads retain their position independently of XA playback */
            if (cd_read_sector_fifo_native(next_sector, mode_byte) && CD_getsector(LEGEND_CD_STAGING, bytes / 4u))
            {
                ++next_sector;
                pending_bytes = bytes;
            }
        }
        status = pending_bytes ? CdlDataReady : CdlDiskError;
    }
    if (result)
        result[0] = (uint8)status;
    return status;
}

sint32 legend_cd_getsector(uint32 destination, uint32 words)
{
    if (words > 585u || legend_cd_ready(1, NULL) != CdlDataReady || words * 4u > pending_bytes)
        return 0;
    if (!xport_guest_copy(xport_guest_ref(destination), xport_guest_ref(LEGEND_CD_STAGING), words * 4u))
        return 0;
    pending_bytes = 0u;
    return 1;
}
