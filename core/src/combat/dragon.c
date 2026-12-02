/* 고정 달력의 비행 보스. 행동·피격·보상은 화면 프레임과 독립적으로 확정합니다. */
#include "expansion.h"
#include "placement.h"
#include "population.h"
#include "rank.h"
#include <math.h>
#include <string.h>

#define DRAGON_SPAWN_TICK (228 * 144 + 72)
#define DRAGON_SOURCE_ID 0x40000000
static int remaining(int value, int elapsed) { return value > elapsed ? value - elapsed : 0; }
static double distance(int x, int y, int xx, int yy) {
    double dx = (double)x - xx, dy = (double)y - yy;
    return sqrt(dx * dx + dy * dy);
}
static int scaled_damage(const World *w, int damage) {
    return (damage * (int[]){85, 100, 125}[w->difficulty] + 50) / 100;
}
CORE_API int32_t core_building_can_hit_air(int32_t type) {
    return type == CORE_BLD_WATCHTOWER || type == CORE_BLD_TOWER || type == CORE_BLD_CROSSBOW_TOWER ||
           type == CORE_BLD_CANNON_TOWER || type == CORE_BLD_OUTPOST || type == CORE_BLD_ARCANE_TOWER;
}
CORE_API int32_t core_person_combat(const CoreVillagerView *v, int32_t type, CorePersonCombatView *out,
                                    int32_t size) {
    if (!v || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    *out = (CorePersonCombatView){0};
    int hunting = type == CORE_BLD_HUNTER_CAMP || type == CORE_BLD_HUNTING_LODGE;
    if (!hunting && !expansion_military(type))
        return CORE_ERR_REJECTED;
    int efficiency = exp_clamp(v->work_efficiency, 0, 10000);
    int base = hunting ? (type == CORE_BLD_HUNTER_CAMP ? 4 : 7) : type == CORE_BLD_GARRISON ? 13 : 10;
    out->damage = (base * ((hunting ? 8000 : 7000) + (hunting ? 20 : 30) * efficiency) + 5000) / 10000;
    out->range = hunting ? (type == CORE_BLD_HUNTER_CAMP ? 3 : 4) : 1;
    int denominator = 9000 + 10 * efficiency;
    out->cooldown_minutes = hunting ? (type == CORE_BLD_HUNTER_CAMP ? 30 : 25)
                                    : exp_clamp((150000 + denominator / 2) / denominator, 8, 100);
    return CORE_OK;
}
CORE_API int32_t core_get_dragon_raid(const CoreWorld *w, CoreDragonRaidView *out, int32_t size) {
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    *out = w->battle.saved.dragon;
    out->countdown_ticks = DRAGON_SPAWN_TICK > w->clock.tick ? DRAGON_SPAWN_TICK - w->clock.tick : 0;
    return CORE_OK;
}
CORE_API int32_t core_copy_wyverns(const CoreWorld *w, CoreWyvernView *out, int32_t capacity,
                                   int32_t *written) {
    if (!w || !written || (!out && capacity > 0))
        return CORE_ERR_NULL_ARG;
    if (capacity < 0)
        return CORE_ERR_INVALID_ARG;
    int count = w->battle.saved.dragon.wyvern_total;
    *written = count;
    if (capacity < count)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (count)
        memcpy(out, w->battle.saved.wyverns, (size_t)count * sizeof(*out));
    return CORE_OK;
}
CORE_API int32_t core_copy_battle_shots(const CoreWorld *w, CoreBattleShotView *out, int32_t capacity,
                                        int32_t *written) {
    if (!w || !written || (!out && capacity > 0))
        return CORE_ERR_NULL_ARG;
    if (capacity < 0)
        return CORE_ERR_INVALID_ARG;
    *written = 0;
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++)
        *written += w->battle.saved.shots[i].id != 0;
    if (capacity < *written)
        return CORE_ERR_BUFFER_TOO_SMALL;
    int n = 0;
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++)
        if (w->battle.saved.shots[i].id)
            out[n++] = w->battle.saved.shots[i];
    return CORE_OK;
}
int battle_suppresses_raids(const CoreWorld *w) {
    const CoreDragonRaidView *d = &w->battle.saved.dragon;
    return d->state == CORE_DRAGON_ACTIVE ||
           (d->state != CORE_DRAGON_DEFEATED && w->clock.tick >= 225 * 144 + 36) ||
           w->clock.tick < d->grace_until_tick;
}
int battle_suppresses_events(const CoreWorld *w) {
    const CoreDragonRaidView *d = &w->battle.saved.dragon;
    return d->state == CORE_DRAGON_ACTIVE ||
           (d->state != CORE_DRAGON_DEFEATED && w->clock.tick >= 222 * 144) ||
           w->clock.tick < d->grace_until_tick;
}
void battle_damage_building(CoreWorld *w, int id, int damage, int source) {
    Building *b = entity_find_building(w, id);
    if (!b || b->state == CORE_BSTATE_RUINED)
        return;
    if (expansion_has_research(w, 21) && w->expansion->protected_cells[grid_index(&w->grid, b->x, b->y)]) {
        int cost = expansion_has_research(w, 22) ? 900 : 1000;
        if (expansion_bank_have(w, CORE_RES_MANA) >= cost) {
            (void)expansion_bank_add(w, CORE_RES_MANA, -cost, CORE_LEDGER_RAID);
            damage = damage * 85 / 100;
        }
    }
    damage = damage * (100 - w->research.ward_pct) / 100;
    (void)core_expansion_building_hit(w, id, damage > 0 ? damage : 1, 3, source);
}
void battle_damage_person(CoreWorld *w, int id, int damage, int source) {
    Villager *v = entity_find_villager(w, id);
    if (!v || v->incoming || v->state == CORE_VS_LEAVING || v->health <= 0)
        return;
    if (v->workplace && expansion_military(v->workplace->type) && expansion_has_research(w, 11))
        damage = damage * 90 / 100;
    damage = expansion_defend_damage(v, damage);
    v->damage_kind = 3;
    v->damage_source = source;
    v->health -= damage;
    expansion_hurt(w, v, damage, source);
    if (v->health <= 0)
        population_kill(w, v, CORE_DEATH_RAID);
}
static void finish(World *w, int defeated) {
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    if (d->state != CORE_DRAGON_ACTIVE)
        return;
    d->state = defeated ? CORE_DRAGON_DEFEATED : CORE_DRAGON_FAILED;
    d->action_stage = d->windup_remaining_milli = d->roar_remaining_milli = 0;
    d->wyvern_pending = d->wyvern_alive = 0;
    d->ground_action_remaining_milli = 0;
    for (int i = 0; i < CORE_MAX_WYVERNS; i++)
        s->wyverns[i].alive = 0;
    memset(s->shots, 0, sizeof(s->shots));
    w->expansion->alarm = 0;
    if (!defeated)
        return;
    if (!d->reward_committed) {
        w->stats.enemies_killed++;
        d->heart_owned = d->medal_owned = d->reward_committed = d->loot_created = 1;
        Building *keep = world_keep(w);
        d->win_keep_hp_pct = keep->hp * 100 / world_keep_max_hp(w->rank);
        expansion_capacity(w);
        int amounts[CORE_RES_COUNT] = {0};
        amounts[CORE_RES_GOLD] = 500;
        amounts[CORE_RES_MANA] = 200;
        battle_loot(w, CORE_LOOT_DRAGON, DRAGON_SOURCE_ID, 0, d->x_milli, d->y_milli, amounts,
                     CORE_LEDGER_RAID, 1);
    }
    d->grace_until_tick = w->clock.tick + 144;
    w->expansion->next_raid_tick = d->grace_until_tick + 144;
    events_push_raid(&w->events, CORE_EVT_DRAGON_DEFEATED, d->win_keep_hp_pct, 500, 200, 1);
    battle_notify(w, CORE_BATTLE_NOTICE_DEFEATED, 1);
    achievement_refresh(w);
}
void battle_damage_dragon(CoreWorld *w, int damage) {
    CoreDragonRaidView *d = &w->battle.saved.dragon;
    Building *keep = world_keep(w);
    if (d->state != CORE_DRAGON_ACTIVE || damage <= 0)
        return;
    if (!keep || keep->hp <= 0 || w->outcome == CORE_OUTCOME_LOST) {
        finish(w, 0);
        return;
    }
    d->hp = d->hp > damage ? d->hp - damage : 0;
    for (int phase = 2; phase <= 3; phase++) {
        int bit = 1 << (phase - 2), threshold = d->max_hp * (phase == 2 ? 70 : 35) / 100;
        if (d->hp <= threshold && !(d->phase_mask & bit)) {
            d->phase_mask |= bit;
            d->phase = phase;
            if (d->arrived) {
                int due=d->landings_total ? (int[]){260000,460000,760000}[phase-1] -
                                            (d->elapsed_milli-d->landing_started_milli)
                                         : (int[]){90000,130000,180000}[phase-1]-d->hover_elapsed_milli;
                d->next_landing_milli=due>0?due:0;
            }
            d->roar_remaining_milli = 30000;
            d->action_stage = d->windup_remaining_milli = 0;
            d->wyvern_pending += (int[]){1, 2, 4}[w->difficulty];
            events_push_raid(&w->events, CORE_EVT_DRAGON_PHASE, phase, d->hp, d->max_hp, 0);
            battle_notify(w, CORE_BATTLE_NOTICE_PHASE, phase);
        }
    }
    if (!d->hp)
        finish(w, 1);
}
static void spawn(World *w, int direction) {
    CoreDragonRaidView *d = &w->battle.saved.dragon;
    expansion_finish_events(w);
    d->raid_balance_revision=2;
    d->state = CORE_DRAGON_ACTIVE;
    d->air_state = CORE_DRAGON_FLY_FAST;
    d->speed_milli = 2400;
    d->spawn_direction = direction < 0 ? rng_range(&w->rng, 0, 3) : direction;
    d->spawn_tick = w->clock.tick > 0 ? w->clock.tick : 1;
    d->max_hp = d->hp = (int[]){5000, 7200, 10000}[w->difficulty];
    d->phase = 1;
    d->wyvern_limit = (int[]){1, 2, 4}[w->difficulty];
    d->wyvern_total_limit = 2 * d->wyvern_limit;
    Building *keep=world_keep(w);
    d->x_milli = keep->x * 1000 + keep->w * 500;
    d->y_milli = keep->y * 1000 + keep->h * 500;
    if (d->spawn_direction == CORE_DIR_NORTH) d->y_milli = 500;
    if (d->spawn_direction == CORE_DIR_EAST) d->x_milli = w->grid.width * 1000 - 500;
    if (d->spawn_direction == CORE_DIR_SOUTH) d->y_milli = w->grid.height * 1000 - 500;
    if (d->spawn_direction == CORE_DIR_WEST) d->x_milli = 500;
    w->expansion->alarm = 1;
    events_push_raid(&w->events, CORE_EVT_DRAGON_SPAWNED, d->spawn_direction, d->hp, d->x_milli, d->y_milli);
    battle_notify(w, CORE_BATTLE_NOTICE_SPAWN, d->spawn_direction);
}
int battle_debug_dragon(World *w, int direction, int active) {
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    if (!active) {
        finish(w, 0); /* 강제 종료는 토벌 보상·승리로 기록하지 않습니다. */
        for (int i = 0; i < s->notice_count; i++)
            if (s->notices[i].kind != CORE_BATTLE_NOTICE_DEFEATED)
                (void)core_acknowledge_battle_notice(w, s->notices[i].sequence);
        return CORE_OK;
    }
    if (d->state == CORE_DRAGON_ACTIVE || d->reward_committed)
        return CORE_ERR_REJECTED;
    *d = (CoreDragonRaidView){0};
    d->struct_size = sizeof(*d);
    d->difficulty = w->difficulty;
    d->warning_mask = 63;
    d->medal_disqualified=1;
    d->preparation_notified = 1;
    /* 창작 도구의 반복 출현은 이전 시험의 경보를 새 결전에 섞지 않습니다. */
    s->notice_count = s->notice_ack_sequence = s->notice_ack_bits = 0;
    memset(s->dragon_cooldowns, 0, sizeof(s->dragon_cooldowns));
    memset(s->wyverns, 0, sizeof(s->wyverns));
    memset(s->shots, 0, sizeof(s->shots));
    memset(s->air_damage, 0, sizeof(s->air_damage));
    spawn(w, direction);
    return CORE_OK;
}
static int cooldown(int phase, int action) {
    static const int intervals[3][4] = {{75, 200, 230, 220}, {65, 180, 230, 220}, {55, 160, 230, 220}};
    return intervals[phase - 1][action] * 1000;
}
static int windup(int phase, int action) {
    if (action == CORE_DRAGON_BREATH)
        return (45 - phase * 5) * 1000;
    return (action == CORE_DRAGON_SHOCK ? 8 : action == CORE_DRAGON_STORM ? 20 : 25) * 1000;
}
static void choose_action(World *w) {
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    if (!d->arrived || d->air_state >= CORE_DRAGON_DESCENDING || d->roar_remaining_milli || d->action_stage || !d->next_landing_milli)
        return;
    const int priority[4] = {CORE_DRAGON_BREATH, CORE_DRAGON_FIREBALL, CORE_DRAGON_STORM, CORE_DRAGON_SHOCK};
    for (int i = 0; i < 4; i++) {
        int action = priority[i];
        if ((action == CORE_DRAGON_FIREBALL && d->phase < 3) ||
            (action == CORE_DRAGON_STORM && d->phase != 2) || s->dragon_cooldowns[action] > 0)
            continue;
        d->action = action;
        d->action_stage = 1;
        d->windup_remaining_milli = windup(d->phase, action);
        d->action_serial++;
        return;
    }
}
CORE_API int32_t core_dragon_attack_geometry(const CoreWorld *w,CoreDragonAttackGeometry *g,int32_t size) {
    if(!w || !g)return CORE_ERR_NULL_ARG;
    if(size<(int32_t)sizeof(*g))return CORE_ERR_BUFFER_TOO_SMALL;
    const CoreDragonRaidView *d=&w->battle.saved.dragon;const Building *k=world_keep(w);
    int modern=d->raid_balance_revision>=2;
    int kx=modern && k?k->x*1000+k->w*500:w->keep_x*1000+500;
    int ky=modern && k?k->y*1000+k->h*500:w->keep_y*1000+500;
    double dx=(double)kx-d->x_milli,dy=(double)ky-d->y_milli,len=hypot(dx,dy);
    if(len<1)len=1;
    *g=(CoreDragonAttackGeometry){d->x_milli+(int)lround(dx/len*(modern?2000:0)),d->y_milli+(int)lround(dy/len*(modern?2000:0)),kx+(int)lround(dx/len*1000),ky+(int)lround(dy/len*1000),modern?1750:1000,modern?3000:2500,kx,ky,modern?DRAGON_HOVER_RADIUS_MILLI:3500};
    return CORE_OK;
}
static int in_area(const World *w,int action,int x,int y) {
    const CoreDragonRaidView *d=&w->battle.saved.dragon;CoreDragonAttackGeometry g;
    (void)core_dragon_attack_geometry(w,&g,sizeof(g));
    if(action==CORE_DRAGON_FIREBALL)return distance(x,y,g.keep_x_milli,g.keep_y_milli)<=g.fireball_radius_milli;
    if(action==CORE_DRAGON_STORM)return distance(x,y,d->x_milli,d->y_milli)<=3000;
    double dx=(double)g.end_x_milli-g.start_x_milli,dy=(double)g.end_y_milli-g.start_y_milli;
    double len=hypot(dx,dy);if(len<1)return 0;
    double along=((x-g.start_x_milli)*dx+(y-g.start_y_milli)*dy)/len;
    double across=fabs((x-g.start_x_milli)*dy-(y-g.start_y_milli)*dx)/len;
    return along>=0 && along<=len && across<=g.half_width_milli;
}

