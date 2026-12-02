/* 확정 전리품은 한 번만 입금하고 공간 부족분은 권리가 보장된 보관함에 남깁니다. */
#include "expansion.h"
#include <string.h>

void battle_loot(CoreWorld *w, int origin, int entity_id, int raid_id, int x, int y, /* 전리품 관련 처리를 수행함 */
                  const int amounts[CORE_RES_COUNT], int ledger, int heart) {
    BattleSaved *s = &w->battle.saved;
    CoreLootGrantedView event = {0}; /* 사건(event): 모든 필드를 0으로 초기화함 */
    event.struct_size = sizeof(event);
    event.x_milli = x;
    event.y_milli = y; /* event의 세로좌표천분값(y_milli): 세로좌표(y) 저장 */
    event.origin = origin;
    event.entity_id = entity_id;
    event.raid_id = raid_id; /* event의 습격 식별자(raid_id): 습격 식별자(raid_id) 저장 */
    event.heart = heart;
    int any = heart;
    for (int r = 0; r < CORE_RES_COUNT; r++) { /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        if (amounts[r] < 0) {
            w->expansion->error = CORE_ERR_INVALID_ARG;
            return; /* 현재 함수 처리를 끝냄 */
        }
        int64_t room = ((int64_t)eco_bank_limit(&w->bank, r) * 1000 - expansion_bank_have(w, r)) / 1000;
        if (room < 0) room = 0; /* room < 0 조건에 따라 분기함 */
        int64_t pending = amounts[r] > room ? amounts[r] - room : 0;
        if (pending > INT32_MAX - s->storage[r]) {
            w->expansion->error = CORE_ERR_REJECTED; /* w->expansion->error: 코어 err rejected(CORE_ERR_REJECTED) 저장 */
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    for (int r = 0; r < CORE_RES_COUNT; r++) { /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        int amount = amounts[r];
        if (amount <= 0)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int64_t headroom = (int64_t)eco_bank_limit(&w->bank, r) * 1000 - expansion_bank_have(w, r);
        int accepted = (int)(headroom > 0 ? headroom / 1000 : 0);
        if (accepted > amount) /* accepted > amount 조건에 따라 분기함 */
            accepted = amount;
        int pending = amount - accepted;
        if (accepted) /* accepted 조건에 따라 분기함 */
            (void)expansion_bank_add(w, r, accepted * 1000, ledger);
        s->storage[r] += pending;
        if(ledger==CORE_LEDGER_PRODUCTION) s->storage_production[r]+=pending; /* ledger==CORE_LEDGER_PRODUCTION 조건에 따라 분기함 */
        event.amounts[r] = amount;
        event.stored[r] = pending;
        any = 1; /* any: 1 저장 */
        if (origin == CORE_LOOT_RAIDER) {
            w->expansion->raid_drops[r] += accepted;
            s->current.loot[r] += amount; /* s->current.loot[r]: 수량(amount) 더함 */
            s->current.stored[r] += pending;
            Raid *raid = &w->threat.raid;
            if (entity_id > 0 && entity_id <= raid->enemy_count) { /* entity_id > 0 && entity_id <= raid->enemy_count 조건에 따라 분기함 */
                int type = raid->enemies[entity_id - 1].type;
                if (type >= 0 && type < CORE_RAIDER_TYPES)
                    s->current.type_loot[type][r] += amount; /* s->current.type_loot[type][r]: 수량(amount) 더함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (!any)
        return;
    event.sequence = ++s->loot_sequence; /* event의 sequence: ++s->loot_sequence 저장 */
    w->battle.loot_events[event.sequence % 128] = event;
    events_push_raid(&w->events, CORE_EVT_LOOT_GRANTED, event.sequence, origin, entity_id, raid_id); /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
}
CORE_API int32_t core_get_loot_granted(const CoreWorld *w, int32_t sequence, CoreLootGrantedView *out, /* 전리품 granted 처리를 조회함 */
                                       int32_t size) { /* core_get_loot_granted 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (sequence <= 0 || w->battle.loot_events[sequence % 128].sequence != sequence)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    *out = w->battle.loot_events[sequence % 128];
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_get_loot_storage(const CoreWorld *w, CoreLootStorageView *out, int32_t size) { /* 전리품 저장고 처리를 조회함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    out->struct_size = sizeof(*out);
    memcpy(out->amounts, w->battle.saved.storage, sizeof(out->amounts));
    int room=4096;out->nominal_total=0; /* room: 초기값으로 4096;out->nominal_total=0 이용 */
    for(int r=0;r<CORE_RES_COUNT;r++) {
        int n=out->amounts[r]<999?out->amounts[r]:999;if(n>room)n=room;
        out->nominal[r]=n;out->overflow[r]=out->amounts[r]-n;room-=n;out->nominal_total+=n; /* out->nominal[r]: n;out->overflow[r]=out->amounts[r]-n;room-=n;out->nominal_total+=n 저장 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_claim_loot_storage(CoreWorld *w) { /* claim 전리품 저장고 관련 처리를 수행함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (w->outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    int moved = 0;
    for (int r = 0; r < CORE_RES_COUNT; r++) {
        int64_t headroom = (int64_t)eco_bank_limit(&w->bank, r) * 1000 - expansion_bank_have(w, r); /* headroom: 초기값으로 해당 자원의 저장 상한 이용 */
        int amount = (int)(headroom > 0 ? headroom / 1000 : 0);
        if (amount > w->battle.saved.storage[r])
            amount = w->battle.saved.storage[r]; /* 수량(amount): w->battle.saved.storage[r] 저장 */
        /* 큰 대기 스택도 밀리 단위 곱셈을 넘치게 하지 않습니다. */
        if (amount > INT32_MAX / 1000)
            amount = INT32_MAX / 1000;
        if (amount > 0) { /* amount > 0 조건에 따라 분기함 */
            int production=w->battle.saved.storage_production[r];if(production>amount)production=amount;
            if(production) (void)expansion_bank_add(w,r,production*1000,CORE_LEDGER_PRODUCTION);
            if(amount>production) (void)expansion_bank_add(w,r,(amount-production)*1000,CORE_LEDGER_RAID); /* amount>production 조건에 따라 분기함 */
            w->battle.saved.storage_production[r]-=production;
            w->battle.saved.storage[r] -= amount;
            moved = 1; /* moved: 1 저장 */
        }
    }
    return moved ? CORE_OK : CORE_IGNORED; /* moved ? CORE_OK : CORE_IGNORED 반환 */
}
void battle_raid_started(CoreWorld *w) { /* 습격 started 관련 처리를 수행함 */
    CoreRaidResultView *v = &w->battle.saved.current; /* v: 초기값으로 &w->battle.saved.current 이용 */
    const Raid *r = &w->threat.raid;
    memset(v, 0, sizeof(*v));
    v->struct_size = sizeof(*v); /* v의 struct 크기(struct_size): sizeof(*v) 저장 */
    v->raid_id = r->id;
    v->faction = r->type - 1;
    v->difficulty = w->difficulty; /* v의 난이도(difficulty): w의 난이도(difficulty) 저장 */
    v->direction = r->direction;
    v->started_tick = r->started_tick;
    for (int i = 0; i < r->enemy_count; i++) { /* int i = 0부터 i < r->enemy_count 동안 반복함 */
        const Enemy *enemy = &r->enemies[i];
        if (enemy->summoner_id || enemy->type < 0 || enemy->type >= CORE_RAIDER_TYPES)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        v->initial[enemy->type]++;
        v->initial_count++;
        int type = enemy->type; /* 종류(type): 초기값으로 enemy의 종류(type) 이용 */
        v->elite_count += type == 2 || type == 3 || type == 8 || type == 13 || type == 18 || type == 22 ||
                          type == 27; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    }
}
void battle_raid_finished(CoreWorld *w, int reason) { /* 습격 finished 관련 처리를 수행함 */
    BattleSaved *s = &w->battle.saved;
    const Raid *r = &w->threat.raid;
    if (!r->id) /* r의 식별자(id) 값이 비어 있는지 확인함 */
        return;
    if (s->current.raid_id != r->id)
        battle_raid_started(w); /* 습격 started 처리에 battle_raid_started 함수를 이용함 */
    CoreRaidResultView *v = &s->current;
    if (v->settlement_seq)
        return; /* 현재 함수 처리를 끝냄 */
    v->ended_tick = w->clock.tick;
    v->reason = reason;
    v->resident_deaths = r->fallen; /* v의 거주민 deaths(resident_deaths): r의 fallen 저장 */
    int initial_killed = 0;
    for (int i = 0; i < r->enemy_count; i++) {
        const Enemy *e = &r->enemies[i]; /* 적(e): 초기값으로 &r->enemies[i] 이용 */
        if (e->type < 0 || e->type >= CORE_RAIDER_TYPES)
            continue;
        if (e->state == CORE_ENEMY_KILLED) { /* e->state == CORE_ENEMY_KILLED 조건에 따라 분기함 */
            v->killed++;
            if (e->summoner_id)
                v->summoned_killed[e->type]++; /* v->summoned_killed[e->type]를 1 증가시킴 */
            else {
                v->killed_types[e->type]++;
                initial_killed++; /* initial_killed를 1 증가시킴 */
            }
        } else {
            v->escaped++; /* v의 escaped를 1 증가시킴 */
            v->escaped_types[e->type]++; /* v->escaped_types[e->type]를 1 증가시킴 */
        }
    }
    Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
    int survived = reason == CORE_RAID_NORMAL && keep && keep->hp > 0 &&
                   w->outcome != CORE_OUTCOME_LOST && !w->guide.active;
    v->full_clear = survived && v->initial_count > 0 && initial_killed == v->initial_count; /* v의 전체 초기화(full_clear): survived && v->initial_count > 0 && initial_killed == v->initial_count 저장 */
    if (survived)
        s->raids_survived++;
    if (v->full_clear) { /* v->full_clear 조건에 따라 분기함 */
        s->raids_full_clear++;
        int gold = 10 + 3 * v->initial_count + 8 * v->elite_count;
        int mana = 1 + (w->difficulty == CORE_DIFF_HARSH) + (v->initial_count >= 10); /* 마정석(mana): 초기값으로 1 + (w->difficulty == CORE_DIFF_HARSH) + (v->initial_count >= 10) 이용 */
        v->bonus[CORE_RES_GOLD] = gold > 150 ? 150 : gold;
        v->bonus[CORE_RES_MANA] = mana > 3 ? 3 : mana;
        int before[CORE_RES_COUNT]; /* before[CORE_RES_COUNT] 저장 공간을 선언함 */
        memcpy(before, s->storage, sizeof(before));
        battle_loot(w, CORE_LOOT_RAID_BONUS, 0, r->id, w->keep_x * 1000 + 500,
                     w->keep_y * 1000 + 500, v->bonus, CORE_LEDGER_RAID, 0); /* battle_loot 호출의 후속 인자를 지정함: w->keep_y * 1000 + 500, v->bonus, CORE_LEDGER_RAID, 0) */
        for (int k = 0; k < CORE_RES_COUNT; k++)
            v->stored[k] += s->storage[k] - before[k]; /* v->stored[k]: s->storage[k] - before[k] 더함 */
    }
    v->settlement_seq = ++s->settlement_sequence;
    s->history[s->history_cursor] = *v; /* s->history[s->history_cursor]: v 저장 */
    s->history_cursor = (s->history_cursor + 1) % CORE_RAID_HISTORY;
    events_push_raid(&w->events, CORE_EVT_RAID_RESULT_READY, r->id, reason, v->full_clear, 0); /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
}
CORE_API int32_t core_get_raid_result(const CoreWorld *w, int32_t raid_id, CoreRaidResultView *out, /* 습격 결과 처리를 조회함 */
                                      int32_t size) { /* core_get_raid_result 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    const CoreRaidResultView *found = NULL;
    for (int i = 0; i < CORE_RAID_HISTORY; i++) { /* int i = 0부터 i < CORE_RAID_HISTORY 동안 반복함 */
        const CoreRaidResultView *r = &w->battle.saved.history[i];
        if (r->raid_id && (r->raid_id == raid_id || (!raid_id && (!found || r->raid_id > found->raid_id))))
            found = r; /* 발견여부(found): r 저장 */
    }
    if (!found)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    *out = *found;
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_acknowledge_raid_result(CoreWorld *w, int32_t raid_id) { /* acknowledge 습격 결과 관련 처리를 수행함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    for (int i = 0; i < CORE_RAID_HISTORY; i++)
        if (w->battle.saved.history[i].raid_id == raid_id) { /* w->battle.saved.history[i].raid_id == raid_id 조건에 따라 분기함 */
            w->battle.saved.history[i].acknowledged = 1;
            if (w->battle.saved.current.raid_id == raid_id)
                w->battle.saved.current.acknowledged = 1; /* w->battle.saved.current.acknowledged: 1 저장 */
            return CORE_OK;
        }
    return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
}
void battle_rank_ready(CoreWorld *w) { /* 등급 ready 관련 처리를 수행함 */
    CoreExpansionRankView rank; /* 등급(rank) 저장 공간을 선언함 */
    if (core_expansion_rank(w, &rank) != CORE_OK)
        return;
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    if (rank.ready && !s->rank_ready_previous && s->rank_ready_notice_day != exp_day(w)) {
        s->rank_ready_notice_day = exp_day(w);
        events_push_progress(&w->events, CORE_EVT_RANK_READY, rank.target, 0, 0, NULL); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
    }
    s->rank_ready_previous = rank.ready; /* s의 등급 ready 이전값(rank_ready_previous): rank의 ready 저장 */
}
