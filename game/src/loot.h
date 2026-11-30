/* 월드 전리품 표시는 저장되지 않으며 지급·확률 계산을 하지 않습니다. */
#ifndef CASTLE_GAME_LOOT_H
#define CASTLE_GAME_LOOT_H
#include <castle_battle.h>
struct GameApp;
typedef struct GameLootFx { int active; float age; CoreLootGrantedView loot; } GameLootFx;
typedef struct GameLootState { int last_sequence; GameLootFx bundles[40]; } GameLootState;
void game_loot_event(struct GameApp *app, int sequence);
void game_loot_update(struct GameApp *app, float delta);
void game_loot_render(struct GameApp *app);
#endif
