/* expansion_save.c — 확장 상태의 명시적 정수 직렬화·해시·범위 검사 */
#include "expansion.h"
#include "mem.h"
#include "text.h" /* text.h의 선언을 이용함 */
#include <errno.h>
#include <stddef.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>

typedef struct Field {
    size_t offset; /* 오프셋(offset) 저장 공간을 선언함 */
    int count;
} Field;
#define F(T, name, count) /* F 매크로의 인자와 치환식을 정의함 */ \
    { offsetof(T, name), count }
static const Field STATE[] = {
    F(ExpansionState, pending_arrivals, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, pending_total, 1),
    F(ExpansionState, pending_type, 1),
    F(ExpansionState, tax, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, tax_day, 1),
    F(ExpansionState, region_capacity, 30),
    F(ExpansionState, spawn_attempts, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, spawn_capacity_rejected, 1),
    F(ExpansionState, spawn_tile_rejected, 1),
    F(ExpansionState, spawn_species_rejected, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, travel_minutes, 1),
    F(ExpansionState, farm_minutes, 1),
    F(ExpansionState, last_travel_minutes, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, last_farm_minutes, 1),
    F(ExpansionState, report_arrivals, 1),
    F(ExpansionState, report_arrival_type, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, report_departures, 1),
    F(ExpansionState, report_floor8, 1),
    F(ExpansionState, report_deaths, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, death_mark, 1),
    F(ExpansionState, fuel_milli, 1),
    F(ExpansionState, magic_logs_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, fractional, 15),
    F(ExpansionState, trade_stock, 15),
    F(ExpansionState, trade_used, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, starter_waves, 1),
    F(ExpansionState, immigration_day, 1),
    F(ExpansionState, disaster_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, next_person_id, 1),
    F(ExpansionState, candidate_day, 1),
    F(ExpansionState, animal_count, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, next_animal_id, 1),
    F(ExpansionState, candidate_count, 1),
    F(ExpansionState, archive_count, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, last_arrival_day, 1),
    F(ExpansionState, refill_day, 1),
    F(ExpansionState, arrived_today, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, arrival_type, 1),
    F(ExpansionState, departures_today, 1),
    F(ExpansionState, blocked_floor8, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, promotion_state, 1),
    F(ExpansionState, promotion_target, 1),
    F(ExpansionState, promotion_remaining, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, trade_pressure, 15),
    F(ExpansionState, trade_remainder, 30),
    F(ExpansionState, trade_volume, 15), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, hub_visits, 1),
    F(ExpansionState, manor_visits, 1),
    F(ExpansionState, saved_travel_ticks, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, region_hunt_days, 360),
    F(ExpansionState, region_pressure_until, 30),
    F(ExpansionState, phantom_next_day, 6), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, next_raid_tick, 1),
    F(ExpansionState, plague_days, 1),
    F(ExpansionState, plague_cooldown, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, economic_event, 1),
    F(ExpansionState, economic_days, 1),
    F(ExpansionState, economic_cooldown, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, trade_capacity_milli, 1),
    F(ExpansionState, trade_capacity_carry, 1),
    F(ExpansionState, raid_drops, 15), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, summons_total, 1),
    F(ExpansionState, deferred_summons, 1),
    F(ExpansionState, market_staff_efficiency, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, market_staff_day, 1),
    F(ExpansionState, frontend_clock, 2),
    F(ExpansionState, last_immigration_edge, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, market_next_restock_day, 1),
    F(ExpansionState, phantom_second_day, 6),
    F(ExpansionState, clay_initialized, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, ore_budget_milli, 15),
    F(ExpansionState, ore_reference_tiles, 15),
    F(ExpansionState, wandering, (int)(sizeof(CoreWanderingMerchantView) / sizeof(int32_t))), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(ExpansionState, boat_count, 1),
    F(ExpansionState, next_type_serial, CORE_BLD_COUNT)};
static const Field BUILDING[] = {F(Building, rotation, 1), /* BUILDING[]: 배열·구조체 초기 항목을 지정함 */
                                 F(Building, completed_day, 1),
                                 F(Building, mode, 1),
                                 F(Building, mode_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, operating, 1),
                                 F(Building, blocked_reason, 1),
                                 F(Building, daily_work_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, crop_labor_milli, 1),
                                 F(Building, crop_year, 1),
                                 F(Building, crop_drought, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, pending_harvest_milli, 1),
                                 F(Building, harvest_expiry, 1),
                                 F(Building, processing_milli, 15), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, hunts_milli, 1),
                                 F(Building, shots, 1),
                                 F(Building, visits_today, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, crop_work_carry, 1),
                                 F(Building, actual_work_milli, 1),
                                 F(Building, agriculture_work_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, forestry_carry_milli, 1),
                                 F(Building, service_credit_milli, 1),
                                 F(Building, service_carry, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, breeding_progress, 7),
                                 F(Building, feed_milli, 1),
                                 F(Building, research_work_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, combat_until_tick, 1),
                                 F(Building, frontend_tower, 2),
                                 F(Building, battle_cooldown_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, type_serial, 1),
                                 F(Building, logging_cursor, 1),
                                 F(Building, combat_guard_id, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, damage_kind, 1),
                                 F(Building, damage_source, 1),
                                 F(Building, damage_tick, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, forecast_day, 1),
                                 F(Building, forecast_horizon, 1),
                                 F(Building, forecast_count, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, forecast_entries, 96),
                                 F(Building, harvest_deferred_lo, 1),
                                 F(Building, harvest_deferred_hi, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, annual_harvest_total, 1),
                                 F(Building, annual_harvest_released, 1),
                                 F(Building, annual_harvest_year, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Building, annual_harvest_day, 1),
                                 F(Building, forecast_meta, 96),
                                 F(Building, production, sizeof(CoreBuildingProductionView)/4)}; /* 필드 매크로의 형식·값 치환을 적용함 */
