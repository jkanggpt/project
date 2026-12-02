/* expansion_economy.c — 실제 노동, 공유 자연자원, 연료와 가을 일괄 수확 */
#include "expansion.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static int labor(const World *w, const Building *b) { return expansion_labor_milli(w, b); } /* labor: expansion_labor_milli 반환값 반환 */
static int logistics_near(const World *w, const Building *b) { /* logistics 가까운거리 관련 처리를 수행함 */
    uint8_t *mark = w->grid.scratch_mark; /* 방문표식(mark): 초기값으로 w->grid.scratch_mark 이용 */
    int32_t *queue = w->grid.scratch_queue;
    int i, head = 0, tail = 0, start = grid_index(&w->grid, b->door_x, b->door_y), stores = 0;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
    for (i = 0; i < w->building_count; i++)
        if (w->buildings[i]->type == CORE_BLD_LOGISTICS && w->buildings[i]->state == CORE_BSTATE_ACTIVE)
            stores++; /* stores를 1 증가시킴 */
    if (!stores)
        return 0;
    memset(mark, 0, (size_t)w->expansion->cells); /* 방문표식(mark) 메모리를 0으로 채움 */
    mark[start] = 1;
    queue[tail++] = start;
    while (head < tail) { /* head < tail인 동안 반복함 */
        int p = queue[head++], k;
        for (i = 0; i < w->building_count; i++) {
            const Building *store = w->buildings[i]; /* 건물(store): 초기값으로 w->buildings[i] 이용 */
            if (store->type == CORE_BLD_LOGISTICS && store->state == CORE_BSTATE_ACTIVE &&
                grid_index(&w->grid, store->door_x, store->door_y) == p)
                return 1; /* 1 반환 */
        }
        if (mark[p] >= 16)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        for (k = 0; k < 4; k++) {
            int x = p % w->grid.width + dx[k], y = p / w->grid.width + dy[k], n;
            if (!grid_in_bounds(&w->grid, x, y)) /* 대상 칸이 지도 경계 안에 있는지 분기함 */
                continue;
            n = grid_index(&w->grid, x, y);
            if (!mark[n] && w->expansion->connected[n] && /* !mark[n] && w->expansion->connected[n] && 조건에 따라 분기함 */
                (w->grid.road[n] || w->grid.block[n] == GRID_BLOCK_GATE)) {
                mark[n] = (uint8_t)(mark[p] + 1);
                queue[tail++] = n; /* queue[tail++]: n 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return 0;
}
static int logistics(const World *w, const Building *b) { /* logistics 함수의 처리 범위를 정의함 */
    const ExpansionState *e = w->expansion;
    int p = grid_index(&w->grid, b->door_x, b->door_y), d = e->distance[p], value;
    if (expansion_spec(b->type)->rank == 0 && d < 0) /* expansion_spec(b->type)->rank == 0 && d < 0 조건에 따라 분기함 */
        return 100;
    if (d < 0)
        return 0; /* 0 반환 */
    value = d <= 20 ? 100 : d <= 50 ? 95 : d <= 80 ? 85 : 70;
    if (expansion_has_research(w, 3))
        value += 15; /* 값(value): 15 더함 */
    if (logistics_near(w, b))
        value += 20;
    return value > 100 ? 100 : value; /* value > 100 ? 100 : value 반환 */
}
static int local_bonus(const World *w, const Building *b) { /* local_bonus 함수의 처리 범위를 정의함 */
    if (expansion_spec(b->type)->field != 0) /* expansion_spec(b->type)->field != 0 조건에 따라 분기함 */
        return 100;
    for (int i = 0; i < w->building_count; i++) {
        const Building *a = w->buildings[i]; /* 건물(a): 초기값으로 w->buildings[i] 이용 */
        if (a->state == CORE_BSTATE_ACTIVE && a->operating && a->type == CORE_BLD_WINDMILL &&
            expansion_centers_distance(a, b) <= 10)
            return 125; /* 125 반환 */
    }
    return 100; /* 100 반환 */
}
static int room(const World *w, int resource) { /* room 함수의 처리 범위를 정의함 */
    int64_t value = (int64_t)eco_bank_limit(&w->bank, resource) * 1000 - expansion_bank_have(w, resource); /* 값(value): 초기값으로 해당 자원의 저장 상한 이용 */
    return value > INT32_MAX ? INT32_MAX : value < 0 ? 0 : (int)value;
}
static void logging(World *w, Building *b, int factor) { /* logging 함수의 처리 범위를 정의함 */
    int budget = (int)((int64_t)expansion_spec(b->type)->output[CORE_RES_LOGS] * factor / 1000);
    int radius = expansion_spec(b->type)->radius, count = 0;
    int *candidates = w->expansion->queue; /* 이주후보목록(candidates): 초기값으로 w->expansion->queue 이용 */
    if (budget > room(w, CORE_RES_LOGS))
        budget = room(w, CORE_RES_LOGS);
    for (int y = b->y - radius; y < b->y + b->h + radius; y++) /* int y = b->y - radius부터 y < b->y + b->h + radius 동안 반복함 */
        for (int x = b->x - radius; x < b->x + b->w + radius; x++) {
            if (!grid_in_bounds(&w->grid, x, y) || expansion_center_distance(b, x, y) > radius)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int p = grid_index(&w->grid, x, y);
            CoreExpansionTileView *t = &w->expansion->tiles[p];
            if (t->tree_kind > 0 && t->tree_logs_milli > 0 && /* t->tree_kind > 0 && t->tree_logs_milli > 0 && 조건에 따라 분기함 */
                t->tree_age >= core_expansion_tree_mature_age(t->tree_kind))
                candidates[count++] = p; /* candidates[count++]: p 저장 */
        }
    while (budget > 0 && count > 0) {
        int share = budget / count, remainder = budget % count, active = 0; /* share: 초기값으로 budget / count, remainder = budget % count, active = 0 이용 */
        int start = b->logging_cursor % count;
        for (int k = 0; k < count; k++) {
            int n = (start + k) % count; /* n: 초기값으로 (start + k) % count 이용 */
            CoreExpansionTileView *t = &w->expansion->tiles[candidates[n]];
            int take = share + (k < remainder);
            if (take > t->tree_logs_milli) /* take > t->tree_logs_milli 조건에 따라 분기함 */
                take = t->tree_logs_milli;
            take = expansion_bank_add_from_building(w, b, CORE_RES_LOGS, take, CORE_LEDGER_PRODUCTION);
            budget -= take; /* 예산(budget): take 뺌 */
            t->tree_logs_milli -= take;
            t->tree_used_milli += take;
            if (t->tree_kind == 4) /* t->tree_kind == 4 조건에 따라 분기함 */
                w->expansion->magic_logs_milli += take;
            if (!t->tree_logs_milli) {
                int kind = t->tree_kind; /* 종류(kind): 초기값으로 t의 나무 종류(tree_kind) 이용 */
                t->regrow_milli =
                    rng_range(&w->rng, (int[]){6, 9, 13, 12}[kind - 1], (int[]){12, 16, 24, 24}[kind - 1]) *
                    1000; /* rng_range 호출의 후속 인자를 지정함: 1000 */
                t->tree_age = 0;
                w->grid.terrain[candidates[n]] = CORE_TERRAIN_GRASS;
                if (rng_range(&w->rng, 0, 99) < (int[]){60, 30, 75, 75}[kind - 1]) /* rng_range(&w->rng, 0, 99) < (int[]){60, 30, 75, 75}[kind - 1] 조건에 따라 분기함 */
                    (void)expansion_bank_add_from_building(w, b, kind == 4 ? CORE_RES_HERBS : CORE_RES_FOOD,
                                             kind == 3 ? 4000 : 2000, CORE_LEDGER_PRODUCTION); /* expansion_bank_add_from_building 호출의 후속 인자를 지정함: kind == 3 ? 4000 : 2000, CORE_LEDGER_PRODUCTION) */
            }
        }
        for (int k = 0; k < count; k++) /* int k = 0부터 k < count 동안 반복함 */
            if (w->expansion->tiles[candidates[k]].tree_logs_milli > 0)
                candidates[active++] = candidates[k];
        count = active; /* 개수(count): 활성여부(active) 저장 */
        b->logging_cursor++; /* b의 logging 커서(logging_cursor)를 1 증가시킴 */
    }
}

static int ore_value(int res) { /* 광석 값 관련 처리를 수행함 */
    return res == CORE_RES_STONE      ? 1
           : res == CORE_RES_COAL     ? 2
           : res == CORE_RES_IRON_ORE ? 3 /* ore_value 함수의 후속 인자·출력 버퍼 형식을 지정함 */
           : res == CORE_RES_GOLD_ORE ? 8
           : res == CORE_RES_MANA     ? 10
                                      : 0; /* ore_value 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
static int mine_accept(int type, int res) { /* mine_accept 함수의 처리 범위를 정의함 */
    return type == CORE_BLD_QUARRY ? res == CORE_RES_STONE /* type == CORE_BLD_QUARRY ? res == CORE_RES_STONE 반환 */
           : type == CORE_BLD_MINE
               ? (res == CORE_RES_STONE || res == CORE_RES_COAL || res == CORE_RES_IRON_ORE)
               : ore_value(res) > 0; /* mine_accept 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
static void mining(World *w, Building *b, int factor) { /* mining 함수의 처리 범위를 정의함 */
    /* 일일 정산표는 재호출·자정 저장/불러오기에도 광상을 두 번 차감하지 않습니다. */
    int day=exp_day(w);
    if((b->type==CORE_BLD_MANA_MINE || b->type==CORE_BLD_ULTRADEEP_MINE) && b->production.settled_day>=day)return;
    b->production.settled_day=day; /* b->production.settled_day: 일자(day) 저장 */
    int radius=expansion_spec(b->type)->radius;
    int deep=b->type==CORE_BLD_MANA_MINE;
    int budget=(int)((int64_t)(b->type==CORE_BLD_QUARRY?8000:b->type==CORE_BLD_MINE?24000:b->type==CORE_BLD_ULTRADEEP_MINE?72000:50000)*factor/1000); /* 예산(budget): 초기값으로 (int)((int64_t)(b->type==CORE_BLD_QUARRY?8000:b->type==CORE_BLD_MINE?2400… 이용 */
    if(b->type!=CORE_BLD_QUARRY && expansion_event_active(w,CORE_NATURE_MINE_COLLAPSE))budget=budget*60/100;
    int remaining=budget,gold_remaining=exp_clamp(factor,0,1000),gold_limited=0;
    for(int pass=0;pass<(deep?2:1);pass++) { /* int pass=0부터 pass<(deep?2:1) 동안 반복함 */
        int64_t weight=0;int allocation=remaining;
        for(int y=b->y-radius;y<b->y+b->h+radius;y++)for(int x=b->x-radius;x<b->x+b->w+radius;x++) {
            if(!grid_in_bounds(&w->grid,x,y) || expansion_center_distance(b,x,y)>radius)continue; /* !grid_in_bounds(&w->grid,x,y) || expansion_center_distance(b,x,y)>radius이면 이번 항목을 건너뜀 */
            CoreExpansionTileView *t=&w->expansion->tiles[grid_index(&w->grid,x,y)];
            weight+=t->stone_milli;
            if(mine_accept(b->type,t->ore_kind) && !(pass && t->ore_kind==CORE_RES_GOLD_ORE)) /* mine_accept(b->type,t->ore_kind) && !(pass && t->ore_kind==CORE_RES_GOLD_ORE) 조건에 따라 분기함 */
                weight+=(int64_t)t->ore_milli*ore_value(t->ore_kind)*(deep && !pass && t->ore_kind==CORE_RES_GOLD_ORE?4:1);
        }
        if(!weight || (pass && !gold_limited))break; /* !weight || (pass && !gold_limited)이면 반복을 끝냄 */
        for(int y=b->y-radius;y<b->y+b->h+radius;y++)for(int x=b->x-radius;x<b->x+b->w+radius;x++) {
            if(!grid_in_bounds(&w->grid,x,y) || expansion_center_distance(b,x,y)>radius)continue;
            CoreExpansionTileView *t=&w->expansion->tiles[grid_index(&w->grid,x,y)]; /* 타일 정보(t): 초기값으로 &w->expansion->tiles[grid_index(&w->grid,x,y)] 이용 */
            for(int layer=0;layer<2;layer++) {
                int res=layer?t->ore_kind:CORE_RES_STONE,*stock=layer?&t->ore_milli:&t->stone_milli,value=ore_value(res);
                if(!value || !mine_accept(b->type,res) || *stock<=0 || (pass && res==CORE_RES_GOLD_ORE))continue; /* !value || !mine_accept(b->type,res) || *stock<=0 || (pass && res==CORE_RES_GOLD_ORE)이면 이번 항목을 건너뜀 */
                int priority=deep && !pass && res==CORE_RES_GOLD_ORE?4:1;
                int take=(int)((int64_t)allocation*(*stock)*priority/weight);
                if(take>*stock)take=*stock; /* take>*stock 조건에 따라 분기함 */
                if(take>remaining/value)take=remaining/value;
                if(deep && res==CORE_RES_GOLD_ORE && take>gold_remaining){take=gold_remaining;gold_limited=1;}
                take=expansion_bank_add_from_building(w,b,res,take,CORE_LEDGER_PRODUCTION); /* take: expansion_bank_add_from_building 반환값 저장 */
                *stock-=take;remaining-=take*value;
                if(deep && res==CORE_RES_GOLD_ORE)gold_remaining-=take; /* deep && res==CORE_RES_GOLD_ORE 조건에 따라 분기함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}

static int fish_request(const World *w, const Building *b, int *water) { /* fish 요청 관련 처리를 수행함 */
    int chosen = expansion_adjacent_water_id(w, b), desire; /* chosen: 초기값으로 expansion_adjacent_water_id(w, b), desire 이용 */
    *water = 0;
    if (!chosen || !b->operating)
        return 0; /* 0 반환 */
    *water = chosen;
    desire = b->type == CORE_BLD_PORT
                 ? exp_clamp(750 + w->expansion->water_area[chosen - 1] * 1000 / 400, 750, 1400) /* *water의 초기값·계산식을 이어 구성함 */
                 : 1000;
    return (int)((int64_t)3000 * b->daily_work_milli * desire * expansion_lighthouse_bonus(w, b) /
                 (CORE_EXP_WORKDAY_MINUTES * 1000LL * 100000)); /* return 호출의 후속 인자를 지정함: (CORE_EXP_WORKDAY_MINUTES * 1000LL * 100000)) */
}
static void fishing(World *w) { /* 어업 관련 처리를 수행함 */
    int i, j; /* i·j 저장 공간을 선언함 */
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        int water, request, total = 0, prefix = 0, cap; /* int water, request, total: 0, prefix = 0, cap 저장 */
        if (b->state != CORE_BSTATE_ACTIVE || (b->type != CORE_BLD_FISHING_SPOT && b->type != CORE_BLD_PORT))
            continue;
        request = fish_request(w, b, &water); /* 요청(request): fish_request 반환값 저장 */
        if (!request)
            continue;
        for (j = 0; j < w->building_count; j++) { /* j = 0부터 j < w->building_count 동안 반복함 */
            Building *other = w->buildings[j];
            int id, n;
            if (other->state != CORE_BSTATE_ACTIVE || /* other->state != CORE_BSTATE_ACTIVE || 조건으로 완공·가동 상태를 구분함 */
                (other->type != CORE_BLD_FISHING_SPOT && other->type != CORE_BLD_PORT))
                continue;
            n = fish_request(w, other, &id); /* n: fish_request 반환값 저장 */
            if (id == water) {
                total += n;
                if (other->id < b->id) /* other->id < b->id 조건에 따라 분기함 */
                    prefix += n; /* prefix: n 더함 */
            }
        }
        cap = exp_clamp(5000 + w->expansion->water_area[water - 1] * 220, 12000, 130000); /* cap: 5000 + w->expansion->water_area[water -…의 12000~130000 범위 제한값 저장 */
        cap = cap * (exp_season(w) == 1 ? 110 : exp_season(w) == 3 ? 75 : 100) / 100;
        cap = cap * (w->expansion->water_cold[water - 1] ? 90 : 110) / 100;
        if (total > cap) /* total > cap 조건에 따라 분기함 */
            request = (int)((int64_t)(prefix + request) * cap / total - (int64_t)prefix * cap / total);
        (void)expansion_bank_add_from_building(w, b, CORE_RES_FOOD, request, CORE_LEDGER_PRODUCTION); /* 건물 생산 기록에 귀속해 자원을 증감함 */
    }
}
int expansion_recipe_plan(const World *w, const Building *b, int factor, int attendance, int constrained, /* 생산 레시피의 입력·출력·연료 계획을 구함 */
                          int *in, int *out, int *fuel_out) {
    const ExpansionBuildingSpec *s = expansion_spec(b->type);
    int fuel = s->fuel, r, ratio = 1000; /* 연료(fuel): 초기값으로 s->fuel, r, ratio = 1000 이용 */
    int inputs_fixed = s->research > 0 || expansion_service_shift(b->type);
    int input_factor = inputs_fixed ? attendance : factor;
    for (r = 0; r < CORE_RES_COUNT; r++) { /* r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        in[r] = s->input[r];
        out[r] = s->output[r]; /* out[r]: s->output[r] 저장 */
    }
    if (b->type == CORE_BLD_SMELTER && b->mode) {
        in[CORE_RES_IRON_ORE] = 0; /* in[CORE_RES_IRON_ORE]: 0 저장 */
        in[CORE_RES_GOLD_ORE] = 4000;
        out[CORE_RES_IRON] = 0;
        out[CORE_RES_GOLD_BAR] = 2000; /* out[CORE_RES_GOLD_BAR]: 2000 저장 */
    }
    if (b->type == CORE_BLD_SMELTER && !b->mode && expansion_has_research(w, 5))
        out[CORE_RES_IRON] = 5000; /* out[CORE_RES_IRON]: 5000 저장 */
    if (b->type == CORE_BLD_GARDEN && exp_season(w) == 3)
        out[CORE_RES_FOOD] /= 2;
    if (b->type == CORE_BLD_ORCHARD && /* b->type == CORE_BLD_ORCHARD && 조건에 따라 분기함 */
        (exp_day(w) - b->completed_day < 24 || (exp_season(w) != 1 && exp_season(w) != 2))) {
        memset(in, 0, CORE_RES_COUNT * sizeof(int));
        memset(out, 0, CORE_RES_COUNT * sizeof(int)); /* 출력값(out) 메모리를 0으로 채움 */
        *fuel_out = 0;
        return 0; /* 0 반환 */
    }
    if (b->type == CORE_BLD_GREENHOUSE && exp_season(w) == 3)
        fuel = 1000; /* 연료(fuel): 1000 저장 */
    if (expansion_event_active(w, CORE_NATURE_COLD_SNAP) && b->type == CORE_BLD_GREENHOUSE)
        fuel = fuel * 130 / 100;
    if (expansion_has_research(w, 22)) /* expansion_has_research(w, 22) 조건에 따라 분기함 */
        for (r = 0; r < CORE_RES_COUNT; r++)
            if (r == CORE_RES_MANA)
                in[r] = in[r] * 90 / 100; /* in[r]: in[r] * 90 / 100 저장 */
    for (r = 0; r < CORE_RES_COUNT; r++) {
        in[r] = (int)((int64_t)in[r] * input_factor / 1000);
        out[r] = (int)((int64_t)out[r] * factor / 1000); /* out[r]: (int)((int64_t)out[r] * factor / 1000) 저장 */
        if (constrained && in[r] > 0 && (int64_t)in[r] * ratio / 1000 > expansion_bank_have(w, r))
            ratio = expansion_bank_have(w, r) * 1000 / in[r];
        if (constrained && out[r] > 0 && (int64_t)out[r] * ratio / 1000 > room(w, r)) /* constrained && out[r] > 0 && (int64_t)out[r] * ratio / 1000 > room(w, r) 조건에 따라 분기함 */
            ratio = room(w, r) * 1000 / out[r];
    }
    fuel = (int)((int64_t)fuel * (inputs_fixed ? attendance : factor) / 1000); /* 연료(fuel): (int)((int64_t)fuel * (inputs_fixed ? attendance : factor) / 1000) 저장 */
    if (constrained && fuel && (int64_t)fuel * ratio / 1000 > expansion_fuel((World *)w, 0, 0))
        ratio = expansion_fuel((World *)w, 0, 0) * 1000 / fuel;
    *fuel_out = fuel; /* 연료 출력값(fuel_out): 연료(fuel) 저장 */
    return ratio;
}
static void recipe(World *w, Building *b, int factor) { /* recipe 함수의 처리 범위를 정의함 */
    const ExpansionBuildingSpec *s = expansion_spec(b->type);
    int in[CORE_RES_COUNT], out[CORE_RES_COUNT], fuel = 0, r;
    int attendance = /* int in[CORE_RES_COUNT], out[CORE_RES_COUNT], fuel의 초기값·계산식을 이어 구성함 */
        s->workers ? exp_clamp(b->actual_work_milli / (s->workers * CORE_EXP_WORKDAY_MINUTES), 0, 1000) : 0;
    int ratio = expansion_recipe_plan(w, b, factor, attendance, 1, in, out, &fuel);
    if (ratio <= 0) { /* ratio <= 0 조건에 따라 분기함 */
        b->operating = 0;
        b->blocked_reason = CORE_DENY_NO_RESOURCES;
        return; /* 현재 함수 처리를 끝냄 */
    }
    b->operating = 1;
    for (r = 0; r < CORE_RES_COUNT; r++) /* r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        if (in[r]) {
            int amount = in[r] * ratio / 1000;
            if (r == CORE_RES_LOGS && b->type == CORE_BLD_SAWMILL) { /* r == CORE_RES_LOGS && b->type == CORE_BLD_SAWMILL 조건에 따라 분기함 */
                int magic = amount < w->expansion->magic_logs_milli ? amount : w->expansion->magic_logs_milli;
                w->expansion->magic_logs_milli -= magic;
                b->processing_milli[CORE_RES_MANA] += magic; /* b->processing_milli[CORE_RES_MANA]: 마력(magic) 더함 */
                while (b->processing_milli[CORE_RES_MANA] >= 10000) {
                    b->processing_milli[CORE_RES_MANA] -= 10000;
                    (void)expansion_bank_add_from_building(w, b, CORE_RES_MANA, 1000, CORE_LEDGER_PRODUCTION); /* 건물 생산 기록에 귀속해 자원을 증감함 */
                }
            }
            (void)expansion_bank_add_from_building(w, b, r, -amount, CORE_LEDGER_PRODUCTION); /* 건물 생산 기록에 귀속해 자원을 증감함 */
        }
    if (fuel)
        (void)expansion_fuel(w, fuel * ratio / 1000, 1); /* 연료 처리에 expansion_fuel 함수를 이용함 */
    for (r = 0; r < CORE_RES_COUNT; r++)
        if (out[r])
            (void)expansion_bank_add_from_building(w, b, r, out[r] * ratio / 1000, CORE_LEDGER_PRODUCTION); /* 건물 생산 기록에 귀속해 자원을 증감함 */
    if (s->research && w->research.active >= 0) {
        int research_factor = factor;
        if (b->type == CORE_BLD_LIBRARY || b->type == CORE_BLD_ACADEMY) /* b->type == CORE_BLD_LIBRARY || b->type == CORE_BLD_ACADEMY 조건에 따라 분기함 */
            research_factor =
                s->workers
                    ? exp_clamp(b->research_work_milli / (s->workers * CORE_EXP_WORKDAY_MINUTES), 0, 7500) /* research_factor의 초기값·계산식을 이어 구성함 */
                    : 0;
        int points = (int)((int64_t)s->research * research_factor * ratio / 1000000);
        const ResearchDef *research = &w->defs.research[w->research.active]; /* 연구(research): 초기값으로 &w->defs.research[w->research.active] 이용 */
        if (b->type == CORE_BLD_MAGE_TOWER && expansion_has_research(w, 20))
            points = points * 120 / 100;
        if (b->type == CORE_BLD_GRAND_MAGE_TOWER && expansion_has_research(w, 23)) /* b->type == CORE_BLD_GRAND_MAGE_TOWER && expansion_has_research(w, 23) 조건에 따라 분기함 */
            points = points * 120 / 100;
        w->research.progress_milli += points;
        if (w->research.progress_milli >= research->points * 1000) { /* w->research.progress_milli >= research->points * 1000 조건에 따라 분기함 */
            int index = w->research.active;
            w->research.done |= 1u << index;
            w->research.done_count++; /* w->research.done_count를 1 증가시킴 */
            w->research.active = -1;
            w->research.progress_milli = 0;
            expansion_apply_research(w); /* 연구 처리를 적용함 (expansion_apply_research) */
            events_push_progress(&w->events, CORE_EVT_RESEARCH_DONE, index, w->research.done_count, 0, NULL); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void expansion_produce(World *w) { /* 실제 근무와 자원·저장 한도를 반영해 시설별 생산을 진행함 */
    int i;
    for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
        Building *b = w->buildings[i];
        const ExpansionBuildingSpec *s = expansion_spec(b->type);
        int64_t amount, baseline; /* 수량(amount)·baseline 저장 공간을 선언함 */
        if (!s->annual_yield || b->crop_year == exp_year(w) + 1)
            continue;
        baseline = (int64_t)s->workers * CORE_EXP_WORKDAY_MINUTES * 24 * 1000; /* baseline: (int64_t)s->workers * CORE_EXP_WORKDAY_MINUTES * 24 * 1000 저장 */
        int64_t work = b->crop_labor_milli;
        if (work > baseline * 12)
            work = baseline * 12; /* 작업(work): baseline * 12 저장 */
        amount = (int64_t)s->annual_yield * work * local_bonus(w, b) *
                 (expansion_has_research(w, 0) ? 112 : 100) *
                 (expansion_has_research(w, 4) && b->type != CORE_BLD_IRRIGATED_FARM ? 115 : 100) / /* amount의 초기값·계산식을 이어 구성함 */
                 (baseline * 1000000) * 1000;
        if (b->annual_harvest_year != exp_year(w)) {
            expansion_harvest_defer(b, b->annual_harvest_total - b->annual_harvest_released); /* 수확 defer 처리에 expansion_harvest_defer 함수를 이용함 */
            b->annual_harvest_total = amount > INT32_MAX ? INT32_MAX : (int)amount;
            b->annual_harvest_released = 0;
            b->annual_harvest_year = exp_year(w); /* b의 annual 수확 연도(annual_harvest_year): 현재 연도 저장 */
            b->annual_harvest_day = 0;
        }
        b->crop_labor_milli = 0; /* b의 영역자르기 labor 천분단위(crop_labor_milli): 0 저장 */
        b->crop_work_carry = 0;
        b->crop_drought = 0;
        b->crop_year = exp_year(w) + 1; /* b의 영역자르기 연도(crop_year): exp_year(w) + 1 저장 */
    }
}
void expansion_collect_harvest(World *w) { /* 분산 지급되는 수확량과 미수령 잔량을 정산함 */
    expansion_harvest_release(w);
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        if (b->pending_harvest_milli)
            b->pending_harvest_milli -=
                expansion_bank_add_from_building(w, b, CORE_RES_FOOD, b->pending_harvest_milli, CORE_LEDGER_PRODUCTION); /* 건물 생산 기록에 귀속해 자원을 증감함 */
        int64_t deferred = expansion_harvest_deferred(b);
        int request = deferred > INT32_MAX ? INT32_MAX : (int)deferred;
        if (request > 0) /* request > 0 조건에 따라 분기함 */
            expansion_harvest_defer(b,
                                    -expansion_bank_add_from_building(w, b, CORE_RES_FOOD, request, CORE_LEDGER_PRODUCTION)); /* expansion_harvest_defer 호출의 후속 인자를 지정함: -expansion_bank_add_from_building(w, b, CORE_RES_FOOD, request, CORE_… */
    }
}

int expansion_production_factor(const World *w, const Building *b) { /* 시설의 실제 작업 능률 보정값을 계산함 */
    const ExpansionBuildingSpec *s = expansion_spec(b->type);
    if (b->state != CORE_BSTATE_ACTIVE || !b->operating)
        return 0; /* 0 반환 */
    int factor = labor(w, b) * logistics(w, b) / 100;
    if (s->field == 0 && !s->annual_yield && s->workers)
        factor = (int)((int64_t)b->agriculture_work_milli * 1000 / /* factor: (int)((int64_t)b->agriculture_work_milli * 1000 / 저장 */
                       (s->workers * CORE_EXP_WORKDAY_MINUTES * 1000LL));
    if (!s->annual_yield)
        factor = factor * local_bonus(w, b) / 100; /* factor: factor * local_bonus(w, b) / 100 저장 */
    return factor;
}
void expansion_daily(World *w) { /* expansion_daily: 하루 단위 경제·주민·사건 처리를 진행함 */
    int id, i;
    expansion_collect_harvest(w);
    /* 사료는 당일 생산 전에 차감해 같은 날의 축산물로 사료를 복제하지 않습니다. */
    w->expansion->production_day_override=exp_day(w)-1;
    expansion_animal_daily(w);
    for (id = 1; id < w->next_building_id; id++) { /* id = 1부터 id < w->next_building_id 동안 반복함 */
        Building *b = entity_find_building(w, id);
        const ExpansionBuildingSpec *s;
        int factor; /* factor 저장 공간을 선언함 */
        if (!b || b->state != CORE_BSTATE_ACTIVE)
            continue;
        s = expansion_spec(b->type); /* 건물 명세(s): 건물 종류의 기본 명세 저장 */
        w->expansion->production_owner=b;
        b->blocked_reason = 0;
        b->operating = b->daily_work_milli > 0 || expansion_qualified(w, b); /* b의 가동여부(operating): b->daily_work_milli > 0 || expansion_qualified(w, b) 저장 */
        if (expansion_is_medical(b->type) && !b->operating)
            b->blocked_reason = CORE_DENY_REQUIREMENTS;
        if (s->upkeep && !(expansion_is_medical(b->type) && !b->operating)) { /* s->upkeep && !(expansion_is_medical(b->type) && !b->operating) 조건에 따라 분기함 */
            if (w->bank.amount[CORE_RES_GOLD] >= s->upkeep)
                (void)expansion_bank_add_from_building(w, b, CORE_RES_GOLD, -s->upkeep * 1000, CORE_LEDGER_WAGES);
            else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                b->blocked_reason = CORE_DENY_NO_GOLD;
                b->operating = 0; /* b의 가동여부(operating): 0 저장 */
            }
        }
        b->flags &= ~CORE_BF_COLD; /* b의 표식(flags): ~CORE_BF_COLD 공통 비트를 남김 */
        if (exp_season(w) == 3 && s->heating_milli && (!s->residents || b->resident_count)) {
            int fuel = s->heating_milli * (expansion_has_research(w, 19) ? 80 : 100) / 100;
            if (expansion_event_active(w, CORE_NATURE_COLD_SNAP)) /* expansion_event_active(w, CORE_NATURE_COLD_SNAP) 조건에 따라 분기함 */
                fuel = fuel * 130 / 100;
            if (expansion_fuel(w, 0, 0) < fuel)
                b->flags |= CORE_BF_COLD; /* b의 표식(flags): 코어 bf cold(CORE_BF_COLD) 비트 표식을 합침 */
            else
                (void)expansion_fuel(w, fuel, 1); /* 연료 처리에 expansion_fuel 함수를 이용함 */
        }
        if (b->type == CORE_BLD_LIGHTHOUSE)
            w->expansion->dirty = 1; /* w->expansion->dirty: 1 저장 */
        factor = expansion_production_factor(w, b);
        if (factor > 0) {
            if (b->type == CORE_BLD_LOGGING_SITE || b->type == CORE_BLD_LUMBER || /* b->type == CORE_BLD_LOGGING_SITE || b->type == CORE_BLD_LUMBER || 조건에 따라 분기함 */
                b->type == CORE_BLD_LOGGING_BASE)
                logging(w, b, factor);
            else if (b->type == CORE_BLD_CLAY_PIT) /* 앞 조건이 아니면 b->type == CORE_BLD_CLAY_PIT 조건에 따라 분기함 */
                (void)expansion_clay_take(w, b, 4, (int)((int64_t)8000 * factor / 1000));
            else if (s->field == 2)
                mining(w, b, factor); /* mining 함수를 호출함 */
            else if (b->type == CORE_BLD_GATHERER) {
                b->hunts_milli += 5 * factor;
                while (b->hunts_milli >= 1000) { /* b->hunts_milli >= 1000인 동안 반복함 */
                    int biome = w->expansion->tiles[grid_index(&w->grid, b->x, b->y)].biome;
                    int food = biome == CORE_BIOME_SWAMP ? 35 : biome == CORE_BIOME_WETLAND ? 45 : 55;
                    int res = rng_range(&w->rng, 0, 99) < food ? CORE_RES_FOOD : CORE_RES_HERBS; /* res: 초기값으로 rng_range(&w->rng, 0, 99) < food ? CORE_RES_FOOD : CORE_RES_HERBS 이용 */
                    b->hunts_milli -= 1000;
                    (void)expansion_bank_add_from_building(w, b, res, 1000, CORE_LEDGER_PRODUCTION); /* 건물 생산 기록에 귀속해 자원을 증감함 */
                }
            } else if (b->type == CORE_BLD_HERB_GARDEN) {
                static const int biome[10]={1000,1150,850,650,1200,600,450,0,1050,900}; /* biome[10]: 배열·구조체 초기 항목을 지정함 */
                static const int season[4]={1000,1050,950,850};
                int p=grid_index(&w->grid,b->x+b->w/2,b->y+b->h/2);
                int m=w->expansion->tiles[p].biome; /* m: 초기값으로 w->expansion->tiles[p].biome 이용 */
                int amount=(int)((int64_t)8000*factor*biome[exp_clamp(m,0,9)]*season[exp_season(w)]/1000000000LL);
                (void)expansion_bank_add_from_building(w,b,CORE_RES_HERBS,amount,CORE_LEDGER_PRODUCTION);
            } else if (s->field == 5) { /* 앞 조건이 아니면 s->field == 5 조건에 따라 분기함 */
                /* 수렵 보상은 실제 화살 명중·처치에서만 발생합니다. */
            } else if (b->type != CORE_BLD_FISHING_SPOT && b->type != CORE_BLD_PORT && !s->annual_yield)
                recipe(w, b, factor); /* recipe 함수를 호출함 */
        }
    }
    w->expansion->production_owner=NULL; /* w->expansion->production_owner: 널 포인터 저장 */
    fishing(w);
    w->expansion->production_day_override=0;
    expansion_forecast_daily(w); /* 예보 처리를 하루 처리를 수행함 (expansion_forecast_daily) */
    for (i = 0; i < w->building_count; i++) {
        w->buildings[i]->research_work_milli = 0;
        w->buildings[i]->daily_work_milli = 0; /* w->buildings[i]->daily_work_milli: 0 저장 */
        w->buildings[i]->actual_work_milli = 0;
        w->buildings[i]->agriculture_work_milli = 0; /* w->buildings[i]->agriculture_work_milli: 0 저장 */
    }
    expansion_collect_harvest(w); /* 수확 처리를 수령함 (expansion_collect_harvest) */
}
void expansion_growth(World *w) { /* 수목·지역 생산 자원의 성장 상태를 진행함 */
    static const int logs[4] = {12000, 28000, 50000, 24000}; /* logs[4]: 배열·구조체 초기 항목을 지정함 */
    static const int weights[10][3] = {{65, 20, 15}, {35, 10, 55}, {10, 90, 0}, {35, 55, 10}, {70, 20, 10},
                                       {15, 85, 0},  {0, 0, 0},    {0, 0, 0},   {40, 25, 35}, {65, 0, 35}};
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    for (int i = 0; i < e->cells; i++) {
        CoreExpansionTileView *t = &e->tiles[i];
        t->tree_used_milli = 0; /* t의 나무 사용량 천분단위(tree_used_milli): 0 저장 */
        if (!t->tree_kind)
            continue;
        int power = 0; /* power: 초기값으로 0 이용 */
        if (t->tree_kind != 4)
            for (int j = 0; j < w->building_count; j++) {
                Building *b = w->buildings[j]; /* 건물(b): 초기값으로 w->buildings[j] 이용 */
                if (b->type == CORE_BLD_FORESTRY && b->state == CORE_BSTATE_ACTIVE &&
                    expansion_center_distance(b, i % w->grid.width, i / w->grid.width) <= 8) {
                    int p = expansion_sqrt_milli(labor(w, b)); /* p: 초기값으로 expansion_sqrt_milli 반환값 이용 */
                    if (p > power)
                        power = p; /* power: p 저장 */
                }
            }
        if (t->regrow_milli) { /* t->regrow_milli 조건에 따라 분기함 */
            t->regrow_milli = exp_clamp(t->regrow_milli - 1000 - power * 7 / 10, 0, 60000);
            if (!t->regrow_milli && !w->grid.occupant[i] && !w->grid.road[i]) {
                t->tree_age = 1000; /* t의 나무 age(tree_age): 1000 저장 */
                t->tree_logs_milli = logs[t->tree_kind - 1];
                w->grid.terrain[i] = CORE_TERRAIN_FOREST; /* w->grid.terrain[i]: 코어 지형 forest(CORE_TERRAIN_FOREST) 저장 */
            }
        } else if (t->tree_age)
            t->tree_age = exp_clamp(t->tree_age + 1000 + power * 8 / 10, 0, /* t의 나무 age(tree_age): exp_clamp(t->tree_age + 1000 + power * 8 / 10, 0 저장 */
                                    core_expansion_tree_mature_age(t->tree_kind));
    }
    for (int j = 0; j < w->building_count; j++) { /* int j = 0부터 j < w->building_count 동안 반복함 */
        Building *b = w->buildings[j];
        if (b->type != CORE_BLD_FORESTRY || b->state != CORE_BSTATE_ACTIVE)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        b->forestry_carry_milli += 3 * expansion_sqrt_milli(labor(w, b));
        int count = 0;
        for (int i = 0; i < e->cells; i++) { /* int i = 0부터 i < e->cells 동안 반복함 */
            int biome = e->tiles[i].biome;
            if (!e->tiles[i].tree_kind && !w->grid.occupant[i] && !w->grid.road[i] &&
                w->grid.terrain[i] == CORE_TERRAIN_GRASS && /* if의 조건식에 w->grid.terrain[i] == CORE_TERRAIN_GRASS && 항목을 결합함 */
                weights[biome][0] + weights[biome][1] + weights[biome][2] &&
                expansion_center_distance(b, i % w->grid.width, i / w->grid.width) <= 8)
                e->queue[count++] = i; /* e->queue[count++]: i 저장 */
        }
        while (count && b->forestry_carry_milli >= 1000) {
            int choice = rng_range(&w->rng, 0, count - 1), p = e->queue[choice]; /* choice: 초기값으로 rng_range(&w->rng, 0, count - 1), p = e->queue[choice] 이용 */
            e->queue[choice] = e->queue[--count];
            CoreExpansionTileView *t = &e->tiles[p];
            int roll = rng_range(&w->rng, 1, 100), kind = 0; /* roll: 초기값으로 rng_range(&w->rng, 1, 100), kind = 0 이용 */
            while (kind < 2 && (roll -= weights[t->biome][kind]) > 0)
                kind++;
            t->tree_kind = kind + 1; /* t의 나무 종류(tree_kind): kind + 1 저장 */
            t->tree_age = 1000;
            t->tree_logs_milli = logs[kind];
            w->grid.terrain[p] = CORE_TERRAIN_FOREST; /* w->grid.terrain[p]: 코어 지형 forest(CORE_TERRAIN_FOREST) 저장 */
            b->forestry_carry_milli -= 1000;
        }
        b->forestry_carry_milli %= 1000; /* b의 forestry carry 천분단위(forestry_carry_milli): 1000 나머지를 취함 */
    }
    grid_rebuild_costs(&w->grid);
    expansion_terrain_costs(w); /* 지형 costs 처리에 expansion_terrain_costs 함수를 이용함 */
}
