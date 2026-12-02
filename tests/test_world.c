/*
 * test_world.c — 월드 생성·해제, 틱, 결정성, 메모리 부족, 불변 조건 검사기
 */
#include <string.h>

#include "mem.h"
#include "fixtures/town.h" /* fixtures/town.h의 선언을 이용함 */
#include "test_town.h"
#include "test_util.h"
#include "validate.h" /* validate.h의 선언을 이용함 */
#include "world.h"

void test_world_create_and_destroy(void) { /* test_world_create_and_destroy의 회귀 검증 절차를 정의함 */
    CoreWorld *world = test_make_world(99, CORE_DIFF_HARSH); /* 월드(world): 초기값으로 test_make_world 반환값 이용 */
    CoreSummaryView summary;
    CHECK(world != NULL);
    CHECK_EQ(test_validate_verbose(world), 0); /* test_validate_verbose(world)의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(core_get_summary(world, &summary), CORE_OK);
    CHECK_EQ(summary.map_width, 160);
    CHECK_EQ(summary.map_height, 160); /* summary의 지도 높이(map_height)의 기대값 160 일치 여부를 검사함 */
    CHECK_EQ(summary.day, 1);
    CHECK_EQ(summary.minute_of_day, 6 * 60);
    CHECK_EQ(summary.difficulty, CORE_DIFF_HARSH); /* summary의 난이도(difficulty)의 기대값 코어 diff harsh(CORE_DIFF_HARSH) 일치 여부를 검사함 */
    CHECK_EQ(summary.keep_x, 80);
    CHECK_EQ(summary.keep_size, 4);
    CHECK(strcmp(summary.castle_name, u8"시험성") == 0); /* strcmp(summary.castle_name, u8"시험성") == 0 조건이 참인지 검사함 */
    CHECK(summary.cost_grid_rev >= 1);
    CHECK_EQ(summary.resource_capacity[CORE_RES_GOLD], ECO_MAX_AMOUNT);
    CHECK(summary.resource_capacity[CORE_RES_FOOD] > 0); /* summary.resource_capacity[CORE_RES_FOOD] > 0 조건이 참인지 검사함 */
    core_destroy(world);
    core_destroy(NULL); /* NULL 해제는 아무 일도 하지 않아야 함 */
}

void test_world_rejects_bad_params(void) { /* test_world_rejects_bad_params의 회귀 검증 절차를 정의함 */
    CoreNewGameParams params; /* 새 게임 설정(params) 저장 공간을 선언함 */
    CoreWorld *world = (CoreWorld *)&params; /* 실패하면 NULL 로 바뀌어야 함 */

    memset(&params, 0, sizeof(params));
    strcpy(params.castle_name, u8"성");
    params.seed = 1; /* params의 시드(seed): 1 저장 */
    params.difficulty = 3;
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    CHECK(world == NULL); /* world == NULL 조건이 참인지 검사함 */

    params.difficulty = -1;
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    params.difficulty = CORE_DIFF_NORMAL; /* params의 난이도(difficulty): 코어 diff 법선(CORE_DIFF_NORMAL) 저장 */
    params.seed = -5;
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    params.seed = 5; /* params의 시드(seed): 5 저장 */

    params.castle_name[0] = '\0'; /* 빈 이름 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    memset(params.castle_name, 'A', sizeof(params.castle_name)); /* '\0' 이 없음 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    strcpy(params.castle_name, "bad\nname"); /* 제어 문자 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    strcpy(params.castle_name, "\xEC\x84"); /* 잘린 UTF-8 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    strcpy(params.castle_name, "\xC0\xAF"); /* 너무 긴 표현 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    strcpy(params.castle_name, "\xED\xA0\x80"); /* 서로게이트 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_ERR_INVALID_ARG);
    CHECK(world == NULL);

    memset(params.castle_name, 0, sizeof(params.castle_name)); /* params의 castle 이름(castle_name) 메모리를 0으로 채움 */
    memset(params.castle_name, 'B', sizeof(params.castle_name) - 1); /* 최대 길이 47바이트는 허용 */
    CHECK_EQ(core_create(&params, NULL, &world), CORE_OK);
    CHECK(world != NULL);
    core_destroy(world); /* 월드와 소유 메모리를 해제함 */
}

