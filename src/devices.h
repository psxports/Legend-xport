#ifndef DEVICES_H
#define DEVICES_H

#include "psx.h"

uint32 devices_trap_division(const char *owner);
sint32 devices_should_skip_movies(void);
sint32 devices_boot(void);

#endif
