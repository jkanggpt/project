/* inspect_worlds.c — 현재 지도·호수·광물과 결정론 골든 검사 */
#include "expansion.h"
#include "platform.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
#include <time.h> /* time.h의 선언을 이용함 */
static uint64_t fingerprint(uint64_t h, const void *data, size_t n) { /* fingerprint 함수의 처리 범위를 정의함 */
    const unsigned char *p = data;
    for (size_t i = 0; i < n; i++) { /* size_t i = 0부터 i < n 동안 반복함 */
        h ^= p[i];
        h *= UINT64_C(1099511628211); /* 높이(h): UINT64_C 반환값 곱함 */
    }
    return h; /* 높이(h) 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    int seeds = argc > 1 ? atoi(argv[1]) : 1000; /* seeds: 초기값으로 argc > 1 ? atoi(argv[1]) : 1000 이용 */
    if (seeds < 1 || seeds > 1000)
        return 2;
    int errors = 0, targets = 0; /* 오류수(errors): 초기값으로 0, targets = 0 이용 */
    clock_t begin = clock();
    puts("seed,water,lakes,small,medium,large,grass_bp,forest_bp,taiga_bp,mountain_bp,wetland_bp,snow_bp,"
         "desert_bp,swamp_bp,savanna_bp,grass_patches,forest_patches,grass_largest_pct,forest_largest_pct," /* 순서에 맞춰 "desert_bp,swamp_bp,savanna_bp,grass_patches,forest_patches,grass_largest_pct,forest… 초기 데이터를 배치함 */
         "mid_biomes,gold_tiles,reference_gold_tiles,mana_tiles,reference_mana_tiles,hard_errors,target_"
         "misses");
    for (int seed = 1; seed <= seeds; seed++) { /* int seed = 1부터 seed <= seeds 동안 반복함 */
        CoreNewGameParams params = {0};
        World *w = NULL;
        strcpy(params.castle_name, u8"지도 통계"); /* 널 문자를 포함해 문자열을 복사함 */
        params.seed = seed;
        params.ruleset = 1;
        params.difficulty = 0; /* params의 난이도(difficulty): 0 저장 */
        if (core_create(&params, NULL, &w) != CORE_OK) {
            errors++;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        ExpansionState *e = w->expansion;
        Grid *g = &w->grid; /* 격자(g): 초기값으로 &w의 격자(grid) 이용 */
        int counts[10] = {0}, patches[10] = {0}, largest[10] = {0}, ore[15] = {0}, water = 0, bad = 0,
            miss = 0;
        int64_t total[15] = {0}; /* total[15]: 모든 필드를 0으로 초기화함 */
        for (int p = 0; p < e->cells; p++) {
            CoreExpansionTileView *t = &e->tiles[p];
            counts[t->biome]++; /* counts[t->biome]를 1 증가시킴 */
            water += g->terrain[p] == CORE_TERRAIN_WATER;
            total[CORE_RES_STONE] += t->stone_milli;
            if (t->ore_kind >= 0) { /* t->ore_kind >= 0 조건에 따라 분기함 */
                total[t->ore_kind] += t->ore_milli;
                ore[t->ore_kind] += t->ore_milli > 0; /* ore[t->ore_kind]: t->ore_milli > 0 더함 */
            }
        }
        int small = 0, medium = 0, large = 0; /* small: 초기값으로 0, medium = 0, large = 0 이용 */
        for (int i = 0; i < e->water_count; i++) {
            small += e->water_area[i] == 45;
            medium += e->water_area[i] == 130; /* medium: e->water_area[i] == 130 더함 */
            large += e->water_area[i] == 322;
        }
        memset(g->scratch_mark, 0, (size_t)e->cells); /* g의 scratch 방문표식(scratch_mark) 메모리를 0으로 채움 */
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        for (int p = 0; p < e->cells; p++)
            if (!g->scratch_mark[p]) { /* !g->scratch_mark[p] 조건에 따라 분기함 */
                int head = 0, tail = 0, kind = e->tiles[p].biome;
                e->queue[tail++] = p;
                g->scratch_mark[p] = 1; /* g->scratch_mark[p]: 1 저장 */
                while (head < tail) {
                    int q = e->queue[head++], x = q % g->width, y = q / g->width;
                    for (int d = 0; d < 4; d++) { /* int d = 0부터 d < 4 동안 반복함 */
                        int xx = x + dx[d], yy = y + dy[d];
                        if (!grid_in_bounds(g, xx, yy))
                            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                        int n = grid_index(g, xx, yy);
                        if (!g->scratch_mark[n] && e->tiles[n].biome == kind) {
                            g->scratch_mark[n] = 1; /* g->scratch_mark[n]: 1 저장 */
                            e->queue[tail++] = n; /* e->queue[tail++]: n 저장 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                if (tail >= 64) {
                    patches[kind]++;
                    if (tail > largest[kind]) /* tail > largest[kind] 조건에 따라 분기함 */
                        largest[kind] = tail; /* largest[kind]: 뒤위치(tail) 저장 */
                }
            }
        for (int p = 0; p < e->cells; p++) /* int p = 0부터 p < e->cells 동안 반복함 */
            e->route_distance[p] = -1;
        int head = 0, tail = 0;
        Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
        int start = grid_index(g, keep->door_x, keep->door_y);
        e->route_distance[start] = 0;
        e->queue[tail++] = start; /* e->queue[tail++]: 시작점(start) 저장 */
        int mid[10] = {0}, distinct = 0;
        while (head < tail) {
            int p = e->queue[head++], x = p % g->width, y = p / g->width, dist = e->route_distance[p]; /* p: 초기값으로 e->queue[head++], x = p % g->width, y = p / g->width, dist = e->route_dis… 이용 */
            if (dist >= 25 && dist <= 65)
                mid[e->tiles[p].biome] = 1;
            if (dist >= 65) /* dist >= 65 조건에 따라 분기함 */
                continue;
            for (int d = 0; d < 4; d++) {
                int xx = x + dx[d], yy = y + dy[d]; /* 비교가로좌표(xx): 초기값으로 x + dx[d], yy = y + dy[d] 이용 */
                if (!grid_in_bounds(g, xx, yy))
                    continue;
                int q = grid_index(g, xx, yy); /* q: 초기값으로 격자 인덱스 이용 */
                if (e->route_distance[q] < 0 && g->cost[q] && g->block[q] != GRID_BLOCK_WALL) {
                    e->route_distance[q] = dist + 1;
                    e->queue[tail++] = q; /* e->queue[tail++]: q 저장 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        for (int k = 0; k < 10; k++)
            if (k != 7)
                distinct += mid[k]; /* distinct: mid[k] 더함 */
        static const int shares[10] = {23, 18, 12, 12, 9, 7, 5, 0, 5, 9};
        for (int k = 0; k < 10; k++)
            if (k != 7) { /* k != 7 조건에 따라 분기함 */
                int actual = counts[k] * 10000 / (e->cells - water);
                miss += abs(actual - shares[k] * 100) > 200; /* miss: abs(actual - shares[k] * 100) > 200 더함 */
            }
        miss += patches[0] < 2 || largest[0] * 100 > counts[0] * 55;
        miss += patches[1] < 2 || largest[1] * 100 > counts[1] * 55; /* miss: patches[1] < 2 || largest[1] * 100 > counts[1] * 55 더함 */
        miss += distinct < 6;
        bad += g->width != 160 || water != 2304 || e->water_count != 20 || small != 8 || medium != 10 ||
               large != 2; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        const int kinds[5] = {CORE_RES_STONE, CORE_RES_COAL, CORE_RES_IRON_ORE, CORE_RES_GOLD_ORE,
                              CORE_RES_MANA};
        for (int k = 0; k < 5; k++) /* int k = 0부터 k < 5 동안 반복함 */
            bad += total[kinds[k]] > e->ore_budget_milli[kinds[k]];
        bad += ore[CORE_RES_GOLD_ORE] * 100 < e->ore_reference_tiles[CORE_RES_GOLD_ORE] * 135 ||
               ore[CORE_RES_MANA] * 100 < e->ore_reference_tiles[CORE_RES_MANA] * 135; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        bad += core_validate(w) != 0;
        errors += bad;
        targets += miss; /* 목표목록(targets): miss 더함 */
        printf("%d,%d,%d,%d,%d,%d", seed, water, e->water_count, small, medium, large);
        for (int k = 0; k < 10; k++)
            if (k != 7) /* k != 7 조건에 따라 분기함 */
                printf(",%d", counts[k] * 10000 / (e->cells - water));
        printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", patches[0], patches[1], largest[0] * 100 / counts[0],
               largest[1] * 100 / counts[1], distinct, ore[CORE_RES_GOLD_ORE], /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
               e->ore_reference_tiles[CORE_RES_GOLD_ORE], ore[CORE_RES_MANA],
               e->ore_reference_tiles[CORE_RES_MANA], bad, miss);
        uint64_t hash = fingerprint(UINT64_C(14695981039346656037), g->terrain, (size_t)e->cells); /* 해시(hash): 초기값으로 fingerprint 반환값 이용 */
        hash = fingerprint(hash, e->tiles, (size_t)e->cells * sizeof(*e->tiles));
        int biomass = 0;
        for (int r = 0; r < e->region_count; r++) /* int r = 0부터 r < e->region_count 동안 반복함 */
            biomass += e->regions[r].biomass;
        printf(",%llu,%llu", (unsigned long long)hash, (unsigned long long)w->rng.state);
        for (int k = 0; k < 5; k++) /* int k = 0부터 k < 5 동안 반복함 */
            printf(",%lld", (long long)total[kinds[k]]);
        printf(",%d\n", biomass);
        fflush(stdout); /* 대기 중인 출력을 스트림에 반영함 */
        core_destroy(w);
    }
    fprintf(stderr, "worlds=%d hard_errors=%d proposal_target_misses=%d cpu_seconds=%.3f\n", seeds, errors, /* 지정 스트림에 서식 문자열을 기록함 */
            targets, (clock() - begin) / (double)CLOCKS_PER_SEC);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
