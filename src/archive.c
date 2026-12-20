#include "archive.h"
#include "audio.h"

#include "psx_spu.h"
#include "xport.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32 archive_read_data_sectors(const CdlLOC *pos, void *dst, uint32 sectors);
static void archive_skip_bytes(uint32 amount);
static uint32 archive_rewind(void);

typedef struct DATA_FILE
{
    const char *path;
    uint32 sector, size, sector_bytes, offset;
} DATA_FILE;

/* original ISO directory sectors, runtime reads extracted DATA only */
static const DATA_FILE data_files[] = {
    {"ENTRY.DAT",    14772u, 8192u,     2048u, 0u },
    {"FILE.DAT",     14776u, 17176576u, 2048u, 0u },
    {"FINISH.STR",   11004u, 7714816u,  2352u, 44u},
    {"GAMEOVER.STR", 8285u,  5568512u,  2352u, 44u},
    {"INTRO.STR",    1406u,  14088192u, 2352u, 44u},
    {"TOKA.STR",     23u,    2832384u,  2352u, 44u},
};
static const uint32 track_sectors[] = {0u, 23659u, 44402u, 62107u, 70204u, 77842u, 98941u, 99585u, 105127u, 114201u, 135761u, 142736u, 159442u, 163512u, 168188u, 174528u, 175291u, 176132u, 176664u, 178075u, 179040u, 180013u, 201831u};
static const uint32 disc_sectors = 216831u;

/* end of disc layout */

static struct
{
    uint32 lengths[1024], offsets[1024];
    uint32 start_sector, next_sector;
    uint32 pos, remaining;
    uint32 capacity, valid, cursor;
    uint8 *buffer;
} archive;

static FILE *data_stream;
static const DATA_FILE *data_file;

/* skip code sectors even when a buffered read crosses a resource boundary */
static sint32 archive_is_overlay_sector(const DATA_FILE *file, uint32 relative)
{
    static const struct
    {
        uint16 first, count;
    } ranges[] = {
        {497,  14},
        {600,  4 },
        {1568, 3 },
        {1931, 3 },
        {1958, 4 },
        {2318, 3 },
        {2695, 3 },
        {3206, 5 },
        {4067, 5 },
    };

    if (strcmp(file->path, "FILE.DAT"))
        return 0;
    for (uint32 i = 0; i < sizeof(ranges) / sizeof(ranges[0]); ++i)
    {
        if (relative - ranges[i].first < ranges[i].count)
            return 1;
    }
    return 0;
}

static void archive_close_data(void *context)
{
    if (data_stream)
        fclose(data_stream);
    data_stream = NULL;
    data_file = NULL;
}

static sint32 archive_open_data(const DATA_FILE *file)
{
    char path[256];
    if (file == data_file && data_stream)
        return 1;
    archive_close_data(NULL);
    snprintf(path, sizeof(path), "DATA/%s", file->path);
    data_stream = xport_fopen(path, "rb");
    if (!data_stream)
        return 0;
    data_file = file;
    return 1;
}

static CdlFILE *archive_search_data(void *context, CdlFILE *result, const char *path)
{
    char name[256];
    size_t len = 0, i;
    while (*path == '/' || *path == '\\')
    {
        ++path;
    }
    while (*path && *path != ';')
    {
        char val = *path++;
        if (len + 1 >= sizeof(name))
            return NULL;
        if (val >= 'a' && val <= 'z')
            val -= 'a' - 'A';
        name[len++] = val == '\\' ? '/' : val;
    }
    if (*path && strcmp(path, ";1"))
        return NULL;
    name[len] = 0;
    for (i = 0; i < sizeof(data_files) / sizeof(data_files[0]); ++i)
    {
        const DATA_FILE *file = &data_files[i];
        if (strcmp(name, file->path) || !archive_open_data(file))
            continue;
        memset(result, 0, sizeof(*result));
        CdIntToPos(file->sector, &result->pos);
        result->size = file->size;
        snprintf(result->name, sizeof(result->name), "%s", name);
        return result;
    }
    return NULL;
}

