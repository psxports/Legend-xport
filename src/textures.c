#include "textures.h"
#include "archive.h"

#include <stdlib.h>
#include <string.h>

static uint32 textures_save_map_tex(uint32 idx);
static uint32 textures_remove_map_tex(void);
static uint32 textures_find_free_page_run(const uint8 *occupied, uint32 required);
static uint32 textures_register_pal(uint32 image, uint32 format, uint32 untinted);

TEXTURE_BANK tex_bank;

typedef struct TEXTURE_INFO
{
    uint32 offset;
    uint16 format, count;
    uint16 pals[40];
} TEXTURE_INFO;

static TEXTURE_INFO tex_info[172];
static uint16 tex_count;

uint32 textures_load_tex_info(void)
{
    FUNCTION_MARKER(0x80014378, "SLES_007.30");
    uint32 positions[172];
    uint32 old_pos = 0, offset = 0;
    archive_select_res(795);
    archive_read_res(&tex_count, 2);
    if (tex_count > 172)
        abort();
    archive_read_res(positions, 4 * tex_count);
    archive_finish_res_read();
    archive_select_res(795);
    for (uint32 i = 0; i < tex_count; ++i)
    {
        uint32 pos = 4 * i + positions[i] + 6;
        TEXTURE_INFO *info = &tex_info[i];
        archive_skip_res_bytes(pos - old_pos);
        archive_read_res(&info->format, 2);
        old_pos = pos + 2;
        info->offset = offset;
        if (info->format < 2)
        {
            archive_read_res(&info->count, 2);
            if (info->count > 40)
                abort();
            archive_read_res(info->pals, 2 * info->count);
            old_pos += 2 + 2 * info->count;
            offset += info->format ? 0x10000 : 0x8000;
        }
        else if (info->format == 2)
            offset += 0x20000;
        archive_finish_res_read();
    }
    return 0;
}

typedef struct MAP_TEXTURE
{
    TEXTURE_PAGE page;
    uint32 pixels[8192];
} MAP_TEXTURE;

static MAP_TEXTURE map_texs[8];
static uint8 map_tex_count;

uint32 textures_reserve_map_pages(uint32 page_count)
{
    FUNCTION_MARKER(0x80012F20, "SLES_007.30");
    uint16 idx = 0;
    uint16 remaining = (uint16)page_count;
    uint32 result;
    while (idx < tex_bank.saved_pages)
    {
        uint32 slot = idx++;
        if (tex_bank.pages[slot].format == 0 && remaining != 0)
        {
            remaining = (uint16)(remaining - 1);
            textures_save_map_tex(slot);
        }
    }
    do
    {
        result = (uint16)textures_remove_map_tex();
    } while (result != 0);
    return result;
}

uint32 textures_restore_map_pages(void)
{
    FUNCTION_MARKER(0x80012FBC, "SLES_007.30");
    for (uint32 i = 0; i < map_tex_count; ++i)
    {
        MAP_TEXTURE *saved = &map_texs[i];
        PSX_RECT rect;
        uint32 x, y;
        textures_get_page_coordinates(saved->page.slot, &x, &y);
        rect.x = (sint16)x;
        rect.y = (sint16)y;
        rect.w = 64;
        rect.h = 256;
        LoadImagePSX(&rect, saved->pixels);
        DrawSync(0);
        tex_bank.pages[tex_bank.saved_pages++] = saved->page;
    }
    map_tex_count = 0;
    return 0;
}

uint32 textures_reset_tex_counts(void)
{
    FUNCTION_MARKER(0x80014848, "SLES_007.30");
    uint32 first;
    first = tex_bank.saved_pals;
    tex_bank.pal_count = (uint16)first;
    tex_bank.page_count = tex_bank.saved_pages;
    return first;
}

