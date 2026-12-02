/* 결전·습격 보고 창은 저장된 코어 결과를 읽고 확인 명령만 보냅니다. */
#ifndef CASTLE_GAME_BATTLE_UI_H
#define CASTLE_GAME_BATTLE_UI_H
#include <castle_battle.h> /* castle_battle.h의 선언을 이용함 */
#include "raylib.h"
struct GameApp;
typedef struct GameBattleUi { /* GameBattleUi 구조체의 멤버 구성을 정의함 */
    int automatic, mode, tab, scroll;
    CoreBattleNoticeView notice;
    CoreRaidResultView report; /* 보고서(report) 저장 공간을 선언함 */
    Texture2D minimap;
    int mini_tick;
    float anim_clock, death_started, impact_started, spotted_until; /* 애니메이션 시계(anim_clock)·사망 started(death_started)·impact_started·spotted_until 저장 공간을 선언함 */
    int impact_serial, impact_action;
    double notice_started; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
} GameBattleUi;
void game_battle_profile_sync(struct GameApp *app); /* game_battle_profile_sync 함수의 인자·반환형을 선언함 */
void game_battle_reset(struct GameApp *app); /* game_battle_reset 함수의 인자·반환형을 선언함 */
void game_battle_sync(struct GameApp *app); /* game_battle_sync 함수의 인자·반환형을 선언함 */
int game_battle_event(struct GameApp *app, const CoreEventView *event); /* game_battle_event 함수의 인자·반환형을 선언함 */
void game_battle_panel(struct GameApp *app); /* game_battle_panel 함수의 인자·반환형을 선언함 */
void game_battle_dismiss(struct GameApp *app); /* game_battle_dismiss 함수의 인자·반환형을 선언함 */
void game_battle_hud(struct GameApp *app); /* game_battle_hud 함수의 인자·반환형을 선언함 */
float game_battle_header_height(const struct GameApp *app); /* game_battle_header_height 함수의 인자·반환형을 선언함 */
void game_battle_update_visual(struct GameApp *app, float delta); /* game_battle_update_visual 함수의 인자·반환형을 선언함 */
void game_render_wyvern(struct GameApp *app, int index); /* game_render_wyvern 함수의 인자·반환형을 선언함 */
void game_render_dragon_ground(struct GameApp *app); /* game_render_dragon_ground 함수의 인자·반환형을 선언함 */
void game_render_dragon_air(struct GameApp *app); /* game_render_dragon_air 함수의 인자·반환형을 선언함 */
int game_render_audit_start(struct GameApp *app,const char *directory); /* game_render_audit_start 함수의 인자·반환형을 선언함 */
void game_render_audit_prepare(struct GameApp *app); /* game_render_audit_prepare 함수의 인자·반환형을 선언함 */
void game_render_audit_record(struct GameApp *app,const CoreBuildingView *building,Texture2D texture,Rectangle source,Rectangle destination); /* game_render_audit_record 함수의 인자·반환형을 선언함 */
int game_render_audit_finish_frame(struct GameApp *app); /* game_render_audit_finish_frame 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
