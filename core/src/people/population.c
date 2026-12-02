/*
 * population.c — 첫 주민, 이주, 떠남, 죽음 (설명은 population.h)
 */
#include "population.h"
#include "expansion.h"

#include <string.h> /* string.h의 선언을 이용함 */

#include "difficulty.h"
#include "jobs.h"
#include "villager_ai.h" /* villager_ai.h의 선언을 이용함 */

/* 난이도별 첫 주민 수 (평화, 보통, 혹독) */

Villager *population_create(World *world, int32_t x, int32_t y) { /* population_create: 주민을 생성해 인구 목록에 등록함 */
    Villager *villager = entity_add_villager(world);
    if (villager == NULL) { /* villager == NULL 조건에 따라 분기함 */
        return NULL;
    }
    expansion_choose_identity(world, villager); /* 신원 처리를 선택함 (expansion_choose_identity) */
    villager->age = rng_range(&world->rng, 16, 55);
    villager->stats.strength = rng_range(&world->rng, 2, 9);
    villager->stats.intellect = rng_range(&world->rng, 2, 9); /* villager->stats.intellect: 양끝을 포함한 범위 난수 저장 */
    villager->stats.dexterity = rng_range(&world->rng, 2, 9);
    villager->stats.vitality = rng_range(&world->rng, 2, 9);
    if (world->defs.trait_count > 0) { /* world->defs.trait_count > 0 조건에 따라 분기함 */
        villager->traits[0] = rng_range(&world->rng, 0, world->defs.trait_count - 1);
        if (world->defs.trait_count > 1) {
            /* 두 번째 특성은 첫 번째와 다르게 */
            villager->traits[1] =
                (villager->traits[0] + rng_range(&world->rng, 1, world->defs.trait_count - 1)) %
                world->defs.trait_count; /* villager->traits[1]의 초기값·계산식을 이어 구성함 */
        }
    }
    villager->needs.hunger = 80; /* villager->needs.hunger: 80 저장 */
    villager->needs.rest = 80;
    villager->needs.safety = 100;
    villager->needs.housing = 25; /* villager->needs.housing: 25 저장 */
    villager->mood = 60;
    villager->health = 100;
    villager->state = CORE_VS_IDLE; /* villager의 상태(state): 코어 vs idle(CORE_VS_IDLE) 저장 */
    villager->loc_x = x;
    villager->loc_y = y;
    villager->target_x = x; /* villager의 목표가로좌표(target_x): 가로좌표(x) 저장 */
    villager->target_y = y;
    villager->at_target = 1;
    villager->intent_rev = 1; /* villager의 행동의도 rev(intent_rev): 1 저장 */
    if (world->expansion)
        expansion_initialize_villager(world, villager);
    return villager; /* 주민(villager) 반환 */
}

