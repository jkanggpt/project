/* immigration — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_immigration_wait(World *w) { /* 이주 wait 관련 처리를 수행함 */
    static const int three_day[6] = {0, 35, 40, 45, 50, 55};
    return rng_range(&w->rng, 0, 99) < three_day[exp_clamp(w->rank, 0, 5)] ? 3 : 2; /* rng_range(&w->rng, 0, 99) < three_day[exp_clamp(w->rank, 0, 5)] ? 3 : 2 반환 */
}

void expansion_immigration_limits(int rank, int vacant, int winter, int *lo, int *hi) { /* 이주 한도 관련 처리를 수행함 */
    static const int minimum[6] = {2, 2, 3, 3, 4, 4}, maximum[6] = {2, 4, 5, 6, 6, 7}; /* minimum[6]: 배열·구조체 초기 항목을 지정함 */
    *hi = maximum[rank] < vacant ? maximum[rank] : vacant;
    *lo = minimum[rank] < *hi ? minimum[rank] : *hi;
    if (winter) { /* winter 조건에 따라 분기함 */
        *lo = (*lo + 1) / 2;
        *hi = (*hi + 1) / 2; /* hi: (*hi + 1) / 2 저장 */
    }
}

int expansion_immigration_count(World *w, int vacant) { /* 이주 개수 관련 처리를 수행함 */
    int lo, hi;
    expansion_immigration_limits(w->rank, vacant, 0, &lo, &hi);
    if (hi <= 0) /* hi <= 0 조건에 따라 분기함 */
        return 0;
    int count = rng_range(&w->rng, lo, hi);
    return exp_season(w) == 3 ? (count + 1) / 2 : count; /* exp_season(w) == 3 ? (count + 1) / 2 : count 반환 */
}
