/* livestock — 현행 기능별 회귀 사례 */
#include "fixtures/content.h"
#include "fixtures/labor.h"

void test_labor_livestock_age_and_breeding(void) { /* test_labor_livestock_age_and_breeding의 회귀 검증 절차를 정의함 */
    World *w = fx_labor_world121();
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    Building *b = fx_labor_building121(w, CORE_BLD_RANCH, 80, 80);
    w->bank.amount[CORE_RES_GOLD] = 1000;
    CHECK_EQ(core_expansion_buy_animal(w, b->id, 10), CORE_OK); /* core_expansion_buy_animal(w, b->id, 10)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_buy_animal(w, b->id, 10), CORE_OK);
    int first = w->expansion->animal_count - 2;
    CHECK_EQ(w->expansion->animals[first].age, 0); /* w->expansion->animals[first].age의 기대값 0 일치 여부를 검사함 */
    for (int i = first; i < first + 2; i++)
        w->expansion->animals[i].age = 7;
    b->daily_work_milli = w->defs.buildings[b->type].worker_slots * 540000; /* b의 일일 작업 천분단위(daily_work_milli): w->defs.buildings[b->type].worker_slots * 540000 저장 */
    b->breeding_progress[3] = 7000;
    w->bank.amount[CORE_RES_FOOD] = 100;
    expansion_animal_daily(w); /* 동물 처리를 하루 처리를 수행함 (expansion_animal_daily) */
    int adults = 0, babies = 0;
    for (int i = 0; i < w->expansion->animal_count; i++)
        if (w->expansion->animals[i].alive && w->expansion->animals[i].owner == b->id) { /* w->expansion->animals[i].alive && w->expansion->animals[i].owner == b->id 조건에 따라 분기함 */
            adults += w->expansion->animals[i].age >= 8;
            babies += w->expansion->animals[i].age == 0; /* babies: w->expansion->animals[i].age == 0 더함 */
        }
    CHECK_EQ(adults, 2);
    CHECK_EQ(babies, 2); /* babies의 기대값 2 일치 여부를 검사함 */
    CHECK_EQ(b->breeding_progress[3], 0);
    CHECK_EQ(b->feed_milli, 150);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 100550); /* expansion_bank_have(w, CORE_RES_FOOD)의 기대값 100550 일치 여부를 검사함 */
    for (int i = first; i < first + 2; i++)
        w->expansion->animals[i].age = 27;
    b->daily_work_milli = 0; /* b의 일일 작업 천분단위(daily_work_milli): 0 저장 */
    expansion_animal_daily(w);
    CHECK(!w->expansion->animals[first].alive);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_content_livestock_purchase(void) { /* test_content_livestock_purchase의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(10); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    Building *ranch = fx_content_content_facility(w, CORE_BLD_RANCH, 20, 20),
             *pasture = fx_content_content_facility(w, CORE_BLD_PASTURE, 30, 20); /* pasture: fx_content_content_facility 반환값 저장 */
    CHECK(ranch && pasture);
    const int kinds[7] = {7, 9, 8, 10, 32, 33, 34}, prices[7] = {35, 14, 18, 5, 20, 27, 9};
    for (int type = 0; type < 2; type++) /* int type = 0부터 type < 2 동안 반복함 */
        for (int k = 0; k < 7; k++) {
            Building *b = type ? pasture : ranch;
            CoreLivestockInfo info; /* 정보(info) 저장 공간을 선언함 */
            core_expansion_livestock_info(kinds[k], b->type, &info);
            CHECK_EQ(info.price, prices[k]);
            w->bank.amount[CORE_RES_GOLD] = prices[k] - 1; /* w->bank.amount[CORE_RES_GOLD]: prices[k] - 1 저장 */
            w->expansion->fractional[CORE_RES_GOLD] = 999;
            int n = w->expansion->animal_count;
            CHECK_EQ(core_expansion_buy_animal(w, b->id, kinds[k]), CORE_ERR_REJECTED); /* core_expansion_buy_animal(w, b->id, kinds[k])의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
            CHECK_EQ(w->expansion->animal_count, n);
            CHECK_EQ(expansion_bank_have(w, CORE_RES_GOLD), prices[k] * 1000 - 1);
            w->bank.amount[CORE_RES_GOLD] = prices[k]; /* w->bank.amount[CORE_RES_GOLD]: prices[k] 저장 */
            w->expansion->fractional[CORE_RES_GOLD] = 0;
            int rc = core_expansion_buy_animal(w, b->id, kinds[k]);
            CHECK_EQ(rc, info.allowed ? CORE_OK : CORE_ERR_REJECTED); /* rc의 기대값 info.allowed ? CORE_OK : CORE_ERR_REJECTED 일치 여부를 검사함 */
            CHECK_EQ(expansion_bank_have(w, CORE_RES_GOLD), info.allowed ? 0 : prices[k] * 1000);
        }
    fx_content_current_roundtrip(w); /* content 현재 roundtrip 처리에 fx_content_current_roundtrip 함수를 이용함 */
    core_destroy(w);
}

