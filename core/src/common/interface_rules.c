/* interface_rules — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

void expansion_notice(World *w, int code, int a, int b, const char *message) { /* expansion_notice: 확장 규칙의 알림을 등록함 */
    char text[CORE_NAME_BYTES] = {0};
    size_t n = strlen(message); /* n: 초기값으로 문자열 바이트 길이 이용 */
    if (n >= sizeof(text))
        n = sizeof(text) - 1;
    while (n && ((unsigned char)message[n] & 0xc0) == 0x80) /* n && ((unsigned char)message[n] & 0xc0) == 0x80인 동안 반복함 */
        n--;
    memcpy(text, message, n);
    events_push_progress(&w->events, CORE_EVT_EXPANSION_NOTICE, code, a, b, text); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
}

CORE_API int32_t core_expansion_ui_color_group(int32_t type) { /* 화면UI 색상 묶음 관련 처리를 수행함 */
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    if (!s)
        return -1;
    if (type == CORE_BLD_WELL || type == CORE_BLD_WATER_TOWER || s->category == CORE_CAT_HOUSING || /* type == CORE_BLD_WELL || type == CORE_BLD_WATER_TOWER || s->category == CORE_CAT_HOUSING || 조건에 따라 분기함 */
        s->category == CORE_CAT_ROAD)
        return 0;
    if (type == CORE_BLD_KEEP || type == CORE_BLD_TAVERN || type == CORE_BLD_THEATRE || /* type == CORE_BLD_KEEP || type == CORE_BLD_TAVERN || type == CORE_BLD_THEATRE || 조건에 따라 분기함 */
        type == CORE_BLD_CHURCH || type == CORE_BLD_ART_MUSEUM || s->field == 9)
        return 5;
    if (s->field == 0 || s->field == 1 || s->field == 3 || s->field == 5) /* s->field == 0 || s->field == 1 || s->field == 3 || s->field == 5 조건에 따라 분기함 */
        return 1;
    if (s->field == 2 || s->field == 4 || s->field == 6 || s->category == CORE_CAT_STORAGE)
        return 2; /* 2 반환 */
    if (s->field == 7 || s->category == CORE_CAT_DEFENSE)
        return 3;
    if (s->field == 8 || s->field == 10 || s->field == 11) /* s->field == 8 || s->field == 10 || s->field == 11 조건에 따라 분기함 */
        return 4;
    return 0; /* 0 반환 */
}
