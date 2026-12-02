/* 최종 결전·일반 습격 결과·확정 전리품의 읽기 전용 경계. */
#ifndef CASTLE_BATTLE_H
#define CASTLE_BATTLE_H
#include "castle_core.h" /* castle_core.h의 선언을 이용함 */
#ifdef __cplusplus
extern "C" {
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
#define CORE_RAIDER_TYPES 28
#define CORE_MAX_WYVERNS 8
#define CORE_RAID_HISTORY 8 /* 코어 습격 history(CORE_RAID_HISTORY) 상수를 8로 정의함 */
#define CORE_BATTLE_SHOTS 128
#define CORE_DRAGON_ENTITY_ID 0x40000000
enum CoreDragonState { CORE_DRAGON_NOT_YET, CORE_DRAGON_ANNOUNCED, CORE_DRAGON_ACTIVE, /* CoreDragonState 열거형의 멤버 구성을 정의함 */
                       CORE_DRAGON_DEFEATED, CORE_DRAGON_FAILED };
enum CoreDragonAction { CORE_DRAGON_SHOCK, CORE_DRAGON_BREATH, CORE_DRAGON_STORM, CORE_DRAGON_FIREBALL };
enum CoreDragonAirState { CORE_DRAGON_FLY_FAST, CORE_DRAGON_FLY_SLOW, CORE_DRAGON_DESCENDING, /* CoreDragonAirState 열거형의 멤버 구성을 정의함 */
                          CORE_DRAGON_GROUNDED, CORE_DRAGON_ASCENDING };
enum CoreBattleSource { CORE_BATTLE_BUILDING = 1, CORE_BATTLE_RESIDENT = 2 };
enum CoreBattleTarget { CORE_BATTLE_DRAGON = 1, CORE_BATTLE_WYVERN = 2 }; /* CoreBattleTarget 열거형의 멤버 구성을 정의함 */
enum CoreRaidEndReason { CORE_RAID_NORMAL, CORE_RAID_FORCED, CORE_RAID_DEFEAT };
enum CoreLootOrigin { CORE_LOOT_WILD = 1, CORE_LOOT_RAIDER, CORE_LOOT_RAID_BONUS,
                      CORE_LOOT_WYVERN, CORE_LOOT_DRAGON }; /* CORE_LOOT_WYVERN, CORE_LOOT_DRAGON } 열거 항목을 정의함 */
enum CoreBattleNoticeKind { CORE_BATTLE_NOTICE_WARNING = 1, CORE_BATTLE_NOTICE_SPAWN,
                            CORE_BATTLE_NOTICE_PHASE, CORE_BATTLE_NOTICE_DEFEATED,
                            CORE_BATTLE_NOTICE_PREPARATION, CORE_BATTLE_NOTICE_SPOTTED }; /* CORE_BATTLE_NOTICE_PREPARATION, CORE_BATTLE_NOTICE_SPOTTED } 열거 항목을 정의함 */
typedef struct CoreBattleNoticeView { int32_t struct_size, sequence, kind, value; } CoreBattleNoticeView;
typedef struct CoreDragonRaidView {
    int32_t struct_size, state, difficulty, warning_mask, spawn_direction, spawn_tick; /* struct 크기(struct_size)·상태(state)·난이도(difficulty)·warning 마스크(warning_mask)·spawn 방향(spawn_direction)·spawn 틱(… 저장 공간을 선언함 */
    int32_t hp, max_hp, x_milli, y_milli, phase, phase_mask, arrived;
    int32_t action, action_stage, windup_remaining_milli, action_serial, impact_serial, impact_action;
    int32_t roar_remaining_milli, wyvern_total, wyvern_alive, wyvern_pending, wyvern_limit, wyvern_total_limit; /* roar 남은량 천분단위(roar_remaining_milli)·와이번 전체(wyvern_total)·와이번 생존여부(wyvern_alive)·와이번 대기항목(wyvern_pending)·와이번 … 저장 공간을 선언함 */
    int32_t heart_owned, medal_owned, reward_committed, loot_created, win_keep_hp_pct;
    int32_t grace_until_tick, countdown_ticks, elapsed_milli, flight_remainder;
    int32_t air_state, has_been_spotted, speed_milli, deceleration_elapsed_milli; /* 공중 상태(air_state)·has_been_spotted·속도 천분단위(speed_milli)·deceleration 경과량 천분단위(deceleration_elapsed_milli) 저장 공간을 선언함 */
    int32_t landing_x_milli, landing_y_milli, landing_from_x_milli, landing_from_y_milli;
    int32_t landing_elapsed_milli, landing_until_milli, next_landing_milli;
    int32_t landing_action_serial, animation_progress_milli, ground_attack_cooldowns[3]; /* 착지 action 일련번호(landing_action_serial)·애니메이션 진행 천분단위(animation_progress_milli)·ground_attack_cooldowns[3] 저장 공간을 선언함 */
    int32_t landings_total, landing_gate_preferred, ground_target_kind, ground_target_id;
    int32_t ground_action_remaining_milli, ground_action, ground_impact_serial, hover_elapsed_milli;
    int32_t movement_credit_lo, movement_credit_hi, ground_next_x, ground_next_y; /* movement_credit_lo·movement_credit_hi·지상 다음값 가로좌표(ground_next_x)·지상 다음값 세로좌표(ground_next_y) 저장 공간을 선언함 */
    int32_t preparation_notified, landing_started_milli;
    int32_t raid_balance_revision, return_x_milli, return_y_milli, medal_disqualified; /* 습격 밸런스 개정번호(raid_balance_revision)·return 가로좌표 천분단위(return_x_milli)·return 세로좌표 천분단위(return_y_milli)·medal_di… 저장 공간을 선언함 */
} CoreDragonRaidView;
typedef struct CoreDragonAttackGeometry {
    int32_t start_x_milli, start_y_milli, end_x_milli, end_y_milli; /* 시작 가로좌표 천분단위(start_x_milli)·시작 세로좌표 천분단위(start_y_milli)·종료 가로좌표 천분단위(end_x_milli)·종료 세로좌표 천분단위(end_y_milli) 저장 공간을 선언함 */
    int32_t half_width_milli, fireball_radius_milli, keep_x_milli, keep_y_milli, hover_radius_milli;
} CoreDragonAttackGeometry;
CORE_API int32_t core_dragon_attack_geometry(const CoreWorld *world, CoreDragonAttackGeometry *out, int32_t out_size); /* core_dragon_attack_geometry 함수의 인자·반환형을 선언함 */
typedef struct CoreWyvernView {
    int32_t id, alive, hp, max_hp, x_milli, y_milli, facing, walk_milli;
    int32_t target_kind, target_id, next_x, next_y, route_revision, route_remaining_milli; /* 목표 종류(target_kind)·목표식별자(target_id)·다음값 가로좌표(next_x)·다음값 세로좌표(next_y)·이동경로 개정번호(route_revision)·이동경로 남은량 천분단위… 저장 공간을 선언함 */
    int32_t cooldown_milli, sweep_cooldown_milli, attack_serial, attack_remaining_milli, killed, move_remainder;
} CoreWyvernView;
typedef struct CoreBattleShotView { /* CoreBattleShotView 구조체의 멤버 구성을 정의함 */
    int32_t id, source_kind, source_id, target_kind, target_id, damage;
    int32_t from_x_milli, from_y_milli, to_x_milli, to_y_milli, remaining_milli, duration_milli;
} CoreBattleShotView; /* core_dragon_attack_geometry 함수의 후속 인자·출력 버퍼 형식을 지정함 */
typedef struct CoreRaidResultView {
    int32_t struct_size, raid_id, faction, difficulty, direction, started_tick, ended_tick;
    int32_t reason, initial_count, elite_count, killed, escaped, full_clear; /* 사유(reason)·initial 개수(initial_count)·elite 개수(elite_count)·killed·escaped·전체 초기화(full_clear) 저장 공간을 선언함 */
    int32_t resident_damage, resident_deaths, building_damage, acknowledged, settlement_seq;
    int32_t initial[CORE_RAIDER_TYPES], killed_types[CORE_RAIDER_TYPES];
    int32_t summoned[CORE_RAIDER_TYPES], summoned_killed[CORE_RAIDER_TYPES], escaped_types[CORE_RAIDER_TYPES]; /* summoned[CORE_RAIDER_TYPES]·summoned_killed[CORE_RAIDER_TYPES]·escaped_types[CORE_RAIDER_TYPES] 저장 공간을 선언함 */
    int32_t loot[CORE_RES_COUNT], bonus[CORE_RES_COUNT], stored[CORE_RES_COUNT], stolen[CORE_RES_COUNT]; /* loot[CORE_RES_COUNT]·bonus[CORE_RES_COUNT]·stored[CORE_RES_COUNT]·stolen[CORE_RES_COUNT] 저장 공간을 선언함 */
    int32_t type_loot[CORE_RAIDER_TYPES][CORE_RES_COUNT];
} CoreRaidResultView;
typedef struct CoreLootGrantedView { /* CoreLootGrantedView 구조체의 멤버 구성을 정의함 */
    int32_t struct_size, sequence, x_milli, y_milli, origin, entity_id, raid_id;
    int32_t amounts[CORE_RES_COUNT], stored[CORE_RES_COUNT], heart; /* amounts[CORE_RES_COUNT]·stored[CORE_RES_COUNT]·heart 저장 공간을 선언함 */
} CoreLootGrantedView;
typedef struct CoreLootStorageView {
    int32_t struct_size, amounts[CORE_RES_COUNT], nominal[CORE_RES_COUNT], overflow[CORE_RES_COUNT], nominal_total; /* struct 크기(struct_size)·amounts[CORE_RES_COUNT]·nominal[CORE_RES_COUNT]·overflow[CORE_RES_COUNT]·기준길이 전체(nomin… 저장 공간을 선언함 */
} CoreLootStorageView;
typedef struct CorePersonCombatView { int32_t damage, range, cooldown_minutes; } CorePersonCombatView;
CORE_API int32_t core_person_combat(const CoreVillagerView *villager, int32_t workplace_type, /* 주민 교전 관련 처리를 수행함 */
                                    CorePersonCombatView *out, int32_t out_size);
CORE_API int32_t core_get_dragon_raid(const CoreWorld *world, CoreDragonRaidView *out, int32_t out_size); /* core_get_dragon_raid 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_copy_wyverns(const CoreWorld *world, CoreWyvernView *out, int32_t capacity, /* wyverns 처리를 복사함 */
                                   int32_t *written);
