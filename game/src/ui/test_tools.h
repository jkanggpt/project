/* test_tools.h — 메인 메뉴에서 여는 세계 검사 도구 */
#ifndef CASTLE_GAME_TEST_TOOLS_H
#define CASTLE_GAME_TEST_TOOLS_H
#include <castle_test_tools.h> /* castle_test_tools.h의 선언을 이용함 */
struct GameApp;
enum GameTestLoad { GAME_TEST_LOAD_NONE, GAME_TEST_LOAD_SAVED, GAME_TEST_COPY_NORMAL };
typedef struct GameTestTools { /* GameTestTools 구조체의 멤버 구성을 정의함 */
    int active, loading, flags, weather, tab, multiplier, raid_type, direction;
    char resources[CORE_RES_COUNT][24];
    char day[16], hour[16], minute[16], population[16], enemies[8]; /* day[16]·hour[16]·minute[16]·population[16]·enemies[8] 저장 공간을 선언함 */
    char result[256];
} GameTestTools;
void game_test_tools_enter(struct GameApp *app, int active); /* game_test_tools_enter 함수의 인자·반환형을 선언함 */
void game_test_tools_open(struct GameApp *app); /* game_test_tools_open 함수의 인자·반환형을 선언함 */
void game_test_tools_draw(struct GameApp *app); /* game_test_tools_draw 함수의 인자·반환형을 선언함 */
void game_test_tools_badge(struct GameApp *app); /* game_test_tools_badge 함수의 인자·반환형을 선언함 */
#endif
