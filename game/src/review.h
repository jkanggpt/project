/* 실제 게임 렌더러·재료 경로로 조명을 검수하는 장면입니다. 저장하지 않습니다. */
#ifndef CASTLE_GAME_REVIEW_H
#define CASTLE_GAME_REVIEW_H
struct GameApp; /* GameApp 구조체의 멤버 구성을 정의함 */
/* crowd는 군중 주민 수입니다. 실패하면 0을 돌려줍니다. */
int game_review_start(struct GameApp *app, int seed, int crowd); /* game_review_start 함수의 인자·반환형을 선언함 */
void game_review_update(struct GameApp *app); /* game_review_update 함수의 인자·반환형을 선언함 */
void game_review_draw_help(struct GameApp *app); /* game_review_draw_help 함수의 인자·반환형을 선언함 */
/* U 키로 게임 UI를 숨긴 검수 화면에서는 0입니다. */
int game_review_interface_visible(void); /* game_review_interface_visible 함수의 인자·반환형을 선언함 */
void game_review_set_clean(int clean); /* game_review_set_clean 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
