/* research.c — 현재 연구 상태의 공용 조회 */
#include "research.h"
#include "expansion.h"
#include <string.h> /* string.h의 선언을 이용함 */

void research_init(ResearchState *state) { /* 연구 처리를 초기화함 */
    memset(state, 0, sizeof(*state));
    state->active = -1; /* state의 활성여부(active): -1 저장 */
}

static int is_done(const World *world, int32_t index) { /* 완료여부 처리를 해당 여부를 판정함 */
    return index >= 0 && index < 32 && (world->research.done & (1u << index)) != 0; /* index >= 0 && index < 32 && (world->research.done & (1u << index)) != 0 반환 */
}

int32_t research_state_of(const World *world, int32_t index) { /* 연구 상태 of 관련 처리를 수행함 */
    const ResearchDef *def = defs_research(&world->defs, index); /* def: 초기값으로 defs_research 반환값 이용 */
    if (def == NULL) {
        return CORE_RSTATE_LOCKED; /* 코어 rstate locked(CORE_RSTATE_LOCKED) 반환 */
    }
    if (is_done(world, index)) {
        return CORE_RSTATE_DONE; /* 코어 rstate 완료여부(CORE_RSTATE_DONE) 반환 */
    }
    if (world->research.active == index) {
        return CORE_RSTATE_ACTIVE; /* 코어 rstate 활성여부(CORE_RSTATE_ACTIVE) 반환 */
    }
    if (world->rank < def->required_rank || (def->requires >= 0 && !is_done(world, def->requires))) {
        return CORE_RSTATE_LOCKED; /* 코어 rstate locked(CORE_RSTATE_LOCKED) 반환 */
    }
    return CORE_RSTATE_AVAILABLE; /* 코어 rstate 가용량(CORE_RSTATE_AVAILABLE) 반환 */
}

int32_t research_mages(const World *world) { /* 연구 mages 관련 처리를 수행함 */
    int32_t count = 0; /* 개수(count): 초기값으로 0 이용 */
    int32_t i;
    for (i = 0; i < world->villager_count; i++) {
        const Villager *villager = world->villagers[i]; /* 주민(villager): 초기값으로 world->villagers[i] 이용 */
        count += villager->state == CORE_VS_WORKING && villager->at_target && villager->workplace != NULL &&
                 villager->workplace->type == CORE_BLD_MAGE_TOWER &&
                 villager->workplace->state == CORE_BSTATE_ACTIVE; /* const Villager *villager의 초기값·계산식을 이어 구성함 */
    }
    return count; /* 개수(count) 반환 */
}
void research_reapply(World *world) { expansion_apply_research(world); } /* 연구 reapply 관련 처리를 수행함 */
