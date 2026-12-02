/*
 * test_town.c — 마을 테스트 공통 도우미 (주민 도착 흉내, 빨리 짓기, 빈터 만들기, 자원 채우기)
 */
#include <stdio.h>

#include "test_town.h"

#include "placement.h" /* placement.h의 선언을 이용함 */

/* 주민이 목표로 바로 걸어간 것으로 치고 도착을 보고합니다 (C 그래픽 프런트엔드 대신) */
void test_arrive_all(CoreWorld *world) { /* test_arrive_all의 회귀 검증 절차를 정의함 */
    int32_t i;
    for (i = world->villager_count - 1; i >= 0; i--) { /* i = world->villager_count - 1부터 i >= 0 동안 반복함 */
        Villager *v = world->villagers[i];
        if (!v->at_target && !(v->intent_flags & CORE_INTENT_HOLD)) {
            (void)core_villager_arrived(world, v->id, v->intent_rev); /* 실제 도착한 주민의 이동·실내 상태를 코어에 반영함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

/* ticks 만큼 진행하며 매 틱 모두 도착시킵니다 */
int test_run(CoreWorld *world, int32_t ticks) { /* test_run의 회귀 검증 절차를 정의함 */
    int32_t i;
    for (i = 0; i < ticks; i++) { /* i = 0부터 i < ticks 동안 반복함 */
        if (core_tick(world, 1) != CORE_OK) {
            return 0; /* 0 반환 */
        }
        test_arrive_all(world); /* test_arrive_all 함수를 호출함 */
    }
    return 1; /* 1 반환 */
}

void test_keep_alive(CoreWorld *world) { /* test_keep_alive의 회귀 검증 절차를 정의함 */
    int32_t i; /* i 저장 공간을 선언함 */
    world->bank.amount[CORE_RES_FOOD] = world->bank.capacity;
    world->bank.amount[CORE_RES_WOOD] = world->bank.capacity;
    for (i = 0; i < world->villager_count; i++) { /* i = 0부터 i < world->villager_count 동안 반복함 */
        Villager *villager = world->villagers[i];
        villager->needs.hunger = 100;
        villager->mood = villager->mood < 60 ? 60 : villager->mood; /* villager의 기분(mood): villager->mood < 60 ? 60 : villager->mood 저장 */
        villager->low_mood_ticks = 0;
        villager->health = villager->health < 80 ? 80 : villager->health; /* villager의 건강도(health): villager->health < 80 ? 80 : villager->health 저장 */
    }
}

/* 건물을 짓고 다 지어질 때까지 진행합니다. 성공하면 건물 */
Building *test_build_now(CoreWorld *world, int32_t type, int32_t x, int32_t y) { /* test_build_now의 회귀 검증 절차를 정의함 */
    int32_t id = 0;
    int32_t reason = 0; /* 사유(reason): 초기값으로 0 이용 */
    Building *building;
    /* 시험에서는 등급 잠금을 건너뜁니다 (그 건물이 필요한 등급으로 올려 둠) */
    if (world_building_def(world, type)->required_rank > world->rank) {
        world->rank = world_building_def(world, type)->required_rank;
        world->rank_ready_announced = world->rank; /* world의 등급 ready announced(rank_ready_announced): world의 등급(rank) 저장 */
        placement_refresh_capacity(world);
    }
    if (core_place_building(world, type, x, y, &id, &reason) != CORE_OK) { /* core_place_building(world, type, x, y, &id, &reason) != CORE_OK 조건에 따라 분기함 */
        fprintf(stderr, "    place %d at (%d,%d) failed: reason %d\n", (int)type, (int)x, (int)y,
                (int)reason);
        return NULL; /* 널 포인터 반환 */
    }
    building = entity_find_building(world, id);
    while (building != NULL && building->state == CORE_BSTATE_CONSTRUCTING) { /* building != NULL && building->state == CORE_BSTATE_CONSTRUCTING인 동안 반복함 */
        (void)core_tick(world, 1);
    }
    return building; /* 건물(building) 반환 */
}

/* 지형을 풀밭으로 바꿔 시험용 빈터를 만듭니다 (x..x+w, y..y+h) */
void test_flatten(CoreWorld *world, int32_t x, int32_t y, int32_t w, int32_t h) { /* test_flatten의 회귀 검증 절차를 정의함 */
    int32_t cx;
    int32_t cy; /* cy 저장 공간을 선언함 */
    for (cy = y; cy < y + h; cy++) {
        for (cx = x; cx < x + w; cx++) {
            world->grid.terrain[grid_index(&world->grid, cx, cy)] = CORE_TERRAIN_GRASS; /* world->grid.terrain[grid_index(&world->grid, cx, cy)]: 코어 지형 grass(CORE_TERRAIN_GRASS) 저장 */
        }
    }
    grid_rebuild_costs(&world->grid); /* costs 처리를 다시 구성함 (grid_rebuild_costs) */
}

void test_give(CoreWorld *world, int32_t amount) { /* test_give의 회귀 검증 절차를 정의함 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        world->bank.amount[i] =
            eco_is_stored_good(i) && amount > world->bank.capacity ? world->bank.capacity : amount; /* eco_is_stored_good 함수를 호출함 */
    }
}
