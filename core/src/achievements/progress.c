/* 실제 세계·성공 결산에서만 진행을 판정합니다. 화면 조회는 읽기 전용입니다. */
#include "achievements.h"
#include "expansion.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <string.h>

static const char COMPLETED_NOTICE[] = u8"업적 달성! 업적 창을 확인하세요.";
_Static_assert(sizeof(COMPLETED_NOTICE) <= CORE_NAME_BYTES, "achievement notice exceeds event text"); /* _Static_assert 함수를 호출함 */

int achievement_visible(const CoreWorld *w, const AchievementDefinition *d) { /* 업적 현재시야 관련 처리를 수행함 */
    return w && d && w->rank >= d->rank &&
           (!d->story_gate || (w->battle.saved.dragon.warning_mask & 1)); /* achievement_visible 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
CORE_API int32_t core_get_achievement_visibility(const CoreWorld *w, int32_t id, int32_t *visible) { /* 업적 가시도 처리를 조회함 */
    if (!w || !visible) /* 월드(w)·현재시야(visible) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    const AchievementDefinition *d = achievement_definition(id - 1);
    if (!d) /* d 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    *visible = achievement_visible(w, d);
    return CORE_OK; /* 성공 코드를 반환함 */
}

int achievement_current(const CoreWorld *w, const AchievementDefinition *d) { /* 업적 현재 관련 처리를 수행함 */
    int count = 0; /* 개수(count): 초기값으로 0 이용 */
    if (!w || !w->expansion || !d)
        return 0;
    switch (d->metric) { /* d->metric 값별 처리로 분기함 */
    case ACH_BUILDING:
    case ACH_RESIDENCE:
        for (int i = 0; i < w->building_count; i++) { /* int i = 0부터 i < w->building_count 동안 반복함 */
            const Building *b = w->buildings[i];
            if (b->state != CORE_BSTATE_ACTIVE)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            if (d->metric == ACH_RESIDENCE) {
                count += w->defs.buildings[b->type].resident_slots > 0;
            } else if (b->type == d->parameter) { /* 앞 조건이 아니면 b->type == d->parameter 조건에 따라 분기함 */
                /* 초기 텃밭 목표는 기존 완공 의미 그대로입니다. 그 뒤 운영 목표는 배치 인력을 확인합니다. */
                count +=
                    d->rank == 0 || expansion_spec(b->type)->workers == 0 || expansion_qualified(w, b) > 0; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            }
        }
        return count; /* 개수(count) 반환 */
    case ACH_MANUAL_WORKER:
        for (int i = 0; i < w->villager_count; i++)
            if (w->villagers[i]->workplace && (w->villagers[i]->flags & CORE_VF_MANUAL)) /* w->villagers[i]->workplace && (w->villagers[i]->flags & CORE_VF_MANUAL) 조건에 따라 분기함 */
                return 1;
        return 0;
    case ACH_ROADS: /* ACH_ROADS인 경우를 처리함 */
        return w->expansion->effective_roads;
    case ACH_PAVED_ROADS:
        for (int i = 0; i < w->expansion->cells; i++) /* int i = 0부터 i < w->expansion->cells 동안 반복함 */
            count += w->grid.road[i] == 4 && w->expansion->connected[i];
        return count;
    case ACH_RESOURCE: /* ACH_RESOURCE인 경우를 처리함 */
        return w->bank.amount[d->parameter];
    case ACH_POPULATION:
        return expansion_permanent(w); /* expansion_permanent 반환값 반환 */
    case ACH_RANK:
        return d->target==5 && (!w->battle.saved.victory_recorded || !w->battle.saved.dragon.heart_owned) ? (w->rank>4?4:w->rank) : w->rank;
    case ACH_RESEARCH: { /* ACH_RESEARCH인 경우를 처리함 */
        uint32_t bits = w->research.done;
        while (bits) {
            count += (int)(bits & 1u); /* 개수(count): (int)(bits & 1u) 더함 */
            bits >>= 1;
        }
        return count; /* 개수(count) 반환 */
    }
    case ACH_TOTAL:
        return w->achievements.totals[d->parameter]; /* w->achievements.totals[d->parameter] 반환 */
    case ACH_DAYS:
        return exp_day(w);
    case ACH_BATTLE: { /* ACH_BATTLE인 경우를 처리함 */
        const BattleSaved *s = &w->battle.saved;
        const CoreDragonRaidView *dragon = &s->dragon;
        switch (d->parameter) { /* d->parameter 값별 처리로 분기함 */
        case ACH_BATTLE_RAIDS_SURVIVED: return s->raids_survived;
        case ACH_BATTLE_RAIDS_FULL_CLEAR: return s->raids_full_clear;
        case ACH_BATTLE_WARNING: return (dragon->warning_mask & 1) != 0; /* ACH_BATTLE_WARNING인 경우를 처리함 */
        case ACH_BATTLE_STARTED: return dragon->spawn_tick > 0;
        case ACH_BATTLE_DEFEATED: return dragon->state == CORE_DRAGON_DEFEATED;
        case ACH_BATTLE_WYVERNS: return s->wyvern_kills; /* ACH_BATTLE_WYVERNS인 경우를 처리함 */
        case ACH_BATTLE_PHASE2: return (dragon->phase_mask & 1) != 0;
        case ACH_BATTLE_PHASE3: return (dragon->phase_mask & 2) != 0;
        case ACH_BATTLE_KEEP_PCT: return dragon->win_keep_hp_pct; /* ACH_BATTLE_KEEP_PCT인 경우를 처리함 */
        default: return 0; /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        }
    }
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return 0; /* 0 반환 */
    }
}
void achievement_mark_completed(CoreWorld *w, int index) { /* 업적 방문표식 completed 관련 처리를 수행함 */
    if (!w || index < 0 || index >= CORE_ACHIEVEMENT_COUNT || w->achievements.completed[index])
        return;
    w->achievements.completed[index] = 1; /* w->achievements.completed[index]: 1 저장 */
    if (index < CORE_TUTORIAL_COUNT) {
        int count = 0;
        w->tutorial_done |= 1 << index; /* w의 튜토리얼 완료여부(tutorial_done): 1 << index 비트 표식을 합침 */
        for (int i = 0; i < CORE_TUTORIAL_COUNT; i++)
            count += (w->tutorial_done & (1 << i)) != 0;
        events_push_progress(&w->events, CORE_EVT_TUTORIAL_STEP, index, count, CORE_TUTORIAL_COUNT, NULL); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
        if (w->tutorial_done == (1 << CORE_TUTORIAL_COUNT) - 1)
            events_push_progress(&w->events, CORE_EVT_TUTORIAL_DONE, 0, 0, 0, NULL); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
    }
    events_push_progress(&w->events, CORE_EVT_ACHIEVEMENT_COMPLETED, index + 1, 0, 0, COMPLETED_NOTICE); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
}
void achievement_refresh(CoreWorld *w) { /* 업적 처리를 갱신함 */
    if (!w || !w->expansion) /* !w || !w->expansion 조건에 따라 분기함 */
        return;
    if (w->rank > w->achievements.unlocked_rank)
        w->achievements.unlocked_rank = w->rank; /* w->achievements.unlocked_rank: w의 등급(rank) 저장 */
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        const AchievementDefinition *d = achievement_definition(i);
        if (!w->achievements.completed[i] && achievement_visible(w, d) && /* !w->achievements.completed[i] && achievement_visible(w, d) && 조건에 따라 분기함 */
            achievement_current(w, d) >= d->target)
            achievement_mark_completed(w, i); /* 업적 방문표식 completed 처리에 achievement_mark_completed 함수를 이용함 */
    }
}
void achievement_note(CoreWorld *w, int total) { /* 업적 note 관련 처리를 수행함 */
    if (!w || total < 0 || total >= ACH_TOTAL_COUNT)
        return;
    if (w->achievements.totals[total] < INT32_MAX - 1) /* w->achievements.totals[total] < INT32_MAX - 1 조건에 따라 분기함 */
        w->achievements.totals[total]++;
}
void achievement_note_building(CoreWorld *w, int type) { /* 업적 note 건물 관련 처리를 수행함 */
    const ExpansionBuildingSpec *s = expansion_spec(type);
    if (s && type != CORE_BLD_KEEP && !(s->flags & (CORE_EXP_ROAD | CORE_EXP_WALL | CORE_EXP_GATE)))
        achievement_note(w, ACH_TOTAL_BUILDINGS); /* 업적 note 처리에 achievement_note 함수를 이용함 */
}
void achievement_resource_changed(CoreWorld *w, int resource) { /* 업적 자원 변경여부 관련 처리를 수행함 */
    if (!w || !w->expansion) /* !w || !w->expansion 조건에 따라 분기함 */
        return;
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        const AchievementDefinition *d = achievement_definition(i); /* d: 초기값으로 achievement_definition 반환값 이용 */
        if (d->metric == ACH_RESOURCE && d->parameter == resource && achievement_visible(w, d) &&
            !w->achievements.completed[i] && achievement_current(w, d) >= d->target)
            achievement_mark_completed(w, i); /* 업적 방문표식 completed 처리에 achievement_mark_completed 함수를 이용함 */
    }
}
int achievement_validate(const CoreWorld *w) { /* 업적 처리를 검증함 */
    int bad = 0;
    if (w->achievements.unlocked_rank < 0 || w->achievements.unlocked_rank >= CORE_RANK_COUNT)
        bad++; /* bad를 1 증가시킴 */
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        int completed = w->achievements.completed[i], claimed = w->achievements.claimed[i];
        bad += /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            (completed != 0 && completed != 1) || (claimed != 0 && claimed != 1) || (claimed && !completed);
        if (i < CORE_TUTORIAL_COUNT)
            bad += completed != ((w->tutorial_done >> i) & 1); /* bad: completed != ((w->tutorial_done >> i) & 1) 더함 */
    }
    for (int i = 0; i < ACH_TOTAL_COUNT; i++)
        bad += w->achievements.totals[i] < 0; /* bad: w->achievements.totals[i] < 0 더함 */
    return bad;
}
CORE_API int32_t core_achievement_list(const CoreWorld *w, CoreAchievementView *out, int32_t capacity, /* 업적 목록 관련 처리를 수행함 */
                                       int32_t *count) {
    if (!w || !count)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    *count = CORE_ACHIEVEMENT_COUNT;
    if (capacity < 0)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (capacity < CORE_ACHIEVEMENT_COUNT)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (!out) /* 출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        const AchievementDefinition *d = achievement_definition(i); /* d: 초기값으로 achievement_definition 반환값 이용 */
        CoreAchievementView *v = &out[i];
        memset(v, 0, sizeof(*v));
        v->id = i + 1; /* v의 식별자(id): i + 1 저장 */
        v->unlock_rank = d->rank;
        v->current = achievement_current(w, d);
        v->target = d->target; /* v의 목표(target): d의 목표(target) 저장 */
        v->reward_gold = d->gold;
        v->reward_mana = d->mana;
        v->state = !achievement_visible(w, d)                                ? CORE_ACHIEVEMENT_LOCKED /* v의 상태(state): !achievement_visible(w, d) ? CORE_ACHIEVEMENT_LOCKED 저장 */
                   : w->achievements.claimed[i]                                ? CORE_ACHIEVEMENT_CLAIMED
                   : w->achievements.completed[i] || v->current >= d->target ? CORE_ACHIEVEMENT_READY
                                                                             : CORE_ACHIEVEMENT_PROGRESS; /* v->state의 초기값·계산식을 이어 구성함 */
        snprintf(v->name, sizeof(v->name), "%s", d->name);
        snprintf(v->guide, sizeof(v->guide), "%s", d->guide); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
