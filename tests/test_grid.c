/*
 * test_grid.c — 지형 생성: 결정성, 공정한 시작, 연결성, 비율
 */
#include <stdlib.h>
#include <string.h>

#include "grid.h" /* grid.h의 선언을 이용함 */
#include "expansion.h"
#include "mem.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include "world.h"

#define MANY_SEEDS 60

void test_grid_generation_is_deterministic(void) { /* test_grid_generation_is_deterministic의 회귀 검증 절차를 정의함 */
    CoreWorld *a = test_make_world(1234, CORE_DIFF_NORMAL);
    CoreWorld *b = test_make_world(1234, CORE_DIFF_NORMAL);
    CoreWorld *c = test_make_world(1235, CORE_DIFF_NORMAL); /* 월드(c): 초기값으로 test_make_world 반환값 이용 */
    size_t cells;
    CHECK(a != NULL && b != NULL && c != NULL);
    cells = (size_t)a->grid.width * (size_t)a->grid.height; /* 전체칸수(cells): (size_t)a->grid.width * (size_t)a->grid.height 저장 */
    CHECK(memcmp(a->grid.terrain, b->grid.terrain, cells) == 0);
    CHECK(memcmp(a->grid.terrain, c->grid.terrain, cells) != 0);
    core_destroy(a); /* 월드와 소유 메모리를 해제함 */
    core_destroy(b);
    core_destroy(c); /* 월드와 소유 메모리를 해제함 */
}

void test_grid_fair_start_many_seeds(void) { /* test_grid_fair_start_many_seeds의 회귀 검증 절차를 정의함 */
    for (int seed = 0; seed < MANY_SEEDS; seed++) { /* int seed = 0부터 seed < MANY_SEEDS 동안 반복함 */
        World *w = test_make_world(seed * 7919, seed % CORE_DIFF_COUNT);
        CHECK(w);
        int trees = 0; /* 나무목록(trees): 초기값으로 0 이용 */
        int64_t stone = 0;
        for (int y = w->keep_y - 14; y <= w->keep_y + 14; y++)
            for (int x = w->keep_x - 14; x <= w->keep_x + 14; x++) { /* int x = w->keep_x - 14부터 x <= w->keep_x + 14 동안 반복함 */
                CoreExpansionTileView *tile = &w->expansion->tiles[grid_index(&w->grid, x, y)];
                trees += tile->tree_kind != 0;
                stone += tile->stone_milli + (tile->ore_kind == CORE_RES_STONE ? tile->ore_milli : 0); /* 돌(stone): tile->stone_milli + (tile->ore_kind == CORE_RES_STONE ? tile->ore_milli :… 더함 */
            }
        CHECK(trees >= 25);
        CHECK(stone >= 750000); /* stone >= 750000 조건이 참인지 검사함 */
        CHECK_EQ(w->expansion->water_count, 20);
        CHECK_EQ(core_validate(w), 0);
        core_destroy(w); /* 월드와 소유 메모리를 해제함 */
    }
}

void test_grid_connectivity_many_seeds(void) { /* test_grid_connectivity_many_seeds의 회귀 검증 절차를 정의함 */
    int32_t seed;
    for (seed = 0; seed < MANY_SEEDS; seed++) {
        CoreWorld *world = test_make_world(seed * 104729 + 3, CORE_DIFF_NORMAL); /* 월드(world): 초기값으로 test_make_world 반환값 이용 */
        const Grid *grid;
        int32_t count;
        int32_t land = 0; /* 땅(land): 초기값으로 0 이용 */
        int32_t reached;
        uint8_t *mark;
        int32_t i; /* i 저장 공간을 선언함 */
        int north = 0;
        int south = 0;
        int east = 0; /* east: 초기값으로 0 이용 */
        int west = 0;
        CHECK(world != NULL);
        grid = &world->grid; /* 격자(grid): &world의 격자(grid) 저장 */
        count = grid->width * grid->height;
        mark = (uint8_t *)calloc((size_t)count, 1);
        CHECK(mark != NULL); /* mark != NULL 조건이 참인지 검사함 */
        reached = grid_flood_reachable(grid, world->keep_x, world->keep_y, mark);
        for (i = 0; i < count; i++) {
            if (grid->terrain[i] != CORE_TERRAIN_WATER) { /* grid->terrain[i] != CORE_TERRAIN_WATER 조건에 따라 분기함 */
                land++; /* 땅(land)를 1 증가시킴 */
            }
        }
        /* 물이 아닌 칸은 모두 성채에서 걸어서 닿아야 합니다 */
        CHECK(reached * 100 >= land * 95); /* 호수 안 작은 섬은 허용하되 외곽 네 방향은 연결 */
        for (i = 0; i < grid->width; i++) {
            north |= mark[grid_index(grid, i, 0)];
            south |= mark[grid_index(grid, i, grid->height - 1)]; /* south: mark[grid_index(grid, i, grid->height - 1)] 비트 표식을 합침 */
        }
        for (i = 0; i < grid->height; i++) {
            west |= mark[grid_index(grid, 0, i)]; /* west: mark[grid_index(grid, 0, i)] 비트 표식을 합침 */
            east |= mark[grid_index(grid, grid->width - 1, i)];
        }
        free(mark); /* 방문표식(mark)의 동적 메모리를 해제함 */
        CHECK(north && south && east && west);
        core_destroy(world); /* 월드와 소유 메모리를 해제함 */
    }
}

void test_grid_terrain_mix_is_reasonable(void) { /* test_grid_terrain_mix_is_reasonable의 회귀 검증 절차를 정의함 */
    int32_t seed;
    for (seed = 1; seed <= 20; seed++) {
        CoreWorld *world = test_make_world(seed, CORE_DIFF_NORMAL); /* 월드(world): 초기값으로 test_make_world 반환값 이용 */
        int32_t counts[CORE_TERRAIN_COUNT];
        int32_t total;
        int32_t i; /* i 저장 공간을 선언함 */
        CHECK(world != NULL);
        memset(counts, 0, sizeof(counts));
        total = world->grid.width * world->grid.height; /* 합계(total): world->grid.width * world->grid.height 저장 */
        for (i = 0; i < total; i++) {
            counts[world->grid.terrain[i]]++; /* counts[world->grid.terrain[i]]를 1 증가시킴 */
        }
        /* 비율이 크게 어긋나지 않는지 (생성 상수를 바꿨을 때 실수를 잡기 위함) */
        CHECK(counts[CORE_TERRAIN_GRASS] * 100 / total >= 40);
        CHECK(counts[CORE_TERRAIN_FOREST] * 100 / total >= 15);
        CHECK(counts[CORE_TERRAIN_ROCK] * 100 / total >= 4); /* counts[CORE_TERRAIN_ROCK] * 100 / total >= 4 조건이 참인지 검사함 */
        CHECK(counts[CORE_TERRAIN_WATER] * 100 / total <= 15);
        int64_t mana = 0;
        for (int p = 0; p < total; p++) /* int p = 0부터 p < total 동안 반복함 */
            if (world->expansion->tiles[p].ore_kind == CORE_RES_MANA)
                mana += world->expansion->tiles[p].ore_milli;
        CHECK(mana > 0); /* mana > 0 조건이 참인지 검사함 */
        core_destroy(world); /* 월드와 소유 메모리를 해제함 */
    }
}
