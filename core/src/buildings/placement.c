/* placement.c — 현재 배치 명령의 공용 입구와 손상·수리 */
#include "placement.h"
#include "expansion.h"
#include "jobs.h" /* jobs.h의 선언을 이용함 */
#include "rank.h"
#include "threat.h"
#include <string.h> /* string.h의 선언을 이용함 */

static int32_t rule_terrain(int32_t rule) { /* 건물의 배치 규칙에 맞는 지형인지 판정함 */
    switch (rule) {
    case CORE_PLACE_NEAR_FOREST: /* CORE_PLACE_NEAR_FOREST인 경우를 처리함 */
        return CORE_TERRAIN_FOREST;
    case CORE_PLACE_ADJ_ROCK:
        return CORE_TERRAIN_ROCK; /* 코어 지형 rock(CORE_TERRAIN_ROCK) 반환 */
    case CORE_PLACE_ON_MANA:
        return CORE_TERRAIN_MANA;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return -1; /* -1 반환 */
    }
}

int32_t placement_counted_terrain(const BuildingDef *def) { return rule_terrain(def->placement); } /* placement_counted_terrain: rule_terrain 반환값 반환 */

void placement_check(const World *world, int32_t type, int32_t x, int32_t y, CorePlacementView *out) { /* 점유·지형·조건·비용을 기준으로 배치를 검사함 */
    expansion_place_check(world, type, x, y, 0, 0, out); /* 검사 처리를 배치함 (expansion_place_check) */
}

void placement_rebuild_layers(World *world) { expansion_rebuild(world); } /* 건물 점유와 이동 비용 격자를 다시 구성함 */

void placement_refresh_capacity(World *world) { expansion_capacity(world); } /* 현재 건물 구성에 맞는 수용·저장 상한을 갱신함 */

int placement_place(World *world, int32_t type, int32_t x, int32_t y, int32_t *id, int32_t *reason) { /* 검사를 통과한 건물 배치와 비용·점유를 반영함 */
    return expansion_place(world, type, x, y, 0, id, reason); /* expansion_place 반환값 반환 */
}

