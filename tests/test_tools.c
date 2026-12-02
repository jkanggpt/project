/* test_tools.c — 검사 도구의 일반 세계 격리, 경계값, 저장 왕복과 실제 실행 계층 */
#include "castle_test_tools.h"
#include "castle_expansion.h"
#include "session.h" /* session.h의 선언을 이용함 */
#include "world.h"
#include "expansion.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

#define REQUIRE(test) /* REQUIRE 매크로의 인자와 치환식을 정의함 */ \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, u8"검사 실패: %s (%d줄)\n", #test, __LINE__); /* 지정 스트림에 서식 문자열을 기록함 */ \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0) /* 0인 동안 반복함 */

static CoreWorld *make_world(void) { /* 월드 처리를 생성함 */
    CoreNewGameParams p = {0};
    CoreWorld *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
    strcpy(p.castle_name, u8"도구 검사");
    p.seed = 42;
    p.difficulty = CORE_DIFF_NORMAL; /* p의 난이도(difficulty): 코어 diff 법선(CORE_DIFF_NORMAL) 저장 */
    p.ruleset = CORE_RULES_EXPANSION;
    if (core_create(&p, NULL, &w) != CORE_OK)
        return NULL; /* 널 포인터 반환 */
    return w;
}

static uint64_t state(const CoreWorld *w) { /* 상태 관련 처리를 수행함 */
    uint64_t hash = 0;
    (void)core_state_hash(w, &hash);
    return hash; /* 해시(hash) 반환 */
}

static int normal_world(void) { /* 법선 월드 관련 처리를 수행함 */
    CoreWorld *a = make_world(), *b = make_world(); /* 월드(a): 초기값으로 make_world 반환값 이용 */
    int32_t flags, weather;
    REQUIRE(a && b);
    REQUIRE(core_test_read(a, &flags, &weather) == CORE_OK && flags == 0 && weather == -1); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_resource(a, CORE_RES_GOLD, 1000) == CORE_ERR_REJECTED);
    REQUIRE(core_test_clock(a, 2, 720) == CORE_ERR_REJECTED);
    REQUIRE(core_test_rank(a, 5) == CORE_ERR_REJECTED); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_research(a, -1) == CORE_ERR_REJECTED);
    REQUIRE(core_test_population(a, 100) == CORE_ERR_REJECTED);
    REQUIRE(core_test_finish_buildings(a) == CORE_ERR_REJECTED); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_restore(a) == CORE_ERR_REJECTED);
    REQUIRE(core_test_raid(a, CORE_THREAT_MONSTERS, 0, 8) == CORE_ERR_REJECTED);
    REQUIRE(core_test_configure(NULL, 0, -1) == CORE_ERR_NULL_ARG); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_configure(a, CORE_TEST_FREE_BUILD, -1) == CORE_ERR_INVALID_ARG);
    REQUIRE(core_test_configure(a, CORE_TEST_ALL_FLAGS + 1, -1) == CORE_ERR_INVALID_ARG);
    REQUIRE(core_test_configure(a, CORE_TEST_ENABLED, CORE_WEATHER_COUNT) == CORE_ERR_INVALID_ARG); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(state(a) == state(b));
    REQUIRE(core_test_configure(a, CORE_TEST_ENABLED, -1) == CORE_OK);
    REQUIRE(state(a) == state(b)); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_tick(a, 144) == CORE_OK && core_tick(b, 144) == CORE_OK);
    REQUIRE(state(a) == state(b));
    REQUIRE(core_test_configure(a, 0, -1) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(state(a) == state(b));
    REQUIRE(core_validate(a) == 0);
    core_destroy(a); /* 월드와 소유 메모리를 해제함 */
    core_destroy(b);
    return 0; /* 0 반환 */
}

static int place(CoreWorld *w, int type, int *id) { /* place 함수의 처리 범위를 정의함 */
    CoreSummaryView s; /* 월드 요약(s) 저장 공간을 선언함 */
    (void)core_get_summary(w, &s);
    for (int radius = 5; radius < 24; radius++)
        for (int dy = -radius; dy <= radius; dy++) /* int dy = -radius부터 dy <= radius 동안 반복함 */
            for (int dx = -radius; dx <= radius; dx++) {
                CorePlacementView p;
                if (core_can_place(w, type, s.keep_x + dx, s.keep_y + dy, &p) == CORE_OK && !p.result) { /* core_can_place(w, type, s.keep_x + dx, s.keep_y + dy, &p) == CORE_OK && !p.result 조건에 따라 분기함 */
                    int32_t reason;
                    return core_place_building(w, type, s.keep_x + dx, s.keep_y + dy, id, &reason); /* core_place_building 반환값 반환 */
                }
            }
    return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
}

