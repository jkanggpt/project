/* defense — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_military(int type) { return type == CORE_BLD_BARRACKS || type == CORE_BLD_GARRISON; } /* expansion_military: type == CORE_BLD_BARRACKS || type == CORE_BLD_GARRISON 반환 */

void expansion_initialize_shift(World *w, Building *b, Villager *v) { /* shift 처리를 초기화함 */
    v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
    v->leisure_building = 0;
    v->leisure_elapsed = 0;
    if (!expansion_tower(b->type)) /* !expansion_tower(b->type) 조건에 따라 분기함 */
        return;
    Villager *other = NULL;
    for (int i = 0; i < b->worker_count; i++) /* int i = 0부터 i < b->worker_count 동안 반복함 */
        if (b->workers[i] != v) {
            other = b->workers[i];
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    v->shift_kind = other ? 1 - other->shift_kind : 0;
    v->shift_changed_day = v->shift_kind ? exp_day(w) : 0; /* v의 shift 변경여부 일(shift_changed_day): v->shift_kind ? exp_day(w) : 0 저장 */
    v->shift_adapt_days = 0;
    v->shift_sleep_day = 0; /* v의 shift 수면 일(shift_sleep_day): 0 저장 */
}

int expansion_defend_damage(const Villager *v, int damage) { /* defend 처리를 피해를 적용함 */
    if (damage <= 0 || !v->workplace || !expansion_military(v->workplace->type)) /* damage <= 0 || !v->workplace || !expansion_military(v->workplace->type) 조건에 따라 분기함 */
        return damage;
    int armor = exp_clamp(2 + v->stats.vitality / 4, 2, 4) + (v->workplace->type == CORE_BLD_GARRISON);
    int maximum = exp_clamp(100 + 8 * (v->stats.vitality - 4), 76, 148) * /* 최댓값(maximum): 초기값으로 exp_clamp(100 + 8 * (v->stats.vitality - 4), 76, 148) * 이용 */
                  (v->workplace->type == CORE_BLD_GARRISON ? 150 : 125) / 100;
    int reduced = exp_clamp(damage - armor, 1, 10000);
    return exp_clamp((reduced * 100 + maximum / 2) / maximum, 1, 10000); /* (reduced * 100 + maximum / 2) / maximum의 1~10000 범위 제한값 반환 */
}

CORE_API int32_t core_expansion_building_hit(CoreWorld *w, int32_t id, int32_t damage, int32_t kind, /* 건물 처리를 타격함 */
                                             int32_t source) { /* core_expansion_building_hit 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    Building *b = entity_find_building(w, id); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    if (!w->expansion || !b)
        return CORE_ERR_NOT_FOUND;
    if (damage < 1 || damage > 10000 || kind < 0 || kind > 3) /* damage < 1 || damage > 10000 || kind < 0 || kind > 3 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if (b->state == CORE_BSTATE_RUINED || (kind == 1 && b->state == CORE_BSTATE_CONSTRUCTING))
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    b->damage_kind = kind;
    b->damage_source = source;
    b->damage_tick = w->clock.tick; /* b의 피해량 틱(damage_tick): w->clock.tick 저장 */
    if (kind == 1)
        return core_report_building_damage(w, w->threat.raid.id, id, damage);
    placement_damage(w, b, damage); /* 배치 처리를 피해를 적용함 (placement_damage) */
    if (b->type == CORE_BLD_KEEP && b->state == CORE_BSTATE_RUINED)
        rank_lose(w, CORE_LOSE_KEEP);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_person_hit(CoreWorld *w, int32_t id, int32_t damage, int32_t kind, /* 주민 처리를 타격함 */
                                           int32_t source) { /* core_expansion_person_hit 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    Villager *v = entity_find_villager(w, id); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
    if (!w->expansion || !v)
        return CORE_ERR_NOT_FOUND;
    v->damage_kind = kind; /* v의 피해량 종류(damage_kind): 종류(kind) 저장 */
    v->damage_source = source;
    return core_report_villager_damage(w, w->threat.raid.id, id, damage); /* core_report_villager_damage 반환값 반환 */
}

int expansion_tower(int type) { return expansion_spec(type)->category == CORE_CAT_TOWERS; } /* expansion_tower: expansion_spec(type)->category == CORE_CAT_TOWERS 반환 */
