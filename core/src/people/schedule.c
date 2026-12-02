/* schedule — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_duty(World *w, Villager *v, Building *b) { /* expansion_duty 함수의 처리 범위를 정의함 */
    CoreWorkSchedule schedule;
    expansion_schedule(w, v, &schedule); /* 시설·주야간 근무조의 현재 일정을 계산함 */
    if (!schedule.on_duty)
        return 0;
    if (!v->mission && (v->target != b || !v->at_target)) /* !v->mission && (v->target != b || !v->at_target) 조건에 따라 분기함 */
        return 0;
    if (v->duty_day != exp_day(w)) {
        v->duty_day = exp_day(w); /* v의 duty 일(duty_day): 현재 일자 저장 */
        v->duty_minutes = 0;
    }
    v->duty_minutes += 10; /* v의 duty 게임분(duty_minutes): 10 더함 */
    if (v->duty_minutes >= (expansion_tower(b->type) ? 720 : 550))
        expansion_mood_event(w, v, 8, expansion_tower(b->type) ? -2 : -1, 0, 144, 1);
    if (expansion_tower(b->type)) /* expansion_tower(b->type) 조건에 따라 분기함 */
        return 0;
    int hunting = b->type == CORE_BLD_HUNTER_CAMP || b->type == CORE_BLD_HUNTING_LODGE;
    if (!hunting && !expansion_military(b->type)) /* !hunting && !expansion_military(b->type) 조건에 따라 분기함 */
        return 0;
    if (!v->mission && (v->target != b || !v->at_target))
        return 0; /* 0 반환 */
    if (v->health <= 35 || (v->mission == CORE_MISSION_RETURN && v->health < 70)) {
        v->mission = CORE_MISSION_RETURN;
        vil_set_intent(v, CORE_VS_GUARD_POST, b, b->door_x, b->door_y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
        if (v->at_target) {
            v->inside_building = b->id;
            v->health = exp_clamp(v->health + 1, 0, 100); /* v의 건강도(health): v->health + 1의 0~100 범위 제한값 저장 */
        }
        return 1; /* 1 반환 */
    }
    v->inside_building = 0;
    if (w->expansion->alarm && !hunting) { /* w->expansion->alarm && !hunting 조건에 따라 분기함 */
        v->mission = CORE_MISSION_COMBAT;
        return 0; /* 0 반환 */
    }
    int sight = 4;
    int radius = hunting                        ? exp_clamp(expansion_spec(b->type)->radius - sight, 0, 15) /* 반경(radius): 초기값으로 hunting ? exp_clamp(expansion_spec(b->type)->radius - sight, 0, 15) 이용 */
                 : b->type == CORE_BLD_GARRISON ? 4
                                                : 3;
    if (w->clock.tick >= v->mission_next_tick || !v->mission) { /* w->clock.tick >= v->mission_next_tick || !v->mission 조건에 따라 분기함 */
        int x = b->door_x, y = b->door_y;
        for (int attempt = 0; attempt < 40; attempt++) {
            uint32_t n = expansion_map_hash(v->id, v->mission_waypoint++, exp_day(w)); /* n: 초기값으로 expansion_map_hash 반환값 이용 */
            int xx = b->x + b->w / 2 + (int)(n % (unsigned)(radius * 2 + 1)) - radius;
            int yy = b->y + b->h / 2 + (int)((n >> 8) % (unsigned)(radius * 2 + 1)) - radius;
            if (grid_in_bounds(&w->grid, xx, yy) && expansion_center_distance(b, xx, yy) <= radius && /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                w->grid.cost[grid_index(&w->grid, xx, yy)] &&
                w->grid.block[grid_index(&w->grid, xx, yy)] != GRID_BLOCK_WALL) {
                x = xx; /* 가로좌표(x): 비교가로좌표(xx) 저장 */
                y = yy;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        }
        v->mission = hunting ? CORE_MISSION_SCOUT : CORE_MISSION_PATROL; /* v의 mission: hunting ? CORE_MISSION_SCOUT : CORE_MISSION_PATROL 저장 */
        vil_set_intent(v, CORE_VS_GUARD_POST, NULL, x, y, 0);
        v->mission_next_tick = w->clock.tick + 12; /* v의 mission 다음값 틱(mission_next_tick): w->clock.tick + 12 저장 */
    }
    return 1; /* 1 반환 */
}

int expansion_leisure(World *w, Villager *v) { /* expansion_leisure 함수의 처리 범위를 정의함 */
    int minute = exp_minute(w), day = exp_day(w); /* 게임분(minute): 초기값으로 하루 안의 게임분 이용 */
    if (minute < 420 || minute >= 1320 || v->needs.hunger < 40 || v->needs.rest < 30 || w->expansion->alarm)
        return 0;
    if (v->leisure_building) { /* v->leisure_building 조건에 따라 분기함 */
        Building *b = entity_find_building(w, v->leisure_building);
        if (!b || b->state != CORE_BSTATE_ACTIVE || !expansion_working_count(w, b) ||
            !expansion_qualified_present(w, b) || v->target != b) { /* if의 조건식에 !expansion_qualified_present(w, b) || v->target != b) { 항목을 결합함 */
            v->leisure_building = 0;
            v->leisure_elapsed = 0;
            v->mission_next_tick = w->clock.tick + 12; /* v의 mission 다음값 틱(mission_next_tick): w->clock.tick + 12 저장 */
            return 0;
        }
        if (v->at_target) { /* v->at_target 조건에 따라 분기함 */
            v->inside_building = b->id;
            v->leisure_elapsed += 10;
            if (v->leisure_elapsed >= v->leisure_duration && b->service_credit_milli >= 1000) { /* v->leisure_elapsed >= v->leisure_duration && b->service_credit_milli >= 1000 조건에 따라 분기함 */
                expansion_leisure_reward(w, v, b, day);
                if (b->type == CORE_BLD_SCHOOL || b->type == CORE_BLD_LIBRARY ||
                    b->type == CORE_BLD_ACADEMY) { /* if의 조건식에 b->type == CORE_BLD_ACADEMY) { 항목을 결합함 */
                    v->education_day = day;
                    expansion_mood_event(w, v, 10, 2, b->id, 144, 1);
                } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                    v->leisure_day = day;
                v->leisure_building = 0;
                v->leisure_elapsed = 0; /* v의 leisure 경과량(leisure_elapsed): 0 저장 */
                v->mission_next_tick = w->clock.tick + 12;
                return 0; /* 0 반환 */
            }
        }
        return 1; /* 1 반환 */
    }
    if (v->mission == CORE_MISSION_WALK) {
        int x = v->current_x_milli / 1000, y = v->current_y_milli / 1000; /* 가로좌표(x): 초기값으로 v->current_x_milli / 1000, y = v->current_y_milli / 1000 이용 */
        int p = grid_index(&w->grid, x, y), origin = grid_index(&w->grid, v->walk_origin_x, v->walk_origin_y);
        if (!w->expansion->protected_cells[p] || !w->expansion->protected_cells[origin]) {
            v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
            return 0;
        }
        if (!v->at_target) /* v의 at 목표(at_target) 값이 비어 있는지 확인함 */
            return 1;
        if (x != v->walk_origin_x || y != v->walk_origin_y) {
            vil_set_intent(v, CORE_VS_IDLE, NULL, v->walk_origin_x, v->walk_origin_y, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
            return 1;
        }
        if (w->clock.tick >= v->mission_next_tick) { /* w->clock.tick >= v->mission_next_tick 조건에 따라 분기함 */
            v->mission = CORE_MISSION_NONE;
            if (v->walk_reward_day != day) {
                expansion_mood_event(w, v, 9, 1, 0, 144, 1); /* 주민에게 기간이 있는 기분 변화를 적용함 */
                v->walk_reward_day = day;
            }
            v->mission_next_tick = w->clock.tick + 12; /* v의 mission 다음값 틱(mission_next_tick): w->clock.tick + 12 저장 */
            return 0;
        }
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
        int start = rng_range(&w->rng, 0, 3);
        for (int k = 0; k < 4; k++) {
            int xx = x + dx[(start + k) % 4], yy = y + dy[(start + k) % 4]; /* 비교가로좌표(xx): 초기값으로 x + dx[(start + k) % 4], yy = y + dy[(start + k) % 4] 이용 */
            if (!grid_in_bounds(&w->grid, xx, yy))
                continue;
            int q = grid_index(&w->grid, xx, yy); /* q: 초기값으로 격자 인덱스 이용 */
            if (w->expansion->protected_cells[q] && w->expansion->tiles[q].explored && w->grid.cost[q] &&
                !w->grid.block[q]) {
                vil_set_intent(v, CORE_VS_IDLE, NULL, xx, yy, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
                return 1; /* 1 반환 */
            }
        }
        v->mission = CORE_MISSION_NONE; /* v의 mission: 코어 mission none(CORE_MISSION_NONE) 저장 */
        return 0;
    }
    if (w->clock.tick < v->mission_next_tick) /* w->clock.tick < v->mission_next_tick 조건에 따라 분기함 */
        return 0;
    v->mission_next_tick = w->clock.tick + 12;
    int weight_sum = 20, choice = -1; /* 가중치 합계(weight_sum): 초기값으로 20, choice = -1 이용 */
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        int education = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            b->type == CORE_BLD_SCHOOL || b->type == CORE_BLD_LIBRARY || b->type == CORE_BLD_ACADEMY;
        if (b->type == CORE_BLD_ART_MUSEUM &&
            !((minute >= 540 && minute < 720) || (minute >= 1080 && minute < 1320))) /* if의 조건식에 !((minute >= 540 && minute < 720) || (minute >= 1080 && minute < 1320))) 항목을 결합함 */
            continue;
        if (!expansion_service_shift(b->type) || b->state != CORE_BSTATE_ACTIVE ||
            !expansion_working_count(w, b) || !expansion_qualified_present(w, b) || /* if의 조건식에 !expansion_working_count(w, b) || !expansion_qualified_present(w, b) || 항목을 결합함 */
            b->service_credit_milli < 1000)
            continue;
        if (education ? v->education_day == day : v->leisure_day == day) /* education ? v->education_day == day : v->leisure_day == day 조건에 따라 분기함 */
            continue;
        int index = b->type == CORE_BLD_TAVERN      ? 0
                    : b->type == CORE_BLD_BATHHOUSE ? 1 /* if의 조건식에 : b->type == CORE_BLD_BATHHOUSE ? 1 항목을 결합함 */
                    : b->type == CORE_BLD_CHURCH    ? 3
                                                    : 2;
        if (!education && day < v->leisure_days[index]) /* !education && day < v->leisure_days[index] 조건에 따라 분기함 */
            continue;
        int guests = 0;
        for (int j = 0; j < w->villager_count; j++) /* int j = 0부터 j < w->villager_count 동안 반복함 */
            guests += w->villagers[j]->leisure_building == b->id;
        if (guests >= expansion_service_base(b, expansion_working_count(w, b)))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int distance = exp_dist(v->current_x_milli / 1000, v->current_y_milli / 1000, b->door_x, b->door_y);
        int weight = exp_clamp(70 - v->mood / 5 - distance * 2 - guests * 5, 1, 120);
        if (v->needs.rest < 60) /* v->needs.rest < 60 조건에 따라 분기함 */
            weight /= 2;
        weight_sum += weight;
        if (rng_range(&w->rng, 1, weight_sum) <= weight) /* rng_range(&w->rng, 1, weight_sum) <= weight 조건에 따라 분기함 */
            choice = i;
    }
    if (choice >= 0) { /* choice >= 0 조건에 따라 분기함 */
        Building *b = w->buildings[choice];
        v->leisure_building = b->id;
        v->leisure_elapsed = 0; /* v의 leisure 경과량(leisure_elapsed): 0 저장 */
        v->leisure_duration = b->type == CORE_BLD_TAVERN       ? 60
                              : b->type == CORE_BLD_BATHHOUSE  ? 80
                              : b->type == CORE_BLD_CHURCH     ? 70 /* v->leisure_duration의 초기값·계산식을 이어 구성함 */
                              : b->type == CORE_BLD_ART_MUSEUM ? 30
                              : b->type == CORE_BLD_ACADEMY    ? 110
                                                               : 100; /* v->leisure_duration의 초기값·계산식을 이어 구성함 */
        vil_set_intent(v, CORE_VS_IDLE, b, b->door_x, b->door_y, 0);
        return 1; /* 1 반환 */
    }
    /* 단일 인접 칸의 경로이므로 보호구역 바깥을 가로지르는 산책이 없습니다. */
    if (minute < 1140 && expansion_person_protected(w, v) && rng_range(&w->rng, 0, 3) == 0) {
        int x = v->current_x_milli / 1000, y = v->current_y_milli / 1000;
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
        int start = rng_range(&w->rng, 0, 3);
        for (int k = 0; k < 4; k++) {
            int xx = x + dx[(start + k) % 4], yy = y + dy[(start + k) % 4]; /* 비교가로좌표(xx): 초기값으로 x + dx[(start + k) % 4], yy = y + dy[(start + k) % 4] 이용 */
            if (!grid_in_bounds(&w->grid, xx, yy))
                continue;
            int p = grid_index(&w->grid, xx, yy); /* p: 초기값으로 격자 인덱스 이용 */
            if (w->expansion->protected_cells[p] && w->expansion->tiles[p].explored && w->grid.cost[p] &&
                !w->grid.block[p]) {
                v->walk_origin_x = x; /* v의 걷기 원점 가로좌표(walk_origin_x): 가로좌표(x) 저장 */
                v->walk_origin_y = y;
                v->mission = CORE_MISSION_WALK;
                vil_set_intent(v, CORE_VS_IDLE, NULL, xx, yy, 0); /* 주민의 다음 이동·작업 의도를 설정함 */
                v->mission_next_tick = w->clock.tick + rng_range(&w->rng, 2, 6);
                return 1; /* 1 반환 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return 0;
}

int expansion_schedule(const World *w, const Villager *v, CoreWorkSchedule *out) { /* expansion_schedule: 시설·주야간 근무조의 현재 일정을 계산함 */
    *out = (CoreWorkSchedule){480, 1020, 0, 0, 1320, 360, 0, 0};
    const Building *b = v->workplace;
    if (!b || b->state != CORE_BSTATE_ACTIVE) /* !b || b->state != CORE_BSTATE_ACTIVE 조건으로 완공·가동 상태를 구분함 */
        return 0;
    int type = b->type, field = expansion_spec(type)->field, minute = exp_minute(w);
    if (field == 0 || field == 1 || field == 5) { /* field == 0 || field == 1 || field == 5 조건에 따라 분기함 */
        out->start = 420;
        out->end = 960; /* out의 끝점(end): 960 저장 */
    }
    if (field == 3 || type == CORE_BLD_RANCH || type == CORE_BLD_PASTURE) {
        out->start = 360; /* out의 시작점(start): 360 저장 */
        out->end = 900;
    }
    if (field == 6 || field == 8) { /* field == 6 || field == 8 조건에 따라 분기함 */
        out->start = 540;
        out->end = 1080; /* out의 끝점(end): 1080 저장 */
    }
    if (expansion_service_shift(type)) {
        if (b->worker_count == 1) { /* b->worker_count == 1 조건에 따라 분기함 */
            out->start = 420;
            out->end = 660;
            out->second_start = 1020; /* out의 second 시작(second_start): 1020 저장 */
            out->second_end = 1320;
        } else {
            int slot = 0; /* 슬롯(slot): 초기값으로 0 이용 */
            for (int i = 0; i < b->worker_count; i++)
                if (b->workers[i] == v)
                    slot = i; /* 슬롯(slot): i 저장 */
            out->start = (slot & 1) ? 780 : 420;
            out->end = (slot & 1) ? 1320 : 960; /* out의 끝점(end): (slot & 1) ? 1320 : 960 저장 */
        }
    }
    if (type == CORE_BLD_ART_MUSEUM) { /* type == CORE_BLD_ART_MUSEUM 조건에 따라 분기함 */
        out->start = 540;
        out->end = 720;
        out->second_start = 1080; /* out의 second 시작(second_start): 1080 저장 */
        out->second_end = 1320;
    }
    if (type == CORE_BLD_OBSERVATORY) { /* type == CORE_BLD_OBSERVATORY 조건에 따라 분기함 */
        out->start = 480;
        out->end = 1020;
        out->second_start = 1140; /* out의 second 시작(second_start): 1140 저장 */
        out->second_end = 1320;
    }
    if (expansion_military(type)) { /* expansion_military(type) 조건에 따라 분기함 */
        out->start = 480;
        out->end = 1080; /* out의 끝점(end): 1080 저장 */
    }
    if (expansion_tower(type)) {
        out->shift = v->shift_kind; /* out의 shift: v의 shift 종류(shift_kind) 저장 */
        out->start = out->shift ? 1080 : 360;
        out->end = out->shift ? 360 : 1080;
        out->sleep_start = out->shift ? 480 : 1320; /* out의 수면 시작(sleep_start): out->shift ? 480 : 1320 저장 */
        out->sleep_end = out->shift ? 960 : 360;
    }
    out->on_duty = out->start < out->end ? minute >= out->start && minute < out->end /* out의 on_duty: out->start < out->end ? minute >= out->start && minute < out->end 저장 */
                                         : minute >= out->start || minute < out->end;
    out->on_duty |= out->second_end && minute >= out->second_start && minute < out->second_end;
    if (expansion_military(type) && w->expansion->alarm) /* expansion_military(type) && w->expansion->alarm 조건에 따라 분기함 */
        out->on_duty = 1;
    if (expansion_tower(type)) {
        if (b->combat_guard_id && b->combat_until_tick > w->clock.tick) /* b->combat_guard_id && b->combat_until_tick > w->clock.tick 조건에 따라 분기함 */
            out->on_duty = b->combat_guard_id == v->id;
        else if (w->expansion->alarm && b->worker_count == 1)
            out->on_duty = 1; /* out의 on_duty: 1 저장 */
    }
    return out->on_duty; /* out의 on_duty 반환 */
}

CORE_API int32_t core_expansion_schedule(const CoreWorld *w, int32_t id, CoreWorkSchedule *out) { /* 일정 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    const Villager *v = entity_find_villager(w, id);
    if (!w->expansion || !v) /* !w->expansion || !v 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    expansion_schedule(w, v, out);
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_set_shift(CoreWorld *w, int32_t id, int32_t shift) { /* shift 처리를 설정함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    Villager *v = entity_find_villager(w, id);
    if (!w->expansion || !v || !v->workplace || !expansion_tower(v->workplace->type) || shift < 0 || /* !w->expansion || !v || !v->workplace || !expansion_tower(v->workplace->type) || shift < 0 || 조건에 따라 분기함 */
        shift > 1)
        return CORE_ERR_INVALID_ARG;
    if (v->shift_kind == shift) /* v->shift_kind == shift 조건에 따라 분기함 */
        return CORE_OK;
    if (v->shift_changed_day == exp_day(w))
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    Building *b = v->workplace;
    if (b->combat_guard_id && b->combat_until_tick > w->clock.tick)
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    for (int i = 0; i < b->worker_count; i++)
        if (b->workers[i] != v && b->workers[i]->shift_kind == shift) {
            Villager *other = b->workers[i]; /* 주민(other): 초기값으로 b->workers[i] 이용 */
            if (other->shift_changed_day == exp_day(w))
                return CORE_ERR_REJECTED;
            other->shift_kind = v->shift_kind; /* other의 shift 종류(shift_kind): v의 shift 종류(shift_kind) 저장 */
            other->shift_changed_day = exp_day(w);
            other->shift_adapt_days = 0;
            other->shift_sleep_day = 0; /* other의 shift 수면 일(shift_sleep_day): 0 저장 */
        }
    v->shift_kind = shift;
    v->shift_changed_day = exp_day(w); /* v의 shift 변경여부 일(shift_changed_day): 현재 일자 저장 */
    v->shift_adapt_days = 0;
    v->shift_sleep_day = 0;
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_assign_shift(CoreWorld *w, int32_t id, int32_t building_id, int32_t shift) { /* shift 처리를 배정함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    Villager *v = entity_find_villager(w, id);
    Building *b = entity_find_building(w, building_id); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    if (!w->expansion || !v || !b)
        return CORE_ERR_NOT_FOUND;
    if (!expansion_tower(b->type) || shift < 0 || shift > 1) /* !expansion_tower(b->type) || shift < 0 || shift > 1 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if (v->workplace == b)
        return core_expansion_set_shift(w, id, shift); /* core_expansion_set_shift 반환값 반환 */
    for (int i = 0; i < b->worker_count; i++)
        if (b->workers[i]->shift_kind == shift)
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    int rc = core_assign_worker(w, id, building_id);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    v->shift_kind = shift;
    v->shift_changed_day = exp_day(w);
    v->shift_adapt_days = 0; /* v의 shift adapt 일수(shift_adapt_days): 0 저장 */
    v->shift_sleep_day = 0;
    return CORE_OK; /* 성공 코드를 반환함 */
}

void expansion_mood_event(World *w, Villager *v, int kind, int amount, int source, int cooldown, int cap) { /* expansion_mood_event: 주민에게 기간이 있는 기분 변화를 적용함 */
    if (kind < 0 || kind >= 32 || !amount) /* kind < 0 || kind >= 32 || !amount 조건에 따라 분기함 */
        return;
    if (v->mood_day != exp_day(w)) {
        memset(v->mood_counts, 0, sizeof(v->mood_counts)); /* v의 기분 counts(mood_counts) 메모리를 0으로 채움 */
        v->mood_day = exp_day(w);
    }
    if (kind == 17 && v->mood_ticks[kind] && w->clock.tick + 1 - v->mood_ticks[kind] < cooldown) /* kind == 17 && v->mood_ticks[kind] && w->clock.tick + 1 - v->mood_ticks[kind] < cooldown 조건에 따라 분기함 */
        return;
    if (source) {
        for (int i = 0; i < 32; i++) /* int i = 0부터 i < 32 동안 반복함 */
            if (v->mood_recent[i][0] == kind + 1 && v->mood_recent[i][1] == source &&
                w->clock.tick + 1 - v->mood_recent[i][2] < cooldown)
                return; /* 현재 함수 처리를 끝냄 */
    } else if (v->mood_ticks[kind] && w->clock.tick + 1 - v->mood_ticks[kind] < cooldown)
        return;
    if (cap > 0 && v->mood_counts[kind] >= cap) /* cap > 0 && v->mood_counts[kind] >= cap 조건에 따라 분기함 */
        return;
    v->mood = exp_clamp(v->mood + amount, -200, 200);
    v->mood_ticks[kind] = w->clock.tick + 1; /* v->mood_ticks[kind]: w->clock.tick + 1 저장 */
    v->mood_counts[kind]++;
    if (source) {
        int fixed = kind == 15 ? 0 : kind == 24 ? 1 : kind == 26 ? 2 : -1; /* fixed: 초기값으로 kind == 15 ? 0 : kind == 24 ? 1 : kind == 26 ? 2 : -1 이용 */
        int i = fixed >= 0 ? fixed : 3 + v->mood_recent_cursor % 29;
        if (fixed < 0) {
            v->mood_recent_cursor = (v->mood_recent_cursor + 1) % 29; /* v의 기분 recent 커서(mood_recent_cursor): (v->mood_recent_cursor + 1) % 29 저장 */
        }
        v->mood_recent[i][0] = kind + 1;
        v->mood_recent[i][1] = source; /* v->mood_recent[i][1]: 원본(source) 저장 */
        v->mood_recent[i][2] = w->clock.tick + 1;
    }
    v->mood_cause = 32 + kind; /* v의 기분 cause(mood_cause): 32 + kind 저장 */
    v->mood_event_tick = w->clock.tick;
    v->mood_event_amount = amount;
    v->mood_event_source = source; /* v의 기분 사건 원본(mood_event_source): 원본(source) 저장 */
    v->mood_source_kind = 0;
    v->mood_source_type = 0;
    if (kind == 17 || kind == 18) /* kind == 17 || kind == 18 조건에 따라 분기함 */
        v->mood_source_kind = v->damage_kind;
    else if (kind == 13)
        v->mood_source_kind = 2; /* v의 기분 원본 종류(mood_source_kind): 2 저장 */
    else if (kind == 7 || kind == 10 || kind == 14 || kind == 21)
        v->mood_source_kind = 3;
    else if (kind == 19 || kind == 27) /* 앞 조건이 아니면 kind == 19 || kind == 27 조건에 따라 분기함 */
        v->mood_source_kind = 4;
    else if (kind == 15 || kind == 20 || kind == 24 || kind == 26)
        v->mood_source_kind = 5; /* v의 기분 원본 종류(mood_source_kind): 5 저장 */
    if (v->mood_source_kind == 1 && source >= 1 && source <= w->threat.raid.enemy_count)
        v->mood_source_type = w->threat.raid.enemies[source - 1].type + 1;
    if (v->mood_source_kind == 2) /* v->mood_source_kind == 2 조건에 따라 분기함 */
        for (int j = 0; j < w->expansion->animal_count; j++)
            if (w->expansion->animals[j].id == source)
                v->mood_source_type = w->expansion->animals[j].kind + 1; /* v의 기분 원본 종류(mood_source_type): w->expansion->animals[j].kind + 1 저장 */
}

void expansion_people_needs_tick(World *w, Villager *v) { /* 주민들 욕구 처리를 틱 처리를 수행함 */
    int minute = exp_minute(w), h = v->needs.hunger, t = v->water; /* 게임분(minute): 초기값으로 exp_minute(w), h = v->needs.hunger, t = v->water 이용 */
    int asleep = v->state == CORE_VS_SLEEP && v->at_target;
    if (minute % 60 == 0) {
        if (!asleep) { /* asleep 중 0 또는 널인 값이 있는지 확인함 */
            if (t < 40)
                expansion_mood_event(w, v, 3, -1, 0, 12, 6);
            if (h < 20) /* h < 20 조건에 따라 분기함 */
                expansion_mood_event(w, v, 5, -2, 0, 6, 24);
            else if (h < 40)
                expansion_mood_event(w, v, 5, -1, 0, 6, 24); /* 주민에게 기간이 있는 기분 변화를 적용함 */
            else if (h < 70)
                expansion_mood_event(w, v, 5, -1, 0, 12, 6);
            if (v->needs.rest < 30) /* v->needs.rest < 30 조건에 따라 분기함 */
                expansion_mood_event(w, v, 12, -1, 0, 12, 4);
        }
        if (expansion_person_protected(w, v)) /* expansion_person_protected(w, v) 조건에 따라 분기함 */
            expansion_mood_event(w, v, 11, 1, 0, 144, 1);
        if (asleep && v->needs.rest >= 90)
            expansion_mood_event(w, v, 6, 2, 0, 144, 1); /* 주민에게 기간이 있는 기분 변화를 적용함 */
    }
    if (!asleep && t < 40 && !v->thirst_stage)
        expansion_mood_event(w, v, 2, -2, 0, 12, 1); /* 주민에게 기간이 있는 기분 변화를 적용함 */
    if (!asleep && h < 70 && !v->hunger_stage)
        expansion_mood_event(w, v, 4, -1, 0, 12, 1);
    v->thirst_stage = t < 40; /* v의 갈증 stage(thirst_stage): t < 40 저장 */
    v->hunger_stage = h < 70;
    if (w->threat.raid.id && w->threat.raid.first_discovered) {
        expansion_mood_event(w, v, 15, -3, w->threat.raid.id, 1000000000, 0); /* 주민에게 기간이 있는 기분 변화를 적용함 */
        if (asleep)
            expansion_mood_event(w, v, 26, -2, w->threat.raid.id, 1000000000, 0); /* 주민에게 기간이 있는 기분 변화를 적용함 */
    }
    if (asleep || v->inside_building)
        return; /* 현재 함수 처리를 끝냄 */
    int x = v->current_x_milli / 1000, y = v->current_y_milli / 1000;
    Raid *raid = &w->threat.raid;
    if (raid->id) { /* raid->id 조건에 따라 분기함 */
        for (int i = 0; i < raid->enemy_count; i++) {
            const Enemy *enemy = &raid->enemies[i];
            const CoreEnemyRuntime *r = &enemy->runtime; /* r: 초기값으로 &enemy의 실행정보(runtime) 이용 */
            if (enemy->state != CORE_ENEMY_ALIVE || r->valid != 1)
                continue;
            int distance = exp_dist(x, y, r->x_milli / 1000, r->y_milli / 1000); /* 거리(distance): 초기값으로 맨해튼 거리 이용 */
            if (distance <= 4)
                expansion_mood_event(w, v, 24, -5, raid->id, 1000000000, 0);
            if (distance <= 1 && grid_in_bounds(&w->grid, r->x_milli / 1000, r->y_milli / 1000) && /* distance <= 1 && grid_in_bounds(&w->grid, r->x_milli / 1000, r->y_milli / 1000) && 조건에 따라 분기함 */
                w->grid.cost[grid_index(&w->grid, r->x_milli / 1000, r->y_milli / 1000)])
                expansion_mood_event(w, v, 16, -4, enemy->id, 18, 4); /* 주민에게 기간이 있는 기분 변화를 적용함 */
        }
    }
    if (!expansion_person_protected(w, v)) /* !expansion_person_protected(w, v) 조건에 따라 분기함 */
        for (int i = 0; i < w->expansion->animal_count; i++) {
            const CoreAnimalView *animal = &w->expansion->animals[i];
            if (!animal->alive || animal->owner || EXP_ANIMALS[animal->kind].behavior != 2) /* !animal->alive || animal->owner || EXP_ANIMALS[animal->kind].behavior != 2 조건에 따라 분기함 */
                continue;
            int distance = exp_dist(x, y, animal->x_milli / 1000, animal->y_milli / 1000);
            if (distance <= 4) /* distance <= 4 조건에 따라 분기함 */
                expansion_mood_event(w, v, 13, -2, animal->id, 18, 4);
            if (distance <= 1 && grid_in_bounds(&w->grid, animal->x_milli / 1000, animal->y_milli / 1000) &&
                w->grid.cost[grid_index(&w->grid, animal->x_milli / 1000, animal->y_milli / 1000)]) /* if의 조건식에 w->grid.cost[grid_index(&w->grid, animal->x_milli / 1000, animal->y_milli … 항목을 결합함 */
                expansion_mood_event(w, v, 16, -4, animal->id, 18, 4); /* 주민에게 기간이 있는 기분 변화를 적용함 */
        }
}
