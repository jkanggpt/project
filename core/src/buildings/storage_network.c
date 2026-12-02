/* expansion_hubs.c — 같은 이동 비용을 쓰는 공유 은행 방문 경로 */
#include "expansion.h"
#include <limits.h>

static int step_cost(const World *w, int i) { /* 단계 비용 관련 처리를 수행함 */
    int cost = w->grid.cost[i];
    return cost == CORE_COST_GATE ? 201 : cost == CORE_COST_WALL ? 0 : cost == 33 ? 100 : cost * 3; /* cost == CORE_COST_GATE ? 201 : cost == CORE_COST_WALL ? 0 : cost == 33 ? … 반환 */
}
static void heap_swap(ExpansionState *e, int a, int b) { /* 힙 swap 관련 처리를 수행함 */
    int p = e->route_heap[a]; /* p: 초기값으로 e->route_heap[a] 이용 */
    e->route_heap[a] = e->route_heap[b];
    e->route_heap[b] = p;
    e->route_heap_pos[e->route_heap[a]] = a; /* e->route_heap_pos[e->route_heap[a]]: a 저장 */
    e->route_heap_pos[p] = b;
}
static void route(World *w, int x, int y) { /* 이동경로 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int i, size = 0, start = grid_index(&w->grid, x, y); /* int i, size: 0, start = grid_index(&w->grid, x, y) 저장 */
    for (i = 0; i < e->cells; i++) {
        e->route_distance[i] = INT_MAX;
        e->route_heap_pos[i] = -1; /* e->route_heap_pos[i]: -1 저장 */
    }
    e->route_distance[start] = 0;
    e->route_heap[size++] = start; /* e->route_heap[size++]: 시작점(start) 저장 */
    e->route_heap_pos[start] = 0;
    while (size) {
        int p = e->route_heap[0], k, at = 0; /* p: 초기값으로 e->route_heap[0], k, at = 0 이용 */
        e->route_heap_pos[p] = -2;
        if (--size) {
            e->route_heap[0] = e->route_heap[size]; /* e->route_heap[0]: e->route_heap[size] 저장 */
            e->route_heap_pos[e->route_heap[0]] = 0;
        }
        for (;;) { /* 종료 조건 없이 반복함 */
            int child = at * 2 + 1;
            if (child >= size)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            if (child + 1 < size &&
                e->route_distance[e->route_heap[child + 1]] < e->route_distance[e->route_heap[child]])
                child++; /* child를 1 증가시킴 */
            if (e->route_distance[e->route_heap[at]] <= e->route_distance[e->route_heap[child]])
                break;
            heap_swap(e, at, child); /* 힙 swap 처리에 heap_swap 함수를 이용함 */
            at = child;
        }
        for (k = 0; k < 4; k++) { /* k = 0부터 k < 4 동안 반복함 */
            int xx = p % w->grid.width + dx[k], yy = p / w->grid.width + dy[k], n, c, next;
            if (!grid_in_bounds(&w->grid, xx, yy))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            n = grid_index(&w->grid, xx, yy);
            c = step_cost(w, n);
            if (!c || e->route_heap_pos[n] == -2) /* !c || e->route_heap_pos[n] == -2 조건에 따라 분기함 */
                continue;
            next = e->route_distance[p] + c;
            if (next >= e->route_distance[n]) /* next >= e->route_distance[n] 조건에 따라 분기함 */
                continue;
            e->route_distance[n] = next;
            at = e->route_heap_pos[n]; /* at: e->route_heap_pos[n] 저장 */
            if (at < 0) {
                at = size++;
                e->route_heap[at] = n; /* e->route_heap[at]: n 저장 */
                e->route_heap_pos[n] = at;
            }
            while (at > 0) { /* at > 0인 동안 반복함 */
                int parent = (at - 1) / 2;
                if (e->route_distance[e->route_heap[parent]] <= e->route_distance[n])
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                heap_swap(e, at, parent);
                at = parent; /* at: 이전경로(parent) 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
static int suitable(const World *w, const Building *b, int food) { /* suitable 함수의 처리 범위를 정의함 */
    int p; /* p 저장 공간을 선언함 */
    if (b->state != CORE_BSTATE_ACTIVE)
        return 0;
    if (b->type != CORE_BLD_KEEP && b->type != CORE_BLD_WAREHOUSE && b->type != CORE_BLD_LOGISTICS && /* b->type != CORE_BLD_KEEP && b->type != CORE_BLD_WAREHOUSE && b->type != CORE_BLD_LOGISTICS && 조건에 따라 분기함 */
        !(food && b->type == CORE_BLD_GRANARY))
        return 0;
    p = grid_index(&w->grid, b->door_x, b->door_y); /* p: 격자 인덱스 저장 */
    if (b->type != CORE_BLD_KEEP && !w->expansion->connected[p])
        return 0;
    return !w->expansion->alarm || b->type == CORE_BLD_KEEP || w->expansion->protected_cells[p]; /* !w->expansion->alarm || b->type == CORE_BLD_KEEP || w->expansion->protect… 반환 */
}
Building *expansion_hub(World *w, Villager *v, int food, Building *job) { /* expansion_hub 함수의 처리 범위를 정의함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    Building *best = NULL, *old = entity_find_building(w, v->hub_id), *keep = world_keep(w);
    int i, bestcost = INT_MAX, oldcost = INT_MAX, manorcost = INT_MAX;
    int kind = food + 1 + (e->alarm ? 4 : 0), jobid = job ? job->id : 0; /* 종류(kind): 초기값으로 food + 1 + (e->alarm ? 4 : 0), jobid = job ? job->id : 0 이용 */
    if (v->hub_revision == w->grid.cost_rev && v->hub_kind == kind && v->hub_job == jobid && old &&
        suitable(w, old, food))
        return old; /* 이전값(old) 반환 */
    route(w, v->current_x_milli / 1000, v->current_y_milli / 1000);
    if (job) {
        for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
            Building *b = w->buildings[i];
            e->queue[i] = e->route_distance[grid_index(&w->grid, b->door_x, b->door_y)]; /* e->queue[i]: e->route_distance[grid_index(&w->grid, b->door_x, b->door_y)] 저장 */
        }
        route(w, job->door_x, job->door_y); /* 이동경로 처리에 route 함수를 이용함 */
    }
    /* 지도 경로는 재사용 배열 한 벌로 계산하며 건물 수만큼의 작은 임시 비용만 보관합니다. */
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        int cost; /* 비용(cost) 저장 공간을 선언함 */
        if (!suitable(w, b, food))
            continue;
        cost = e->route_distance[grid_index(&w->grid, b->door_x, b->door_y)]; /* 비용(cost): e->route_distance[grid_index(&w->grid, b->door_x, b->door_y)] 저장 */
        if (job)
            cost = cost == INT_MAX || e->queue[i] == INT_MAX ? INT_MAX : cost + e->queue[i];
        if (b == keep) /* b == keep 조건에 따라 분기함 */
            manorcost = cost;
        if (b == old)
            oldcost = cost; /* oldcost: 비용(cost) 저장 */
        if (cost < bestcost || (cost == bestcost && best && b->id < best->id)) {
            best = b;
            bestcost = cost; /* bestcost: 비용(cost) 저장 */
        }
    }
    if (old && suitable(w, old, food) && oldcost < INT_MAX && /* old && suitable(w, old, food) && oldcost < INT_MAX && 조건에 따라 분기함 */
        (int64_t)oldcost * 100 <= (int64_t)bestcost * 105)
        best = old;
    if (best && manorcost < INT_MAX && bestcost < manorcost) /* best && manorcost < INT_MAX && bestcost < manorcost 조건에 따라 분기함 */
        e->saved_travel_ticks += (manorcost - bestcost) / 300;
    v->hub_id = best ? best->id : 0;
    v->hub_revision = w->grid.cost_rev; /* v의 hub 개정번호(hub_revision): w->grid.cost_rev 저장 */
    v->hub_kind = kind;
    v->hub_job = jobid;
    return best; /* 건물(best) 반환 */
}
int expansion_terrain_cost_at(const World *w, int i) { /* 지형 비용 at 관련 처리를 수행함 */
    static const uint8_t costs[10] = {100, 108, 113, 130, 112, 118, 108, 0, 135, 103}; /* costs[10]: 배열·구조체 초기 항목을 지정함 */
    int base = grid_expected_cost(&w->grid, i);
    if (w->grid.block[i] || !base)
        return base; /* 기준값(base) 반환 */
    int road = w->grid.road[i];
    return road == 4 ? 33 : road == 3 ? 80 : road == 2 ? 50 : road ? 67 : costs[w->expansion->tiles[i].biome]; /* road == 4 ? 33 : road == 3 ? 80 : road == 2 ? 50 : road ? 67 : costs[w->e… 반환 */
}
void expansion_terrain_costs(World *w) { /* 지형 costs 관련 처리를 수행함 */
    for (int i = 0; i < w->expansion->cells; i++) /* int i = 0부터 i < w->expansion->cells 동안 반복함 */
        w->grid.cost[i] = (uint8_t)expansion_terrain_cost_at(w, i);
}
