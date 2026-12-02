/* app.h — C 그래픽 프런트엔드의 한 창 상태 */
#ifndef CASTLE_GAME_APP_H
#define CASTLE_GAME_APP_H
#include "assets.h" /* assets.h의 선언을 이용함 */
#include "session.h"
#include "dragon_profile.h"
#include "sprite_layout.h" /* sprite_layout.h의 선언을 이용함 */
#include "storage.h"
#include "ui.h"
#include "ui/main_menu.h" /* ui/main_menu.h의 선언을 이용함 */
#include "ui/tutorial.h"
#include "ui/test_tools.h"
#include "realtime.h" /* realtime.h의 선언을 이용함 */
#include "ui/battle.h"
#include "loot.h"
typedef enum GamePanel { /* GamePanel 열거형의 멤버 구성을 정의함 */
    PANEL_NONE,
    PANEL_TITLE,
    PANEL_NEW, /* PANEL_NEW 열거 항목을 정의함 */
    PANEL_PAUSE,
    PANEL_SAVE,
    PANEL_LOAD, /* PANEL_LOAD 열거 항목을 정의함 */
    PANEL_SETTINGS,
    PANEL_HELP,
    PANEL_RESEARCH, /* PANEL_RESEARCH 열거 항목을 정의함 */
    PANEL_ACHIEVEMENTS,
    PANEL_RANK,
    PANEL_MARKET, /* PANEL_MARKET 열거 항목을 정의함 */
    PANEL_MERCHANT,
    PANEL_VILLAGERS,
    PANEL_LEDGER, /* PANEL_LEDGER 열거 항목을 정의함 */
    PANEL_ASSIGN,
    PANEL_OUTCOME,
    PANEL_CONFIRM, /* PANEL_CONFIRM 열거 항목을 정의함 */
    PANEL_TEST_TOOLS,
    PANEL_GRAPHICS,
    PANEL_BATTLE, /* PANEL_BATTLE 열거 항목을 정의함 */
    PANEL_PESTS,
    PANEL_FORECAST /* 천문대의 사건 예보를 독립 목록으로 표시함 */
} GamePanel;
float game_production_details(struct GameApp *app,const CoreBuildingView *building,float x,float y,float width); /* game_production_details 함수의 인자·반환형을 선언함 */
typedef struct GameNotice {
    char text[256];
    float age; /* age 저장 공간을 선언함 */
    int x, y, has_position;
} GameNotice;
typedef struct GameApp { /* GameApp 구조체의 멤버 구성을 정의함 */
    GameSession session;
    GameAssets assets;
    GameSettings settings; /* settings 저장 공간을 선언함 */
    GameDragonProfile dragon_profile;
    int dragon_profile_loaded, dragon_profile_dirty, dragon_medal_new_mask, dragon_medal_glow_mask;
    double dragon_medal_glow_until, dragon_profile_retry_after; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    GameUi ui;
    Camera2D camera;
    GamePanel panel, return_panel; /* 패널(panel)·return 패널(return_panel) 저장 공간을 선언함 */
    GamePanel panel_stack[8];
    int panel_depth;
    int in_game, speed, saved_speed, build_type, category, demolish, selected_building, selected_villager; /* in 게임(in_game)·속도(speed)·저장됨 속도(saved_speed)·build 종류(build_type)·분류(category)·철거(demolish)·선택값 건물(selected_b… 저장 공간을 선언함 */
    int drag_x, drag_y, dragging, scroll, sort_column, sort_reverse, difficulty, quit, automated, stress, review,
        rotation;
    int production_collapsed, production_building, livestock_scroll, debug_dragon_visuals; /* 생산 collapsed(production_collapsed)·생산 건물(production_building)·가축 스크롤(livestock_scroll)·디버그 드래곤 visuals(debug_… 저장 공간을 선언함 */
    unsigned simulation_epoch;
    double simulation_debt;
    int inspector_scroll, build_scroll, profile_home, confirm_entity; /* inspector 스크롤(inspector_scroll)·build 스크롤(build_scroll)·기준점 집(profile_home)·confirm 엔티티(confirm_entity) 저장 공간을 선언함 */
    int assign_shift, raid_scroll, status_height, notice_bottom, notice_top;
    int forecast_scroll; /* 예보 목록의 스크롤 위치를 보관함 */
    int build_preview_x, build_preview_y;
    int selection_kind, selection_id, skill_tab, raid_alert_id, raid_alert_speed; /* 선택 종류(selection_kind)·선택 식별자(selection_id)·숙련도 탭(skill_tab)·습격 alert 식별자(raid_alert_id)·습격 alert 속도(raid_aler… 저장 공간을 선언함 */
    /* 같은 포식자에게 처음 쓰러졌을 때만 대응 안내를 한 번 보여 줍니다. */
    int wildlife_hint_source;
    int autosave_day, autosave_pending, shown_outcome, save_count, backup_slot, confirm_action;
    char castle_name[CORE_NAME_BYTES], seed_text[32], message[512], confirm_text[512]; /* castle_name[CORE_NAME_BYTES]·seed_text[32]·message[512]·confirm_text[512] 저장 공간을 선언함 */
    char user_dir[GAME_PATH_BYTES], save_dir[GAME_PATH_BYTES], settings_path[GAME_PATH_BYTES];
    GameNotice notices[8];
    int notice_count; /* 알림 개수(notice_count) 저장 공간을 선언함 */
    Rectangle toast_areas[8];
    int toast_area_count;
    int work_effect_count; /* 작업 효과 개수(work_effect_count) 저장 공간을 선언함 */
    int achievement_anchor_id, achievement_anchor_offset;
    uint32_t achievement_signature;
    GameDrawItem *draw_items; /* 그리기 items(draw_items) 저장 공간을 선언함 */
    int draw_capacity;
    unsigned char *decor_blocked;
    int decor_capacity; /* decor 용량(decor_capacity) 저장 공간을 선언함 */
    GameRealClock real_clock;
    GameBattleUi battle;
    GameLootState loot; /* 전리품(loot) 저장 공간을 선언함 */
    /* 기능별 상태는 각자의 헤더에서 늘립니다 (이 구조체에 필드를 더하지 않아도 되게) */
    GameMenuState menu;         /* 메인 화면: ui/main_menu.h */
    GameTutorialState tutorial; /* 튜토리얼: ui/tutorial.h */
    GameTestTools test_tools;   /* 실행 중 검사 도구: ui/test_tools.h */
} GameApp;
int game_hover_building(GameApp *app, Vector2 screen); /* game_hover_building 함수의 인자·반환형을 선언함 */
float game_ui_facility_details(GameApp *app, const CoreBuildingView *building, float x, float y, float width); /* game_ui_facility_details 함수의 인자·반환형을 선언함 */
void game_ui_building_hover(GameApp *app); /* game_ui_building_hover 함수의 인자·반환형을 선언함 */
void game_app_notice(GameApp *app, const char *text); /* game_app_notice: 화면에 표시할 알림 문구를 등록함 */
void game_app_result(GameApp *app, int result, int reason, int placement); /* game_app_result: 코어 명령의 성공·실패를 화면 알림으로 반영함 */
void game_app_open(GameApp *app, GamePanel panel); /* game_app_open 함수의 인자·반환형을 선언함 */
void game_app_close(GameApp *app); /* game_app_close 함수의 인자·반환형을 선언함 */
int game_app_start(GameApp *app); /* game_app_start 함수의 인자·반환형을 선언함 */
int game_app_start_test(GameApp *app); /* game_app_start_test 함수의 인자·반환형을 선언함 */
int game_app_load_test(GameApp *app); /* game_app_load_test 함수의 인자·반환형을 선언함 */
int game_app_copy_test(GameApp *app); /* game_app_copy_test 함수의 인자·반환형을 선언함 */
int game_app_save(GameApp *app, int slot); /* game_app_save 함수의 인자·반환형을 선언함 */
int game_app_load(GameApp *app, int slot, int backup); /* game_app_load 함수의 인자·반환형을 선언함 */
int game_app_latest(GameApp *app); /* game_app_latest 함수의 인자·반환형을 선언함 */
void game_app_slot_path(GameApp *app, int slot, int backup, char path[GAME_PATH_BYTES]); /* game_app_slot_path 함수의 인자·반환형을 선언함 */
void game_render_world(GameApp *app); /* game_render_world 함수의 인자·반환형을 선언함 */
Texture2D game_building_preview(const GameApp *app, int type, Rectangle *source); /* game_building_preview 함수의 인자·반환형을 선언함 */
void game_render_villager_preview(GameApp *app); /* game_render_villager_preview 함수의 인자·반환형을 선언함 */
void game_render_uniform_preview(GameApp *app); /* game_render_uniform_preview 함수의 인자·반환형을 선언함 */
void game_render_farm_preview(GameApp *app); /* game_render_farm_preview 함수의 인자·반환형을 선언함 */
void game_render_effect_preview(GameApp *app); /* game_render_effect_preview 함수의 인자·반환형을 선언함 */
void game_render_rotation_preview(GameApp *app); /* game_render_rotation_preview 함수의 인자·반환형을 선언함 */
void game_render_connection_preview(GameApp *app); /* game_render_connection_preview 함수의 인자·반환형을 선언함 */
void game_render_wildlife_preview(GameApp *app); /* game_render_wildlife_preview 함수의 인자·반환형을 선언함 */
void game_render_work_preview(GameApp *app); /* game_render_work_preview 함수의 인자·반환형을 선언함 */
void game_render_free(GameApp *app); /* game_render_free 함수의 인자·반환형을 선언함 */
void game_render_interface(GameApp *app); /* game_render_interface 함수의 인자·반환형을 선언함 */
void game_world_input(GameApp *app, float delta); /* game_world_input 함수의 인자·반환형을 선언함 */
void game_select(GameApp *app, int kind, int id); /* game_select: 지도에서 대상 건물·주민을 선택함 */
void game_building_label(const GameSession *session, int id, char *out, size_t capacity); /* game_building_label 함수의 인자·반환형을 선언함 */
Color game_stat_color(int value); /* game_stat_color 함수의 인자·반환형을 선언함 */
float game_person_details(GameApp *app, const CoreVillagerView *villager, float x, float y, float width); /* game_person_details 함수의 인자·반환형을 선언함 */
float game_facility_details(GameApp *app, const CoreBuildingView *building, float x, float y, float width); /* game_facility_details 함수의 인자·반환형을 선언함 */
int game_unit_details(GameApp *app, float x, float *y, float width); /* game_unit_details 함수의 인자·반환형을 선언함 */
void game_raid_alert(GameApp *app); /* game_raid_alert 함수의 인자·반환형을 선언함 */
int game_ui_merchant_details(GameApp *app, float x, float *y, float width); /* game_ui_merchant_details 함수의 인자·반환형을 선언함 */
float game_ui_services_details(GameApp *app, const CoreBuildingView *building, float x, float y, float width); /* game_ui_services_details 함수의 인자·반환형을 선언함 */
void game_ui_pest_status(GameApp *app, Rectangle panel); /* game_ui_pest_status 함수의 인자·반환형을 선언함 */
void game_forecast_panel(GameApp *app, Rectangle panel); /* 아이콘·날짜가 있는 예보 목록을 그림 */
void game_portrait(GameApp *app, int appearance, Rectangle box); /* game_portrait 함수의 인자·반환형을 선언함 */
void game_stat_numbers(GameApp *app, const int *values, float x, float y, float gap); /* game_stat_numbers 함수의 인자·반환형을 선언함 */
void game_achievements_panel(GameApp *app); /* game_achievements_panel 함수의 인자·반환형을 선언함 */
void game_context_cards(GameApp *app); /* game_context_cards 함수의 인자·반환형을 선언함 */
void game_placement_tooltip(GameApp *app); /* game_placement_tooltip 함수의 인자·반환형을 선언함 */
void game_work_effect(GameApp *app, const CoreBuildingView *building, Rectangle destination); /* game_work_effect 함수의 인자·반환형을 선언함 */
const char *game_faction_name(int faction); /* game_faction_name 함수의 인자·반환형을 선언함 */
#endif
