/* test_tools.c — 실행 중 세계 검사. 모든 우회는 명시적으로 켠 세계에만 적용합니다. */
#include "test_tools.h"
#include "expansion.h"
#include "population.h" /* population.h의 선언을 이용함 */
#include "threat.h"
#include <string.h>

static int allowed(const World *w) { /* allowed 함수의 처리 범위를 정의함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    return (w->test_flags & CORE_TEST_ENABLED) ? CORE_OK : CORE_ERR_REJECTED; /* (w->test_flags & CORE_TEST_ENABLED) ? CORE_OK : CORE_ERR_REJECTED 반환 */
}

static void restore_people(World *w) { /* 복원 주민들 관련 처리를 수행함 */
    for (int i = 0; i < w->villager_count; i++) { /* int i = 0부터 i < w->villager_count 동안 반복함 */
        Villager *v = w->villagers[i];
        nature_cure(w, v, 0);
        v->health = 100; /* v의 건강도(health): 100 저장 */
        v->needs = (Needs){100, 100, 100, 100};
        v->water = v->hygiene = 100;
        v->hunger_ticks = v->hunger_acc = v->rest_acc = v->low_mood_ticks = 0; /* v의 배고픔 틱수(hunger_ticks): v->hunger_acc = v->rest_acc = v->low_mood_ticks = 0 저장 */
        v->critical = v->thirst_stage = v->hunger_stage = 0; /* v의 critical: v->thirst_stage = v->hunger_stage = 0 저장 */
    }
}

void test_tools_maintain(World *w) { /* test_tools_maintain의 회귀 검증 절차를 정의함 */
    if (!(w->test_flags & CORE_TEST_ENABLED))
        return;
    if (w->test_weather >= 0) /* w->test_weather >= 0 조건에 따라 분기함 */
        w->nature.weather = w->test_weather;
    if (w->test_flags & CORE_TEST_RESOURCES)
        for (int r = 0; r < CORE_RES_COUNT; r++) { /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
            int limit = eco_bank_limit(&w->bank, r);
            /* 화폐도 과도한 장부 변동 없이 충분한 시험 잔고만 유지합니다. */
            int target = limit > 100000 ? 100000 : limit;
            if (w->bank.amount[r] < target)
                (void)core_test_resource(w, r, target); /* 검사 자원 처리에 core_test_resource 함수를 이용함 */
        }
    if (w->test_flags & CORE_TEST_SUSTAIN)
        restore_people(w); /* 복원 주민들 처리에 restore_people 함수를 이용함 */
}

