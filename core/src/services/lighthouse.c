/* lighthouse — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_lighthouse_bonus(const World *w, const Building *b) { /* expansion_lighthouse_bonus 함수의 처리 범위를 정의함 */
    int water = expansion_adjacent_water_id(w, b);
    if (!water) /* 물(water) 중 0 또는 널인 값이 있는지 확인함 */
        return 100;
    for (int i = 0; i < w->building_count; i++) {
        const Building *light = w->buildings[i]; /* 건물(light): 초기값으로 w->buildings[i] 이용 */
        if (light->type == CORE_BLD_LIGHTHOUSE && light->state == CORE_BSTATE_ACTIVE && light->operating &&
            expansion_centers_distance(light, b) <= 10 && expansion_adjacent_water_id(w, light) == water)
            return 115; /* 115 반환 */
    }
    return 100; /* 100 반환 */
}
