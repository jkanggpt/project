/* expansion.h — 통합 확장 규칙의 내부 상태와 모듈 경계 */
#ifndef CASTLE_EXPANSION_H
#define CASTLE_EXPANSION_H
#include "castle_expansion.h" /* castle_expansion.h의 선언을 이용함 */
#include "world.h"
#include <stdio.h>

typedef struct ExpansionBuildingSpec { /* ExpansionBuildingSpec 구조체의 멤버 구성을 정의함 */
    const char *key, *name, *description;
    int32_t w, h, rank, workers, residents, hours, upkeep, category, field, flags;
    int32_t radius, sight, attack, range, cooldown, hp, annual_yield, heating_milli, housing_mood; /* 반경(radius)·시야(sight)·공격력(attack)·사거리(range)·재사용대기시간(cooldown)·체력(hp)·연간생산량(annual_yield)·난방소모천분값(heating_mill… 저장 공간을 선언함 */
    int32_t cost[CORE_RES_COUNT], input[CORE_RES_COUNT], output[CORE_RES_COUNT], fuel, research;
} ExpansionBuildingSpec;
typedef struct ExpansionState { /* ExpansionState 구조체의 멤버 구성을 정의함 */
    CoreExpansionTileView *tiles;
    uint8_t *visible, *static_visible, *work_visible, *protected_cells, *connected;
    uint64_t work_visibility_signature; /* 작업 가시도 변경서명(work_visibility_signature) 저장 공간을 선언함 */
    int32_t *distance, *queue, *water_area;
    Building *production_owner; /* 입출금 귀속만을 위한 일시 문맥: 저장·해시 제외 */
    int32_t production_day_override;
    int32_t cells, water_count, dirty, alarm, tax, tax_day, fuel_milli, magic_logs_milli, error;
    int32_t fractional[CORE_RES_COUNT], trade_stock[CORE_RES_COUNT], trade_used; /* fractional[CORE_RES_COUNT]·trade_stock[CORE_RES_COUNT]·거래 사용량(trade_used) 저장 공간을 선언함 */
    int32_t starter_waves, immigration_day, disaster_day, next_person_id, candidate_day;
    int32_t effective_roads, protected_area, protected_population, water_served;
    CoreAnimalView animals[CORE_EXP_MAX_ANIMALS]; /* animals[CORE_EXP_MAX_ANIMALS] 저장 공간을 선언함 */
    int32_t animal_count, next_animal_id;
    CoreCandidateView candidates[CORE_EXP_MAX_CANDIDATES], archive[64];
    int32_t candidate_count, archive_count; /* 이주후보 개수(candidate_count)·archive 개수(archive_count) 저장 공간을 선언함 */
    int32_t loaded_cells, loaded_animals, loaded_candidates, loaded_buildings, loaded_villagers;
    int32_t loaded_archive, load_mask;
    int32_t last_arrival_day, refill_day, arrived_today, arrival_type, departures_today, blocked_floor8; /* 마지막값 arrival 일(last_arrival_day)·refill 일(refill_day)·arrived_today·arrival 종류(arrival_type)·이탈 today(departu… 저장 공간을 선언함 */
    int32_t pending_arrivals, pending_total, pending_type;
    int32_t promotion_state, promotion_target, promotion_remaining;
    int32_t trade_pressure[15], trade_remainder[30], trade_volume[15]; /* trade_pressure[15]·trade_remainder[30]·trade_volume[15] 저장 공간을 선언함 */
    int32_t hub_visits, manor_visits, saved_travel_ticks;
    int32_t travel_minutes, farm_minutes, last_travel_minutes, last_farm_minutes;
    int32_t report_arrivals, report_arrival_type, report_departures, report_floor8, report_deaths, death_mark; /* 보고서 arrivals(report_arrivals)·보고서 arrival 종류(report_arrival_type)·보고서 이탈(report_departures)·보고서 floor8(report… 저장 공간을 선언함 */
    int32_t region_count, region_hunt_days[30][12], region_pressure_until[30];
    CoreHabitatView regions[30];
    int32_t region_capacity[30]; /* region_capacity[30] 저장 공간을 선언함 */
    int32_t spawn_attempts, spawn_capacity_rejected, spawn_tile_rejected, spawn_species_rejected;
    uint8_t *water_cold, *region_map;
    int32_t *route_distance, *route_heap, *route_heap_pos; /* 이동경로 거리(route_distance)·이동경로 힙(route_heap)·이동경로 힙 pos(route_heap_pos) 저장 공간을 선언함 */
    int32_t phantom_next_day[6], next_raid_tick;
    int32_t plague_days, plague_cooldown, economic_event, economic_days, economic_cooldown;
    int32_t trade_capacity_milli, trade_capacity_carry; /* 거래 용량 천분단위(trade_capacity_milli)·거래 용량 carry(trade_capacity_carry) 저장 공간을 선언함 */
    int32_t raid_drops[CORE_RES_COUNT], summons_total, deferred_summons;
    int32_t next_type_serial[CORE_BLD_COUNT], last_immigration_edge, market_next_restock_day;
    int32_t market_staff_efficiency, market_staff_day; /* 거래소 직원 능률(market_staff_efficiency)·거래소 직원 일(market_staff_day) 저장 공간을 선언함 */
    int32_t phantom_second_day[6];
    int32_t frontend_clock[2], frontend_projectiles[512][13];
    int32_t clay_initialized, ore_budget_milli[CORE_RES_COUNT], ore_reference_tiles[CORE_RES_COUNT]; /* 점토 initialized(clay_initialized)·ore_budget_milli[CORE_RES_COUNT]·ore_reference_tiles[CORE_RES_COUNT] 저장 공간을 선언함 */
    CoreWanderingMerchantView wandering;
    CoreBoatView boats[CORE_EXP_MAX_BOATS];
    int32_t boat_count, loaded_boats, loaded_projectiles, loaded_enemies; /* 배 개수(boat_count)·불러옴 배목록(loaded_boats)·불러옴 projectiles(loaded_projectiles)·불러옴 적목록(loaded_enemies) 저장 공간을 선언함 */
} ExpansionState;