uint32 textures_find_tex_space(uint32 format)
{
    uint8 occupied[20] = {0};
    static const uint16 requirements[] = {1, 2, 4};
    uint32 idx = 0;
    uint32 result;
    uint32 required;

    FUNCTION_MARKER(0x800125FC, "SLES_007.30");

    while ((uint16)idx < tex_bank.page_count)
    {
        uint32 type = tex_bank.pages[(uint16)idx].format;
        uint32 slot = tex_bank.pages[(uint16)idx].slot;
        uint32 width;
        if (type < 3)
        {
            width = 1u << type;
            /* Constructor and snapshot-restored slots belong to the two ten-slot banks */
            if (slot >= sizeof(occupied))
                abort();
            /* Trailing marks past slot nineteen affect only unused original locals */
            while (width != 0)
            {
                if (slot < sizeof(occupied))
                    occupied[slot] = 1;
                ++slot;
                --width;
            }
        }
        ++idx;
    }
    format &= 0xFFFF;
    /* Reviewed texture resources use only the three original formats */
    if (format >= 3)
        abort();
    required = requirements[format];
    result = (uint16)textures_find_free_page_run(occupied, required);
    if (result == 0xFFFF)
    {
        result = (uint16)textures_find_free_page_run(occupied + 10, required);
        if (result != 0xFFFF)
            return (uint16)(result + 10);
    }
    return result;
}

uint32 textures_retain_tex_counts(void)
{
    FUNCTION_MARKER(0x80014860, "SLES_007.30");
    uint32 first = tex_bank.pal_count, second = tex_bank.page_count;
    tex_bank.saved_pals = (uint16)first;
    tex_bank.saved_pages = (uint16)second;
    return first;
}

static uint32 textures_save_map_tex(uint32 idx)
{
    FUNCTION_MARKER(0x80012CB0, "SLES_007.30");
    MAP_TEXTURE *saved = &map_texs[map_tex_count];
    uint32 x, y;
    PSX_RECT rect;
    saved->page = tex_bank.pages[(uint16)idx];
    textures_get_page_coordinates(saved->page.slot, &x, &y);
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = 64;
    rect.h = 256;
    StoreImage(&rect, saved->pixels);
    DrawSync(0);
    return ++map_tex_count;
}

static uint32 textures_remove_map_tex(void)
{
    FUNCTION_MARKER(0x80012DD4, "SLES_007.30");
    uint32 candidate, idx, count, j;
    if (!map_tex_count)
        return 0;
    for (candidate = 0; candidate < map_tex_count; ++candidate)
    {
        count = tex_bank.saved_pages;
        for (idx = 0; idx < count; ++idx)
        {
            if (tex_bank.pages[idx].slot != map_texs[candidate].page.slot)
            {
                count = tex_bank.saved_pages;
                continue;
            }
            for (j = idx; j < tex_bank.saved_pages - 1u; ++j)
            {
                tex_bank.pages[j] = tex_bank.pages[j + 1];
            }
            tex_bank.saved_pages = (uint16)(tex_bank.saved_pages - 1);
            return 1;
        }
    }
    return 0;
}

uint32 textures_register_tex(uint32 image, uint32 requested_slot)
{
    FUNCTION_MARKER(0x800127C8, "SLES_007.30");
    uint32 slot, format, count, i, allocation, x, y;
    image = (uint16)image;
    requested_slot = (uint16)requested_slot;
    for (slot = 0; slot < tex_bank.page_count; ++slot)
    {
        if (tex_bank.pages[slot].image == image)
            return (uint16)slot;
    }
    if (tex_bank.page_count == 22)
        return 0;
    if (image >= tex_count)
        abort();
    const TEXTURE_INFO *info = &tex_info[image];
    format = info->format;
    if (format != 2)
    {
        count = info->count;
        if (count >= 41)
            count = 40;
        for (i = 0; i < count; ++i)
        {
            uint32 pal = textures_register_pal(info->pals[i], format, 0);
            tex_bank.variants[tex_bank.page_count][i] = (uint8)pal;
        }
    }
    slot = tex_bank.page_count;
    tex_bank.pages[slot].format = (uint8)format;
    tex_bank.pages[slot].image = (uint16)image;
    allocation = requested_slot;
    if (allocation == 0xFFFF)
        allocation = (uint16)textures_find_tex_space(format);
    if (requested_slot != 0xFFFF || allocation != 0xFFFF)
    {
        textures_get_page_coordinates(allocation, &x, &y);
        tex_bank.pages[tex_bank.page_count].slot = (uint8)allocation;
        allocation = GetTPage(format, 0, x, y);
        tex_bank.pages[tex_bank.page_count].page = (uint16)allocation;
    }
    slot = tex_bank.page_count;
    tex_bank.page_count = (uint16)(slot + 1);
    return slot;
}

