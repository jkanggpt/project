#ifndef CASTLE_TEST_FIXTURE_LABOR_H
#define CASTLE_TEST_FIXTURE_LABOR_H
/* labor.h — 현재 통합 테스트의 공통 준비 조건 */
#include "expansion.h"
#include "population.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h>

static inline World *fx_labor_world121(void) { /* fx_labor_world121 함수의 처리 범위를 정의함 */
    CoreNewGameParams p = {0};
    World *w = NULL;
    strcpy(p.castle_name, u8"개정 시험"); /* 널 문자를 포함해 문자열을 복사함 */
    p.seed = 42;
    p.ruleset = 1;
    p.difficulty = 1; /* p의 난이도(difficulty): 1 저장 */
    if (core_create(&p, NULL, &w) != CORE_OK)
        test_fail(__FILE__, __LINE__, "labor world");
    return w; /* 월드(w) 반환 */
}

static inline Building *fx_labor_building121(World *w, int type, int x, int y) { /* fx_labor_building121 함수의 처리 범위를 정의함 */
    Building *b = entity_add_building(w, type); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
    const ExpansionBuildingSpec *s = expansion_spec(type);
    if (!b)
        return NULL; /* 널 포인터 반환 */
    b->x = x;
    b->y = y;
    b->w = s->w; /* b의 월드(w): s의 월드(w) 저장 */
    b->h = s->h;
    b->door_x = x + b->w / 2;
    b->door_y = y + b->h; /* b의 door 세로좌표(door_y): y + b->h 저장 */
    b->hp = s->hp;
    b->state = CORE_BSTATE_ACTIVE;
    b->completed_day = 1; /* b의 completed 일(completed_day): 1 저장 */
    b->auto_assign = 0;
    return b; /* 건물(b) 반환 */
}

static inline void fx_labor_present121(Villager *v, Building *b) { /* fx_labor_present121 함수의 처리 범위를 정의함 */
    v->target = b; /* v의 목표(target): 건물(b) 저장 */
    v->state = CORE_VS_WORKING;
    v->at_target = 1;
    v->incoming = 0; /* v의 합류대기(incoming): 0 저장 */
    v->target_x = b->door_x;
    v->target_y = b->door_y;
    v->loc_x = b->door_x; /* v의 loc 가로좌표(loc_x): b의 door 가로좌표(door_x) 저장 */
    v->loc_y = b->door_y;
    v->current_x_milli = b->door_x * 1000 + 500;
    v->current_y_milli = b->door_y * 1000 + 500; /* v의 현재 세로좌표 천분단위(current_y_milli): b->door_y * 1000 + 500 저장 */
}
#endif
