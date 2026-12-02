/* castle_expansion.h — 현재 게임의 평면 뷰와 명령 */
#ifndef CASTLE_EXPANSION_API_H
#define CASTLE_EXPANSION_API_H
#include "castle_core.h" /* castle_core.h의 선언을 이용함 */

#ifdef __cplusplus
extern "C" {
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

#define CORE_RULES_EXPANSION 1
#define CORE_EXP_SKILLS 12
#define CORE_EXP_STATS 5 /* 코어 exp 능력치목록(CORE_EXP_STATS) 상수를 5로 정의함 */
#define CORE_EXP_STAT_LIMIT 10
#define CORE_EXP_STAT_GAIN_LIMIT 3
#define CORE_EXP_WORKDAY_MINUTES 540 /* 코어 exp 근무일 게임분(CORE_EXP_WORKDAY_MINUTES) 상수를 540로 정의함 */
#define CORE_EXP_ANIMALS 40
#define CORE_EXP_MAX_ANIMALS 512
#define CORE_EXP_MAX_CANDIDATES 15 /* 코어 exp 최댓값 이주후보목록(CORE_EXP_MAX_CANDIDATES) 상수를 15로 정의함 */
#define CORE_EXP_OUTDOOR 1
#define CORE_EXP_PLOT 2
#define CORE_EXP_ROAD 4 /* 코어 exp 도로(CORE_EXP_ROAD) 상수를 4로 정의함 */
#define CORE_EXP_WALL 8
#define CORE_EXP_GATE 16

typedef struct CoreExpansionBuildingInfo { /* CoreExpansionBuildingInfo 구조체의 멤버 구성을 정의함 */
    int32_t type, w, h, rank, workers, residents, build_hours, upkeep, flags, job_field, category;
    int32_t radius, sight, attack, range, cooldown, hp, annual_yield, heating_milli, housing_mood; /* 반경(radius)·시야(sight)·공격력(attack)·사거리(range)·재사용대기시간(cooldown)·체력(hp)·연간생산량(annual_yield)·난방소모천분값(heating_mill… 저장 공간을 선언함 */
    int32_t cost[CORE_RES_COUNT], input_milli[CORE_RES_COUNT], output_milli[CORE_RES_COUNT], fuel_milli,
        research_milli;
    char key[CORE_KEY_BYTES], name[CORE_NAME_BYTES], description[256]; /* key[CORE_KEY_BYTES]·name[CORE_NAME_BYTES]·description[256] 저장 공간을 선언함 */
} CoreExpansionBuildingInfo;
typedef struct CoreExpansionTileView {
    int32_t biome, tree_kind, tree_age, tree_logs_milli, tree_used_milli, regrow_milli; /* 바이옴(biome)·나무 종류(tree_kind)·나무 age(tree_age)·나무 원목 천분단위(tree_logs_milli)·나무 사용량 천분단위(tree_used_milli)·regrow … 저장 공간을 선언함 */
    int32_t ore_kind, ore_milli, water_id, explored;
    int32_t stone_milli, rock_variant;
    int32_t clay_milli, clay_initial_milli, clay_shore_percent; /* 점토 천분단위(clay_milli)·점토 initial 천분단위(clay_initial_milli)·점토 물가 백분율(clay_shore_percent) 저장 공간을 선언함 */
} CoreExpansionTileView;
typedef struct CoreAnimalView {
    int32_t id, kind, x_milli, y_milli, hp, age, owner, breed_day, starve_days, alive; /* 식별자(id)·종류(kind)·가로좌표천분값(x_milli)·세로좌표천분값(y_milli)·체력(hp)·age·owner·breed 일(breed_day)·starve 일수(starve_days)… 저장 공간을 선언함 */
    int32_t region, attack_tick, target_id, retaliate_id, move_acc, attack_remaining_milli;
    int32_t threat_until_tick, attack_cooldown_milli;
    int32_t attacker_kind, attacker_id, retaliation_until, phantom_slot; /* attacker 종류(attacker_kind)·attacker 식별자(attacker_id)·retaliation_until·phantom 슬롯(phantom_slot) 저장 공간을 선언함 */
    int32_t last_land_biome;
    CoreBuildingProductionView production;
    int32_t production_owner; /* 생산 owner(production_owner) 저장 공간을 선언함 */
} CoreAnimalView;

enum CoreBiome {
    CORE_BIOME_GRASS, /* CORE_BIOME_GRASS 열거 항목을 정의함 */
    CORE_BIOME_FOREST,
    CORE_BIOME_TAIGA,
    CORE_BIOME_MOUNTAIN, /* CORE_BIOME_MOUNTAIN 열거 항목을 정의함 */
    CORE_BIOME_WETLAND,
    CORE_BIOME_SNOW,
    CORE_BIOME_DESERT, /* CORE_BIOME_DESERT 열거 항목을 정의함 */
    CORE_BIOME_LAKE,
    CORE_BIOME_SWAMP,
    CORE_BIOME_SAVANNA, /* CORE_BIOME_SAVANNA 열거 항목을 정의함 */
    CORE_BIOME_COUNT
};
typedef struct CoreAnimalInfo { /* CoreAnimalInfo 구조체의 멤버 구성을 정의함 */
    int32_t hp, attack, food, leather, biomass, speed_milli, swim_milli, behavior;
    int32_t width_milli, height_milli, livestock;
    int32_t attack_minutes, attack_range, mana_drop; /* 공격력 게임분(attack_minutes)·공격사거리(attack_range)·마정석 drop(mana_drop) 저장 공간을 선언함 */
    char name[CORE_NAME_BYTES];
} CoreAnimalInfo;
typedef struct CoreImmigrationView { /* CoreImmigrationView 구조체의 멤버 구성을 정의함 */
    int32_t status, reasons, permanent, last_day, next_day, required_happiness, happiness;
    int32_t vacant, water_served, road_ok, food_needed, food_available, minimum, maximum;
    int32_t special_waves, refill_day; /* special_waves·refill 일(refill_day) 저장 공간을 선언함 */
} CoreImmigrationView;
enum CoreImmigrationStatus {
    CORE_IMM_WAIT, /* CORE_IMM_WAIT 열거 항목을 정의함 */
    CORE_IMM_BLOCKED,
    CORE_IMM_READY,
    CORE_IMM_ARRIVING, /* CORE_IMM_ARRIVING 열거 항목을 정의함 */
    CORE_IMM_SPECIAL,
    CORE_IMM_REFILL /* CORE_IMM_REFILL 열거 항목을 정의함 */
};
#define CORE_IMM_COOLDOWN 1
#define CORE_IMM_HOUSING 2 /* 코어 imm housing(CORE_IMM_HOUSING) 상수를 2로 정의함 */
#define CORE_IMM_WATER 4
#define CORE_IMM_ROAD 8
#define CORE_IMM_FOOD 16 /* 코어 imm 식량(CORE_IMM_FOOD) 상수를 16로 정의함 */
#define CORE_IMM_DISASTER 32
#define CORE_IMM_HAPPINESS 64
typedef struct CoreWaterView { /* CoreWaterView 구조체의 멤버 구성을 정의함 */
    int32_t id, area, cold, capacity_milli;
} CoreWaterView;
typedef struct CoreHabitatView { /* CoreHabitatView 구조체의 멤버 구성을 정의함 */
    int32_t id, biome, area, count, biomass, capacity, target, aggressive, pressure_until, count_cap;
} CoreHabitatView;
typedef struct CoreTradeQuote { /* CoreTradeQuote 구조체의 멤버 구성을 정의함 */
    int32_t resource, units, total_gold, unit_cents, season_bp, event_bp, pressure_bp, rate_bp;
    int32_t next_pressure, next_remainder, reason, stock, remaining; /* 다음값 pressure(next_pressure)·다음값 remainder(next_remainder)·사유(reason)·재고(stock)·남은량(remaining) 저장 공간을 선언함 */
} CoreTradeQuote;
CORE_API int32_t core_expansion_animal_info(int32_t kind, CoreAnimalInfo *out); /* core_expansion_animal_info: 동물종의 이름·생태·전투 기본값을 조회함 */
/* 일반 야생의 조건부 출현 가중치입니다. 호수만 cold=0/1로 수온을 구분합니다. */
CORE_API int32_t core_expansion_animal_weight(int32_t kind, int32_t biome, int32_t cold); /* core_expansion_animal_weight 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_immigration(const CoreWorld *world, CoreImmigrationView *out); /* core_expansion_immigration 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_water(const CoreWorld *world, int32_t id, CoreWaterView *out); /* core_expansion_water 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_habitats(const CoreWorld *world, CoreHabitatView *out, int32_t capacity); /* core_expansion_habitats 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_quote(const CoreWorld *world, int32_t resource, int32_t units, /* core_expansion_quote: 배치·건설에 필요한 실제 자원과 거부 원인을 조회함 */
                                      CoreTradeQuote *out); /* core_expansion_quote 함수의 후속 인자·출력 버퍼 형식을 지정함 */
