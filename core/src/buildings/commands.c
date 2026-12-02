/* expansion_commands.c — 회전 배치, 성채 도로망, 폐쇄 성벽과 시야 */
#include "expansion.h"
#include "castle_test_tools.h"
#include "mem.h" /* mem.h의 선언을 이용함 */
#include "placement.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
int expansion_edge(World *w, int near_x, int near_y, int *x, int *y) { /* expansion_edge 함수의 처리 범위를 정의함 */
    Grid *g = &w->grid; /* 격자(g): 초기값으로 &w의 격자(grid) 이용 */
    Building *keep = world_keep(w);
    int head = 0, tail = 0, i, best = INT32_MAX;
    if (!keep) /* 건물(keep) 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    memset(g->scratch_mark, 0, (size_t)w->expansion->cells);
    i = grid_index(g, keep->door_x, keep->door_y); /* i: 격자 인덱스 저장 */
    g->scratch_mark[i] = 1;
    g->scratch_queue[tail++] = i;
    while (head < tail) { /* head < tail인 동안 반복함 */
        int p = g->scratch_queue[head++], k, px = p % g->width, py = p / g->width;
        if (px == 0 || py == 0 || px == g->width - 1 || py == g->height - 1) {
            int distance = exp_dist(px, py, near_x, near_y); /* 거리(distance): 초기값으로 맨해튼 거리 이용 */
            if (distance < best) {
                best = distance;
                *x = px; /* 가로좌표(x): px 저장 */
                *y = py; /* 세로좌표(y): py 저장 */
            }
        }
        for (k = 0; k < 4; k++) { /* k = 0부터 k < 4 동안 반복함 */
            int xx = px + DX[k], yy = py + DY[k], n;
            if (!grid_in_bounds(g, xx, yy))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            n = grid_index(g, xx, yy);
            if (!g->scratch_mark[n] && g->cost[n] && g->block[n] != GRID_BLOCK_WALL) {
                g->scratch_mark[n] = 1; /* g->scratch_mark[n]: 1 저장 */
                g->scratch_queue[tail++] = n; /* g->scratch_queue[tail++]: n 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return best != INT32_MAX;
}
static void door(int x, int y, int w, int h, int rot, int *dx, int *dy) { /* door 함수의 처리 범위를 정의함 */
    *dx = x + w / 2;
    *dy = y + h;
    if (rot == 1) { /* rot == 1 조건에 따라 분기함 */
        *dx = x + w;
        *dy = y + h / 2; /* 세로차이(dy): y + h / 2 저장 */
    }
    if (rot == 2) {
        *dx = x + w / 2; /* 가로차이(dx): x + w / 2 저장 */
        *dy = y - 1;
    }
    if (rot == 3) { /* rot == 3 조건에 따라 분기함 */
        *dx = x - 1;
        *dy = y + h / 2; /* 세로차이(dy): y + h / 2 저장 */
    }
}
static int road_cell(const World *w, int i) { return w->grid.road[i] || w->grid.block[i] == GRID_BLOCK_GATE; } /* road_cell: w->grid.road[i] || w->grid.block[i] == GRID_BLOCK_GATE 반환 */
static void reveal(World *w, int cx, int cy, int radius, uint8_t *mask) { /* reveal 함수의 처리 범위를 정의함 */
    int x, y;
    for (y = cy - radius; y <= cy + radius; y++) /* y = cy - radius부터 y <= cy + radius 동안 반복함 */
        for (x = cx - radius; x <= cx + radius; x++)
            if (grid_in_bounds(&w->grid, x, y) &&
                (x - cx) * (x - cx) + (y - cy) * (y - cy) <= radius * radius) /* if의 조건식에 (x - cx) * (x - cx) + (y - cy) * (y - cy) <= radius * radius) 항목을 결합함 */
                mask[grid_index(&w->grid, x, y)] = 1;
}
void expansion_rebuild(World *w) { /* expansion_rebuild: 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    ExpansionState *e = w->expansion;
    Grid *g = &w->grid;
    Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
    int i, x, y, head = 0, tail = 0;
    memset(g->occupant, 0, (size_t)e->cells * sizeof(int32_t));
    memset(g->block, 0, (size_t)e->cells); /* g의 block 메모리를 0으로 채움 */
    memset(g->door_count, 0, (size_t)e->cells);
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        int flags = expansion_spec(b->type)->flags;
        for (y = b->y; y < b->y + b->h; y++)
            for (x = b->x; x < b->x + b->w; x++) { /* x = b->x부터 x < b->x + b->w 동안 반복함 */
                int p = grid_index(g, x, y);
                g->occupant[p] = b->id;
                if (b->state != CORE_BSTATE_RUINED) /* b->state != CORE_BSTATE_RUINED 조건에 따라 분기함 */
                    g->block[p] = (uint8_t)(b->state == CORE_BSTATE_CONSTRUCTING ? GRID_BLOCK_SOLID
                                            : (flags & CORE_EXP_GATE)            ? GRID_BLOCK_GATE
                                            : (flags & CORE_EXP_WALL)            ? GRID_BLOCK_WALL /* if의 조건식에 : (flags & CORE_EXP_WALL) ? GRID_BLOCK_WALL 항목을 결합함 */
                                            : (flags & CORE_EXP_OUTDOOR)         ? 0
                                                                                 : GRID_BLOCK_SOLID); /* if의 조건식에 : GRID_BLOCK_SOLID) 항목을 결합함 */
            }
        if (!(flags & (CORE_EXP_WALL | CORE_EXP_GATE)) && grid_in_bounds(g, b->door_x, b->door_y))
            g->door_count[grid_index(g, b->door_x, b->door_y)]++; /* if의 조건식에 g->door_count[grid_index(g, b->door_x, b->door_y)]++ 항목을 결합함 */
    }
    grid_rebuild_costs(g);
    expansion_terrain_costs(w); /* 지형 costs 처리에 expansion_terrain_costs 함수를 이용함 */
    memset(e->connected, 0, (size_t)e->cells);
    for (i = 0; i < e->cells; i++)
        e->distance[i] = -1; /* e->distance[i]: -1 저장 */
    if (keep && grid_in_bounds(g, keep->door_x, keep->door_y)) {
        i = grid_index(g, keep->door_x, keep->door_y);
        if (road_cell(w, i)) { /* road_cell(w, i) 조건에 따라 분기함 */
            e->connected[i] = 1;
            e->distance[i] = 0;
            e->queue[tail++] = i; /* e->queue[tail++]: i 저장 */
        }
    }
    while (head < tail) { /* head < tail인 동안 반복함 */
        int p = e->queue[head++], k;
        for (k = 0; k < 4; k++) {
            x = p % g->width + DX[k]; /* 가로좌표(x): p % g->width + DX[k] 저장 */
            y = p / g->width + DY[k];
            if (grid_in_bounds(g, x, y)) {
                int n = grid_index(g, x, y); /* n: 초기값으로 격자 인덱스 이용 */
                if (!e->connected[n] && road_cell(w, n)) {
                    e->connected[n] = 1;
                    e->distance[n] = e->distance[p] + 1; /* e->distance[n]: e->distance[p] + 1 저장 */
                    e->queue[tail++] = n; /* e->queue[tail++]: n 저장 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
    /* 외부에서 들어올 수 없는 칸만 보호 구역입니다. 성문도 외부 홍수 채우기에는 벽입니다. */
    memset(e->protected_cells, 0, (size_t)e->cells);
    head = tail = 0;
    for (i = 0; i < e->cells; i++) /* i = 0부터 i < e->cells 동안 반복함 */
        if ((i < g->width || i >= e->cells - g->width || i % g->width == 0 || i % g->width == g->width - 1) &&
            g->block[i] != GRID_BLOCK_WALL && g->block[i] != GRID_BLOCK_GATE) {
            e->protected_cells[i] = 1; /* e->protected_cells[i]: 1 저장 */
            e->queue[tail++] = i;
        }
    while (head < tail) { /* head < tail인 동안 반복함 */
        int p = e->queue[head++], k;
        for (k = 0; k < 4; k++) {
            x = p % g->width + DX[k]; /* 가로좌표(x): p % g->width + DX[k] 저장 */
            y = p / g->width + DY[k];
            if (grid_in_bounds(g, x, y)) {
                int n = grid_index(g, x, y); /* n: 초기값으로 격자 인덱스 이용 */
                if (!e->protected_cells[n] && g->block[n] != GRID_BLOCK_WALL &&
                    g->block[n] != GRID_BLOCK_GATE) {
                    e->protected_cells[n] = 1; /* e->protected_cells[n]: 1 저장 */
                    e->queue[tail++] = n; /* e->queue[tail++]: n 저장 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
    e->protected_area = 0;
    for (i = 0; i < e->cells; i++) { /* i = 0부터 i < e->cells 동안 반복함 */
        e->protected_cells[i] = (uint8_t)(!e->protected_cells[i] && g->block[i] != GRID_BLOCK_WALL &&
                                          g->block[i] != GRID_BLOCK_GATE);
        e->protected_area += e->protected_cells[i] != 0; /* e의 보호구역 area(protected_area): e->protected_cells[i] != 0 더함 */
    }
    /* 승급 도로는 실제 시설의 입구에 도달하는 최단 서비스 경로만 셉니다. */
    memset(g->scratch_mark, 0, (size_t)e->cells);
    e->effective_roads = 0;
    for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
        Building *b = w->buildings[i];
        int p, k, d;
        if (b->state != CORE_BSTATE_ACTIVE || /* b->state != CORE_BSTATE_ACTIVE || 조건으로 완공·가동 상태를 구분함 */
            (expansion_spec(b->type)->flags & (CORE_EXP_WALL | CORE_EXP_GATE)) ||
            !grid_in_bounds(g, b->door_x, b->door_y))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        p = grid_index(g, b->door_x, b->door_y);
        d = e->distance[p];
        while (d >= 0) { /* d >= 0인 동안 반복함 */
            g->scratch_mark[p] = 1;
            if (!d)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            for (k = 0; k < 4; k++) {
                x = p % g->width + DX[k];
                y = p / g->width + DY[k]; /* 세로좌표(y): p / g->width + DY[k] 저장 */
                if (grid_in_bounds(g, x, y)) {
                    int n = grid_index(g, x, y);
                    if (e->distance[n] == d - 1) { /* e->distance[n] == d - 1 조건에 따라 분기함 */
                        p = n;
                        break; /* 현재 반복 또는 선택 분기를 종료함 */
                    }
                }
            } /* 현재 조건·반복 블록의 처리를 마침 */
            if (k == 4)
                break;
            d--; /* d--를 1 감소시킴 */
        }
    }
    for (i = 0; i < e->cells; i++) /* i = 0부터 i < e->cells 동안 반복함 */
        if (g->scratch_mark[i] && road_cell(w, i))
            e->effective_roads++;
    e->protected_population = 0; /* e의 보호구역 개체수(protected_population): 0 저장 */
    for (i = 0; i < w->villager_count; i++) {
        Villager *v = w->villagers[i];
        if (!v->contract_end_tick && v->home && e->protected_cells[grid_index(g, v->home->x, v->home->y)]) /* !v->contract_end_tick && v->home && e->protected_cells[grid_index(g, v->home->x, v->home->y)] 조건에 따라 분기함 */
            e->protected_population++;
    }
    memset(e->static_visible, 0, (size_t)e->cells); /* e의 static 현재시야(static_visible) 메모리를 0으로 채움 */
    if (keep && keep->state == CORE_BSTATE_ACTIVE)
        for (y = keep->y - 8; y < keep->y + keep->h + 8; y++)
            for (x = keep->x - 8; x < keep->x + keep->w + 8; x++) /* x = keep->x - 8부터 x < keep->x + keep->w + 8 동안 반복함 */
                if (grid_in_bounds(g, x, y) && expansion_center_distance(keep, x, y) <= 8)
                    e->static_visible[grid_index(g, x, y)] = 1;
    for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
        const Building *b = w->buildings[i];
        if (b->state != CORE_BSTATE_ACTIVE)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int radius = b->type == CORE_BLD_LIGHTHOUSE                     ? (b->operating ? 12 : 0)
                     : expansion_tower(b->type)                         ? 2
                     : (expansion_spec(b->type)->flags & CORE_EXP_WALL) ? 0 /* if의 조건식에 : (expansion_spec(b->type)->flags & CORE_EXP_WALL) ? 0 항목을 결합함 */
                                                                        : 1;
        for (y = b->y - radius; y < b->y + b->h + radius; y++)
            for (x = b->x - radius; x < b->x + b->w + radius; x++) { /* x = b->x - radius부터 x < b->x + b->w + radius 동안 반복함 */
                int distance = (x < b->x           ? b->x - x
                                : x >= b->x + b->w ? x - b->x - b->w + 1
                                                   : 0) + /* int distance의 초기값·계산식을 이어 구성함 */
                               (y < b->y           ? b->y - y
                                : y >= b->y + b->h ? y - b->y - b->h + 1
                                                   : 0); /* int distance의 초기값·계산식을 이어 구성함 */
                if (grid_in_bounds(g, x, y) &&
                    (b->type == CORE_BLD_LIGHTHOUSE ? expansion_center_distance(b, x, y) <= radius
                                                    : distance <= radius)) /* if의 조건식에 : distance <= radius)) 항목을 결합함 */
                    e->static_visible[grid_index(g, x, y)] = 1; /* e->static_visible[grid_index(g, x, y)]: 1 저장 */
            }
    }
    e->work_visibility_signature = 0; /* e의 작업 가시도 변경서명(work_visibility_signature): 0 저장 */
    for (i = 0; i < e->cells; i++)
        if (road_cell(w, i) && e->connected[i])
            reveal(w, i % g->width, i / g->width, 1, e->static_visible); /* reveal 함수를 호출함 */
    expansion_water_supply(w);
    e->dirty = 0; /* e의 갱신필요여부(dirty): 0 저장 */
}
int expansion_work_sight(const World *w, int type) { /* 작업 시야 관련 처리를 수행함 */
    int radius = type == CORE_BLD_OUTPOST                                           ? 6 /* 반경(radius): 초기값으로 type == CORE_BLD_OUTPOST ? 6 이용 */
                 : type == CORE_BLD_WATCHTOWER                                      ? 10
                 : type == CORE_BLD_TOWER                                           ? 12
                 : type == CORE_BLD_CROSSBOW_TOWER || type == CORE_BLD_CANNON_TOWER ? 9 /* expansion_work_sight 함수의 후속 인자·출력 버퍼 형식을 지정함 */
                 : type == CORE_BLD_ARCANE_TOWER                                    ? 14
                 : type == CORE_BLD_HUNTER_CAMP                                     ? 6
                 : type == CORE_BLD_HUNTING_LODGE                                   ? 12 /* expansion_work_sight 함수의 후속 인자·출력 버퍼 형식을 지정함 */
                                                                                    : 2;
    if (w &&
        (expansion_spec(type)->category == CORE_CAT_TOWERS || type == CORE_BLD_OUTPOST || /* if의 조건식에 (expansion_spec(type)->category == CORE_CAT_TOWERS || type == CORE_BLD_OUT… 항목을 결합함 */
         type == CORE_BLD_WATCHTOWER) &&
        expansion_has_research(w, 8))
        radius += 2; /* 반경(radius): 2 더함 */
    return radius;
}
void expansion_visibility_cache(World *w, int discover) { /* expansion_visibility_cache: 저장된 탐험 기록을 기준으로 시야 캐시를 복구함 */
    ExpansionState *e = w->expansion;
    int i;
    uint64_t signature = UINT64_C(1469598103934665603); /* 변경서명(signature): 초기값으로 UINT64_C 반환값 이용 */
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if (b->state == CORE_BSTATE_ACTIVE && expansion_working_count(w, b)) { /* b->state == CORE_BSTATE_ACTIVE && expansion_working_count(w, b) 조건으로 완공·가동 상태를 구분함 */
            signature ^= (uint64_t)(b->id * 131 + b->type * 17 + b->x * 3 + b->y);
            signature *= UINT64_C(1099511628211); /* 변경서명(signature): UINT64_C 반환값 곱함 */
        }
    }
    signature ^= w->research.done; /* 변경서명(signature): w->research.done 비트를 반전함 */
    if (signature != e->work_visibility_signature) {
        memset(e->work_visible, 0, (size_t)e->cells);
        for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
            Building *b = w->buildings[i];
            if (b->state != CORE_BSTATE_ACTIVE || !expansion_working_count(w, b))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            const ExpansionBuildingSpec *s = expansion_spec(b->type);
            if (s->flags & (CORE_EXP_WALL | CORE_EXP_GATE | CORE_EXP_ROAD))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int radius = expansion_work_sight(w, b->type);
            for (int y = b->y - radius; y < b->y + b->h + radius; y++)
                for (int x = b->x - radius; x < b->x + b->w + radius; x++) /* int x = b->x - radius부터 x < b->x + b->w + radius 동안 반복함 */
                    if (grid_in_bounds(&w->grid, x, y) && expansion_center_distance(b, x, y) <= radius)
                        e->work_visible[grid_index(&w->grid, x, y)] = 1; /* e->work_visible[grid_index(&w->grid, x, y)]: 1 저장 */
        }
        e->work_visibility_signature = signature; /* e의 작업 가시도 변경서명(work_visibility_signature): 변경서명(signature) 저장 */
    }
    for (i = 0; i < e->cells; i++)
        e->visible[i] = e->static_visible[i] || e->work_visible[i]; /* e->visible[i]: e->static_visible[i] || e->work_visible[i] 저장 */
    if (w->test_flags & CORE_TEST_REVEAL)
        memset(e->visible, 1, (size_t)e->cells);
    for (i = 0; i < w->villager_count; i++) { /* i = 0부터 i < w->villager_count 동안 반복함 */
        Villager *v = w->villagers[i];
        if (!v->incoming && v->state != CORE_VS_LEAVING)
            reveal(w, v->current_x_milli / 1000, v->current_y_milli / 1000, 4, e->visible); /* reveal 함수를 호출함 */
    }
    if (!discover)
        return; /* 현재 함수 처리를 끝냄 */
    for (i = 0; i < e->cells; i++)
        if (e->visible[i])
            e->tiles[i].explored = 1; /* e->tiles[i].explored: 1 저장 */
    if (expansion_has_research(w, 16)) {
        for (i = 0; i < e->cells; i++)
            if (e->tiles[i].ore_kind == CORE_RES_MANA && !e->tiles[i].explored) { /* e->tiles[i].ore_kind == CORE_RES_MANA && !e->tiles[i].explored 조건에 따라 분기함 */
                int x = i % w->grid.width, y = i / w->grid.width, dx, dy, found = 0;
                for (dy = -3; dy <= 3 && !found; dy++)
                    for (dx = -3; dx <= 3; dx++) /* dx = -3부터 dx <= 3 동안 반복함 */
                        if (dx * dx + dy * dy <= 9 && grid_in_bounds(&w->grid, x + dx, y + dy) &&
                            e->visible[grid_index(&w->grid, x + dx, y + dy)]) {
                            found = 1; /* 발견여부(found): 1 저장 */
                            break;
                        }
                if (found) /* found 조건에 따라 분기함 */
                    e->tiles[i].explored = 1; /* e->tiles[i].explored: 1 저장 */
            }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void expansion_visibility(World *w) { expansion_visibility_cache(w, 1); } /* expansion_visibility: 현재 시야와 발견 기록을 갱신함 */
void expansion_place_check(const World *w, int type, int x, int y, int rotation, int ignore, /* 검사 처리를 배치함 */
                           CorePlacementView *out) { /* expansion_place_check 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    const ExpansionBuildingSpec *s = expansion_spec(type);
    int xx, yy, dx, dy;
    memset(out, 0, sizeof(*out)); /* 출력값(out) 메모리를 0으로 채움 */
    out->result = CORE_PLACE_BAD_TYPE;
    if (!s || type == CORE_BLD_KEEP || rotation < 0 || rotation > 3)
        return; /* 현재 함수 처리를 끝냄 */
    if (type == CORE_BLD_STALL || type == CORE_BLD_MARKET || type == CORE_BLD_TRADING_POST)
        for (int n = 0; n < w->building_count; n++) {
            const Building *b = w->buildings[n]; /* 건물(b): 초기값으로 w->buildings[n] 이용 */
            if (b->id != ignore && (b->type == CORE_BLD_STALL || b->type == CORE_BLD_MARKET ||
                                    b->type == CORE_BLD_TRADING_POST)) {
                out->result = CORE_PLACE_TRADE_EXISTS; /* out의 결과(result): 코어 place 거래 exists(CORE_PLACE_TRADE_EXISTS) 저장 */
                return; /* 현재 함수 처리를 끝냄 */
            }
        }
    if (core_expansion_build_locked(w) && !(w->test_flags & CORE_TEST_FREE_BUILD)) { /* core_expansion_build_locked(w) && !(w->test_flags & CORE_TEST_FREE_BUILD) 조건에 따라 분기함 */
        out->result = CORE_PLACE_RAID_BUILD_LOCK;
        return; /* 현재 함수 처리를 끝냄 */
    }
    out->w = (rotation & 1) ? s->h : s->w;
    out->h = (rotation & 1) ? s->w : s->h; /* out의 높이(h): (rotation & 1) ? s->w : s->h 저장 */
    memcpy(out->cost, w->defs.buildings[type].cost, sizeof(out->cost));
    if (w->test_flags & CORE_TEST_FREE_BUILD)
        memset(out->cost, 0, sizeof(out->cost)); /* out의 비용(cost) 메모리를 0으로 채움 */
    out->productivity = 100;
    if (s->rank > w->rank && !(w->test_flags & CORE_TEST_UNLOCK_BUILD)) {
        out->result = CORE_PLACE_LOCKED; /* out의 결과(result): 코어 place locked(CORE_PLACE_LOCKED) 저장 */
        return;
    }
    if (x < 1 || y < 1 || x + out->w >= w->grid.width || y + out->h >= w->grid.height) { /* x < 1 || y < 1 || x + out->w >= w->grid.width || y + out->h >= w->grid.height 조건에 따라 분기함 */
        out->result = CORE_PLACE_OUT_OF_BOUNDS;
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (yy = y; yy < y + out->h; yy++)
        for (xx = x; xx < x + out->w; xx++) { /* xx = x부터 xx < x + out->w 동안 반복함 */
            int p = grid_index(&w->grid, xx, yy);
            if (!w->expansion->visible[p]) {
                out->result = CORE_PLACE_NOT_VISIBLE; /* out의 결과(result): 코어 place not 현재시야(CORE_PLACE_NOT_VISIBLE) 저장 */
                return;
            }
            if (w->grid.occupant[p] && w->grid.occupant[p] != ignore) { /* w->grid.occupant[p] && w->grid.occupant[p] != ignore 조건에 따라 분기함 */
                out->result = CORE_PLACE_OCCUPIED;
                return; /* 현재 함수 처리를 끝냄 */
            }
            if (type != CORE_BLD_BRIDGE && w->grid.terrain[p] == CORE_TERRAIN_WATER) {
                out->result = CORE_PLACE_BAD_TERRAIN; /* out의 결과(result): 코어 place bad 지형(CORE_PLACE_BAD_TERRAIN) 저장 */
                return;
            }
            if (w->grid.road[p] && !(s->flags & (CORE_EXP_ROAD | CORE_EXP_GATE))) { /* w->grid.road[p] && !(s->flags & (CORE_EXP_ROAD | CORE_EXP_GATE)) 조건에 따라 분기함 */
                out->result = CORE_PLACE_ROAD_IN_WAY;
                return; /* 현재 함수 처리를 끝냄 */
            }
            if (w->grid.door_count[p] && !(s->flags & CORE_EXP_ROAD) && !(s->flags & CORE_EXP_GATE)) {
                const Building *self = ignore ? entity_find_building(w, ignore) : NULL; /* 건물(self): 초기값으로 ignore ? entity_find_building(w, ignore) : NULL 이용 */
                if (!self || w->grid.door_count[p] > 1 || self->door_x != xx || self->door_y != yy) {
                    out->result = CORE_PLACE_BLOCKS_DOOR;
                    return; /* 현재 함수 처리를 끝냄 */
                }
            }
            if ((s->flags & CORE_EXP_ROAD) && w->grid.road[p] == (type == CORE_BLD_PAVED_ROAD   ? 4 /* (s->flags & CORE_EXP_ROAD) && w->grid.road[p] == (type == CORE_BLD_PAVED_ROAD ? 4 조건에 따라 분기함 */
                                                                  : type == CORE_BLD_STONE_ROAD ? 2
                                                                  : type == CORE_BLD_BRIDGE     ? 3
                                                                                                : 1)) { /* if의 조건식에 : 1)) { 항목을 결합함 */
                out->result = CORE_PLACE_ALREADY_THERE;
                return; /* 현재 함수 처리를 끝냄 */
            }
        }
    if (type == CORE_BLD_PORT || type == CORE_BLD_FISHING_SPOT || type == CORE_BLD_LIGHTHOUSE) { /* type == CORE_BLD_PORT || type == CORE_BLD_FISHING_SPOT || type == CORE_BLD_LIGHTHOUSE 조건에 따라 분기함 */
        Building candidate = {0};
        candidate.x = x;
        candidate.y = y; /* candidate의 세로좌표(y): 세로좌표(y) 저장 */
        candidate.w = out->w;
        candidate.h = out->h;
        int water = expansion_adjacent_water_id(w, &candidate), launch = 0; /* 물(water): 초기값으로 expansion_adjacent_water_id(w, &candidate), launch = 0 이용 */
        for (int ay = y - 1; ay <= y + out->h; ay++)
            for (int ax = x - 1; ax <= x + out->w; ax++)
                if (grid_in_bounds(&w->grid, ax, ay)) { /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                    int dd = (ax < x             ? x - ax
                              : ax >= x + out->w ? ax - x - out->w + 1
                                                 : 0) + /* int dd의 초기값·계산식을 이어 구성함 */
                             (ay < y             ? y - ay
                              : ay >= y + out->h ? ay - y - out->h + 1
                                                 : 0); /* int dd의 초기값·계산식을 이어 구성함 */
                    int p = grid_index(&w->grid, ax, ay);
                    if (dd == 1 && w->grid.terrain[p] == CORE_TERRAIN_WATER &&
                        w->expansion->tiles[p].water_id == water && !w->grid.road[p] && !w->grid.occupant[p]) /* if의 조건식에 w->expansion->tiles[p].water_id == water && !w->grid.road[p] && !w->grid.o… 항목을 결합함 */
                        launch = 1;
                }
        if (!water || !launch || (type == CORE_BLD_LIGHTHOUSE && w->expansion->water_area[water - 1] < 20)) { /* !water || !launch || (type == CORE_BLD_LIGHTHOUSE && w->expansion->water_area[water - 1] < 20) 조건에 따라 분기함 */
            out->result = CORE_PLACE_NEEDS_WATER;
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    if (type == CORE_BLD_IRRIGATED_FARM) { /* type == CORE_BLD_IRRIGATED_FARM 조건에 따라 분기함 */
        int water = 0, radius = type == CORE_BLD_PORT ? 1 : 2;
        for (yy = y - radius; yy < y + out->h + radius; yy++)
            for (xx = x - radius; xx < x + out->w + radius; xx++) { /* xx = x - radius부터 xx < x + out->w + radius 동안 반복함 */
                int ax = xx < x ? x - xx : xx >= x + out->w ? xx - (x + out->w - 1) : 0;
                int ay = yy < y ? y - yy : yy >= y + out->h ? yy - (y + out->h - 1) : 0;
                if (ax + ay <= radius && grid_in_bounds(&w->grid, xx, yy) && /* ax + ay <= radius && grid_in_bounds(&w->grid, xx, yy) && 조건에 따라 분기함 */
                    w->grid.terrain[grid_index(&w->grid, xx, yy)] == CORE_TERRAIN_WATER)
                    water = 1; /* 물(water): 1 저장 */
            }
        if (!water) {
            out->result = CORE_PLACE_NEEDS_WATER; /* out의 결과(result): 코어 place 욕구 물(CORE_PLACE_NEEDS_WATER) 저장 */
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    door(x, y, out->w, out->h, rotation, &dx, &dy); /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    out->door_x = dx;
    out->door_y = dy;
    if (!(s->flags & (CORE_EXP_ROAD | CORE_EXP_WALL | CORE_EXP_GATE))) { /* !(s->flags & (CORE_EXP_ROAD | CORE_EXP_WALL | CORE_EXP_GATE)) 조건에 따라 분기함 */
        int p = grid_index(&w->grid, dx, dy);
        if (!w->grid.cost[p] || (w->grid.occupant[p] && w->grid.occupant[p] != ignore)) {
            out->result = CORE_PLACE_NO_DOOR; /* out의 결과(result): 코어 place no door(CORE_PLACE_NO_DOOR) 저장 */
            return;
        }
        if (w->rank >= 1 && s->rank >= 1 && !w->expansion->connected[p] && /* w->rank >= 1 && s->rank >= 1 && !w->expansion->connected[p] && 조건에 따라 분기함 */
            !(w->test_flags & CORE_TEST_UNLOCK_BUILD)) {
            out->result = CORE_PLACE_UNREACHABLE;
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    if (!ignore && !eco_bank_can_afford(&w->bank, out->cost)) { /* !ignore && !eco_bank_can_afford(&w->bank, out->cost) 조건에 따라 분기함 */
        out->result = CORE_PLACE_CANNOT_AFFORD;
        return; /* 현재 함수 처리를 끝냄 */
    }
    out->result = CORE_PLACE_OK; /* out의 결과(result): 코어 place 성공여부(CORE_PLACE_OK) 저장 */
}
int expansion_place(World *w, int type, int x, int y, int rotation, int *id, int *reason) { /* expansion_place 함수의 처리 범위를 정의함 */
    CorePlacementView p; /* p 저장 공간을 선언함 */
    const ExpansionBuildingSpec *s = expansion_spec(type);
    Building *b;
    int xx, yy; /* 비교가로좌표(xx)·비교세로좌표(yy) 저장 공간을 선언함 */
    expansion_place_check(w, type, x, y, rotation, 0, &p);
    *id = 0;
    *reason = p.result; /* 사유(reason): p의 결과(result) 저장 */
    if (p.result)
        return CORE_ERR_REJECTED;
    if (s->flags & CORE_EXP_ROAD) { /* s->flags & CORE_EXP_ROAD 조건에 따라 분기함 */
        w->grid.road[grid_index(&w->grid, x, y)] = (uint8_t)(type == CORE_BLD_PAVED_ROAD   ? 4
                                                             : type == CORE_BLD_STONE_ROAD ? 2
                                                             : type == CORE_BLD_BRIDGE     ? 3 /* if의 조건식에 : type == CORE_BLD_BRIDGE ? 3 항목을 결합함 */
                                                                                           : 1);
    } else {
        b = entity_add_building(w, type); /* 건물(b): entity_add_building 반환값 저장 */
        if (!b)
            return CORE_ERR_OUT_OF_MEMORY;
        *id = b->id; /* 식별자(id): b의 식별자(id) 저장 */
        b->x = x;
        b->y = y;
        b->w = p.w; /* b의 월드(w): p의 월드(w) 저장 */
        b->h = p.h;
        b->rotation = rotation;
        b->door_x = p.door_x; /* b의 door 가로좌표(door_x): p의 door 가로좌표(door_x) 저장 */
        b->door_y = p.door_y;
        b->hp = w->defs.buildings[type].max_hp;
        b->auto_assign = 1; /* b의 auto 배치(auto_assign): 1 저장 */
        b->state = CORE_BSTATE_CONSTRUCTING;
        if (w->test_flags & CORE_TEST_INSTANT_BUILD) {
            b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
            b->build_progress = w->defs.buildings[type].build_ticks;
            b->completed_day = exp_day(w); /* b의 completed 일(completed_day): 현재 일자 저장 */
        }
        b->mode_day = -1;
        b->crop_year = exp_year(w); /* b의 영역자르기 연도(crop_year): 현재 연도 저장 */
    }
    (void)eco_pay(&w->bank, &w->ledger, p.cost, CORE_LEDGER_CONSTRUCTION);
    if (w->expansion->magic_logs_milli > expansion_bank_have(w, CORE_RES_LOGS)) /* w->expansion->magic_logs_milli > expansion_bank_have(w, CORE_RES_LOGS) 조건에 따라 분기함 */
        w->expansion->magic_logs_milli = expansion_bank_have(w, CORE_RES_LOGS);
    for (yy = y; yy < y + p.h; yy++)
        for (xx = x; xx < x + p.w; xx++) { /* xx = x부터 xx < x + p.w 동안 반복함 */
            int n = grid_index(&w->grid, xx, yy);
            CoreExpansionTileView *t = &w->expansion->tiles[n];
            t->tree_kind = 0; /* t의 나무 종류(tree_kind): 0 저장 */
            t->tree_logs_milli = 0;
            t->regrow_milli = 0;
            if (w->grid.terrain[n] == CORE_TERRAIN_FOREST) /* w->grid.terrain[n] == CORE_TERRAIN_FOREST 조건에 따라 분기함 */
                w->grid.terrain[n] = CORE_TERRAIN_GRASS;
        }
    w->expansion->dirty = 1; /* w->expansion->dirty: 1 저장 */
    expansion_ensure_building_serials(w);
    expansion_rebuild(w);
    events_push_building(&w->events, CORE_EVT_BUILDING_PLACED, *id, type, x, y); /* 사건목록 push 건물 처리에 events_push_building 함수를 이용함 */
    if (w->test_flags & CORE_TEST_INSTANT_BUILD) {
        achievement_note_building(w, type);
        achievement_refresh(w); /* 업적 처리를 갱신함 (achievement_refresh) */
        expansion_capacity(w);
        expansion_assign(w);
        expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int service_cell(const World *w, const Building *b) { /* service 칸 관련 처리를 수행함 */
    if (expansion_spec(b->type)->flags & CORE_EXP_GATE) /* expansion_spec(b->type)->flags & CORE_EXP_GATE 조건에 따라 분기함 */
        return grid_index(&w->grid, b->x, b->y);
    if (expansion_spec(b->type)->flags & CORE_EXP_WALL)
        return -1; /* -1 반환 */
    return grid_in_bounds(&w->grid, b->door_x, b->door_y) ? grid_index(&w->grid, b->door_x, b->door_y) : -1;
}
static int connection_removal_allowed(World *w, int road, Building *gate) { /* connection_removal_allowed 함수의 처리 범위를 정의함 */
    ExpansionState *e = w->expansion;
    uint8_t *before;
    int i, old = road >= 0 ? w->grid.road[road] : 0, state = gate ? gate->state : 0, reject = 0; /* int i, old: road >= 0 ? w->grid.road[road] : 0, state = gate ? gate->state : 0, rejec… 저장 */
    before = (uint8_t *)mem_calloc((size_t)w->building_count, 1);
    if (!before)
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        int cell = service_cell(w, b); /* 칸(cell): 초기값으로 service_cell 반환값 이용 */
        if (b != gate && (b->state == CORE_BSTATE_ACTIVE || b->state == CORE_BSTATE_CONSTRUCTING) &&
            expansion_spec(b->type)->rank > 0 &&
            !(expansion_spec(b->type)->flags & (CORE_EXP_WALL | CORE_EXP_GATE)) && cell >= 0) /* expansion_spec 호출의 후속 인자를 지정함: !(expansion_spec(b->type)->flags & (CORE_EXP_WALL | CORE_EXP_GATE)) &… */
            before[i] = e->connected[cell];
    }
    if (road >= 0) /* road >= 0 조건에 따라 분기함 */
        w->grid.road[road] = 0;
    if (gate)
        gate->state = CORE_BSTATE_RUINED; /* gate의 상태(state): 코어 bstate ruined(CORE_BSTATE_RUINED) 저장 */
    expansion_rebuild(w);
    for (i = 0; i < w->building_count; i++)
        if (before[i]) { /* before[i] 조건에 따라 분기함 */
            int cell = service_cell(w, w->buildings[i]);
            if (cell < 0 || !e->connected[cell])
                reject = 1; /* reject: 1 저장 */
        }
    if (road >= 0)
        w->grid.road[road] = (uint8_t)old; /* w->grid.road[road]: (uint8_t)old 저장 */
    if (gate)
        gate->state = state;
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    mem_free(before);
    return reject ? CORE_ERR_REJECTED : CORE_OK; /* reject ? CORE_ERR_REJECTED : CORE_OK 반환 */
}
int expansion_remove_road(World *w, int x, int y) { /* 도로 처리를 제거함 */
    int p, rc; /* p·rc 저장 공간을 선언함 */
    if (!grid_in_bounds(&w->grid, x, y))
        return CORE_ERR_INVALID_ARG;
    p = grid_index(&w->grid, x, y); /* p: 격자 인덱스 저장 */
    if (!w->grid.road[p])
        return CORE_ERR_NOT_FOUND;
    rc = connection_removal_allowed(w, p, NULL); /* rc: connection_removal_allowed 반환값 저장 */
    if (rc != CORE_OK)
        return rc;
    w->grid.road[p] = 0; /* w->grid.road[p]: 0 저장 */
    expansion_rebuild(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
int expansion_person_protected(const World *w, const Villager *v) { /* 주민 보호구역 관련 처리를 수행함 */
    const Building *inside = v->inside_building ? entity_find_building(w, v->inside_building) : NULL; /* 건물(inside): 초기값으로 v->inside_building ? entity_find_building(w, v->inside_building) : NULL 이용 */
    int x = inside ? inside->x : v->current_x_milli / 1000,
        y = inside ? inside->y : v->current_y_milli / 1000;
    return grid_in_bounds(&w->grid, x, y) && w->expansion->protected_cells[grid_index(&w->grid, x, y)]; /* grid_in_bounds(&w->grid, x, y) && w->expansion->protected_cells[grid_inde… 반환 */
}
Building *expansion_refuge(World *w, const Villager *v, int *x, int *y) { /* expansion_refuge: 주민이 대피할 수 있는 가까운 보호 지점을 찾음 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    Grid *g = &w->grid;
    Building *keep = world_keep(w);
    int head = 0, tail = 0, start, i; /* 앞위치(head): 초기값으로 0, tail = 0, start, i 이용 */
    *x = keep ? keep->door_x : w->keep_x;
    *y = keep ? keep->door_y : w->keep_y;
    if (!e->protected_area) /* e의 보호구역 area(protected_area) 값이 비어 있는지 확인함 */
        return keep;
    if (!grid_in_bounds(g, v->current_x_milli / 1000, v->current_y_milli / 1000))
        return keep; /* 건물(keep) 반환 */
    start = grid_index(g, v->current_x_milli / 1000, v->current_y_milli / 1000);
    memset(g->scratch_mark, 0, (size_t)e->cells);
    g->scratch_mark[start] = 1; /* g->scratch_mark[start]: 1 저장 */
    g->scratch_queue[tail++] = start;
    while (head < tail) {
        int p = g->scratch_queue[head++], k; /* p: 초기값으로 g->scratch_queue[head++], k 이용 */
        if (e->protected_cells[p] && g->cost[p] && g->block[p] != GRID_BLOCK_WALL) {
            *x = p % g->width;
            *y = p / g->width; /* 세로좌표(y): p / g->width 저장 */
            for (i = 0; i < w->building_count; i++) {
                Building *b = w->buildings[i];
                if (b->state == CORE_BSTATE_ACTIVE && /* b->state == CORE_BSTATE_ACTIVE && 조건으로 완공·가동 상태를 구분함 */
                    !(expansion_spec(b->type)->flags & (CORE_EXP_OUTDOOR | CORE_EXP_WALL | CORE_EXP_GATE)) &&
                    b->door_x == *x && b->door_y == *y)
                    return b; /* 건물(b) 반환 */
            }
            return NULL; /* 널 포인터 반환 */
        }
        for (k = 0; k < 4; k++) {
            int xx = p % g->width + DX[k], yy = p / g->width + DY[k], n; /* 비교가로좌표(xx): 초기값으로 p % g->width + DX[k], yy = p / g->width + DY[k], n 이용 */
            if (!grid_in_bounds(g, xx, yy))
                continue;
            n = grid_index(g, xx, yy); /* n: 격자 인덱스 저장 */
            if (!g->scratch_mark[n] && g->cost[n] && g->block[n] != GRID_BLOCK_WALL) {
                g->scratch_mark[n] = 1;
                g->scratch_queue[tail++] = n; /* g->scratch_queue[tail++]: n 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return keep;
}
CORE_API int32_t core_expansion_copy_protection(const CoreWorld *w, uint8_t *out, int32_t capacity) { /* 보호구역 처리를 복사함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    if (capacity < w->expansion->cells)
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    memcpy(out, w->expansion->protected_cells, (size_t)w->expansion->cells);
    return CORE_OK; /* 성공 코드를 반환함 */
}
int expansion_demolish(World *w, Building *b) { /* 철거 관련 처리를 수행함 */
    int r; /* r 저장 공간을 선언함 */
    if (b->type == CORE_BLD_KEEP)
        return CORE_ERR_REJECTED;
    if (expansion_spec(b->type)->flags & CORE_EXP_GATE) { /* expansion_spec(b->type)->flags & CORE_EXP_GATE 조건에 따라 분기함 */
        int rc = connection_removal_allowed(w, -1, b);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
    }
    for (r = 0; r < CORE_RES_COUNT; r++)
        (void)expansion_bank_add(w, r, w->defs.buildings[b->type].cost[r] * 500, CORE_LEDGER_CONSTRUCTION); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    for (r = 0; r < w->expansion->animal_count; r++)
        if (w->expansion->animals[r].owner == b->id) {
            w->expansion->animals[r].alive = 0; /* w->expansion->animals[r].alive: 0 저장 */
            w->expansion->animals[r].owner = 0;
        }
    for (r = 0; r < w->villager_count; r++) /* r = 0부터 r < w->villager_count 동안 반복함 */
        if (w->villagers[r]->inside_building == b->id)
            w->villagers[r]->inside_building = 0;
    entity_remove_building(w, b); /* 건물 처리를 제거함 (entity_remove_building) */
    w->expansion->dirty = 1;
    expansion_rebuild(w);
    expansion_capacity(w); /* 건물·연구를 반영한 자원 저장 상한을 갱신함 */
    expansion_assign(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_can_place_rotated(const CoreWorld *w, int32_t type, int32_t x, int32_t y, int32_t rot, /* place rotated 처리를 가능 여부를 판정함 */
                                        CorePlacementView *out) { /* core_can_place_rotated 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    expansion_place_check(w, type, x, y, rot, 0, out);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_place_rotated(CoreWorld *w, int32_t type, int32_t x, int32_t y, int32_t rot, /* rotated 처리를 배치함 */
                                    int32_t *id, int32_t *reason) { /* core_place_rotated 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int a, b;
    if (!w)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    return expansion_place(w, type, x, y, rot, id ? id : &a, reason ? reason : &b); /* expansion_place 반환값 반환 */
}
CORE_API int32_t core_rotate_building(CoreWorld *w, int32_t id, int32_t rot, int32_t *reason) { /* rotate 건물 관련 처리를 수행함 */
    Building *b; /* 건물(b) 저장 공간을 선언함 */
    CorePlacementView p;
    if (!w)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    b = entity_find_building(w, id); /* 건물(b): 식별자로 찾은 건물 저장 */
    if (!b)
        return CORE_ERR_NOT_FOUND;
    if (b->type == CORE_BLD_KEEP) { /* b->type == CORE_BLD_KEEP 조건에 따라 분기함 */
        if (reason)
            *reason = CORE_PLACE_BAD_TYPE;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    expansion_place_check(w, b->type, b->x, b->y, rot, b->id, &p);
    if (reason) /* reason 조건에 따라 분기함 */
        *reason = p.result;
    if (p.result)
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    if (b->state == CORE_BSTATE_ACTIVE &&
        w->expansion->connected[grid_index(&w->grid, b->door_x, b->door_y)] &&
        !w->expansion->connected[grid_index(&w->grid, p.door_x, p.door_y)]) { /* if의 조건식에 !w->expansion->connected[grid_index(&w->grid, p.door_x, p.door_y)]) { 항목을 결합함 */
        if (reason)
            *reason = CORE_PLACE_BLOCKS_PATH;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    b->rotation = rot;
    b->w = p.w; /* b의 월드(w): p의 월드(w) 저장 */
    b->h = p.h;
    b->door_x = p.door_x;
    b->door_y = p.door_y; /* b의 door 세로좌표(door_y): p의 door 세로좌표(door_y) 저장 */
    w->expansion->dirty = 1;
    expansion_rebuild(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_copy_tiles(const CoreWorld *w, CoreExpansionTileView *out, int32_t cap) { /* 타일목록 처리를 복사함 */
    if (!w || !out) /* 월드(w)·타일 정보(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (cap < w->expansion->cells)
        return CORE_ERR_BUFFER_TOO_SMALL;
    memcpy(out, w->expansion->tiles, (size_t)w->expansion->cells * sizeof(*out)); /* w->expansion->tiles 내용을 타일 정보(out)로 복사함 */
    return CORE_OK;
}
CORE_API int32_t core_expansion_copy_visibility(const CoreWorld *w, uint8_t *out, int32_t cap) { /* 가시도 처리를 복사함 */
    int i;
    if (!w || !out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    if (cap < w->expansion->cells) /* cap < w->expansion->cells 조건에 따라 분기함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    for (i = 0; i < w->expansion->cells; i++)
        out[i] = (uint8_t)(w->expansion->visible[i] ? 2 : w->expansion->tiles[i].explored ? 1 : 0); /* out[i]: (uint8_t)(w->expansion->visible[i] ? 2 : w->expansion->tiles[i].explored … 저장 */
    return CORE_OK;
}
CORE_API int32_t core_expansion_report_position(CoreWorld *w, int32_t id, int32_t x, int32_t y) { /* 보고서 위치 관련 처리를 수행함 */
    Villager *v;
    if (!w)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    v = entity_find_villager(w, id); /* 주민(v): 식별자로 찾은 주민 저장 */
    if (!v)
        return CORE_ERR_NOT_FOUND;
    if (x < 0 || y < 0 || x >= w->grid.width * 1000 || y >= w->grid.height * 1000) /* x < 0 || y < 0 || x >= w->grid.width * 1000 || y >= w->grid.height * 1000 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    v->current_x_milli = x;
    v->current_y_milli = y; /* v의 현재 세로좌표 천분단위(current_y_milli): 세로좌표(y) 저장 */
    return CORE_OK;
}
CORE_API int32_t core_expansion_spotted(CoreWorld *w, int32_t x, int32_t y) { /* core_expansion_spotted 함수의 처리 범위를 정의함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || !grid_in_bounds(&w->grid, x, y)) /* !w->expansion || !grid_in_bounds(&w->grid, x, y) 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if (!w->expansion->visible[grid_index(&w->grid, x, y)])
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    expansion_raid_discover(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_fire(CoreWorld *w, int32_t id) { /* 불꽃 관련 처리를 수행함 */
    Building *b; /* 건물(b) 저장 공간을 선언함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    b = entity_find_building(w, id); /* 건물(b): 식별자로 찾은 건물 저장 */
    if (!b)
        return CORE_ERR_NOT_FOUND;
    if (!w->expansion || b->state != CORE_BSTATE_ACTIVE || /* !w->expansion || b->state != CORE_BSTATE_ACTIVE || 조건으로 완공·가동 상태를 구분함 */
        (b->type != CORE_BLD_KEEP && !expansion_working_count(w, b)) ||
        (!expansion_spec(b->type)->attack && b->type != CORE_BLD_KEEP))
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    if (b->type == CORE_BLD_ARCANE_TOWER && b->shots % 3 == 0) {
        int cost = expansion_has_research(w, 22) ? 900 : 1000;
        if (expansion_bank_have(w, CORE_RES_MANA) < cost) /* expansion_bank_have(w, CORE_RES_MANA) < cost 조건에 따라 분기함 */
            return CORE_ERR_REJECTED;
        (void)expansion_bank_add(w, CORE_RES_MANA, -cost, CORE_LEDGER_PRODUCTION); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    }
    if (expansion_tower(b->type))
        for (int i = 0; i < b->worker_count; i++) /* int i = 0부터 i < b->worker_count 동안 반복함 */
            if (expansion_working_present(w, b, b->workers[i])) {
                b->combat_guard_id = b->workers[i]->id;
                b->combat_until_tick = w->clock.tick + 6; /* b의 교전 until 틱(combat_until_tick): w->clock.tick + 6 저장 */
                break;
            }
    b->shots++; /* b의 발사체목록(shots)를 1 증가시킴 */
    return CORE_OK;
}
CORE_API int32_t core_place_line_rotated(CoreWorld *w, int32_t type, int32_t x0, int32_t y0, int32_t x1, /* 줄 rotated 처리를 배치함 */
                                         int32_t y1, int32_t rotation, int32_t *placed, int32_t *reason) {
    int x = x0, y = y0, n = 0, last = 0, steps = 0;
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || !s || !(s->flags & (CORE_EXP_ROAD | CORE_EXP_WALL | CORE_EXP_GATE)) || /* !w->expansion || !s || !(s->flags & (CORE_EXP_ROAD | CORE_EXP_WALL | CORE_EXP_GATE)) || 조건에 따라 분기함 */
        rotation < 0 || rotation > 3)
        return CORE_ERR_INVALID_ARG;
    for (;;) { /* 종료 조건 없이 반복함 */
        int id = 0, why = 0, rc = expansion_place(w, type, x, y, rotation, &id, &why);
        if (rc == CORE_ERR_OUT_OF_MEMORY) {
            if (placed) /* placed 조건에 따라 분기함 */
                *placed = n;
            return rc; /* rc 반환 */
        }
        if (rc == CORE_OK)
            n++; /* n를 1 증가시킴 */
        else if (why != CORE_PLACE_ALREADY_THERE && !last)
            last = why;
        if ((x == x1 && y == y1) || ++steps >= 256 || why == CORE_PLACE_CANNOT_AFFORD) /* (x == x1 && y == y1) || ++steps >= 256 || why == CORE_PLACE_CANNOT_AFFORD 조건에 따라 분기함 */
            break;
        if (x != x1)
            x += x1 > x ? 1 : -1; /* 가로좌표(x): x1 > x ? 1 : -1 더함 */
        else
            y += y1 > y ? 1 : -1; /* 세로좌표(y): y1 > y ? 1 : -1 더함 */
    }
    if (placed)
        *placed = n; /* placed: n 저장 */
    if (reason)
        *reason = last;
    return n || !last ? CORE_OK : CORE_ERR_REJECTED; /* n || !last ? CORE_OK : CORE_ERR_REJECTED 반환 */
}
