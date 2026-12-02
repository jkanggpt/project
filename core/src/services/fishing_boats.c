/* expansion_services_boats.c — 생산과 수역 항로를 분리한 2인승 어선 */
#include "expansion.h"
#include "villager_ai.h"
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
static int water_ok(const World *w, int x, int y, int water) { /* 물 성공여부 관련 처리를 수행함 */
    if (!grid_in_bounds(&w->grid, x, y))
        return 0;
    int p = grid_index(&w->grid, x, y); /* p: 초기값으로 격자 인덱스 이용 */
    return w->grid.terrain[p] == CORE_TERRAIN_WATER && w->expansion->tiles[p].water_id == water &&
           !w->grid.road[p] && !w->grid.occupant[p] && w->grid.block[p] != GRID_BLOCK_WALL; /* int p의 초기값·계산식을 이어 구성함 */
}
/* 그물은 선체 바깥으로 약 두 칸 펼쳐집니다. 이웃 한 칸만 확인하면 해안·교량 위로 넘칩니다. */
static int net_water(const World *w, const CoreBoatView *boat, int facing) { /* 그물 물 관련 처리를 수행함 */
    int x = boat->x_milli / 1000, y = boat->y_milli / 1000;
    for (int back = 0; back <= 3; back++) /* int back = 0부터 back <= 3 동안 반복함 */
        for (int side = -1; side <= 1; side++)
            if (!water_ok(w, x - DX[facing] * back + DY[facing] * side,
                          y - DY[facing] * back - DX[facing] * side, boat->water_id)) /* if의 조건식에 y - DY[facing] * back - DX[facing] * side, boat->water_id)) 항목을 결합함 */
                return 0;
    return 1; /* 1 반환 */
}
static int launch(const World *w, const Building *b, int water, int *x, int *y) { /* launch 함수의 처리 범위를 정의함 */
    for (int yy = b->y - 1; yy <= b->y + b->h; yy++) /* int yy = b->y - 1부터 yy <= b->y + b->h 동안 반복함 */
        for (int xx = b->x - 1; xx <= b->x + b->w; xx++) {
            int d = (xx < b->x           ? b->x - xx
                     : xx >= b->x + b->w ? xx - b->x - b->w + 1 /* int d의 초기값·계산식을 이어 구성함 */
                                         : 0) +
                    (yy < b->y           ? b->y - yy
                     : yy >= b->y + b->h ? yy - b->y - b->h + 1 /* int d의 초기값·계산식을 이어 구성함 */
                                         : 0);
            if (d == 1 && water_ok(w, xx, yy, water)) {
                *x = xx; /* 가로좌표(x): 비교가로좌표(xx) 저장 */
                *y = yy;
                return 1; /* 1 반환 */
            }
        }
    return 0; /* 0 반환 */
}
static int next_water(World *w, int sx, int sy, int tx, int ty, int water, int *nx, int *ny) { /* 다음값 물 관련 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    Grid *g = &w->grid;
    if (!water_ok(w, tx, ty, water))
        return 0; /* 0 반환 */
    for (int p = 0; p < e->cells; p++)
        e->route_distance[p] = -1;
    int head = 0, tail = 0, target = grid_index(g, tx, ty), start = grid_index(g, sx, sy); /* 앞위치(head): 초기값으로 0, tail = 0, target = grid_index(g, tx, ty), start = grid_index(g, sx, sy) 이용 */
    e->queue[tail++] = target;
    e->route_distance[target] = 0;
    while (head < tail && e->route_distance[start] < 0) { /* head < tail && e->route_distance[start] < 0인 동안 반복함 */
        int p = e->queue[head++], x = p % g->width, y = p / g->width;
        for (int d = 0; d < 4; d++) {
            int xx = x + DX[d], yy = y + DY[d]; /* 비교가로좌표(xx): 초기값으로 x + DX[d], yy = y + DY[d] 이용 */
            if (!water_ok(w, xx, yy, water))
                continue;
            int q = grid_index(g, xx, yy); /* q: 초기값으로 격자 인덱스 이용 */
            if (e->route_distance[q] < 0) {
                e->route_distance[q] = e->route_distance[p] + 1;
                e->queue[tail++] = q; /* e->queue[tail++]: q 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (e->route_distance[start] < 0)
        return 0;
    *nx = sx; /* 다음가로값(nx): sx 저장 */
    *ny = sy;
    if (start == target)
        return 1; /* 1 반환 */
    for (int d = 0; d < 4; d++) {
        int xx = sx + DX[d], yy = sy + DY[d];
        if (water_ok(w, xx, yy, water) && /* water_ok(w, xx, yy, water) && 조건에 따라 분기함 */
            e->route_distance[grid_index(g, xx, yy)] == e->route_distance[start] - 1) {
            *nx = xx;
            *ny = yy; /* 다음세로값(ny): 비교세로좌표(yy) 저장 */
            return 1; /* 1 반환 */
        }
    }
    return 0; /* 0 반환 */
}
static void disembark(World *w, CoreBoatView *boat, const Building *port) { /* disembark 함수의 처리 범위를 정의함 */
    int x = port ? port->door_x : -1, y = port ? port->door_y : -1; /* 가로좌표(x): 초기값으로 port ? port->door_x : -1, y = port ? port->door_y : -1 이용 */
    if (!port) {
        int distance = INT32_MAX;
        for (int p = 0; p < w->expansion->cells; p++) /* int p = 0부터 p < w->expansion->cells 동안 반복함 */
            if (w->grid.cost[p] && w->grid.terrain[p] != CORE_TERRAIN_WATER && !w->grid.occupant[p] &&
                w->grid.block[p] != GRID_BLOCK_WALL) {
                int d = exp_dist(p % w->grid.width, p / w->grid.width, boat->x_milli / 1000, /* d: 초기값으로 exp_dist(p % w->grid.width, p / w->grid.width, boat->x_milli / 1000 이용 */
                                 boat->y_milli / 1000);
                if (d < distance) {
                    distance = d; /* 거리(distance): d 저장 */
                    x = p % w->grid.width;
                    y = p / w->grid.width; /* 세로좌표(y): p / w->grid.width 저장 */
                }
            }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (x < 0)
        return;
    for (int k = 0; k < boat->crew_count; k++) { /* int k = 0부터 k < boat->crew_count 동안 반복함 */
        Villager *v = entity_find_villager(w, boat->crew[k]);
        if (!v)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        v->boat_port_id = 0;
        v->current_x_milli = x * 1000 + 500;
        v->current_y_milli = y * 1000 + 500; /* v의 현재 세로좌표 천분단위(current_y_milli): y * 1000 + 500 저장 */
        v->loc_x = x;
        v->loc_y = y;
        v->inside_building = port ? port->id : 0; /* v의 실내건물(inside_building): port ? port->id : 0 저장 */
        if (v->state != CORE_VS_LEAVING) {
            CoreWorkSchedule schedule;
            if (port && v->workplace == port && !v->sick_ticks && v->health >= 50 && /* port && v->workplace == port && !v->sick_ticks && v->health >= 50 && 조건에 따라 분기함 */
                expansion_schedule(w, v, &schedule)) {
                vil_set_intent(v, CORE_VS_WORKING, (Building *)port, x, y, 0);
                v->at_target = 1; /* v의 at 목표(at_target): 1 저장 */
            } else
                vil_set_intent(v, CORE_VS_IDLE, NULL, x, y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
        }
        v->intent_rev++; /* v의 행동의도 rev(intent_rev)를 1 증가시킴 */
    }
    boat->crew_count = 0;
    boat->crew[0] = boat->crew[1] = 0; /* boat->crew[0]: boat->crew[1] = 0 저장 */
    boat->state = 0;
    boat->returning = 0; /* boat의 returning: 0 저장 */
}
int expansion_boat_hold(World *w, Villager *v) { /* 배 hold 관련 처리를 수행함 */
    if (!v->boat_port_id) /* v의 배 항구 식별자(boat_port_id) 값이 비어 있는지 확인함 */
        return 0;
    expansion_people_needs_tick(w, v);
    expansion_wellbeing_sample(w, v); /* 생활만족 표본 처리에 expansion_wellbeing_sample 함수를 이용함 */
    if (v->meal_day < exp_day(w) && expansion_bank_have(w, CORE_RES_FOOD) >= 1000) {
        expansion_bank_add(w, CORE_RES_FOOD, -1000, CORE_LEDGER_CONSUMPTION);
        v->meal_day = exp_day(w); /* v의 meal 일(meal_day): 현재 일자 저장 */
        v->needs.hunger = 100;
    }
    if (v->sick_ticks > 0) { /* v->sick_ticks > 0 조건에 따라 분기함 */
        v->sick_ticks--;
        if (!v->sick_ticks)
            v->flags &= ~CORE_VF_SICK; /* v의 표식(flags): ~CORE_VF_SICK 공통 비트를 남김 */
    }
    Building *b = entity_find_building(w, v->boat_port_id);
    CoreWorkSchedule schedule; /* 일정(schedule) 저장 공간을 선언함 */
    if (b && v->workplace == b && v->state != CORE_VS_LEAVING && !v->sick_ticks && v->health >= 50 &&
        expansion_schedule(w, v, &schedule)) {
        v->inside_building = 0; /* v의 실내건물(inside_building): 0 저장 */
        v->state = CORE_VS_WORKING;
        expansion_gain_xp(v, 4, b->type, expansion_begin_work(w, v, b)); /* gain 경험치 처리에 expansion_gain_xp 함수를 이용함 */
    }
    return 1; /* 1 반환 */
}
static int move_boat(World *w, CoreBoatView *boat) { /* move 배 관련 처리를 수행함 */
    int budget = 550; /* 예산(budget): 초기값으로 550 이용 */
    while (budget > 0) {
        int x = boat->x_milli / 1000, y = boat->y_milli / 1000;
        if (boat->returning && boat->x_milli == boat->home_x * 1000 + 500 && /* boat->returning && boat->x_milli == boat->home_x * 1000 + 500 && 조건에 따라 분기함 */
            boat->y_milli == boat->home_y * 1000 + 500)
            return 1;
        if (boat->x_milli == x * 1000 + 500 && boat->y_milli == y * 1000 + 500) { /* boat->x_milli == x * 1000 + 500 && boat->y_milli == y * 1000 + 500 조건에 따라 분기함 */
            int tx = boat->home_x, ty = boat->home_y, nx = x, ny = y;
            if (!boat->returning) {
                int points[289], count = 0; /* int points[289], count: 0 저장 */
                for (int yy = boat->home_y - 8; yy <= boat->home_y + 8; yy++)
                    for (int xx = boat->home_x - 8; xx <= boat->home_x + 8; xx++)
                        if (water_ok(w, xx, yy, boat->water_id)) /* water_ok(w, xx, yy, boat->water_id) 조건에 따라 분기함 */
                            points[count++] = grid_index(&w->grid, xx, yy);
                for (int retry = 0; retry < 6; retry++) {
                    if (count && boat->waypoint % 6) { /* count && boat->waypoint % 6 조건에 따라 분기함 */
                        int p = points[expansion_map_hash(boat->port_id, boat->waypoint % 6, boat->slot) %
                                       ((unsigned)count)];
                        tx = p % w->grid.width; /* tx: p % w->grid.width 저장 */
                        ty = p / w->grid.width;
                    } else {
                        tx = boat->home_x; /* tx: boat의 집 가로좌표(home_x) 저장 */
                        ty = boat->home_y;
                    }
                    if (x != tx || y != ty) /* x != tx || y != ty 조건에 따라 분기함 */
                        break;
                    boat->waypoint++; /* boat의 waypoint를 1 증가시킴 */
                }
            }
            if (!next_water(w, x, y, tx, ty, boat->water_id, &nx, &ny)) { /* !next_water(w, x, y, tx, ty, boat->water_id, &nx, &ny) 조건에 따라 분기함 */
                boat->waypoint++;
                return 0; /* 0 반환 */
            }
            boat->next_x = nx;
            boat->next_y = ny; /* boat의 다음값 세로좌표(next_y): 다음세로값(ny) 저장 */
        }
        if (!water_ok(w, boat->next_x, boat->next_y, boat->water_id)) {
            boat->x_milli = x * 1000 + 500; /* boat의 가로좌표천분값(x_milli): x * 1000 + 500 저장 */
            boat->y_milli = y * 1000 + 500;
            return 0; /* 0 반환 */
        }
        int dx = boat->next_x * 1000 + 500 - boat->x_milli, dy = boat->next_y * 1000 + 500 - boat->y_milli;
        if (!dx && !dy) /* !dx && !dy 조건에 따라 분기함 */
            return 1;
        boat->facing = dx > 0 ? 1 : dx < 0 ? 3 : dy < 0 ? 0 : 2;
        int step = abs(dx ? dx : dy); /* 단계(step): 초기값으로 정수 절댓값 이용 */
        if (step > budget)
            step = budget;
        if (dx) /* dx 조건에 따라 분기함 */
            boat->x_milli += dx > 0 ? step : -step;
        else
            boat->y_milli += dy > 0 ? step : -step; /* boat의 세로좌표천분값(y_milli): dy > 0 ? step : -step 더함 */
        budget -= step;
    }
    return 1; /* 1 반환 */
}
void expansion_boats_tick(World *w) { /* 배목록 처리를 틱 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    for (int i = 0; i < e->boat_count; i++) {
        CoreBoatView *boat = &e->boats[i];
        Building *port = entity_find_building(w, boat->port_id); /* 건물(port): 초기값으로 식별자로 찾은 건물 이용 */
        if (port && port->state != CORE_BSTATE_ACTIVE)
            port = NULL;
        if (!boat->crew_count) /* boat의 crew 개수(crew_count) 값이 비어 있는지 확인함 */
            continue;
        boat->previous_x_milli = boat->x_milli;
        boat->previous_y_milli = boat->y_milli; /* boat의 이전값 세로좌표 천분단위(previous_y_milli): boat의 세로좌표천분값(y_milli) 저장 */
        if (!port) {
            disembark(w, boat, NULL);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        for (int k = 0; k < boat->crew_count; k++) {
            Villager *v = entity_find_villager(w, boat->crew[k]); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
            CoreWorkSchedule schedule;
            if (!v || v->workplace != port || v->sick_ticks || v->health < 50 ||
                v->state == CORE_VS_LEAVING || w->expansion->alarm || !expansion_schedule(w, v, &schedule)) /* if의 조건식에 v->state == CORE_VS_LEAVING || w->expansion->alarm || !expansion_schedule(… 항목을 결합함 */
                boat->returning = 1;
        }
        int x = boat->x_milli / 1000, y = boat->y_milli / 1000; /* 가로좌표(x): 초기값으로 boat->x_milli / 1000, y = boat->y_milli / 1000 이용 */
        if (!water_ok(w, x, y, boat->water_id)) {
            int found = 0;
            for (int d = 0; d < 4; d++) /* int d = 0부터 d < 4 동안 반복함 */
                if (water_ok(w, x + DX[d], y + DY[d], boat->water_id)) {
                    x += DX[d];
                    y += DY[d]; /* 세로좌표(y): DY[d] 더함 */
                    boat->x_milli = x * 1000 + 500;
                    boat->y_milli = y * 1000 + 500;
                    boat->next_x = x; /* boat의 다음값 가로좌표(next_x): 가로좌표(x) 저장 */
                    boat->next_y = y;
                    found = 1;
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
            if (!found) {
                boat->blocked = 1; /* boat의 막힘(blocked): 1 저장 */
                boat->state = 3;
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
        }
        if (boat->returning && !water_ok(w, boat->home_x, boat->home_y, boat->water_id)) { /* boat->returning && !water_ok(w, boat->home_x, boat->home_y, boat->water_id) 조건에 따라 분기함 */
            if (!launch(w, port, boat->water_id, &boat->home_x, &boat->home_y)) {
                boat->blocked = 1;
                boat->state = 3; /* boat의 상태(state): 3 저장 */
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
        }
        if (boat->returning && x == boat->home_x && y == boat->home_y) { /* boat->returning && x == boat->home_x && y == boat->home_y 조건에 따라 분기함 */
            disembark(w, boat, port);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (boat->returning)
            boat->fishing_phase = boat->phase_milli = 0; /* boat의 어업 단계(fishing_phase): boat->phase_milli = 0 저장 */
        else if (boat->fishing_phase && !net_water(w, boat, boat->facing)) {
            boat->fishing_phase = boat->phase_milli = 0;
            boat->cruise_ticks = 1; /* boat의 cruise 틱수(cruise_ticks): 1 저장 */
        } else if (boat->fishing_phase) {
            boat->phase_milli += 833;
            if (boat->phase_milli < 2800) { /* boat->phase_milli < 2800 조건에 따라 분기함 */
                boat->fishing_phase = boat->phase_milli < 400    ? 1
                                      : boat->phase_milli < 800  ? 2
                                      : boat->phase_milli < 2000 ? 3 /* boat->fishing_phase의 초기값·계산식을 이어 구성함 */
                                      : boat->phase_milli < 2500 ? 4
                                                                 : 5;
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            boat->fishing_phase = boat->phase_milli = 0;
            boat->cruise_ticks = /* boat->fishing_phase의 초기값·계산식을 이어 구성함 */
                3 + (int)(expansion_map_hash(w->seed, w->clock.tick, boat->port_id + boat->slot) % 4);
        } else if (--boat->cruise_ticks <= 0) {
            for (int d = 0; d < 4; d++) { /* int d = 0부터 d < 4 동안 반복함 */
                int face = (boat->facing + d) % 4;
                if (net_water(w, boat, face)) {
                    boat->facing = face; /* boat의 facing: face 저장 */
                    boat->fishing_phase = 1;
                    boat->phase_milli = 0;
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
            }
            if (boat->fishing_phase) /* boat->fishing_phase 조건에 따라 분기함 */
                continue;
            boat->cruise_ticks = 1; /* boat의 cruise 틱수(cruise_ticks): 1 저장 */
        }
        if (!move_boat(w, boat)) {
            boat->blocked = 1; /* boat의 막힘(blocked): 1 저장 */
            boat->state = 3;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (boat->returning && boat->x_milli == boat->home_x * 1000 + 500 &&
            boat->y_milli == boat->home_y * 1000 + 500) { /* if의 조건식에 boat->y_milli == boat->home_y * 1000 + 500) { 항목을 결합함 */
            disembark(w, boat, port);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        boat->blocked = 0;
        boat->state = boat->returning ? 2 : 1; /* boat의 상태(state): boat->returning ? 2 : 1 저장 */
        for (int k = 0; k < boat->crew_count; k++) {
            Villager *v = entity_find_villager(w, boat->crew[k]);
            if (v) { /* v 조건에 따라 분기함 */
                v->current_x_milli = boat->x_milli;
                v->current_y_milli = boat->y_milli;
                v->inside_building = 0; /* v의 실내건물(inside_building): 0 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if ((b->type != CORE_BLD_PORT && b->type != CORE_BLD_FISHING_SPOT) || b->state != CORE_BSTATE_ACTIVE) /* (b->type != CORE_BLD_PORT && b->type != CORE_BLD_FISHING_SPOT) || b->state != CORE… 조건으로 완공·가동 상태를 구분함 */
            continue;
        int water = expansion_adjacent_water_id(w, b), x, y;
        if (!water || !launch(w, b, water, &x, &y)) /* !water || !launch(w, b, water, &x, &y) 조건에 따라 분기함 */
            continue;
        int waiting = 0, active = 0, singles = 0, reforming = 0;
        for (int k = 0; k < b->worker_count; k++) /* int k = 0부터 k < b->worker_count 동안 반복함 */
            waiting += !b->workers[k]->boat_port_id && expansion_working_present(w, b, b->workers[k]);
        for (int k = 0; k < e->boat_count; k++)
            if (e->boats[k].port_id == b->id && e->boats[k].crew_count) { /* e->boats[k].port_id == b->id && e->boats[k].crew_count 조건에 따라 분기함 */
                active += e->boats[k].crew_count;
                singles += e->boats[k].crew_count == 1;
                reforming |= e->boats[k].returning == 2; /* reforming: e->boats[k].returning == 2 비트 표식을 합침 */
            }
        if ((active == 1 && waiting > 0) || (active == 2 && singles == 2)) {
            for (int k = 0; k < e->boat_count; k++) /* int k = 0부터 k < e->boat_count 동안 반복함 */
                if (e->boats[k].port_id == b->id && e->boats[k].crew_count)
                    e->boats[k].returning = 2;
            reforming = 1; /* reforming: 1 저장 */
        }
        if (reforming)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        for (int slot = 0; slot < (b->type == CORE_BLD_PORT ? 2 : 1); slot++) {
            CoreBoatView *boat = NULL;
            for (int j = 0; j < e->boat_count; j++) /* int j = 0부터 j < e->boat_count 동안 반복함 */
                if (e->boats[j].port_id == b->id && e->boats[j].slot == slot)
                    boat = &e->boats[j];
            if (boat && boat->crew_count) /* boat && boat->crew_count 조건에 따라 분기함 */
                continue;
            Villager *crew[2] = {0};
            int count = 0; /* 개수(count): 초기값으로 0 이용 */
            for (int j = 0; j < b->worker_count && count < 2; j++) {
                Villager *v = b->workers[j];
                if (!v->boat_port_id && !v->sick_ticks && v->health >= 50 && /* !v->boat_port_id && !v->sick_ticks && v->health >= 50 && 조건에 따라 분기함 */
                    expansion_working_present(w, b, v))
                    crew[count++] = v; /* crew[count++]: 주민(v) 저장 */
            }
            if (!count)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            if (!boat) {
                for (int j = 0; j < e->boat_count; j++)
                    if (!e->boats[j].crew_count && !entity_find_building(w, e->boats[j].port_id)) { /* !e->boats[j].crew_count && !entity_find_building(w, e->boats[j].port_id) 조건에 따라 분기함 */
                        boat = &e->boats[j];
                        break; /* 현재 반복 또는 선택 분기를 종료함 */
                    }
                if (!boat && e->boat_count < CORE_EXP_MAX_BOATS)
                    boat = &e->boats[e->boat_count++]; /* 어선 정보(boat): &e->boats[e->boat_count++] 저장 */
            }
            if (!boat)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            *boat = (CoreBoatView){0};
            boat->port_id = b->id;
            boat->slot = slot; /* boat의 슬롯(slot): 슬롯(slot) 저장 */
            boat->state = 1;
            boat->boat_kind = b->type == CORE_BLD_PORT;
            boat->cruise_ticks = 3 + (b->id + slot) % 4; /* boat의 cruise 틱수(cruise_ticks): 3 + (b->id + slot) % 4 저장 */
            boat->water_id = water;
            int lx = x, ly = y;
            if (slot) { /* slot 조건에 따라 분기함 */
                int best = -1;
                for (int yy = b->y - 1; yy <= b->y + b->h; yy++)
                    for (int xx = b->x - 1; xx <= b->x + b->w; xx++) { /* int xx = b->x - 1부터 xx <= b->x + b->w 동안 반복함 */
                        int d = (xx < b->x           ? b->x - xx
                                 : xx >= b->x + b->w ? xx - b->x - b->w + 1
                                                     : 0) + /* int d의 초기값·계산식을 이어 구성함 */
                                (yy < b->y           ? b->y - yy
                                 : yy >= b->y + b->h ? yy - b->y - b->h + 1
                                                     : 0); /* int d의 초기값·계산식을 이어 구성함 */
                        if (d == 1 && water_ok(w, xx, yy, water)) {
                            int score = exp_dist(xx, yy, x, y);
                            if (score > best) { /* score > best 조건에 따라 분기함 */
                                best = score;
                                lx = xx;
                                ly = yy; /* ly: 비교세로좌표(yy) 저장 */
                            }
                        }
                    } /* 현재 조건·반복 블록의 처리를 마침 */
            }
            x = lx;
            y = ly; /* 세로좌표(y): ly 저장 */
            boat->home_x = boat->next_x = x;
            boat->home_y = boat->next_y = y;
            boat->x_milli = x * 1000 + 500; /* boat의 가로좌표천분값(x_milli): x * 1000 + 500 저장 */
            boat->y_milli = y * 1000 + 500;
            boat->previous_x_milli = boat->x_milli;
            boat->previous_y_milli = boat->y_milli; /* boat의 이전값 세로좌표 천분단위(previous_y_milli): boat의 세로좌표천분값(y_milli) 저장 */
            boat->crew_count = count;
            for (int k = 0; k < count; k++) {
                boat->crew[k] = crew[k]->id; /* boat->crew[k]: crew[k]->id 저장 */
                crew[k]->boat_port_id = b->id;
                crew[k]->inside_building = 0;
                crew[k]->current_x_milli = boat->x_milli; /* crew[k]->current_x_milli: boat의 가로좌표천분값(x_milli) 저장 */
                crew[k]->current_y_milli = boat->y_milli; /* crew[k]->current_y_milli: boat의 세로좌표천분값(y_milli) 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
CORE_API int32_t core_expansion_copy_boats(const CoreWorld *w, CoreBoatView *out, int32_t capacity, /* 배목록 처리를 복사함 */
                                           int32_t *count) { /* core_expansion_copy_boats 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !count || capacity < 0 || (!out && capacity))
        return CORE_ERR_NULL_ARG;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    *count = 0;
    for (int i = 0; i < w->expansion->boat_count; i++) /* int i = 0부터 i < w->expansion->boat_count 동안 반복함 */
        if (w->expansion->boats[i].crew_count)
            (*count)++;
    if (capacity < *count) /* capacity < *count 조건에 따라 분기함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    int n = 0;
    for (int i = 0; i < w->expansion->boat_count; i++) /* int i = 0부터 i < w->expansion->boat_count 동안 반복함 */
        if (w->expansion->boats[i].crew_count)
            out[n++] = w->expansion->boats[i];
    return CORE_OK; /* 성공 코드를 반환함 */
}