CORE_API int32_t core_expansion_display_resource(int32_t index); /* core_expansion_display_resource 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_display_building(int32_t index); /* core_expansion_display_building 함수의 인자·반환형을 선언함 */
/* 성능 검사 전용입니다. 일반 스폰의 야생 180마리 상한과 별개입니다. */
CORE_API int32_t core_expansion_debug_wildlife(CoreWorld *world, int32_t count); /* core_expansion_debug_wildlife 함수의 인자·반환형을 선언함 */
/* 게임 속 1/1000분 단위로 공격 예비 동작을 진행합니다. 세 번째 프레임에서 피해를 확정합니다. */
CORE_API int32_t core_expansion_advance_animal_attacks(CoreWorld *world, int32_t elapsed_milli); /* core_expansion_advance_animal_attacks 함수의 인자·반환형을 선언함 */
typedef struct CoreCandidateView {
    int32_t person_id, fee, field, age, stats[5], initial[5], xp[5], skills[12], traits[2], hired; /* 주민 식별자(person_id)·fee·직종(field)·age·stats[5]·initial[5]·xp[5]·skills[12]·traits[2]·hired 저장 공간을 선언함 */
    int32_t sex, appearance;
    char name[CORE_NAME_BYTES];
} CoreCandidateView; /* core_expansion_advance_animal_attacks 함수의 후속 인자·출력 버퍼 형식을 지정함 */
typedef struct CoreExpansionRankView {
    int32_t target, population, mood, roads, area, protected_pct, gold, mana, gold_bars, research;
    int32_t ready, reason; /* ready·사유(reason) 저장 공간을 선언함 */
    uint64_t unlocks[2];
    char name[CORE_NAME_BYTES], requirements[256];
} CoreExpansionRankView; /* core_expansion_advance_animal_attacks 함수의 후속 인자·출력 버퍼 형식을 지정함 */

