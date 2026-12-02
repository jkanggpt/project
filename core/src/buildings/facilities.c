/* facilities — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

CORE_API int32_t core_expansion_tree_mature_age(int32_t kind) { /* 나무 mature age 관련 처리를 수행함 */
    static const int ages[4] = {16000, 28000, 48000, 72000};
    return kind >= 1 && kind <= 4 ? ages[kind - 1] : 0; /* kind >= 1 && kind <= 4 ? ages[kind - 1] : 0 반환 */
}

CORE_API int32_t core_expansion_facility(const CoreWorld *w, int32_t id, int32_t type, int32_t x, int32_t y, /* core_expansion_facility: 선택 시설의 실제 운영 정보를 조회함 */
                                         int32_t rotation, CoreFacilityView *out) { /* core_expansion_facility 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    const Building *b = id ? entity_find_building(w, id) : NULL;
    Building candidate = {0}; /* 건물(candidate): 모든 필드를 0으로 초기화함 */
    if (id && !b)
        return CORE_ERR_NOT_FOUND;
    if (!b) { /* 건물(b) 중 누락된 인자가 있는지 확인함 */
        const ExpansionBuildingSpec *s = expansion_spec(type);
        if (!s)
            return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
        candidate.type = type;
        candidate.x = x;
        candidate.y = y; /* candidate의 세로좌표(y): 세로좌표(y) 저장 */
        candidate.w = (rotation & 1) ? s->h : s->w;
        candidate.h = (rotation & 1) ? s->w : s->h;
        b = &candidate; /* 건물(b): 건물(candidate) 저장 */
    }
    const ExpansionBuildingSpec *s = expansion_spec(b->type);
    *out = (CoreFacilityView){0}; /* 시설 정보(out): (CoreFacilityView){0} 저장 */
    out->id = b->id;
    out->type_serial = b->type_serial;
    out->radius = s->radius; /* out의 반경(radius): s의 반경(radius) 저장 */
    out->sight = s->sight;
    if (s->category == CORE_CAT_TOWERS || b->type == CORE_BLD_HUNTER_CAMP ||
        b->type == CORE_BLD_HUNTING_LODGE) /* if의 조건식에 b->type == CORE_BLD_HUNTING_LODGE) 항목을 결합함 */
        out->sight = expansion_work_sight(w, b->type);
    out->attack = w->defs.buildings[b->type].attack;
    out->range = w->defs.buildings[b->type].attack_range; /* out의 사거리(range): w->defs.buildings[b->type].attack_range 저장 */
    out->cooldown = w->defs.buildings[b->type].attack_cooldown;
    if (b->type == CORE_BLD_KEEP) {
        const BuildingDef *d = world_building_def(w, CORE_BLD_KEEP); /* 건물 정의(d): 초기값으로 world_building_def 반환값 이용 */
        out->attack = d->attack;
        out->range = d->attack_range;
        out->cooldown = d->attack_cooldown; /* out의 재사용대기시간(cooldown): d의 공격간격(attack_cooldown) 저장 */
    }
    out->assigned = b->worker_count;
    out->present = expansion_working_count(w, b); /* out의 present: 근무 가능한 직원 수 저장 */
    out->labor_milli = id ? expansion_labor_milli(w, b) : 1000;
    out->combat_guard_id = b->combat_guard_id;
    out->stopped_reason = id ? b->blocked_reason : 0; /* out의 stopped 사유(stopped_reason): id ? b->blocked_reason : 0 저장 */
    out->nominal_milli = b->type == CORE_BLD_CLAY_PIT    ? 8000
                         : b->type == CORE_BLD_QUARRY    ? 8000
                         : b->type == CORE_BLD_MINE      ? 24000 /* out->stopped_reason의 초기값·계산식을 이어 구성함 */
                         : b->type == CORE_BLD_MANA_MINE ? 50000
                                                         : s->output[CORE_RES_LOGS];
    out->annual_yield = s->annual_yield; /* out의 연간생산량(annual_yield): s의 연간생산량(annual_yield) 저장 */
    int nominal_fuel = 0;
    (void)expansion_recipe_plan(w, b, 1000, 1000, 0, out->nominal_input, out->nominal_output, &nominal_fuel);
    int factor = id ? expansion_production_factor(w, b) : 0; /* factor: 초기값으로 id ? expansion_production_factor(w, b) : 0 이용 */
    int attendance =
        s->workers ? exp_clamp(b->actual_work_milli / (s->workers * CORE_EXP_WORKDAY_MINUTES), 0, 1000) : 0;
    int ratio = expansion_recipe_plan(w, b, factor, attendance, 1, out->actual_input, out->actual_output, /* 비율(ratio): 초기값으로 expansion_recipe_plan(w, b, factor, attendance, 1, out->actual_input, out… 이용 */
                                      &out->fuel_milli);
    for (int res = 0; res < CORE_RES_COUNT; res++) {
        out->actual_input[res] = out->actual_input[res] * ratio / 1000; /* out->actual_input[res]: out->actual_input[res] * ratio / 1000 저장 */
        out->actual_output[res] = out->actual_output[res] * ratio / 1000;
    }
    out->fuel_milli = out->fuel_milli * ratio / 1000; /* out의 연료 천분단위(fuel_milli): out->fuel_milli * ratio / 1000 저장 */
    int level = b->type == CORE_BLD_STALL          ? 1
                : b->type == CORE_BLD_MARKET       ? 2
                : b->type == CORE_BLD_TRADING_POST ? 3 /* out->fuel_milli의 초기값·계산식을 이어 구성함 */
                                                   : 0;
    if (level) {
        out->trade_base = (int[]){0, 20, 80, 260}[level]; /* out의 거래 기준값(trade_base): (int[]){0, 20, 80, 260}[level] 저장 */
        out->trade_limit = expansion_trade_limit(w);
        out->trade_used = w->expansion->trade_used;
        out->trade_efficiency = expansion_trade_efficiency(w); /* out의 거래 능률(trade_efficiency): expansion_trade_efficiency 반환값 저장 */
        out->trade_next_day = w->expansion->market_next_restock_day;
    }
    int r = s->radius; /* r: 초기값으로 s의 반경(radius) 이용 */
    for (int yy = b->y - r; yy < b->y + b->h + r; yy++)
        for (int xx = b->x - r; xx < b->x + b->w + r; xx++) {
            if (!grid_in_bounds(&w->grid, xx, yy) || expansion_center_distance(b, xx, yy) > r) /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                continue;
            int p = grid_index(&w->grid, xx, yy);
            const CoreExpansionTileView *t = &w->expansion->tiles[p]; /* 타일 정보(t): 초기값으로 &w->expansion->tiles[p] 이용 */
            if (!t->explored)
                continue;
            if (t->tree_kind && t->tree_age >= core_expansion_tree_mature_age(t->tree_kind) && /* t->tree_kind && t->tree_age >= core_expansion_tree_mature_age(t->tree_kind) && 조건에 따라 분기함 */
                t->tree_logs_milli > 0) {
                out->mature_trees++;
                if (t->tree_kind == 4) /* t->tree_kind == 4 조건에 따라 분기함 */
                    out->magic_logs_milli += t->tree_logs_milli;
                else
                    out->logs_milli += t->tree_logs_milli; /* out의 원목 천분단위(logs_milli): t의 나무 원목 천분단위(tree_logs_milli) 더함 */
            }
            out->deposits[CORE_RES_STONE] += t->stone_milli;
            out->deposits[CORE_RES_CLAY] += t->clay_milli; /* out->deposits[CORE_RES_CLAY]: t의 점토 천분단위(clay_milli) 더함 */
            if (t->ore_kind >= 0 && t->ore_kind < CORE_RES_COUNT)
                out->deposits[t->ore_kind] += t->ore_milli; /* out->deposits[t->ore_kind]: t의 광석 천분단위(ore_milli) 더함 */
        }
    return CORE_OK; /* 성공 코드를 반환함 */
}
