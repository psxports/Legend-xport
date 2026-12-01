/* Original ISO directory sectors, runtime reads extracted DATA only */
static const LegendDataFile legend_data_files[] = {
    {"ENTRY.DAT", 14772u, 8192u, 2048u, 0u},
    {"FILE.DAT", 14776u, 17176576u, 2048u, 0u},
    {"FINISH.STR", 11004u, 7714816u, 2352u, 44u},
    {"GAMEOVER.STR", 8285u, 5568512u, 2352u, 44u},
    {"INTRO.STR", 1406u, 14088192u, 2352u, 44u},
    {"TOKA.STR", 23u, 2832384u, 2352u, 44u},
};
static const uint32 legend_track_sectors[] = {
    0u, 23659u, 44402u, 62107u, 70204u, 77842u, 98941u, 99585u, 105127u, 114201u, 135761u, 142736u, 159442u, 163512u, 168188u, 174528u, 175291u, 176132u, 176664u, 178075u, 179040u, 180013u, 201831u
};
static const uint32 legend_disc_sectors = 216831u;
