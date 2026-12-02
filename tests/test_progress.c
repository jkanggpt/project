/* 연구·승급·승패·튜토리얼의 현재 계약 */
#include "fixtures/town.h"
#include "rank.h"
#include "research.h" /* research.h의 선언을 이용함 */
#include "threat.h"
#include "tutorial.h"

static void ready_rank(World *w, int rank) { /* ready 등급 관련 처리를 수행함 */
    w->rank = rank;
    while (w->villager_count < 100)
        population_create(w, w->keep_x, w->keep_y + 5); /* 주민을 생성해 인구 목록에 등록함 */
    for (int i = 0; i < w->villager_count; i++) {
        w->villagers[i]->happiness = 100;
        w->villagers[i]->incoming = 0; /* w->villagers[i]->incoming: 0 저장 */
        w->villagers[i]->contract_end_tick = 0;
    }
    for (int r = 0; r < CORE_RES_COUNT; r++) /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        w->bank.amount[r] = 10000;
    w->research.done = 0x3f;
    w->research.done_count = 6; /* w->research.done_count: 6 저장 */
    w->expansion->effective_roads = 1000;
    w->expansion->protected_area = 1000;
    w->expansion->protected_population = 100; /* w->expansion->protected_population: 100 저장 */
}
void test_research_flow(void) { /* test_research_flow의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(501); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    int reason = 0;
    CoreResearchView r; /* r 저장 공간을 선언함 */
    CHECK_EQ(core_start_research(w, 0, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_RESEARCH_LOCKED);
    CHECK_EQ(core_start_research(w, 24, &reason), CORE_ERR_NOT_FOUND); /* core_start_research(w, 24, &reason)의 기대값 코어 err not 발견여부(CORE_ERR_NOT_FOUND) 일치 여부를 검사함 */
    Building *b = fx_town_building(w, CORE_BLD_LIBRARY, 0);
    CHECK(b);
    fx_town_worker(w, b, w->villagers[0]); /* town 일꾼 처리에 fx_town_worker 함수를 이용함 */
    w->rank = 3;
    int gold = w->bank.amount[CORE_RES_GOLD];
    CHECK_EQ(core_start_research(w, 0, &reason), CORE_OK); /* core_start_research(w, 0, &reason)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->bank.amount[CORE_RES_GOLD], gold - 70);
    CHECK_EQ(core_start_research(w, 1, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_RESEARCH_BUSY); /* 사유(reason)의 기대값 코어 deny 연구 busy(CORE_DENY_RESEARCH_BUSY) 일치 여부를 검사함 */
    w->defs.research[0].points = 1;
    b->daily_work_milli = b->research_work_milli = 540000;
    expansion_daily(w); /* 하루 단위 경제·주민·사건 처리를 진행함 */
    CHECK(expansion_has_research(w, 0));
    CHECK_EQ(w->research.active, -1);
    CHECK_EQ(core_get_research(w, 0, &r), CORE_OK); /* core_get_research(w, 0, &r)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(r.state, CORE_RSTATE_DONE);
    CHECK_EQ(fx_town_events(w, CORE_EVT_RESEARCH_DONE), 1);
    CHECK_EQ(core_start_research(w, 0, &reason), CORE_ERR_REJECTED); /* core_start_research(w, 0, &reason)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(reason, CORE_DENY_RESEARCH_DONE);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_research_effects_and_save(void) { /* test_research_effects_and_save의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(502); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    int before = w->defs.buildings[CORE_BLD_GATE].max_hp;
    w->research.done = UINT32_C(1) << 10; /* w->research.done: UINT32_C(1) << 10 저장 */
    w->research.done_count = 1;
    expansion_apply_research(w);
    CHECK_EQ(w->defs.buildings[CORE_BLD_GATE].max_hp, before * 120 / 100); /* w->defs.buildings[CORE_BLD_GATE].max_hp의 기대값 before * 120 / 100 일치 여부를 검사함 */
    expansion_apply_research(w);
    CHECK_EQ(w->defs.buildings[CORE_BLD_GATE].max_hp, before * 120 / 100);
    fx_content_current_roundtrip(w); /* content 현재 roundtrip 처리에 fx_content_current_roundtrip 함수를 이용함 */
    core_destroy(w);
}
void test_rank_up_rules(void) { /* test_rank_up_rules의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(503);
    CHECK(w);
    int reason = 0; /* 사유(reason): 초기값으로 0 이용 */
    CoreExpansionRankView r;
    CHECK_EQ(core_expansion_rank(w, &r), CORE_OK);
    CHECK(!r.ready); /* !r.ready 조건이 참인지 검사함 */
    CHECK_EQ(core_rank_up(w, &reason), CORE_ERR_REJECTED);
    ready_rank(w, 0);
    CHECK_EQ(core_expansion_rank(w, &r), CORE_OK); /* core_expansion_rank(w, &r)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(r.ready);
    w->bank.amount[CORE_RES_GOLD] = 0;
    CHECK_EQ(core_rank_up(w, &reason), CORE_ERR_REJECTED); /* core_rank_up(w, &reason)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(reason, CORE_DENY_NO_GOLD);
    w->bank.amount[CORE_RES_GOLD] = 1000;
    CHECK_EQ(core_rank_up(w, &reason), CORE_OK); /* core_rank_up(w, &reason)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->rank, 0);
    CHECK_EQ(w->expansion->promotion_remaining, 144);
    for (int i = 0; i < 143; i++) /* int i = 0부터 i < 143 동안 반복함 */
        expansion_promotion_tick(w);
    CHECK_EQ(w->rank, 0);
    expansion_promotion_tick(w); /* 승급 처리를 틱 처리를 수행함 (expansion_promotion_tick) */
    CHECK_EQ(w->rank, 1);
    CHECK_EQ(w->expansion->promotion_state, 0);
    CHECK_EQ(fx_town_events(w, CORE_EVT_RANK_UP), 1); /* fx_town_events(w, CORE_EVT_RANK_UP)의 기대값 1 일치 여부를 검사함 */
    core_destroy(w);
}
void test_victory_at_royal_castle(void) { /* test_victory_at_royal_castle의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(504);
    CHECK(w);
    ready_rank(w, 4); /* ready 등급 처리에 ready_rank 함수를 이용함 */
    CHECK(fx_town_building(w, CORE_BLD_GARRISON, 0));
    CHECK(fx_town_building(w, CORE_BLD_MAGE_TOWER, 1));
    w->expansion->effective_roads = 1000; /* w->expansion->effective_roads: 1000 저장 */
    w->expansion->protected_area = 1000;
    w->expansion->protected_population = 100;
    int reason = 0; /* 사유(reason): 초기값으로 0 이용 */
    CHECK_EQ(core_rank_up(w, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_REQUIREMENTS);
    w->clock.tick = 228 * 144 + 72; /* w->clock.tick: 228 * 144 + 72 저장 */
    battle_tick(w);
    battle_damage_dragon(w, w->battle.saved.dragon.hp);
    CHECK_EQ(w->outcome, CORE_OUTCOME_NONE); /* w의 outcome의 기대값 코어 outcome none(CORE_OUTCOME_NONE) 일치 여부를 검사함 */
    CHECK_EQ(w->battle.saved.dragon.heart_owned, 1);
    CHECK_EQ(core_rank_up(w, &reason), CORE_OK);
    for (int i = 0; i < 144; i++) /* int i = 0부터 i < 144 동안 반복함 */
        expansion_promotion_tick(w);
    CHECK_EQ(w->rank, 5);
    CHECK_EQ(w->outcome, CORE_OUTCOME_WON); /* w의 outcome의 기대값 코어 outcome won(CORE_OUTCOME_WON) 일치 여부를 검사함 */
    CHECK_EQ(w->battle.saved.victory_recorded, 1);
    CHECK_EQ(w->battle.saved.dragon.heart_owned, 1);
    CHECK_EQ(fx_town_events(w, CORE_EVT_VICTORY), 1); /* fx_town_events(w, CORE_EVT_VICTORY)의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(core_rank_up(w, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_MAX_RANK);
    CHECK_EQ(core_tick(w, 1), CORE_OK); /* core_tick(w, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    int victory_day = w->stats.victory_day;
    placement_damage(w, world_keep(w), world_keep(w)->hp);
    CHECK_EQ(core_tick(w, 1), CORE_OK); /* core_tick(w, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->outcome, CORE_OUTCOME_LOST);
    CHECK_EQ(w->stats.victory_day, victory_day);
    CHECK_EQ(w->battle.saved.victory_recorded, 1); /* w->battle.saved.victory_recorded의 기대값 1 일치 여부를 검사함 */
    core_destroy(w);
}
void test_keep_falls_defeat(void) { /* test_keep_falls_defeat의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(505);
    CHECK(w);
    Building *b = world_keep(w); /* 건물(b): 초기값으로 영주관 참조 이용 */
    placement_damage(w, b, b->hp);
    CHECK_EQ(core_tick(w, 1), CORE_OK);
    CHECK_EQ(w->outcome, CORE_OUTCOME_LOST); /* w의 outcome의 기대값 코어 outcome lost(CORE_OUTCOME_LOST) 일치 여부를 검사함 */
    CHECK_EQ(w->lose_reason, CORE_LOSE_KEEP);
    CHECK_EQ(core_tick(w, 1), CORE_ERR_REJECTED);
    fx_content_current_roundtrip(w); /* content 현재 roundtrip 처리에 fx_content_current_roundtrip 함수를 이용함 */
    core_destroy(w);
}
void test_population_zero_defeat(void) { /* test_population_zero_defeat의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(506);
    CHECK(w);
    while (w->villager_count) /* w->villager_count인 동안 반복함 */
        population_kill(w, w->villagers[0], CORE_DEATH_STARVATION);
    CHECK_EQ(core_tick(w, 1), CORE_OK);
    CHECK_EQ(w->outcome, CORE_OUTCOME_LOST); /* w의 outcome의 기대값 코어 outcome lost(CORE_OUTCOME_LOST) 일치 여부를 검사함 */
    CHECK_EQ(w->lose_reason, CORE_LOSE_POPULATION);
    CHECK_EQ(core_tick(w, 1), CORE_ERR_REJECTED);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
/* 모든 게임의 처음 목표 5개 (world/content.c 의 expansion_goals, 한 시간마다 확인) */
void test_tutorial_objectives(void) { /* test_tutorial_objectives의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(507);
    CHECK(w); /* w 조건이 참인지 검사함 */
    CoreSummaryView s;
    Building *garden = fx_town_building(w, CORE_BLD_GARDEN, 0);
    CHECK(garden); /* garden 조건이 참인지 검사함 */
    CHECK(fx_town_building(w, CORE_BLD_SHACK, 1)); /* fx_town_building 은 영주관까지 도로도 깔아 줌 */
    fx_town_worker(w, garden, w->villagers[0]);
    CHECK_EQ(core_tick(w, 6), CORE_OK);
    CHECK_EQ(core_get_summary(w, &s), CORE_OK); /* core_get_summary(w, &s)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(s.tutorial_done & 15, 15); /* 텃밭, 주거, 직접 배치, 연결 도로 10칸 */
    CHECK(!(s.tutorial_done & 16));
    w->rank = 1;
    CHECK_EQ(core_tick(w, 6), CORE_OK); /* core_tick(w, 6)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_get_summary(w, &s), CORE_OK);
    CHECK_EQ(s.tutorial_done, 31); /* 촌락 승급까지 */
    core_destroy(w);
}
void test_difficulty_presets(void) { /* test_difficulty_presets의 회귀 검증 절차를 정의함 */
    for (int d = 0; d < CORE_DIFF_COUNT; d++) {
        World *w = test_make_world(508, d);
        CHECK(w); /* w 조건이 참인지 검사함 */
        CoreSummaryView s;
        CHECK_EQ(core_get_summary(w, &s), CORE_OK);
        CHECK_EQ(s.difficulty, d); /* s의 난이도(difficulty)의 기대값 d 일치 여부를 검사함 */
        CHECK_EQ(s.population, 4);
        CHECK_EQ(s.map_width, 160);
        expansion_raids_tick(w); /* 습격 진입·교전·퇴각 상태를 진행함 */
        int day = w->expansion->next_raid_tick / 144 + 1;
        int first[3] = {28, 18, 14};
        CHECK(day >= first[d]); /* day >= first[d] 조건이 참인지 검사함 */
        CHECK(day <= first[d] + 3);
        core_destroy(w); /* 월드와 소유 메모리를 해제함 */
    }
    CoreDifficultyView v;
    CHECK_EQ(core_get_difficulty(CORE_DIFF_COUNT, &v), CORE_ERR_INVALID_ARG); /* core_get_difficulty(CORE_DIFF_COUNT, &v)의 기대값 코어 err invalid arg(CORE_ERR_INVALID_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_get_difficulty(0, NULL), CORE_ERR_NULL_ARG);
}
void test_research_and_rank_files(void) { /* test_research_and_rank_files의 회귀 검증 절차를 정의함 */
    CoreDefs *defs = NULL;
    CHECK_EQ(core_defs_create(&defs), CORE_OK);
    int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
    const char *bad = "[research a]\nrequires = missing\n";
    CHECK_EQ(core_defs_load_text(defs, CORE_DATA_RESEARCH, bad, (int32_t)strlen(bad), &line),
             CORE_ERR_FORMAT); /* CHECK_EQ 호출의 후속 인자를 지정함: CORE_ERR_FORMAT) */
    CHECK_EQ(line, 2);
    CHECK_EQ(core_defs_expand(defs), CORE_OK);
    CHECK_EQ(defs->defs.research_count, 24); /* defs->defs.research_count의 기대값 24 일치 여부를 검사함 */
    for (int i = 0; i < 24; i++) {
        CHECK(defs->defs.research[i].points > 0);
        CHECK(defs->defs.research[i].requires < i); /* defs->defs.research[i].requires < i 조건이 참인지 검사함 */
    }
    CHECK_EQ(core_defs_save_file(defs, CORE_DATA_RESEARCH, "research_current.def"), CORE_OK);
    CoreDefs *copy = NULL; /* 공개 정의 묶음(copy): 초기값으로 널 포인터 이용 */
    CHECK_EQ(core_defs_create(&copy), CORE_OK);
    CHECK_EQ(core_defs_expand(copy), CORE_OK);
    CHECK_EQ(core_defs_load_file(copy, CORE_DATA_RESEARCH, "research_current.def", &line), CORE_OK); /* core_defs_load_file(copy, CORE_DATA_RESEARCH, "researc…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(copy->defs.research_count, 24);
    CHECK(!memcmp(defs->defs.research, copy->defs.research, 24 * sizeof(ResearchDef)));
    remove("research_current.def"); /* 지정 경로의 파일을 제거함 */
    core_defs_destroy(copy);
    core_defs_destroy(defs); /* 정의묶음 처리를 해제함 (core_defs_destroy) */
}
void test_building_def_counted_terrain(void) { /* test_building_def_counted_terrain의 회귀 검증 절차를 정의함 */
    World *w = test_make_world(144, CORE_DIFF_NORMAL); /* 월드(w): 초기값으로 test_make_world 반환값 이용 */
    CHECK(w);
    for (int type = 0; type < CORE_BLD_COUNT; type++) {
        CoreBuildingDefView d; /* d 저장 공간을 선언함 */
        CoreExpansionBuildingInfo s;
        CHECK_EQ(core_get_building_def(w, type, &d), CORE_OK);
        CHECK_EQ(core_expansion_building_info(type, &s), CORE_OK); /* core_expansion_building_info(type, &s)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(d.w, s.w);
        CHECK_EQ(d.h, s.h);
        CHECK_EQ(d.work_radius, s.radius); /* d의 작업반경(work_radius)의 기대값 s의 반경(radius) 일치 여부를 검사함 */
        CHECK_EQ(d.required_rank, s.rank);
    }
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