static void textures_decode_page(uint32 *pixels)
{
    FUNCTION_MARKER(0x800129B4, "SLES_007.30");
    for (uint32 i = 0; i < 8192; ++i)
    {
        pixels[i] ^= 0x12345678;
    }
}

void textures_upload_tex_pages(void)
{
    FUNCTION_MARKER(0x800129E8, "SLES_007.30");
    static uint32 pixels[32768];
    const TEXTURE_PAGE *pending[172] = {0};
    uint32 offset = 0;
    for (uint32 i = tex_bank.saved_pages; i < tex_bank.page_count; ++i)
    {
        uint16 image = tex_bank.pages[i].image;
        if (image == 0xFFFF)
            continue;
        if (image >= tex_count)
            abort();
        pending[image] = &tex_bank.pages[i];
    }
    archive_select_res(796);
    for (uint32 id = 0; id < tex_count; ++id)
    {
        if (!pending[id])
            continue;
        const TEXTURE_INFO *info = &tex_info[id];
        uint32 x, y;
        PSX_RECT rect;
        archive_skip_res_bytes(info->offset - offset);
        textures_get_page_coordinates(pending[id]->slot, &x, &y);
        rect.x = (sint16)x;
        rect.y = (sint16)y;
        rect.h = 256;
        if (info->format > 2)
            abort();
        uint32 bytes = 0x8000u << info->format;
        archive_read_res(pixels, bytes);
        offset = info->offset + bytes;
        rect.w = (sint16)(64u << info->format);
        if (!info->format)
            textures_decode_page(pixels);
        LoadImagePSX(&rect, pixels);
        DrawSync(0);
    }
    archive_finish_res_read();
}

static uint32 textures_find_free_page_run(const uint8 *occupied, uint32 required)
{
    uint32 start;
    uint32 scan;
    uint32 count;
    FUNCTION_MARKER(0x8001257C, "SLES_007.30");
    required &= 0xFFFF;
    start = 0;
    for (;;)
    {
        if ((uint32)occupied[(uint16)start] == 0)
        {
            scan = start;
            count = 0;
            for (;;)
            {
                if ((uint16)scan >= 10)
                    break;
                ++scan;
                ++count;
                /* The original lookahead at ten cannot change the returned count */
                if ((uint16)scan == 10)
                    break;
                if ((uint32)occupied[(uint16)scan] != 0)
                    break;
            }
            if ((uint16)count >= required)
                return (uint16)start;
        }
        ++start;
        if ((uint16)start >= 10)
            return 0xFFFF;
    }
}

uint32 textures_get_page_coordinates(uint32 allocation, uint32 *x, uint32 *y)
{
    FUNCTION_MARKER(0x80012780, "SLES_007.30");
    allocation = (uint16)allocation;
    if (allocation >= 10)
    {
        *x = (uint16)(allocation - 10) + 6;
        *y = 256;
    }
    else
    {
        *x = allocation + 6;
        *y = 0;
    }
    *x <<= 6;
    return *x;
}

static struct
{
    uint16 small_count, large_count;
    uint16 colors16[636][16];
    uint16 colors256[2][256];
} pal_data;

uint32 textures_load_pal_bank(void)
{
    FUNCTION_MARKER(0x800142CC, "SLES_007.30");
    uint32 size = archive_get_res_size(2);
    uint32 result = archive_select_res(2);
    if ((sint32)result >= 0)
    {
        if (size != sizeof(pal_data))
            abort();
        result = archive_read_res(&pal_data, size);
        if (pal_data.small_count != 636 || pal_data.large_count != 2)
            abort();
        archive_finish_res_read();
    }
    return result;
}

