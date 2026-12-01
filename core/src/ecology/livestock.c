/* expansion_animals.c — 실제 야생 개체와 먹이·번식·수용량을 갖는 가축 */
#include "expansion.h"
#include "placement.h"
#include "population.h"
#include <string.h>

static const int MATURE[7] = {24, 12, 16, 8, 14, 18, 10}, PERIOD[7] = {24, 12, 16, 8, 16, 20, 12},
                 BABIES[7] = {1, 2, 1, 2, 1, 1, 2};
static const int LIFE[7] = {72, 30, 48, 28, 45, 55, 32};
static const int KINDS[7] = {7, 9, 8, 10, 32, 33, 34}, FEED[7] = {600, 450, 350, 150, 300, 420, 210};
static const int OUTPUT[7] = {1000, 0, 450, 350, 500, 200, 250}, MEAT[7] = {30, 18, 12, 2, 14, 18, 7};
static const int LEATHER[7] = {6, 3, 3, 0, 3, 5, 1}, PRICE[7] = {35, 14, 18, 5, 20, 27, 9};
static const int ALLOWED[2][7] = {{0, 1, 1, 1, 0, 0, 1}, {1, 0, 1, 0, 1, 1, 1}};
CORE_API int32_t core_expansion_livestock_capacity(int32_t type) {
    return type==CORE_BLD_RANCH?6:type==CORE_BLD_PASTURE?16:type==CORE_BLD_BREEDING_CENTER?14:0;
}
static int allowed(int type,int k) {return type==CORE_BLD_BREEDING_CENTER?1:type==CORE_BLD_RANCH?ALLOWED[0][k]:type==CORE_BLD_PASTURE?ALLOWED[1][k]:0;}
int expansion_livestock_slot(int kind) {
    for (int i = 0; i < CORE_EXP_LIVESTOCK; i++)
        if (KINDS[i] == kind)
            return i;
    return -1;
}
static int livestock(int kind) { return expansion_livestock_slot(kind); }
/* 실제 소비와 자원 경고가 같은 연령·초지·겨울 계산을 사용합니다. */
int expansion_animal_feed(const World *w, const CoreAnimalView *a, const Building *b) {
    int k = livestock(a->kind);
    const ExpansionState *e = w->expansion;
    if (k < 0 || !e || !b || b->state != CORE_BSTATE_ACTIVE)
        return 0;
    int feed = FEED[k] / (a->age < MATURE[k] ? 2 : 1), grass = 0;
    if (b->type == CORE_BLD_PASTURE && (k == 0 || k == 2 || k >= 4) && exp_season(w) != 3) {
        for (int y = b->y - 3; y < b->y + b->h + 3; y++)
            for (int x = b->x - 3; x < b->x + b->w + 3; x++)
                if (grid_in_bounds(&w->grid, x, y) && expansion_center_distance(b, x, y) <= 3 &&
                    e->tiles[grid_index(&w->grid, x, y)].biome == CORE_BIOME_GRASS)
                    grass++;
        if (grass >= 12)
            feed = k == 6 ? (feed * 850 + 999) / 1000 : (feed + 1) / 2;
    }
    return b->type==CORE_BLD_BREEDING_CENTER?(feed*1200+999)/1000:feed;
}
CORE_API int32_t core_expansion_livestock_info(int32_t kind, int32_t type, CoreLivestockInfo *out) {
    if (!out)
        return CORE_ERR_NULL_ARG;
    int k = livestock(kind);
    if (k < 0 || !core_expansion_livestock_capacity(type))
        return CORE_ERR_INVALID_ARG;
    *out = (CoreLivestockInfo){kind,
                               k,
                               MATURE[k],
                               LIFE[k],
                               FEED[k],
                               k == 5 ? CORE_RES_LEATHER : CORE_RES_FOOD,
                               OUTPUT[k],
                               PERIOD[k],
                               BABIES[k],
                               MEAT[k],
                               LEATHER[k],
                               PRICE[k],
                               allowed(type,k)};
    return CORE_OK;
}
CORE_API int32_t core_expansion_hit_animal(CoreWorld *w, int32_t id, int32_t damage, int32_t source_kind,
                                           int32_t source_id) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || source_kind < 1 || source_kind > 2 || damage < 1 || damage > 10000)
        return CORE_ERR_INVALID_ARG;
    if (source_kind == 1 ? !entity_find_building(w, source_id) : !entity_find_villager(w, source_id))
        return CORE_ERR_NOT_FOUND;
    for (int i = 0; i < w->expansion->animal_count; i++) {
        CoreAnimalView *a = &w->expansion->animals[i];
        if (a->id != id || !a->alive)
            continue;
        if (a->owner)
            return CORE_ERR_REJECTED;
        if (damage > 0) {
            a->attacker_kind = source_kind;
            a->attacker_id = source_id;
            a->retaliation_until = w->clock.tick + 144;
            a->retaliate_id = source_kind == 2 ? source_id : 0;
            a->threat_until_tick = w->clock.tick + 144;
        }
        int result = core_expansion_damage_animal(w, id, damage);
        if (result == CORE_OK && !a->alive && source_kind == 2) {
            const Villager *hunter = entity_find_villager(w, source_id);
            if (hunter && hunter->workplace &&
                (hunter->workplace->type == CORE_BLD_HUNTER_CAMP ||
                 hunter->workplace->type == CORE_BLD_HUNTING_LODGE) &&
                core_expansion_outfit(w, hunter->id) > 0) {
                achievement_note(w, ACH_TOTAL_HUNTS);
                achievement_refresh(w);
            }
        }
        return result;
    }
    return CORE_ERR_NOT_FOUND;
}
static CoreAnimalView *new_animal(World *w, int kind, int owner, int age) {
    ExpansionState *e = w->expansion;
    CoreAnimalView *a = NULL;
    int i;
    for (i = 0; i < e->animal_count; i++)
        if (!e->animals[i].alive) {
            a = &e->animals[i];
            break;
        }
    if (!a) {
        if (e->animal_count >= CORE_EXP_MAX_ANIMALS)
            return NULL;
        a = &e->animals[e->animal_count++];
    }
    memset(a, 0, sizeof(*a));
    a->id = e->next_animal_id++;
    a->kind = kind;
    a->owner = owner;
    a->age = age;
    a->alive = 1;
    a->hp = EXP_ANIMALS[kind].hp;
    a->breed_day = exp_day(w) + (livestock(kind) >= 0 ? PERIOD[livestock(kind)] : 24);
    return a;
}
static int occupancy(const ExpansionState *e, int owner) {
    int i, count = 0;
    for (i = 0; i < e->animal_count; i++)
        if (e->animals[i].alive && e->animals[i].owner == owner)
            count++;
    return count;
}
static int daily_output(const CoreAnimalView *a,const Building *b,int k,int labor,int fed) {
    if(a->age<MATURE[k])return 0;
    int age=exp_clamp((a->age-MATURE[k])*1000/(LIFE[k]-MATURE[k]),0,1000);
    int64_t out=(int64_t)OUTPUT[k]*(1000+age*3/4)*labor*fed/1000000000LL;
    if(b->type==CORE_BLD_BREEDING_CENTER)out=out*2100/1000;
    return out>INT32_MAX?INT32_MAX:(int)out;
}
static int animal_bank(World *w,CoreAnimalView *a,int resource,int amount,int category) {
    Building *b=entity_find_building(w,a->owner);
    int actual=expansion_bank_add_from_building(w,b,resource,amount,category);
    if(!a->production.day_serial)expansion_record_roll(&a->production,exp_day(w));
    int day=w->expansion->production_day_override?w->expansion->production_day_override:exp_day(w);
    expansion_record_add(&a->production,day,resource,actual);a->production_owner=a->owner;return actual;
}
CORE_API int32_t core_expansion_livestock_prediction(const CoreWorld *w,int32_t id,int32_t *res,int32_t *out,int32_t *feed) {
    if(!w || !res || !out || !feed)return CORE_ERR_NULL_ARG;
    for(int i=0;i<w->expansion->animal_count;i++) {
        const CoreAnimalView *a=&w->expansion->animals[i];if(a->id!=id || !a->alive)continue;
        const Building *b=entity_find_building(w,a->owner);int k=livestock(a->kind);
        if(!b || k<0)return CORE_ERR_REJECTED;
        *res=k==5?CORE_RES_LEATHER:CORE_RES_FOOD;*feed=expansion_animal_feed(w,a,b);
        int fed=a->starve_days?0:1000;*out=daily_output(a,b,k,expansion_labor_milli(w,b),fed);return CORE_OK;
    }
    return CORE_ERR_NOT_FOUND;
}
static void slaughter(World *w, CoreAnimalView *a) {
    int k = livestock(a->kind);
    if (k < 0)
        return;
    a->alive = 0;
    (void)animal_bank(
        w, a, CORE_RES_FOOD,
        MEAT[k] * 1000 * (1000 + exp_clamp((a->age - MATURE[k]) * 1000 / (LIFE[k] - MATURE[k]), 0, 1000)) /
            1000,
        CORE_LEDGER_PRODUCTION);
    (void)animal_bank(w, a, CORE_RES_LEATHER, LEATHER[k] * 1000, CORE_LEDGER_PRODUCTION);
}
void expansion_animal_daily(World *w) {
    ExpansionState *e = w->expansion;
    int initial = e->animal_count;
    uint16_t fed[CORE_EXP_MAX_ANIMALS] = {0};
    for (int j = 0; j < w->building_count; j++)
        w->buildings[j]->feed_milli = 0;
    /* 사료는 전날 잔고로 지불하고, 그 다음 나이를 증가시킵니다. */
    for (int i = 0; i < initial; i++) {
        CoreAnimalView *a = &e->animals[i];
        if (!a->alive)
            continue;
        if (!a->owner) {
            a->age++;
            continue;
        }
        Building *b = entity_find_building(w, a->owner);
        int k = livestock(a->kind);
        if (!b || b->state != CORE_BSTATE_ACTIVE || k < 0) {
            a->alive = 0;
            continue;
        }
        int feed = expansion_animal_feed(w, a, b);
        int paid = exp_clamp(expansion_bank_have(w, CORE_RES_FOOD), 0, feed);
        (void)animal_bank(w, a, CORE_RES_FOOD, -paid, CORE_LEDGER_CONSUMPTION);
        b->feed_milli += paid;
        fed[i] = (uint16_t)(paid * 1000 / feed);
        a->age++;
        if (paid < feed) {
            if (++a->starve_days >= 2)
                a->hp -= 5;
            if (a->hp <= 0) {
                a->hp = 0;
                a->alive = 0;
            }
        } else
            a->starve_days = 0;
    }
    for (int i = 0; i < initial; i++) {
        CoreAnimalView *a = &e->animals[i];
        if (!a->alive || !a->owner)
            continue;
        Building *b = entity_find_building(w, a->owner);
        int k = livestock(a->kind), factor = expansion_labor_milli(w, b);
        if (k < 0)
            continue;
        if (a->age >= MATURE[k]) {
            int out=daily_output(a,b,k,factor,fed[i]);
            (void)animal_bank(w,a,k==5?CORE_RES_LEATHER:CORE_RES_FOOD,out,CORE_LEDGER_PRODUCTION);
        }
        if (a->age >= LIFE[k])
            slaughter(w, a);
    }
    for (int j = 0; j < w->building_count; j++) {
        Building *b = w->buildings[j];
        if (b->state != CORE_BSTATE_ACTIVE || !core_expansion_livestock_capacity(b->type))
            continue;
        int factor = expansion_labor_milli(w, b), cap = core_expansion_livestock_capacity(b->type);
        for (int k = 0; k < CORE_EXP_LIVESTOCK; k++) {
            if (!allowed(b->type,k))
                continue;
            int adults = 0, full = 1;
            for (int i = 0; i < initial; i++)
                if (e->animals[i].alive && e->animals[i].owner == b->id && e->animals[i].kind == KINDS[k]) {
                    adults += e->animals[i].age >= MATURE[k];
                    full &= fed[i] == 1000;
                }
            if (adults < 2 || !full || !factor)
                continue;
            b->breeding_progress[k] =
                exp_clamp(b->breeding_progress[k] + exp_clamp(expansion_sqrt_milli(factor), 0, 2500) * (b->type==CORE_BLD_BREEDING_CENTER?1900:1000) / 1000, 0,
                          PERIOD[k] * 1000);
            if (b->breeding_progress[k] < PERIOD[k] * 1000 || cap - occupancy(e, b->id) < BABIES[k])
                continue;
            int free = CORE_EXP_MAX_ANIMALS - e->animal_count;
            for (int i = 0; i < e->animal_count; i++)
                free += !e->animals[i].alive;
            if (free < BABIES[k])
                continue;
            for (int n = 0; n < BABIES[k]; n++) {
                CoreAnimalView *baby = new_animal(w, KINDS[k], b->id, 0);
                baby->x_milli = (b->x + b->w / 2) * 1000 + 500;
                baby->y_milli = (b->y + b->h / 2) * 1000 + 500;
            }
            b->breeding_progress[k] -= PERIOD[k] * 1000;
        }
    }
}
CORE_API int32_t core_expansion_damage_animal(CoreWorld *w, int32_t animal_id, int32_t damage) {
    int i;
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || damage < 1 || damage > 10000)
        return CORE_ERR_INVALID_ARG;
    for (i = 0; i < w->expansion->animal_count; i++) {
        CoreAnimalView *a = &w->expansion->animals[i];
        if (a->id != animal_id || !a->alive)
            continue;
        a->hp = exp_clamp(a->hp - damage, 0, EXP_ANIMALS[a->kind].hp);
        if (!a->hp) {
            a->alive = 0;
            a->attack_remaining_milli = 0;
            if (!a->owner) {
                int amounts[CORE_RES_COUNT] = {0};
                amounts[CORE_RES_FOOD] = EXP_ANIMALS[a->kind].food;
                amounts[CORE_RES_LEATHER] = EXP_ANIMALS[a->kind].leather;
                amounts[CORE_RES_MANA] = EXP_ANIMALS[a->kind].mana_drop;
                battle_loot(w, CORE_LOOT_WILD, a->id, 0, a->x_milli, a->y_milli, amounts,
                             CORE_LEDGER_PRODUCTION, 0);
                if (expansion_is_phantom(a->kind)) {
                    static const int lo[6] = {35, 24, 35, 45, 50, 30}, hi[6] = {55, 40, 55, 65, 70, 50};
                    int *timers =
                        a->phantom_slot ? w->expansion->phantom_second_day : w->expansion->phantom_next_day;
                    timers[a->kind - 24] =
                        exp_day(w) + rng_range(&w->rng, lo[a->kind - 24], hi[a->kind - 24]);
                }
            }
            expansion_ecology_recount(w);
        }
        return CORE_OK;
    }
    return CORE_ERR_NOT_FOUND;
}
static void animal_impact(World *w, CoreAnimalView *a) {
    a->attack_remaining_milli = 0;
    if (a->target_id < 0) {
        Building *b = entity_find_building(w, -a->target_id);
        if (!a->alive || !b || b->state != CORE_BSTATE_ACTIVE || a->attacker_kind != 1 ||
            a->attacker_id != b->id || a->retaliation_until < w->clock.tick)
            return;
        int x = a->x_milli / 1000, y = a->y_milli / 1000;
        int distance = (x < b->x           ? b->x - x
                        : x >= b->x + b->w ? x - b->x - b->w + 1
                                           : 0) +
                       (y < b->y           ? b->y - y
                        : y >= b->y + b->h ? y - b->y - b->h + 1
                                           : 0);
        if (distance <= EXP_ANIMALS[a->kind].attack_range) {
            b->damage_kind = 2;
            b->damage_source = a->id;
            b->damage_tick = w->clock.tick;
            placement_damage(w, b, EXP_ANIMALS[a->kind].attack);
        }
        return;
    }
    Villager *v = entity_find_villager(w, a->target_id);
    if (!a->alive || !v || v->inside_building || v->incoming || v->state == CORE_VS_LEAVING ||
        exp_dist(a->x_milli / 1000, a->y_milli / 1000, v->current_x_milli / 1000, v->current_y_milli / 1000) >
            EXP_ANIMALS[a->kind].attack_range)
        return;
    a->threat_until_tick = w->clock.tick + 144;
    int damage = EXP_ANIMALS[a->kind].attack;
    damage = expansion_defend_damage(v, damage);
    v->damage_kind = 2;
    v->damage_source = a->id;
    v->health -= damage;
    expansion_hurt(w, v, damage, 0);
    v->needs.safety = exp_clamp(v->needs.safety - 10, 0, 100);
    if (v->health <= 0)
        population_kill(w, v, CORE_DEATH_WILDLIFE);
}
CORE_API int32_t core_expansion_advance_animal_attacks(CoreWorld *w, int32_t elapsed_milli) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || elapsed_milli < 0 || elapsed_milli > 10000)
        return CORE_ERR_INVALID_ARG;
    for (int i = 0; i < w->expansion->animal_count; i++) {
        CoreAnimalView *a = &w->expansion->animals[i];
        if (a->attack_remaining_milli <= 0)
            continue;
        a->attack_remaining_milli -= elapsed_milli;
        if (a->attack_remaining_milli <= 0)
            animal_impact(w, a);
    }
    return CORE_OK;
}
void expansion_animals_tick(World *w) {
    ExpansionState *e = w->expansion;
    for (int i = 0; i < e->animal_count; i++) {
        CoreAnimalView *a = &e->animals[i];
        const CoreAnimalInfo *info = &EXP_ANIMALS[a->kind];
        int x = a->x_milli / 1000, y = a->y_milli / 1000, nearest = -1, distance = 13;
        int active = 0, aggressive;
        /* 새 반격 두 종은10분 격자의 나머지를 이월해28분의 장기 평균을 지킵니다. */
        int precise_counter = a->kind == 30 || a->kind == 37;
        if (!a->alive || a->owner)
            continue;
        int land = grid_index(&w->grid, x, y);
        if (!e->tiles[land].water_id)
            a->last_land_biome = e->tiles[land].biome;
        if (a->retaliation_until < w->clock.tick) {
            a->attacker_kind = 0;
            a->attacker_id = 0;
            a->retaliate_id = 0;
        }
        aggressive = info->behavior == 2 || a->retaliate_id;
        a->attack_cooldown_milli =
            exp_clamp(a->attack_cooldown_milli - (a->attack_cooldown_milli > 0 ? 10000 : 0),
                      precise_counter ? -9999 : 0, 60000);
        /* 순수 코어 호출자는 세부 시간을 보고하지 않으므로 다음 틱에서 미처리 타격을 마칩니다. */
        if (a->attack_remaining_milli > 0 && a->attack_tick < w->clock.tick)
            animal_impact(w, a);
        if (a->attacker_kind == 1 && info->attack) {
            Building *b = entity_find_building(w, a->attacker_id);
            if (!b || b->state != CORE_BSTATE_ACTIVE) {
                a->attacker_kind = 0;
                a->attacker_id = 0;
                if (a->attack_cooldown_milli < 0)
                    a->attack_cooldown_milli = 0;
                continue;
            }
            int building_distance = (x < b->x           ? b->x - x
                                     : x >= b->x + b->w ? x - b->x - b->w + 1
                                                        : 0) +
                                    (y < b->y           ? b->y - y
                                     : y >= b->y + b->h ? y - b->y - b->h + 1
                                                        : 0);
            if (building_distance <= info->attack_range && a->attack_cooldown_milli <= 0 &&
                !a->attack_remaining_milli) {
                a->target_id = -b->id;
                a->attack_tick = w->clock.tick;
                a->attack_remaining_milli = 2400;
                a->attack_cooldown_milli =
                    info->attack_minutes * 1000 + (precise_counter ? a->attack_cooldown_milli : 0);
            } else if (building_distance > info->attack_range) {
                int xx = x + (b->door_x > x ? 1 : b->door_x < x ? -1 : 0), yy = y;
                if (xx == x)
                    yy += b->door_y > y ? 1 : b->door_y < y ? -1 : 0;
                if (grid_in_bounds(&w->grid, xx, yy) && !w->grid.block[grid_index(&w->grid, xx, yy)] &&
                    w->grid.cost[grid_index(&w->grid, xx, yy)]) {
                    a->x_milli = xx * 1000 + 500;
                    a->y_milli = yy * 1000 + 500;
                }
            }
            if (a->attack_cooldown_milli < 0)
                a->attack_cooldown_milli = 0;
            continue;
        }
        for (int j = 0; j < w->villager_count; j++) {
            Villager *v = w->villagers[j];
            int d = exp_dist(x, y, v->current_x_milli / 1000, v->current_y_milli / 1000);
            active |= d <= 12;
            if (v->inside_building || v->incoming || v->state == CORE_VS_LEAVING)
                continue;
            if (a->retaliate_id && v->id != a->retaliate_id)
                continue;
            if (d < distance) {
                distance = d;
                nearest = j;
            }
        }
        if (precise_counter && a->retaliate_id && nearest >= 0 && distance <= info->attack_range &&
            a->attack_cooldown_milli <= 0 && !a->attack_remaining_milli) {
            a->attack_cooldown_milli += info->attack_minutes * 1000;
            a->attack_tick = w->clock.tick;
            a->target_id = w->villagers[nearest]->id;
            a->attack_remaining_milli = 2400;
        }
        /* 사정거리 밖에서 놓친 공격을 모아 두었다가 연사하지 않습니다. */
        if (a->attack_cooldown_milli < 0)
            a->attack_cooldown_milli = 0;
        if (!active && w->clock.tick % 144)
            continue;
        int p = grid_index(&w->grid, x, y), water = e->tiles[p].water_id && !w->grid.road[p];
        int cost = w->grid.cost[p] == CORE_COST_GATE ? 67 : w->grid.cost[p];
        int speed = info->speed_milli;
        if (water)
            speed = speed * info->swim_milli / 1000;
        else
            speed = speed * 100 / (cost && cost < 253 ? cost : 100);
        a->move_acc += speed;
        if (a->move_acc < 3000)
            continue;
        a->move_acc -= 3000;
        int dx = rng_range(&w->rng, -1, 1), dy = rng_range(&w->rng, -1, 1);
        if (nearest >= 0 && distance <= (aggressive ? 6 : 3)) {
            Villager *v = w->villagers[nearest];
            int vx = v->current_x_milli / 1000, vy = v->current_y_milli / 1000, sign = aggressive ? 1 : -1;
            dx = (vx > x ? 1 : vx < x ? -1 : 0) * sign;
            dy = (vy > y ? 1 : vy < y ? -1 : 0) * sign;
        }
        /* 동물도 네 방향 인접 칸만 이동해 모서리 벽을 통과하지 않습니다. */
        if (dx && dy) {
            if ((a->id + w->clock.tick) & 1)
                dx = 0;
            else
                dy = 0;
        }
        int xx = x + dx, yy = y + dy;
        if (grid_in_bounds(&w->grid, xx, yy)) {
            int n = grid_index(&w->grid, xx, yy), region = e->region_map[n];
            CoreHabitatView *r = &e->regions[region];
            int swimming = w->grid.terrain[n] == CORE_TERRAIN_WATER && !w->grid.road[n];
            int capacity = region == a->region ||
                           (r->count < r->count_cap && r->biomass + info->biomass <= r->capacity &&
                            (info->behavior != 2 || expansion_is_phantom(a->kind) ||
                             r->aggressive < exp_clamp((r->count_cap + 3) / 4, 2, 100)));
            if (!w->grid.block[n] && (w->grid.cost[n] || (swimming && info->swim_milli)) && capacity &&
                !(info->behavior == 2 && exp_day(w) <= 10 && exp_dist(xx, yy, w->keep_x, w->keep_y) < 12)) {
                if (region != a->region) {
                    CoreHabitatView *old = &e->regions[a->region];
                    old->count--;
                    old->biomass -= info->biomass;
                    old->aggressive -= !expansion_is_phantom(a->kind) && info->behavior == 2;
                    r->count++;
                    r->biomass += info->biomass;
                    r->aggressive += !expansion_is_phantom(a->kind) && info->behavior == 2;
                    a->region = region;
                }
                x = xx;
                y = yy;
            }
        }
        a->x_milli = x * 1000 + 500;
        a->y_milli = y * 1000 + 500;
        if (!precise_counter && aggressive && nearest >= 0 && info->attack &&
            (exp_day(w) > 10 || exp_dist(x, y, w->keep_x, w->keep_y) >= 12)) {
            Villager *v = w->villagers[nearest];
            int d = exp_dist(x, y, v->current_x_milli / 1000, v->current_y_milli / 1000);
            if (d <= 3 && !expansion_hunter_threat(w, v, a->id) &&
                (!v->workplace || !expansion_military(v->workplace->type)))
                v->hold_ticks = 12;
            if (d <= info->attack_range && !a->attack_cooldown_milli && !a->attack_remaining_milli) {
                a->attack_cooldown_milli = info->attack_minutes * 1000;
                a->attack_tick = w->clock.tick;
                a->target_id = v->id;
                a->attack_remaining_milli = 2400;
            }
        }
    }
}
CORE_API int32_t core_expansion_copy_animals(const CoreWorld *w, CoreAnimalView *out, int32_t capacity,
                                             int32_t *count) {
    int i, n = 0;
    if (!w || !count)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    for (i = 0; i < w->expansion->animal_count; i++)
        if (w->expansion->animals[i].alive)
            n++;
    *count = n;
    if (capacity < n)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (n && !out)
        return CORE_ERR_NULL_ARG;
    n = 0;
    for (i = 0; i < w->expansion->animal_count; i++)
        if (w->expansion->animals[i].alive)
            out[n++] = w->expansion->animals[i];
    return CORE_OK;
}
CORE_API int32_t core_expansion_buy_animal(CoreWorld *w, int32_t id, int32_t kind) {
    Building *b;
    CoreAnimalView *a;
    int k = livestock(kind);
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || k < 0)
        return CORE_ERR_INVALID_ARG;
    b = entity_find_building(w, id);
    if (!b)
        return CORE_ERR_NOT_FOUND;
    if (!core_expansion_livestock_capacity(b->type) || b->state != CORE_BSTATE_ACTIVE ||
        occupancy(w->expansion, id) >= core_expansion_livestock_capacity(b->type) ||
        !allowed(b->type,k) || expansion_bank_have(w, CORE_RES_GOLD) < PRICE[k] * 1000)
        return CORE_ERR_REJECTED;
    a = new_animal(w, kind, id, 0);
    if (!a)
        return CORE_ERR_REJECTED;
    (void)expansion_bank_add(w, CORE_RES_GOLD, -PRICE[k] * 1000, CORE_LEDGER_TRADE);
    a->x_milli = (b->x + b->w / 2) * 1000 + 500;
    a->y_milli = (b->y + b->h / 2) * 1000 + 500;
    return CORE_OK;
}