CORE_API int32_t core_expansion_building_info(int32_t type, CoreExpansionBuildingInfo *out); /* core_expansion_building_info: 건물 종류의 표시 수치를 조회함 */
CORE_API int32_t core_defs_expand(CoreDefs *defs); /* core_defs_expand 함수의 인자·반환형을 선언함 */
CORE_API const char *core_expansion_building_name(int32_t type); /* core_expansion_building_name 함수의 인자·반환형을 선언함 */
CORE_API const char *core_expansion_rank_name(int32_t rank); /* core_expansion_rank_name 함수의 인자·반환형을 선언함 */
CORE_API const char *core_expansion_research_name(int32_t index); /* core_expansion_research_name 함수의 인자·반환형을 선언함 */
CORE_API const char *core_expansion_goal_name(int32_t index); /* core_expansion_goal_name 함수의 인자·반환형을 선언함 */
CORE_API const char *core_expansion_research_effect(int32_t index); /* core_expansion_research_effect 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_market_stock(const CoreWorld *world, int32_t resource); /* core_expansion_market_stock 함수의 인자·반환형을 선언함 */
CORE_API const char *core_expansion_resource_key(int32_t resource); /* core_expansion_resource_key 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_can_place_rotated(const CoreWorld *world, int32_t type, int32_t x, int32_t y, /* place rotated 처리를 가능 여부를 판정함 */
                                        int32_t rotation, CorePlacementView *out);
CORE_API int32_t core_place_rotated(CoreWorld *world, int32_t type, int32_t x, int32_t y, int32_t rotation, /* rotated 처리를 배치함 */
                                    int32_t *id, int32_t *reason);
CORE_API int32_t core_rotate_building(CoreWorld *world, int32_t id, int32_t rotation, int32_t *reason); /* core_rotate_building 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_place_line_rotated(CoreWorld *world, int32_t type, int32_t x0, int32_t y0, int32_t x1, /* 줄 rotated 처리를 배치함 */
                                         int32_t y1, int32_t rotation, int32_t *placed, int32_t *reason);
