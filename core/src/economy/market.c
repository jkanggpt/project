/*
 * market.c — 시장과 떠돌이 상인 (설명은 market.h)
 */
#include "market.h"

#include "world.h"

/* 기준 가격 (한 묶음 = 10개, 금화). 0 = 시장에서 다루지 않음 */
static const int32_t BASE_PRICE[CORE_RES_COUNT] = {0, 0, 8, 6, 9, 12};

/* 계절별 목표 가격 (기준의 %): 겨울에는 식량·목재가 귀해서 비쌉니다 */
static const int32_t SEASON_DEMAND[CORE_SEASON_COUNT][CORE_RES_COUNT] = {
    {0, 0, 100, 100, 100, 110}, /* 봄 */
    {0, 0, 90, 90, 100, 100},   /* 여름 */
    {0, 0, 110, 115, 100, 100}, /* 가을 */
    {0, 0, 140, 140, 110, 120}, /* 겨울 */
};

void market_init(Market *market) { /* 거래소 처리를 초기화함 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        market->price[i] = BASE_PRICE[i] * 100; /* market->price[i]: BASE_PRICE[i] * 100 저장 */
    }
    market->spread_pct = MARKET_SPREAD_PCT; /* market의 spread 백분율(spread_pct): 거래소 spread 백분율(MARKET_SPREAD_PCT) 저장 */
}

void merchant_init(Merchant *merchant) { /* 상인 처리를 초기화함 */
    merchant->days_left = 0; /* merchant의 일수 왼쪽(days_left): 0 저장 */
    merchant->next_visit_day = MERCHANT_FIRST_VISIT_DAY;
    merchant->deal_count = 0; /* merchant의 deal 개수(deal_count): 0 저장 */
}

int market_is_tradable(int32_t resource) { /* 거래소 is tradable 관련 처리를 수행함 */
    return resource >= 0 && resource < CORE_RES_COUNT && BASE_PRICE[resource] > 0; /* resource >= 0 && resource < CORE_RES_COUNT && BASE_PRICE[resource] > 0 반환 */
}

int32_t market_base_price(int32_t resource) { /* 거래소 기준값 가격 관련 처리를 수행함 */
    return market_is_tradable(resource) ? BASE_PRICE[resource] : 0; /* market_is_tradable(resource) ? BASE_PRICE[resource] : 0 반환 */
}

static int32_t clamp_price(int32_t resource, int32_t price) { /* 범위제한 가격 관련 처리를 수행함 */
    int32_t low = BASE_PRICE[resource] * MARKET_MIN_PCT; /* 하한(low): 초기값으로 BASE_PRICE[resource] * MARKET_MIN_PCT 이용 */
    int32_t high = BASE_PRICE[resource] * MARKET_MAX_PCT;
    return price < low ? low : (price > high ? high : price); /* price < low ? low : (price > high ? high : price) 반환 */
}

/* 가격(× 100) → 살 때 금화: 차이의 절반만큼 비싸게, 올림 */
static int32_t buy_from(const Market *market, int32_t price) { /* buy_from 함수의 처리 범위를 정의함 */
    int32_t gold = (price * (200 + market->spread_pct) / 200 + 99) / 100;
    return gold < 1 ? 1 : gold; /* gold < 1 ? 1 : gold 반환 */
}

/* 가격(× 100) → 팔 때 금화: 차이의 절반만큼 싸게, 내림. 사는 값보다 언제나 작게 */
static int32_t sell_from(const Market *market, int32_t price) { /* sell_from 함수의 처리 범위를 정의함 */
    int32_t gold = price * (200 - market->spread_pct) / 200 / 100;
    int32_t buy = buy_from(market, price); /* buy: 초기값으로 buy_from 반환값 이용 */
    if (gold >= buy) {
        gold = buy - 1; /* 금화(gold): buy - 1 저장 */
    }
    return gold < 0 ? 0 : gold; /* gold < 0 ? 0 : gold 반환 */
}

int32_t market_buy_price(const Market *market, int32_t resource) { /* 거래소 buy 가격 관련 처리를 수행함 */
    return market_is_tradable(resource) ? buy_from(market, market->price[resource]) : 0; /* market_is_tradable(resource) ? buy_from(market, market->price[resource]) … 반환 */
}