static int economy_building(void) { /* economy 건물 관련 처리를 수행함 */
    CoreWorld *w = make_world(); /* 월드(w): 초기값으로 make_world 반환값 이용 */
    CoreSummaryView s;
    int id = 0;
    REQUIRE(w); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_configure(w,
                                CORE_TEST_ENABLED | CORE_TEST_FREE_BUILD | CORE_TEST_UNLOCK_BUILD |
                                    CORE_TEST_REVEAL | CORE_TEST_INSTANT_BUILD, /* REQUIRE 호출의 후속 인자를 지정함: CORE_TEST_REVEAL | CORE_TEST_INSTANT_BUILD */
                                -1) == CORE_OK);
    REQUIRE(core_test_resource(w, CORE_RES_GOLD, 12345) == CORE_OK);
    REQUIRE(core_get_summary(w, &s) == CORE_OK && s.resources[CORE_RES_GOLD] == 12345); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    uint64_t before = state(w);
    REQUIRE(core_test_resource(w, CORE_RES_GOLD, -1) == CORE_ERR_INVALID_ARG);
    REQUIRE(core_test_resource(w, CORE_RES_COUNT, 0) == CORE_ERR_INVALID_ARG); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_resource(w, CORE_RES_FOOD, s.resource_capacity[CORE_RES_FOOD] + 1) ==
            CORE_ERR_INVALID_ARG);
    REQUIRE(state(w) == before); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    for (int r = 0; r < CORE_RES_COUNT; r++)
        REQUIRE(core_test_resource(w, r, 0) == CORE_OK);
    REQUIRE(place(w, CORE_BLD_MANSION, &id) == CORE_OK && id > 0); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_get_summary(w, &s) == CORE_OK);
    REQUIRE(s.rank == 0 && s.resources[CORE_RES_GOLD] == 0);
    REQUIRE(w->buildings[w->building_count - 1]->state == CORE_BSTATE_ACTIVE); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    CorePlacementView overlap;
    Building *b = w->buildings[w->building_count - 1];
    REQUIRE(core_can_place(w, CORE_BLD_MANSION, b->x, b->y, &overlap) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(overlap.result == CORE_PLACE_OCCUPIED);
    REQUIRE(core_test_configure(
                w, CORE_TEST_ENABLED | CORE_TEST_FREE_BUILD | CORE_TEST_UNLOCK_BUILD | CORE_TEST_REVEAL, /* REQUIRE 호출의 후속 인자를 지정함: w, CORE_TEST_ENABLED | CORE_TEST_FREE_BUILD | CORE_TEST_UNLOCK_BUILD … */
                -1) == CORE_OK);
    REQUIRE(place(w, CORE_BLD_WAREHOUSE, &id) == CORE_OK);
    REQUIRE(w->buildings[w->building_count - 1]->state == CORE_BSTATE_CONSTRUCTING); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_finish_buildings(w) == CORE_OK);
    REQUIRE(w->buildings[w->building_count - 1]->state == CORE_BSTATE_ACTIVE);
    REQUIRE(core_test_research(w, 7) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_research(w, -1) == CORE_OK && w->research.done_count == 24);
    REQUIRE(core_test_research(w, 24) == CORE_ERR_INVALID_ARG);
    for (int rank = 0; rank < CORE_RANK_COUNT; rank++) /* int rank = 0부터 rank < CORE_RANK_COUNT 동안 반복함 */
        REQUIRE(core_test_rank(w, rank) == CORE_OK && core_validate(w) == 0);
    REQUIRE(core_test_configure(w, 0, -1) == CORE_OK);
    REQUIRE(place(w, CORE_BLD_MANSION, &id) != CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_validate(w) == 0);
    core_destroy(w);
    return 0; /* 0 반환 */
}