static sint32 archive_read_data(void *context, uint32 sector, uint8 buffer[2352], uint32 *sector_bytes)
{
    size_t i;
    for (i = 0; i < sizeof(data_files) / sizeof(data_files[0]); ++i)
    {
        const DATA_FILE *file = &data_files[i];
        uint32 relative, bytes;
        if (sector < file->sector)
            continue;
        relative = sector - file->sector;
        if (relative >= (file->size + 2047) / 2048)
            continue;
        if (archive_is_overlay_sector(file, relative))
        {
            memset(buffer, 0, 2352);
            *sector_bytes = 2048;
            return 1;
        }
        if (!archive_open_data(file) || fseek(data_stream, file->offset + relative * file->sector_bytes, SEEK_SET))
            return 0;
        bytes = file->sector_bytes;
        if (bytes == 2048 && file->size - relative * 2048 < bytes)
            bytes = file->size - relative * 2048;
        memset(buffer, 0, 2352);
        if (xport_fread(buffer + (file->sector_bytes == 2048 ? 24 : 0), 1, bytes, data_stream) != bytes)
            return 0;
        *sector_bytes = file->sector_bytes;
        return 1;
    }
    return 0;
}

static uint32 archive_read_mounted_sectors(const CdlLOC *pos, void *dst, uint32 sectors)
{
    CdlLOC location = *pos;
    sint32 sector = CdPosToInt(&location);
    size_t i;
    if (!sectors)
        return 1;
    if (sector < 0)
        return 0;
    for (i = 0; i < sizeof(data_files) / sizeof(data_files[0]); ++i)
    {
        const DATA_FILE *file = &data_files[i];
        uint32 relative, available, count, bytes, offset;
        uint8 *output;
        FILE *stream;
        char path[256];
        if ((uint32)sector < file->sector)
            continue;
        relative = sector - file->sector;
        available = (file->size + 2047) / 2048;
        if (relative >= available)
            continue;
        if (sectors > available - relative)
            return 0;
        snprintf(path, sizeof(path), "DATA/%s", file->path);
        stream = xport_fopen(path, "rb");
        if (!stream)
            return 0;
        output = dst;
        for (count = 0; count < sectors; ++count)
        {
            if (archive_is_overlay_sector(file, relative + count))
            {
                memset(output, 0, 2048);
                output += 2048;
                continue;
            }
            offset = file->offset + (relative + count) * file->sector_bytes;
            if (file->sector_bytes == 2352)
                offset += 24;
            bytes = file->size - (relative + count) * 2048;
            if (file->sector_bytes == 2352 || bytes > 2048)
                bytes = 2048;
            if (fseek(stream, offset, SEEK_SET) || xport_fread(output, 1, bytes, stream) != bytes)
            {
                fclose(stream);
                return 0;
            }
            if (bytes < 2048)
                memset(output + bytes, 0, 2048 - bytes);
            output += 2048;
        }
        fclose(stream);
        return 1;
    }
    return 0;
}

static uint32 archive_load_data_tables(void)
{
    FILE *stream = xport_fopen("DATA/ENTRY.DAT", "rb");
    uint32 complete, sector = 0;
    size_t i;
    if (!stream)
        return 0;
    complete = xport_fread(archive.lengths, 1, 4096, stream) == 4096;
    if (complete)
        complete = xport_fread(archive.offsets, 1, 4096, stream) == 4096;
    fclose(stream);
    if (!complete)
        return 0;
    stream = xport_fopen("DATA/FILE.DAT", "rb");
    if (!stream)
        return 0;
    fclose(stream);
    for (i = 0; i < sizeof(data_files) / sizeof(data_files[0]); ++i)
    {
        if (!strcmp(data_files[i].path, "FILE.DAT"))
        {
            sector = data_files[i].sector;
            break;
        }
    }
    return sector;
}

sint32 archive_init(void)
{
    CdlLOC toc[24];
    size_t i;
    const XPORT_CD_SOURCE src = {NULL, disc_sectors, archive_read_data, archive_search_data, archive_close_data};
    if (!xport_cd_mount_source(&src) || !CdIntToPos(disc_sectors, &toc[0]))
        return 0;
    for (i = 0; i < 23; ++i)
    {
        if (!CdIntToPos(track_sectors[i], &toc[i + 1]))
            return 0;
    }
    return CdSetToc(toc, 23);
}

