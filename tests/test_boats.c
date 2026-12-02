/* boats — 현행 기능별 회귀 사례 */
#include "fixtures/services.h"

void test_bridge_shared_water_invariance(void) { /* test_bridge_shared_water_invariance의 회귀 검증 절차를 정의함 */
    static const int sizes[6] = {0, 1, 3, 8, 10, 100}; /* sizes[6]: 배열·구조체 초기 항목을 지정함 */
    for (int facilities = 2; facilities <= 4; facilities++) {
        int reference = -1;
        for (int scenario = 0; scenario < 6; scenario++) { /* int scenario = 0부터 scenario < 6 동안 반복함 */
            World *w = fx_services_fresh(817);
            CHECK(w);
            w->bank.capacity = 10000; /* w->bank.capacity: 10000 저장 */
            for (int r = 0; r < CORE_RES_COUNT; r++)
                w->bank.amount[r] = 1000;
            w->bank.amount[CORE_RES_FOOD] = 0; /* w->bank.amount[CORE_RES_FOOD]: 0 저장 */
            for (int y = 17; y < 33; y++)
                for (int x = 17; x < 33; x++) {
                    int p = grid_index(&w->grid, x, y); /* p: 초기값으로 격자 인덱스 이용 */
                    w->grid.terrain[p] =
                        (x >= 20 && x < 30 && y >= 20 && y < 30) ? CORE_TERRAIN_WATER : CORE_TERRAIN_GRASS;
                    w->grid.road[p] = 0; /* w->grid.road[p]: 0 저장 */
                    w->grid.occupant[p] = 0;
                    w->expansion->tiles[p].tree_kind = 0;
                    w->expansion->tiles[p].tree_logs_milli = 0; /* w->expansion->tiles[p].tree_logs_milli: 0 저장 */
                }
            for (int i = 0; i < facilities; i++) {
                Building *b = fx_services_facility(w, CORE_BLD_FISHING_SPOT, 18, 20 + i * 3); /* 건물(b): 초기값으로 fx_services_facility 반환값 이용 */
                CHECK(b);
                /* 공유 상한이 실제 걸리는 고정 요청으로 경로/면적 효과만 분리합니다. */
                b->daily_work_milli = 5400000;
                b->operating = 1; /* b의 가동여부(operating): 1 저장 */
            }
            expansion_ensure_building_serials(w);
            expansion_water_bodies(w); /* 이어진 수역의 구역 번호를 재구축함 */
            expansion_rebuild(w);
            int id = w->expansion->tiles[grid_index(&w->grid, 20, 20)].water_id;
            CoreWaterView before, after; /* 이전(before)·이후(after) 저장 공간을 선언함 */
            CHECK_EQ(core_expansion_water(w, id, &before), CORE_OK);
            CHECK_EQ(before.area, 100);
            for (int k = 0; k < sizes[scenario]; k++) { /* int k = 0부터 k < sizes[scenario] 동안 반복함 */
                int x = scenario == 5 ? 20 + k % 10 : 20 + k, y = scenario == 5 ? 20 + k / 10 : 25;
                w->grid.road[grid_index(&w->grid, x, y)] = 3; /* w->grid.road[grid_index(&w->grid, x, y)]: 3 저장 */
            }
            expansion_rebuild(w);
            expansion_water_bodies(w); /* 이어진 수역의 구역 번호를 재구축함 */
            CHECK_EQ(core_expansion_water(w, id, &after), CORE_OK);
            CHECK_EQ(after.area, before.area);
            CHECK_EQ(after.cold, before.cold); /* after의 cold의 기대값 before의 cold 일치 여부를 검사함 */
            CHECK_EQ(after.capacity_milli, before.capacity_milli);
            for (int y = 20; y < 30; y++)
                for (int x = 20; x < 30; x++) /* int x = 20부터 x < 30 동안 반복함 */
                    CHECK_EQ(w->expansion->tiles[grid_index(&w->grid, x, y)].water_id, id);
            int food = w->bank.amount[CORE_RES_FOOD];
            expansion_daily(w); /* 하루 단위 경제·주민·사건 처리를 진행함 */
            int delta = w->bank.amount[CORE_RES_FOOD] - food;
            if (reference < 0)
                reference = delta; /* reference: 변화량(delta) 저장 */
            else
                CHECK_EQ(delta, reference);
            CHECK(delta > 0); /* delta > 0 조건이 참인지 검사함 */
            core_destroy(w); /* 월드와 소유 메모리를 해제함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

void test_services_bridge_and_boats(void) { /* test_services_bridge_and_boats의 회귀 검증 절차를 정의함 */
    World *w = fx_services_fresh(16);
    CHECK(w); /* w 조건이 참인지 검사함 */
    Grid *g = &w->grid;
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int center = grid_index(g, 20, 20); /* 중심(center): 초기값으로 격자 인덱스 이용 */
    for (int mask = 0; mask < 16; mask++) {
        g->terrain[center] = CORE_TERRAIN_WATER;
        g->road[center] = 3; /* g->road[center]: 3 저장 */
        for (int d = 0; d < 4; d++) {
            int p = grid_index(g, 20 + dx[d], 20 + dy[d]);
            g->terrain[p] = CORE_TERRAIN_WATER; /* g->terrain[p]: 코어 지형 물(CORE_TERRAIN_WATER) 저장 */
            g->road[p] = (mask & (1 << d)) ? 3 : 0;
            g->occupant[p] = 0; /* g->occupant[p]: 0 저장 */
        }
        CHECK_EQ(core_expansion_bridge_mask(w, 20, 20), (~mask) & 15); /* core_expansion_bridge_mask(w, 20, 20)의 기대값 (~mask) & 15 일치 여부를 검사함 */
    }
    g->terrain[center] = CORE_TERRAIN_GRASS;
    CHECK_EQ(core_expansion_bridge_mask(w, 20, 20), 0); /* core_expansion_bridge_mask(w, 20, 20)의 기대값 0 일치 여부를 검사함 */
    g->road[center] = 0;
    Building *b = fx_services_facility(w, CORE_BLD_PORT, 30, 30);
    CHECK(b); /* b 조건이 참인지 검사함 */
    for (int y = 28; y < 48; y++)
        for (int x = 30; x < 56; x++) {
            int p = grid_index(g, x, y); /* p: 초기값으로 격자 인덱스 이용 */
            g->terrain[p] = x >= b->x + b->w ? CORE_TERRAIN_WATER : CORE_TERRAIN_GRASS;
            g->road[p] = 0;
            g->occupant[p] = 0; /* g->occupant[p]: 0 저장 */
            w->expansion->tiles[p].tree_kind = 0;
            w->expansion->tiles[p].tree_logs_milli = 0; /* w->expansion->tiles[p].tree_logs_milli: 0 저장 */
        }
    expansion_water_bodies(w);
    expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    int water = expansion_adjacent_water_id(w, b);
    CHECK(water > 0);
    w->clock.tick = 54; /* w->clock.tick: 54 저장 */
    for (int n = 1; n <= 4; n++) {
        Villager *v = w->villagers[n - 1];
        CHECK_EQ(entity_link_worker(b, v, 4), CORE_OK); /* entity_link_worker(b, v, 4)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        v->at_target = 1;
        v->state = CORE_VS_WORKING;
        v->target = b; /* v의 목표(target): 건물(b) 저장 */
        v->inside_building = b->id;
        v->current_x_milli = b->door_x * 1000 + 500;
        v->current_y_milli = b->door_y * 1000 + 500; /* v의 현재 세로좌표 천분단위(current_y_milli): b->door_y * 1000 + 500 저장 */
    }
    expansion_boats_tick(w);
    CHECK_EQ(w->expansion->boat_count, 2); /* w->expansion->boat_count의 기대값 2 일치 여부를 검사함 */
    CHECK_EQ(w->expansion->boats[0].crew_count, 2);
    CHECK_EQ(w->expansion->boats[1].crew_count, 2);
    int casting_ticks = 0; /* casting 틱수(casting_ticks): 초기값으로 0 이용 */
    for (int tick = 0; tick < 40; tick++) {
        w->clock.tick++;
        expansion_boats_tick(w); /* 배목록 처리를 틱 처리를 수행함 (expansion_boats_tick) */
        for (int i = 0; i < 2; i++) {
            CoreBoatView *boat = &w->expansion->boats[i];
            int p = grid_index(g, boat->x_milli / 1000, boat->y_milli / 1000); /* p: 초기값으로 격자 인덱스 이용 */
            CHECK_EQ(g->terrain[p], CORE_TERRAIN_WATER);
            CHECK_EQ(g->road[p], 0);
            if (boat->fishing_phase) { /* boat->fishing_phase 조건에 따라 분기함 */
                casting_ticks++;
                for (int back = 0; back <= 3; back++)
                    for (int side = -1; side <= 1; side++) { /* int side = -1부터 side <= 1 동안 반복함 */
                        int xx = boat->x_milli / 1000 - dx[boat->facing] * back + dy[boat->facing] * side;
                        int yy = boat->y_milli / 1000 - dy[boat->facing] * back - dx[boat->facing] * side;
                        int cell = grid_index(g, xx, yy); /* 칸(cell): 초기값으로 격자 인덱스 이용 */
                        CHECK_EQ(g->terrain[cell], CORE_TERRAIN_WATER);
                        CHECK_EQ(g->road[cell], 0); /* g->road[cell]의 기대값 0 일치 여부를 검사함 */
                    }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
    CHECK(casting_ticks > 0);
    for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
        CHECK(w->villagers[i]->boat_port_id == b->id);
    CoreBoatView *casting = &w->expansion->boats[0];
    casting->x_milli = 44500; /* casting의 가로좌표천분값(x_milli): 44500 저장 */
    casting->y_milli = 36500;
    casting->next_x = 44;
    casting->next_y = 36; /* casting의 다음값 세로좌표(next_y): 36 저장 */
    casting->facing = CORE_DIR_NORTH;
    casting->fishing_phase = 3;
    casting->phase_milli = 1400; /* casting의 단계 천분단위(phase_milli): 1400 저장 */
    int obstruction = grid_index(g, 44, 38);
    g->road[obstruction] = 3;
    expansion_boats_tick(w); /* 배목록 처리를 틱 처리를 수행함 (expansion_boats_tick) */
    CHECK_EQ(casting->fishing_phase, 0);
    g->road[obstruction] = 0;
    w->clock.tick = 108; /* w->clock.tick: 108 저장 */
    for (int tick = 0; tick < 200; tick++) {
        w->clock.tick++;
        expansion_boats_tick(w); /* 배목록 처리를 틱 처리를 수행함 (expansion_boats_tick) */
    }
    for (int i = 0; i < 4; i++)
        CHECK_EQ(w->villagers[i]->boat_port_id, 0); /* w->villagers[i]->boat_port_id의 기대값 0 일치 여부를 검사함 */
    core_destroy(w);
}