static int clock_people(void) { /* 시계 주민들 관련 처리를 수행함 */
    CoreWorld *w = make_world(); /* 월드(w): 초기값으로 make_world 반환값 이용 */
    CoreSummaryView s;
    REQUIRE(w);
    REQUIRE(core_test_configure( /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
                w, CORE_TEST_ENABLED | CORE_TEST_NO_RAIDS | CORE_TEST_SUSTAIN | CORE_TEST_RESOURCES,
                CORE_WEATHER_SNOW) == CORE_OK);
    REQUIRE(core_test_clock(w, 1, 720) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_clock(w, 1, 360) == CORE_ERR_REJECTED);
    REQUIRE(core_test_clock(w, 0, 720) == CORE_ERR_INVALID_ARG);
    REQUIRE(core_test_clock(w, 1, 721) == CORE_ERR_INVALID_ARG); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_clock(w, 1000001, 720) == CORE_ERR_INVALID_ARG);
    REQUIRE(core_test_clock(w, 37, 1380) == CORE_OK);
    REQUIRE(core_get_summary(w, &s) == CORE_OK && s.season == CORE_SEASON_WINTER && s.minute_of_day == 1380); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_tick(w, 12) == CORE_OK);
    REQUIRE(core_get_summary(w, &s) == CORE_OK && s.weather == CORE_WEATHER_SNOW && !s.raid_id);
    REQUIRE(core_test_population(w, 30) == CORE_OK && w->villager_count == 30); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_validate(w) == 0);
    REQUIRE(core_test_population(w, 4) == CORE_OK && w->villager_count == 4);
    REQUIRE(core_test_population(w, 0) == CORE_ERR_INVALID_ARG); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_raid(w, CORE_THREAT_MONSTERS, CORE_DIR_EAST, 12) == CORE_OK);
    REQUIRE(core_test_raid(w, CORE_THREAT_ARMY, CORE_DIR_EAST, 2) == CORE_ERR_REJECTED);
    REQUIRE(core_test_raid(w, CORE_THREAT_MONSTERS, 0, 65) == CORE_ERR_INVALID_ARG); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(core_test_raid(w, CORE_THREAT_MONSTERS, 0, 0) == CORE_OK);
    REQUIRE(core_get_summary(w, &s) == CORE_OK && !s.raid_id);
    w->villagers[0]->health = 10; /* w->villagers[0]->health: 10 저장 */
    w->villagers[0]->water = 5;
    w->villagers[0]->needs.hunger = 5;
    REQUIRE(core_test_restore(w) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(w->villagers[0]->health == 100 && w->villagers[0]->water == 100);
    REQUIRE(core_validate(w) == 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
    return 0;
}

static int round_trip(const char *data) { /* 반올림 trip 관련 처리를 수행함 */
    GameSession s = {0};
    int32_t flags, weather;
    REQUIRE(game_session_init(&s, data) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(game_session_new(&s, u8"도구 왕복", 42, CORE_DIFF_NORMAL) == CORE_OK);
    for (int cycle = 0; cycle < 5; cycle++) {
        REQUIRE(core_test_configure(s.world, CORE_TEST_ALL_FLAGS, CORE_WEATHER_RAIN) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(core_test_population(s.world, 30) == CORE_OK);
        REQUIRE(game_session_refresh(&s) == CORE_OK && s.actor_count == 30);
        REQUIRE(game_session_step(&s, 60) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(core_test_population(s.world, 4) == CORE_OK);
        REQUIRE(game_session_refresh(&s) == CORE_OK && s.actor_count == 4);
        REQUIRE(core_test_finish_buildings(s.world) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(core_test_research(s.world, -1) == CORE_OK);
        REQUIRE(game_session_checkpoint(&s, 0) == CORE_OK);
        REQUIRE(core_validate(s.world) == 0); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(core_save(s.world, "test-tools-roundtrip.sav") == CORE_OK);
        uint64_t before = state(s.world);
        REQUIRE(game_session_load(&s, "test-tools-roundtrip.sav", NULL) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(core_test_read(s.world, &flags, &weather) == CORE_OK && !flags && weather == -1);
        REQUIRE(state(s.world) == before);
        REQUIRE(game_session_step(&s, 10) == CORE_OK && core_validate(s.world) == 0); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(game_session_new(&s, u8"일반 검사", 42, CORE_DIFF_NORMAL) == CORE_OK);
        REQUIRE(core_test_read(s.world, &flags, &weather) == CORE_OK && !flags); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    }
    game_session_free(&s);
    (void)remove("test-tools-roundtrip.sav"); /* 지정 경로의 파일을 제거함 */
    (void)remove("test-tools-roundtrip.sav.bak");
    return 0; /* 0 반환 */
}

static int current_raids(void) { /* 현재 습격목록 관련 처리를 수행함 */
    for (int direction = 0; direction < 4; direction++) { /* int direction = 0부터 direction < 4 동안 반복함 */
        CoreWorld *w = make_world();
        REQUIRE(w);
        REQUIRE(core_test_configure(w, CORE_TEST_ENABLED | CORE_TEST_NO_RAIDS | CORE_TEST_SUSTAIN, -1) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(core_test_clock(w, 140, 720) == CORE_OK);
        for (int faction = 1; faction <= 6; faction++) {
            REQUIRE(core_test_raid(w, faction, direction, 64) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
            REQUIRE(w->threat.raid.type == faction && w->threat.raid.direction == direction);
            REQUIRE(w->threat.raid.enemy_count == 64);
            int counts[28] = {0}; /* counts[28]: 모든 필드를 0으로 초기화함 */
            for (int i = 0; i < 64; i++) {
                CoreRaiderInfo info;
                int type = w->threat.raid.enemies[i].type; /* 종류(type): 초기값으로 w->threat.raid.enemies[i].type 이용 */
                REQUIRE(core_expansion_raider_info(type, &info) == CORE_OK && info.faction == faction - 1);
                counts[type]++; /* counts[type]를 1 증가시킴 */
            }
            REQUIRE(!memcmp(counts, w->threat.raid.initial_types, sizeof(counts)));
            REQUIRE(core_validate(w) == 0); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
            REQUIRE(core_test_raid(w, faction, direction, 0) == CORE_OK);
        }
        int tick = w->clock.tick; /* 틱(tick): 초기값으로 w->clock.tick 이용 */
        REQUIRE(core_test_raid(w, CORE_TEST_RAID_DRAGON, direction, 1) == CORE_OK);
        REQUIRE(w->clock.tick == tick && w->battle.saved.dragon.state == CORE_DRAGON_ACTIVE);
        REQUIRE(w->battle.saved.dragon.spawn_direction == direction); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(battle_suppresses_events(w) && battle_suppresses_raids(w));
        REQUIRE(core_test_raid(w, 1, direction, 1) == CORE_ERR_REJECTED);
        REQUIRE(core_validate(w) == 0); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        char path[64];
        snprintf(path, sizeof(path), "creative-dragon-%d.sav", direction);
        REQUIRE(core_save(w, path) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        CoreWorld *copy = NULL;
        int line = 0;
        REQUIRE(core_load(path, NULL, &copy, &line) == CORE_OK && state(copy) == state(w)); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        core_destroy(copy);
        remove(path);
        REQUIRE(core_test_raid(w, CORE_TEST_RAID_DRAGON, direction, 0) == CORE_OK); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        REQUIRE(!w->expansion->alarm && w->battle.saved.dragon.state == CORE_DRAGON_FAILED);
        REQUIRE(!w->battle.saved.dragon.reward_committed && core_validate(w) == 0);
        CoreBattleNoticeView notice; /* 알림(notice) 저장 공간을 선언함 */
        REQUIRE(core_get_battle_notice(w, &notice, sizeof(notice)) == CORE_ERR_NOT_FOUND);
        REQUIRE(core_test_raid(w, CORE_TEST_RAID_DRAGON, direction, 1) == CORE_OK);
        REQUIRE(core_tick(w, 2) == CORE_OK && core_validate(w) == 0); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
        core_destroy(w);
    }
    return 0; /* 0 반환 */
}

int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    if (argc != 3) /* argc != 3 조건에 따라 분기함 */
        return 2;
    if (!strcmp(argv[1], "normal"))
        return normal_world(); /* normal_world 반환값 반환 */
    if (!strcmp(argv[1], "economy"))
        return economy_building();
    if (!strcmp(argv[1], "clock")) /* !strcmp(argv[1], "clock") 조건에 따라 분기함 */
        return clock_people();
    if (!strcmp(argv[1], "roundtrip"))
        return round_trip(argv[2]); /* round_trip 반환값 반환 */
    if (!strcmp(argv[1], "raids"))
        return current_raids();
    return 2; /* 2 반환 */
}
