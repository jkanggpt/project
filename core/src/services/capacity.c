/* service_capacity — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_event_active(const World *w, int event) { /* 사건 활성여부 관련 처리를 수행함 */
    if (w->nature.event == event)
        return 1; /* 1 반환 */
    if (!w->expansion)
        return 0;
    if (event == CORE_NATURE_PLAGUE) /* event == CORE_NATURE_PLAGUE 조건에 따라 분기함 */
        return w->expansion->plague_days > 0;
    return w->expansion->economic_event == event && w->expansion->economic_days > 0; /* w->expansion->economic_event == event && w->expansion->economic_days > 0 반환 */
}

int expansion_agriculture_event(const World *w, int type) { /* agriculture 사건 관련 처리를 수행함 */
    int irrigated = type == CORE_BLD_IRRIGATED_FARM; /* irrigated: 초기값으로 type == CORE_BLD_IRRIGATED_FARM 이용 */
    if (expansion_event_active(w, CORE_NATURE_STORM))
        return irrigated ? 900 : type == CORE_BLD_GREENHOUSE ? 1000 : 800;
    if (expansion_event_active(w, CORE_NATURE_DROUGHT)) /* expansion_event_active(w, CORE_NATURE_DROUGHT) 조건에 따라 분기함 */
        return irrigated                     ? (expansion_has_research(w, 2) ? 750 : 650)
               : type == CORE_BLD_GREENHOUSE ? 850
                                             : 250; /* if의 조건식에 : 250 항목을 결합함 */
    return expansion_event_active(w, CORE_NATURE_BUMPER) ? 2400 : 1000;
}

int expansion_service_base(const Building *b, int workers) { /* service 기준값 관련 처리를 수행함 */
    switch (b->type) {
    case CORE_BLD_HEALER:
        return workers ? 2 : 0; /* workers ? 2 : 0 반환 */
    case CORE_BLD_CLINIC:
        return workers >= 2 ? 4 : workers ? 3 : 0;
    case CORE_BLD_HOSPITAL: /* CORE_BLD_HOSPITAL인 경우를 처리함 */
        return workers >= 3 ? 8 : workers == 2 ? 5 : 0;
    case CORE_BLD_TAVERN:
        return 8; /* 8 반환 */
    case CORE_BLD_BATHHOUSE:
        return 12;
    case CORE_BLD_THEATRE: /* CORE_BLD_THEATRE인 경우를 처리함 */
        return 15;
    case CORE_BLD_ART_MUSEUM:
        return workers >= 2 ? 30 : workers ? 15 : 0; /* workers >= 2 ? 30 : workers ? 15 : 0 반환 */
    case CORE_BLD_CHURCH:
        return 12;
    case CORE_BLD_SCHOOL: /* CORE_BLD_SCHOOL인 경우를 처리함 */
        return 8;
    case CORE_BLD_LIBRARY:
        return 6; /* 6 반환 */
    case CORE_BLD_ACADEMY:
        return 12;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return 0; /* 0 반환 */
    }
}

int expansion_service_shift(int type) { /* expansion_service_shift 함수의 처리 범위를 정의함 */
    return type == CORE_BLD_TAVERN || type == CORE_BLD_BATHHOUSE || type == CORE_BLD_THEATRE ||
           type == CORE_BLD_CHURCH || type == CORE_BLD_SCHOOL || type == CORE_BLD_LIBRARY ||
           type == CORE_BLD_ACADEMY || type == CORE_BLD_ART_MUSEUM; /* expansion_service_shift 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}

CORE_API int32_t core_expansion_events(const CoreWorld *w, CoreEventLayers *out) { /* 사건목록 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    *out = (CoreEventLayers){w->expansion->plague_days, w->expansion->economic_event,
                             w->expansion->economic_days};
    return CORE_OK; /* 성공 코드를 반환함 */
}