/* 주변과 겹쳐 확장할 수 없는 이전 저장의 2×2 광산만 허용함 */
static inline int expansion_previous_mine_shape(const Building *b,const BuildingDef *d) { /* expansion_previous_mine_shape 함수의 처리 범위를 정의함 */
    int width=b->type==CORE_BLD_MINE?2:b->type==CORE_BLD_MANA_MINE?3:0;
    return width && d->w==width && d->h==3 && b->w==2 && b->h==2 && /* width && d->w==width && d->h==3 && b->w==2 && b->h==2 && 반환 */
           b->rotation>=0 && b->rotation<4; /* 사용자 정의 규격에는 이관 예외를 적용하지 않음 */
}

static inline int exp_day(const World *w) { return w->clock.tick / 144 + 1; } /* exp_day: w->clock.tick / 144 + 1 반환 */
static inline int exp_minute(const World *w) { return (w->clock.tick % 144) * 10; } /* exp_minute: (w->clock.tick % 144) * 10 반환 */
static inline int exp_season(const World *w) { return ((exp_day(w) - 1) / 12) % 4; } /* exp_season: ((exp_day(w) - 1) / 12) % 4 반환 */
static inline int exp_year(const World *w) { return (exp_day(w) - 1) / 48 + 1; } /* exp_year: (exp_day(w) - 1) / 48 + 1 반환 */
static inline int exp_clamp(int value, int low, int high) { /* exp_clamp: 값을 하한과 상한 사이로 제한함 */
    return value < low ? low : (value > high ? high : value);
}
static inline int exp_dist(int x, int y, int xx, int yy) { /* exp_dist: 두 칸 사이의 맨해튼 거리를 계산함 */
    int dx = x - xx, dy = y - yy;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy); /* (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) 반환 */
}

