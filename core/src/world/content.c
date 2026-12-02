/* expansion_world.c — 확장 월드·생물군계·자원 은행과 저빈도 시계 */
#include "expansion.h"
#include "test_tools.h"
#include "mem.h" /* mem.h의 선언을 이용함 */
#include "nature.h"
#include "placement.h"
#include "population.h" /* population.h의 선언을 이용함 */
#include "rank.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_allocate(World *w) { /* 할당 관련 처리를 수행함 */
    if (w->expansion)
        return CORE_OK; /* 성공 코드를 반환함 */
    w->expansion = (ExpansionState *)mem_calloc(1, sizeof(*w->expansion));
    if (!w->expansion)
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    for (int r = 0; r < 30; r++)
        w->expansion->trade_remainder[r] = 500000;
    w->expansion->tax = 2; /* w->expansion->tax: 2 저장 */
    w->expansion->tax_day = -1;
    w->expansion->dirty = 1;
    w->expansion->next_person_id = 1; /* w->expansion->next_person_id: 1 저장 */
    w->expansion->next_animal_id = 1;
    w->expansion->immigration_day = 7;
    w->expansion->candidate_day = -1; /* w->expansion->candidate_day: -1 저장 */
    if (!w->defs.expanded)
        expansion_fill_definitions(&w->defs);
    memcpy(w->base_buildings, w->defs.buildings, sizeof(w->base_buildings)); /* w->defs.buildings 내용을 w의 기준값 건물목록(base_buildings)로 복사함 */
    world_refresh_keep_definitions(w);
    return expansion_setup_research(w); /* expansion_setup_research 반환값 반환 */
}
int expansion_resize(World *w) { /* 크기조정 관련 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    size_t cells = (size_t)w->grid.width * w->grid.height;
    if (!e || !cells || cells > 256 * 256)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (e->cells == (int)cells)
        return CORE_OK;
    if (e->cells) /* e->cells 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    e->tiles = (CoreExpansionTileView *)mem_calloc(cells, sizeof(*e->tiles));
    e->visible = (uint8_t *)mem_calloc(cells, 1); /* e의 현재시야(visible): 추적 가능한 0 초기화 메모리 저장 */
    e->static_visible = (uint8_t *)mem_calloc(cells, 1);
    e->work_visible = (uint8_t *)mem_calloc(cells, 1);
    e->protected_cells = (uint8_t *)mem_calloc(cells, 1); /* e의 보호구역 전체칸수(protected_cells): 추적 가능한 0 초기화 메모리 저장 */
    e->connected = (uint8_t *)mem_calloc(cells, 1);
    e->distance = (int32_t *)mem_calloc(cells, sizeof(int32_t));
    e->queue = (int32_t *)mem_calloc(cells, sizeof(int32_t)); /* e의 대기열(queue): 추적 가능한 0 초기화 메모리 저장 */
    e->water_area = (int32_t *)mem_calloc(cells, sizeof(int32_t));
    if (!e->tiles || !e->visible || !e->static_visible || !e->work_visible || !e->protected_cells ||
        !e->connected || !e->distance || !e->queue || !e->water_area) /* if의 조건식에 !e->connected || !e->distance || !e->queue || !e->water_area) 항목을 결합함 */
        return CORE_ERR_OUT_OF_MEMORY;
    e->water_cold = (uint8_t *)mem_calloc(cells, 1);
    e->region_map = (uint8_t *)mem_calloc(cells, 1); /* e의 생태지역 지도(region_map): 추적 가능한 0 초기화 메모리 저장 */
    e->route_distance = (int32_t *)mem_calloc(cells, sizeof(int32_t));
    e->route_heap = (int32_t *)mem_calloc(cells, sizeof(int32_t));
    e->route_heap_pos = (int32_t *)mem_calloc(cells, sizeof(int32_t)); /* e의 이동경로 힙 pos(route_heap_pos): 추적 가능한 0 초기화 메모리 저장 */
    if (!e->water_cold || !e->region_map || !e->route_distance || !e->route_heap || !e->route_heap_pos)
        return CORE_ERR_OUT_OF_MEMORY;
    e->cells = (int)cells; /* e의 전체칸수(cells): (int)cells 저장 */
    return CORE_OK;
}
void expansion_free(World *w) { /* 해제 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    if (!e)
        return; /* 현재 함수 처리를 끝냄 */
    mem_free(e->tiles);
    mem_free(e->visible);
    mem_free(e->static_visible); /* 추적 할당한 메모리를 해제함 */
    mem_free(e->work_visible);
    mem_free(e->protected_cells);
    mem_free(e->connected); /* 추적 할당한 메모리를 해제함 */
    mem_free(e->distance);
    mem_free(e->queue);
    mem_free(e->water_area); /* 추적 할당한 메모리를 해제함 */
    mem_free(e->water_cold);
    mem_free(e->region_map);
    mem_free(e->route_distance); /* 추적 할당한 메모리를 해제함 */
    mem_free(e->route_heap);
    mem_free(e->route_heap_pos);
    mem_free(e); /* 추적 할당한 메모리를 해제함 */
    w->expansion = NULL;
}
static uint32_t terrain_noise(int x, int y, int seed) { /* 지형 잡음 관련 처리를 수행함 */
    uint32_t n = (uint32_t)x * 0x9e3779b9u ^ (uint32_t)y * 0x85ebca6bu ^ (uint32_t)seed;
    n ^= n >> 16;
    n *= 0x7feb352du; /* n: 0x7feb352du 곱함 */
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16); /* n ^ (n >> 16) 반환 */
}

