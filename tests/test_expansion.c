/* test_expansion.c — 확장 규칙의 저장, 회전, 공유 자원과 경제 보존 검사 */
#include "expansion.h"
#include "mem.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static World *expanded(void) { /* expanded 함수의 처리 범위를 정의함 */
    CoreNewGameParams p = {0};
    World *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
    strcpy(p.castle_name, u8"확장 시험");
    p.seed = 7;
    p.difficulty = 1; /* p의 난이도(difficulty): 1 저장 */
    p.ruleset = 1;
    if (test_create_settlement(&p, &w) != CORE_OK) {
        test_fail(__FILE__, __LINE__, "expanded world creation"); /* test_fail 함수를 호출함 */
        return NULL;
    }
    return w; /* 월드(w) 반환 */
}
static Building *complete(World *w, int type, int x, int y, int rot) { /* complete 함수의 처리 범위를 정의함 */
    Building *b = entity_add_building(w, type); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
    const ExpansionBuildingSpec *s = expansion_spec(type);
    if (!b) {
        test_fail(__FILE__, __LINE__, "building allocation"); /* test_fail 함수를 호출함 */
        return NULL;
    }
    b->x = x; /* b의 가로좌표(x): 가로좌표(x) 저장 */
    b->y = y;
    b->w = (rot & 1) ? s->h : s->w;
    b->h = (rot & 1) ? s->w : s->h; /* b의 높이(h): (rot & 1) ? s->w : s->h 저장 */
    b->rotation = rot;
    b->state = CORE_BSTATE_ACTIVE;
    b->hp = s->hp; /* b의 체력(hp): s의 체력(hp) 저장 */
    b->door_x = x + b->w / 2;
    b->door_y = y + b->h;
    b->auto_assign = 0; /* b의 auto 배치(auto_assign): 0 저장 */
    b->completed_day = 1;
    return b; /* 건물(b) 반환 */
}
void test_expansion_world_and_save(void) { /* test_expansion_world_and_save의 회귀 검증 절차를 정의함 */
    World *w = expanded(), *loaded = NULL; /* 월드(w): 초기값으로 expanded(), *loaded = NULL 이용 */
    CoreSummaryView summary;
    uint64_t before, after;
    int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
    int i;
    CHECK(w != NULL);
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    CHECK_EQ(core_get_summary(w, &summary), CORE_OK);
    CHECK_EQ(summary.map_width, 160); /* summary의 지도 너비(map_width)의 기대값 160 일치 여부를 검사함 */
    CHECK_EQ(summary.population, 4);
    CHECK_EQ(summary.resources[CORE_RES_LOGS], 65);
    CHECK_EQ(summary.resources[CORE_RES_FOOD], 125); /* summary.resources[CORE_RES_FOOD]의 기대값 125 일치 여부를 검사함 */
    CHECK_EQ(w->defs.research_count, 24);
    CHECK_EQ(core_validate(w), 0);
    for (i = 0; i < 50; i++) { /* i = 0부터 i < 50 동안 반복함 */
        int j;
        for (j = 0; j < w->villager_count; j++)
            CHECK_EQ(core_villager_arrived(w, w->villagers[j]->id, w->villagers[j]->intent_rev), CORE_OK); /* core_villager_arrived(w, w->villagers[j]->id, w->villa…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(core_tick(w, 1), CORE_OK);
    }
    CHECK_EQ(core_validate(w), 0); /* core_validate(w)의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(core_state_hash(w, &before), CORE_OK);
    CHECK_EQ(core_save(w, "expansion_roundtrip.sav"), CORE_OK);
    CHECK_EQ(core_load("expansion_roundtrip.sav", NULL, &loaded, &line), CORE_OK); /* core_load("expansion_roundtrip.sav", NULL, &loaded, &l…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    if (loaded) {
        CHECK_EQ(core_state_hash(loaded, &after), CORE_OK);
        CHECK_EQ(before, after); /* 이전(before)의 기대값 이후(after) 일치 여부를 검사함 */
        CHECK_EQ(core_validate(loaded), 0);
        core_destroy(loaded); /* 월드와 소유 메모리를 해제함 */
    }
    core_destroy(w);
    (void)remove("expansion_roundtrip.sav"); /* 지정 경로의 파일을 제거함 */
    (void)remove("expansion_roundtrip.sav.bak");
}
void test_expansion_fuel_and_recipe(void) { /* test_expansion_fuel_and_recipe의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    Building *kiln;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    if (!w)
        return;
    w->bank.amount[CORE_RES_COAL] = 1; /* w->bank.amount[CORE_RES_COAL]: 1 저장 */
    w->bank.amount[CORE_RES_LOGS] = 10;
    w->bank.amount[CORE_RES_WOOD] = 10;
    CHECK_EQ(expansion_fuel(w, 500, 1), 500); /* expansion_fuel(w, 500, 1)의 기대값 500 일치 여부를 검사함 */
    CHECK_EQ(w->bank.amount[CORE_RES_COAL], 0);
    CHECK_EQ(w->expansion->fuel_milli, 2000);
    CHECK_EQ(w->bank.amount[CORE_RES_LOGS], 10); /* w->bank.amount[CORE_RES_LOGS]의 기대값 10 일치 여부를 검사함 */
    CHECK_EQ(expansion_fuel(w, 2000, 1), 2000);
    CHECK_EQ(w->expansion->fuel_milli, 0);
    CHECK_EQ(w->bank.amount[CORE_RES_WOOD], 10); /* w->bank.amount[CORE_RES_WOOD]의 기대값 10 일치 여부를 검사함 */
    kiln = complete(w, CORE_BLD_KILN, 90, 100, 0);
    kiln->daily_work_milli = 2 * 540000;
    w->bank.amount[CORE_RES_CLAY] = 6; /* w->bank.amount[CORE_RES_CLAY]: 6 저장 */
    w->bank.amount[CORE_RES_BRICKS] = 100;
    expansion_rebuild(w);
    w->grid.road[grid_index(&w->grid, kiln->door_x, kiln->door_y)] = 1; /* w->grid.road[grid_index(&w->grid, kiln->door_x, kiln->door_…: 1 저장 */
    w->expansion->distance[grid_index(&w->grid, kiln->door_x, kiln->door_y)] = 1;
    /* 일꾼이 없거나 산출 저장소가 가득 찬 가마는 원료를 태우지 않습니다. */
    expansion_daily(w);
    CHECK_EQ(w->bank.amount[CORE_RES_CLAY], 6);
    CHECK_EQ(w->bank.amount[CORE_RES_BRICKS], 100); /* w->bank.amount[CORE_RES_BRICKS]의 기대값 100 일치 여부를 검사함 */
    core_destroy(w);
}
void test_expansion_harvest_once(void) { /* test_expansion_harvest_once의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    Building *field;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    if (!w)
        return;
    field = complete(w, CORE_BLD_CROPLAND, 90, 100, 0); /* 건물(field): complete 반환값 저장 */
    field->crop_year = 1;
    field->crop_labor_milli = 2 * 540 * 24 * 1000;
    w->clock.tick = 24 * 144 + 48; /* w->clock.tick: 24 * 144 + 48 저장 */
    expansion_produce(w);
    CHECK_EQ(field->annual_harvest_total, 360000);
    CHECK_EQ(field->crop_labor_milli, 0); /* field의 영역자르기 labor 천분단위(crop_labor_milli)의 기대값 0 일치 여부를 검사함 */
    expansion_produce(w);
    CHECK_EQ(field->annual_harvest_total, 360000);
    field->crop_year = 1; /* field의 영역자르기 연도(crop_year): 1 저장 */
    field->crop_labor_milli = 2 * 540 * 24 * 1000;
    field->crop_drought = 1;
    field->pending_harvest_milli = 0; /* field의 대기항목 수확 천분단위(pending_harvest_milli): 0 저장 */
    expansion_produce(w);
    CHECK_EQ(field->annual_harvest_total, 360000);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_rotation_and_road_guard(void) { /* test_expansion_rotation_and_road_guard의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *b;
    CorePlacementView preview;
    int i, p; /* i·새 게임 설정(p) 저장 공간을 선언함 */
    CHECK(w != NULL);
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    w->rank = 5;
    for (i = 0; i < w->expansion->cells; i++) {
        w->expansion->tiles[i].explored = 1; /* w->expansion->tiles[i].explored: 1 저장 */
        w->expansion->visible[i] = 1;
    }
    CHECK_EQ(core_can_place_rotated(w, CORE_BLD_PASTURE, 80, 90, 1, &preview), CORE_OK); /* core_can_place_rotated(w, CORE_BLD_PASTURE, 80, 90, 1,…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(preview.w, 5);
    CHECK_EQ(preview.h, 6);
    CHECK_EQ(preview.door_x, 85); /* preview의 door 가로좌표(door_x)의 기대값 85 일치 여부를 검사함 */
    CHECK_EQ(preview.door_y, 93);
    /* 시작 성채 남문에서 두 칸 도로로 이어진 주거 시설을 만듭니다. */
    b = complete(w, CORE_BLD_COTTAGE, 101, 100, 0);
    b->door_x = 101;
    b->door_y = 99; /* b의 door 세로좌표(door_y): 99 저장 */
    for (i = 96; i <= 101; i++)
        w->grid.road[grid_index(&w->grid, i, 98)] = 1;
    w->grid.road[grid_index(&w->grid, 101, 99)] = 1; /* w->grid.road[grid_index(&w->grid, 101, 99)]: 1 저장 */
    expansion_rebuild(w);
    p = grid_index(&w->grid, 100, 98);
    CHECK(w->expansion->connected[grid_index(&w->grid, 101, 99)]); /* w->expansion->connected[grid_index(&w->grid, 101, 99)] 조건이 참인지 검사함 */
    CHECK_EQ(expansion_remove_road(w, 100, 98), CORE_ERR_REJECTED);
    CHECK_EQ(w->grid.road[p], 1);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_medical_and_growth(void) { /* test_expansion_medical_and_growth의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *clinic, *hospital;
    Villager *a, *b;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    if (!w)
        return;
    a = w->villagers[0]; /* 주민(a): w->villagers[0] 저장 */
    b = w->villagers[1];
    clinic = complete(w, CORE_BLD_HEALER, 80, 80, 0);
    hospital = complete(w, CORE_BLD_HOSPITAL, 84, 80, 0); /* 병원(hospital): complete 반환값 저장 */
    a->stats.intellect = 3;
    CHECK_EQ(entity_link_worker(clinic, a, 1), CORE_OK);
    CHECK(!expansion_qualified(w, clinic)); /* !expansion_qualified(w, clinic) 조건이 참인지 검사함 */
    a->stats.intellect = 4;
    CHECK(expansion_qualified(w, clinic));
    entity_unlink_worker(a); /* 주민과 건물의 직원 연결을 해제함 */
    a->stats.intellect = 6;
    b->stats.intellect = 4;
    CHECK_EQ(entity_link_worker(hospital, a, 3), CORE_OK); /* entity_link_worker(hospital, a, 3)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(!expansion_qualified(w, hospital));
    CHECK_EQ(entity_link_worker(hospital, b, 3), CORE_OK);
    CHECK(expansion_qualified(w, hospital)); /* expansion_qualified(w, hospital) 조건이 참인지 검사함 */
    CHECK(expansion_work_percent(w, a, CORE_BLD_HOSPITAL) >= 25);
    CHECK(expansion_work_percent(w, a, CORE_BLD_HOSPITAL) <= 400);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_alert_and_departure(void) { /* test_expansion_alert_and_departure의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Villager *v;
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    v = w->villagers[0];
    w->expansion->alarm = 1;
    CHECK_EQ(core_tick(w, 1), CORE_OK); /* core_tick(w, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->expansion->alarm, 0);
    v->state = CORE_VS_LEAVING;
    v->home = NULL; /* v의 집(home): 널 포인터 저장 */
    v->target_x = 0;
    v->target_y = w->keep_y;
    v->at_target = 0; /* v의 at 목표(at_target): 0 저장 */
    CHECK_EQ(core_tick(w, 1), CORE_OK);
    CHECK(v->state != CORE_VS_LEAVING);
    CHECK_EQ(expansion_permanent(w), 4); /* expansion_permanent(w)의 기대값 4 일치 여부를 검사함 */
    expansion_assign(w);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_shared_logging(void) { /* test_expansion_shared_logging의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *a, *b;
    CoreExpansionTileView *tree;
    int i; /* i 저장 공간을 선언함 */
    CHECK(w != NULL);
    for (i = 0; i < w->expansion->cells; i++) {
        w->expansion->tiles[i].tree_kind = 0; /* w->expansion->tiles[i].tree_kind: 0 저장 */
        w->expansion->tiles[i].tree_logs_milli = 0;
    }
    a = complete(w, CORE_BLD_LOGGING_SITE, 80, 80, 0); /* 건물(a): complete 반환값 저장 */
    b = complete(w, CORE_BLD_LOGGING_SITE, 84, 80, 0);
    CHECK_EQ(entity_link_worker(a, w->villagers[0], 2), CORE_OK);
    CHECK_EQ(entity_link_worker(b, w->villagers[1], 2), CORE_OK); /* entity_link_worker(b, w->villagers[1], 2)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    a->daily_work_milli = b->daily_work_milli = 1080000;
    tree = &w->expansion->tiles[grid_index(&w->grid, 83, 81)];
    tree->tree_kind = 2; /* tree의 나무 종류(tree_kind): 2 저장 */
    tree->tree_age = 48000;
    tree->tree_logs_milli = 28000;
    w->bank.amount[CORE_RES_LOGS] = 0; /* w->bank.amount[CORE_RES_LOGS]: 0 저장 */
    expansion_daily(w);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_LOGS), 10000);
    CHECK_EQ(tree->tree_used_milli, 10000); /* tree의 나무 사용량 천분단위(tree_used_milli)의 기대값 10000 일치 여부를 검사함 */
    CHECK_EQ(tree->tree_logs_milli, 18000);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_protected_gate(void) { /* test_expansion_protected_gate의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *gate = NULL;
    int x, y;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    for (y = 75; y <= 81; y++)
        for (x = 75; x <= 81; x++)
            if (x == 75 || x == 81 || y == 75 || y == 81) { /* x == 75 || x == 81 || y == 75 || y == 81 조건에 따라 분기함 */
                Building *b =
                    complete(w, x == 78 && y == 81 ? CORE_BLD_PALISADE_GATE : CORE_BLD_PALISADE, x, y, 0);
                if (x == 78 && y == 81) /* x == 78 && y == 81 조건에 따라 분기함 */
                    gate = b;
            }
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    CHECK(w->expansion->protected_cells[grid_index(&w->grid, 78, 78)]);
    CHECK_EQ(w->grid.block[grid_index(&w->grid, 78, 81)], GRID_BLOCK_GATE);
    gate->state = CORE_BSTATE_CONSTRUCTING; /* gate의 상태(state): 코어 bstate constructing(CORE_BSTATE_CONSTRUCTING) 저장 */
    expansion_rebuild(w);
    CHECK(!w->expansion->protected_cells[grid_index(&w->grid, 78, 78)]);
    gate->state = CORE_BSTATE_RUINED; /* gate의 상태(state): 코어 bstate ruined(CORE_BSTATE_RUINED) 저장 */
    expansion_rebuild(w);
    CHECK(!w->expansion->protected_cells[grid_index(&w->grid, 78, 78)]);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_candidates_and_housing(void) { /* test_expansion_candidates_and_housing의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *home, *well;
    CoreCandidateView saved[15];
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    memcpy(saved, w->expansion->candidates, sizeof(saved));
    home = complete(w, CORE_BLD_SHACK, 80, 80, 0);
    well = complete(w, CORE_BLD_WELL, 83, 80, 0); /* well: complete 반환값 저장 */
    expansion_rebuild(w);
    expansion_water_supply(w);
    CHECK_EQ(expansion_available_housing(w), 1); /* expansion_available_housing(w)의 기대값 1 일치 여부를 검사함 */
    well->state = CORE_BSTATE_RUINED;
    expansion_rebuild(w);
    CHECK_EQ(expansion_available_housing(w), 0); /* expansion_available_housing(w)의 기대값 0 일치 여부를 검사함 */
    home->state = CORE_BSTATE_RUINED;
    expansion_rebuild(w);
    expansion_candidates(w); /* 이주후보목록 처리에 expansion_candidates 함수를 이용함 */
    CHECK_EQ(memcmp(saved, w->expansion->candidates, sizeof(saved)), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_feed_before_output(void) { /* test_expansion_feed_before_output의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *a, *b;
    int32_t rc;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    a = complete(w, CORE_BLD_PASTURE, 80, 80, 0);
    b = complete(w, CORE_BLD_PASTURE, 84, 80, 0);
    w->bank.amount[CORE_RES_GOLD] = 1000; /* w->bank.amount[CORE_RES_GOLD]: 1000 저장 */
    CHECK_EQ(core_expansion_buy_animal(w, a->id, 7), CORE_OK);
    CHECK_EQ(core_expansion_buy_animal(w, b->id, 7), CORE_OK);
    CHECK_EQ(entity_link_worker(a, w->villagers[0], 3), CORE_OK); /* entity_link_worker(a, w->villagers[0], 3)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(entity_link_worker(b, w->villagers[1], 3), CORE_OK);
    a->daily_work_milli = b->daily_work_milli = w->defs.buildings[CORE_BLD_PASTURE].worker_slots * 540000;
    w->expansion->animals[w->expansion->animal_count - 1].age = 24; /* w->expansion->animals[w->expansion->animal_count - 1].age: 24 저장 */
    w->expansion->animals[w->expansion->animal_count - 2].age = 24;
    for (int p = 0; p < w->expansion->cells; p++)
        w->expansion->tiles[p].biome = CORE_BIOME_DESERT; /* w->expansion->tiles[p].biome: 코어 바이옴 desert(CORE_BIOME_DESERT) 저장 */
    w->bank.amount[CORE_RES_FOOD] = 0;
    w->expansion->fractional[CORE_RES_FOOD] = 600;
    expansion_animal_daily(w); /* 동물 처리를 하루 처리를 수행함 (expansion_animal_daily) */
    /* 첫 소의 산출물을 두 번째 소의 당일 사료로 쓸 수 없습니다. */
    CHECK_EQ(w->expansion->animals[w->expansion->animal_count - 1].starve_days, 1);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 1015);
    rc = core_expansion_damage_animal(w, w->expansion->animals[w->expansion->animal_count - 1].id, 50); /* rc: core_expansion_damage_animal 반환값 저장 */
    CHECK_EQ(rc, CORE_OK);
    w->expansion->animals[w->expansion->animal_count - 1].alive = 0;
    w->bank.amount[CORE_RES_FOOD] = 0; /* w->bank.amount[CORE_RES_FOOD]: 0 저장 */
    w->expansion->fractional[CORE_RES_FOOD] = 300;
    expansion_animal_daily(w);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 515); /* expansion_bank_have(w, CORE_RES_FOOD)의 기대값 515 일치 여부를 검사함 */
    core_destroy(w);
}
void test_expansion_xp_and_stock(void) { /* test_expansion_xp_and_stock의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    Villager *v;
    int initial; /* initial 저장 공간을 선언함 */
    CHECK(w != NULL);
    v = w->villagers[0];
    initial = v->initial_stats[0]; /* initial: v->initial_stats[0] 저장 */
    expansion_add_xp(v, 0, 1000000);
    CHECK_EQ(v->stats.strength, initial + 3 > 10 ? 10 : initial + 3);
    w->bank.amount[CORE_RES_FOOD] = 500; /* w->bank.amount[CORE_RES_FOOD]: 500 저장 */
    CHECK_EQ(expansion_bank_add(w, CORE_RES_FOOD, -1200, CORE_LEDGER_CONSUMPTION), -1200);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_FOOD), 498800);
    CHECK_EQ(expansion_bank_add(w, CORE_RES_FOOD, 5000, CORE_LEDGER_PRODUCTION), 0); /* expansion_bank_add(w, CORE_RES_FOOD, 5000, CORE_LEDGER…의 기대값 0 일치 여부를 검사함 */
    core_destroy(w);
}
void test_expansion_allocation_failures(void) { /* test_expansion_allocation_failures의 회귀 검증 절차를 정의함 */
    CoreNewGameParams p = {0};
    long limit, start = mem_test_live_blocks();
    int success = 0; /* success: 초기값으로 0 이용 */
    strcpy(p.castle_name, u8"할당 시험");
    p.seed = 7;
    p.difficulty = 1; /* p의 난이도(difficulty): 1 저장 */
    p.ruleset = 1;
    for (limit = 0; limit < 4096; limit++) {
        World *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
        int rc;
        mem_test_fail_after(limit);
        rc = test_create_settlement(&p, &w); /* rc: test_create_settlement 반환값 저장 */
        mem_test_fail_after(-1);
        if (rc == CORE_OK) {
            core_destroy(w); /* 월드와 소유 메모리를 해제함 */
            success = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        CHECK_EQ(rc, CORE_ERR_OUT_OF_MEMORY);
        CHECK(w == NULL); /* w == NULL 조건이 참인지 검사함 */
        CHECK_EQ(mem_test_live_blocks(), start);
    }
    CHECK(success); /* success 조건이 참인지 검사함 */
    CHECK_EQ(mem_test_live_blocks(), start);
}
void test_expansion_validation_bounds(void) { /* test_expansion_validation_bounds의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    int count;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    count = w->expansion->candidate_count;
    w->expansion->candidate_count = 100000;
    CHECK(expansion_validate(w) > 0); /* expansion_validate(w) > 0 조건이 참인지 검사함 */
    w->expansion->candidate_count = count;
    w->expansion->candidates[0].stats[0] = 11;
    CHECK(expansion_validate(w) > 0); /* expansion_validate(w) > 0 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_expansion_contract_deadline(void) { /* test_expansion_contract_deadline의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    Villager *v;
    int id, person; /* 식별자(id)·주민(person) 저장 공간을 선언함 */
    CHECK(w != NULL);
    v = w->villagers[0];
    id = v->id; /* 식별자(id): v의 식별자(id) 저장 */
    person = v->personal_id;
    v->contract_end_tick = w->clock.tick + 20;
    v->state = CORE_VS_LEAVING; /* v의 상태(state): 코어 vs leaving(CORE_VS_LEAVING) 저장 */
    v->target = NULL;
    v->target_x = 0;
    v->target_y = 96; /* v의 목표세로좌표(target_y): 96 저장 */
    v->at_target = 0;
    CHECK_EQ(core_villager_arrived(w, id, v->intent_rev), CORE_OK);
    CHECK(entity_find_villager(w, id) != NULL); /* entity_find_villager(w, id) != NULL 조건이 참인지 검사함 */
    CHECK(v->intent_flags & CORE_INTENT_HOLD);
    CHECK_EQ(core_tick(w, 19), CORE_OK);
    CHECK(entity_find_villager(w, id) != NULL); /* entity_find_villager(w, id) != NULL 조건이 참인지 검사함 */
    CHECK_EQ(core_tick(w, 1), CORE_OK);
    CHECK(entity_find_villager(w, id) == NULL);
    CHECK_EQ(w->expansion->archive_count, 1); /* w->expansion->archive_count의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(w->expansion->archive[0].person_id, person);
    CHECK_EQ(core_validate(w), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_magic_consumption(void) { /* test_expansion_magic_consumption의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *tower, *keep;
    int hp;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    tower = complete(w, CORE_BLD_ARCANE_TOWER, 80, 80, 0);
    keep = world_keep(w);
    CHECK_EQ(entity_link_worker(tower, w->villagers[0], 3), CORE_OK); /* entity_link_worker(tower, w->villagers[0], 3)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    Villager *worker = w->villagers[0];
    worker->state = CORE_VS_WORKING;
    worker->target = tower; /* worker의 목표(target): 건물(tower) 저장 */
    worker->at_target = 1;
    worker->current_x_milli = tower->door_x * 1000 + 500;
    worker->current_y_milli = tower->door_y * 1000 + 500; /* worker의 현재 세로좌표 천분단위(current_y_milli): tower->door_y * 1000 + 500 저장 */
    w->research.done = (1u << 21) | (1u << 22);
    w->research.done_count = 2;
    w->bank.amount[CORE_RES_MANA] = 0; /* w->bank.amount[CORE_RES_MANA]: 0 저장 */
    w->expansion->fractional[CORE_RES_MANA] = 900;
    CHECK_EQ(core_expansion_fire(w, tower->id), CORE_OK);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_MANA), 0); /* expansion_bank_have(w, CORE_RES_MANA)의 기대값 0 일치 여부를 검사함 */
    tower->state = CORE_BSTATE_RUINED;
    CHECK_EQ(core_expansion_fire(w, tower->id), CORE_ERR_REJECTED);
    CHECK_EQ(threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_NORTH, 3), CORE_OK); /* threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_NOR…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    w->expansion->protected_cells[grid_index(&w->grid, keep->x, keep->y)] = 1;
    w->expansion->fractional[CORE_RES_MANA] = 900;
    hp = keep->hp; /* 체력(hp): keep의 체력(hp) 저장 */
    CHECK_EQ(core_report_building_damage(w, w->threat.raid.id, keep->id, 100), CORE_OK);
    CHECK_EQ(keep->hp, hp - 85);
    CHECK_EQ(expansion_bank_have(w, CORE_RES_MANA), 0); /* expansion_bank_have(w, CORE_RES_MANA)의 기대값 0 일치 여부를 검사함 */
    core_destroy(w);
}
void test_expansion_gate_connectivity(void) { /* test_expansion_gate_connectivity의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    Building *gate, *home;
    int x; /* 가로좌표(x) 저장 공간을 선언함 */
    int32_t amount;
    CHECK(w != NULL);
    gate = complete(w, CORE_BLD_PALISADE_GATE, 98, 100, 0); /* 건물(gate): complete 반환값 저장 */
    home = complete(w, CORE_BLD_COTTAGE, 100, 101, 2);
    home->door_x = 100;
    home->door_y = 100; /* home의 door 세로좌표(door_y): 100 저장 */
    w->grid.road[grid_index(&w->grid, 96, 98)] = 1;
    w->grid.road[grid_index(&w->grid, 96, 99)] = 1;
    for (x = 96; x <= 100; x++) /* x = 96부터 x <= 100 동안 반복함 */
        if (x != 98)
            w->grid.road[grid_index(&w->grid, x, 100)] = 1;
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    CHECK(w->expansion->connected[grid_index(&w->grid, 100, 100)]);
    amount = w->bank.amount[CORE_RES_LOGS];
    CHECK_EQ(core_demolish(w, gate->id), CORE_ERR_REJECTED); /* core_demolish(w, gate->id)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(w->bank.amount[CORE_RES_LOGS], amount);
    CHECK(entity_find_building(w, gate->id) == gate);
    home->state = CORE_BSTATE_RUINED; /* home의 상태(state): 코어 bstate ruined(CORE_BSTATE_RUINED) 저장 */
    expansion_rebuild(w);
    CHECK_EQ(expansion_remove_road(w, 97, 100), CORE_OK);
    w->grid.road[grid_index(&w->grid, 97, 100)] = 1; /* w->grid.road[grid_index(&w->grid, 97, 100)]: 1 저장 */
    home->state = CORE_BSTATE_ACTIVE;
    for (x = 97; x <= 99; x++)
        w->grid.road[grid_index(&w->grid, x, 99)] = 1; /* w->grid.road[grid_index(&w->grid, x, 99)]: 1 저장 */
    expansion_rebuild(w);
    CHECK_EQ(core_demolish(w, gate->id), CORE_OK);
    CHECK(w->expansion->connected[grid_index(&w->grid, 100, 100)]); /* w->expansion->connected[grid_index(&w->grid, 100, 100)] 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_expansion_nearest_refuge(void) { /* test_expansion_nearest_refuge의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    Building *near_gate = NULL;
    Villager *v, *other; /* 주민(v)·other 저장 공간을 선언함 */
    int x, y, ring;
    CHECK(w != NULL);
    for (y = 70; y <= 90; y++) /* y = 70부터 y <= 90 동안 반복함 */
        for (x = 70; x <= 120; x++)
            w->grid.terrain[grid_index(&w->grid, x, y)] = CORE_TERRAIN_GRASS;
    for (ring = 0; ring < 2; ring++) { /* ring = 0부터 ring < 2 동안 반복함 */
        int left = 75 + ring * 36;
        for (y = 75; y <= 81; y++)
            for (x = left; x <= left + 6; x++) /* x = left부터 x <= left + 6 동안 반복함 */
                if (x == left || x == left + 6 || y == 75 || y == 81) {
                    Building *wall = complete(
                        w, x == left + 6 && y == 78 ? CORE_BLD_PALISADE_GATE : CORE_BLD_PALISADE, x, y, 0); /* Building *wall의 초기값·계산식을 이어 구성함 */
                    if (!ring && x == left + 6 && y == 78)
                        near_gate = wall; /* 건물(near_gate): 건물(wall) 저장 */
                }
    }
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    v = w->villagers[0];
    other = w->villagers[1];
    v->current_x_milli = 84500; /* v의 현재 가로좌표 천분단위(current_x_milli): 84500 저장 */
    v->current_y_milli = 78500;
    v->state = CORE_VS_IDLE;
    other->current_x_milli = 84500; /* other의 현재 가로좌표 천분단위(current_x_milli): 84500 저장 */
    other->current_y_milli = 78500;
    w->expansion->alarm = 1;
    w->clock.tick = 72; /* w->clock.tick: 72 저장 */
    expansion_people_tick(w);
    CHECK_EQ(v->state, CORE_VS_FLEE);
    CHECK_EQ(v->target_x, 80); /* v의 목표가로좌표(target_x)의 기대값 80 일치 여부를 검사함 */
    CHECK_EQ(v->target_y, 78);
    CHECK(v->target == NULL);
    v->current_x_milli = 80500; /* v의 현재 가로좌표 천분단위(current_x_milli): 80500 저장 */
    v->current_y_milli = 78500;
    v->needs.safety = other->needs.safety = 50;
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK(v->needs.safety > other->needs.safety);
    near_gate->state = CORE_BSTATE_RUINED;
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    expansion_people_tick(w);
    CHECK(v->target_x > 100);
    CHECK(w->expansion->protected_cells[grid_index(&w->grid, v->target_x, v->target_y)]); /* w->expansion->protected_cells[grid_index(&w->grid, v->target_x, v->target_y)] 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_expansion_guaranteed_starter_waves(void) { /* test_expansion_guaranteed_starter_waves의 회귀 검증 절차를 정의함 */
    World *w = expanded();
    int day, last = 4, first = 0, second = 0, i;
    CHECK(w != NULL); /* w != NULL 조건이 참인지 검사함 */
    w->buildings[1]->state = CORE_BSTATE_RUINED;
    expansion_rebuild(w);
    for (day = 1; day <= 14; day++) { /* day = 1부터 day <= 14 동안 반복함 */
        w->clock.tick = (day - 1) * 144;
        w->expansion->disaster_day = day;
        w->bank.amount[CORE_RES_FOOD] = 0; /* w->bank.amount[CORE_RES_FOOD]: 0 저장 */
        for (i = 0; i < w->villager_count; i++) {
            Villager *v = w->villagers[i];
            v->mood = 0; /* v의 기분(mood): 0 저장 */
            v->low_mood_ticks = 0;
            v->needs.hunger = 100; /* v->needs.hunger: 100 저장 */
        }
        expansion_people_daily(w);
        for (i = 0; i < w->villager_count; i++) /* i = 0부터 i < w->villager_count 동안 반복함 */
            if (w->villagers[i]->incoming)
                expansion_arrival_join(w, w->villagers[i]);
        if (w->villager_count != last) { /* w->villager_count != last 조건에 따라 분기함 */
            CHECK_EQ(w->villager_count, last + 2);
            if (!first)
                first = day; /* 첫값(first): 일자(day) 저장 */
            else
                second = day;
            last = w->villager_count; /* 마지막값(last): w의 주민수(villager_count) 저장 */
        }
    }
    CHECK(first >= 4 && first <= 6); /* first >= 4 && first <= 6 조건이 참인지 검사함 */
    CHECK(second >= 8 && second <= 10);
    CHECK_EQ(w->villager_count, 8);
    CHECK_EQ(w->expansion->starter_waves, 2); /* w->expansion->starter_waves의 기대값 2 일치 여부를 검사함 */
    CHECK_EQ(core_validate(w), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_expansion_repair_protection(void) { /* test_expansion_repair_protection의 회귀 검증 절차를 정의함 */
    World *w = expanded(); /* 월드(w): 초기값으로 expanded 반환값 이용 */
    Building *broken = NULL;
    int x, y;
    int32_t why = 0; /* why: 초기값으로 0 이용 */
    uint8_t *mask;
    CHECK(w != NULL);
    for (y = 75; y <= 81; y++) /* y = 75부터 y <= 81 동안 반복함 */
        for (x = 75; x <= 81; x++) {
            w->grid.terrain[grid_index(&w->grid, x, y)] = CORE_TERRAIN_GRASS;
            if (x == 75 || x == 81 || y == 75 || y == 81) { /* x == 75 || x == 81 || y == 75 || y == 81 조건에 따라 분기함 */
                Building *b = complete(w, CORE_BLD_PALISADE, x, y, 0);
                if (x == 75 && y == 78)
                    broken = b; /* 건물(broken): 건물(b) 저장 */
            }
        }
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    CHECK_EQ(w->expansion->protected_area, 25);
    broken->state = CORE_BSTATE_RUINED;
    broken->hp = 0; /* broken의 체력(hp): 0 저장 */
    expansion_rebuild(w);
    CHECK_EQ(w->expansion->protected_area, 0);
    w->bank.amount[CORE_RES_LOGS] = 2; /* w->bank.amount[CORE_RES_LOGS]: 2 저장 */
    w->expansion->fractional[CORE_RES_LOGS] = 400;
    w->expansion->magic_logs_milli = 2400;
    CHECK_EQ(core_repair(w, broken->id, &why), CORE_OK); /* core_repair(w, broken->id, &why)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->expansion->protected_area, 25);
    CHECK_EQ(w->grid.cost[grid_index(&w->grid, 75, 78)], CORE_COST_WALL);
    CHECK_EQ(w->expansion->magic_logs_milli, 1400); /* w->expansion->magic_logs_milli의 기대값 1400 일치 여부를 검사함 */
    mask = (uint8_t *)malloc((size_t)w->expansion->cells);
    CHECK(mask != NULL);
    CHECK_EQ(core_expansion_copy_protection(w, NULL, 0), CORE_ERR_NULL_ARG); /* core_expansion_copy_protection(w, NULL, 0)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_copy_protection(w, mask, 1), CORE_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ(core_expansion_copy_protection(w, mask, w->expansion->cells), CORE_OK);
    CHECK_EQ(mask[grid_index(&w->grid, 78, 78)], 1); /* mask[grid_index(&w->grid, 78, 78)]의 기대값 1 일치 여부를 검사함 */
    free(mask);
    CHECK_EQ(core_validate(w), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