CORE_API int32_t core_copy_battle_shots(const CoreWorld *world, CoreBattleShotView *out, int32_t capacity, /* 전투 발사체목록 처리를 복사함 */
                                        int32_t *written); /* core_copy_battle_shots 함수의 후속 인자·출력 버퍼 형식을 지정함 */
CORE_API int32_t core_battle_advance(CoreWorld *world, int32_t elapsed_milli_minutes); /* core_battle_advance 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_battle_attack(CoreWorld *world, int32_t source_kind, int32_t source_id, /* 공격력 관련 처리를 수행함 */
                                    int32_t target_kind, int32_t target_id); /* 목표 종류(target_kind)·int32_t target_id) 저장 공간을 선언함 */
CORE_API int32_t core_building_can_hit_air(int32_t building_type); /* core_building_can_hit_air: 건물 종류의 대공 공격 가능 여부를 확인함 */
CORE_API int32_t core_battle_dragon_targetable(const CoreWorld *world, int32_t source_kind, int32_t source_id); /* core_battle_dragon_targetable: 현재 공중·지상 상태에서 드래곤을 공격할 수 있는지 확인함 */
CORE_API int32_t core_get_raid_result(const CoreWorld *world, int32_t raid_id, CoreRaidResultView *out, /* 습격 결과 처리를 조회함 */
                                      int32_t out_size);
