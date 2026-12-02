/* fortification_plan.h — 물 위를 피하는 두 겹 성벽의 결정적 배치 계획 */
#ifndef CASTLE_FORTIFICATION_PLAN_H
#define CASTLE_FORTIFICATION_PLAN_H
#include <stdint.h> /* stdint.h의 선언을 이용함 */
typedef struct BotFortificationPlan {
    int bounds[4][4];
    int valid[4]; /* valid[4] 저장 공간을 선언함 */
} BotFortificationPlan;
int bot_fortification_plan(const uint8_t *terrain, int width, int height, int cx, int cy, /* bot 성벽계획 계획 관련 처리를 수행함 */
                           BotFortificationPlan *out); /* bot_fortification_plan 함수의 후속 인자·출력 버퍼 형식을 지정함 */
int bot_fortification_boundary(const BotFortificationPlan *plan, int x, int y, int ring); /* bot_fortification_boundary 함수의 인자·반환형을 선언함 */
int bot_fortification_reserved(const BotFortificationPlan *plan, int x, int y, int width, int height); /* bot_fortification_reserved 함수의 인자·반환형을 선언함 */
int bot_fortification_inside(const BotFortificationPlan *plan, int x, int y, int width, int height, int ring); /* bot_fortification_inside 함수의 인자·반환형을 선언함 */
#endif
