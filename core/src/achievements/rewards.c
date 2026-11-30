/* 보상을 전부 수용할 수 있을 때만 자원 두 개와 수령 기록을 함께 변경합니다. */
#include "achievements.h"
#include "expansion.h"

CORE_API int32_t core_achievement_claim(CoreWorld *w, int32_t id, int32_t *reason) {
    if (!w || !reason)
        return CORE_ERR_NULL_ARG;
    *reason = CORE_DENY_NONE;
    if (!w->expansion || id < 1 || id > CORE_ACHIEVEMENT_COUNT)
        return CORE_ERR_INVALID_ARG;
    if (w->outcome == CORE_OUTCOME_LOST) {
        *reason = CORE_DENY_GAME_OVER;
        return CORE_ERR_REJECTED;
    }
    int index = id - 1;
    const AchievementDefinition *d = achievement_definition(index);
    if (w->achievements.claimed[index]) {
        *reason = CORE_DENY_ACHIEVEMENT_CLAIMED;
        return CORE_IGNORED;
    }
    int rank = w->rank > w->achievements.unlocked_rank ? w->rank : w->achievements.unlocked_rank;
    if (!achievement_visible(w, d)) {
        *reason = CORE_DENY_ACHIEVEMENT_LOCKED;
        return CORE_ERR_REJECTED;
    }
    if (!w->achievements.completed[index] && achievement_current(w, d) < d->target) {
        *reason = CORE_DENY_ACHIEVEMENT_INCOMPLETE;
        return CORE_ERR_REJECTED;
    }
    const int resources[2] = {CORE_RES_GOLD, CORE_RES_MANA}, rewards[2] = {d->gold, d->mana};
    for (int i = 0; i < 2; i++) {
        int r = resources[i];
        if (!rewards[i])
            continue;
        int64_t current = (int64_t)w->bank.amount[r] * 1000 + w->expansion->fractional[r];
        if (current + rewards[i] * INT64_C(1000) > (int64_t)eco_bank_limit(&w->bank, r) * 1000) {
            *reason = CORE_DENY_STORAGE_FULL;
            return CORE_ERR_REJECTED;
        }
    }
    /* 위 검사가 끝난 뒤부터는 실패하거나 부분 지급되는 연산이 없습니다. */
    for (int i = 0; i < 2; i++)
        if (rewards[i])
            (void)expansion_bank_add(w, resources[i], rewards[i] * 1000, CORE_LEDGER_ACHIEVEMENT);
    achievement_mark_completed(w, index);
    w->achievements.claimed[index] = 1;
    if (rank > w->achievements.unlocked_rank)
        w->achievements.unlocked_rank = rank;
    return CORE_OK;
}
