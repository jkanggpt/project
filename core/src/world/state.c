/*
 * world.c — 월드 생성·해제와 틱 진행 (설명은 world.h)
 */
#include "expansion.h"
#include "world.h"

#include <string.h> /* string.h의 선언을 이용함 */

#include "jobs.h"
#include "mem.h"
#include "placement.h" /* placement.h의 선언을 이용함 */
#include "population.h"
#include "rank.h"
#include "text.h" /* text.h의 선언을 이용함 */
#include "tutorial.h"
#include "villager_ai.h"

World *world_alloc(const Defs *defs) { /* 할당 관련 처리를 수행함 */
    World *world = (World *)mem_calloc(1, sizeof(World));
    int rc;
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return NULL;
    }
    if (events_init(&world->events, EVENTS_INITIAL_CAPACITY) != CORE_OK) { /* events_init(&world->events, EVENTS_INITIAL_CAPACITY) != CORE_OK 조건에 따라 분기함 */
        mem_free(world);
        return NULL; /* 널 포인터 반환 */
    }
    /* 정의는 복사해서 가집니다: 호출한 쪽이 원본을 해제해도 월드는 안전 */
    rc = defs != NULL ? defs_copy(&world->defs, defs) : defs_init_builtin(&world->defs);
    if (rc != CORE_OK) {
        events_free(&world->events); /* 사건목록 처리를 해제함 (events_free) */
        mem_free(world);
        return NULL; /* 널 포인터 반환 */
    }
    world->next_villager_id = 1;
    world->next_building_id = 1; /* world의 다음값 건물 식별자(next_building_id): 1 저장 */
    memcpy(world->base_buildings, world->defs.buildings, sizeof(world->base_buildings));
    world_refresh_keep_definitions(world);
    research_init(&world->research); /* 연구 처리를 초기화함 (research_init) */
    nature_init(&world->nature);
    market_init(&world->market);
    merchant_init(&world->merchant); /* 상인 처리를 초기화함 (merchant_init) */
    threat_init(&world->threat);
    battle_init(world);
    pests_init(world); /* pests 처리를 초기화함 (pests_init) */
    return world;
}

void world_destroy(World *world) { /* 파괴 관련 처리를 수행함 */
    if (world == NULL) {
        return; /* 현재 함수 처리를 끝냄 */
    }
    expansion_free(world);
    entity_free_all(world); /* all 처리를 해제함 (entity_free_all) */
    threat_free(&world->threat);
    mem_free(world->battle.ground_distances);
    grid_free(&world->grid); /* 해제 처리에 grid_free 함수를 이용함 */
    events_free(&world->events);
    defs_free(&world->defs);
    mem_free(world); /* 추적 할당한 메모리를 해제함 */
}

int world_name_is_valid(const char *name, int32_t max_bytes) { return text_is_valid_name(name, max_bytes); } /* world_name_is_valid: text_is_valid_name 반환값 반환 */

int world_set_name(World *world, const char *name) { /* 이름 처리를 설정함 */
    if (!world_name_is_valid(name, CORE_NAME_BYTES)) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    memset(world->castle_name, 0, sizeof(world->castle_name));
    strcpy(world->castle_name, name); /* 길이는 위에서 확인했습니다 */
    return CORE_OK;
}

const BuildingDef *world_building_def(const World *world, int32_t type) { /* 건물 def 관련 처리를 수행함 */
    if (type == CORE_BLD_KEEP && world->rank >= 0 && world->rank < CORE_RANK_COUNT)
        return &world->keep_definitions[world->rank];
    return defs_building(&world->defs, type); /* defs_building 반환값 반환 */
}