CORE_API int32_t core_acknowledge_raid_result(CoreWorld *world, int32_t raid_id); /* core_acknowledge_raid_result 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_loot_granted(const CoreWorld *world, int32_t sequence, CoreLootGrantedView *out, /* 전리품 granted 처리를 조회함 */
                                       int32_t out_size);
CORE_API int32_t core_get_loot_storage(const CoreWorld *world, CoreLootStorageView *out, int32_t out_size); /* core_get_loot_storage 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_claim_loot_storage(CoreWorld *world); /* core_claim_loot_storage 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_report_enemy_killed_at(CoreWorld *world, int32_t raid_id, int32_t enemy_id, /* 보고서 적 killed at 관련 처리를 수행함 */
                                             int32_t x_milli, int32_t y_milli);
CORE_API int32_t core_get_achievement_visibility(const CoreWorld *world, int32_t id, int32_t *visible); /* core_get_achievement_visibility 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_battle_notice(const CoreWorld *world, CoreBattleNoticeView *out, int32_t out_size); /* core_get_battle_notice 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_acknowledge_battle_notice(CoreWorld *world, int32_t sequence); /* core_acknowledge_battle_notice 함수의 인자·반환형을 선언함 */
#ifdef __cplusplus /* __cplusplus 정의 여부로 중복 포함·환경 분기를 제어함 */
}
#endif
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
