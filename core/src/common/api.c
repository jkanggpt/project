/*
 * api.c — 공개 API (castle_core.h) 의 구현
 *
 * 여기는 "접착제"만 있습니다: 인자를 검사하고, 알맞은 모듈 함수를 부르고, 결과를 뷰 구조체로 복사합니다.
 * 게임 규칙은 각 모듈(world, placement, villager_ai, jobs, …)에 있습니다.
 * 바깥(C 그래픽 프런트엔드, CLI)에서 무엇을 넘기든 죽지 않고 오류 코드를 돌려주는 것이 이 파일의 책임입니다.
 */
#include <string.h>

#include "castle_core.h"
#include "debug.h" /* debug.h의 선언을 이용함 */
#include "difficulty.h"
#include "expansion.h"
#include "jobs.h" /* jobs.h의 선언을 이용함 */
#include "market.h"
#include "mem.h"
#include "nature.h" /* nature.h의 선언을 이용함 */
#include "placement.h"
#include "platform.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "research.h"
#include "save.h"
#include "threat.h" /* threat.h의 선언을 이용함 */
#include "tutorial.h"
#include "validate.h"
#include "villager_ai.h" /* villager_ai.h의 선언을 이용함 */
#include "world.h"

/* 공개 헤더의 상수와 내부 상수가 어긋나면 컴파일 단계에서 막습니다 */
_Static_assert(CORE_RES_COUNT == 15, "확장 자원 키와 뷰 크기를 맞춥니다");
_Static_assert(sizeof(CoreSummaryView) % 4 == 0, "views must stay 4-byte aligned for 외부 호출자");
_Static_assert(sizeof(CoreNewGameParams) == CORE_NAME_BYTES + 12, "unexpected padding in CoreNewGameParams"); /* _Static_assert 함수를 호출함 */
_Static_assert(CORE_MOOD_TERM_COUNT == 10, "mood terms changed: update 외부 호출자 strings");
_Static_assert(CORE_LEDGER_COUNT == 15,
               "ledger categories changed: update save format and 외부 호출자 strings"); /* 순서에 맞춰 "ledger categories changed: update save format and 외부 호출자 strings") 초기 데이터를 배치함 */
_Static_assert(CORE_MAX_RESEARCH <= 32, "research done flags are a 32-bit mask");
_Static_assert(CORE_TUTORIAL_COUNT <= 31, "tutorial flags are a bit mask");
_Static_assert(CORE_NATURE_COUNT == 8, "nature events changed: update 외부 호출자 strings"); /* _Static_assert 함수를 호출함 */
_Static_assert(CORE_THREAT_COUNT == 4, "threat types changed: update 외부 호출자 strings");
_Static_assert(sizeof(CoreSaveInfoView) == 13 * 4 + CORE_NAME_BYTES,
               "unexpected padding in CoreSaveInfoView"); /* 순서에 맞춰 "unexpected padding in CoreSaveInfoView") 초기 데이터를 배치함 */

#define DEFS_MAX_FILE_BYTES (1024 * 1024) /* 정의 파일 하나의 최대 크기 */

CORE_API int32_t core_abi_version(void) { return CORE_ABI_VERSION; } /* core_abi_version: 코어 abi version(CORE_ABI_VERSION) 반환 */

