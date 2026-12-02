/* work — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_center_distance(const Building *b, int x, int y) { /* 중심 거리 관련 처리를 수행함 */
    int lx = b->x + (b->w - 1) / 2, rx = b->x + b->w / 2;
    int ty = b->y + (b->h - 1) / 2, by = b->y + b->h / 2; /* ty: 초기값으로 b->y + (b->h - 1) / 2, by = b->y + b->h / 2 이용 */
    return (x < lx ? lx - x : x > rx ? x - rx : 0) + (y < ty ? ty - y : y > by ? y - by : 0);
}

int expansion_centers_distance(const Building *a, const Building *b) { /* centers 거리 관련 처리를 수행함 */
    int x = exp_clamp(a->x + (a->w - 1) / 2, b->x + (b->w - 1) / 2, b->x + b->w / 2);
    int y = exp_clamp(a->y + (a->h - 1) / 2, b->y + (b->h - 1) / 2, b->y + b->h / 2);
    return expansion_center_distance(a, x, y); /* 건물 중심 사이 거리 반환 */
}

int expansion_working_present(const World *w, const Building *b, const Villager *v) { /* expansion_working_present 함수의 처리 범위를 정의함 */
    (void)w; /* 사용하지 않는 w 인자를 명시함 */
    if (!b || !v || b->state != CORE_BSTATE_ACTIVE || v->health <= 0 || v->workplace != b || v->incoming ||
        (v->state != CORE_VS_WORKING && v->state != CORE_VS_GUARD_POST))
        return 0; /* 0 반환 */
    CoreWorkSchedule schedule;
    if (!expansion_schedule(w, v, &schedule))
        return 0; /* 0 반환 */
    if (v->mission == CORE_MISSION_SCOUT || v->mission == CORE_MISSION_HUNT ||
        v->mission == CORE_MISSION_PATROL || v->mission == CORE_MISSION_COMBAT)
        return 1; /* 1 반환 */
    if (b->type == CORE_BLD_PEST_CONTROL && core_expansion_outfit(w, v->id) == 5 && !w->expansion->alarm)
        return 1;
    if (v->boat_port_id == b->id && b->type == CORE_BLD_PORT) /* v->boat_port_id == b->id && b->type == CORE_BLD_PORT 조건에 따라 분기함 */
        return 1;
    if (v->target != b || !v->at_target)
        return 0; /* 0 반환 */
    int x = v->current_x_milli / 1000, y = v->current_y_milli / 1000;
    return v->inside_building == b->id || (x == b->door_x && y == b->door_y) ||
           (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
}

int expansion_working_count(const World *w, const Building *b) { /* working 개수 관련 처리를 수행함 */
    int result = 0; /* 결과(result): 초기값으로 0 이용 */
    for (int i = 0; i < b->worker_count; i++)
        result += expansion_working_present(w, b, b->workers[i]);
    return result; /* 결과(result) 반환 */
}

int expansion_labor_milli(const World *w, const Building *b) { /* labor 천분단위 관련 처리를 수행함 */
    int n = w->defs.buildings[b->type].worker_slots; /* n: 초기값으로 w->defs.buildings[b->type].worker_slots 이용 */
    return n ? exp_clamp((int)((int64_t)b->daily_work_milli * 1000 / (n * CORE_EXP_WORKDAY_MINUTES * 1000)),
                         0, 7500)
           : b->type == CORE_BLD_WINDMILL ? 1000 /* 삼항 조건식의 조건별 대체값을 이어 선택함 */
                                          : 0;
}

int expansion_sqrt_milli(int value) { /* sqrt 천분단위 관련 처리를 수행함 */
    int64_t n = (int64_t)exp_clamp(value, 0, 7500) * 1000;
    int low = 0, high = 3000;
    while (low < high) { /* low < high인 동안 반복함 */
        int mid = (low + high + 1) / 2;
        if ((int64_t)mid * mid <= n)
            low = mid; /* 하한(low): mid 저장 */
        else
            high = mid - 1; /* 상한(high): mid - 1 저장 */
    }
    return low; /* 하한(low) 반환 */
}

int expansion_begin_work(World *w, Villager *v, Building *b) { /* 작업 처리를 시작함 */
    if (v->work_day != exp_day(w)) { /* v->work_day != exp_day(w) 조건에 따라 분기함 */
        v->work_day = exp_day(w);
        v->work_day_minutes = 0; /* v의 작업 일 게임분(work_day_minutes): 0 저장 */
    }
    int minutes = exp_clamp(CORE_EXP_WORKDAY_MINUTES - v->work_day_minutes, 0, 10);
    int effective = expansion_work_percent(w, v, b->type) * minutes * 10; /* 유효값(effective): 초기값으로 expansion_work_percent(w, v, b->type) * minutes * 10 이용 */
    if (b->type == CORE_BLD_OBSERVATORY && v->stats.intellect < 5)
        effective = 0;
    int n = w->defs.buildings[b->type].worker_slots; /* n: 초기값으로 w->defs.buildings[b->type].worker_slots 이용 */
    if (!minutes || !n)
        return 0;
    int previous_minutes = v->work_day_minutes; /* 이전값 게임분(previous_minutes): 초기값으로 v의 작업 일 게임분(work_day_minutes) 이용 */
    v->work_day_minutes += minutes;
    if (previous_minutes / 180 < v->work_day_minutes / 180 && v->work_day_minutes <= 360)
        expansion_mood_event(w, v, 7, 1, b->id, 1, 2); /* 주민에게 기간이 있는 기분 변화를 적용함 */
    expansion_production_work(w, b, minutes);
    b->actual_work_milli += minutes * 1000;
    b->daily_work_milli += effective; /* b의 일일 작업 천분단위(daily_work_milli): 유효값(effective) 더함 */
    if (b->type == CORE_BLD_OBSERVATORY)
        b->research_work_milli += effective;
    if (b->type == CORE_BLD_OBSERVATORY && effective > 0) /* b->type == CORE_BLD_OBSERVATORY && effective > 0 조건에 따라 분기함 */
        expansion_forecast_refresh(w, b);
    if (expansion_spec(b->type)->field == 0) {
        int event = expansion_agriculture_event(w, b->type); /* 사건(event): 초기값으로 expansion_agriculture_event 반환값 이용 */
        int credit = (int)((int64_t)effective * event / 1000);
        b->agriculture_work_milli += credit;
        w->expansion->farm_minutes += minutes; /* w->expansion->farm_minutes: 게임분(minutes) 더함 */
        if (exp_season(w) < 2 && expansion_spec(b->type)->annual_yield) {
            int64_t amount =
                (int64_t)effective * event * (expansion_has_research(w, 17) ? 108 : 100) + b->crop_work_carry; /* int64_t amount의 초기값·계산식을 이어 구성함 */
            b->crop_labor_milli += (int)(amount / 100000);
            b->crop_work_carry = (int)(amount % 100000); /* b의 영역자르기 작업 carry(crop_work_carry): (int)(amount % 100000) 저장 */
        }
    }
    int service_n = expansion_working_count(w, b); /* service_n: 초기값으로 근무 가능한 직원 수 이용 */
    int medical = expansion_is_medical(b->type), highest = 0, sum = 0;
    if (medical) {
        service_n = expansion_working_count(w, b); /* service_n: 근무 가능한 직원 수 저장 */
        for (int i = 0; i < b->worker_count; i++)
            if (expansion_working_present(w, b, b->workers[i])) {
                int value = b->workers[i]->stats.intellect; /* 값(value): 초기값으로 b->workers[i]->stats.intellect 이용 */
                sum += value;
                if (value > highest)
                    highest = value; /* highest: 값(value) 저장 */
            }
    }
    int base = expansion_service_base(b, service_n); /* 기준값(base): 초기값으로 expansion_service_base 반환값 이용 */
    if (medical && (b->type == CORE_BLD_HEALER   ? highest < 4
                    : b->type == CORE_BLD_CLINIC ? highest < 5 || sum < 7
                                                 : service_n < 2 || highest < 6 || sum < 10)) /* if의 조건식에 : service_n < 2 || highest < 6 || sum < 10)) 항목을 결합함 */
        base = 0;
    int education = b->type == CORE_BLD_SCHOOL || b->type == CORE_BLD_LIBRARY || b->type == CORE_BLD_ACADEMY;
    int teaching = education && b->service_credit_milli < base * 1000; /* teaching: 초기값으로 education && b->service_credit_milli < base * 1000 이용 */
    if (education)
        for (int i = 0; i < w->villager_count; i++)
            if (w->villagers[i]->leisure_building == b->id && w->villagers[i]->at_target) /* w->villagers[i]->leisure_building == b->id && w->villagers[i]->at_target 조건에 따라 분기함 */
                teaching = 1;
    if (education && !teaching)
        b->research_work_milli += effective; /* b의 연구 작업 천분단위(research_work_milli): 유효값(effective) 더함 */
    if (base && service_n > 0 && (!education || teaching) && expansion_qualified_present(w, b)) {
        int64_t numerator = (int64_t)effective * base * (2520 / service_n);
        if (expansion_is_medical(b->type) && expansion_has_research(w, 18)) /* expansion_is_medical(b->type) && expansion_has_research(w, 18) 조건에 따라 분기함 */
            numerator = numerator * 125 / 100;
        numerator += b->service_carry;
        int denominator = b->type == CORE_BLD_ART_MUSEUM ? 1058400 : 1360800; /* denominator: 초기값으로 b->type == CORE_BLD_ART_MUSEUM ? 1058400 : 1360800 이용 */
        b->service_credit_milli += (int)(numerator / denominator);
        if (b->type == CORE_BLD_ART_MUSEUM)
            b->service_credit_milli = /* if의 조건식에 b->service_credit_milli = 항목을 결합함 */
                exp_clamp(b->service_credit_milli, 0, exp_clamp(45000 - b->visits_today * 1000, 0, 45000));
        b->service_carry = (int)(numerator % denominator); /* b의 service_carry: (int)(numerator % denominator) 저장 */
    }
    int level = b->type == CORE_BLD_STALL          ? 1 /* level: 초기값으로 b->type == CORE_BLD_STALL ? 1 이용 */
                : b->type == CORE_BLD_MARKET       ? 2
                : b->type == CORE_BLD_TRADING_POST ? 3
                                                   : 0; /* : 0 식의 인자·연산을 이어 구성함 */
    if (level) {
        w->expansion->market_staff_efficiency = expansion_trade_efficiency(w);
        w->expansion->market_staff_day = exp_day(w); /* w->expansion->market_staff_day: 현재 일자 저장 */
        int cap = (int[]){0, 20, 80, 260}[level];
        int64_t numerator = (int64_t)effective * cap * (2520 / n) + w->expansion->trade_capacity_carry;
        w->expansion->trade_capacity_milli = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            exp_clamp(w->expansion->trade_capacity_milli + (int)(numerator / 1360800), 0, cap * 1000);
        w->expansion->trade_capacity_carry = (int)(numerator % 1360800); /* w->expansion->trade_capacity_carry: (int)(numerator % 1360800) 저장 */
    }
    return minutes; /* 게임분(minutes) 반환 */
}

CORE_API int32_t core_expansion_efficiency(const CoreWorld *w, int32_t id, int32_t type, int32_t *out) { /* 능률 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || !expansion_spec(type))
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    Villager *v = entity_find_villager(w, id);
    if (!v)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    *out = expansion_work_percent(w, v, type);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_profession_efficiency(const CoreWorld *w, int32_t id, int32_t field, /* profession 능률 관련 처리를 수행함 */
                                                      int32_t *out) { /* core_expansion_profession_efficiency 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || field < 0 || field >= 12) /* !w->expansion || field < 0 || field >= 12 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    const Villager *v = entity_find_villager(w, id);
    if (!v) /* 주민(v) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NOT_FOUND;
    static const int types[12] = {CORE_BLD_FARM,    CORE_BLD_LUMBER,   CORE_BLD_MINE,
                                  CORE_BLD_RANCH,   CORE_BLD_PORT,     CORE_BLD_HUNTER_CAMP, /* CORE_BLD_RANCH, CORE_BLD_PORT, CORE_BLD_HUNTER_CAMP 열거 항목을 정의함 */
                                  CORE_BLD_SAWMILL, CORE_BLD_BARRACKS, CORE_BLD_HEALER,
                                  CORE_BLD_MARKET,  CORE_BLD_LIBRARY,  CORE_BLD_MAGE_TOWER};
    int type = v->workplace && expansion_spec(v->workplace->type)->field == field ? v->workplace->type /* 종류(type): 초기값으로 v->workplace && expansion_spec(v->workplace->type)->field == field ? v->w… 이용 */
                                                                                  : types[field];
    *out = expansion_work_percent(w, v, type);
    return CORE_OK; /* 성공 코드를 반환함 */
}