CORE_API int32_t core_expansion_copy_tiles(const CoreWorld *world, CoreExpansionTileView *out, /* 타일목록 처리를 복사함 */
                                           int32_t capacity); /* core_expansion_copy_tiles 함수의 후속 인자·출력 버퍼 형식을 지정함 */
CORE_API int32_t core_expansion_copy_visibility(const CoreWorld *world, uint8_t *out, int32_t capacity); /* core_expansion_copy_visibility 함수의 인자·반환형을 선언함 */
/* 지도 크기만큼 행 우선으로 복사합니다. 정상 벽·문에 닫힌 내부 칸은1, 나머지는0입니다. */
CORE_API int32_t core_expansion_copy_protection(const CoreWorld *world, uint8_t *out, int32_t capacity); /* core_expansion_copy_protection 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_copy_animals(const CoreWorld *world, CoreAnimalView *out, int32_t capacity, /* 동물목록 처리를 복사함 */
                                             int32_t *count); /* core_expansion_copy_animals 함수의 후속 인자·출력 버퍼 형식을 지정함 */
CORE_API int32_t core_expansion_copy_candidates(const CoreWorld *world, CoreCandidateView *out, /* 이주후보목록 처리를 복사함 */
                                                int32_t capacity, int32_t *count);
CORE_API int32_t core_expansion_set_tax(CoreWorld *world, int32_t tax); /* core_expansion_set_tax 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_set_smelter(CoreWorld *world, int32_t id, int32_t mode); /* core_expansion_set_smelter 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_hire(CoreWorld *world, int32_t person_id, int32_t *villager_id); /* core_expansion_hire 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_buy_animal(CoreWorld *world, int32_t building_id, int32_t kind); /* core_expansion_buy_animal 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_damage_animal(CoreWorld *world, int32_t animal_id, int32_t damage); /* core_expansion_damage_animal 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_rank(const CoreWorld *world, CoreExpansionRankView *out); /* core_expansion_rank 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_spotted(CoreWorld *world, int32_t x, int32_t y); /* core_expansion_spotted 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_fire(CoreWorld *world, int32_t building_id); /* core_expansion_fire 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_report_position(CoreWorld *world, int32_t villager_id, int32_t x_milli, /* 보고서 위치 관련 처리를 수행함 */
                                                int32_t y_milli); /* core_expansion_report_position 함수의 후속 인자·출력 버퍼 형식을 지정함 */
/* v1.2.1 습격 외형과 고유 능력. 기본 적 번호는 세력별 순서입니다. */
typedef struct CoreRaiderInfo {
    int32_t faction, cost, unlock, width_milli, height_milli, ability;
    char name[CORE_NAME_BYTES]; /* name[CORE_NAME_BYTES] 저장 공간을 선언함 */
} CoreRaiderInfo;
CORE_API int32_t core_expansion_raider_info(int32_t type, CoreRaiderInfo *out); /* core_expansion_raider_info 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_summon(CoreWorld *world, int32_t parent_id, int32_t *out_id); /* core_expansion_summon 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_slow(CoreWorld *world, int32_t villager_id); /* core_expansion_slow 함수의 인자·반환형을 선언함 */
typedef struct CoreEventLayers {
    int32_t plague_days, economic_event, economic_days; /* plague 일수(plague_days)·economic 사건(economic_event)·economic 일수(economic_days) 저장 공간을 선언함 */
} CoreEventLayers;
CORE_API int32_t core_expansion_events(const CoreWorld *world, CoreEventLayers *out); /* core_expansion_events 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_efficiency(const CoreWorld *world, int32_t villager_id, int32_t building_type, /* 능률 관련 처리를 수행함 */
                                           int32_t *out_percent);