void test_content_livestock_daily_budget(void) { /* test_content_livestock_daily_budget의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(10);
    CHECK(w);
    Building *ranch = fx_content_content_facility(w, CORE_BLD_RANCH, 20, 20), /* 건물(ranch): 초기값으로 fx_content_content_facility 반환값 이용 */
             *pasture = fx_content_content_facility(w, CORE_BLD_PASTURE, 30, 20);
    CHECK(ranch && pasture);
    const int kinds[7] = {7, 9, 8, 10, 32, 33, 34}; /* kinds[7]: 배열·구조체 초기 항목을 지정함 */
    w->bank.amount[CORE_RES_GOLD] = 1000;
    for (int p = 0; p < w->expansion->cells; p++)
        w->expansion->tiles[p].biome = CORE_BIOME_GRASS; /* w->expansion->tiles[p].biome: 코어 바이옴 grass(CORE_BIOME_GRASS) 저장 */
    for (int k = 0; k < 7; k++)
        CHECK_EQ(core_expansion_buy_animal(w, k == 1 || k == 3 ? ranch->id : pasture->id, kinds[k]), CORE_OK);
    const int feed[4] = {2480, 1614, 1240, 808}; /* feed[4]: 배열·구조체 초기 항목을 지정함 */
    for (int mode = 0; mode < 4; mode++) {
        w->clock.tick = (mode % 2 ? 0 : 36 * 144);
        w->bank.amount[CORE_RES_FOOD] = 100; /* w->bank.amount[CORE_RES_FOOD]: 100 저장 */
        w->expansion->fractional[CORE_RES_FOOD] = 0;
        for (int i = 0; i < w->expansion->animal_count; i++)
            if (w->expansion->animals[i].owner) { /* w->expansion->animals[i].owner 조건에 따라 분기함 */
                CoreAnimalView *a = &w->expansion->animals[i];
                CoreLivestockInfo info;
                core_expansion_livestock_info(a->kind, CORE_BLD_PASTURE, &info); /* 가축 정보 처리에 core_expansion_livestock_info 함수를 이용함 */
                a->age = mode < 2 ? info.mature_days + 1 : 0;
            }
        int32_t daily[CORE_RES_COUNT]; /* daily[CORE_RES_COUNT] 저장 공간을 선언함 */
        CHECK_EQ(core_expansion_daily_requirements(w, daily), CORE_OK);
        CHECK_EQ(daily[CORE_RES_FOOD], 8000 + feed[mode]);
        expansion_animal_daily(w); /* 동물 처리를 하루 처리를 수행함 (expansion_animal_daily) */
        CHECK_EQ(ranch->feed_milli + pasture->feed_milli, feed[mode]);
        CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 100000 - feed[mode]); /* expansion_bank_have(w, CORE_RES_FOOD)의 기대값 100000 - feed[mode] 일치 여부를 검사함 */
    }
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
