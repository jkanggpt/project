/* consumption — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

CORE_API int32_t core_expansion_daily_requirements(const CoreWorld *w, int32_t out[CORE_RES_COUNT]) { /* core_expansion_daily_requirements: 합류 주민과 시설의 일일 필수 자원을 집계함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    memset(out, 0, CORE_RES_COUNT * sizeof(*out)); /* 출력값(out) 메모리를 0으로 채움 */
    int fuel = 0;
    for (int i = 0; i < w->villager_count; i++) {
        const Villager *v = w->villagers[i]; /* 주민(v): 초기값으로 w->villagers[i] 이용 */
        if (v->incoming || v->state == CORE_VS_LEAVING)
            continue;
        out[CORE_RES_FOOD] += 1000; /* 합류 주민 1명의 일일 식량 1개를 천분값 1000으로 더함 */
        if (v->workplace && !v->contract_end_tick)
            out[CORE_RES_GOLD] += w->defs.buildings[v->workplace->type].wage * 1000; /* 계약 종료 대기가 없는 직원의 건물별 일당을 더함 */
    }
    for (int i = 0; i < w->expansion->animal_count; i++) {
        const CoreAnimalView *a = &w->expansion->animals[i]; /* 동물(a): 초기값으로 &w->expansion->animals[i] 이용 */
        if (!a->alive || !a->owner)
            continue;
        out[CORE_RES_FOOD] += expansion_animal_feed(w, a, entity_find_building(w, a->owner)); /* 살아 있는 소유 가축의 일일 사료를 식량 요구량에 더함 */
    }
    for (int i = 0; i < w->building_count; i++) {
        const Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        if (b->state != CORE_BSTATE_ACTIVE)
            continue;
        const ExpansionBuildingSpec *spec = expansion_spec(b->type); /* 건물 명세(spec): 초기값으로 건물 종류의 기본 명세 이용 */
        if (!(expansion_is_medical(b->type) && !b->operating))
            out[CORE_RES_GOLD] += spec->upkeep * 1000;
        if (exp_season(w) == 3 && spec->heating_milli && (!spec->residents || b->resident_count)) { /* 겨울에는 가동 건물과 입주 주거의 난방 요구량을 계산함 */
            int need = spec->heating_milli * (expansion_has_research(w, 19) ? 80 : 100) / 100;
            if (expansion_event_active(w, CORE_NATURE_COLD_SNAP))
                need = need * 130 / 100; /* 한파가 있으면 난방 요구량을 130%로 늘림 */
            fuel += need; /* 연료(fuel): 필요량(need) 더함 */
        }
    }
    fuel = exp_clamp(fuel - w->expansion->fuel_milli, 0, INT32_MAX); /* 연료(fuel): fuel - w->expansion->fuel_milli의 0~INT32_MAX 범위 제한값 저장 */
    int coal = exp_clamp((fuel + EXPANSION_COAL_FUEL_MILLI - 1) / EXPANSION_COAL_FUEL_MILLI, 0, w->bank.amount[CORE_RES_COAL]);
    out[CORE_RES_COAL] = coal * 1000;
    fuel = exp_clamp(fuel - coal * EXPANSION_COAL_FUEL_MILLI, 0, INT32_MAX); /* 연료(fuel): fuel - coal * EXPANSION_COAL_FUEL_MILLI의 0~INT32_MAX 범위 제한값 저장 */
    int logs = exp_clamp((fuel + 999) / 1000, 0, w->bank.amount[CORE_RES_LOGS]);
    out[CORE_RES_LOGS] = logs * 1000;
    fuel = exp_clamp(fuel - logs * 1000, 0, INT32_MAX); /* 연료(fuel): fuel - logs * 1000의 0~INT32_MAX 범위 제한값 저장 */
    out[CORE_RES_WOOD] = ((fuel + 999) / 1000) * 1000;
    return CORE_OK; /* 성공 코드를 반환함 */
}
