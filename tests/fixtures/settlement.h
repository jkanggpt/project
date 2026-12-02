#ifndef CASTLE_TEST_FIXTURE_SETTLEMENT_H
#define CASTLE_TEST_FIXTURE_SETTLEMENT_H
/* settlement.h — 현재 통합 테스트의 공통 준비 조건 */
#include "expansion.h"
#include "population.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdio.h>
#include <string.h> /* string.h의 선언을 이용함 */

static inline World *fx_settlement_make_world(void) { /* settlement 생성 월드 관련 처리를 수행함 */
    CoreNewGameParams p = {0};
    World *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
    strcpy(p.castle_name, u8"정착지 시험");
    p.seed = 42;
    p.difficulty = 1; /* p의 난이도(difficulty): 1 저장 */
    p.ruleset = 1;
    if (test_create_settlement(&p, &w) != CORE_OK)
        test_fail(__FILE__, __LINE__, "settlement world"); /* test_fail 함수를 호출함 */
    return w;
}

static inline void fx_settlement_add_people(World *w, int count) { /* settlement 추가 주민들 관련 처리를 수행함 */
    for (int i = 0; i < count; i++) {
        Villager *v = population_create(w, w->keep_x, w->keep_y + 4);
        if (!v) /* 주민(v) 중 0 또는 널인 값이 있는지 확인함 */
            test_fail(__FILE__, __LINE__, "settlement population"); /* test_fail 함수를 호출함 */
    }
}

static inline Building *fx_settlement_add_building(World *w, int type, int x, int y) { /* settlement 추가 건물 관련 처리를 수행함 */
    Building *b = entity_add_building(w, type);
    const ExpansionBuildingSpec *spec = expansion_spec(type);
    if (!b) { /* 건물(b) 중 0 또는 널인 값이 있는지 확인함 */
        test_fail(__FILE__, __LINE__, "settlement building");
        return NULL; /* 널 포인터 반환 */
    }
    b->x = x;
    b->y = y; /* b의 세로좌표(y): 세로좌표(y) 저장 */
    b->w = spec->w;
    b->h = spec->h;
    b->door_x = x + b->w / 2; /* b의 door 가로좌표(door_x): x + b->w / 2 저장 */
    b->door_y = y + b->h;
    b->state = CORE_BSTATE_ACTIVE;
    b->hp = spec->hp; /* b의 체력(hp): spec의 체력(hp) 저장 */
    return b;
}
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
