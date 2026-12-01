/* 최종 결전·일반 습격 결과·확정 전리품의 읽기 전용 경계. */
#ifndef CASTLE_BATTLE_H
#define CASTLE_BATTLE_H
#include "castle_core.h"
#ifdef __cplusplus
extern "C" {
#endif
#define CORE_RAIDER_TYPES 28
#define CORE_MAX_WYVERNS 8
#define CORE_RAID_HISTORY 8
#define CORE_BATTLE_SHOTS 128
#define CORE_DRAGON_ENTITY_ID 0x40000000
enum CoreDragonState { CORE_DRAGON_NOT_YET, CORE_DRAGON_ANNOUNCED, CORE_DRAGON_ACTIVE,
                       CORE_DRAGON_DEFEATED, CORE_DRAGON_FAILED };
enum CoreDragonAction { CORE_DRAGON_SHOCK, CORE_DRAGON_BREATH, CORE_DRAGON_STORM, CORE_DRAGON_FIREBALL };
enum CoreDragonAirState { CORE_DRAGON_FLY_FAST, CORE_DRAGON_FLY_SLOW, CORE_DRAGON_DESCENDING,
                          CORE_DRAGON_GROUNDED, CORE_DRAGON_ASCENDING };
enum CoreBattleSource { CORE_BATTLE_BUILDING = 1, CORE_BATTLE_RESIDENT = 2 };
enum CoreBattleTarget { CORE_BATTLE_DRAGON = 1, CORE_BATTLE_WYVERN = 2 };
enum CoreRaidEndReason { CORE_RAID_NORMAL, CORE_RAID_FORCED, CORE_RAID_DEFEAT };
enum CoreLootOrigin { CORE_LOOT_WILD = 1, CORE_LOOT_RAIDER, CORE_LOOT_RAID_BONUS,
                      CORE_LOOT_WYVERN, CORE_LOOT_DRAGON };
enum CoreBattleNoticeKind { CORE_BATTLE_NOTICE_WARNING = 1, CORE_BATTLE_NOTICE_SPAWN,
                            CORE_BATTLE_NOTICE_PHASE, CORE_BATTLE_NOTICE_DEFEATED,
                            CORE_BATTLE_NOTICE_PREPARATION, CORE_BATTLE_NOTICE_SPOTTED };
typedef struct CoreBattleNoticeView { int32_t struct_size, sequence, kind, value; } CoreBattleNoticeView;
typedef struct CoreDragonRaidView {
    int32_t struct_size, state, difficulty, warning_mask, spawn_direction, spawn_tick;
    int32_t hp, max_hp, x_milli, y_milli, phase, phase_mask, arrived;
    int32_t action, action_stage, windup_remaining_milli, action_serial, impact_serial, impact_action;
    int32_t roar_remaining_milli, wyvern_total, wyvern_alive, wyvern_pending, wyvern_limit, wyvern_total_limit;
    int32_t heart_owned, medal_owned, reward_committed, loot_created, win_keep_hp_pct;
    int32_t grace_until_tick, countdown_ticks, elapsed_milli, flight_remainder;
    int32_t air_state, has_been_spotted, speed_milli, deceleration_elapsed_milli;
    int32_t landing_x_milli, landing_y_milli, landing_from_x_milli, landing_from_y_milli;
    int32_t landing_elapsed_milli, landing_until_milli, next_landing_milli;
    int32_t landing_action_serial, animation_progress_milli, ground_attack_cooldowns[3];
    int32_t landings_total, landing_gate_preferred, ground_target_kind, ground_target_id;
    int32_t ground_action_remaining_milli, ground_action, ground_impact_serial, hover_elapsed_milli;
    int32_t movement_credit_lo, movement_credit_hi, ground_next_x, ground_next_y;
    int32_t preparation_notified, landing_started_milli;
    int32_t raid_balance_revision, return_x_milli, return_y_milli, medal_disqualified;
} CoreDragonRaidView;
typedef struct CoreDragonAttackGeometry {
    int32_t start_x_milli, start_y_milli, end_x_milli, end_y_milli;
    int32_t half_width_milli, fireball_radius_milli, keep_x_milli, keep_y_milli, hover_radius_milli;
} CoreDragonAttackGeometry;
CORE_API int32_t core_dragon_attack_geometry(const CoreWorld *world, CoreDragonAttackGeometry *out, int32_t out_size);
typedef struct CoreWyvernView {
    int32_t id, alive, hp, max_hp, x_milli, y_milli, facing, walk_milli;
    int32_t target_kind, target_id, next_x, next_y, route_revision, route_remaining_milli;
    int32_t cooldown_milli, sweep_cooldown_milli, attack_serial, attack_remaining_milli, killed, move_remainder;
} CoreWyvernView;
typedef struct CoreBattleShotView {
    int32_t id, source_kind, source_id, target_kind, target_id, damage;
    int32_t from_x_milli, from_y_milli, to_x_milli, to_y_milli, remaining_milli, duration_milli;
} CoreBattleShotView;
typedef struct CoreRaidResultView {
    int32_t struct_size, raid_id, faction, difficulty, direction, started_tick, ended_tick;
    int32_t reason, initial_count, elite_count, killed, escaped, full_clear;
    int32_t resident_damage, resident_deaths, building_damage, acknowledged, settlement_seq;
    int32_t initial[CORE_RAIDER_TYPES], killed_types[CORE_RAIDER_TYPES];
    int32_t summoned[CORE_RAIDER_TYPES], summoned_killed[CORE_RAIDER_TYPES], escaped_types[CORE_RAIDER_TYPES];
    int32_t loot[CORE_RES_COUNT], bonus[CORE_RES_COUNT], stored[CORE_RES_COUNT], stolen[CORE_RES_COUNT];
    int32_t type_loot[CORE_RAIDER_TYPES][CORE_RES_COUNT];
} CoreRaidResultView;
typedef struct CoreLootGrantedView {
    int32_t struct_size, sequence, x_milli, y_milli, origin, entity_id, raid_id;
    int32_t amounts[CORE_RES_COUNT], stored[CORE_RES_COUNT], heart;
} CoreLootGrantedView;
typedef struct CoreLootStorageView {
    int32_t struct_size, amounts[CORE_RES_COUNT], nominal[CORE_RES_COUNT], overflow[CORE_RES_COUNT], nominal_total;
} CoreLootStorageView;
typedef struct CorePersonCombatView { int32_t damage, range, cooldown_minutes; } CorePersonCombatView;
CORE_API int32_t core_person_combat(const CoreVillagerView *villager, int32_t workplace_type,
                                    CorePersonCombatView *out, int32_t out_size);
CORE_API int32_t core_get_dragon_raid(const CoreWorld *world, CoreDragonRaidView *out, int32_t out_size);
CORE_API int32_t core_copy_wyverns(const CoreWorld *world, CoreWyvernView *out, int32_t capacity,
                                   int32_t *written);
CORE_API int32_t core_copy_battle_shots(const CoreWorld *world, CoreBattleShotView *out, int32_t capacity,
                                        int32_t *written);
CORE_API int32_t core_battle_advance(CoreWorld *world, int32_t elapsed_milli_minutes);
CORE_API int32_t core_battle_attack(CoreWorld *world, int32_t source_kind, int32_t source_id,
                                    int32_t target_kind, int32_t target_id);
CORE_API int32_t core_building_can_hit_air(int32_t building_type);
CORE_API int32_t core_battle_dragon_targetable(const CoreWorld *world, int32_t source_kind, int32_t source_id);
CORE_API int32_t core_get_raid_result(const CoreWorld *world, int32_t raid_id, CoreRaidResultView *out,
                                      int32_t out_size);
CORE_API int32_t core_acknowledge_raid_result(CoreWorld *world, int32_t raid_id);
CORE_API int32_t core_get_loot_granted(const CoreWorld *world, int32_t sequence, CoreLootGrantedView *out,
                                       int32_t out_size);
CORE_API int32_t core_get_loot_storage(const CoreWorld *world, CoreLootStorageView *out, int32_t out_size);
CORE_API int32_t core_claim_loot_storage(CoreWorld *world);
CORE_API int32_t core_report_enemy_killed_at(CoreWorld *world, int32_t raid_id, int32_t enemy_id,
                                             int32_t x_milli, int32_t y_milli);
CORE_API int32_t core_get_achievement_visibility(const CoreWorld *world, int32_t id, int32_t *visible);
CORE_API int32_t core_get_battle_notice(const CoreWorld *world, CoreBattleNoticeView *out, int32_t out_size);
CORE_API int32_t core_acknowledge_battle_notice(CoreWorld *world, int32_t sequence);
#ifdef __cplusplus
}
#endif
#endif
