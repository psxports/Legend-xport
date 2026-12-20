#ifndef CONTROLS_H
#define CONTROLS_H

#include "psx.h"

typedef struct GAME_CONTROLLER
{
    uint16 buttons;
    uint16 type;
} GAME_CONTROLLER;

typedef struct GAME_OPTIONS
{
    uint16 difficulty, arcade_camera, auto_lock, no_blood;
    uint32 effects_volume, cd_volume, master_volume;
} GAME_OPTIONS;

typedef struct HIGH_SCORE
{
    uint8 character, stage;
    uint8 name[6];
    uint32 score;
} HIGH_SCORE;

extern GAME_CONTROLLER pads[2];

extern GAME_OPTIONS game_options;

extern HIGH_SCORE high_scores[10];

void controls_init(void);
uint32 controls_poll_pads(void);
uint32 controls_reset_high_scores(void);
sint32 controls_save_settings(void);
sint32 controls_load_settings(void);

#endif
