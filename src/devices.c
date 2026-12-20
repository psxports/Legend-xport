#include "devices.h"
#include "archive.h"

#include "psx_gpu.h"
#include "psx_spu.h"
#include "xport.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(AP_WEB)
    #include <windows.h>
#endif

static void devices_report_adapter_failure(const char *kind, const char *owner, uint32 val)
{
#if defined(_DEBUG)
    fprintf(stderr, "Legend native adapter: %s, %s, 0x%08X\n", kind, owner, val);
    fflush(stderr);
#endif
    abort();
}

static sint32 devices_read_register(void *user, uint32 address, uint32 width, uint32 *val)
{
    if (width != 1 && width != 2 && width != 4)
        devices_report_adapter_failure("Invalid MMIO width", "read", width);
    if (width == 4 && (address == 0x1F801810 || address == 0x1F801814))
        return gpu_port_read(address - 0x1F801810, val);
    if (address >= 0x1F801C00 && address < 0x1F801E00)
        return spu_mmio_read(NULL, address, width, val);
    devices_report_adapter_failure("Unbound MMIO address", "read", address);
    return 0;
}

static sint32 devices_write_register(void *user, uint32 address, uint32 width, uint32 val, uint32 byte_mask)
{
    if (width != 1 && width != 2 && width != 4)
        devices_report_adapter_failure("Invalid MMIO width", "write", width);
    if (width == 4 && byte_mask == 15 && (address == 0x1F801810 || address == 0x1F801814))
        return gpu_port_write(address - 0x1F801810, val);
    if (address >= 0x1F801C00 && address < 0x1F801E00 && spu_mmio_write(NULL, address, width, val, byte_mask))
        return 1;
    devices_report_adapter_failure("Unimplemented MMIO write", "write", address);
    return 0;
}

static void devices_init_adapters(void)
{
    xport_memory_bind_mmio(0x1F801000, 0x1000, devices_read_register, devices_write_register, NULL);
}

uint32 devices_trap_division(const char *owner)
{
    devices_report_adapter_failure("Division trap", owner, 0);
    return 0;
}

static sint32 skip_movies;

sint32 devices_should_skip_movies(void)
{
    return skip_movies;
}

sint32 devices_boot(void)
{
#if !defined(AP_WEB)
    char directory[MAX_PATH];
    char *slash;
    DWORD len = GetModuleFileNameA(NULL, directory, sizeof(directory));
#endif
    /* Legend requires every framebuffer update */
#if !defined(AP_WEB)
    if (!len || len >= sizeof(directory))
        return 0;
    slash = strrchr(directory, '\\');
    if (!slash)
        return 0;
    *slash = '\0';
    if (!SetCurrentDirectoryA(directory))
        return 0;
#endif
#if !defined(AP_WEB)
    skip_movies = GetPrivateProfileIntA("Playback", "SkipMovies", 0, ".\\Legend.ini") != 0;
#endif
    if (!SetConf(16, 4, 0x801FFF00))
        return 0;
    psx_bios_init_user_heap(0x800C9E54, 1237416);
    if (psx_bios_events_failed())
        return 0;
    devices_init_adapters();
    if (!archive_init())
    {
        xport_message_error("Legend", "Cannot initialize extracted game data");
        return 0;
    }
    return 1;
}
