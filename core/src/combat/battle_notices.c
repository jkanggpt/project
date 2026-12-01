/* 저장된 대기 알림은 한 장씩 보여 주고, 같은 프레임의 긴급 결전 알림을 먼저 선택합니다. */
#include "expansion.h"
void battle_notify(CoreWorld *w, int kind, int value) {
    BattleSaved *s = &w->battle.saved;
    if (s->notice_count >= 16)
        return; /* 고정 스토리 전체10개이며 정상 진행에서는 넘지 않습니다. */
    int index = s->notice_count++;
    s->notices[index] = (CoreBattleNoticeView){sizeof(CoreBattleNoticeView), index + 1, kind, value};
}
static int priority(const CoreBattleNoticeView *n) {
    return n->kind == CORE_BATTLE_NOTICE_DEFEATED ? 100
           : n->kind == CORE_BATTLE_NOTICE_SPAWN ? 90
           : n->kind == CORE_BATTLE_NOTICE_WARNING && n->value >= 5 ? 80
           : n->kind == CORE_BATTLE_NOTICE_PHASE ? 70 : 50;
}
CORE_API int32_t core_get_battle_notice(const CoreWorld *w, CoreBattleNoticeView *out, int32_t size) {
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    const BattleSaved *s = &w->battle.saved;
    const CoreBattleNoticeView *found = NULL;
    for (int i = 0; i < s->notice_count; i++) {
        const CoreBattleNoticeView *n = &s->notices[i];
        if (!(s->notice_ack_bits & (1 << i)) && (!found || priority(n) > priority(found)))
            found = n;
    }
    if (!found)
        return CORE_ERR_NOT_FOUND;
    *out = *found;
    return CORE_OK;
}
CORE_API int32_t core_acknowledge_battle_notice(CoreWorld *w, int32_t sequence) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    BattleSaved *s = &w->battle.saved;
    if (sequence < 1 || sequence > s->notice_count)
        return CORE_ERR_NOT_FOUND;
    if (s->notice_ack_bits & (1 << (sequence - 1)))
        return CORE_IGNORED;
    s->notice_ack_bits |= 1 << (sequence - 1);
    if (sequence > s->notice_ack_sequence) s->notice_ack_sequence = sequence;
    return CORE_OK;
}
