/* combat — 현행 기능별 회귀 사례 */
#include "fixtures/labor.h"
#include "fixtures/lifecycle.h"
#include "fixtures/settlement.h" /* fixtures/settlement.h의 선언을 이용함 */

void test_settlement_attack_impact_and_save(void) { /* test_settlement_attack_impact_and_save의 회귀 검증 절차를 정의함 */
    World *w = fx_settlement_make_world(), *loaded = NULL;
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    Villager *v = w->villagers[0];
    CoreAnimalView *a = &w->expansion->animals[0]; /* 동물(a): 초기값으로 &w->expansion->animals[0] 이용 */
    v->current_x_milli = v->current_y_milli = 75500;
    v->inside_building = v->incoming = 0;
    v->state = CORE_VS_IDLE; /* v의 상태(state): 코어 vs idle(CORE_VS_IDLE) 저장 */
    v->health = 100;
    a->kind = 11;
    a->hp = 36; /* a의 체력(hp): 36 저장 */
    a->alive = 1;
    a->owner = 0;
    a->x_milli = a->y_milli = 75500; /* a의 가로좌표천분값(x_milli): a->y_milli = 75500 저장 */
    a->target_id = v->id;
    a->attack_tick = w->clock.tick;
    a->attack_remaining_milli = 2400; /* a의 공격력 남은량 천분단위(attack_remaining_milli): 2400 저장 */
    expansion_ecology_recount(w);
    CHECK_EQ(core_expansion_advance_animal_attacks(w, 2399), CORE_OK);
    CHECK_EQ(v->health, 100); /* v의 건강도(health)의 기대값 100 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_advance_animal_attacks(w, 1), CORE_OK);
    CHECK_EQ(v->health, 93);
    CHECK_EQ(core_expansion_advance_animal_attacks(w, 2400), CORE_OK); /* core_expansion_advance_animal_attacks(w, 2400)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(v->health, 93);
    a->attack_remaining_milli = 2400;
    core_expansion_advance_animal_attacks(w, 1200); /* 진행 동물 attacks 처리에 core_expansion_advance_animal_attacks 함수를 이용함 */
    CHECK_EQ(core_save(w, "settlement_attack.sav"), CORE_OK);
    int32_t line = 0;
    CHECK_EQ(core_load("settlement_attack.sav", NULL, &loaded, &line), CORE_OK); /* core_load("settlement_attack.sav", NULL, &loaded, &lin…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    if (loaded) {
        CHECK_EQ(loaded->expansion->animals[0].attack_remaining_milli, 1200);
        core_expansion_advance_animal_attacks(loaded, 1199); /* 진행 동물 attacks 처리에 core_expansion_advance_animal_attacks 함수를 이용함 */
        CHECK_EQ(loaded->villagers[0]->health, 93);
        core_expansion_advance_animal_attacks(loaded, 1);
        CHECK_EQ(loaded->villagers[0]->health, 86); /* loaded->villagers[0]->health의 기대값 86 일치 여부를 검사함 */
        core_destroy(loaded);
    }
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
    remove("settlement_attack.sav");
    remove("settlement_attack.sav.bak"); /* 지정 경로의 파일을 제거함 */
}