static uint32 textures_get_clut_pos(uint32 clut, uint32 *x, uint32 *y)
{
    FUNCTION_MARKER(0x80011DC0, "SLES_007.30");
    *y = (uint16)clut >> 6;
    *x = 16 * (clut & 63);
    return *y;
}

static uint32 textures_upload_small_pal(uint32 id, PSX_RECT *rect)
{
    FUNCTION_MARKER(0x80011D3C, "SLES_007.30");
    if (id >= pal_data.small_count)
        abort();
    LoadImagePSX(rect, (uint32 *)pal_data.colors16[id]);
    return DrawSync(0);
}

static uint32 textures_upload_large_pal(uint32 id, PSX_RECT *rect)
{
    FUNCTION_MARKER(0x80011D78, "SLES_007.30");
    if (id >= pal_data.large_count)
        abort();
    LoadImagePSX(rect, (uint32 *)pal_data.colors256[id]);
    return DrawSync(0);
}

static uint32 textures_tint_pal(const uint16 *input, uint16 *output, uint32 sat, uint32 redmin, uint32 greenmin, uint32 bluemin, uint32 count)
{
    FUNCTION_MARKER(0x800121A4, "SLES_007.30");
    uint32 remaining = count - 1, result = bluemin << 16;
    if ((uint16)count)
    {
        do
        {
            uint32 pixel = *input, flag = pixel & 0x8000;
            sint32 r = pixel & 31, g = pixel >> 5 & 31, b = pixel >> 10 & 31;
            ++input;
            if (flag)
            {
                sint32 avg = (r + g + b) / 3;
                b = (sint32)((b - avg) * sat) / 128 + avg;
                g = (sint32)((g - avg) * sat) / 128 + avg;
                r = (sint32)((r - avg) * sat) / 128 + avg;
                if (b < (sint16)bluemin)
                    b = (sint16)bluemin;
                if (r < (sint16)redmin)
                    r = (sint16)redmin;
                if (g < (sint16)greenmin)
                    g = (sint16)greenmin;
                if (b >= 32)
                    b = 31;
                if (g >= 32)
                    g = 31;
                if (r >= 32)
                    r = 31;
            }
            *output++ = (uint16)(flag | (uint32)b << 10 | (uint32)g << 5 | r);
            result = (uint16)remaining;
        } while ((uint16)remaining-- != 0u);
    }
    return result;
}

static void textures_copy_pal(const uint16 *input, uint16 *output, uint32 count)
{
    FUNCTION_MARKER(0x800122F4, "SLES_007.30");
    count = (uint16)count;
    while (count)
    {
        uint32 val = *input;
        ++input;
        --count;
        *output++ = (uint16)val;
    }
}

static uint32 textures_register_pal(uint32 image, uint32 format, uint32 untinted)
{
    FUNCTION_MARKER(0x80011DDC, "SLES_007.30");
    uint8 occupied[10][24] = {
        {0},
    };
    uint32 i, row, column, x = 0, y = 0, packed, count, next_count;
    PSX_RECT rect;
    image = (uint16)image;
    format = (uint16)format;
    untinted = (uint16)untinted;
    for (i = 0; (uint16)i < tex_bank.pal_count; ++i)
    {
        uint32 pos_x, pos_y;
        uint32 len;
        if (tex_bank.pals[(uint16)i].image == image && tex_bank.pals[(uint16)i].format == format && tex_bank.pals[(uint16)i].untinted == untinted)
            return (uint16)i;
        textures_get_clut_pos(tex_bank.pals[(uint16)i].clut, &pos_x, &pos_y);
        pos_y -= 502;
        pos_x /= 16;
        len = (uint32)tex_bank.pals[(uint16)i].format ? 16 : 1;
        /* Registered CLUTs come from the two bounded palette allocators */
        if (pos_y >= 10 || pos_x + len > 24)
            abort();
        for (column = 0; column < len; ++column)
        {
            occupied[pos_y][pos_x + column] = 1;
        }
    }
    if (tex_bank.pal_count == 240)
        return 0;
    for (row = 0; row < 10; ++row)
    {
        if (format == 1)
        {
            uint32 empty = 0;
            for (column = 0; column < 16; ++column)
            {
                if (!occupied[row][column])
                    ++empty;
            }
            if (empty == 16 && !y)
            {
                y = row + 502;
                x = 0;
            }
        }
        else
        {
            for (column = 0; column < 24; ++column)
            {
                if (!occupied[row][column] && !y)
                {
                    y = row + 502;
                    x = 16 * column;
                }
            }
        }
    }
    if (!y)
        return 0;
    packed = GetClut(x, y);
    count = tex_bank.pal_count;
    tex_bank.pals[count].format = (uint8)format;
    next_count = tex_bank.pal_count;
    tex_bank.pals[count].image = (uint16)image;
    tex_bank.pals[next_count].clut = (uint16)packed;
    tex_bank.pals[next_count].untinted = (uint8)untinted;
    rect.x = x;
    rect.y = y;
    rect.w = format ? 256 : 16;
    rect.h = 1;
    if (format)
        textures_upload_large_pal(image, &rect);
    else
        textures_upload_small_pal(image, &rect);
    count = tex_bank.pal_count;
    tex_bank.pal_count = (uint16)(count + 1);
    return count;
}