int world_keep_max_hp(int rank) { /* 영주관 최댓값 체력 관련 처리를 수행함 */
    static const int hp[CORE_RANK_COUNT] = {1000, 1600, 2400, 3400, 4600, 6000}; /* hp[CORE_RANK_COUNT]: 배열·구조체 초기 항목을 지정함 */
    return hp[rank >= 0 && rank < CORE_RANK_COUNT ? rank : 0];
}
void world_refresh_keep_definitions(World *world) { /* 영주관 정의목록 처리를 갱신함 */
    static const int ranges[CORE_RANK_COUNT] = {6, 7, 8, 9, 10, 12};
    static const int attacks[CORE_RANK_COUNT] = {6, 9, 13, 18, 26, 35};
    for (int rank = 0; rank < CORE_RANK_COUNT; rank++) { /* int rank = 0부터 rank < CORE_RANK_COUNT 동안 반복함 */
        BuildingDef *d = &world->keep_definitions[rank];
        *d = world->defs.buildings[CORE_BLD_KEEP];
        d->max_hp = world_keep_max_hp(rank); /* d의 최대체력(max_hp): world_keep_max_hp 반환값 저장 */
        d->attack = attacks[rank];
        d->attack_range = ranges[rank];
        d->attack_cooldown = 25; /* d의 공격간격(attack_cooldown): 25 저장 */
    }
}
CORE_API int32_t core_get_effective_keep_stats(const CoreWorld *world, CoreKeepStatsView *out, /* 유효값 영주관 능력치목록 처리를 조회함 */
                                               int32_t out_size) {
    if (!world || !out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (out_size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    const BuildingDef *d = world_building_def(world, CORE_BLD_KEEP); /* 건물 정의(d): 초기값으로 world_building_def 반환값 이용 */
    *out = (CoreKeepStatsView){sizeof(*out), world->rank, d->max_hp, d->attack, d->attack_range,
                               d->attack_cooldown, 1};
    return CORE_OK; /* 성공 코드를 반환함 */
}

Building *world_keep(const World *world) { return entity_find_building(world, world->keep_id); } /* world_keep: 식별자로 찾은 건물 반환 */

/* 성채를 지도 가운데에 세웁니다 (다 지은 상태로) */
static int place_keep(World *world) { /* 영주관 처리를 배치함 */
    const BuildingDef *def = world_building_def(world, CORE_BLD_KEEP);
    Building *keep = entity_add_building(world, CORE_BLD_KEEP); /* 건물(keep): 초기값으로 entity_add_building 반환값 이용 */
    if (keep == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    keep->x = world->keep_x - def->w / 2;
    keep->y = world->keep_y - def->h / 2; /* keep의 세로좌표(y): world->keep_y - def->h / 2 저장 */
    keep->w = def->w;
    keep->h = def->h;
    keep->state = CORE_BSTATE_ACTIVE; /* keep의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    keep->hp = def->max_hp;
    keep->auto_assign = 0;
    /* 성채 문은 아래쪽 가운데 (지형 생성이 성채 둘레를 비워 두었으므로 늘 비어 있음) */
    keep->door_x = world->keep_x;
    keep->door_y = keep->y + keep->h;
    world->keep_id = keep->id; /* world의 영주관 식별자(keep_id): keep의 식별자(id) 저장 */
    placement_rebuild_layers(world);
    eco_set_capacity(&world->bank, &world->ledger, def->storage);
    return CORE_OK; /* 성공 코드를 반환함 */
}

int world_create(const CoreNewGameParams *params, const Defs *defs, World **out) { /* 생성 관련 처리를 수행함 */
    World *world; /* 월드(world) 저장 공간을 선언함 */
    int rc;
    int32_t i;

    *out = NULL; /* 월드(out): 널 포인터 저장 */
    if (params->ruleset < 0 || params->ruleset > 1 || params->seed < 0 || params->difficulty < 0 ||
        params->difficulty >= CORE_DIFF_COUNT || !world_name_is_valid(params->castle_name, CORE_NAME_BYTES)) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }

    world = world_alloc(defs);
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return CORE_ERR_OUT_OF_MEMORY;
    }
    (void)world_set_name(world, params->castle_name); /* 이름 처리를 설정함 (world_set_name) */
    world->difficulty = params->difficulty;
    world->seed = params->seed;
    world->clock.tick = CLOCK_START_TICK; /* world->clock.tick: 시계 시작 틱(CLOCK_START_TICK) 저장 */
    battle_init(world);
    pests_init(world);
    /* 지도 생성과 게임 진행이 같은 난수 스트림을 쓰도록 시드로 초기화합니다 */
    rng_seed(&world->rng, (uint64_t)(uint32_t)params->seed, 0x4D43u);
    eco_bank_init(&world->bank, params->difficulty);
    world->ruleset = 1; /* world의 ruleset: 1 저장 */
    rc = expansion_allocate(world);
    if (rc == CORE_OK)
        rc = grid_alloc(&world->grid, 160, 160); /* rc: grid_alloc 반환값 저장 */
    if (rc == CORE_OK)
        rc = expansion_resize(world);
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        world->keep_x = world->grid.width / 2;
        world->keep_y = world->grid.height / 2;
        rc = grid_generate(&world->grid, (uint32_t)params->seed, &world->rng, world->keep_x, world->keep_y); /* rc: grid_generate 반환값 저장 */
    }
    if (rc == CORE_OK) {
        rc = place_keep(world); /* rc: place_keep 반환값 저장 */
    }
    if (rc == CORE_OK) {
        rc = expansion_new_world(world); /* rc: expansion_new_world 반환값 저장 */
    }
    if (rc == CORE_OK) {
        rc = population_spawn_initial(world); /* rc: population_spawn_initial 반환값 저장 */
    }
    if (rc == CORE_OK) {
        expansion_assign(world); /* 비어 있는 일터와 주민의 배치를 갱신함 */
        expansion_visibility(world);
        world->stats.peak_population = world->villager_count; /* world->stats.peak_population: world의 주민수(villager_count) 저장 */
    }
    if (rc != CORE_OK) {
        world_destroy(world); /* 파괴 처리에 world_destroy 함수를 이용함 */
        return rc;
    }
    /* 망가진 정의 파일이 있었다면 알립니다 (기본값을 쓰는 중) */
    for (i = 0; i < world->defs.warning_count; i++) {
        events_push_warning(&world->events, CORE_EVT_DEF_WARNING, world->defs.warnings[i].file_id,
                            world->defs.warnings[i].line); /* events_push_warning 호출의 후속 인자를 지정함: world->defs.warnings[i].line) */
    }
    *out = world;
    return CORE_OK; /* 성공 코드를 반환함 */
}