static uint8 *archive_allocate_read_buffer(uint32 bytes)
{
    uint8 *buffer = malloc(bytes);
    if (!buffer && bytes)
        abort();
    return buffer;
}

uint32 archive_resize_res_buffer(uint16 res, uint32 capacity)
{
    uint8 *buffer;
    uint32 offset;
    FUNCTION_MARKER(0x8004E130, "SLES_007.30");
    free(archive.buffer);
    archive.capacity = capacity;
    buffer = archive_allocate_read_buffer(capacity);
    offset = archive.offsets[res];
    archive.buffer = buffer;
    archive_rewind();
    archive.remaining = archive.lengths[res];
    archive_skip_bytes(offset);
    return 1;
}

uint32 archive_restore_res_buffer(uint8 *prev_buffer)
{
    FUNCTION_MARKER(0x8004E1C8, "SLES_007.30");
    free(prev_buffer);
    archive.capacity = 0x8000;
    archive.buffer = archive_allocate_read_buffer(0x8000);
    return archive_rewind();
}

uint32 archive_select_sector_res(uint16 res)
{
    uint32 len;
    FUNCTION_MARKER(0x8004E364, "SLES_007.30");
    free(archive.buffer);
    archive.buffer = NULL;
    len = archive.lengths[res];
    archive.next_sector = ((sint32)archive.offsets[res]) / 2048 + archive.start_sector;
    if (len & 0x7FF)
        len = ((len >> 11) + 1) << 11;
    archive.remaining = len;
    return 1;
}

uint32 archive_allocate_sector_buffer(uint32 capacity)
{
    FUNCTION_MARKER(0x8004E408, "SLES_007.30");
    archive.buffer = archive_allocate_read_buffer(capacity);
    return archive_rewind();
}

uint32 archive_read_next_sectors(void *dst, uint32 sectors)
{
    CdlLOC pos;
    uint32 next;
    FUNCTION_MARKER(0x8004E438, "SLES_007.30");
    CdIntToPos(archive.next_sector, &pos);
    while (!archive_read_data_sectors(&pos, dst, sectors))
    {
    }
    next = sectors + archive.next_sector;
    archive.next_sector = next;
    return next;
}

static uint32 archive_read_data_sectors(const CdlLOC *pos, void *dst, uint32 sectors)
{
    FUNCTION_MARKER(0x8004DA84, "SLES_007.30");
    return archive_read_mounted_sectors(pos, dst, sectors);
}

uint32 archive_init_res_buffer(void)
{
    uint8 *buffer;
    FUNCTION_MARKER(0x8004DCDC, "SLES_007.30");
    free(archive.buffer);
    archive.capacity = 0x8000;
    buffer = archive_allocate_read_buffer(0x8000);
    archive.buffer = buffer;
    return archive_rewind();
}

uint32 archive_get_res_size(uint32 res)
{
    FUNCTION_MARKER(0x8004DA68, "SLES_007.30");
    return archive.lengths[(res & 0xFFFF)];
}

static uint32 archive_copy_res_bytes(const uint8 *src, uint8 *dst, uint32 count)
{
    FUNCTION_MARKER(0x8004DA38, "SLES_007.30");
    uint32 result = count, remaining = count;
    if (remaining != 0)
    {
        do
        {
            result = *src++;
            *dst++ = (uint8)result;
        } while (--remaining != 0u);
    }
    return result;
}

uint32 archive_select_res(uint32 res)
{
    FUNCTION_MARKER(0x8004E0A0, "SLES_007.30");
    uint32 idx = res & 0xFFFF;
    sint32 offset = archive.offsets[idx];
    if (offset >= (sint32)archive.pos)
        offset -= archive.pos;
    else
        archive_rewind();
    archive.remaining = archive.lengths[idx];
    archive_skip_bytes(offset);
    return 1;
}