void test_world_tick_emits_events(void) { /* test_world_tick_emits_events의 회귀 검증 절차를 정의함 */
    World *w = test_make_world(5, CORE_DIFF_NORMAL); /* 월드(w): 초기값으로 test_make_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_town_building(w, CORE_BLD_SHACK, 0);
    CHECK(b); /* b 조건이 참인지 검사함 */
    b->state = CORE_BSTATE_CONSTRUCTING;
    b->build_progress = w->defs.buildings[b->type].build_ticks - 1;
    CHECK_EQ(core_tick(w, 1), CORE_OK); /* core_tick(w, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(b->state, CORE_BSTATE_ACTIVE);
    CHECK_EQ(fx_town_events(w, CORE_EVT_BUILDING_COMPLETED), 1);
    test_keep_alive(w); /* 영주관 생존여부 처리에 test_keep_alive 함수를 이용함 */
    CHECK(test_run(w, 144 - 1));
    CoreSummaryView s;
    CHECK_EQ(core_get_summary(w, &s), CORE_OK); /* core_get_summary(w, &s)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(s.day, 2);
    CHECK_EQ(s.minute_of_day, 360);
    w->clock.tick = 12 * 144 + 36; /* w->clock.tick: 12 * 144 + 36 저장 */
    CHECK_EQ(core_get_summary(w, &s), CORE_OK);
    CHECK_EQ(s.season, CORE_SEASON_SUMMER);
    CHECK_EQ(s.day_of_season, 1); /* s의 일 of 계절(day_of_season)의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(core_validate(w), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_world_same_seed_same_state(void) { /* test_world_same_seed_same_state의 회귀 검증 절차를 정의함 */
    CoreWorld *a = test_make_world(777, CORE_DIFF_NORMAL); /* 월드(a): 초기값으로 test_make_world 반환값 이용 */
    CoreWorld *b = test_make_world(777, CORE_DIFF_NORMAL);
    uint64_t hash_a = 0;
    uint64_t hash_b = 1; /* 해시 b(hash_b): 초기값으로 1 이용 */
    int i;
    CHECK(a != NULL && b != NULL);
    /* 같은 양의 시간을 다른 크기로 나눠 진행해도 결과가 같아야 합니다 */
    CHECK_EQ(core_tick(a, 300), CORE_OK);
    for (i = 0; i < 300; i++) {
        CHECK_EQ(core_tick(b, 1), CORE_OK); /* core_tick(b, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    }
    CHECK_EQ(core_state_hash(a, &hash_a), CORE_OK);
    CHECK_EQ(core_state_hash(b, &hash_b), CORE_OK); /* core_state_hash(b, &hash_b)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(hash_a == hash_b);
    core_destroy(a);
    core_destroy(b); /* 월드와 소유 메모리를 해제함 */
}

void test_world_out_of_memory_is_clean(void) { /* test_world_out_of_memory_is_clean의 회귀 검증 절차를 정의함 */
    CoreNewGameParams params; /* 새 게임 설정(params) 저장 공간을 선언함 */
    long baseline = mem_test_live_blocks();
    long fail_after;
    int succeeded = 0; /* succeeded: 초기값으로 0 이용 */

    memset(&params, 0, sizeof(params));
    strcpy(params.castle_name, u8"메모리성");
    params.seed = 11; /* params의 시드(seed): 11 저장 */
    params.difficulty = CORE_DIFF_NORMAL;

    /* k 번째 할당에서 실패시키며 모든 실패 지점을 지나 봅니다 */
    for (fail_after = 0; fail_after < 512 && !succeeded; fail_after++) {
        CoreWorld *world = (CoreWorld *)&params;
        int32_t rc; /* rc 저장 공간을 선언함 */
        mem_test_fail_after(fail_after);
        rc = core_create(&params, NULL, &world);
        mem_test_fail_after(-1); /* 메모리 검사 fail 이후 처리에 mem_test_fail_after 함수를 이용함 */
        if (rc == CORE_OK) {
            CHECK(world != NULL);
            CHECK_EQ(test_validate_verbose(world), 0); /* test_validate_verbose(world)의 기대값 0 일치 여부를 검사함 */
            core_destroy(world);
            succeeded = 1;
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            CHECK_EQ(rc, CORE_ERR_OUT_OF_MEMORY);
            CHECK(world == NULL); /* world == NULL 조건이 참인지 검사함 */
        }
        /* 실패하든 성공하든 새는 블록이 없어야 합니다 */
        CHECK_EQ(mem_test_live_blocks(), baseline);
    }
    CHECK(succeeded); /* succeeded 조건이 참인지 검사함 */
    CHECK(fail_after > 3); /* 실패 지점이 여러 개 있었는지 */
}

static void count_report(void *context, const char *what) { /* 개수 보고서 관련 처리를 수행함 */
    (void)what; /* 사용하지 않는 what 인자를 명시함 */
    (*(int *)context)++;
}

void test_validate_detects_corruption(void) { /* test_validate_detects_corruption의 회귀 검증 절차를 정의함 */
    CoreWorld *world = test_make_world(3, CORE_DIFF_NORMAL);
    int reports = 0;
    uint8_t saved_terrain; /* 저장됨 지형(saved_terrain) 저장 공간을 선언함 */
    int32_t saved_cost;
    CHECK(world != NULL);
    CHECK_EQ(core_validate(world), 0); /* core_validate(world)의 기대값 0 일치 여부를 검사함 */

    world->bank.amount[CORE_RES_FOOD] = -1;
    CHECK(core_validate(world) > 0);
    world->bank.amount[CORE_RES_FOOD] = ECO_MAX_AMOUNT + 1; /* world->bank.amount[CORE_RES_FOOD]: ECO_MAX_AMOUNT + 1 저장 */
    CHECK(core_validate(world) > 0);
    world->bank.amount[CORE_RES_FOOD] = 0;
    CHECK_EQ(core_validate(world), 0); /* core_validate(world)의 기대값 0 일치 여부를 검사함 */

    saved_terrain = world->grid.terrain[0];
    world->grid.terrain[0] = 200;
    CHECK(core_validate(world) > 0); /* core_validate(world) > 0 조건이 참인지 검사함 */
    world->grid.terrain[0] = saved_terrain;

    saved_cost = world->grid.cost[5];
    world->grid.cost[5] = (uint8_t)(saved_cost + 1); /* world->grid.cost[5]: (uint8_t)(saved_cost + 1) 저장 */
    CHECK(validate_world(world, count_report, &reports) > 0);
    CHECK(reports > 0);
    world->grid.cost[5] = (uint8_t)saved_cost; /* world->grid.cost[5]: (uint8_t)saved_cost 저장 */

    world->grid.terrain[grid_index(&world->grid, world->keep_x, world->keep_y)] = CORE_TERRAIN_WATER;
    expansion_rebuild(world);
    CHECK(core_validate(world) > 0); /* core_validate(world) > 0 조건이 참인지 검사함 */
    world->grid.terrain[grid_index(&world->grid, world->keep_x, world->keep_y)] = CORE_TERRAIN_GRASS;
    expansion_rebuild(world);

    world->rng.inc = 2; /* world->rng.inc: 2 저장 */
    CHECK(core_validate(world) > 0);
    world->rng.inc = 3;
    world->clock.tick = -1; /* world->clock.tick: -1 저장 */
    CHECK(core_validate(world) > 0);
    world->clock.tick = 0;
    CHECK_EQ(core_validate(world), 0); /* core_validate(world)의 기대값 0 일치 여부를 검사함 */
    CHECK(validate_world(NULL, NULL, NULL) > 0);
    core_destroy(world); /* 월드와 소유 메모리를 해제함 */
}
