/* 와이번은 별도 고유 ID를 가진 지상 적이며 성벽·성문·물 충돌을 우회하지 않습니다. */
#include "expansion.h"
#include "mem.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static int walkable(const World *w, int x, int y) { /* walkable 함수의 처리 범위를 정의함 */
    if (!grid_in_bounds(&w->grid, x, y))
        return 0;
    int p = grid_index(&w->grid, x, y); /* p: 초기값으로 격자 인덱스 이용 */
    return w->grid.cost[p] && w->grid.block[p] == GRID_BLOCK_NONE &&
           (w->grid.terrain[p] != CORE_TERRAIN_WATER || w->grid.road[p] == 3); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
}
static double building_distance(const Building *b, int x, int y) { /* 드래곤과 건물 사이의 거리를 구함 */
    double dx = fmax(fmax(b->x * 1000.0 - x, 0), x - (b->x + b->w) * 1000.0); /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    double dy = fmax(fmax(b->y * 1000.0 - y, 0), y - (b->y + b->h) * 1000.0);
    return sqrt(dx * dx + dy * dy); /* 제곱근 반환 */
}
static int nearest_goal(const World *w, const Building *b, int *goal) { /* 최근접대상 goal 관련 처리를 수행함 */
    int best = INT32_MAX; /* 최선값(best): 초기값으로 int32 최댓값(INT32_MAX) 이용 */
    *goal = -1;
    for (int y = b->y - 1; y <= b->y + b->h; y++)
        for (int x = b->x - 1; x <= b->x + b->w; x++) { /* int x = b->x - 1부터 x <= b->x + b->w 동안 반복함 */
            if (!grid_in_bounds(&w->grid, x, y))
                continue;
            int p = grid_index(&w->grid, x, y), d = w->battle.ground_distances[p]; /* p: 초기값으로 grid_index(&w->grid, x, y), d = w->battle.ground_distances[p] 이용 */
            if (d >= 0 && d < best && building_distance(b, x * 1000 + 500, y * 1000 + 500) <= 1000) {
                best = d;
                *goal = p; /* goal: p 저장 */
            }
        }
    return best; /* 최선값(best) 반환 */
}
static int target_path(World *w, CoreWyvernView *v) { /* 목표 이동경로 관련 처리를 수행함 */
    int cells = w->grid.width * w->grid.height; /* 전체칸수(cells): 초기값으로 w->grid.width * w->grid.height 이용 */
    if (w->battle.ground_capacity < cells) {
        int32_t *grown = mem_realloc(w->battle.ground_distances, (size_t)cells * sizeof(*grown));
        if (!grown) { /* grown 중 0 또는 널인 값이 있는지 확인함 */
            w->expansion->error = CORE_ERR_OUT_OF_MEMORY;
            return 0; /* 0 반환 */
        }
        w->battle.ground_distances = grown;
        w->battle.ground_capacity = cells; /* w->battle.ground_capacity: 전체칸수(cells) 저장 */
    }
    int32_t *dist = w->battle.ground_distances, *queue = w->grid.scratch_queue;
    uint8_t *first = w->grid.scratch_mark; /* 첫값(first): 초기값으로 w->grid.scratch_mark 이용 */
    for (int i = 0; i < cells; i++) dist[i] = -1;
    int sx = v->x_milli / 1000, sy = v->y_milli / 1000;
    if (!walkable(w, sx, sy)) /* !walkable(w, sx, sy) 조건에 따라 분기함 */
        return 0;
    static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
    int head = 0, tail = 0, start = grid_index(&w->grid, sx, sy); /* 앞위치(head): 초기값으로 0, tail = 0, start = grid_index(&w->grid, sx, sy) 이용 */
    queue[tail++] = start;
    dist[start] = 0;
    first[start] = 255; /* first[start]: 255 저장 */
    while (head < tail) {
        int p = queue[head++], x = p % w->grid.width, y = p / w->grid.width;
        for (int k = 0; k < 4; k++) { /* int k = 0부터 k < 4 동안 반복함 */
            int xx = x + DX[k], yy = y + DY[k];
            if (!walkable(w, xx, yy)) continue;
            int q = grid_index(&w->grid, xx, yy); /* q: 초기값으로 격자 인덱스 이용 */
            if (dist[q] >= 0) continue;
            dist[q] = dist[p] + 1;
            first[q] = p == start ? (uint8_t)k : first[p]; /* first[q]: p == start ? (uint8_t)k : first[p] 저장 */
            queue[tail++] = q; /* queue[tail++]: q 저장 */
        }
    }
    int priority = 99, best_distance = INT32_MAX, best_id = INT32_MAX, goal = -1, kind = 0; /* priority: 초기값으로 99, best_distance = INT32_MAX, best_id = INT32_MAX, goal = -1, kind = 0 이용 */
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if (b->state != CORE_BSTATE_ACTIVE || b->hp <= 0) continue; /* b->state != CORE_BSTATE_ACTIVE || b->hp <= 0이면 이번 항목을 건너뜀 */
        int flags = expansion_spec(b->type)->flags;
        int p = core_building_can_hit_air(b->type) ? 0
                  : flags & (CORE_EXP_WALL | CORE_EXP_GATE) ? 2 : b->type == CORE_BLD_KEEP ? 3 : 99; /* int p의 초기값·계산식을 이어 구성함 */
        if (p > priority || p == 99) continue;
        int g, d = nearest_goal(w, b, &g);
        if (g >= 0 && (p < priority || d < best_distance || (d == best_distance && b->id < best_id))) { /* g >= 0 && (p < priority || d < best_distance || (d == best_distance && b->id < best_id)) 조건에 따라 분기함 */
            priority = p; best_distance = d; best_id = b->id; goal = g; kind = CORE_BATTLE_BUILDING; /* priority: p; best_distance = d; best_id = b->id; goal = g; kind = CORE_BATTLE_BUILD… 저장 */
        }
    }
    if (priority > 0) /* priority > 0 조건에 따라 분기함 */
        for (int i = 0; i < w->villager_count; i++) {
            Villager *person = w->villagers[i];
            if (person->inside_building || person->incoming || person->health <= 0 || !person->workplace || /* person->inside_building || person->incoming || person->health <= 0 || !person… 조건으로 합류 대기·이탈 여부를 구분함 */
                !expansion_military(person->workplace->type)) continue;
            int x = person->current_x_milli / 1000, y = person->current_y_milli / 1000;
            if (!grid_in_bounds(&w->grid, x, y)) continue; /* !grid_in_bounds(&w->grid, x, y)이면 이번 항목을 건너뜀 */
            int g = grid_index(&w->grid, x, y), d = dist[g];
            if (d >= 0 && (priority > 1 || d < best_distance || (d == best_distance && person->id < best_id))) {
                priority = 1; best_distance = d; best_id = person->id; goal = g; /* priority: 1; best_distance = d; best_id = person->id; goal = g 저장 */
                kind = CORE_BATTLE_RESIDENT; /* 종류(kind): 코어 전투 거주민(CORE_BATTLE_RESIDENT) 저장 */
            }
        }
    if (goal < 0) /* goal < 0 조건에 따라 분기함 */
        return 0;
    v->target_kind = kind;
    v->target_id = best_id; /* v의 목표식별자(target_id): 최선값 식별자(best_id) 저장 */
    int step = first[goal];
    v->next_x = sx + (step < 4 ? DX[step] : 0);
    v->next_y = sy + (step < 4 ? DY[step] : 0); /* v의 다음값 세로좌표(next_y): sy + (step < 4 ? DY[step] : 0) 저장 */
    v->route_revision = w->grid.cost_rev;
    v->route_remaining_milli = 10000;
    return 1; /* 1 반환 */
}
static int spawn_at(World *w, CoreWyvernView *v, int x, int y) { /* spawn_at 함수의 처리 범위를 정의함 */
    if (!walkable(w, x, y) || w->grid.occupant[grid_index(&w->grid, x, y)]) /* !walkable(w, x, y) || w->grid.occupant[grid_index(&w->grid, x, y)] 조건에 따라 분기함 */
        return 0;
    for(int i=0;i<w->battle.saved.dragon.wyvern_total;i++) {
        const CoreWyvernView *other=&w->battle.saved.wyverns[i]; /* other: 초기값으로 &w->battle.saved.wyverns[i] 이용 */
        if(other->alive && other->x_milli/1000==x && other->y_milli/1000==y) return 0;
    }
    v->x_milli = x * 1000 + 500; /* v의 가로좌표천분값(x_milli): x * 1000 + 500 저장 */
    v->y_milli = y * 1000 + 500;
    return target_path(w, v); /* target_path 반환값 반환 */
}
void battle_wyverns_spawn(World *w) { /* battle_wyverns_spawn 함수의 처리 범위를 정의함 */
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    CoreDragonRaidView *d = &s->dragon;
    if (d->state != CORE_DRAGON_ACTIVE || s->spawn_retry_milli>0)
        return; /* 현재 함수 처리를 끝냄 */
    while (d->wyvern_pending > 0 && d->wyvern_alive < d->wyvern_limit &&
           d->wyvern_total < d->wyvern_total_limit) {
        CoreWyvernView candidate = {0}; /* 이주후보(candidate): 모든 필드를 0으로 초기화함 */
        candidate.id = 0x40000001 + d->wyvern_total;
        candidate.max_hp = candidate.hp = (int[]){160, 220, 300}[w->difficulty];
        candidate.alive = 1; /* candidate의 생존여부(alive): 1 저장 */
        candidate.sweep_cooldown_milli = 180000;
        int found=0,cx=d->x_milli/1000,cy=d->y_milli/1000;
        int perimeter=2*w->grid.width+2*w->grid.height-4,total=361+perimeter; /* perimeter: 초기값으로 2*w->grid.width+2*w->grid.height-4,total=361+perimeter 이용 */
        /* 고립 지형에서도 한 슬라이스의 경로 탐색 횟수를 제한합니다. 예약은 삭제하지 않습니다. */
        for(int scanned=0,attempt=0;scanned<total && attempt<16 && !found;scanned++) {
            int p=s->spawn_cursor++%total,x,y;
            if(p<361) { /* p<361 조건에 따라 분기함 */
                x=cx+p%19-9;y=cy+p/19-9;
                int radius2=(x-cx)*(x-cx)+(y-cy)*(y-cy);
                if(radius2<16||radius2>81)continue; /* radius2<16||radius2>81이면 이번 항목을 건너뜀 */
            } else {
                p-=361;
                if(p<w->grid.width){x=p;y=0;} /* p<w->grid.width 조건에 따라 분기함 */
                else if((p-=w->grid.width)<w->grid.height-1){x=w->grid.width-1;y=p+1;}
                else if((p-=w->grid.height-1)<w->grid.width-1){x=w->grid.width-2-p;y=w->grid.height-1;}
                else {p-=w->grid.width-1;x=0;y=w->grid.height-2-p;} /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            }
            if(!walkable(w,x,y))continue;
            attempt++; /* attempt를 1 증가시킴 */
            found=spawn_at(w,&candidate,x,y);
        }
        s->spawn_cursor%=total; /* s의 spawn 커서(spawn_cursor): 합계(total) 나머지를 취함 */
        if(!found){s->spawn_retry_milli=10000;return;}
        s->wyverns[d->wyvern_total] = candidate;
        d->wyvern_total++; /* d의 와이번 전체(wyvern_total)를 1 증가시킴 */
        d->wyvern_alive++;
        d->wyvern_pending--;
        events_push_raid(&w->events, CORE_EVT_WYVERN_SPAWNED, candidate.id, candidate.x_milli, /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
                         candidate.y_milli, candidate.hp); /* events_push_raid 호출의 후속 인자를 지정함: candidate.y_milli, candidate.hp) */
    }
}
void battle_damage_wyvern(CoreWorld *w, int id, int damage) { /* 와이번 처리를 피해를 적용함 */
    int index = id - 0x40000001;
    if (index < 0 || index >= CORE_MAX_WYVERNS || damage <= 0)
        return; /* 현재 함수 처리를 끝냄 */
    CoreWyvernView *v = &w->battle.saved.wyverns[index];
    if (!v->alive || w->battle.saved.dragon.state != CORE_DRAGON_ACTIVE)
        return; /* 현재 함수 처리를 끝냄 */
    v->hp = v->hp > damage ? v->hp - damage : 0;
    if (!v->hp) {
        v->alive = 0; /* v의 생존여부(alive): 0 저장 */
        v->killed = 1;
        w->battle.saved.dragon.wyvern_alive--;
        w->battle.saved.wyvern_kills++; /* w->battle.saved.wyvern_kills를 1 증가시킴 */
        w->stats.enemies_killed++;
        int amounts[CORE_RES_COUNT] = {0};
        amounts[CORE_RES_GOLD] = (int[]){3, 4, 6}[w->difficulty]; /* amounts[CORE_RES_GOLD]: (int[]){3, 4, 6}[w->difficulty] 저장 */
        battle_loot(w, CORE_LOOT_WYVERN, id, 0, v->x_milli, v->y_milli, amounts, CORE_LEDGER_RAID, 0); /* 전리품 처리에 battle_loot 함수를 이용함 */
    }
}
static int in_range(World *w, const CoreWyvernView *v) { /* in 범위 관련 처리를 수행함 */
    if (v->target_kind == CORE_BATTLE_BUILDING) {
        Building *b = entity_find_building(w, v->target_id);
        return b && b->hp > 0 && b->state == CORE_BSTATE_ACTIVE && /* b && b->hp > 0 && b->state == CORE_BSTATE_ACTIVE && 반환 */
               building_distance(b, v->x_milli, v->y_milli) <= 1000;
    }
    Villager *person = entity_find_villager(w, v->target_id); /* 주민(person): 초기값으로 식별자로 찾은 주민 이용 */
    if (!person || person->inside_building || person->health <= 0) return 0;
    double dx = (double)person->current_x_milli - v->x_milli, dy = (double)person->current_y_milli - v->y_milli;
    return dx * dx + dy * dy <= 1000000; /* dx * dx + dy * dy <= 1000000 반환 */
}
void battle_wyverns_step(World *w, int elapsed) { /* wyverns 단계 관련 처리를 수행함 */
    w->battle.saved.spawn_retry_milli=exp_clamp(w->battle.saved.spawn_retry_milli-elapsed,0,10000); /* w->battle.saved.spawn_retry_milli: w->battle.saved.spawn_retry_milli-elaps…의 0~10000 범위 제한값 저장 */
    for (int i = 0; i < w->battle.saved.dragon.wyvern_total; i++) {
        CoreWyvernView *v = &w->battle.saved.wyverns[i];
        if (!v->alive) continue; /* !v->alive이면 이번 항목을 건너뜀 */
        v->cooldown_milli = exp_clamp(v->cooldown_milli - elapsed, 0, 1000000);
        v->sweep_cooldown_milli = exp_clamp(v->sweep_cooldown_milli - elapsed, 0, 180000);
        v->route_remaining_milli = exp_clamp(v->route_remaining_milli - elapsed, 0, 10000); /* v의 이동경로 남은량 천분단위(route_remaining_milli): v->route_remaining_milli - elapsed의 0~10000 범위 제한값 저장 */
        if (v->attack_remaining_milli > 0) {
            v->attack_remaining_milli = exp_clamp(v->attack_remaining_milli - elapsed, 0, 6000);
            if (!v->attack_remaining_milli) { /* v의 공격력 남은량 천분단위(attack_remaining_milli) 값이 비어 있는지 확인함 */
                if (in_range(w, v)) {
                    int damage = (int[]){10, 13, 17}[w->difficulty];
                    if (v->target_kind == CORE_BATTLE_BUILDING) /* v->target_kind == CORE_BATTLE_BUILDING 조건에 따라 분기함 */
                        battle_damage_building(w, v->target_id, damage, v->id);
                    else battle_damage_person(w, v->target_id, damage, v->id); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                }
                v->cooldown_milli = (int[]){50000, 45000, 42000}[w->difficulty]; /* v의 재사용대기 천분단위(cooldown_milli): (int[]){50000, 45000, 42000}[w->difficulty] 저장 */
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!v->sweep_cooldown_milli) {
            int hit=0,previous_id=0; /* hit: 초기값으로 0,previous_id=0 이용 */
            for(int strike=0;strike<2;strike++) {
                Villager *nearest=NULL;double best=1000001;
                for(int j=0;j<w->villager_count;j++) { /* int j=0부터 j<w->villager_count 동안 반복함 */
                    Villager *person=w->villagers[j];
                    if(person->id==previous_id || person->inside_building || person->health<=0 || !person->workplace || !expansion_military(person->workplace->type))continue;
                    double dx=(double)person->current_x_milli-v->x_milli,dy=(double)person->current_y_milli-v->y_milli,distance2=dx*dx+dy*dy; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
                    if(distance2<=1000000 && (distance2<best || (distance2==best && (!nearest || person->id<nearest->id)))){best=distance2;nearest=person;}
                }
                if(!nearest)break; /* !nearest이면 반복을 끝냄 */
                previous_id=nearest->id;
                battle_damage_person(w,nearest->id,((int[]){10,13,17}[w->difficulty]*70+50)/100,v->id);hit++; /* 주민 처리를 피해를 적용함 (battle_damage_person) */
            }
            if (hit) {
                v->sweep_cooldown_milli = 180000; /* v의 sweep 재사용대기 천분단위(sweep_cooldown_milli): 180000 저장 */
                v->attack_serial++; /* v의 공격력 일련번호(attack_serial)를 1 증가시킴 */
            }
        }
        if (in_range(w, v)) { /* in_range(w, v) 조건에 따라 분기함 */
            if (!v->cooldown_milli) {
                v->attack_remaining_milli = 6000;
                v->attack_serial++; /* v의 공격력 일련번호(attack_serial)를 1 증가시킴 */
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        int tx = v->next_x * 1000 + 500, ty = v->next_y * 1000 + 500;
        if (!v->target_id || v->route_revision != w->grid.cost_rev || /* !v->target_id || v->route_revision != w->grid.cost_rev || 조건에 따라 분기함 */
            (v->x_milli == tx && v->y_milli == ty)) {
            if (!target_path(w, v)) continue;
            tx = v->next_x * 1000 + 500; ty = v->next_y * 1000 + 500; /* tx: v->next_x * 1000 + 500; ty = v->next_y * 1000 + 500 저장 */
        }
        if (!walkable(w, v->next_x, v->next_y)) {
            v->target_id = 0; /* v의 목표식별자(target_id): 0 저장 */
            continue;
        }
        double dx = (double)tx - v->x_milli, dy = (double)ty - v->y_milli, length = sqrt(dx * dx + dy * dy); /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
        int credit = elapsed * (int[]){900, 1000, 1100}[w->difficulty] + v->move_remainder;
        double move = credit / 10000;
        v->move_remainder = credit % 10000; /* v의 move_remainder: credit % 10000 저장 */
        if (move > length) move = length;
        if (length > 0) {
            int mx = (int)lround(dx * move / length), my = (int)lround(dy * move / length); /* mx: 초기값으로 반올림한 정수 이용 */
            v->x_milli += mx; v->y_milli += my;
            v->walk_milli = (v->walk_milli + abs(mx) + abs(my)) % 800;
            v->facing = abs(mx) > abs(my) ? (mx >= 0 ? 1 : 3) : (my >= 0 ? 0 : 2); /* v의 facing: 정수 절댓값 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
