/*
 * economy.h — 자원 은행 (금화, 마정석, 식량, 목재, 석재, 약초)
 *
 * 금화와 마정석은 화폐라서 저장 한도가 없습니다.
 * 식량·목재·석재·약초는 물건이라 성채와 창고가 정하는 저장 한도(capacity)를 넘지 못합니다.
 * 모든 자원 변화는 eco_change 를 거쳐 장부(Ledger)에 항목별로 적힙니다. 시장과 상인은 market.c.
 */
#ifndef CASTLE_ECONOMY_H
#define CASTLE_ECONOMY_H

#include <stdint.h> /* stdint.h의 선언을 이용함 */

#include "castle_core.h"

extern const int32_t ECO_START_RESOURCES[CORE_RES_COUNT];
#define ECO_START_POPULATION 4 /* eco 시작 개체수(ECO_START_POPULATION) 상수를 4로 정의함 */

#define ECO_MAX_AMOUNT 1000000000 /* 금화·마정석의 상한 (int32 넘침 방지) */

typedef struct ResourceBank {
    int32_t amount[CORE_RES_COUNT];
    int32_t capacity; /* 물건 하나당 저장 한도 */
    int32_t individual_limits, limits[CORE_RES_COUNT];
} ResourceBank;

/* 장부 항목은 공개 헤더의 CoreLedgerCategory (C 그래픽 프런트엔드 툴팁도 같은 번호를 씀) */

/* 하루치 장부 두 장: 오늘 쌓는 것과 어제 끝난 것 */
typedef struct Ledger { /* Ledger 구조체의 멤버 구성을 정의함 */
    int32_t today[CORE_RES_COUNT][CORE_LEDGER_COUNT];
    int32_t yesterday[CORE_RES_COUNT][CORE_LEDGER_COUNT];
} Ledger; /* Ledger 식의 인자·연산을 이어 구성함 */

/* 난이도별 시작 자원으로 채웁니다. */
void eco_bank_init(ResourceBank *bank, int32_t difficulty); /* eco_bank_init 함수의 인자·반환형을 선언함 */
/* 저장 한도가 적용되는 자원이면 1 */
int eco_is_stored_good(int32_t resource); /* eco_is_stored_good 함수의 인자·반환형을 선언함 */
/* 이 자원이 가질 수 있는 최댓값 */
int32_t eco_bank_limit(const ResourceBank *bank, int32_t resource); /* eco_bank_limit 함수의 인자·반환형을 선언함 */
/* amount 만큼 더하고(음수면 뺌), 한도와 0 사이로 자릅니다. 실제로 바뀐 양을 돌려줍니다. */
int32_t eco_bank_add(ResourceBank *bank, int32_t resource, int32_t amount); /* eco_bank_add 함수의 인자·반환형을 선언함 */
int eco_bank_can_afford(const ResourceBank *bank, const int32_t cost[CORE_RES_COUNT]); /* eco_bank_can_afford 함수의 인자·반환형을 선언함 */
/* 모두 낼 수 있을 때만 빼고 1, 아니면 아무것도 바꾸지 않고 0 */
int eco_bank_spend(ResourceBank *bank, const int32_t cost[CORE_RES_COUNT]); /* eco_bank_spend 함수의 인자·반환형을 선언함 */

/* 은행에 amount 를 더하고(음수면 뺌) 실제 바뀐 양을 장부의 category 에 적습니다 */
int32_t eco_change(ResourceBank *bank, Ledger *ledger, int32_t resource, int32_t amount, int32_t category); /* eco_change 함수의 인자·반환형을 선언함 */
/* 비용 전체를 냅니다 (모두 낼 수 있을 때만). 장부의 category 에 적습니다 */
int eco_pay(ResourceBank *bank, Ledger *ledger, const int32_t cost[CORE_RES_COUNT], int32_t category); /* eco_pay 함수의 인자·반환형을 선언함 */
/* 하루가 끝나면 오늘 장부를 어제로 옮기고 오늘을 비웁니다 */
void eco_roll_ledger(Ledger *ledger); /* eco_roll_ledger 함수의 인자·반환형을 선언함 */
/* 어제 하루의 순변화 */
int32_t eco_ledger_net(const Ledger *ledger, int32_t resource); /* eco_ledger_net 함수의 인자·반환형을 선언함 */
/* 저장 한도를 바꾸고, 넘친 물건은 버립니다 (장부: 기타) */
void eco_set_capacity(ResourceBank *bank, Ledger *ledger, int32_t capacity); /* eco_set_capacity 함수의 인자·반환형을 선언함 */

#endif
