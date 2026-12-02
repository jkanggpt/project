/*
 * test_api.c — 공개 API 가 잘못된 인자에 죽지 않고 오류 코드를 돌려주는지
 */
#include <string.h>

#include "test_util.h"
#include "events.h" /* events.h의 선언을 이용함 */
#include "world.h"

void test_api_rejects_null_and_bad_args(void) { /* test_api_rejects_null_and_bad_args의 회귀 검증 절차를 정의함 */
    CoreWorld *world = test_make_world(1, CORE_DIFF_NORMAL); /* 월드(world): 초기값으로 test_make_world 반환값 이용 */
    CoreSummaryView summary;
    CoreEventView event;
    uint8_t small[16]; /* small[16] 저장 공간을 선언함 */
    int32_t width = 0;
    int32_t height = 0;
    int32_t line = 7; /* 줄(line): 초기값으로 7 이용 */
    uint64_t hash;
    CoreWorld *loaded = world;

    CHECK(world != NULL); /* world != NULL 조건이 참인지 검사함 */
    CHECK_EQ(core_create(NULL, NULL, &loaded), CORE_ERR_NULL_ARG);
    CHECK(loaded == NULL);
    CHECK_EQ(core_create(NULL, NULL, NULL), CORE_ERR_NULL_ARG); /* core_create(NULL, NULL, NULL)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_tick(NULL, 1), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_tick(world, 0), CORE_ERR_INVALID_ARG);
    CHECK_EQ(core_tick(world, -5), CORE_ERR_INVALID_ARG); /* core_tick(world, -5)의 기대값 코어 err invalid arg(CORE_ERR_INVALID_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_tick(world, 144 * 10 + 1), CORE_ERR_INVALID_ARG);
    CHECK_EQ(core_tick(world, 144 * 10), CORE_OK);
    CHECK_EQ(core_get_summary(NULL, &summary), CORE_ERR_NULL_ARG); /* core_get_summary(NULL, &summary)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_get_summary(world, NULL), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_get_map_size(world, NULL, &height), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_get_map_size(world, &width, &height), CORE_OK); /* core_get_map_size(world, &width, &height)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(width * height, 160 * 160);
    CHECK_EQ(core_copy_terrain(world, small, (int32_t)sizeof(small)), CORE_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ(core_copy_terrain(world, NULL, 100000), CORE_ERR_NULL_ARG); /* core_copy_terrain(world, NULL, 100000)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_copy_cost_grid(world, small, (int32_t)sizeof(small), NULL), CORE_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ(core_copy_cost_grid(NULL, small, (int32_t)sizeof(small), NULL), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_poll_event(NULL, &event), CORE_ERR_NULL_ARG); /* core_poll_event(NULL, &event)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_poll_event(world, NULL), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_save(NULL, "x.sav"), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_save(world, NULL), CORE_ERR_NULL_ARG); /* core_save(world, NULL)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_save(world, ""), CORE_ERR_INVALID_ARG);
    CHECK_EQ(core_load(NULL, NULL, &loaded, &line), CORE_ERR_NULL_ARG);
    CHECK_EQ(line, 0); /* 줄(line)의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(core_load("x.sav", NULL, NULL, NULL), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_load("", NULL, &loaded, NULL), CORE_ERR_INVALID_ARG);
    CHECK_EQ(core_validate(NULL), CORE_ERR_NULL_ARG); /* core_validate(NULL)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_state_hash(NULL, &hash), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_state_hash(world, NULL), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_get_config(NULL), CORE_ERR_NULL_ARG); /* core_get_config(NULL)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK(strcmp(core_result_name(CORE_ERR_FORMAT), "CORE_ERR_FORMAT") == 0);
    CHECK(strcmp(core_result_name(12345), "CORE_ERR_UNKNOWN") == 0);
    CHECK_EQ(core_validate(world), 0); /* core_validate(world)의 기대값 0 일치 여부를 검사함 */
    core_destroy(world);
}