static void archive_skip_bytes(uint32 amount)
{
    uint32 available, remaining, pos, whole, remainder, sector, len;
    uint8 discard[2048];
    uint32 sectors;
    FUNCTION_MARKER(0x8004DF80, "SLES_007.30");
    if (amount)
    {
        available = archive.valid - archive.cursor;
        if ((sint32)available < (sint32)amount)
        {
            remaining = amount - available;
            pos = archive.pos;
            archive.cursor = available + archive.cursor;
            pos += available;
            archive.pos = pos;
            sectors = (sint32)remaining / 2048;
            whole = sectors << 11;
            remainder = remaining - whole;
            sector = archive.next_sector;
            archive.pos = whole + pos;
            archive.next_sector = sectors + sector;
            if (remainder)
            {
                len = archive.remaining;
                archive.remaining = 100000;
                archive_read_res(discard, remainder);
                archive.remaining = len;
            }
        }
        else
        {
            pos = archive.pos;
            archive.cursor = amount + archive.cursor;
            archive.pos = amount + pos;
        }
    }
}

uint32 archive_release_whole_res(void)
{
    FUNCTION_MARKER(0x8004E2C0, "SLES_007.30");
    uint8 *buffer;
    free(archive.buffer);
    buffer = archive_allocate_read_buffer(archive.capacity);
    archive.buffer = buffer;
    return archive_rewind();
}

uint8 *archive_read_whole_res(void)
{
    FUNCTION_MARKER(0x8004E308, "SLES_007.30");
    CdlLOC pos;
    uint32 sector = archive.next_sector, bytes = archive.remaining;
    CdIntToPos(sector, &pos);
    if (!archive_read_data_sectors(&pos, archive.buffer, bytes >> 11))
    {
#if defined(_DEBUG)
        fprintf(stderr, "Unable to read DATA resource at sector %u (%u bytes)\n", sector, bytes);
#endif
        abort();
    }
    return archive.buffer;
}

void archive_finish_res_read(void)
{
    FUNCTION_MARKER(0x8004E20C, "SLES_007.30");
}

uint32 archive_read_res(void *dst, uint32 size)
{
    FUNCTION_MARKER(0x8004DD18, "SLES_007.30");
    uint8 *buffer = archive.buffer, *output = dst;
    uint32 requested = size, file_remaining = archive.remaining, result;
    result = (sint32)file_remaining < (sint32)requested;
    if (result)
        requested = file_remaining;
    while (requested)
    {
        uint32 valid = archive.valid, cursor = archive.cursor, chunk;
        if (cursor == valid)
        {
            uint32 capacity = archive.capacity;
            CdlLOC pos;
            archive.cursor = 0;
            do
            {
                CdIntToPos(archive.next_sector, &pos);
            } while (!archive_read_data_sectors(&pos, buffer, (sint32)capacity / 2048));
            archive.valid = capacity;
            archive.next_sector += (sint32)capacity / 2048;
            valid = capacity;
        }
        chunk = requested;
        cursor = archive.cursor;
        if ((sint32)(valid - cursor) < (sint32)requested)
            chunk = valid - cursor;
        archive_copy_res_bytes(buffer + cursor, output, chunk);
        requested -= chunk;
        output += chunk;
        archive.cursor += chunk;
        archive.remaining -= chunk;
        result = chunk + archive.pos;
        archive.pos = result;
    }
    return result;
}

static uint32 archive_rewind(void)
{
    uint32 sector;
    FUNCTION_MARKER(0x8004DCAC, "SLES_007.30");
    sector = archive.start_sector;
    archive.valid = 0;
    archive.cursor = 0;
    archive.pos = 0;
    archive.next_sector = sector;
    return sector;
}

uint32 archive_prepare_whole_res(uint32 idx)
{
    uint8 *buffer;
    uint32 offset;
    uint32 len;
    FUNCTION_MARKER(0x8004E214, "SLES_007.30");
    buffer = archive.buffer;
    idx &= 0xFFFF;
    free(buffer);
    offset = archive.offsets[idx];
    if ((sint32)offset < 0)
        offset += 0x7FF;
    len = archive.lengths[idx];
    archive.next_sector = archive.start_sector + ((sint32)offset >> 11);
    if ((len & 0x7FF) != 0)
        len = ((len >> 11) + 1) << 11;
    archive.remaining = len;
    buffer = archive_allocate_read_buffer(len);
    archive.buffer = buffer;
    return 1;
}

