/* expansion_services_trade.c — 방문당 고정 제안과 비금화 원자적 물물교환 */
#include "expansion.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
static const int BUY[15] = {0, 45, 2, 8, 6, 6, 5, 5, 11, 9, 7, 22, 30, 60, 12};
static const int SELL[15] = {0, 25, 1, 4, 3, 3, 2, 2, 5, 4, 3, 12, 18, 40, 6};
/* 등급, 지불 자원/수량, 수령 자원/수량, 제한, 가중치 */
static const int RECIPES[][7] = {
    {1, 6, 30, 1, 2, 2, 12},   {1, 5, 12, 1, 1, 3, 12},   {1, 2, 50, 1, 2, 2, 12},  {1, 4, 22, 1, 2, 2, 12},
    {1, 7, 24, 1, 2, 2, 12},   {2, 14, 18, 1, 3, 2, 10},  {2, 3, 18, 1, 2, 2, 10},  {2, 8, 14, 1, 2, 2, 10}, /* SELL의 순서에 맞춰 {1, 7, 24, 1, 2, 2, 12}, {2, 14, 18, 1, 3, 2, 10}, {2, 3, 18, 1, 2, 2, 10}, {2, 8, 1… 초기 데이터를 배치함 */
    {3, 9, 18, 1, 2, 3, 10},   {3, 10, 20, 1, 2, 2, 10},  {3, 11, 4, 1, 2, 2, 10},  {4, 12, 4, 1, 2, 2, 8},
    {5, 13, 2, 1, 2, 2, 8},    {1, 6, 20, 2, 45, 3, 12},  {1, 2, 40, 3, 12, 3, 12}, {1, 5, 10, 14, 7, 3, 12},
    {1, 7, 16, 8, 11, 3, 12},  {2, 4, 25, 9, 13, 2, 10},  {3, 3, 20, 10, 18, 2, 9}, {3, 14, 12, 5, 13, 3, 9}, /* SELL의 순서에 맞춰 {1, 7, 16, 8, 11, 3, 12}, {2, 4, 25, 9, 13, 2, 10}, {3, 3, 20, 10, 18, 2, 9}, {3, 14… 초기 데이터를 배치함 */
    {4, 10, 14, 11, 4, 2, 8},  {1, 6, 14, 4, 12, 3, 12},  {1, 5, 8, 2, 25, 3, 12},  {1, 4, 18, 6, 18, 3, 12},
    {2, 7, 20, 10, 10, 2, 10}, {2, 2, 36, 14, 8, 3, 10},  {3, 9, 15, 8, 12, 2, 9},  {4, 11, 6, 12, 4, 2, 8},
    {5, 12, 5, 13, 3, 2, 8},   {1, 6, 18, 4, 19, 2, 11},  {1, 4, 18, 6, 25, 2, 11}, {1, 2, 30, 6, 15, 3, 11}, /* SELL의 순서에 맞춰 {5, 12, 5, 13, 3, 2, 8}, {1, 6, 18, 4, 19, 2, 11}, {1, 4, 18, 6, 25, 2, 11}, {1, 2, … 초기 데이터를 배치함 */
    {1, 6, 20, 5, 19, 2, 11},  {1, 5, 12, 2, 45, 2, 11},  {1, 7, 20, 4, 20, 2, 11}, {1, 4, 12, 7, 17, 3, 11},
    {1, 6, 24, 7, 28, 2, 11},  {1, 7, 24, 6, 28, 2, 11},  {1, 2, 36, 5, 15, 2, 11}, {1, 6, 24, 14, 12, 2, 11},
    {1, 14, 9, 2, 65, 2, 11},  {1, 5, 14, 3, 13, 2, 11},  {1, 4, 16, 8, 11, 2, 11}, {2, 3, 12, 8, 11, 2, 10}, /* SELL의 순서에 맞춰 {1, 14, 9, 2, 65, 2, 11}, {1, 5, 14, 3, 13, 2, 11}, {1, 4, 16, 8, 11, 2, 11}, {2, 3,… 초기 데이터를 배치함 */
    {2, 8, 10, 3, 17, 2, 10},  {2, 4, 20, 9, 16, 2, 10},  {2, 9, 10, 4, 18, 2, 10}, {2, 7, 22, 8, 12, 2, 10},
    {2, 14, 12, 9, 19, 2, 10}, {2, 9, 14, 14, 13, 2, 10}, {2, 5, 18, 8, 12, 2, 10}, {2, 8, 11, 5, 23, 2, 10},
    {2, 3, 14, 9, 15, 2, 10},  {2, 2, 60, 10, 20, 2, 10}, {2, 6, 30, 9, 19, 2, 10}, {3, 9, 16, 10, 23, 2, 9}, /* SELL의 순서에 맞춰 {2, 3, 14, 9, 15, 2, 10}, {2, 2, 60, 10, 20, 2, 10}, {2, 6, 30, 9, 19, 2, 10}, {3, 9… 초기 데이터를 배치함 */
    {3, 10, 20, 9, 18, 2, 9},  {3, 9, 12, 11, 6, 2, 9},   {3, 10, 16, 11, 6, 2, 9}, {3, 3, 16, 11, 7, 2, 9},
    {3, 11, 4, 3, 13, 2, 9},   {3, 14, 15, 11, 10, 1, 9}, {3, 4, 30, 9, 24, 2, 9},  {3, 2, 80, 8, 17, 2, 9},
    {3, 5, 20, 10, 21, 2, 9},  {3, 8, 15, 10, 26, 2, 9},  {3, 7, 30, 9, 20, 2, 9},  {4, 12, 3, 13, 2, 1, 8}, /* SELL의 순서에 맞춰 {3, 5, 20, 10, 21, 2, 9}, {3, 8, 15, 10, 26, 2, 9}, {3, 7, 30, 9, 20, 2, 9}, {4, 12,… 초기 데이터를 배치함 */
    {4, 12, 4, 11, 7, 2, 8},   {4, 11, 6, 12, 5, 2, 8},   {4, 13, 1, 11, 4, 2, 8},  {4, 11, 7, 13, 3, 1, 8},
    {4, 10, 25, 12, 7, 2, 8},  {4, 12, 3, 8, 10, 2, 8},   {4, 8, 20, 11, 12, 1, 8}, {4, 14, 20, 12, 9, 2, 8},
    {4, 3, 23, 12, 7, 2, 8},   {5, 13, 3, 11, 10, 2, 7},  {5, 13, 2, 12, 5, 2, 7},  {5, 12, 8, 13, 5, 1, 7}, /* SELL의 순서에 맞춰 {4, 3, 23, 12, 7, 2, 8}, {5, 13, 3, 11, 10, 2, 7}, {5, 13, 2, 12, 5, 2, 7}, {5, 12, … 초기 데이터를 배치함 */
    {5, 11, 10, 12, 9, 2, 7},  {5, 13, 2, 5, 25, 2, 7},   {5, 10, 28, 13, 4, 1, 7}, {5, 14, 25, 13, 6, 1, 7},
    {5, 8, 18, 13, 4, 1, 7}};
