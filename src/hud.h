#ifndef HUD_H
#define HUD_H

#include "psx.h"
#include "player.h"

extern const char *const character_names[3];

uint32 hud_draw_horizontal_gauge(uint32 x, uint32 y, uint32 amount, uint32 maximum, uint32 shade);
uint32 hud_draw_player(PLAYER *actor, uint32 scr_x);
void hud_draw_stage(void);
void hud_draw_scrolling_sky_strip(uint32 depth);
uint32 hud_measure_text(const char *text);
uint32 hud_draw_text(uint32 x, uint32 y, const char *text, uint32 r, uint32 g, uint32 b, uint32 depth);
void hud_reset_pickup_messages(void);
uint32 hud_queue_pickup_message(uint32 item);
uint32 hud_draw_pickup_messages(void);
uint32 hud_get_small_text_len(const char *text);
void hud_draw_small_text(uint32 x, uint32 y, const char *text);
void hud_run_pause_menu(uint32 player);
uint32 hud_check_high_scores(void);
uint32 hud_select_stage(void);

#endif
