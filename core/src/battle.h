/* 저장되는 결전·전리품과 저장하지 않는 일회 시각 통지를 구분합니다. */
#ifndef CASTLE_BATTLE_INTERNAL_H
#define CASTLE_BATTLE_INTERNAL_H
#include "castle_battle.h" /* castle_battle.h의 선언을 이용함 */
#include <stdio.h>

/* 이전 체공3.5칸과 강화 후9칸 사이의 거리입니다. 그림·경고는 공개 기하 조회를 따릅니다. */
#define DRAGON_HOVER_RADIUS_MILLI 6250
typedef struct BattleSaved {
    CoreDragonRaidView dragon; /* 드래곤 상태(dragon) 저장 공간을 선언함 */
    int32_t dragon_cooldowns[4], advance_credit_milli, next_shot_id;
    CoreWyvernView wyverns[CORE_MAX_WYVERNS];
    CoreBattleShotView shots[CORE_BATTLE_SHOTS]; /* shots[CORE_BATTLE_SHOTS] 저장 공간을 선언함 */
    CoreRaidResultView current, history[CORE_RAID_HISTORY];
    int32_t history_cursor, settlement_sequence, loot_sequence, raids_survived, raids_full_clear, wyvern_kills;
    int32_t storage[CORE_RES_COUNT], storage_production[CORE_RES_COUNT]; /* storage[CORE_RES_COUNT]·storage_production[CORE_RES_COUNT] 저장 공간을 선언함 */
    int32_t rank_ready_previous, rank_ready_notice_day, victory_recorded;
    CoreBattleNoticeView notices[16];
    int32_t notice_count, notice_ack_sequence; /* 알림 개수(notice_count)·알림 ack sequence(notice_ack_sequence) 저장 공간을 선언함 */
    int32_t spawn_cursor, spawn_retry_milli;
    int32_t notice_ack_bits;
    int32_t air_damage[128][2]; /* 건물 ID, 누적 대공 피해 */
    int32_t simulation_pending_milli;
} BattleSaved;
typedef struct BattleState { /* BattleState 구조체의 멤버 구성을 정의함 */
    BattleSaved saved;
    CoreLootGrantedView loot_events[128]; /* 재로드 시 재생하지 않습니다. */
    int32_t loaded_words;
    int32_t *ground_distances;
    int32_t ground_capacity; /* 지상 용량(ground_capacity) 저장 공간을 선언함 */
} BattleState;
void battle_init(CoreWorld *world); /* battle_init 함수의 인자·반환형을 선언함 */
void battle_tick(CoreWorld *world); /* battle_tick: 고룡·와이번·전투 효과의 실제 시간을 진행함 */
int battle_debug_dragon(CoreWorld *world, int direction, int active); /* battle_debug_dragon 함수의 인자·반환형을 선언함 */
int battle_suppresses_raids(const CoreWorld *world); /* battle_suppresses_raids 함수의 인자·반환형을 선언함 */
int battle_suppresses_events(const CoreWorld *world); /* battle_suppresses_events 함수의 인자·반환형을 선언함 */
void battle_loot(CoreWorld *world, int origin, int entity_id, int raid_id, int x_milli, int y_milli, /* 전리품 관련 처리를 수행함 */
                  const int amounts[CORE_RES_COUNT], int ledger, int heart);
void battle_raid_started(CoreWorld *world); /* battle_raid_started 함수의 인자·반환형을 선언함 */
void battle_raid_finished(CoreWorld *world, int reason); /* battle_raid_finished 함수의 인자·반환형을 선언함 */
void battle_rank_ready(CoreWorld *world); /* battle_rank_ready 함수의 인자·반환형을 선언함 */
void battle_save(FILE *file, const CoreWorld *world); /* battle_save 함수의 인자·반환형을 선언함 */
int battle_load(CoreWorld *world, const char *key, const char *value); /* battle_load 함수의 인자·반환형을 선언함 */
int battle_validate(const CoreWorld *world); /* battle_validate 함수의 인자·반환형을 선언함 */
uint64_t battle_hash(const CoreWorld *world, uint64_t hash); /* battle_hash 함수의 인자·반환형을 선언함 */
void battle_wyverns_step(CoreWorld *world, int elapsed); /* battle_wyverns_step 함수의 인자·반환형을 선언함 */
void battle_wyverns_spawn(CoreWorld *world); /* battle_wyverns_spawn 함수의 인자·반환형을 선언함 */
void battle_damage_dragon(CoreWorld *world, int damage); /* battle_damage_dragon: 드래곤 피해와 페이즈·토벌 상태를 갱신함 */
void battle_damage_wyvern(CoreWorld *world, int id, int damage); /* battle_damage_wyvern 함수의 인자·반환형을 선언함 */
void battle_damage_person(CoreWorld *world, int id, int damage, int source); /* battle_damage_person 함수의 인자·반환형을 선언함 */
void battle_damage_building(CoreWorld *world, int id, int damage, int source); /* battle_damage_building 함수의 인자·반환형을 선언함 */
void battle_notify(CoreWorld *world, int kind, int value); /* battle_notify 함수의 인자·반환형을 선언함 */
void battle_dragon_motion(CoreWorld *world, int elapsed); /* battle_dragon_motion 함수의 인자·반환형을 선언함 */
void battle_dragon_observe(CoreWorld *world); /* battle_dragon_observe 함수의 인자·반환형을 선언함 */
void battle_dragon_record_damage(CoreWorld *world, int building_id, int damage); /* battle_dragon_record_damage 함수의 인자·반환형을 선언함 */
#endif
