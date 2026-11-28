/* play.h — 그리기·입력·안내가 함께 쓰는 화면 배치입니다. */
#ifndef CASTLE_GAME_PLAY_H
#define CASTLE_GAME_PLAY_H
#include "raylib.h"
struct GameApp;
typedef struct GamePlayUi {
    Rectangle top, dock, drawer, inspector, map, minimap, alert, tools_badge;
    int build_open, family, details, resources, ledger_resource, research_branch;
    int notice_open, notice_scroll, minimap_open, help_topic, settings_tab;
    int history_count, history_head;
    char history[64][256];
    char search[96];
    char trade_quantity[24];
    int market_resource, trade_sell, pin_slot, immigration_open, market_scroll;
    int *resident_order, resident_capacity;
} GamePlayUi;
void game_ui_layout(struct GameApp *app);
int game_ui_covers(const struct GameApp *app, Vector2 point);
void game_ui_play(struct GameApp *app);
void game_ui_inspector(struct GameApp *app);
void game_ui_resource_panel(struct GameApp *app);
void game_ui_history(struct GameApp *app);
void game_ui_reset(struct GameApp *app);
#endif
