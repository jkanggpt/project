/* path.c — 칸마다 힙 위치를 기억해 중복 삽입과 힙 넘침을 피합니다. */
#include "path.h"
#include <castle_core.h>
#include <limits.h> /* limits.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

void game_path_free(GamePath *path) { /* 이동경로 처리를 해제함 */
    free(path->cells);
    memset(path, 0, sizeof(*path)); /* 경로(path) 메모리를 0으로 채움 */
}
void game_pathfinder_free(GamePathfinder *f) { /* pathfinder 처리를 해제함 */
    free(f->distance); /* f의 거리(distance)의 동적 메모리를 해제함 */
    free(f->parent);
    free(f->heap);
    free(f->heap_index); /* f의 힙 인덱스(heap_index)의 동적 메모리를 해제함 */
    free(f->closed);
    memset(f, 0, sizeof(*f)); /* f 메모리를 0으로 채움 */
}
int game_path_cost(uint8_t cost, int enemy) { /* 이동경로 비용 관련 처리를 수행함 */
    if (cost == CORE_COST_BLOCKED) /* cost == CORE_COST_BLOCKED 조건에 따라 분기함 */
        return 0;
    if (cost == CORE_COST_WALL)
        return enemy == 3 ? 0 : enemy == 2 ? 100 : enemy ? 120 : 0; /* enemy == 3 ? 0 : enemy == 2 ? 100 : enemy ? 120 : 0 반환 */
    if (cost == CORE_COST_GATE)
        return enemy == 3 ? 0 : enemy == 2 ? 100 : enemy ? 120 : CORE_COST_NORMAL;
    return cost; /* 비용(cost) 반환 */
}
static int reserve(GamePathfinder *f, int cells) { /* reserve 함수의 처리 범위를 정의함 */
    GamePathfinder next = {0}; /* 다음값(next): 모든 필드를 0으로 초기화함 */
    if (f->capacity >= cells)
        return 1;
    next.distance = (int *)malloc((size_t)cells * sizeof(int)); /* next의 거리(distance): 할당한 메모리 포인터 저장 */
    next.parent = (int *)malloc((size_t)cells * sizeof(int));
    next.heap = (int *)malloc((size_t)cells * sizeof(int));
    next.heap_index = (int *)malloc((size_t)cells * sizeof(int)); /* next의 힙 인덱스(heap_index): 할당한 메모리 포인터 저장 */
    next.closed = (unsigned char *)malloc((size_t)cells);
    if (!next.distance || !next.parent || !next.heap || !next.heap_index || !next.closed) {
        game_pathfinder_free(&next); /* pathfinder 처리를 해제함 (game_pathfinder_free) */
        return 0;
    }
    next.capacity = cells; /* next의 용량(capacity): 전체칸수(cells) 저장 */
    next.normal_cost = f->normal_cost;
    game_pathfinder_free(f);
    *f = next; /* f: 다음값(next) 저장 */
    return 1;
}
static int score(const GamePathfinder *f, int cell) { /* 점수 관련 처리를 수행함 */
    if (f->goal < 0)
        return f->distance[cell];
    /* 최소 통행 비용 이하의 휴리스틱으로 최단 경로를 보장합니다. */
    return f->distance[cell] + abs(cell % f->width - f->goal % f->width) +
           abs(cell / f->width - f->goal / f->width); /* 정수의 절댓값을 구함 */
}
static void swap_heap(GamePathfinder *f, int a, int b) { /* swap 힙 관련 처리를 수행함 */
    int t = f->heap[a]; /* t: 초기값으로 f->heap[a] 이용 */
    f->heap[a] = f->heap[b];
    f->heap[b] = t;
    f->heap_index[f->heap[a]] = a; /* f->heap_index[f->heap[a]]: a 저장 */
    f->heap_index[f->heap[b]] = b;
}
static void up(GamePathfinder *f, int i) { /* up 함수의 처리 범위를 정의함 */
    while (i > 0) {
        int p = (i - 1) / 2;
        if (score(f, f->heap[p]) <= score(f, f->heap[i])) /* score(f, f->heap[p]) <= score(f, f->heap[i]) 조건에 따라 분기함 */
            break;
        swap_heap(f, p, i);
        i = p; /* i: p 저장 */
    }
}
static int pop(GamePathfinder *f) { /* pop 함수의 처리 범위를 정의함 */
    int top = f->heap[0], i = 0;
    f->heap_index[top] = -1;
    if (--f->heap_count == 0) /* --f->heap_count == 0 조건에 따라 분기함 */
        return top;
    f->heap[0] = f->heap[f->heap_count];
    f->heap_index[f->heap[0]] = 0; /* f->heap_index[f->heap[0]]: 0 저장 */
    for (;;) {
        int l = i * 2 + 1, r = l + 1, n = i;
        if (l < f->heap_count && score(f, f->heap[l]) < score(f, f->heap[n])) /* l < f->heap_count && score(f, f->heap[l]) < score(f, f->heap[n]) 조건에 따라 분기함 */
            n = l;
        if (r < f->heap_count && score(f, f->heap[r]) < score(f, f->heap[n]))
            n = r; /* n: r 저장 */
        if (n == i)
            break;
        swap_heap(f, n, i); /* swap 힙 처리에 swap_heap 함수를 이용함 */
        i = n;
    }
    return top; /* 상단(top) 반환 */
}
int game_path_find(GamePathfinder *f, const uint8_t *cost, int w, int h, int sx, int sy, int tx, int ty, /* 이동경로 처리를 찾음 */
                   int enemy, GamePath *out) { /* game_path_find 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int cells, start, goal, i, found = 0, count;
    out->count = 0; /* out의 개수(count): 0 저장 */
    int edge = tx == -1 && ty == -1 && enemy;
    if (!cost || w < 1 || h < 1 || w > 512 || h > 512 || sx < 0 || sy < 0 || sx >= w || sy >= h ||
        (!edge && (tx < 0 || ty < 0 || tx >= w || ty >= h))) /* if의 조건식에 (!edge && (tx < 0 || ty < 0 || tx >= w || ty >= h))) 항목을 결합함 */
        return 0;
    cells = w * h;
    start = sy * w + sx; /* 시작점(start): sy * w + sx 저장 */
    goal = edge ? -1 : ty * w + tx;
    if (!edge && !game_path_cost(cost[goal], enemy))
        return 0; /* 0 반환 */
    if (!reserve(f, cells))
        return -1;
    f->width = w; /* f의 너비(width): 너비(w) 저장 */
    f->goal = goal;
    f->heap_count = 1;
    f->heap[0] = start; /* f->heap[0]: 시작점(start) 저장 */
    memset(f->closed, 0, (size_t)cells);
    for (i = 0; i < cells; i++) {
        f->distance[i] = INT_MAX / 4; /* f->distance[i]: INT_MAX / 4 저장 */
        f->parent[i] = -1;
        f->heap_index[i] = -1; /* f->heap_index[i]: -1 저장 */
    }
    f->distance[start] = 0;
    f->heap_index[start] = 0; /* f->heap_index[start]: 0 저장 */
    while (f->heap_count > 0) {
        int current = pop(f), d;
        if (current == goal || (edge && (current % w == 0 || current % w == w - 1 || current / w == 0 || /* current == goal || (edge && (current % w == 0 || current % w == w - 1 || current / w == 0 || 조건에 따라 분기함 */
                                         current / w == h - 1))) {
            goal = current;
            found = 1; /* 발견여부(found): 1 저장 */
            break;
        }
        f->closed[current] = 1; /* f->closed[current]: 1 저장 */
        for (d = 0; d < 4; d++) {
            int x = current % w + dx[d], y = current / w + dy[d], next, step;
            if (x < 0 || y < 0 || x >= w || y >= h) /* x < 0 || y < 0 || x >= w || y >= h 조건에 따라 분기함 */
                continue;
            next = y * w + x;
            step = game_path_cost(cost[next], enemy); /* 단계(step): game_path_cost 반환값 저장 */
            if (!enemy && cost[next] == CORE_COST_GATE && f->normal_cost == 100)
                step = 67;
            if (step) /* step 조건에 따라 분기함 */
                step = cost[next] == 33 ? 100 : step * 3;
            if (!step || f->closed[next] || f->distance[current] + step >= f->distance[next])
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            f->distance[next] = f->distance[current] + step;
            f->parent[next] = current;
            if (f->heap_index[next] < 0) { /* f->heap_index[next] < 0 조건에 따라 분기함 */
                f->heap_index[next] = f->heap_count;
                f->heap[f->heap_count++] = next; /* f->heap[f->heap_count++]: 다음값(next) 저장 */
            }
            up(f, f->heap_index[next]); /* up 함수를 호출함 */
        }
    }
    if (!found) /* 발견여부(found) 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    count = 1;
    for (i = goal; i != start; i = f->parent[i]) /* i = goal부터 i != start 동안 반복함 */
        count++;
    if (count > out->capacity) {
        int *grown = (int *)realloc(out->cells, (size_t)count * sizeof(int)); /* grown: 초기값으로 크기를 바꾼 메모리 포인터 이용 */
        if (!grown)
            return -1;
        out->cells = grown; /* out의 전체칸수(cells): grown 저장 */
        out->capacity = count;
    }
    out->count = count; /* out의 개수(count): 개수(count) 저장 */
    for (i = goal; count > 0; i = f->parent[i])
        out->cells[--count] = i;
    return 1; /* 1 반환 */
}