_Static_assert(sizeof(RECIPES) / sizeof(RECIPES[0]) == CORE_BARTER_RECIPE_COUNT, "barter recipe count"); /* _Static_assert 함수를 호출함 */
CORE_API int32_t core_expansion_barter_count(void) { return (int)(sizeof(RECIPES) / sizeof(RECIPES[0])); } /* core_expansion_barter_count: (int)(sizeof(RECIPES) / sizeof(RECIPES[0])) 반환 */
CORE_API int32_t core_expansion_barter_recipe(int32_t id, CoreBarterRecipe *out) { /* 물물교환 recipe 관련 처리를 수행함 */
    if (!out) /* 출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (id < 1 || id > core_expansion_barter_count())
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    const int *r = RECIPES[id - 1];
    *out = (CoreBarterRecipe){0};
    out->id = id; /* out의 식별자(id): 식별자(id) 저장 */
    out->rank = r[0];
    out->pay_resource = r[1];
    out->pay_count = r[2]; /* out의 pay 개수(pay_count): r[2] 저장 */
    out->get_resource = r[3];
    out->get_count = r[4];
    out->max_uses = r[5]; /* out의 최댓값 uses(max_uses): r[5] 저장 */
    out->weight = r[6];
    out->benefit_bp = (r[4] * BUY[r[3]] - r[2] * SELL[r[1]]) * 10000 / (r[2] * SELL[r[1]]);
    /* id 는 1~85 이므로 번호는 항상 두 자리입니다. % 100 은 컴파일러에게 그 범위를 알려 잘림 경고를 없앱니다.
     */
    (void)snprintf(out->code, sizeof(out->code), "%c%02u", id <= 13 ? 'M' : 'U',
                   (unsigned)(id <= 13 ? id : id - 13) % 100u);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_merchant_view(const CoreWorld *w, CoreWanderingMerchantView *out) { /* 상인 조회정보 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    *out = w->expansion->wandering;
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int offer_cycle(const CoreWanderingMerchantView *m, int slot, const CoreBarterRecipe *candidate) { /* offer_cycle 함수의 처리 범위를 정의함 */
    unsigned char edges[CORE_RES_COUNT][CORE_RES_COUNT] = {{0}}; /* unsigned char edges[CORE_RES_COUNT][CORE_RES_COUNT]: 배열·구조체 초기 항목을 지정함 */
    for (int k = 0; k < slot; k++)
        if (m->recipe_ids[k] > 13) {
            CoreBarterRecipe r; /* r 저장 공간을 선언함 */
            core_expansion_barter_recipe(m->recipe_ids[k], &r);
            edges[r.pay_resource][r.get_resource] = 1; /* edges[r.pay_resource][r.get_resource]: 1 저장 */
        }
    for (int k = 0; k < CORE_RES_COUNT; k++)
        for (int i = 0; i < CORE_RES_COUNT; i++) /* int i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
            for (int j = 0; j < CORE_RES_COUNT; j++)
                edges[i][j] |= edges[i][k] && edges[k][j];
    return candidate->pay_resource == candidate->get_resource || /* candidate->pay_resource == candidate->get_resource || 반환 */
           edges[candidate->get_resource][candidate->pay_resource];
}
static void choose_offers(World *w) { /* offers 처리를 선택함 */
    CoreWanderingMerchantView *m = &w->expansion->wandering;
    Rng rng;
    expansion_event_rng(w, m->visit_id, 61, &rng); /* 사건 난수 처리에 expansion_event_rng 함수를 이용함 */
    m->rank = w->rank;
    m->offer_count = (int[]){0, 3, 4, 5, 5, 6}[m->rank];
    int mana = (int[]){0, 1, 1, 2, 2, 3}[m->rank]; /* 마정석(mana): 초기값으로 (int[]){0, 1, 1, 2, 2, 3}[m->rank] 이용 */
    memset(m->recipe_ids, 0, sizeof(m->recipe_ids));
    memset(m->remaining, 0, sizeof(m->remaining));
    m->last_nonce = m->last_offer = 0; /* m의 마지막값 nonce(last_nonce): m->last_offer = 0 저장 */
    for (int slot = 0; slot < m->offer_count; slot++) {
        int pool[CORE_BARTER_RECIPE_COUNT], n = 0, total = 0;
        for (int id = 1; id <= core_expansion_barter_count(); id++) { /* int id = 1부터 id <= core_expansion_barter_count() 동안 반복함 */
            CoreBarterRecipe r;
            core_expansion_barter_recipe(id, &r);
            if (r.rank > m->rank || (slot < mana) != (id <= 13) || r.benefit_bp <= 0) /* r.rank > m->rank || (slot < mana) != (id <= 13) || r.benefit_bp <= 0 조건에 따라 분기함 */
                continue;
            int used = 0;
            for (int k = 0; k < slot; k++) /* int k = 0부터 k < slot 동안 반복함 */
                used |= m->recipe_ids[k] == id;
            if (used || (id > 13 && offer_cycle(m, slot, &r)))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            pool[n++] = id;
            total += r.weight; /* 합계(total): r의 가중치(weight) 더함 */
        }
        if (!n || !total) {
            for (int k = 0; k < m->offer_count; k++) { /* int k = 0부터 k < m->offer_count 동안 반복함 */
                int id = k < mana ? k + 1 : (int[]){14, 16, 17}[k - mana];
                CoreBarterRecipe fallback;
                core_expansion_barter_recipe(id, &fallback); /* 물물교환 recipe 처리에 core_expansion_barter_recipe 함수를 이용함 */
                m->recipe_ids[k] = id;
                m->remaining[k] = fallback.max_uses; /* m->remaining[k]: fallback의 최댓값 uses(max_uses) 저장 */
            }
            return; /* 현재 함수 처리를 끝냄 */
        }
        int roll = rng_range(&rng, 1, total);
        for (int k = 0; k < n; k++) { /* int k = 0부터 k < n 동안 반복함 */
            CoreBarterRecipe r;
            core_expansion_barter_recipe(pool[k], &r);
            roll -= r.weight; /* roll: r의 가중치(weight) 뺌 */
            if (roll <= 0) {
                m->recipe_ids[slot] = r.id;
                m->remaining[slot] = r.max_uses; /* m->remaining[slot]: r의 최댓값 uses(max_uses) 저장 */
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
static int merchant_walk(World *w) { /* 상인 걷기 관련 처리를 수행함 */
    CoreWanderingMerchantView *m = &w->expansion->wandering; /* m: 초기값으로 &w->expansion->wandering 이용 */
    Grid *g = &w->grid;
    ExpansionState *e = w->expansion;
    int budget = 650; /* 예산(budget): 초기값으로 650 이용 */
    while (budget > 0) {
        int x = m->x_milli / 1000, y = m->y_milli / 1000, tx = m->target_x, ty = m->target_y;
        if (x == tx && y == ty && m->x_milli == tx * 1000 + 500 && m->y_milli == ty * 1000 + 500) /* x == tx && y == ty && m->x_milli == tx * 1000 + 500 && m->y_milli == ty * 1000 + 500 조건에 따라 분기함 */
            return 1;
        int start = grid_index(g, x, y), target = grid_index(g, tx, ty), head = 0, tail = 0;
        for (int p = 0; p < e->cells; p++) /* int p = 0부터 p < e->cells 동안 반복함 */
            e->route_distance[p] = -1;
        e->queue[tail++] = target;
        e->route_distance[target] = 0; /* e->route_distance[target]: 0 저장 */
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        while (head < tail && e->route_distance[start] < 0) {
            int p = e->queue[head++], xx = p % g->width, yy = p / g->width; /* p: 초기값으로 e->queue[head++], xx = p % g->width, yy = p / g->width 이용 */
            for (int d = 0; d < 4; d++) {
                int ax = xx + dx[d], ay = yy + dy[d];
                if (!grid_in_bounds(g, ax, ay)) /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                    continue;
                int q = grid_index(g, ax, ay);
                if (e->route_distance[q] < 0 && g->cost[q] && g->block[q] != GRID_BLOCK_WALL) { /* e->route_distance[q] < 0 && g->cost[q] && g->block[q] != GRID_BLOCK_WALL 조건에 따라 분기함 */
                    e->route_distance[q] = e->route_distance[p] + 1;
                    e->queue[tail++] = q; /* e->queue[tail++]: q 저장 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        if (e->route_distance[start] < 0) {
            m->retry_tick = w->clock.tick + 6;
            m->delayed = 1; /* m의 delayed: 1 저장 */
            return 0;
        }
        int gx = x * 1000 + 500, gy = y * 1000 + 500, /* gx: 초기값으로 x * 1000 + 500, gy = y * 1000 + 500 이용 */
            best = e->route_distance[start] * 1000 + abs(gx - m->x_milli) + abs(gy - m->y_milli);
        for (int d = 0; d < 4; d++) {
            int xx = x + dx[d], yy = y + dy[d]; /* 비교가로좌표(xx): 초기값으로 x + dx[d], yy = y + dy[d] 이용 */
            if (!grid_in_bounds(g, xx, yy))
                continue;
            int q = grid_index(g, xx, yy); /* q: 초기값으로 격자 인덱스 이용 */
            if (e->route_distance[q] < 0)
                continue;
            int ax = xx * 1000 + 500, ay = yy * 1000 + 500; /* ax: 초기값으로 xx * 1000 + 500, ay = yy * 1000 + 500 이용 */
            if (ax != m->x_milli && ay != m->y_milli)
                continue;
            int score = e->route_distance[q] * 1000 + abs(ax - m->x_milli) + abs(ay - m->y_milli); /* 점수(score): 초기값으로 e->route_distance[q] * 1000 + abs(ax - m->x_milli) + abs(ay - m->y_milli) 이용 */
            if (score < best || (score == best && e->route_distance[q] < e->route_distance[start])) {
                best = score;
                gx = ax; /* gx: ax 저장 */
                gy = ay; /* gy: ay 저장 */
            }
        }
        int delta = gx - m->x_milli; /* 변화량(delta): 초기값으로 gx - m->x_milli 이용 */
        if (delta) {
            int step = abs(delta) < budget ? abs(delta) : budget;
            m->x_milli += delta > 0 ? step : -step; /* m의 가로좌표천분값(x_milli): delta > 0 ? step : -step 더함 */
            budget -= step;
        } else {
            delta = gy - m->y_milli; /* 변화량(delta): gy - m->y_milli 저장 */
            int step = abs(delta) < budget ? abs(delta) : budget;
            m->y_milli += delta > 0 ? step : -step;
            budget -= step; /* 예산(budget): 단계(step) 뺌 */
            if (!step)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    m->delayed = 0; /* m의 delayed: 0 저장 */
    return m->x_milli == m->target_x * 1000 + 500 && m->y_milli == m->target_y * 1000 + 500;
}
void expansion_merchant_tick(World *w) { /* 상인 처리를 틱 처리를 수행함 */
    CoreWanderingMerchantView *m = &w->expansion->wandering;
    Building *keep = world_keep(w);
    if (!keep || w->rank < 1) /* !keep || w->rank < 1 조건에 따라 분기함 */
        return;
    if (!m->next_target_tick) {
        Rng r; /* 난수 상태(r) 저장 공간을 선언함 */
        expansion_event_rng(w, exp_day(w), 60, &r);
        m->next_target_tick = w->clock.tick + rng_range(&r, 4, 8) * 144; /* m의 다음값 목표 틱(next_target_tick): w->clock.tick + rng_range(&r, 4, 8) * 144 저장 */
    }
    if (m->state == CORE_MERCHANT_DORMANT) {
        int travel = (w->grid.width / 2) * 1000 / 650; /* travel: 초기값으로 (w->grid.width / 2) * 1000 / 650 이용 */
        if (w->clock.tick < m->next_target_tick - travel)
            return;
        int x = 0, y = 0; /* 가로좌표(x): 초기값으로 0, y = 0 이용 */
        Rng r;
        expansion_event_rng(w, m->visit_id + 1, 62, &r);
        int edge = rng_range(&r, 0, 3), /* edge: 초기값으로 양끝을 포함한 범위 난수 이용 */
            nearx = edge == 1   ? w->grid.width - 1
                    : edge == 3 ? 0
                                : keep->x, /* nearx의 초기값·계산식을 이어 구성함 */
            neary = edge == 0   ? 0
                    : edge == 2 ? w->grid.height - 1
                                : keep->y; /* neary의 초기값·계산식을 이어 구성함 */
        if (!expansion_edge(w, nearx, neary, &x, &y))
            return;
        m->entry_x = x; /* m의 entry 가로좌표(entry_x): 가로좌표(x) 저장 */
        m->entry_y = y;
        m->x_milli = x * 1000 + 500;
        m->y_milli = y * 1000 + 500; /* m의 세로좌표천분값(y_milli): y * 1000 + 500 저장 */
        m->wait_x = keep->door_x;
        m->wait_y = keep->door_y;
        m->target_x = m->wait_x; /* m의 목표가로좌표(target_x): m의 wait 가로좌표(wait_x) 저장 */
        m->target_y = m->wait_y;
        m->state = CORE_MERCHANT_ENTERING;
        m->visit_id++; /* m의 방문 식별자(visit_id)를 1 증가시킴 */
        m->revision++;
        choose_offers(w); /* offers 처리를 선택함 (choose_offers) */
    }
    if (m->state == CORE_MERCHANT_TRADING && w->clock.tick >= m->expires_tick) {
        m->state = CORE_MERCHANT_LEAVING; /* m의 상태(state): 코어 상인 leaving(CORE_MERCHANT_LEAVING) 저장 */
        int x, y;
        if (expansion_edge(w, m->x_milli / 1000, m->y_milli / 1000, &x, &y)) {
            m->entry_x = x; /* m의 entry 가로좌표(entry_x): 가로좌표(x) 저장 */
            m->entry_y = y;
        }
        m->target_x = m->entry_x; /* m의 목표가로좌표(target_x): m의 entry 가로좌표(entry_x) 저장 */
        m->target_y = m->entry_y;
        m->revision++; /* m의 개정번호(revision)를 1 증가시킴 */
    }
    if ((m->state == CORE_MERCHANT_ENTERING || m->state == CORE_MERCHANT_LEAVING) &&
        w->clock.tick >= m->retry_tick && merchant_walk(w)) { /* if의 조건식에 w->clock.tick >= m->retry_tick && merchant_walk(w)) { 항목을 결합함 */
        if (m->state == CORE_MERCHANT_ENTERING) {
            if (w->clock.tick < m->next_target_tick)
                return; /* 현재 함수 처리를 끝냄 */
            m->state = CORE_MERCHANT_TRADING;
            m->arrived_tick = w->clock.tick;
            m->expires_tick = w->clock.tick + 432; /* m의 expires 틱(expires_tick): w->clock.tick + 432 저장 */
            m->arrivals++;
            expansion_notice(w, 170, m->visit_id, 0, u8"떠돌이 상인 도착 · 3일 동안 물물교환");
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            m->state = CORE_MERCHANT_DORMANT;
            Rng r;
            expansion_event_rng(w, m->visit_id, 63, &r); /* 사건 난수 처리에 expansion_event_rng 함수를 이용함 */
            m->next_target_tick = m->arrived_tick + rng_range(&r, 24, 36) * 144; /* m의 다음값 목표 틱(next_target_tick): m->arrived_tick + rng_range(&r, 24, 36) * 144 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
CORE_API int32_t core_expansion_merchant_trade(CoreWorld *w, int32_t visit, int32_t recipe, int32_t nonce, /* 상인 거래 관련 처리를 수행함 */
                                               int32_t *reason) {
    if (!w || !reason) /* 월드(w)·사유(reason) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    *reason = 0;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    CoreWanderingMerchantView *m = &w->expansion->wandering;
    if (visit != m->visit_id || m->state != CORE_MERCHANT_TRADING || w->clock.tick >= m->expires_tick) { /* visit != m->visit_id || m->state != CORE_MERCHANT_TRADING || w->clock.tick >= m->expires_tick 조건에 따라 분기함 */
        *reason = CORE_DENY_NO_MERCHANT;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (nonce > 0 && nonce == m->last_nonce && recipe == m->last_offer)
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    if (nonce <= m->last_nonce) {
        *reason = CORE_DENY_DEAL_TAKEN;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    int slot = -1;
    for (int i = 0; i < m->offer_count; i++) /* int i = 0부터 i < m->offer_count 동안 반복함 */
        if (m->recipe_ids[i] == recipe)
            slot = i;
    CoreBarterRecipe r; /* 난수 상태(r) 저장 공간을 선언함 */
    if (slot < 0 || core_expansion_barter_recipe(recipe, &r) != CORE_OK || !m->remaining[slot]) {
        *reason = CORE_DENY_DEAL_TAKEN;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (expansion_bank_have(w, r.pay_resource) < r.pay_count * 1000) {
        *reason = CORE_DENY_NO_GOODS; /* 사유(reason): 코어 deny no goods(CORE_DENY_NO_GOODS) 저장 */
        return CORE_ERR_REJECTED;
    }
    if (eco_bank_limit(&w->bank, r.get_resource) * 1000 - expansion_bank_have(w, r.get_resource) < /* eco_bank_limit(&w->bank, r.get_resource) * 1000 - expansion_bank_have(w, r.get_resource) < 조건에 따라 분기함 */
        r.get_count * 1000) {
        *reason = CORE_DENY_STORAGE_FULL;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    (void)expansion_bank_add(w, r.pay_resource, -r.pay_count * 1000, CORE_LEDGER_TRADE);
    (void)expansion_bank_add(w, r.get_resource, r.get_count * 1000, CORE_LEDGER_TRADE); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    m->remaining[slot]--;
    m->last_nonce = nonce;
    m->last_offer = recipe; /* m의 마지막값 offer(last_offer): recipe 저장 */
    if (r.get_resource == CORE_RES_MANA)
        m->barter_mana += r.get_count;
    achievement_note(w, ACH_TOTAL_TRADES); /* 업적 note 처리에 achievement_note 함수를 이용함 */
    achievement_refresh(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_merchant_position(CoreWorld *w, int32_t x, int32_t y, int32_t arrived) { /* 상인 위치 관련 처리를 수행함 */
    (void)x; /* 사용하지 않는 x 인자를 명시함 */
    (void)y;
    (void)arrived;
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    return CORE_ERR_REJECTED; /* 코어가 실제 도보 경로를 소유합니다. */
}
