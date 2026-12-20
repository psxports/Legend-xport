#ifndef WEATHER_H
#define WEATHER_H

#include "psx.h"
#include "geometry.h"

typedef struct WEATHER_PARTICLE
{
    union
    {
        struct
        {
            uint32 x, y, z;
        };

        uint32 axis[3];
    } pos;

    GEOMETRY_VERTEX vertices[3];
} WEATHER_PARTICLE;

extern WEATHER_PARTICLE *weather;

WEATHER_PARTICLE *weather_allocate(uint32 count);
void weather_release(void);
uint32 weather_initialize_rain(void);
void weather_draw_sky_bands(uint32 *ordering);
void weather_draw_rain(void);
uint32 weather_draw_snow(void);
uint32 weather_update_wind(void);
uint32 weather_draw_drifting_particles(void);

#endif
