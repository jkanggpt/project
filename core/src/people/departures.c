/* departures — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_person_exit(World *w, const Villager *v, int *out_x, int *out_y) { /* 주민 이탈시점 관련 처리를 수행함 */
    int x = v->current_x_milli / 1000, y = v->current_y_milli / 1000;
    const Building *inside = entity_find_building(w, v->boat_port_id ? v->boat_port_id : v->inside_building); /* 건물(inside): 초기값으로 식별자로 찾은 건물 이용 */
    if (inside) {
        x = inside->door_x;
        y = inside->door_y; /* 세로좌표(y): inside의 door 세로좌표(door_y) 저장 */
    }
    Grid *g = &w->grid;
    if (!grid_in_bounds(g, x, y)) /* 대상 칸이 지도 경계 안에 있는지 분기함 */
        return 0;
    int head = 0, tail = 0, *queue = g->scratch_queue;
    memset(g->scratch_mark, 0, (size_t)w->expansion->cells); /* g의 scratch 방문표식(scratch_mark) 메모리를 0으로 채움 */
    int start = grid_index(g, x, y);
    queue[tail++] = start;
    g->scratch_mark[start] = 1; /* g->scratch_mark[start]: 1 저장 */
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    while (head < tail) {
        int p = queue[head++]; /* p: 초기값으로 queue[head++] 이용 */
        x = p % g->width;
        y = p / g->width;
        if (x == 0 || y == 0 || x == g->width - 1 || y == g->height - 1) { /* x == 0 || y == 0 || x == g->width - 1 || y == g->height - 1 조건에 따라 분기함 */
            *out_x = x;
            *out_y = y;
            return 1; /* 1 반환 */
        }
        for (int d = 0; d < 4; d++) {
            int xx = x + dx[d], yy = y + dy[d]; /* 비교가로좌표(xx): 초기값으로 x + dx[d], yy = y + dy[d] 이용 */
            if (!grid_in_bounds(g, xx, yy))
                continue;
            int q = grid_index(g, xx, yy); /* q: 초기값으로 격자 인덱스 이용 */
            if (!g->scratch_mark[q] && g->cost[q] && g->block[q] != GRID_BLOCK_WALL) {
                g->scratch_mark[q] = 1;
                queue[tail++] = q; /* queue[tail++]: q 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return 0;
}

CORE_API int32_t core_expansion_can_expel(const CoreWorld *w, int32_t id, CoreExileView *out) { /* expel 처리를 가능 여부를 판정함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    memset(out, 0, sizeof(*out)); /* 출력값(out) 메모리를 0으로 채움 */
    const Villager *v = entity_find_villager(w, id);
    if (!w->expansion || !v) {
        out->reason = CORE_EXILE_NOT_FOUND; /* out의 사유(reason): 코어 exile not 발견여부(CORE_EXILE_NOT_FOUND) 저장 */
        return CORE_OK;
    }
    out->permanent = expansion_permanent(w); /* out의 permanent: expansion_permanent 반환값 저장 */
    out->approved = v->departure_approved;
    out->departure_reason = v->departure_reason;
    out->approved_tick = v->departure_tick; /* out의 approved 틱(approved_tick): v의 이탈 틱(departure_tick) 저장 */
    for (int i = 0; i < w->villager_count; i++)
        if (!w->villagers[i]->contract_end_tick && w->villagers[i]->state == CORE_VS_LEAVING)
            out->pending++; /* out의 대기항목(pending)를 1 증가시킴 */
    if (v->state == CORE_VS_LEAVING || v->departure_approved)
        out->reason = CORE_EXILE_ALREADY_LEAVING;
    else if (v->incoming || v->health <= 0) /* 앞 조건이 아니면 v->incoming || v->health <= 0 조건으로 합류 대기·이탈 여부를 구분함 */
        out->reason = CORE_EXILE_INVALID;
    else if (!v->contract_end_tick && out->permanent - out->pending <= 8)
        out->reason = CORE_EXILE_FLOOR8; /* out의 사유(reason): 코어 exile floor8(CORE_EXILE_FLOOR8) 저장 */
    else {
        int x, y;
        if (!expansion_person_exit((World *)w, v, &x, &y)) /* !expansion_person_exit((World *)w, v, &x, &y) 조건에 따라 분기함 */
            out->reason = CORE_EXILE_NO_PATH;
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_expel(CoreWorld *w, int32_t id) { /* core_expansion_expel 함수의 처리 범위를 정의함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    CoreExileView check;
    int rc = core_expansion_can_expel(w, id, &check); /* rc: 초기값으로 core_expansion_can_expel 반환값 이용 */
    if (rc != CORE_OK)
        return rc;
    if (check.reason) /* check.reason 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    Villager *v = entity_find_villager(w, id);
    int x = 0, y = 0; /* 가로좌표(x): 초기값으로 0, y = 0 이용 */
    if (!expansion_person_exit(w, v, &x, &y))
        return CORE_ERR_REJECTED;
    entity_unlink_worker(v); /* 주민과 건물의 직원 연결을 해제함 */
    entity_unlink_resident(v);
    v->departure_reason = CORE_DEPART_EXPEL;
    v->departure_approved = 1; /* v의 이탈 approved(departure_approved): 1 저장 */
    v->departure_tick = w->clock.tick;
    v->mission = CORE_MISSION_NONE;
    v->mission_target = 0; /* v의 mission 목표(mission_target): 0 저장 */
    v->hold_ticks = 0;
    v->leisure_building = 0;
    v->leisure_elapsed = 0; /* v의 leisure 경과량(leisure_elapsed): 0 저장 */
    v->inside_building = 0;
    v->flags |= CORE_VF_MANUAL;
    vil_set_intent(v, CORE_VS_LEAVING, NULL, x, y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
    expansion_notice(w, 160, v->id, expansion_permanent(w), u8"주민 추방 승인 · 실제 도보 이탈 중");
    w->expansion->dirty = 1;
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_resident_status(const CoreWorld *w, int32_t id, CoreResidentStatus *out) { /* 거주민 처리상태 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    const Villager *v = entity_find_villager(w, id);
    if (!v || !w->expansion) /* !v || !w->expansion 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    *out = (CoreResidentStatus){v->departure_reason, v->departure_approved, v->departure_tick,
                                v->boat_port_id, v->hunt_retreat_reason}; /* *out의 초기값·계산식을 이어 구성함 */
    return CORE_OK;
}

CORE_API int32_t core_expansion_house_residents(const CoreWorld *w, int32_t id, CoreVillagerView *out, /* house 거주정원 관련 처리를 수행함 */
                                                int32_t capacity, int32_t *count) {
    if (!w || !count || capacity < 0 || (!out && capacity))
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    const Building *b = entity_find_building(w, id);
    if (!b || !w->expansion)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    *count = b->resident_count;
    if (capacity < b->resident_count)
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    for (int i = 0; i < b->resident_count; i++) {
        int rc = core_get_villager(w, b->residents[i]->id, &out[i]);
        if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
            return rc;
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