static void set_tree(CoreExpansionTileView *t, int kind, int mature) { /* 나무 처리를 설정함 */
    static const int logs[4] = {12, 28, 50, 24}; /* logs[4]: 배열·구조체 초기 항목을 지정함 */
    t->tree_kind = kind;
    t->tree_age = mature ? core_expansion_tree_mature_age(kind) : 1000;
    t->tree_logs_milli = logs[kind - 1] * 1000; /* t의 나무 원목 천분단위(tree_logs_milli): logs[kind - 1] * 1000 저장 */
}
void expansion_water_bodies(World *w) { /* expansion_water_bodies: 이어진 수역의 구역 번호를 재구축함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int i;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    e->water_count = 0; /* e의 물 개수(water_count): 0 저장 */
    memset(e->water_area, 0, (size_t)e->cells * sizeof(int32_t));
    for (i = 0; i < e->cells; i++)
        e->tiles[i].water_id = 0; /* e->tiles[i].water_id: 0 저장 */
    for (i = 0; i < e->cells; i++)
        if (w->grid.terrain[i] == CORE_TERRAIN_WATER && !e->tiles[i].water_id) {
            int head = 0, tail = 0, id = ++e->water_count; /* 앞위치(head): 초기값으로 0, tail = 0, id = ++e->water_count 이용 */
            e->queue[tail++] = i;
            e->tiles[i].water_id = id;
            while (head < tail) { /* head < tail인 동안 반복함 */
                int p = e->queue[head++], k;
                for (k = 0; k < 4; k++) {
                    int x = p % w->grid.width + dx[k], y = p / w->grid.width + dy[k], n; /* 가로좌표(x): 초기값으로 p % w->grid.width + dx[k], y = p / w->grid.width + dy[k], n 이용 */
                    if (!grid_in_bounds(&w->grid, x, y))
                        continue;
                    n = grid_index(&w->grid, x, y); /* n: 격자 인덱스 저장 */
                    if (w->grid.terrain[n] == CORE_TERRAIN_WATER && !e->tiles[n].water_id) {
                        e->tiles[n].water_id = id;
                        e->queue[tail++] = n; /* e->queue[tail++]: n 저장 */
                    }
                }
            } /* 현재 조건·반복 블록의 처리를 마침 */
            e->water_area[id - 1] = tail;
            memset(w->grid.scratch_mark, 0, (size_t)e->cells);
            int cold = 0, land = 0; /* cold: 초기값으로 0, land = 0 이용 */
            for (int q = 0; q < tail; q++) {
                int p = e->queue[q], xx, yy;
                for (yy = p / w->grid.width - 2; yy <= p / w->grid.width + 2; yy++) /* yy = p / w->grid.width - 2부터 yy <= p / w->grid.width + 2 동안 반복함 */
                    for (xx = p % w->grid.width - 2; xx <= p % w->grid.width + 2; xx++) {
                        int n, b;
                        if (!grid_in_bounds(&w->grid, xx, yy) || /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                            exp_dist(xx, yy, p % w->grid.width, p / w->grid.width) > 2)
                            continue;
                        n = grid_index(&w->grid, xx, yy); /* n: 격자 인덱스 저장 */
                        if (w->grid.terrain[n] == CORE_TERRAIN_WATER || w->grid.scratch_mark[n])
                            continue;
                        w->grid.scratch_mark[n] = 1; /* w->grid.scratch_mark[n]: 1 저장 */
                        land++;
                        b = e->tiles[n].biome;
                        cold += b == CORE_BIOME_SNOW ? 2 : b == CORE_BIOME_TAIGA ? 1 : 0; /* cold: b == CORE_BIOME_SNOW ? 2 : b == CORE_BIOME_TAIGA ? 1 : 0 더함 */
                    }
            }
            e->water_cold[id - 1] = (uint8_t)(land && cold * 10 >= land * 6); /* e->water_cold[id - 1]: (uint8_t)(land && cold * 10 >= land * 6) 저장 */
        }
}
int expansion_new_world(World *w) { /* 월드 처리를 생성함 */
    ExpansionState *e = w->expansion;
    int i, x, y, rc;
    { /* 가로차이(dx)의 순서에 맞춰 { 초기 데이터를 배치함 */
        int status = expansion_generate_biomes(w);
        if (status != CORE_OK)
            return status; /* 처리상태(status) 반환 */
    }
    for (i = 0; i < e->cells; i++) {
        CoreExpansionTileView *t = &e->tiles[i]; /* 타일 정보(t): 초기값으로 &e->tiles[i] 이용 */
        uint32_t n;
        int chance, near;
        x = i % w->grid.width; /* 가로좌표(x): i % w->grid.width 저장 */
        y = i / w->grid.width;
        n = terrain_noise(x, y, w->seed);
        t->ore_kind = -1; /* t의 광석 종류(ore_kind): -1 저장 */
        near = exp_dist(x, y, w->keep_x, w->keep_y);
        if (near < 10 && t->biome == 7)
            t->biome = 0; /* t의 바이옴(biome): 0 저장 */
        w->grid.terrain[i] =
            t->biome == 7 ? CORE_TERRAIN_WATER : (t->biome == 3 ? CORE_TERRAIN_ROCK : CORE_TERRAIN_GRASS);
        chance = t->biome == 1   ? 65 /* 확률(chance): t->biome == 1 ? 65 저장 */
                 : t->biome == 2 ? 75
                 : t->biome == 4 ? 20
                 : t->biome == 5 ? 15 /* w->grid.terrain[i]의 초기값·계산식을 이어 구성함 */
                 : t->biome == 0 ? 8
                                 : 0;
        if ((int)(n % 100) < chance) { /* (int)(n % 100) < chance 조건에 따라 분기함 */
            int kind = t->biome == 2 ? 2 : ((n >> 12) % 5 == 0 ? 1 : 3);
            if (t->biome == 2 && (n >> 20) % 16 == 0)
                kind = 4; /* 종류(kind): 4 저장 */
            set_tree(t, kind, (n >> 8) % 5 != 0);
            w->grid.terrain[i] = CORE_TERRAIN_FOREST; /* w->grid.terrain[i]: 코어 지형 forest(CORE_TERRAIN_FOREST) 저장 */
        }
        if (t->biome != 7 && (n >> 16) % 1000 < (unsigned)(t->biome == 3 ? 90 : 5)) {
            static const int ores[5] = {CORE_RES_STONE, CORE_RES_IRON_ORE, CORE_RES_COAL, CORE_RES_GOLD_ORE, /* ores[5]: 배열·구조체 초기 항목을 지정함 */
                                        CORE_RES_MANA};
            static const int sizes[5][3] = {
                {250, 750, 1800}, {180, 500, 1200}, {150, 450, 1000}, {40, 110, 280}, {30, 90, 220}}; /* ores의 순서에 맞춰 {250, 750, 1800}, {180, 500, 1200}, {150, 450, 1000}, {40, 110, 280}, {30, 90, 220}} 초기 데이터를 배치함 */
            int kind = (int)((n >> 5) % 100);
            kind = kind < 40 ? 0 : kind < 69 ? 1 : kind < 95 ? 2 : kind < 98 ? 3 : 4;
            t->ore_kind = ores[kind]; /* t의 광석 종류(ore_kind): ores[kind] 저장 */
            t->ore_milli = sizes[kind][(n >> 22) % 3] * 1000;
        }
        if (abs(x - w->keep_x) <= 3 && abs(y - w->keep_y) <= 3) { /* abs(x - w->keep_x) <= 3 && abs(y - w->keep_y) <= 3 조건에 따라 분기함 */
            memset(t, 0, sizeof(*t));
            t->ore_kind = -1;
            w->grid.terrain[i] = CORE_TERRAIN_GRASS; /* w->grid.terrain[i]: 코어 지형 grass(CORE_TERRAIN_GRASS) 저장 */
        }
    }
    for (y = -2; y <= 2; y++) /* y = -2부터 y <= 2 동안 반복함 */
        for (x = 0; x < 5; x++) {
            i = grid_index(&w->grid, w->keep_x + 10 + x, w->keep_y + y);
            if (e->tiles[i].biome == CORE_BIOME_LAKE) /* e->tiles[i].biome == CORE_BIOME_LAKE 조건에 따라 분기함 */
                e->tiles[i].biome = CORE_BIOME_GRASS;
            set_tree(&e->tiles[i], 2, 1);
            w->grid.terrain[i] = CORE_TERRAIN_FOREST; /* w->grid.terrain[i]: 코어 지형 forest(CORE_TERRAIN_FOREST) 저장 */
        }
    i = grid_index(&w->grid, w->keep_x - 10, w->keep_y - 8);
    e->tiles[i].ore_kind = CORE_RES_STONE; /* e->tiles[i].ore_kind: 코어 res 돌(CORE_RES_STONE) 저장 */
    e->tiles[i].ore_milli = 750000;
    i = grid_index(&w->grid, w->keep_x + 20, w->keep_y - 4);
    e->tiles[i].ore_kind = CORE_RES_IRON_ORE; /* e->tiles[i].ore_kind: 코어 res 철 광석(CORE_RES_IRON_ORE) 저장 */
    e->tiles[i].ore_milli = 500000;
    memcpy(w->bank.amount, ECO_START_RESOURCES, sizeof(w->bank.amount));
    w->bank.individual_limits = 1; /* w->bank.individual_limits: 1 저장 */
    w->bank.capacity = 250;
    expansion_water_bodies(w);
    { /* ores의 순서에 맞춰 { 초기 데이터를 배치함 */
        Building *well = entity_add_building(w, CORE_BLD_WELL);
        const BuildingDef *d = world_building_def(w, CORE_BLD_WELL);
        if (!well) /* 건물(well) 중 누락된 인자가 있는지 확인함 */
            return CORE_ERR_OUT_OF_MEMORY;
        well->x = w->keep_x + 4;
        well->y = w->keep_y + 2; /* well의 세로좌표(y): w->keep_y + 2 저장 */
        well->w = well->h = 1;
        well->door_x = well->x;
        well->door_y = well->y + 1; /* well의 door 세로좌표(door_y): well->y + 1 저장 */
        well->state = CORE_BSTATE_ACTIVE;
        well->hp = d->max_hp;
        well->completed_day = 1; /* well의 completed 일(completed_day): 1 저장 */
        i = grid_index(&w->grid, well->x, well->y);
        memset(&e->tiles[i], 0, sizeof(e->tiles[i]));
        e->tiles[i].ore_kind = -1; /* e->tiles[i].ore_kind: -1 저장 */
        w->grid.terrain[i] = CORE_TERRAIN_GRASS;
    }
    expansion_generate_world_content(w); /* 월드 content 처리를 생성함 (expansion_generate_world_content) */
    if (e->error)
        return e->error;

    expansion_capacity(w); /* 건물·연구를 반영한 자원 저장 상한을 갱신함 */
    expansion_rebuild(w);
    expansion_ecology_init(w);
    for (int pass = 0; pass < 100; pass++) /* int pass = 0부터 pass < 100 동안 반복함 */
        for (int region = 0; region < e->region_count; region++)
            if (e->regions[region].count < e->regions[region].target)
                expansion_animal_spawn(w, region, 1); /* 동물 spawn 처리에 expansion_animal_spawn 함수를 이용함 */
    e->candidate_day = -1;
    expansion_candidates(w);
    e->dirty = 1; /* e의 갱신필요여부(dirty): 1 저장 */
    rc = e->error;
    return rc ? rc : CORE_OK; /* rc ? rc : CORE_OK 반환 */
}
int expansion_bank_have(const World *w, int resource) { /* expansion_bank_have: 천분 단위로 사용 가능한 자원량을 조회함 */
    int64_t value = (int64_t)w->bank.amount[resource] * 1000 + w->expansion->fractional[resource]; /* 값(value): 초기값으로 (int64_t)w->bank.amount[resource] * 1000 + w->expansion->fractional[resou… 이용 */
    return value > INT32_MAX ? INT32_MAX : (int)value;
}
int expansion_bank_add(World *w, int resource, int amount, int category) { /* expansion_bank_add: 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    int64_t before = (int64_t)w->bank.amount[resource] * 1000 + w->expansion->fractional[resource],
            after = before + amount;
    int64_t limit = (int64_t)eco_bank_limit(&w->bank, resource) * 1000; /* 한도(limit): 초기값으로 (int64_t)eco_bank_limit(&w->bank, resource) * 1000 이용 */
    int old = w->bank.amount[resource];
    if (after < 0)
        after = 0; /* 이후(after): 0 저장 */
    if (amount > 0 && after > limit)
        after = before > limit ? before : limit;
    w->bank.amount[resource] = (int32_t)(after / 1000); /* w->bank.amount[resource]: (int32_t)(after / 1000) 저장 */
    w->expansion->fractional[resource] = (int32_t)(after % 1000);
    if (resource == CORE_RES_LOGS && w->expansion->magic_logs_milli > after)
        w->expansion->magic_logs_milli = (int32_t)after; /* w->expansion->magic_logs_milli: (int32_t)after 저장 */
    w->ledger.today[resource][category] += w->bank.amount[resource] - old;
    if (amount > 0 && (resource == CORE_RES_FOOD || resource == CORE_RES_STONE))
        achievement_resource_changed(w, resource); /* 업적 자원 변경여부 처리에 achievement_resource_changed 함수를 이용함 */
    if (w->expansion->production_owner) {
        Building *b=w->expansion->production_owner;
        int day=w->expansion->production_day_override?w->expansion->production_day_override:exp_day(w); /* 일자(day): 초기값으로 w->expansion->production_day_override?w->expansion->production_day_overri… 이용 */
        if(!b->production.day_serial)expansion_record_roll(&b->production,exp_day(w));
        expansion_record_add(&b->production,day,resource,(int)(after-before)); /* 기록 처리를 추가함 (expansion_record_add) */
    }
    return (int)(after - before); /* (int)(after - before) 반환 */
}
int expansion_fuel(World *w, int requested, int consume) { /* 연료 관련 처리를 수행함 */
    static const int order[3] = {CORE_RES_COAL, CORE_RES_LOGS, CORE_RES_WOOD}; /* order[3]: 배열·구조체 초기 항목을 지정함 */
    int available = w->expansion->fuel_milli, i, need = requested;
    for (i = 0; i < 3; i++) {
        int64_t add = (int64_t)w->bank.amount[order[i]] * (i == 0 ? EXPANSION_COAL_FUEL_MILLI : 1000); /* 추가(add): 초기값으로 (int64_t)w->bank.amount[order[i]] * (i == 0 ? EXPANSION_COAL_FUEL_MILLI :… 이용 */
        available = add > INT32_MAX - available ? INT32_MAX : available + (int)add;
    }
    if (!consume) /* consume 중 누락된 인자가 있는지 확인함 */
        return available;
    if (need > available)
        need = available; /* 필요량(need): 가용량(available) 저장 */
    {
        int target = need, credit = w->expansion->fuel_milli;
        for (i = 0; i < 3 && credit < target; i++) { /* i = 0부터 i < 3 && credit < target 동안 반복함 */
            int unit = i == 0 ? EXPANSION_COAL_FUEL_MILLI : 1000, take = (target - credit + unit - 1) / unit;
            if (take > w->bank.amount[order[i]])
                take = w->bank.amount[order[i]]; /* take: w->bank.amount[order[i]] 저장 */
            (void)expansion_bank_add(w, order[i], -take*1000, CORE_LEDGER_HEATING);
            if (order[i] == CORE_RES_LOGS &&
                w->expansion->magic_logs_milli > expansion_bank_have(w, CORE_RES_LOGS)) /* if의 조건식에 w->expansion->magic_logs_milli > expansion_bank_have(w, CORE_RES_LOGS)) 항목을 결합함 */
                w->expansion->magic_logs_milli = expansion_bank_have(w, CORE_RES_LOGS);
            credit += take * unit; /* credit: take * unit 더함 */
        }
        w->expansion->fuel_milli = credit - target;
        Building *b=w->expansion->production_owner; /* 건물(b): 초기값으로 w->expansion->production_owner 이용 */
        if(b) {
            int day=w->expansion->production_day_override?w->expansion->production_day_override:exp_day(w);
            int32_t *total=day==b->production.previous_day?&b->production.fuel_yesterday:&b->production.fuel_today; /* 합계(total): 초기값으로 day==b->production.previous_day?&b->production.fuel_yesterday:&b->product… 이용 */
            *total=*total>INT32_MAX-target?INT32_MAX:*total+target; /* 합계(total): *total>INT32_MAX-target?INT32_MAX:*total+target 저장 */
        }
    }
    return need; /* 필요량(need) 반환 */
}
void expansion_capacity(World *w) { /* expansion_capacity: 건물·연구를 반영한 자원 저장 상한을 갱신함 */
    static const int base[CORE_RES_COUNT] = { /* base[CORE_RES_COUNT]: 배열·구조체 초기 항목을 지정함 */
        ECO_MAX_AMOUNT, 200, 250, 150, 150, 100, 200, 100, 100, 100, 100, 100, 60, 60, 100};
    int r, i;
    memcpy(w->bank.limits, base, sizeof(base)); /* 기준값(base) 내용을 w->bank.limits로 복사함 */
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if (b->state != CORE_BSTATE_ACTIVE) /* b->state != CORE_BSTATE_ACTIVE 조건으로 완공·가동 상태를 구분함 */
            continue;
        if (b->type == CORE_BLD_GRANARY)
            w->bank.limits[CORE_RES_FOOD] += 650; /* w->bank.limits[CORE_RES_FOOD]: 650 더함 */
        if (b->type == CORE_BLD_WAREHOUSE || b->type == CORE_BLD_LOGISTICS) {
            int big = b->type == CORE_BLD_LOGISTICS;
            for (r = 1; r < CORE_RES_COUNT; r++) /* r = 1부터 r < CORE_RES_COUNT 동안 반복함 */
                w->bank.limits[r] += r == CORE_RES_FOOD ? (big ? 2000 : 500) : (big ? 750 : 250); /* w->bank.limits[r]: r == CORE_RES_FOOD ? (big ? 2000 : 500) : (big ? 750 : 250) 더함 */
        }
    }
    if (expansion_has_research(w, 6)) /* expansion_has_research(w, 6) 조건에 따라 분기함 */
        for (r = 1; r < CORE_RES_COUNT; r++)
            w->bank.limits[r] = w->bank.limits[r] * 120 / 100;
    if (w->battle.saved.dragon.heart_owned) /* w->battle.saved.dragon.heart_owned 조건에 따라 분기함 */
        w->bank.limits[CORE_RES_MANA] += 200;
}
void expansion_tick(World *w) { /* 틱 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    test_tools_maintain(w);

    int i, minute = exp_minute(w); /* int i, minute: 하루 안의 게임분 저장 */
    if (!w->threat.raid.id && w->battle.saved.dragon.state != CORE_DRAGON_ACTIVE)
        e->alarm = 0;
    for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
        Building *b = w->buildings[i];
        if (b->state == CORE_BSTATE_CONSTRUCTING && !core_expansion_build_locked(w)) {
            if (++b->build_progress >= world_building_def(w, b->type)->build_ticks) { /* ++b->build_progress >= world_building_def(w, b->type)->build_ticks 조건에 따라 분기함 */
                b->state = CORE_BSTATE_ACTIVE;
                b->completed_day = exp_day(w);
                e->dirty = 1; /* e의 갱신필요여부(dirty): 1 저장 */
                events_push_building(&w->events, CORE_EVT_BUILDING_COMPLETED, b->id, b->type, b->x, b->y);
                achievement_note_building(w, b->type); /* 업적 note 건물 처리에 achievement_note_building 함수를 이용함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (e->dirty) {
        expansion_rebuild(w);
        expansion_capacity(w); /* 건물·연구를 반영한 자원 저장 상한을 갱신함 */
        expansion_assign(w);
        expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    }
    expansion_ensure_building_serials(w);
    if (!core_expansion_build_locked(w)) /* !core_expansion_build_locked(w) 조건에 따라 분기함 */
        expansion_promotion_tick(w);
    expansion_merchant_tick(w);
    expansion_boats_tick(w); /* 배목록 처리를 틱 처리를 수행함 (expansion_boats_tick) */
    pests_tick(w);
    expansion_production_roll(w);
    expansion_people_tick(w); /* 주민의 욕구와 이동 의도를 틱마다 갱신함 */
    if (minute % 60 == 0)
        for (int index = 0; index < w->building_count; index++)
            expansion_forecast_refresh(w, w->buildings[index]); /* 예보 처리를 갱신함 (expansion_forecast_refresh) */
    expansion_animals_tick(w);
    if (minute == 0) {
        for (int region = 0; region < e->region_count; region++) /* int region = 0부터 region < e->region_count 동안 반복함 */
            e->region_hunt_days[region][exp_day(w) % 12] = 0;
        eco_roll_ledger(&w->ledger);
        pests_daily(w); /* pests 처리를 하루 처리를 수행함 (pests_daily) */
        nature_daily(w);
        expansion_growth(w);
        expansion_daily(w); /* 하루 단위 경제·주민·사건 처리를 진행함 */
    }
    if (minute == 360) {
        expansion_people_daily(w); /* 주민들 처리를 하루 처리를 수행함 (expansion_people_daily) */
        expansion_ecology_daily(w);
        expansion_market_daily(w);
        expansion_candidates(w); /* 이주후보목록 처리에 expansion_candidates 함수를 이용함 */
    }
    if (minute == 480 && (exp_day(w) - 1) % 48 == 24)
        expansion_produce(w); /* expansion_produce 함수를 호출함 */
    expansion_collect_harvest(w);
    expansion_visibility(w);
    battle_tick(w); /* 고룡·와이번·전투 효과의 실제 시간을 진행함 */
    achievement_refresh(w);
    expansion_raids_tick(w);
    battle_rank_ready(w); /* 등급 ready 처리에 battle_rank_ready 함수를 이용함 */
    if (w->villager_count > w->stats.peak_population)
        w->stats.peak_population = w->villager_count;
    if (!w->villager_count) /* w의 주민수(villager_count) 값이 비어 있는지 확인함 */
        rank_lose(w, CORE_LOSE_POPULATION);
    {
        Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
        if (!keep || keep->state == CORE_BSTATE_RUINED)
            rank_lose(w, CORE_LOSE_KEEP); /* 등급 lose 처리에 rank_lose 함수를 이용함 */
    }
    test_tools_maintain(w); /* 도구 maintain 처리에 test_tools_maintain 함수를 이용함 */
}
