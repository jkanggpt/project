#ifndef CASTLE_TEST_FIXTURE_TOWN_H
#define CASTLE_TEST_FIXTURE_TOWN_H
#include "content.h" /* content.h의 선언을 이용함 */
#include "placement.h"
#include "test_town.h"
#include "villager_ai.h" /* villager_ai.h의 선언을 이용함 */

/* 자연 생성 결과를 시험하지 않는 단위 사례의 통제된 빈터입니다. */
static inline void fx_town_ground(World *w, int x, int y) { /* town 지상 관련 처리를 수행함 */
    int p = grid_index(&w->grid, x, y);
    w->grid.terrain[p] = CORE_TERRAIN_GRASS; /* w->grid.terrain[p]: 코어 지형 grass(CORE_TERRAIN_GRASS) 저장 */
    w->expansion->tiles[p] = (CoreExpansionTileView){0};
    w->expansion->tiles[p].ore_kind = -1;
    w->expansion->tiles[p].clay_shore_percent = 100; /* w->expansion->tiles[p].clay_shore_percent: 100 저장 */
    w->expansion->tiles[p].explored = 1;
    w->expansion->visible[p] = 2; /* w->expansion->visible[p]: 2 저장 */
}
static inline void fx_town_road(World *w, int x, int y) { /* town 도로 관련 처리를 수행함 */
    fx_town_ground(w, x, y); /* town 지상 처리에 fx_town_ground 함수를 이용함 */
    if (!w->grid.occupant[grid_index(&w->grid, x, y)])
        w->grid.road[grid_index(&w->grid, x, y)] = 1; /* w->grid.road[grid_index(&w->grid, x, y)]: 1 저장 */
}
static inline void fx_town_connect(World *w, int x, int y) { /* fx_town_connect 함수의 처리 범위를 정의함 */
    int edge = w->keep_y + 20, xx, yy; /* edge: 초기값으로 w->keep_y + 20, xx, yy 이용 */
    for (yy = y; yy <= edge; yy++)
        fx_town_road(w, x, yy);
    for (xx = w->keep_x; xx <= x; xx++) /* xx = w->keep_x부터 xx <= x 동안 반복함 */
        fx_town_road(w, xx, edge);
    for (yy = world_keep(w)->door_y; yy <= edge; yy++)
        fx_town_road(w, w->keep_x, yy); /* town 도로 처리에 fx_town_road 함수를 이용함 */
    w->expansion->dirty = 1;
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
}
static inline World *fx_town_world(int seed) { /* town 월드 관련 처리를 수행함 */
    World *w = test_make_world(seed, CORE_DIFF_NORMAL); /* 월드(w): 초기값으로 test_make_world 반환값 이용 */
    if (!w)
        return NULL;
    for (int r = 0; r < CORE_RES_COUNT; r++) /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        w->bank.amount[r] = 200;
    return w; /* 월드(w) 반환 */
}
static inline Building *fx_town_building(World *w, int type, int slot) { /* town 건물 관련 처리를 수행함 */
    int x = w->keep_x + 8 + slot % 5 * 10, y = w->keep_y - 24 + slot / 5 * 12; /* 가로좌표(x): 초기값으로 w->keep_x + 8 + slot % 5 * 10, y = w->keep_y - 24 + slot / 5 * 12 이용 */
    const ExpansionBuildingSpec *spec = expansion_spec(type);
    for (int yy = y; yy <= y + spec->h; yy++)
        for (int xx = x; xx <= x + spec->w; xx++) /* int xx = x부터 xx <= x + spec->w 동안 반복함 */
            fx_town_ground(w, xx, yy);
    Building *b = fx_content_content_facility(w, type, x, y);
    if (!b) /* 건물(b) 중 0 또는 널인 값이 있는지 확인함 */
        return NULL;
    fx_town_connect(w, b->door_x, b->door_y);
    expansion_ensure_building_serials(w); /* 건물 종류별 표시 일련번호를 보장함 */
    expansion_capacity(w);
    return b; /* 건물(b) 반환 */
}
static inline void fx_town_worker(World *w, Building *b, Villager *v) { /* town 일꾼 관련 처리를 수행함 */
    entity_unlink_worker(v); /* 주민과 건물의 직원 연결을 해제함 */
    entity_link_worker(b, v, w->defs.buildings[b->type].worker_slots);
    v->flags |= CORE_VF_MANUAL;
    v->incoming = 0; /* v의 합류대기(incoming): 0 저장 */
    v->state = CORE_VS_WORKING;
    v->target = b;
    v->target_x = (expansion_spec(b->type)->flags & CORE_EXP_PLOT) ? b->x + v->id % b->w : b->door_x; /* v의 목표가로좌표(target_x): (expansion_spec(b->type)->flags & CORE_EXP_PLOT) ? b->x + v->id % b->w : … 저장 */
    v->target_y = (expansion_spec(b->type)->flags & CORE_EXP_PLOT) ? b->y + (v->id / b->w) % b->h : b->door_y;
    v->loc_x = v->target_x;
    v->loc_y = v->target_y; /* v의 loc 세로좌표(loc_y): v의 목표세로좌표(target_y) 저장 */
    v->at_target = 1;
    v->inside_building = b->id;
    v->current_x_milli = v->target_x * 1000 + 500; /* v의 현재 가로좌표 천분단위(current_x_milli): v->target_x * 1000 + 500 저장 */
    v->current_y_milli = v->target_y * 1000 + 500;
    v->meal_day = exp_day(w);
    v->hub_day = exp_day(w); /* v의 hub 일(hub_day): 현재 일자 저장 */
    v->needs.hunger = 100;
    v->health = 100;
    v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
    w->clock.tick = (exp_day(w) - 1) * 144 + 11 * 6;
}
static inline int fx_town_events(World *w, int type) { /* town 사건목록 관련 처리를 수행함 */
    CoreEventView e;
    int count = 0;
    while (core_poll_event(w, &e) == 1) /* core_poll_event(w, &e) == 1인 동안 반복함 */
        count += e.type == type;
    return count; /* 개수(count) 반환 */
}
#endif