void test_labor_raids_summons_and_drops(void) { /* test_labor_raids_summons_and_drops의 회귀 검증 절차를 정의함 */
    World *w = fx_labor_world121(); /* 월드(w): 초기값으로 fx_labor_world121 반환값 이용 */
    if (!w)
        return;
    CoreRaiderInfo info; /* 정보(info) 저장 공간을 선언함 */
    for (int i = 0; i < 28; i++) {
        CHECK_EQ(core_expansion_raider_info(i, &info), CORE_OK);
        CHECK(info.cost > 0); /* info.cost > 0 조건이 참인지 검사함 */
        CHECK(w->defs.enemies[i].hp > 0);
    }
    w->clock.tick = 120 * 144 + 40; /* w->clock.tick: 120 * 144 + 40 저장 */
    w->expansion->next_raid_tick = w->clock.tick;
    expansion_raids_tick(w);
    Raid *r = &w->threat.raid; /* r: 초기값으로 &w->threat.raid 이용 */
    CHECK(r->id);
    CHECK(r->enemy_count >= 3 && r->enemy_count <= 5);
    CHECK(expansion_center_distance(world_keep(w), r->spawn_x, r->spawn_y) >= 25); /* expansion_center_distance(world_keep(w), r->spawn_x, r->spawn_y) >= 25 조건이 참인지 검사함 */
    CHECK(r->spawn_x == 0 || r->spawn_x == w->grid.width - 1 || r->spawn_y == 0 ||
          r->spawn_y == w->grid.height - 1);
    CHECK(!w->expansion->protected_cells[grid_index(&w->grid, r->spawn_x, r->spawn_y)]); /* !w->expansion->protected_cells[grid_index(&w->grid, r->spawn_x, r->spawn_y)] 조건이 참인지 검사함 */
    r->enemies[0].type = 13;
    for (int i = 0; i < 80; i++) {
        int32_t id = 0; /* 식별자(id): 초기값으로 0 이용 */
        CHECK_EQ(core_expansion_summon(w, 1, &id), CORE_OK);
        CHECK(id > 0); /* id > 0 조건이 참인지 검사함 */
    }
    CHECK(r->enemy_count > 64);
    CHECK_EQ(core_validate(w), 0); /* core_validate(w)의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(threat_report_enemy_killed(w, r->id, 1), CORE_OK);
    for (int i = 0; i < r->enemy_count; i++)
        if (r->enemies[i].summoner_id == 1) /* r->enemies[i].summoner_id == 1 조건에 따라 분기함 */
            CHECK_EQ(r->enemies[i].state, CORE_ENEMY_ESCAPED);
    int gold = w->bank.amount[CORE_RES_GOLD];
    CHECK_EQ(threat_report_enemy_killed(w, r->id, 1), CORE_IGNORED); /* threat_report_enemy_killed(w, r->id, 1)의 기대값 코어 ignored(CORE_IGNORED) 일치 여부를 검사함 */
    CHECK_EQ(w->bank.amount[CORE_RES_GOLD], gold);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_lifecycle_discovery_timer_and_shift(void) { /* test_lifecycle_discovery_timer_and_shift의 회귀 검증 절차를 정의함 */
    CoreNewGameParams p = {0}; /* 새 게임 설정(p): 모든 필드를 0으로 초기화함 */
    World *w = NULL, *copy = NULL;
    int32_t line = 0;
    strcpy(p.castle_name, u8"발견 시점과 최초 근무조"); /* 널 문자를 포함해 문자열을 복사함 */
    p.seed = 42;
    p.ruleset = 1;
    CHECK_EQ(test_create_settlement(&p, &w), CORE_OK); /* test_create_settlement(&p, &w)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    if (!w)
        return;
    CHECK_EQ(threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_EAST, 2), CORE_OK); /* threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_EAS…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    expansion_raids_tick(w);
    Raid *r = &w->threat.raid;
    CHECK_EQ(r->phase, CORE_RAID_APPROACH); /* r의 단계(phase)의 기대값 코어 습격 접근(CORE_RAID_APPROACH) 일치 여부를 검사함 */
    CHECK_EQ(r->assault_end_tick, 0);
    CHECK(!core_expansion_build_locked(w));
    CHECK(!threat_raid_active(w)); /* !threat_raid_active(w) 조건이 참인지 검사함 */
    w->clock.tick += 500;
    expansion_raids_tick(w);
    CHECK_EQ(r->phase, CORE_RAID_APPROACH); /* r의 단계(phase)의 기대값 코어 습격 접근(CORE_RAID_APPROACH) 일치 여부를 검사함 */
    CHECK_EQ(r->assault_end_tick, 0);
    int started = w->clock.tick;
    CHECK_EQ(core_expansion_building_hit(w, w->keep_id, 1, 1, 1), CORE_OK); /* core_expansion_building_hit(w, w->keep_id, 1, 1, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(r->phase, CORE_RAID_ASSAULT);
    CHECK_EQ(r->started_tick, started);
    CHECK_EQ(r->assault_end_tick, started + 288); /* r의 assault 종료 틱(assault_end_tick)의 기대값 started + 288 일치 여부를 검사함 */
    CHECK(core_expansion_build_locked(w));
    w->clock.tick++;
    expansion_raid_discover(w); /* 습격 discover 처리에 expansion_raid_discover 함수를 이용함 */
    CHECK_EQ(r->assault_end_tick, started + 288);
    CHECK_EQ(core_save(w, "lifecycle_discovery.sav"), CORE_OK);
    CHECK_EQ(core_load("lifecycle_discovery.sav", NULL, &copy, &line), CORE_OK); /* core_load("lifecycle_discovery.sav", NULL, &copy, &lin…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    if (copy) {
        uint64_t a, b;
        core_state_hash(w, &a); /* 현재 월드의 의미 상태 해시를 계산함 */
        core_state_hash(copy, &b);
        CHECK_EQ(a, b);
        core_destroy(copy); /* 월드와 소유 메모리를 해제함 */
    }
    w->clock.tick = started + 287;
    expansion_raids_tick(w); /* 습격 진입·교전·퇴각 상태를 진행함 */
    CHECK_EQ(r->phase, CORE_RAID_ASSAULT);
    w->clock.tick++;
    expansion_raids_tick(w); /* 습격 진입·교전·퇴각 상태를 진행함 */
    CHECK_EQ(r->phase, CORE_RAID_RETREAT);
    CHECK(core_expansion_build_locked(w));
    CHECK_EQ(core_report_enemy_escaped(w, r->id, 1), CORE_OK); /* core_report_enemy_escaped(w, r->id, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_report_enemy_escaped(w, r->id, 2), CORE_OK);
    CHECK(!core_expansion_build_locked(w));
    /* 다음 적 배열을 재사용할 때 이전 HP·철수·공격 상태를 물려주지 않습니다. */
    r->enemies[0].runtime.valid = 1;
    r->enemies[0].runtime.fleeing = 1;
    r->enemies[0].runtime.hp = 17; /* r->enemies[0].runtime.hp: 17 저장 */
    CHECK_EQ(threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_EAST, 1), CORE_OK);
    CHECK_EQ(r->enemies[0].runtime.valid, 0);
    CHECK_EQ(r->enemies[0].runtime.fleeing, 0); /* r->enemies[0].runtime.fleeing의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK);
    CHECK_EQ(r->assault_end_tick, w->clock.tick + 288);
    CHECK_EQ(core_report_enemy_escaped(w, r->id, 1), CORE_OK); /* core_report_enemy_escaped(w, r->id, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_EAST, 1), CORE_OK);
    CHECK_EQ(core_expansion_spotted(w, w->keep_x, w->keep_y), CORE_OK);
    CHECK_EQ(r->first_discovered, 1); /* r의 첫값 discovered(first_discovered)의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(r->assault_end_tick, w->clock.tick + 288);
    Building *post = entity_add_building(w, CORE_BLD_OUTPOST);
    CHECK(post != NULL); /* post != NULL 조건이 참인지 검사함 */
    if (post) {
        post->x = 90;
        post->y = 90; /* post의 세로좌표(y): 90 저장 */
        post->w = post->h = 1;
        post->door_x = 90;
        post->door_y = 91; /* post의 door 세로좌표(door_y): 91 저장 */
        post->hp = 110;
        post->state = CORE_BSTATE_ACTIVE;
        Villager *v = w->villagers[0], *other = w->villagers[1]; /* 주민(v): 초기값으로 w->villagers[0], *other = w->villagers[1] 이용 */
        CHECK_EQ(core_expansion_assign_shift(w, v->id, post->id, 1), CORE_OK);
        CHECK_EQ(v->shift_kind, 1);
        Building *previous = other->workplace; /* 건물(previous): 초기값으로 other의 일터(workplace) 이용 */
        CHECK_EQ(core_expansion_assign_shift(w, other->id, post->id, 1), CORE_ERR_REJECTED);
        CHECK(other->workplace == previous);
        CHECK_EQ(core_expansion_assign_shift(w, other->id, post->id, 0), CORE_OK); /* core_expansion_assign_shift(w, other->id, post->id, 0)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(other->shift_kind, 0);
    }
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
    remove("lifecycle_discovery.sav");
    remove("lifecycle_discovery.sav.bak"); /* 지정 경로의 파일을 제거함 */
}
