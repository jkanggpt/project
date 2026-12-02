/* 결전과 정산 기록의 현재 스키마 전용 직렬화. 포인터·시각 효과는 저장하지 않습니다. */
#include "expansion.h"
#include "mem.h"
#include <errno.h> /* errno.h의 선언을 이용함 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
#define DRAGON_V16_BYTES offsetof(CoreDragonRaidView, air_state)
#define DRAGON_V17_BYTES offsetof(CoreDragonRaidView, raid_balance_revision)
#define DRAGON_V18_BYTES (sizeof(CoreDragonRaidView)-DRAGON_V17_BYTES) /* 드래곤 v18 바이트(DRAGON_V18_BYTES) 상수를 (sizeof(CoreDragonRaidView)-DRAGON_V17_BYTES)로 정의함 */
#define DRAGON_NEW_BYTES (sizeof(CoreDragonRaidView)-DRAGON_V16_BYTES)
#define BATTLE_V16_WORDS ((int)((offsetof(BattleSaved, notice_ack_bits)-DRAGON_NEW_BYTES)/4))
#define BATTLE_V17_WORDS ((int)((sizeof(BattleSaved)-DRAGON_V18_BYTES)/4)) /* 전투 v17 words(BATTLE_V17_WORDS) 상수를 ((int)((sizeof(BattleSaved)-DRAGON_V18_BYTES)/4…로 정의함 */
#define BATTLE_WORDS ((int)(sizeof(BattleSaved) / sizeof(int32_t)))
_Static_assert(sizeof(BattleSaved) % sizeof(int32_t) == 0, "battle state must contain integer words");