static const Field VILLAGER[] = {F(Villager, stats.agility, 1),
                                 F(Villager, initial_stats, 5),
                                 F(Villager, stat_xp, 5), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, skill_minutes, 12),
                                 F(Villager, contract_end_tick, 1),
                                 F(Villager, personal_id, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, water, 1),
                                 F(Villager, hygiene, 1),
                                 F(Villager, culture_until, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, culture_bonus, 1),
                                 F(Villager, visit_day, 1),
                                 F(Villager, inside_building, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, current_x_milli, 1),
                                 F(Villager, current_y_milli, 1),
                                 F(Villager, meal_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, happiness, 1),
                                 F(Villager, long_needs, 3),
                                 F(Villager, need_sums, 3), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, need_samples, 1),
                                 F(Villager, incoming, 1),
                                 F(Villager, leisure_days, 4), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, hunger_ticks, 1),
                                 F(Villager, hunger_event_day, 1),
                                 F(Villager, injury_tick, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, critical, 1),
                                 F(Villager, threat_raid, 1),
                                 F(Villager, mood_cause, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, death_mood_day, 1),
                                 F(Villager, death_mood_count, 1),
                                 F(Villager, hub_id, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, hub_revision, 1),
                                 F(Villager, hub_kind, 1),
                                 F(Villager, hub_job, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, hub_day, 1),
                                 F(Villager, xp_work_minutes, 12),
                                 F(Villager, work_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, work_day_minutes, 1),
                                 F(Villager, mood_fraction_milli, 1),
                                 F(Villager, healing_progress_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, slow_until_tick, 1),
                                 F(Villager, mood_source_kind, 1),
                                 F(Villager, mood_source_type, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, mood_recent, 96),
                                 F(Villager, mood_recent_cursor, 1),
                                 F(Villager, shift_sleep_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, mood_event_source, 1),
                                 F(Villager, frontend_actor, 20),
                                 F(Villager, battle_cooldown_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, xp_pending, 60),
                                 F(Villager, shift_kind, 1),
                                 F(Villager, shift_changed_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, shift_adapt_days, 1),
                                 F(Villager, duty_minutes, 1),
                                 F(Villager, duty_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, mission, 1),
                                 F(Villager, mission_target, 1),
                                 F(Villager, mission_waypoint, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, mission_next_tick, 1),
                                 F(Villager, leisure_building, 1),
                                 F(Villager, leisure_elapsed, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, leisure_duration, 1),
                                 F(Villager, leisure_day, 1),
                                 F(Villager, education_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, walk_origin_x, 1),
                                 F(Villager, walk_origin_y, 1),
                                 F(Villager, walk_reward_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, mood_ticks, 32),
                                 F(Villager, mood_counts, 32),
                                 F(Villager, mood_day, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, mood_event_tick, 1),
                                 F(Villager, mood_event_amount, 1),
                                 F(Villager, thirst_stage, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, hunger_stage, 1),
                                 F(Villager, damage_kind, 1),
                                 F(Villager, damage_source, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, departure_reason, 1),
                                 F(Villager, departure_approved, 1),
                                 F(Villager, departure_tick, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                                 F(Villager, boat_port_id, 1),
                                 F(Villager, hunt_retreat_reason, 1)};
