/* harvest — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int64_t expansion_harvest_deferred(const Building *b) { /* 수확 deferred 관련 처리를 수행함 */
    return (int64_t)(((uint64_t)(uint32_t)b->harvest_deferred_hi << 32) | (uint32_t)b->harvest_deferred_lo); /* (int64_t)(((uint64_t)(uint32_t)b->harvest_deferred_hi << 32) | (uint32_t)… 반환 */
}

void expansion_harvest_defer(Building *b, int64_t amount) { /* 수확 defer 관련 처리를 수행함 */
    int64_t old = expansion_harvest_deferred(b); /* 이전값(old): 초기값으로 expansion_harvest_deferred 반환값 이용 */
    int64_t value = amount > 0 && old > INT64_MAX - amount ? INT64_MAX
                    : amount < 0 && amount < -old          ? 0
                                                           : old + amount; /* int64_t value의 초기값·계산식을 이어 구성함 */
    b->harvest_deferred_lo = (int32_t)(uint32_t)value;
    b->harvest_deferred_hi = (int32_t)((uint64_t)value >> 32); /* b의 수확 deferred hi(harvest_deferred_hi): (int32_t)((uint64_t)value >> 32) 저장 */
}

void expansion_harvest_release(World *w) { /* 수확 해제 관련 처리를 수행함 */
    static const int cumulative[6] = {10, 25, 45, 70, 90, 100}; /* cumulative[6]: 배열·구조체 초기 항목을 지정함 */
    int day = exp_day(w), year_day = (day - 1) % 48 + 1;
    if (year_day < 25 || year_day > 30 || exp_minute(w) < 480)
        return; /* 현재 함수 처리를 끝냄 */
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if (b->annual_harvest_year != exp_year(w) || b->annual_harvest_day >= day) /* b->annual_harvest_year != exp_year(w) || b->annual_harvest_day >= day 조건에 따라 분기함 */
            continue;
        int target = (int)((int64_t)b->annual_harvest_total * cumulative[year_day - 25] / 100);
        expansion_harvest_defer(b, target - b->annual_harvest_released); /* 수확 defer 처리에 expansion_harvest_defer 함수를 이용함 */
        b->annual_harvest_released = target;
        b->annual_harvest_day = day; /* b의 annual 수확 일(annual_harvest_day): 일자(day) 저장 */
    }
}

CORE_API int32_t core_expansion_harvest(const CoreWorld *w, int32_t id, CoreHarvestView *out) { /* 수확 관련 처리를 수행함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    const Building *b = entity_find_building(w, id); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    if (!w->expansion || !b || !expansion_spec(b->type)->annual_yield)
        return CORE_ERR_INVALID_ARG;
    *out = (CoreHarvestView){b->annual_harvest_total, b->annual_harvest_released, b->annual_harvest_year, /* 출력값(out): (CoreHarvestView){b->annual_harvest_total, b->annual_harvest_released, b-… 저장 */
                             b->annual_harvest_day, expansion_harvest_deferred(b) + b->pending_harvest_milli};
    return CORE_OK; /* 성공 코드를 반환함 */
}