CORE_API int32_t core_test_configure(CoreWorld *w, int32_t flags, int32_t weather) { /* 검사 configure 관련 처리를 수행함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || flags < 0 || (flags & ~CORE_TEST_ALL_FLAGS) ||
        (!(flags & CORE_TEST_ENABLED) && flags) || weather < -1 || weather >= CORE_WEATHER_COUNT || /* if의 조건식에 (!(flags & CORE_TEST_ENABLED) && flags) || weather < -1 || weather >= CORE… 항목을 결합함 */
        (!flags && weather != -1))
        return CORE_ERR_INVALID_ARG;
    w->test_flags = flags; /* w의 검사 표식(test_flags): 표식(flags) 저장 */
    /* 단순 검사 모드 열기는 일반 세계의 상태/해시를 바꾸지 않습니다. */
    if((flags & ~CORE_TEST_ENABLED) || weather>=0)w->battle.saved.dragon.medal_disqualified=1;
    w->test_weather = weather;
    test_tools_maintain(w); /* 도구 maintain 처리에 test_tools_maintain 함수를 이용함 */
    expansion_visibility(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_test_read(const CoreWorld *w, int32_t *flags, int32_t *weather) { /* 검사 처리를 읽음 */
    if (!w || !flags || !weather) /* 월드(w)·표식(flags)·날씨(weather) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    *flags = w->test_flags;
    *weather = (w->test_flags & CORE_TEST_ENABLED) ? w->test_weather : -1; /* 날씨(weather): (w->test_flags & CORE_TEST_ENABLED) ? w->test_weather : -1 저장 */
    return CORE_OK;
}

CORE_API int32_t core_test_resource(CoreWorld *w, int32_t r, int32_t amount) { /* 검사 자원 관련 처리를 수행함 */
    int rc = allowed(w);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    if (r < 0 || r >= CORE_RES_COUNT || amount < 0 || amount > eco_bank_limit(&w->bank, r))
        return CORE_ERR_INVALID_ARG;
    int delta = amount - w->bank.amount[r]; /* 변화량(delta): 초기값으로 amount - w->bank.amount[r] 이용 */
    int64_t total = (int64_t)w->ledger.today[r][CORE_LEDGER_OTHER] + delta;
    if (total < INT32_MIN || total > INT32_MAX)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if(delta)w->battle.saved.dragon.medal_disqualified=1;
    w->bank.amount[r] = amount;
    w->ledger.today[r][CORE_LEDGER_OTHER] = (int32_t)total; /* w->ledger.today[r][CORE_LEDGER_OTHER]: (int32_t)total 저장 */
    w->expansion->fractional[r] = 0;
    if (r == CORE_RES_LOGS && w->expansion->magic_logs_milli > expansion_bank_have(w, r))
        w->expansion->magic_logs_milli = expansion_bank_have(w, r); /* w->expansion->magic_logs_milli: 사용 가능한 자원 천분값 저장 */
    return CORE_OK;
}

CORE_API int32_t core_test_clock(CoreWorld *w, int32_t day, int32_t minute) { /* 검사 시계 관련 처리를 수행함 */
    int rc = allowed(w);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    if (day < 1 || day > CLOCK_MAX_DAYS || minute < 0 || minute >= 1440 || minute % 10)
        return CORE_ERR_INVALID_ARG;
    int tick = (day - 1) * CLOCK_TICKS_PER_DAY + minute / CLOCK_MINUTES_PER_TICK; /* 틱(tick): 초기값으로 (day - 1) * CLOCK_TICKS_PER_DAY + minute / CLOCK_MINUTES_PER_TICK 이용 */
    if (tick < w->clock.tick)
        return CORE_ERR_REJECTED;
    if(tick!=w->clock.tick)w->battle.saved.dragon.medal_disqualified=1; /* tick!=w->clock.tick 조건에 따라 분기함 */
    w->clock.tick = tick;
    memset(w->expansion->frontend_clock, 0, sizeof(w->expansion->frontend_clock));
    expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    return CORE_OK;
}

CORE_API int32_t core_test_rank(CoreWorld *w, int32_t rank) { /* 검사 등급 관련 처리를 수행함 */
    int rc = allowed(w);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    if (rank < 0 || rank >= CORE_RANK_COUNT)
        return CORE_ERR_INVALID_ARG;
    int damage = world_keep_max_hp(w->rank) - world_keep(w)->hp; /* 피해량(damage): 초기값으로 world_keep_max_hp(w->rank) - world_keep(w)->hp 이용 */
    if(rank!=w->rank)w->battle.saved.dragon.medal_disqualified=1;
    w->rank = rank;
    world_keep(w)->hp = exp_clamp(world_keep_max_hp(rank) - (damage > 0 ? damage : 0), 1, /* 월드의 영주관을 찾음 */
                                  world_keep_max_hp(rank));
    w->rank_ready_announced = -1;
    w->expansion->promotion_state = w->expansion->promotion_target = 0; /* w->expansion->promotion_state: w->expansion->promotion_target = 0 저장 */
    w->expansion->promotion_remaining = 0;
    achievement_refresh(w);
    expansion_capacity(w); /* 건물·연구를 반영한 자원 저장 상한을 갱신함 */
    expansion_visibility(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_test_research(CoreWorld *w, int32_t index) { /* 검사 연구 관련 처리를 수행함 */
    int rc = allowed(w); /* rc: 초기값으로 allowed 반환값 이용 */
    if (rc != CORE_OK)
        return rc;
    if (index < -1 || index >= w->defs.research_count) /* index < -1 || index >= w->defs.research_count 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    w->battle.saved.dragon.medal_disqualified=1;
    if (index < 0) /* index < 0 조건에 따라 분기함 */
        w->research.done = (UINT32_C(1) << w->defs.research_count) - 1;
    else {
        /* 선행 연구도 함께 완료해 정상 연구 화면과 저장 검사를 지킵니다. */
        for (int i = index; i >= 0; i = w->defs.research[i].requires)
            w->research.done |= UINT32_C(1) << i; /* w->research.done: UINT32_C(1) << i 비트 표식을 합침 */
    }
    w->research.done_count = 0;
    for (int i = 0; i < w->defs.research_count; i++) /* int i = 0부터 i < w->defs.research_count 동안 반복함 */
        w->research.done_count += (w->research.done >> i) & 1u;
    if (w->research.active >= 0 && (w->research.done & (UINT32_C(1) << w->research.active))) {
        w->research.active = -1; /* w->research.active: -1 저장 */
        w->research.progress_milli = 0;
    }
    expansion_apply_research(w); /* 연구 처리를 적용함 (expansion_apply_research) */
    expansion_capacity(w);
    expansion_rebuild(w);
    expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    return CORE_OK;
}

CORE_API int32_t core_test_finish_buildings(CoreWorld *w) { /* 검사 마무리 건물목록 관련 처리를 수행함 */
    int rc = allowed(w);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if (b->state != CORE_BSTATE_CONSTRUCTING) /* b->state != CORE_BSTATE_CONSTRUCTING 조건에 따라 분기함 */
            continue;
        w->battle.saved.dragon.medal_disqualified=1;
        b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
        b->build_progress = world_building_def(w, b->type)->build_ticks;
        b->completed_day = exp_day(w);
        events_push_building(&w->events, CORE_EVT_BUILDING_COMPLETED, b->id, b->type, b->x, b->y); /* 사건목록 push 건물 처리에 events_push_building 함수를 이용함 */
        achievement_note_building(w, b->type);
    }
    expansion_capacity(w); /* 건물·연구를 반영한 자원 저장 상한을 갱신함 */
    expansion_rebuild(w);
    expansion_assign(w);
    expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    return CORE_OK;
}

CORE_API int32_t core_test_restore(CoreWorld *w) { /* 검사 복원 관련 처리를 수행함 */
    int rc = allowed(w);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    w->battle.saved.dragon.medal_disqualified=1;
    restore_people(w);
    for (int i = 0; i < w->building_count; i++) { /* int i = 0부터 i < w->building_count 동안 반복함 */
        Building *b = w->buildings[i];
        b->hp = world_building_def(w, b->type)->max_hp;
        if (b->state == CORE_BSTATE_RUINED) /* b->state == CORE_BSTATE_RUINED 조건에 따라 분기함 */
            b->state = CORE_BSTATE_ACTIVE;
    }
    w->outcome = CORE_OUTCOME_NONE; /* w의 outcome: 코어 outcome none(CORE_OUTCOME_NONE) 저장 */
    w->lose_reason = CORE_LOSE_NONE;
    w->expansion->plague_days = 0;
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    expansion_capacity(w);
    expansion_visibility(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_test_population(CoreWorld *w, int32_t count) { /* 검사 개체수 관련 처리를 수행함 */
    int rc = allowed(w); /* rc: 초기값으로 allowed 반환값 이용 */
    if (rc != CORE_OK)
        return rc;
    if (count < 1 || count > 300) /* count < 1 || count > 300 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if(count!=w->villager_count)w->battle.saved.dragon.medal_disqualified=1;
    while (w->villager_count < count) /* w->villager_count < count인 동안 반복함 */
        if (!population_create(w, w->keep_x, w->keep_y + 3))
            return CORE_ERR_OUT_OF_MEMORY;
    while (w->villager_count > count) /* w->villager_count > count인 동안 반복함 */
        entity_remove_villager(w, w->villagers[w->villager_count - 1]);
    if (w->stats.peak_population < count)
        w->stats.peak_population = count; /* w->stats.peak_population: 개수(count) 저장 */
    expansion_rebuild(w);
    expansion_assign(w);
    expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    return CORE_OK;
}

CORE_API int32_t core_test_raid(CoreWorld *w, int32_t type, int32_t direction, int32_t count) { /* 검사 습격 관련 처리를 수행함 */
    int rc = allowed(w);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    if (count < 0 || count > 64 || type < CORE_TEST_RAID_BANDITS || type >= CORE_TEST_RAID_COUNT || direction < 0 ||
        direction >= CORE_DIR_COUNT)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (!count) {
        threat_abort_raid(w);
        return battle_debug_dragon(w, direction, 0); /* battle_debug_dragon 반환값 반환 */
    }
    if (w->outcome == CORE_OUTCOME_LOST || w->threat.raid.id ||
        w->battle.saved.dragon.state == CORE_DRAGON_ACTIVE) /* if의 조건식에 w->battle.saved.dragon.state == CORE_DRAGON_ACTIVE) 항목을 결합함 */
        return CORE_ERR_REJECTED;
    return type == CORE_TEST_RAID_DRAGON ? battle_debug_dragon(w, direction, 1)
                                         : expansion_debug_raid(w, type - 1, direction, count); /* if의 조건식에 : expansion_debug_raid(w, type - 1, direction, count) 항목을 결합함 */
}
