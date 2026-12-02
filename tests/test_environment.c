/* environment — 현행 기능별 회귀 사례 */
#include "fixtures/services.h"

void test_services_world_and_clay(void) { /* test_services_world_and_clay의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(42); /* 월드(w): 초기값으로 fx_services_fresh 반환값 이용 */
    CHECK(w);
    CHECK_EQ(w->grid.width, 160);
    CHECK_EQ(w->expansion->water_count, 20); /* w->expansion->water_count의 기대값 20 일치 여부를 검사함 */
    int water = 0;
    for (int p = 0; p < w->expansion->cells; p++) {
        CoreExpansionTileView *t = &w->expansion->tiles[p]; /* 타일 정보(t): 초기값으로 &w->expansion->tiles[p] 이용 */
        if (w->grid.terrain[p] == CORE_TERRAIN_WATER) {
            water++;
            CHECK_EQ(t->clay_milli, 0); /* t의 점토 천분단위(clay_milli)의 기대값 0 일치 여부를 검사함 */
            CHECK(exp_dist(p % 160, p / 160, w->keep_x, w->keep_y) > 12);
        } else {
            CHECK(t->clay_milli > 0); /* t->clay_milli > 0 조건이 참인지 검사함 */
            CHECK_EQ(t->clay_milli, t->clay_initial_milli); /* t의 점토 천분단위(clay_milli)의 기대값 t의 점토 initial 천분단위(clay_initial_milli) 일치 여부를 검사함 */
        }
    }
    CHECK_EQ(water, 2304); /* 물(water)의 기대값 2304 일치 여부를 검사함 */
    CHECK_EQ(core_validate(w), 0);
    Building b = {0};
    b.id = 18; /* b의 식별자(id): 18 저장 */
    b.x = w->keep_x;
    b.y = w->keep_y;
    b.w = b.h = 2; /* b의 월드(w): b.h = 2 저장 */
    int before = 0, after = 0;
    for (int p = 0; p < w->expansion->cells; p++)
        before += w->expansion->tiles[p].clay_milli / 1000; /* 이전(before): w->expansion->tiles[p].clay_milli / 1000 더함 */
    CHECK_EQ(expansion_clay_take(w, &b, 4, 8000), 8000);
    int64_t exact = 0;
    for (int p = 0; p < w->expansion->cells; p++) { /* int p = 0부터 p < w->expansion->cells 동안 반복함 */
        after += w->expansion->tiles[p].clay_milli / 1000;
        exact += w->expansion->tiles[p].clay_initial_milli - w->expansion->tiles[p].clay_milli; /* exact: w->expansion->tiles[p].clay_initial_milli - w->expansion->tiles[p].clay_m… 더함 */
    }
    CHECK_EQ(exact, 8000);
    CHECK(after <= before); /* after <= before 조건이 참인지 검사함 */
    uint64_t hash, copyhash;
    World *copy = NULL;
    int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
    core_state_hash(w, &hash);
    CHECK_EQ(core_save(w, "services_roundtrip.sav"), CORE_OK);
    CHECK_EQ(core_load("services_roundtrip.sav", NULL, &copy, &line), CORE_OK); /* core_load("services_roundtrip.sav", NULL, &copy, &line)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    core_state_hash(copy, &copyhash);
    CHECK_EQ(hash, copyhash);
    core_destroy(copy); /* 월드와 소유 메모리를 해제함 */
    core_destroy(w);
    remove("services_roundtrip.sav");
    remove("services_roundtrip.sav.bak"); /* 지정 경로의 파일을 제거함 */
}
