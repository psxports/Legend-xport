#include "ovl_map_credits.h"
#include "hd.h"
#include "audio.h"
#include "controls.h"
#include "display.h"
#include "hud.h"
#include "player.h"
#include "scenery.h"
#include "textures.h"

#include "xport.h"

static uint8 *world_map_get_packet(void)
{
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    return packet;
}

static void world_map_link_packet(uint8 *packet, uint32 depth)
{
    AddPrim((game_frame.ordering_table + depth), packet);
}

static void world_map_draw_quad(sint32 x0, sint32 y0, sint32 x1, sint32 y1, uint32 colors)
{
    uint8 *packet = world_map_get_packet();
    uint32 i;
    POLY_G4 *poly = (void *)packet;
    setPolyG4(poly);
    poly->p[0].rgbc.code = 58;
    for (i = 0; i < 4; ++i)
    {
        poly->p[i].rgbc.r = (colors & 1u << i) ? 255 : 0;
        poly->p[i].rgbc.g = (colors & 1u << i) ? 255 : 0;
        poly->p[i].rgbc.b = (colors & 1u << i) ? 128 : 0;
        poly->p[i].xy.x = (i & 1) ? x1 : x0;
        poly->p[i].xy.y = (i & 2) ? y1 : y0;
    }
    world_map_link_packet(packet, 2498);
}

static void world_map_draw_tile(sint32 x, sint32 y, uint32 width, uint32 height, uint32 shade, uint32 command, uint32 depth)
{
    uint8 *packet = world_map_get_packet();
    TILE *tile = (void *)packet;
    setTile(tile);
    tile->rgbc.code = command;
    tile->rgbc.r = shade;
    tile->rgbc.g = shade;
    tile->rgbc.b = shade;
    tile->p[0].x = x;
    tile->p[0].y = y;
    tile->w = width;
    tile->h = height;
    world_map_link_packet(packet, depth);
}

static void world_map_set_draw_mode(uint32 depth)
{
    uint8 *packet = world_map_get_packet();
    SetDrawMode((void *)(packet), 1, 1, (uint16)(game_frame.blend_pages[2]), NULL);
    world_map_link_packet(packet, depth);
}

static sint16 world_map_approach(sint16 cur, sint16 target)
{
    sint32 difference = (sint16)(target - (uint32)cur), step = difference >> 5;
    if (!step && difference)
        step = difference < 0 ? -1 : 1;
    return (sint16)(cur + step);
}

static void world_map_draw_marker(sint32 x, sint32 y)
{
    display_draw_spr(((sint16)x), ((sint16)y), 17, 132);
}

static void world_map_draw_character(sint32 x, sint32 y, uint32 pose)
{
    sint32 left = (sint16)(x - 55), top = (sint16)(y - 212);
    display_draw_spr(((sint16)x), ((sint16)y), 16, pose ? 131 : 130);
    display_draw_spr(left, top, 16, 127);
    display_draw_spr(left + 150, top + 83, 16, 128);
    display_draw_spr(left + 1, top + 1, 16, 129);
}