int placement_line(World *world, int32_t type, int32_t x0, int32_t y0, int32_t x1, int32_t y1, /* 연속 건설 구간을 검사하며 칸별로 배치함 */
                   int32_t *out_placed, int32_t *out_reason) { /* placement_line 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    const BuildingDef *def = world_building_def(world, type);
    int32_t x = x0;
    int32_t y = y0; /* 세로좌표(y): 초기값으로 y0 이용 */
    int32_t steps = 0;

    *out_placed = 0;
    *out_reason = CORE_PLACE_OK; /* 출력값 사유(out_reason): 코어 place 성공여부(CORE_PLACE_OK) 저장 */
    if (def == NULL || !def->line) {
        *out_reason = CORE_PLACE_BAD_TYPE;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    /* 가로로 먼저 가고 꺾어서 세로로 갑니다 (L 자 모양) */
    for (;;) {
        CorePlacementView check;
        int32_t id; /* 식별자(id) 저장 공간을 선언함 */
        int32_t reason;
        placement_check(world, type, x, y, &check);
        if (check.result == CORE_PLACE_OK) { /* check.result == CORE_PLACE_OK 조건에 따라 분기함 */
            int rc = placement_place(world, type, x, y, &id, &reason);
            if (rc == CORE_ERR_OUT_OF_MEMORY) {
                return rc; /* rc 반환 */
            }
            if (rc == CORE_OK) {
                (*out_placed)++; /* if의 조건식에 (*out_placed)++ 항목을 결합함 */
            }
        } else if (check.result != CORE_PLACE_ALREADY_THERE) {
            if (*out_reason == CORE_PLACE_OK) { /* *out_reason == CORE_PLACE_OK 조건에 따라 분기함 */
                *out_reason = check.result;
            }
            if (check.result == CORE_PLACE_CANNOT_AFFORD) { /* check.result == CORE_PLACE_CANNOT_AFFORD 조건에 따라 분기함 */
                break; /* 돈이 떨어지면 멈춤 */
            }
        }
        if (x == x1 && y == y1) { /* x == x1 && y == y1 조건에 따라 분기함 */
            break;
        }
        if (++steps >= PLACEMENT_MAX_LINE) { /* ++steps >= PLACEMENT_MAX_LINE 조건에 따라 분기함 */
            break;
        }
        if (x != x1) { /* x != x1 조건에 따라 분기함 */
            x += x1 > x ? 1 : -1;
        } else {
            y += y1 > y ? 1 : -1; /* 세로좌표(y): y1 > y ? 1 : -1 더함 */
        }
    }
    if (*out_placed == 0 && *out_reason != CORE_PLACE_OK) { /* *out_placed == 0 && *out_reason != CORE_PLACE_OK 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

static void damage_event(World *world, Building *b, CoreEventType type) { /* 건물 피해 원인과 수량을 알림으로 기록함 */
    Event event = {0}; /* 사건(event): 모든 필드를 0으로 초기화함 */
    event.type = type;
    event.as.building.id = b->id;
    event.as.building.type = b->type; /* event.as.building.type: b의 종류(type) 저장 */
    event.as.building.x = b->x;
    event.as.building.y = b->y;
    event.cause_kind = b->damage_tick == world->clock.tick ? b->damage_kind : 0; /* event의 cause 종류(cause_kind): b->damage_tick == world->clock.tick ? b->damage_kind : 0 저장 */
    event.source_id = b->damage_source;
    event.event_tick = world->clock.tick;
    event.type_serial = b->type_serial; /* event의 종류 일련번호(type_serial): b의 종류 일련번호(type_serial) 저장 */
    if (event.cause_kind == 1 && event.source_id >= 1 && event.source_id <= world->threat.raid.enemy_count)
        event.source_type = world->threat.raid.enemies[event.source_id - 1].type + 1;
    if (event.cause_kind == 2 && world->expansion) /* event.cause_kind == 2 && world->expansion 조건에 따라 분기함 */
        for (int i = 0; i < world->expansion->animal_count; i++)
            if (world->expansion->animals[i].id == event.source_id)
                event.source_type = world->expansion->animals[i].kind + 1; /* event의 원본 종류(source_type): world->expansion->animals[i].kind + 1 저장 */
    events_push(&world->events, &event);
}

static void ruin_building(World *world, Building *building) { /* 파괴된 건물을 폐허 상태로 전환함 */
    building->state = CORE_BSTATE_RUINED;
    building->hp = 0;
    building->flags = 0; /* building의 표식(flags): 0 저장 */
    building->work_milli[0] = 0;
    building->work_milli[1] = 0;
    while (building->worker_count > 0) { /* building->worker_count > 0인 동안 반복함 */
        entity_unlink_worker(building->workers[building->worker_count - 1]);
    }
    while (building->resident_count > 0) { /* building->resident_count > 0인 동안 반복함 */
        entity_unlink_resident(building->residents[building->resident_count - 1]);
    }
    damage_event(world, building, CORE_EVT_BUILDING_RUINED); /* 사건 처리를 피해를 적용함 (damage_event) */
    { placement_rebuild_layers(world); /* 무너진 성벽·성문은 지나갈 수 있음 → 비용 격자가 바뀜 */ }
    placement_refresh_capacity(world);
    jobs_on_buildings_changed(world); /* jobs on 건물목록 변경여부 처리에 jobs_on_buildings_changed 함수를 이용함 */
}

void placement_damage(World *world, Building *building, int32_t damage) { /* 건물 체력을 차감하고 파괴 여부를 처리함 */
    if (damage <= 0 || building->state == CORE_BSTATE_RUINED) { /* damage <= 0 || building->state == CORE_BSTATE_RUINED 조건에 따라 분기함 */
        return;
    }

    building->hp -= damage; /* building의 체력(hp): 피해량(damage) 뺌 */
    if (building->hp <= 0) {
        ruin_building(world, building);
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        events_push_building(&world->events, CORE_EVT_BUILDING_DAMAGED, building->id, building->type,
                             building->x, building->y); /* events_push_building 호출의 후속 인자를 지정함: building->x, building->y) */
    }
}

void placement_repair_cost(const World *world, const Building *building, int32_t out_cost[CORE_RES_COUNT]) { /* 손상량에 비례한 실제 수리 자원을 계산함 */
    const BuildingDef *def = world_building_def(world, building->type);
    int32_t missing = def->max_hp - building->hp;
    int32_t any = 0; /* any: 초기값으로 0 이용 */
    int32_t i;
    for (i = 0; i < CORE_RES_COUNT; i++) {
        out_cost[i] = 0; /* out_cost[i]: 0 저장 */
    }
    if (building->state == CORE_BSTATE_CONSTRUCTING || missing <= 0 || def->max_hp <= 0) {
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (i = 0; i < CORE_RES_COUNT; i++) {
        /* 반올림이 아니라 올림: 조금만 부서져도 1 은 듦 */
        out_cost[i] =
            (int32_t)(((int64_t)def->cost[i] * missing + 2LL * def->max_hp - 1) / (2LL * def->max_hp));
        any += out_cost[i]; /* any: out_cost[i] 더함 */
    }
    if (any == 0) {
        /* 비용이 없는 건물(성채)은 돌과 나무로 고칩니다 */
        out_cost[CORE_RES_STONE] = (missing + 19) / 20;
        out_cost[CORE_RES_WOOD] = (missing + 39) / 40; /* out_cost[CORE_RES_WOOD]: (missing + 39) / 40 저장 */
    }
}

int placement_repair(World *world, Building *building, int32_t *out_reason) { /* 수리 비용을 확인·차감하고 체력을 복구함 */
    const BuildingDef *def = world_building_def(world, building->type);
    int32_t cost[CORE_RES_COUNT];
    *out_reason = CORE_DENY_NONE; /* 출력값 사유(out_reason): 코어 deny none(CORE_DENY_NONE) 저장 */
    if (threat_raid_active(world)) {
        /* 맞는 동안 곧바로 고치면 성벽이 무너지지 않으므로, 습격이 끝난 뒤에 고칩니다 */
        *out_reason = CORE_DENY_RAID;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (building->state == CORE_BSTATE_CONSTRUCTING) {
        *out_reason = CORE_DENY_UNDER_CONSTRUCTION; /* 출력값 사유(out_reason): 코어 deny under 건설(CORE_DENY_UNDER_CONSTRUCTION) 저장 */
        return CORE_ERR_REJECTED;
    }
    if (building->hp >= def->max_hp) { /* building->hp >= def->max_hp 조건에 따라 분기함 */
        *out_reason = CORE_DENY_NOT_DAMAGED;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    placement_repair_cost(world, building, cost);
    if (!eco_pay(&world->bank, &world->ledger, cost, CORE_LEDGER_REPAIR)) { /* !eco_pay(&world->bank, &world->ledger, cost, CORE_LEDGER_REPAIR) 조건에 따라 분기함 */
        *out_reason = CORE_DENY_NO_RESOURCES;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    building->hp = def->max_hp;
    building->state = CORE_BSTATE_ACTIVE; /* building의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    events_push_building(&world->events, CORE_EVT_BUILDING_REPAIRED, building->id, building->type,
                         building->x, building->y);
    achievement_note(world, ACH_TOTAL_REPAIRS); /* 업적 note 처리에 achievement_note 함수를 이용함 */
    if (world->expansion) {
        /* 수리비로 쓴 원목의 출처 잔량과 복구된 경계·도로를 즉시 맞춥니다. */
        if (world->expansion->magic_logs_milli > expansion_bank_have(world, CORE_RES_LOGS))
            world->expansion->magic_logs_milli = expansion_bank_have(world, CORE_RES_LOGS);
        world->expansion->dirty = 1; /* world->expansion->dirty: 1 저장 */
        expansion_rebuild(world);
        expansion_capacity(world);
        expansion_assign(world); /* 비어 있는 일터와 주민의 배치를 갱신함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
