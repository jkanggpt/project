/* runtime_state — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static int32_t *runtime_slot(const World *w, int kind, int id, int *count) { /* 실행정보 슬롯 관련 처리를 수행함 */
    *count = 0;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return NULL;
    if (kind == CORE_RUNTIME_ACTOR) {
        Villager *v = entity_find_villager(w, id); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
        *count = 20;
        return v ? v->frontend_actor : NULL; /* v ? v->frontend_actor : NULL 반환 */
    }
    if (kind == CORE_RUNTIME_TOWER) {
        Building *b = entity_find_building(w, id); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
        *count = 2;
        return b ? b->frontend_tower : NULL; /* b ? b->frontend_tower : NULL 반환 */
    }
    if (kind == CORE_RUNTIME_CLOCK && !id) {
        *count = 2; /* 개수(count): 2 저장 */
        return w->expansion->frontend_clock;
    }
    if (kind == CORE_RUNTIME_PROJECTILE && id >= 0 && id < 512) { /* kind == CORE_RUNTIME_PROJECTILE && id >= 0 && id < 512 조건에 따라 분기함 */
        *count = 13;
        return w->expansion->frontend_projectiles[id]; /* w->expansion->frontend_projectiles[id] 반환 */
    }
    return NULL; /* 널 포인터 반환 */
}

CORE_API int32_t core_expansion_copy_runtime(const CoreWorld *w, int32_t kind, int32_t id, int32_t *values, /* 실행정보 처리를 복사함 */
                                             int32_t count) { /* core_expansion_copy_runtime 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !values)
        return CORE_ERR_NULL_ARG;
    int expected = 0; /* 기대값(expected): 초기값으로 0 이용 */
    int32_t *slot = runtime_slot(w, kind, id, &expected);
    if (!slot)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    if (count != expected)
        return CORE_ERR_BUFFER_TOO_SMALL;
    memcpy(values, slot, (size_t)count * sizeof(*values)); /* 슬롯(slot) 내용을 값목록(values)로 복사함 */
    return CORE_OK;
}

CORE_API int32_t core_expansion_report_runtime(CoreWorld *w, int32_t kind, int32_t id, const int32_t *values, /* 보고서 실행정보 관련 처리를 수행함 */
                                               int32_t count) {
    if (!w || !values)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    int expected = 0;
    int32_t *slot = runtime_slot(w, kind, id, &expected);
    if (!slot) /* 슬롯(slot) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NOT_FOUND;
    if (count != expected)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (kind == CORE_RUNTIME_CLOCK &&
        (values[0] < 0 || values[0] > 10000 || values[1] < 0 || values[1] > 512))
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (kind == CORE_RUNTIME_ACTOR &&
        (values[0] < 0 || values[0] > 1 || values[1] < 0 || values[1] >= w->grid.width * 1000 ||
         values[2] < 0 || values[2] >= w->grid.height * 1000)) /* if의 조건식에 values[2] < 0 || values[2] >= w->grid.height * 1000)) 항목을 결합함 */
        return CORE_ERR_INVALID_ARG;
    memcpy(slot, values, (size_t)count * sizeof(*values));
    return CORE_OK; /* 성공 코드를 반환함 */
}

CORE_API int32_t core_expansion_build_locked(const CoreWorld *w) { /* core_expansion_build_locked: 현재 등급에서 해당 건물의 해금 여부를 조회함 */
    return w && w->expansion && threat_raid_active(w); /* w && w->expansion && threat_raid_active(w) 반환 */
}

CORE_API int32_t core_expansion_enemy_runtime(CoreWorld *w, int32_t id, const CoreEnemyRuntime *state) { /* 적 실행정보 관련 처리를 수행함 */
    if (!w || !state) /* 월드(w)·상태(state) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    Raid *r = &w->threat.raid;
    if (!w->expansion || !r->id || id < 1 || id > r->enemy_count) /* !w->expansion || !r->id || id < 1 || id > r->enemy_count 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    if (state->valid < 0 || state->valid > 2 || state->inbound_count < 0 || state->inbound_count > 64 ||
        state->hp < 0 || state->hp > 100000 || state->x_milli < 0 || state->y_milli < 0 || /* if의 조건식에 state->hp < 0 || state->hp > 100000 || state->x_milli < 0 || state->y_mill… 항목을 결합함 */
        state->x_milli >= w->grid.width * 1000 || state->y_milli >= w->grid.height * 1000)
        return CORE_ERR_INVALID_ARG;
    r->enemies[id - 1].runtime = *state; /* r->enemies[id - 1].runtime: 상태(state) 저장 */
    return CORE_OK;
}