/* v1.2.2: UI·시뮬레이터가 공유하는 실제 규칙 질의입니다. */
enum CoreRaidPhase { CORE_RAID_COMPLETE, CORE_RAID_ASSAULT, CORE_RAID_RETREAT, CORE_RAID_APPROACH };
/* 현재 습격의 살아 있는 적이 최초 공격 동작에 들어갔음을 보고합니다. */
CORE_API int32_t core_expansion_engaged(CoreWorld *world, int32_t enemy_id); /* core_expansion_engaged 함수의 인자·반환형을 선언함 */
enum CoreMission {
    CORE_MISSION_NONE, /* CORE_MISSION_NONE 열거 항목을 정의함 */
    CORE_MISSION_SCOUT,
    CORE_MISSION_HUNT,
    CORE_MISSION_PATROL, /* CORE_MISSION_PATROL 열거 항목을 정의함 */
    CORE_MISSION_COMBAT,
    CORE_MISSION_RETURN,
    CORE_MISSION_WALK, /* CORE_MISSION_WALK 열거 항목을 정의함 */
    CORE_MISSION_EQUIP,
    CORE_MISSION_UNEQUIP /* CORE_MISSION_UNEQUIP 열거 항목을 정의함 */
};
/* 저장된 mission_target은 업무복을 보관한 일터 번호입니다. */
CORE_API int32_t core_expansion_outfit(const CoreWorld *world, int32_t villager_id); /* core_expansion_outfit: 출퇴근·환복 상태를 반영한 주민 복장을 조회함 */
CORE_API int32_t core_expansion_weights(int32_t type, int32_t out_percent[5]); /* core_expansion_weights 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_skill_threshold(int32_t level); /* core_expansion_skill_threshold 함수의 인자·반환형을 선언함 */
/* 다음 능력치까지 필요한 XP(천분율). 최종 단계·범위 밖은 0입니다. */
CORE_API int32_t core_expansion_stat_xp_threshold(int32_t level); /* core_expansion_stat_xp_threshold 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_profession_efficiency(const CoreWorld *world, int32_t villager_id, /* profession 능률 관련 처리를 수행함 */
                                                      int32_t field, int32_t *out_percent); /* 직종(field)·int32_t *out_percent) 저장 공간을 선언함 */
CORE_API int32_t core_expansion_daily_requirements(const CoreWorld *world, int32_t out_milli[CORE_RES_COUNT]); /* core_expansion_daily_requirements: 합류 주민과 시설의 일일 필수 자원을 집계함 */
CORE_API int32_t core_expansion_tradable(const CoreWorld *world, int32_t resource); /* core_expansion_tradable 함수의 인자·반환형을 선언함 */
/* 배율은 만분율이며 재입고량은 최종 5개 단위로 반올림합니다. */
CORE_API int32_t core_expansion_restock(int32_t level, int32_t efficiency, int32_t *base, int32_t *mult_bp, /* 재입고 관련 처리를 수행함 */
                                        int32_t *quantity);
typedef struct CoreFacilityView { /* CoreFacilityView 구조체의 멤버 구성을 정의함 */
    int32_t id, type_serial, radius, sight, attack, range, cooldown, assigned, present;
    int32_t labor_milli, mature_trees, logs_milli, magic_logs_milli, deposits[CORE_RES_COUNT];
    int32_t nominal_milli, stopped_reason, combat_guard_id; /* 기준길이 천분단위(nominal_milli)·stopped 사유(stopped_reason)·교전 guard 식별자(combat_guard_id) 저장 공간을 선언함 */
    int32_t nominal_input[CORE_RES_COUNT], nominal_output[CORE_RES_COUNT];
    int32_t actual_input[CORE_RES_COUNT], actual_output[CORE_RES_COUNT], fuel_milli, annual_yield;
    int32_t trade_base, trade_limit, trade_used, trade_efficiency, trade_next_day; /* 거래 기준값(trade_base)·거래 한도(trade_limit)·거래 사용량(trade_used)·거래 능률(trade_efficiency)·거래 다음값 일(trade_next_day) 저장 공간을 선언함 */
} CoreFacilityView;
typedef struct CoreWorkSchedule {
    int32_t start, end, second_start, second_end, sleep_start, sleep_end, on_duty, shift; /* 시작점(start)·끝점(end)·second 시작(second_start)·second 종료(second_end)·수면 시작(sleep_start)·수면 종료(sleep_end)·on_duty·… 저장 공간을 선언함 */
} CoreWorkSchedule;
CORE_API int32_t core_expansion_tree_mature_age(int32_t kind); /* core_expansion_tree_mature_age 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_facility(const CoreWorld *world, int32_t id, int32_t type, int32_t x, /* core_expansion_facility: 선택 시설의 실제 운영 정보를 조회함 */
                                         int32_t y, int32_t rotation, CoreFacilityView *out);
