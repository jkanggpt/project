/* intents.c — 실제 이동 요청·도착 확인·차단 복구와 욕구 조회 */
#include "expansion.h"
#include "villager_ai.h"
#include "difficulty.h" /* difficulty.h의 선언을 이용함 */
#include "nature.h"
#include "population.h"
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */

static int32_t clamp100(int32_t value) { return value < 0 ? 0 : (value > 100 ? 100 : value); } /* clamp100: value < 0 ? 0 : (value > 100 ? 100 : value) 반환 */

int32_t vil_walk_speed(const World *world, const Villager *villager) { /* vil 걷기 속도 관련 처리를 수행함 */
    int32_t speed = VIL_BASE_WALK_MILLI * (90 + villager->stats.vitality * 2) / 100; /* 속도(speed): 초기값으로 VIL_BASE_WALK_MILLI * (90 + villager->stats.vitality * 2) / 100 이용 */
    if (villager->needs.hunger == 0 || villager->sick_ticks > 0) {
        speed = speed * 70 / 100; /* 굶거나 아프면 느려짐 */
    }
    if (world->expansion && villager->slow_until_tick > world->clock.tick)
        speed = speed * 80 / 100; /* 속도(speed): speed * 80 / 100 저장 */
    if (villager->workplace && villager->workplace->type == CORE_BLD_PEST_CONTROL &&
        core_expansion_outfit(world, villager->id) == 5 && !world->expansion->alarm)
        speed = speed * 120 / 100; /* 속도(speed): speed * 120 / 100 저장 */
    return speed * nature_walk_percent(world) / 100; /* 눈·폭풍 */
}

void vil_set_intent(Villager *villager, int32_t state, Building *target, int32_t x, int32_t y, /* vil_set_intent: 주민의 다음 이동·작업 의도를 설정함 */
                    int32_t flags) { /* vil_set_intent 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int same_place = villager->target == target && villager->target_x == x && villager->target_y == y;
    if (state == villager->state && same_place && flags == villager->intent_flags) {
        return; /* 바뀐 것이 없으면 rev 도 그대로 */
    }
    villager->state = state;
    villager->target = target; /* villager의 건물(target): 건물(target) 저장 */
    villager->target_x = x;
    villager->target_y = y;
    villager->intent_flags = flags; /* villager의 행동의도 표식(intent_flags): 표식(flags) 저장 */
    villager->intent_rev++;
    villager->state_ticks = 0;
    if (flags & CORE_INTENT_HOLD) { /* flags & CORE_INTENT_HOLD 조건에 따라 분기함 */
        villager->at_target = 1; /* 제자리에 있으라는 뜻이므로 이미 도착한 것 */
    } else if (!same_place) {
        villager->at_target = 0; /* villager의 at 목표(at_target): 0 저장 */
    }
}

static int walkable(const World *world, int32_t x, int32_t y) { /* walkable 함수의 처리 범위를 정의함 */
    const Grid *grid = &world->grid;
    int32_t index;
    uint8_t cost; /* 비용(cost) 저장 공간을 선언함 */
    if (!grid_in_bounds(grid, x, y)) {
        return 0; /* 0 반환 */
    }
    index = grid_index(grid, x, y);
    cost = grid->cost[index]; /* 비용(cost): grid->cost[index] 저장 */
    return cost != CORE_COST_BLOCKED && cost != CORE_COST_WALL;
}

