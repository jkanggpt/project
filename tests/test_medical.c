/* medical — 현행 기능별 회귀 사례 */
#include "fixtures/content.h"
#include "fixtures/labor.h"
#include "fixtures/services.h" /* fixtures/services.h의 선언을 이용함 */

void test_labor_medical_actual_staff(void) { /* test_labor_medical_actual_staff의 회귀 검증 절차를 정의함 */
    World *w = fx_labor_world121();
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    Building *hospital = fx_labor_building121(w, CORE_BLD_HOSPITAL, 70, 70);
    w->clock.tick = 54; /* w->clock.tick: 54 저장 */
    for (int i = 0; i < 3; i++) {
        Villager *v = w->villagers[i];
        entity_link_worker(hospital, v, 3); /* 주민과 건물의 직원 연결을 양쪽에 반영함 */
        v->stats.intellect = i ? 4 : 6;
        fx_labor_present121(v, hospital); /* fx_labor_present121 함수를 호출함 */
    }
    Villager *a = w->villagers[0], *b = w->villagers[1], *off = w->villagers[2];
    off->at_target = 0; /* off의 at 목표(at_target): 0 저장 */
    int sum = expansion_work_percent(w, a, hospital->type) + expansion_work_percent(w, b, hospital->type);
    expansion_begin_work(w, a, hospital);
    expansion_begin_work(w, b, hospital); /* 작업 처리를 시작함 (expansion_begin_work) */
    CHECK_EQ(hospital->service_credit_milli, sum * 100 * 5 / (2 * 540));
    off->at_target = 1;
    CHECK_EQ(expansion_working_count(w, hospital), 3); /* expansion_working_count(w, hospital)의 기대값 3 일치 여부를 검사함 */
    core_destroy(w);
}

