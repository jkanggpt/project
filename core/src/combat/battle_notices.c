/* 저장된 대기 알림은 한 장씩 보여 주고, 같은 프레임의 긴급 결전 알림을 먼저 선택합니다. */
#include "expansion.h"
void battle_notify(CoreWorld *w, int kind, int value) { /* battle_notify 함수의 처리 범위를 정의함 */
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    if (s->notice_count >= 16)
        return; /* 고정 스토리 전체10개이며 정상 진행에서는 넘지 않습니다. */
    int index = s->notice_count++;
    s->notices[index] = (CoreBattleNoticeView){sizeof(CoreBattleNoticeView), index + 1, kind, value}; /* s->notices[index]: (CoreBattleNoticeView){sizeof(CoreBattleNoticeView), index + 1, kind, val… 저장 */
}
static int priority(const CoreBattleNoticeView *n) { /* priority 함수의 처리 범위를 정의함 */
    return n->kind == CORE_BATTLE_NOTICE_DEFEATED ? 100 /* n->kind == CORE_BATTLE_NOTICE_DEFEATED ? 100 반환 */
           : n->kind == CORE_BATTLE_NOTICE_SPAWN ? 90
           : n->kind == CORE_BATTLE_NOTICE_WARNING && n->value >= 5 ? 80
           : n->kind == CORE_BATTLE_NOTICE_PHASE ? 70 : 50; /* priority 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
CORE_API int32_t core_get_battle_notice(const CoreWorld *w, CoreBattleNoticeView *out, int32_t size) { /* 전투 알림 처리를 조회함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    const BattleSaved *s = &w->battle.saved;
    const CoreBattleNoticeView *found = NULL;
    for (int i = 0; i < s->notice_count; i++) { /* int i = 0부터 i < s->notice_count 동안 반복함 */
        const CoreBattleNoticeView *n = &s->notices[i];
        if (!(s->notice_ack_bits & (1 << i)) && (!found || priority(n) > priority(found)))
            found = n; /* 발견여부(found): n 저장 */
    }
    if (!found)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    *out = *found;
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_acknowledge_battle_notice(CoreWorld *w, int32_t sequence) { /* acknowledge 전투 알림 관련 처리를 수행함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    BattleSaved *s = &w->battle.saved;
    if (sequence < 1 || sequence > s->notice_count) /* sequence < 1 || sequence > s->notice_count 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    if (s->notice_ack_bits & (1 << (sequence - 1)))
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    s->notice_ack_bits |= 1 << (sequence - 1);
    if (sequence > s->notice_ack_sequence) s->notice_ack_sequence = sequence;
    return CORE_OK; /* 성공 코드를 반환함 */
}
