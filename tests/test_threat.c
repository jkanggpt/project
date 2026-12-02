/* 습격 접근·발견·공격·퇴각과 보고의 현재 계약 */
#include "fixtures/town.h"
#include "threat.h"
#include "platform.h" /* platform.h의 선언을 이용함 */

static int start_test_raid(World *w) { /* 검사 습격 처리를 시작함 */
    w->expansion->next_raid_tick = w->clock.tick;
    expansion_raids_tick(w); /* 습격 진입·교전·퇴각 상태를 진행함 */
    return w->threat.raid.id;
}
void test_threat_first_bandits_announced(void) { /* test_threat_first_bandits_announced의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(401);
    CHECK(w);
    expansion_raids_tick(w); /* 습격 진입·교전·퇴각 상태를 진행함 */
    int next = w->expansion->next_raid_tick;
    CHECK(next > 17 * 144 && next < 22 * 144);
    CHECK(!w->threat.raid.id); /* !w->threat.raid.id 조건이 참인지 검사함 */
    w->clock.tick = next;
    CHECK(start_test_raid(w));
    CHECK_EQ(w->threat.raid.phase, CORE_RAID_APPROACH); /* w->threat.raid.phase의 기대값 코어 습격 접근(CORE_RAID_APPROACH) 일치 여부를 검사함 */
    CHECK(!core_expansion_build_locked(w));
    CHECK_EQ(fx_town_events(w, CORE_EVT_RAID_STARTED), 0);
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK); /* core_expansion_engaged(w, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(fx_town_events(w, CORE_EVT_RAID_STARTED), 1);
    CHECK(core_expansion_build_locked(w));
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_raid_start_flee_and_guards(void) { /* test_raid_start_flee_and_guards의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(402); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_town_building(w, CORE_BLD_BARRACKS, 0);
    CHECK(b); /* b 조건이 참인지 검사함 */
    Villager *v = w->villagers[0], *civilian = w->villagers[1];
    CHECK_EQ(core_assign_worker(w, v->id, b->id), CORE_OK);
    CHECK(threat_is_guard(w, v)); /* threat_is_guard(w, v) 조건이 참인지 검사함 */
    CHECK(start_test_raid(w));
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK);
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK_EQ(civilian->state, CORE_VS_FLEE);
    CHECK(w->expansion->alarm);
    CHECK_EQ(w->threat.raid.assault_end_tick - w->threat.raid.started_tick, 288); /* w->threat.raid.assault_end_tick - w->threat.raid.start…의 기대값 288 일치 여부를 검사함 */
    core_destroy(w);
}
void test_raid_reports_apply(void) { /* test_raid_reports_apply의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(403);
    CHECK(w);
    int raid = start_test_raid(w); /* 습격(raid): 초기값으로 start_test_raid 반환값 이용 */
    CHECK(raid);
    Building *b = world_keep(w);
    int hp = b->hp; /* 체력(hp): 초기값으로 b의 체력(hp) 이용 */
    CHECK_EQ(core_report_building_damage(w, raid - 1, b->id, 7), CORE_IGNORED);
    CHECK_EQ(b->hp, hp);
    CHECK_EQ(core_report_building_damage(w, raid, b->id, 7), CORE_OK); /* core_report_building_damage(w, raid, b->id, 7)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(b->hp, hp - 7);
    CHECK(w->threat.raid.first_discovered);
    Villager *v = w->villagers[0]; /* 주민(v): 초기값으로 w->villagers[0] 이용 */
    hp = v->health;
    v->inside_building = 0;
    CHECK_EQ(core_report_villager_damage(w, raid, v->id, 3), CORE_OK); /* core_report_villager_damage(w, raid, v->id, 3)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(v->health < hp);
    CHECK_EQ(core_report_enemy_killed(w, raid, 1), CORE_OK);
    CHECK_EQ(core_report_enemy_killed(w, raid, 1), CORE_IGNORED); /* core_report_enemy_killed(w, raid, 1)의 기대값 코어 ignored(CORE_IGNORED) 일치 여부를 검사함 */
    CHECK_EQ(w->threat.raid.killed, 1);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_raid_times_out(void) { /* test_raid_times_out의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(404); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    CHECK(start_test_raid(w));
    int start = w->clock.tick; /* 시작점(start): 초기값으로 w->clock.tick 이용 */
    w->clock.tick += 400;
    expansion_raids_tick(w);
    CHECK_EQ(w->threat.raid.phase, CORE_RAID_APPROACH); /* w->threat.raid.phase의 기대값 코어 습격 접근(CORE_RAID_APPROACH) 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK);
    CHECK_EQ(w->threat.raid.started_tick, start + 400);
    w->clock.tick += 287; /* w->clock.tick: 287 더함 */
    expansion_raids_tick(w);
    CHECK_EQ(w->threat.raid.phase, CORE_RAID_ASSAULT);
    w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
    expansion_raids_tick(w);
    CHECK_EQ(w->threat.raid.phase, CORE_RAID_RETREAT);
    CHECK(w->threat.raid.id); /* w->threat.raid.id 조건이 참인지 검사함 */
    int id = w->threat.raid.id;
    CHECK_EQ(core_report_raid_ended(w, id), CORE_OK);
    CHECK(!w->threat.raid.id); /* !w->threat.raid.id 조건이 참인지 검사함 */
    CHECK_EQ(core_report_raid_ended(w, id), CORE_IGNORED);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_ruined_wall_is_passable(void) { /* test_ruined_wall_is_passable의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(405); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_town_building(w, CORE_BLD_PALISADE, 0);
    CHECK(b); /* b 조건이 참인지 검사함 */
    int p = grid_index(&w->grid, b->x, b->y);
    expansion_rebuild(w);
    CHECK_EQ(w->grid.block[p], GRID_BLOCK_WALL); /* w->grid.block[p]의 기대값 격자 block 성벽(GRID_BLOCK_WALL) 일치 여부를 검사함 */
    CHECK(!w->grid.cost[p] || w->grid.cost[p] == CORE_COST_WALL);
    placement_damage(w, b, b->hp);
    CHECK_EQ(b->state, CORE_BSTATE_RUINED); /* b의 상태(state)의 기대값 코어 bstate ruined(CORE_BSTATE_RUINED) 일치 여부를 검사함 */
    expansion_rebuild(w);
    CHECK_EQ(w->grid.block[p], GRID_BLOCK_NONE);
    CHECK(w->grid.cost[p] > 0); /* w->grid.cost[p] > 0 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_sheltered_villagers_eat(void) { /* test_sheltered_villagers_eat의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(406);
    CHECK(w);
    CHECK(start_test_raid(w)); /* start_test_raid(w) 조건이 참인지 검사함 */
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK);
    Villager *v = w->villagers[0];
    v->meal_day = 0; /* v의 meal 일(meal_day): 0 저장 */
    v->needs.hunger = 0;
    expansion_people_tick(w);
    CHECK_EQ(v->state, CORE_VS_FLEE); /* v의 상태(state)의 기대값 코어 vs flee(CORE_VS_FLEE) 일치 여부를 검사함 */
    CHECK_EQ(core_villager_arrived(w, v->id, v->intent_rev), CORE_OK);
    int food = expansion_bank_have(w, CORE_RES_FOOD);
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    CHECK_EQ(v->meal_day, exp_day(w));
    CHECK_EQ(v->needs.hunger, 100);
    CHECK(expansion_bank_have(w, CORE_RES_FOOD) < food); /* expansion_bank_have(w, CORE_RES_FOOD) < food 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_no_repair_during_raid(void) { /* test_no_repair_during_raid의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(407);
    CHECK(w);
    Building *b = world_keep(w); /* 건물(b): 초기값으로 영주관 참조 이용 */
    b->hp -= 10;
    int reason = 0;
    CHECK(start_test_raid(w)); /* start_test_raid(w) 조건이 참인지 검사함 */
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK);
    CHECK_EQ(core_repair(w, b->id, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_RAID); /* 사유(reason)의 기대값 코어 deny 습격(CORE_DENY_RAID) 일치 여부를 검사함 */
    CHECK_EQ(core_report_raid_ended(w, w->threat.raid.id), CORE_OK);
    CHECK_EQ(core_repair(w, b->id, &reason), CORE_OK);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_enemy_defs_and_composition(void) { /* test_enemy_defs_and_composition의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(408); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    for (int i = 0; i < 28; i++) {
        CoreEnemyDefView d; /* d 저장 공간을 선언함 */
        CHECK_EQ(core_get_enemy_def(w, i, &d), CORE_OK);
        CHECK(d.hp > 0 && d.damage > 0 && d.speed > 0); /* d.hp > 0 && d.damage > 0 && d.speed > 0 조건이 참인지 검사함 */
    }
    CHECK(start_test_raid(w));
    Raid *r = &w->threat.raid; /* r: 초기값으로 &w->threat.raid 이용 */
    CHECK(r->enemy_count >= 3 && r->enemy_count <= 5);
    int count = 0;
    for (int i = 0; i < 28; i++) /* int i = 0부터 i < 28 동안 반복함 */
        count += r->initial_types[i];
    CHECK_EQ(count, r->initial_count);
    for (int i = 0; i < r->enemy_count; i++) /* int i = 0부터 i < r->enemy_count 동안 반복함 */
        CHECK(r->enemies[i].type >= 0 && r->enemies[i].type < 28);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_threat_save_roundtrip(void) { /* test_threat_save_roundtrip의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(409); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    expansion_raids_tick(w);
    CHECK(w->expansion->next_raid_tick > w->clock.tick); /* w->expansion->next_raid_tick > w->clock.tick 조건이 참인지 검사함 */
    fx_content_current_roundtrip(w);
    CHECK(start_test_raid(w));
    CHECK_EQ(w->threat.raid.phase, CORE_RAID_APPROACH); /* w->threat.raid.phase의 기대값 코어 습격 접근(CORE_RAID_APPROACH) 일치 여부를 검사함 */
    fx_content_current_roundtrip(w);
    CHECK_EQ(core_expansion_engaged(w, 1), CORE_OK);
    fx_content_current_roundtrip(w); /* content 현재 roundtrip 처리에 fx_content_current_roundtrip 함수를 이용함 */
    core_destroy(w);
}
