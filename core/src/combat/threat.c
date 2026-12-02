/*
 * threat.c — 위협과 습격 (설명은 threat.h)
 */
#include "threat.h"

#include <string.h>

#include "difficulty.h" /* difficulty.h의 선언을 이용함 */
#include "expansion.h"
#include "mem.h"
#include "placement.h" /* placement.h의 선언을 이용함 */
#include "population.h"
#include "rank.h"
#include "villager_ai.h" /* villager_ai.h의 선언을 이용함 */
#include "world.h"

/* 난이도별 세기(%)와 위협 사이 간격(%) — 평화, 보통, 혹독 */

/* 성능 검사의 고정 무리 구성 */

typedef int (*ComposeFn)(World *world, Raid *raid, int32_t strength);




/* 도적: 날이 갈수록, 그리고 금화가 많을수록 (부자 마을을 노림) */






/* 적 목록을 count 명 이상 담을 수 있게 키웁니다 (임시 포인터로 받아 실패해도 원래 배열 유지) */
static int reserve_enemies(Raid *raid, int32_t needed) { /* 적목록 처리를 공간을 확보함 */
    Enemy *grown;
    int32_t capacity; /* 용량(capacity) 저장 공간을 선언함 */
    if (needed <= raid->enemy_capacity) {
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    capacity = raid->enemy_capacity > 0 ? raid->enemy_capacity : 8;
    while (capacity < needed) { /* capacity < needed인 동안 반복함 */
        capacity *= 2;
    }
    grown = (Enemy *)mem_realloc(raid->enemies, (size_t)capacity * sizeof(Enemy)); /* 적(grown): mem_realloc 반환값 저장 */
    if (grown == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    raid->enemies = grown;
    raid->enemy_capacity = capacity; /* raid의 적 용량(enemy_capacity): 용량(capacity) 저장 */
    return CORE_OK;
}

static int add_enemies(Raid *raid, int32_t type, int32_t count) { /* 적목록 처리를 추가함 */
    int32_t i;
    int rc = reserve_enemies(raid, raid->enemy_count + count);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    }
    for (i = 0; i < count; i++) { /* i = 0부터 i < count 동안 반복함 */
        Enemy *enemy = &raid->enemies[raid->enemy_count];
        memset(enemy, 0, sizeof(*enemy));
        enemy->id = raid->enemy_count + 1; /* 습격 안에서 1 부터 */
        enemy->type = type;
        enemy->state = CORE_ENEMY_ALIVE;
        enemy->looted = 0; /* enemy의 looted: 0 저장 */
        enemy->summoner_id = 0;
        raid->enemy_count++; /* raid의 적 개수(enemy_count)를 1 증가시킴 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

/* 도적 다섯에 하나는 두목 */
static int debug_compose_bandits(World *world, Raid *raid, int32_t strength) { /* 디버그 compose bandits 관련 처리를 수행함 */
    int32_t brutes = strength / 5;
    int rc = add_enemies(raid, ENEMY_BRUTE, brutes); /* rc: 초기값으로 add_enemies 반환값 이용 */
    (void)world;
    return rc != CORE_OK ? rc : add_enemies(raid, ENEMY_BANDIT, strength - brutes); /* rc != CORE_OK ? rc : add_enemies(raid, ENEMY_BANDIT, strength - brutes) 반환 */
}

/* 마물: 스무 날이 지나면 여섯에 하나는 오우거 */
static int debug_compose_monsters(World *world, Raid *raid, int32_t strength) { /* 디버그 compose monsters 관련 처리를 수행함 */
    int32_t ogres = clock_day(&world->clock) >= 20 ? strength / 6 : 0;
    int rc = add_enemies(raid, ENEMY_OGRE, ogres); /* rc: 초기값으로 add_enemies 반환값 이용 */
    return rc != CORE_OK ? rc : add_enemies(raid, ENEMY_GOBLIN, strength - ogres);
}

/* 군대: 셋에 하나는 궁수 */
static int debug_compose_army(World *world, Raid *raid, int32_t strength) { /* 디버그 compose army 관련 처리를 수행함 */
    int32_t archers = strength / 3;
    int rc = add_enemies(raid, ENEMY_ARCHER, archers); /* rc: 초기값으로 add_enemies 반환값 이용 */
    (void)world;
    return rc != CORE_OK ? rc : add_enemies(raid, ENEMY_SOLDIER, strength - archers); /* rc != CORE_OK ? rc : add_enemies(raid, ENEMY_SOLDIER, strength - archers) 반환 */
}

static const ComposeFn DEBUG_COMPOSERS[CORE_THREAT_COUNT] = {NULL,debug_compose_bandits,debug_compose_monsters,debug_compose_army};

/* 성능 fixture의 구성은 기존 재현 결과를 유지합니다. 일반 습격 생성은 raids.c만 담당합니다. */

void threat_init(ThreatState *state) { /* 위협 처리를 초기화함 */
    memset(state, 0, sizeof(*state));
    state->next_raid_id = 1; /* state의 다음값 습격 식별자(next_raid_id): 1 저장 */
}

void threat_free(ThreatState *state) { /* 위협 처리를 해제함 */
    mem_free(state->raid.enemies); /* 추적 할당한 메모리를 해제함 */
    state->raid.enemies = NULL;
    state->raid.enemy_capacity = 0;
    state->raid.enemy_count = 0; /* state->raid.enemy_count: 0 저장 */
}



int threat_raid_active(const World *world) { /* 위협 습격 활성여부 관련 처리를 수행함 */
    return world->battle.saved.dragon.state == CORE_DRAGON_ACTIVE || /* world->battle.saved.dragon.state == CORE_DRAGON_ACTIVE || 반환 */
           (world->threat.raid.id != 0 && (world->threat.raid.first_discovered ||
                                          world->threat.raid.phase == CORE_RAID_RETREAT)); /* threat_raid_active 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}

/* day 일 minute 분의 틱 */




/* 다음 위협을 고릅니다: 첫 위협은 작은 도적 무리, 그 뒤로는 날짜에 맞는 종류 중 무작위 */




/* 지도 가장자리, 방향 쪽 가운데에 가장 가까운 걸을 수 있는 칸 */
static void spawn_tile(const World *world, int32_t direction, int32_t *out_x, int32_t *out_y) { /* spawn 타일 관련 처리를 수행함 */
    int32_t w = world->grid.width;
    int32_t h = world->grid.height; /* 높이(h): 초기값으로 world->grid.height 이용 */
    static const int32_t FX[CORE_DIR_COUNT] = {1, 2, 1, 0}; /* × (w-1)/2 */
    static const int32_t FY[CORE_DIR_COUNT] = {0, 1, 2, 1};
    vil_edge_tile(world, FX[direction] * (w - 1) / 2, FY[direction] * (h - 1) / 2, out_x, out_y); /* vil edge 타일 처리에 vil_edge_tile 함수를 이용함 */
}

static void debug_start_raid(World *world, const Threat *threat) { /* 디버그 시작 습격 관련 처리를 수행함 */
    ThreatState *state = &world->threat; /* 상태(state): 초기값으로 &world의 위협(threat) 이용 */
    Raid *raid = &state->raid;
    raid->enemy_count = 0;
    if (DEBUG_COMPOSERS[threat->type](world, raid, threat->strength) != CORE_OK) { /* DEBUG_COMPOSERS[threat->type](world, raid, threat->strength) != CORE_OK 조건에 따라 분기함 */
        raid->enemy_count = 0; /* 메모리가 모자라면 이번 습격은 오지 않음 (게임은 계속) */
        return;
    }
    raid->id = state->next_raid_id++; /* raid의 식별자(id): state->next_raid_id++ 저장 */
    raid->type = threat->type;
    raid->direction = threat->direction;
    raid->started_tick = world->clock.tick; /* raid의 started 틱(started_tick): world->clock.tick 저장 */
    raid->killed = 0;
    raid->escaped = 0;
    raid->stolen = 0; /* raid의 stolen: 0 저장 */
    raid->fallen = 0;
    spawn_tile(world, threat->direction, &raid->spawn_x, &raid->spawn_y);
    if (world->expansion) { /* world->expansion 조건에 따라 분기함 */
        raid->phase = CORE_RAID_APPROACH;
        raid->first_discovered = 0;
        raid->assault_end_tick = 0; /* raid의 assault 종료 틱(assault_end_tick): 0 저장 */
        raid->initial_count = raid->enemy_count;
        memset(raid->initial_types, 0, sizeof(raid->initial_types));
        for (int i = 0; i < raid->enemy_count; i++) /* int i = 0부터 i < raid->enemy_count 동안 반복함 */
            if (raid->enemies[i].type < 28)
                raid->initial_types[raid->enemies[i].type]++;
        battle_raid_started(world); /* 습격 started 처리에 battle_raid_started 함수를 이용함 */
    }
}

int threat_debug_raid(World *world, int32_t type, int32_t direction, int32_t count) { /* 위협 디버그 습격 관련 처리를 수행함 */
    Threat threat;
    if (world->threat.raid.id != 0) {
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    memset(&threat, 0, sizeof(threat));
    threat.type = type; /* threat의 종류(type): 종류(type) 저장 */
    threat.direction = direction;
    threat.eta_tick = world->clock.tick;
    threat.strength = count; /* threat의 힘(strength): 개수(count) 저장 */
    debug_start_raid(world, &threat);
    return world->threat.raid.id != 0 ? CORE_OK : CORE_ERR_OUT_OF_MEMORY; /* world->threat.raid.id != 0 ? CORE_OK : CORE_ERR_OUT_OF_MEMORY 반환 */
}

static void end_raid(World *world, int reason) { /* 습격 처리를 종료함 */
    ThreatState *state = &world->threat; /* 상태(state): 초기값으로 &world의 위협(threat) 이용 */
    Raid *raid = &state->raid;
    int32_t i;
    for (i = 0; i < raid->enemy_count; i++) { /* i = 0부터 i < raid->enemy_count 동안 반복함 */
        if (raid->enemies[i].state == CORE_ENEMY_ALIVE) {
            raid->enemies[i].state = CORE_ENEMY_ESCAPED; /* 남은 적은 물러남 */
            raid->escaped++; /* raid의 escaped를 1 증가시킴 */
        }
    }
    if (world->expansion && reason == CORE_RAID_NORMAL && world->outcome != CORE_OUTCOME_LOST && /* world->expansion && reason == CORE_RAID_NORMAL && world->outcome != CORE_OUTCOME_LOST && 조건에 따라 분기함 */
        raid->first_discovered)
        for (i = 0; i < world->villager_count; i++)
            expansion_mood_event(world, world->villagers[i], 20, 3, raid->id, 1000000000, 0); /* 주민에게 기간이 있는 기분 변화를 적용함 */
    events_push_raid(&world->events, CORE_EVT_RAID_ENDED, raid->killed, raid->enemy_count, raid->stolen,
                     raid->fallen);
    battle_raid_finished(world, world->outcome == CORE_OUTCOME_LOST ? CORE_RAID_DEFEAT : reason); /* 습격 finished 처리에 battle_raid_finished 함수를 이용함 */
    raid->id = 0;
    raid->phase = CORE_RAID_COMPLETE;
    raid->enemy_count = 0; /* 배열은 다음 습격에 다시 씀 */
    state->raids_done++;
}

/* 모두 쓰러졌거나 달아났으면 끝 */
void threat_abort_raid(World *world) { /* 위협 abort 습격 관련 처리를 수행함 */
    if (world->threat.raid.id != 0) {
        end_raid(world, CORE_RAID_FORCED); /* 습격 처리를 종료함 (end_raid) */
    }
}

static void end_if_done(World *world) { /* if 완료여부 처리를 종료함 */
    const Raid *raid = &world->threat.raid;
    int32_t i;
    for (i = 0; i < raid->enemy_count; i++) { /* i = 0부터 i < raid->enemy_count 동안 반복함 */
        if (raid->enemies[i].state == CORE_ENEMY_ALIVE) {
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    end_raid(world, CORE_RAID_NORMAL); /* 습격 처리를 종료함 (end_raid) */
}



int threat_is_guard(const World *world, const Villager *villager) { /* 위협 is guard 관련 처리를 수행함 */
    (void)world; /* 사용하지 않는 world 인자를 명시함 */
    return villager->workplace != NULL &&
           (villager->workplace->type == CORE_BLD_BARRACKS ||
            villager->workplace->type == CORE_BLD_GARRISON) && /* threat_is_guard 함수의 후속 인자·출력 버퍼 형식을 지정함 */
           villager->workplace->state == CORE_BSTATE_ACTIVE;
}

/* ---- 보고 ------------------------------------------------------------ */

static Enemy *find_enemy(World *world, int32_t enemy_id) { /* 적 처리를 찾음 */
    Raid *raid = &world->threat.raid;
    if (enemy_id < 1 || enemy_id > raid->enemy_count) { /* enemy_id < 1 || enemy_id > raid->enemy_count 조건에 따라 분기함 */
        return NULL;
    }
    return &raid->enemies[enemy_id - 1]; /* &raid->enemies[enemy_id - 1] 반환 */
}

/* 습격 id 가 지금 습격과 같은가 (다르면 늦게 온 보고) */
static int current(const World *world, int32_t raid_id) { /* 현재 관련 처리를 수행함 */
    return world->threat.raid.id != 0 && world->threat.raid.id == raid_id; /* world->threat.raid.id != 0 && world->threat.raid.id == raid_id 반환 */
}

int threat_report_building_damage(World *world, int32_t raid_id, int32_t building_id, int32_t damage) { /* 위협 보고서 건물 처리를 피해를 적용함 */
    Building *building; /* 건물(building) 저장 공간을 선언함 */
    if (!current(world, raid_id)) {
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    }
    building = entity_find_building(world, building_id);
    if (building == NULL) { /* building == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    if (world->expansion && building->state == CORE_BSTATE_CONSTRUCTING) /* world->expansion && building->state == CORE_BSTATE_CONSTRUCTING 조건에 따라 분기함 */
        return CORE_IGNORED;
    if (world->expansion && damage > 0)
        expansion_raid_discover(world); /* 습격 discover 처리에 expansion_raid_discover 함수를 이용함 */
    /* 연구 "마법 결계": 건물이 받는 피해가 줄어듦 */
    if (world->expansion && expansion_has_research(world, 21) &&
        world->expansion->protected_cells[grid_index(&world->grid, building->x, building->y)]) {
        int cost = expansion_has_research(world, 22) ? 900 : 1000; /* 비용(cost): 초기값으로 expansion_has_research(world, 22) ? 900 : 1000 이용 */
        if (expansion_bank_have(world, CORE_RES_MANA) >= cost) {
            (void)expansion_bank_add(world, CORE_RES_MANA, -cost, CORE_LEDGER_RAID);
            damage = (int32_t)((int64_t)damage * 85 / 100); /* 피해량(damage): (int32_t)((int64_t)damage * 85 / 100) 저장 */
        }
    }
    damage = (int32_t)((int64_t)damage * (100 - world->research.ward_pct) / 100); /* 피해량(damage): (int32_t)((int64_t)damage * (100 - world->research.ward_pct) / 100) 저장 */
    if (world->expansion) {
        building->damage_kind = 1;
        building->damage_tick = world->clock.tick; /* building의 피해량 틱(damage_tick): world->clock.tick 저장 */
    }
    int hp_before = building->hp;
    placement_damage(world, building, damage); /* 배치 처리를 피해를 적용함 (placement_damage) */
    world->battle.saved.current.building_damage += hp_before - building->hp;
    if (building->type == CORE_BLD_KEEP && building->state == CORE_BSTATE_RUINED) {
        rank_lose(world, CORE_LOSE_KEEP); /* 성채가 무너지면 패배 (습격도 여기서 끝남) */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

int threat_report_villager_damage(World *world, int32_t raid_id, int32_t villager_id, int32_t damage) { /* 위협 보고서 주민 처리를 피해를 적용함 */
    Villager *villager; /* 주민(villager) 저장 공간을 선언함 */
    if (!current(world, raid_id)) {
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    }
    villager = entity_find_villager(world, villager_id);
    if (villager == NULL) { /* villager == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    if (world->expansion && villager->inside_building) /* world->expansion && villager->inside_building 조건에 따라 분기함 */
        return CORE_IGNORED;
    if (world->expansion && damage > 0 && villager->damage_kind != 2)
        expansion_raid_discover(world); /* 습격 discover 처리에 expansion_raid_discover 함수를 이용함 */
    if (world->expansion && villager->workplace && expansion_military(villager->workplace->type) &&
        expansion_has_research(world, 11))
        damage = (int32_t)((int64_t)damage * 90 / 100); /* 피해량(damage): (int32_t)((int64_t)damage * 90 / 100) 저장 */
    if (world->expansion)
        damage = expansion_defend_damage(villager, damage);
    world->battle.saved.current.resident_damage += damage > villager->health ? villager->health : damage; /* world->battle.saved.current.resident_damage: damage > villager->health ? villager->health : damage 더함 */
    villager->health -= damage;
    if (world->expansion)
        expansion_hurt(world, villager, damage, raid_id); /* expansion_hurt 함수를 호출함 */
    if (villager->health <= 0) {
        world->threat.raid.fallen++;
        population_kill(world, villager, CORE_DEATH_RAID); /* 사망 처리에 population_kill 함수를 이용함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

int threat_report_enemy_killed(World *world, int32_t raid_id, int32_t enemy_id) { /* 위협 보고서 적 killed 관련 처리를 수행함 */
    Enemy *enemy; /* 적(enemy) 저장 공간을 선언함 */
    const EnemyDef *def;
    if (!current(world, raid_id)) {
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    }
    enemy = find_enemy(world, enemy_id);
    if (enemy == NULL) { /* enemy == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    if (enemy->state != CORE_ENEMY_ALIVE) { /* enemy->state != CORE_ENEMY_ALIVE 조건에 따라 분기함 */
        return CORE_IGNORED;
    }
    def = defs_enemy(&world->defs, enemy->type); /* def: defs_enemy 반환값 저장 */
    enemy->state = CORE_ENEMY_KILLED;
    world->threat.raid.killed++;
    world->stats.enemies_killed++; /* world->stats.enemies_killed를 1 증가시킴 */
    if (world->expansion) {
        expansion_raider_drops(world, enemy->type, enemy_id);
        for (int i = 0; i < world->threat.raid.enemy_count; i++) { /* int i = 0부터 i < world->threat.raid.enemy_count 동안 반복함 */
            Enemy *child = &world->threat.raid.enemies[i];
            if (child->state == CORE_ENEMY_ALIVE && child->summoner_id == enemy_id) {
                child->state = CORE_ENEMY_ESCAPED; /* child의 상태(state): 코어 적 escaped(CORE_ENEMY_ESCAPED) 저장 */
                world->threat.raid.escaped++; /* world->threat.raid.escaped를 1 증가시킴 */
            }
        }
    } else if (def->mana_reward > 0) { /* 앞 조건이 아니면 def->mana_reward > 0 조건에 따라 분기함 */
        (void)eco_change(&world->bank, &world->ledger, CORE_RES_MANA, def->mana_reward, CORE_LEDGER_RAID);
    }
    events_push_raid(&world->events, CORE_EVT_ENEMY_KILLED, enemy->id, enemy->type, def->mana_reward, 0); /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
    end_if_done(world);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_report_enemy_killed_at(CoreWorld *world, int32_t raid_id, int32_t enemy_id, /* 보고서 적 killed at 관련 처리를 수행함 */
                                             int32_t x, int32_t y) { /* core_report_enemy_killed_at 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!world)
        return CORE_ERR_NULL_ARG;
    if (!current(world, raid_id)) /* !current(world, raid_id) 조건에 따라 분기함 */
        return CORE_IGNORED;
    Enemy *enemy = find_enemy(world, enemy_id);
    if (!enemy) /* 적(enemy) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NOT_FOUND;
    if (enemy->state != CORE_ENEMY_ALIVE)
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    if (x < 0 || y < 0 || x >= world->grid.width * 1000 || y >= world->grid.height * 1000)
        return CORE_ERR_INVALID_ARG;
    enemy->runtime.x_milli = x; /* enemy->runtime.x_milli: 가로좌표(x) 저장 */
    enemy->runtime.y_milli = y;
    return threat_report_enemy_killed(world, raid_id, enemy_id); /* threat_report_enemy_killed 반환값 반환 */
}

int threat_report_loot(World *world, int32_t raid_id, int32_t enemy_id, int32_t building_id, /* 위협 보고서 전리품 관련 처리를 수행함 */
                       int32_t *out_amount) { /* threat_report_loot 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Enemy *enemy;
    const EnemyDef *def;
    Building *building; /* 건물(building) 저장 공간을 선언함 */
    int32_t amount;
    *out_amount = 0;
    if (!current(world, raid_id)) { /* !current(world, raid_id) 조건에 따라 분기함 */
        return CORE_IGNORED;
    }
    enemy = find_enemy(world, enemy_id); /* 적(enemy): find_enemy 반환값 저장 */
    building = entity_find_building(world, building_id);
    if (enemy == NULL || building == NULL) {
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    }
    if (enemy->state != CORE_ENEMY_ALIVE || enemy->looted) {
        return CORE_IGNORED; /* 한 명이 두 번 훔치지는 못함 */
    }
    if ((building->type != CORE_BLD_KEEP && building->type != CORE_BLD_WAREHOUSE) ||
        building->state != CORE_BSTATE_ACTIVE) { /* if의 조건식에 building->state != CORE_BSTATE_ACTIVE) { 항목을 결합함 */
        return CORE_ERR_REJECTED; /* 저장소가 아님 */
    }
    def = defs_enemy(&world->defs, enemy->type);
    enemy->looted = 1; /* enemy의 looted: 1 저장 */
    if (def->loot_resource < 0 || def->loot_amount <= 0) {
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    amount = def->loot_amount < world->bank.amount[def->loot_resource]
                 ? def->loot_amount /* amount의 초기값·계산식을 이어 구성함 */
                 : world->bank.amount[def->loot_resource];
    if (amount > 0) {
        (void)eco_change(&world->bank, &world->ledger, def->loot_resource, -amount, CORE_LEDGER_RAID); /* eco_change 함수를 호출함 */
        world->threat.raid.stolen += amount;
        world->battle.saved.current.stolen[def->loot_resource] += amount;
        events_push_raid(&world->events, CORE_EVT_LOOT_STOLEN, def->loot_resource, amount, building->id, 0); /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
    }
    *out_amount = amount;
    return CORE_OK; /* 성공 코드를 반환함 */
}

int threat_report_enemy_escaped(World *world, int32_t raid_id, int32_t enemy_id) { /* 위협 보고서 적 escaped 관련 처리를 수행함 */
    Enemy *enemy; /* 적(enemy) 저장 공간을 선언함 */
    if (!current(world, raid_id)) {
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    }
    enemy = find_enemy(world, enemy_id);
    if (enemy == NULL) { /* enemy == NULL 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    }
    if (enemy->state != CORE_ENEMY_ALIVE) { /* enemy->state != CORE_ENEMY_ALIVE 조건에 따라 분기함 */
        return CORE_IGNORED;
    }
    enemy->state = CORE_ENEMY_ESCAPED; /* enemy의 상태(state): 코어 적 escaped(CORE_ENEMY_ESCAPED) 저장 */
    world->threat.raid.escaped++;
    end_if_done(world);
    return CORE_OK; /* 성공 코드를 반환함 */
}

int threat_report_raid_ended(World *world, int32_t raid_id) { /* 위협 보고서 습격 ended 관련 처리를 수행함 */
    if (!current(world, raid_id)) { /* !current(world, raid_id) 조건에 따라 분기함 */
        return CORE_IGNORED;
    }
    end_raid(world, CORE_RAID_NORMAL); /* 습격 처리를 종료함 (end_raid) */
    return CORE_OK;
}