/* 매일 06:00: 장부 넘기기, 날씨·자연 사건·난방, 임금과 세금, 이주민, 시장·상인, 배정, 굶주림 알림 */

/* 한 틱(게임 속 10분)을 진행합니다 */
static void world_step(World *world) { /* 단계 관련 처리를 수행함 */
    world->clock.tick++;
    expansion_tick(world); /* 틱 처리에 expansion_tick 함수를 이용함 */
    guide_tick(world);
}

int world_tick(World *world, int32_t ticks) { /* 틱 관련 처리를 수행함 */
    int32_t i;
    if (ticks < 1) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    if (world->outcome == CORE_OUTCOME_LOST) {
        return CORE_ERR_REJECTED; /* 패배한 뒤에는 시간이 흐르지 않습니다 */
    }
    if (world->clock.tick > CLOCK_MAX_TICK - ticks) {
        return CORE_ERR_INVALID_ARG; /* 시계가 int32 를 넘지 않게 막습니다 */
    }
    for (i = 0; i < ticks && world->outcome != CORE_OUTCOME_LOST; i++) {
        world_step(world); /* 단계 처리에 world_step 함수를 이용함 */
    }
    return world->expansion && world->expansion->error ? world->expansion->error : CORE_OK; /* world->expansion && world->expansion->error ? world->expansion->error : C… 반환 */
}

/* ---- 상태 해시 (FNV-1a) ----------------------------------------------- */

#define FNV_OFFSET 1469598103934665603ULL
#define FNV_PRIME 1099511628211ULL

static uint64_t hash_bytes(uint64_t hash, const void *data, size_t size) { /* hash_bytes: 바이트열을 기존 해시에 누적함 */
    const unsigned char *bytes = (const unsigned char *)data;
    size_t i;
    for (i = 0; i < size; i++) { /* i = 0부터 i < size 동안 반복함 */
        hash ^= bytes[i];
        hash *= FNV_PRIME; /* 해시(hash): FNV_PRIME 곱함 */
    }
    return hash; /* 해시(hash) 반환 */
}

/* 정수는 바이트 순서와 상관없이 같은 해시가 나오도록 한 바이트씩 넣습니다 */
static uint64_t hash_u64(uint64_t hash, uint64_t value) { /* 해시 u64 관련 처리를 수행함 */
    int i;
    for (i = 0; i < 8; i++) { /* i = 0부터 i < 8 동안 반복함 */
        unsigned char b = (unsigned char)(value >> (i * 8));
        hash = hash_bytes(hash, &b, 1); /* 해시(hash): 바이트열을 누적한 해시 저장 */
    }
    return hash; /* 해시(hash) 반환 */
}

