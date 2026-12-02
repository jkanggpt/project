/* buildings — 현행 기능별 회귀 사례 */
#include "fixtures/content.h"

void test_content_rank_groups(void) { /* test_content_rank_groups의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(14); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    CoreRankRequirementView rows[24];
    for (int rank = 0; rank < 5; rank++) { /* int rank = 0부터 rank < 5 동안 반복함 */
        w->rank = rank;
        int n = core_expansion_rank_requirements(w, rows, 24);
        CHECK(n > 0 && n <= 24); /* n > 0 && n <= 24 조건이 참인지 검사함 */
        for (int i = 0; i < n; i++)
            if (rows[i].kind == 2) {
                CHECK(rows[i].type_count > 0); /* rows[i].type_count > 0 조건이 참인지 검사함 */
                for (int j = 0; j < rows[i].type_count; j++) {
                    CoreExpansionBuildingInfo info;
                    core_expansion_building_info(rows[i].types[j], &info); /* 건물 종류의 표시 수치를 조회함 */
                    CHECK(info.rank <= rank);
                }
                for (int j = 0; j < w->building_count; j++) /* int j = 0부터 j < w->building_count 동안 반복함 */
                    for (int k = 0; k < rows[i].type_count; k++)
                        if (w->buildings[j]->type == rows[i].types[k])
                            w->buildings[j]->state = CORE_BSTATE_RUINED; /* w->buildings[j]->state: 코어 bstate ruined(CORE_BSTATE_RUINED) 저장 */
                Building *b = fx_content_content_facility(w, rows[i].types[0], 10 + rank * 10, 20 + i * 3);
                CHECK(b);
                b->state = CORE_BSTATE_CONSTRUCTING; /* b의 상태(state): 코어 bstate constructing(CORE_BSTATE_CONSTRUCTING) 저장 */
                CoreRankRequirementView copy[24];
                CHECK_EQ(core_expansion_rank_requirements(w, copy, 24), n);
                CHECK(!copy[i].satisfied); /* !copy[i].satisfied 조건이 참인지 검사함 */
                b->state = CORE_BSTATE_ACTIVE;
                CHECK_EQ(core_expansion_rank_requirements(w, copy, 24), n);
                CHECK(copy[i].satisfied); /* copy[i].satisfied 조건이 참인지 검사함 */
                CHECK_EQ(copy[i].building_id, b->id);
                b->state = CORE_BSTATE_RUINED; /* b의 상태(state): 코어 bstate ruined(CORE_BSTATE_RUINED) 저장 */
            }
    }
    w->rank = 5; /* w의 등급(rank): 5 저장 */
    CHECK_EQ(core_expansion_rank_requirements(w, rows, 24), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_content_catalog(void) { /* test_content_catalog의 회귀 검증 절차를 정의함 */
    CHECK_EQ(CORE_ABI_VERSION, 19); /* 코어 abi version(CORE_ABI_VERSION)의 기대값 19 일치 여부를 검사함 */
    CHECK_EQ(CORE_SAVE_VERSION, 18);
    CHECK_EQ(CORE_BLD_COUNT, 80);
    CHECK_EQ(CORE_EXP_ANIMALS, 40); /* 코어 exp 동물목록(CORE_EXP_ANIMALS)의 기대값 40 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_barter_count(), 85);
    CHECK(!strcmp(core_expansion_building_name(CORE_BLD_STALL), u8"가판대"));
    CHECK(!strcmp(core_expansion_building_name(CORE_BLD_RANCH), u8"축사")); /* !strcmp(core_expansion_building_name(CORE_BLD_RANCH), u8"축사") 조건이 참인지 검사함 */
    CHECK(!strcmp(core_expansion_building_name(CORE_BLD_STONE_ROAD), u8"자갈길"));
    int seen[CORE_BLD_COUNT] = {0};
    for (int i = 0; i < CORE_BLD_COUNT - 1; i++) { /* int i = 0부터 i < CORE_BLD_COUNT - 1 동안 반복함 */
        int type = core_expansion_display_building(i);
        CHECK(type > 0 && type < CORE_BLD_COUNT);
        CHECK(!seen[type]); /* !seen[type] 조건이 참인지 검사함 */
        seen[type] = 1;
    }
    for (int i = 1; i < CORE_BLD_COUNT; i++) /* int i = 1부터 i < CORE_BLD_COUNT 동안 반복함 */
        CHECK(seen[i]);
    CoreExpansionBuildingInfo clinic, light, road;
    core_expansion_building_info(CORE_BLD_CLINIC, &clinic); /* 건물 종류의 표시 수치를 조회함 */
    core_expansion_building_info(CORE_BLD_LIGHTHOUSE, &light);
    core_expansion_building_info(CORE_BLD_PAVED_ROAD, &road);
    CHECK_EQ(clinic.workers, 2); /* clinic의 직원정원(workers)의 기대값 2 일치 여부를 검사함 */
    CHECK_EQ(clinic.rank, 2);
    CHECK_EQ(light.sight, 12);
    CHECK_EQ(light.workers, 0); /* light의 직원정원(workers)의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(road.cost[CORE_RES_GOLD], 3);
    CHECK_EQ(road.cost[CORE_RES_STONE], 3);
    CHECK_EQ(road.cost[CORE_RES_BRICKS], 2); /* road.cost[CORE_RES_BRICKS]의 기대값 2 일치 여부를 검사함 */
}