void textures_upload_tinted_pals(uint32 sat, uint32 r_min, uint32 g_min, uint32 b_min)
{
    FUNCTION_MARKER(0x80012330, "SLES_007.30");
    static uint16 output[384 * 10];
    uint32 i;
    PSX_RECT rect;
    for (i = 0; (uint16)i < tex_bank.pal_count; ++i)
    {
        const TEXTURE_PALETTE *pal = &tex_bank.pals[i];
        uint32 image = pal->image, x, y, count;
        uint16 *dst;
        const uint16 *src;
        textures_get_clut_pos(pal->clut, &x, &y);
        y -= 502;
        if (pal->format)
        {
            if (image >= pal_data.large_count)
                abort();
            src = pal_data.colors256[image];
            count = 256;
        }
        else
        {
            if (image >= pal_data.small_count)
                abort();
            src = pal_data.colors16[image];
            count = 16;
        }
        dst = output + 384 * y + x;
        if (pal->untinted)
            textures_copy_pal(src, dst, count);
        else
        {
            textures_tint_pal(src, dst, sat, ((sint16)r_min), ((sint16)g_min), ((sint16)b_min), count);
        }
    }
    rect.x = 0;
    rect.y = 502;
    rect.w = 384;
    rect.h = 10;
    LoadImagePSX(&rect, (uint32 *)output);
    DrawSync(0);
}

uint32 textures_upload_background_pal(uint32 format, sint32 mode, uint16 *data)
{
    FUNCTION_MARKER(0x800130FC, "SLES_007.30");
    uint8 occupied[10][24] = {
        {0},
    };
    PSX_RECT rect;
    uint32 x, y, slot, i, j, chosen_x = 0, chosen_y = 0, handle, width;
    format = (uint16)format;
    mode = (uint16)mode;
    for (slot = 0; slot < tex_bank.pal_count; ++slot)
    {
        textures_get_clut_pos(tex_bank.pals[slot].clut, &x, &y);
        y -= 502;
        x /= 16;
        uint32 len = tex_bank.pals[slot].format ? 16 : 1;
        /* Registered CLUTs come from the two bounded palette allocators */
        if (y >= 10 || x >= 24 || len > 24 - x)
            abort();
        for (j = 0; j < len; ++j)
        {
            occupied[y][x + j] = 1;
        }
    }
    if (tex_bank.pal_count == 240)
        return 0;
    for (i = 0; i < 10; ++i)
    {
        if (format == 1)
        {
            uint32 empty = 0;
            for (j = 0; j < 16; ++j)
            {
                if (!occupied[i][j])
                    ++empty;
            }
            if (empty == 16 && !chosen_y)
            {
                chosen_y = i + 502;
                chosen_x = 0;
            }
        }
        else
        {
            for (j = 0; j < 24; ++j)
            {
                if (!occupied[i][j] && !chosen_y)
                {
                    chosen_y = i + 502;
                    chosen_x = 16 * j;
                }
            }
        }
    }
    if (!chosen_y)
        return 0;
    handle = GetClut(chosen_x, chosen_y);
    slot = tex_bank.pal_count;
    tex_bank.pals[slot].image = 0xFFFF;
    tex_bank.pals[slot].format = (uint8)format;
    tex_bank.pals[tex_bank.pal_count].clut = (uint16)handle;
    width = format ? 256 : 16;
    rect.x = chosen_x;
    rect.y = chosen_y;
    rect.w = width;
    rect.h = 1;
    if (!mode)
        for (i = 0; i < width; ++i)
        {
            data[i] |= 0x8000;
        }
    LoadImagePSX(&rect, (uint32 *)data);
    DrawSync(0);
    slot = tex_bank.pal_count;
    tex_bank.pal_count = (uint16)(slot + 1);
    return slot;
}

