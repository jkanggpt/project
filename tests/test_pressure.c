/* 계절·사건·의료·거래·장부의 현재 규칙 */
#include "fixtures/town.h"
#include "market.h"
#include "nature.h" /* nature.h의 선언을 이용함 */

void test_winter_farms_stop_and_houses_burn_wood(void) { /* test_winter_farms_stop_and_houses_burn_wood의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(301);
    CHECK(w); /* w 조건이 참인지 검사함 */
    Building *h = fx_town_building(w, CORE_BLD_SHACK, 0);
    CHECK(h);
    CHECK_EQ(entity_link_resident(h, w->villagers[0], 6), CORE_OK); /* entity_link_resident(h, w->villagers[0], 6)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    w->nature.weather = CORE_WEATHER_CLEAR;
    w->clock.tick = 12 * 144 + 72;
    CHECK_EQ(nature_farm_percent(w), 120); /* nature_farm_percent(w)의 기대값 120 일치 여부를 검사함 */
    w->clock.tick = 36 * 144 + 72;
    CHECK_EQ(nature_farm_percent(w), 0);
    int req[CORE_RES_COUNT]; /* req[CORE_RES_COUNT] 저장 공간을 선언함 */
    CHECK_EQ(core_expansion_daily_requirements(w, req), CORE_OK);
    CHECK(req[CORE_RES_COAL] + req[CORE_RES_LOGS] + req[CORE_RES_WOOD] > 0);
    w->bank.amount[CORE_RES_COAL] = w->bank.amount[CORE_RES_LOGS] = w->bank.amount[CORE_RES_WOOD] = 0; /* w->bank.amount[CORE_RES_COAL]: w->bank.amount[CORE_RES_LOGS] = w->bank.amount[CORE_RES_WOOD] = 0 저장 */
    expansion_daily(w);
    CHECK(h->flags & CORE_BF_COLD);
    w->bank.amount[CORE_RES_LOGS] = 200; /* w->bank.amount[CORE_RES_LOGS]: 200 저장 */
    expansion_daily(w);
    CHECK(!(h->flags & CORE_BF_COLD));
    CHECK(w->bank.amount[CORE_RES_LOGS] < 200); /* w->bank.amount[CORE_RES_LOGS] < 200 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_nature_forecast_then_drought(void) { /* test_nature_forecast_then_drought의 회귀 검증 절차를 정의함 */
    World *a = fx_town_world(302), *b = fx_town_world(302);
    CHECK(a && b);
    a->clock.tick = b->clock.tick = 13 * 144; /* a->clock.tick: b->clock.tick = 13 * 144 저장 */
    a->nature.event = b->nature.event = CORE_NATURE_DROUGHT;
    a->nature.event_days = b->nature.event_days = 2;
    nature_daily(a); /* 자연 처리를 하루 처리를 수행함 (nature_daily) */
    nature_daily(b);
    CHECK_EQ(a->nature.event, CORE_NATURE_DROUGHT);
    CHECK_EQ(a->nature.event_days, 1); /* a->nature.event_days의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(a->nature.event, b->nature.event);
    CHECK_EQ(a->rng.state, b->rng.state);
    a->clock.tick += 144; /* a->clock.tick: 144 더함 */
    nature_daily(a);
    CHECK(a->nature.event != CORE_NATURE_DROUGHT || a->nature.event_days > 1);
    CHECK(fx_town_events(a, CORE_EVT_NATURE_ENDED) > 0); /* fx_town_events(a, CORE_EVT_NATURE_ENDED) > 0 조건이 참인지 검사함 */
    core_destroy(a);
    core_destroy(b); /* 월드와 소유 메모리를 해제함 */
}
void test_nature_events_follow_seasons(void) { /* test_nature_events_follow_seasons의 회귀 검증 절차를 정의함 */
    World *a = fx_town_world(303), *b = fx_town_world(303); /* 월드(a): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(a && b);
    for (int day = 1; day <= 96; day++) {
        a->clock.tick = b->clock.tick = (day - 1) * 144; /* a->clock.tick: b->clock.tick = (day - 1) * 144 저장 */
        nature_daily(a);
        nature_daily(b);
        CHECK_EQ(a->nature.event, b->nature.event); /* a->nature.event의 기대값 b->nature.event 일치 여부를 검사함 */
        CHECK_EQ(a->nature.event_days, b->nature.event_days);
        CHECK_EQ(a->expansion->plague_days, b->expansion->plague_days);
        CHECK(a->nature.event != CORE_NATURE_DROUGHT || exp_season(a) == 1); /* a->nature.event != CORE_NATURE_DROUGHT || exp_season(a) == 1 조건이 참인지 검사함 */
        CHECK(a->nature.event != CORE_NATURE_COLD_SNAP || exp_season(a) == 3);
        CHECK(a->expansion->plague_days <= 6); /* a->expansion->plague_days <= 6 조건이 참인지 검사함 */
    }
    core_destroy(a);
    core_destroy(b); /* 월드와 소유 메모리를 해제함 */
}
void test_storm_damage_ruin_and_repair(void) { /* test_storm_damage_ruin_and_repair의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(304); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_town_building(w, CORE_BLD_GARDEN, 0);
    CHECK(b); /* b 조건이 참인지 검사함 */
    int hp = b->hp, reason = 0;
    placement_damage(w, b, 7);
    CHECK_EQ(b->hp, hp - 7); /* b의 체력(hp)의 기대값 hp - 7 일치 여부를 검사함 */
    CHECK_EQ(core_repair(w, b->id, &reason), CORE_OK);
    CHECK_EQ(b->hp, hp);
    placement_damage(w, b, hp); /* 배치 처리를 피해를 적용함 (placement_damage) */
    CHECK_EQ(b->state, CORE_BSTATE_RUINED);
    CHECK_EQ(core_repair(w, b->id, &reason), CORE_OK);
    CHECK_EQ(b->state, CORE_BSTATE_ACTIVE); /* b의 상태(state)의 기대값 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 일치 여부를 검사함 */
    CHECK(b->hp > 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_sickness_and_healer(void) { /* test_sickness_and_healer의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(305); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_town_building(w, CORE_BLD_HEALER, 0);
    CHECK(b); /* b 조건이 참인지 검사함 */
    Villager *staff = w->villagers[0], *patient = w->villagers[1];
    staff->stats.intellect = staff->initial_stats[4] = 4;
    fx_town_worker(w, b, staff); /* town 일꾼 처리에 fx_town_worker 함수를 이용함 */
    CoreMedicalView s;
    CHECK_EQ(core_expansion_medical(w, b->id, &s), CORE_OK);
    CHECK_EQ(s.workers, 1); /* s의 직원정원(workers)의 기대값 1 일치 여부를 검사함 */
    CHECK(s.qualified);
    CHECK(nature_make_sick(w, patient));
    CHECK(patient->sick_ticks > 0); /* patient->sick_ticks > 0 조건이 참인지 검사함 */
    CHECK_EQ(core_expansion_healing_herbs(w, patient->id, b->id), 2);
    patient->health = 60;
    nature_cure(w, patient, 1); /* 자연 cure 처리에 nature_cure 함수를 이용함 */
    CHECK_EQ(patient->sick_ticks, 0);
    CHECK_EQ(patient->health, 80);
    CHECK(fx_town_events(w, CORE_EVT_VILLAGER_CURED) > 0); /* fx_town_events(w, CORE_EVT_VILLAGER_CURED) > 0 조건이 참인지 검사함 */
    core_destroy(w);
}
void test_market_trade_rules(void) { /* test_market_trade_rules의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(306);
    CHECK(w);
    CoreTradeQuote q; /* q 저장 공간을 선언함 */
    int gold = 0, reason = 0;
    CHECK_EQ(core_trade(w, CORE_RES_FOOD, 1, &gold, &reason), CORE_ERR_REJECTED);
    Building *b = fx_town_building(w, CORE_BLD_STALL, 0); /* 건물(b): 초기값으로 fx_town_building 반환값 이용 */
    CHECK(b);
    fx_town_worker(w, b, w->villagers[0]);
    w->expansion->trade_capacity_milli = 260000; /* w->expansion->trade_capacity_milli: 260000 저장 */
    w->expansion->trade_stock[CORE_RES_FOOD] = 30;
    w->bank.amount[CORE_RES_FOOD] = 0;
    CHECK_EQ(core_expansion_quote(w, CORE_RES_FOOD, 1, &q), CORE_OK); /* core_expansion_quote(w, CORE_RES_FOOD, 1, &q)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(q.reason, CORE_DENY_NONE);
    int before = w->bank.amount[CORE_RES_GOLD];
    CHECK_EQ(core_trade(w, CORE_RES_FOOD, 1, &gold, &reason), CORE_OK); /* core_trade(w, CORE_RES_FOOD, 1, &gold, &reason)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->bank.amount[CORE_RES_FOOD], 1);
    CHECK_EQ(w->bank.amount[CORE_RES_GOLD], before + gold);
    CHECK_EQ(-gold, q.total_gold); /* -gold의 기대값 q의 전체 금화(total_gold) 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_quote(w, CORE_RES_GOLD_ORE, 1, &q), CORE_OK);
    CHECK_EQ(q.reason, CORE_DENY_NOT_TRADABLE);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_merchant_visits_and_deals(void) { /* test_merchant_visits_and_deals의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(307); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    w->rank = 1;
    CoreWanderingMerchantView *m = &w->expansion->wandering; /* m: 초기값으로 &w->expansion->wandering 이용 */
    m->next_target_tick = w->clock.tick + 1;
    for (int i = 0; i < 800 && m->state != CORE_MERCHANT_TRADING; i++) {
        w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
        expansion_merchant_tick(w);
    }
    CHECK_EQ(m->state, CORE_MERCHANT_TRADING); /* m의 상태(state)의 기대값 코어 상인 trading(CORE_MERCHANT_TRADING) 일치 여부를 검사함 */
    CHECK_EQ(m->offer_count, 3);
    CHECK_EQ(m->expires_tick - m->arrived_tick, 432);
    for (int i = 0; i < m->offer_count; i++) { /* int i = 0부터 i < m->offer_count 동안 반복함 */
        CoreBarterRecipe r;
        CHECK_EQ(core_expansion_barter_recipe(m->recipe_ids[i], &r), CORE_OK);
        CHECK(r.benefit_bp > 0); /* r.benefit_bp > 0 조건이 참인지 검사함 */
        CHECK(r.rank <= w->rank);
    }
    w->clock.tick = m->expires_tick; /* w->clock.tick: m의 expires 틱(expires_tick) 저장 */
    expansion_merchant_tick(w);
    CHECK_EQ(m->state, CORE_MERCHANT_LEAVING);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_ledger_matches_bank(void) { /* test_ledger_matches_bank의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(308); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    int before[CORE_RES_COUNT];
    memcpy(before, w->bank.amount, sizeof(before)); /* w->bank.amount 내용을 이전(before)로 복사함 */
    CHECK_EQ(expansion_bank_add(w, CORE_RES_GOLD, 7000, CORE_LEDGER_TRADE), 7000);
    CHECK_EQ(expansion_bank_add(w, CORE_RES_LOGS, -3000, CORE_LEDGER_CONSTRUCTION), -3000);
    for (int r = 0; r < CORE_RES_COUNT; r++) { /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        int delta = 0;
        for (int c = 0; c < CORE_LEDGER_COUNT; c++)
            delta += w->ledger.today[r][c]; /* 변화량(delta): w->ledger.today[r][c] 더함 */
        CHECK_EQ(w->bank.amount[r] - before[r], delta);
    }
    eco_roll_ledger(&w->ledger); /* eco roll 장부 처리에 eco_roll_ledger 함수를 이용함 */
    CHECK_EQ(w->ledger.today[CORE_RES_GOLD][CORE_LEDGER_TRADE], 0);
    CHECK_EQ(w->ledger.yesterday[CORE_RES_GOLD][CORE_LEDGER_TRADE], 7);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_save_roundtrip_world_pressure(void) { /* test_save_roundtrip_world_pressure의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(309); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    Building *b = fx_town_building(w, CORE_BLD_SHACK, 0);
    CHECK(b); /* b 조건이 참인지 검사함 */
    CHECK_EQ(entity_link_resident(b, w->villagers[0], 6), CORE_OK);
    w->clock.tick = 13 * 144;
    w->nature.event = CORE_NATURE_DROUGHT; /* w->nature.event: 코어 자연 drought(CORE_NATURE_DROUGHT) 저장 */
    w->nature.event_days = 2;
    w->expansion->plague_days = 2;
    w->expansion->plague_cooldown = 10; /* w->expansion->plague_cooldown: 10 저장 */
    w->expansion->economic_event = CORE_NATURE_TRADE_BOOM;
    w->expansion->economic_days = 2;
    fx_content_current_roundtrip(w); /* content 현재 roundtrip 처리에 fx_content_current_roundtrip 함수를 이용함 */
    core_destroy(w);
}
