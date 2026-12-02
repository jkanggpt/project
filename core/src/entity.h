/*
 * entity.h — 주민(Villager)과 건물(Building)
 *
 * 관계 (SPEC §6.2)
 *   - 주민은 Stats(능력치)와 Needs(욕구) 구조체를 "포함"하고,
 *     자기 집(home)과 일터(workplace) 건물을 포인터로 "참조"합니다.
 *   - 건물은 일꾼(workers)과 거주민(residents)을 Villager* 동적 배열로 "참조"합니다.
 *   - 월드는 Villager* / Building* 포인터 배열을 가지고, realloc 으로 키웁니다.
 *     주민·건물은 하나씩 따로 할당하므로 배열이 옮겨져도 주민 자체는 옮겨지지 않습니다.
 *     그래서 건물이 들고 있는 Villager* 가 깨지지 않습니다.
 *   - 지울 때는 양쪽 연결을 모두 끊은 뒤 free 합니다.
 */
#ifndef CASTLE_ENTITY_H
#define CASTLE_ENTITY_H

#include <stdint.h> /* stdint.h의 선언을 이용함 */

#include "castle_core.h"

typedef struct CoreWorld World;
typedef struct Building Building; /* Building 구조체의 멤버 구성을 정의함 */
typedef struct Villager Villager;

typedef struct Stats {
    int32_t strength;  /* 힘 1..10 */
    int32_t intellect; /* 지능 */
    int32_t dexterity; /* 손재주 */
    int32_t vitality;  /* 체력 */
    int32_t agility;   /* 민첩 */
} Stats;

typedef struct Needs {
    int32_t hunger;  /* 0..100, 100 = 배부름 */
    int32_t rest;    /* 0..100 */
    int32_t safety;  /* 0..100 */
    int32_t housing; /* 0..100 */ /* housing 저장 공간을 선언함 */
} Needs;

struct Villager {
    int32_t id; /* 식별자(id) 저장 공간을 선언함 */
    char name[CORE_NAME_BYTES];
    int32_t age;
    Stats stats;         /* 포함 */
    Needs needs;         /* 포함 */
    int32_t traits[2];   /* 특성 번호, -1 = 없음 */
    int32_t mood;        /* 기본 규칙 0..100, 확장 사건 기분 −200..200 */
    int32_t health;      /* 0..100 */
    int32_t flags;       /* CORE_VF_* */
    Building *home;      /* 참조 (없으면 NULL) */
    Building *workplace; /* 참조 */

    /* 의도: C 그래픽 프런트엔드 이 이것을 보고 걷게 합니다 */
    int32_t state; /* CoreVillagerState */
    int32_t intent_rev;
    int32_t intent_flags; /* CORE_INTENT_* */ /* 행동의도 표식(intent_flags) 저장 공간을 선언함 */
    Building *target;     /* 목표 건물 (참조, 칸 목표면 NULL) */
    int32_t target_x;
    int32_t target_y;
    int32_t at_target; /* at 목표(at_target) 저장 공간을 선언함 */
    int32_t loc_x; /* 마지막으로 도착한 칸 */
    int32_t loc_y;