CORE_API int32_t core_expansion_schedule(const CoreWorld *world, int32_t villager_id, CoreWorkSchedule *out); /* core_expansion_schedule 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_build_locked(const CoreWorld *world); /* core_expansion_build_locked: 현재 등급에서 해당 건물의 해금 여부를 조회함 */
CORE_API int32_t core_expansion_set_shift(CoreWorld *world, int32_t villager_id, int32_t shift); /* core_expansion_set_shift 함수의 인자·반환형을 선언함 */
/* 빈 주간/야간 슬롯에 최초 배치합니다. 실패하면 기존 일터를 유지합니다. */
CORE_API int32_t core_expansion_assign_shift(CoreWorld *world, int32_t villager_id, int32_t building_id, /* shift 처리를 배정함 */
                                             int32_t shift);
CORE_API int32_t core_expansion_enemy_runtime(CoreWorld *world, int32_t enemy_id, /* 적 실행정보 관련 처리를 수행함 */
                                              const CoreEnemyRuntime *state);
CORE_API int32_t core_expansion_hit_animal(CoreWorld *world, int32_t animal_id, int32_t damage, /* 동물 처리를 타격함 */
                                           int32_t source_kind, int32_t source_id); /* 원본 종류(source_kind)·int32_t source_id) 저장 공간을 선언함 */
CORE_API int32_t core_expansion_building_hit(CoreWorld *world, int32_t building_id, int32_t damage, /* 건물 처리를 타격함 */
                                             int32_t source_kind, int32_t source_type);
CORE_API int32_t core_expansion_person_hit(CoreWorld *world, int32_t villager_id, int32_t damage, /* 주민 처리를 타격함 */
                                           int32_t source_kind, int32_t source_type);

/* 프런트엔드 전투 중간 상태도 정수로 저장해 불러올 때 공격을 재시작하지 않습니다. */
enum CoreRuntimeKind {
    CORE_RUNTIME_ACTOR = 1,
    CORE_RUNTIME_TOWER = 2, /* 코어 실행정보 탑(CORE_RUNTIME_TOWER): 2 저장 */
    CORE_RUNTIME_CLOCK = 3,
    CORE_RUNTIME_PROJECTILE = 4 /* 코어 실행정보 투사체(CORE_RUNTIME_PROJECTILE): 4 저장 */
};
enum {
    CORE_RUNTIME_ACTOR_INTS = 20, /* 코어 실행정보 actor ints(CORE_RUNTIME_ACTOR_INTS): 20 저장 */
    CORE_RUNTIME_TOWER_INTS = 2,
    CORE_RUNTIME_CLOCK_INTS = 2,
    CORE_RUNTIME_PROJECTILE_INTS = 13, /* 코어 실행정보 투사체 ints(CORE_RUNTIME_PROJECTILE_INTS): 13 저장 */
    CORE_RUNTIME_PROJECTILES = 512
};
CORE_API int32_t core_expansion_copy_runtime(const CoreWorld *world, int32_t kind, int32_t id, /* 실행정보 처리를 복사함 */
                                             int32_t *values, int32_t count);
CORE_API int32_t core_expansion_report_runtime(CoreWorld *world, int32_t kind, int32_t id, /* 보고서 실행정보 관련 처리를 수행함 */
                                               const int32_t *values, int32_t count); /* 값목록(values)·int32_t count) 저장 공간을 선언함 */