int population_spawn_initial(World *world) { /* population_spawn_initial 함수의 처리 범위를 정의함 */
    const Building *keep = world_keep(world); /* 건물(keep): 초기값으로 영주관 참조 이용 */
    int32_t count = ECO_START_POPULATION;
    int32_t i;
    if (keep == NULL) { /* keep == NULL 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    }
    for (i = 0; i < count; i++) { /* i = 0부터 i < count 동안 반복함 */
        if (population_create(world, keep->door_x, keep->door_y) == NULL) {
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        }
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

/* 다 지은 집의 빈자리 수 */

/* 이주민이 오려면 있어야 할 식량: 보통은 주민 × 5, 가을에는 한 명 더 늘어도 겨울을 날 만큼 */

void population_begin_leaving(World *world, Villager *villager) { /* leaving 처리를 시작함 */
    int32_t ex;
    int32_t ey; /* ey 저장 공간을 선언함 */
    if (world->expansion && !expansion_departure_allowed(world, villager, 1))
        return;
    entity_unlink_worker(villager); /* 주민과 건물의 직원 연결을 해제함 */
    entity_unlink_resident(villager);
    if (world->expansion) {
        villager->departure_reason = CORE_DEPART_VOLUNTARY; /* villager의 이탈 사유(departure_reason): 코어 depart voluntary(CORE_DEPART_VOLUNTARY) 저장 */
        villager->departure_tick = world->clock.tick;
    }
    villager->hold_ticks = 0; /* villager의 hold 틱수(hold_ticks): 0 저장 */
    vil_edge_tile(world, villager->loc_x, villager->loc_y, &ex, &ey);
    vil_set_intent(villager, CORE_VS_LEAVING, NULL, ex, ey, 0);
    events_push_villager(&world->events, CORE_EVT_VILLAGER_LEAVING, villager->id, 0, 0, villager->name); /* 사건목록 push 주민 처리에 events_push_villager 함수를 이용함 */
    jobs_on_buildings_changed(world); /* 빈 일자리를 다른 주민으로 채움 */
}

void population_remove_departed(World *world, Villager *villager) { /* departed 처리를 제거함 */
    if (world->expansion && villager->contract_end_tick) { /* world->expansion && villager->contract_end_tick 조건에 따라 분기함 */
        ExpansionState *e = world->expansion;
        CoreCandidateView *c;
        int j; /* j 저장 공간을 선언함 */
        c = NULL;
        for (j = 0; j < e->archive_count; j++)
            if (e->archive[j].person_id == villager->personal_id) /* e->archive[j].person_id == villager->personal_id 조건에 따라 분기함 */
                c = &e->archive[j];
        if (!c) {
            if (e->archive_count == 64) { /* e->archive_count == 64 조건에 따라 분기함 */
                memmove(e->archive, e->archive + 1, 63 * sizeof(*e->archive));
                e->archive_count--; /* e->archive_count--를 1 감소시킴 */
            }
            c = &e->archive[e->archive_count++]; /* 이주 후보(c): &e->archive[e->archive_count++] 저장 */
        }
        memset(c, 0, sizeof(*c));
        c->person_id = villager->personal_id; /* c의 주민 식별자(person_id): villager의 personal 식별자(personal_id) 저장 */
        c->age = villager->age;
        c->field = 0;
        strcpy(c->name, villager->name); /* 널 문자를 포함해 문자열을 복사함 */
        c->stats[0] = villager->stats.strength;
        c->stats[1] = villager->stats.agility;
        c->stats[2] = villager->stats.vitality; /* c->stats[2]: villager->stats.vitality 저장 */
        c->stats[3] = villager->stats.dexterity;
        c->stats[4] = villager->stats.intellect;
        c->sex = villager->sex; /* c의 sex: villager의 sex 저장 */
        c->appearance = villager->appearance;
        memcpy(c->initial, villager->initial_stats, sizeof(c->initial));
        memcpy(c->xp, villager->stat_xp, sizeof(c->xp)); /* villager의 능력치 경험치(stat_xp) 내용을 c의 경험치(xp)로 복사함 */
        memcpy(c->skills, villager->skill_minutes, sizeof(c->skills));
        memcpy(c->traits, villager->traits, sizeof(c->traits));
        for (j = 1; j < 12; j++) /* j = 1부터 j < 12 동안 반복함 */
            if (c->skills[j] > c->skills[c->field])
                c->field = j;
        expansion_candidate_price(world, c); /* 이주후보 가격 처리에 expansion_candidate_price 함수를 이용함 */
    }
    if (world->expansion && !villager->contract_end_tick) {
        if (!villager->departure_approved && !expansion_departure_allowed(world, villager, 0)) { /* !villager->departure_approved && !expansion_departure_allowed(world, villager, 0) 조건에 따라 분기함 */
            vil_set_intent(villager, CORE_VS_IDLE, NULL, world->keep_x, world->keep_y + 3, 0);
            villager->low_mood_ticks = 0;
            world->expansion->dirty = 1; /* world->expansion->dirty: 1 저장 */
            return;
        }
        world->expansion->departures_today++; /* world->expansion->departures_today를 1 증가시킴 */
    }
    events_push_villager(&world->events, CORE_EVT_VILLAGER_LEFT, villager->id, 0, 0, villager->name);
    world->stats.villagers_left++; /* world->stats.villagers_left를 1 증가시킴 */
    entity_remove_villager(world, villager);
}

void population_kill(World *world, Villager *villager, int32_t cause) { /* 사망 관련 처리를 수행함 */
    Event death = {0};
    death.type = CORE_EVT_VILLAGER_DIED;
    death.as.villager.id = villager->id; /* death.as.villager.id: villager의 식별자(id) 저장 */
    death.as.villager.detail = cause;
    memcpy(death.text, villager->name, sizeof(death.text));
    death.event_tick = world->clock.tick; /* death의 사건 틱(event_tick): world->clock.tick 저장 */
    if (cause == CORE_DEATH_RAID || cause == CORE_DEATH_WILDLIFE) {
        death.cause_kind = villager->damage_kind;
        death.source_id = villager->damage_source; /* death의 원본 식별자(source_id): villager의 피해량 원본(damage_source) 저장 */
        if (death.cause_kind == 1 && death.source_id >= 1 &&
            death.source_id <= world->threat.raid.enemy_count)
            death.as.villager.value = world->threat.raid.enemies[death.source_id - 1].type + 1; /* death.as.villager.value: world->threat.raid.enemies[death.source_id - 1].type + 1 저장 */
        if (death.cause_kind == 2 && world->expansion)
            for (int i = 0; i < world->expansion->animal_count; i++)
                if (world->expansion->animals[i].id == death.source_id) /* world->expansion->animals[i].id == death.source_id 조건에 따라 분기함 */
                    death.as.villager.value = world->expansion->animals[i].kind + 1;
    }
    events_push(&world->events, &death); /* 사건목록 처리를 추가함 (events_push) */
    world->stats.villagers_died++;
    world->mourning += POP_MOURNING_PER_DEATH;
    if (world->mourning > POP_MOURNING_MAX) { /* world->mourning > POP_MOURNING_MAX 조건에 따라 분기함 */
        world->mourning = POP_MOURNING_MAX;
    }
    if (world->expansion && !villager->contract_end_tick) { /* world->expansion && !villager->contract_end_tick 조건에 따라 분기함 */
        int i;
        for (i = 0; i < world->villager_count; i++) {
            Villager *other = world->villagers[i]; /* 주민(other): 초기값으로 world->villagers[i] 이용 */
            if (other == villager || other->contract_end_tick)
                continue;
            int witness = !other->inside_building && /* witness: 초기값으로 !other->inside_building && 이용 */
                          exp_dist(other->current_x_milli / 1000, other->current_y_milli / 1000,
                                   villager->current_x_milli / 1000, villager->current_y_milli / 1000) <= 4;
            /* 같은 사망에 목격 충격과 공동체 충격을 함께 더하지 않습니다. */
            expansion_mood_event(world, other, witness ? 19 : 27, witness ? -8 : -12, villager->id,
                                 1000000000, 5); /* expansion_mood_event 호출의 후속 인자를 지정함: 1000000000, 5) */
        }
    }
    entity_remove_villager(world, villager); /* 주민 처리를 제거함 (entity_remove_villager) */
    jobs_on_buildings_changed(world);
}