static void impact(World *w) {
    CoreDragonRaidView *d = &w->battle.saved.dragon;
    Building *keep = world_keep(w);
    int phase = d->phase, action = d->action;
    int modern=d->raid_balance_revision>=2;
    int base = action == CORE_DRAGON_SHOCK ? (modern?(int[]){80,95,115}[phase-1]:(int[]){45,55,65}[phase-1])
               : action == CORE_DRAGON_BREATH ? (modern?(int[]){220,265,325}[phase-1]:(int[]){125,150,185}[phase-1])
               : action == CORE_DRAGON_FIREBALL ? (modern?125:70) : 0;
    d->impact_action = action;
    d->impact_serial++;
    d->action_stage = 3;
    d->windup_remaining_milli = 10000;
    w->battle.saved.dragon_cooldowns[action] = cooldown(phase, action);
    /* 같은 명중 시각에는 영주관 피해부터 확정하므로 패배와 보상이 함께 생기지 않습니다. */
    if (base)
        battle_damage_building(w, keep->id, scaled_damage(w, base), DRAGON_SOURCE_ID);
    if (action == CORE_DRAGON_SHOCK || w->outcome == CORE_OUTCOME_LOST)
        return;
    int splash = action == CORE_DRAGON_BREATH ? (modern?(int[]){70,85,120}[phase-1]:(int[]){44,53,74}[phase-1])
                 : action == CORE_DRAGON_FIREBALL ? (modern?40:25) : (modern?35:20);
    if (action != CORE_DRAGON_STORM)
        for (int i = 0; i < w->building_count; i++) {
            Building *b = w->buildings[i];
            if (b->type != CORE_BLD_KEEP && b->state != CORE_BSTATE_RUINED &&
                in_area(w, action, b->x * 1000 + b->w * 500, b->y * 1000 + b->h * 500))
                battle_damage_building(w, b->id, scaled_damage(w, splash), DRAGON_SOURCE_ID);
        }
    for (int i = w->villager_count - 1; i >= 0; i--) {
        Villager *v = w->villagers[i];
        if (action == CORE_DRAGON_STORM && (!v->workplace || !expansion_military(v->workplace->type)))
            continue;
        int x = v->current_x_milli, y = v->current_y_milli;
        Building *inside = entity_find_building(w, v->inside_building);
        if (inside) { x = inside->x * 1000 + inside->w * 500; y = inside->y * 1000 + inside->h * 500; }
        if (in_area(w, action, x, y)) {
            if (action == CORE_DRAGON_STORM)
                v->slow_until_tick = w->clock.tick + 2;
            battle_damage_person(w, v->id, scaled_damage(w, splash), DRAGON_SOURCE_ID);
        }
    }
}
CORE_API int32_t core_battle_attack(CoreWorld *w, int32_t source_kind, int32_t source_id,
                                    int32_t target_kind, int32_t target_id) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    if (d->state != CORE_DRAGON_ACTIVE || w->outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED;
    int x, y, damage, range, interval, *ready;
    Building *building = NULL;
    if (source_kind == CORE_BATTLE_BUILDING) {
        building = entity_find_building(w, source_id);
        if (!building || building->state != CORE_BSTATE_ACTIVE ||
            (building->type != CORE_BLD_KEEP && (!core_building_can_hit_air(building->type) ||
                                                !expansion_working_count(w, building))))
            return CORE_ERR_REJECTED;
        if (target_kind == CORE_BATTLE_DRAGON && core_battle_dragon_targetable(w, source_kind, source_id) != 1)
            return CORE_ERR_REJECTED;
        const BuildingDef *def = world_building_def(w, building->type);
        x = building->x * 1000 + building->w * 500;
        y = building->y * 1000 + building->h * 500;
        damage = def->attack;
        range = def->attack_range;
        interval = def->attack_cooldown;
        ready = &building->battle_cooldown_milli;
    } else if (source_kind == CORE_BATTLE_RESIDENT) {
        Villager *v = entity_find_villager(w, source_id);
        if (!v || !v->workplace || !expansion_military(v->workplace->type) || v->inside_building ||
            v->incoming || v->health <= 0 || !core_expansion_outfit(w, v->id) ||
            (target_kind != CORE_BATTLE_WYVERN &&
             (target_kind != CORE_BATTLE_DRAGON || core_battle_dragon_targetable(w, source_kind, source_id) != 1)))
            return CORE_ERR_REJECTED;
        CoreVillagerView view = {0};
        view.work_efficiency = expansion_work_percent(w, v, v->workplace->type);
        CorePersonCombatView numbers;
        (void)core_person_combat(&view, v->workplace->type, &numbers, sizeof(numbers));
        damage = numbers.damage;
        range = numbers.range;
        interval = numbers.cooldown_minutes;
        x = v->current_x_milli;
        y = v->current_y_milli;
        ready = &v->battle_cooldown_milli;
    } else
        return CORE_ERR_INVALID_ARG;
    int tx = d->x_milli, ty = d->y_milli;
    if (target_kind == CORE_BATTLE_WYVERN) {
        int index = target_id - 0x40000001;
        if (index < 0 || index >= CORE_MAX_WYVERNS || !s->wyverns[index].alive)
            return CORE_ERR_NOT_FOUND;
        tx = s->wyverns[index].x_milli;
        ty = s->wyverns[index].y_milli;
    } else if (target_kind != CORE_BATTLE_DRAGON)
        return CORE_ERR_INVALID_ARG;
    if (*ready > 0 || damage <= 0 || distance(x, y, tx, ty) > range * 1000.0)
        return CORE_ERR_REJECTED;
    CoreBattleShotView *shot = NULL;
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++)
        if (!s->shots[i].id) { shot = &s->shots[i]; break; }
    if (!shot)
        return CORE_ERR_REJECTED;
    if (building && core_expansion_fire(w, building->id) != CORE_OK)
        return CORE_ERR_REJECTED;
    *ready = interval * 1000;
    int duration = source_kind == CORE_BATTLE_RESIDENT ? 2400 : 1000 + (int)(distance(x, y, tx, ty) / 4);
    *shot = (CoreBattleShotView){s->next_shot_id++, source_kind, source_id, target_kind, target_id, damage,
                                x, y, tx, ty, duration, duration};
    events_push_raid(&w->events, CORE_EVT_BATTLE_SHOT, shot->id, source_kind, source_id, target_kind);
    return CORE_OK;
}
static void advance(World *w, int elapsed) {
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    while (elapsed > 0 && d->state == CORE_DRAGON_ACTIVE) {
        Building *keep = world_keep(w);
        if (!keep || keep->hp <= 0 || w->outcome == CORE_OUTCOME_LOST) { finish(w, 0); break; }
        choose_action(w);
        int step = elapsed > 1000 ? 1000 : elapsed;
        if (d->windup_remaining_milli > 0 && d->windup_remaining_milli < step)
            step = d->windup_remaining_milli;
        for (int i = 0; i < CORE_BATTLE_SHOTS; i++)
            if (s->shots[i].id && s->shots[i].remaining_milli < step)
                step = s->shots[i].remaining_milli;
        if (step < 1) step = 1;
        elapsed -= step;
        d->elapsed_milli = d->elapsed_milli > INT32_MAX - step ? INT32_MAX : d->elapsed_milli + step;
        for (int i = 0; i < w->building_count; i++)
            w->buildings[i]->battle_cooldown_milli = remaining(w->buildings[i]->battle_cooldown_milli, step);
        for (int i = 0; i < w->villager_count; i++)
            w->villagers[i]->battle_cooldown_milli = remaining(w->villagers[i]->battle_cooldown_milli, step);
        battle_dragon_motion(w, step);
        if (d->arrived) {
            for (int i = 0; i < 4; i++)
                s->dragon_cooldowns[i] = remaining(s->dragon_cooldowns[i], step);
            d->roar_remaining_milli = remaining(d->roar_remaining_milli, step);
            if (d->action_stage) {
                d->windup_remaining_milli = remaining(d->windup_remaining_milli, step);
                if (!d->windup_remaining_milli) {
                    if (d->action_stage == 1) impact(w);
                    else d->action_stage = 0;
                }
            }
        }
        if (w->outcome == CORE_OUTCOME_LOST) { finish(w, 0); break; }
        for (int i = 0; i < CORE_BATTLE_SHOTS && d->state == CORE_DRAGON_ACTIVE; i++) {
            CoreBattleShotView *shot = &s->shots[i];
            if (!shot->id) continue;
            shot->remaining_milli = remaining(shot->remaining_milli, step);
            if (!shot->remaining_milli) {
                CoreBattleShotView hit = *shot;
                memset(shot, 0, sizeof(*shot));
                if (hit.target_kind == CORE_BATTLE_DRAGON) {
                    Villager *striker=hit.source_kind==CORE_BATTLE_RESIDENT?entity_find_villager(w,hit.source_id):NULL;
                    if (hit.source_kind != CORE_BATTLE_RESIDENT ||
                        (core_battle_dragon_targetable(w, hit.source_kind, hit.source_id) == 1 && striker &&
                         distance(striker->current_x_milli,striker->current_y_milli,d->x_milli,d->y_milli)<=1000)) {
                        if (hit.source_kind == CORE_BATTLE_BUILDING) battle_dragon_record_damage(w, hit.source_id, hit.damage);
                        battle_damage_dragon(w, hit.damage);
                    }
                }
                else {
                    int valid = 1, index = hit.target_id - 0x40000001;
                    if (hit.source_kind == CORE_BATTLE_RESIDENT) {
                        Villager *v = entity_find_villager(w, hit.source_id);
                        valid = v && !v->inside_building && v->health > 0 && index >= 0 &&
                                index < CORE_MAX_WYVERNS &&
                                distance(v->current_x_milli, v->current_y_milli,
                                         s->wyverns[index].x_milli, s->wyverns[index].y_milli) <= 1000;
                    }
                    if (valid) battle_damage_wyvern(w, hit.target_id, hit.damage);
                }
            }
        }
        if (d->state == CORE_DRAGON_ACTIVE) {
            battle_wyverns_spawn(w);
            battle_wyverns_step(w, step);
        }
    }
}
/* 화면 속도와 호출 분할에 관계없이 같은 1게임분 경계에서 관측·이동·명중을 계산합니다. */
static void consume(World *w, int elapsed) {
    w->battle.saved.simulation_pending_milli += elapsed;
    while (w->battle.saved.simulation_pending_milli >= 1000) {
        w->battle.saved.simulation_pending_milli -= 1000;
        advance(w, 1000);
    }
}
CORE_API int32_t core_battle_advance(CoreWorld *w, int32_t elapsed) {
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (elapsed < 0 || elapsed > 2000)
        return CORE_ERR_INVALID_ARG;
    if (w->outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED;
    if (w->battle.saved.advance_credit_milli > 12000 - elapsed)
        return CORE_ERR_INVALID_ARG;
    w->battle.saved.advance_credit_milli += elapsed;
    consume(w, elapsed);
    return CORE_OK;
}
void battle_tick(CoreWorld *w) {
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    int unadvanced = 10000 - s->advance_credit_milli;
    s->advance_credit_milli = 0;
    if (unadvanced > 0)
        consume(w, unadvanced);
    battle_dragon_observe(w);
    if (w->clock.tick >= 222 * 144 && !d->preparation_notified) {
        d->preparation_notified = 1;
        battle_notify(w, CORE_BATTLE_NOTICE_PREPARATION, 0);
    }
    static const int warnings[6] = {192 * 144 + 36, 204 * 144 + 36, 216 * 144 + 36,
                                     225 * 144 + 36, 228 * 144, 228 * 144 + 60};
    for (int i = 0; i < 6 && d->state < CORE_DRAGON_ACTIVE; i++)
        if (w->clock.tick >= warnings[i] && !(d->warning_mask & (1 << i))) {
            d->warning_mask |= 1 << i;
            d->state = CORE_DRAGON_ANNOUNCED;
            if (i == 4) {
                threat_abort_raid(w);
                w->threat.threat_count = 0;

            }
            events_push_raid(&w->events, CORE_EVT_DRAGON_WARNING, i + 1, DRAGON_SPAWN_TICK - w->clock.tick,
                             0, 0);
            battle_notify(w, CORE_BATTLE_NOTICE_WARNING, i + 1);
        }
    if (w->clock.tick >= DRAGON_SPAWN_TICK && d->state < CORE_DRAGON_ACTIVE &&
        w->outcome != CORE_OUTCOME_LOST)
        spawn(w, -1);
}
