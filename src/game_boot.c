#include "psx.h"
#include "xport.h"
#include "game_boot.h"
#include "game_native_adapters.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#if !defined(AP_WEB)
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>
extern void legend_bios_init(void);
extern sint32 legend_bios_configure(sint32 events, sint32 threads, uint32 stack_top);
extern void xport_bind_native_spu_transfer(void);
extern sint32 legend_data_init(void);

static sint32 skip_movies;

sint32 legend_skip_movies(void)
{
    return skip_movies;
}

sint32 legend_boot(void)
{
    PSX_EXE executable = {"../orig/SLES_007.30", 0x80010000u, 0x8007152Cu, 0x800C9E50u, 0x8006A0A4u, 0x800C9E50u, 0u};
#if defined(AP_WEB)
    executable.path = "DATA/SLES_007.30";
#endif
#if !defined(AP_WEB)
    char directory[MAX_PATH];
    char *slash;
    DWORD length = GetModuleFileNameA(NULL, directory, sizeof(directory));
#endif
    const SpuMallocGuestBinding heap_binding = {0x8006FE6Cu, 0x8006FE74u, 0x8006FEA4u, 0x8006FEA8u, 0x8006FEACu, 0x8006FDDCu, 0x8006FDE0u};
    /* Legend requires every framebuffer update */
#if !defined(AP_WEB)
    if (!length || length >= sizeof(directory))
        return 0;
    slash = strrchr(directory, '\\');
    if (!slash)
        return 0;
    *slash = '\0';
    if (!SetCurrentDirectoryA(directory))
        return 0;
#endif
    if (!xport_psx_exe_load(&executable))
    {
        xport_message_error("Legend", "Cannot load the original executable: ../orig/SLES_007.30");
        return 0;
    }
#if !defined(AP_WEB)
    skip_movies = GetPrivateProfileIntA("Playback", "SkipMovies", 0, ".\\Legend.ini") != 0;
#endif
    /* The original bootstrap derives its BIOS heap from the loaded stack settings */
    w_u32(0x8006A0A8u, r_u32(0x80071480u) - 8u - r_u32(0x8007147Cu) - 0x000C9E50u);
    /* Original bootstrap calls InitHeap at the BSS end plus four bytes */
    if (!legend_bios_configure(16, 4, 0x801FFF00u))
        return 0;
    psx_bios_init_user_heap(r_u32(0x8006A0A4u) + 4u, r_u32(0x8006A0A8u));
    if (!r_u32(0xA0000120u) || psx_bios_events_failed())
        return 0;
    legend_bios_init();
    legend_native_adapters_init();
    xport_bind_native_spu_transfer();
    if (!spu_bind_malloc_guest(&heap_binding) || !legend_data_init())
    {
        xport_message_error("Legend", "Cannot initialize extracted game data");
        return 0;
    }
    return 1;
}