static SPRITE_DEFINITION sprs[SPRITE_CAPACITY];
static SPRITE_DEFINITION map_backup[SPRITE_CAPACITY];

SPRITE_DEFINITION *textures_get_spr_definition(uint32 idx)
{
    if (idx >= SPRITE_CAPACITY)
        abort();
    return &sprs[idx];
}

void textures_save_map_sprs(void)
{
    FUNCTION_MARKER(0x80018B38, "SLES_007.30");
    memcpy(map_backup, sprs, sizeof(sprs));
}

void textures_restore_map_sprs(void)
{
    FUNCTION_MARKER(0x80018BD8, "SLES_007.30");
    memcpy(sprs, map_backup, sizeof(sprs));
}

uint32 textures_remap_spr_pals(uint16 first, uint16 last)
{
    uint16 cur = first, pal, candidate, count, mapped;
    SPRITE_DEFINITION *desc;
    FUNCTION_MARKER(0x800150E4, "SLES_007.30");
    if (last < cur)
        return 1;
    do
    {
        desc = textures_get_spr_definition(cur);
        ++cur;
        pal = 0;
        count = tex_bank.pal_count;
        mapped = desc->clut;
        candidate = 0;
        while (candidate < count)
        {
            if (tex_bank.pals[candidate].clut == mapped)
                pal = candidate;
            ++candidate;
        }
        mapped = textures_register_pal(tex_bank.pals[pal].image, tex_bank.pals[pal].format, 1);
        desc->clut = tex_bank.pals[mapped].clut;
    } while (cur <= last);
    return 1;
}

uint32 textures_load_spr_bank(uint32 file, uint32 slot, uint32 maximum)
{
    uint16 count, lookup[32], rec[8];
    uint32 idx, variant, result;
    file = (uint16)file;
    slot = (uint16)slot;
    maximum = (uint16)maximum;
    FUNCTION_MARKER(0x80014F0C, "SLES_007.30");
    result = archive_select_res(file);
    if ((sint32)result < 0)
        return result;
    archive_read_res(&count, 2);
    archive_read_res(lookup, 64);
    if (count >= maximum)
        count = (uint16)maximum;
    if ((sint32)(SPRITE_CAPACITY - slot) < count)
        count = (uint16)(SPRITE_CAPACITY - slot);
    result = count;
    if (count)
    {
        --count;
        do
        {
            archive_read_res(rec, 16);
            idx = (uint16)textures_register_tex(lookup[rec[0]], 0xFFFF);
            variant = tex_bank.pages[idx].format == 2 ? 0 : tex_bank.variants[idx][rec[1]];
            SPRITE_DEFINITION *entry = textures_get_spr_definition(slot);
            entry->page = tex_bank.pages[idx].page;
            entry->clut = tex_bank.pals[variant].clut;
            entry->u = rec[2];
            entry->v = rec[3];
            entry->width = rec[4];
            entry->height = rec[5];
            entry->origin_x = rec[6];
            entry->origin_y = rec[7];
            result = count - 1;
            ++slot;
            if (!count)
            {
                count = 0xFFFF;
                break;
            }
            --count;
        } while (1);
    }
    archive_finish_res_read();
    return result;
}
