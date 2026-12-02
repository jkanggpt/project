/*
 * economy.c — 자원 은행 (설명은 economy.h)
 */
#include "economy.h"

/* 처음 저장 한도 (성채의 storage 값이 곧 덮어씁니다) */
#define ECO_KEEP_CAPACITY 250

#include <string.h>

#include "difficulty.h" /* difficulty.h의 선언을 이용함 */

const int32_t ECO_START_RESOURCES[CORE_RES_COUNT] = {160, 5, 125, 0, 12, 5, 65, 0, 0, 0, 0, 0, 0, 0, 0};

void eco_bank_init(ResourceBank *bank, int32_t difficulty) { /* eco 자원창고 처리를 초기화함 */
    int32_t i; /* i 저장 공간을 선언함 */
    memset(bank, 0, sizeof(*bank));
    (void)difficulty;
    bank->capacity = ECO_KEEP_CAPACITY; /* bank의 용량(capacity): eco 영주관 용량(ECO_KEEP_CAPACITY) 저장 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        bank->amount[i] = ECO_START_RESOURCES[i]; /* bank->amount[i]: ECO_START_RESOURCES[i] 저장 */
    }
}

int eco_is_stored_good(int32_t resource) { /* eco_is_stored_good 함수의 처리 범위를 정의함 */
    return resource == CORE_RES_FOOD || resource == CORE_RES_WOOD || resource == CORE_RES_STONE ||
           resource == CORE_RES_HERBS; /* eco_is_stored_good 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}

int32_t eco_bank_limit(const ResourceBank *bank, int32_t resource) { /* eco 자원창고 한도 관련 처리를 수행함 */
    if (bank->individual_limits && resource >= 0 && resource < CORE_RES_COUNT) /* bank->individual_limits && resource >= 0 && resource < CORE_RES_COUNT 조건에 따라 분기함 */
        return bank->limits[resource];
    return eco_is_stored_good(resource) ? bank->capacity : ECO_MAX_AMOUNT; /* eco_is_stored_good(resource) ? bank->capacity : ECO_MAX_AMOUNT 반환 */
}

int32_t eco_bank_add(ResourceBank *bank, int32_t resource, int32_t amount) { /* eco 자원창고 처리를 추가함 */
    int64_t before; /* 이전(before) 저장 공간을 선언함 */
    int64_t after;
    int32_t limit;

    if (resource < 0 || resource >= CORE_RES_COUNT) { /* resource < 0 || resource >= CORE_RES_COUNT 조건에 따라 분기함 */
        return 0;
    }
    limit = eco_bank_limit(bank, resource); /* 한도(limit): 해당 자원의 저장 상한 저장 */
    before = bank->amount[resource];
    after = before + amount; /* int64 로 계산해서 넘침을 막습니다 */
    if (after < 0) {
        after = 0; /* 이후(after): 0 저장 */
    }
    if (after > limit) {
        if (!bank->individual_limits) /* bank의 individual 한도(individual_limits) 값이 비어 있는지 확인함 */
            after = limit;
        else if (amount > 0)
            after = before > limit ? before : limit; /* 이후(after): before > limit ? before : limit 저장 */
    }
    bank->amount[resource] = (int32_t)after;
    return (int32_t)(after - before); /* (int32_t)(after - before) 반환 */
}

int eco_bank_can_afford(const ResourceBank *bank, const int32_t cost[CORE_RES_COUNT]) { /* eco 자원창고 can afford 관련 처리를 수행함 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        if (cost[i] > 0 && bank->amount[i] < cost[i]) {
            return 0; /* 0 반환 */
        }
    }
    return 1; /* 1 반환 */
}

int eco_bank_spend(ResourceBank *bank, const int32_t cost[CORE_RES_COUNT]) { /* eco 자원창고 spend 관련 처리를 수행함 */
    int32_t i; /* i 저장 공간을 선언함 */
    if (!eco_bank_can_afford(bank, cost)) {
        return 0; /* 0 반환 */
    }
    for (i = 0; i < CORE_RES_COUNT; i++) {
        if (cost[i] > 0) { /* cost[i] > 0 조건에 따라 분기함 */
            bank->amount[i] -= cost[i]; /* bank->amount[i]: cost[i] 뺌 */
        }
    }
    return 1; /* 1 반환 */
}

int32_t eco_change(ResourceBank *bank, Ledger *ledger, int32_t resource, int32_t amount, int32_t category) { /* eco_change 함수의 처리 범위를 정의함 */
    int32_t changed = eco_bank_add(bank, resource, amount); /* 변경여부(changed): 초기값으로 eco_bank_add 반환값 이용 */
    if (ledger != NULL && resource >= 0 && resource < CORE_RES_COUNT && category >= 0 &&
        category < CORE_LEDGER_COUNT) {
        ledger->today[resource][category] += changed; /* ledger->today[resource][category]: 변경여부(changed) 더함 */
    }
    return changed; /* 변경여부(changed) 반환 */
}

int eco_pay(ResourceBank *bank, Ledger *ledger, const int32_t cost[CORE_RES_COUNT], int32_t category) { /* eco_pay 함수의 처리 범위를 정의함 */
    int32_t i; /* i 저장 공간을 선언함 */
    if (!eco_bank_can_afford(bank, cost)) {
        return 0; /* 0 반환 */
    }
    for (i = 0; i < CORE_RES_COUNT; i++) {
        if (cost[i] > 0) { /* cost[i] > 0 조건에 따라 분기함 */
            (void)eco_change(bank, ledger, i, -cost[i], category); /* eco_change 함수를 호출함 */
        }
    }
    return 1; /* 1 반환 */
}

void eco_roll_ledger(Ledger *ledger) { /* eco roll 장부 관련 처리를 수행함 */
    memcpy(ledger->yesterday, ledger->today, sizeof(ledger->today)); /* ledger의 today 내용을 ledger의 yesterday로 복사함 */
    memset(ledger->today, 0, sizeof(ledger->today));
}

int32_t eco_ledger_net(const Ledger *ledger, int32_t resource) { /* eco 장부 그물 관련 처리를 수행함 */
    int32_t total = 0;
    int32_t category;
    if (resource < 0 || resource >= CORE_RES_COUNT) { /* resource < 0 || resource >= CORE_RES_COUNT 조건에 따라 분기함 */
        return 0;
    }
    for (category = 0; category < CORE_LEDGER_COUNT; category++) { /* category = 0부터 category < CORE_LEDGER_COUNT 동안 반복함 */
        total += ledger->yesterday[resource][category];
    }
    return total; /* 합계(total) 반환 */
}

void eco_set_capacity(ResourceBank *bank, Ledger *ledger, int32_t capacity) { /* eco 설정 용량 관련 처리를 수행함 */
    int32_t i; /* i 저장 공간을 선언함 */
    bank->capacity = capacity > 0 ? capacity : 1;
    for (i = 0; i < CORE_RES_COUNT; i++) {
        if (eco_is_stored_good(i) && bank->amount[i] > bank->capacity) { /* eco_is_stored_good(i) && bank->amount[i] > bank->capacity 조건에 따라 분기함 */
            (void)eco_change(bank, ledger, i, bank->capacity - bank->amount[i], CORE_LEDGER_OTHER); /* eco_change 함수를 호출함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
