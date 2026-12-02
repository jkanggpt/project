/* expansion_services_world.c — 새 지도만 생성하며 옛 지도는 점토층만 한 번
 * 보정합니다. */
#include "expansion.h"
#include "mem.h"
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>

uint32_t expansion_map_hash(int seed, int x, int y) { /* 지도 해시 관련 처리를 수행함 */
    uint32_t n = (uint32_t)seed * 2654435761u + (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; /* n: 초기값으로 (uint32_t)seed * 2654435761u + (uint32_t)x * 374761393u + (uint32_t)y * 6… 이용 */
    n = (n ^ (n >> 13)) * 1274126177u;
    return n ^ (n >> 16); /* n ^ (n >> 16) 반환 */
}
#define PATCHES 18
static int patch_cost(const World *w, int x, int y, int cx, int cy, int index, int attempt) { /* patch 비용 관련 처리를 수행함 */
    int wx = (int)(expansion_map_hash(w->seed, x / 6, y / 6) % 7) - 3;
    int wy = (int)(expansion_map_hash(w->seed + 17, x / 7, y / 7) % 7) - 3;
    int dx = x + wx - cx, dy = y + wy - cy; /* 가로차이(dx): 초기값으로 x + wx - cx, dy = y + wy - cy 이용 */
    int axis = 80 + (int)(expansion_map_hash(w->seed, index, attempt + 91) % 41);
    return (dx * dx * axis + dy * dy * (200 - axis)) / 100; /* (dx * dx * axis + dy * dy * (200 - axis)) / 100 반환 */
}
int expansion_generate_biomes(World *w) { /* biomes 처리를 생성함 */
    static const int kinds[PATCHES] = {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 6, 8, 9, 9}; /* kinds[PATCHES]: 배열·구조체 초기 항목을 지정함 */
    static const int shares[10] = {23, 18, 12, 12, 9, 7, 5, 0, 5, 9},
                     pieces[10] = {3, 3, 3, 2, 2, 1, 1, 0, 1, 2};
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int *owner = e->route_distance, *best_map = e->route_heap;
    int best_error = INT32_MAX;
    int *costs = mem_malloc((size_t)e->cells * PATCHES * sizeof(int)); /* costs: 초기값으로 mem_malloc 반환값 이용 */
    if (!costs)
        return CORE_ERR_OUT_OF_MEMORY;
    for (int attempt = 0; attempt < 8; attempt++) { /* int attempt = 0부터 attempt < 8 동안 반복함 */
        int cx[PATCHES], cy[PATCHES], bias[PATCHES] = {0}, counts[PATCHES] = {0};
        cx[0] = w->keep_x;
        cy[0] = w->keep_y; /* cy[0]: w의 영주관 세로좌표(keep_y) 저장 */
        for (int k = 1; k < PATCHES; k++)
            for (int trial = 0; trial < 4000; trial++) {
                uint32_t n = expansion_map_hash(w->seed, k * 4001 + trial, attempt + 31); /* n: 초기값으로 expansion_map_hash 반환값 이용 */
                int x = 7 + (int)(n % (unsigned)(w->grid.width - 14)),
                    y = 7 + (int)((n >> 16) % (unsigned)(w->grid.height - 14)), valid = 1;
                for (int q = 0; q < k; q++) { /* int q = 0부터 q < k 동안 반복함 */
                    int dx = x - cx[q], dy = y - cy[q], minimum = kinds[k] == kinds[q] ? 25 : 18;
                    if (dx * dx + dy * dy < minimum * minimum)
                        valid = 0; /* 유효여부(valid): 0 저장 */
                }
                if (valid || trial == 3999) {
                    cx[k] = x; /* cx[k]: 가로좌표(x) 저장 */
                    cy[k] = y;
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
            }
        for (int p = 0; p < e->cells; p++) /* int p = 0부터 p < e->cells 동안 반복함 */
            for (int k = 0; k < PATCHES; k++)
                costs[p * PATCHES + k] =
                    patch_cost(w, p % w->grid.width, p / w->grid.width, cx[k], cy[k], k, attempt); /* patch 비용 처리에 patch_cost 함수를 이용함 */
        for (int iteration = 0; iteration < 24; iteration++) {
            memset(counts, 0, sizeof(counts));
            for (int p = 0; p < e->cells; p++) { /* int p = 0부터 p < e->cells 동안 반복함 */
                int chosen = 0, score = INT32_MAX;
                for (int k = 0; k < PATCHES; k++) {
                    int d = costs[p * PATCHES + k] - bias[k]; /* d: 초기값으로 costs[p * PATCHES + k] - bias[k] 이용 */
                    if (d < score) {
                        score = d;
                        chosen = k; /* chosen: k 저장 */
                    }
                }
                owner[p] = chosen; /* owner[p]: chosen 저장 */
                counts[chosen]++;
            }
            int error = 0; /* 오류(error): 초기값으로 0 이용 */
            for (int k = 0; k < PATCHES; k++) {
                int target = e->cells * shares[kinds[k]] / (100 * pieces[kinds[k]]);
                int diff = target - counts[k]; /* diff: 초기값으로 target - counts[k] 이용 */
                error += abs(diff);
                bias[k] += diff / 3; /* bias[k]: diff / 3 더함 */
            }
            if (error < e->cells / 100)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        int total[10] = {0}, largest[10] = {0}, components[10] = {0};
        for (int p = 0; p < e->cells; p++) { /* int p = 0부터 p < e->cells 동안 반복함 */
            int kind = kinds[owner[p]], x = p % w->grid.width, y = p / w->grid.width, cut = 0;
            static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
            for (int d = 0; d < 4; d++) { /* int d = 0부터 d < 4 동안 반복함 */
                int xx = x + dx[d], yy = y + dy[d];
                if (grid_in_bounds(&w->grid, xx, yy)) {
                    int q = owner[grid_index(&w->grid, xx, yy)]; /* q: 초기값으로 owner[grid_index(&w->grid, xx, yy)] 이용 */
                    if (q != owner[p] && kinds[q] == kind)
                        cut = 1; /* 절단(cut): 1 저장 */
                }
            }
            if (cut) { /* cut 조건에 따라 분기함 */
                int score = INT32_MAX;
                for (int k = 0; k < PATCHES; k++)
                    if (kinds[k] != kind) { /* kinds[k] != kind 조건에 따라 분기함 */
                        int d = patch_cost(w, x, y, cx[k], cy[k], k, attempt) - bias[k];
                        if (d < score) {
                            score = d; /* 점수(score): d 저장 */
                            e->queue[p] = kinds[k]; /* e->queue[p]: kinds[k] 저장 */
                        }
                    }
            } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                e->queue[p] = kind;
            if (exp_dist(x, y, w->keep_x, w->keep_y) <= 9)
                e->queue[p] = CORE_BIOME_GRASS; /* e->queue[p]: 코어 바이옴 grass(CORE_BIOME_GRASS) 저장 */
            total[e->queue[p]]++;
        }
        /* 연결 성분의 면적으로 단일 거대 초원/숲과 잡음을 검출합니다. */
        memset(w->grid.scratch_mark, 0, (size_t)e->cells);
        int *front = e->route_heap_pos;
        for (int p = 0; p < e->cells; p++) /* int p = 0부터 p < e->cells 동안 반복함 */
            if (!w->grid.scratch_mark[p]) {
                int head = 0, tail = 0, kind = e->queue[p];
                front[tail++] = p; /* front[tail++]: p 저장 */
                w->grid.scratch_mark[p] = 1;
                while (head < tail) {
                    int q = front[head++], x = q % w->grid.width, y = q / w->grid.width; /* q: 초기값으로 front[head++], x = q % w->grid.width, y = q / w->grid.width 이용 */
                    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                    for (int d = 0; d < 4; d++) {
                        int xx = x + dx[d], yy = y + dy[d]; /* 비교가로좌표(xx): 초기값으로 x + dx[d], yy = y + dy[d] 이용 */
                        if (!grid_in_bounds(&w->grid, xx, yy))
                            continue;
                        int n = grid_index(&w->grid, xx, yy); /* n: 초기값으로 격자 인덱스 이용 */
                        if (!w->grid.scratch_mark[n] && e->queue[n] == kind) {
                            w->grid.scratch_mark[n] = 1;
                            front[tail++] = n; /* front[tail++]: n 저장 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                if (tail >= 12) {
                    components[kind]++;
                    if (tail > largest[kind]) /* tail > largest[kind] 조건에 따라 분기함 */
                        largest[kind] = tail; /* largest[kind]: 뒤위치(tail) 저장 */
                }
            }
        int error = 0; /* 오류(error): 초기값으로 0 이용 */
        for (int k = 0; k < 10; k++)
            if (k != CORE_BIOME_LAKE)
                error += abs(total[k] * 100 - e->cells * shares[k]); /* 오류(error): 정수 절댓값 더함 */
        for (int k = 0; k < 2; k++)
            if (components[k] < 2 || largest[k] * 100 > total[k] * 60)
                error += e->cells * 100; /* 오류(error): e->cells * 100 더함 */
        if (error < best_error) {
            best_error = error;
            memcpy(best_map, e->queue, (size_t)e->cells * sizeof(int)); /* e의 대기열(queue) 내용을 최선값 지도(best_map)로 복사함 */
        }
        if (error < e->cells * 6)
            break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    for (int p = 0; p < e->cells; p++)
        e->tiles[p].biome = best_map[p]; /* e->tiles[p].biome: best_map[p] 저장 */
    mem_free(costs);
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int protected_start(const World *w, int x, int y) { /* 보호구역 처리를 시작함 */
    int dx = x - w->keep_x, dy = y - w->keep_y; /* 가로차이(dx): 초기값으로 x - w->keep_x, dy = y - w->keep_y 이용 */
    return exp_dist(x, y, w->keep_x, w->keep_y) <= 12 || (dx >= 9 && dx <= 15 && abs(dy) <= 3) ||
           exp_dist(dx, dy, -10, -8) <= 2 || exp_dist(dx, dy, 20, -4) <= 2 ||
           w->grid.occupant[grid_index(&w->grid, x, y)] || (x == w->keep_x && y == w->keep_y + 2); /* exp_dist 호출의 후속 인자를 지정함: w->grid.occupant[grid_index(&w->grid, x, y)] || (x == w->keep_x && y … */
}
static int lake_cell(const World *w, int x, int y) { /* 호수 칸 관련 처리를 수행함 */
    if (x < 2 || y < 2 || x >= w->grid.width - 2 || y >= w->grid.height - 2 || protected_start(w, x, y)) /* x < 2 || y < 2 || x >= w->grid.width - 2 || y >= w->grid.height - 2 || protected_start(w, x, y) 조건에 따라 분기함 */
        return 0;
    for (int yy = y - 2; yy <= y + 2; yy++)
        for (int xx = x - 2; xx <= x + 2; xx++) /* int xx = x - 2부터 xx <= x + 2 동안 반복함 */
            if (exp_dist(xx, yy, x, y) <= 2 &&
                w->grid.terrain[grid_index(&w->grid, xx, yy)] == CORE_TERRAIN_WATER)
                return 0; /* 0 반환 */
    return 1;
}
static int grow_lake(World *w, int cx, int cy, int area, int index, int *remaining, int tolerance) { /* grow 호수 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    int count = 0, tail = 1;
    int *front = e->queue, *picked = e->route_heap; /* front: 초기값으로 e->queue, *picked = e->route_heap 이용 */
    memset(w->grid.scratch_mark, 0, (size_t)e->cells);
    front[0] = grid_index(&w->grid, cx, cy);
    w->grid.scratch_mark[front[0]] = 1; /* w->grid.scratch_mark[front[0]]: 1 저장 */
    int axis = 65 + (int)(expansion_map_hash(w->seed, index, 772) % 71);
    while (tail && count < area) {
        int chosen = 0, score = INT32_MAX; /* chosen: 초기값으로 0, score = INT32_MAX 이용 */
        for (int q = 0; q < tail; q++) {
            int p = front[q], x = p % w->grid.width, y = p / w->grid.width, dx = x - cx, dy = y - cy;
            int noise = (int)(expansion_map_hash(w->seed + index * 97, x / 2, y / 2) % 101) - 50; /* 잡음(noise): 초기값으로 (int)(expansion_map_hash(w->seed + index * 97, x / 2, y / 2) % 101) - 50 이용 */
            int d = dx * dx * axis + dy * dy * (200 - axis) + noise * 12;
            if (d < score) {
                score = d; /* 점수(score): d 저장 */
                chosen = q; /* chosen: q 저장 */
            }
        }
        int p = front[chosen]; /* p: 초기값으로 front[chosen] 이용 */
        front[chosen] = front[--tail];
        int x = p % w->grid.width, y = p / w->grid.width;
        if (!lake_cell(w, x, y)) /* !lake_cell(w, x, y) 조건에 따라 분기함 */
            continue;
        picked[count++] = p;
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
        for (int d = 0; d < 4; d++) {
            int xx = x + dx[d], yy = y + dy[d];
            if (!grid_in_bounds(&w->grid, xx, yy)) /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                continue;
            int n = grid_index(&w->grid, xx, yy);
            if (!w->grid.scratch_mark[n]) { /* !w->grid.scratch_mark[n] 조건에 따라 분기함 */
                w->grid.scratch_mark[n] = 1;
                front[tail++] = n; /* front[tail++]: n 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (count != area)
        return 0;
    int used[10] = {0}, overshoot = 0; /* used[10]: 배열·구조체 초기 항목을 지정함 */
    for (int k = 0; k < count; k++)
        used[e->tiles[picked[k]].biome]++;
    for (int k = 0; k < 10; k++) /* int k = 0부터 k < 10 동안 반복함 */
        if (used[k] > remaining[k])
            overshoot += used[k] - exp_clamp(remaining[k], 0, e->cells);
    if (overshoot > tolerance) /* overshoot > tolerance 조건에 따라 분기함 */
        return 0;
    for (int k = 0; k < 10; k++)
        remaining[k] -= used[k]; /* remaining[k]: used[k] 뺌 */
    for (int k = 0; k < count; k++) {
        int p = picked[k];
        CoreExpansionTileView *t = &e->tiles[p]; /* 타일 정보(t): 초기값으로 &e->tiles[p] 이용 */
        t->biome = CORE_BIOME_LAKE;
        t->tree_kind = t->tree_age = t->tree_logs_milli = t->regrow_milli = 0;
        w->grid.terrain[p] = CORE_TERRAIN_WATER; /* w->grid.terrain[p]: 코어 지형 물(CORE_TERRAIN_WATER) 저장 */
    }
    return 1; /* 1 반환 */
}
static int stone_amount(const World *w, int p) { /* 돌 수량 관련 처리를 수행함 */
    int factor = (int[]){6, 6, 6, 10, 5, 8, 7, 4, 5, 6}[w->expansion->tiles[p].biome]; /* factor: 초기값으로 (int[]){6, 6, 6, 10, 5, 8, 7, 4, 5, 6}[w->expansion->tiles[p].biome] 이용 */
    return (8000 + (int)(expansion_map_hash(w->seed, p % w->grid.width, p / w->grid.width) % 10001)) *
           factor / 6; /* return 호출의 후속 인자를 지정함: factor / 6 */
}

static int ore_allowed(const World *w, int x, int y, int resource) { /* 광석 allowed 관련 처리를 수행함 */
    if (x < 2 || y < 2 || x >= w->grid.width - 2 || y >= w->grid.height - 2) /* x < 2 || y < 2 || x >= w->grid.width - 2 || y >= w->grid.height - 2 조건에 따라 분기함 */
        return 0;
    int p = grid_index(&w->grid, x, y), iron = grid_index(&w->grid, w->keep_x + 20, w->keep_y - 4);
    const CoreExpansionTileView *t = &w->expansion->tiles[p]; /* 타일 정보(t): 초기값으로 &w->expansion->tiles[p] 이용 */
    if (resource == CORE_RES_STONE)
        return 1;
    return w->grid.terrain[p] != CORE_TERRAIN_WATER && (t->ore_kind < 0 || t->ore_kind == resource) && /* w->grid.terrain[p] != CORE_TERRAIN_WATER && (t->ore_kind < 0 || t->ore_ki… 반환 */
           (p != iron || resource == CORE_RES_IRON_ORE);
}
static void ore_network(World *w, int resource, int target, int budget) { /* 광석 network 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    int *mask = e->route_distance, count = 0;
    memset(mask, 0, (size_t)e->cells * sizeof(int)); /* 마스크(mask) 메모리를 0으로 채움 */
    int rare = resource == CORE_RES_GOLD_ORE || resource == CORE_RES_MANA;
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    Rng stream; /* 난수 상태(stream) 저장 공간을 선언함 */
    rng_seed(&stream, (uint32_t)w->seed, 991u + (unsigned)resource);
    for (int group = 0; group < 400 && count < target; group++) {
        int x = rng_range(&stream, 3, w->grid.width - 4), y = rng_range(&stream, 3, w->grid.height - 4); /* 가로좌표(x): 초기값으로 양끝을 포함한 범위 난수 이용 */
        for (int trial = 0; trial < 40; trial++) {
            int biome = e->tiles[grid_index(&w->grid, x, y)].biome;
            int preferred = resource == CORE_RES_MANA ? (biome == 2 || biome == 8 || biome == 3) /* preferred: 초기값으로 resource == CORE_RES_MANA ? (biome == 2 || biome == 8 || biome == 3) 이용 */
                                                      : (biome == 3 || biome == 5);
            if (preferred || rng_range(&stream, 0, 3) == 0)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            x = rng_range(&stream, 3, w->grid.width - 4);
            y = rng_range(&stream, 3, w->grid.height - 4); /* 세로좌표(y): 양끝을 포함한 범위 난수 저장 */
        }
        int length = rng_range(&stream, rare ? 7 : 12, rare ? 20 : 30), direction = rng_range(&stream, 0, 3);
        for (int step = 0; step < length && count < target; step++) { /* int step = 0부터 step < length && count < target 동안 반복함 */
            int width = rare ? (step % 3 == 0 ? 1 : 0) : 1;
            for (int yy = y - width; yy <= y + width && count < target; yy++)
                for (int xx = x - width; xx <= x + width && count < target; xx++) { /* int xx = x - width부터 xx <= x + width && count < target 동안 반복함 */
                    if (!ore_allowed(w, xx, yy, resource) || exp_dist(xx, yy, x, y) > width)
                        continue;
                    int p = grid_index(&w->grid, xx, yy); /* p: 초기값으로 격자 인덱스 이용 */
                    if (!mask[p]) {
                        mask[p] = xx == x && yy == y ? 3 : 1;
                        count++; /* 개수(count)를 1 증가시킴 */
                    }
                }
            if (step % 4 == 0) /* step % 4 == 0 조건에 따라 분기함 */
                direction = (direction + (rng_range(&stream, 0, 1) ? 1 : 3)) % 4;
            int xx = x + dx[direction], yy = y + dy[direction];
            if (xx > 2 && yy > 2 && xx < w->grid.width - 3 && yy < w->grid.height - 3) { /* xx > 2 && yy > 2 && xx < w->grid.width - 3 && yy < w->grid.height - 3 조건에 따라 분기함 */
                x = xx;
                y = yy;
            } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                direction = (direction + 2) % 4; /* 방향(direction): (direction + 2) % 4 저장 */
        }
    }
    int reserved = resource == CORE_RES_STONE      ? grid_index(&w->grid, w->keep_x - 10, w->keep_y - 8) /* reserved: 초기값으로 resource == CORE_RES_STONE ? grid_index(&w->grid, w->keep_x - 10, w->keep… 이용 */
                   : resource == CORE_RES_IRON_ORE ? grid_index(&w->grid, w->keep_x + 20, w->keep_y - 4)
                                                   : -1;
    if (reserved >= 0) { /* reserved >= 0 조건에 따라 분기함 */
        mask[reserved] = 0;
        CoreExpansionTileView *t = &e->tiles[reserved];
        int amount = resource == CORE_RES_STONE ? 750000 : 500000; /* 수량(amount): 초기값으로 resource == CORE_RES_STONE ? 750000 : 500000 이용 */
        if (amount > budget)
            amount = budget;
        if (resource == CORE_RES_STONE) /* resource == CORE_RES_STONE 조건에 따라 분기함 */
            t->stone_milli += amount;
        else {
            t->ore_kind = resource; /* t의 광석 종류(ore_kind): 자원(resource) 저장 */
            t->ore_milli = amount;
        }
        budget -= amount; /* 예산(budget): 수량(amount) 뺌 */
    }
    int sum = 0;
    for (int p = 0; p < e->cells; p++) /* int p = 0부터 p < e->cells 동안 반복함 */
        sum += mask[p];
    if (!sum || budget <= 0)
        return; /* 현재 함수 처리를 끝냄 */
    int used = 0;
    for (int p = 0; p < e->cells; p++)
        if (mask[p]) { /* mask[p] 조건에 따라 분기함 */
            int amount = (int)((int64_t)budget * mask[p] / sum);
            used += amount;
            CoreExpansionTileView *t = &e->tiles[p]; /* 타일 정보(t): 초기값으로 &e->tiles[p] 이용 */
            if (resource == CORE_RES_STONE)
                t->stone_milli += amount;
            else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                t->ore_kind = resource;
                t->ore_milli = amount; /* t의 광석 천분단위(ore_milli): 수량(amount) 저장 */
            }
        }
    int residual = budget - used; /* residual: 초기값으로 budget - used 이용 */
    for (int p = 0; residual > 0 && p < e->cells; p++)
        if (mask[p]) {
            if (resource == CORE_RES_STONE) /* resource == CORE_RES_STONE 조건에 따라 분기함 */
                e->tiles[p].stone_milli++;
            else
                e->tiles[p].ore_milli++; /* e->tiles[p].ore_milli를 1 증가시킴 */
            residual--; /* residual--를 1 감소시킴 */
        }
}
void expansion_clay_initialize(World *w) { /* 점토 처리를 초기화함 */
    ExpansionState *e = w->expansion;
    if (e->clay_initialized)
        return; /* 현재 함수 처리를 끝냄 */
    static const int lower[10] = {130, 115, 95, 55, 360, 60, 40, 0, 480, 115},
                     upper[10] = {190, 175, 155, 95, 520, 100, 80, 0, 680, 175};
    for (int p = 0; p < e->cells; p++) { /* int p = 0부터 p < e->cells 동안 반복함 */
        CoreExpansionTileView *t = &e->tiles[p];
        int biome = t->biome, shore = 100;
        if (w->grid.terrain[p] == CORE_TERRAIN_WATER) { /* w->grid.terrain[p] == CORE_TERRAIN_WATER 조건에 따라 분기함 */
            t->clay_milli = t->clay_initial_milli = 0;
            t->clay_shore_percent = 100;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        int x = p % w->grid.width, y = p / w->grid.width;
        for (int yy = y - 2; yy <= y + 2; yy++) /* int yy = y - 2부터 yy <= y + 2 동안 반복함 */
            for (int xx = x - 2; xx <= x + 2; xx++)
                if (grid_in_bounds(&w->grid, xx, yy) &&
                    w->grid.terrain[grid_index(&w->grid, xx, yy)] == CORE_TERRAIN_WATER) { /* if의 조건식에 w->grid.terrain[grid_index(&w->grid, xx, yy)] == CORE_TERRAIN_WATER) { 항목을 결합함 */
                    int d = exp_dist(x, y, xx, yy);
                    if (d == 1)
                        shore = 140; /* 물가(shore): 140 저장 */
                    else if (d == 2 && shore < 120)
                        shore = 120; /* 물가(shore): 120 저장 */
                }
        int base = lower[biome] + (int)(expansion_map_hash(w->seed, x + 771, y + 1103) %
                                        (unsigned)(upper[biome] - lower[biome] + 1)); /* int base의 초기값·계산식을 이어 구성함 */
        t->clay_initial_milli = t->clay_milli = ((base * shore + 50) / 100) * 1000;
        t->clay_shore_percent = shore; /* t의 점토 물가 백분율(clay_shore_percent): 물가(shore) 저장 */
    }
    e->clay_initialized = 1; /* e의 점토 initialized(clay_initialized): 1 저장 */
}
void expansion_generate_world_content(World *w) { /* 월드 content 처리를 생성함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    static const int shares[10] = {23, 18, 12, 12, 9, 7, 5, 0, 5, 9};
    int remaining[10] = {0};
    for (int p = 0; p < e->cells; p++) /* int p = 0부터 p < e->cells 동안 반복함 */
        remaining[e->tiles[p].biome]++;
    for (int k = 0; k < 10; k++)
        remaining[k] -= (e->cells - 2304) * shares[k] / 100; /* remaining[k]: (e->cells - 2304) * shares[k] / 100 뺌 */
    for (int k = 0; k < 20; k++) {
        int area = k < 2 ? 322 : k < 12 ? 130 : 45, placed = 0;
        for (int trial = 0; trial < 2000 && !placed; trial++) { /* int trial = 0부터 trial < 2000 && !placed 동안 반복함 */
            uint32_t n = expansion_map_hash(w->seed, k * 2003 + trial, 8891);
            int x = 3 + (int)(n % (unsigned)(w->grid.width - 6)),
                y = 3 + (int)((n >> 16) % (unsigned)(w->grid.height - 6)); /* 세로좌표(y): 3 + (int)((n >> 16) % (unsigned)(w->grid.height - 6)) 저장 */
            if (lake_cell(w, x, y))
                placed = grow_lake(w, x, y, area, k, remaining, trial < 1800 ? area / 10 + 8 : area); /* placed: grow_lake 반환값 저장 */
        }
        if (!placed) {
            e->error = CORE_ERR_INVALID_ARG; /* e의 오류(error): 코어 err invalid arg(CORE_ERR_INVALID_ARG) 저장 */
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    for (int p = 0; p < e->cells; p++) { /* int p = 0부터 p < e->cells 동안 반복함 */
        e->tiles[p].stone_milli = stone_amount(w, p);
        e->tiles[p].ore_kind = -1;
        e->tiles[p].ore_milli = 0; /* e->tiles[p].ore_milli: 0 저장 */
    }
    int64_t stone = 0;
    int rc = expansion_resource_budget(w, &stone); /* rc: 초기값으로 expansion_resource_budget 반환값 이용 */
    if (rc != CORE_OK) {
        e->error = rc;
        return; /* 현재 함수 처리를 끝냄 */
    }
    const int resources[5] = {CORE_RES_STONE, CORE_RES_COAL, CORE_RES_IRON_ORE, CORE_RES_GOLD_ORE,
                              CORE_RES_MANA}; /* const int resources[5]의 초기값·계산식을 이어 구성함 */
    for (int k = 0; k < 5; k++) {
        int resource = resources[k],
            target = e->ore_reference_tiles[resource] * (k >= 3 ? 150 : 120) / 100 + 8; /* 목표(target): e->ore_reference_tiles[resource] * (k >= 3 ? 150 : 120) / 100 + 8 저장 */
        if (target > e->cells / 3)
            target = e->cells / 3;
        ore_network(w, resource, target, /* 광석 network 처리에 ore_network 함수를 이용함 */
                    resource == CORE_RES_STONE ? (int)stone : e->ore_budget_milli[resource]);
    }
    for (int p = 0; p < e->cells; p++) { /* int p = 0부터 p < e->cells 동안 반복함 */
        CoreExpansionTileView *t = &e->tiles[p];
        if (t->ore_milli > 0 || t->stone_milli > 50000)
            t->rock_variant = 1 + (int)(expansion_map_hash(w->seed, p, 21) % 3); /* t의 rock_variant: 1 + (int)(expansion_map_hash(w->seed, p, 21) % 3) 저장 */
    }
    expansion_water_bodies(w);
    expansion_clay_initialize(w); /* 점토 처리를 초기화함 (expansion_clay_initialize) */
    expansion_ensure_building_serials(w);
    e->market_next_restock_day = 5; /* e의 거래소 다음값 재입고 일(market_next_restock_day): 5 저장 */
}
CORE_API int32_t core_expansion_clay_tile(const CoreWorld *w, int32_t x, int32_t y, int32_t *current, /* 점토 타일 관련 처리를 수행함 */
                                          int32_t *initial, int32_t *shore) { /* core_expansion_clay_tile 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !current || !initial || !shore)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || !grid_in_bounds(&w->grid, x, y)) /* !w->expansion || !grid_in_bounds(&w->grid, x, y) 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    const CoreExpansionTileView *t = &w->expansion->tiles[grid_index(&w->grid, x, y)];
    *current = t->clay_milli; /* 현재값(current): t의 점토 천분단위(clay_milli) 저장 */
    *initial = t->clay_initial_milli;
    *shore = t->clay_shore_percent;
    return CORE_OK; /* 성공 코드를 반환함 */
}
