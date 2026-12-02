/* forecast — 현행 기능별 회귀 사례 */
#include "fixtures/services.h"

void test_services_forecast_rng(void) { /* test_services_forecast_rng의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(9); /* 월드(w): 초기값으로 fx_services_fresh 반환값 이용 */
    CHECK(w);
    Building *b = entity_add_building(w, CORE_BLD_OBSERVATORY);
    CHECK(b); /* b 조건이 참인지 검사함 */
    b->state = CORE_BSTATE_ACTIVE;
    b->x = 20;
    b->y = 20; /* b의 세로좌표(y): 20 저장 */
    b->w = b->h = 3;
    b->door_x = 21;
    b->door_y = 23; /* b의 door 세로좌표(door_y): 23 저장 */
    b->hp = 760;
    Villager *v = w->villagers[0];
    CHECK_EQ(entity_link_worker(b, v, 4), CORE_OK); /* entity_link_worker(b, v, 4)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    v->stats.intellect = 5;
    v->state = CORE_VS_WORKING;
    v->target = b; /* v의 목표(target): 건물(b) 저장 */
    v->at_target = 1;
    v->inside_building = b->id;
    w->clock.tick = 54; /* w->clock.tick: 54 저장 */
    Rng before = w->rng;
    expansion_forecast_refresh(w, b);
    CHECK_EQ(w->rng.state, before.state); /* w->rng.state의 기대값 before의 상태(state) 일치 여부를 검사함 */
    CHECK_EQ(w->rng.inc, before.inc);
    CHECK(b->forecast_horizon >= 12 && b->forecast_horizon <= 48);
    CoreForecastView out; /* 출력값(out) 저장 공간을 선언함 */
    uint64_t a, c;
    core_state_hash(w, &a);
    for (int i = 0; i < 100; i++) /* int i = 0부터 i < 100 동안 반복함 */
        CHECK_EQ(core_expansion_forecast(w, b->id, &out), CORE_OK);
    core_state_hash(w, &c);
    CHECK_EQ(a, c); /* a의 기대값 c 일치 여부를 검사함 */
    CHECK_EQ(EXP_ANIMALS[28].swim_milli, 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