void archive_skip_res_bytes(uint32 amount)
{
    FUNCTION_MARKER(0x8004DE84, "SLES_007.30");
    uint32 available, remaining, pos, whole, remainder, sector;
    uint8 discard[2048];
    uint32 sectors;
    if (!amount)
        return;
    available = archive.valid - archive.cursor;
    if ((sint32)available < (sint32)amount)
    {
        remaining = amount - available;
        pos = archive.pos;
        archive.cursor = available + archive.cursor;
        pos += available;
        archive.pos = pos;
        sectors = (sint32)remaining / 2048;
        whole = sectors << 11;
        remainder = remaining - whole;
        sector = archive.next_sector;
        archive.pos = whole + pos;
        archive.next_sector = sectors + sector;
        if (remainder)
        {
            archive_read_res(discard, remainder);
        }
    }
    else
    {
        pos = archive.pos;
        archive.cursor = amount + archive.cursor;
        archive.pos = amount + pos;
    }
}

uint32 archive_load_res_directory(void)
{
    uint32 sector;
    FUNCTION_MARKER(0x8004DBE4, "SLES_007.30");
    sector = archive_load_data_tables();
    if (!sector)
    {
#if defined(_DEBUG)
        fprintf(stderr, "Unable to load DATA/ENTRY.DAT or DATA/FILE.DAT\n");
#endif
        abort();
    }
    archive.start_sector = sector;
    return sector;
}

static uint8 mode_byte;
static sint32 reading;
static uint32 pending_sector[585];
static uint32 pending_bytes;
static uint32 next_sector;

static CdlCB music_prev_ready;
static sint32 music_track;
static uint8 music_ended;

static void archive_handle_music_ready(uint8 status, uint8 *result)
{
    if (status == CdlDataEnd && music_track)
        music_ended = 1;
    else if (music_prev_ready)
        music_prev_ready(status, result);
}

static sint32 archive_play_track(void)
{
    sint32 track = music.track;
    CdlCB prev = CdReadyCallback(archive_handle_music_ready);
    if (prev != archive_handle_music_ready)
        music_prev_ready = prev;
    music_ended = 0;
    music_track = track;
    /* Every Play restarts the extracted track as requested by the user */
    if (!CdPlay(0, &track, 0))
    {
        CdReadyCallback(music_prev_ready);
        music_track = 0;
        xport_message_error("Legend", "Cannot open the selected MUSIC track");
        abort();
    }
    return 1;
}

sint32 archive_is_music_finished(void)
{
    return music_track && music_ended;
}

sint32 archive_control_cd(uint8 command, uint8 *parameter, uint8 *result)
{
    if (command == CdlPlay && !parameter)
    {
        sint32 ok = archive_play_track();
        if (result)
            result[0] = ok ? CdlComplete : CdlDiskError;
        return ok;
    }
    sint32 ok = CdControlBPSX(command, parameter, result);
    if (ok && parameter && (command == 2 || command == 6 || command == 21 || command == 22 || command == 27))
        next_sector = CdPosToInt((CdlLOC *)parameter);
    if (ok && command == 14 && parameter)
        mode_byte = parameter[0];
    if (command == 2 || command == 6 || command == 27 || command == 9 || command == 8)
        pending_bytes = 0;
    if (command == 6 || command == 27)
        reading = ok;
    else if (command == 9 || command == 8)
        reading = 0;
    return ok;
}

sint32 archive_check_cd_ready(sint32 mode, uint8 *result)
{
    sint32 status = CdlNoIntr;
    if (mode != 0 && mode != 1)
        status = CdlDiskError;
    else if (reading)
    {
        uint32 bytes = (mode_byte & 0x20) ? 2340 : 2048;
        if (!pending_bytes)
        {
            /* Polling reads retain their position independently of XA playback */
            if (cd_read_sector_fifo_native(next_sector, mode_byte) && CdGetSector(pending_sector, bytes / 4))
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

sint32 archive_get_cd_sector(void *dst, uint32 words)
{
    if (!dst || words > 585 || archive_check_cd_ready(1, NULL) != CdlDataReady || words * 4 > pending_bytes)
        return 0;
    memcpy(dst, pending_sector, words * sizeof(uint32));
    pending_bytes = 0;
    return 1;
}
