/* session.c — 스냅숏 동기화, 고정 틱, 주민의 실제 경로 이동 */
#include "session.h"
#include "sprite_layout.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <math.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static void clear_world(GameSession *s) { /* 월드 처리를 초기화함 */
    int i;
    game_combat_clear(s); /* 교전 처리를 초기화함 (game_combat_clear) */
    for (i = 0; i < s->actor_count; i++)
        game_path_free(&s->actors[i].path);
    free(s->actors); /* s의 actors의 동적 메모리를 해제함 */
    free(s->villagers);
    free(s->buildings);
    free(s->terrain); /* s의 지형(terrain)의 동적 메모리를 해제함 */
    free(s->roads);
    free(s->cost);
    free(s->enemy_cost); /* s의 적 비용(enemy_cost)의 동적 메모리를 해제함 */
    s->enemy_cost = NULL;
    free(s->towers);
    free(s->enemies); /* s의 적목록(enemies)의 동적 메모리를 해제함 */
    s->enemies = NULL;
    s->enemy_capacity = 0;
    game_pathfinder_free(&s->finder); /* pathfinder 처리를 해제함 (game_pathfinder_free) */
    core_destroy(s->world);
    free(s->exp_tiles);
    free(s->visibility); /* s의 가시도(visibility)의 동적 메모리를 해제함 */
    s->exp_tiles = NULL;
    s->visibility = NULL;
    s->animal_count = 0; /* s의 동물수(animal_count): 0 저장 */
    s->pest_count=0;memset(s->pest_actors,0,sizeof(s->pest_actors));
    memset(&s->pest_summary,0,sizeof(s->pest_summary));
    s->boat_count = s->boat_previous_count = 0; /* s의 배 개수(boat_count): s->boat_previous_count = 0 저장 */
    s->wandering = (CoreWanderingMerchantView){0};
    s->wandering_previous = s->wandering;
    memset(s->animal_actors, 0, sizeof(s->animal_actors)); /* s의 동물 actors(animal_actors) 메모리를 0으로 채움 */
    s->world = NULL;
    s->actors = NULL;
    s->villagers = NULL; /* s의 주민목록(villagers): 널 포인터 저장 */
    s->buildings = NULL;
    s->terrain = NULL;
    s->roads = NULL; /* s의 도로목록(roads): 널 포인터 저장 */
    s->cost = NULL;
    s->towers = NULL;
    s->actor_count = s->actor_capacity = s->building_count = s->building_capacity = 0; /* s의 actor 개수(actor_count): s->actor_capacity = s->building_count = s->building_capacity = 0 저장 */
    s->villager_count = s->villager_capacity = s->tower_count = s->tower_capacity = s->cells = 0;
    s->grid_revision = -1;
    s->tick_minutes = 0; /* s의 틱 게임분(tick_minutes): 0 저장 */
    memset(&s->dragon, 0, sizeof(s->dragon));
    s->wyvern_count = s->battle_shot_count = 0; /* s의 와이번 개수(wyvern_count): s->battle_shot_count = 0 저장 */
}
int game_session_init(GameSession *s, const char *data_dir) { /* game_session_init: 그래픽과 콘솔이 공유하는 게임 세션을 생성함 */
    static const char *const files[CORE_DATA_COUNT] = {"buildings.def", "traits.def",   "names.txt", /* static const char *const files[CORE_DATA_COUNT]: 배열·구조체 초기 항목을 지정함 */
                                                       "enemies.def",   "research.def", "ranks.def"};
    int i, rc;
    memset(s, 0, sizeof(*s)); /* 게임 세션(s) 메모리를 0으로 채움 */
    s->grid_revision = -1;
    s->ruleset = 1;
    rc = core_get_config(&s->config); /* rc: core_get_config 반환값 저장 */
    if (rc != CORE_OK)
        return rc;
    rc = core_defs_create(&s->defs); /* rc: core_defs_create 반환값 저장 */
    if (rc != CORE_OK)
        return rc;
    for (i = 0; i < CORE_DATA_COUNT; i++) { /* i = 0부터 i < CORE_DATA_COUNT 동안 반복함 */
        char path[GAME_PATH_BYTES];
        int32_t line = 0;
        if (!game_join_path(path, sizeof(path), data_dir, files[i])) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
            game_session_free(s);
            return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
        }
        rc = core_defs_load_file(s->defs, i, path, &line);
        if (rc != CORE_OK && rc != CORE_ERR_FILE_OPEN && rc != CORE_ERR_FORMAT) { /* rc != CORE_OK && rc != CORE_ERR_FILE_OPEN && rc != CORE_ERR_FORMAT 조건에 따라 분기함 */
            game_session_free(s);
            return rc; /* rc 반환 */
        }
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
int game_session_init_shared(GameSession *s, const CoreDefs *defs) { /* 게임세션 초기화 shared 관련 처리를 수행함 */
    if (!s || !defs) /* 게임 세션(s)·공개 정의 묶음(defs) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    memset(s, 0, sizeof(*s));
    s->grid_revision = -1; /* s의 격자 개정번호(grid_revision): -1 저장 */
    s->ruleset = 1;
    s->defs = (CoreDefs *)defs;
    s->defs_borrowed = 1; /* s의 정의묶음 borrowed(defs_borrowed): 1 저장 */
    return core_get_config(&s->config);
}
void game_session_free(GameSession *s) { /* game_session_free: 세션 소유 객체와 월드를 해제함 */
    clear_world(s);
    if (!s->defs_borrowed)
        core_defs_destroy(s->defs); /* 정의묶음 처리를 해제함 (core_defs_destroy) */
    s->defs = NULL;
}
static int adopt(GameSession *s, CoreWorld *world) { /* adopt 함수의 처리 범위를 정의함 */
    GameSession *next = (GameSession *)calloc(1, sizeof(*next));
    int rc;
    if (!next) { /* 게임 세션(next) 중 0 또는 널인 값이 있는지 확인함 */
        core_destroy(world);
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    next->world = world;
    next->defs = s->defs; /* next의 공개 정의 묶음(defs): s의 공개 정의 묶음(defs) 저장 */
    next->defs_borrowed = s->defs_borrowed;
    next->config = s->config;
    next->grid_revision = -1; /* next의 격자 개정번호(grid_revision): -1 저장 */
    next->on_event = s->on_event;
    next->event_context = s->event_context;
    next->ruleset = s->ruleset; /* next의 ruleset: s의 ruleset 저장 */
    next->exp_tick = -1;
    rc = game_session_refresh(next);
    if (rc == CORE_OK) /* rc == CORE_OK 조건에 따라 분기함 */
        rc = game_session_checkpoint(next, 1);
    if (rc == CORE_OK) {
        clear_world(s); /* 월드 처리를 초기화함 (clear_world) */
        *s = *next;
    } else
        clear_world(next); /* 월드 처리를 초기화함 (clear_world) */
    free(next);
    return rc; /* rc 반환 */
}
int game_session_new(GameSession *s, const char *name, int seed, int difficulty) { /* game_session_new: 설정에 맞는 새 월드와 실행 세션을 생성함 */
    CoreNewGameParams p = {0}; /* 새 게임 설정(p): 모든 필드를 0으로 초기화함 */
    CoreWorld *world = NULL;
    int rc;
    if (strlen(name) >= sizeof(p.castle_name)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return CORE_ERR_INVALID_ARG;
    strcpy(p.castle_name, name);
    p.seed = seed; /* p의 시드(seed): 시드(seed) 저장 */
    p.difficulty = difficulty;
    p.ruleset = 1;
    rc = core_create(&p, s->defs, &world); /* rc: core_create 반환값 저장 */
    return rc == CORE_OK ? adopt(s, world) : rc;
}
int game_session_load(GameSession *s, const char *path, int *error_line) { /* 게임세션 처리를 불러옴 */
    CoreWorld *world = NULL;
    int32_t line = 0;
    int rc = core_load(path, s->defs, &world, &line); /* rc: 초기값으로 월드 불러오기 성공·실패 코드 이용 */
    if (error_line)
        *error_line = line;
    return rc == CORE_OK ? adopt(s, world) : rc; /* rc == CORE_OK ? adopt(s, world) : rc 반환 */
}
CoreBuildingView *game_building(GameSession *s, int id) { /* 건물 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->building_count; i++)
        if (s->buildings[i].id == id)
            return &s->buildings[i]; /* &s->buildings[i] 반환 */
    return NULL;
}
CoreVillagerView *game_villager(GameSession *s, int id) { /* 주민 관련 처리를 수행함 */
    int i;
    for (i = 0; i < s->villager_count; i++)
        if (s->villagers[i].id == id) /* s->villagers[i].id == id 조건에 따라 분기함 */
            return &s->villagers[i];
    return NULL; /* 널 포인터 반환 */
}
GameActor *game_actor(GameSession *s, int id) { /* game_actor 함수의 처리 범위를 정의함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->actor_count; i++)
        if (s->actors[i].id == id)
            return &s->actors[i]; /* &s->actors[i] 반환 */
    return NULL;
}
GameEnemy *game_enemy(GameSession *s, int id) { /* 적 관련 처리를 수행함 */
    int i;
    for (i = 0; i < s->enemy_count; i++)
        if (s->enemies[i].actor.id == id && s->enemies[i].hp > 0 && !s->enemies[i].pending_spawn) /* s->enemies[i].actor.id == id && s->enemies[i].hp > 0 && !s->enemies[i].pending_spawn 조건에 따라 분기함 */
            return &s->enemies[i];
    return NULL; /* 널 포인터 반환 */
}
int game_building_at(const GameSession *s, int x, int y) { /* 건물 at 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->building_count; i++) {
        const CoreBuildingView *b = &s->buildings[i];
        if (x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h) /* x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h 조건에 따라 분기함 */
            return b->id;
    }
    return 0; /* 0 반환 */
}
float game_distance(GamePoint a, GamePoint b) { /* game_distance: 실제 이동 좌표 사이의 거리를 구함 */
    float x = a.x - b.x, y = a.y - b.y; /* 가로좌표(x): 초기값으로 a.x - b.x, y = a.y - b.y 이용 */
    return sqrtf(x * x + y * y);
}
static int copy_views(GameSession *s) { /* views 처리를 복사함 */
    int32_t n = 0;
    int rc = core_copy_buildings(s->world, s->buildings, s->building_capacity, &n);
    if (rc == CORE_ERR_BUFFER_TOO_SMALL) { /* rc == CORE_ERR_BUFFER_TOO_SMALL 조건에 따라 분기함 */
        CoreBuildingView *p = (CoreBuildingView *)realloc(s->buildings, (size_t)(n + 16) * sizeof(*p));
        if (!p)
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        s->buildings = p;
        s->building_capacity = n + 16;
        rc = core_copy_buildings(s->world, s->buildings, s->building_capacity, &n); /* rc: core_copy_buildings 반환값 저장 */
    }
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    s->building_count = n;
    rc = core_copy_villagers(s->world, s->villagers, s->villager_capacity, &n);
    if (rc == CORE_ERR_BUFFER_TOO_SMALL) { /* rc == CORE_ERR_BUFFER_TOO_SMALL 조건에 따라 분기함 */
        CoreVillagerView *p = (CoreVillagerView *)realloc(s->villagers, (size_t)(n + 16) * sizeof(*p));
        if (!p)
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        s->villagers = p;
        s->villager_capacity = n + 16;
        rc = core_copy_villagers(s->world, s->villagers, s->villager_capacity, &n); /* rc: core_copy_villagers 반환값 저장 */
    }
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    s->villager_count = n;
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int sync_actors(GameSession *s) { /* 동기화 actors 관련 처리를 수행함 */
    int i = 0; /* i: 초기값으로 0 이용 */
    while (i < s->actor_count) {
        if (!game_villager(s, s->actors[i].id)) {
            game_path_free(&s->actors[i].path); /* 이동경로 처리를 해제함 (game_path_free) */
            s->actors[i] = s->actors[--s->actor_count];
        } else
            i++; /* i를 1 증가시킴 */
    }
    for (i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i]; /* 주민 조회값(v): 초기값으로 &s->villagers[i] 이용 */
        if (!game_actor(s, v->id)) {
            GameActor *a;
            if (s->actor_count == s->actor_capacity) { /* s->actor_count == s->actor_capacity 조건에 따라 분기함 */
                int cap = s->actor_capacity ? s->actor_capacity * 2 : 32;
                GameActor *p = (GameActor *)realloc(s->actors, (size_t)cap * sizeof(*p));
                if (!p) /* 주민 조회값(p) 중 0 또는 널인 값이 있는지 확인함 */
                    return CORE_ERR_OUT_OF_MEMORY;
                s->actors = p;
                s->actor_capacity = cap; /* s의 actor 용량(actor_capacity): cap 저장 */
            }
            a = &s->actors[s->actor_count++];
            memset(a, 0, sizeof(*a)); /* 이동 좌표(a) 메모리를 0으로 채움 */
            a->id = v->id;
            a->revision = -1;
            a->grid_revision = -1; /* a의 격자 개정번호(grid_revision): -1 저장 */
            a->position = (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f};
            a->indoor = v->inside_building ? 1.0f : 0.0f;
            a->indoor_building = v->inside_building; /* a의 indoor 건물(indoor_building): v의 실내건물(inside_building) 저장 */
        }
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
static void sync_animals(GameSession *s) { /* 동기화 동물목록 관련 처리를 수행함 */
    GameAnimalActor next[CORE_EXP_MAX_ANIMALS]; /* next[CORE_EXP_MAX_ANIMALS] 저장 공간을 선언함 */
    int i, j;
    for (i = 0; i < s->animal_count; i++) {
        const CoreAnimalView *view = &s->animals[i]; /* 동물(view): 초기값으로 &s->animals[i] 이용 */
        GameAnimalActor *old = NULL;
        GamePoint target = {view->x_milli / 1000.0f, view->y_milli / 1000.0f};
        if (s->animal_actors[i].id == view->id) /* s->animal_actors[i].id == view->id 조건에 따라 분기함 */
            old = &s->animal_actors[i];
        else
            for (j = 0; j < CORE_EXP_MAX_ANIMALS; j++) /* j = 0부터 j < CORE_EXP_MAX_ANIMALS 동안 반복함 */
                if (s->animal_actors[j].id == view->id) {
                    old = &s->animal_actors[j];
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
        if (old) {
            next[i] = *old; /* next[i]: 이전값(old) 저장 */
            if (game_distance(target, old->goal) > 0.01f) {
                next[i].goal = target;
                next[i].remaining = 24.0f; /* next[i].remaining: 24.0f 저장 */
            }
        } else {
            memset(&next[i], 0, sizeof(next[i])); /* &next[i] 메모리를 0으로 채움 */
            next[i].id = view->id;
            next[i].position = next[i].goal = target;
            next[i].facing = 1; /* next[i].facing: 1 저장 */
        }
    }
    memset(s->animal_actors, 0, sizeof(s->animal_actors)); /* s의 동물 actors(animal_actors) 메모리를 0으로 채움 */
    memcpy(s->animal_actors, next, (size_t)s->animal_count * sizeof(*next));
}
static void walk_animals(GameSession *s, float minutes) { /* 걷기 동물목록 관련 처리를 수행함 */
    int i;
    for (i = 0; i < s->animal_count; i++) {
        GameAnimalActor *a = &s->animal_actors[i]; /* 이동 좌표(a): 초기값으로 &s->animal_actors[i] 이용 */
        GamePoint before = a->position;
        float factor;
        if (a->remaining <= 0) /* a->remaining <= 0 조건에 따라 분기함 */
            continue;
        factor = fminf(1, minutes / a->remaining);
        a->position.x += (a->goal.x - a->position.x) * factor; /* a->position.x: (a->goal.x - a->position.x) * factor 더함 */
        a->position.y += (a->goal.y - a->position.y) * factor;
        a->remaining = fmaxf(0, a->remaining - minutes);
        if (fabsf(a->position.x - before.x) > 0.001f) /* fabsf(a->position.x - before.x) > 0.001f 조건에 따라 분기함 */
            a->facing = a->position.x > before.x ? 1 : -1;
        a->walk_distance = fmodf(a->walk_distance + game_distance(before, a->position), 0.8f); /* a의 걷기 거리(walk_distance): fmodf 반환값 저장 */
    }
}
int game_session_refresh(GameSession *s) { /* game_session_refresh: 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
    int rc, i, cells;
    if (!s->world)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    rc = core_get_summary(s->world, &s->summary);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    cells = s->summary.map_width * s->summary.map_height;
    if (cells != s->cells) {
        uint8_t *t = (uint8_t *)malloc((size_t)cells), *r = (uint8_t *)malloc((size_t)cells), /* t: 초기값으로 할당한 메모리 포인터 이용 */
                *c = (uint8_t *)malloc((size_t)cells);
        if (!t || !r || !c) {
            free(t); /* t의 동적 메모리를 해제함 */
            free(r);
            free(c);
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        }
        free(s->terrain);
        free(s->roads); /* s의 도로목록(roads)의 동적 메모리를 해제함 */
        free(s->cost);
        s->terrain = t;
        s->roads = r; /* s의 도로목록(roads): r 저장 */
        s->cost = c;
        s->cells = cells;
        s->grid_revision = -1; /* s의 격자 개정번호(grid_revision): -1 저장 */
    }
    if (s->grid_revision != s->summary.cost_grid_rev) {
        rc = core_copy_cost_grid(s->world, s->cost, cells, &s->grid_revision); /* rc: core_copy_cost_grid 반환값 저장 */
        if (rc != CORE_OK)
            return rc;
        rc = core_copy_terrain(s->world, s->terrain, cells); /* rc: core_copy_terrain 반환값 저장 */
        if (rc != CORE_OK)
            return rc;
        rc = core_copy_roads(s->world, s->roads, cells); /* rc: core_copy_roads 반환값 저장 */
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
    }
    for (i = 0; i < CORE_BLD_COUNT; i++) {
        rc = core_get_building_def(s->world, i, &s->building_defs[i]); /* rc: core_get_building_def 반환값 저장 */
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
    }
    rc = copy_views(s);
    if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    rc = core_copy_pests(s->world, s->pests, CORE_MAX_PESTS, &s->pest_count);
    if (rc != CORE_OK) return rc; /* rc != CORE_OK 조건에 따라 분기함 */
    GameAnimalActor previous_pests[CORE_MAX_PESTS];memcpy(previous_pests,s->pest_actors,sizeof(previous_pests));
    for(i=0;i<s->pest_count;i++){
        CorePestView *p=&s->pests[i];GameAnimalActor *v=&s->pest_actors[i]; /* 주민 조회값(p): 초기값으로 &s->pests[i];GameAnimalActor *v=&s->pest_actors[i] 이용 */
        for(int j=0;j<CORE_MAX_PESTS;j++)if(previous_pests[j].id==p->id){*v=previous_pests[j];break;}
        GamePoint at={p->x_milli*.001f,p->y_milli*.001f};
        if(v->id!=p->id)*v=(GameAnimalActor){.id=p->id,.facing=p->facing,.position=at,.goal=at}; /* v->id!=p->id 조건에 따라 분기함 */
        else v->goal=at;
    }
    rc = core_get_pest_summary(s->world, &s->pest_summary, sizeof(s->pest_summary)); /* rc: core_get_pest_summary 반환값 저장 */
    if (rc != CORE_OK) return rc;
    rc = core_get_dragon_raid(s->world, &s->dragon, sizeof(s->dragon));
    if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    rc = core_copy_wyverns(s->world, s->wyverns, CORE_MAX_WYVERNS, &s->wyvern_count);
    if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    rc = core_copy_battle_shots(s->world, s->battle_shots, CORE_BATTLE_SHOTS, &s->battle_shot_count);
    if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    if (!s->exp_tiles || s->exp_tick != s->summary.tick) {
        if (!s->exp_tiles) { /* s의 exp 타일목록(exp_tiles) 값이 비어 있는지 확인함 */
            s->exp_tiles = (CoreExpansionTileView *)calloc((size_t)cells, sizeof(*s->exp_tiles));
            s->visibility = (uint8_t *)calloc((size_t)cells, 1); /* s의 가시도(visibility): 0으로 채워 할당한 메모리 포인터 저장 */
        }
        if (!s->exp_tiles || !s->visibility)
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        rc = core_expansion_copy_tiles(s->world, s->exp_tiles, cells);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
        rc = core_expansion_copy_visibility(s->world, s->visibility, cells);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
        s->wandering_previous = s->wandering;
        core_expansion_merchant_view(s->world, &s->wandering);
        s->boat_previous_count = s->boat_count; /* s의 배 이전값 개수(boat_previous_count): s의 배 개수(boat_count) 저장 */
        memcpy(s->boats_previous, s->boats, (size_t)s->boat_count * sizeof(*s->boats));
        core_expansion_copy_boats(s->world, s->boats, CORE_EXP_MAX_BOATS, &s->boat_count);
        rc = core_expansion_copy_animals(s->world, s->animals, CORE_EXP_MAX_ANIMALS, &s->animal_count); /* rc: core_expansion_copy_animals 반환값 저장 */
        if (rc != CORE_OK)
            return rc;
        sync_animals(s); /* 동기화 동물목록 처리에 sync_animals 함수를 이용함 */
        s->exp_tick = s->summary.tick;
    }
    rc = sync_actors(s); /* rc: sync_actors 반환값 저장 */
    if (rc != CORE_OK)
        return rc;
    rc = game_combat_sync(s); /* rc: game_combat_sync 반환값 저장 */
    if (rc == CORE_OK)
        game_effects_sync(s);
    return rc; /* rc 반환 */
}
int game_actor_plan(GameSession *s, GameActor *a, int x, int y, int enemy) { /* actor 계획 관련 처리를 수행함 */
    s->finder.normal_cost = 100; /* s->finder.normal_cost: 100 저장 */
    const uint8_t *cost = s->cost;
    if (enemy) {
        if (!s->enemy_cost) { /* s의 적 비용(enemy_cost) 값이 비어 있는지 확인함 */
            s->enemy_cost = malloc((size_t)s->cells);
            s->enemy_cost_revision = -1; /* s의 적 비용 개정번호(enemy_cost_revision): -1 저장 */
        }
        if (!s->enemy_cost) {
            s->last_error = CORE_ERR_OUT_OF_MEMORY; /* s의 마지막값 오류(last_error): 코어 err 출력값 of 메모리(CORE_ERR_OUT_OF_MEMORY) 저장 */
            return -1;
        }
        if (s->enemy_cost_revision != s->grid_revision) { /* s->enemy_cost_revision != s->grid_revision 조건에 따라 분기함 */
            memcpy(s->enemy_cost, s->cost, (size_t)s->cells);
            for (int i = 0; i < s->building_count; i++) {
                const CoreBuildingView *b = &s->buildings[i]; /* 건물 조회값(b): 초기값으로 &s->buildings[i] 이용 */
                if (b->state != CORE_BSTATE_CONSTRUCTING)
                    continue;
                for (int yy = b->y; yy < b->y + b->h; yy++) /* int yy = b->y부터 yy < b->y + b->h 동안 반복함 */
                    for (int xx = b->x; xx < b->x + b->w; xx++)
                        s->enemy_cost[yy * s->summary.map_width + xx] = 100; /* s->enemy_cost[yy * s->summary.map_width + xx]: 100 저장 */
            }
            s->enemy_cost_revision = s->grid_revision; /* s의 적 비용 개정번호(enemy_cost_revision): s의 격자 개정번호(grid_revision) 저장 */
        }
        cost = s->enemy_cost; /* 비용(cost): s의 적 비용(enemy_cost) 저장 */
    }
    int rc = game_path_find(&s->finder, cost, s->summary.map_width, s->summary.map_height, (int)a->position.x,
                            (int)a->position.y, x, y, enemy, &a->path); /* int rc의 초기값·계산식을 이어 구성함 */
    a->next = 1;
    if (rc > 0 && x == -1 && y == -1) {
        int last = a->path.cells[a->path.count - 1]; /* 마지막값(last): 초기값으로 a->path.cells[a->path.count - 1] 이용 */
        x = last % s->summary.map_width;
        y = last / s->summary.map_width; /* 세로좌표(y): last / s->summary.map_width 저장 */
    }
    a->target_x = x;
    a->target_y = y; /* a의 목표세로좌표(target_y): 세로좌표(y) 저장 */
    a->grid_revision = s->grid_revision;
    if (rc < 0)
        s->last_error = CORE_ERR_OUT_OF_MEMORY; /* s의 마지막값 오류(last_error): 코어 err 출력값 of 메모리(CORE_ERR_OUT_OF_MEMORY) 저장 */
    return rc;
}
int game_actor_walk(GameSession *s, GameActor *a, float tiles, int enemy, int *barrier_id) { /* actor 걷기 관련 처리를 수행함 */
    int w = s->summary.map_width;
    *barrier_id = 0;
    while (a->next < a->path.count && tiles > 0) { /* a->next < a->path.count && tiles > 0인 동안 반복함 */
        int cell = a->path.cells[a->next],
            c = game_path_cost(enemy && s->enemy_cost ? s->enemy_cost[cell] : s->cost[cell], enemy);
        GamePoint goal = {cell % w + 0.5f, cell / w + 0.5f}; /* 이동 좌표(goal): 배열·구조체 초기 항목을 지정함 */
        if (enemy && a->next > 0) {
            int previous = a->path.cells[a->next - 1];
            float lane = ((a->id % 5) - 2) * .11f; /* lane: 초기값으로 ((a->id % 5) - 2) * .11f 이용 */
            int dx = cell % w - previous % w, dy = cell / w - previous / w;
            goal.x -= dy * lane;
            goal.y += dx * lane; /* goal의 세로좌표(y): dx * lane 더함 */
        }
        float distance = game_distance(a->position, goal), factor;
        GamePoint before = a->position; /* 이동 좌표(before): 초기값으로 a의 위치(position) 이용 */
        if (!c) {
            a->grid_revision = -1;
            return 0; /* 0 반환 */
        }
        if (enemy == 1 && (s->cost[cell] == CORE_COST_WALL || s->cost[cell] == CORE_COST_GATE)) {
            *barrier_id = game_building_at(s, cell % w, cell / w); /* barrier 식별자(barrier_id): game_building_at 반환값 저장 */
            return 0;
        }
        if (enemy != 2 && s->cost[cell] == CORE_COST_GATE) /* enemy != 2 && s->cost[cell] == CORE_COST_GATE 조건에 따라 분기함 */
            c = 67;
        factor = 100 / (float)c;
        if (c == 33) /* c == 33 조건에 따라 분기함 */
            factor = 3.0f;
        if (distance <= tiles * factor + 0.0001f) {
            a->position = goal; /* a의 위치(position): 이동 좌표(goal) 저장 */
            a->next++;
            tiles -= distance / factor;
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            float t = tiles * factor / distance;
            a->position.x += (goal.x - a->position.x) * t;
            a->position.y += (goal.y - a->position.y) * t; /* a->position.y: (goal.y - a->position.y) * t 더함 */
            tiles = 0;
        }
        a->facing = game_walk_facing(a->position.x - before.x, a->position.y - before.y, a->facing); /* a의 facing: game_walk_facing 반환값 저장 */
        /* 실제 움직인 거리로만 프레임을 진행해 정지·일시정지 때 발이 미끄러지지 않습니다. */
        a->walk_distance = fmodf(a->walk_distance + game_distance(before, a->position), 0.8f);
    }
    return a->path.count > 0 && a->next >= a->path.count; /* a->path.count > 0 && a->next >= a->path.count 반환 */
}
static void walk_villagers(GameSession *s, float minutes) { /* 걷기 주민목록 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i];
        GameActor *a = game_actor(s, v->id); /* 이동 좌표(a): 초기값으로 식별자에 해당하는 이동 객체 이용 */
        int barrier;
        if (!a)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        {
            CoreResidentStatus status = {0};
            core_expansion_resident_status(s->world, v->id, &status); /* 거주민 처리상태 처리에 core_expansion_resident_status 함수를 이용함 */
            if (status.boat_port_id) {
                a->boat_port = status.boat_port_id;
                a->position = (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f}; /* a의 위치(position): (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f} 저장 */
                a->chasing = 0;
                a->indoor = 0;
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            if (a->boat_port) {
                a->position = (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f}; /* a의 위치(position): (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f} 저장 */
                a->indoor = v->inside_building ? 1.0f : 0;
                a->indoor_building = v->inside_building;
                a->revision = -1; /* a의 개정번호(revision): -1 저장 */
                a->boat_port = 0;
            }
            if (a->position.x != v->current_x_milli / 1000.0f && v->inside_building && v->at_target) { /* a->position.x != v->current_x_milli / 1000.0f && v->inside_building && v->at_target 조건에 따라 분기함 */
                a->position = (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f};
                a->revision = -1; /* a의 개정번호(revision): -1 저장 */
            }
            a->outfit = core_expansion_outfit(s->world, v->id);
            float before = a->indoor; /* 이전 실내 상태(before): 초기값으로 a의 indoor 이용 */
            if (v->inside_building) {
                a->indoor_building = v->inside_building;
                a->indoor = fminf(1, a->indoor + minutes / 5.0f); /* a의 indoor: 1·a->indoor + minutes / 5.0f 중 작은 값 저장 */
            } else
                a->indoor = fmaxf(0, a->indoor - minutes / 5.0f);
            if (a->indoor != before) { /* a->indoor != before 조건에 따라 분기함 */
                CoreBuildingView *b = game_building(s, a->indoor_building);
                if (b) {
                    static const int entry[4] = {FACE_UP, FACE_LEFT, FACE_DOWN, FACE_RIGHT}, /* entry[4]: 배열·구조체 초기 항목을 지정함 */
                                     exit[4] = {FACE_DOWN, FACE_RIGHT, FACE_UP, FACE_LEFT};
                    a->facing = v->inside_building ? entry[b->rotation] : exit[b->rotation];
                    a->walk_distance = fmodf(a->walk_distance + fabsf(a->indoor - before) * 0.5f, 0.8f); /* a의 걷기 거리(walk_distance): fmodf 반환값 저장 */
                }
            }
            (void)core_expansion_report_position(s->world, v->id, (int)(a->position.x * 1000), /* 보고서 위치 처리에 core_expansion_report_position 함수를 이용함 */
                                                 (int)(a->position.y * 1000));
            if (!v->inside_building && a->indoor > 0)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (a->chasing)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (v->at_target || (v->intent_flags & CORE_INTENT_HOLD))
            continue;
        if (a->revision != v->intent_rev || a->grid_revision != s->grid_revision) { /* a->revision != v->intent_rev || a->grid_revision != s->grid_revision 조건에 따라 분기함 */
            int result = game_actor_plan(s, a, v->target_x, v->target_y, 0);
            a->revision = v->intent_rev;
            if (result == 0) { /* result == 0 조건에 따라 분기함 */
                (void)core_villager_unreachable(s->world, v->id, v->intent_rev);
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            if (result < 0)
                return; /* 현재 함수 처리를 끝냄 */
        }
        if (game_actor_walk(s, a, minutes * v->walk_speed / 1000.0f / s->config.minutes_per_tick, 0,
                            &barrier)) { /* if의 조건식에 &barrier)) { 항목을 결합함 */
            int rc = core_villager_arrived(s->world, v->id, v->intent_rev);
            if (rc == CORE_OK)
                s->arrivals++; /* s의 arrivals를 1 증가시킴 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void game_session_events(GameSession *s) { /* 게임세션 사건목록 관련 처리를 수행함 */
    CoreEventView event;
    while (core_poll_event(s->world, &event) > 0) { /* core_poll_event(s->world, &event) > 0인 동안 반복함 */
        if (event.type == CORE_EVT_LOOT_GRANTED &&
            (event.b == CORE_LOOT_WYVERN || event.b == CORE_LOOT_DRAGON))
            s->kills++; /* s의 kills를 1 증가시킴 */
        game_effects_event(s, &event);
        if (s->on_event)
            s->on_event(s->event_context, &event); /* if의 조건식에 s->on_event(s->event_context, &event) 항목을 결합함 */
    }
}
int game_session_step(GameSession *s, float minutes) { /* game_session_step: 입력 경과 시간만큼 고정 틱과 이동·전투를 진행함 */
    int rc;
    if (!s->world || !isfinite(minutes) || minutes < 0 || minutes > 14400)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (s->summary.outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED;
    while (minutes > 0.0001f && s->summary.outcome != CORE_OUTCOME_LOST) { /* minutes > 0.0001f && s->summary.outcome != CORE_OUTCOME_LOST인 동안 반복함 */
        rc = game_session_refresh(s);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
        if (s->summary.outcome == CORE_OUTCOME_LOST)
            break;
        float slice = minutes > 2 ? 2 : minutes; /* slice: 초기값으로 minutes > 2 ? 2 : minutes 이용 */
        for (int i = 0; i < s->animal_count; i++)
            if (s->animals[i].attack_remaining_milli > 0 &&
                s->animals[i].attack_remaining_milli / 1000.0f < slice) /* if의 조건식에 s->animals[i].attack_remaining_milli / 1000.0f < slice) 항목을 결합함 */
                slice = s->animals[i].attack_remaining_milli / 1000.0f;
        minutes -= slice;
        walk_villagers(s, slice); /* 걷기 주민목록 처리에 walk_villagers 함수를 이용함 */
        walk_animals(s, slice);
        /* 코어의 실제 이동 지점을 따라 그리며 쥐는 시야나 야생동물 실행기에 등록하지 않습니다. */
        for(int i=0;i<s->pest_count;i++)if(s->pests[i].alive){
            GameAnimalActor *p=&s->pest_actors[i];float dx=p->goal.x-p->position.x,dy=p->goal.y-p->position.y;
            float distance=sqrtf(dx*dx+dy*dy),step=fminf(distance,slice*.08f); /* 거리(distance): 초기값으로 단정도 제곱근 이용 */
            if(distance>.0001f){p->position.x+=dx/distance*step;p->position.y+=dy/distance*step;p->walk_distance+=step;}
        }
        game_combat_step(s, slice); /* 교전 단계 처리에 game_combat_step 함수를 이용함 */
        rc = core_battle_advance(s->world, (int)lroundf(slice * 1000));
        if (rc != CORE_OK && rc != CORE_ERR_REJECTED)
            return rc; /* rc 반환 */
        /* 성채 함락 보고는 틱 사이에도 패배를 확정하므로 즉시 시간을 멈춥니다. */
        rc = core_get_summary(s->world, &s->summary);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
        if (s->summary.outcome == CORE_OUTCOME_LOST)
            break;
        s->visual_time += slice / 12.0f; /* s의 visual 시간(visual_time): slice / 12.0f 더함 */
        {
            int elapsed = (int)floorf(slice * 1000 + .5f);
            for (int i = 0; i < s->animal_count; i++) { /* int i = 0부터 i < s->animal_count 동안 반복함 */
                CoreAnimalView *animal = &s->animals[i];
                if (animal->attack_remaining_milli <= 0)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (animal->attack_remaining_milli <= elapsed) {
                    GameActor *target = game_actor(s, animal->target_id);
                    if (target) /* target 조건에 따라 분기함 */
                        (void)core_expansion_report_position(s->world, target->id,
                                                             (int)(target->position.x * 1000),
                                                             (int)(target->position.y * 1000)); /* core_expansion_report_position 호출의 후속 인자를 지정함: (int)(target->position.y * 1000)) */
                }
                animal->attack_remaining_milli =
                    animal->attack_remaining_milli > elapsed ? animal->attack_remaining_milli - elapsed : 0; /* animal->attack_remaining_milli의 초기값·계산식을 이어 구성함 */
            }
            rc = core_expansion_advance_animal_attacks(s->world, elapsed);
            if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
                return rc;
        }
        if (s->last_error) /* s->last_error 조건에 따라 분기함 */
            return s->last_error;
        s->tick_minutes += slice;
        if (s->tick_minutes + 0.0001f >= s->config.minutes_per_tick) { /* s->tick_minutes + 0.0001f >= s->config.minutes_per_tick 조건에 따라 분기함 */
            s->tick_minutes -= s->config.minutes_per_tick;
            rc = core_tick(s->world, 1);
            if (rc == CORE_ERR_REJECTED && core_get_summary(s->world, &s->summary) == CORE_OK && /* rc == CORE_ERR_REJECTED && core_get_summary(s->world, &s->summary) == CORE_OK && 조건에 따라 분기함 */
                s->summary.outcome == CORE_OUTCOME_LOST)
                break;
            if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
                return rc;
        }
        s->steps++; /* s의 단계목록(steps)를 1 증가시킴 */
    }
    rc = game_session_refresh(s);
    if (rc == CORE_OK) /* rc == CORE_OK 조건에 따라 분기함 */
        rc = game_session_checkpoint(s, 0);
    if (rc == CORE_OK)
        game_session_events(s); /* 게임세션 사건목록 처리에 game_session_events 함수를 이용함 */
    return rc;
}
