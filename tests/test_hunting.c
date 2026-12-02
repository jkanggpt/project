/* hunting — 현행 기능별 회귀 사례 */
#include "fixtures/services.h"
#include "fixtures/settlement.h"

void test_settlement_hunting_and_debug_cap(void) { /* test_settlement_hunting_and_debug_cap의 회귀 검증 절차를 정의함 */
    World *w = fx_settlement_make_world();
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    CoreAnimalView *a = &w->expansion->animals[0];
    int region = a->region, id = a->id, food = EXP_ANIMALS[a->kind].food;
    int biomass = w->expansion->regions[region].biomass, mass = EXP_ANIMALS[a->kind].biomass; /* biomass: 초기값으로 w->expansion->regions[region].biomass, mass = EXP_ANIMALS[a->kind].biomass 이용 */
    int before = expansion_bank_have(w, CORE_RES_FOOD);
    CHECK_EQ(core_expansion_damage_animal(w, id, a->hp), CORE_OK);
    CHECK_EQ(w->expansion->regions[region].biomass, biomass - mass); /* w->expansion->regions[region].biomass의 기대값 biomass - mass 일치 여부를 검사함 */
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), before + food * 1000);
    CHECK_EQ(core_expansion_damage_animal(w, id, 100), CORE_ERR_NOT_FOUND);
    w->expansion->region_hunt_days[region][exp_day(w) % 12] = 5; /* w->expansion->region_hunt_days[region][exp_day(w) % 12]: 5 저장 */
    expansion_ecology_daily(w);
    CHECK_EQ(w->expansion->region_pressure_until[region], 0);
    int expiry = w->expansion->region_pressure_until[region]; /* expiry: 초기값으로 w->expansion->region_pressure_until[region] 이용 */
    w->clock.tick += 6 * 144;
    expansion_ecology_daily(w);
    CHECK_EQ(w->expansion->region_pressure_until[region], expiry); /* w->expansion->region_pressure_until[region]의 기대값 expiry 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_debug_wildlife(w, 360), CORE_OK);
    CoreSummaryView summary;
    core_get_summary(w, &summary); /* 월드 요약을 출력 구조체로 읽음 */
    CHECK_EQ(summary.wild_count, 360);
    CHECK_EQ(expansion_animal_spawn(w, 0, 1), 0);
    CHECK_EQ(core_expansion_debug_wildlife(w, 180), CORE_OK); /* core_expansion_debug_wildlife(w, 180)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    core_get_summary(w, &summary);
    CHECK_EQ(summary.wild_count, 180);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_services_hunter_retaliation(void) { /* test_services_hunter_retaliation의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(42); /* 월드(w): 초기값으로 fx_services_fresh 반환값 이용 */
    CHECK(w);
    Building *b = fx_services_facility(w, CORE_BLD_HUNTER_CAMP, 20, 20);
    CHECK(b); /* b 조건이 참인지 검사함 */
    Villager *v = w->villagers[0];
    CHECK_EQ(entity_link_worker(b, v, 2), CORE_OK);
    w->clock.tick = 54; /* w->clock.tick: 54 저장 */
    v->health = 50;
    v->meal_day = 1;
    v->needs.hunger = v->needs.rest = 100; /* v->needs.hunger: v->needs.rest = 100 저장 */
    v->mission = CORE_MISSION_SCOUT;
    v->mission_target = b->id;
    v->at_target = 0; /* v의 at 목표(at_target): 0 저장 */
    v->current_x_milli = 21500;
    v->current_y_milli = 21500;
    CoreAnimalView *a = &w->expansion->animals[0]; /* 동물(a): 초기값으로 &w->expansion->animals[0] 이용 */
    a->kind = 11;
    a->owner = 0;
    a->alive = 1; /* a의 생존여부(alive): 1 저장 */
    a->x_milli = 22500;
    a->y_milli = 21500;
    CHECK_EQ(expansion_hunter_threat(w, v, a->id), 1); /* expansion_hunter_threat(w, v, a->id)의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(v->mission_target, b->id);
    CHECK_EQ(core_expansion_outfit(w, v->id), 1);
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK(v->state != CORE_VS_FLEE);
    CHECK_EQ(core_expansion_outfit(w, v->id), 1);
    v->health = 35; /* v의 건강도(health): 35 저장 */
    CHECK_EQ(expansion_hunter_threat(w, v, a->id), 1);
    expansion_people_tick(w);
    CHECK_EQ(v->mission, CORE_MISSION_RETURN); /* v의 mission의 기대값 코어 mission return(CORE_MISSION_RETURN) 일치 여부를 검사함 */
    CHECK_EQ(v->target, b);
    v->at_target = 1;
    v->health = 69; /* v의 건강도(health): 69 저장 */
    v->current_x_milli = b->door_x * 1000 + 500;
    v->current_y_milli = b->door_y * 1000 + 500;
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK_EQ(v->health, 70);
    expansion_people_tick(w);
    CHECK(v->mission != CORE_MISSION_RETURN); /* v->mission != CORE_MISSION_RETURN 조건이 참인지 검사함 */
    a->kind = 12;
    v->health = 80;
    CHECK_EQ(expansion_hunter_threat(w, v, a->id), 1); /* expansion_hunter_threat(w, v, a->id)의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(v->hunt_retreat_reason, 2);
    CHECK_EQ(v->mission_target, b->id);
    w->clock.tick = 120; /* w->clock.tick: 120 저장 */
    CHECK_EQ(expansion_hunter_threat(w, v, a->id), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
