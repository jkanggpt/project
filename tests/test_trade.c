/* trade — 현행 기능별 회귀 사례 */
#include "fixtures/services.h"
#include "fixtures/settlement.h"

void test_settlement_market_split_quotes(void) { /* test_settlement_market_split_quotes의 회귀 검증 절차를 정의함 */
    World *w = fx_settlement_make_world();
    if (!w)
        return; /* 현재 함수 처리를 끝냄 */
    Building *market = fx_settlement_add_building(w, CORE_BLD_TRADING_POST, 40, 40);
    CHECK_EQ(entity_link_worker(market, w->villagers[0], 4), CORE_OK);
    w->clock.tick = 54; /* w->clock.tick: 54 저장 */
    Villager *staff = w->villagers[0];
    staff->incoming = 0;
    staff->state = CORE_VS_WORKING; /* staff의 상태(state): 코어 vs working(CORE_VS_WORKING) 저장 */
    staff->target = market;
    staff->at_target = 1;
    staff->target_x = market->door_x; /* staff의 목표가로좌표(target_x): market의 door 가로좌표(door_x) 저장 */
    staff->target_y = market->door_y;
    staff->current_x_milli = market->door_x * 1000 + 500;
    staff->current_y_milli = market->door_y * 1000 + 500; /* staff의 현재 세로좌표 천분단위(current_y_milli): market->door_y * 1000 + 500 저장 */
    w->bank.amount[CORE_RES_GOLD] = 10000;
    w->expansion->trade_capacity_milli = 260000;
    w->expansion->trade_stock[CORE_RES_IRON] = 260; /* w->expansion->trade_stock[CORE_RES_IRON]: 260 저장 */
    w->bank.limits[CORE_RES_IRON] = 1000;
    CoreTradeQuote all, first, second;
    int32_t gold = 0, why = 0; /* 금화(gold): 초기값으로 0, why = 0 이용 */
    core_expansion_quote(w, CORE_RES_IRON, 20, &all);
    core_expansion_quote(w, CORE_RES_IRON, 10, &first);
    CHECK_EQ(core_trade(w, CORE_RES_IRON, 10, &gold, &why), CORE_OK); /* core_trade(w, CORE_RES_IRON, 10, &gold, &why)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(-gold, first.total_gold);
    core_expansion_quote(w, CORE_RES_IRON, 10, &second);
    CHECK_EQ(first.total_gold + second.total_gold, all.total_gold); /* first.total_gold + second.total_gold의 기대값 all의 전체 금화(total_gold) 일치 여부를 검사함 */
    CHECK_EQ(second.next_pressure, all.next_pressure);
    CHECK_EQ(second.next_remainder, all.next_remainder);
    CHECK_EQ(core_trade(w, CORE_RES_IRON, 10, &gold, &why), CORE_OK); /* core_trade(w, CORE_RES_IRON, 10, &gold, &why)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    w->expansion->trade_used = 0;
    w->expansion->trade_capacity_milli = 260000;
    CHECK_EQ(core_trade(w, CORE_RES_IRON, 30, &gold, &why), CORE_OK); /* core_trade(w, CORE_RES_IRON, 30, &gold, &why)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(w->expansion->trade_pressure[CORE_RES_IRON], 500);
    expansion_market_daily(w);
    CHECK_EQ(w->expansion->trade_pressure[CORE_RES_IRON], 400); /* w->expansion->trade_pressure[CORE_RES_IRON]의 기대값 400 일치 여부를 검사함 */
    w->clock.tick = 36 * 144;
    core_expansion_quote(w, CORE_RES_FOOD, 1, &all);
    CHECK_EQ(all.season_bp, 500); /* all의 계절 bp(season_bp)의 기대값 500 일치 여부를 검사함 */
    CHECK_EQ(all.unit_cents, 210);
    market->type = CORE_BLD_MARKET;
    core_expansion_quote(w, CORE_RES_MANA, 1, &all); /* 배치·건설에 필요한 실제 자원과 거부 원인을 조회함 */
    CHECK_EQ(all.reason, CORE_DENY_NOT_TRADABLE);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_services_barter_atomic(void) { /* test_services_barter_atomic의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(7); /* 월드(w): 초기값으로 fx_services_fresh 반환값 이용 */
    CHECK(w);
    CHECK_EQ(core_expansion_barter_count(), 85);
    for (int id = 1; id <= 29; id++) { /* int id = 1부터 id <= 29 동안 반복함 */
        CoreBarterRecipe r;
        CHECK_EQ(core_expansion_barter_recipe(id, &r), CORE_OK);
        CHECK(r.benefit_bp > 0); /* r.benefit_bp > 0 조건이 참인지 검사함 */
        CHECK(r.pay_resource != 0 && r.get_resource != 0);
    }
    CoreWanderingMerchantView *m = &w->expansion->wandering; /* m: 초기값으로 &w->expansion->wandering 이용 */
    m->state = CORE_MERCHANT_TRADING;
    m->rank = 1;
    m->visit_id = 1; /* m의 방문 식별자(visit_id): 1 저장 */
    m->expires_tick = 432;
    m->offer_count = 1;
    m->recipe_ids[0] = 1; /* m->recipe_ids[0]: 1 저장 */
    m->remaining[0] = 2;
    int32_t reason = 0;
    int logs = expansion_bank_have(w, 6), mana = expansion_bank_have(w, 1); /* 원목(logs): 초기값으로 사용 가능한 자원 천분값 이용 */
    CHECK_EQ(core_expansion_merchant_trade(w, 1, 1, 1, &reason), CORE_OK);
    CHECK_EQ(expansion_bank_have(w, 6), logs - 30000);
    CHECK_EQ(expansion_bank_have(w, 1), mana + 2000); /* expansion_bank_have(w, 1)의 기대값 mana + 2000 일치 여부를 검사함 */
    uint64_t a, b;
    core_state_hash(w, &a);
    CHECK_EQ(core_expansion_merchant_trade(w, 1, 1, 1, &reason), CORE_IGNORED); /* core_expansion_merchant_trade(w, 1, 1, 1, &reason)의 기대값 코어 ignored(CORE_IGNORED) 일치 여부를 검사함 */
    core_state_hash(w, &b);
    CHECK_EQ(a, b);
    w->bank.amount[6] = 0; /* w->bank.amount[6]: 0 저장 */
    core_state_hash(w, &a);
    CHECK_EQ(core_expansion_merchant_trade(w, 1, 1, 2, &reason), CORE_ERR_REJECTED);
    core_state_hash(w, &b); /* 현재 월드의 의미 상태 해시를 계산함 */
    CHECK_EQ(a, b);
    CHECK_EQ(reason, CORE_DENY_NO_GOODS);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

void test_services_merchant_visit_and_save(void) { /* test_services_merchant_visit_and_save의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(17), *copy = NULL; /* 월드(w): 초기값으로 fx_services_fresh(17), *copy = NULL 이용 */
    CHECK(w);
    w->rank = 1;
    int arrived = 0; /* arrived: 초기값으로 0 이용 */
    int distances[25600];
    memcpy(distances, w->expansion->distance, sizeof(distances));
    for (int t = 0; t < 1800; t++) { /* int t = 0부터 t < 1800 동안 반복함 */
        w->clock.tick = t;
        expansion_merchant_tick(w);
        if (w->expansion->wandering.state == CORE_MERCHANT_TRADING) { /* w->expansion->wandering.state == CORE_MERCHANT_TRADING 조건에 따라 분기함 */
            arrived = t;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    CHECK_EQ(memcmp(distances, w->expansion->distance, sizeof(distances)), 0); /* memcmp(distances, w->expansion->distance, sizeof(dista…의 기대값 0 일치 여부를 검사함 */
    CHECK(arrived > 0);
    CoreWanderingMerchantView *m = &w->expansion->wandering;
    CHECK_EQ(m->offer_count, 3); /* m의 offer 개수(offer_count)의 기대값 3 일치 여부를 검사함 */
    CHECK_EQ(m->expires_tick, arrived + 432);
    int mana = 0;
    for (int k = 0; k < 3; k++) { /* int k = 0부터 k < 3 동안 반복함 */
        CoreBarterRecipe r;
        CHECK_EQ(core_expansion_barter_recipe(m->recipe_ids[k], &r), CORE_OK);
        mana += r.get_resource == 1; /* 마정석(mana): r.get_resource == 1 더함 */
    }
    CHECK_EQ(mana, 1);
    uint64_t a, b; /* a·b 저장 공간을 선언함 */
    int32_t line = 0;
    CHECK_EQ(core_validate(w), 0);
    CHECK_EQ(core_save(w, "services_merchant.sav"), CORE_OK); /* core_save(w, "services_merchant.sav")의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_load("services_merchant.sav", NULL, &copy, &line), CORE_OK);
    core_state_hash(w, &a);
    core_state_hash(copy, &b); /* 현재 월드의 의미 상태 해시를 계산함 */
    CHECK_EQ(a, b);
    core_destroy(copy);
    w->clock.tick = arrived + 431; /* w->clock.tick: arrived + 431 저장 */
    expansion_merchant_tick(w);
    CHECK_EQ(m->state, CORE_MERCHANT_TRADING);
    w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
    expansion_merchant_tick(w);
    CHECK_EQ(m->state, CORE_MERCHANT_LEAVING);
    for (int t = 0; t < 500 && m->state != CORE_MERCHANT_DORMANT; t++) { /* int t = 0부터 t < 500 && m->state != CORE_MERCHANT_DORMANT 동안 반복함 */
        w->clock.tick++;
        expansion_merchant_tick(w); /* 상인 처리를 틱 처리를 수행함 (expansion_merchant_tick) */
    }
    CHECK_EQ(m->state, CORE_MERCHANT_DORMANT);
    CHECK(m->next_target_tick - arrived >= 24 * 144 && m->next_target_tick - arrived <= 36 * 144); /* m->next_target_tick - arrived >= 24 * 144 && m->next_target_tick - arrived <= 36 * 144 조건이 참인지 검사함 */
    core_destroy(w);
    remove("services_merchant.sav");
    remove("services_merchant.sav.bak"); /* 지정 경로의 파일을 제거함 */
}