    /* 시간 기록 */
    int32_t state_ticks;    /* 지금 의도로 지낸 틱 */
    int32_t hold_ticks;     /* 길이 막혀 기다리는 남은 틱 */
    int32_t low_mood_ticks; /* 기분이 낮게 이어진 틱 */
    int32_t hunger_acc;     /* 배고픔 감소 누적 (×1000) */
    int32_t rest_acc;       /* 피로 누적 (×1000) */
    int32_t story_flags;    /* 이미 보낸 이야기 알림 (비트) */
    int32_t blocked_day;    /* 길 막힘 알림을 마지막으로 보낸 날 */
    int32_t sick_ticks;     /* 병이 저절로 낫기까지 남은 틱 (0 = 건강) */
    int32_t heal_ticks;     /* 치료소에서 치료받은 틱 */
    int32_t initial_stats[5], stat_xp[5], skill_minutes[12];
    int32_t contract_end_tick, personal_id, water, hygiene, culture_until, culture_bonus, visit_day;
    int32_t inside_building, current_x_milli, current_y_milli, meal_day; /* 실내건물(inside_building)·현재 가로좌표 천분단위(current_x_milli)·현재 세로좌표 천분단위(current_y_milli)·meal 일(meal_day) 저장 공간을 선언함 */
    int32_t expansion_loaded;
    int32_t water_building;
    int32_t refuge_revision; /* 대피소 개정번호(refuge_revision) 저장 공간을 선언함 */
    int32_t happiness, long_needs[3], need_sums[3], need_samples;
    int32_t incoming, leisure_days[4], hunger_ticks, hunger_event_day;
    int32_t injury_tick, critical, threat_raid, mood_cause, death_mood_day, death_mood_count; /* injury 틱(injury_tick)·critical·위협 습격(threat_raid)·기분 cause(mood_cause)·사망 기분 일(death_mood_day)·사망 기분 개수(death… 저장 공간을 선언함 */
    int32_t hub_id, hub_revision, hub_kind, hub_job, hub_day;
    int32_t sex, appearance, xp_work_minutes[12], work_day, work_day_minutes;
    int32_t mood_fraction_milli, healing_progress_milli, slow_until_tick; /* 기분 fraction 천분단위(mood_fraction_milli)·치료 진행 천분단위(healing_progress_milli)·slow until 틱(slow_until_tick) 저장 공간을 선언함 */
    int32_t shift_kind, shift_changed_day, shift_adapt_days, duty_minutes, duty_day;
    int32_t mission, mission_target, mission_waypoint, mission_next_tick;
    int32_t leisure_building, leisure_elapsed, leisure_duration, leisure_day, education_day; /* leisure 건물(leisure_building)·leisure 경과량(leisure_elapsed)·leisure 기간(leisure_duration)·leisure 일(leisure_day)… 저장 공간을 선언함 */
    int32_t walk_origin_x, walk_origin_y, walk_reward_day;
    int32_t mood_ticks[32], mood_counts[32], mood_day, mood_event_tick, mood_event_amount; /* mood_ticks[32]·mood_counts[32]·기분 일(mood_day)·기분 사건 틱(mood_event_tick)·기분 사건 수량(mood_event_amount) 저장 공간을 선언함 */
    int32_t mood_recent[32][3], mood_recent_cursor;
    int32_t mood_source_kind, mood_source_type;
    int32_t thirst_stage, hunger_stage, damage_kind, damage_source; /* 갈증 stage(thirst_stage)·배고픔 stage(hunger_stage)·피해량 종류(damage_kind)·피해량 원본(damage_source) 저장 공간을 선언함 */
    int32_t xp_pending[12][5]; /* 분야별 6시간 미정산 능력치 분자와 소수 잔여 */
    int32_t frontend_actor[20];
    int32_t battle_cooldown_milli;
    int32_t shift_sleep_day, mood_event_source; /* shift 수면 일(shift_sleep_day)·기분 사건 원본(mood_event_source) 저장 공간을 선언함 */
    int32_t departure_reason, departure_approved, departure_tick, boat_port_id, hunt_retreat_reason;
};

struct Building { /* Building 구조체의 멤버 구성을 정의함 */
    int32_t id;
    int32_t type; /* CoreBuildingType */
    int32_t x;    /* 왼쪽 위 칸 */
    int32_t y;
    int32_t w;
    int32_t h; /* 높이(h) 저장 공간을 선언함 */
    int32_t state; /* CoreBuildingState */
    int32_t hp;
    int32_t build_progress; /* build 진행(build_progress) 저장 공간을 선언함 */
    int32_t door_x; /* 문 앞 칸 */
    int32_t door_y;
    int32_t auto_assign;
    int32_t work_milli[2]; /* 생산 누적 (주 자원, 두 번째 자원) × 1000 */
    int32_t productivity; /* 지형에 따른 생산성 % (지도에서 다시 계산하므로 저장하지 않음) */
    int32_t flags; /* CORE_BF_* (난방 못 함 등) */
    int32_t rotation, completed_day, mode, mode_day, operating, blocked_reason; /* 회전방향(rotation)·completed 일(completed_day)·모드(mode)·모드 일(mode_day)·가동여부(operating)·막힘 사유(blocked_reason) 저장 공간을 선언함 */
    int32_t daily_work_milli, crop_labor_milli, crop_year, crop_drought, pending_harvest_milli,
        harvest_expiry;
    int32_t research_work_milli; /* 연구 작업 천분단위(research_work_milli) 저장 공간을 선언함 */
    int32_t processing_milli[CORE_RES_COUNT], hunts_milli, shots, visits_today;
    int32_t water_served;
    int32_t actual_work_milli, agriculture_work_milli, forestry_carry_milli; /* 실제값 작업 천분단위(actual_work_milli)·agriculture 작업 천분단위(agriculture_work_milli)·forestry carry 천분단위(forestry_carry… 저장 공간을 선언함 */
    int32_t crop_work_carry;
    int32_t service_credit_milli, service_carry, breeding_progress[7], feed_milli;
    int32_t expansion_loaded; /* 확장규칙 불러옴(expansion_loaded) 저장 공간을 선언함 */