void battle_init(CoreWorld *w) { /* 초기화 관련 처리를 수행함 */
    mem_free(w->battle.ground_distances);
    memset(&w->battle, 0, sizeof(w->battle));
    w->battle.loaded_words = -1; /* w->battle.loaded_words: -1 저장 */
    BattleSaved *s = &w->battle.saved;
    s->next_shot_id = 1;
    s->dragon.struct_size = sizeof(s->dragon); /* s->dragon.struct_size: sizeof(s->dragon) 저장 */
    s->dragon.difficulty = w->difficulty;
    s->dragon.spawn_direction = -1;
    s->dragon.speed_milli = 2400; /* s->dragon.speed_milli: 2400 저장 */
    s->dragon.raid_balance_revision=2;
}
void battle_save(FILE *file, const CoreWorld *w) { /* 저장 관련 처리를 수행함 */
    const unsigned char *bytes = (const unsigned char *)&w->battle.saved;
    fputs("[battle]\n", file);
    for (int base = 0; base < BATTLE_WORDS; base += 256) { /* int base = 0부터 base < BATTLE_WORDS 동안 반복함 */
        fprintf(file, "chunk=%d", base);
        for (int i = base; i < base + 256 && i < BATTLE_WORDS; i++) {
            int32_t value; /* 값(value) 저장 공간을 선언함 */
            memcpy(&value, bytes + (size_t)i * sizeof(value), sizeof(value));
            fprintf(file, ",%d", value); /* 지정 스트림에 서식 문자열을 기록함 */
        }
        fputc('\n', file); /* 문자 하나를 파일 스트림에 기록함 */
    }
}
static int number(const char **cursor, int32_t *out) { /* number: 텍스트 필드를 정수로 읽음 */
    const char *p = *cursor;
    if (!(*p == '-' || (*p >= '0' && *p <= '9')))
        return 0; /* 0 반환 */
    errno = 0;
    char *end;
    long long value = strtoll(p, &end, 10); /* long long value: strtoll 반환값 저장 */
    if (errno || end == p || value < INT32_MIN || value > INT32_MAX)
        return 0;
    *cursor = end; /* 커서(cursor): 끝점(end) 저장 */
    *out = (int32_t)value;
    return 1; /* 1 반환 */
}
int battle_load(CoreWorld *w, const char *key, const char *value) { /* 불러오기 관련 처리를 수행함 */
    if (strcmp(key, "chunk")) /* strcmp(key, "chunk") 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    int expected = w->battle.loaded_words < 0 ? 0 : w->battle.loaded_words;
    int words=w->load_version==16?BATTLE_V16_WORDS:w->load_version==17?BATTLE_V17_WORDS:BATTLE_WORDS; /* words: 초기값으로 w->load_version==16?BATTLE_V16_WORDS:w->load_version==17?BATTLE_V17_WORDS… 이용 */
    int32_t offset;
    const char *cursor = value;
    if (!number(&cursor, &offset) || offset != expected || offset >= words) /* !number(&cursor, &offset) || offset != expected || offset >= words 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    unsigned char *bytes = (unsigned char *)&w->battle.saved;
    int end = offset + 256 < words ? offset + 256 : words; /* 끝점(end): 초기값으로 offset + 256 < words ? offset + 256 : words 이용 */
    for (int i = offset; i < end; i++) {
        int32_t n;
        if (*cursor++ != ',' || !number(&cursor, &n)) /* *cursor++ != ',' || !number(&cursor, &n) 조건에 따라 분기함 */
            return CORE_ERR_FORMAT;
        size_t target=(size_t)i*4;
        if(w->load_version==16 && target>=DRAGON_V16_BYTES)target+=DRAGON_NEW_BYTES; /* w->load_version==16 && target>=DRAGON_V16_BYTES 조건에 따라 분기함 */
        else if(w->load_version==17 && target>=DRAGON_V17_BYTES)target+=DRAGON_V18_BYTES;
        memcpy(bytes + target, &n, sizeof(n)); /* n 내용을 bytes + target로 복사함 */
    }
    if (*cursor)
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    w->battle.loaded_words = end;
    if(w->load_version==16 && end==words) {
        CoreDragonRaidView *d=&w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
        if(d->struct_size!=DRAGON_V16_BYTES)return CORE_ERR_FORMAT;
        d->struct_size=sizeof(*d);
        d->preparation_notified=w->clock.tick>=222*144; /* d의 preparation_notified: w->clock.tick>=222*144 저장 */
        d->has_been_spotted=d->state>=CORE_DRAGON_ACTIVE;
        d->air_state=d->has_been_spotted?CORE_DRAGON_FLY_SLOW:CORE_DRAGON_FLY_FAST;
        d->speed_milli=d->has_been_spotted?450:2400; /* d의 속도 천분단위(speed_milli): d->has_been_spotted?450:2400 저장 */
        d->deceleration_elapsed_milli=d->has_been_spotted?20000:0;
        if(d->arrived)d->next_landing_milli=(int[]){90000,130000,180000}[exp_clamp(d->phase-1,0,2)];
        if(w->battle.saved.notice_count<0 || w->battle.saved.notice_count>16 || /* w->battle.saved.notice_count<0 || w->battle.saved.notice_count>16 || 조건에 따라 분기함 */
           w->battle.saved.notice_ack_sequence<0 || w->battle.saved.notice_ack_sequence>w->battle.saved.notice_count)
            return CORE_ERR_FORMAT;
        w->battle.saved.notice_ack_bits=(1 << w->battle.saved.notice_ack_sequence)-1; /* w->battle.saved.notice_ack_bits: (1 << w->battle.saved.notice_ack_sequence)-1 저장 */
        d->raid_balance_revision=1;
        w->battle.loaded_words=BATTLE_WORDS; /* w->battle.loaded_words: 전투 words(BATTLE_WORDS) 저장 */
    }
    if(w->load_version==17 && end==words) {
        CoreDragonRaidView *d=&w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
        if(d->struct_size!=DRAGON_V17_BYTES)return CORE_ERR_FORMAT;
        d->struct_size=sizeof(*d);
        d->raid_balance_revision=1; /* d의 습격 밸런스 개정번호(raid_balance_revision): 1 저장 */
        w->battle.loaded_words=BATTLE_WORDS;
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
uint64_t battle_hash(const CoreWorld *w, uint64_t hash) { /* 해시 관련 처리를 수행함 */
    const unsigned char *bytes = (const unsigned char *)&w->battle.saved; /* 바이트수(bytes): 초기값으로 (const unsigned char *)&w->battle.saved 이용 */
    for (int i = 0; i < BATTLE_WORDS; i++) {
        int32_t value;
        memcpy(&value, bytes + (size_t)i * sizeof(value), sizeof(value)); /* bytes + (size_t)i * sizeof(value) 내용을 값(value)로 복사함 */
        uint64_t bits = (uint32_t)value;
        for (int b = 0; b < 8; b++) {
            hash ^= (unsigned char)(bits >> (b * 8)); /* 해시(hash): (unsigned char)(bits >> (b * 8)) 비트를 반전함 */
            hash *= UINT64_C(1099511628211); /* 해시(hash): UINT64_C 반환값 곱함 */
        }
    }
    return hash; /* 해시(hash) 반환 */
}
int battle_validate(const CoreWorld *w) { /* 검증 관련 처리를 수행함 */
    const BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    const CoreDragonRaidView *d = &s->dragon;
    int difficulty = exp_clamp(w->difficulty, 0, 2);
    int bad = w->battle.loaded_words >= 0 && w->battle.loaded_words != BATTLE_WORDS; /* bad: 초기값으로 w->battle.loaded_words >= 0 && w->battle.loaded_words != BATTLE_WORDS 이용 */
    bad += d->struct_size != sizeof(*d) || d->state < 0 || d->state > CORE_DRAGON_FAILED ||
           d->difficulty != w->difficulty || d->warning_mask < 0 || d->warning_mask > 63 ||
           d->spawn_direction < -1 || d->spawn_direction > 3 || d->hp < 0 || d->hp > d->max_hp || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           d->phase < 0 || d->phase > 3 || d->phase_mask < 0 || d->phase_mask > 3 ||
           d->action < 0 || d->action > 3 || d->action_stage < 0 || d->action_stage > 3 ||
           d->windup_remaining_milli < 0 || d->windup_remaining_milli > 40000 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           d->roar_remaining_milli < 0 || d->roar_remaining_milli > 30000 ||
           d->win_keep_hp_pct < 0 || d->win_keep_hp_pct > 100;
    if (d->state >= CORE_DRAGON_ACTIVE) { /* d->state >= CORE_DRAGON_ACTIVE 조건에 따라 분기함 */
        bad += d->max_hp != (d->raid_balance_revision>=2?(int[]){5000,7200,10000}[difficulty]:(int[]){2500, 3600, 5000}[difficulty]) || d->spawn_direction < 0 ||
               d->spawn_tick <= 0 || d->phase < 1 || d->x_milli < 0 || d->y_milli < 0 ||
               d->x_milli >= w->grid.width * 1000 || d->y_milli >= w->grid.height * 1000; /* if의 조건식에 d->x_milli >= w->grid.width * 1000 || d->y_milli >= w->grid.height * 1000 항목을 결합함 */
    }
    bad += d->raid_balance_revision<1 || d->raid_balance_revision>2 || d->medal_disqualified<0 || d->medal_disqualified>1;
    bad += d->heart_owned < 0 || d->heart_owned > 1 || d->medal_owned < 0 || d->medal_owned > 1 || /* bad: d->heart_owned < 0 || d->heart_owned > 1 || d->medal_owned < 0 || d->meda… 더함 */
           d->reward_committed < 0 || d->reward_committed > 1 || d->loot_created < 0 || d->loot_created > 1;
    if (d->state == CORE_DRAGON_DEFEATED)
        bad += d->hp != 0 || !d->heart_owned || !d->reward_committed || !d->loot_created || !d->medal_owned; /* bad: d->hp != 0 || !d->heart_owned || !d->reward_committed || !d->loot_created… 더함 */
    else
        bad += d->heart_owned || d->reward_committed || d->loot_created || d->medal_owned;
    bad += d->arrived < 0 || d->arrived > 1 || d->elapsed_milli < 0 || d->flight_remainder < 0 || d->flight_remainder >= 10000; /* bad: d->arrived < 0 || d->arrived > 1 || d->elapsed_milli < 0 || d->flight_rem… 더함 */
    if(d->state==CORE_DRAGON_ACTIVE) bad += d->hp<=0 || d->wyvern_limit!=(1<<difficulty) || d->wyvern_total_limit!=2*(1<<difficulty);
    bad += s->spawn_cursor<0 || s->spawn_cursor>=361+2*w->grid.width+2*w->grid.height-4 || s->spawn_retry_milli<0 || s->spawn_retry_milli>10000;
    bad += d->air_state < 0 || d->air_state > CORE_DRAGON_ASCENDING || /* bad: d->air_state < 0 || d->air_state > CORE_DRAGON_ASCENDING || 더함 */
           d->has_been_spotted < 0 || d->has_been_spotted > 1 ||
           d->speed_milli < 450 || d->speed_milli > 2400 ||
           d->deceleration_elapsed_milli < 0 || d->deceleration_elapsed_milli > 20000 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           d->landing_elapsed_milli < 0 || d->next_landing_milli < 0;
    bad += d->landing_until_milli < 0 || d->landing_until_milli > 80000 ||
           d->next_landing_milli > 760000 || d->landings_total < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           d->landing_gate_preferred < 0 || d->landing_gate_preferred > 1 ||
           d->ground_action < 0 || d->ground_action > 2 || d->ground_action_remaining_milli < 0 ||
           d->ground_action_remaining_milli > 10000 || d->hover_elapsed_milli < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           d->preparation_notified < 0 || d->preparation_notified > 1;
    for(int i=0;i<3;i++)bad += d->ground_attack_cooldowns[i]<0 || d->ground_attack_cooldowns[i]>45000;
    if(s->notice_count>=0 && s->notice_count<=16) /* s->notice_count>=0 && s->notice_count<=16 조건에 따라 분기함 */
        bad += s->notice_ack_bits<0 || (unsigned)s->notice_ack_bits >= (1u<<s->notice_count);
    int alive = 0;
    for (int i = 0; i < CORE_MAX_WYVERNS; i++) { /* int i = 0부터 i < CORE_MAX_WYVERNS 동안 반복함 */
        const CoreWyvernView *v = &s->wyverns[i];
        bad += v->alive < 0 || v->alive > 1 || v->hp < 0 || v->hp > v->max_hp ||
               v->cooldown_milli < 0 || v->sweep_cooldown_milli < 0 || v->attack_remaining_milli < 0; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        alive += v->alive;
        if (v->id) {
            bad += v->id != 0x40000001 + i || v->max_hp != (int[]){160, 220, 300}[difficulty] || /* bad: v->id != 0x40000001 + i || v->max_hp != (int[]){160, 220, 300}[difficulty… 더함 */
                   v->x_milli < 0 || v->y_milli < 0 || v->x_milli >= w->grid.width * 1000 ||
                   v->y_milli >= w->grid.height * 1000 || (v->alive && !v->hp); /* if의 조건식에 v->y_milli >= w->grid.height * 1000 || (v->alive && !v->hp) 항목을 결합함 */
        }
    }
    bad += alive != d->wyvern_alive || d->wyvern_pending < 0 || d->wyvern_total < 0 || /* bad: alive != d->wyvern_alive || d->wyvern_pending < 0 || d->wyvern_total < 0 … 더함 */
           d->wyvern_total > 8 || d->wyvern_limit < 0 || d->wyvern_limit > 4 || d->wyvern_total_limit < 0 || d->wyvern_total_limit > 8 ||
           d->wyvern_total > d->wyvern_total_limit || d->wyvern_alive > d->wyvern_limit ||
           d->wyvern_pending + d->wyvern_total > d->wyvern_total_limit; /* d->wyvern_pending + d->wyvern_total > d->wyvern_total_limit 식의 인자·연산을 이어 구성함 */
    bad += s->history_cursor < 0 || s->history_cursor >= CORE_RAID_HISTORY || /* bad: s->history_cursor < 0 || s->history_cursor >= CORE_RAID_HISTORY || 더함 */
           s->settlement_sequence < 0 || s->loot_sequence < 0 || s->next_shot_id < 1 ||
           s->advance_credit_milli < 0 || s->advance_credit_milli > 12000 ||
           s->simulation_pending_milli < 0 || s->simulation_pending_milli >= 1000 || /* s->simulation_pending_milli < 0 || s->simulation_pending_milli >= 1000 || 식의 인자·연산을 이어 구성함 */
           s->raids_survived < 0 || s->raids_full_clear < 0 || s->raids_full_clear > s->raids_survived ||
           s->wyvern_kills < 0 || s->wyvern_kills > 8;
    for (int r = 0; r < CORE_RES_COUNT; r++) /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        bad += s->storage[r] < 0 || s->storage_production[r]<0 || s->storage_production[r]>s->storage[r];
    bad += s->notice_count < 0 || s->notice_count > 16 || s->notice_ack_sequence < 0 ||
           s->notice_ack_sequence > s->notice_count; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    for (int i = 0; i < s->notice_count && i < 16; i++)
        bad += s->notices[i].struct_size != sizeof(CoreBattleNoticeView) || s->notices[i].sequence != i + 1 ||
               s->notices[i].kind < 1 || s->notices[i].kind > CORE_BATTLE_NOTICE_SPOTTED; /* for의 조건식에 s->notices[i].kind < 1 || s->notices[i].kind > CORE_BATTLE_NOTICE_SPOTTED 항목을 결합함 */
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++) {
        const CoreBattleShotView *p = &s->shots[i];
        if (!p->id) continue; /* !p->id이면 이번 항목을 건너뜀 */
        bad += p->id < 1 || p->id >= s->next_shot_id || p->damage < 1 || p->damage > 10000 ||
               p->duration_milli < 1 || p->duration_milli > 10000 || p->remaining_milli < 1 ||
               p->remaining_milli > p->duration_milli || p->source_kind < 1 || p->source_kind > 2 || /* if의 조건식에 p->remaining_milli > p->duration_milli || p->source_kind < 1 || p->source_… 항목을 결합함 */
               p->target_kind < 1 || p->target_kind > 2 || p->from_x_milli < 0 || p->from_y_milli < 0 ||
               p->from_x_milli >= w->grid.width * 1000 || p->from_y_milli >= w->grid.height * 1000 ||
               p->to_x_milli < 0 || p->to_y_milli < 0 || p->to_x_milli >= w->grid.width * 1000 || /* if의 조건식에 p->to_x_milli < 0 || p->to_y_milli < 0 || p->to_x_milli >= w->grid.width *… 항목을 결합함 */
               p->to_y_milli >= w->grid.height * 1000;
    }
    for (int i = 0; i < CORE_RAID_HISTORY; i++) { /* int i = 0부터 i < CORE_RAID_HISTORY 동안 반복함 */
        const CoreRaidResultView *r = &s->history[i];
        if (!r->raid_id)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        bad += r->struct_size != sizeof(*r) || r->reason < 0 || r->reason > CORE_RAID_DEFEAT ||
               r->initial_count < 0 || r->initial_count > 10000 || r->killed < 0 || r->escaped < 0 ||
               r->settlement_seq <= 0 || r->settlement_seq > s->settlement_sequence || /* if의 조건식에 r->settlement_seq <= 0 || r->settlement_seq > s->settlement_sequence || 항목을 결합함 */
               r->acknowledged < 0 || r->acknowledged > 1 || r->full_clear < 0 || r->full_clear > 1;
        for (int q = 0; q < CORE_RES_COUNT; q++)
            bad += r->loot[q] < 0 || r->bonus[q] < 0 || r->stored[q] < 0 || r->stolen[q] < 0; /* bad: r->loot[q] < 0 || r->bonus[q] < 0 || r->stored[q] < 0 || r->stolen[q] < 0 더함 */
    }
    return bad; /* bad 반환 */
}
