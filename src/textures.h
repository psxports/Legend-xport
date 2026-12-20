#ifndef TEXTURES_H
#define TEXTURES_H

#include "psx.h"

typedef struct SPRITE_DEFINITION
{
    uint16 page, clut;
    uint16 u, v;
    uint16 width, height;
    uint16 origin_x, origin_y;
} SPRITE_DEFINITION;

typedef struct TEXTURE_PAGE
{
    uint16 image, page;
    uint8 format, slot;
} TEXTURE_PAGE;

typedef struct TEXTURE_PALETTE
{
    uint16 image, clut;
    uint8 format, untinted;
} TEXTURE_PALETTE;

typedef struct TEXTURE_BANK
{
    TEXTURE_PAGE pages[22];
    TEXTURE_PALETTE pals[240];
    uint8 variants[22][40];
    uint16 page_count, pal_count;
    uint16 saved_pages, saved_pals;
    uint16 background_left[3], background_right[3];
} TEXTURE_BANK;

enum
{
    SPRITE_CAPACITY = 350
};

extern TEXTURE_BANK tex_bank;

uint32 textures_load_tex_info(void);
uint32 textures_reserve_map_pages(uint32 page_count);
uint32 textures_restore_map_pages(void);
uint32 textures_reset_tex_counts(void);
uint32 textures_find_tex_space(uint32 format);
uint32 textures_retain_tex_counts(void);
uint32 textures_register_tex(uint32 image, uint32 requested_slot);
void textures_upload_tex_pages(void);
uint32 textures_get_page_coordinates(uint32 allocation, uint32 *x, uint32 *y);
uint32 textures_load_pal_bank(void);
void textures_upload_tinted_pals(uint32 sat, uint32 r_min, uint32 g_min, uint32 b_min);
uint32 textures_upload_background_pal(uint32 format, sint32 mode, uint16 *data);
SPRITE_DEFINITION *textures_get_spr_definition(uint32 idx);
void textures_save_map_sprs(void);
void textures_restore_map_sprs(void);
uint32 textures_load_spr_bank(uint32 file, uint32 slot, uint32 maximum);

#endif