/* v1.2.3의 추가 상태는 기존 주민·시장과 독립된 평면 질의입니다. */
#define CORE_EXP_MAX_BOATS 256
#define CORE_BARTER_RECIPE_COUNT 85
#define CORE_EXP_LIVESTOCK 7 /* 코어 exp 가축(CORE_EXP_LIVESTOCK) 상수를 7로 정의함 */
#define CORE_EXP_FORECAST_MAX 24
enum CoreMerchantState {
    CORE_MERCHANT_DORMANT, /* CORE_MERCHANT_DORMANT 열거 항목을 정의함 */
    CORE_MERCHANT_ENTERING,
    CORE_MERCHANT_TRADING,
    CORE_MERCHANT_LEAVING, /* CORE_MERCHANT_LEAVING 열거 항목을 정의함 */
    CORE_MERCHANT_REPATH
};
enum CoreDepartureReason { CORE_DEPART_NONE, CORE_DEPART_VOLUNTARY, CORE_DEPART_CONTRACT, CORE_DEPART_EXPEL }; /* CoreDepartureReason 열거형의 멤버 구성을 정의함 */
enum CoreExileReason {
    CORE_EXILE_OK,
    CORE_EXILE_FLOOR8, /* CORE_EXILE_FLOOR8 열거 항목을 정의함 */
    CORE_EXILE_NOT_FOUND,
    CORE_EXILE_ALREADY_LEAVING,
    CORE_EXILE_NO_PATH, /* CORE_EXILE_NO_PATH 열거 항목을 정의함 */
    CORE_EXILE_INVALID
};
typedef struct CoreWanderingMerchantView { /* CoreWanderingMerchantView 구조체의 멤버 구성을 정의함 */
    int32_t state, visit_id, rank, offer_count, x_milli, y_milli, entry_x, entry_y, wait_x, wait_y;
    int32_t target_x, target_y, revision, arrived_tick, expires_tick, next_target_tick, retry_tick;
    int32_t last_nonce, last_offer, arrivals, barter_mana, delayed, recipe_ids[6], remaining[6]; /* 마지막값 nonce(last_nonce)·마지막값 offer(last_offer)·arrivals·물물교환 마정석(barter_mana)·delayed·recipe_ids[6]·remaining[… 저장 공간을 선언함 */
} CoreWanderingMerchantView;
typedef struct CoreBarterRecipe {
    int32_t id, rank, pay_resource, pay_count, get_resource, get_count, max_uses, weight, benefit_bp; /* 식별자(id)·등급(rank)·pay 자원(pay_resource)·pay 개수(pay_count)·조회 자원(get_resource)·조회 개수(get_count)·최댓값 uses(max_use… 저장 공간을 선언함 */
    char code[8];
} CoreBarterRecipe;
typedef struct CoreExileView { /* CoreExileView 구조체의 멤버 구성을 정의함 */
    int32_t reason, permanent, pending, approved, departure_reason, approved_tick;
} CoreExileView;
typedef struct CoreResidentStatus { /* CoreResidentStatus 구조체의 멤버 구성을 정의함 */
    int32_t departure_reason, departure_approved, departure_tick, boat_port_id, hunt_retreat_reason;
} CoreResidentStatus;
typedef struct CoreBoatView { /* CoreBoatView 구조체의 멤버 구성을 정의함 */
    int32_t port_id, slot, state, water_id, x_milli, y_milli, home_x, home_y, next_x, next_y;
    int32_t crew[2], crew_count, facing, waypoint, repath_tick, returning, blocked;
    int32_t boat_kind, fishing_phase, phase_milli, cruise_ticks; /* 배 종류(boat_kind)·어업 단계(fishing_phase)·단계 천분단위(phase_milli)·cruise 틱수(cruise_ticks) 저장 공간을 선언함 */
    int32_t previous_x_milli, previous_y_milli;
} CoreBoatView;
typedef struct CoreForecastEntry { /* CoreForecastEntry 구조체의 멤버 구성을 정의함 */
    int32_t type, start_day, end_day, confidence;
    int32_t key, status, revised; /* 키(key)·처리상태(status)·revised 저장 공간을 선언함 */
} CoreForecastEntry;
typedef struct CoreForecastView {
    int32_t horizon, last_day, stale, count, reason; /* horizon·마지막값 일(last_day)·stale·개수(count)·사유(reason) 저장 공간을 선언함 */
    CoreForecastEntry entries[CORE_EXP_FORECAST_MAX];
} CoreForecastView;
typedef struct CoreRankRequirementView { /* CoreRankRequirementView 구조체의 멤버 구성을 정의함 */
    int32_t kind, resource, current, required, satisfied, type_count, types[3], building_id;
    char label[128]; /* label[128] 저장 공간을 선언함 */
} CoreRankRequirementView;
typedef struct CoreMedicalView {
    int32_t workers, highest, intellect_sum, qualified, base_patients, herbs, treated, credit_milli; /* 직원정원(workers)·highest·intellect 합계(intellect_sum)·자격여부(qualified)·기준값 patients(base_patients)·약초(herbs)·treat… 저장 공간을 선언함 */
    int32_t required_workers, required_highest, required_sum, waiting;
} CoreMedicalView;
typedef struct CoreHarvestView { /* CoreHarvestView 구조체의 멤버 구성을 정의함 */
    int32_t total_milli, released_milli, year, release_day;
    int64_t pending_milli; /* 대기항목 천분단위(pending_milli) 저장 공간을 선언함 */
} CoreHarvestView;
CORE_API int32_t core_expansion_medical(const CoreWorld *world, int32_t building_id, CoreMedicalView *out); /* core_expansion_medical 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_harvest(const CoreWorld *world, int32_t building_id, CoreHarvestView *out); /* core_expansion_harvest 함수의 인자·반환형을 선언함 */
typedef struct CoreLivestockInfo {
    int32_t kind, slot, mature_days, life_days, feed_milli, output_resource, output_milli;
    int32_t period_days, babies, meat, leather, price, allowed; /* period 일수(period_days)·babies·meat·가죽(leather)·가격(price)·allowed 저장 공간을 선언함 */
} CoreLivestockInfo;
CORE_API int32_t core_expansion_livestock_info(int32_t kind, int32_t building_type, CoreLivestockInfo *out); /* core_expansion_livestock_info 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_animal_class(int32_t kind); /* core_expansion_animal_class 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_rank_requirements(const CoreWorld *world, CoreRankRequirementView *out, /* 등급 requirements 관련 처리를 수행함 */
                                                  int32_t capacity);
