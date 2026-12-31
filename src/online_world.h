#ifndef ONLINE_WORLD_H
#define ONLINE_WORLD_H
#include "net.h"
#if USE_NET
uint32 online_world_save(uint8 *data, uint32 size, uint32 tick);
sint32 online_world_load(const uint8 *data, uint32 size, uint32 tick);
#endif
#endif
