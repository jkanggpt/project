/* people — 현행 기능별 회귀 사례 */
#include "fixtures/content.h"
#include "fixtures/labor.h"
#include "fixtures/services.h" /* fixtures/services.h의 선언을 이용함 */
#include "fixtures/settlement.h"

/* 화면에서 읽는 성장 한도·설명·전투 조회가 실제 적용과 일치해야 합니다. */
void test_ui_rule_queries(void) { /* test_ui_rule_queries의 회귀 검증 절차를 정의함 */
    CHECK_EQ(core_expansion_stat_xp_threshold(0), 0);
    CHECK_EQ(core_expansion_stat_xp_threshold(10), 0); /* core_expansion_stat_xp_threshold(10)의 기대값 0 일치 여부를 검사함 */
    for (int level = 1; level < CORE_EXP_STAT_LIMIT; level++) {
        Villager v = {0};
        v.stats.strength = level; /* v.stats.strength: level 저장 */
        v.initial_stats[0] = level;
        int threshold = core_expansion_stat_xp_threshold(level);
        CHECK(threshold > 0); /* threshold > 0 조건이 참인지 검사함 */
        expansion_add_xp(&v, 0, threshold - 1);
        CHECK_EQ(v.stats.strength, level);
        expansion_add_xp(&v, 0, 1); /* 경험치 처리를 추가함 (expansion_add_xp) */
        CHECK_EQ(v.stats.strength, level + 1);
        CHECK_EQ(v.stat_xp[0], 0); /* v.stat_xp[0]의 기대값 0 일치 여부를 검사함 */
    }
    CHECK_EQ(core_expansion_skill_threshold(3), 120 * CORE_EXP_WORKDAY_MINUTES);
    for (int type = 0; type < CORE_BLD_COUNT; type++) { /* int type = 0부터 type < CORE_BLD_COUNT 동안 반복함 */
        CoreExpansionBuildingInfo info;
        CHECK_EQ(core_expansion_building_info(type, &info), CORE_OK);
        char expected[80]; /* expected[80] 저장 공간을 선언함 */
        if (info.category == CORE_CAT_TOWERS) {
            snprintf(expected, sizeof(expected), u8"사거리%d", info.range);
            CHECK(strstr(info.description, expected) != NULL); /* strstr(info.description, expected) != NULL 조건이 참인지 검사함 */
            snprintf(expected, sizeof(expected), u8"공격 %d/%d게임분", info.attack, info.cooldown);
            CHECK(strstr(info.description, expected) != NULL); /* strstr(info.description, expected) != NULL 조건이 참인지 검사함 */
        }
        if (type == CORE_BLD_HUNTER_CAMP || type == CORE_BLD_HUNTING_LODGE) {
            snprintf(expected, sizeof(expected), u8"반경%d", info.radius); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            CHECK(strstr(info.description, expected) != NULL); /* strstr(info.description, expected) != NULL 조건이 참인지 검사함 */
        }
    }
    World *w = fx_labor_world121(); /* 월드(w): 초기값으로 fx_labor_world121 반환값 이용 */
    if (!w)
        return;
    Building *tower = fx_labor_building121(w, CORE_BLD_TOWER, 20, 20); /* 건물(tower): 초기값으로 fx_labor_building121 반환값 이용 */
    w->defs.buildings[CORE_BLD_TOWER].attack = 17;
    w->defs.buildings[CORE_BLD_TOWER].attack_range = 11;
    w->defs.buildings[CORE_BLD_TOWER].attack_cooldown = 37; /* w->defs.buildings[CORE_BLD_TOWER].attack_cooldown: 37 저장 */
    CoreFacilityView view;
    CHECK_EQ(core_expansion_facility(w, tower->id, 0, 0, 0, 0, &view), CORE_OK);
    CHECK_EQ(view.attack, 17); /* view의 공격력(attack)의 기대값 17 일치 여부를 검사함 */
    CHECK_EQ(view.range, 11);
    CHECK_EQ(view.cooldown, 37);
    w->research.done |= (1u << 8) | (1u << 9); /* w->research.done: (1u << 8) | (1u << 9) 비트 표식을 합침 */
    expansion_apply_research(w);
    CHECK_EQ(core_expansion_facility(w, tower->id, 0, 0, 0, 0, &view), CORE_OK);
    CHECK_EQ(view.attack, 9); /* view의 공격력(attack)의 기대값 9 일치 여부를 검사함 */
    CHECK_EQ(view.sight, 14);
    CHECK_EQ(core_expansion_facility(w, 0, CORE_BLD_CANNON_TOWER, 20, 20, 0, &view), CORE_OK);
    CHECK_EQ(view.sight, 11); /* view의 시야(sight)의 기대값 11 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_facility(w, 0, CORE_BLD_HUNTER_CAMP, 20, 20, 0, &view), CORE_OK);
    CHECK_EQ(view.sight, 6);
    CHECK_EQ(core_expansion_facility(w, 0, CORE_BLD_HUNTING_LODGE, 20, 20, 0, &view), CORE_OK); /* core_expansion_facility(w, 0, CORE_BLD_HUNTING_LODGE, …의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(view.sight, 12);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_settlement_population_floor_and_refill(void) { /* test_settlement_population_floor_and_refill의 회귀 검증 절차를 정의함 */
    World *w = fx_settlement_make_world(); /* 월드(w): 초기값으로 fx_settlement_make_world 반환값 이용 */
    if (!w)
        return;
    fx_settlement_add_people(w, 5); /* settlement 추가 주민들 처리에 fx_settlement_add_people 함수를 이용함 */
    Villager *a = w->villagers[0], *b = w->villagers[1];
    CHECK_EQ(expansion_permanent(w), 9);
    CHECK(expansion_departure_allowed(w, a, 1)); /* expansion_departure_allowed(w, a, 1) 조건이 참인지 검사함 */
    a->state = CORE_VS_LEAVING;
    CHECK(!expansion_departure_allowed(w, b, 1));
    population_remove_departed(w, a); /* departed 처리를 제거함 (population_remove_departed) */
    CHECK_EQ(expansion_permanent(w), 8);
    for (int rank = 0; rank < 6; rank++) {
        w->rank = rank; /* w의 등급(rank): 등급(rank) 저장 */
        CHECK(!expansion_departure_allowed(w, b, 1));
        int before = w->villager_count;
        population_remove_departed(w, b); /* departed 처리를 제거함 (population_remove_departed) */
        CHECK_EQ(w->villager_count, before);
    }
    b->state = CORE_VS_LEAVING; /* b의 상태(state): 코어 vs leaving(CORE_VS_LEAVING) 저장 */
    population_kill(w, w->villagers[w->villager_count - 1], CORE_DEATH_STARVATION);
    expansion_people_tick(w);
    CHECK(b->state != CORE_VS_LEAVING); /* b->state != CORE_VS_LEAVING 조건이 참인지 검사함 */
    w->rank = 0;
    w->expansion->starter_waves = 2;
    w->expansion->last_arrival_day = 13; /* w->expansion->last_arrival_day: 13 저장 */
    w->expansion->refill_day = 16;
    w->clock.tick = 14 * 144 + 36;
    expansion_people_daily(w); /* 주민들 처리를 하루 처리를 수행함 (expansion_people_daily) */
    CHECK_EQ(expansion_permanent(w), 7);
    w->clock.tick = 15 * 144 + 36;
    expansion_people_daily(w); /* 주민들 처리를 하루 처리를 수행함 (expansion_people_daily) */
    CHECK_EQ(expansion_permanent(w), 8);
    CHECK_EQ(w->expansion->refill_day, 19);
    CHECK_EQ(w->expansion->last_arrival_day, 16); /* w->expansion->last_arrival_day의 기대값 16 일치 여부를 검사함 */
    w->clock.tick = 18 * 144 + 36;
    expansion_people_daily(w);
    CHECK_EQ(expansion_permanent(w), 8); /* expansion_permanent(w)의 기대값 8 일치 여부를 검사함 */
    CHECK_EQ(w->expansion->refill_day, 22);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_settlement_immigration_status(void) { /* test_settlement_immigration_status의 회귀 검증 절차를 정의함 */
    World *w = fx_settlement_make_world(); /* 월드(w): 초기값으로 fx_settlement_make_world 반환값 이용 */
    CoreImmigrationView q;
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    w->rank = 1;
    w->expansion->last_arrival_day = 20;
    w->expansion->immigration_day = 24; /* w->expansion->immigration_day: 24 저장 */
    w->clock.tick = 22 * 144 + 36;
    CHECK_EQ(core_expansion_immigration(w, &q), CORE_OK);
    CHECK_EQ(q.next_day, 24); /* q의 다음값 일(next_day)의 기대값 24 일치 여부를 검사함 */
    CHECK(q.reasons & CORE_IMM_COOLDOWN);
    CHECK_EQ(q.required_happiness, 42);
    w->clock.tick = 26 * 144 + 36; /* w->clock.tick: 26 * 144 + 36 저장 */
    core_expansion_immigration(w, &q);
    CHECK(!(q.reasons & CORE_IMM_COOLDOWN));
    CHECK(q.reasons & CORE_IMM_HOUSING); /* q.reasons & CORE_IMM_HOUSING 조건이 참인지 검사함 */
    CHECK_EQ(w->expansion->last_arrival_day, 20);
    w->expansion->last_arrival_day = 28;
    w->expansion->immigration_day = 30; /* w->expansion->immigration_day: 30 저장 */
    core_expansion_immigration(w, &q);
    CHECK_EQ(q.next_day, 30);
    w->rank = 0; /* w의 등급(rank): 0 저장 */
    w->expansion->starter_waves = 1;
    core_expansion_immigration(w, &q);
    CHECK_EQ(q.status, CORE_IMM_SPECIAL); /* q의 처리상태(status)의 기대값 코어 imm special(CORE_IMM_SPECIAL) 일치 여부를 검사함 */
    CHECK_EQ(q.reasons, 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_labor_identity_and_save(void) { /* test_labor_identity_and_save의 회귀 검증 절차를 정의함 */
    World *w = fx_labor_world121(), *loaded = NULL; /* 월드(w): 초기값으로 fx_labor_world121(), *loaded = NULL 이용 */
    if (!w)
        return;
    CHECK_EQ(w->defs.name_count, 324); /* w->defs.name_count의 기대값 324 일치 여부를 검사함 */
    int male = 0, female = 0, hair = 0;
    for (int i = 0; i < 80; i++) {
        Villager *v = population_create(w, w->keep_x, w->keep_y + 4); /* 주민(v): 초기값으로 population_create 반환값 이용 */
        CHECK(v != NULL);
        CHECK_EQ(v->appearance % 2, v->sex);
        CHECK(!strchr(v->name, ':')); /* !strchr(v->name, ':') 조건이 참인지 검사함 */
        male += !v->sex;
        female += v->sex;
        hair |= 1 << (v->appearance < 12 ? v->appearance / 2 : (v->appearance - 12) / 6); /* hair: 1 << (v->appearance < 12 ? v->appearance / 2 : (v->appearance - 12) / 6) 비트 표식을 합침 */
        for (int n = 0; n < w->defs.name_count; n++)
            if (strcmp(v->name, w->defs.names[n].text + 2) == 0)
                CHECK_EQ(w->defs.names[n].text[0], v->sex ? 'F' : 'M'); /* w->defs.names[n].text[0]의 기대값 v->sex ? 'F' : 'M' 일치 여부를 검사함 */
    }
    CHECK(male && female);
    CHECK_EQ(hair, 63); /* hair의 기대값 63 일치 여부를 검사함 */
    w->villagers[0]->xp_work_minutes[5] = 359;
    w->villagers[0]->healing_progress_milli = 12345;
    w->expansion->plague_days = 3; /* w->expansion->plague_days: 3 저장 */
    w->expansion->economic_event = CORE_NATURE_TRADE_BOOM;
    w->expansion->economic_days = 4;
    w->expansion->phantom_next_day[4] = 123; /* w->expansion->phantom_next_day[4]: 123 저장 */
    w->expansion->next_raid_tick = 5678;
    expansion_rebuild(w);
    expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    uint64_t before, after;
    CHECK_EQ(core_state_hash(w, &before), CORE_OK);
    CHECK_EQ(core_save(w, "labor_roundtrip.sav"), CORE_OK); /* core_save(w, "labor_roundtrip.sav")의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_load("labor_roundtrip.sav", NULL, &loaded, NULL), CORE_OK);
    if (loaded) {
        CHECK_EQ(core_state_hash(loaded, &after), CORE_OK); /* core_state_hash(loaded, &after)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(before, after);
        core_destroy(loaded); /* 월드와 소유 메모리를 해제함 */
    }
    core_destroy(w);
    remove("labor_roundtrip.sav"); /* 지정 경로의 파일을 제거함 */
    remove("labor_roundtrip.sav.bak");
}

void test_services_exile_floor(void) { /* test_services_exile_floor의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(3);
    CHECK(w);
    while (w->villager_count < 10) /* w->villager_count < 10인 동안 반복함 */
        CHECK(population_create(w, w->keep_x, w->keep_y + 5));
    CoreExileView q;
    int id0 = w->villagers[0]->id, id1 = w->villagers[1]->id, id2 = w->villagers[2]->id; /* id0: 초기값으로 w->villagers[0]->id, id1 = w->villagers[1]->id, id2 = w->villagers[2]->id 이용 */
    CHECK_EQ(core_expansion_expel(w, id0), CORE_OK);
    CHECK_EQ(core_expansion_expel(w, id1), CORE_OK);
    CHECK_EQ(core_expansion_can_expel(w, id2, &q), CORE_OK); /* core_expansion_can_expel(w, id2, &q)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(q.reason, CORE_EXILE_FLOOR8);
    CHECK_EQ(core_expansion_expel(w, id2), CORE_ERR_REJECTED);
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK_EQ(entity_find_villager(w, id0)->state, CORE_VS_LEAVING);
    CHECK_EQ(entity_find_villager(w, id1)->state, CORE_VS_LEAVING);
    population_remove_departed(w, entity_find_villager(w, id0)); /* departed 처리를 제거함 (population_remove_departed) */
    population_remove_departed(w, entity_find_villager(w, id1));
    CHECK_EQ(w->villager_count, 8);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_content_immigration_samples(void) { /* test_content_immigration_samples의 회귀 검증 절차를 정의함 */
    World *w = fx_content_content_world(5); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    const int probability[6] = {0, 35, 40, 45, 50, 55}, lo[6] = {2, 2, 3, 3, 4, 4},
              hi[6] = {2, 4, 5, 6, 6, 7}; /* hi[6]: 배열·구조체 초기 항목을 지정함 */
    for (int rank = 1; rank < 6; rank++) {
        w->rank = rank;
        int count = 0; /* 개수(count): 초기값으로 0 이용 */
        w->clock.tick = 144;
        for (int i = 0; i < 100000; i++) {
            int wait = expansion_immigration_wait(w); /* wait: 초기값으로 expansion_immigration_wait 반환값 이용 */
            CHECK(wait == 2 || wait == 3);
            count += wait == 3;
            int n = expansion_immigration_count(w, 100); /* n: 초기값으로 expansion_immigration_count 반환값 이용 */
            CHECK(n >= lo[rank] && n <= hi[rank]);
        }
        CHECK(abs(count - probability[rank] * 1000) < 1000); /* abs(count - probability[rank] * 1000) < 1000 조건이 참인지 검사함 */
        w->clock.tick = 36 * 144;
        for (int i = 0; i < 1000; i++) {
            int n = expansion_immigration_count(w, 100); /* n: 초기값으로 expansion_immigration_count 반환값 이용 */
            CHECK(n >= (lo[rank] + 1) / 2 && n <= (hi[rank] + 1) / 2);
        }
        CHECK_EQ(expansion_immigration_count(w, 0), 0); /* expansion_immigration_count(w, 0)의 기대값 0 일치 여부를 검사함 */
        CHECK_EQ(expansion_immigration_count(w, 1), 1);
    }
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
