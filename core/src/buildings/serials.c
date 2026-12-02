/* serials — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

void expansion_ensure_building_serials(World *w) { /* expansion_ensure_building_serials: 건물 종류별 표시 일련번호를 보장함 */
    ExpansionState *e = w->expansion;
    for (int i = 0; i < w->building_count; i++) { /* int i = 0부터 i < w->building_count 동안 반복함 */
        Building *b = w->buildings[i];
        if (b->type_serial > e->next_type_serial[b->type])
            e->next_type_serial[b->type] = b->type_serial; /* e->next_type_serial[b->type]: b의 종류 일련번호(type_serial) 저장 */
        if (!b->type_serial)
            b->type_serial = ++e->next_type_serial[b->type]; /* b의 종류 일련번호(type_serial): ++e->next_type_serial[b->type] 저장 */
    }
}
