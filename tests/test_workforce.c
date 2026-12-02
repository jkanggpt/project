/* workforce — 현행 기능별 회귀 사례 */
#include "fixtures/labor.h"
#include "fixtures/lifecycle.h"

void test_labor_actual_labor_and_xp(void) { /* test_labor_actual_labor_and_xp의 회귀 검증 절차를 정의함 */
    World *w = fx_labor_world121();
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    Building *b = fx_labor_building121(w, CORE_BLD_GARDEN, 80, 80);
    Villager *v = w->villagers[0];
    CHECK_EQ(entity_link_worker(b, v, 2), CORE_OK); /* entity_link_worker(b, v, 2)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    v->meal_day = 1;
    v->traits[0] = v->traits[1] = -1;
    for (int i = 0; i < 36; i++) { /* int i = 0부터 i < 36 동안 반복함 */
        w->clock.tick = 48 + i;
        fx_labor_present121(v, b);
        v->target_x = b->x + v->id % b->w; /* v의 목표가로좌표(target_x): b->x + v->id % b->w 저장 */
        v->target_y = b->y + (v->id / b->w) % b->h;
        expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    }
    CHECK_EQ(v->skill_minutes[0], 360);
    for (int i = 0; i < 5; i++) /* int i = 0부터 i < 5 동안 반복함 */
        CHECK_EQ(v->stat_xp[i], ((int[]){2100, 0, 1800, 1200, 450}[i]));
    CHECK_EQ(v->xp_work_minutes[0], 0);
    CHECK_EQ(v->work_day_minutes, 360); /* v의 작업 일 게임분(work_day_minutes)의 기대값 360 일치 여부를 검사함 */
    CHECK(expansion_labor_milli(w, b) > 0);
    v->at_target = 0;
    CHECK_EQ(expansion_working_count(w, b), 0); /* expansion_working_count(w, b)의 기대값 0 일치 여부를 검사함 */
    b->daily_work_milli = 7500 * b->worker_count * 540;
    CHECK(expansion_labor_milli(w, b) <= 7500);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_workforce_economy_and_vision(void) { /* test_workforce_economy_and_vision의 회귀 검증 절차를 정의함 */
    int32_t base, mult, quantity, weights[5]; /* 기준값(base)·mult·quantity·weights[5] 저장 공간을 선언함 */
    CHECK_EQ(core_expansion_restock(1, 25, &base, &mult, &quantity), CORE_OK);
    CHECK_EQ(base, 30);
    CHECK_EQ(mult, 9000); /* mult의 기대값 9000 일치 여부를 검사함 */
    CHECK_EQ(quantity, 25);
    core_expansion_restock(2, 100, &base, &mult, &quantity);
    CHECK_EQ(base, 120); /* 기준값(base)의 기대값 120 일치 여부를 검사함 */
    CHECK_EQ(mult, 10000);
    CHECK_EQ(quantity, 120);
    core_expansion_restock(3, 750, &base, &mult, &quantity); /* 재입고 처리에 core_expansion_restock 함수를 이용함 */
    CHECK_EQ(base, 390);
    CHECK_EQ(mult, 13000);
    CHECK_EQ(quantity, 505); /* quantity의 기대값 505 일치 여부를 검사함 */
    core_expansion_restock(2, 416, &base, &mult, &quantity);
    CHECK_EQ(quantity, 140);
    core_expansion_restock(3, 725, &base, &mult, &quantity); /* 재입고 처리에 core_expansion_restock 함수를 이용함 */
    CHECK_EQ(quantity, 505);
    int previous = 0;
    for (int e = 25; e <= 750; e++) { /* int e = 25부터 e <= 750 동안 반복함 */
        core_expansion_restock(3, e, &base, &mult, &quantity);
        CHECK(mult >= previous);
        CHECK_EQ(quantity % 5, 0); /* quantity % 5의 기대값 0 일치 여부를 검사함 */
        previous = mult;
    }
    CHECK_EQ(core_expansion_skill_threshold(1), 6912); /* core_expansion_skill_threshold(1)의 기대값 6912 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_skill_threshold(2), 48 * 540);
    CHECK_EQ(core_expansion_skill_threshold(3), 120 * 540);
    CHECK_EQ(core_expansion_weights(CORE_BLD_BARRACKS, weights), CORE_OK); /* core_expansion_weights(CORE_BLD_BARRACKS, weights)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(weights[0], 35);
    CHECK_EQ(weights[4], 0);
    core_expansion_weights(CORE_BLD_TOWER, weights); /* 가중치목록 처리에 core_expansion_weights 함수를 이용함 */
    CHECK_EQ(weights[1], 40);
    CHECK_EQ(weights[3], 40);
    CoreNewGameParams p = {0}; /* 새 게임 설정(p): 모든 필드를 0으로 초기화함 */
    World *w = NULL;
    strcpy(p.castle_name, u8"교역 식량 실내 시야");
    p.seed = 42; /* p의 시드(seed): 42 저장 */
    p.ruleset = 1;
    CHECK_EQ(test_create_settlement(&p, &w), CORE_OK);
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    CHECK_EQ(w->expansion->market_next_restock_day, 5);
    w->clock.tick = 4 * 144 + 36; /* w->clock.tick: 4 * 144 + 36 저장 */
    expansion_candidates(w);
    CHECK_EQ(w->expansion->trade_stock[CORE_RES_FOOD], 30);
    Building *shop = entity_add_building(w, CORE_BLD_MARKET); /* 건물(shop): 초기값으로 entity_add_building 반환값 이용 */
    CHECK(shop != NULL);
    if (!shop) {
        core_destroy(w); /* 월드와 소유 메모리를 해제함 */
        return;
    }
    shop->state = CORE_BSTATE_ACTIVE; /* shop의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    shop->x = 40;
    shop->y = 40;
    shop->w = shop->h = 2; /* shop의 월드(w): shop->h = 2 저장 */
    shop->door_x = 41;
    shop->door_y = 42;
    shop->hp = 200; /* shop의 체력(hp): 200 저장 */
    CHECK_EQ(entity_link_worker(shop, w->villagers[0], 2), CORE_OK);
    CHECK(core_expansion_tradable(w, CORE_RES_FOOD));
    CHECK(!core_expansion_tradable(w, CORE_RES_GOLD_ORE)); /* !core_expansion_tradable(w, CORE_RES_GOLD_ORE) 조건이 참인지 검사함 */
    CHECK(!core_expansion_tradable(w, CORE_RES_MANA));
    w->expansion->market_next_restock_day = 5;
    w->clock.tick = 4 * 144 + 36; /* w->clock.tick: 4 * 144 + 36 저장 */
    w->expansion->market_staff_day = 4;
    w->expansion->market_staff_efficiency = 750;
    expansion_candidates(w); /* 이주후보목록 처리에 expansion_candidates 함수를 이용함 */
    CHECK_EQ(w->expansion->trade_stock[CORE_RES_FOOD], 155);
    CHECK_EQ(w->expansion->market_next_restock_day, 7);
    Villager *v = w->villagers[0]; /* 주민(v): 초기값으로 w->villagers[0] 이용 */
    v->incoming = 0;
    v->inside_building = shop->id;
    v->current_x_milli = 41500; /* v의 현재 가로좌표 천분단위(current_x_milli): 41500 저장 */
    v->current_y_milli = 42500;
    expansion_visibility(w);
    CHECK(w->expansion->visible[grid_index(&w->grid, 45, 42)]); /* w->expansion->visible[grid_index(&w->grid, 45, 42)] 조건이 참인지 검사함 */
    v->incoming = 1;
    expansion_visibility(w);
    CHECK(!w->expansion->visible[grid_index(&w->grid, 45, 42)]); /* !w->expansion->visible[grid_index(&w->grid, 45, 42)] 조건이 참인지 검사함 */
    v->incoming = 0;
    v->state = CORE_VS_LEAVING;
    expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    CHECK(!w->expansion->visible[grid_index(&w->grid, 45, 42)]);
    v->state = CORE_VS_WORKING;
    CHECK_EQ(entity_link_worker(shop, v, 2), CORE_OK); /* entity_link_worker(shop, v, 2)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    v->target = shop;
    v->target_x = 41;
    v->target_y = 42; /* v의 목표세로좌표(target_y): 42 저장 */
    v->at_target = 1;
    w->clock.tick = 48;
    v->needs.hunger = 10; /* v->needs.hunger: 10 저장 */
    v->health = 100;
    v->meal_day = 0;
    w->bank.amount[CORE_RES_FOOD] = 0; /* w->bank.amount[CORE_RES_FOOD]: 0 저장 */
    for (int i = 1; i < w->villager_count; i++)
        w->villagers[i]->incoming = 1;
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK_EQ(v->state, CORE_VS_WORKING);
    CHECK(v->skill_minutes[9] > 0);
    CHECK(w->expansion->market_staff_efficiency >= 25); /* w->expansion->market_staff_efficiency >= 25 조건이 참인지 검사함 */
    CHECK_EQ(w->expansion->market_staff_day, 1);
    int32_t requirements[CORE_RES_COUNT];
    core_expansion_daily_requirements(w, requirements); /* 합류 주민과 시설의 일일 필수 자원을 집계함 */
    CHECK_EQ(requirements[CORE_RES_FOOD], 1000);
    w->bank.amount[CORE_RES_FOOD] = 50;
    v->meal_day = 0; /* v의 meal 일(meal_day): 0 저장 */
    v->target = world_keep(w);
    v->target_x = v->target->door_x;
    v->target_y = v->target->door_y; /* v의 목표세로좌표(target_y): v->target->door_y 저장 */
    v->at_target = 1;
    v->current_x_milli = v->target_x * 1000 + 500;
    v->current_y_milli = v->target_y * 1000 + 500; /* v의 현재 세로좌표 천분단위(current_y_milli): v->target_y * 1000 + 500 저장 */
    v->hub_revision = -1;
    expansion_people_tick(w);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 49000); /* expansion_bank_have(w, CORE_RES_FOOD)의 기대값 49000 일치 여부를 검사함 */
    w->clock.tick = 60;
    v->needs.hunger = 1;
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 49000);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_workforce_uniform_route(void) { /* test_workforce_uniform_route의 회귀 검증 절차를 정의함 */
    for (int kind = 0; kind < 4; kind++) { /* int kind = 0부터 kind < 4 동안 반복함 */
        CoreNewGameParams p = {0};
        World *w = NULL, *loaded = NULL;
        int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
        strcpy(p.castle_name, u8"일터 환복 동선");
        p.seed = 42;
        p.ruleset = 1; /* p의 ruleset: 1 저장 */
        CHECK_EQ(test_create_settlement(&p, &w), CORE_OK);
        if (!w)
            return; /* 현재 함수 처리를 끝냄 */
        int type =
            (int[]){CORE_BLD_HUNTER_CAMP, CORE_BLD_HUNTING_LODGE, CORE_BLD_BARRACKS, CORE_BLD_GARRISON}[kind];
        Building *b = entity_add_building(w, type); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
        CHECK(b != NULL);
        if (!b) {
            core_destroy(w); /* 월드와 소유 메모리를 해제함 */
            return;
        }
        b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
        b->x = 80;
        b->y = 80;
        b->w = expansion_spec(type)->w; /* b의 월드(w): expansion_spec(type)->w 저장 */
        b->h = expansion_spec(type)->h;
        b->door_x = 81;
        b->door_y = 80 + b->h; /* b의 door 세로좌표(door_y): 80 + b->h 저장 */
        b->hp = w->defs.buildings[type].max_hp;
        expansion_ensure_building_serials(w);
        expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
        Villager *v = w->villagers[0];
        CHECK_EQ(entity_link_worker(b, v, 8), CORE_OK);
        v->needs.hunger = v->needs.rest = 100; /* v->needs.hunger: v->needs.rest = 100 저장 */
        v->health = 100;
        v->meal_day = 1;
        w->clock.tick = 54; /* w->clock.tick: 54 저장 */
        expansion_people_tick(w);
        CHECK_EQ(v->mission, CORE_MISSION_EQUIP);
        CHECK_EQ(v->target, b); /* v의 목표(target)의 기대값 건물(b) 일치 여부를 검사함 */
        CHECK_EQ(core_expansion_outfit(w, v->id), 0);
        v->at_target = 1;
        v->current_x_milli = b->door_x * 1000 + 500; /* v의 현재 가로좌표 천분단위(current_x_milli): b->door_x * 1000 + 500 저장 */
        v->current_y_milli = b->door_y * 1000 + 500;
        expansion_people_tick(w);
        CHECK_EQ(v->inside_building, b->id); /* v의 실내건물(inside_building)의 기대값 b의 식별자(id) 일치 여부를 검사함 */
        CHECK_EQ(core_expansion_outfit(w, v->id), 0);
        w->clock.tick += 2;
        expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
        CHECK_EQ(core_expansion_outfit(w, v->id), kind + 1);
        CHECK_EQ(v->inside_building, 0);
        v->current_x_milli = 97500; /* v의 현재 가로좌표 천분단위(current_x_milli): 97500 저장 */
        v->current_y_milli = 93500;
        v->at_target = 0;
        w->clock.tick = 115; /* w->clock.tick: 115 저장 */
        expansion_people_tick(w);
        CHECK_EQ(v->mission, CORE_MISSION_UNEQUIP);
        CHECK_EQ(v->target, b); /* v의 목표(target)의 기대값 건물(b) 일치 여부를 검사함 */
        CHECK_EQ(core_expansion_outfit(w, v->id), kind + 1);
        v->at_target = 1;
        v->current_x_milli = b->door_x * 1000 + 500; /* v의 현재 가로좌표 천분단위(current_x_milli): b->door_x * 1000 + 500 저장 */
        v->current_y_milli = b->door_y * 1000 + 500;
        expansion_people_tick(w);
        CHECK_EQ(v->inside_building, b->id); /* v의 실내건물(inside_building)의 기대값 b의 식별자(id) 일치 여부를 검사함 */
        CHECK_EQ(core_save(w, "uniform_route.sav"), CORE_OK);
        CHECK_EQ(core_load("uniform_route.sav", NULL, &loaded, &line), CORE_OK);
        if (loaded) { /* loaded 조건에 따라 분기함 */
            uint64_t x, y;
            core_state_hash(w, &x);
            core_state_hash(loaded, &y); /* 현재 월드의 의미 상태 해시를 계산함 */
            CHECK_EQ(x, y);
            core_destroy(loaded); /* 월드와 소유 메모리를 해제함 */
        }
        w->clock.tick += 2;
        expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
        CHECK_EQ(core_expansion_outfit(w, v->id), 0);
        CHECK_EQ(v->mission_target, 0);
        if (kind >= 2) { /* kind >= 2 조건에 따라 분기함 */
            w->expansion->alarm = 1;
            CoreWorkSchedule schedule;
            expansion_schedule(w, v, &schedule); /* 시설·주야간 근무조의 현재 일정을 계산함 */
            CHECK(schedule.on_duty);
        }
        core_destroy(w); /* 월드와 소유 메모리를 해제함 */
        remove("uniform_route.sav");
        remove("uniform_route.sav.bak"); /* 지정 경로의 파일을 제거함 */
    }
}