uint32_t expansion_map_hash(int seed, int x, int y); /* expansion_map_hash 함수의 인자·반환형을 선언함 */
int expansion_generate_biomes(World *world); /* expansion_generate_biomes 함수의 인자·반환형을 선언함 */
void expansion_generate_world_content(World *world); /* expansion_generate_world_content 함수의 인자·반환형을 선언함 */
int expansion_forecast_probability(int band, int which); /* expansion_forecast_probability 함수의 인자·반환형을 선언함 */
int expansion_forecast_jitter(Rng *rng, int band); /* expansion_forecast_jitter 함수의 인자·반환형을 선언함 */
int expansion_is_medical(int type); /* expansion_is_medical 함수의 인자·반환형을 선언함 */
int expansion_is_phantom(int kind); /* expansion_is_phantom 함수의 인자·반환형을 선언함 */
int expansion_livestock_slot(int kind); /* expansion_livestock_slot 함수의 인자·반환형을 선언함 */
int expansion_animal_feed(const World *world, const CoreAnimalView *animal, const Building *owner); /* expansion_animal_feed 함수의 인자·반환형을 선언함 */
int expansion_lighthouse_bonus(const World *world, const Building *building); /* expansion_lighthouse_bonus 함수의 인자·반환형을 선언함 */
void expansion_harvest_release(World *world); /* expansion_harvest_release 함수의 인자·반환형을 선언함 */
int64_t expansion_harvest_deferred(const Building *building); /* expansion_harvest_deferred 함수의 인자·반환형을 선언함 */
void expansion_harvest_defer(Building *building, int64_t amount); /* expansion_harvest_defer 함수의 인자·반환형을 선언함 */
int expansion_immigration_wait(World *world); /* expansion_immigration_wait 함수의 인자·반환형을 선언함 */
int expansion_immigration_count(World *world, int vacant); /* expansion_immigration_count 함수의 인자·반환형을 선언함 */
int expansion_debug_raid(World *world, int faction, int direction, int count); /* expansion_debug_raid 함수의 인자·반환형을 선언함 */
void expansion_immigration_limits(int rank, int vacant, int winter, int *minimum, int *maximum); /* expansion_immigration_limits 함수의 인자·반환형을 선언함 */
void expansion_clay_initialize(World *world); /* expansion_clay_initialize 함수의 인자·반환형을 선언함 */
int expansion_clay_take(World *world, const Building *building, int radius, int requested); /* expansion_clay_take 함수의 인자·반환형을 선언함 */
int expansion_adjacent_water_id(const World *world, const Building *building); /* expansion_adjacent_water_id 함수의 인자·반환형을 선언함 */
int expansion_water_capacity(int type); /* expansion_water_capacity 함수의 인자·반환형을 선언함 */
int expansion_water_radius(int type); /* expansion_water_radius 함수의 인자·반환형을 선언함 */
int expansion_heal_herbs_required(const World *world, const Villager *patient, const Building *clinic); /* expansion_heal_herbs_required 함수의 인자·반환형을 선언함 */
void expansion_merchant_tick(World *world); /* expansion_merchant_tick 함수의 인자·반환형을 선언함 */
void expansion_boats_tick(World *world); /* expansion_boats_tick 함수의 인자·반환형을 선언함 */
int expansion_boat_hold(World *world, Villager *villager); /* expansion_boat_hold 함수의 인자·반환형을 선언함 */
void expansion_forecast_daily(World *world); /* expansion_forecast_daily 함수의 인자·반환형을 선언함 */
void expansion_forecast_refresh(World *world, Building *building); /* expansion_forecast_refresh 함수의 인자·반환형을 선언함 */
void expansion_advance_events(World *world); /* expansion_advance_events 함수의 인자·반환형을 선언함 */
void expansion_finish_events(World *world); /* expansion_finish_events 함수의 인자·반환형을 선언함 */
void expansion_event_rng(const World *world, int day, int stream, Rng *out); /* expansion_event_rng 함수의 인자·반환형을 선언함 */
int expansion_person_exit(World *world, const Villager *villager, int *x, int *y); /* expansion_person_exit 함수의 인자·반환형을 선언함 */
int expansion_hunter_threat(World *world, Villager *villager, int animal_id); /* expansion_hunter_threat 함수의 인자·반환형을 선언함 */
const ExpansionBuildingSpec *expansion_spec(int type); /* expansion_spec: 건물 종류의 기본 명세를 조회함 */
void expansion_fill_definitions(Defs *defs); /* expansion_fill_definitions 함수의 인자·반환형을 선언함 */
int expansion_initialize_research(Defs *defs); /* expansion_initialize_research 함수의 인자·반환형을 선언함 */
void expansion_rank_definitions(Defs *defs); /* expansion_rank_definitions 함수의 인자·반환형을 선언함 */
int expansion_allocate(World *world); /* expansion_allocate 함수의 인자·반환형을 선언함 */
int expansion_resize(World *world); /* expansion_resize 함수의 인자·반환형을 선언함 */
void expansion_free(World *world); /* expansion_free 함수의 인자·반환형을 선언함 */
int expansion_new_world(World *world); /* expansion_new_world 함수의 인자·반환형을 선언함 */
void expansion_tick(World *world); /* expansion_tick 함수의 인자·반환형을 선언함 */
void expansion_initialize_villager(World *world, Villager *v); /* expansion_initialize_villager 함수의 인자·반환형을 선언함 */
void expansion_add_xp(Villager *villager, int stat, int amount); /* expansion_add_xp 함수의 인자·반환형을 선언함 */
void expansion_assign(World *world); /* expansion_assign: 비어 있는 일터와 주민의 배치를 갱신함 */
void expansion_water_supply(World *world); /* expansion_water_supply 함수의 인자·반환형을 선언함 */
int expansion_available_housing(World *world); /* expansion_available_housing 함수의 인자·반환형을 선언함 */
void expansion_candidate_price(const World *world, CoreCandidateView *candidate); /* expansion_candidate_price 함수의 인자·반환형을 선언함 */
int expansion_edge(World *world, int near_x, int near_y, int *x, int *y); /* expansion_edge 함수의 인자·반환형을 선언함 */
int expansion_work_percent(const World *world, const Villager *v, int type); /* expansion_work_percent: 능력치와 숙련도로 개인 작업 능률을 계산함 */
int expansion_qualified(const World *world, const Building *b); /* expansion_qualified 함수의 인자·반환형을 선언함 */
int expansion_qualified_present(const World *world, const Building *b); /* expansion_qualified_present 함수의 인자·반환형을 선언함 */
void expansion_rebuild(World *world); /* expansion_rebuild: 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
void expansion_capacity(World *world); /* expansion_capacity: 건물·연구를 반영한 자원 저장 상한을 갱신함 */
void expansion_visibility(World *world); /* expansion_visibility: 현재 시야와 발견 기록을 갱신함 */
/* 불러오기는 파생 시야만 복구하며 저장된 탐험 기록을 늘리지 않습니다. */
void expansion_visibility_cache(World *world, int discover); /* expansion_visibility_cache: 저장된 탐험 기록을 기준으로 시야 캐시를 복구함 */
int expansion_work_sight(const World *world, int type); /* expansion_work_sight 함수의 인자·반환형을 선언함 */
void expansion_water_bodies(World *world); /* expansion_water_bodies: 이어진 수역의 구역 번호를 재구축함 */
void expansion_daily(World *world); /* expansion_daily: 하루 단위 경제·주민·사건 처리를 진행함 */
void expansion_produce(World *world); /* expansion_produce 함수의 인자·반환형을 선언함 */
void expansion_collect_harvest(World *world); /* expansion_collect_harvest 함수의 인자·반환형을 선언함 */
void expansion_growth(World *world); /* expansion_growth 함수의 인자·반환형을 선언함 */
int expansion_validate(const World *world); /* expansion_validate 함수의 인자·반환형을 선언함 */
uint64_t expansion_hash(const World *world, uint64_t hash); /* expansion_hash 함수의 인자·반환형을 선언함 */
void expansion_place_check(const World *world, int type, int x, int y, int rotation, int ignore, /* 검사 처리를 배치함 */
                           CorePlacementView *out);
