/* expansion_debug.c — 밸런스 봇과 분리한 성능 검사 전용 영지 */
#include "expansion.h"
#include "population.h"
#include "threat.h" /* threat.h의 선언을 이용함 */
#include <string.h>
static Building *debug_build(World *w, int type) { /* 디버그 build 관련 처리를 수행함 */
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    for (int dy = -25; dy <= 25; dy += 5)
        for (int dx = -25; dx <= 25; dx += 5) {
            int x = w->keep_x + dx, y = w->keep_y + dy, valid = 1; /* 가로좌표(x): 초기값으로 w->keep_x + dx, y = w->keep_y + dy, valid = 1 이용 */
            if (exp_dist(x, y, w->keep_x, w->keep_y) < 8)
                continue;
            for (int yy = y; yy <= y + s->h; yy++) /* int yy = y부터 yy <= y + s->h 동안 반복함 */
                for (int xx = x; xx < x + s->w; xx++)
                    if (!grid_in_bounds(&w->grid, xx, yy) || w->grid.occupant[grid_index(&w->grid, xx, yy)])
                        valid = 0; /* 유효여부(valid): 0 저장 */
            if (!valid)
                continue;
            Building *b = entity_add_building(w, type); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
            if (!b)
                return NULL;
            b->x = x; /* b의 가로좌표(x): 가로좌표(x) 저장 */
            b->y = y;
            b->w = s->w;
            b->h = s->h; /* b의 높이(h): s의 높이(h) 저장 */
            b->door_x = x + s->w / 2;
            b->door_y = y + s->h;
            b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
            b->hp = s->hp;
            b->auto_assign = 1;
            for (int yy = y; yy < y + s->h; yy++) /* int yy = y부터 yy < y + s->h 동안 반복함 */
                for (int xx = x; xx < x + s->w; xx++) {
                    int p = grid_index(&w->grid, xx, yy);
                    w->grid.occupant[p] = b->id; /* w->grid.occupant[p]: b의 식별자(id) 저장 */
                    w->grid.terrain[p] = CORE_TERRAIN_GRASS;
                    w->expansion->tiles[p].biome = 0;
                    w->expansion->tiles[p].tree_kind = 0; /* w->expansion->tiles[p].tree_kind: 0 저장 */
                    w->expansion->tiles[p].tree_logs_milli = 0;
                }
            return b; /* 건물(b) 반환 */
        }
    return NULL; /* 널 포인터 반환 */
}
CORE_API int32_t core_expansion_debug_wildlife(CoreWorld *w, int32_t count) { /* 디버그 wildlife 관련 처리를 수행함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || count < 0 || count > 420)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    ExpansionState *e = w->expansion;
    int wild = 0;
    static const int kinds[9] = {0, 1, 2, 4, 5, 17, 20, 22, 23}; /* kinds[9]: 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < e->animal_count; i++)
        if (!e->animals[i].owner)
            e->animals[i].alive = 0; /* e->animals[i].alive: 0 저장 */
    while (wild < count) {
        int i, x = w->keep_x, y = w->keep_y, p, attempt;
        for (attempt = 0; attempt < 256; attempt++) { /* attempt = 0부터 attempt < 256 동안 반복함 */
            x = w->keep_x + rng_range(&w->rng, -24, 24);
            y = w->keep_y + rng_range(&w->rng, -24, 24);
            p = grid_index(&w->grid, x, y); /* p: 격자 인덱스 저장 */
            if (w->grid.cost[p] && !w->grid.block[p])
                break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        if (attempt == 256)
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        for (i = 0; i < e->animal_count; i++)
            if (!e->animals[i].alive)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
        if (i == e->animal_count) {
            if (i >= CORE_EXP_MAX_ANIMALS)
                return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
            e->animal_count++;
        }
        CoreAnimalView *a = &e->animals[i]; /* 동물(a): 초기값으로 &e->animals[i] 이용 */
        memset(a, 0, sizeof(*a));
        a->kind = kinds[wild % 9];
        a->id = e->next_animal_id++; /* a의 식별자(id): e->next_animal_id++ 저장 */
        a->alive = 1;
        a->age = 120;
        a->hp = EXP_ANIMALS[a->kind].hp; /* a의 체력(hp): EXP_ANIMALS[a->kind].hp 저장 */
        a->x_milli = x * 1000 + 500;
        a->y_milli = y * 1000 + 500;
        wild++; /* wild를 1 증가시킴 */
    }
    expansion_ecology_recount(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
int expansion_debug_town(World *w, int villagers, int enemies) { /* 디버그 town 관련 처리를 수행함 */
    if (villagers < 0 || villagers > 300 || enemies < 0 || enemies > 64) /* villagers < 0 || villagers > 300 || enemies < 0 || enemies > 64 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if (w->villager_count < villagers) {
        w->rank = 3; /* w의 등급(rank): 3 저장 */
        for (int i = 0; i < w->expansion->cells; i++)
            w->expansion->tiles[i].explored = 1;
        for (int i = 0; i < (villagers + 7) / 8; i++) /* int i = 0부터 i < (villagers + 7) / 8 동안 반복함 */
            if (!debug_build(w, CORE_BLD_MANSION))
                return CORE_ERR_OUT_OF_MEMORY;
        for (int i = 0; i < 12; i++) /* int i = 0부터 i < 12 동안 반복함 */
            if (!debug_build(w, i % 2 ? CORE_BLD_GARDEN : CORE_BLD_LOGGING_SITE))
                return CORE_ERR_OUT_OF_MEMORY;
        for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
            if (!debug_build(w, CORE_BLD_LOGISTICS))
                return CORE_ERR_OUT_OF_MEMORY;
        Building *ranch = debug_build(w, CORE_BLD_RANCH), *pastures[4]; /* 건물(ranch): 초기값으로 debug_build(w, CORE_BLD_RANCH), *pastures[4] 이용 */
        for (int i = 0; i < 4; i++)
            pastures[i] = debug_build(w, CORE_BLD_PASTURE);
        if (!ranch || !pastures[0] || !pastures[1] || !pastures[2] || !pastures[3]) /* !ranch || !pastures[0] || !pastures[1] || !pastures[2] || !pastures[3] 조건에 따라 분기함 */
            return CORE_ERR_OUT_OF_MEMORY;
        for (int y = w->keep_y - 28; y <= w->keep_y + 28; y++)
            for (int x = w->keep_x - 28; x <= w->keep_x + 28; x++) { /* int x = w->keep_x - 28부터 x <= w->keep_x + 28 동안 반복함 */
                int p = grid_index(&w->grid, x, y);
                if (!w->grid.occupant[p] && w->grid.terrain[p] != CORE_TERRAIN_WATER)
                    w->grid.road[p] = 1; /* w->grid.road[p]: 1 저장 */
            }
        while (w->villager_count < villagers)
            if (!population_create(w, w->keep_x, w->keep_y + 3)) /* !population_create(w, w->keep_x, w->keep_y + 3) 조건에 따라 분기함 */
                return CORE_ERR_OUT_OF_MEMORY;
        expansion_rebuild(w);
        expansion_assign(w); /* 비어 있는 일터와 주민의 배치를 갱신함 */
        expansion_capacity(w);
        for (int r = 0; r < 15; r++)
            w->bank.amount[r] = r == CORE_RES_GOLD ? 100000 : eco_bank_limit(&w->bank, r); /* w->bank.amount[r]: r == CORE_RES_GOLD ? 100000 : eco_bank_limit(&w->bank, r) 저장 */
        static const int kinds[5] = {7, 8, 32, 33, 34};
        for (int i = 0; i < 60; i++) {
            int kind = kinds[i % 5], owner = pastures[i / 15]->id; /* 종류(kind): 초기값으로 kinds[i % 5], owner = pastures[i / 15]->id 이용 */
            if (core_expansion_buy_animal(w, owner, kind) != CORE_OK)
                return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        }
        w->nature.event = CORE_NATURE_STORM;
        w->nature.event_days = 2; /* w->nature.event_days: 2 저장 */
        w->nature.weather = CORE_WEATHER_STORM;
        w->expansion->plague_days = 3;
        expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
        if (core_expansion_debug_wildlife(w, 360) != CORE_OK)
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    int rc = enemies > 0 ? threat_debug_raid(w, CORE_THREAT_MONSTERS, CORE_DIR_NORTH, enemies) : CORE_OK;
    if (rc == CORE_OK && enemies > 0) { /* rc == CORE_OK && enemies > 0 조건에 따라 분기함 */
        for (int i = 0; i < enemies; i++)
            w->threat.raid.enemies[i].type = i % 28;
        w->threat.raid.enemies[0].type = 13; /* w->threat.raid.enemies[0].type: 13 저장 */
        for (int i = 0; i < 32; i++) {
            int32_t id = 0;
            if (core_expansion_summon(w, 1, &id) != CORE_OK) /* core_expansion_summon(w, 1, &id) != CORE_OK 조건에 따라 분기함 */
                break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    return rc; /* rc 반환 */
}
