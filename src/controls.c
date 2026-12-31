#include "controls.h"
#include "online.h"

#include "xport.h"
#include <stdio.h>
#include <string.h>

static void controls_handle_save_input(void);

GAME_CONTROLLER pads[2];
static uint8 reports[2][8];

void controls_init(void)
{
    InitPADNative(reports[0], sizeof(reports[0]), reports[1], sizeof(reports[1]));
    StartPAD();
    ChangeClearPAD(0);
}

uint32 controls_poll_pads(void)
{
    FUNCTION_MARKER(0x80011BB8, "SLES_007.30");
    pads[1].buttons = 0;
    pads[0].buttons = 0;
    pads[1].type = 0;
    pads[0].type = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        const uint8 *report = reports[i];
        if (!report[0] && report[1] == 65)
        {
            pads[i].type = 65;
            pads[i].buttons = (uint16) ~(report[3] | report[2] << 8);
        }
    }

#if USE_NET
    if (online_active())
    {
        online_exchange();
        return pads[0].buttons;
    }
#endif
    uint32 result = pads[0].buttons;
    controls_handle_save_input();
    return result;
}

GAME_OPTIONS game_options;
HIGH_SCORE high_scores[10];

uint32 controls_reset_high_scores(void)
{
    FUNCTION_MARKER(0x8001455C, "SLES_007.30");
    static const HIGH_SCORE defaults[10] = {
        {0, 20, "CARLO", 150000},
        {1, 19, "LYES ", 140000},
        {2, 18, "MICH ", 130000},
        {0, 17, "OLIVE", 120000},
        {1, 16, "HANS ", 110000},
        {2, 15, "JURGE", 100000},
        {0, 14, "SIRUS", 90000 },
        {1, 13, "KOICH", 80000 },
        {2, 12, ".....", 70000 },
        {0, 11, ".....", 60000 },
    };
    memcpy(high_scores, defaults, sizeof(defaults));
    return 0;
}

enum
{
    SAVE_SIZE = 2060,
    SCORE_OFFSET = 32,
    SCORE_BYTES = 12
};

static void controls_write_save_word(uint8 *data, uint32 val)
{
    for (uint32 i = 0; i < 4; ++i)
    {
        data[i] = (uint8)(val >> (8 * i));
    }
}

static uint32 controls_read_save_word(const uint8 *data)
{
    return data[0] | (uint32)data[1] << 8 | (uint32)data[2] << 16 | (uint32)data[3] << 24;
}

sint32 controls_save_settings(void)
{
    uint8 data[SAVE_SIZE] = {'L', 'S', 'V', '1', 1, 0, 0, 0};
    uint32 sum = 0, i;
    data[12] = (uint8)game_options.difficulty;
    data[13] = (uint8)(game_options.difficulty >> 8);
    data[14] = (uint8)game_options.arcade_camera;
    data[15] = (uint8)(game_options.arcade_camera >> 8);
    data[16] = (uint8)game_options.auto_lock;
    data[17] = (uint8)(game_options.auto_lock >> 8);
    data[18] = (uint8)game_options.no_blood;
    data[19] = (uint8)(game_options.no_blood >> 8);
    controls_write_save_word(data + 20, game_options.effects_volume);
    controls_write_save_word(data + 24, game_options.cd_volume);
    controls_write_save_word(data + 28, game_options.master_volume);
    for (i = 0; i < 10; ++i)
    {
        const HIGH_SCORE *entry = &high_scores[i];
        uint8 *rec = data + SCORE_OFFSET + i * SCORE_BYTES;
        rec[0] = entry->character;
        rec[1] = entry->stage;
        memcpy(rec + 2, entry->name, sizeof(entry->name));
        controls_write_save_word(rec + 8, entry->score);
    }
    for (i = 12; i < SAVE_SIZE; ++i)
    {
        sum += data[i];
    }
    for (i = 0; i < 4; ++i)
    {
        data[8 + i] = (uint8)(sum >> (8 * i));
    }
    return xport_save(data, sizeof(data));
}

sint32 controls_load_settings(void)
{
    uint8 data[SAVE_SIZE];
    sint32 result = xport_load(data, sizeof(data));
    uint32 i, sum = 0, expected = 0;
    if (result <= 0)
        return result;
    if (result != sizeof(data) || memcmp(data, "LSV1\1\0\0\0", 8))
        return -1;
    for (i = 12; i < SAVE_SIZE; ++i)
    {
        sum += data[i];
    }
    for (i = 0; i < 4; ++i)
    {
        expected |= (uint32)data[8 + i] << (8 * i);
    }
    if (sum != expected)
        return -1;
    /* validate the original option ranges before changing live state */
    if (data[12] > 2 || data[13] || data[14] > 1 || data[15] || data[16] > 1 || data[17] || data[18] > 1 || data[19])
        return -1;
    for (i = 0; i < 10; ++i)
    {
        const uint8 *rec = data + SCORE_OFFSET + i * SCORE_BYTES;
        if (rec[0] >= 3 || rec[1] >= 24)
            return -1;
    }
    game_options.difficulty = data[12];
    game_options.arcade_camera = data[14];
    game_options.auto_lock = data[16];
    game_options.no_blood = data[18];
    game_options.effects_volume = controls_read_save_word(data + 20);
    game_options.cd_volume = controls_read_save_word(data + 24);
    game_options.master_volume = controls_read_save_word(data + 28);
    for (i = 0; i < 10; ++i)
    {
        HIGH_SCORE *entry = &high_scores[i];
        const uint8 *rec = data + SCORE_OFFSET + i * SCORE_BYTES;
        entry->character = rec[0];
        entry->stage = rec[1];
        memcpy(entry->name, rec + 2, sizeof(entry->name));
        entry->score = controls_read_save_word(rec + 8);
    }
    return 1;
}

static void controls_handle_save_input(void)
{
    static uint32 prev;
    uint32 buttons = xport_input_read(0);
    uint32 save = PADselect | PADL1, load = PADselect | PADR1;
    uint32 chord = (buttons & save) == save ? save : (buttons & load) == load ? load : 0;
    if (chord && chord != prev)
    {
        sint32 result = chord == save ? controls_save_settings() : controls_load_settings();
        if (result < 0)
            xport_message_error("Legend", chord == save ? "Save failed" : "Load failed");
    }
    prev = chord;
    if (chord)
    {
        /* consume the shortcut before game menus or character controls see it */
        pads[0].buttons = 0;
    }
}
