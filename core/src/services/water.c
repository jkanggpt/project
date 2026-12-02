/* water — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_water_capacity(int type) { /* 물 용량 관련 처리를 수행함 */
    return type == CORE_BLD_WELL ? 18 : type == CORE_BLD_WATER_TOWER ? 60 : 0; /* type == CORE_BLD_WELL ? 18 : type == CORE_BLD_WATER_TOWER ? 60 : 0 반환 */
}

int expansion_water_radius(int type) { /* 물 반경 관련 처리를 수행함 */
    return type == CORE_BLD_WELL ? 8 : type == CORE_BLD_WATER_TOWER ? 14 : 0; /* type == CORE_BLD_WELL ? 8 : type == CORE_BLD_WATER_TOWER ? 14 : 0 반환 */
}

int expansion_adjacent_water_id(const World *w, const Building *b) { /* adjacent 물 식별자 관련 처리를 수행함 */
    int best = 0, best_contacts = 0, best_area = 0; /* 최선값(best): 초기값으로 0, best_contacts = 0, best_area = 0 이용 */
    for (int y = b->y - 1; y <= b->y + b->h; y++)
        for (int x = b->x - 1; x <= b->x + b->w; x++) {
            int dx = x < b->x ? b->x - x : x >= b->x + b->w ? x - b->x - b->w + 1 : 0; /* 가로차이(dx): 초기값으로 x < b->x ? b->x - x : x >= b->x + b->w ? x - b->x - b->w + 1 : 0 이용 */
            int dy = y < b->y ? b->y - y : y >= b->y + b->h ? y - b->y - b->h + 1 : 0;
            if (dx + dy != 1 || !grid_in_bounds(&w->grid, x, y))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int id = w->expansion->tiles[grid_index(&w->grid, x, y)].water_id;
            if (id < 1 || id > w->expansion->water_count)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int contacts = 0;
            for (int yy = b->y - 1; yy <= b->y + b->h; yy++)
                for (int xx = b->x - 1; xx <= b->x + b->w; xx++) { /* int xx = b->x - 1부터 xx <= b->x + b->w 동안 반복함 */
                    int ax = xx < b->x ? b->x - xx : xx >= b->x + b->w ? xx - b->x - b->w + 1 : 0;
                    int ay = yy < b->y ? b->y - yy : yy >= b->y + b->h ? yy - b->y - b->h + 1 : 0;
                    if (ax + ay == 1 && grid_in_bounds(&w->grid, xx, yy) && /* ax + ay == 1 && grid_in_bounds(&w->grid, xx, yy) && 조건에 따라 분기함 */
                        w->grid.terrain[grid_index(&w->grid, xx, yy)] == CORE_TERRAIN_WATER &&
                        w->expansion->tiles[grid_index(&w->grid, xx, yy)].water_id == id)
                        contacts++; /* 접점목록(contacts)를 1 증가시킴 */
                }
            int area = w->expansion->water_area[id - 1];
            if (contacts > best_contacts || /* contacts > best_contacts || 조건에 따라 분기함 */
                (contacts == best_contacts && (area > best_area || (area == best_area && id < best)))) {
                best = id;
                best_contacts = contacts; /* 최선값 접점목록(best_contacts): 접점목록(contacts) 저장 */
                best_area = area; /* 최선값 area(best_area): area 저장 */
            }
        }
    return best; /* 최선값(best) 반환 */
}

CORE_API int32_t core_expansion_adjacent_water(const CoreWorld *w, int32_t type, int32_t x, int32_t y, /* adjacent 물 관련 처리를 수행함 */
                                               int32_t rotation) { /* core_expansion_adjacent_water 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !w->expansion)
        return 0;
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    if (!s || rotation < 0 || rotation > 3)
        return 0;
    Building b = {0}; /* 건물(b): 모든 필드를 0으로 초기화함 */
    b.x = x;
    b.y = y;
    b.w = rotation & 1 ? s->h : s->w; /* b의 월드(w): rotation & 1 ? s->h : s->w 저장 */
    b.h = rotation & 1 ? s->w : s->h;
    return expansion_adjacent_water_id(w, &b); /* expansion_adjacent_water_id 반환값 반환 */
}

CORE_API int32_t core_expansion_bridge_mask(const CoreWorld *w, int32_t x, int32_t y) { /* 교량 마스크 관련 처리를 수행함 */
    if (!w || !w->expansion || !grid_in_bounds(&w->grid, x, y)) /* !w || !w->expansion || !grid_in_bounds(&w->grid, x, y) 조건에 따라 분기함 */
        return -1;
    int p = grid_index(&w->grid, x, y);
    if (w->grid.road[p] != 3) /* w->grid.road[p] != 3 조건에 따라 분기함 */
        return 0;
    return core_expansion_bridge_preview_mask(w,x,y); /* core_expansion_bridge_preview_mask 반환값 반환 */
}
CORE_API int32_t core_expansion_bridge_preview_mask(const CoreWorld *w,int32_t x,int32_t y) { /* 교량 미리보기 마스크 관련 처리를 수행함 */
    if(!w || !w->expansion || !grid_in_bounds(&w->grid,x,y))return -1; /* !w || !w->expansion || !grid_in_bounds(&w->grid,x,y) 조건에 따라 분기함 */
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int rails = 0;
    for (int d = 0; d < 4; d++) { /* int d = 0부터 d < 4 동안 반복함 */
        int xx=x+dx[d], yy=y+dy[d];
        if(!grid_in_bounds(&w->grid,xx,yy))continue;
        int q=grid_index(&w->grid,xx,yy); /* q: 초기값으로 격자 인덱스 이용 */
        if(w->grid.terrain[q]==CORE_TERRAIN_WATER && w->grid.road[q]!=3)rails|=1<<d;
    }
    return rails; /* rails 반환 */
}

CORE_API int32_t core_expansion_water_provider(const CoreWorld *w, int32_t id, int32_t *radius, /* 물 provider 관련 처리를 수행함 */
                                               int32_t *capacity, int32_t *served) { /* core_expansion_water_provider 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !radius || !capacity || !served)
        return CORE_ERR_NULL_ARG;
    const Building *b = entity_find_building(w, id); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    if (!b || !w->expansion)
        return CORE_ERR_NOT_FOUND;
    *radius = expansion_water_radius(b->type); /* 반경(radius): expansion_water_radius 반환값 저장 */
    *capacity = b->state == CORE_BSTATE_ACTIVE ? expansion_water_capacity(b->type) : 0;
    *served = b->water_served;
    return CORE_OK; /* 성공 코드를 반환함 */
}