void world_map_show(uint32 dst, uint32 bonus)
{
    sint32 bounce = 0, scroll_x = 0, scroll_y = -256, target_x, target_y, x, y;
    sint16 state = 0, hold = 0;
    uint16 fade = 0, offset = 288, vel = 0;

    static const struct
    {
        uint16 x, y;
    } markers[] = {
        {72,  432},
        {196, 375},
        {301, 323},
        {431, 263},
        {588, 201},
        {196, 375},
    };

    static const char *const regions[] = {"FOREST", "CITY", "ARENA", "EVIL CHURCH", "DARK FORTRESS", "BONUS STAGE", "LOADING NOW..."};
    char part[] = "PART - 1";
    const char *text;
    uint32 finished = 0, i;
    dst = (uint16)dst;
    bonus = (uint16)bonus;
    game_frame.number = 0;
    textures_reset_tex_counts();
    game_frame.buffer = 0;
    display_reset_clock();
    scenery_load_background(12, 0, 0);
    scenery_load_background(13, 1, 0);
    scenery_load_background(14, 2, 0);
    textures_load_spr_bank(15, 0, 1000);
    textures_upload_tex_pages();
    game_frame.fade_level = 254;
    game_frame.fade_step = -16;
    game_frame.fade_blend = 2;
    display_set_frame_clear_color(1, 140, 136, 129);
    part[7] = (char)(bonus + 49);
    audio_set_fade(256, 0, 256, 0);
    audio_reset_sound_queue();
    do
    {
        controls_poll_pads();
        display_begin_frame();
        hd_set_menu();
        ClearOTagR(game_frame.ordering_table, 2500);
        if (vel)
        {
            sint16 pos = (sint16)(bounce + vel);
            bounce += (sint16)vel;
            if ((sint16)vel > 0)
            {
                if (pos >= (sint16)vel)
                    vel = (uint16)(1 - vel);
            }
            else if ((sint16)vel >= pos)
                vel = (uint16)~vel;
            if (!vel)
                bounce = 0;
        }
        if (fade)
        {
            uint32 depth = fade == 255 ? 0 : 2;
            sint32 center;
            text = regions[dst];
            center = (sint16)(192 - ((sint32)hud_measure_text(text) >> 1));
            hud_draw_text(center, 68, text, fade >> 1, fade >> 1, fade >> 1, depth);
            hud_draw_text(center + 4, 64, text, 0, 0, fade >> 2, 2);
            text = part;
            center = (sint16)(192 - ((sint32)hud_measure_text(text) >> 1));
            hud_draw_text(center, 88, text, fade >> 1, 0, 0, depth);
            hud_draw_text(center + 4, 84, text, 0, 0, fade >> 2, 2);
            world_map_draw_tile(0, 0, 384, 256, fade, 98, 1);
            world_map_set_draw_mode(1);
        }
        if (fade != 255)
        {
            if (dst < 5)
            {
                scenery_draw_background((sint16)scroll_x + 320, (sint16)(scroll_y + (sint16)bounce), 2499, 0);
                y = scroll_y + (sint16)bounce + 256;
                scenery_draw_background((sint16)scroll_x, y, 2499, 1);
                scenery_draw_background((sint16)scroll_x + 320, y, 2499, 2);
                world_map_draw_quad(0, 0, 384, 32, 3);
                world_map_draw_quad(0, 224, 384, 256, 12);
                world_map_draw_quad((sint16)scroll_x + 608, 0, (sint16)scroll_x + 640, 256, 10);
                world_map_draw_tile((sint16)scroll_x + 640, 0, 128, 256, 0, 96, 2498);
                world_map_draw_quad((sint16)scroll_x, 0, (sint16)scroll_x + 32, 256, 5);
                world_map_draw_tile((sint16)scroll_x - 128, 0, 128, 256, 0, 96, 2498);
                world_map_set_draw_mode(2498);
                text = "MAP OF THE WORLD";
                x = (sint16)(192 - ((sint32)hud_measure_text(text) >> 1));
                hud_draw_text(x, 12, text, 128, 128, 128, 0);
                for (i = 0; (sint16)i < (sint16)(dst + (bonus ? 1 : 0)); ++i)
                {
                    world_map_draw_marker((sint16)markers[i].x + (sint16)scroll_x, (sint16)markers[i].y + scroll_y + (sint16)bounce);
                }
            }
            for (i = 0; i < 2; ++i)
            {
                PLAYER *actor = &players[i];
                if (actor->active)
                {
                    uint32 tex = 4 * actor->character + 118;
                    x = (sint16)(224 * i + 72);
                    display_draw_spr(x, 248, 0, tex);
                    display_draw_blended_spr(x | 4, 244, 0, tex, 32, 32, 32, 1);
                }
            }
        }
        target_x = (sint16)(192 - markers[dst].x);
        target_y = (sint16)(200 - markers[dst].y);
        scroll_x = world_map_approach((sint16)scroll_x, (sint16)target_x);
        scroll_y = world_map_approach((sint16)scroll_y, (sint16)target_y);
        x = offset + markers[dst].x + scroll_x;
        y = markers[dst].y + (uint16)scroll_y - offset;
        switch (state)
        {
            case 0:
                if ((sint16)scroll_x == target_x && (sint16)scroll_y == target_y)
                {
                    state = 1;
                    audio_queue_sound(1, (uint16)audio_find_sound_voice(), 21, 800, 32000, 512);
                }
                break;
            case 1:
                world_map_draw_character(x, y, 0);
                offset = (uint16)(offset - 32);
                if (!offset)
                {
                    state = 2;
                    vel = 8;
                    hold = 0;
                    audio_queue_sound(1, (uint16)audio_find_sound_voice(), 1, 1000, 32000, 512);
                }
                break;
            case 2:
                world_map_draw_character(x, y + bounce, 1);
                world_map_draw_marker(markers[dst].x + scroll_x, markers[dst].y + scroll_y + bounce);
                if (!vel && !(sint16)bounce && ++hold >= 50)
                    state = 3;
                break;
            case 3:
                world_map_draw_character(x, y + bounce, 1);
                fade = (uint16)(fade + 4);
                world_map_draw_marker(markers[dst].x + scroll_x, markers[dst].y + scroll_y + bounce);
                if (fade >= 255)
                {
                    fade = 255;
                    state = 4;
                }
                break;
            case 4:
                finished = 1;
                break;
        }
        audio_advance_fade(0);
        audio_flush_sound_queue(1);
        display_draw_fade();
        DrawSync(0);
        PutDrawEnv(game_frame.active_draw);
        PutDispEnv(game_frame.active_disp);
        display_present_ordering_table(game_frame.ordering_table + 2499, DISPLAY_FIELD);
        ++game_frame.number;
        game_frame.buffer ^= 1;
    } while (!finished);
    display_present(DISPLAY_FIELD);
    display_set_frame_clear_color(1, 0, 0, 0);
}

