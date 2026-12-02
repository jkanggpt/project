/* healing — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_heal_herbs_required(const World *w, const Villager *v, const Building *b) { /* heal 약초 required 관련 처리를 수행함 */
    return (b->type == CORE_BLD_HOSPITAL ? 3 : 2) + (v->health <= 35 || v->critical) +
           (v->sick_ticks > 0 && expansion_event_active(w, CORE_NATURE_PLAGUE)); /* return 호출의 후속 인자를 지정함: (v->sick_ticks > 0 && expansion_event_active(w, CORE_NATURE_PLAGUE)) */
}

CORE_API int32_t core_expansion_healing_herbs(const CoreWorld *w, int32_t id, int32_t clinic) { /* 치료 약초 관련 처리를 수행함 */
    if (!w || !w->expansion) /* !w || !w->expansion 조건에 따라 분기함 */
        return -1;
    const Villager *v = entity_find_villager(w, id);
    const Building *b = entity_find_building(w, clinic); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    if (!v || !b || !expansion_is_medical(b->type))
        return -1;
    return expansion_heal_herbs_required(w, v, b); /* expansion_heal_herbs_required 반환값 반환 */
}
