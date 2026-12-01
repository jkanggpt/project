/* 결전·습격 보고 창은 저장된 코어 결과를 읽고 확인 명령만 보냅니다. */
#ifndef CASTLE_GAME_BATTLE_UI_H
#define CASTLE_GAME_BATTLE_UI_H
#include <castle_battle.h>
#include "raylib.h"
struct GameApp;
typedef struct GameBattleUi {
    int automatic, mode, tab, scroll;
    CoreBattleNoticeView notice;
    CoreRaidResultView report;
    Texture2D minimap;
    int mini_tick;
    float anim_clock, death_started, impact_started, spotted_until;
    int impact_serial, impact_action;
    double notice_started;
} GameBattleUi;
void game_battle_profile_sync(struct GameApp *app);
void game_battle_reset(struct GameApp *app);
void game_battle_sync(struct GameApp *app);
int game_battle_event(struct GameApp *app, const CoreEventView *event);
void game_battle_panel(struct GameApp *app);
void game_battle_dismiss(struct GameApp *app);
void game_battle_hud(struct GameApp *app);
float game_battle_header_height(const struct GameApp *app);
void game_battle_update_visual(struct GameApp *app, float delta);
void game_render_wyvern(struct GameApp *app, int index);
void game_render_dragon_ground(struct GameApp *app);
void game_render_dragon_air(struct GameApp *app);
int game_render_audit_start(struct GameApp *app,const char *directory);
void game_render_audit_prepare(struct GameApp *app);
void game_render_audit_record(struct GameApp *app,const CoreBuildingView *building,Texture2D texture,Rectangle source,Rectangle destination);
int game_render_audit_finish_frame(struct GameApp *app);
#endif
