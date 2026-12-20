#ifndef ARCHIVE_H
#define ARCHIVE_H

#include "psx.h"

sint32 archive_init(void);
uint32 archive_init_res_buffer(void);
uint32 archive_get_res_size(uint32 res);
uint32 archive_select_res(uint32 res);
uint32 archive_release_whole_res(void);
uint8 *archive_read_whole_res(void);
void archive_finish_res_read(void);
uint32 archive_read_res(void *dst, uint32 size);
uint32 archive_prepare_whole_res(uint32 idx);
void archive_skip_res_bytes(uint32 amount);
uint32 archive_load_res_directory(void);
sint32 archive_is_music_finished(void);
sint32 archive_control_cd(uint8 command, uint8 *parameter, uint8 *result);
sint32 archive_check_cd_ready(sint32 mode, uint8 *result);
sint32 archive_get_cd_sector(void *dst, uint32 words);

#endif
