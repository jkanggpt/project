/* medical — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_is_medical(int type) { /* 의료 처리를 해당 여부를 판정함 */
    return type == CORE_BLD_HEALER || type == CORE_BLD_CLINIC || type == CORE_BLD_HOSPITAL; /* type == CORE_BLD_HEALER || type == CORE_BLD_CLINIC || type == CORE_BLD_HO… 반환 */
}

CORE_API int32_t core_expansion_medical(const CoreWorld *w, int32_t id, CoreMedicalView *out) { /* 의료 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    const Building *b = entity_find_building(w, id);
    if (!w->expansion || !b || !expansion_is_medical(b->type)) /* !w->expansion || !b || !expansion_is_medical(b->type) 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    *out = (CoreMedicalView){0};
    for (int i = 0; i < b->worker_count; i++) /* int i = 0부터 i < b->worker_count 동안 반복함 */
        if (expansion_working_present(w, b, b->workers[i])) {
            int intellect = b->workers[i]->stats.intellect;
            out->workers++; /* out의 직원정원(workers)를 1 증가시킴 */
            out->intellect_sum += intellect;
            if (intellect > out->highest)
                out->highest = intellect; /* out의 highest: intellect 저장 */
        }
    out->qualified = expansion_qualified_present(w, b);
    out->base_patients = out->qualified ? expansion_service_base(b, out->workers) : 0; /* out의 기준값 patients(base_patients): out->qualified ? expansion_service_base(b, out->workers) : 0 저장 */
    out->herbs = b->type == CORE_BLD_HOSPITAL ? 3 : 2;
    out->treated = b->visits_today;
    out->credit_milli = b->service_credit_milli; /* out의 credit 천분단위(credit_milli): b의 service credit 천분단위(service_credit_milli) 저장 */
    out->required_workers = b->type == CORE_BLD_HOSPITAL ? 2 : 1;
    out->required_highest = b->type == CORE_BLD_HOSPITAL ? 6 : b->type == CORE_BLD_CLINIC ? 5 : 4;
    out->required_sum = b->type == CORE_BLD_HOSPITAL ? 10 : b->type == CORE_BLD_CLINIC ? 7 : 0; /* out의 required 합계(required_sum): b->type == CORE_BLD_HOSPITAL ? 10 : b->type == CORE_BLD_CLINIC ? 7 : 0 저장 */
    for (int i = 0; i < w->villager_count; i++)
        if (w->villagers[i]->target == b && w->villagers[i]->state == CORE_VS_SEEK_HEALING)
            out->waiting++; /* out의 waiting를 1 증가시킴 */
    return CORE_OK;
}