static uint64_t hash_i32(uint64_t hash, int32_t value) { return hash_u64(hash, (uint64_t)(uint32_t)value); } /* hash_i32: hash_u64 반환값 반환 */

static uint64_t hash_villager(uint64_t hash, const Villager *v) { /* 해시 주민 관련 처리를 수행함 */
    hash = hash_i32(hash, v->id);
    hash = hash_bytes(hash, v->name, strlen(v->name));
    hash = hash_i32(hash, v->age); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->stats.strength);
    hash = hash_i32(hash, v->stats.intellect);
    hash = hash_i32(hash, v->stats.dexterity); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->stats.vitality);
    hash = hash_i32(hash, v->needs.hunger);
    hash = hash_i32(hash, v->needs.rest); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->needs.safety);
    hash = hash_i32(hash, v->needs.housing);
    hash = hash_i32(hash, v->traits[0]); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->traits[1]);
    hash = hash_i32(hash, v->mood);
    hash = hash_i32(hash, v->health); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->flags);
    hash = hash_i32(hash, v->home != NULL ? v->home->id : 0);
    hash = hash_i32(hash, v->workplace != NULL ? v->workplace->id : 0); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->state);
    hash = hash_i32(hash, v->intent_rev);
    hash = hash_i32(hash, v->intent_flags); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->target != NULL ? v->target->id : 0);
    hash = hash_i32(hash, v->target_x);
    hash = hash_i32(hash, v->target_y); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->at_target);
    hash = hash_i32(hash, v->loc_x);
    hash = hash_i32(hash, v->loc_y); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->state_ticks);
    hash = hash_i32(hash, v->hold_ticks);
    hash = hash_i32(hash, v->low_mood_ticks); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->hunger_acc);
    hash = hash_i32(hash, v->rest_acc);
    hash = hash_i32(hash, v->story_flags); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->blocked_day);
    hash = hash_i32(hash, v->sick_ticks);
    hash = hash_i32(hash, v->heal_ticks); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, v->sex);
    hash = hash_i32(hash, v->appearance);
    return hash; /* 해시(hash) 반환 */
}

static uint64_t hash_building(uint64_t hash, const Building *b) { /* 해시 건물 관련 처리를 수행함 */
    hash = hash_i32(hash, b->id); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, b->type);
    hash = hash_i32(hash, b->x);
    hash = hash_i32(hash, b->y); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, b->w);
    hash = hash_i32(hash, b->h);
    hash = hash_i32(hash, b->state); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, b->hp);
    hash = hash_i32(hash, b->build_progress);
    hash = hash_i32(hash, b->door_x); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, b->door_y);
    hash = hash_i32(hash, b->auto_assign);
    hash = hash_i32(hash, b->work_milli[0]); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, b->work_milli[1]);
    hash = hash_i32(hash, b->flags);
    return hash; /* 해시(hash) 반환 */
}

