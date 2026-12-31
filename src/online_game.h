#ifndef ONLINE_GAME_H
#define ONLINE_GAME_H
#include "net.h"
#if USE_NET
struct MESH;
void online_game_predict(const struct MESH *mesh, float *position);
void online_game_receive(uint32 token, uint32 tick, uint32 input, uint32 check);
sint32 online_game_prepare(NET_SESSION *session);
void online_game_poll(void);
void online_game_select(void);
uint32 online_game_slot(void);
void online_game_reset(void);
void online_game_finish(void);
uint32 online_game_score(uint32 slot);
sint32 online_game_failed(void);
sint32 online_game_left(void);
sint32 online_game_loading(void);
void online_game_action(sint32 active);
void online_game_restore_slot(void);
void online_game_hud(void);
void online_game_stage(void);
#endif
#endif
