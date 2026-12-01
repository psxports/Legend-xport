#include "game_save.h"
#include "xport.h"
#include <stdio.h>
#include <string.h>

/* Original settings and high-score payload, without memory-card metadata */
static const uint32 addresses[] = {0x800719C8u, 0x80071A30u, 0x800716E0u, 0x800719BCu, 0x800717ECu, 0x8007179Cu, 0x80071590u, 0x800AF6F0u};
static const uint32 sizes[] = {2, 2, 2, 2, 4, 4, 4, 120};
enum { PAYLOAD_SIZE = 2048, SAVE_SIZE = 2060 };

sint32 legend_save(void)
{
    uint8 data[SAVE_SIZE] = {'L', 'S', 'V', '1', 1, 0, 0, 0};
    uint32 offset = 12, sum = 0, i, j;
    for (i = 0; i < sizeof(addresses) / sizeof(addresses[0]); ++i)
        for (j = 0; j < sizes[i]; ++j)
            data[offset++] = r_u8(addresses[i] + j);
    for (i = 12; i < SAVE_SIZE; ++i)
        sum += data[i];
    for (i = 0; i < 4; ++i)
        data[8 + i] = (uint8)(sum >> (8 * i));
    return xport_save(data, sizeof(data));
}

sint32 legend_load(void)
{
    uint8 data[SAVE_SIZE];
    sint32 result = xport_load(data, sizeof(data));
    uint32 i, j, offset = 12, sum = 0, expected = 0;
    if (result <= 0)
        return result;
    if (result != sizeof(data) || memcmp(data, "LSV1\1\0\0\0", 8))
        return -1;
    for (i = 12; i < SAVE_SIZE; ++i)
        sum += data[i];
    for (i = 0; i < 4; ++i)
        expected |= (uint32)data[8 + i] << (8 * i);
    if (sum != expected)
        return -1;
    /* Validate the original option ranges before changing live state */
    if (data[12] > 2 || data[13] || data[14] > 1 || data[15] || data[16] > 1 || data[17] || data[18] > 1 || data[19])
        return -1;
    for (i = 0; i < sizeof(addresses) / sizeof(addresses[0]); ++i)
        for (j = 0; j < sizes[i]; ++j)
            w_u8(addresses[i] + j, data[offset++]);
    return 1;
}

void legend_save_input(void)
{
    static uint32 previous;
    uint32 buttons = xport_input_read(0);
    uint32 save = PADselect | PADL1, load = PADselect | PADR1;
    uint32 chord = (buttons & save) == save ? save : (buttons & load) == load ? load : 0;
    if (chord && chord != previous)
    {
        sint32 result = chord == save ? legend_save() : legend_load();
        if (result < 0)
            xport_message_error("Legend", chord == save ? "Save failed" : "Load failed");
    }
    previous = chord;
    if (chord)
    {
        /* Consume the shortcut before game menus or character controls see it */
        w_u16(0x80071790u, 0);
        w_u16(0x80071660u, 0);
        w_u16(0x800718D8u, 0);
    }
}
