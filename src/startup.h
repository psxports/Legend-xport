#ifndef STARTUP_H
#define STARTUP_H

#include "psx.h"

void xport_main(void);
uint32 startup_init_devices(void);
uint32 startup_clear_video_memory(void);
uint32 startup_init(void);
void startup_seek_random(uint8 pos);
uint32 startup_next_random(void);
uint32 startup_play_movie(const char *path);

uint8 startup_random_position(void);
#endif