void test_services_water_and_medicine(void) { /* test_services_water_and_medicine의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(20);
    CHECK(w);
    Building *home = fx_services_facility(w, CORE_BLD_HOUSE, 20, 20), /* 건물(home): 초기값으로 fx_services_facility 반환값 이용 */
             *well = fx_services_facility(w, CORE_BLD_WELL, 26, 20),
             *tower = fx_services_facility(w, CORE_BLD_WATER_TOWER, 26, 21);
    CHECK(home && well && tower); /* home && well && tower 조건이 참인지 검사함 */
    while (w->villager_count < 65)
        CHECK(population_create(w, 21, 24));
    for (int i = 0; i < w->villager_count; i++) { /* int i = 0부터 i < w->villager_count 동안 반복함 */
        Villager *v = w->villagers[i];
        entity_unlink_resident(v);
        v->home = home; /* 수용 인원과 무관한 급수 대상 위치만 독립 검사 */
    }
    expansion_water_supply(w);
    CHECK(tower->water_served <= 60); /* tower->water_served <= 60 조건이 참인지 검사함 */
    CHECK(well->water_served <= 18);
    int total = 0;
    for (int i = 0; i < w->villager_count; i++) /* int i = 0부터 i < w->villager_count 동안 반복함 */
        total += w->villagers[i]->water_building != 0;
    CHECK(total > 60);
    Building *healer = fx_services_facility(w, CORE_BLD_HEALER, 40, 40), /* 건물(healer): 초기값으로 fx_services_facility 반환값 이용 */
             *hospital = fx_services_facility(w, CORE_BLD_HOSPITAL, 45, 40);
    CHECK(healer && hospital);
    Villager *v = w->villagers[0]; /* 주민(v): 초기값으로 w->villagers[0] 이용 */
    v->health = 100;
    v->critical = 0;
    v->sick_ticks = 0; /* v의 sick 틱수(sick_ticks): 0 저장 */
    CHECK_EQ(expansion_heal_herbs_required(w, v, healer), 2);
    CHECK_EQ(expansion_heal_herbs_required(w, v, hospital), 3);
    v->health = 35; /* v의 건강도(health): 35 저장 */
    CHECK_EQ(expansion_heal_herbs_required(w, v, healer), 3);
    v->sick_ticks = 10;
    w->expansion->plague_days = 2; /* w->expansion->plague_days: 2 저장 */
    CHECK_EQ(expansion_heal_herbs_required(w, v, healer), 4);
    CHECK_EQ(expansion_heal_herbs_required(w, v, hospital), 5);
    for (int i = 0; i < w->villager_count; i++) /* int i = 0부터 i < w->villager_count 동안 반복함 */
        w->villagers[i]->home = NULL;
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

/* 식사 때 배정된 우물의 물을 받으면 씻기도 합니다. 예전에는 물만 채워 우물에 따로 가지 않았고
   위생이 0까지 떨어져 우물을 지은 영지도 행복이 12 깎였습니다. */
void test_services_meal_water_hygiene(void) { /* test_services_meal_water_hygiene의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(21);
    CHECK(w); /* w 조건이 참인지 검사함 */
    if (!w)
        return;
    Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
    Building *home = fx_services_facility(w, CORE_BLD_SHACK, keep->door_x + 2, keep->door_y + 2),
             *well = fx_services_facility(w, CORE_BLD_WELL, keep->door_x + 4, keep->door_y + 2);
    CHECK(home && well); /* home && well 조건이 참인지 검사함 */
    Villager *v = w->villagers[0];
    entity_unlink_resident(v);
    CHECK_EQ(entity_link_resident(home, v, w->defs.buildings[home->type].resident_slots), CORE_OK); /* entity_link_resident(home, v, w->defs.buildings[home->…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    expansion_water_supply(w);
    CHECK_EQ(v->water_building, well->id);
    w->clock.tick = 4 * 144 + 66; /* 11:00, 잠자는 시각이 아님 */
    w->bank.amount[CORE_RES_FOOD] = 50;
    v->meal_day = exp_day(w) - 1;
    v->water = 85; /* 80 이상이면 아침 우물 나들이는 하지 않습니다 */
    v->hygiene = 0;
    v->sick_ticks = 0;
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    v->at_target = 1; /* 식사 장소에 도착 */
    expansion_people_tick(w);
    CHECK_EQ(v->meal_day, exp_day(w));
    CHECK_EQ(v->water, 100); /* v의 물(water)의 기대값 100 일치 여부를 검사함 */
    CHECK(v->hygiene >= 65);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_content_medical_qualification(void) { /* test_content_medical_qualification의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(11); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    w->clock.tick = 54;
    const int types[3] = {CORE_BLD_HEALER, CORE_BLD_CLINIC, CORE_BLD_HOSPITAL}; /* types[3]: 배열·구조체 초기 항목을 지정함 */
    const int stats[12][3] = {{3, 0, 0}, {4, 0, 0}, {5, 0, 0}, {6, 0, 0}, {7, 0, 0}, {4, 4, 0},
                              {5, 2, 0}, {6, 4, 0}, {6, 3, 0}, {5, 5, 0}, {6, 2, 2}, {4, 4, 4}};
    for (int t = 0; t < 3; t++) { /* int t = 0부터 t < 3 동안 반복함 */
        Building *b = fx_content_content_facility(w, types[t], 20 + t * 8, 20);
        CHECK(b);
        for (int k = 0; k < 12; k++) { /* int k = 0부터 k < 12 동안 반복함 */
            for (int i = 0; i < w->villager_count; i++)
                entity_unlink_worker(w->villagers[i]);
            int workers = 0, sum = 0, highest = 0; /* 직원정원(workers): 초기값으로 0, sum = 0, highest = 0 이용 */
            for (int i = 0; i < 3 && i < w->defs.buildings[types[t]].worker_slots; i++)
                if (stats[k][i]) {
                    Villager *v = w->villagers[i]; /* 주민(v): 초기값으로 w->villagers[i] 이용 */
                    CHECK_EQ(entity_link_worker(b, v, 3), CORE_OK);
                    v->stats.intellect = stats[k][i];
                    v->at_target = 1; /* v의 at 목표(at_target): 1 저장 */
                    v->inside_building = b->id;
                    v->state = CORE_VS_WORKING;
                    v->target = b; /* v의 목표(target): 건물(b) 저장 */
                    v->meal_day = 1;
                    v->needs.hunger = v->needs.rest = 100;
                    workers++; /* 직원정원(workers)를 1 증가시킴 */
                    sum += stats[k][i];
                    if (stats[k][i] > highest)
                        highest = stats[k][i]; /* highest: stats[k][i] 저장 */
                }
            CoreMedicalView med;
            CHECK_EQ(core_expansion_medical(w, b->id, &med), CORE_OK); /* core_expansion_medical(w, b->id, &med)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
            int qualified = t == 0   ? workers >= 1 && highest >= 4
                            : t == 1 ? workers >= 1 && highest >= 5 && sum >= 7
                                     : workers >= 2 && highest >= 6 && sum >= 10; /* CHECK_EQ 호출의 후속 인자를 지정함: : workers >= 2 && highest >= 6 && sum >= 10 */
            CHECK_EQ(med.qualified, qualified);
            CHECK_EQ(med.workers, workers);
            CHECK_EQ(med.base_patients, qualified ? (t == 0   ? 2 /* med의 기준값 patients(base_patients)의 기대값 qualified ? (t == 0 ? 일치 여부를 검사함 */
                                                     : t == 1 ? (workers == 1 ? 3 : 4)
                                                              : (workers == 2 ? 5 : 8))
                                                  : 0); /* CHECK_EQ 호출의 후속 인자를 지정함: : 0) */
            Villager *v = w->villagers[7];
            for (int sick = 0; sick < 4; sick++) {
                v->health = sick & 1 ? 35 : 100; /* v의 건강도(health): sick & 1 ? 35 : 100 저장 */
                v->critical = 0;
                v->sick_ticks = sick & 2 ? 10 : 0;
                w->expansion->plague_days = sick & 2 ? 1 : 0; /* w->expansion->plague_days: sick & 2 ? 1 : 0 저장 */
                CHECK_EQ(expansion_heal_herbs_required(w, v, b),
                         (t == 2 ? 3 : 2) + (!!(sick & 1)) + (!!(sick & 2))); /* CHECK_EQ 호출의 후속 인자를 지정함: (t == 2 ? 3 : 2) + (!!(sick & 1)) + (!!(sick & 2))) */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    core_destroy(w);
}
