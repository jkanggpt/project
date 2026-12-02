/* production — 현행 기능별 회귀 사례 */
#include "fixtures/content.h"
#include "fixtures/labor.h"

void test_labor_exact_crop_and_magic_cost(void) { /* test_labor_exact_crop_and_magic_cost의 회귀 검증 절차를 정의함 */
    World *w = fx_labor_world121();
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    Building *farm = fx_labor_building121(w, CORE_BLD_FARM, 80, 80);
    int baseline = 3 * 540 * 24 * 1000;
    w->clock.tick = 24 * 144 + 48; /* w->clock.tick: 24 * 144 + 48 저장 */
    farm->crop_labor_milli = baseline / 24 * 21 + baseline / 24 * 3 / 4;
    expansion_produce(w);
    CHECK_EQ(farm->annual_harvest_total, 543000); /* farm의 annual 수확 전체(annual_harvest_total)의 기대값 543000 일치 여부를 검사함 */
    farm->crop_year = 0;
    farm->pending_harvest_milli = 0;
    farm->annual_harvest_year = 0; /* farm의 annual 수확 연도(annual_harvest_year): 0 저장 */
    farm->annual_harvest_total = 0;
    farm->crop_labor_milli = baseline / 24 * 21 + baseline / 24 * 3 * 24 / 10;
    expansion_produce(w); /* expansion_produce 함수를 호출함 */
    CHECK_EQ(farm->annual_harvest_total, 705000);
    Building *magic = fx_labor_building121(w, CORE_BLD_MAGIC_WORKSHOP, 70, 70);
    int n = w->defs.buildings[magic->type].worker_slots; /* n: 초기값으로 w->defs.buildings[magic->type].worker_slots 이용 */
    magic->daily_work_milli = n * 540000 * 75 / 10;
    magic->actual_work_milli = n * 540000;
    w->expansion->distance[grid_index(&w->grid, magic->door_x, magic->door_y)] = 0; /* w->expansion->distance[grid_index(&w->grid, magic->door_x, …: 0 저장 */
    w->research.active = 0;
    w->bank.amount[CORE_RES_MANA] = 10;
    expansion_daily(w); /* 하루 단위 경제·주민·사건 처리를 진행함 */
    CHECK_EQ(w->bank.amount[CORE_RES_MANA], 9);
    CHECK_EQ(w->research.progress_milli, 22500);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_content_harvest_six_days(void) { /* test_content_harvest_six_days의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(42); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_content_content_facility(w, CORE_BLD_CROPLAND, 20, 20);
    CHECK(b); /* b 조건이 참인지 검사함 */
    const int totals[4] = {103000, 100000, 0, INT32_MAX}, percent[6] = {10, 25, 45, 70, 90, 100};
    for (int k = 0; k < 4; k++) {
        b->annual_harvest_year = 1; /* b의 annual 수확 연도(annual_harvest_year): 1 저장 */
        b->annual_harvest_total = totals[k];
        b->annual_harvest_released = b->annual_harvest_day = b->harvest_deferred_hi = b->harvest_deferred_lo =
            0; /* b->annual_harvest_released의 초기값·계산식을 이어 구성함 */
        for (int d = 0; d < 6; d++) {
            w->clock.tick = (24 + d) * 144 + 47;
            expansion_harvest_release(w); /* 수확 해제 처리에 expansion_harvest_release 함수를 이용함 */
            if (d == 0)
                CHECK_EQ(expansion_harvest_deferred(b), 0);
            w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
            expansion_harvest_release(w);
            CHECK_EQ(expansion_harvest_deferred(b), (int64_t)totals[k] * percent[d] / 100);
            expansion_harvest_release(w); /* 수확 해제 처리에 expansion_harvest_release 함수를 이용함 */
            CHECK_EQ(expansion_harvest_deferred(b), (int64_t)totals[k] * percent[d] / 100);
        }
        CHECK_EQ(b->annual_harvest_released, totals[k]); /* b의 annual 수확 released(annual_harvest_released)의 기대값 totals[k] 일치 여부를 검사함 */
    }
    b->annual_harvest_total = b->annual_harvest_released = 103000;
    b->annual_harvest_day = 30; /* b의 annual 수확 일(annual_harvest_day): 30 저장 */
    b->harvest_deferred_hi = b->harvest_deferred_lo = 0;
    expansion_harvest_defer(b, 5000000000LL);
    CHECK_EQ(expansion_harvest_deferred(b), 5000000000LL); /* expansion_harvest_deferred(b)의 기대값 5000000000LL 일치 여부를 검사함 */
    fx_content_current_roundtrip(w);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_content_harvest_actual_tick(void) { /* test_content_harvest_actual_tick의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(42); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_content_content_facility(w, CORE_BLD_CROPLAND, 20, 20);
    CHECK(b); /* b 조건이 참인지 검사함 */
    b->crop_year = 1;
    b->crop_labor_milli = 2 * 540 * 24 * 1000;
    w->clock.tick = 24 * 144 + 47; /* w->clock.tick: 24 * 144 + 47 저장 */
    CHECK_EQ(core_tick(w, 1), CORE_OK);
    CHECK_EQ(b->annual_harvest_total, 360000);
    CHECK_EQ(b->annual_harvest_released, 36000); /* b의 annual 수확 released(annual_harvest_released)의 기대값 36000 일치 여부를 검사함 */
    CHECK_EQ(b->annual_harvest_day, 25);
    CHECK_EQ(core_tick(w, 1), CORE_OK);
    CHECK_EQ(b->annual_harvest_released, 36000); /* b의 annual 수확 released(annual_harvest_released)의 기대값 36000 일치 여부를 검사함 */
    core_destroy(w);
}
