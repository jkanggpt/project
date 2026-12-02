/* 월드 전리품 표시는 저장되지 않으며 지급·확률 계산을 하지 않습니다. */
#ifndef CASTLE_GAME_LOOT_H
#define CASTLE_GAME_LOOT_H
#include <castle_battle.h> /* castle_battle.h의 선언을 이용함 */
struct GameApp;
typedef struct GameLootFx { int active; float age; CoreLootGrantedView loot; } GameLootFx;
typedef struct GameLootState { int last_sequence; GameLootFx bundles[40]; } GameLootState; /* GameLootState 구조체의 멤버 구성을 정의함 */
void game_loot_event(struct GameApp *app, int sequence); /* game_loot_event 함수의 인자·반환형을 선언함 */
void game_loot_update(struct GameApp *app, float delta); /* game_loot_update 함수의 인자·반환형을 선언함 */
void game_loot_render(struct GameApp *app); /* game_loot_render 함수의 인자·반환형을 선언함 */
#endif