int expansion_place(World *world, int type, int x, int y, int rotation, int *id, int *reason); /* expansion_place 함수의 인자·반환형을 선언함 */
int expansion_remove_road(World *world, int x, int y); /* expansion_remove_road 함수의 인자·반환형을 선언함 */
int expansion_demolish(World *world, Building *b); /* expansion_demolish 함수의 인자·반환형을 선언함 */
int expansion_rank_up(World *world, int *reason); /* expansion_rank_up 함수의 인자·반환형을 선언함 */
int expansion_start_research(World *world, int index, int *reason); /* expansion_start_research 함수의 인자·반환형을 선언함 */
int expansion_trade(World *world, int resource, int units, int *gold, int *reason); /* expansion_trade 함수의 인자·반환형을 선언함 */
int expansion_save(FILE *file, const World *world); /* expansion_save 함수의 인자·반환형을 선언함 */
int expansion_load_line(World *world, const char *key, char *value); /* expansion_load_line 함수의 인자·반환형을 선언함 */
int expansion_finish_load(World *world); /* expansion_finish_load 함수의 인자·반환형을 선언함 */
#define EXPANSION_COAL_FUEL_MILLI 2500 /* 확장규칙 석탄 연료 천분단위(EXPANSION_COAL_FUEL_MILLI) 상수를 2500로 정의함 */
void expansion_production_roll(World *world); /* expansion_production_roll: 일자가 바뀐 생산 기록을 이월함 */
void expansion_record_roll(CoreBuildingProductionView *record, int day); /* expansion_record_roll 함수의 인자·반환형을 선언함 */
void expansion_record_add(CoreBuildingProductionView *record, int day, int resource, int amount); /* expansion_record_add 함수의 인자·반환형을 선언함 */
void expansion_production_work(World *world, Building *building, int minutes); /* expansion_production_work 함수의 인자·반환형을 선언함 */
int expansion_bank_add_from_building(World *world, Building *building, int resource, int amount, int category); /* expansion_bank_add_from_building: 건물 생산 기록에 귀속해 자원을 증감함 */
int expansion_bank_add(World *world, int resource, int amount_milli, int category); /* expansion_bank_add: 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
int expansion_bank_have(const World *world, int resource); /* expansion_bank_have: 천분 단위로 사용 가능한 자원량을 조회함 */
int expansion_fuel(World *world, int requested_milli, int consume); /* expansion_fuel 함수의 인자·반환형을 선언함 */
int expansion_has_research(const World *world, int index); /* expansion_has_research: 해당 연구의 완료 비트를 확인함 */
void expansion_notice(World *world, int code, int a, int b, const char *text); /* expansion_notice: 확장 규칙의 알림을 등록함 */
void expansion_read_summary(const World *world, CoreSummaryView *out); /* expansion_read_summary 함수의 인자·반환형을 선언함 */
void expansion_read_market(const World *world, CoreMarketView *out); /* expansion_read_market 함수의 인자·반환형을 선언함 */
void expansion_read_building(const World *world, const Building *b, CoreBuildingView *out); /* expansion_read_building 함수의 인자·반환형을 선언함 */
void expansion_read_villager(const World *world, const Villager *v, CoreVillagerView *out); /* expansion_read_villager 함수의 인자·반환형을 선언함 */
void expansion_people_tick(World *world); /* expansion_people_tick: 주민의 욕구와 이동 의도를 틱마다 갱신함 */
Building *expansion_refuge(World *world, const Villager *villager, int *x, int *y); /* expansion_refuge: 주민이 대피할 수 있는 가까운 보호 지점을 찾음 */
int expansion_person_protected(const World *world, const Villager *villager); /* expansion_person_protected 함수의 인자·반환형을 선언함 */
void expansion_people_daily(World *world); /* expansion_people_daily 함수의 인자·반환형을 선언함 */
void expansion_candidates(World *world); /* expansion_candidates 함수의 인자·반환형을 선언함 */
int expansion_setup_research(World *world); /* expansion_setup_research 함수의 인자·반환형을 선언함 */
void expansion_apply_research(World *world); /* expansion_apply_research 함수의 인자·반환형을 선언함 */
int expansion_mood(const World *world, const Villager *v); /* expansion_mood 함수의 인자·반환형을 선언함 */
void expansion_animals_tick(World *world); /* expansion_animals_tick 함수의 인자·반환형을 선언함 */
int expansion_wild_kind(World *world, int x, int y); /* expansion_wild_kind 함수의 인자·반환형을 선언함 */
void expansion_animal_daily(World *world); /* expansion_animal_daily 함수의 인자·반환형을 선언함 */
int expansion_market_level(const World *world); /* expansion_market_level 함수의 인자·반환형을 선언함 */
int expansion_permanent(const World *world); /* expansion_permanent 함수의 인자·반환형을 선언함 */
int expansion_departure_allowed(World *world, const Villager *v, int reserve); /* expansion_departure_allowed 함수의 인자·반환형을 선언함 */
void expansion_wellbeing_sample(World *world, Villager *v); /* expansion_wellbeing_sample 함수의 인자·반환형을 선언함 */
void expansion_wellbeing_daily(World *world, Villager *v); /* expansion_wellbeing_daily 함수의 인자·반환형을 선언함 */
void expansion_hurt(World *world, Villager *v, int damage, int raid); /* expansion_hurt 함수의 인자·반환형을 선언함 */
Building *expansion_hub(World *world, Villager *v, int food, Building *job); /* expansion_hub 함수의 인자·반환형을 선언함 */
void expansion_ecology_init(World *world); /* expansion_ecology_init 함수의 인자·반환형을 선언함 */
/* 불러온 세계: 지역 표를 다시 만들되 동물마다 저장된 지역을 그대로 씁니다 */
void expansion_ecology_restore(World *world); /* expansion_ecology_restore 함수의 인자·반환형을 선언함 */
void expansion_ecology_daily(World *world); /* expansion_ecology_daily 함수의 인자·반환형을 선언함 */
void expansion_ecology_recount(World *world); /* expansion_ecology_recount 함수의 인자·반환형을 선언함 */
int expansion_animal_spawn(World *world, int region, int initial); /* expansion_animal_spawn 함수의 인자·반환형을 선언함 */
int expansion_animal_habitat(const World *world, int kind, int x, int y); /* expansion_animal_habitat 함수의 인자·반환형을 선언함 */
void expansion_terrain_costs(World *world); /* expansion_terrain_costs 함수의 인자·반환형을 선언함 */
int expansion_terrain_cost_at(const World *world, int index); /* expansion_terrain_cost_at 함수의 인자·반환형을 선언함 */
void expansion_promotion_tick(World *world); /* expansion_promotion_tick 함수의 인자·반환형을 선언함 */
void expansion_market_daily(World *world); /* expansion_market_daily 함수의 인자·반환형을 선언함 */
void expansion_arrival_join(World *world, Villager *villager); /* expansion_arrival_join 함수의 인자·반환형을 선언함 */
extern const CoreAnimalInfo EXP_ANIMALS[CORE_EXP_ANIMALS];
int expansion_center_distance(const Building *building, int x, int y); /* expansion_center_distance 함수의 인자·반환형을 선언함 */
int expansion_centers_distance(const Building *a, const Building *b); /* expansion_centers_distance 함수의 인자·반환형을 선언함 */
int expansion_working_count(const World *world, const Building *building); /* expansion_working_count 함수의 인자·반환형을 선언함 */
int expansion_working_present(const World *world, const Building *building, const Villager *villager); /* expansion_working_present 함수의 인자·반환형을 선언함 */
int expansion_labor_milli(const World *world, const Building *building); /* expansion_labor_milli 함수의 인자·반환형을 선언함 */
int expansion_sqrt_milli(int value); /* expansion_sqrt_milli 함수의 인자·반환형을 선언함 */
int expansion_service_base(const Building *building, int workers); /* expansion_service_base 함수의 인자·반환형을 선언함 */
int expansion_begin_work(World *world, Villager *villager, Building *building); /* expansion_begin_work 함수의 인자·반환형을 선언함 */
int expansion_agriculture_event(const World *world, int type); /* expansion_agriculture_event 함수의 인자·반환형을 선언함 */
int expansion_event_active(const World *world, int event); /* expansion_event_active 함수의 인자·반환형을 선언함 */
int expansion_service_shift(int type); /* expansion_service_shift 함수의 인자·반환형을 선언함 */
int expansion_trade_limit(const World *world); /* expansion_trade_limit 함수의 인자·반환형을 선언함 */
int expansion_trade_efficiency(const World *world); /* expansion_trade_efficiency 함수의 인자·반환형을 선언함 */
void expansion_choose_identity(World *world, Villager *villager); /* expansion_choose_identity 함수의 인자·반환형을 선언함 */
void expansion_raids_tick(World *world); /* expansion_raids_tick: 습격 진입·교전·퇴각 상태를 진행함 */
void expansion_raid_discover(World *world); /* expansion_raid_discover 함수의 인자·반환형을 선언함 */
int expansion_debug_town(World *world, int villagers, int enemies); /* expansion_debug_town 함수의 인자·반환형을 선언함 */
void expansion_raider_definitions(Defs *defs); /* expansion_raider_definitions 함수의 인자·반환형을 선언함 */
void expansion_raider_drops(World *w, int type, int enemy_id); /* expansion_raider_drops 함수의 인자·반환형을 선언함 */
void expansion_ensure_building_serials(World *w); /* expansion_ensure_building_serials: 건물 종류별 표시 일련번호를 보장함 */
void expansion_mood_event(World *w, Villager *v, int kind, int amount, int source, int cooldown, /* expansion_mood_event: 주민에게 기간이 있는 기분 변화를 적용함 */
                          int daily_cap); /* expansion_mood_event 함수의 후속 인자·출력 버퍼 형식을 지정함 */
