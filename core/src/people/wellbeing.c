/* expansion_wellbeing.c — 장기 행복도와 사건 기분, 영구 인구 안전망 */
#include "expansion.h"
#include "villager_ai.h"
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */

int expansion_permanent(const World *w) { /* expansion_permanent 함수의 처리 범위를 정의함 */
    int n = 0, i;
    for (i = 0; i < w->villager_count; i++) /* i = 0부터 i < w->villager_count 동안 반복함 */
        n += !w->villagers[i]->contract_end_tick;
    return n; /* n 반환 */
}
int expansion_departure_allowed(World *w, const Villager *v, int reserve) { /* 이탈 allowed 관련 처리를 수행함 */
    int i, pending = 0, pop = expansion_permanent(w); /* int i, pending: 0, pop = expansion_permanent(w) 저장 */
    if (v->contract_end_tick)
        return 1;
    for (i = 0; i < w->villager_count; i++) /* i = 0부터 i < w->villager_count 동안 반복함 */
        pending += w->villagers[i] != v && !w->villagers[i]->contract_end_tick &&
                   w->villagers[i]->state == CORE_VS_LEAVING;
    if (pop - (reserve ? pending : 0) <= 8) { /* pop - (reserve ? pending : 0) <= 8 조건에 따라 분기함 */
        w->expansion->blocked_floor8++;
        return 0; /* 0 반환 */
    }
    return 1; /* 1 반환 */
}
void expansion_wellbeing_sample(World *w, Villager *v) { /* 생활만족 표본 관련 처리를 수행함 */
    int i, needs[3] = {v->needs.hunger, v->needs.rest, v->needs.safety}; /* int i, needs[3]: 배열·구조체 초기 항목을 지정함 */
    for (i = 0; i < 3; i++)
        v->need_sums[i] += needs[i];
    v->need_samples++; /* v의 필요량 표본수(need_samples)를 1 증가시킴 */
    if (v->needs.hunger < 20)
        v->hunger_ticks++;
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        v->hunger_ticks = 0;
    if (v->hunger_ticks >= 72 && v->hunger_event_day != exp_day(w)) {
        v->mood = exp_clamp(v->mood - 8, -200, 200); /* v의 기분(mood): v->mood - 8의 -200~200 범위 제한값 저장 */
        v->hunger_event_day = exp_day(w);
        v->mood_cause = 1; /* v의 기분 cause(mood_cause): 1 저장 */
    }
    v->happiness = expansion_mood(w, v); /* v의 행복도(happiness): 주민의 현재 기분 저장 */
}
void expansion_wellbeing_daily(World *w, Villager *v) { /* 생활만족 처리를 하루 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    (void)w;
    if (v->need_samples)
        for (i = 0; i < 3; i++) { /* i = 0부터 i < 3 동안 반복함 */
            int actual = v->need_sums[i] * 1000 / v->need_samples;
            v->long_needs[i] = (v->long_needs[i] * 3 + actual + 2) / 4;
            v->need_sums[i] = 0; /* v->need_sums[i]: 0 저장 */
        }
    v->need_samples = 0;
    v->mood += v->mood > 0 ? -exp_clamp(v->mood, 0, 2) : exp_clamp(-v->mood, 0, 2); /* v의 기분(mood): v->mood > 0 ? -exp_clamp(v->mood, 0, 2) : exp_clamp(-v->mood, 0, 2) 더함 */
    if (v->flags & CORE_VF_UNPAID) {
        v->mood = exp_clamp(v->mood - 6, -200, 200);
        v->mood_cause = 2; /* v의 기분 cause(mood_cause): 2 저장 */
    }
    v->happiness = expansion_mood(w, v); /* v의 행복도(happiness): 주민의 현재 기분 저장 */
}
void expansion_hurt(World *w, Villager *v, int damage, int raid) { /* expansion_hurt 함수의 처리 범위를 정의함 */
    if (damage <= 0) /* damage <= 0 조건에 따라 분기함 */
        return;
    expansion_mood_event(w, v, 17, -5, v->damage_source, 12, 0);
    v->injury_tick = w->clock.tick; /* v의 injury 틱(injury_tick): w->clock.tick 저장 */
    if (v->health < 35 && !v->critical) {
        expansion_mood_event(w, v, 18, -4, v->damage_source, 144, 1);
        v->critical = 1; /* v의 critical: 1 저장 */
    } else if (v->health >= 35)
        v->critical = 0;
    if (raid && v->threat_raid != raid) { /* raid && v->threat_raid != raid 조건에 따라 분기함 */
        expansion_mood_event(w, v, 24, -5, raid, 1000000000, 0);
        v->threat_raid = raid; /* v의 위협 습격(threat_raid): 습격(raid) 저장 */
    }
    v->happiness = expansion_mood(w, v); /* v의 행복도(happiness): 주민의 현재 기분 저장 */
}
CORE_API int32_t core_expansion_immigration(const CoreWorld *w, CoreImmigrationView *out) { /* 이주 관련 처리를 수행함 */
    const ExpansionState *e; /* 확장 상태(e) 저장 공간을 선언함 */
    int i, disease = 0, sum = 0, day, rank;
    if (!w || !out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    e = w->expansion;
    if (!e)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    *out = (CoreImmigrationView){0};
    day = exp_day(w);
    rank = w->rank; /* 등급(rank): w의 등급(rank) 저장 */
    out->permanent = expansion_permanent(w);
    out->last_day = e->last_arrival_day;
    out->next_day = e->immigration_day; /* out의 다음값 일(next_day): e의 이주 일(immigration_day) 저장 */
    out->special_waves = e->starter_waves - (e->pending_arrivals > 0 && e->pending_type == 1);
    out->refill_day = e->refill_day;
    out->vacant = expansion_available_housing((World *)w); /* out의 vacant: expansion_available_housing 반환값 저장 */
    out->required_happiness = (int[]){0, 42, 50, 58, 66, 75}[rank];
    out->food_needed = ((out->permanent * 3 + 1) / 2 + (int[]){0, 20, 35, 50, 70, 90}[rank]) * 1000;
    out->food_available = expansion_bank_have(w, CORE_RES_FOOD); /* out의 식량 가용량(food_available): 사용 가능한 자원 천분값 저장 */
    out->road_ok = 1;
    for (i = 0; i < w->villager_count; i++) {
        const Villager *v = w->villagers[i]; /* 주민(v): 초기값으로 w->villagers[i] 이용 */
        if (v->contract_end_tick)
            continue;
        sum += v->happiness; /* 합계(sum): v의 행복도(happiness) 더함 */
        out->water_served += v->water_building != 0;
        disease += v->sick_ticks > 0;
        if (v->incoming) /* v->incoming 조건으로 합류 대기·이탈 여부를 구분함 */
            out->status = CORE_IMM_ARRIVING;
        if (v->home && !e->connected[grid_index(&w->grid, v->home->door_x, v->home->door_y)])
            out->road_ok = 0; /* out의 도로 성공여부(road_ok): 0 저장 */
    }
    out->happiness = out->permanent ? sum / out->permanent : 0;
    if (!rank) { /* 등급(rank) 중 0 또는 널인 값이 있는지 확인함 */
        uint32_t schedule = (uint32_t)w->seed * UINT32_C(2654435761);
        out->status = e->pending_arrivals    ? CORE_IMM_ARRIVING
                      : e->starter_waves < 2 ? CORE_IMM_SPECIAL /* out->status의 초기값·계산식을 이어 구성함 */
                                             : CORE_IMM_REFILL;
        out->next_day = e->starter_waves == 0   ? 4 + (int)((schedule >> 8) % 3u)
                        : e->starter_waves == 1 ? 8 + (int)((schedule >> 14) % 3u) /* out->next_day의 초기값·계산식을 이어 구성함 */
                                                : e->refill_day;
        out->minimum = out->maximum = e->starter_waves < 2 ? 2 : out->permanent < 8;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    expansion_immigration_limits(rank, out->vacant, 0, &out->minimum, &out->maximum);
    if (out->maximum > out->vacant) /* out->maximum > out->vacant 조건에 따라 분기함 */
        out->maximum = out->vacant;
    if (out->minimum > out->maximum)
        out->minimum = out->maximum; /* out의 최솟값(minimum): out의 최댓값(maximum) 저장 */
    if (exp_season(w) == 3) {
        out->minimum = (out->minimum + 1) / 2;
        out->maximum = (out->maximum + 1) / 2; /* out의 최댓값(maximum): (out->maximum + 1) / 2 저장 */
    }
    if (day < out->next_day)
        out->reasons |= CORE_IMM_COOLDOWN; /* out의 reasons: 코어 imm 재사용대기(CORE_IMM_COOLDOWN) 비트 표식을 합침 */
    if (out->vacant <= 0)
        out->reasons |= CORE_IMM_HOUSING;
    if (out->water_served < out->permanent) /* out->water_served < out->permanent 조건에 따라 분기함 */
        out->reasons |= CORE_IMM_WATER;
    if (out->food_available < out->food_needed)
        out->reasons |= CORE_IMM_FOOD; /* out의 reasons: 코어 imm 식량(CORE_IMM_FOOD) 비트 표식을 합침 */
    if ((e->disaster_day && day < e->disaster_day + 5) || disease * 2 > out->permanent || e->plague_days)
        out->reasons |= CORE_IMM_DISASTER;
    if (out->happiness < out->required_happiness) /* out->happiness < out->required_happiness 조건에 따라 분기함 */
        out->reasons |= CORE_IMM_HAPPINESS;
    if (out->status != CORE_IMM_ARRIVING)
        out->status = out->reasons & CORE_IMM_COOLDOWN ? CORE_IMM_WAIT /* out의 처리상태(status): out->reasons & CORE_IMM_COOLDOWN ? CORE_IMM_WAIT 저장 */
                      : out->reasons                   ? CORE_IMM_BLOCKED
                                                       : CORE_IMM_READY;
    return CORE_OK; /* 성공 코드를 반환함 */
}
