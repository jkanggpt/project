/* assignment.c — 현재 주민의 수동/자동 일터 연결 */
#include "expansion.h"
#include "jobs.h"

int32_t jobs_work_percent(const World *world, const Villager *v, int32_t type) { /* jobs 작업 백분율 관련 처리를 수행함 */
    return expansion_work_percent(world, v, type);
}
void jobs_auto_assign(World *world) { /* jobs auto 처리를 배정함 */
    expansion_assign(world);
    world->expansion->dirty = 1; /* world->expansion->dirty: 1 저장 */
}
void jobs_assign_housing(World *world) { expansion_assign(world); } /* jobs 배치 housing 관련 처리를 수행함 */
void jobs_on_buildings_changed(World *world) { /* jobs on 건물목록 변경여부 관련 처리를 수행함 */
    expansion_assign(world);
    world->expansion->dirty = 1; /* world->expansion->dirty: 1 저장 */
}

int jobs_assign_manual(World *world, Villager *villager, Building *building) { /* jobs 배치 manual 관련 처리를 수행함 */
    const BuildingDef *def = world_building_def(world, building->type); /* 건물 정의(def): 초기값으로 world_building_def 반환값 이용 */
    int rc;
    if (building->state != CORE_BSTATE_ACTIVE || def->worker_slots <= 0 ||
        villager->state == CORE_VS_LEAVING) { /* if의 조건식에 villager->state == CORE_VS_LEAVING) { 항목을 결합함 */
        return CORE_ERR_REJECTED;
    }
    if (villager->workplace == building) { /* villager->workplace == building 조건에 따라 분기함 */
        villager->flags |= CORE_VF_MANUAL;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    rc = entity_link_worker(building, villager, def->worker_slots);
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        villager->flags |= CORE_VF_MANUAL;
        if (world->expansion) {
            world->expansion->dirty = 1; /* world->expansion->dirty: 1 저장 */
            expansion_initialize_shift(world, building, villager);
        }
        events_push_villager(&world->events, CORE_EVT_STORY, villager->id, CORE_STORY_NEW_JOB, building->type, /* 사건목록 push 주민 처리에 events_push_villager 함수를 이용함 */
                             villager->name);
    }
    return rc; /* rc 반환 */
}

void jobs_unassign_manual(World *world, Villager *villager) { /* jobs_unassign_manual 함수의 처리 범위를 정의함 */
    if (world->expansion) /* world->expansion 조건에 따라 분기함 */
        world->expansion->dirty = 1;
    (void)world;
    entity_unlink_worker(villager); /* 주민과 건물의 직원 연결을 해제함 */
    villager->flags |= CORE_VF_MANUAL; /* 자동 배치가 다시 넣지 않도록 */
}

void jobs_release_manual(World *world, Villager *villager) { /* jobs 해제 manual 관련 처리를 수행함 */
    villager->flags &= ~CORE_VF_MANUAL; /* villager의 표식(flags): ~CORE_VF_MANUAL 공통 비트를 남김 */
    jobs_auto_assign(world);
}
