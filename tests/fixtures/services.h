#ifndef CASTLE_TEST_FIXTURE_SERVICES_H
#define CASTLE_TEST_FIXTURE_SERVICES_H
/* services.h — 현재 통합 테스트의 공통 준비 조건 */
#include "expansion.h"
#include "population.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h>
/* 수작업 배치 시나리오의 기준점은 (96,96)입니다. 지도는 현재160규칙으로 생성합니다. */

static inline World *fx_services_fresh(int seed) { /* fx_services_fresh 함수의 처리 범위를 정의함 */
    CoreNewGameParams p = {0};
    World *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
    strcpy(p.castle_name, u8"시설 검사");
    p.ruleset = 1;
    p.seed = seed; /* p의 시드(seed): 시드(seed) 저장 */
    if (core_create(&p, NULL, &w) != CORE_OK)
        return NULL;
    return w; /* 월드(w) 반환 */
}

static inline Building *fx_services_facility(World *w, int type, int x, int y) { /* fx_services_facility 함수의 처리 범위를 정의함 */
    Building *b = entity_add_building(w, type); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
    if (!b)
        return NULL;
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    b->x = x;
    b->y = y;
    b->w = s->w; /* b의 월드(w): s의 월드(w) 저장 */
    b->h = s->h;
    b->hp = s->hp;
    b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    b->door_x = x + s->w / 2;
    b->door_y = y + s->h;
    b->auto_assign = 0; /* b의 auto 배치(auto_assign): 0 저장 */
    return b;
}
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
