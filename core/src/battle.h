/* 저장되는 결전·전리품과 저장하지 않는 일회 시각 통지를 구분합니다. */
#ifndef CASTLE_BATTLE_INTERNAL_H
#define CASTLE_BATTLE_INTERNAL_H
#include "castle_battle.h"
#include <stdio.h>

/* 이전 체공3.5칸과 강화 후9칸 사이의 거리입니다. 그림·경고는 공개 기하 조회를 따릅니다. */
#define DRAGON_HOVER_RADIUS_MILLI 6250
typedef struct BattleSaved {
    CoreDragonRaidView dragon;
    int32_t dragon_cooldowns[4], advance_credit_milli, next_shot_id;
    CoreWyvernView wyverns[CORE_MAX_WYVERNS];
    CoreBattleShotView shots[CORE_BATTLE_SHOTS];
    CoreRaidResultView current, history[CORE_RAID_HISTORY];
    int32_t history_cursor, settlement_sequence, loot_sequence, raids_survived, raids_full_clear, wyvern_kills;
    int32_t storage[CORE_RES_COUNT], storage_production[CORE_RES_COUNT];
    int32_t rank_ready_previous, rank_ready_notice_day, victory_recorded;
    CoreBattleNoticeView notices[16];
    int32_t notice_count, notice_ack_sequence;
    int32_t spawn_cursor, spawn_retry_milli;
    int32_t notice_ack_bits;
    int32_t air_damage[128][2]; /* 건물 ID, 누적 대공 피해 */
    int32_t simulation_pending_milli;
} BattleSaved;
typedef struct BattleState {
    BattleSaved saved;
    CoreLootGrantedView loot_events[128]; /* 재로드 시 재생하지 않습니다. */
    int32_t loaded_words;
    int32_t *ground_distances;
    int32_t ground_capacity;
} BattleState;
void battle_init(CoreWorld *world);
void battle_tick(CoreWorld *world);
int battle_debug_dragon(CoreWorld *world, int direction, int active);
int battle_suppresses_raids(const CoreWorld *world);
int battle_suppresses_events(const CoreWorld *world);
void battle_loot(CoreWorld *world, int origin, int entity_id, int raid_id, int x_milli, int y_milli,
                  const int amounts[CORE_RES_COUNT], int ledger, int heart);
void battle_raid_started(CoreWorld *world);
void battle_raid_finished(CoreWorld *world, int reason);
void battle_rank_ready(CoreWorld *world);
void battle_save(FILE *file, const CoreWorld *world);
int battle_load(CoreWorld *world, const char *key, const char *value);
int battle_validate(const CoreWorld *world);
uint64_t battle_hash(const CoreWorld *world, uint64_t hash);
void battle_wyverns_step(CoreWorld *world, int elapsed);
void battle_wyverns_spawn(CoreWorld *world);
void battle_damage_dragon(CoreWorld *world, int damage);
void battle_damage_wyvern(CoreWorld *world, int id, int damage);
void battle_damage_person(CoreWorld *world, int id, int damage, int source);
void battle_damage_building(CoreWorld *world, int id, int damage, int source);
void battle_notify(CoreWorld *world, int kind, int value);
void battle_dragon_motion(CoreWorld *world, int elapsed);
void battle_dragon_observe(CoreWorld *world);
void battle_dragon_record_damage(CoreWorld *world, int building_id, int damage);
#endif
