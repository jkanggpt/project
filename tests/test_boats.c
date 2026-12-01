/* boats — 현행 기능별 회귀 사례 */
#include "fixtures/services.h"

void test_bridge_shared_water_invariance(void) {
    static const int sizes[6] = {0, 1, 3, 8, 10, 100};
    for (int facilities = 2; facilities <= 4; facilities++) {
        int reference = -1;
        for (int scenario = 0; scenario < 6; scenario++) {
            World *w = fx_services_fresh(817);
            CHECK(w);
            w->bank.capacity = 10000;
            for (int r = 0; r < CORE_RES_COUNT; r++)
                w->bank.amount[r] = 1000;
            w->bank.amount[CORE_RES_FOOD] = 0;
            for (int y = 17; y < 33; y++)
                for (int x = 17; x < 33; x++) {
                    int p = grid_index(&w->grid, x, y);
                    w->grid.terrain[p] =
                        (x >= 20 && x < 30 && y >= 20 && y < 30) ? CORE_TERRAIN_WATER : CORE_TERRAIN_GRASS;
                    w->grid.road[p] = 0;
                    w->grid.occupant[p] = 0;
                    w->expansion->tiles[p].tree_kind = 0;
                    w->expansion->tiles[p].tree_logs_milli = 0;
                }
            for (int i = 0; i < facilities; i++) {
                Building *b = fx_services_facility(w, CORE_BLD_FISHING_SPOT, 18, 20 + i * 3);
                CHECK(b);
                /* 공유 상한이 실제 걸리는 고정 요청으로 경로/면적 효과만 분리합니다. */
                b->daily_work_milli = 5400000;
                b->operating = 1;
            }
            expansion_ensure_building_serials(w);
            expansion_water_bodies(w);
            expansion_rebuild(w);
            int id = w->expansion->tiles[grid_index(&w->grid, 20, 20)].water_id;
            CoreWaterView before, after;
            CHECK_EQ(core_expansion_water(w, id, &before), CORE_OK);
            CHECK_EQ(before.area, 100);
            for (int k = 0; k < sizes[scenario]; k++) {
                int x = scenario == 5 ? 20 + k % 10 : 20 + k, y = scenario == 5 ? 20 + k / 10 : 25;
                w->grid.road[grid_index(&w->grid, x, y)] = 3;
            }
            expansion_rebuild(w);
            expansion_water_bodies(w);
            CHECK_EQ(core_expansion_water(w, id, &after), CORE_OK);
            CHECK_EQ(after.area, before.area);
            CHECK_EQ(after.cold, before.cold);
            CHECK_EQ(after.capacity_milli, before.capacity_milli);
            for (int y = 20; y < 30; y++)
                for (int x = 20; x < 30; x++)
                    CHECK_EQ(w->expansion->tiles[grid_index(&w->grid, x, y)].water_id, id);
            int food = w->bank.amount[CORE_RES_FOOD];
            expansion_daily(w);
            int delta = w->bank.amount[CORE_RES_FOOD] - food;
            if (reference < 0)
                reference = delta;
            else
                CHECK_EQ(delta, reference);
            CHECK(delta > 0);
            core_destroy(w);
        }
    }
}

void test_services_bridge_and_boats(void) {
    World *w = fx_services_fresh(16);
    CHECK(w);
    Grid *g = &w->grid;
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int center = grid_index(g, 20, 20);
    for (int mask = 0; mask < 16; mask++) {
        g->terrain[center] = CORE_TERRAIN_WATER;
        g->road[center] = 3;
        for (int d = 0; d < 4; d++) {
            int p = grid_index(g, 20 + dx[d], 20 + dy[d]);
            g->terrain[p] = CORE_TERRAIN_WATER;
            g->road[p] = (mask & (1 << d)) ? 3 : 0;
            g->occupant[p] = 0;
        }
        CHECK_EQ(core_expansion_bridge_mask(w, 20, 20), (~mask) & 15);
    }
    g->terrain[center] = CORE_TERRAIN_GRASS;
    CHECK_EQ(core_expansion_bridge_mask(w, 20, 20), 0);
    g->road[center] = 0;
    Building *b = fx_services_facility(w, CORE_BLD_PORT, 30, 30);
    CHECK(b);
    for (int y = 28; y < 48; y++)
        for (int x = 30; x < 56; x++) {
            int p = grid_index(g, x, y);
            g->terrain[p] = x >= b->x + b->w ? CORE_TERRAIN_WATER : CORE_TERRAIN_GRASS;
            g->road[p] = 0;
            g->occupant[p] = 0;
            w->expansion->tiles[p].tree_kind = 0;
            w->expansion->tiles[p].tree_logs_milli = 0;
        }
    expansion_water_bodies(w);
    expansion_rebuild(w);
    int water = expansion_adjacent_water_id(w, b);
    CHECK(water > 0);
    w->clock.tick = 54;
    for (int n = 1; n <= 4; n++) {
        Villager *v = w->villagers[n - 1];
        CHECK_EQ(entity_link_worker(b, v, 4), CORE_OK);
        v->at_target = 1;
        v->state = CORE_VS_WORKING;
        v->target = b;
        v->inside_building = b->id;
        v->current_x_milli = b->door_x * 1000 + 500;
        v->current_y_milli = b->door_y * 1000 + 500;
    }
    expansion_boats_tick(w);
    CHECK_EQ(w->expansion->boat_count, 2);
    CHECK_EQ(w->expansion->boats[0].crew_count, 2);
    CHECK_EQ(w->expansion->boats[1].crew_count, 2);
    int casting_ticks = 0;
    for (int tick = 0; tick < 40; tick++) {
        w->clock.tick++;
        expansion_boats_tick(w);
        for (int i = 0; i < 2; i++) {
            CoreBoatView *boat = &w->expansion->boats[i];
            int p = grid_index(g, boat->x_milli / 1000, boat->y_milli / 1000);
            CHECK_EQ(g->terrain[p], CORE_TERRAIN_WATER);
            CHECK_EQ(g->road[p], 0);
            if (boat->fishing_phase) {
                casting_ticks++;
                for (int back = 0; back <= 3; back++)
                    for (int side = -1; side <= 1; side++) {
                        int xx = boat->x_milli / 1000 - dx[boat->facing] * back + dy[boat->facing] * side;
                        int yy = boat->y_milli / 1000 - dy[boat->facing] * back - dx[boat->facing] * side;
                        int cell = grid_index(g, xx, yy);
                        CHECK_EQ(g->terrain[cell], CORE_TERRAIN_WATER);
                        CHECK_EQ(g->road[cell], 0);
                    }
            }
        }
    }
    CHECK(casting_ticks > 0);
    for (int i = 0; i < 4; i++)
        CHECK(w->villagers[i]->boat_port_id == b->id);
    CoreBoatView *casting = &w->expansion->boats[0];
    casting->x_milli = 44500;
    casting->y_milli = 36500;
    casting->next_x = 44;
    casting->next_y = 36;
    casting->facing = CORE_DIR_NORTH;
    casting->fishing_phase = 3;
    casting->phase_milli = 1400;
    int obstruction = grid_index(g, 44, 38);
    g->road[obstruction] = 3;
    expansion_boats_tick(w);
    CHECK_EQ(casting->fishing_phase, 0);
    g->road[obstruction] = 0;
    w->clock.tick = 108;
    for (int tick = 0; tick < 200; tick++) {
        w->clock.tick++;
        expansion_boats_tick(w);
    }
    for (int i = 0; i < 4; i++)
        CHECK_EQ(w->villagers[i]->boat_port_id, 0);
    core_destroy(w);
}