static const Field TILE[] = {F(CoreExpansionTileView, biome, 1), /* TILE[]: 배열·구조체 초기 항목을 지정함 */
                             F(CoreExpansionTileView, tree_kind, 1),
                             F(CoreExpansionTileView, tree_age, 1),
                             F(CoreExpansionTileView, tree_logs_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(CoreExpansionTileView, tree_used_milli, 1),
                             F(CoreExpansionTileView, regrow_milli, 1),
                             F(CoreExpansionTileView, ore_kind, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(CoreExpansionTileView, ore_milli, 1),
                             F(CoreExpansionTileView, water_id, 1),
                             F(CoreExpansionTileView, explored, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(CoreExpansionTileView, stone_milli, 1),
                             F(CoreExpansionTileView, rock_variant, 1),
                             F(CoreExpansionTileView, clay_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(CoreExpansionTileView, clay_initial_milli, 1),
                             F(CoreExpansionTileView, clay_shore_percent, 1)};
static const Field ANIMAL[] = {F(CoreAnimalView, id, 1), /* ANIMAL[]: 배열·구조체 초기 항목을 지정함 */
                               F(CoreAnimalView, kind, 1),
                               F(CoreAnimalView, x_milli, 1),
                               F(CoreAnimalView, y_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, hp, 1),
                               F(CoreAnimalView, age, 1),
                               F(CoreAnimalView, owner, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, breed_day, 1),
                               F(CoreAnimalView, starve_days, 1),
                               F(CoreAnimalView, alive, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, region, 1),
                               F(CoreAnimalView, attack_tick, 1),
                               F(CoreAnimalView, target_id, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, retaliate_id, 1),
                               F(CoreAnimalView, move_acc, 1),
                               F(CoreAnimalView, attack_remaining_milli, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, threat_until_tick, 1),
                               F(CoreAnimalView, attack_cooldown_milli, 1),
                               F(CoreAnimalView, attacker_kind, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, attacker_id, 1),
                               F(CoreAnimalView, retaliation_until, 1),
                               F(CoreAnimalView, phantom_slot, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                               F(CoreAnimalView, last_land_biome, 1),
                               F(CoreAnimalView, production, sizeof(CoreBuildingProductionView)/4),
                               F(CoreAnimalView, production_owner, 1)}; /* 필드 매크로의 형식·값 치환을 적용함 */
static const Field CANDIDATE[] = {F(CoreCandidateView, person_id, 1), F(CoreCandidateView, fee, 1),
                                  F(CoreCandidateView, field, 1),     F(CoreCandidateView, age, 1),
                                  F(CoreCandidateView, stats, 5),     F(CoreCandidateView, initial, 5), /* 필드 매크로의 형식·값 치환을 적용함 */
                                  F(CoreCandidateView, xp, 5),        F(CoreCandidateView, skills, 12),
                                  F(CoreCandidateView, traits, 2),    F(CoreCandidateView, hired, 1),
                                  F(CoreCandidateView, sex, 1),       F(CoreCandidateView, appearance, 1)}; /* 필드 매크로의 형식·값 치환을 적용함 */
static const Field BOAT[] = {{0, (int)(sizeof(CoreBoatView) / sizeof(int32_t))}};
static const Field PROJECTILE[] = {{0, 13}};
static const Field RAID[] = {F(Raid, id, 1), /* RAID[]: 배열·구조체 초기 항목을 지정함 */
                             F(Raid, type, 1),
                             F(Raid, direction, 1),
                             F(Raid, spawn_x, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(Raid, spawn_y, 1),
                             F(Raid, started_tick, 1),
                             F(Raid, enemy_count, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(Raid, killed, 1),
                             F(Raid, escaped, 1),
                             F(Raid, stolen, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(Raid, fallen, 1),
                             F(Raid, phase, 1),
                             F(Raid, assault_end_tick, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
                             F(Raid, initial_count, 1),
                             F(Raid, first_discovered, 1),
                             F(Raid, initial_types, 28)}; /* 필드 매크로의 형식·값 치환을 적용함 */
static const Field ENEMY[] = {
    F(Enemy, id, 1),     F(Enemy, type, 1),
    F(Enemy, state, 1),  F(Enemy, summoner_id, 1), /* 필드 매크로의 형식·값 치환을 적용함 */
    F(Enemy, looted, 1), F(Enemy, runtime, (int)(sizeof(CoreEnemyRuntime) / sizeof(int32_t)))};
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
static int32_t get_int(const void *object, size_t offset) { /* int 처리를 조회함 */
    int32_t value;
    memcpy(&value, (const char *)object + offset, sizeof(value));
    return value; /* 값(value) 반환 */
}
static void write_fields(FILE *f, const void *object, const Field *fields, int count) { /* fields 처리를 기록함 */
    int i, j; /* i·j 저장 공간을 선언함 */
    for (i = 0; i < count; i++)
        for (j = 0; j < fields[i].count; j++)
            fprintf(f, ",%d", (int)get_int(object, fields[i].offset + (size_t)j * 4)); /* 지정 스트림에 서식 문자열을 기록함 */
}
static uint64_t hash_int(uint64_t hash, int32_t value) { /* 해시 int 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < 4; i++) {
        hash ^= (uint8_t)((uint32_t)value >> (i * 8));
        hash *= UINT64_C(1099511628211); /* 해시(hash): UINT64_C 반환값 곱함 */
    }
    return hash; /* 해시(hash) 반환 */
}
static uint64_t hash_fields(uint64_t hash, const void *object, const Field *fields, int count) { /* 해시 fields 관련 처리를 수행함 */
    int i, j; /* i·j 저장 공간을 선언함 */
    for (i = 0; i < count; i++)
        for (j = 0; j < fields[i].count; j++)
            hash = hash_int(hash, get_int(object, fields[i].offset + (size_t)j * 4)); /* 해시(hash): hash_int 반환값 저장 */
    return hash;
}
int expansion_save(FILE *f, const World *w) { /* 저장 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    int i;
    if (!e) /* 확장 상태(e) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_OK;
    fputs("[expansion]\nstate=1", f);
    write_fields(f, e, STATE, COUNT(STATE)); /* fields 처리를 기록함 (write_fields) */
    fputc('\n', f);
    for (i = 0; i < e->boat_count; i++) {
        fprintf(f, "boat=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, &e->boats[i], BOAT, COUNT(BOAT));
        fputc(10, f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (i = 0; i < e->frontend_clock[1]; i++) {
        fprintf(f, "projectile=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, e->frontend_projectiles[i], PROJECTILE, COUNT(PROJECTILE));
        fputc('\n', f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    fputs("raid=1", f);
    write_fields(f, &w->threat.raid, RAID, COUNT(RAID)); /* fields 처리를 기록함 (write_fields) */
    fputc('\n', f);
    for (i = 0; i < w->threat.raid.enemy_count; i++) {
        fprintf(f, "enemy=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, &w->threat.raid.enemies[i], ENEMY, COUNT(ENEMY));
        fputc('\n', f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (i = 0; i < e->cells; i++) {
        fprintf(f, "tile=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, &e->tiles[i], TILE, COUNT(TILE));
        fputc('\n', f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (i = 0; i < w->building_count; i++) {
        fprintf(f, "building=%d", w->buildings[i]->id); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, w->buildings[i], BUILDING, COUNT(BUILDING));
        fputc('\n', f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (i = 0; i < w->villager_count; i++) {
        fprintf(f, "villager=%d", w->villagers[i]->id); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, w->villagers[i], VILLAGER, COUNT(VILLAGER));
        fputc('\n', f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (i = 0; i < e->animal_count; i++) {
        fprintf(f, "animal=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, &e->animals[i], ANIMAL, COUNT(ANIMAL));
        fputc('\n', f); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (i = 0; i < e->candidate_count; i++) {
        fprintf(f, "candidate=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, &e->candidates[i], CANDIDATE, COUNT(CANDIDATE));
        fprintf(f, ",%s\n", e->candidates[i].name); /* 지정 스트림에 서식 문자열을 기록함 */
    }
    for (i = 0; i < e->archive_count; i++) {
        fprintf(f, "archive=%d", i); /* 지정 스트림에 서식 문자열을 기록함 */
        write_fields(f, &e->archive[i], CANDIDATE, COUNT(CANDIDATE));
        fprintf(f, ",%s\n", e->archive[i].name); /* 지정 스트림에 서식 문자열을 기록함 */
    }
    return ferror(f) ? CORE_ERR_FILE_IO : CORE_OK; /* ferror(f) ? CORE_ERR_FILE_IO : CORE_OK 반환 */
}
static int read_int(char **cursor, int32_t *out, int comma) { /* read_int: 현재 입력 필드를 정수로 읽음 */
    char *end; /* 끝점(end) 저장 공간을 선언함 */
    long value;
    if (comma) {
        if (**cursor != ',') /* **cursor != ',' 조건에 따라 분기함 */
            return 0;
        (*cursor)++; /* if의 조건식에 (*cursor)++ 항목을 결합함 */
    }
    if (!**cursor || **cursor == ' ' || **cursor == '\t')
        return 0; /* 0 반환 */
    errno = 0;
    value = strtol(*cursor, &end, 10);
    if (errno || end == *cursor || value < INT32_MIN || value > INT32_MAX) /* errno || end == *cursor || value < INT32_MIN || value > INT32_MAX 조건에 따라 분기함 */
        return 0;
    *out = (int32_t)value;
    *cursor = end; /* 커서(cursor): 끝점(end) 저장 */
    return 1;
}
static int read_fields(char **cursor, void *object, const Field *fields, int count) { /* fields 처리를 읽음 */
    int i, j;
    for (i = 0; i < count; i++)
        for (j = 0; j < fields[i].count; j++) { /* j = 0부터 j < fields[i].count 동안 반복함 */
            int32_t value;
            if (!read_int(cursor, &value, 1))
                return 0; /* 0 반환 */
            memcpy((char *)object + fields[i].offset + (size_t)j * 4, &value, 4);
        }
    return 1; /* 1 반환 */
}
int expansion_load_line(World *w, const char *key, char *value) { /* 줄 처리를 불러옴 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int32_t index;
    char *cursor = value;
    if (!e || !read_int(&cursor, &index, 0)) /* !e || !read_int(&cursor, &index, 0) 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    if (strcmp(key, "state") == 0) {
        if (e->load_mask || index != 1 || !read_fields(&cursor, e, STATE, COUNT(STATE)-1) || /* e->load_mask || index != 1 || !read_fields(&cursor, e, STATE, COUNT(STATE)-1) || 조건에 따라 분기함 */
            !read_fields(&cursor, e, (Field[]){{offsetof(ExpansionState, next_type_serial), w->load_version == 16 ? 73 : w->load_version == 17 ? 76 : CORE_BLD_COUNT}}, 1) || *cursor)
            return CORE_ERR_FORMAT;
        if (e->animal_count < 0 || e->animal_count > CORE_EXP_MAX_ANIMALS || e->candidate_count < 0 || /* e->animal_count < 0 || e->animal_count > CORE_EXP_MAX_ANIMALS || e->candidate_count < 0 || 조건에 따라 분기함 */
            e->candidate_count > 15 || e->archive_count < 0 || e->archive_count > 64 || e->boat_count < 0 ||
            e->boat_count > CORE_EXP_MAX_BOATS || e->frontend_clock[0] < 0 || e->frontend_clock[0] > 10000 ||
            e->frontend_clock[1] < 0 || e->frontend_clock[1] > 512) /* if의 조건식에 e->frontend_clock[1] < 0 || e->frontend_clock[1] > 512) 항목을 결합함 */
            return CORE_ERR_FORMAT;
        e->load_mask = 1;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (!e->load_mask)
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    if (strcmp(key, "boat") == 0) {
        if (index != e->loaded_boats || index >= e->boat_count ||
            !read_fields(&cursor, &e->boats[index], BOAT, COUNT(BOAT)) || *cursor) /* if의 조건식에 !read_fields(&cursor, &e->boats[index], BOAT, COUNT(BOAT)) || *cursor) 항목을 결합함 */
            return CORE_ERR_FORMAT;
        e->loaded_boats++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "raid") == 0) {
        Raid *r = &w->threat.raid; /* r: 초기값으로 &w->threat.raid 이용 */
        if (index != 1 || (e->load_mask & 2) || !read_fields(&cursor, r, RAID, COUNT(RAID)) || *cursor ||
            r->enemy_count < 0 || r->enemy_count > 10000)
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        e->load_mask |= 2;
        if (r->enemy_count) {
            r->enemies = mem_calloc((size_t)r->enemy_count, sizeof(*r->enemies)); /* r의 적목록(enemies): 추적 가능한 0 초기화 메모리 저장 */
            if (!r->enemies)
                return CORE_ERR_OUT_OF_MEMORY;
            r->enemy_capacity = r->enemy_count; /* r의 적 용량(enemy_capacity): r의 적 개수(enemy_count) 저장 */
        }
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "enemy") == 0) {
        Raid *r = &w->threat.raid; /* r: 초기값으로 &w->threat.raid 이용 */
        if (!(e->load_mask & 2) || index != e->loaded_enemies || index >= r->enemy_count || !r->enemies ||
            !read_fields(&cursor, &r->enemies[index], ENEMY, COUNT(ENEMY)) || *cursor)
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        e->loaded_enemies++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "projectile") == 0) {
        if (index != e->loaded_projectiles || index >= e->frontend_clock[1] || index >= 512 || /* index != e->loaded_projectiles || index >= e->frontend_clock[1] || index >= 512 || 조건에 따라 분기함 */
            !read_fields(&cursor, e->frontend_projectiles[index], PROJECTILE, COUNT(PROJECTILE)) || *cursor)
            return CORE_ERR_FORMAT;
        e->loaded_projectiles++; /* e의 불러옴 projectiles(loaded_projectiles)를 1 증가시킴 */
        return CORE_OK;
    }
    if (strcmp(key, "tile") == 0) { /* strcmp(key, "tile") == 0 조건에 따라 분기함 */
        if (index < 0 || index >= e->cells || e->visible[index] ||
            !read_fields(&cursor, &e->tiles[index], TILE, COUNT(TILE)) || *cursor)
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        e->visible[index] = 1;
        e->loaded_cells++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "building") == 0) {
        Building *b = entity_find_building(w, index); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
        if (!b || b->expansion_loaded || !read_fields(&cursor, b, BUILDING, COUNT(BUILDING)-(w->load_version<18?1:0)) || *cursor)
            return CORE_ERR_FORMAT;
        if(w->load_version<18)memset(&b->production,0,sizeof(b->production)); /* w->load_version<18 조건에 따라 분기함 */
        b->expansion_loaded = 1;
        e->loaded_buildings++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "villager") == 0) {
        Villager *v = entity_find_villager(w, index); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
        if (!v || v->expansion_loaded || !read_fields(&cursor, v, VILLAGER, COUNT(VILLAGER)) || *cursor)
            return CORE_ERR_FORMAT;
        v->expansion_loaded = 1; /* v의 확장규칙 불러옴(expansion_loaded): 1 저장 */
        e->loaded_villagers++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "animal") == 0) {
        if (index != e->loaded_animals || index >= e->animal_count || /* index != e->loaded_animals || index >= e->animal_count || 조건에 따라 분기함 */
            !read_fields(&cursor, &e->animals[index], ANIMAL, COUNT(ANIMAL)-(w->load_version<18?2:0)) || *cursor)
            return CORE_ERR_FORMAT;
        e->loaded_animals++; /* e의 불러옴 동물목록(loaded_animals)를 1 증가시킴 */
        return CORE_OK;
    }
    if (strcmp(key, "candidate") == 0 || strcmp(key, "archive") == 0) { /* strcmp(key, "candidate") == 0 || strcmp(key, "archive") == 0 조건에 따라 분기함 */
        int archive = strcmp(key, "archive") == 0;
        int *loaded = archive ? &e->loaded_archive : &e->loaded_candidates;
        CoreCandidateView *c; /* 이주 후보(c) 저장 공간을 선언함 */
        if (index != *loaded || index >= (archive ? e->archive_count : e->candidate_count))
            return CORE_ERR_FORMAT;
        c = archive ? &e->archive[index] : &e->candidates[index]; /* 이주 후보(c): archive ? &e->archive[index] : &e->candidates[index] 저장 */
        if (!read_fields(&cursor, c, CANDIDATE, COUNT(CANDIDATE)) || *cursor++ != ',' ||
            !text_is_valid_name(cursor, CORE_NAME_BYTES))
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        strcpy(c->name, cursor);
        (*loaded)++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}
int expansion_finish_load(World *w) { /* 불러오기 처리를 마무리함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    if (!e->load_mask || e->loaded_cells != e->cells || e->loaded_animals != e->animal_count ||
        e->loaded_candidates != e->candidate_count || e->loaded_archive != e->archive_count ||
        e->loaded_buildings != w->building_count || e->loaded_villagers != w->villager_count) /* if의 조건식에 e->loaded_buildings != w->building_count || e->loaded_villagers != w->vill… 항목을 결합함 */
        return CORE_ERR_FORMAT;
    if (e->load_mask != 3 || e->loaded_boats != e->boat_count ||
        e->loaded_projectiles != e->frontend_clock[1] || e->loaded_enemies != w->threat.raid.enemy_count || /* if의 조건식에 e->loaded_projectiles != e->frontend_clock[1] || e->loaded_enemies != w->t… 항목을 결합함 */
        e->clay_initialized != 1)
        return CORE_ERR_FORMAT;
    if (expansion_validate(w)) /* expansion_validate(w) 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    w->bank.individual_limits = 1;
    expansion_capacity(w); /* 건물·연구를 반영한 자원 저장 상한을 갱신함 */
    expansion_water_bodies(w);
    expansion_rebuild(w);
    expansion_ecology_restore(w); /* 저장된 동물 지역을 그대로 (위치로 다시 정하지 않음) */
    expansion_visibility_cache(w, 0);
    return CORE_OK; /* 성공 코드를 반환함 */
}
uint64_t expansion_hash(const World *w, uint64_t hash) { /* 해시 관련 처리를 수행함 */
    const ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    hash = hash_int(hash, 1);
    hash = hash_fields(hash, e, STATE, COUNT(STATE));
    for (int i = 0; i < e->boat_count; i++) /* int i = 0부터 i < e->boat_count 동안 반복함 */
        hash = hash_fields(hash, &e->boats[i], BOAT, COUNT(BOAT));
    for (int i = 0; i < e->frontend_clock[1]; i++)
        hash = hash_fields(hash, e->frontend_projectiles[i], PROJECTILE, COUNT(PROJECTILE)); /* 해시(hash): hash_fields 반환값 저장 */
    hash = hash_fields(hash, &w->threat.raid, RAID, COUNT(RAID));
    for (int i = 0; i < w->threat.raid.enemy_count; i++)
        hash = hash_fields(hash, &w->threat.raid.enemies[i], ENEMY, COUNT(ENEMY)); /* 해시(hash): hash_fields 반환값 저장 */
    for (int i = 0; i < e->cells; i++)
        hash = hash_fields(hash, &e->tiles[i], TILE, COUNT(TILE));
    for (int i = 0; i < w->building_count; i++) /* int i = 0부터 i < w->building_count 동안 반복함 */
        hash = hash_fields(hash, w->buildings[i], BUILDING, COUNT(BUILDING));
    for (int i = 0; i < w->villager_count; i++)
        hash = hash_fields(hash, w->villagers[i], VILLAGER, COUNT(VILLAGER)); /* 해시(hash): hash_fields 반환값 저장 */
    for (int i = 0; i < e->animal_count; i++)
        hash = hash_fields(hash, &e->animals[i], ANIMAL, COUNT(ANIMAL));
    for (int i = 0; i < e->candidate_count + e->archive_count; i++) { /* int i = 0부터 i < e->candidate_count + e->archive_count 동안 반복함 */
        const CoreCandidateView *c =
            i < e->candidate_count ? &e->candidates[i] : &e->archive[i - e->candidate_count];
        const unsigned char *s = (const unsigned char *)c->name; /* s: 초기값으로 (const unsigned char *)c->name 이용 */
        hash = hash_fields(hash, c, CANDIDATE, COUNT(CANDIDATE));
        while (*s) {
            hash ^= *s++; /* 해시(hash): *s++ 비트를 반전함 */
            hash *= UINT64_C(1099511628211); /* 해시(hash): UINT64_C 반환값 곱함 */
        }
    }
    return hash; /* 해시(hash) 반환 */
}
static int validate_production(const CoreBuildingProductionView *p) { /* 생산 처리를 검증함 */
    const unsigned char *bytes=(const unsigned char *)p;int bad=0; /* 바이트수(bytes): 초기값으로 (const unsigned char *)p;int bad=0 이용 */
    for(size_t i=0;i<sizeof(*p);i+=4){int32_t n;memcpy(&n,bytes+i,4);bad+=n<0;}
    bad+=p->valid_today>1 || p->valid_yesterday>1 || p->operate_minutes_today>1440 || p->operate_minutes_yesterday>1440;
    return bad; /* bad 반환 */
}
int expansion_validate(const World *w) { /* 검증 관련 처리를 수행함 */
    const ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int bad = 0, i, j;
    if (!e || e->cells != w->grid.width * w->grid.height || !e->tiles || w->rank < 0 || w->rank > 5 ||
        w->clock.tick < 0 || !world_keep(w)) /* if의 조건식에 w->clock.tick < 0 || !world_keep(w)) 항목을 결합함 */
        return 1;
    bad += e->boat_count < 0 || e->boat_count > CORE_EXP_MAX_BOATS || e->clay_initialized < 0 ||
           e->clay_initialized > 1; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    for (i = 0; i < e->cells; i++) {
        const CoreExpansionTileView *t = &e->tiles[i];
        bad += t->clay_milli < 0 || t->clay_initial_milli < 0 || t->clay_milli > t->clay_initial_milli || /* bad: t->clay_milli < 0 || t->clay_initial_milli < 0 || t->clay_milli > t->clay… 더함 */
               t->clay_initial_milli > 952000 ||
               (e->clay_initialized && t->clay_shore_percent != 100 && t->clay_shore_percent != 120 &&
                t->clay_shore_percent != 140); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    }
    const CoreWanderingMerchantView *m = &e->wandering;
    bad += m->state < 0 || m->state > CORE_MERCHANT_REPATH || m->offer_count < 0 || m->offer_count > 6 || /* bad: m->state < 0 || m->state > CORE_MERCHANT_REPATH || m->offer_count < 0 || … 더함 */
           m->rank < 0 || m->rank > 5 || m->visit_id < 0 || m->last_nonce < 0;
    for (i = 0; i < 6; i++)
        bad += m->remaining[i] < 0 || m->remaining[i] > 3 || m->recipe_ids[i] < 0 || /* bad: m->remaining[i] < 0 || m->remaining[i] > 3 || m->recipe_ids[i] < 0 || 더함 */
               m->recipe_ids[i] > core_expansion_barter_count();
    if (m->offer_count) {
        int mana = 0; /* 마정석(mana): 초기값으로 0 이용 */
        bad += m->rank < 1 || m->offer_count != (int[]){0, 3, 4, 5, 5, 6}[exp_clamp(m->rank, 0, 5)];
        for (i = 0; i < m->offer_count && i < 6; i++) {
            CoreBarterRecipe recipe; /* recipe 저장 공간을 선언함 */
            if (core_expansion_barter_recipe(m->recipe_ids[i], &recipe) != CORE_OK) {
                bad++;
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            mana += recipe.get_resource == CORE_RES_MANA;
            bad += recipe.rank > m->rank || m->remaining[i] > recipe.max_uses; /* bad: recipe.rank > m->rank || m->remaining[i] > recipe.max_uses 더함 */
            for (j = i + 1; j < m->offer_count && j < 6; j++)
                bad += m->recipe_ids[i] == m->recipe_ids[j]; /* bad: m->recipe_ids[i] == m->recipe_ids[j] 더함 */
        }
        bad += mana != (int[]){0, 1, 1, 2, 2, 3}[exp_clamp(m->rank, 0, 5)]; /* bad: mana != (int[]){0, 1, 1, 2, 2, 3}[exp_clamp(m->rank, 0, 5)] 더함 */
    }
    bad += m->next_target_tick < 0 || m->arrived_tick < 0 || m->expires_tick < 0 || m->retry_tick < 0 ||
           m->barter_mana < 0; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    if (m->state != CORE_MERCHANT_DORMANT)
        bad += m->x_milli < 0 || m->y_milli < 0 || m->x_milli >= w->grid.width * 1000 ||
               m->y_milli >= w->grid.height * 1000 || !grid_in_bounds(&w->grid, m->target_x, m->target_y) || /* if의 조건식에 m->y_milli >= w->grid.height * 1000 || !grid_in_bounds(&w->grid, m->target… 항목을 결합함 */
               m->visit_id < 1 || m->offer_count < 1;
    if (m->state == CORE_MERCHANT_TRADING)
        bad += m->expires_tick != m->arrived_tick + 432; /* bad: m->expires_tick != m->arrived_tick + 432 더함 */
    for (i = 0; i < w->villager_count; i++) {
        const Villager *v = w->villagers[i];
        bad += v->departure_reason < 0 || v->departure_reason > CORE_DEPART_EXPEL || /* bad: v->departure_reason < 0 || v->departure_reason > CORE_DEPART_EXPEL || 더함 */
               v->departure_approved < 0 || v->departure_approved > 1 || v->departure_tick < 0;
    }
    for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
        const Building *b = w->buildings[i];
        bad += b->forecast_horizon < 0 || b->forecast_horizon > 48 || b->forecast_count < 0 ||
               b->forecast_count > CORE_EXP_FORECAST_MAX; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    }
    for (i = 0; i < e->boat_count && i < CORE_EXP_MAX_BOATS; i++) {
        const CoreBoatView *b = &e->boats[i]; /* 어선 정보(b): 초기값으로 &e->boats[i] 이용 */
        bad += b->crew_count < 0 || b->crew_count > 2 || b->slot < 0 || b->slot > 1 || b->state < 0 ||
               b->state > 4 || b->boat_kind < 0 || b->boat_kind > 1 || b->fishing_phase < 0 ||
               b->fishing_phase > 5 || b->phase_milli < 0 || b->phase_milli >= 2800 || b->cruise_ticks < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
               b->cruise_ticks > 6;
        if (b->crew_count > 0) {
            bad += b->x_milli < 0 || b->y_milli < 0 || b->x_milli >= w->grid.width * 1000 || /* bad: b->x_milli < 0 || b->y_milli < 0 || b->x_milli >= w->grid.width * 1000 || 더함 */
                   b->y_milli >= w->grid.height * 1000 || b->previous_x_milli < 0 ||
                   b->previous_y_milli < 0 || b->previous_x_milli >= w->grid.width * 1000 ||
                   b->previous_y_milli >= w->grid.height * 1000 || b->facing < 0 || b->facing > 3 || /* if의 조건식에 b->previous_y_milli >= w->grid.height * 1000 || b->facing < 0 || b->facing… 항목을 결합함 */
                   b->water_id < 1;
            for (int k = 0; k < b->crew_count && k < 2; k++) {
                const Villager *v = entity_find_villager(w, b->crew[k]); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
                bad += !v || (v && v->boat_port_id != b->port_id);
                for (int ii = 0; ii <= i; ii++)
                    for (int kk = 0; kk < e->boats[ii].crew_count && kk < 2; kk++) /* int kk = 0부터 kk < e->boats[ii].crew_count && kk < 2 동안 반복함 */
                        if (ii != i || kk != k)
                            bad += b->crew[k] == e->boats[ii].crew[kk]; /* bad: b->crew[k] == e->boats[ii].crew[kk] 더함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    bad += e->plague_days < 0 || e->plague_days > 6 || e->plague_cooldown < 0 || e->plague_cooldown > 12 ||
           e->economic_days < 0 || e->economic_days > 6 || e->economic_cooldown < 0 ||
           e->economic_cooldown > 3 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           (e->economic_event != 0 && e->economic_event != CORE_NATURE_MINE_COLLAPSE &&
            e->economic_event != CORE_NATURE_TRADE_BOOM) ||
           ((e->economic_event == 0) != (e->economic_days == 0)) || e->trade_capacity_milli < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           e->trade_capacity_milli > 260000 || e->trade_capacity_carry < 0 ||
           e->trade_capacity_carry >= 1360800 || e->next_raid_tick < 0;
    bad += e->tax < 1 || e->tax > 4 || e->fuel_milli < 0 || e->fuel_milli >= EXPANSION_COAL_FUEL_MILLI || /* bad: e->tax < 1 || e->tax > 4 || e->fuel_milli < 0 || e->fuel_milli >= EXPANSI… 더함 */
           e->magic_logs_milli < 0 || e->magic_logs_milli > expansion_bank_have(w, CORE_RES_LOGS);
    bad += e->last_arrival_day < 0 || e->refill_day < 0 || e->pending_arrivals < 0 ||
           e->pending_arrivals > 7 || e->pending_total < 0 || e->pending_total > 7 || e->pending_type < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           e->pending_type > 3 || e->promotion_state < 0 || e->promotion_state > 1 ||
           e->promotion_target < 0 || e->promotion_target > 5 || e->promotion_remaining < 0 ||
           e->promotion_remaining > 144 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           (e->promotion_state && (e->promotion_target != w->rank + 1 || e->promotion_remaining == 0));
    for (i = 0; i < 15; i++)
        bad += e->trade_pressure[i] < -500 || e->trade_pressure[i] > 500; /* bad: e->trade_pressure[i] < -500 || e->trade_pressure[i] > 500 더함 */
    for (i = 0; i < 30; i++) {
        bad += e->region_capacity[i] < 8 || e->region_capacity[i] > 95;
        bad += /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            e->trade_remainder[i] < 0 || e->trade_remainder[i] >= 1000000 || e->region_pressure_until[i] < 0;
        for (j = 0; j < 12; j++)
            bad += e->region_hunt_days[i][j] < 0 || e->region_hunt_days[i][j] > CORE_EXP_MAX_ANIMALS; /* bad: e->region_hunt_days[i][j] < 0 || e->region_hunt_days[i][j] > CORE_EXP_MAX… 더함 */
    }
    if (e->animal_count < 0 || e->animal_count > CORE_EXP_MAX_ANIMALS || e->candidate_count < 0 ||
        e->candidate_count > 15 || e->archive_count < 0 || e->archive_count > 64) /* if의 조건식에 e->candidate_count > 15 || e->archive_count < 0 || e->archive_count > 64) 항목을 결합함 */
        return bad + 1;
    bad += e->starter_waves < 0 || e->starter_waves > 2 || e->immigration_day < 0 ||
           e->immigration_day > CLOCK_MAX_DAYS || e->next_person_id < 1 || e->next_animal_id < 1 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           e->trade_used < 0 || e->trade_used > 325;
    bad += e->market_staff_efficiency < 0 || e->market_staff_efficiency > 750 || e->market_staff_day < 0;
    if (e->frontend_clock[0] < 0 || e->frontend_clock[0] > 10000 || e->frontend_clock[1] < 0 || /* e->frontend_clock[0] < 0 || e->frontend_clock[0] > 10000 || e->frontend_clock[1] < 0 || 조건에 따라 분기함 */
        e->frontend_clock[1] > 512)
        return bad + 1;
    for (i = 0; i < e->frontend_clock[1]; i++) /* i = 0부터 i < e->frontend_clock[1] 동안 반복함 */
        bad += e->frontend_projectiles[i][5] < 1;
    for (i = 0; i < 15; i++)
        bad += w->bank.amount[i] < 0 || w->bank.amount[i] > ECO_MAX_AMOUNT || e->fractional[i] < 0 || /* bad: w->bank.amount[i] < 0 || w->bank.amount[i] > ECO_MAX_AMOUNT || e->fractio… 더함 */
               e->fractional[i] >= 1000 || e->trade_stock[i] < 0 || e->trade_stock[i] > 1000000;
    for (i = 0; i < e->cells; i++) {
        const CoreExpansionTileView *t = &e->tiles[i]; /* 타일 정보(t): 초기값으로 &e->tiles[i] 이용 */
        bad += t->stone_milli < 0 || t->rock_variant < 0 || t->rock_variant > 3;
        bad += t->biome < 0 || t->biome > 9 || t->tree_kind < 0 || t->tree_kind > 4 || t->tree_age < 0 ||
               t->tree_age > 112000 || t->tree_logs_milli < 0 || t->tree_logs_milli > 50000 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
               t->regrow_milli < 0 || t->regrow_milli > 60000 || t->tree_used_milli < 0 ||
               t->tree_used_milli > 50000 || t->ore_kind < -1 || t->ore_kind >= 15 || t->ore_milli < 0 ||
               t->ore_milli > 1800000 || t->explored < 0 || t->explored > 1 || w->grid.road[i] > 4; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    }
    for (i = 0; i < w->building_count; i++) {
        const Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        const BuildingDef *d = world_building_def(w, b->type);
        if (!d) {
            bad++; /* bad를 1 증가시킴 */
            continue;
        }
        int shape_ok=(b->w==((b->rotation&1)?d->h:d->w) && b->h==((b->rotation&1)?d->w:d->h)) /* shape 성공여부(shape_ok): 초기값으로 (b->w==((b->rotation&1)?d->h:d->w) && b->h==((b->rotation&1)?d->w:d->h)) 이용 */
                     || expansion_previous_mine_shape(b,d); /* 충돌한 이전 광산의 점유는 보존함 */
        bad += b->rotation < 0 || b->rotation > 3 || !shape_ok || b->x < 1 || b->y < 1 ||
               b->x + b->w >= w->grid.width || b->y + b->h >= w->grid.height ||
               b->worker_count > d->worker_slots || b->resident_count > d->resident_slots || b->hp < 0 || /* b->worker_count > d->worker_slots || b->resident_count > d->resident_slots || b->hp < 0 || 식의 인자·연산을 이어 구성함 */
               b->hp > d->max_hp || b->daily_work_milli < 0 || b->crop_labor_milli < 0 ||
               b->pending_harvest_milli < 0 || b->pending_harvest_milli > 50000000 || b->mode < 0 ||
               b->mode > 1; /* b->mode > 1 식의 인자·연산을 이어 구성함 */
        bad += b->crop_work_carry < 0 || b->crop_work_carry >= 100000 || b->actual_work_milli < 0 || /* bad: b->crop_work_carry < 0 || b->crop_work_carry >= 100000 || b->actual_work_… 더함 */
               b->agriculture_work_milli < 0 || b->service_credit_milli < 0 ||
               b->service_credit_milli > 1000000 || b->service_carry < 0 || b->service_carry >= 1360800 ||
               b->forestry_carry_milli < 0 || b->forestry_carry_milli >= 1000 || b->feed_milli < 0; /* b->forestry_carry_milli < 0 || b->forestry_carry_milli >= 1000 || b->feed_milli < 0 식의 인자·연산을 이어 구성함 */
        bad+=validate_production(&b->production);
        for (j = 0; j < CORE_EXP_LIVESTOCK; j++)
            bad += b->breeding_progress[j] < 0 || /* bad: b->breeding_progress[j] < 0 || 더함 */
                   b->breeding_progress[j] > (int[]){24, 12, 16, 8, 16, 20, 12}[j] * 1000;
        bad += b->harvest_deferred_hi < 0 || b->annual_harvest_total < 0 || b->annual_harvest_released < 0 ||
               b->annual_harvest_released > b->annual_harvest_total || b->annual_harvest_year < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
               b->annual_harvest_day < 0;
        for (j = i + 1; j < w->building_count; j++) {
            const Building *a = w->buildings[j]; /* 건물(a): 초기값으로 w->buildings[j] 이용 */
            bad += b->id == a->id ||
                   (b->x < a->x + a->w && b->x + b->w > a->x && b->y < a->y + a->h && b->y + b->h > a->y); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        }
    }
    for (i = 0; i < w->villager_count; i++) { /* i = 0부터 i < w->villager_count 동안 반복함 */
        const Villager *v = w->villagers[i];
        bad += v->shift_kind < 0 || v->shift_kind > 1 || v->shift_adapt_days < 0 || v->shift_adapt_days > 3 ||
               v->mission < 0 || v->mission > CORE_MISSION_UNEQUIP || v->leisure_elapsed < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
               v->leisure_duration < 0 || v->leisure_duration > 180 || v->mood_recent_cursor < 0 ||
               v->mood_recent_cursor >= 32;
        for (int kind = 0; kind < 32; kind++) /* int kind = 0부터 kind < 32 동안 반복함 */
            bad += v->mood_ticks[kind] < 0 || v->mood_counts[kind] < 0;
        for (int f = 0; f < 12; f++)
            for (int n = 0; n < 5; n++) /* int n = 0부터 n < 5 동안 반복함 */
                bad += v->xp_pending[f][n] < 0 || v->xp_pending[f][n] > 2160360;
        int stats[5] = {v->stats.strength, v->stats.agility, v->stats.vitality, v->stats.dexterity,
                        v->stats.intellect}; /* int stats[5]의 초기값·계산식을 이어 구성함 */
        bad += v->id <= 0 || v->personal_id <= 0 || v->health < 1 || v->health > 100 || v->mood < -200 ||
               v->mood > 200 || v->happiness < 0 || v->happiness > 100 || v->current_x_milli < 0 ||
               v->current_x_milli >= w->grid.width * 1000 || v->current_y_milli < 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
               v->current_y_milli >= w->grid.height * 1000 ||
               (v->inside_building && !entity_find_building(w, v->inside_building));
        for (j = 0; j < 5; j++) /* j = 0부터 j < 5 동안 반복함 */
            bad += stats[j] < 1 || stats[j] > 10 || v->initial_stats[j] < 1 || v->initial_stats[j] > 9 ||
                   stats[j] > v->initial_stats[j] + 3 || v->stat_xp[j] < 0;
        bad += v->sex < 0 || v->sex > 1 || v->appearance < 0 || v->appearance > 47 || /* bad: v->sex < 0 || v->sex > 1 || v->appearance < 0 || v->appearance > 47 || 더함 */
               v->appearance % 2 != v->sex || v->work_day_minutes < 0 || v->work_day_minutes > 540 ||
               v->incoming < 0 || v->incoming > 1 || v->need_samples < 0 || v->need_samples > 144;
        bad += v->mood_fraction_milli < 0 || v->mood_fraction_milli >= 1000 || /* bad: v->mood_fraction_milli < 0 || v->mood_fraction_milli >= 1000 || 더함 */
               v->healing_progress_milli < 0 || v->healing_progress_milli > 270000 || v->slow_until_tick < 0;
        for (j = 0; j < 3; j++)
            bad += v->long_needs[j] < 0 || v->long_needs[j] > 100000 || v->need_sums[j] < 0 || /* bad: v->long_needs[j] < 0 || v->long_needs[j] > 100000 || v->need_sums[j] < 0 … 더함 */
                   v->need_sums[j] > 14400;
        for (j = 0; j < 12; j++)
            bad += v->skill_minutes[j] < 0 || v->xp_work_minutes[j] < 0 || v->xp_work_minutes[j] >= 360; /* bad: v->skill_minutes[j] < 0 || v->xp_work_minutes[j] < 0 || v->xp_work_minute… 더함 */
        if (v->home) {
            int found = 0;
            for (j = 0; j < v->home->resident_count; j++) /* j = 0부터 j < v->home->resident_count 동안 반복함 */
                found += v->home->residents[j] == v;
            bad += found != 1; /* bad: found != 1 더함 */
        }
        if (v->workplace) {
            int found = 0; /* 발견여부(found): 초기값으로 0 이용 */
            for (j = 0; j < v->workplace->worker_count; j++)
                found += v->workplace->workers[j] == v;
            bad += found != 1; /* bad: found != 1 더함 */
        }
    }
    for (i = 0; i < e->animal_count && i < CORE_EXP_MAX_ANIMALS; i++) { /* i = 0부터 i < e->animal_count && i < CORE_EXP_MAX_ANIMALS 동안 반복함 */
        const CoreAnimalView *a = &e->animals[i];
        bad+=validate_production(&a->production) || a->production_owner<0;
        bad += a->kind < 0 || a->kind >= CORE_PEST_RAT || a->id <= 0 || a->alive < 0 || a->alive > 1 || /* bad: a->kind < 0 || a->kind >= CORE_PEST_RAT || a->id <= 0 || a->alive < 0 || … 더함 */
               a->x_milli < 0 || a->y_milli < 0 || a->x_milli >= w->grid.width * 1000 ||
               a->y_milli >= w->grid.height * 1000 || (a->owner && !entity_find_building(w, a->owner));
        if (a->kind >= 0 && a->kind < CORE_EXP_ANIMALS) { /* a->kind >= 0 && a->kind < CORE_EXP_ANIMALS 조건에 따라 분기함 */
            bad += a->hp < 0 || a->hp > EXP_ANIMALS[a->kind].hp || (a->alive && a->hp < 1);
            bad += a->attack_remaining_milli > 0 &&
                   (!a->alive || a->owner || !EXP_ANIMALS[a->kind].attack || a->target_id == 0 || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                    a->attack_tick < 0 || a->attack_tick > w->clock.tick);
        }
        bad += a->id >= e->next_animal_id || a->age < 0 || a->starve_days < 0 || a->breed_day < 0; /* bad: a->id >= e->next_animal_id || a->age < 0 || a->starve_days < 0 || a->bree… 더함 */
        bad += a->last_land_biome < 0 || a->last_land_biome >= CORE_BIOME_COUNT;
        bad += a->region < 0 || a->region >= 30; /* 지역 표(regions[30])의 번호 */
        bad += a->attack_remaining_milli < 0 || a->attack_remaining_milli > 2400;
        bad += a->threat_until_tick < 0 || a->attack_cooldown_milli < 0 || a->attack_cooldown_milli > 60000;
        for (j = i + 1; j < e->animal_count; j++) /* j = i + 1부터 j < e->animal_count 동안 반복함 */
            bad += a->id == e->animals[j].id;
    }
    if (w->research.done & 0xff000000u) /* w->research.done & 0xff000000u 조건에 따라 분기함 */
        bad++;
    if (w->research.active < -1 || w->research.active >= 24)
        bad++; /* bad를 1 증가시킴 */
    for (i = 0; i < e->candidate_count + e->archive_count; i++) {
        const CoreCandidateView *c =
            i < e->candidate_count ? &e->candidates[i] : &e->archive[i - e->candidate_count]; /* const CoreCandidateView *c의 초기값·계산식을 이어 구성함 */
        bad += c->person_id < 1 || c->person_id >= e->next_person_id || c->fee < 1 || c->fee > 1000000 ||
               c->field < 0 || c->field >= 12 || c->age < 0 || c->age > 120 || c->hired < 0 || c->hired > 1 ||
               !text_is_valid_name(c->name, CORE_NAME_BYTES); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        bad += c->sex < 0 || c->sex > 1 || c->appearance < 0 || c->appearance > 47 ||
               c->appearance % 2 != c->sex;
        for (j = 0; j < 5; j++) /* j = 0부터 j < 5 동안 반복함 */
            bad += c->initial[j] < 1 || c->initial[j] > 9 || c->stats[j] < c->initial[j] ||
                   c->stats[j] > 10 || c->stats[j] > c->initial[j] + 3 || c->xp[j] < 0 || c->xp[j] > 300000;
        for (j = 0; j < 12; j++) /* j = 0부터 j < 12 동안 반복함 */
            bad += c->skills[j] < 0;
        for (j = 0; j < 2; j++)
            bad += c->traits[j] < -1 || c->traits[j] >= w->defs.trait_count; /* bad: c->traits[j] < -1 || c->traits[j] >= w->defs.trait_count 더함 */
    }
    return bad; /* bad 반환 */
}