uint64_t world_state_hash(const World *world) { /* world_state_hash: 월드의 직렬화 가능한 의미 상태를 해시로 요약함 */
    uint64_t hash = FNV_OFFSET; /* 해시(hash): 초기값으로 fnv 오프셋(FNV_OFFSET) 이용 */
    size_t cells = (size_t)world->grid.width * (size_t)world->grid.height;
    int32_t i;
    int32_t c; /* c 저장 공간을 선언함 */

    hash = hash_bytes(hash, world->castle_name, strlen(world->castle_name));
    hash = hash_i32(hash, world->difficulty);
    hash = hash_i32(hash, world->seed); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->keep_x);
    hash = hash_i32(hash, world->keep_y);
    hash = hash_i32(hash, world->keep_id); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->rank);
    hash = hash_i32(hash, world->rank_ready_announced);
    hash = hash_i32(hash, world->outcome); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->lose_reason);
    hash = hash_i32(hash, world->tutorial_done);
    hash = hash_i32(hash, world->tutorial_flags); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    if (world->guide.active) { /* 일반 게임의 해시는 예전과 같게 둡니다 */
        hash = hash_i32(hash, world->guide.step);
        hash = hash_i32(hash, world->guide.flags); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    }
    hash = hash_i32(hash, world->achievements.unlocked_rank);
    for (i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) { /* i = 0부터 i < CORE_ACHIEVEMENT_COUNT 동안 반복함 */
        hash = hash_i32(hash, world->achievements.completed[i]);
        hash = hash_i32(hash, world->achievements.claimed[i]); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    }
    for (i = 0; i < ACH_TOTAL_COUNT; i++)
        hash = hash_i32(hash, world->achievements.totals[i]); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_u64(hash, world->research.done);
    hash = hash_i32(hash, world->research.active);
    hash = hash_i32(hash, world->research.progress_milli); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->stats.peak_population);
    hash = hash_i32(hash, world->stats.enemies_killed);
    hash = hash_i32(hash, world->stats.villagers_died); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->stats.villagers_left);
    hash = hash_i32(hash, world->stats.buildings_built);
    hash = hash_i32(hash, world->stats.victory_day); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->next_villager_id);
    hash = hash_i32(hash, world->next_building_id);
    hash = hash_i32(hash, world->mourning); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->clock.tick);
    hash = hash_u64(hash, world->rng.state);
    hash = hash_u64(hash, world->rng.inc); /* 해시(hash): hash_u64 반환값 저장 */
    hash = hash_i32(hash, world->bank.capacity);
    hash = hash_i32(hash, world->nature.weather);
    hash = hash_i32(hash, world->nature.event); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->nature.event_days);
    hash = hash_i32(hash, world->nature.forecast);
    hash = hash_i32(hash, world->nature.forecast_days); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->nature.calm_days);
    hash = hash_i32(hash, world->nature.cold_houses);
    hash = hash_i32(hash, world->threat.threat_count); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    for (i = 0; i < world->threat.threat_count; i++) {
        const Threat *threat = &world->threat.threats[i];
        hash = hash_i32(hash, threat->type); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
        hash = hash_i32(hash, threat->direction);
        hash = hash_i32(hash, threat->eta_tick);
        hash = hash_i32(hash, threat->strength); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
        hash = hash_i32(hash, threat->near_warned);
    }
    hash = hash_i32(hash, world->threat.next_raid_id); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->threat.raids_done);
    hash = hash_i32(hash, world->threat.raid.id); /* 확장 전투 레코드와 함께 습격 식별자를 검산합니다. */
    hash = hash_i32(hash, world->merchant.days_left);
    hash = hash_i32(hash, world->merchant.next_visit_day);
    hash = hash_i32(hash, world->merchant.deal_count); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    for (i = 0; i < world->merchant.deal_count; i++) {
        const MerchantDeal *deal = &world->merchant.deals[i];
        hash = hash_i32(hash, deal->give_resource); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
        hash = hash_i32(hash, deal->give_amount);
        hash = hash_i32(hash, deal->get_resource);
        hash = hash_i32(hash, deal->get_amount); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
        hash = hash_i32(hash, deal->taken);
    }
    for (i = 0; i < CORE_RES_COUNT; i++) { /* i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
        hash = hash_i32(hash, world->bank.amount[i]);
        hash = hash_i32(hash, world->market.price[i]);
        for (c = 0; c < CORE_LEDGER_COUNT; c++) { /* c = 0부터 c < CORE_LEDGER_COUNT 동안 반복함 */
            hash = hash_i32(hash, world->ledger.today[i][c]);
            hash = hash_i32(hash, world->ledger.yesterday[i][c]); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
        }
    }
    hash = hash_i32(hash, world->grid.width); /* 해시(hash): 정수 필드를 누적한 해시 저장 */
    hash = hash_i32(hash, world->grid.height);
    if (world->grid.terrain != NULL && world->grid.cost != NULL) {
        hash = hash_bytes(hash, world->grid.terrain, cells); /* 해시(hash): 바이트열을 누적한 해시 저장 */
        hash = hash_bytes(hash, world->grid.road, cells);
        hash = hash_bytes(hash, world->grid.cost, cells); /* 해시(hash): 바이트열을 누적한 해시 저장 */
    }
    for (i = 0; i < world->building_count; i++) {
        hash = hash_building(hash, world->buildings[i]); /* 해시(hash): hash_building 반환값 저장 */
    }
    for (i = 0; i < world->villager_count; i++) {
        hash = hash_villager(hash, world->villagers[i]); /* 해시(hash): hash_villager 반환값 저장 */
    }
    if (world->expansion)
        hash = expansion_hash(world, hash); /* 해시(hash): expansion_hash 반환값 저장 */
    return pests_hash(world, battle_hash(world, hash));
}
