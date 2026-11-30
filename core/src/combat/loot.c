/* 확정 전리품은 한 번만 입금하고 공간 부족분은 권리가 보장된 보관함에 남깁니다. */
#include "expansion.h"
#include <string.h>

void battle_loot(CoreWorld *w, int origin, int entity_id, int raid_id, int x, int y,
                  const int amounts[CORE_RES_COUNT], int ledger, int heart) {
    BattleSaved *s = &w->battle.saved;
    CoreLootGrantedView event = {0};
    event.struct_size = sizeof(event);
    event.x_milli = x;
    event.y_milli = y;
    event.origin = origin;
    event.entity_id = entity_id;
    event.raid_id = raid_id;
    event.heart = heart;
    int any = heart;
    for (int r = 0; r < CORE_RES_COUNT; r++) {
        if (amounts[r] < 0) {
            w->expansion->error = CORE_ERR_INVALID_ARG;
            return;
        }
        int64_t room = ((int64_t)eco_bank_limit(&w->bank, r) * 1000 - expansion_bank_have(w, r)) / 1000;
        if (room < 0) room = 0;
        int64_t pending = amounts[r] > room ? amounts[r] - room : 0;
        if (pending > INT32_MAX - s->storage[r]) {
            w->expansion->error = CORE_ERR_REJECTED;
            return;
        }
    }
    for (int r = 0; r < CORE_RES_COUNT; r++) {
        int amount = amounts[r];
        if (amount <= 0)
            continue;
        int64_t headroom = (int64_t)eco_bank_limit(&w->bank, r) * 1000 - expansion_bank_have(w, r);
        int accepted = (int)(headroom > 0 ? headroom / 1000 : 0);
        if (accepted > amount)
            accepted = amount;
        int pending = amount - accepted;
        if (accepted)
            (void)expansion_bank_add(w, r, accepted * 1000, ledger);
        s->storage[r] += pending;
        if(ledger==CORE_LEDGER_PRODUCTION) s->storage_production[r]+=pending;
        event.amounts[r] = amount;
        event.stored[r] = pending;
        any = 1;
        if (origin == CORE_LOOT_RAIDER) {
            w->expansion->raid_drops[r] += accepted;
            s->current.loot[r] += amount;
            s->current.stored[r] += pending;
            Raid *raid = &w->threat.raid;
            if (entity_id > 0 && entity_id <= raid->enemy_count) {
                int type = raid->enemies[entity_id - 1].type;
                if (type >= 0 && type < CORE_RAIDER_TYPES)
                    s->current.type_loot[type][r] += amount;
            }
        }
    }
    if (!any)
        return;
    event.sequence = ++s->loot_sequence;
    w->battle.loot_events[event.sequence % 128] = event;
    events_push_raid(&w->events, CORE_EVT_LOOT_GRANTED, event.sequence, origin, entity_id, raid_id);
}
CORE_API int32_t core_get_loot_granted(const CoreWorld *w, int32_t sequence, CoreLootGrantedView *out,
                                       int32_t size) {
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (sequence <= 0 || w->battle.loot_events[sequence % 128].sequence != sequence)
        return CORE_ERR_NOT_FOUND;
    *out = w->battle.loot_events[sequence % 128];
    return CORE_OK;
}
CORE_API int32_t core_get_loot_storage(const CoreWorld *w, CoreLootStorageView *out, int32_t size) {
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    out->struct_size = sizeof(*out);
    memcpy(out->amounts, w->battle.saved.storage, sizeof(out->amounts));
    int room=4096;out->nominal_total=0;
    for(int r=0;r<CORE_RES_COUNT;r++) {
        int n=out->amounts[r]<999?out->amounts[r]:999;if(n>room)n=room;
        out->nominal[r]=n;out->overflow[r]=out->amounts[r]-n;room-=n;out->nominal_total+=n;
    }
    return CORE_OK;
}
CORE_API int32_t core_claim_loot_storage(CoreWorld *w) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (w->outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED;
    int moved = 0;
    for (int r = 0; r < CORE_RES_COUNT; r++) {
        int64_t headroom = (int64_t)eco_bank_limit(&w->bank, r) * 1000 - expansion_bank_have(w, r);
        int amount = (int)(headroom > 0 ? headroom / 1000 : 0);
        if (amount > w->battle.saved.storage[r])
            amount = w->battle.saved.storage[r];
        /* 큰 대기 스택도 밀리 단위 곱셈을 넘치게 하지 않습니다. */
        if (amount > INT32_MAX / 1000)
            amount = INT32_MAX / 1000;
        if (amount > 0) {
            int production=w->battle.saved.storage_production[r];if(production>amount)production=amount;
            if(production) (void)expansion_bank_add(w,r,production*1000,CORE_LEDGER_PRODUCTION);
            if(amount>production) (void)expansion_bank_add(w,r,(amount-production)*1000,CORE_LEDGER_RAID);
            w->battle.saved.storage_production[r]-=production;
            w->battle.saved.storage[r] -= amount;
            moved = 1;
        }
    }
    return moved ? CORE_OK : CORE_IGNORED;
}
void battle_raid_started(CoreWorld *w) {
    CoreRaidResultView *v = &w->battle.saved.current;
    const Raid *r = &w->threat.raid;
    memset(v, 0, sizeof(*v));
    v->struct_size = sizeof(*v);
    v->raid_id = r->id;
    v->faction = r->type - 1;
    v->difficulty = w->difficulty;
    v->direction = r->direction;
    v->started_tick = r->started_tick;
    for (int i = 0; i < r->enemy_count; i++) {
        const Enemy *enemy = &r->enemies[i];
        if (enemy->summoner_id || enemy->type < 0 || enemy->type >= CORE_RAIDER_TYPES)
            continue;
        v->initial[enemy->type]++;
        v->initial_count++;
        int type = enemy->type;
        v->elite_count += type == 2 || type == 3 || type == 8 || type == 13 || type == 18 || type == 22 ||
                          type == 27;
    }
}
void battle_raid_finished(CoreWorld *w, int reason) {
    BattleSaved *s = &w->battle.saved;
    const Raid *r = &w->threat.raid;
    if (!r->id)
        return;
    if (s->current.raid_id != r->id)
        battle_raid_started(w);
    CoreRaidResultView *v = &s->current;
    if (v->settlement_seq)
        return;
    v->ended_tick = w->clock.tick;
    v->reason = reason;
    v->resident_deaths = r->fallen;
    int initial_killed = 0;
    for (int i = 0; i < r->enemy_count; i++) {
        const Enemy *e = &r->enemies[i];
        if (e->type < 0 || e->type >= CORE_RAIDER_TYPES)
            continue;
        if (e->state == CORE_ENEMY_KILLED) {
            v->killed++;
            if (e->summoner_id)
                v->summoned_killed[e->type]++;
            else {
                v->killed_types[e->type]++;
                initial_killed++;
            }
        } else {
            v->escaped++;
            v->escaped_types[e->type]++;
        }
    }
    Building *keep = world_keep(w);
    int survived = reason == CORE_RAID_NORMAL && keep && keep->hp > 0 &&
                   w->outcome != CORE_OUTCOME_LOST && !w->guide.active;
    v->full_clear = survived && v->initial_count > 0 && initial_killed == v->initial_count;
    if (survived)
        s->raids_survived++;
    if (v->full_clear) {
        s->raids_full_clear++;
        int gold = 10 + 3 * v->initial_count + 8 * v->elite_count;
        int mana = 1 + (w->difficulty == CORE_DIFF_HARSH) + (v->initial_count >= 10);
        v->bonus[CORE_RES_GOLD] = gold > 150 ? 150 : gold;
        v->bonus[CORE_RES_MANA] = mana > 3 ? 3 : mana;
        int before[CORE_RES_COUNT];
        memcpy(before, s->storage, sizeof(before));
        battle_loot(w, CORE_LOOT_RAID_BONUS, 0, r->id, w->keep_x * 1000 + 500,
                     w->keep_y * 1000 + 500, v->bonus, CORE_LEDGER_RAID, 0);
        for (int k = 0; k < CORE_RES_COUNT; k++)
            v->stored[k] += s->storage[k] - before[k];
    }
    v->settlement_seq = ++s->settlement_sequence;
    s->history[s->history_cursor] = *v;
    s->history_cursor = (s->history_cursor + 1) % CORE_RAID_HISTORY;
    events_push_raid(&w->events, CORE_EVT_RAID_RESULT_READY, r->id, reason, v->full_clear, 0);
}
CORE_API int32_t core_get_raid_result(const CoreWorld *w, int32_t raid_id, CoreRaidResultView *out,
                                      int32_t size) {
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    const CoreRaidResultView *found = NULL;
    for (int i = 0; i < CORE_RAID_HISTORY; i++) {
        const CoreRaidResultView *r = &w->battle.saved.history[i];
        if (r->raid_id && (r->raid_id == raid_id || (!raid_id && (!found || r->raid_id > found->raid_id))))
            found = r;
    }
    if (!found)
        return CORE_ERR_NOT_FOUND;
    *out = *found;
    return CORE_OK;
}
CORE_API int32_t core_acknowledge_raid_result(CoreWorld *w, int32_t raid_id) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    for (int i = 0; i < CORE_RAID_HISTORY; i++)
        if (w->battle.saved.history[i].raid_id == raid_id) {
            w->battle.saved.history[i].acknowledged = 1;
            if (w->battle.saved.current.raid_id == raid_id)
                w->battle.saved.current.acknowledged = 1;
            return CORE_OK;
        }
    return CORE_ERR_NOT_FOUND;
}
void battle_rank_ready(CoreWorld *w) {
    CoreExpansionRankView rank;
    if (core_expansion_rank(w, &rank) != CORE_OK)
        return;
    BattleSaved *s = &w->battle.saved;
    if (rank.ready && !s->rank_ready_previous && s->rank_ready_notice_day != exp_day(w)) {
        s->rank_ready_notice_day = exp_day(w);
        events_push_progress(&w->events, CORE_EVT_RANK_READY, rank.target, 0, 0, NULL);
    }
    s->rank_ready_previous = rank.ready;
}