CORE_API int32_t core_get_struct_sizes(CoreStructSizes *out, int32_t out_size) { /* struct sizes 처리를 조회함 */
    if (out == NULL) { /* out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    if (out_size != (int32_t)sizeof(CoreStructSizes)) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        return CORE_ERR_STRUCT_SIZE;
    }
    out->new_game_params = (int32_t)sizeof(CoreNewGameParams); /* out의 새값 게임 매개변수(new_game_params): (int32_t)sizeof(CoreNewGameParams) 저장 */
    out->config_view = (int32_t)sizeof(CoreConfigView);
    out->summary_view = (int32_t)sizeof(CoreSummaryView);
    out->event_view = (int32_t)sizeof(CoreEventView); /* out의 사건 조회정보(event_view): (int32_t)sizeof(CoreEventView) 저장 */
    out->villager_view = (int32_t)sizeof(CoreVillagerView);
    out->building_view = (int32_t)sizeof(CoreBuildingView);
    out->building_def_view = (int32_t)sizeof(CoreBuildingDefView); /* out의 건물 def 조회정보(building_def_view): (int32_t)sizeof(CoreBuildingDefView) 저장 */
    out->trait_def_view = (int32_t)sizeof(CoreTraitDefView);
    out->placement_view = (int32_t)sizeof(CorePlacementView);
    out->mood_term_view = (int32_t)sizeof(CoreMoodTermView); /* out의 기분 term 조회정보(mood_term_view): (int32_t)sizeof(CoreMoodTermView) 저장 */
    out->ledger_view = (int32_t)sizeof(CoreLedgerView);
    out->market_view = (int32_t)sizeof(CoreMarketView);
    out->merchant_view = (int32_t)sizeof(CoreMerchantView); /* out의 상인 조회정보(merchant_view): (int32_t)sizeof(CoreMerchantView) 저장 */
    out->enemy_def_view = (int32_t)sizeof(CoreEnemyDefView);
    out->threat_view = (int32_t)sizeof(CoreThreatView);
    out->raid_view = (int32_t)sizeof(CoreRaidView); /* out의 습격 조회정보(raid_view): (int32_t)sizeof(CoreRaidView) 저장 */
    out->enemy_view = (int32_t)sizeof(CoreEnemyView);
    out->research_view = (int32_t)sizeof(CoreResearchView);
    out->rank_view = (int32_t)sizeof(CoreRankView); /* out의 등급 조회정보(rank_view): (int32_t)sizeof(CoreRankView) 저장 */
    out->run_stats_view = (int32_t)sizeof(CoreRunStatsView);
    out->difficulty_view = (int32_t)sizeof(CoreDifficultyView);
    out->save_info_view = (int32_t)sizeof(CoreSaveInfoView); /* out의 저장 정보 조회정보(save_info_view): (int32_t)sizeof(CoreSaveInfoView) 저장 */
    return CORE_OK;
}

CORE_API int32_t core_get_config(CoreConfigView *out) { /* config 처리를 조회함 */
    if (out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    memset(out, 0, sizeof(*out));
    out->abi_version = CORE_ABI_VERSION; /* out의 abi_version: 코어 abi version(CORE_ABI_VERSION) 저장 */
    out->minutes_per_tick = CLOCK_MINUTES_PER_TICK;
    out->ticks_per_day = CLOCK_TICKS_PER_DAY;
    out->days_per_season = CLOCK_DAYS_PER_SEASON; /* out의 일수 per 계절(days_per_season): 시계 일수 per 계절(CLOCK_DAYS_PER_SEASON) 저장 */
    out->seasons_per_year = CLOCK_SEASONS_PER_YEAR;
    out->real_ms_per_tick = CLOCK_REAL_MS_PER_TICK;
    out->max_speed = CLOCK_MAX_SPEED; /* out의 최댓값 속도(max_speed): 시계 최댓값 속도(CLOCK_MAX_SPEED) 저장 */
    out->max_ticks_per_call = CLOCK_TICKS_PER_DAY * 10;
    out->night_start_minute = CLOCK_NIGHT_START_MIN;
    out->night_end_minute = CLOCK_NIGHT_END_MIN; /* out의 night 종료 분(night_end_minute): 시계 night 종료 최솟값(CLOCK_NIGHT_END_MIN) 저장 */
    out->resource_count = CORE_RES_COUNT;
    out->terrain_count = CORE_TERRAIN_COUNT;
    out->building_type_count = CORE_BLD_COUNT; /* out의 건물 종류 개수(building_type_count): 코어 bld 개수(CORE_BLD_COUNT) 저장 */
    out->villager_state_count = CORE_VS_COUNT;
    out->walk_milli_tiles_per_tick = VIL_BASE_WALK_MILLI;
    out->work_start_minute = WORLD_WORK_START_MIN; /* out의 작업 시작 분(work_start_minute): 월드 작업 시작 최솟값(WORLD_WORK_START_MIN) 저장 */
    out->work_end_minute = WORLD_WORK_END_MIN;
    out->real_tick_ms_numerator = CLOCK_REAL_MS_PER_DAY;
    out->real_tick_ms_denominator = CLOCK_TICKS_PER_DAY; /* out의 real 틱 ms denominator(real_tick_ms_denominator): 시계 틱수 per 일(CLOCK_TICKS_PER_DAY) 저장 */
    out->real_ms_per_day = CLOCK_REAL_MS_PER_DAY;
    out->minutes_per_real_second = CLOCK_MINUTES_PER_REAL_SECOND;
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API const char *core_result_name(int32_t code) { /* 결과 이름 관련 처리를 수행함 */
    switch (code) { /* code 값별 처리로 분기함 */
    case CORE_IGNORED:
        return "CORE_IGNORED";
    case CORE_OK: /* CORE_OK인 경우를 처리함 */
        return "CORE_OK";
    case CORE_ERR_NULL_ARG:
        return "CORE_ERR_NULL_ARG"; /* "CORE_ERR_NULL_ARG" 반환 */
    case CORE_ERR_INVALID_ARG:
        return "CORE_ERR_INVALID_ARG";
    case CORE_ERR_OUT_OF_MEMORY: /* CORE_ERR_OUT_OF_MEMORY인 경우를 처리함 */
        return "CORE_ERR_OUT_OF_MEMORY";
    case CORE_ERR_BUFFER_TOO_SMALL:
        return "CORE_ERR_BUFFER_TOO_SMALL"; /* "CORE_ERR_BUFFER_TOO_SMALL" 반환 */
    case CORE_ERR_FILE_OPEN:
        return "CORE_ERR_FILE_OPEN";
    case CORE_ERR_FILE_IO: /* CORE_ERR_FILE_IO인 경우를 처리함 */
        return "CORE_ERR_FILE_IO";
    case CORE_ERR_FORMAT:
        return "CORE_ERR_FORMAT"; /* "CORE_ERR_FORMAT" 반환 */
    case CORE_ERR_VERSION:
        return "CORE_ERR_VERSION";
    case CORE_ERR_STRUCT_SIZE: /* CORE_ERR_STRUCT_SIZE인 경우를 처리함 */
        return "CORE_ERR_STRUCT_SIZE";
    case CORE_ERR_REJECTED:
        return "CORE_ERR_REJECTED"; /* "CORE_ERR_REJECTED" 반환 */
    case CORE_ERR_NOT_FOUND:
        return "CORE_ERR_NOT_FOUND";
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return "CORE_ERR_UNKNOWN"; /* "CORE_ERR_UNKNOWN" 반환 */
    }
}

/* ---- 정의 ------------------------------------------------------------ */

CORE_API int32_t core_defs_create(CoreDefs **out_defs) { /* 정의묶음 처리를 생성함 */
    CoreDefs *defs;
    if (out_defs == NULL) { /* out_defs == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    *out_defs = NULL; /* 공개 정의 묶음(out_defs): 널 포인터 저장 */
    defs = (CoreDefs *)mem_calloc(1, sizeof(CoreDefs));
    if (defs == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    if (defs_init_builtin(&defs->defs) != CORE_OK) {
        mem_free(defs); /* 추적 할당한 메모리를 해제함 */
        return CORE_ERR_OUT_OF_MEMORY;
    }
    *out_defs = defs; /* 공개 정의 묶음(out_defs): 공개 정의 묶음(defs) 저장 */
    return CORE_OK;
}

CORE_API void core_defs_destroy(CoreDefs *defs) { /* 정의묶음 처리를 해제함 */
    if (defs != NULL) {
        defs_free(&defs->defs);
        mem_free(defs); /* 추적 할당한 메모리를 해제함 */
    }
}

CORE_API int32_t core_defs_load_text(CoreDefs *defs, int32_t file_id, const char *text, int32_t length, /* 정의묶음 불러오기 문자열 관련 처리를 수행함 */
                                     int32_t *out_line) {
    int32_t line = 0;
    int rc; /* rc 저장 공간을 선언함 */
    if (out_line != NULL) {
        *out_line = 0; /* 출력값 줄(out_line): 0 저장 */
    }
    if (defs == NULL || text == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (length < 0 || length > DEFS_MAX_FILE_BYTES || file_id < 0 || file_id >= CORE_DATA_COUNT) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    rc = defs_load_text(&defs->defs, file_id, text, (size_t)length, &line);
    if (out_line != NULL) { /* out_line != NULL 조건에 따라 분기함 */
        *out_line = line;
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_defs_load_file(CoreDefs *defs, int32_t file_id, const char *path_utf8, /* 정의묶음 불러오기 파일 관련 처리를 수행함 */
                                     int32_t *out_line) { /* core_defs_load_file 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    FILE *file;
    char *text;
    size_t length = 0; /* 길이(length): 초기값으로 0 이용 */
    size_t got;
    int32_t rc;
    if (out_line != NULL) { /* out_line != NULL 조건에 따라 분기함 */
        *out_line = 0;
    }
    if (defs == NULL || path_utf8 == NULL) { /* defs == NULL || path_utf8 == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    file = platform_fopen_utf8(path_utf8, "rb"); /* 파일 스트림(file): 한글 경로로 연 파일 스트림 저장 */
    if (file == NULL) {
        return CORE_ERR_FILE_OPEN; /* CORE_ERR_FILE_OPEN 오류를 호출자에게 반환함 */
    }
    /* 크기를 미리 모르므로 상한만큼 할당하고 읽은 만큼만 씁니다 */
    text = (char *)mem_malloc(DEFS_MAX_FILE_BYTES + 1);
    if (text == NULL) {
        fclose(file); /* 파일 스트림을 닫음 */
        return CORE_ERR_OUT_OF_MEMORY;
    }
    while ((got = fread(text + length, 1, DEFS_MAX_FILE_BYTES + 1 - length, file)) > 0) { /* (got = fread(text + length, 1, DEFS_MAX_FILE_BYTES + 1 - length, file)) > 0인 동안 반복함 */
        length += got;
        if (length > DEFS_MAX_FILE_BYTES) {
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    if (ferror(file)) { /* ferror(file) 조건에 따라 분기함 */
        rc = CORE_ERR_FILE_IO;
    } else if (length > DEFS_MAX_FILE_BYTES) {
        rc = CORE_ERR_FORMAT; /* rc: 코어 err 서식(CORE_ERR_FORMAT) 저장 */
    } else {
        rc = core_defs_load_text(defs, file_id, text, (int32_t)length, out_line); /* rc: core_defs_load_text 반환값 저장 */
    }
    fclose(file);
    mem_free(text); /* 추적 할당한 메모리를 해제함 */
    return rc;
}

CORE_API int32_t core_defs_save_file(const CoreDefs *defs, int32_t file_id, const char *path_utf8) { /* 정의묶음 저장 파일 관련 처리를 수행함 */
    if (defs == NULL || path_utf8 == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (file_id < 0 || file_id >= CORE_DATA_COUNT || path_utf8[0] == '\0') {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    return defs_write_file(&defs->defs, file_id, path_utf8); /* defs_write_file 반환값 반환 */
}

/* ---- 생성, 해제, 시간 --------------------------------------------------- */

CORE_API int32_t core_create(const CoreNewGameParams *params, const CoreDefs *defs, CoreWorld **out_world) { /* core_create: 새 월드를 생성함 */
    if (out_world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    *out_world = NULL;
    if (params == NULL) { /* params == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    return world_create(params, defs != NULL ? &defs->defs : NULL, out_world); /* world_create 반환값 반환 */
}

CORE_API void core_destroy(CoreWorld *world) { world_destroy(world); } /* core_destroy: 월드와 소유 메모리를 해제함 */

CORE_API int32_t core_tick(CoreWorld *world, int32_t ticks) { /* core_tick: 고정 틱의 게임 규칙을 진행함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (ticks < 1 || ticks > CLOCK_TICKS_PER_DAY * 10) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    return world_tick(world, ticks); /* world_tick 반환값 반환 */
}

/* ---- 읽기 ------------------------------------------------------------ */

CORE_API int32_t core_get_summary(const CoreWorld *world, CoreSummaryView *out) { /* core_get_summary: 월드 요약을 출력 구조체로 읽음 */
    int32_t mood_total = 0;
    int32_t i; /* i 저장 공간을 선언함 */
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    memset(out, 0, sizeof(*out));
    out->tick = world->clock.tick; /* out의 틱(tick): world->clock.tick 저장 */
    out->day = clock_day(&world->clock);
    out->minute_of_day = clock_minute_of_day(&world->clock);
    out->season = clock_season(&world->clock); /* out의 계절(season): clock_season 반환값 저장 */
    out->day_of_season = clock_day_of_season(&world->clock);
    out->year = clock_year(&world->clock);
    out->is_night = clock_is_night(&world->clock); /* out의 is_night: clock_is_night 반환값 저장 */
    out->difficulty = world->difficulty;
    out->seed = world->seed;
    out->map_width = world->grid.width; /* out의 지도 너비(map_width): world->grid.width 저장 */
    out->map_height = world->grid.height;
    out->keep_x = world->keep_x;
    out->keep_y = world->keep_y; /* out의 영주관 세로좌표(keep_y): world의 영주관 세로좌표(keep_y) 저장 */
    out->keep_size = world_keep(world) ? world_keep(world)->w : 0;
    out->cost_grid_rev = world->grid.cost_rev;
    out->population = world->villager_count; /* out의 개체수(population): world의 주민수(villager_count) 저장 */
    out->rank = world->rank;
    out->building_count = world->building_count;
    out->villager_count_hint = world->villager_count; /* out의 주민 개수 hint(villager_count_hint): world의 주민수(villager_count) 저장 */
    out->building_count_hint = world->building_count;
    for (i = 0; i < world->building_count; i++) {
        const Building *b = world->buildings[i]; /* 건물(b): 초기값으로 world->buildings[i] 이용 */
        const BuildingDef *def = world_building_def(world, b->type);
        if (b->state == CORE_BSTATE_ACTIVE) {
            out->housing_capacity += def->resident_slots; /* out의 housing 용량(housing_capacity): def의 거주정원(resident_slots) 더함 */
            out->job_slots += def->worker_slots; /* out의 job 슬롯들(job_slots): def의 직원정원(worker_slots) 더함 */
        }
    }
    for (i = 0; i < world->villager_count; i++) { /* i = 0부터 i < world->villager_count 동안 반복함 */
        const Villager *v = world->villagers[i];
        mood_total += v->mood;
        out->homeless += v->home == NULL; /* out의 homeless: v->home == NULL 더함 */
        out->employed += v->workplace != NULL;
    }
    out->average_mood = world->villager_count > 0 ? mood_total / world->villager_count : 0; /* out의 average 기분(average_mood): world->villager_count > 0 ? mood_total / world->villager_count : 0 저장 */
    out->weather = world->nature.weather;
    out->nature_event = world->nature.event;
    out->nature_days_left = world->nature.event_days; /* out의 자연 일수 왼쪽(nature_days_left): world->nature.event_days 저장 */
    out->forecast_event = world->nature.forecast;
    out->merchant_days_left = world->merchant.days_left;
    out->market_open = market_is_open(world, &i); /* out의 거래소 열기(market_open): market_is_open 반환값 저장 */
    for (i = 0; i < world->villager_count; i++) {
        out->sick_count += world->villagers[i]->sick_ticks > 0; /* out의 sick 개수(sick_count): world->villagers[i]->sick_ticks > 0 더함 */
    }
    out->cold_houses = world->nature.cold_houses;
    out->heating_per_house = nature_heating_per_house(world); /* out의 heating_per_house: nature_heating_per_house 반환값 저장 */
    out->farm_percent = nature_farm_percent(world);
    nature_winter_needs(world, &out->winter_food_need, &out->winter_wood_need);
    if (world->threat.threat_count > 0) { /* world->threat.threat_count > 0 조건에 따라 분기함 */
        const Threat *next = &world->threat.threats[0];
        out->threat_type = next->type;
        out->threat_direction = next->direction; /* out의 위협 방향(threat_direction): next의 방향(direction) 저장 */
        out->threat_ticks_left = next->eta_tick - world->clock.tick;
        out->threat_strength = next->strength; /* out의 위협 힘(threat_strength): next의 힘(strength) 저장 */
    }
    out->raid_id = world->threat.raid.id;
    out->raid_type = world->threat.raid.id != 0 ? world->threat.raid.type : CORE_THREAT_NONE; /* out의 습격 종류(raid_type): world->threat.raid.id != 0 ? world->threat.raid.type : CORE_THREAT_NONE 저장 */
    for (i = 0; i < world->threat.raid.enemy_count && world->threat.raid.id != 0; i++) {
        out->raid_enemies_left += world->threat.raid.enemies[i].state == CORE_ENEMY_ALIVE; /* out의 습격 적목록 왼쪽(raid_enemies_left): world->threat.raid.enemies[i].state == CORE_ENEMY_ALIVE 더함 */
    }
    for (i = 0; i < world->villager_count; i++) {
        out->guards += threat_is_guard(world, world->villagers[i]); /* out의 guards: threat_is_guard 반환값 더함 */
    }
    out->defense = rank_defense(world);
    out->rank_ready = rank_is_ready(world); /* out의 등급 ready(rank_ready): rank_is_ready 반환값 저장 */
    out->research_active = world->research.active;
    if (world->research.active >= 0) {
        out->research_progress = world->research.progress_milli / 1000; /* out의 연구 진행(research_progress): world->research.progress_milli / 1000 저장 */
        out->research_points = defs_research(&world->defs, world->research.active)->points;
    }
    out->research_mages = research_mages(world); /* out의 연구 mages(research_mages): research_mages 반환값 저장 */
    out->research_done = world->research.done_count;
    out->outcome = world->outcome;
    out->lose_reason = world->lose_reason; /* out의 lose 사유(lose_reason): world의 lose 사유(lose_reason) 저장 */
    out->tutorial_done = world->tutorial_done;
    for (i = 0; i < CORE_RES_COUNT; i++) {
        out->resources[i] = world->bank.amount[i]; /* out->resources[i]: world->bank.amount[i] 저장 */
        out->resource_capacity[i] = eco_is_stored_good(i) ? world->bank.capacity : 0;
        out->resource_delta[i] = eco_ledger_net(&world->ledger, i); /* out->resource_delta[i]: eco_ledger_net 반환값 저장 */
    }
    /* 이름 버퍼는 크기가 같고 항상 '\0' 으로 끝나므로 통째로 복사합니다 */
    memcpy(out->castle_name, world->castle_name, CORE_NAME_BYTES);
    out->castle_name[CORE_NAME_BYTES - 1] = '\0';
    if (world->expansion) /* world->expansion 조건에 따라 분기함 */
        expansion_read_summary(world, out);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_map_size(const CoreWorld *world, int32_t *out_width, int32_t *out_height) { /* 지도 크기 처리를 조회함 */
    if (world == NULL || out_width == NULL || out_height == NULL) { /* world == NULL || out_width == NULL || out_height == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    *out_width = world->grid.width; /* 출력값 너비(out_width): world->grid.width 저장 */
    *out_height = world->grid.height;
    return CORE_OK; /* 성공 코드를 반환함 */
}

/* 격자 층 하나를 복사하는 공통 부분 */
static int32_t copy_layer(const CoreWorld *world, const uint8_t *layer, uint8_t *out, int32_t capacity) { /* layer 처리를 복사함 */
    int32_t count;
    if (world == NULL || out == NULL) { /* world == NULL || out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    count = world->grid.width * world->grid.height; /* 개수(count): world->grid.width * world->grid.height 저장 */
    if (capacity < count) {
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    }
    memcpy(out, layer, (size_t)count);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_copy_terrain(const CoreWorld *world, uint8_t *out, int32_t capacity) { /* 지형 처리를 복사함 */
    return copy_layer(world, world != NULL ? world->grid.terrain : NULL, out, capacity); /* copy_layer 반환값 반환 */
}

CORE_API int32_t core_copy_roads(const CoreWorld *world, uint8_t *out, int32_t capacity) { /* 도로 처리를 복사함 */
    return copy_layer(world, world != NULL ? world->grid.road : NULL, out, capacity); /* copy_layer 반환값 반환 */
}

CORE_API int32_t core_copy_cost_grid(const CoreWorld *world, uint8_t *out, int32_t capacity, /* 비용 격자 처리를 복사함 */
                                     int32_t *out_rev) { /* core_copy_cost_grid 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int32_t rc = copy_layer(world, world != NULL ? world->grid.cost : NULL, out, capacity);
    if (rc == CORE_OK && out_rev != NULL) {
        *out_rev = world->grid.cost_rev; /* 출력값 rev(out_rev): world->grid.cost_rev 저장 */
    }
    return rc; /* rc 반환 */
}

static void villager_to_view(const World *world, const Villager *v, CoreVillagerView *out) { /* 주민 to 조회정보 관련 처리를 수행함 */
    memset(out, 0, sizeof(*out)); /* 주민 조회값(out) 메모리를 0으로 채움 */
    out->id = v->id;
    out->state = v->state;
    out->intent_rev = v->intent_rev; /* out의 행동의도 rev(intent_rev): v의 행동의도 rev(intent_rev) 저장 */
    out->intent_flags = v->intent_flags;
    out->target_building = v->target != NULL ? v->target->id : 0;
    out->target_x = v->target_x; /* out의 목표가로좌표(target_x): v의 목표가로좌표(target_x) 저장 */
    out->target_y = v->target_y;
    out->at_target = v->at_target;
    out->loc_x = v->loc_x; /* out의 loc 가로좌표(loc_x): v의 loc 가로좌표(loc_x) 저장 */
    out->loc_y = v->loc_y;
    out->home_id = v->home != NULL ? v->home->id : 0;
    out->workplace_id = v->workplace != NULL ? v->workplace->id : 0; /* out의 일터 식별자(workplace_id): v->workplace != NULL ? v->workplace->id : 0 저장 */
    out->job = v->workplace != NULL ? v->workplace->type : -1;
    out->mood = v->mood;
    { /* 순서에 맞춰 { 초기 데이터를 배치함 */
        int32_t terms[CORE_MOOD_TERM_COUNT];
        out->mood_target = vil_mood_terms(world, v, terms); /* out의 기분 목표(mood_target): vil_mood_terms 반환값 저장 */
    }
    out->health = v->health;
    out->hunger = v->needs.hunger; /* out의 배고픔(hunger): v->needs.hunger 저장 */
    out->rest = v->needs.rest;
    out->safety = v->needs.safety;
    out->housing = v->needs.housing; /* out의 housing: v->needs.housing 저장 */
    out->strength = v->stats.strength;
    out->intellect = v->stats.intellect;
    out->dexterity = v->stats.dexterity; /* out의 dexterity: v->stats.dexterity 저장 */
    out->vitality = v->stats.vitality;
    out->trait_a = v->traits[0];
    out->trait_b = v->traits[1]; /* out의 trait_b: v->traits[1] 저장 */
    out->age = v->age;
    out->flags = v->flags;
    out->walk_speed = vil_walk_speed(world, v); /* out의 걷기 속도(walk_speed): vil_walk_speed 반환값 저장 */
    out->sex = v->sex;
    out->appearance = v->appearance;
    out->work_efficiency = /* out->appearance의 초기값·계산식을 이어 구성함 */
        v->workplace && world->expansion ? expansion_work_percent(world, v, v->workplace->type) : 100;
    out->combat_max_hp = v->workplace && expansion_military(v->workplace->type)
                             ? 100 * exp_clamp(100 + 8 * (v->stats.vitality - 4), 76, 148) / 100 /* out->combat_max_hp의 초기값·계산식을 이어 구성함 */
                             : 100;
    memcpy(out->name, v->name, CORE_NAME_BYTES);
    out->name[CORE_NAME_BYTES - 1] = '\0'; /* out->name[CORE_NAME_BYTES - 1]: '\0' 저장 */
    if (world->expansion)
        expansion_read_villager(world, v, out); /* 주민 처리를 읽음 (expansion_read_villager) */
}

CORE_API int32_t core_get_villager(const CoreWorld *world, int32_t id, CoreVillagerView *out) { /* 주민 처리를 조회함 */
    if (!world || !out) /* 월드(world)·주민 조회값(out) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    const Villager *v = entity_find_villager(world, id);
    if (!v) /* 주민(v) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NOT_FOUND;
    villager_to_view(world, v, out);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_copy_villagers(const CoreWorld *world, CoreVillagerView *out, int32_t capacity, /* 주민목록 처리를 복사함 */
                                     int32_t *out_count) { /* core_copy_villagers 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int32_t i;
    if (world == NULL || out_count == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    *out_count = world->villager_count;
    if (capacity < world->villager_count) { /* capacity < world->villager_count 조건에 따라 분기함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    }
    if (out == NULL && world->villager_count > 0) { /* out == NULL && world->villager_count > 0 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    for (i = 0; i < world->villager_count; i++) { /* i = 0부터 i < world->villager_count 동안 반복함 */
        villager_to_view(world, world->villagers[i], &out[i]);
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

static void building_to_view(const World *world, const Building *b, CoreBuildingView *out) { /* 건물 to 조회정보 관련 처리를 수행함 */
    const BuildingDef *def = world_building_def(world, b->type); /* 건물 정의(def): 초기값으로 world_building_def 반환값 이용 */
    int32_t i;
    memset(out, 0, sizeof(*out));
    out->id = b->id; /* out의 식별자(id): b의 식별자(id) 저장 */
    out->type = b->type;
    out->x = b->x;
    out->y = b->y; /* out의 세로좌표(y): b의 세로좌표(y) 저장 */
    out->w = b->w;
    out->h = b->h;
    out->state = b->state; /* out의 상태(state): b의 상태(state) 저장 */
    out->hp = b->hp;
    out->max_hp = def->max_hp;
    out->build_progress = b->build_progress; /* out의 build 진행(build_progress): b의 build 진행(build_progress) 저장 */
    out->build_total = def->build_ticks;
    out->workers = b->worker_count;
    out->worker_slots = def->worker_slots; /* out의 직원정원(worker_slots): def의 직원정원(worker_slots) 저장 */
    out->residents = b->resident_count;
    out->resident_slots = def->resident_slots;
    for (i = 0; i < b->worker_count; i++) { /* i = 0부터 i < b->worker_count 동안 반복함 */
        const Villager *worker = b->workers[i];
        out->working_now += world->expansion ? expansion_working_present(world, b, worker)
                                             : worker->state == CORE_VS_WORKING && worker->at_target; /* out->working_now +의 초기값·계산식을 이어 구성함 */
    }
    out->auto_assign = b->auto_assign;
    out->door_x = b->door_x; /* out의 door 가로좌표(door_x): b의 door 가로좌표(door_x) 저장 */
    out->door_y = b->door_y;
    out->productivity = b->productivity;
    out->flags = b->flags; /* out의 표식(flags): b의 표식(flags) 저장 */
    if (world->expansion)
        expansion_read_building(world, b, out); /* 건물 처리를 읽음 (expansion_read_building) */
}

CORE_API int32_t core_copy_buildings(const CoreWorld *world, CoreBuildingView *out, int32_t capacity, /* 건물목록 처리를 복사함 */
                                     int32_t *out_count) { /* core_copy_buildings 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int32_t i;
    if (world == NULL || out_count == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    *out_count = world->building_count;
    if (capacity < world->building_count) { /* capacity < world->building_count 조건에 따라 분기함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    }
    if (out == NULL && world->building_count > 0) { /* out == NULL && world->building_count > 0 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    for (i = 0; i < world->building_count; i++) { /* i = 0부터 i < world->building_count 동안 반복함 */
        building_to_view(world, world->buildings[i], &out[i]);
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_building_def(const CoreWorld *world, int32_t type, CoreBuildingDefView *out) { /* 건물 def 처리를 조회함 */
    const BuildingDef *def; /* 건물 정의(def) 저장 공간을 선언함 */
    int32_t i;
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    def = world_building_def(world, type);
    if (def == NULL) { /* def == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    memset(out, 0, sizeof(*out)); /* 건물 조회값(out) 메모리를 0으로 채움 */
    out->type = type;
    out->w = def->w;
    out->h = def->h; /* out의 높이(h): def의 높이(h) 저장 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        out->cost[i] = def->cost[i]; /* out->cost[i]: def->cost[i] 저장 */
    }
    out->build_ticks = def->build_ticks;
    out->max_hp = def->max_hp; /* out의 최대체력(max_hp): def의 최대체력(max_hp) 저장 */
    out->worker_slots = def->worker_slots;
    out->resident_slots = def->resident_slots;
    out->storage = def->storage; /* out의 저장고(storage): def의 저장고(storage) 저장 */
    out->produces = def->produces;
    out->rate = def->rate;
    out->secondary = def->secondary; /* out의 부생산자원(secondary): def의 부생산자원(secondary) 저장 */
    out->secondary_rate = def->secondary_rate;
    out->work_radius = def->work_radius;
    out->placement = def->placement; /* out의 배치(placement): def의 배치(placement) 저장 */
    out->min_terrain = def->min_terrain;
    out->ideal_terrain = def->ideal_terrain;
    out->wage = def->wage; /* out의 일당(wage): def의 일당(wage) 저장 */
    out->required_rank = def->required_rank;
    out->category = def->category;
    out->line = def->line; /* out의 줄(line): def의 줄(line) 저장 */
    out->available = type != CORE_BLD_KEEP && def->required_rank <= world->rank;
    out->attack = def->attack;
    out->attack_range = def->attack_range; /* out의 공격사거리(attack_range): def의 공격사거리(attack_range) 저장 */
    out->attack_cooldown = def->attack_cooldown;
    out->defense = def->defense;
    out->count_terrain = placement_counted_terrain(def); /* out의 개수 지형(count_terrain): placement_counted_terrain 반환값 저장 */
    memcpy(out->key, def->key, CORE_KEY_BYTES);
    out->key[CORE_KEY_BYTES - 1] = '\0';
    if (world->expansion) { /* world->expansion 조건에 따라 분기함 */
        const ExpansionBuildingSpec *s = expansion_spec(type);
        out->kind_flags = s->flags;
        out->job_field = s->field; /* out의 job 직종(job_field): s의 직종(field) 저장 */
        out->upkeep = s->upkeep;
        strcpy(out->name, s->name); /* 널 문자를 포함해 문자열을 복사함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_trait_def(const CoreWorld *world, int32_t index, CoreTraitDefView *out) { /* trait def 처리를 조회함 */
    const TraitDef *trait; /* trait 저장 공간을 선언함 */
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (index < 0 || index >= world->defs.trait_count) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    trait = &world->defs.traits[index];
    memset(out, 0, sizeof(*out)); /* 건물 조회값(out) 메모리를 0으로 채움 */
    out->index = index;
    out->work_pct = trait->work_pct;
    out->food_pct = trait->food_pct; /* out의 식량 백분율(food_pct): trait의 식량 백분율(food_pct) 저장 */
    out->mood = trait->mood;
    out->bravery = trait->bravery;
    out->magic_pct = trait->magic_pct; /* out의 마력 백분율(magic_pct): trait의 마력 백분율(magic_pct) 저장 */
    memcpy(out->key, trait->key, CORE_KEY_BYTES);
    out->key[CORE_KEY_BYTES - 1] = '\0';
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_mood_terms(const CoreWorld *world, int32_t villager_id, CoreMoodTermView *out, /* 기분 terms 처리를 조회함 */
                                     int32_t capacity, int32_t *out_count) { /* core_get_mood_terms 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    const Villager *villager;
    int32_t terms[CORE_MOOD_TERM_COUNT];
    int32_t i; /* i 저장 공간을 선언함 */
    if (world == NULL || out == NULL || out_count == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    *out_count = CORE_MOOD_TERM_COUNT;
    if (capacity < CORE_MOOD_TERM_COUNT) { /* capacity < CORE_MOOD_TERM_COUNT 조건에 따라 분기함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    }
    villager = entity_find_villager(world, villager_id); /* 주민(villager): 식별자로 찾은 주민 저장 */
    if (villager == NULL) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    (void)vil_mood_terms(world, villager, terms);
    for (i = 0; i < CORE_MOOD_TERM_COUNT; i++) { /* i = 0부터 i < CORE_MOOD_TERM_COUNT 동안 반복함 */
        out[i].term = i;
        out[i].value = terms[i]; /* out[i].value: terms[i] 저장 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_enemy_def(const CoreWorld *world, int32_t type, CoreEnemyDefView *out) { /* 적 def 처리를 조회함 */
    const EnemyDef *def; /* 건물 정의(def) 저장 공간을 선언함 */
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    def = defs_enemy(&world->defs, type);
    if (def == NULL) { /* def == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    memset(out, 0, sizeof(*out)); /* 건물 조회값(out) 메모리를 0으로 채움 */
    out->type = type;
    out->hp = def->hp;
    out->damage = def->damage; /* out의 피해량(damage): def의 피해량(damage) 저장 */
    out->cooldown = def->cooldown;
    out->speed = def->speed;
    out->range = def->range; /* out의 사거리(range): def의 사거리(range) 저장 */
    out->behavior = def->behavior;
    out->loot_resource = def->loot_resource;
    out->loot_amount = def->loot_amount; /* out의 전리품 수량(loot_amount): def의 전리품 수량(loot_amount) 저장 */
    out->mana_reward = def->mana_reward;
    memcpy(out->key, def->key, CORE_KEY_BYTES);
    out->key[CORE_KEY_BYTES - 1] = '\0'; /* out->key[CORE_KEY_BYTES - 1]: '\0' 저장 */
    return CORE_OK;
}

CORE_API int32_t core_copy_threats(const CoreWorld *world, CoreThreatView *out, int32_t capacity, /* threats 처리를 복사함 */
                                   int32_t *out_count) {
    int32_t i;
    if (world == NULL || out_count == NULL || (out == NULL && capacity > 0)) { /* world == NULL || out_count == NULL || (out == NULL && capacity > 0) 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    *out_count = world->threat.threat_count; /* 출력값 개수(out_count): world->threat.threat_count 저장 */
    if (capacity < world->threat.threat_count) {
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    }
    for (i = 0; i < world->threat.threat_count; i++) {
        const Threat *threat = &world->threat.threats[i]; /* 위협(threat): 초기값으로 &world->threat.threats[i] 이용 */
        out[i].type = threat->type;
        out[i].direction = threat->direction;
        out[i].eta_tick = threat->eta_tick; /* out[i].eta_tick: threat의 eta 틱(eta_tick) 저장 */
        out[i].ticks_left = threat->eta_tick - world->clock.tick;
        out[i].strength = threat->strength; /* out[i].strength: threat의 힘(strength) 저장 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_raid(const CoreWorld *world, CoreRaidView *out) { /* 습격 처리를 조회함 */
    const Raid *raid; /* 습격(raid) 저장 공간을 선언함 */
    int32_t i;
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    memset(out, 0, sizeof(*out));
    raid = &world->threat.raid; /* 습격(raid): &world->threat.raid 저장 */
    if (raid->id == 0) {
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    out->id = raid->id;
    out->type = raid->type; /* out의 종류(type): raid의 종류(type) 저장 */
    out->direction = raid->direction;
    out->spawn_x = raid->spawn_x;
    out->spawn_y = raid->spawn_y; /* out의 spawn 세로좌표(spawn_y): raid의 spawn 세로좌표(spawn_y) 저장 */
    out->enemy_count = raid->enemy_count;
    out->started_tick = raid->started_tick;
    out->stolen = raid->stolen; /* out의 stolen: raid의 stolen 저장 */
    out->phase = raid->phase;
    out->assault_end_tick = raid->assault_end_tick;
    out->initial_count = raid->initial_count; /* out의 initial 개수(initial_count): raid의 initial 개수(initial_count) 저장 */
    out->first_discovered = raid->first_discovered;
    memcpy(out->initial_types, raid->initial_types, sizeof(out->initial_types));
    for (i = 0; i < raid->enemy_count; i++) { /* i = 0부터 i < raid->enemy_count 동안 반복함 */
        out->alive += raid->enemies[i].state == CORE_ENEMY_ALIVE;
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_copy_enemies(const CoreWorld *world, CoreEnemyView *out, int32_t capacity, /* 적목록 처리를 복사함 */
                                   int32_t *out_count) { /* core_copy_enemies 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    const Raid *raid;
    int32_t count;
    int32_t i; /* i 저장 공간을 선언함 */
    if (world == NULL || out_count == NULL || (out == NULL && capacity > 0)) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    raid = &world->threat.raid;
    count = raid->id != 0 ? raid->enemy_count : 0; /* 개수(count): raid->id != 0 ? raid->enemy_count : 0 저장 */
    *out_count = count;
    if (capacity < count) {
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    }
    for (i = 0; i < count; i++) {
        out[i].id = raid->enemies[i].id; /* out[i].id: raid->enemies[i].id 저장 */
        out[i].type = raid->enemies[i].type;
        out[i].state = raid->enemies[i].state;
        out[i].summoner_id = raid->enemies[i].summoner_id; /* out[i].summoner_id: raid->enemies[i].summoner_id 저장 */
        out[i].runtime = raid->enemies[i].runtime;
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_ledger(const CoreWorld *world, CoreLedgerView *out) { /* 장부 처리를 조회함 */
    if (world == NULL || out == NULL) { /* world == NULL || out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    /* 내부 장부와 뷰가 같은 [자원][항목] 모양이므로 통째로 복사합니다 */
    _Static_assert(sizeof(out->today) == sizeof(world->ledger.today), "ledger view shape");
    memcpy(out->today, world->ledger.today, sizeof(out->today));
    memcpy(out->yesterday, world->ledger.yesterday, sizeof(out->yesterday)); /* world->ledger.yesterday 내용을 out의 yesterday로 복사함 */
    return CORE_OK;
}

CORE_API int32_t core_get_market(const CoreWorld *world, CoreMarketView *out) { /* 거래소 처리를 조회함 */
    if (!world || !out)
        return CORE_ERR_NULL_ARG;
    memset(out, 0, sizeof(*out)); /* 적 정보(out) 메모리를 0으로 채움 */
    expansion_read_market(world, out);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_merchant(const CoreWorld *world, CoreMerchantView *out) { /* 상인 처리를 조회함 */
    int32_t i; /* i 저장 공간을 선언함 */
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    memset(out, 0, sizeof(*out));
    out->days_left = world->merchant.days_left; /* out의 일수 왼쪽(days_left): world->merchant.days_left 저장 */
    out->deal_count = world->merchant.deal_count;
    for (i = 0; i < world->merchant.deal_count; i++) {
        const MerchantDeal *deal = &world->merchant.deals[i]; /* deal: 초기값으로 &world->merchant.deals[i] 이용 */
        out->deals[i].give_resource = deal->give_resource;
        out->deals[i].give_amount = deal->give_amount;
        out->deals[i].get_resource = deal->get_resource; /* out->deals[i].get_resource: deal의 조회 자원(get_resource) 저장 */
        out->deals[i].get_amount = deal->get_amount;
        out->deals[i].taken = deal->taken; /* out->deals[i].taken: deal의 taken 저장 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_research(const CoreWorld *world, int32_t index, CoreResearchView *out) { /* 연구 처리를 조회함 */
    const ResearchDef *def; /* 건물 정의(def) 저장 공간을 선언함 */
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    def = defs_research(&world->defs, index);
    if (def == NULL) { /* def == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    memset(out, 0, sizeof(*out)); /* 적 정보(out) 메모리를 0으로 채움 */
    out->index = index;
    out->branch = def->branch;
    out->requires = def->requires; /* out의 requires: def의 requires 저장 */
    out->required_rank = def->required_rank;
    out->cost_gold = def->cost_gold;
    out->cost_mana = def->cost_mana; /* out의 비용 마정석(cost_mana): def의 비용 마정석(cost_mana) 저장 */
    out->points = def->points;
    out->effect = def->effect;
    out->value = def->value; /* out의 값(value): def의 값(value) 저장 */
    out->state = research_state_of(world, index);
    out->progress = world->research.active == index ? world->research.progress_milli / 1000 : 0;
    memcpy(out->key, def->key, CORE_KEY_BYTES); /* def의 키(key) 내용을 out의 키(key)로 복사함 */
    out->key[CORE_KEY_BYTES - 1] = '\0';
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_rank(const CoreWorld *world, CoreRankView *out) { /* 등급 처리를 조회함 */
    if (world == NULL || out == NULL) { /* world == NULL || out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    rank_fill_view(world, out); /* 등급 fill 조회정보 처리에 rank_fill_view 함수를 이용함 */
    return CORE_OK;
}

CORE_API int32_t core_get_run_stats(const CoreWorld *world, CoreRunStatsView *out) { /* run 능력치목록 처리를 조회함 */
    if (world == NULL || out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    memset(out, 0, sizeof(*out));
    out->days = clock_day(&world->clock); /* out의 일수(days): clock_day 반환값 저장 */
    out->peak_population = world->stats.peak_population;
    out->raids_survived = world->battle.saved.raids_survived;
    out->enemies_killed = world->stats.enemies_killed; /* out의 적목록 killed(enemies_killed): world->stats.enemies_killed 저장 */
    out->villagers_died = world->stats.villagers_died;
    out->villagers_left = world->stats.villagers_left;
    out->buildings_built = world->stats.buildings_built; /* out의 건물목록 built(buildings_built): world->stats.buildings_built 저장 */
    out->research_done = world->research.done_count;
    out->rank = world->rank;
    out->outcome = world->outcome; /* out의 outcome: world의 outcome 저장 */
    out->lose_reason = world->lose_reason;
    out->victory_day = world->stats.victory_day;
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_difficulty(int32_t difficulty, CoreDifficultyView *out) { /* 난이도 처리를 조회함 */
    const DifficultyPreset *preset; /* preset 저장 공간을 선언함 */
    int32_t i;
    if (out == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (difficulty < 0 || difficulty >= CORE_DIFF_COUNT) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    preset = difficulty_preset(difficulty);
    memset(out, 0, sizeof(*out)); /* 적 정보(out) 메모리를 0으로 채움 */
    out->difficulty = difficulty;
    out->start_villagers = ECO_START_POPULATION;
    for (i = 0; i < CORE_RES_COUNT; i++) { /* i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
        out->start_resources[i] = ECO_START_RESOURCES[i];
    }
    out->base_mood = preset->base_mood; /* out의 기준값 기분(base_mood): preset의 기준값 기분(base_mood) 저장 */
    out->raid_strength_pct = preset->raid_strength_pct;
    out->raid_interval_pct = preset->raid_interval_pct;
    out->nature_pct = preset->nature_pct; /* out의 자연 백분율(nature_pct): preset의 자연 백분율(nature_pct) 저장 */
    out->tribute_pct = preset->tribute_pct;
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_get_repair_cost(const CoreWorld *world, int32_t building_id, int32_t *out_cost, /* repair 비용 처리를 조회함 */
                                      int32_t count) { /* core_get_repair_cost 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    const Building *building;
    if (world == NULL || out_cost == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (count != CORE_RES_COUNT) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    building = entity_find_building(world, building_id);
    if (building == NULL) { /* building == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    placement_repair_cost(world, building, out_cost); /* 배치 repair 비용 처리에 placement_repair_cost 함수를 이용함 */
    return CORE_OK;
}

/* ---- 배치와 명령 ------------------------------------------------------ */

CORE_API int32_t core_can_place(const CoreWorld *world, int32_t type, int32_t x, int32_t y, /* place 처리를 가능 여부를 판정함 */
                                CorePlacementView *out) {
    if (world == NULL || out == NULL) { /* world == NULL || out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    expansion_place_check(world, type, x, y, 0, 0, out); /* 검사 처리를 배치함 (expansion_place_check) */
    return CORE_OK;
}

CORE_API int32_t core_place_building(CoreWorld *world, int32_t type, int32_t x, int32_t y, int32_t *out_id, /* 건물 처리를 배치함 */
                                     int32_t *out_reason) {
    int32_t id = 0;
    int32_t reason = CORE_PLACE_OK; /* 사유(reason): 초기값으로 코어 place 성공여부(CORE_PLACE_OK) 이용 */
    int rc;
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    rc = expansion_place(world, type, x, y, 0, &id, &reason);
    if (out_id != NULL) { /* out_id != NULL 조건에 따라 분기함 */
        *out_id = id;
    }
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = reason;
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_place_line(CoreWorld *world, int32_t type, int32_t x0, int32_t y0, int32_t x1, /* 줄 처리를 배치함 */
                                 int32_t y1, int32_t *out_placed, int32_t *out_reason) { /* core_place_line 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int32_t placed = 0;
    int32_t reason = CORE_PLACE_OK;
    int rc; /* rc 저장 공간을 선언함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    rc = placement_line(world, type, x0, y0, x1, y1, &placed, &reason);
    if (out_placed != NULL) { /* out_placed != NULL 조건에 따라 분기함 */
        *out_placed = placed;
    }
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = reason;
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_demolish(CoreWorld *world, int32_t building_id) { /* 철거 관련 처리를 수행함 */
    Building *building; /* 건물(building) 저장 공간을 선언함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    building = entity_find_building(world, building_id);
    if (building == NULL) { /* building == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    return expansion_demolish(world, building); /* expansion_demolish 반환값 반환 */
}

CORE_API int32_t core_remove_road(CoreWorld *world, int32_t x, int32_t y) { /* 도로 처리를 제거함 */
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    return expansion_remove_road(world, x, y); /* expansion_remove_road 반환값 반환 */
}

CORE_API int32_t core_assign_worker(CoreWorld *world, int32_t villager_id, int32_t building_id) { /* core_assign_worker: 주민을 지정 건물의 직원으로 배치함 */
    Villager *villager; /* 주민(villager) 저장 공간을 선언함 */
    Building *building;
    int rc;
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    villager = entity_find_villager(world, villager_id); /* 주민(villager): 식별자로 찾은 주민 저장 */
    building = entity_find_building(world, building_id);
    if (villager == NULL || building == NULL) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    int update_sight = world->expansion && villager->workplace &&
                       expansion_working_present(world, villager->workplace, villager); /* expansion_working_present 함수를 호출함 */
    rc = jobs_assign_manual(world, villager, building);
    if (rc == CORE_OK) {
        tutorial_note_assign(world); /* 튜토리얼 목표 "주민을 직접 배치하기" */
        if (update_sight)
            expansion_visibility(world); /* 현재 시야와 발견 기록을 갱신함 */
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_unassign_worker(CoreWorld *world, int32_t villager_id) { /* unassign 일꾼 관련 처리를 수행함 */
    Villager *villager; /* 주민(villager) 저장 공간을 선언함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    villager = entity_find_villager(world, villager_id);
    if (villager == NULL) { /* villager == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    int update_sight = world->expansion && villager->workplace && /* 갱신 시야(update_sight): 초기값으로 world->expansion && villager->workplace && 이용 */
                       expansion_working_present(world, villager->workplace, villager);
    jobs_unassign_manual(world, villager);
    if (update_sight) /* update_sight 조건에 따라 분기함 */
        expansion_visibility(world);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_release_worker(CoreWorld *world, int32_t villager_id) { /* 해제 일꾼 관련 처리를 수행함 */
    Villager *villager; /* 주민(villager) 저장 공간을 선언함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    villager = entity_find_villager(world, villager_id);
    if (villager == NULL) { /* villager == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    jobs_release_manual(world, villager); /* jobs 해제 manual 처리에 jobs_release_manual 함수를 이용함 */
    return CORE_OK;
}

CORE_API int32_t core_set_auto_assign(CoreWorld *world, int32_t building_id, int32_t enabled) { /* auto 배치 처리를 설정함 */
    Building *building;
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (enabled != 0 && enabled != 1) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    building = entity_find_building(world, building_id);
    if (building == NULL) { /* building == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    building->auto_assign = enabled; /* building의 auto 배치(auto_assign): 사용여부(enabled) 저장 */
    if (enabled) {
        jobs_auto_assign(world); /* jobs auto 처리를 배정함 (jobs_auto_assign) */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_trade(CoreWorld *world, int32_t resource, int32_t lots, int32_t *out_gold, /* 거래 관련 처리를 수행함 */
                            int32_t *out_reason) { /* core_trade 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int gold = 0, reason = CORE_DENY_NONE;
    if (out_gold)
        *out_gold = 0; /* 출력값 금화(out_gold): 0 저장 */
    if (out_reason)
        *out_reason = CORE_DENY_NONE;
    if (!world) /* 월드(world) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    return expansion_trade(world, resource, lots, out_gold ? out_gold : &gold,
                           out_reason ? out_reason : &reason); /* if의 조건식에 out_reason ? out_reason : &reason) 항목을 결합함 */
}

CORE_API int32_t core_merchant_accept(CoreWorld *world, int32_t index, int32_t *out_reason) { /* 상인 accept 관련 처리를 수행함 */
    int32_t reason; /* 사유(reason) 저장 공간을 선언함 */
    int rc;
    if (out_reason != NULL) {
        *out_reason = CORE_DENY_NONE; /* 출력값 사유(out_reason): 코어 deny none(CORE_DENY_NONE) 저장 */
    }
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (index < 0 || index >= CORE_MERCHANT_MAX_DEALS) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    rc = merchant_accept(world, index, &reason);
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = reason;
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_repair(CoreWorld *world, int32_t building_id, int32_t *out_reason) { /* core_repair 함수의 처리 범위를 정의함 */
    Building *building; /* 건물(building) 저장 공간을 선언함 */
    int32_t reason;
    int rc;
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = CORE_DENY_NONE;
    }
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    building = entity_find_building(world, building_id); /* 건물(building): 식별자로 찾은 건물 저장 */
    if (building == NULL) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    rc = placement_repair(world, building, &reason);
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = reason;
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_start_research(CoreWorld *world, int32_t index, int32_t *out_reason) { /* 연구 처리를 시작함 */
    int32_t reason; /* 사유(reason) 저장 공간을 선언함 */
    int rc;
    if (out_reason != NULL) {
        *out_reason = CORE_DENY_NONE; /* 출력값 사유(out_reason): 코어 deny none(CORE_DENY_NONE) 저장 */
    }
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (defs_research(&world->defs, index) == NULL) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    rc = expansion_start_research(world, index, &reason);
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = reason;
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_rank_up(CoreWorld *world, int32_t *out_reason) { /* 등급 up 관련 처리를 수행함 */
    int32_t reason; /* 사유(reason) 저장 공간을 선언함 */
    int rc;
    if (out_reason != NULL) {
        *out_reason = CORE_DENY_NONE; /* 출력값 사유(out_reason): 코어 deny none(CORE_DENY_NONE) 저장 */
    }
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    rc = expansion_rank_up(world, &reason);
    if (out_reason != NULL) { /* out_reason != NULL 조건에 따라 분기함 */
        *out_reason = reason;
    }
    return rc; /* rc 반환 */
}

/* ---- 보고 ------------------------------------------------------------ */

CORE_API int32_t core_villager_arrived(CoreWorld *world, int32_t villager_id, int32_t intent_rev) { /* core_villager_arrived: 실제 도착한 주민의 이동·실내 상태를 코어에 반영함 */
    Villager *villager;
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    villager = entity_find_villager(world, villager_id); /* 주민(villager): 식별자로 찾은 주민 저장 */
    if (villager == NULL) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    return vil_arrived(world, villager, intent_rev); /* vil_arrived 반환값 반환 */
}

CORE_API int32_t core_villager_unreachable(CoreWorld *world, int32_t villager_id, int32_t intent_rev) { /* 주민 unreachable 관련 처리를 수행함 */
    Villager *villager; /* 주민(villager) 저장 공간을 선언함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    villager = entity_find_villager(world, villager_id);
    if (villager == NULL) { /* villager == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    return vil_unreachable(world, villager, intent_rev); /* vil_unreachable 반환값 반환 */
}

/* ---- 습격 보고 -------------------------------------------------------- */

#define REPORT_MAX_DAMAGE 100000

CORE_API int32_t core_report_building_damage(CoreWorld *world, int32_t raid_id, int32_t building_id, /* 보고서 건물 처리를 피해를 적용함 */
                                             int32_t damage) { /* core_report_building_damage 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (damage < 0 || damage > REPORT_MAX_DAMAGE) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    return threat_report_building_damage(world, raid_id, building_id, damage); /* threat_report_building_damage 반환값 반환 */
}

CORE_API int32_t core_report_villager_damage(CoreWorld *world, int32_t raid_id, int32_t villager_id, /* 보고서 주민 처리를 피해를 적용함 */
                                             int32_t damage) { /* core_report_villager_damage 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (world == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (damage < 0 || damage > REPORT_MAX_DAMAGE) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    return threat_report_villager_damage(world, raid_id, villager_id, damage); /* threat_report_villager_damage 반환값 반환 */
}

CORE_API int32_t core_report_enemy_killed(CoreWorld *world, int32_t raid_id, int32_t enemy_id) { /* 보고서 적 killed 관련 처리를 수행함 */
    return world == NULL ? CORE_ERR_NULL_ARG : threat_report_enemy_killed(world, raid_id, enemy_id); /* world == NULL ? CORE_ERR_NULL_ARG : threat_report_enemy_killed(world, rai… 반환 */
}

CORE_API int32_t core_report_loot(CoreWorld *world, int32_t raid_id, int32_t enemy_id, int32_t building_id, /* 보고서 전리품 관련 처리를 수행함 */
                                  int32_t *out_amount) { /* core_report_loot 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int32_t amount = 0;
    int rc;
    if (out_amount != NULL) { /* out_amount != NULL 조건에 따라 분기함 */
        *out_amount = 0;
    }
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    rc = threat_report_loot(world, raid_id, enemy_id, building_id, &amount); /* rc: threat_report_loot 반환값 저장 */
    if (out_amount != NULL) {
        *out_amount = amount; /* 출력값 수량(out_amount): 수량(amount) 저장 */
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_report_enemy_escaped(CoreWorld *world, int32_t raid_id, int32_t enemy_id) { /* 보고서 적 escaped 관련 처리를 수행함 */
    return world == NULL ? CORE_ERR_NULL_ARG : threat_report_enemy_escaped(world, raid_id, enemy_id); /* world == NULL ? CORE_ERR_NULL_ARG : threat_report_enemy_escaped(world, ra… 반환 */
}

CORE_API int32_t core_report_raid_ended(CoreWorld *world, int32_t raid_id) { /* 보고서 습격 ended 관련 처리를 수행함 */
    return world == NULL ? CORE_ERR_NULL_ARG : threat_report_raid_ended(world, raid_id); /* world == NULL ? CORE_ERR_NULL_ARG : threat_report_raid_ended(world, raid_… 반환 */
}

/* ---- 피드백, 저장, 디버그 ------------------------------------------------ */

CORE_API int32_t core_poll_event(CoreWorld *world, CoreEventView *out) { /* core_poll_event: 대기 중인 코어 알림을 하나 꺼냄 */
    Event event;
    if (world == NULL || out == NULL) { /* world == NULL || out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    if (!events_pop(&world->events, &event)) { /* !events_pop(&world->events, &event) 조건에 따라 분기함 */
        memset(out, 0, sizeof(*out));
        return 0; /* 0 반환 */
    }
    events_to_view(&event, out);
    return 1; /* 1 반환 */
}

CORE_API int32_t core_save(const CoreWorld *world, const char *path_utf8) { /* core_save: 현재 월드를 검사합과 함께 원자적으로 저장함 */
    if (world == NULL || path_utf8 == NULL) { /* world == NULL || path_utf8 == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    if (path_utf8[0] == '\0') { /* path_utf8[0] == '\0' 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    }
    return save_write(world, path_utf8); /* save_write 반환값 반환 */
}

CORE_API int32_t core_load(const char *path_utf8, const CoreDefs *defs, CoreWorld **out_world, /* core_load: 임시 월드로 저장을 검증한 뒤 불러옴 */
                           int32_t *out_error_line) { /* core_load 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int32_t line = 0;
    int rc;
    if (out_world == NULL) { /* out_world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    *out_world = NULL; /* 월드(out_world): 널 포인터 저장 */
    if (out_error_line != NULL) {
        *out_error_line = 0; /* 출력값 오류 줄(out_error_line): 0 저장 */
    }
    if (path_utf8 == NULL) {
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (path_utf8[0] == '\0') {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    rc = save_read(path_utf8, defs != NULL ? &defs->defs : NULL, out_world, &line);
    if (rc == CORE_OK && (*out_world)->load_version >= 16 && (*out_world)->load_version < CORE_SAVE_VERSION) { /* rc == CORE_OK && (*out_world)->load_version >= 16 && (*out_world)->load_version < CORE_SAVE_VER… 조건에 따라 분기함 */
        rc = save_migrate_v16(*out_world, path_utf8);
        if (rc != CORE_OK) { world_destroy(*out_world); *out_world = NULL; } /* rc != CORE_OK 조건에 따라 분기함 */
    }
    if (out_error_line != NULL) {
        *out_error_line = line; /* 출력값 오류 줄(out_error_line): 줄(line) 저장 */
    }
    return rc; /* rc 반환 */
}

CORE_API int32_t core_peek_save(const char *path_utf8, const CoreDefs *defs, CoreSaveInfoView *out) { /* core_peek_save: 전체 월드 생성 전에 저장 파일의 기본 정보를 읽음 */
    World *world = NULL; /* 월드(world): 초기값으로 널 포인터 이용 */
    int32_t line = 0;
    int rc;
    if (out == NULL) { /* out == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    memset(out, 0, sizeof(*out)); /* 적 정보(out) 메모리를 0으로 채움 */
    if (path_utf8 == NULL) {
        out->result = CORE_ERR_NULL_ARG;
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    }
    if (path_utf8[0] == '\0') {
        out->result = CORE_ERR_INVALID_ARG; /* out의 결과(result): 코어 err invalid arg(CORE_ERR_INVALID_ARG) 저장 */
        return CORE_ERR_INVALID_ARG;
    }
    out->version = save_peek_version(path_utf8); /* out의 version: save_peek_version 반환값 저장 */
    /* 요약만 보려고 해도 파일 전체를 실제로 불러와 검사합니다: 목록에 "불러올 수 있음"이라고 보인 슬롯은
     * 정말로 불러올 수 있어야 하기 때문입니다. 세이브 하나는 작으므로(수십 KB) 슬롯 넷이면 금방입니다 */
    rc = save_read(path_utf8, defs != NULL ? &defs->defs : NULL, &world, &line);
    out->result = rc;
    out->error_line = line; /* out의 오류 줄(error_line): 줄(line) 저장 */
    if (rc != CORE_OK) {
        return rc; /* rc 반환 */
    }
    out->seed = world->seed;
    out->difficulty = world->difficulty; /* out의 난이도(difficulty): world의 난이도(difficulty) 저장 */
    out->tick = world->clock.tick;
    out->day = clock_day(&world->clock);
    out->year = exp_year(world); /* out의 연도(year): 현재 연도 저장 */
    out->season = exp_season(world);
    out->minute_of_day = clock_minute_of_day(&world->clock);
    out->rank = world->rank; /* out의 등급(rank): world의 등급(rank) 저장 */
    out->population = world->villager_count;
    out->outcome = world->outcome;
    memcpy(out->castle_name, world->castle_name, CORE_NAME_BYTES); /* world의 castle 이름(castle_name) 내용을 out의 castle 이름(castle_name)로 복사함 */
    out->castle_name[CORE_NAME_BYTES - 1] = '\0';
    world_destroy(world);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_check_castle_name(const char *name_utf8) { /* castle 이름 처리를 검사함 */
    if (name_utf8 == NULL) { /* name_utf8 == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    return world_name_is_valid(name_utf8, CORE_NAME_BYTES) ? CORE_OK : CORE_ERR_INVALID_ARG; /* world_name_is_valid(name_utf8, CORE_NAME_BYTES) ? CORE_OK : CORE_ERR_INVA… 반환 */
}

CORE_API int32_t core_debug_stress(CoreWorld *world, int32_t villagers, int32_t enemies) { /* 디버그 stress 관련 처리를 수행함 */
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    if (world->outcome == CORE_OUTCOME_LOST) { /* world->outcome == CORE_OUTCOME_LOST 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    }
    return debug_stress(world, villagers, enemies); /* debug_stress 반환값 반환 */
}

CORE_API int32_t core_validate(const CoreWorld *world) { /* core_validate: 월드의 불변 조건을 검사하고 위반 개수를 반환함 */
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    return validate_world(world, NULL, NULL); /* validate_world 반환값 반환 */
}

CORE_API int32_t core_state_hash(const CoreWorld *world, uint64_t *out_hash) { /* core_state_hash: 현재 월드의 의미 상태 해시를 계산함 */
    if (world == NULL || out_hash == NULL) { /* world == NULL || out_hash == NULL 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    }
    *out_hash = world_state_hash(world); /* 출력값 해시(out_hash): 월드 의미 상태 해시 저장 */
    return CORE_OK;
}