CORE_API int32_t core_expansion_ui_color_group(int32_t type); /* core_expansion_ui_color_group 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_adjacent_water(const CoreWorld *world, int32_t type, int32_t x, int32_t y, /* adjacent 물 관련 처리를 수행함 */
                                               int32_t rotation);
CORE_API int32_t core_expansion_bridge_mask(const CoreWorld *world, int32_t x, int32_t y); /* core_expansion_bridge_mask 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_bridge_preview_mask(const CoreWorld *world, int32_t x, int32_t y); /* core_expansion_bridge_preview_mask 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_merchant_view(const CoreWorld *world, CoreWanderingMerchantView *out); /* core_expansion_merchant_view 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_barter_recipe(int32_t id, CoreBarterRecipe *out); /* core_expansion_barter_recipe 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_barter_count(void); /* core_expansion_barter_count 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_merchant_trade(CoreWorld *world, int32_t visit_id, int32_t recipe_id, /* 상인 거래 관련 처리를 수행함 */
                                               int32_t nonce, int32_t *reason); /* nonce·int32_t *reason) 저장 공간을 선언함 */
CORE_API int32_t core_expansion_merchant_position(CoreWorld *world, int32_t x_milli, int32_t y_milli, /* 상인 위치 관련 처리를 수행함 */
                                                  int32_t arrived);
CORE_API int32_t core_expansion_can_expel(const CoreWorld *world, int32_t id, CoreExileView *out); /* core_expansion_can_expel 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_expel(CoreWorld *world, int32_t id); /* core_expansion_expel 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_resident_status(const CoreWorld *world, int32_t id, CoreResidentStatus *out); /* core_expansion_resident_status 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_house_residents(const CoreWorld *world, int32_t building_id, /* house 거주정원 관련 처리를 수행함 */
                                                CoreVillagerView *out, int32_t capacity, int32_t *count);
CORE_API int32_t core_expansion_water_provider(const CoreWorld *world, int32_t building_id, int32_t *radius, /* 물 provider 관련 처리를 수행함 */
                                               int32_t *capacity, int32_t *served); /* 용량(capacity)·int32_t *served) 저장 공간을 선언함 */
CORE_API int32_t core_expansion_healing_herbs(const CoreWorld *world, int32_t villager_id, int32_t clinic_id); /* core_expansion_healing_herbs 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_forecast(const CoreWorld *world, int32_t building_id, CoreForecastView *out); /* core_expansion_forecast 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_copy_boats(const CoreWorld *world, CoreBoatView *out, int32_t capacity, /* 배목록 처리를 복사함 */
                                           int32_t *count);
CORE_API int32_t core_expansion_clay_tile(const CoreWorld *world, int32_t x, int32_t y, int32_t *current, /* 점토 타일 관련 처리를 수행함 */
                                          int32_t *initial, int32_t *shore_percent); /* initial·int32_t *shore_percent) 저장 공간을 선언함 */

CORE_API int32_t core_expansion_building_production(const CoreWorld *world, int32_t building_id, CoreBuildingProductionView *out, int32_t out_size); /* core_expansion_building_production 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_livestock_capacity(int32_t building_type); /* core_expansion_livestock_capacity 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_expansion_livestock_prediction(const CoreWorld *world, int32_t animal_id, int32_t *resource, int32_t *output_milli, int32_t *feed_milli); /* core_expansion_livestock_prediction 함수의 인자·반환형을 선언함 */
#ifdef __cplusplus
}
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

#endif