void vil_edge_tile(const World *world, int32_t near_x, int32_t near_y, int32_t *out_x, int32_t *out_y) { /* vil edge 타일 관련 처리를 수행함 */
    const Grid *grid = &world->grid;
    int32_t best_distance = -1;
    int32_t i; /* i 저장 공간을 선언함 */
    const Building *keep = world_keep(world);
    *out_x = keep != NULL ? keep->door_x : world->keep_x;
    *out_y = keep != NULL ? keep->door_y : world->keep_y; /* 출력값 세로좌표(out_y): keep != NULL ? keep->door_y : world->keep_y 저장 */
    for (i = 0; i < grid->width * 2 + grid->height * 2; i++) {
        int32_t x;
        int32_t y; /* 세로좌표(y) 저장 공간을 선언함 */
        int32_t distance;
        if (i < grid->width) {
            x = i; /* 가로좌표(x): i 저장 */
            y = 0;
        } else if (i < grid->width * 2) {
            x = i - grid->width; /* 가로좌표(x): i - grid->width 저장 */
            y = grid->height - 1;
        } else if (i < grid->width * 2 + grid->height) {
            x = 0; /* 가로좌표(x): 0 저장 */
            y = i - grid->width * 2;
        } else {
            x = grid->width - 1; /* 가로좌표(x): grid->width - 1 저장 */
            y = i - grid->width * 2 - grid->height;
        }
        if (!walkable(world, x, y)) { /* !walkable(world, x, y) 조건에 따라 분기함 */
            continue;
        }
        distance = abs(x - near_x) + abs(y - near_y); /* 거리(distance): 정수 절댓값 저장 */
        if (best_distance < 0 || distance < best_distance) {
            best_distance = distance;
            *out_x = x; /* 출력값 가로좌표(out_x): 가로좌표(x) 저장 */
            *out_y = y; /* 출력값 세로좌표(out_y): 세로좌표(y) 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

int32_t vil_mood_terms(const World *world, const Villager *villager, int32_t terms[CORE_MOOD_TERM_COUNT]) { /* vil 기분 terms 관련 처리를 수행함 */
    int32_t total = 0;
    int32_t i; /* i 저장 공간을 선언함 */

    for (i = 0; i < CORE_MOOD_TERM_COUNT; i++) {
        terms[i] = 0; /* terms[i]: 0 저장 */
    }
    terms[CORE_MOOD_BASE] = difficulty_preset(world->difficulty)->base_mood;
    terms[CORE_MOOD_HUNGER] = (villager->needs.hunger - 50) / 4 - (villager->needs.hunger == 0 ? 10 : 0); /* terms[CORE_MOOD_HUNGER]: (villager->needs.hunger - 50) / 4 - (villager->needs.hunger == 0 ? 10 : 0) 저장 */
    terms[CORE_MOOD_REST] = (villager->needs.rest - 50) / 5;
    terms[CORE_MOOD_SAFETY] = (villager->needs.safety - 50) / 5;
    terms[CORE_MOOD_HOUSING] = villager->home != NULL ? 5 : -12; /* terms[CORE_MOOD_HOUSING]: villager->home != NULL ? 5 : -12 저장 */
    for (i = 0; i < 2; i++) {
        int32_t trait = villager->traits[i];
        if (trait >= 0 && trait < world->defs.trait_count) { /* trait >= 0 && trait < world->defs.trait_count 조건에 따라 분기함 */
            terms[CORE_MOOD_TRAITS] += world->defs.traits[trait].mood; /* terms[CORE_MOOD_TRAITS]: world->defs.traits[trait].mood 더함 */
        }
    }
    if (villager->workplace != NULL) { /* villager->workplace != NULL 조건에 따라 분기함 */
        terms[CORE_MOOD_WAGES] = (villager->flags & CORE_VF_UNPAID) ? -15 : 5;
    }
    terms[CORE_MOOD_MOURNING] = -world->mourning; /* terms[CORE_MOOD_MOURNING]: -world->mourning 저장 */
    if (villager->home != NULL && (villager->home->flags & CORE_BF_COLD)) {
        terms[CORE_MOOD_COLD] = -15; /* 난방을 못 한 집 */
    } else if (villager->home == NULL && clock_season(&world->clock) == CORE_SEASON_WINTER) {
        terms[CORE_MOOD_COLD] = -10; /* 겨울에 한데서 잠 */
    }
    if (villager->sick_ticks > 0) {
        terms[CORE_MOOD_SICKNESS] = -10; /* terms[CORE_MOOD_SICKNESS]: -10 저장 */
    }
    for (i = 0; i < CORE_MOOD_TERM_COUNT; i++) {
        total += terms[i]; /* 합계(total): terms[i] 더함 */
    }
    return clamp100(total); /* clamp100 반환값 반환 */
}

static void fall_back(World *world, Villager *villager) { /* fall_back 함수의 처리 범위를 정의함 */
    int32_t day = clock_day(&world->clock); /* 일자(day): 초기값으로 clock_day 반환값 이용 */
    if (villager->state == CORE_VS_LEAVING) {
        population_remove_departed(world, villager);
        return; /* 현재 함수 처리를 끝냄 */
    }
    villager->hold_ticks = VIL_HOLD_TICKS;
    vil_set_intent(villager, CORE_VS_IDLE, NULL, villager->loc_x, villager->loc_y, CORE_INTENT_HOLD); /* 주민의 다음 이동·작업 의도를 설정함 */
    if (villager->blocked_day != day) {
        villager->blocked_day = day;
        events_push_villager(&world->events, CORE_EVT_PATH_BLOCKED, villager->id, 0, 0, villager->name); /* 사건목록 push 주민 처리에 events_push_villager 함수를 이용함 */
    }
}

int vil_arrived(World *world, Villager *villager, int32_t intent_rev) { /* vil_arrived 함수의 처리 범위를 정의함 */
    if (intent_rev != villager->intent_rev) {
        return CORE_IGNORED; /* 걷는 사이에 의도가 바뀜: 오래된 보고 */
    }
    villager->at_target = 1;
    villager->loc_x = villager->target_x; /* villager의 loc 가로좌표(loc_x): villager의 목표가로좌표(target_x) 저장 */
    villager->loc_y = villager->target_y;
    villager->intent_flags &= ~CORE_INTENT_SPAWN_EDGE;
    if (world->expansion && villager->incoming && villager->target == world_keep(world)) /* world->expansion && villager->incoming && villager->target == world_keep(worl… 조건으로 합류 대기·이탈 여부를 구분함 */
        expansion_arrival_join(world, villager);
    if (world->expansion && villager->target && villager->state != CORE_VS_GUARD_POST &&
        !(expansion_spec(villager->target->type)->flags & CORE_EXP_OUTDOOR)) /* if의 조건식에 !(expansion_spec(villager->target->type)->flags & CORE_EXP_OUTDOOR)) 항목을 결합함 */
        villager->inside_building = villager->target->id;
    switch (villager->state) {
    case CORE_VS_LEAVING: /* CORE_VS_LEAVING인 경우를 처리함 */
        if (world->expansion && !villager->departure_approved &&
            villager->contract_end_tick > world->clock.tick)
            villager->intent_flags |= CORE_INTENT_HOLD; /* villager의 행동의도 표식(intent_flags): 코어 행동의도 hold(CORE_INTENT_HOLD) 비트 표식을 합침 */
        else
            population_remove_departed(world, villager);
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    default:
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

int vil_unreachable(World *world, Villager *villager, int32_t intent_rev) { /* vil_unreachable 함수의 처리 범위를 정의함 */
    if (intent_rev != villager->intent_rev) { /* intent_rev != villager->intent_rev 조건에 따라 분기함 */
        return CORE_IGNORED;
    }
    if (world->expansion) { /* world->expansion 조건에 따라 분기함 */
        villager->hub_revision = -1;
        villager->hub_id = 0; /* villager의 hub 식별자(hub_id): 0 저장 */
    }
    if (world->expansion && villager->state == CORE_VS_LEAVING) {
        int x, y; /* 가로좌표(x)·세로좌표(y) 저장 공간을 선언함 */
        if (expansion_person_exit(world, villager, &x, &y))
            vil_set_intent(villager, CORE_VS_LEAVING, NULL, x, y, 0);
        villager->at_target = 0; /* villager의 at 목표(at_target): 0 저장 */
        villager->intent_rev++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (world->expansion && villager->mission == CORE_MISSION_RETURN && villager->workplace) {
        Building *b = villager->workplace; /* 건물(b): 초기값으로 villager의 일터(workplace) 이용 */
        if (b->type == CORE_BLD_HUNTER_CAMP || b->type == CORE_BLD_HUNTING_LODGE) {
            if (villager->hunt_retreat_reason != 3)
                expansion_notice(world, 165, villager->id, b->id, u8"수렵시설 접근 불가 · 비상 대피"); /* 확장 규칙의 알림을 등록함 */
            villager->hunt_retreat_reason = 3;
            int x, y;
            b = expansion_refuge(world, villager, &x, &y); /* 건물(b): expansion_refuge 반환값 저장 */
            vil_set_intent(villager, CORE_VS_GUARD_POST, b, b ? b->door_x : x, b ? b->door_y : y, 0);
        } else
            vil_set_intent(villager, CORE_VS_GUARD_POST, b, b->door_x, b->door_y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
        villager->intent_rev++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    fall_back(world, villager);
    return CORE_OK; /* 성공 코드를 반환함 */
}
