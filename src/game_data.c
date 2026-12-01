#include "psx.h"
#include "psx_spu.h"
#include "xport.h"
#include <stdio.h>
#include <string.h>

typedef struct LegendDataFile
{
    const char *path;
    uint32 sector, size, sector_bytes, offset;
} LegendDataFile;

#include "game_data_files.inc"

static FILE *data_stream;
static const LegendDataFile *data_file;

static void data_close(void *context)
{
    if (data_stream)
        fclose(data_stream);
    data_stream = NULL;
    data_file = NULL;
}

static sint32 data_open(const LegendDataFile *file)
{
    char path[256];
    if (file == data_file && data_stream)
        return 1;
    data_close(NULL);
    snprintf(path, sizeof(path), "DATA/%s", file->path);
    data_stream = xport_fopen(path, "rb");
    if (!data_stream)
        return 0;
    data_file = file;
    return 1;
}

static CdlFILE *data_search(void *context, CdlFILE *result, const char *path)
{
    char name[256];
    size_t length = 0, i;
    while (*path == '/' || *path == '\\')
        ++path;
    while (*path && *path != ';')
    {
        char value = *path++;
        if (length + 1 >= sizeof(name))
            return NULL;
        if (value >= 'a' && value <= 'z')
            value -= 'a' - 'A';
        name[length++] = value == '\\' ? '/' : value;
    }
    if (*path && strcmp(path, ";1"))
        return NULL;
    name[length] = 0;
    for (i = 0; i < sizeof(legend_data_files) / sizeof(legend_data_files[0]); ++i)
    {
        const LegendDataFile *file = &legend_data_files[i];
        if (strcmp(name, file->path) || !data_open(file))
            continue;
        memset(result, 0, sizeof(*result));
        CdIntToPos((sint32)file->sector, &result->pos);
        result->size = file->size;
        snprintf(result->name, sizeof(result->name), "%s", name);
        return result;
    }
    return NULL;
}

static sint32 data_read(void *context, uint32 sector, uint8 buffer[2352], uint32 *sector_bytes)
{
    size_t i;
    for (i = 0; i < sizeof(legend_data_files) / sizeof(legend_data_files[0]); ++i)
    {
        const LegendDataFile *file = &legend_data_files[i];
        uint32 relative, bytes;
        if (sector < file->sector)
            continue;
        relative = sector - file->sector;
        if (relative >= (file->size + 2047u) / 2048u)
            continue;
        if (!data_open(file) || fseek(data_stream, file->offset + relative * file->sector_bytes, SEEK_SET))
            return 0;
        bytes = file->sector_bytes;
        if (bytes == 2048u && file->size - relative * 2048u < bytes)
            bytes = file->size - relative * 2048u;
        memset(buffer, 0, 2352);
        if (xport_fread(buffer + (file->sector_bytes == 2048u ? 24 : 0), 1, bytes, data_stream) != bytes)
            return 0;
        *sector_bytes = file->sector_bytes;
        return 1;
    }
    return 0;
}

uint32 legend_data_read_sectors(const CdlLOC *position, uint32 destination, uint32 sectors)
{
    CdlLOC location = *position;
    sint32 sector = CdPosToInt(&location);
    size_t i;
    if (!sectors)
        return 1;
    if (sector < 0)
        return 0;
    for (i = 0; i < sizeof(legend_data_files) / sizeof(legend_data_files[0]); ++i)
    {
        const LegendDataFile *file = &legend_data_files[i];
        uint32 relative, available, count, bytes, offset;
        uint8 *output;
        FILE *stream;
        char path[256];
        if ((uint32)sector < file->sector)
            continue;
        relative = (uint32)sector - file->sector;
        available = (file->size + 2047) / 2048;
        if (relative >= available)
            continue;
        if (sectors > available - relative)
            return 0;
        snprintf(path, sizeof(path), "DATA/%s", file->path);
        stream = xport_fopen(path, "rb");
        if (!stream)
            return 0;
        output = psx_addr(destination, sectors * 2048);
        for (count = 0; count < sectors; ++count)
        {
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

uint32 legend_data_load_tables(void)
{
    FILE *stream = xport_fopen("DATA/ENTRY.DAT", "rb");
    uint32 complete, sector = 0;
    size_t i;
    if (!stream)
        return 0;
    complete = xport_fread(psx_addr(0x800C1CFC, 4096), 1, 4096, stream) == 4096;
    if (complete)
        complete = xport_fread(psx_addr(0x800C5D68, 4096), 1, 4096, stream) == 4096;
    fclose(stream);
    if (!complete)
        return 0;
    stream = xport_fopen("DATA/FILE.DAT", "rb");
    if (!stream)
        return 0;
    fclose(stream);
    for (i = 0; i < sizeof(legend_data_files) / sizeof(legend_data_files[0]); ++i)
        if (!strcmp(legend_data_files[i].path, "FILE.DAT"))
        {
            sector = legend_data_files[i].sector;
            break;
        }
    return sector;
}

sint32 legend_data_init(void)
{
    CdlLOC toc[24];
    size_t i;
    const XPORT_CD_SOURCE source = {NULL, legend_disc_sectors, data_read, data_search, data_close};
    if (!xport_cd_mount_source(&source))
        return 0;
    if (!CdIntToPos((sint32)legend_disc_sectors, &toc[0]))
        return 0;
    for (i = 0; i < 23; ++i)
        if (!CdIntToPos((sint32)legend_track_sectors[i], &toc[i + 1]))
            return 0;
    return CdSetToc(toc, 23);
}