static const struct
{
    uint8 intensity;
    const char *text;
} credits[] = {
    {0, ""                     },
    {0, ""                     },
    {1, "THANK YOU FOR"        },
    {1, "PLAYING"              },
    {1, "LEGEND"               },
    {0, ""                     },
    {1, "WE, AT TOKA, HOPE"    },
    {1, "YOU HAD"              },
    {1, "GREAT TIME"           },
    {0, ""                     },
    {1, "HERE IS THE STAFF"    },
    {1, "THAT MADE IT POSSIBLE"},
    {0, ""                     },
    {1, "PRODUCER AND"         },
    {1, "PROGRAMMER"           },
    {0, ""                     },
    {0, "CARLO PERCONTI"       },
    {0, ""                     },
    {0, ""                     },
    {1, "PRODUCER AND"         },
    {1, "ART DIRECTOR"         },
    {0, ""                     },
    {0, "LYES BELAIDOUNI"      },
    {0, ""                     },
    {0, ""                     },
    {1, "GRAPHIC ARTISTS"      },
    {0, ""                     },
    {0, "STEPHANE BERVAS"      },
    {0, "VINCENT DURANTON"     },
    {0, ""                     },
    {0, ""                     },
    {1, "MUSIC AND"            },
    {1, "SOUND FX"             },
    {0, ""                     },
    {0, "MICHEL GOLGEVIT"      },
    {0, "OLIVIER RABAT"        },
    {0, ""                     },
    {0, ""                     },
    {1, "SPECIAL THANKS TO"    },
    {0, ""                     },
    {0, "YOU"                  },
    {0, "HANS RABE"            },
    {0, "JURGEN GOELDNER"      },
    {0, "SIRUS AHMADI"         },
    {0, "KOICHI OTA"           },
    {0, "SOREN LUND"           },
    {0, "LAURE"                },
    {0, "YOKO,JAZMINE"         },
    {0, "FRANCOISE"            },
    {0, "BENEDICTE"            },
    {0, "SOUFIENE"             },
    {0, "AKEMI"                },
    {0, "LESLIE"               },
    {0, "NABILA"               },
    {0, "NABIL"                },
    {0, ""                     },
    {0, ""                     },
    {0, ""                     },
    {1, "BY THE"               },
    {1, "BURNING ROAD TEAM"    },
    {0, ""                     },
    {0, ""                     },
    {0, ""                     },
    {1, "FUNSOFT STAFF"        },
    {0, ""                     },
    {0, ""                     },
    {1, "PRODUCER"             },
    {0, ""                     },
    {0, "SOEREN LUND"          },
    {0, ""                     },
    {0, ""                     },
    {1, "ASSISTANT PRODUCER"   },
    {0, ""                     },
    {0, "OLE MOGENSEN"         },
    {0, ""                     },
    {0, ""                     },
    {1, "QA LEAD"              },
    {0, ""                     },
    {0, "KOLLER"               },
    {0, "BAEDORFF"             },
    {0, "SCHICK"               },
    {0, "HERMES"               },
    {0, ""                     },
    {0, ""                     },
    {0, ""                     },
};

