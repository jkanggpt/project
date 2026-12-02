#include "fixtures/services.h"

int test_create_settlement(const CoreNewGameParams *p, World **out) { /* test_create_settlement의 회귀 검증 절차를 정의함 */
    int rc = core_create(p, NULL, out); /* rc: 초기값으로 core_create 반환값 이용 */
    if (rc != CORE_OK)
        return rc;
    World *w = *out; /* 월드(w): 초기값으로 월드(out) 이용 */
    int dx = 96 - w->keep_x, dy = 96 - w->keep_y;
    memset(w->grid.scratch_mark, 0, (size_t)w->expansion->cells);
    for (int y = 0; y < w->grid.height; y++) /* int y = 0부터 y < w->grid.height 동안 반복함 */
        for (int x = 0; x < w->grid.width; x++)
            if (w->grid.road[grid_index(&w->grid, x, y)]) {
                int xx = x + dx, yy = y + dy; /* 비교가로좌표(xx): 초기값으로 x + dx, yy = y + dy 이용 */
                if (grid_in_bounds(&w->grid, xx, yy))
                    w->grid.scratch_mark[grid_index(&w->grid, xx, yy)] =
                        w->grid.road[grid_index(&w->grid, x, y)]; /* w->grid.scratch_mark[grid_index(&w->grid, xx, yy)]의 초기값·계산식을 이어 구성함 */
            }
    memset(w->grid.road, 0, (size_t)w->expansion->cells);
    for (int i = 0; i < w->expansion->cells; i++) /* int i = 0부터 i < w->expansion->cells 동안 반복함 */
        w->grid.road[i] = w->grid.scratch_mark[i];
    memset(w->grid.scratch_mark, 0, (size_t)w->expansion->cells);
    w->keep_x += dx; /* w의 영주관 가로좌표(keep_x): 가로차이(dx) 더함 */
    w->keep_y += dy;
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        b->x += dx;
        b->y += dy;
        b->door_x += dx; /* b의 door 가로좌표(door_x): 가로차이(dx) 더함 */
        b->door_y += dy;
        for (int y = b->y; y < b->y + b->h; y++)
            for (int x = b->x; x < b->x + b->w; x++) { /* int x = b->x부터 x < b->x + b->w 동안 반복함 */
                int pindex = grid_index(&w->grid, x, y);
                w->grid.terrain[pindex] = CORE_TERRAIN_GRASS;
                CoreExpansionTileView *t = &w->expansion->tiles[pindex]; /* 타일 정보(t): 초기값으로 &w->expansion->tiles[pindex] 이용 */
                t->biome = CORE_BIOME_GRASS;
                t->tree_kind = t->tree_logs_milli = t->tree_age = 0;
                if (!t->clay_shore_percent) { /* t의 점토 물가 백분율(clay_shore_percent) 값이 비어 있는지 확인함 */
                    t->clay_shore_percent = 25;
                    t->clay_milli = t->clay_initial_milli = 10000; /* t의 점토 천분단위(clay_milli): t->clay_initial_milli = 10000 저장 */
                }
            }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    for (int i = 0; i < w->villager_count; i++) {
        Villager *v = w->villagers[i];
        v->loc_x += dx; /* v의 loc 가로좌표(loc_x): 가로차이(dx) 더함 */
        v->loc_y += dy;
        v->target_x += dx;
        v->target_y += dy; /* v의 목표세로좌표(target_y): 세로차이(dy) 더함 */
        v->current_x_milli += dx * 1000;
        v->current_y_milli += dy * 1000; /* v의 현재 세로좌표 천분단위(current_y_milli): dy * 1000 더함 */
    }
    expansion_water_bodies(w);
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    expansion_visibility_cache(w, 0);
    return CORE_OK; /* 성공 코드를 반환함 */
}
