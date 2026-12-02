/* 보상을 전부 수용할 수 있을 때만 자원 두 개와 수령 기록을 함께 변경합니다. */
#include "achievements.h"
#include "expansion.h"

CORE_API int32_t core_achievement_claim(CoreWorld *w, int32_t id, int32_t *reason) { /* core_achievement_claim: 공간·중복 여부를 확인하고 업적 보상을 수령함 */
    if (!w || !reason)
        return CORE_ERR_NULL_ARG;
    *reason = CORE_DENY_NONE; /* 사유(reason): 코어 deny none(CORE_DENY_NONE) 저장 */
    if (!w->expansion || id < 1 || id > CORE_ACHIEVEMENT_COUNT)
        return CORE_ERR_INVALID_ARG;
    if (w->outcome == CORE_OUTCOME_LOST) { /* w->outcome == CORE_OUTCOME_LOST 조건에 따라 분기함 */
        *reason = CORE_DENY_GAME_OVER;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    int index = id - 1;
    const AchievementDefinition *d = achievement_definition(index); /* d: 초기값으로 achievement_definition 반환값 이용 */
    if (w->achievements.claimed[index]) {
        *reason = CORE_DENY_ACHIEVEMENT_CLAIMED;
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    }
    int rank = w->rank > w->achievements.unlocked_rank ? w->rank : w->achievements.unlocked_rank;
    if (!achievement_visible(w, d)) { /* !achievement_visible(w, d) 조건에 따라 분기함 */
        *reason = CORE_DENY_ACHIEVEMENT_LOCKED;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (!w->achievements.completed[index] && achievement_current(w, d) < d->target) {
        *reason = CORE_DENY_ACHIEVEMENT_INCOMPLETE; /* 사유(reason): 코어 deny 업적 incomplete(CORE_DENY_ACHIEVEMENT_INCOMPLETE) 저장 */
        return CORE_ERR_REJECTED;
    }
    const int resources[2] = {CORE_RES_GOLD, CORE_RES_MANA}, rewards[2] = {d->gold, d->mana}; /* resources[2]: 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < 2; i++) {
        int r = resources[i];
        if (!rewards[i]) /* !rewards[i] 조건에 따라 분기함 */
            continue;
        int64_t current = (int64_t)w->bank.amount[r] * 1000 + w->expansion->fractional[r];
        if (current + rewards[i] * INT64_C(1000) > (int64_t)eco_bank_limit(&w->bank, r) * 1000) { /* current + rewards[i] * INT64_C(1000) > (int64_t)eco_bank_limit(&w->bank, r) * 1000 조건에 따라 분기함 */
            *reason = CORE_DENY_STORAGE_FULL;
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        }
    }
    /* 위 검사가 끝난 뒤부터는 실패하거나 부분 지급되는 연산이 없습니다. */
    for (int i = 0; i < 2; i++)
        if (rewards[i])
            (void)expansion_bank_add(w, resources[i], rewards[i] * 1000, CORE_LEDGER_ACHIEVEMENT); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    achievement_mark_completed(w, index);
    w->achievements.claimed[index] = 1;
    if (rank > w->achievements.unlocked_rank) /* rank > w->achievements.unlocked_rank 조건에 따라 분기함 */
        w->achievements.unlocked_rank = rank;
    return CORE_OK; /* 성공 코드를 반환함 */
}