int32_t market_sell_price(const Market *market, int32_t resource) { /* 거래소 sell 가격 관련 처리를 수행함 */
    return market_is_tradable(resource) ? sell_from(market, market->price[resource]) : 0; /* market_is_tradable(resource) ? sell_from(market, market->price[resource])… 반환 */
}

int market_is_open(const World *world, int32_t *out_reason) { /* 거래소 is 열기 관련 처리를 수행함 */
    int has_market = 0; /* has 거래소(has_market): 초기값으로 0 이용 */
    int32_t i;
    for (i = 0; i < world->building_count; i++) {
        const Building *building = world->buildings[i]; /* 건물(building): 초기값으로 world->buildings[i] 이용 */
        if (building->type != CORE_BLD_MARKET || building->state != CORE_BSTATE_ACTIVE) {
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        has_market = 1;
        if (building->worker_count > 0) { /* building->worker_count > 0 조건에 따라 분기함 */
            *out_reason = CORE_DENY_NONE;
            return 1; /* 1 반환 */
        }
    }
    *out_reason = has_market ? CORE_DENY_NO_TRADER : CORE_DENY_NO_MARKET; /* 출력값 사유(out_reason): has_market ? CORE_DENY_NO_TRADER : CORE_DENY_NO_MARKET 저장 */
    return 0;
}

/* 남은 저장 자리 */
static int32_t free_room(const World *world, int32_t resource) { /* room 처리를 해제함 */
    return eco_bank_limit(&world->bank, resource) - world->bank.amount[resource]; /* eco_bank_limit(&world->bank, resource) - world->bank.amount[resource] 반환 */
}

int market_trade(World *world, int32_t resource, int32_t lots, int32_t *out_gold, int32_t *out_reason) { /* 거래소 거래 관련 처리를 수행함 */
    int32_t count = lots < 0 ? -lots : lots; /* 개수(count): 초기값으로 lots < 0 ? -lots : lots 이용 */
    int32_t price;
    int32_t gold = 0;
    int32_t i; /* i 저장 공간을 선언함 */

    *out_gold = 0;
    if (!market_is_open(world, out_reason)) {
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (!market_is_tradable(resource)) {
        *out_reason = CORE_DENY_NOT_TRADABLE; /* 출력값 사유(out_reason): 코어 deny not tradable(CORE_DENY_NOT_TRADABLE) 저장 */
        return CORE_ERR_REJECTED;
    }
    if (count < 1 || count > CORE_MARKET_MAX_LOTS) { /* count < 1 || count > CORE_MARKET_MAX_LOTS 조건에 따라 분기함 */
        *out_reason = CORE_DENY_BAD_AMOUNT;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    /* 먼저 가격을 한 묶음씩 움직여 보며 합계를 셉니다 (실제로 바꾸는 것은 전부 할 수 있을 때만) */
    price = world->market.price[resource];
    for (i = 0; i < count; i++) {
        if (lots > 0) { /* lots > 0 조건에 따라 분기함 */
            gold += buy_from(&world->market, price);
            price = clamp_price(resource, price + price * MARKET_IMPACT_PCT / 100);
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            gold += sell_from(&world->market, price);
            price = clamp_price(resource, price - price * MARKET_IMPACT_PCT / 100); /* 가격(price): clamp_price 반환값 저장 */
        }
    }
    if (lots > 0) { /* lots > 0 조건에 따라 분기함 */
        if (world->bank.amount[CORE_RES_GOLD] < gold) {
            *out_reason = CORE_DENY_NO_GOLD;
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        }
        if (free_room(world, resource) < count * CORE_MARKET_LOT) {
            *out_reason = CORE_DENY_STORAGE_FULL; /* 출력값 사유(out_reason): 코어 deny 저장고 전체(CORE_DENY_STORAGE_FULL) 저장 */
            return CORE_ERR_REJECTED;
        }
        (void)eco_change(&world->bank, &world->ledger, CORE_RES_GOLD, -gold, CORE_LEDGER_TRADE); /* eco_change 함수를 호출함 */
        (void)eco_change(&world->bank, &world->ledger, resource, count * CORE_MARKET_LOT, CORE_LEDGER_TRADE);
        *out_gold = -gold;
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        if (world->bank.amount[resource] < count * CORE_MARKET_LOT) {
            *out_reason = CORE_DENY_NO_GOODS;
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        }
        (void)eco_change(&world->bank, &world->ledger, resource, -count * CORE_MARKET_LOT, CORE_LEDGER_TRADE);
        (void)eco_change(&world->bank, &world->ledger, CORE_RES_GOLD, gold, CORE_LEDGER_TRADE); /* eco_change 함수를 호출함 */
        *out_gold = gold;
    }
    world->market.price[resource] = price; /* world->market.price[resource]: 가격(price) 저장 */
    *out_reason = CORE_DENY_NONE;
    return CORE_OK; /* 성공 코드를 반환함 */
}

/* ---- 떠돌이 상인 ------------------------------------------------------ */

static void add_deal(Merchant *merchant, int32_t give_resource, int32_t give_amount, int32_t get_resource, /* deal 처리를 추가함 */
                     int32_t get_amount) {
    MerchantDeal *deal; /* deal 저장 공간을 선언함 */
    if (merchant->deal_count >= CORE_MERCHANT_MAX_DEALS || give_amount <= 0 || get_amount <= 0) {
        return; /* 현재 함수 처리를 끝냄 */
    }
    deal = &merchant->deals[merchant->deal_count++];
    deal->give_resource = give_resource; /* deal의 give 자원(give_resource): give 자원(give_resource) 저장 */
    deal->give_amount = give_amount;
    deal->get_resource = get_resource;
    deal->get_amount = get_amount; /* deal의 조회 수량(get_amount): 조회 수량(get_amount) 저장 */
    deal->taken = 0;
}

/* 상인의 제안: 마정석 사기, 물건 팔기(시장보다 비싸게), 물건 사기(시장보다 싸게), 가끔 약초 ↔ 마정석 */
static void make_deals(World *world) { /* deals 처리를 생성함 */
    static const int32_t SELLABLE[3] = {CORE_RES_WOOD, CORE_RES_STONE, CORE_RES_HERBS};
    static const int32_t OFFERED[3] = {CORE_RES_FOOD, CORE_RES_WOOD, CORE_RES_STONE}; /* OFFERED[3]: 배열·구조체 초기 항목을 지정함 */
    Merchant *merchant = &world->merchant;
    Rng *rng = &world->rng;
    int32_t season = clock_season(&world->clock); /* 계절(season): 초기값으로 clock_season 반환값 이용 */
    int32_t mana = rng_range(rng, 3, 6);
    int32_t resource;
    int32_t lots; /* lots 저장 공간을 선언함 */

    merchant->deal_count = 0;
    add_deal(merchant, CORE_RES_GOLD, mana * rng_range(rng, 20, 28), CORE_RES_MANA, mana);

    resource = SELLABLE[rng_range(rng, 0, 2)]; /* 자원(resource): SELLABLE[rng_range(rng, 0, 2)] 저장 */
    lots = rng_range(rng, 2, 4);
    add_deal(merchant, resource, lots * CORE_MARKET_LOT, CORE_RES_GOLD,
             lots * market_sell_price(&world->market, resource) * 130 / 100 + 1); /* add_deal 호출의 후속 인자를 지정함: lots * market_sell_price(&world->market, resource) * 130 / 100 + 1) */

    resource = (season == CORE_SEASON_AUTUMN || season == CORE_SEASON_WINTER) ? CORE_RES_FOOD
                                                                              : OFFERED[rng_range(rng, 0, 2)];
    lots = rng_range(rng, 2, 5); /* lots: 양끝을 포함한 범위 난수 저장 */
    add_deal(merchant, CORE_RES_GOLD, lots * market_buy_price(&world->market, resource) * 80 / 100 + 1,
             resource, lots * CORE_MARKET_LOT);

    if (rng_chance_permille(rng, 500)) { /* rng_chance_permille(rng, 500) 조건에 따라 분기함 */
        add_deal(merchant, CORE_RES_HERBS, rng_range(rng, 15, 25), CORE_RES_MANA, rng_range(rng, 2, 3)); /* deal 처리를 추가함 (add_deal) */
    }
}

int merchant_accept(World *world, int32_t index, int32_t *out_reason) { /* 상인 accept 관련 처리를 수행함 */
    Merchant *merchant = &world->merchant;
    MerchantDeal *deal;
    if (merchant->days_left <= 0) { /* merchant->days_left <= 0 조건에 따라 분기함 */
        *out_reason = CORE_DENY_NO_MERCHANT;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (index < 0 || index >= merchant->deal_count) {
        *out_reason = CORE_DENY_BAD_AMOUNT; /* 출력값 사유(out_reason): 코어 deny bad 수량(CORE_DENY_BAD_AMOUNT) 저장 */
        return CORE_ERR_REJECTED;
    }
    deal = &merchant->deals[index]; /* deal: &merchant->deals[index] 저장 */
    if (deal->taken) {
        *out_reason = CORE_DENY_DEAL_TAKEN;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (world->bank.amount[deal->give_resource] < deal->give_amount) {
        *out_reason = deal->give_resource == CORE_RES_GOLD ? CORE_DENY_NO_GOLD : CORE_DENY_NO_GOODS; /* 출력값 사유(out_reason): deal->give_resource == CORE_RES_GOLD ? CORE_DENY_NO_GOLD : CORE_DENY_NO_G… 저장 */
        return CORE_ERR_REJECTED;
    }
    if (free_room(world, deal->get_resource) < deal->get_amount) { /* free_room(world, deal->get_resource) < deal->get_amount 조건에 따라 분기함 */
        *out_reason = CORE_DENY_STORAGE_FULL;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    (void)eco_change(&world->bank, &world->ledger, deal->give_resource, -deal->give_amount,
                     CORE_LEDGER_TRADE); /* eco_change 호출의 후속 인자를 지정함: CORE_LEDGER_TRADE) */
    (void)eco_change(&world->bank, &world->ledger, deal->get_resource, deal->get_amount, CORE_LEDGER_TRADE);
    deal->taken = 1;
    *out_reason = CORE_DENY_NONE; /* 출력값 사유(out_reason): 코어 deny none(CORE_DENY_NONE) 저장 */
    return CORE_OK;
}

void market_daily(World *world) { /* 거래소 처리를 하루 처리를 수행함 */
    Merchant *merchant = &world->merchant;
    int32_t season = clock_season(&world->clock);
    int32_t day = clock_day(&world->clock); /* 일자(day): 초기값으로 clock_day 반환값 이용 */
    int32_t i;
    for (i = 0; i < CORE_RES_COUNT; i++) {
        int32_t target; /* 목표(target) 저장 공간을 선언함 */
        int32_t price = world->market.price[i];
        if (!market_is_tradable(i)) {
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        target = BASE_PRICE[i] * SEASON_DEMAND[season][i];
        price += (target - price) * MARKET_RECOVER_PCT / 100; /* 가격(price): (target - price) * MARKET_RECOVER_PCT / 100 더함 */
        price += price * rng_range(&world->rng, -3, 3) / 100; /* 날마다 조금씩 흔들림 */
        world->market.price[i] = clamp_price(i, price);
    }
    if (merchant->days_left > 0) { /* merchant->days_left > 0 조건에 따라 분기함 */
        merchant->days_left--;
        if (merchant->days_left == 0) {
            merchant->deal_count = 0; /* merchant의 deal 개수(deal_count): 0 저장 */
            events_push_count(&world->events, CORE_EVT_MERCHANT_LEFT, 0);
        }
    } else if (day >= merchant->next_visit_day) { /* 앞 조건이 아니면 day >= merchant->next_visit_day 조건에 따라 분기함 */
        make_deals(world);
        merchant->days_left = MERCHANT_STAY_DAYS;
        merchant->next_visit_day = day + rng_range(&world->rng, MERCHANT_MIN_GAP, MERCHANT_MAX_GAP); /* merchant의 다음값 방문 일(next_visit_day): day + rng_range(&world->rng, MERCHANT_MIN_GAP, MERCHANT_MAX_GAP) 저장 */
        events_push_pair(&world->events, CORE_EVT_MERCHANT_ARRIVED, MERCHANT_STAY_DAYS, merchant->deal_count); /* 사건목록 push pair 처리에 events_push_pair 함수를 이용함 */
    }
}
