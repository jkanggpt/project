/*
 * entity.c — 주민과 건물의 생성, 연결, 삭제 (설명은 entity.h)
 */
#include "castle_expansion.h"
#include "entity.h"

#include <string.h> /* string.h의 선언을 이용함 */

#include "expansion.h"
#include "mem.h"
#include "world.h" /* world.h의 선언을 이용함 */

/* 포인터 배열(Villager** 또는 Building**)에 칸을 하나 더 확보합니다. 실패하면 배열은 그대로 */
static int reserve_slot(void ***array, int32_t *capacity, int32_t count) { /* 슬롯 처리를 공간을 확보함 */
    int32_t new_capacity;
    void **grown; /* grown 저장 공간을 선언함 */
    if (count < *capacity) {
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    new_capacity = *capacity > 0 ? *capacity * 2 : 8;
    grown = (void **)mem_realloc(*array, (size_t)new_capacity * sizeof(void *)); /* grown: mem_realloc 반환값 저장 */
    if (grown == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    *array = grown;
    *capacity = new_capacity; /* 용량(capacity): 새값 용량(new_capacity) 저장 */
    return CORE_OK;
}

Villager *entity_add_villager(World *world) { /* 주민 처리를 추가함 */
    void **array = (void **)world->villagers;
    Villager *villager;
    int rc = reserve_slot(&array, &world->villager_capacity, world->villager_count); /* rc: 초기값으로 reserve_slot 반환값 이용 */
    world->villagers = (Villager **)array;
    if (rc != CORE_OK) {
        return NULL; /* 널 포인터 반환 */
    }
    villager = (Villager *)mem_calloc(1, sizeof(Villager));
    if (villager == NULL) { /* villager == NULL 조건에 따라 분기함 */
        return NULL;
    }
    villager->id = world->next_villager_id++; /* villager의 식별자(id): world->next_villager_id++ 저장 */
    villager->traits[0] = -1;
    villager->traits[1] = -1;
    villager->blocked_day = -1; /* villager의 막힘 일(blocked_day): -1 저장 */
    world->villagers[world->villager_count++] = villager;
    return villager; /* 주민(villager) 반환 */
}

Building *entity_add_building(World *world, int32_t type) { /* entity_add_building: 월드 건물 목록에 새 건물을 등록함 */
    void **array = (void **)world->buildings; /* array: 초기값으로 (void **)world->buildings 이용 */
    Building *building;
    int rc = reserve_slot(&array, &world->building_capacity, world->building_count);
    world->buildings = (Building **)array; /* world의 건물목록(buildings): (Building **)array 저장 */
    if (rc != CORE_OK) {
        return NULL; /* 널 포인터 반환 */
    }
    building = (Building *)mem_calloc(1, sizeof(Building));
    if (building == NULL) { /* building == NULL 조건에 따라 분기함 */
        return NULL;
    }
    building->id = world->next_building_id++; /* building의 식별자(id): world->next_building_id++ 저장 */
    building->type = type;
    expansion_record_roll(&building->production,exp_day(world));
    building->auto_assign = 1; /* building의 auto 배치(auto_assign): 1 저장 */
    building->productivity = 100;
    world->buildings[world->building_count++] = building;
    return building; /* 건물(building) 반환 */
}

Villager *entity_find_villager(const World *world, int32_t id) { /* entity_find_villager: 식별자에 해당하는 주민을 찾음 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < world->villager_count; i++) {
        if (world->villagers[i]->id == id) {
            return world->villagers[i]; /* world->villagers[i] 반환 */
        }
    }
    return NULL; /* 널 포인터 반환 */
}

Building *entity_find_building(const World *world, int32_t id) { /* entity_find_building: 식별자에 해당하는 건물을 찾음 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < world->building_count; i++) {
        if (world->buildings[i]->id == id) {
            return world->buildings[i]; /* world->buildings[i] 반환 */
        }
    }
    return NULL; /* 널 포인터 반환 */
}

int entity_building_covers(const Building *building, int32_t x, int32_t y) { /* 건물 covers 관련 처리를 수행함 */
    return x >= building->x && y >= building->y && x < building->x + building->w && /* x >= building->x && y >= building->y && x < building->x + building->w && 반환 */
           y < building->y + building->h;
}