int expansion_schedule(const World *w, const Villager *v, CoreWorkSchedule *out); /* expansion_schedule: 시설·주야간 근무조의 현재 일정을 계산함 */
int expansion_leisure(World *w, Villager *v); /* expansion_leisure 함수의 인자·반환형을 선언함 */
void expansion_leisure_reward(World *w, Villager *v, Building *b, int day); /* expansion_leisure_reward 함수의 인자·반환형을 선언함 */
int expansion_military(int type); /* expansion_military: 군사 시설 종류인지 확인함 */
int expansion_defend_damage(const Villager *v, int damage); /* expansion_defend_damage 함수의 인자·반환형을 선언함 */
int expansion_tower(int type); /* expansion_tower 함수의 인자·반환형을 선언함 */
int expansion_duty(World *w, Villager *v, Building *b); /* expansion_duty 함수의 인자·반환형을 선언함 */
void expansion_people_needs_tick(World *w, Villager *v); /* expansion_people_needs_tick 함수의 인자·반환형을 선언함 */
void expansion_gain_xp(Villager *v, int field, int type, int minutes); /* expansion_gain_xp 함수의 인자·반환형을 선언함 */
void expansion_initialize_shift(World *w, Building *b, Villager *v); /* expansion_initialize_shift 함수의 인자·반환형을 선언함 */
int expansion_production_factor(const World *w, const Building *b); /* expansion_production_factor 함수의 인자·반환형을 선언함 */
int expansion_recipe_plan(const World *w, const Building *b, int factor, int attendance, int constrained, /* 생산 레시피의 입력·출력·연료 계획을 구함 */
                          int *in, int *out, int *fuel);
int expansion_resource_budget(World *world, int64_t *extra_stone); /* expansion_resource_budget 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
