/* 와이번은 별도 고유 ID를 가진 지상 적이며 성벽·성문·물 충돌을 우회하지 않습니다. */
#include "expansion.h"
#include "mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int walkable(const World *w, int x, int y) {
    if (!grid_in_bounds(&w->grid, x, y))
        return 0;
    int p = grid_index(&w->grid, x, y);
    return w->grid.cost[p] && w->grid.block[p] == GRID_BLOCK_NONE &&
           (w->grid.terrain[p] != CORE_TERRAIN_WATER || w->grid.road[p] == 3);
}
static double building_distance(const Building *b, int x, int y) {
    double dx = fmax(fmax(b->x * 1000.0 - x, 0), x - (b->x + b->w) * 1000.0);
    double dy = fmax(fmax(b->y * 1000.0 - y, 0), y - (b->y + b->h) * 1000.0);
    return sqrt(dx * dx + dy * dy);
}
static int nearest_goal(const World *w, const Building *b, int *goal) {
    int best = INT32_MAX;
    *goal = -1;
    for (int y = b->y - 1; y <= b->y + b->h; y++)
        for (int x = b->x - 1; x <= b->x + b->w; x++) {
            if (!grid_in_bounds(&w->grid, x, y))
                continue;
            int p = grid_index(&w->grid, x, y), d = w->battle.ground_distances[p];
            if (d >= 0 && d < best && building_distance(b, x * 1000 + 500, y * 1000 + 500) <= 1000) {
                best = d;
                *goal = p;
            }
        }
    return best;
}
static int target_path(World *w, CoreWyvernView *v) {
    int cells = w->grid.width * w->grid.height;
    if (w->battle.ground_capacity < cells) {
        int32_t *grown = mem_realloc(w->battle.ground_distances, (size_t)cells * sizeof(*grown));
        if (!grown) {
            w->expansion->error = CORE_ERR_OUT_OF_MEMORY;
            return 0;
        }
        w->battle.ground_distances = grown;
        w->battle.ground_capacity = cells;
    }
    int32_t *dist = w->battle.ground_distances, *queue = w->grid.scratch_queue;
    uint8_t *first = w->grid.scratch_mark;
    for (int i = 0; i < cells; i++) dist[i] = -1;
    int sx = v->x_milli / 1000, sy = v->y_milli / 1000;
    if (!walkable(w, sx, sy))
        return 0;
    static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
    int head = 0, tail = 0, start = grid_index(&w->grid, sx, sy);
    queue[tail++] = start;
    dist[start] = 0;
    first[start] = 255;
    while (head < tail) {
        int p = queue[head++], x = p % w->grid.width, y = p / w->grid.width;
        for (int k = 0; k < 4; k++) {
            int xx = x + DX[k], yy = y + DY[k];
            if (!walkable(w, xx, yy)) continue;
            int q = grid_index(&w->grid, xx, yy);
            if (dist[q] >= 0) continue;
            dist[q] = dist[p] + 1;
            first[q] = p == start ? (uint8_t)k : first[p];
            queue[tail++] = q;
        }
    }
    int priority = 99, best_distance = INT32_MAX, best_id = INT32_MAX, goal = -1, kind = 0;
    for (int i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i];
        if (b->state != CORE_BSTATE_ACTIVE || b->hp <= 0) continue;
        int flags = expansion_spec(b->type)->flags;
        int p = core_building_can_hit_air(b->type) ? 0
                  : flags & (CORE_EXP_WALL | CORE_EXP_GATE) ? 2 : b->type == CORE_BLD_KEEP ? 3 : 99;
        if (p > priority || p == 99) continue;
        int g, d = nearest_goal(w, b, &g);
        if (g >= 0 && (p < priority || d < best_distance || (d == best_distance && b->id < best_id))) {
            priority = p; best_distance = d; best_id = b->id; goal = g; kind = CORE_BATTLE_BUILDING;
        }
    }
    if (priority > 0)
        for (int i = 0; i < w->villager_count; i++) {
            Villager *person = w->villagers[i];
            if (person->inside_building || person->incoming || person->health <= 0 || !person->workplace ||
                !expansion_military(person->workplace->type)) continue;
            int x = person->current_x_milli / 1000, y = person->current_y_milli / 1000;
            if (!grid_in_bounds(&w->grid, x, y)) continue;
            int g = grid_index(&w->grid, x, y), d = dist[g];
            if (d >= 0 && (priority > 1 || d < best_distance || (d == best_distance && person->id < best_id))) {
                priority = 1; best_distance = d; best_id = person->id; goal = g;
                kind = CORE_BATTLE_RESIDENT;
            }
        }
    if (goal < 0)
        return 0;
    v->target_kind = kind;
    v->target_id = best_id;
    int step = first[goal];
    v->next_x = sx + (step < 4 ? DX[step] : 0);
    v->next_y = sy + (step < 4 ? DY[step] : 0);
    v->route_revision = w->grid.cost_rev;
    v->route_remaining_milli = 10000;
    return 1;
}
static int spawn_at(World *w, CoreWyvernView *v, int x, int y) {
    if (!walkable(w, x, y) || w->grid.occupant[grid_index(&w->grid, x, y)])
        return 0;
    for(int i=0;i<w->battle.saved.dragon.wyvern_total;i++) {
        const CoreWyvernView *other=&w->battle.saved.wyverns[i];
        if(other->alive && other->x_milli/1000==x && other->y_milli/1000==y) return 0;
    }
    v->x_milli = x * 1000 + 500;
    v->y_milli = y * 1000 + 500;
    return target_path(w, v);
}
void battle_wyverns_spawn(World *w) {
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    if (d->state != CORE_DRAGON_ACTIVE || s->spawn_retry_milli>0)
        return;
    while (d->wyvern_pending > 0 && d->wyvern_alive < d->wyvern_limit &&
           d->wyvern_total < d->wyvern_total_limit) {
        CoreWyvernView candidate = {0};
        candidate.id = 0x40000001 + d->wyvern_total;
        candidate.max_hp = candidate.hp = (int[]){160, 220, 300}[w->difficulty];
        candidate.alive = 1;
        candidate.sweep_cooldown_milli = 180000;
        int found=0,cx=d->x_milli/1000,cy=d->y_milli/1000;
        int perimeter=2*w->grid.width+2*w->grid.height-4,total=361+perimeter;
        /* 고립 지형에서도 한 슬라이스의 경로 탐색 횟수를 제한합니다. 예약은 삭제하지 않습니다. */
        for(int scanned=0,attempt=0;scanned<total && attempt<16 && !found;scanned++) {
            int p=s->spawn_cursor++%total,x,y;
            if(p<361) {
                x=cx+p%19-9;y=cy+p/19-9;
                int radius2=(x-cx)*(x-cx)+(y-cy)*(y-cy);
                if(radius2<16||radius2>81)continue;
            } else {
                p-=361;
                if(p<w->grid.width){x=p;y=0;}
                else if((p-=w->grid.width)<w->grid.height-1){x=w->grid.width-1;y=p+1;}
                else if((p-=w->grid.height-1)<w->grid.width-1){x=w->grid.width-2-p;y=w->grid.height-1;}
                else {p-=w->grid.width-1;x=0;y=w->grid.height-2-p;}
            }
            if(!walkable(w,x,y))continue;
            attempt++;
            found=spawn_at(w,&candidate,x,y);
        }
        s->spawn_cursor%=total;
        if(!found){s->spawn_retry_milli=10000;return;}
        s->wyverns[d->wyvern_total] = candidate;
        d->wyvern_total++;
        d->wyvern_alive++;
        d->wyvern_pending--;
        events_push_raid(&w->events, CORE_EVT_WYVERN_SPAWNED, candidate.id, candidate.x_milli,
                         candidate.y_milli, candidate.hp);
    }
}
void battle_damage_wyvern(CoreWorld *w, int id, int damage) {
    int index = id - 0x40000001;
    if (index < 0 || index >= CORE_MAX_WYVERNS || damage <= 0)
        return;
    CoreWyvernView *v = &w->battle.saved.wyverns[index];
    if (!v->alive || w->battle.saved.dragon.state != CORE_DRAGON_ACTIVE)
        return;
    v->hp = v->hp > damage ? v->hp - damage : 0;
    if (!v->hp) {
        v->alive = 0;
        v->killed = 1;
        w->battle.saved.dragon.wyvern_alive--;
        w->battle.saved.wyvern_kills++;
        w->stats.enemies_killed++;
        int amounts[CORE_RES_COUNT] = {0};
        amounts[CORE_RES_GOLD] = (int[]){3, 4, 6}[w->difficulty];
        battle_loot(w, CORE_LOOT_WYVERN, id, 0, v->x_milli, v->y_milli, amounts, CORE_LEDGER_RAID, 0);
    }
}
static int in_range(World *w, const CoreWyvernView *v) {
    if (v->target_kind == CORE_BATTLE_BUILDING) {
        Building *b = entity_find_building(w, v->target_id);
        return b && b->hp > 0 && b->state == CORE_BSTATE_ACTIVE &&
               building_distance(b, v->x_milli, v->y_milli) <= 1000;
    }
    Villager *person = entity_find_villager(w, v->target_id);
    if (!person || person->inside_building || person->health <= 0) return 0;
    double dx = (double)person->current_x_milli - v->x_milli, dy = (double)person->current_y_milli - v->y_milli;
    return dx * dx + dy * dy <= 1000000;
}
void battle_wyverns_step(World *w, int elapsed) {
    w->battle.saved.spawn_retry_milli=exp_clamp(w->battle.saved.spawn_retry_milli-elapsed,0,10000);
    for (int i = 0; i < w->battle.saved.dragon.wyvern_total; i++) {
        CoreWyvernView *v = &w->battle.saved.wyverns[i];
        if (!v->alive) continue;
        v->cooldown_milli = exp_clamp(v->cooldown_milli - elapsed, 0, 1000000);
        v->sweep_cooldown_milli = exp_clamp(v->sweep_cooldown_milli - elapsed, 0, 180000);
        v->route_remaining_milli = exp_clamp(v->route_remaining_milli - elapsed, 0, 10000);
        if (v->attack_remaining_milli > 0) {
            v->attack_remaining_milli = exp_clamp(v->attack_remaining_milli - elapsed, 0, 6000);
            if (!v->attack_remaining_milli) {
                if (in_range(w, v)) {
                    int damage = (int[]){10, 13, 17}[w->difficulty];
                    if (v->target_kind == CORE_BATTLE_BUILDING)
                        battle_damage_building(w, v->target_id, damage, v->id);
                    else battle_damage_person(w, v->target_id, damage, v->id);
                }
                v->cooldown_milli = (int[]){50000, 45000, 42000}[w->difficulty];
            }
            continue;
        }
        if (!v->sweep_cooldown_milli) {
            int hit=0,previous_id=0;
            for(int strike=0;strike<2;strike++) {
                Villager *nearest=NULL;double best=1000001;
                for(int j=0;j<w->villager_count;j++) {
                    Villager *person=w->villagers[j];
                    if(person->id==previous_id || person->inside_building || person->health<=0 || !person->workplace || !expansion_military(person->workplace->type))continue;
                    double dx=(double)person->current_x_milli-v->x_milli,dy=(double)person->current_y_milli-v->y_milli,distance2=dx*dx+dy*dy;
                    if(distance2<=1000000 && (distance2<best || (distance2==best && (!nearest || person->id<nearest->id)))){best=distance2;nearest=person;}
                }
                if(!nearest)break;
                previous_id=nearest->id;
                battle_damage_person(w,nearest->id,((int[]){10,13,17}[w->difficulty]*70+50)/100,v->id);hit++;
            }
            if (hit) {
                v->sweep_cooldown_milli = 180000;
                v->attack_serial++;
            }
        }
        if (in_range(w, v)) {
            if (!v->cooldown_milli) {
                v->attack_remaining_milli = 6000;
                v->attack_serial++;
            }
            continue;
        }
        int tx = v->next_x * 1000 + 500, ty = v->next_y * 1000 + 500;
        if (!v->target_id || v->route_revision != w->grid.cost_rev ||
            (v->x_milli == tx && v->y_milli == ty)) {
            if (!target_path(w, v)) continue;
            tx = v->next_x * 1000 + 500; ty = v->next_y * 1000 + 500;
        }
        if (!walkable(w, v->next_x, v->next_y)) {
            v->target_id = 0;
            continue;
        }
        double dx = (double)tx - v->x_milli, dy = (double)ty - v->y_milli, length = sqrt(dx * dx + dy * dy);
        int credit = elapsed * (int[]){900, 1000, 1100}[w->difficulty] + v->move_remainder;
        double move = credit / 10000;
        v->move_remainder = credit % 10000;
        if (move > length) move = length;
        if (length > 0) {
            int mx = (int)lround(dx * move / length), my = (int)lround(dy * move / length);
            v->x_milli += mx; v->y_milli += my;
            v->walk_milli = (v->walk_milli + abs(mx) + abs(my)) % 800;
            v->facing = abs(mx) > abs(my) ? (mx >= 0 ? 1 : 3) : (my >= 0 ? 0 : 2);
        }
    }
}