static void credits_draw_packet(uint32 upper)
{
    display_check_packet_space(game_frame.packet_cursor, 40);
    uint8 *packet = game_frame.packet_cursor;
    uint32 i;
    uint32 *ordering = game_frame.ordering_table;
    game_frame.packet_cursor = packet + 40;
    POLY_G4 *poly = (void *)packet;
    setPolyG4(poly);
    poly->p[0].rgbc.code = 58;
    for (i = 0; i < 4; ++i)
    {
        uint32 color = (i < 2 == (upper != 0)) ? 255 : 0;
        poly->p[i].rgbc.r = color;
        poly->p[i].rgbc.g = color;
        poly->p[i].rgbc.b = color;
        poly->p[i].xy.x = (i & 1) ? 384 : 0;
        poly->p[i].xy.y = upper ? ((i < 2) ? 0 : 64) : ((i < 2) ? 192 : 256);
    }
    AddPrim(ordering, packet);
}

uint32 credits_show(void)
{
    uint32 scroll = 256, idx;
    uint8 *packet;
    textures_reset_tex_counts();
    textures_load_spr_bank(17, 0, 1000);
    textures_upload_tex_pages();
    audio_reset_sound_queue();
    game_frame.fade_level = 254;
    game_frame.fade_step = -64;
    game_frame.number = 0;
    game_frame.buffer = 0;
    display_reset_clock();
    game_frame.fade_blend = 2;
    display_set_frame_clear_color(1, 0, 0, 0);
    audio_set_fade(240, 0, 240, 0);
    audio_play_music(9, 230, 0xFFFF);
    while ((sint16)game_frame.fade_level != 255 || game_frame.fade_step != 0)
    {
        uint32 y = scroll;
        controls_poll_pads();
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        for (idx = 0; idx < sizeof(credits) / sizeof(credits[0]); ++idx, y += 16)
        {
            if ((uint16)(y + 16) < 273)
            {
                const char *string = credits[idx].text;
                uint32 shade = credits[idx].intensity;
                shade = (sint16)(shade * 64 + 80);
                hud_draw_text(((sint16)(192 - (((sint32)hud_measure_text(string)) >> 1))), ((sint16)y), string, shade, shade, shade, 2);
            }
        }
        if (!(game_frame.number & 3))
            --scroll;
        if (pads[0].buttons & 0x800 && !game_frame.fade_step)
        {
            game_frame.fade_step = 8;
            audio_set_fade(0x8000, 0xFFFFFFF8, 0x8000, 0);
        }
        if ((sint16)scroll < -1424 && !game_frame.fade_step)
        {
            game_frame.fade_step = 8;
            audio_set_fade(0x8000, 0xFFFFFFF8, 0x8000, 0);
        }
        credits_draw_packet(1);
        credits_draw_packet(0);
        display_check_packet_space(game_frame.packet_cursor, 40);
        packet = game_frame.packet_cursor;
        game_frame.packet_cursor = packet + 40;
        SetDrawMode((void *)(packet), 1, 1, (uint16)(game_frame.blend_pages[2]), NULL);
        AddPrim(game_frame.ordering_table, packet);
        display_draw_fade();
        audio_update_music();
        DrawSync(0);
        audio_advance_fade(0);
        PutDispEnv(game_frame.active_disp);
        PutDrawEnv(game_frame.active_draw);
        display_present_ordering_table(game_frame.ordering_table + 2499, DISPLAY_FIELD);
        game_frame.buffer ^= 1;
        ++game_frame.number;
    }
    display_set_frame_clear_color(0, 0, 0, 0);
    display_clear_framebuffers();
    return audio_pause_music();
}
