/* trade_rules — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_trade_efficiency(const World *w) { /* 거래 능률 관련 처리를 수행함 */
    int level = expansion_market_level(w), total = 0, count = 0;
    if (!level) /* level 중 누락된 인자가 있는지 확인함 */
        return 0;
    for (int i = 0; i < w->building_count; i++) {
        const Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        int n = b->type == CORE_BLD_STALL          ? 1
                : b->type == CORE_BLD_MARKET       ? 2
                : b->type == CORE_BLD_TRADING_POST ? 3 /* const Building *b의 초기값·계산식을 이어 구성함 */
                                                   : 0;
        if (n != level || b->state != CORE_BSTATE_ACTIVE)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        for (int j = 0; j < b->worker_count; j++)
            if (expansion_working_present(w, b, b->workers[j])) {
                total += expansion_work_percent(w, b->workers[j], b->type); /* 합계(total): 주민의 작업 능률 더함 */
                count++; /* 개수(count)를 1 증가시킴 */
            }
    }
    if (!count) /* 개수(count) 중 누락된 인자가 있는지 확인함 */
        return 0;
    return total / count; /* total / count 반환 */
}

int expansion_trade_limit(const World *w) { /* 거래 한도 관련 처리를 수행함 */
    int average = expansion_trade_efficiency(w), level = expansion_market_level(w); /* average: 초기값으로 expansion_trade_efficiency 반환값 이용 */
    if (!average || !level)
        return 0;
    int base = (int[]){0, 20, 80, 260}[level]; /* 기준값(base): 초기값으로 (int[]){0, 20, 80, 260}[level] 이용 */
    return base + base * exp_clamp(average - 100, 0, 200) / 800 -
           base * exp_clamp(100 - average, 0, 75) / 750; /* int base의 초기값·계산식을 이어 구성함 */
}
