/* 실제 세계·성공 결산에서만 진행을 판정합니다. 화면 조회는 읽기 전용입니다. */
#include "achievements.h"
#include "expansion.h"
#include <stdio.h>
#include <string.h>

static const char COMPLETED_NOTICE[] = u8"업적 달성! 업적 창을 확인하세요.";
_Static_assert(sizeof(COMPLETED_NOTICE) <= CORE_NAME_BYTES, "achievement notice exceeds event text");

int achievement_visible(const CoreWorld *w, const AchievementDefinition *d) {
    return w && d && w->rank >= d->rank &&
           (!d->story_gate || (w->battle.saved.dragon.warning_mask & 1));
}
CORE_API int32_t core_get_achievement_visibility(const CoreWorld *w, int32_t id, int32_t *visible) {
    if (!w || !visible)
        return CORE_ERR_NULL_ARG;
    const AchievementDefinition *d = achievement_definition(id - 1);
    if (!d)
        return CORE_ERR_INVALID_ARG;
    *visible = achievement_visible(w, d);
    return CORE_OK;
}

int achievement_current(const CoreWorld *w, const AchievementDefinition *d) {
    int count = 0;
    if (!w || !w->expansion || !d)
        return 0;
    switch (d->metric) {
    case ACH_BUILDING:
    case ACH_RESIDENCE:
        for (int i = 0; i < w->building_count; i++) {
            const Building *b = w->buildings[i];
            if (b->state != CORE_BSTATE_ACTIVE)
                continue;
            if (d->metric == ACH_RESIDENCE) {
                count += w->defs.buildings[b->type].resident_slots > 0;
            } else if (b->type == d->parameter) {
                /* 초기 텃밭 목표는 기존 완공 의미 그대로입니다. 그 뒤 운영 목표는 배치 인력을 확인합니다. */
                count +=
                    d->rank == 0 || expansion_spec(b->type)->workers == 0 || expansion_qualified(w, b) > 0;
            }
        }
        return count;
    case ACH_MANUAL_WORKER:
        for (int i = 0; i < w->villager_count; i++)
            if (w->villagers[i]->workplace && (w->villagers[i]->flags & CORE_VF_MANUAL))
                return 1;
        return 0;
    case ACH_ROADS:
        return w->expansion->effective_roads;
    case ACH_PAVED_ROADS:
        for (int i = 0; i < w->expansion->cells; i++)
            count += w->grid.road[i] == 4 && w->expansion->connected[i];
        return count;
    case ACH_RESOURCE:
        return w->bank.amount[d->parameter];
    case ACH_POPULATION:
        return expansion_permanent(w);
    case ACH_RANK:
        return d->target==5 && (!w->battle.saved.victory_recorded || !w->battle.saved.dragon.heart_owned) ? (w->rank>4?4:w->rank) : w->rank;
    case ACH_RESEARCH: {
        uint32_t bits = w->research.done;
        while (bits) {
            count += (int)(bits & 1u);
            bits >>= 1;
        }
        return count;
    }
    case ACH_TOTAL:
        return w->achievements.totals[d->parameter];
    case ACH_DAYS:
        return exp_day(w);
    case ACH_BATTLE: {
        const BattleSaved *s = &w->battle.saved;
        const CoreDragonRaidView *dragon = &s->dragon;
        switch (d->parameter) {
        case ACH_BATTLE_RAIDS_SURVIVED: return s->raids_survived;
        case ACH_BATTLE_RAIDS_FULL_CLEAR: return s->raids_full_clear;
        case ACH_BATTLE_WARNING: return (dragon->warning_mask & 1) != 0;
        case ACH_BATTLE_STARTED: return dragon->spawn_tick > 0;
        case ACH_BATTLE_DEFEATED: return dragon->state == CORE_DRAGON_DEFEATED;
        case ACH_BATTLE_WYVERNS: return s->wyvern_kills;
        case ACH_BATTLE_PHASE2: return (dragon->phase_mask & 1) != 0;
        case ACH_BATTLE_PHASE3: return (dragon->phase_mask & 2) != 0;
        case ACH_BATTLE_KEEP_PCT: return dragon->win_keep_hp_pct;
        default: return 0;
        }
    }
    default:
        return 0;
    }
}
void achievement_mark_completed(CoreWorld *w, int index) {
    if (!w || index < 0 || index >= CORE_ACHIEVEMENT_COUNT || w->achievements.completed[index])
        return;
    w->achievements.completed[index] = 1;
    if (index < CORE_TUTORIAL_COUNT) {
        int count = 0;
        w->tutorial_done |= 1 << index;
        for (int i = 0; i < CORE_TUTORIAL_COUNT; i++)
            count += (w->tutorial_done & (1 << i)) != 0;
        events_push_progress(&w->events, CORE_EVT_TUTORIAL_STEP, index, count, CORE_TUTORIAL_COUNT, NULL);
        if (w->tutorial_done == (1 << CORE_TUTORIAL_COUNT) - 1)
            events_push_progress(&w->events, CORE_EVT_TUTORIAL_DONE, 0, 0, 0, NULL);
    }
    events_push_progress(&w->events, CORE_EVT_ACHIEVEMENT_COMPLETED, index + 1, 0, 0, COMPLETED_NOTICE);
}
void achievement_refresh(CoreWorld *w) {
    if (!w || !w->expansion)
        return;
    if (w->rank > w->achievements.unlocked_rank)
        w->achievements.unlocked_rank = w->rank;
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        const AchievementDefinition *d = achievement_definition(i);
        if (!w->achievements.completed[i] && achievement_visible(w, d) &&
            achievement_current(w, d) >= d->target)
            achievement_mark_completed(w, i);
    }
}
void achievement_note(CoreWorld *w, int total) {
    if (!w || total < 0 || total >= ACH_TOTAL_COUNT)
        return;
    if (w->achievements.totals[total] < INT32_MAX - 1)
        w->achievements.totals[total]++;
}
void achievement_note_building(CoreWorld *w, int type) {
    const ExpansionBuildingSpec *s = expansion_spec(type);
    if (s && type != CORE_BLD_KEEP && !(s->flags & (CORE_EXP_ROAD | CORE_EXP_WALL | CORE_EXP_GATE)))
        achievement_note(w, ACH_TOTAL_BUILDINGS);
}
void achievement_resource_changed(CoreWorld *w, int resource) {
    if (!w || !w->expansion)
        return;
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        const AchievementDefinition *d = achievement_definition(i);
        if (d->metric == ACH_RESOURCE && d->parameter == resource && achievement_visible(w, d) &&
            !w->achievements.completed[i] && achievement_current(w, d) >= d->target)
            achievement_mark_completed(w, i);
    }
}
int achievement_validate(const CoreWorld *w) {
    int bad = 0;
    if (w->achievements.unlocked_rank < 0 || w->achievements.unlocked_rank >= CORE_RANK_COUNT)
        bad++;
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        int completed = w->achievements.completed[i], claimed = w->achievements.claimed[i];
        bad +=
            (completed != 0 && completed != 1) || (claimed != 0 && claimed != 1) || (claimed && !completed);
        if (i < CORE_TUTORIAL_COUNT)
            bad += completed != ((w->tutorial_done >> i) & 1);
    }
    for (int i = 0; i < ACH_TOTAL_COUNT; i++)
        bad += w->achievements.totals[i] < 0;
    return bad;
}
CORE_API int32_t core_achievement_list(const CoreWorld *w, CoreAchievementView *out, int32_t capacity,
                                       int32_t *count) {
    if (!w || !count)
        return CORE_ERR_NULL_ARG;
    *count = CORE_ACHIEVEMENT_COUNT;
    if (capacity < 0)
        return CORE_ERR_INVALID_ARG;
    if (capacity < CORE_ACHIEVEMENT_COUNT)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (!out)
        return CORE_ERR_NULL_ARG;
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        const AchievementDefinition *d = achievement_definition(i);
        CoreAchievementView *v = &out[i];
        memset(v, 0, sizeof(*v));
        v->id = i + 1;
        v->unlock_rank = d->rank;
        v->current = achievement_current(w, d);
        v->target = d->target;
        v->reward_gold = d->gold;
        v->reward_mana = d->mana;
        v->state = !achievement_visible(w, d)                                ? CORE_ACHIEVEMENT_LOCKED
                   : w->achievements.claimed[i]                                ? CORE_ACHIEVEMENT_CLAIMED
                   : w->achievements.completed[i] || v->current >= d->target ? CORE_ACHIEVEMENT_READY
                                                                             : CORE_ACHIEVEMENT_PROGRESS;
        snprintf(v->name, sizeof(v->name), "%s", d->name);
        snprintf(v->guide, sizeof(v->guide), "%s", d->guide);
    }
    return CORE_OK;
}