    int32_t type_serial, logging_cursor, combat_guard_id;
    int32_t damage_kind, damage_source, damage_tick;
    int32_t frontend_tower[2]; /* frontend_tower[2] 저장 공간을 선언함 */
    int32_t battle_cooldown_milli;
    int32_t combat_until_tick;

    int32_t harvest_deferred_lo, harvest_deferred_hi; /* 수확 deferred lo(harvest_deferred_lo)·수확 deferred hi(harvest_deferred_hi) 저장 공간을 선언함 */
    int32_t annual_harvest_total, annual_harvest_released, annual_harvest_year, annual_harvest_day;
    int32_t forecast_meta[24][4];
    int32_t forecast_day, forecast_horizon, forecast_count, forecast_entries[24][4]; /* 예보 일(forecast_day)·예보 horizon(forecast_horizon)·예보 개수(forecast_count)·forecast_entries[24][4] 저장 공간을 선언함 */

    CoreBuildingProductionView production;

    Villager **workers; /* 일꾼 (id 순으로 정렬) */
    int32_t worker_count;
    int32_t worker_capacity;
    Villager **residents; /* 거주민 (id 순으로 정렬) */
    int32_t resident_count;
    int32_t resident_capacity; /* 거주민 용량(resident_capacity) 저장 공간을 선언함 */
};

/* 새 주민/건물을 할당해 월드 목록 끝에 붙입니다. 실패하면 NULL (월드는 그대로) */
Villager *entity_add_villager(World *world); /* entity_add_villager 함수의 인자·반환형을 선언함 */
Building *entity_add_building(World *world, int32_t type); /* entity_add_building: 월드 건물 목록에 새 건물을 등록함 */
/* 양쪽 연결을 모두 끊고 목록에서 빼고 해제합니다 */
void entity_remove_villager(World *world, Villager *villager); /* entity_remove_villager 함수의 인자·반환형을 선언함 */
void entity_remove_building(World *world, Building *building); /* entity_remove_building 함수의 인자·반환형을 선언함 */
/* 월드의 모든 주민·건물을 해제합니다 (world_destroy 에서) */
void entity_free_all(World *world); /* entity_free_all 함수의 인자·반환형을 선언함 */

Villager *entity_find_villager(const World *world, int32_t id); /* entity_find_villager: 식별자에 해당하는 주민을 찾음 */
Building *entity_find_building(const World *world, int32_t id); /* entity_find_building: 식별자에 해당하는 건물을 찾음 */

/* 주민을 건물의 일꾼/거주민으로 연결합니다 (양쪽 모두). CORE_OK, CORE_ERR_REJECTED(자리 없음), OOM */
int entity_link_worker(Building *building, Villager *villager, int32_t slots); /* entity_link_worker: 주민과 건물의 직원 연결을 양쪽에 반영함 */
int entity_link_resident(Building *building, Villager *villager, int32_t slots); /* entity_link_resident: 주민과 주거 건물의 입주 연결을 양쪽에 반영함 */
/* 연결을 끊습니다 (양쪽 모두). 연결이 없으면 아무 일도 하지 않음 */
void entity_unlink_worker(Villager *villager); /* entity_unlink_worker: 주민과 건물의 직원 연결을 해제함 */
void entity_unlink_resident(Villager *villager); /* entity_unlink_resident: 주민과 주거 건물의 입주 연결을 해제함 */

/* 건물의 (x, y) 칸이 발자국 안에 있으면 1 */
int entity_building_covers(const Building *building, int32_t x, int32_t y); /* entity_building_covers 함수의 인자·반환형을 선언함 */

#endif