/* 정렬된 Villager* 배열에 끼워 넣습니다 (id 순서를 지켜 저장/불러오기 뒤에도 순서가 같게) */
static int insert_sorted(Villager ***array, int32_t *count, int32_t *capacity, Villager *villager) { /* insert_sorted 함수의 처리 범위를 정의함 */
    void **raw = (void **)*array;
    int32_t at; /* at 저장 공간을 선언함 */
    int rc = reserve_slot(&raw, capacity, *count);
    *array = (Villager **)raw;
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    }
    at = *count; /* at: 개수(count) 저장 */
    while (at > 0 && (*array)[at - 1]->id > villager->id) {
        (*array)[at] = (*array)[at - 1];
        at--; /* at--를 1 감소시킴 */
    }
    (*array)[at] = villager;
    (*count)++; /* (*array)[at]의 초기값·계산식을 이어 구성함 */
    return CORE_OK;
}

/* 배열에서 villager 를 빼고 뒤를 당깁니다 (순서 유지) */
static void remove_from(Villager **array, int32_t *count, const Villager *villager) { /* from 처리를 제거함 */
    int32_t i;
    for (i = 0; i < *count; i++) { /* i = 0부터 i < *count 동안 반복함 */
        if (array[i] == villager) {
            memmove(&array[i], &array[i + 1], (size_t)(*count - i - 1) * sizeof(Villager *));
            (*count)--; /* memmove 호출의 후속 인자를 지정함: (*count)-- */
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

int entity_link_worker(Building *building, Villager *villager, int32_t slots) { /* entity_link_worker: 주민과 건물의 직원 연결을 양쪽에 반영함 */
    int rc;
    if (building->worker_count >= slots) { /* building->worker_count >= slots 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    }
    entity_unlink_worker(villager); /* 주민과 건물의 직원 연결을 해제함 */
    rc = insert_sorted(&building->workers, &building->worker_count, &building->worker_capacity, villager);
    if (rc == CORE_OK) {
        villager->workplace = building; /* 반대 방향 연결 */
    }
    return rc; /* rc 반환 */
}

int entity_link_resident(Building *building, Villager *villager, int32_t slots) { /* entity_link_resident: 주민과 주거 건물의 입주 연결을 양쪽에 반영함 */
    int rc; /* rc 저장 공간을 선언함 */
    if (building->resident_count >= slots) {
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    entity_unlink_resident(villager);
    rc = insert_sorted(&building->residents, &building->resident_count, &building->resident_capacity, /* rc: insert_sorted(&building->residents, &building->resident_count, &building-… 저장 */
                       villager);
    if (rc == CORE_OK) {
        villager->home = building; /* villager의 집(home): 건물(building) 저장 */
    }
    return rc; /* rc 반환 */
}

void entity_unlink_worker(Villager *villager) { /* entity_unlink_worker: 주민과 건물의 직원 연결을 해제함 */
    if (villager->workplace != NULL) { /* villager->workplace != NULL 조건에 따라 분기함 */
        if (villager->workplace->combat_guard_id == villager->id) {
            villager->workplace->combat_guard_id = 0;
            villager->workplace->combat_until_tick = 0; /* villager->workplace->combat_until_tick: 0 저장 */
        }
        villager->mission = CORE_MISSION_NONE;
        remove_from(villager->workplace->workers, &villager->workplace->worker_count, villager); /* from 처리를 제거함 (remove_from) */
        villager->workplace = NULL; /* villager의 일터(workplace): 널 포인터 저장 */
    }
}

void entity_unlink_resident(Villager *villager) { /* entity_unlink_resident: 주민과 주거 건물의 입주 연결을 해제함 */
    if (villager->home != NULL) {
        remove_from(villager->home->residents, &villager->home->resident_count, villager);
        villager->home = NULL; /* villager의 집(home): 널 포인터 저장 */
    }
}

/* 목록에서 index 자리를 마지막 원소로 채우고 개수를 줄입니다 (swap-remove).
 * 뒤에서부터 도는 반복문 안에서 불러도 안전합니다: 옮겨 온 원소는 이미 처리한 것이기 때문 */
static void swap_remove_villager(World *world, int32_t index) { /* swap 제거 주민 관련 처리를 수행함 */
    world->villagers[index] = world->villagers[world->villager_count - 1];
    world->villager_count--; /* world->villager_count--를 1 감소시킴 */
}

static void swap_remove_building(World *world, int32_t index) { /* swap 제거 건물 관련 처리를 수행함 */
    world->buildings[index] = world->buildings[world->building_count - 1]; /* world->buildings[index]: world->buildings[world->building_count - 1] 저장 */
    world->building_count--;
}

void entity_remove_villager(World *world, Villager *villager) { /* 주민 처리를 제거함 */
    int32_t i;
    entity_unlink_worker(villager);
    entity_unlink_resident(villager); /* 주민과 주거 건물의 입주 연결을 해제함 */
    if (world->expansion)
        for (int boat = 0; boat < world->expansion->boat_count; boat++) {
            CoreBoatView *b = &world->expansion->boats[boat]; /* 어선 정보(b): 초기값으로 &world->expansion->boats[boat] 이용 */
            for (int crew = b->crew_count - 1; crew >= 0; crew--)
                if (b->crew[crew] == villager->id) {
                    for (int k = crew + 1; k < b->crew_count; k++) /* int k = crew + 1부터 k < b->crew_count 동안 반복함 */
                        b->crew[k - 1] = b->crew[k];
                    b->crew[--b->crew_count] = 0;
                    if (!b->crew_count) /* b의 crew 개수(crew_count) 값이 비어 있는지 확인함 */
                        b->state = 0; /* b의 상태(state): 0 저장 */
                }
        }
    villager->target = NULL; /* villager의 목표(target): 널 포인터 저장 */
    for (i = 0; i < world->villager_count; i++) {
        if (world->villagers[i] == villager) {
            swap_remove_villager(world, i); /* swap 제거 주민 처리에 swap_remove_villager 함수를 이용함 */
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    mem_free(villager); /* 추적 할당한 메모리를 해제함 */
}

void entity_remove_building(World *world, Building *building) { /* 건물 처리를 제거함 */
    int32_t i; /* i 저장 공간을 선언함 */
    /* 1) 이 건물을 가리키는 주민 쪽 포인터를 모두 지웁니다 */
    for (i = 0; i < world->villager_count; i++) {
        Villager *villager = world->villagers[i];
        if (villager->workplace == building) { /* villager->workplace == building 조건에 따라 분기함 */
            villager->workplace = NULL;
        }
        if (villager->home == building) { /* villager->home == building 조건에 따라 분기함 */
            villager->home = NULL;
        }
        if (villager->target == building) { /* villager->target == building 조건에 따라 분기함 */
            villager->target = NULL;
            villager->at_target = 0;
            villager->intent_rev++; /* 목표가 사라졌으니 의도가 바뀐 것 */
        }
    }
    /* 2) 건물 쪽 배열을 해제합니다 */
    mem_free(building->workers);
    mem_free(building->residents);
    /* 3) 월드 목록에서 빼고 해제합니다 */
    for (i = 0; i < world->building_count; i++) {
        if (world->buildings[i] == building) {
            swap_remove_building(world, i); /* swap 제거 건물 처리에 swap_remove_building 함수를 이용함 */
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    mem_free(building); /* 추적 할당한 메모리를 해제함 */
}

void entity_free_all(World *world) { /* all 처리를 해제함 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < world->villager_count; i++) {
        mem_free(world->villagers[i]); /* 추적 할당한 메모리를 해제함 */
    }
    for (i = 0; i < world->building_count; i++) {
        mem_free(world->buildings[i]->workers); /* 추적 할당한 메모리를 해제함 */
        mem_free(world->buildings[i]->residents);
        mem_free(world->buildings[i]); /* 추적 할당한 메모리를 해제함 */
    }
    mem_free(world->villagers);
    mem_free(world->buildings); /* 추적 할당한 메모리를 해제함 */
    world->villagers = NULL;
    world->buildings = NULL;
    world->villager_count = 0; /* world의 주민수(villager_count): 0 저장 */
    world->building_count = 0;
    world->villager_capacity = 0;
    world->building_capacity = 0; /* world의 건물 용량(building_capacity): 0 저장 */
}