void test_api_struct_sizes_and_config(void) { /* test_api_struct_sizes_and_config의 회귀 검증 절차를 정의함 */
    CoreStructSizes sizes;
    CoreConfigView config;
    CHECK_EQ(core_abi_version(), CORE_ABI_VERSION); /* core_abi_version()의 기대값 코어 abi version(CORE_ABI_VERSION) 일치 여부를 검사함 */
    CHECK_EQ(core_get_struct_sizes(NULL, (int32_t)sizeof(sizes)), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_get_struct_sizes(&sizes, 3), CORE_ERR_STRUCT_SIZE);
    CHECK_EQ(core_get_struct_sizes(&sizes, (int32_t)sizeof(sizes)), CORE_OK); /* core_get_struct_sizes(&sizes, (int32_t)sizeof(sizes))의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(sizes.new_game_params, (int32_t)sizeof(CoreNewGameParams));
    CHECK_EQ(sizes.summary_view, (int32_t)sizeof(CoreSummaryView));
    CHECK_EQ(sizes.event_view, 40 + 48); /* sizes의 사건 조회정보(event_view)의 기대값 40 + 48 일치 여부를 검사함 */
    /* 외부 호출자 에서 같은 크기가 나와야 하는 값: int 55개 + 자원·한도·변화 6개씩 + 이름 48바이트 */
    CHECK_EQ(sizes.summary_view, (55 + 3 * CORE_RES_COUNT + 23) * 4 + 48);
    CHECK_EQ(sizes.config_view, 21 * 4);
    CHECK_EQ(sizes.villager_view, 80 * 4 + 48); /* sizes의 주민 조회정보(villager_view)의 기대값 80 * 4 + 48 일치 여부를 검사함 */
    CHECK_EQ(sizes.building_view, 44 * 4);
    CHECK_EQ(sizes.building_def_view, 44 * 4 + 72);
    CHECK_EQ(sizes.trait_def_view, 6 * 4 + 24); /* sizes의 trait def 조회정보(trait_def_view)의 기대값 6 * 4 + 24 일치 여부를 검사함 */
    CHECK_EQ(sizes.placement_view, 22 * 4);
    CHECK_EQ(sizes.mood_term_view, 8);
    CHECK_EQ(sizes.ledger_view, 2 * CORE_RES_COUNT * CORE_LEDGER_COUNT * 4); /* sizes의 장부 조회정보(ledger_view)의 기대값 2 * CORE_RES_COUNT * CORE_LEDGER_COUNT * 4 일치 여부를 검사함 */
    CHECK_EQ(sizes.market_view, (2 + 4 * CORE_RES_COUNT) * 4);
    CHECK_EQ(sizes.merchant_view, (2 + 5 * CORE_MERCHANT_MAX_DEALS) * 4);
    CHECK_EQ(sizes.enemy_def_view, 10 * 4 + 24); /* sizes의 적 def 조회정보(enemy_def_view)의 기대값 10 * 4 + 24 일치 여부를 검사함 */
    CHECK_EQ(sizes.threat_view, 5 * 4);
    CHECK_EQ(sizes.raid_view, 41 * 4);
    CHECK_EQ(sizes.enemy_view, 151 * 4); /* sizes의 적 조회정보(enemy_view)의 기대값 151 * 4 일치 여부를 검사함 */
    CHECK_EQ(sizes.research_view, 11 * 4 + 24);
    CHECK_EQ(sizes.rank_view, 80);
    CHECK_EQ(sizes.run_stats_view, 12 * 4); /* sizes의 run 능력치목록 조회정보(run_stats_view)의 기대값 12 * 4 일치 여부를 검사함 */
    CHECK_EQ(sizes.difficulty_view, (2 + CORE_RES_COUNT + 5) * 4);
    CHECK_EQ(sizes.save_info_view, 13 * 4 + CORE_NAME_BYTES);

    CHECK_EQ(core_get_config(&config), CORE_OK); /* core_get_config(&config)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(config.abi_version, CORE_ABI_VERSION);
    CHECK_EQ(config.ticks_per_day * config.minutes_per_tick, 24 * 60);
    CHECK(config.real_ms_per_tick > 0); /* config.real_ms_per_tick > 0 조건이 참인지 검사함 */
    CHECK(config.max_speed >= 3);
    CHECK_EQ(config.resource_count, CORE_RES_COUNT);
    CHECK_EQ(config.terrain_count, CORE_TERRAIN_COUNT); /* config의 지형 개수(terrain_count)의 기대값 코어 지형 개수(CORE_TERRAIN_COUNT) 일치 여부를 검사함 */
}

void test_api_events_drain(void) { /* test_api_events_drain의 회귀 검증 절차를 정의함 */
    World *w = test_make_world(8, CORE_DIFF_NORMAL); /* 월드(w): 초기값으로 test_make_world 반환값 이용 */
    CHECK(w);
    for (int i = 0; i < EVENTS_MAX_CAPACITY + 10; i++)
        events_push_day(&w->events, CORE_EVT_DAY_STARTED, i); /* 사건목록 push 일 처리에 events_push_day 함수를 이용함 */
    CoreEventView e;
    int count = 0, warnings = 0;
    while (core_poll_event(w, &e) == 1) { /* core_poll_event(w, &e) == 1인 동안 반복함 */
        count++;
        warnings += e.type == CORE_EVT_WARNING; /* warnings: e.type == CORE_EVT_WARNING 더함 */
    }
    CHECK(count > 0 && count <= EVENTS_MAX_CAPACITY + 1);
    CHECK_EQ(warnings, 1); /* warnings의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(core_poll_event(w, &e), 0);
    CHECK_EQ(e.type, CORE_EVT_NONE);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
