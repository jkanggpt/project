/* expansion_bot.c — 공개 명령만으로 확장 경제를 운영하는 검사 봇 */
#include "castle_expansion.h"
#include "fortification_plan.h"
#include "path.h" /* path.h의 선언을 이용함 */
#include "sim.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

typedef struct ExpansionBot {
    CoreWorld *world;
    CoreSummaryView summary; /* 월드 요약(summary) 저장 공간을 선언함 */
    CoreBuildingView *buildings;
    CoreVillagerView *villagers;
    CoreExpansionTileView *tiles; /* 타일 정보(tiles) 저장 공간을 선언함 */
    uint8_t *cost, *terrain, *roads;
    BotFortificationPlan fort;
    int buildings_count, villagers_count, cells; /* 건물목록 개수(buildings_count)·주민목록 개수(villagers_count)·전체칸수(cells) 저장 공간을 선언함 */
    GamePathfinder finder;
} ExpansionBot;

/* 코어와 같은 중심 격자 간 최단 맨해튼 거리입니다. */
static int center_distance(const CoreBuildingView *a, const CoreBuildingView *b) { /* 중심 거리 관련 처리를 수행함 */
    int al = a->x + (a->w - 1) / 2, ar = a->x + a->w / 2, at = a->y + (a->h - 1) / 2, ab = a->y + a->h / 2;
    int bl = b->x + (b->w - 1) / 2, br = b->x + b->w / 2, bt = b->y + (b->h - 1) / 2, bb = b->y + b->h / 2; /* bl: 초기값으로 b->x + (b->w - 1) / 2, br = b->x + b->w / 2, bt = b->y + (b->h - 1) / 2, … 이용 */
    int dx = al > br ? al - br : bl > ar ? bl - ar : 0, dy = at > bb ? at - bb : bt > ab ? bt - ab : 0;
    return dx + dy; /* dx + dy 반환 */
}
static int trade_level(int type) { /* 거래 level 관련 처리를 수행함 */
    return type == CORE_BLD_STALL ? 1 : type == CORE_BLD_MARKET ? 2 : type == CORE_BLD_TRADING_POST ? 3 : 0; /* type == CORE_BLD_STALL ? 1 : type == CORE_BLD_MARKET ? 2 : type == CORE_B… 반환 */
}
static int logging_stock(const ExpansionBot *bot, const CoreBuildingView *b) { /* logging 재고 관련 처리를 수행함 */
    CoreExpansionBuildingInfo info; /* 정보(info) 저장 공간을 선언함 */
    int total = 0;
    (void)core_expansion_building_info(b->type, &info);
    for (int y = b->y + b->h / 2 - info.radius; y <= b->y + b->h / 2 + info.radius; y++) /* int y = b->y + b->h / 2 - info.radi…부터 y <= b->y + b->h / 2 + info.radius 동안 반복함 */
        for (int x = b->x + b->w / 2 - info.radius; x <= b->x + b->w / 2 + info.radius; x++) {
            if (x < 0 || y < 0 || x >= bot->summary.map_width || y >= bot->summary.map_height ||
                abs(x - b->x - b->w / 2) + abs(y - b->y - b->h / 2) > info.radius) /* 정수의 절댓값을 구함 */
                continue;
            const CoreExpansionTileView *t = &bot->tiles[y * bot->summary.map_width + x];
            if (t->tree_kind >= 1 && t->tree_kind <= 4 && /* t->tree_kind >= 1 && t->tree_kind <= 4 && 조건에 따라 분기함 */
                t->tree_age >= (int[]){16000, 28000, 48000, 72000}[t->tree_kind - 1])
                total += t->tree_logs_milli; /* 합계(total): t의 나무 원목 천분단위(tree_logs_milli) 더함 */
        }
    return total; /* 합계(total) 반환 */
}
static int count_type(const ExpansionBot *bot, int type) { /* 개수 종류 관련 처리를 수행함 */
    int i, count = 0; /* int i, count: 0 저장 */
    for (i = 0; i < bot->buildings_count; i++) {
        const CoreBuildingView *b = &bot->buildings[i];
        if (b->state == CORE_BSTATE_RUINED) /* b->state == CORE_BSTATE_RUINED 조건에 따라 분기함 */
            continue;
        if (type == CORE_BLD_LOGGING_SITE && b->type == type && b->state == CORE_BSTATE_ACTIVE &&
            logging_stock(bot, b) < 4000) /* logging 재고 처리에 logging_stock 함수를 이용함 */
            continue;
        count += trade_level(type)
                     ? trade_level(bot->buildings[i].type) >= trade_level(type) /* 삼항 조건식의 조건별 대체값을 이어 선택함 */
                     : bot->buildings[i].type == type && bot->buildings[i].state != CORE_BSTATE_RUINED;
    }
    return count; /* 개수(count) 반환 */
}
static int occupied(const ExpansionBot *bot, int x, int y) { /* occupied 함수의 처리 범위를 정의함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < bot->buildings_count; i++) {
        const CoreBuildingView *b = &bot->buildings[i];
        if (x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h) /* x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h 조건에 따라 분기함 */
            return b->id;
    }
    return 0; /* 0 반환 */
}
static int afford(const ExpansionBot *bot, int type) { /* afford 함수의 처리 범위를 정의함 */
    CoreBuildingDefView def; /* def 저장 공간을 선언함 */
    int r;
    if (core_get_building_def(bot->world, type, &def) != CORE_OK || !def.available)
        return 0; /* 0 반환 */
    for (r = 0; r < 15; r++)
        if (bot->summary.resources[r] < def.cost[r])
            return 0; /* 0 반환 */
    return 1;
}
static int connect(ExpansionBot *bot, int x, int y, int reserve) { /* connect 함수의 처리 범위를 정의함 */
    GamePath path = {0};
    int rc, i;
    bot->finder.normal_cost = 100; /* bot->finder.normal_cost: 100 저장 */
    rc = game_path_find(&bot->finder, bot->cost, bot->summary.map_width, bot->summary.map_height,
                        bot->summary.keep_x, bot->summary.keep_y + 2, x, y, 0, &path);
    if (rc <= 0) { /* rc <= 0 조건에 따라 분기함 */
        game_path_free(&path);
        return 0; /* 0 반환 */
    }
    for (i = 0; i < path.count; i++) {
        int cell = path.cells[i], xx = cell % bot->summary.map_width, yy = cell / bot->summary.map_width; /* 칸(cell): 초기값으로 path.cells[i], xx = cell % bot->summary.map_width, yy = cell / bot->summa… 이용 */
        int32_t id = 0, reason = 0;
        CoreSummaryView live;
        (void)core_get_summary(bot->world, &live); /* 월드 요약을 출력 구조체로 읽음 */
        if (live.resources[CORE_RES_LOGS] <= reserve)
            break;
        if (!occupied(bot, xx, yy)) /* !occupied(bot, xx, yy) 조건에 따라 분기함 */
            (void)core_place_rotated(bot->world, CORE_BLD_ROAD, xx, yy, 0, &id, &reason);
    }
    game_path_free(&path); /* 이동경로 처리를 해제함 (game_path_free) */
    return 1;
}
static int build(ExpansionBot *bot, int type) { /* build 함수의 처리 범위를 정의함 */
    CoreExpansionBuildingInfo info;
    int radius, dx, dy, best = -100000, bx = 0, by = 0;
    CorePlacementView preview; /* 미리보기(preview) 저장 공간을 선언함 */
    if (!afford(bot, type))
        return 0;
    if (trade_level(type)) /* trade_level(type) 조건에 따라 분기함 */
        for (int i = 0; i < bot->buildings_count; i++) {
            CoreBuildingView *b = &bot->buildings[i];
            int existing = trade_level(b->type); /* existing: 초기값으로 trade_level 반환값 이용 */
            if (!existing)
                continue;
            if (existing >= trade_level(type)) /* existing >= trade_level(type) 조건에 따라 분기함 */
                return 0;
            int32_t count = 0;
            if (core_demolish(bot->world, b->id) != CORE_OK) /* core_demolish(bot->world, b->id) != CORE_OK 조건에 따라 분기함 */
                return 0;
            (void)core_get_summary(bot->world, &bot->summary);
            (void)core_copy_buildings(bot->world, bot->buildings, bot->summary.building_count + 32, &count); /* 건물목록 처리를 복사함 (core_copy_buildings) */
            bot->buildings_count = count;
            (void)core_copy_cost_grid(bot->world, bot->cost, bot->cells, NULL);
            for (int j = 0; j < count; j++) { /* int j = 0부터 j < count 동안 반복함 */
                const CoreBuildingView *other = &bot->buildings[j];
                if (other->kind_flags & CORE_EXP_GATE)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                for (int y = other->y; y < other->y + other->h; y++)
                    for (int x = other->x; x < other->x + other->w; x++)
                        bot->cost[y * bot->summary.map_width + x] = 0; /* bot->cost[y * bot->summary.map_width + x]: 0 저장 */
            }
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    (void)core_expansion_building_info(type, &info);
    for (radius = 3; radius <= 24; radius++) /* radius = 3부터 radius <= 24 동안 반복함 */
        for (dy = -radius; dy <= radius; dy++)
            for (dx = -radius; dx <= radius; dx++) {
                int x = bot->summary.keep_x + dx, y = bot->summary.keep_y + dy, score = 1000 - radius * 20, /* 가로좌표(x): 초기값으로 bot->summary.keep_x + dx, y = bot->summary.keep_y + dy, score = 1000 - ra… 이용 */
                    xx, yy, valid = 1;
                if (abs(dx) != radius && abs(dy) != radius)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (bot_fortification_reserved(&bot->fort, x, y, info.w, info.h))
                    continue;
                if (x < 2 || y < 2 || x + info.w >= bot->summary.map_width - 1 || /* x < 2 || y < 2 || x + info.w >= bot->summary.map_width - 1 || 조건에 따라 분기함 */
                    y + info.h >= bot->summary.map_height - 1)
                    continue;
                for (yy = y; yy < y + info.h; yy++) /* yy = y부터 yy < y + info.h 동안 반복함 */
                    for (xx = x; xx < x + info.w; xx++)
                        if (occupied(bot, xx, yy) || !bot->cost[yy * bot->summary.map_width + xx])
                            valid = 0; /* 유효여부(valid): 0 저장 */
                if (!valid)
                    continue;
                (void)core_can_place_rotated(bot->world, type, x, y, 0, &preview); /* place rotated 처리를 가능 여부를 판정함 (core_can_place_rotated) */
                if (preview.result != CORE_PLACE_OK && preview.result != CORE_PLACE_UNREACHABLE &&
                    preview.result != CORE_PLACE_NOT_VISIBLE)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (preview.result == CORE_PLACE_NOT_VISIBLE)
                    score -= 50000;
                if (y + info.h >= bot->summary.map_height || occupied(bot, x + info.w / 2, y + info.h) || /* y + info.h >= bot->summary.map_height || occupied(bot, x + info.w / 2, y + info.h) || 조건에 따라 분기함 */
                    !bot->cost[(y + info.h) * bot->summary.map_width + x + info.w / 2])
                    continue;
                if (type == CORE_BLD_LOGGING_SITE || type == CORE_BLD_LUMBER || type == CORE_BLD_QUARRY || /* type == CORE_BLD_LOGGING_SITE || type == CORE_BLD_LUMBER || type == CORE_BLD_QUARRY || 조건에 따라 분기함 */
                    type == CORE_BLD_MINE) {
                    for (yy = y + info.h / 2 - info.radius; yy <= y + info.h / 2 + info.radius; yy++)
                        for (xx = x + info.w / 2 - info.radius; xx <= x + info.w / 2 + info.radius; xx++) /* xx = x + info.w / 2 - info.radius부터 xx <= x + info.w / 2 + info.radius 동안 반복함 */
                            if (xx >= 0 && yy >= 0 && xx < bot->summary.map_width &&
                                yy < bot->summary.map_height) {
                                CoreExpansionTileView *tile = &bot->tiles[yy * bot->summary.map_width + xx]; /* 타일 정보(tile): 초기값으로 &bot->tiles[yy * bot->summary.map_width + xx] 이용 */
                                if (abs(xx - (x + info.w / 2)) + abs(yy - (y + info.h / 2)) > info.radius ||
                                    (xx >= x && xx < x + info.w && yy >= y && yy < y + info.h))
                                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                                if (info.job_field == 1 && tile->tree_kind >= 1 && tile->tree_kind <= 4 &&
                                    tile->tree_logs_milli > 0 &&
                                    tile->tree_age >= /* if의 조건식에 tile->tree_age >= 항목을 결합함 */
                                        (int[]){16000, 28000, 48000, 72000}[tile->tree_kind - 1])
                                    score += 300;
                                if (info.job_field == 2 && tile->ore_milli > 0) /* info.job_field == 2 && tile->ore_milli > 0 조건에 따라 분기함 */
                                    score += 150; /* 점수(score): 150 더함 */
                            }
                }
                if (info.residents && bot_fortification_inside(&bot->fort, x, y, info.w, info.h, 0)) /* info.residents && bot_fortification_inside(&bot->fort, x, y, info.w, info.h, 0) 조건에 따라 분기함 */
                    score += 1200;
                else if (info.residents && bot_fortification_inside(&bot->fort, x, y, info.w, info.h, 1))
                    score += 400; /* 점수(score): 400 더함 */
                if (type == CORE_BLD_OUTPOST) {
                    int b;
                    for (b = 0; b < bot->buildings_count; b++) /* b = 0부터 b < bot->buildings_count 동안 반복함 */
                        if (bot->buildings[b].type == CORE_BLD_LOGGING_SITE) {
                            int d =
                                abs(bot->buildings[b].door_x - x) + abs(bot->buildings[b].door_y - (y + 1)); /* 정수의 절댓값을 구함 */
                            score -= d * 100;
                            if (d <= 4)
                                score += 4000; /* 점수(score): 4000 더함 */
                        }
                }
                if (type == CORE_BLD_WELL) { /* type == CORE_BLD_WELL 조건에 따라 분기함 */
                    int h;
                    for (h = 0; h < bot->buildings_count; h++) {
                        const CoreBuildingView *home = &bot->buildings[h]; /* 건물 조회값(home): 초기값으로 &bot->buildings[h] 이용 */
                        int j, supplied = 0;
                        if (!home->resident_slots || home->state == CORE_BSTATE_RUINED)
                            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                        for (j = 0; j < bot->buildings_count; j++) {
                            const CoreBuildingView *well = &bot->buildings[j];
                            if ((well->type == CORE_BLD_WELL || well->type == CORE_BLD_WATER_TOWER) && /* (well->type == CORE_BLD_WELL || well->type == CORE_BLD_WATER_TOWER) && 조건에 따라 분기함 */
                                well->state != CORE_BSTATE_RUINED &&
                                center_distance(well, home) <=
                                    (well->type == CORE_BLD_WATER_TOWER ? 14 : 8)) { /* center_distance 호출의 후속 인자를 지정함: (well->type == CORE_BLD_WATER_TOWER ? 14 : 8)) { */
                                supplied = 1;
                                break; /* 현재 반복 또는 선택 분기를 종료함 */
                            }
                        }
                        CoreBuildingView candidate = {0}; /* 건물 조회값(candidate): 모든 필드를 0으로 초기화함 */
                        candidate.x = x;
                        candidate.y = y;
                        candidate.w = candidate.h = 1; /* candidate의 너비(w): candidate.h = 1 저장 */
                        if (!supplied && center_distance(home, &candidate) <= 8)
                            score += 2000 + home->residents * 200; /* 점수(score): 2000 + home->residents * 200 더함 */
                    }
                }
                if (score > best) { /* score > best 조건에 따라 분기함 */
                    best = score;
                    bx = x;
                    by = y; /* by: 세로좌표(y) 저장 */
                }
                /* 우물은 물을 못 받는 집 가까이(가산점 2000 이상)를 찾을 때까지 더 멀리 봅니다. 예전에는
                   반경 9에서 멈춰 먼 집을 돕지 못하는 우물을 날마다 성채 옆에 지었습니다. */
                if (best > 0 && radius > 8 && (type != CORE_BLD_WELL || best >= 2000))
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
    if (best == -100000)
        return 0; /* 0 반환 */
    /* 연결 도로가 앞으로 세울 건물의 점유 칸을 가로지르지 않게 우회시킵니다. */
    for (int y = by; y < by + info.h; y++)
        for (int x = bx; x < bx + info.w; x++)
            bot->cost[y * bot->summary.map_width + x] = 0; /* bot->cost[y * bot->summary.map_width + x]: 0 저장 */
    (void)connect(bot, bx + info.w / 2, by + info.h, 6);
    (void)core_can_place_rotated(bot->world, type, bx, by, 0, &preview);
    if (preview.result == CORE_PLACE_NOT_VISIBLE) { /* preview.result == CORE_PLACE_NOT_VISIBLE 조건에 따라 분기함 */
        (void)connect(bot, bx - 1, by, 6);
        (void)connect(bot, bx + info.w, by, 6);
        (void)connect(bot, bx - 1, by + info.h - 1, 6); /* connect 함수를 호출함 */
        (void)connect(bot, bx + info.w, by + info.h - 1, 6);
    }
    { /* 순서에 맞춰 { 초기 데이터를 배치함 */
        int32_t id = 0, reason = 0;
        return core_place_rotated(bot->world, type, bx, by, 0, &id, &reason) == CORE_OK; /* core_place_rotated(bot->world, type, bx, by, 0, &id, &reason) == CORE_OK 반환 */
    }
}
static int fortify(ExpansionBot *bot, int ring) { /* fortify 함수의 처리 범위를 정의함 */
    const int *bounds = bot->fort.bounds[ring];
    int pass, x, y, placed = 0, pending_gates = 0, reserve = ring ? 6 : 4;
    if (!bot->fort.valid[ring]) /* !bot->fort.valid[ring] 조건에 따라 분기함 */
        return 0;
    /* 첫 보호구역 이후에는 필수시설용 원목을 성벽 확장에 모두 쓰지 않습니다. */
    if (bot->summary.protected_area >= 25) {
        CoreRankRequirementView rows[24];
        int n = core_expansion_rank_requirements(bot->world, rows, 24); /* n: 초기값으로 core_expansion_rank_requirements 반환값 이용 */
        for (int r = 0; r < n; r++)
            if (rows[r].kind == 2 && !rows[r].satisfied)
                for (int k = 0; k < rows[r].type_count; k++) { /* int k = 0부터 k < rows[r].type_count 동안 반복함 */
                    int type = rows[r].types[k];
                    CoreExpansionBuildingInfo info;
                    if (!count_type(bot, type) && core_expansion_building_info(type, &info) == CORE_OK && /* !count_type(bot, type) && core_expansion_building_info(type, &info) == CORE_OK && 조건에 따라 분기함 */
                        info.cost[CORE_RES_LOGS] > reserve)
                        reserve = info.cost[CORE_RES_LOGS]; /* reserve: info.cost[CORE_RES_LOGS] 저장 */
                }
    }
    for (pass = 0; pass < 2 && placed < 10; pass++) { /* pass = 0부터 pass < 2 && placed < 10 동안 반복함 */
        for (y = bounds[1]; y <= bounds[3] && placed < 10; y++)
            for (x = bounds[0]; x <= bounds[2] && placed < 10; x++) {
                int gate, owner, type, rot = 0; /* int gate, owner, type, rot: 0 저장 */
                int32_t id = 0, reason = 0;
                CoreSummaryView live;
                CorePlacementView preview; /* 미리보기(preview) 저장 공간을 선언함 */
                if (!bot_fortification_boundary(&bot->fort, x, y, ring))
                    continue;
                gate = ((x == bounds[0] || x == bounds[2]) && y == bot->summary.keep_y) || /* 성문(gate): ((x == bounds[0] || x == bounds[2]) && y == bot->summary.keep_y) || 저장 */
                       ((y == bounds[1] || y == bounds[3]) && x == bot->summary.keep_x);
                gate |= bot->roads[y * bot->summary.map_width + x] != 0;
                if (!gate) { /* 성문(gate) 중 0 또는 널인 값이 있는지 확인함 */
                    (void)core_can_place_rotated(bot->world, CORE_BLD_PALISADE, x, y, 0, &preview);
                    gate = preview.result == CORE_PLACE_BLOCKS_DOOR; /* 성문(gate): preview.result == CORE_PLACE_BLOCKS_DOOR 저장 */
                }
                if (gate != (pass == 0))
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                owner = occupied(bot, x, y);
                if (owner) {
                    int i; /* i 저장 공간을 선언함 */
                    for (i = 0; i < bot->buildings_count; i++)
                        if (bot->buildings[i].id == owner && bot->buildings[i].state == CORE_BSTATE_RUINED)
                            (void)core_repair(bot->world, owner, &reason); /* core_repair 함수를 호출함 */
                    continue;
                }
                (void)core_get_summary(bot->world, &live); /* 월드 요약을 출력 구조체로 읽음 */
                CoreBuildingDefView def;
                type = gate ? CORE_BLD_PALISADE_GATE : CORE_BLD_PALISADE;
                (void)core_get_building_def(bot->world, type, &def); /* 건물 def 처리를 조회함 (core_get_building_def) */
                if (live.resources[CORE_RES_LOGS] < def.cost[CORE_RES_LOGS] + reserve) {
                    pending_gates |= gate;
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                }
                type = gate ? CORE_BLD_PALISADE_GATE : CORE_BLD_PALISADE;
                if (gate && (x == bounds[0] || x == bounds[2])) /* gate && (x == bounds[0] || x == bounds[2]) 조건에 따라 분기함 */
                    rot = 1;
                (void)core_can_place_rotated(bot->world, type, x, y, rot, &preview);
                if (preview.result == CORE_PLACE_BLOCKS_DOOR) { /* preview.result == CORE_PLACE_BLOCKS_DOOR 조건에 따라 분기함 */
                    type = CORE_BLD_PALISADE_GATE;
                    gate = 1;
                    (void)core_can_place_rotated(bot->world, type, x, y, rot, &preview); /* place rotated 처리를 가능 여부를 판정함 (core_can_place_rotated) */
                }
                if (preview.result == CORE_PLACE_OK) {
                    if (core_place_rotated(bot->world, type, x, y, rot, &id, &reason) == CORE_OK) /* core_place_rotated(bot->world, type, x, y, rot, &id, &reason) == CORE_OK 조건에 따라 분기함 */
                        placed++;
                } else if (preview.result == CORE_PLACE_UNREACHABLE ||
                           preview.result == CORE_PLACE_NOT_VISIBLE) { /* if의 조건식에 preview.result == CORE_PLACE_NOT_VISIBLE) { 항목을 결합함 */
                    int xx = x == bounds[0] ? x + 1 : x == bounds[2] ? x - 1 : x;
                    int yy = y == bounds[1] ? y + 1 : y == bounds[3] ? y - 1 : y;
                    if (preview.result == CORE_PLACE_NOT_VISIBLE || /* preview.result == CORE_PLACE_NOT_VISIBLE || 조건에 따라 분기함 */
                        !bot->tiles[y * bot->summary.map_width + x].explored) {
                        /* 일반 도로를 연장해 다음 시야 갱신에서 경계를 발견합니다. */
                        (void)connect(bot, x, y, def.cost[CORE_RES_LOGS]);
                    } else
                        (void)connect(bot, xx, yy, 6); /* connect 함수를 호출함 */
                    pending_gates |= gate;
                } else
                    pending_gates |= gate; /* 대기항목 성문(pending_gates): 성문(gate) 비트 표식을 합침 */
            }
        /* 비싼 문을 모으는 동안 싼 벽이 잔고를 먼저 쓰는 영구 지연을 막습니다. */
        if (!pass && pending_gates)
            break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    return placed; /* placed 반환 */
}
static int needs_well(const ExpansionBot *bot) { /* 욕구 well 관련 처리를 수행함 */
    int i, j; /* i·j 저장 공간을 선언함 */
    for (i = 0; i < bot->buildings_count; i++) {
        const CoreBuildingView *home = &bot->buildings[i];
        int supplied = 0; /* supplied: 초기값으로 0 이용 */
        if (!home->resident_slots || home->state == CORE_BSTATE_RUINED)
            continue;
        for (j = 0; j < bot->buildings_count; j++) { /* j = 0부터 j < bot->buildings_count 동안 반복함 */
            const CoreBuildingView *well = &bot->buildings[j];
            if ((well->type == CORE_BLD_WELL || well->type == CORE_BLD_WATER_TOWER) &&
                well->state != CORE_BSTATE_RUINED && /* if의 조건식에 well->state != CORE_BSTATE_RUINED && 항목을 결합함 */
                center_distance(well, home) <= (well->type == CORE_BLD_WATER_TOWER ? 14 : 8)) {
                supplied = 1;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        }
        if (!supplied) /* supplied 중 0 또는 널인 값이 있는지 확인함 */
            return 1;
    }
    /* 모든 집이 우물 반경 안이면 용량만 봅니다. 우물·급수탑 용량이 영구 주민을 이미 덮는데도 모자라면
       집 없는 주민 때문이므로 우물을 더 지어도 해결되지 않습니다. */
    int capacity = 0;
    for (i = 0; i < bot->buildings_count; i++)
        if (bot->buildings[i].state == CORE_BSTATE_ACTIVE) /* bot->buildings[i].state == CORE_BSTATE_ACTIVE 조건으로 완공·가동 상태를 구분함 */
            capacity += bot->buildings[i].type == CORE_BLD_WELL          ? 18
                        : bot->buildings[i].type == CORE_BLD_WATER_TOWER ? 60
                                                                         : 0; /* if의 조건식에 : 0 항목을 결합함 */
    return bot->summary.water_served < bot->summary.permanent_population &&
           capacity < bot->summary.permanent_population; /* if의 조건식에 capacity < bot->summary.permanent_population 항목을 결합함 */
}
static void staffing(ExpansionBot *bot) { /* staffing 함수의 처리 범위를 정의함 */
    int priorities[48], n = 0, i, j; /* int priorities[48], n: 0, i, j 저장 */
    priorities[n++] = CORE_BLD_LOGGING_SITE;
    priorities[n++] = CORE_BLD_OUTPOST;
    if (bot->summary.resources[CORE_RES_LOGS] < 40 && bot->summary.population >= 6) /* bot->summary.resources[CORE_RES_LOGS] < 40 && bot->summary.population >= 6 조건에 따라 분기함 */
        priorities[n++] = CORE_BLD_LOGGING_SITE;
    if (bot->summary.population >= 7 || bot->summary.resources[CORE_RES_FOOD] > 120)
        priorities[n++] = count_type(bot, CORE_BLD_TRADING_POST) ? CORE_BLD_TRADING_POST /* priorities[n++]: count_type(bot, CORE_BLD_TRADING_POST) ? CORE_BLD_TRADING_POST 저장 */
                          : count_type(bot, CORE_BLD_MARKET)     ? CORE_BLD_MARKET
                                                                 : CORE_BLD_STALL;
    if (bot->summary.raid_id || bot->summary.population >= 12) /* bot->summary.raid_id || bot->summary.population >= 12 조건에 따라 분기함 */
        priorities[n++] = CORE_BLD_BARRACKS;
    priorities[n++] = CORE_BLD_GATHERER;
    priorities[n++] = CORE_BLD_GARDEN; /* priorities[n++]: 코어 bld garden(CORE_BLD_GARDEN) 저장 */
    if (bot->summary.season < 2) {
        priorities[n++] = CORE_BLD_CROPLAND;
        priorities[n++] = CORE_BLD_FARM; /* priorities[n++]: 코어 bld 농장(CORE_BLD_FARM) 저장 */
    }
    if (bot->summary.resources[CORE_RES_WOOD] < 35 && bot->summary.resources[CORE_RES_LOGS] > 15)
        priorities[n++] = CORE_BLD_SAWMILL; /* priorities[n++]: 코어 bld sawmill(CORE_BLD_SAWMILL) 저장 */
    if (bot->summary.resources[CORE_RES_STONE] < 35)
        priorities[n++] = CORE_BLD_QUARRY;
    priorities[n++] = CORE_BLD_LUMBER; /* priorities[n++]: 코어 bld lumber(CORE_BLD_LUMBER) 저장 */
    priorities[n++] = CORE_BLD_HEALER;
    priorities[n++] = CORE_BLD_BATHHOUSE;
    if (bot->summary.resources[CORE_RES_CLAY] < 30) /* bot->summary.resources[CORE_RES_CLAY] < 30 조건에 따라 분기함 */
        priorities[n++] = CORE_BLD_CLAY_PIT;
    priorities[n++] = CORE_BLD_MINE;
    priorities[n++] = CORE_BLD_SMELTER; /* priorities[n++]: 코어 bld smelter(CORE_BLD_SMELTER) 저장 */
    priorities[n++] = CORE_BLD_KILN;
    priorities[n++] = CORE_BLD_LIBRARY;
    priorities[n++] = CORE_BLD_MARKET; /* priorities[n++]: 코어 bld 거래소(CORE_BLD_MARKET) 저장 */
    priorities[n++] = CORE_BLD_OUTPOST;
    priorities[n++] = CORE_BLD_TOWER;
    priorities[n++] = CORE_BLD_BARRACKS; /* priorities[n++]: 코어 bld barracks(CORE_BLD_BARRACKS) 저장 */
    int *desired = (int *)calloc((size_t)bot->villagers_count, sizeof(int));
    int *assigned = (int *)calloc((size_t)bot->buildings_count, sizeof(int));
    if (!desired || !assigned) { /* desired·assigned 중 0 또는 널인 값이 있는지 확인함 */
        free(desired);
        free(assigned);
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (i = 0; i < bot->buildings_count; i++) {
        CoreBuildingView *b = &bot->buildings[i]; /* 건물 조회값(b): 초기값으로 &bot->buildings[i] 이용 */
        if (b->worker_slots)
            (void)core_set_auto_assign(bot->world, b->id, 0);
        /* 전투 중 담당자를 매일 해제하여 교대·공격을 초기화하지 않습니다. */
        for (j = 0; j < bot->villagers_count; j++)
            if (bot->villagers[j].workplace_id == b->id &&
                (bot->villagers[j].id == b->combat_guard_id || /* if의 조건식에 (bot->villagers[j].id == b->combat_guard_id || 항목을 결합함 */
                 (bot->summary.raid_id && (b->type == CORE_BLD_BARRACKS || b->type == CORE_BLD_GARRISON)))) {
                desired[j] = b->id;
                assigned[i]++; /* assigned[i]를 1 증가시킴 */
            }
    }
    /* 목표 배치를 먼저 정하고 바뀐 사람만 이동시켜 실제 근무·야간 적응을 유지합니다. */
    for (int pass = 0; pass < 5; pass++)
        for (i = 0; i < n; i++)
            for (j = 0; j < bot->buildings_count; j++) { /* j = 0부터 j < bot->buildings_count 동안 반복함 */
                CoreBuildingView *b = &bot->buildings[j];
                if (b->type != priorities[i] || b->state != CORE_BSTATE_ACTIVE || b->worker_slots <= pass ||
                    assigned[j] >= b->worker_slots) /* if의 조건식에 assigned[j] >= b->worker_slots) 항목을 결합함 */
                    continue;
                if (b->type == CORE_BLD_LOGGING_SITE && logging_stock(bot, b) < 1000)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (pass > 0 && b->type != CORE_BLD_GARDEN && b->type != CORE_BLD_CROPLAND &&
                    b->type != CORE_BLD_FARM && b->type != CORE_BLD_LOGGING_SITE)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                int best = -1, score = -1;
                for (int k = 0; k < bot->villagers_count; k++) {
                    CoreVillagerView *v = &bot->villagers[k]; /* 주민 조회값(v): 초기값으로 &bot->villagers[k] 이용 */
                    int32_t value = 0;
                    if (desired[k] || v->incoming || v->state == CORE_VS_LEAVING ||
                        (b->type == CORE_BLD_HEALER && v->intellect < 4)) /* if의 조건식에 (b->type == CORE_BLD_HEALER && v->intellect < 4)) 항목을 결합함 */
                        continue;
                    if (core_expansion_efficiency(bot->world, v->id, b->type, &value) != CORE_OK)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    /* 작은 효율 차이 때문에 매일 서로의 일자리를 바꾸지 않습니다. */
                    if (v->workplace_id == b->id)
                        value += 15;
                    if (value > score) { /* value > score 조건에 따라 분기함 */
                        best = k;
                        score = value; /* 점수(score): 값(value) 저장 */
                    }
                }
                if (best >= 0) { /* best >= 0 조건에 따라 분기함 */
                    desired[best] = b->id;
                    assigned[j]++; /* assigned[j]를 1 증가시킴 */
                }
            }
    for (i = 0; i < bot->villagers_count; i++) /* i = 0부터 i < bot->villagers_count 동안 반복함 */
        if (desired[i] != bot->villagers[i].workplace_id && bot->villagers[i].workplace_id)
            (void)core_unassign_worker(bot->world, bot->villagers[i].id);
    for (i = 0; i < bot->villagers_count; i++) /* i = 0부터 i < bot->villagers_count 동안 반복함 */
        if (desired[i] && desired[i] != bot->villagers[i].workplace_id)
            (void)core_assign_worker(bot->world, bot->villagers[i].id, desired[i]);
    free(desired); /* desired의 동적 메모리를 해제함 */
    free(assigned);
}
static void trade_quantity(CoreWorld *w, int resource, int units) { /* 거래 quantity 관련 처리를 수행함 */
    int direction = units < 0 ? -1 : 1;
    for (int n = abs(units); n > 0; n--) {
        CoreTradeQuote q; /* q 저장 공간을 선언함 */
        int32_t gold = 0, reason = 0;
        if (core_expansion_quote(w, resource, n * direction, &q) == CORE_OK && !q.reason &&
            core_trade(w, resource, n * direction, &gold, &reason) == CORE_OK) /* 거래 처리에 core_trade 함수를 이용함 */
            return; /* 현재 함수 처리를 끝냄 */
    }
}
void sim_expansion_bot_trade(CoreWorld *world) { /* sim 확장규칙 bot 거래 관련 처리를 수행함 */
    CoreSummaryView s;
    if (core_get_summary(world, &s) != CORE_OK || !s.ruleset)
        return; /* 현재 함수 처리를 끝냄 */
    CoreWanderingMerchantView merchant = {0};
    core_expansion_merchant_view(world, &merchant);
    if (merchant.state == CORE_MERCHANT_TRADING) /* merchant.state == CORE_MERCHANT_TRADING 조건에 따라 분기함 */
        for (int slot = 0; slot < merchant.offer_count; slot++) {
            CoreBarterRecipe recipe;
            if (core_expansion_barter_recipe(merchant.recipe_ids[slot], &recipe) != CORE_OK) /* core_expansion_barter_recipe(merchant.recipe_ids[slot], &recipe) != CORE_OK 조건에 따라 분기함 */
                continue;
            for (int use = 0; use < merchant.remaining[slot]; use++) {
                core_get_summary(world, &s); /* 월드 요약을 출력 구조체로 읽음 */
                int reserve = recipe.pay_resource == CORE_RES_FOOD    ? s.population * 6
                              : recipe.pay_resource == CORE_RES_LOGS  ? 25
                              : recipe.pay_resource == CORE_RES_HERBS ? 8 /* core_get_summary 호출의 후속 인자를 지정함: : recipe.pay_resource == CORE_RES_HERBS ? 8 */
                                                                      : 10;
                int useful = recipe.get_resource == CORE_RES_MANA ||
                             s.resources[recipe.get_resource] < /* core_get_summary 호출의 후속 인자를 지정함: s.resources[recipe.get_resource] < */
                                 (recipe.get_resource == CORE_RES_FOOD ? s.population * 8 : 30);
                if (!useful || recipe.benefit_bp <= 0 ||
                    s.resources[recipe.pay_resource] < recipe.pay_count + reserve) /* if의 조건식에 s.resources[recipe.pay_resource] < recipe.pay_count + reserve) 항목을 결합함 */
                    break;
                int32_t why = 0;
                if (core_expansion_merchant_trade(world, merchant.visit_id, recipe.id, /* core_expansion_merchant_trade(world, merchant.visit_id, recipe.id 조건에 따라 분기함 */
                                                  merchant.last_nonce + 1, &why) != CORE_OK)
                    break;
                merchant.last_nonce++; /* merchant의 마지막값 nonce(last_nonce)를 1 증가시킴 */
            }
        }
    core_get_summary(world, &s); /* 월드 요약을 출력 구조체로 읽음 */
    if (!s.market_open || s.market_limit <= s.market_used)
        return;
    if (s.resources[CORE_RES_HERBS] > 25) /* s.resources[CORE_RES_HERBS] > 25 조건에 따라 분기함 */
        trade_quantity(world, CORE_RES_HERBS, -10);
    else if (s.resources[CORE_RES_FOOD] > s.population * 10 + 100)
        trade_quantity(world, CORE_RES_FOOD, -10); /* 거래 quantity 처리에 trade_quantity 함수를 이용함 */
    (void)core_get_summary(world, &s);
    if (s.resources[CORE_RES_FOOD] < s.population * 3)
        trade_quantity(world, CORE_RES_FOOD, 20); /* 거래 quantity 처리에 trade_quantity 함수를 이용함 */
    (void)core_get_summary(world, &s);
    if (s.resources[CORE_RES_LOGS] < 20 && s.resources[CORE_RES_GOLD] > 30)
        trade_quantity(world, CORE_RES_LOGS, 10); /* 거래 quantity 처리에 trade_quantity 함수를 이용함 */
    (void)core_get_summary(world, &s);
    if (s.resources[CORE_RES_FOOD] < s.population * 6)
        trade_quantity(world, CORE_RES_FOOD, 10); /* 거래 quantity 처리에 trade_quantity 함수를 이용함 */
    const int resources[] = {CORE_RES_WOOD, CORE_RES_STONE, CORE_RES_CLAY,   CORE_RES_IRON_ORE,
                             CORE_RES_COAL, CORE_RES_IRON,  CORE_RES_LEATHER};
    for (int i = 0; i < 7; i++) { /* int i = 0부터 i < 7 동안 반복함 */
        (void)core_get_summary(world, &s);
        if (s.resources[resources[i]] < 10 && s.resources[CORE_RES_GOLD] > 90)
            trade_quantity(world, resources[i], 5); /* 거래 quantity 처리에 trade_quantity 함수를 이용함 */
    }
}
/* 성채 20칸 안에 공격적인 야생 포식자(사람을 먼저 공격하는 종)가 있는지 봅니다. 초소는 동물과 싸우지
   않으므로 사냥꾼 야영지가 있어야 밭 일꾼이 한 마리에게 차례로 쓰러지지 않습니다. */
static int predator_near(const ExpansionBot *bot) { /* predator 가까운거리 관련 처리를 수행함 */
    CoreAnimalView animals[512];
    int32_t count = 0; /* 개수(count): 초기값으로 0 이용 */
    if (core_expansion_copy_animals(bot->world, animals, 512, &count) != CORE_OK)
        return 0;
    for (int i = 0; i < count; i++) { /* int i = 0부터 i < count 동안 반복함 */
        CoreAnimalInfo info;
        if (animals[i].owner || core_expansion_animal_info(animals[i].kind, &info) != CORE_OK ||
            info.behavior != 2 || !info.attack) /* if의 조건식에 info.behavior != 2 || !info.attack) 항목을 결합함 */
            continue;
        if (abs(animals[i].x_milli / 1000 - bot->summary.keep_x) + abs(animals[i].y_milli / 1000 - bot->summary.keep_y) <=
            20) /* if의 조건식에 20) 항목을 결합함 */
            return 1;
    }
    return 0; /* 0 반환 */
}
/* 가공 재료를 만드는 시설입니다(목재 → 제재소, 벽돌 → 가마, 철괴 → 제련소, 돌 → 채석장). */
static int producer_of(int resource) { /* producer_of 함수의 처리 범위를 정의함 */
    return resource == CORE_RES_WOOD     ? CORE_BLD_SAWMILL
           : resource == CORE_RES_BRICKS ? CORE_BLD_KILN /* producer_of 함수의 후속 인자·출력 버퍼 형식을 지정함 */
           : resource == CORE_RES_IRON   ? CORE_BLD_SMELTER
           : resource == CORE_RES_STONE  ? CORE_BLD_QUARRY
                                         : -1; /* producer_of 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
/* 승급 UI와 같은 시설 OR 행을 읽어 현재 단계에 필요한 시설을 먼저 마련합니다. 가공 재료가 없어 지을 수
   없으면 그 재료를 만드는 시설부터 짓습니다(망루 → 목재 → 제재소). */
static int build_rank_need(ExpansionBot *bot) { /* build 등급 필요량 관련 처리를 수행함 */
    CoreRankRequirementView rows[24];
    int n = core_expansion_rank_requirements(bot->world, rows, 24); /* n: 초기값으로 core_expansion_rank_requirements 반환값 이용 */
    for (int i = 0; i < n; i++)
        if (rows[i].kind == 2 && !rows[i].satisfied)
            for (int k = 0; k < rows[i].type_count; k++) { /* int k = 0부터 k < rows[i].type_count 동안 반복함 */
                int type = rows[i].types[k];
                if (count_type(bot, type))
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (afford(bot, type) && build(bot, type))
                    return 1;
                CoreExpansionBuildingInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
                if (core_expansion_building_info(type, &info) != CORE_OK || info.rank > bot->summary.rank)
                    continue;
                for (int r = 0; r < CORE_RES_COUNT; r++) { /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
                    int maker = producer_of(r);
                    if (info.cost[r] > bot->summary.resources[r] && maker >= 0 && !count_type(bot, maker) &&
                        afford(bot, maker) && build(bot, maker)) /* afford 함수를 호출함 */
                        return 1; /* 1 반환 */
                }
            }
    return 0; /* 0 반환 */
}
int sim_expansion_bot_daily(CoreWorld *world) { /* sim 확장규칙 bot 처리를 하루 처리를 수행함 */
    ExpansionBot bot; /* bot 저장 공간을 선언함 */
    int32_t count = 0;
    int rc = CORE_OK, i;
    CoreExpansionRankView rank; /* 등급(rank) 저장 공간을 선언함 */
    memset(&bot, 0, sizeof(bot));
    bot.world = world;
    if (core_get_summary(world, &bot.summary) != CORE_OK || !bot.summary.ruleset) /* core_get_summary(world, &bot.summary) != CORE_OK || !bot.summary.ruleset 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    bot.cells = bot.summary.map_width * bot.summary.map_height;
    bot.buildings = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        (CoreBuildingView *)calloc((size_t)bot.summary.building_count + 32, sizeof(*bot.buildings));
    bot.villagers = (CoreVillagerView *)calloc((size_t)bot.summary.population + 8, sizeof(*bot.villagers));
    bot.tiles = (CoreExpansionTileView *)calloc((size_t)bot.cells, sizeof(*bot.tiles)); /* bot의 타일 정보(tiles): 0으로 채워 할당한 메모리 포인터 저장 */
    bot.cost = (uint8_t *)calloc((size_t)bot.cells, 1);
    bot.terrain = (uint8_t *)calloc((size_t)bot.cells, 1);
    bot.roads = (uint8_t *)calloc((size_t)bot.cells, 1); /* bot의 도로목록(roads): 0으로 채워 할당한 메모리 포인터 저장 */
    if (!bot.buildings || !bot.villagers || !bot.tiles || !bot.cost || !bot.terrain || !bot.roads) {
        rc = CORE_ERR_OUT_OF_MEMORY;
        goto done; /* done 지정된 분기 지점으로 이동함 */
    }
    (void)core_copy_buildings(world, bot.buildings, bot.summary.building_count + 32, &count);
    bot.buildings_count = count; /* bot의 건물목록 개수(buildings_count): 개수(count) 저장 */
    /* 습격 뒤 남은 폐허는 새 시설을 중복 건설하기 전에 정상 수리비로 복구합니다. */
    if (!bot.summary.raid_id) {
        for (i = 0; i < count; i++) {
            CoreBuildingView *b = &bot.buildings[i]; /* 건물 조회값(b): 초기값으로 &bot.buildings[i] 이용 */
            int32_t why = 0;
            if (b->state == CORE_BSTATE_RUINED && b->type != CORE_BLD_KEEP &&
                !(b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE))) /* if의 조건식에 !(b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE))) 항목을 결합함 */
                (void)core_repair(world, b->id, &why);
        }
        (void)core_get_summary(world, &bot.summary); /* 월드 요약을 출력 구조체로 읽음 */
        (void)core_copy_buildings(world, bot.buildings, bot.summary.building_count + 32, &count);
        bot.buildings_count = count; /* bot의 건물목록 개수(buildings_count): 개수(count) 저장 */
    }
    (void)core_copy_villagers(world, bot.villagers, bot.summary.population + 8, &count);
    bot.villagers_count = count; /* bot의 주민목록 개수(villagers_count): 개수(count) 저장 */
    (void)core_expansion_copy_tiles(world, bot.tiles, bot.cells);
    (void)core_copy_cost_grid(world, bot.cost, bot.cells, NULL);
    (void)core_copy_terrain(world, bot.terrain, bot.cells); /* 지형 처리를 복사함 (core_copy_terrain) */
    (void)core_copy_roads(world, bot.roads, bot.cells);
    if (!bot_fortification_plan(bot.terrain, bot.summary.map_width, bot.summary.map_height,
                                bot.summary.keep_x, bot.summary.keep_y, &bot.fort)) { /* if의 조건식에 bot.summary.keep_x, bot.summary.keep_y, &bot.fort)) { 항목을 결합함 */
        rc = CORE_ERR_OUT_OF_MEMORY;
        goto done; /* done 지정된 분기 지점으로 이동함 */
    }
    /* 길을 깔 경로는 야외 밭·우물의 점유 칸도 돌아갑니다. 주민의 보행 격자와 구별합니다. */
    for (i = 0; i < bot.buildings_count; i++) {
        const CoreBuildingView *b = &bot.buildings[i];
        int x, y; /* 가로좌표(x)·세로좌표(y) 저장 공간을 선언함 */
        if (b->kind_flags & CORE_EXP_GATE)
            continue;
        for (y = b->y; y < b->y + b->h; y++) /* y = b->y부터 y < b->y + b->h 동안 반복함 */
            for (x = b->x; x < b->x + b->w; x++)
                bot.cost[y * bot.summary.map_width + x] = 0; /* bot.cost[y * bot.summary.map_width + x]: 0 저장 */
    }
    if (bot.summary.rank >= 1) {
        /* 개척지 때 도로 없이 지은 주거도 일반 이주 전에 입구까지 연결합니다. */
        for (i = 0; i < bot.buildings_count; i++) {
            const CoreBuildingView *home = &bot.buildings[i];
            if (home->resident_slots && home->state == CORE_BSTATE_ACTIVE && /* home->resident_slots && home->state == CORE_BSTATE_ACTIVE && 조건으로 완공·가동 상태를 구분함 */
                !bot.roads[home->door_y * bot.summary.map_width + home->door_x]) {
                int32_t road_id = 0, road_reason = 0;
                (void)core_place_rotated(world, CORE_BLD_ROAD, home->door_x, home->door_y, 0, &road_id, /* rotated 처리를 배치함 (core_place_rotated) */
                                         &road_reason);
                (void)connect(&bot, home->door_x, home->door_y, 10); /* connect 함수를 호출함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    /* 하루에 하나씩 우선순위대로 짓되, 앞 단계가 자원·자리 부족으로 실패하면 다음 단계로 넘어갑니다.
       예전에는 else-if 사슬이라 원목이 없어 곡물 창고를 못 지으면 그날 다른 건설도 모두 멈췄습니다. */
    int built = 0, rank_now = bot.summary.rank, gated = rank_now >= 1 && bot.summary.protected_area < 25;
    if (!count_type(&bot, CORE_BLD_LOGGING_SITE))
        built = build(&bot, CORE_BLD_LOGGING_SITE); /* built: build 반환값 저장 */
    if (!built && !count_type(&bot, CORE_BLD_GATHERER))
        built = build(&bot, CORE_BLD_GATHERER);
    if (!built && count_type(&bot, CORE_BLD_GARDEN) < (bot.summary.population + 1) / 2) /* !built && count_type(&bot, CORE_BLD_GARDEN) < (bot.summary.population + 1) / 2 조건에 따라 분기함 */
        built = build(&bot, CORE_BLD_GARDEN);
    if (!built && !count_type(&bot, CORE_BLD_OUTPOST))
        built = build(&bot, CORE_BLD_OUTPOST); /* built: build 반환값 저장 */
    if (!built && bot.summary.housing_capacity <
                      (rank_now ? bot.summary.population + (bot.summary.protected_area >= 25 ? 4 : 0) : 8)) {
        int housing = rank_now >= 3 && afford(&bot, CORE_BLD_MANSION)   ? CORE_BLD_MANSION /* housing: 초기값으로 rank_now >= 3 && afford(&bot, CORE_BLD_MANSION) ? CORE_BLD_MANSION 이용 */
                      : rank_now >= 2 && afford(&bot, CORE_BLD_HOUSE)   ? CORE_BLD_HOUSE
                      : rank_now >= 1 && afford(&bot, CORE_BLD_COTTAGE) ? CORE_BLD_COTTAGE
                                                                        : CORE_BLD_SHACK; /* if의 조건식에 : CORE_BLD_SHACK 항목을 결합함 */
        built = build(&bot, housing);
    }
    if (!built && bot.summary.housing_capacity > 0 && needs_well(&bot) && afford(&bot, CORE_BLD_WELL)) /* !built && bot.summary.housing_capacity > 0 && needs_well(&bot) && afford(&bot, CORE_BLD_WELL) 조건에 따라 분기함 */
        built = build(&bot, CORE_BLD_WELL);
    if (!built && rank_now >= 1 && !count_type(&bot, CORE_BLD_STALL))
        built = build(&bot, rank_now >= 2 ? CORE_BLD_MARKET : CORE_BLD_STALL); /* built: build 반환값 저장 */
    if (!built && rank_now >= 1 && !count_type(&bot, CORE_BLD_GRANARY))
        built = build(&bot, CORE_BLD_GRANARY);
    if (!built && rank_now >= 1 && !count_type(&bot, CORE_BLD_HUNTER_CAMP) && /* !built && rank_now >= 1 && !count_type(&bot, CORE_BLD_HUNTER_CAMP) && 조건에 따라 분기함 */
        !count_type(&bot, CORE_BLD_BARRACKS) && predator_near(&bot))
        built = build(&bot, CORE_BLD_HUNTER_CAMP);
    /* 기본 식량·주거·물·저장 다음에는 다음 등급이 요구하는 시설(경작지·망루 등)과 그 재료 시설을 짓습니다. */
    if (!built && rank_now >= 1)
        built = build_rank_need(&bot);
    /* 첫 폐쇄가 끝날 때까지 가공·상급 시설로 원목을 분산하지 않습니다. */
    if (!built && rank_now >= 1 && !gated && !count_type(&bot, CORE_BLD_SAWMILL))
        built = build(&bot, CORE_BLD_SAWMILL);
    /* 판잣집(행복 −7)을 오두막(−2)으로 바꿉니다. 제재소 뒤에 두어 원목을 다 쓰지 않게 합니다. */
    if (!built && rank_now == 1 && !gated && count_type(&bot, CORE_BLD_COTTAGE) * 2 < bot.summary.population &&
        bot.summary.average_happiness < 52)
        built = build(&bot, CORE_BLD_COTTAGE); /* built: build 반환값 저장 */
    if (!built && rank_now >= 1 && !gated &&
        bot.summary.resource_capacity[CORE_RES_FOOD] < (bot.summary.population + 8) * 144 / 10 + 300)
        built = build(&bot, CORE_BLD_GRANARY); /* built: build 반환값 저장 */
    if (!built && rank_now >= 1 && !gated) {
        const int essentials[] = {
            CORE_BLD_GRANARY,        CORE_BLD_SAWMILL,  CORE_BLD_QUARRY,    CORE_BLD_CLAY_PIT, /* CORE_BLD_GRANARY, CORE_BLD_SAWMILL, CORE_BLD_QUARRY, CORE_BLD_CLAY_PIT 열거 항목을 정의함 */
            CORE_BLD_CROPLAND,       CORE_BLD_OUTPOST,  CORE_BLD_STALL,     CORE_BLD_LUMBER,
            CORE_BLD_KILN,           CORE_BLD_MINE,     CORE_BLD_SMELTER,   CORE_BLD_MARKET,
            CORE_BLD_LIBRARY,        CORE_BLD_BARRACKS, CORE_BLD_TOWER,     CORE_BLD_MAGE_TOWER, /* CORE_BLD_LIBRARY, CORE_BLD_BARRACKS, CORE_BLD_TOWER, CORE_BLD_MAGE_TOWER 열거 항목을 정의함 */
            CORE_BLD_CROSSBOW_TOWER, CORE_BLD_HEALER,   CORE_BLD_BATHHOUSE, CORE_BLD_WAREHOUSE};
        for (i = 0; !built && i < (int)(sizeof(essentials) / sizeof(essentials[0])); i++)
            if (!count_type(&bot, essentials[i]) && afford(&bot, essentials[i])) /* !count_type(&bot, essentials[i]) && afford(&bot, essentials[i]) 조건에 따라 분기함 */
                built = build(&bot, essentials[i]);
    }
    staffing(&bot); /* staffing 함수를 호출함 */
    (void)core_expansion_rank(world, &rank);
    if (rank.ready) {
        int32_t reason = 0; /* 사유(reason): 초기값으로 0 이용 */
        (void)core_rank_up(world, &reason);
    }
    if (bot.summary.housing_capacity >= (bot.summary.population < 6 ? bot.summary.population : 6) && /* bot.summary.housing_capacity >= (bot.summary.population < 6 ? bot.summary.population : 6) && 조건에 따라 분기함 */
        count_type(&bot, CORE_BLD_GARDEN) >= 2) {
        (void)fortify(&bot, 0);
        for (int ring = 1; ring < 4; ring++) /* int ring = 1부터 ring < 4 동안 반복함 */
            if (bot.summary.rank >= ring && bot.summary.protected_area >= (int[]){0, 25, 120, 300}[ring])
                (void)fortify(&bot, ring); /* fortify 함수를 호출함 */
    }
    {
        int required = (int[]){40, 42, 50, 58, 66, 75}[bot.summary.rank], tax = bot.summary.tax; /* required: 초기값으로 (int[]){40, 42, 50, 58, 66, 75}[bot.summary.rank], tax = bot.summary.tax 이용 */
        if (bot.summary.average_happiness < required && bot.summary.resources[CORE_RES_GOLD] > 120)
            tax = 1;
        else if (bot.summary.resources[CORE_RES_GOLD] < 80 && tax == 1) /* 앞 조건이 아니면 bot.summary.resources[CORE_RES_GOLD] < 80 && tax == 1 조건에 따라 분기함 */
            tax = 2;
        else if (bot.summary.average_happiness >= required + 10)
            tax = 3; /* 세금(tax): 3 저장 */
        else if (tax == 1 && bot.summary.average_happiness >= required + 5)
            tax = 2;
        else if (tax == 3 && bot.summary.average_happiness < required + 2) /* 앞 조건이 아니면 tax == 3 && bot.summary.average_happiness < required + 2 조건에 따라 분기함 */
            tax = 2;
        (void)core_expansion_set_tax(world, tax); /* 세금 처리를 설정함 (core_expansion_set_tax) */
    }
    if (bot.summary.rank >= 1 && bot.summary.research_active < 0 && count_type(&bot, CORE_BLD_LIBRARY))
        for (i = 0; i < 24; i++) { /* i = 0부터 i < 24 동안 반복함 */
            CoreResearchView view;
            int32_t reason = 0;
            if (core_get_research(world, i, &view) == CORE_OK && view.state == CORE_RSTATE_AVAILABLE && /* core_get_research(world, i, &view) == CORE_OK && view.state == CORE_RSTATE_AVAILABLE && 조건에 따라 분기함 */
                core_start_research(world, i, &reason) == CORE_OK)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
        }

done:
    game_pathfinder_free(&bot.finder); /* pathfinder 처리를 해제함 (game_pathfinder_free) */
    free(bot.buildings);
    free(bot.villagers);
    free(bot.tiles); /* bot의 타일 정보(tiles)의 동적 메모리를 해제함 */
    free(bot.cost);
    free(bot.terrain);
    free(bot.roads); /* bot의 도로목록(roads)의 동적 메모리를 해제함 */
    return rc;
}
