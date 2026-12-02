/* expansion_people.c — 다섯 능력치, 실제 근무 숙련, 생활 시간표와 계약 주민 */
#include "difficulty.h"
#include "expansion.h"
#include "population.h" /* population.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static const int WEIGHTS[12][5] = {{35, 0, 30, 20, 15}, {40, 20, 30, 10, 0}, {40, 0, 35, 15, 10},
                                   {0, 15, 30, 30, 25}, {0, 30, 10, 40, 20}, {10, 40, 20, 30, 0},
                                   {10, 0, 20, 40, 30}, {35, 30, 25, 10, 0}, {0, 0, 15, 35, 50}, /* 순서에 맞춰 {10, 0, 20, 40, 30}, {35, 30, 25, 10, 0}, {0, 0, 15, 35, 50} 초기 데이터를 배치함 */
                                   {0, 25, 0, 25, 50},  {0, 20, 0, 30, 50},  {0, 0, 15, 15, 70}};
static const int COEFF[10] = {500, 600, 750, 950, 1200, 1450, 1800, 2200, 2700, 3400};
static int stat(const Villager *v, int i) { /* 능력치 관련 처리를 수행함 */
    switch (i) {
    case 0:
        return v->stats.strength; /* v->stats.strength 반환 */
    case 1:
        return v->stats.agility;
    case 2: /* 2인 경우를 처리함 */
        return v->stats.vitality;
    case 3:
        return v->stats.dexterity; /* v->stats.dexterity 반환 */
    default:
        return v->stats.intellect; /* v->stats.intellect 반환 */
    }
}
static void set_stat(Villager *v, int i, int value) { /* 능력치 처리를 설정함 */
    switch (i) {
    case 0:
        v->stats.strength = value; /* v->stats.strength: 값(value) 저장 */
        break;
    case 1:
        v->stats.agility = value; /* v->stats.agility: 값(value) 저장 */
        break;
    case 2:
        v->stats.vitality = value; /* v->stats.vitality: 값(value) 저장 */
        break;
    case 3:
        v->stats.dexterity = value; /* v->stats.dexterity: 값(value) 저장 */
        break;
    default:
        v->stats.intellect = value; /* v->stats.intellect: 값(value) 저장 */
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
}
static int draw_stat(World *w) { /* 능력치 처리를 그림 */
    static const int ends[9] = {400, 1300, 3200, 6600, 8900, 9700, 9940, 9990, 10000};
    int roll = rng_range(&w->rng, 0, 9999), i;
    for (i = 0; i < 9; i++) /* i = 0부터 i < 9 동안 반복함 */
        if (roll < ends[i])
            return i + 1;
    return 9; /* 9 반환 */
}
void expansion_initialize_villager(World *w, Villager *v) { /* 주민 처리를 초기화함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < 5; i++) {
        v->initial_stats[i] = draw_stat(w);
        set_stat(v, i, v->initial_stats[i]); /* 능력치 처리를 설정함 (set_stat) */
    }
    v->personal_id = w->expansion->next_person_id++;
    v->water = 80; /* v의 물(water): 80 저장 */
    v->hygiene = 80;
    v->meal_day = 0;
    v->visit_day = 0; /* v의 방문 일(visit_day): 0 저장 */
    v->current_x_milli = v->loc_x * 1000 + 500;
    v->current_y_milli = v->loc_y * 1000 + 500;
    v->mood = 0; /* v의 기분(mood): 0 저장 */
    v->long_needs[0] = v->needs.hunger * 1000;
    v->long_needs[1] = v->needs.rest * 1000;
    v->long_needs[2] = v->needs.safety * 1000; /* v->long_needs[2]: v->needs.safety * 1000 저장 */
    v->happiness = expansion_mood(w, v);
}
CORE_API int32_t core_expansion_skill_threshold(int32_t level) { /* 숙련도 문턱 관련 처리를 수행함 */
    return level >= 0 && level <= 3 ? (int[]){0, 6912, 25920, 64800}[level] : -1;
}
CORE_API int32_t core_expansion_stat_xp_threshold(int32_t level) { /* 능력치 경험치 문턱 관련 처리를 수행함 */
    static const int thresholds[9] = {12, 24, 40, 66, 90, 124, 172, 236, 300};
    return level >= 1 && level < CORE_EXP_STAT_LIMIT ? thresholds[level - 1] * 1000 : 0; /* level >= 1 && level < CORE_EXP_STAT_LIMIT ? thresholds[level - 1] * 1000 … 반환 */
}
CORE_API int32_t core_expansion_weights(int32_t type, int32_t out[5]) { /* 가중치목록 관련 처리를 수행함 */
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    if (!out)
        return CORE_ERR_NULL_ARG;
    if (!s || s->field < 0 || s->field >= 12) /* !s || s->field < 0 || s->field >= 12 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    for (int i = 0; i < 5; i++)
        out[i] = s->category == CORE_CAT_TOWERS && s->field == 7 ? (int[]){0, 40, 20, 40, 0}[i] /* out[i]: s->category == CORE_CAT_TOWERS && s->field == 7 ? (int[]){0, 40, 20, 40, … 저장 */
                                                                 : WEIGHTS[s->field][i];
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int skill_bonus(int minutes) { /* 숙련도 bonus 관련 처리를 수행함 */
    static const int bonus[4] = {0, 20, 50, 100}; /* bonus[4]: 배열·구조체 초기 항목을 지정함 */
    int ends[4];
    for (int level = 0; level < 4; level++)
        ends[level] = core_expansion_skill_threshold(level); /* ends[level]: core_expansion_skill_threshold 반환값 저장 */
    int i;
    for (i = 1; i < 4; i++)
        if (minutes < ends[i]) /* minutes < ends[i] 조건에 따라 분기함 */
            return bonus[i - 1] +
                   (bonus[i] - bonus[i - 1]) * (minutes - ends[i - 1]) / (ends[i] - ends[i - 1]);
    return 100; /* 100 반환 */
}
int expansion_work_percent(const World *w, const Villager *v, int type) { /* expansion_work_percent: 능력치와 숙련도로 개인 작업 능률을 계산함 */
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    int field = s->field, weighted = 0, i, traits = 100, result;
    if (field < 0 || field >= 12)
        return 100; /* 100 반환 */
    for (i = 0; i < 5; i++) {
        int weight = WEIGHTS[field][i];
        if (s->category == CORE_CAT_TOWERS && field == 7) /* s->category == CORE_CAT_TOWERS && field == 7 조건에 따라 분기함 */
            weight = (int[]){0, 40, 20, 40, 0}[i];
        weighted += COEFF[exp_clamp(stat(v, i), 1, 10) - 1] * weight; /* weighted: COEFF[exp_clamp(stat(v, i), 1, 10) - 1] * weight 더함 */
    }
    for (i = 0; i < 2; i++)
        if (v->traits[i] >= 0 && v->traits[i] < w->defs.trait_count) /* v->traits[i] >= 0 && v->traits[i] < w->defs.trait_count 조건에 따라 분기함 */
            traits += w->defs.traits[v->traits[i]].work_pct;
    result = (int)((int64_t)weighted * (100 + skill_bonus(v->skill_minutes[field])) * (50 + v->happiness) *
                   exp_clamp(traits, 20, 200) * exp_clamp(v->health, 25, 100) / 100000000000LL); /* 값을 하한과 상한 사이로 제한함 */
    if ((field == 1 || field == 2) && expansion_has_research(w, 1))
        result = result * 110 / 100;
    return exp_clamp(result, 25, 750); /* result의 25~750 범위 제한값 반환 */
}
int expansion_qualified(const World *w, const Building *b) { /* 자격여부 관련 처리를 수행함 */
    int sum = 0, highest = 0; /* 합계(sum): 초기값으로 0, highest = 0 이용 */
    (void)w;
    for (int i = 0; i < b->worker_count; i++) {
        int n = b->workers[i]->stats.intellect; /* n: 초기값으로 b->workers[i]->stats.intellect 이용 */
        sum += n;
        if (n > highest)
            highest = n; /* highest: n 저장 */
    }
    switch (b->type) {
    case CORE_BLD_HEALER: /* CORE_BLD_HEALER인 경우를 처리함 */
        return b->worker_count >= 1 && highest >= 4;
    case CORE_BLD_CLINIC:
        return b->worker_count >= 1 && highest >= 5 && sum >= 7; /* b->worker_count >= 1 && highest >= 5 && sum >= 7 반환 */
    case CORE_BLD_HOSPITAL:
        return b->worker_count >= 2 && highest >= 6 && sum >= 10;
    case CORE_BLD_SCHOOL: /* CORE_BLD_SCHOOL인 경우를 처리함 */
        return highest >= 5 && sum >= 7;
    case CORE_BLD_ACADEMY:
        return highest >= 7 && sum >= 15; /* highest >= 7 && sum >= 15 반환 */
    case CORE_BLD_OBSERVATORY:
        return highest >= 5;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return b->worker_count > 0 || !expansion_spec(b->type)->workers; /* b->worker_count > 0 || !expansion_spec(b->type)->workers 반환 */
    }
}
int expansion_qualified_present(const World *w, const Building *b) { /* 자격여부 present 관련 처리를 수행함 */
    int sum = 0, highest = 0, count = 0;
    for (int i = 0; i < b->worker_count; i++)
        if (expansion_working_present(w, b, b->workers[i])) { /* expansion_working_present(w, b, b->workers[i]) 조건에 따라 분기함 */
            int n = b->workers[i]->stats.intellect;
            sum += n;
            count++; /* 개수(count)를 1 증가시킴 */
            if (n > highest)
                highest = n; /* highest: n 저장 */
        }
    switch (b->type) {
    case CORE_BLD_HEALER: /* CORE_BLD_HEALER인 경우를 처리함 */
        return count >= 1 && highest >= 4;
    case CORE_BLD_CLINIC:
        return count >= 1 && highest >= 5 && sum >= 7; /* count >= 1 && highest >= 5 && sum >= 7 반환 */
    case CORE_BLD_HOSPITAL:
        return count >= 2 && highest >= 6 && sum >= 10;
    case CORE_BLD_SCHOOL: /* CORE_BLD_SCHOOL인 경우를 처리함 */
        return highest >= 5 && sum >= 7;
    case CORE_BLD_ACADEMY:
        return highest >= 7 && sum >= 15; /* highest >= 7 && sum >= 15 반환 */
    case CORE_BLD_OBSERVATORY:
        return highest >= 5;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return count > 0 || !expansion_spec(b->type)->workers; /* count > 0 || !expansion_spec(b->type)->workers 반환 */
    }
}
void expansion_assign(World *w) { /* expansion_assign: 비어 있는 일터와 주민의 배치를 갱신함 */
    int i, j, pass;
    for (i = 0; i < w->villager_count; i++) {
        Villager *v = w->villagers[i]; /* 주민(v): 초기값으로 w->villagers[i] 이용 */
        if (v->state == CORE_VS_LEAVING) {
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (v->home && v->home->state != CORE_BSTATE_ACTIVE)
            entity_unlink_resident(v); /* 주민과 주거 건물의 입주 연결을 해제함 */
        if (v->workplace && v->workplace->state != CORE_BSTATE_ACTIVE)
            entity_unlink_worker(v);
        { /* bonus의 순서에 맞춰 { 초기 데이터를 배치함 */
            Building *best = NULL;
            int score = v->home ? expansion_spec(v->home->type)->housing_mood : -100;
            for (j = 0; j < w->building_count; j++) { /* j = 0부터 j < w->building_count 동안 반복함 */
                Building *b = w->buildings[j];
                int slots = w->defs.buildings[b->type].resident_slots;
                if (b->state == CORE_BSTATE_ACTIVE && b->resident_count < slots && /* b->state == CORE_BSTATE_ACTIVE && b->resident_count < slots && 조건으로 완공·가동 상태를 구분함 */
                    expansion_spec(b->type)->housing_mood > score) {
                    best = b;
                    score = expansion_spec(b->type)->housing_mood; /* 점수(score): expansion_spec(b->type)->housing_mood 저장 */
                }
            }
            if (best && /* best && 조건에 따라 분기함 */
                entity_link_resident(best, v, w->defs.buildings[best->type].resident_slots) != CORE_OK)
                w->expansion->error = CORE_ERR_OUT_OF_MEMORY; /* w->expansion->error: 코어 err 출력값 of 메모리(CORE_ERR_OUT_OF_MEMORY) 저장 */
        }
    }
    /* 첫 일꾼을 먼저 분산한 뒤 남는 자리를 채워 무인 시설을 줄입니다. */
    for (pass = 0; pass < 8; pass++)
        for (i = 0; i < w->building_count; i++) {
            Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
            int slots = w->defs.buildings[b->type].worker_slots;
            Villager *best = NULL;
            int score = -1; /* 점수(score): 초기값으로 -1 이용 */
            if (!b->auto_assign || b->state != CORE_BSTATE_ACTIVE || b->worker_count >= slots ||
                b->worker_count > pass)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            for (j = 0; j < w->villager_count; j++) {
                Villager *v = w->villagers[j];
                int candidate; /* 이주후보(candidate) 저장 공간을 선언함 */
                if (v->workplace || v->state == CORE_VS_LEAVING || (v->flags & CORE_VF_MANUAL))
                    continue;
                if (b->type == CORE_BLD_HEALER && v->stats.intellect < 4) /* b->type == CORE_BLD_HEALER && v->stats.intellect < 4 조건에 따라 분기함 */
                    continue;
                candidate = expansion_work_percent(w, v, b->type);
                if (b->type == CORE_BLD_HOSPITAL) /* b->type == CORE_BLD_HOSPITAL 조건에 따라 분기함 */
                    candidate += v->stats.intellect * 50;
                if (candidate > score) {
                    score = candidate; /* 점수(score): 이주후보(candidate) 저장 */
                    best = v; /* 주민(best): 주민(v) 저장 */
                }
            }
            if (best) { /* best 조건에 따라 분기함 */
                if (entity_link_worker(b, best, slots) != CORE_OK)
                    w->expansion->error = CORE_ERR_OUT_OF_MEMORY;
                else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                    expansion_initialize_shift(w, b, best); /* shift 처리를 초기화함 (expansion_initialize_shift) */
            }
        }
    expansion_water_supply(w); /* 물 supply 처리에 expansion_water_supply 함수를 이용함 */
}
void expansion_water_supply(World *w) { /* 물 supply 관련 처리를 수행함 */
    int i, j; /* i·j 저장 공간을 선언함 */
    w->expansion->water_served = 0;
    for (i = 0; i < w->building_count; i++)
        w->buildings[i]->water_served = 0; /* w->buildings[i]->water_served: 0 저장 */
    for (i = 0; i < w->villager_count; i++) {
        Villager *v = w->villagers[i];
        Building *best = NULL; /* 건물(best): 초기값으로 널 포인터 이용 */
        const Building *home = v->home ? v->home : world_keep(w);
        int distance = INT32_MAX;
        v->water_building = 0; /* v의 물 건물(water_building): 0 저장 */
        if (!home || v->state == CORE_VS_LEAVING)
            continue;
        for (j = 0; j < w->building_count; j++) { /* j = 0부터 j < w->building_count 동안 반복함 */
            Building *b = w->buildings[j];
            int d = expansion_centers_distance(home, b);
            if (expansion_water_capacity(b->type) && b->state == CORE_BSTATE_ACTIVE && /* expansion_water_capacity(b->type) && b->state == CORE_BSTATE_ACTIVE && 조건으로 완공·가동 상태를 구분함 */
                b->water_served < expansion_water_capacity(b->type) && d <= expansion_water_radius(b->type) &&
                (d < distance ||
                 (d == distance && /* if의 조건식에 (d == distance && 항목을 결합함 */
                  (!best || (b->type == CORE_BLD_WATER_TOWER && best->type != CORE_BLD_WATER_TOWER) ||
                   (b->type == best->type && b->id < best->id))))) {
                distance = d; /* 거리(distance): d 저장 */
                best = b; /* 건물(best): 건물(b) 저장 */
            }
        }
        if (best) { /* best 조건에 따라 분기함 */
            best->water_served++;
            v->water_building = best->id;
            if (!v->contract_end_tick) /* v의 contract 종료 틱(contract_end_tick) 값이 비어 있는지 확인함 */
                w->expansion->water_served++; /* w->expansion->water_served를 1 증가시킴 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static int well_near(const World *w, const Villager *v) { /* well 가까운거리 관련 처리를 수행함 */
    (void)w;
    return v->water_building != 0; /* v->water_building != 0 반환 */
}
/* 배정된 우물의 물을 마시고 씻습니다. 식사 때 함께 물을 받아도 같은 규칙을 써야 합니다. 예전에는 식사 때
   물만 채워 물이 80 아래로 내려가지 않았고, 따로 우물에 가지 않아 위생이 0까지 떨어졌습니다(행복 −12). */
static void drink_at_well(World *w, Villager *v) { /* 급수 at well 관련 처리를 수행함 */
    v->water = 100;
    expansion_mood_event(w, v, 1, 1, 0, 12, 3); /* 주민에게 기간이 있는 기분 변화를 적용함 */
    if (v->hygiene < 65)
        v->hygiene = 65; /* v의 위생(hygiene): 65 저장 */
}
int expansion_available_housing(World *w) { /* 가용량 housing 관련 처리를 수행함 */
    int i, j, total = 0; /* int i, j, total: 0 저장 */
    int *remaining = w->expansion->queue;
    for (j = 0; j < w->building_count; j++)
        remaining[j] = /* for의 조건식에 remaining[j] = 항목을 결합함 */
            expansion_water_capacity(w->buildings[j]->type) && w->buildings[j]->state == CORE_BSTATE_ACTIVE
                ? expansion_water_capacity(w->buildings[j]->type) - w->buildings[j]->water_served
                : 0; /* expansion_water_capacity 호출의 후속 인자를 지정함: : 0 */
    for (i = 0; i < w->building_count; i++) {
        Building *home = w->buildings[i];
        int slots = w->defs.buildings[home->type].resident_slots - home->resident_count; /* 슬롯수(slots): 초기값으로 w->defs.buildings[home->type].resident_slots - home->resident_count 이용 */
        if (home->state != CORE_BSTATE_ACTIVE || slots <= 0)
            continue;
        for (j = 0; j < w->building_count && slots > 0; j++) { /* j = 0부터 j < w->building_count && slots > 0 동안 반복함 */
            Building *well = w->buildings[j];
            if (remaining[j] > 0 &&
                expansion_centers_distance(home, well) <= expansion_water_radius(well->type)) { /* centers 거리 처리에 expansion_centers_distance 함수를 이용함 */
                int supplied = slots < remaining[j] ? slots : remaining[j];
                total += supplied;
                slots -= supplied; /* 슬롯수(slots): supplied 뺌 */
                remaining[j] -= supplied; /* remaining[j]: supplied 뺌 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return total;
}
int expansion_mood(const World *w, const Villager *v) { /* 기분 관련 처리를 수행함 */
    int value = w->difficulty == 0 ? 31 : w->difficulty == 1 ? 23 : 15, i, commute = 0, traits = 0;
    int h = v->long_needs[0], r = v->long_needs[1], s = v->long_needs[2];
    int mood = exp_clamp(v->mood, -200, 200), absolute = abs(mood); /* 기분(mood): 초기값으로 v->mood의 -200~200), absolute = … 범위 제한값 이용 */
    int fraction =
        exp_clamp(10000 - 15 * (100000 - h) / 100 - (h < 40000 ? (40000 - h) / 2 : 0), -25000, 10000);
    fraction += /* exp_clamp 호출의 후속 인자를 지정함: fraction += */
        exp_clamp(10000 - 12 * (100000 - r) / 100 - (r < 30000 ? 35 * (30000 - r) / 100 : 0), -14000, 10000);
    fraction += exp_clamp(10000 - 14 * (100000 - s) / 100, -4000, 10000);
    fraction += (mood < 0 ? -1 : 1) * (30 * absolute + 3 * absolute * absolute / 4); /* fraction: (mood < 0 ? -1 : 1) * (30 * absolute + 3 * absolute * absolute / 4) 더함 */
    value += (fraction + (fraction >= 0 ? 500 : -500)) / 1000;
    value += v->home ? expansion_spec(v->home->type)->housing_mood : -18;
    value += well_near(w, v) ? 6 : -12; /* 값(value): well_near(w, v) ? 6 : -12 더함 */
    value += v->flags & CORE_VF_UNPAID ? -15 : v->workplace ? 5 : -3;
    value += (int[]){0, 5, 0, -6, -13}[w->expansion->tax];
    if (v->home && w->expansion->protected_cells[grid_index(&w->grid, v->home->x, v->home->y)]) /* v->home && w->expansion->protected_cells[grid_index(&w->grid, v->home->x, v->home->y)] 조건에 따라 분기함 */
        value += 4;
    value += v->hygiene >= 60   ? (v->hygiene - 60) * 6 / 40
             : v->hygiene >= 35 ? 0 /* value +의 초기값·계산식을 이어 구성함 */
                                : -5 - (35 - v->hygiene) / 5;
    if (v->home && v->workplace)
        commute = exp_dist(v->home->door_x, v->home->door_y, v->workplace->door_x, v->workplace->door_y); /* commute: 맨해튼 거리 저장 */
    value -= commute >= 50 ? 8 : commute >= 35 ? 5 : commute >= 20 ? 2 : 0;
    if (v->sick_ticks || (v->home && (v->home->flags & CORE_BF_COLD)))
        value -= 12; /* 값(value): 12 뺌 */

    if (w->expansion->disaster_day > 0 && exp_day(w) < w->expansion->disaster_day + 5)
        value -= 3;
    for (i = 0; i < 2; i++) /* i = 0부터 i < 2 동안 반복함 */
        if (v->traits[i] >= 0 && v->traits[i] < w->defs.trait_count)
            traits += w->defs.traits[v->traits[i]].mood;
    value += exp_clamp(traits, -12, 12); /* 값(value): traits의 -12~12 범위 제한값 더함 */
    return exp_clamp(value, 0, 100);
}
static void intent(Villager *v, int state, Building *b, int x, int y) { /* 행동의도 관련 처리를 수행함 */
    if (v->target != b || v->target_x != x || v->target_y != y)
        v->inside_building = 0;
    vil_set_intent(v, state, b, x, y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
    if (state == CORE_VS_GUARD_POST)
        v->inside_building = 0;
    else if (v->at_target && b && !(expansion_spec(b->type)->flags & CORE_EXP_OUTDOOR)) /* 앞 조건이 아니면 v->at_target && b && !(expansion_spec(b->type)->flags & CORE_EXP_OUTDOOR) 조건에 따라 분기함 */
        v->inside_building = b->id;
}
static void to_building(const World *w, Villager *v, int state, Building *b, const Building *keep) { /* to 건물 관련 처리를 수행함 */
    if (state != CORE_VS_GUARD_POST && state != CORE_VS_WORKING && v->mission != CORE_MISSION_WALK)
        v->mission = CORE_MISSION_NONE;
    if (!b) { /* 건물(b) 중 누락된 인자가 있는지 확인함 */
        int attempt;
        for (attempt = 0; attempt < 15; attempt++) {
            int n = (v->id + attempt) % 15, x = keep->door_x + n % 5 - 2, y = keep->door_y + n / 5; /* n: 초기값으로 (v->id + attempt) % 15, x = keep->door_x + n % 5 - 2, y = keep->door_y + … 이용 */
            if (grid_in_bounds(&w->grid, x, y) && w->grid.cost[grid_index(&w->grid, x, y)]) {
                intent(v, state, NULL, x, y);
                return; /* 현재 함수 처리를 끝냄 */
            }
        }
        intent(v, state, NULL, keep->door_x, keep->door_y); /* 행동의도 처리에 intent 함수를 이용함 */
        return;
    }
    if (expansion_spec(b->type)->flags & CORE_EXP_PLOT) { /* expansion_spec(b->type)->flags & CORE_EXP_PLOT 조건에 따라 분기함 */
        intent(v, state, b, b->x + (v->id % b->w), b->y + ((v->id / b->w) % b->h));
    } else
        intent(v, state, b, b->door_x, b->door_y); /* 행동의도 처리에 intent 함수를 이용함 */
}
static int outfit_type(int type) { /* 복장 종류 관련 처리를 수행함 */
    return type == CORE_BLD_HUNTER_CAMP     ? 1 /* type == CORE_BLD_HUNTER_CAMP ? 1 반환 */
           : type == CORE_BLD_HUNTING_LODGE ? 2
           : type == CORE_BLD_BARRACKS      ? 3
           : type == CORE_BLD_GARRISON      ? 4 /* outfit_type 함수의 후속 인자·출력 버퍼 형식을 지정함 */
                                            : type == CORE_BLD_PEST_CONTROL ? 5 : 0;
}
CORE_API int32_t core_expansion_outfit(const CoreWorld *w, int32_t id) { /* core_expansion_outfit: 출퇴근·환복 상태를 반영한 주민 복장을 조회함 */
    if (!w || !w->expansion)
        return 0;
    const Villager *v = entity_find_villager(w, id); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
    if (!v || v->mission == CORE_MISSION_EQUIP)
        return 0;
    const Building *b = entity_find_building(w, v->mission_target); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    return b && b->state == CORE_BSTATE_ACTIVE ? outfit_type(b->type) : 0;
}
static int uniform_tick(World *w, Villager *v, Building *job, int on_duty) { /* 근무복 처리를 틱 처리를 수행함 */
    Building *wardrobe = entity_find_building(w, v->mission_target);
    /* 방역원은 경보 중 위험한 일터로 돌아가지 않고 즉시 복장을 해제한 뒤 대피합니다. */
    if(w->expansion->alarm && wardrobe && wardrobe->type==CORE_BLD_PEST_CONTROL) {
        v->mission_target=0;v->mission=CORE_MISSION_NONE;v->mission_next_tick=0;v->inside_building=0;
        return 0; /* 0 반환 */
    }
    int wanted =
        job && on_duty && outfit_type(job->type) && !(w->expansion->alarm && !expansion_military(job->type)); /* int wanted의 초기값·계산식을 이어 구성함 */
    if (v->mission_target && (!wardrobe || wardrobe->state != CORE_BSTATE_ACTIVE)) {
        v->mission_target = 0;
        v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
        v->inside_building = 0;
    }
    if (v->mission_target && (!wanted || job != wardrobe) && v->mission != CORE_MISSION_UNEQUIP) { /* v->mission_target && (!wanted || job != wardrobe) && v->mission != CORE_MISSION_UNEQUIP 조건에 따라 분기함 */
        v->mission = CORE_MISSION_UNEQUIP;
        v->mission_next_tick = 0; /* v의 mission 다음값 틱(mission_next_tick): 0 저장 */
    }
    if (wanted && !v->mission_target) {
        v->mission_target = job->id; /* v의 mission 목표(mission_target): job의 식별자(id) 저장 */
        wardrobe = job;
        v->mission = CORE_MISSION_EQUIP;
        v->mission_next_tick = 0; /* v의 mission 다음값 틱(mission_next_tick): 0 저장 */
    }
    if (v->mission != CORE_MISSION_EQUIP && v->mission != CORE_MISSION_UNEQUIP)
        return 0; /* 0 반환 */
    if (!wardrobe)
        return 0;
    intent(v, CORE_VS_GO_WORK, wardrobe, wardrobe->door_x, wardrobe->door_y); /* 행동의도 처리에 intent 함수를 이용함 */
    if (!v->at_target)
        return 1;
    v->inside_building = wardrobe->id; /* v의 실내건물(inside_building): wardrobe의 식별자(id) 저장 */
    if (!v->mission_next_tick) {
        v->mission_next_tick = w->clock.tick + 2;
        return 1; /* 1 반환 */
    }
    if (w->clock.tick < v->mission_next_tick)
        return 1; /* 1 반환 */
    int equipped = v->mission == CORE_MISSION_EQUIP;
    if (!equipped)
        v->mission_target = 0; /* v의 mission 목표(mission_target): 0 저장 */
    v->mission = CORE_MISSION_NONE;
    v->inside_building = 0;
    v->mission_next_tick = 0; /* v의 mission 다음값 틱(mission_next_tick): 0 저장 */
    return 0;
}
void expansion_add_xp(Villager *v, int index, int amount) { /* 경험치 처리를 추가함 */
    int level = stat(v, index);
    if (level >= CORE_EXP_STAT_LIMIT || level >= v->initial_stats[index] + CORE_EXP_STAT_GAIN_LIMIT)
        return; /* 현재 함수 처리를 끝냄 */
    v->stat_xp[index] += amount;
    while (level < CORE_EXP_STAT_LIMIT && level < v->initial_stats[index] + CORE_EXP_STAT_GAIN_LIMIT &&
           v->stat_xp[index] >= core_expansion_stat_xp_threshold(level)) { /* while의 조건식에 v->stat_xp[index] >= core_expansion_stat_xp_threshold(level)) { 항목을 결합함 */
        v->stat_xp[index] -= core_expansion_stat_xp_threshold(level);
        set_stat(v, index, ++level); /* 능력치 처리를 설정함 (set_stat) */
    }
    if (level == CORE_EXP_STAT_LIMIT || level == v->initial_stats[index] + CORE_EXP_STAT_GAIN_LIMIT)
        v->stat_xp[index] = 0; /* v->stat_xp[index]: 0 저장 */
}
void expansion_gain_xp(Villager *v, int field, int type, int minutes) { /* gain 경험치 관련 처리를 수행함 */
    static const int ranged[5] = {0, 40, 20, 40, 0}; /* ranged[5]: 배열·구조체 초기 항목을 지정함 */
    if (field < 0 || field >= 12 || !minutes)
        return;
    const int *weights = expansion_spec(type)->category == CORE_CAT_TOWERS ? ranged : WEIGHTS[field]; /* 가중치목록(weights): 초기값으로 expansion_spec(type)->category == CORE_CAT_TOWERS ? ranged : WEIGHTS[fiel… 이용 */
    v->skill_minutes[field] += minutes;
    while (minutes > 0) {
        int chunk = 360 - v->xp_work_minutes[field]; /* chunk: 초기값으로 360 - v->xp_work_minutes[field] 이용 */
        if (chunk > minutes)
            chunk = minutes;
        for (int i = 0; i < 5; i++) /* int i = 0부터 i < 5 동안 반복함 */
            v->xp_pending[field][i] += weights[i] * (i == 4 ? 30 : 60) * chunk;
        v->xp_work_minutes[field] += chunk;
        minutes -= chunk; /* 게임분(minutes): chunk 뺌 */
        if (v->xp_work_minutes[field] == 360) {
            v->xp_work_minutes[field] = 0;
            for (int i = 0; i < 5; i++) { /* int i = 0부터 i < 5 동안 반복함 */
                expansion_add_xp(v, i, v->xp_pending[field][i] / 360);
                v->xp_pending[field][i] %= 360; /* v->xp_pending[field][i]: 360 나머지를 취함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}

static int patient_limit(const World *w, const Building *b) { /* patient 한도 관련 처리를 수행함 */
    int highest = 0, sum = 0, count = 0; /* highest: 초기값으로 0, sum = 0, count = 0 이용 */
    for (int i = 0; i < b->worker_count; i++)
        if (expansion_working_present(w, b, b->workers[i])) {
            int n = b->workers[i]->stats.intellect; /* n: 초기값으로 b->workers[i]->stats.intellect 이용 */
            count++;
            sum += n;
            if (n > highest) /* n > highest 조건에 따라 분기함 */
                highest = n;
        }
    if (b->type == CORE_BLD_HEALER   ? highest < 4 /* b->type == CORE_BLD_HEALER ? highest < 4 조건에 따라 분기함 */
        : b->type == CORE_BLD_CLINIC ? highest < 5 || sum < 7
                                     : count < 2 || highest < 6 || sum < 10)
        return 0; /* 0 반환 */
    return b->visits_today + b->service_credit_milli / 1000;
}
static int service_efficiency(const World *w, const Building *b) { /* service 능률 관련 처리를 수행함 */
    int staff = expansion_working_count(w, b);
    return staff ? exp_clamp(b->daily_work_milli / (staff * CORE_EXP_WORKDAY_MINUTES), 0, 7500) : 0; /* staff ? exp_clamp(b->daily_work_milli / (staff * CORE_EXP_WORKDAY_MINUTES… 반환 */
}
void expansion_leisure_reward(World *w, Villager *v, Building *b, int day) { /* leisure 보상 관련 처리를 수행함 */
    int x = service_efficiency(w, b), type = b->type; /* 가로좌표(x): 초기값으로 service_efficiency(w, b), type = b->type 이용 */
    if (type == CORE_BLD_ART_MUSEUM) {
        b->service_credit_milli -= 1000;
        b->visits_today++; /* b의 visits_today를 1 증가시킴 */
        expansion_mood_event(w, v, 28, 12, b->id, 288, 1);
        v->leisure_days[2] = day + 2;
        return; /* 현재 함수 처리를 끝냄 */
    }
    b->service_credit_milli -= 1000;
    b->visits_today++; /* b의 visits_today를 1 증가시킴 */
    if (type == CORE_BLD_SCHOOL || type == CORE_BLD_LIBRARY || type == CORE_BLD_ACADEMY) {
        int base = type == CORE_BLD_SCHOOL ? 2000 : type == CORE_BLD_LIBRARY ? 1000 : 3000;
        expansion_add_xp(v, 4, base + x * (type == CORE_BLD_LIBRARY ? 250 : 500) / 1000); /* 경험치 처리를 추가함 (expansion_add_xp) */
        return;
    }
    int index = type == CORE_BLD_TAVERN      ? 0 /* 인덱스(index): 초기값으로 type == CORE_BLD_TAVERN ? 0 이용 */
                : type == CORE_BLD_BATHHOUSE ? 1
                : type == CORE_BLD_CHURCH    ? 3
                                             : 2; /* : 2 식의 인자·연산을 이어 구성함 */
    if (type == CORE_BLD_BATHHOUSE)
        v->hygiene = 100;
    if (day >= v->leisure_days[index]) { /* day >= v->leisure_days[index] 조건에 따라 분기함 */
        int base = (int[]){12, 10, 20, 14}[index], slope = (int[]){800, 600, 1000, 800}[index];
        v->mood_fraction_milli += base * 1000 + x * slope / 1000;
        v->mood = exp_clamp(v->mood + v->mood_fraction_milli / 1000, -200, 200); /* v의 기분(mood): v->mood + v->mood_fraction_milli / 1000의 -200~200 범위 제한값 저장 */
        v->mood_fraction_milli %= 1000;
        v->leisure_days[index] = day + 2;
        v->mood_cause = 6 + index; /* v의 기분 cause(mood_cause): 6 + index 저장 */
    }
}
void expansion_people_tick(World *w) { /* expansion_people_tick: 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    int i, j, minute = exp_minute(w);
    Building *keep = world_keep(w);
    if (!keep) /* 건물(keep) 중 누락된 인자가 있는지 확인함 */
        return;
    for (i = w->villager_count - 1; i >= 0; i--) {
        Villager *v = w->villagers[i]; /* 주민(v): 초기값으로 w->villagers[i] 이용 */
        Building *job = v->workplace;
        if (job && job->combat_until_tick <= w->clock.tick)
            job->combat_guard_id = 0; /* job의 교전 guard 식별자(combat_guard_id): 0 저장 */
        CoreWorkSchedule schedule;
        expansion_schedule(w, v, &schedule);
        if (v->health >= 30) /* v->health >= 30 조건에 따라 분기함 */
            v->critical = 0;
        if (expansion_boat_hold(w, v))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (v->state == CORE_VS_LEAVING) {
            if (!v->departure_approved && !v->contract_end_tick && !expansion_departure_allowed(w, v, 1)) {
                v->low_mood_ticks = 0; /* v의 하한 기분 틱수(low_mood_ticks): 0 저장 */
                to_building(w, v, CORE_VS_IDLE, v->home, keep);
                w->expansion->dirty = 1;
            } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                if (v->at_target &&
                    (v->departure_approved || !v->contract_end_tick || w->clock.tick >= v->contract_end_tick))
                    population_remove_departed(w, v); /* departed 처리를 제거함 (population_remove_departed) */
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
        }
        if (v->incoming) { /* v->incoming 조건으로 합류 대기·이탈 여부를 구분함 */
            to_building(w, v, CORE_VS_IDLE, keep, keep);
            if (!v->at_target)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            expansion_arrival_join(w, v);
        }
        expansion_people_needs_tick(w, v); /* 주민들 욕구 처리를 틱 처리를 수행함 (expansion_people_needs_tick) */
        expansion_wellbeing_sample(w, v);
        if (!v->at_target)
            w->expansion->travel_minutes += 10; /* w->expansion->travel_minutes: 10 더함 */
        if (v->contract_end_tick &&
            (w->clock.tick >= v->contract_end_tick ||
             (v->contract_end_tick - w->clock.tick) * vil_walk_speed(w, v) <= /* if의 조건식에 (v->contract_end_tick - w->clock.tick) * vil_walk_speed(w, v) <= 항목을 결합함 */
                 exp_dist(v->current_x_milli / 1000, v->current_y_milli / 1000,
                          v->current_x_milli / 1000 < w->grid.width / 2 ? 0 : w->grid.width - 1,
                          v->current_y_milli / 1000) * /* exp_dist 호출의 후속 인자를 지정함: v->current_y_milli / 1000) * */
                     1000)) {
            if (v->state != CORE_VS_LEAVING) {
                int x = 0, y = w->keep_y; /* 가로좌표(x): 초기값으로 0, y = w->keep_y 이용 */
                if (!expansion_edge(w, v->current_x_milli / 1000, v->current_y_milli / 1000, &x, &y))
                    continue;
                entity_unlink_worker(v); /* 주민과 건물의 직원 연결을 해제함 */
                entity_unlink_resident(v);
                v->inside_building = 0;
                v->departure_reason = CORE_DEPART_CONTRACT; /* v의 이탈 사유(departure_reason): 코어 depart contract(CORE_DEPART_CONTRACT) 저장 */
                v->departure_tick = w->clock.tick;
                vil_set_intent(v, CORE_VS_LEAVING, NULL, x, y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (v->sick_ticks > 0) {
            v->sick_ticks--; /* v->sick_ticks--를 1 감소시킴 */
            if (!v->sick_ticks) {
                v->health = 100;
                v->flags &= ~CORE_VF_SICK; /* v의 표식(flags): ~CORE_VF_SICK 공통 비트를 남김 */
            }
        }
        if (minute % 60 == 0) { /* minute % 60 == 0 조건에 따라 분기함 */
            int safe = expansion_person_protected(w, v);
            int desired = safe ? 100 : w->expansion->alarm ? 30 : v->inside_building ? 75 : 60;
            v->needs.safety += exp_clamp(desired - v->needs.safety, -4, safe ? 8 : 3); /* v->needs.safety: desired - v->needs.safety의 -4~safe ? 8 : 3 범위 제한값 더함 */
            v->needs.hunger = exp_clamp(v->needs.hunger - 3, 0, 100);
            v->needs.rest = exp_clamp(v->needs.rest - 2, 0, 100); /* v->needs.rest: v->needs.rest - 2의 0~100 범위 제한값 저장 */
        }
        if (job && (job->type == CORE_BLD_HUNTER_CAMP || job->type == CORE_BLD_HUNTING_LODGE) &&
            (v->health <= 35 || v->mission == CORE_MISSION_RETURN)) { /* if의 조건식에 (v->health <= 35 || v->mission == CORE_MISSION_RETURN)) { 항목을 결합함 */
            if (v->health >= 70 && v->at_target && (v->target == job || v->hunt_retreat_reason >= 3)) {
                v->mission = CORE_MISSION_NONE;
                v->hunt_retreat_reason = 0; /* v의 hunt 퇴각 사유(hunt_retreat_reason): 0 저장 */
            } else {
                v->hold_ticks = 0;
                v->mission = CORE_MISSION_RETURN; /* v의 mission: 코어 mission return(CORE_MISSION_RETURN) 저장 */
                Building *base = job;
                if (job->state != CORE_BSTATE_ACTIVE || v->hunt_retreat_reason >= 3) {
                    if (v->hunt_retreat_reason != 3) /* v->hunt_retreat_reason != 3 조건에 따라 분기함 */
                        expansion_notice(w, 165, v->id, job->id, u8"수렵시설 접근 불가 · 비상 대피");
                    v->hunt_retreat_reason = 3;
                    int x, y; /* 가로좌표(x)·세로좌표(y) 저장 공간을 선언함 */
                    base = expansion_refuge(w, v, &x, &y);
                    if (base)
                        to_building(w, v, CORE_VS_GUARD_POST, base, keep); /* to 건물 처리에 to_building 함수를 이용함 */
                    else
                        intent(v, CORE_VS_GUARD_POST, NULL, x, y);
                } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                    to_building(w, v, CORE_VS_GUARD_POST, job, keep);
                if (v->at_target) {
                    v->inside_building = base ? base->id : 0; /* v의 실내건물(inside_building): base ? base->id : 0 저장 */
                    v->health = exp_clamp(v->health + 1, 0, 100);
                }
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
        }
        if (uniform_tick(w, v, job, schedule.on_duty)) /* uniform_tick(w, v, job, schedule.on_duty) 조건에 따라 분기함 */
            continue;
        if (w->expansion->alarm || v->hold_ticks > 0) {
            if (v->hold_ticks > 0) /* v->hold_ticks > 0 조건에 따라 분기함 */
                v->hold_ticks--;
            if (job && (expansion_military(job->type) || (expansion_tower(job->type) && schedule.on_duty))) {
                v->inside_building = 0; /* v의 실내건물(inside_building): 0 저장 */
                (void)expansion_duty(w, v, job);
                to_building(w, v, expansion_military(job->type) ? CORE_VS_GUARD_POST : CORE_VS_WORKING, job,
                            keep); /* to_building 호출의 후속 인자를 지정함: keep) */
                if (expansion_working_present(w, job, v))
                    expansion_gain_xp(v, 7, job->type, expansion_begin_work(w, v, job));
            } else if (v->state != CORE_VS_FLEE || /* 앞 조건이 아니면 (v->state != CORE_VS_FLEE || 조건에 따라 분기함 */
                       (v->refuge_revision != w->grid.cost_rev &&
                        !(grid_in_bounds(&w->grid, v->target_x, v->target_y) &&
                          w->expansion->protected_cells[grid_index(&w->grid, v->target_x, v->target_y)]))) { /* expansion_gain_xp 호출의 후속 인자를 지정함: w->expansion->protected_cells[grid_index(&w->grid, v->target_x, v->ta… */
                int x, y;
                Building *refuge = expansion_refuge(w, v, &x, &y);
                if (refuge) /* refuge 조건에 따라 분기함 */
                    to_building(w, v, CORE_VS_FLEE, refuge, keep);
                else
                    intent(v, CORE_VS_FLEE, NULL, x, y); /* 행동의도 처리에 intent 함수를 이용함 */
                v->refuge_revision = w->grid.cost_rev;
            }
            if (v->at_target && v->meal_day < exp_day(w) && expansion_bank_have(w, CORE_RES_FOOD) >= 1000) { /* v->at_target && v->meal_day < exp_day(w) && expansion_bank_have(w, CORE_RES_FOOD) >= 1000 조건에 따라 분기함 */
                (void)expansion_bank_add(w, CORE_RES_FOOD, -1000, CORE_LEDGER_CONSUMPTION);
                v->meal_day = exp_day(w);
                v->needs.hunger = 100; /* v->needs.hunger: 100 저장 */
                expansion_mood_event(w, v, 0, 2, 0, 1, 3);
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        int sleeping = schedule.sleep_start < schedule.sleep_end
                           ? minute >= schedule.sleep_start && minute < schedule.sleep_end /* int sleeping의 초기값·계산식을 이어 구성함 */
                           : minute >= schedule.sleep_start || minute < schedule.sleep_end;
        if (sleeping && !schedule.on_duty) {
            to_building(w, v, CORE_VS_SLEEP, v->home, keep); /* to 건물 처리에 to_building 함수를 이용함 */
            if (v->at_target)
                v->needs.rest = exp_clamp(v->needs.rest + 2, 0, 100);
            if (v->at_target && job && expansion_tower(job->type) && schedule.shift && /* v->at_target && job && expansion_tower(job->type) && schedule.shift && 조건에 따라 분기함 */
                v->shift_adapt_days < 3 && v->shift_sleep_day != exp_day(w)) {
                expansion_mood_event(w, v, 14, (int[]){-8, -5, -2}[v->shift_adapt_days], job->id, 144, 1);
                v->shift_adapt_days++; /* v의 shift adapt 일수(shift_adapt_days)를 1 증가시킴 */
                v->shift_sleep_day = exp_day(w);
            }
            if (v->at_target && minute % 60 == 0 && !v->sick_ticks && v->meal_day >= exp_day(w) - 1) /* v->at_target && minute % 60 == 0 && !v->sick_ticks && v->meal_day >= exp_day(w) - 1 조건에 따라 분기함 */
                v->health = exp_clamp(v->health + 1, 1, 100);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (v->sick_ticks || v->health < 85) {
            Building *clinic = NULL; /* 건물(clinic): 초기값으로 널 포인터 이용 */
            for (j = 0; j < w->building_count; j++) {
                Building *b = w->buildings[j];
                if (expansion_is_medical(b->type) && b != job && b->state == CORE_BSTATE_ACTIVE && /* expansion_is_medical(b->type) && b != job && b->state == CORE_BSTATE_ACTIVE && 조건으로 완공·가동 상태를 구분함 */
                    expansion_qualified_present(w, b) && patient_limit(w, b) > b->visits_today) {
                    clinic = b;
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
            }
            if (clinic) { /* clinic 조건에 따라 분기함 */
                to_building(w, v, CORE_VS_SEEK_HEALING, clinic, keep);
                if (v->at_target && expansion_bank_have(w, CORE_RES_HERBS) >=
                                        expansion_heal_herbs_required(w, v, clinic) * 1000) { /* heal 약초 required 처리에 expansion_heal_herbs_required 함수를 이용함 */
                    int staff = expansion_working_count(w, clinic), efficiency = 0;
                    for (int k = 0; k < clinic->worker_count; k++)
                        if (expansion_working_present(w, clinic, clinic->workers[k])) /* expansion_working_present(w, clinic, clinic->workers[k]) 조건에 따라 분기함 */
                            efficiency += expansion_work_percent(w, clinic->workers[k], clinic->type) * 10;
                    if (staff)
                        efficiency /= staff; /* 능률(efficiency): 직원(staff) 나눔 */
                    v->healing_progress_milli += efficiency * 10;
                    int duration = clinic->type == CORE_BLD_HEALER   ? 270000
                                   : clinic->type == CORE_BLD_CLINIC ? (staff >= 2 ? 135000 : 180000) /* v->healing_progress_milli +의 초기값·계산식을 이어 구성함 */
                                   : staff >= 3                      ? 67500
                                                                     : 108000;
                    if (v->healing_progress_milli > duration) /* v->healing_progress_milli > duration 조건에 따라 분기함 */
                        v->healing_progress_milli = duration;
                    if (v->healing_progress_milli >= duration && clinic->service_credit_milli >= 1000) {
                        (void)expansion_bank_add(w, CORE_RES_HERBS, /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
                                                 -expansion_heal_herbs_required(w, v, clinic) * 1000,
                                                 CORE_LEDGER_HEALING);
                        clinic->service_credit_milli -= 1000; /* clinic의 service credit 천분단위(service_credit_milli): 1000 뺌 */
                        clinic->visits_today++;
                        v->healing_progress_milli = 0;
                        v->sick_ticks = 0; /* v의 sick 틱수(sick_ticks): 0 저장 */
                        achievement_note(w, ACH_TOTAL_CURES);
                        v->health = 100;
                        v->flags &= ~CORE_VF_SICK; /* v의 표식(flags): ~CORE_VF_SICK 공통 비트를 남김 */
                    }
                }
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
        }
        int work_hungry = job && schedule.on_duty && /* 작업 hungry(work_hungry): 초기값으로 job && schedule.on_duty && 이용 */
                          (expansion_spec(job->type)->field == 0 || expansion_spec(job->type)->field == 9) &&
                          expansion_bank_have(w, CORE_RES_FOOD) < 1000;
        if (v->meal_day < exp_day(w) && !work_hungry) { /* v->meal_day < exp_day(w) && !work_hungry 조건에 따라 분기함 */
            Building *hub = expansion_hub(w, v, 1, NULL);
            to_building(w, v, CORE_VS_EAT, hub ? hub : keep, keep);
            if (v->at_target && expansion_bank_have(w, CORE_RES_FOOD) >= 1000) { /* v->at_target && expansion_bank_have(w, CORE_RES_FOOD) >= 1000 조건에 따라 분기함 */
                (void)expansion_bank_add(w, CORE_RES_FOOD, -1000, CORE_LEDGER_CONSUMPTION);
                v->needs.hunger = 100;
                expansion_mood_event(w, v, 0, 2, 0, 1, 3); /* 주민에게 기간이 있는 기분 변화를 적용함 */
                v->meal_day = exp_day(w);
                if (hub && hub->type != CORE_BLD_KEEP)
                    w->expansion->hub_visits++; /* w->expansion->hub_visits를 1 증가시킴 */
                else
                    w->expansion->manor_visits++;
                v->hub_revision = -1; /* v의 hub 개정번호(hub_revision): -1 저장 */
                if (well_near(w, v))
                    drink_at_well(w, v); /* 급수 at well 처리에 drink_at_well 함수를 이용함 */
            }
            if (v->meal_day < exp_day(w) && (minute < 480 || expansion_bank_have(w, CORE_RES_FOOD) >= 1000))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (minute < 480 && v->water_building && v->water < 80) {
            Building *well = entity_find_building(w, v->water_building); /* 건물(well): 초기값으로 식별자로 찾은 건물 이용 */
            if (well) {
                to_building(w, v, CORE_VS_IDLE, well, keep);
                v->inside_building = 0; /* v의 실내건물(inside_building): 0 저장 */
                if (v->at_target)
                    drink_at_well(w, v);
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
        }
        if (job && job->state == CORE_BSTATE_ACTIVE && schedule.on_duty) { /* job && job->state == CORE_BSTATE_ACTIVE && schedule.on_duty 조건으로 완공·가동 상태를 구분함 */
            v->leisure_building = 0;
            v->leisure_elapsed = 0;
            if (pests_duty(w, v, job)) /* pests_duty(w, v, job) 조건에 따라 분기함 */
                continue;
            if (expansion_duty(w, v, job)) {
                expansion_gain_xp(v, expansion_spec(job->type)->field, job->type, /* gain 경험치 처리에 expansion_gain_xp 함수를 이용함 */
                                  expansion_begin_work(w, v, job));
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            int input = 0;
            for (j = 0; j < CORE_RES_COUNT; j++) /* j = 0부터 j < CORE_RES_COUNT 동안 반복함 */
                input |= expansion_spec(job->type)->input[j] > 0;
            if (input && v->hub_day != exp_day(w)) {
                Building *hub = expansion_hub(w, v, 0, job); /* 건물(hub): 초기값으로 expansion_hub 반환값 이용 */
                if (hub) {
                    to_building(w, v, CORE_VS_GO_WORK, hub, keep);
                    if (!v->at_target) /* v의 at 목표(at_target) 값이 비어 있는지 확인함 */
                        continue;
                    v->hub_day = exp_day(w);
                    v->hub_revision = -1; /* v의 hub 개정번호(hub_revision): -1 저장 */
                    if (hub->type == CORE_BLD_KEEP)
                        w->expansion->manor_visits++;
                    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                        w->expansion->hub_visits++; /* w->expansion->hub_visits를 1 증가시킴 */
                }
            }
            if (expansion_military(job->type)) { /* expansion_military(job->type) 조건에 따라 분기함 */
                to_building(w, v, CORE_VS_GUARD_POST, job, keep);
                if (v->at_target) {
                    expansion_gain_xp(v, 7, job->type, expansion_begin_work(w, v, job)); /* gain 경험치 처리에 expansion_gain_xp 함수를 이용함 */
                }
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            to_building(w, v, v->at_target && v->target == job ? CORE_VS_WORKING : CORE_VS_GO_WORK, job,
                        keep); /* to_building 호출의 후속 인자를 지정함: keep) */
            if (v->at_target) {
                v->state = CORE_VS_WORKING;
                if (expansion_qualified(w, job)) /* expansion_qualified(w, job) 조건에 따라 분기함 */
                    expansion_gain_xp(v, expansion_spec(job->type)->field, job->type,
                                      expansion_begin_work(w, v, job)); /* 작업 처리를 시작함 (expansion_begin_work) */
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (v->mission != CORE_MISSION_WALK)
            v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
        if (expansion_leisure(w, v))
            continue;
        v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
        to_building(w, v, CORE_VS_IDLE, v->home ? v->home : expansion_hub(w, v, 0, NULL), keep); /* to 건물 처리에 to_building 함수를 이용함 */
    }
}
void expansion_arrival_join(World *w, Villager *v) { /* arrival 결합 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    if (!v->incoming)
        return; /* 현재 함수 처리를 끝냄 */
    v->incoming = 0;
    events_push_villager(&w->events, CORE_EVT_IMMIGRANT, v->id, 0, 0, v->name);
    if (!v->contract_end_tick && e->pending_arrivals > 0 && --e->pending_arrivals == 0) { /* !v->contract_end_tick && e->pending_arrivals > 0 && --e->pending_arrivals == 0 조건에 따라 분기함 */
        e->last_arrival_day = exp_day(w);
        e->immigration_day = e->last_arrival_day + expansion_immigration_wait(w);
        e->arrived_today = e->pending_total; /* e의 arrived_today: e의 대기항목 전체(pending_total) 저장 */
        e->arrival_type = e->pending_type;
        if (e->pending_type == 1 && e->starter_waves == 2)
            e->refill_day = e->last_arrival_day + 3; /* e의 refill 일(refill_day): e->last_arrival_day + 3 저장 */
    }
}
static int immigrate(World *w, int count, int local) { /* immigrate 함수의 처리 범위를 정의함 */
    Villager *created[8] = {0};
    int x = 0, y = 0, i;
    int edge = rng_range(&w->rng, 0, 3); /* edge: 초기값으로 양끝을 포함한 범위 난수 이용 */
    if (edge == w->expansion->last_immigration_edge && rng_range(&w->rng, 0, 1))
        edge = (edge + rng_range(&w->rng, 1, 3)) % 4;
    int edge_x = edge == 1 ? w->grid.width - 1 : edge == 3 ? 0 : rng_range(&w->rng, 0, w->grid.width - 1); /* edge 가로좌표(edge_x): 초기값으로 edge == 1 ? w->grid.width - 1 : edge == 3 ? 0 : rng_range(&w->rng, 0, w->… 이용 */
    int edge_y = edge == 0 ? 0 : edge == 2 ? w->grid.height - 1 : rng_range(&w->rng, 0, w->grid.height - 1);
    if (local || !expansion_edge(w, edge_x, edge_y, &x, &y)) {
        Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
        x = keep->door_x;
        y = keep->door_y; /* 세로좌표(y): keep의 door 세로좌표(door_y) 저장 */
    }
    if (!local)
        w->expansion->last_immigration_edge = edge; /* w->expansion->last_immigration_edge: edge 저장 */
    for (i = 0; i < count; i++) {
        created[i] = population_create(w, x, y);
        if (!created[i]) { /* !created[i] 조건에 따라 분기함 */
            while (i > 0)
                entity_remove_villager(w, created[--i]);
            w->expansion->error = CORE_ERR_OUT_OF_MEMORY; /* w->expansion->error: 코어 err 출력값 of 메모리(CORE_ERR_OUT_OF_MEMORY) 저장 */
            return 0; /* 0 반환 */
        }
    }
    for (i = 0; i < count; i++) { /* i = 0부터 i < count 동안 반복함 */
        Villager *v = created[i];
        Building *keep = world_keep(w);
        v->incoming = !local; /* v의 합류대기(incoming): !local 저장 */
        v->intent_flags |= CORE_INTENT_SPAWN_EDGE;
        v->at_target = 0;
        v->target_x = keep->door_x; /* v의 목표가로좌표(target_x): keep의 door 가로좌표(door_x) 저장 */
        v->target_y = keep->door_y;
        if (local)
            events_push_villager(&w->events, CORE_EVT_IMMIGRANT, v->id, 0, 0, v->name); /* 사건목록 push 주민 처리에 events_push_villager 함수를 이용함 */
    }
    if (!local) {
        w->expansion->pending_arrivals = w->expansion->pending_total = count; /* w->expansion->pending_arrivals: w->expansion->pending_total = count 저장 */
        w->expansion->pending_type = w->rank ? 3 : 1;
    }
    expansion_assign(w); /* 비어 있는 일터와 주민의 배치를 갱신함 */
    w->expansion->dirty = 1;
    return 1; /* 1 반환 */
}
void expansion_people_daily(World *w) { /* 주민들 처리를 하루 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int i, pop = expansion_permanent(w), free_slots = 0, day = exp_day(w), water = 0;
    e->trade_used = 0;
    e->trade_capacity_milli %= 1000; /* e의 거래 용량 천분단위(trade_capacity_milli): 1000 나머지를 취함 */
    e->last_travel_minutes = e->travel_minutes;
    e->travel_minutes = 0;
    e->last_farm_minutes = e->farm_minutes; /* e의 마지막값 농장 게임분(last_farm_minutes): e의 농장 게임분(farm_minutes) 저장 */
    e->farm_minutes = 0;
    e->report_arrivals = e->arrived_today;
    e->report_arrival_type = e->arrival_type; /* e의 보고서 arrival 종류(report_arrival_type): e의 arrival 종류(arrival_type) 저장 */
    e->report_departures = e->departures_today;
    e->report_floor8 = e->blocked_floor8;
    e->report_deaths = w->stats.villagers_died - e->death_mark; /* e의 보고서 deaths(report_deaths): w->stats.villagers_died - e->death_mark 저장 */
    e->death_mark = w->stats.villagers_died;
    e->arrived_today = e->arrival_type = e->departures_today = e->blocked_floor8 = 0;
    if (w->mourning > 0) /* w->mourning > 0 조건에 따라 분기함 */
        w->mourning--;
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        b->visits_today = 0;
        b->service_credit_milli %= 1000;
        if (b->state == CORE_BSTATE_ACTIVE) /* b->state == CORE_BSTATE_ACTIVE 조건으로 완공·가동 상태를 구분함 */
            free_slots += w->defs.buildings[b->type].resident_slots - b->resident_count;
    }
    for (i = w->villager_count - 1; i >= 0; i--) { /* i = w->villager_count - 1부터 i >= 0 동안 반복함 */
        Villager *v = w->villagers[i];
        const Building *provider = entity_find_building(w, v->water_building);
        v->hygiene = /* const Building *provider의 초기값·계산식을 이어 구성함 */
            exp_clamp(v->hygiene - 5 + pests_hygiene(w, v) + (provider && provider->type == CORE_BLD_WATER_TOWER ? 6 : 0), 0, 100);
        v->water = exp_clamp(v->water - 20, 0, 100);
        if (!v->contract_end_tick) { /* v의 contract 종료 틱(contract_end_tick) 값이 비어 있는지 확인함 */
            int wage = v->workplace ? w->defs.buildings[v->workplace->type].wage : 0;
            water += well_near(w, v);
            if (v->home) /* v->home 조건에 따라 분기함 */
                (void)expansion_bank_add(w, CORE_RES_GOLD, e->tax * 1000, CORE_LEDGER_TAXES);
            if (wage && w->bank.amount[CORE_RES_GOLD] >= wage) {
                (void)expansion_bank_add(w, CORE_RES_GOLD, -wage * 1000, CORE_LEDGER_WAGES); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
                v->flags &= ~CORE_VF_UNPAID;
            } else if (wage)
                v->flags |= CORE_VF_UNPAID; /* v의 표식(flags): 코어 vf unpaid(CORE_VF_UNPAID) 비트 표식을 합침 */
            else
                v->flags &= ~CORE_VF_UNPAID; /* v의 표식(flags): ~CORE_VF_UNPAID 공통 비트를 남김 */
        }
        expansion_wellbeing_daily(w, v);
        if (v->needs.hunger == 0) /* v->needs.hunger == 0 조건에 따라 분기함 */
            v->health -= 12;
        if (v->health <= 0) {
            population_kill(w, v, CORE_DEATH_STARVATION); /* 사망 처리에 population_kill 함수를 이용함 */
            continue;
        }
        if (v->happiness < 15) /* v->happiness < 15 조건에 따라 분기함 */
            v->low_mood_ticks += 144;
        else
            v->low_mood_ticks = 0; /* v의 하한 기분 틱수(low_mood_ticks): 0 저장 */
        if (v->low_mood_ticks >= 5 * 144 && !v->contract_end_tick && v->state != CORE_VS_LEAVING &&
            expansion_departure_allowed(w, v, 1)) {
            int x = 0, y = w->keep_y; /* 가로좌표(x): 초기값으로 0, y = w->keep_y 이용 */
            if (!expansion_edge(w, v->current_x_milli / 1000, v->current_y_milli / 1000, &x, &y))
                continue;
            entity_unlink_worker(v); /* 주민과 건물의 직원 연결을 해제함 */
            entity_unlink_resident(v);
            v->inside_building = 0;
            vil_set_intent(v, CORE_VS_LEAVING, NULL, x, y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
        }
    }
    e->water_served = water; /* e의 물 served(water_served): 물(water) 저장 */
    expansion_assign(w);
    free_slots = expansion_available_housing(w);
    (void)free_slots; /* 사용하지 않는 free_slots 인자를 명시함 */
    if (e->pending_arrivals)
        return;
    if (w->rank == 0) { /* w->rank == 0 조건에 따라 분기함 */
        CoreImmigrationView status;
        core_expansion_immigration(w, &status);
        if (e->starter_waves < 2 && day >= status.next_day && immigrate(w, 2, 0)) { /* e->starter_waves < 2 && day >= status.next_day && immigrate(w, 2, 0) 조건에 따라 분기함 */
            e->starter_waves++;
        } else if (e->starter_waves == 2 && day >= e->refill_day) {
            if (pop < 8 && immigrate(w, 1, 1)) { /* pop < 8 && immigrate(w, 1, 1) 조건에 따라 분기함 */
                e->last_arrival_day = day;
                e->arrived_today = 1;
                e->arrival_type = 2; /* e의 arrival 종류(arrival_type): 2 저장 */
            }
            e->refill_day = day + 3; /* e의 refill 일(refill_day): day + 3 저장 */
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    {
        CoreImmigrationView status; /* 처리상태(status) 저장 공간을 선언함 */
        core_expansion_immigration(w, &status);
        if (status.reasons || status.maximum <= 0)
            return; /* 현재 함수 처리를 끝냄 */
        int count = expansion_immigration_count(w, status.vacant);
        if (immigrate(w, count, 0)) {
            e->pending_type = 3; /* e의 대기항목 종류(pending_type): 3 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
