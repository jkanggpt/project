/* clay — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_clay_take(World *w, const Building *b, int radius, int requested) { /* 점토 처리를 차감함 */
    ExpansionState *e = w->expansion;
    int count = 0, total = 0, /* 개수(count): 초기값으로 0, total = 0 이용 */
        room = eco_bank_limit(&w->bank, CORE_RES_CLAY) * 1000 - expansion_bank_have(w, CORE_RES_CLAY);
    if (requested > room)
        requested = room; /* requested: room 저장 */
    if (requested <= 0)
        return 0;
    int *cells = e->queue; /* 전체칸수(cells): 초기값으로 e의 대기열(queue) 이용 */
    for (int y = b->y - radius; y < b->y + b->h + radius; y++)
        for (int x = b->x - radius; x < b->x + b->w + radius; x++)
            if (grid_in_bounds(&w->grid, x, y) && expansion_center_distance(b, x, y) <= radius) { /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                int p = grid_index(&w->grid, x, y);
                if (w->grid.terrain[p] != CORE_TERRAIN_WATER && e->tiles[p].clay_milli > 0)
                    cells[count++] = p; /* cells[count++]: p 저장 */
            }
    while (count > 0 && requested > 0) {
        int share = requested / count, remainder = requested % count, active = 0, /* share: 초기값으로 requested / count, remainder = requested % count, active = 0 이용 */
            start = (b->id + exp_day(w)) % count;
        for (int k = 0; k < count; k++) {
            int p = cells[(start + k) % count], take = share + (k < remainder); /* p: 초기값으로 cells[(start + k) % count], take = share + (k < remainder) 이용 */
            if (take > e->tiles[p].clay_milli)
                take = e->tiles[p].clay_milli;
            take = expansion_bank_add(w, CORE_RES_CLAY, take, CORE_LEDGER_PRODUCTION); /* take: expansion_bank_add 반환값 저장 */
            e->tiles[p].clay_milli -= take;
            requested -= take;
            total += take; /* 합계(total): take 더함 */
        }
        for (int k = 0; k < count; k++)
            if (e->tiles[cells[k]].clay_milli > 0) /* e->tiles[cells[k]].clay_milli > 0 조건에 따라 분기함 */
                cells[active++] = cells[k];
        count = active; /* 개수(count): 활성여부(active) 저장 */
    }
    return total; /* 합계(total) 반환 */
}
