/* 고정 달력의 비행 보스. 행동·피격·보상은 화면 프레임과 독립적으로 확정합니다. */
#include "expansion.h"
#include "placement.h"
#include "population.h" /* population.h의 선언을 이용함 */
#include "rank.h"
#include <math.h>
#include <string.h> /* string.h의 선언을 이용함 */

#define DRAGON_SPAWN_TICK (228 * 144 + 72)
#define DRAGON_SOURCE_ID 0x40000000
static int remaining(int value, int elapsed) { return value > elapsed ? value - elapsed : 0; } /* remaining: value > elapsed ? value - elapsed : 0 반환 */
static double distance(int x, int y, int xx, int yy) { /* 거리 관련 처리를 수행함 */
    double dx = (double)x - xx, dy = (double)y - yy;
    return sqrt(dx * dx + dy * dy); /* 제곱근 반환 */
}
static int scaled_damage(const World *w, int damage) { /* scaled 처리를 피해를 적용함 */
    return (damage * (int[]){85, 100, 125}[w->difficulty] + 50) / 100; /* (damage * (int[]){85, 100, 125}[w->difficulty] + 50) / 100 반환 */
}
CORE_API int32_t core_building_can_hit_air(int32_t type) { /* core_building_can_hit_air: 건물 종류의 대공 공격 가능 여부를 확인함 */
    return type == CORE_BLD_WATCHTOWER || type == CORE_BLD_TOWER || type == CORE_BLD_CROSSBOW_TOWER || /* type == CORE_BLD_WATCHTOWER || type == CORE_BLD_TOWER || type == CORE_BLD… 반환 */
           type == CORE_BLD_CANNON_TOWER || type == CORE_BLD_OUTPOST || type == CORE_BLD_ARCANE_TOWER;
}
CORE_API int32_t core_person_combat(const CoreVillagerView *v, int32_t type, CorePersonCombatView *out, /* 주민 교전 관련 처리를 수행함 */
                                    int32_t size) {
    if (!v || !out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL;
    *out = (CorePersonCombatView){0}; /* 출력값(out): (CorePersonCombatView){0} 저장 */
    int hunting = type == CORE_BLD_HUNTER_CAMP || type == CORE_BLD_HUNTING_LODGE;
    if (!hunting && !expansion_military(type))
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    int efficiency = exp_clamp(v->work_efficiency, 0, 10000);
    int base = hunting ? (type == CORE_BLD_HUNTER_CAMP ? 4 : 7) : type == CORE_BLD_GARRISON ? 13 : 10;
    out->damage = (base * ((hunting ? 8000 : 7000) + (hunting ? 20 : 30) * efficiency) + 5000) / 10000; /* out의 피해량(damage): (base * ((hunting ? 8000 : 7000) + (hunting ? 20 : 30) * efficiency) + 50… 저장 */
    out->range = hunting ? (type == CORE_BLD_HUNTER_CAMP ? 3 : 4) : 1;
    int denominator = 9000 + 10 * efficiency;
    out->cooldown_minutes = hunting ? (type == CORE_BLD_HUNTER_CAMP ? 30 : 25) /* out의 재사용대기 게임분(cooldown_minutes): hunting ? (type == CORE_BLD_HUNTER_CAMP ? 30 : 25) 저장 */
                                    : exp_clamp((150000 + denominator / 2) / denominator, 8, 100);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_get_dragon_raid(const CoreWorld *w, CoreDragonRaidView *out, int32_t size) { /* 드래곤 습격 처리를 조회함 */
    if (!w || !out) /* 월드(w)·드래곤 상태(out) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (size < (int32_t)sizeof(*out))
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    *out = w->battle.saved.dragon;
    out->countdown_ticks = DRAGON_SPAWN_TICK > w->clock.tick ? DRAGON_SPAWN_TICK - w->clock.tick : 0;
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_copy_wyverns(const CoreWorld *w, CoreWyvernView *out, int32_t capacity, /* wyverns 처리를 복사함 */
                                   int32_t *written) { /* core_copy_wyverns 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !written || (!out && capacity > 0))
        return CORE_ERR_NULL_ARG;
    if (capacity < 0) /* capacity < 0 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    int count = w->battle.saved.dragon.wyvern_total;
    *written = count; /* 작성개수(written): 개수(count) 저장 */
    if (capacity < count)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (count) /* count 조건에 따라 분기함 */
        memcpy(out, w->battle.saved.wyverns, (size_t)count * sizeof(*out));
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_copy_battle_shots(const CoreWorld *w, CoreBattleShotView *out, int32_t capacity, /* 전투 발사체목록 처리를 복사함 */
                                        int32_t *written) { /* core_copy_battle_shots 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || !written || (!out && capacity > 0))
        return CORE_ERR_NULL_ARG;
    if (capacity < 0) /* capacity < 0 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    *written = 0;
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++) /* int i = 0부터 i < CORE_BATTLE_SHOTS 동안 반복함 */
        *written += w->battle.saved.shots[i].id != 0;
    if (capacity < *written)
        return CORE_ERR_BUFFER_TOO_SMALL; /* CORE_ERR_BUFFER_TOO_SMALL 오류를 호출자에게 반환함 */
    int n = 0;
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++)
        if (w->battle.saved.shots[i].id) /* w->battle.saved.shots[i].id 조건에 따라 분기함 */
            out[n++] = w->battle.saved.shots[i];
    return CORE_OK; /* 성공 코드를 반환함 */
}
int battle_suppresses_raids(const CoreWorld *w) { /* suppresses 습격목록 관련 처리를 수행함 */
    const CoreDragonRaidView *d = &w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
    return d->state == CORE_DRAGON_ACTIVE ||
           (d->state != CORE_DRAGON_DEFEATED && w->clock.tick >= 225 * 144 + 36) ||
           w->clock.tick < d->grace_until_tick; /* const CoreDragonRaidView *d의 초기값·계산식을 이어 구성함 */
}
int battle_suppresses_events(const CoreWorld *w) { /* suppresses 사건목록 관련 처리를 수행함 */
    const CoreDragonRaidView *d = &w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
    return d->state == CORE_DRAGON_ACTIVE ||
           (d->state != CORE_DRAGON_DEFEATED && w->clock.tick >= 222 * 144) ||
           w->clock.tick < d->grace_until_tick; /* const CoreDragonRaidView *d의 초기값·계산식을 이어 구성함 */
}
void battle_damage_building(CoreWorld *w, int id, int damage, int source) { /* 건물 처리를 피해를 적용함 */
    Building *b = entity_find_building(w, id); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
    if (!b || b->state == CORE_BSTATE_RUINED)
        return;
    if (expansion_has_research(w, 21) && w->expansion->protected_cells[grid_index(&w->grid, b->x, b->y)]) { /* expansion_has_research(w, 21) && w->expansion->protected_cells[grid_index(&w->grid, b->x, b->y)] 조건에 따라 분기함 */
        int cost = expansion_has_research(w, 22) ? 900 : 1000;
        if (expansion_bank_have(w, CORE_RES_MANA) >= cost) {
            (void)expansion_bank_add(w, CORE_RES_MANA, -cost, CORE_LEDGER_RAID); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
            damage = damage * 85 / 100; /* 피해량(damage): damage * 85 / 100 저장 */
        }
    }
    damage = damage * (100 - w->research.ward_pct) / 100; /* 피해량(damage): damage * (100 - w->research.ward_pct) / 100 저장 */
    (void)core_expansion_building_hit(w, id, damage > 0 ? damage : 1, 3, source);
}
void battle_damage_person(CoreWorld *w, int id, int damage, int source) { /* 주민 처리를 피해를 적용함 */
    Villager *v = entity_find_villager(w, id);
    if (!v || v->incoming || v->state == CORE_VS_LEAVING || v->health <= 0)
        return; /* 현재 함수 처리를 끝냄 */
    if (v->workplace && expansion_military(v->workplace->type) && expansion_has_research(w, 11))
        damage = damage * 90 / 100;
    damage = expansion_defend_damage(v, damage); /* 피해량(damage): expansion_defend_damage 반환값 저장 */
    v->damage_kind = 3;
    v->damage_source = source;
    v->health -= damage; /* v의 건강도(health): 피해량(damage) 뺌 */
    expansion_hurt(w, v, damage, source);
    if (v->health <= 0)
        population_kill(w, v, CORE_DEATH_RAID); /* 사망 처리에 population_kill 함수를 이용함 */
}
static void finish(World *w, int defeated) { /* 마무리 관련 처리를 수행함 */
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    CoreDragonRaidView *d = &s->dragon;
    if (d->state != CORE_DRAGON_ACTIVE)
        return; /* 현재 함수 처리를 끝냄 */
    d->state = defeated ? CORE_DRAGON_DEFEATED : CORE_DRAGON_FAILED;
    d->action_stage = d->windup_remaining_milli = d->roar_remaining_milli = 0;
    d->wyvern_pending = d->wyvern_alive = 0; /* d의 와이번 대기항목(wyvern_pending): d->wyvern_alive = 0 저장 */
    d->ground_action_remaining_milli = 0;
    for (int i = 0; i < CORE_MAX_WYVERNS; i++)
        s->wyverns[i].alive = 0; /* s->wyverns[i].alive: 0 저장 */
    memset(s->shots, 0, sizeof(s->shots));
    w->expansion->alarm = 0;
    if (!defeated) /* defeated 중 누락된 인자가 있는지 확인함 */
        return;
    if (!d->reward_committed) {
        w->stats.enemies_killed++; /* w->stats.enemies_killed를 1 증가시킴 */
        d->heart_owned = d->medal_owned = d->reward_committed = d->loot_created = 1;
        Building *keep = world_keep(w);
        d->win_keep_hp_pct = keep->hp * 100 / world_keep_max_hp(w->rank); /* d의 win 영주관 체력 백분율(win_keep_hp_pct): keep->hp * 100 / world_keep_max_hp(w->rank) 저장 */
        expansion_capacity(w);
        int amounts[CORE_RES_COUNT] = {0};
        amounts[CORE_RES_GOLD] = 500; /* amounts[CORE_RES_GOLD]: 500 저장 */
        amounts[CORE_RES_MANA] = 200;
        battle_loot(w, CORE_LOOT_DRAGON, DRAGON_SOURCE_ID, 0, d->x_milli, d->y_milli, amounts,
                     CORE_LEDGER_RAID, 1); /* CORE_LEDGER_RAID, 1) 열거 항목을 정의함 */
    }
    d->grace_until_tick = w->clock.tick + 144;
    w->expansion->next_raid_tick = d->grace_until_tick + 144; /* w->expansion->next_raid_tick: d->grace_until_tick + 144 저장 */
    events_push_raid(&w->events, CORE_EVT_DRAGON_DEFEATED, d->win_keep_hp_pct, 500, 200, 1);
    battle_notify(w, CORE_BATTLE_NOTICE_DEFEATED, 1);
    achievement_refresh(w); /* 업적 처리를 갱신함 (achievement_refresh) */
}
void battle_damage_dragon(CoreWorld *w, int damage) { /* battle_damage_dragon: 드래곤 피해와 페이즈·토벌 상태를 갱신함 */
    CoreDragonRaidView *d = &w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
    Building *keep = world_keep(w);
    if (d->state != CORE_DRAGON_ACTIVE || damage <= 0)
        return; /* 현재 함수 처리를 끝냄 */
    if (!keep || keep->hp <= 0 || w->outcome == CORE_OUTCOME_LOST) {
        finish(w, 0);
        return; /* 현재 함수 처리를 끝냄 */
    }
    d->hp = d->hp > damage ? d->hp - damage : 0;
    for (int phase = 2; phase <= 3; phase++) { /* int phase = 2부터 phase <= 3 동안 반복함 */
        int bit = 1 << (phase - 2), threshold = d->max_hp * (phase == 2 ? 70 : 35) / 100;
        if (d->hp <= threshold && !(d->phase_mask & bit)) {
            d->phase_mask |= bit; /* d의 단계 마스크(phase_mask): 비트(bit) 비트 표식을 합침 */
            d->phase = phase;
            if (d->arrived) {
                int due=d->landings_total ? (int[]){260000,460000,760000}[phase-1] - /* due: 초기값으로 d->landings_total ? (int[]){260000,460000,760000}[phase-1] - 이용 */
                                            (d->elapsed_milli-d->landing_started_milli)
                                         : (int[]){90000,130000,180000}[phase-1]-d->hover_elapsed_milli;
                d->next_landing_milli=due>0?due:0; /* d의 다음값 착지 천분단위(next_landing_milli): due>0?due:0 저장 */
            }
            d->roar_remaining_milli = 30000;
            d->action_stage = d->windup_remaining_milli = 0; /* d의 action_stage: d->windup_remaining_milli = 0 저장 */
            d->wyvern_pending += (int[]){1, 2, 4}[w->difficulty];
            events_push_raid(&w->events, CORE_EVT_DRAGON_PHASE, phase, d->hp, d->max_hp, 0);
            battle_notify(w, CORE_BATTLE_NOTICE_PHASE, phase); /* battle_notify 함수를 호출함 */
        }
    }
    if (!d->hp) /* d의 체력(hp) 값이 비어 있는지 확인함 */
        finish(w, 1);
}
static void spawn(World *w, int direction) { /* spawn 함수의 처리 범위를 정의함 */
    CoreDragonRaidView *d = &w->battle.saved.dragon;
    expansion_finish_events(w);
    d->raid_balance_revision=2; /* d의 습격 밸런스 개정번호(raid_balance_revision): 2 저장 */
    d->state = CORE_DRAGON_ACTIVE;
    d->air_state = CORE_DRAGON_FLY_FAST;
    d->speed_milli = 2400; /* d의 속도 천분단위(speed_milli): 2400 저장 */
    d->spawn_direction = direction < 0 ? rng_range(&w->rng, 0, 3) : direction;
    d->spawn_tick = w->clock.tick > 0 ? w->clock.tick : 1;
    d->max_hp = d->hp = (int[]){5000, 7200, 10000}[w->difficulty]; /* d의 최대체력(max_hp): d->hp = (int[]){5000, 7200, 10000}[w->difficulty] 저장 */
    d->phase = 1;
    d->wyvern_limit = (int[]){1, 2, 4}[w->difficulty];
    d->wyvern_total_limit = 2 * d->wyvern_limit; /* d의 와이번 전체 한도(wyvern_total_limit): 2 * d->wyvern_limit 저장 */
    Building *keep=world_keep(w);
    d->x_milli = keep->x * 1000 + keep->w * 500;
    d->y_milli = keep->y * 1000 + keep->h * 500; /* d의 세로좌표천분값(y_milli): keep->y * 1000 + keep->h * 500 저장 */
    if (d->spawn_direction == CORE_DIR_NORTH) d->y_milli = 500;
    if (d->spawn_direction == CORE_DIR_EAST) d->x_milli = w->grid.width * 1000 - 500;
    if (d->spawn_direction == CORE_DIR_SOUTH) d->y_milli = w->grid.height * 1000 - 500; /* d->spawn_direction == CORE_DIR_SOUTH 조건에 따라 분기함 */
    if (d->spawn_direction == CORE_DIR_WEST) d->x_milli = 500;
    w->expansion->alarm = 1;
    events_push_raid(&w->events, CORE_EVT_DRAGON_SPAWNED, d->spawn_direction, d->hp, d->x_milli, d->y_milli); /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
    battle_notify(w, CORE_BATTLE_NOTICE_SPAWN, d->spawn_direction);
}
int battle_debug_dragon(World *w, int direction, int active) { /* 디버그 드래곤 관련 처리를 수행함 */
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon;
    if (!active) { /* 활성여부(active) 중 누락된 인자가 있는지 확인함 */
        finish(w, 0); /* 강제 종료는 토벌 보상·승리로 기록하지 않습니다. */
        for (int i = 0; i < s->notice_count; i++)
            if (s->notices[i].kind != CORE_BATTLE_NOTICE_DEFEATED)
                (void)core_acknowledge_battle_notice(w, s->notices[i].sequence); /* acknowledge 전투 알림 처리에 core_acknowledge_battle_notice 함수를 이용함 */
        return CORE_OK;
    }
    if (d->state == CORE_DRAGON_ACTIVE || d->reward_committed) /* d->state == CORE_DRAGON_ACTIVE || d->reward_committed 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    *d = (CoreDragonRaidView){0};
    d->struct_size = sizeof(*d); /* d의 struct 크기(struct_size): sizeof(*d) 저장 */
    d->difficulty = w->difficulty;
    d->warning_mask = 63;
    d->medal_disqualified=1; /* d의 medal_disqualified: 1 저장 */
    d->preparation_notified = 1;
    /* 창작 도구의 반복 출현은 이전 시험의 경보를 새 결전에 섞지 않습니다. */
    s->notice_count = s->notice_ack_sequence = s->notice_ack_bits = 0;
    memset(s->dragon_cooldowns, 0, sizeof(s->dragon_cooldowns));
    memset(s->wyverns, 0, sizeof(s->wyverns)); /* s의 wyverns 메모리를 0으로 채움 */
    memset(s->shots, 0, sizeof(s->shots));
    memset(s->air_damage, 0, sizeof(s->air_damage));
    spawn(w, direction); /* spawn 함수를 호출함 */
    return CORE_OK;
}
static int cooldown(int phase, int action) { /* 재사용대기 관련 처리를 수행함 */
    static const int intervals[3][4] = {{75, 200, 230, 220}, {65, 180, 230, 220}, {55, 160, 230, 220}};
    return intervals[phase - 1][action] * 1000; /* intervals[phase - 1][action] * 1000 반환 */
}
static int windup(int phase, int action) { /* windup 함수의 처리 범위를 정의함 */
    if (action == CORE_DRAGON_BREATH) /* action == CORE_DRAGON_BREATH 조건에 따라 분기함 */
        return (45 - phase * 5) * 1000;
    return (action == CORE_DRAGON_SHOCK ? 8 : action == CORE_DRAGON_STORM ? 20 : 25) * 1000; /* (action == CORE_DRAGON_SHOCK ? 8 : action == CORE_DRAGON_STORM ? 20 : 25)… 반환 */
}
static void choose_action(World *w) { /* action 처리를 선택함 */
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    CoreDragonRaidView *d = &s->dragon;
    if (!d->arrived || d->air_state >= CORE_DRAGON_DESCENDING || d->roar_remaining_milli || d->action_stage || !d->next_landing_milli)
        return; /* 현재 함수 처리를 끝냄 */
    const int priority[4] = {CORE_DRAGON_BREATH, CORE_DRAGON_FIREBALL, CORE_DRAGON_STORM, CORE_DRAGON_SHOCK};
    for (int i = 0; i < 4; i++) {
        int action = priority[i]; /* action: 초기값으로 priority[i] 이용 */
        if ((action == CORE_DRAGON_FIREBALL && d->phase < 3) ||
            (action == CORE_DRAGON_STORM && d->phase != 2) || s->dragon_cooldowns[action] > 0)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        d->action = action;
        d->action_stage = 1;
        d->windup_remaining_milli = windup(d->phase, action); /* d의 windup 남은량 천분단위(windup_remaining_milli): windup 반환값 저장 */
        d->action_serial++;
        return; /* 현재 함수 처리를 끝냄 */
    }
}
CORE_API int32_t core_dragon_attack_geometry(const CoreWorld *w,CoreDragonAttackGeometry *g,int32_t size) { /* 드래곤 공격력 geometry 관련 처리를 수행함 */
    if(!w || !g)return CORE_ERR_NULL_ARG;
    if(size<(int32_t)sizeof(*g))return CORE_ERR_BUFFER_TOO_SMALL;
    const CoreDragonRaidView *d=&w->battle.saved.dragon;const Building *k=world_keep(w); /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon;const Building *k=world_keep(w) 이용 */
    int modern=d->raid_balance_revision>=2;
    int kx=modern && k?k->x*1000+k->w*500:w->keep_x*1000+500;
    int ky=modern && k?k->y*1000+k->h*500:w->keep_y*1000+500; /* ky: 초기값으로 modern && k?k->y*1000+k->h*500:w->keep_y*1000+500 이용 */
    double dx=(double)kx-d->x_milli,dy=(double)ky-d->y_milli,len=hypot(dx,dy);
    if(len<1)len=1;
    *g=(CoreDragonAttackGeometry){d->x_milli+(int)lround(dx/len*(modern?2000:0)),d->y_milli+(int)lround(dy/len*(modern?2000:0)),kx+(int)lround(dx/len*1000),ky+(int)lround(dy/len*1000),modern?1750:1000,modern?3000:2500,kx,ky,modern?DRAGON_HOVER_RADIUS_MILLI:3500}; /* g: (CoreDragonAttackGeometry){d->x_milli+(int)lround(dx/len*(modern?2000:0))… 저장 */
    return CORE_OK;
}
static int in_area(const World *w,int action,int x,int y) { /* in_area 함수의 처리 범위를 정의함 */
    const CoreDragonRaidView *d=&w->battle.saved.dragon;CoreDragonAttackGeometry g;
    (void)core_dragon_attack_geometry(w,&g,sizeof(g));
    if(action==CORE_DRAGON_FIREBALL)return distance(x,y,g.keep_x_milli,g.keep_y_milli)<=g.fireball_radius_milli; /* action==CORE_DRAGON_FIREBALL 조건에 따라 분기함 */
    if(action==CORE_DRAGON_STORM)return distance(x,y,d->x_milli,d->y_milli)<=3000;
    double dx=(double)g.end_x_milli-g.start_x_milli,dy=(double)g.end_y_milli-g.start_y_milli;
    double len=hypot(dx,dy);if(len<1)return 0; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    double along=((x-g.start_x_milli)*dx+(y-g.start_y_milli)*dy)/len;
    double across=fabs((x-g.start_x_milli)*dy-(y-g.start_y_milli)*dx)/len;
    return along>=0 && along<=len && across<=g.half_width_milli; /* along>=0 && along<=len && across<=g.half_width_milli 반환 */
}

static void impact(World *w) { /* impact 함수의 처리 범위를 정의함 */
    CoreDragonRaidView *d = &w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
    Building *keep = world_keep(w);
    int phase = d->phase, action = d->action;
    int modern=d->raid_balance_revision>=2; /* modern: 초기값으로 d->raid_balance_revision>=2 이용 */
    int base = action == CORE_DRAGON_SHOCK ? (modern?(int[]){80,95,115}[phase-1]:(int[]){45,55,65}[phase-1])
               : action == CORE_DRAGON_BREATH ? (modern?(int[]){220,265,325}[phase-1]:(int[]){125,150,185}[phase-1])
               : action == CORE_DRAGON_FIREBALL ? (modern?125:70) : 0; /* int phase의 초기값·계산식을 이어 구성함 */
    d->impact_action = action;
    d->impact_serial++;
    d->action_stage = 3; /* d의 action_stage: 3 저장 */
    d->windup_remaining_milli = 10000;
    w->battle.saved.dragon_cooldowns[action] = cooldown(phase, action);
    /* 같은 명중 시각에는 영주관 피해부터 확정하므로 패배와 보상이 함께 생기지 않습니다. */
    if (base)
        battle_damage_building(w, keep->id, scaled_damage(w, base), DRAGON_SOURCE_ID);
    if (action == CORE_DRAGON_SHOCK || w->outcome == CORE_OUTCOME_LOST) /* action == CORE_DRAGON_SHOCK || w->outcome == CORE_OUTCOME_LOST 조건에 따라 분기함 */
        return;
    int splash = action == CORE_DRAGON_BREATH ? (modern?(int[]){70,85,120}[phase-1]:(int[]){44,53,74}[phase-1])
                 : action == CORE_DRAGON_FIREBALL ? (modern?40:25) : (modern?35:20); /* if의 조건식에 : action == CORE_DRAGON_FIREBALL ? (modern?40:25) : (modern?35:20) 항목을 결합함 */
    if (action != CORE_DRAGON_STORM)
        for (int i = 0; i < w->building_count; i++) {
            Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
            if (b->type != CORE_BLD_KEEP && b->state != CORE_BSTATE_RUINED &&
                in_area(w, action, b->x * 1000 + b->w * 500, b->y * 1000 + b->h * 500))
                battle_damage_building(w, b->id, scaled_damage(w, splash), DRAGON_SOURCE_ID); /* 건물 처리를 피해를 적용함 (battle_damage_building) */
        }
    for (int i = w->villager_count - 1; i >= 0; i--) {
        Villager *v = w->villagers[i]; /* 주민(v): 초기값으로 w->villagers[i] 이용 */
        if (action == CORE_DRAGON_STORM && (!v->workplace || !expansion_military(v->workplace->type)))
            continue;
        int x = v->current_x_milli, y = v->current_y_milli; /* 가로좌표(x): 초기값으로 v->current_x_milli, y = v->current_y_milli 이용 */
        Building *inside = entity_find_building(w, v->inside_building);
        if (inside) { x = inside->x * 1000 + inside->w * 500; y = inside->y * 1000 + inside->h * 500; }
        if (in_area(w, action, x, y)) { /* in_area(w, action, x, y) 조건에 따라 분기함 */
            if (action == CORE_DRAGON_STORM)
                v->slow_until_tick = w->clock.tick + 2;
            battle_damage_person(w, v->id, scaled_damage(w, splash), DRAGON_SOURCE_ID); /* 주민 처리를 피해를 적용함 (battle_damage_person) */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
CORE_API int32_t core_battle_attack(CoreWorld *w, int32_t source_kind, int32_t source_id, /* 공격력 관련 처리를 수행함 */
                                    int32_t target_kind, int32_t target_id) {
    if (!w) /* 월드(w) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    BattleSaved *s = &w->battle.saved;
    CoreDragonRaidView *d = &s->dragon; /* 드래곤 상태(d): 초기값으로 &s의 드래곤(dragon) 이용 */
    if (d->state != CORE_DRAGON_ACTIVE || w->outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED;
    int x, y, damage, range, interval, *ready; /* 가로좌표(x)·세로좌표(y)·피해량(damage)·사거리(range)·interval·ready 저장 공간을 선언함 */
    Building *building = NULL;
    if (source_kind == CORE_BATTLE_BUILDING) {
        building = entity_find_building(w, source_id); /* 건물(building): 식별자로 찾은 건물 저장 */
        if (!building || building->state != CORE_BSTATE_ACTIVE ||
            (building->type != CORE_BLD_KEEP && (!core_building_can_hit_air(building->type) ||
                                                !expansion_working_count(w, building)))) /* if의 조건식에 !expansion_working_count(w, building)))) 항목을 결합함 */
            return CORE_ERR_REJECTED;
        if (target_kind == CORE_BATTLE_DRAGON && core_battle_dragon_targetable(w, source_kind, source_id) != 1)
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        const BuildingDef *def = world_building_def(w, building->type);
        x = building->x * 1000 + building->w * 500;
        y = building->y * 1000 + building->h * 500; /* 세로좌표(y): building->y * 1000 + building->h * 500 저장 */
        damage = def->attack;
        range = def->attack_range;
        interval = def->attack_cooldown; /* interval: def의 공격간격(attack_cooldown) 저장 */
        ready = &building->battle_cooldown_milli;
    } else if (source_kind == CORE_BATTLE_RESIDENT) {
        Villager *v = entity_find_villager(w, source_id); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
        if (!v || !v->workplace || !expansion_military(v->workplace->type) || v->inside_building ||
            v->incoming || v->health <= 0 || !core_expansion_outfit(w, v->id) ||
            (target_kind != CORE_BATTLE_WYVERN && /* if의 조건식에 (target_kind != CORE_BATTLE_WYVERN && 항목을 결합함 */
             (target_kind != CORE_BATTLE_DRAGON || core_battle_dragon_targetable(w, source_kind, source_id) != 1)))
            return CORE_ERR_REJECTED;
        CoreVillagerView view = {0}; /* 주민 조회값(view): 모든 필드를 0으로 초기화함 */
        view.work_efficiency = expansion_work_percent(w, v, v->workplace->type);
        CorePersonCombatView numbers;
        (void)core_person_combat(&view, v->workplace->type, &numbers, sizeof(numbers)); /* 주민 교전 처리에 core_person_combat 함수를 이용함 */
        damage = numbers.damage;
        range = numbers.range;
        interval = numbers.cooldown_minutes; /* interval: numbers의 재사용대기 게임분(cooldown_minutes) 저장 */
        x = v->current_x_milli;
        y = v->current_y_milli;
        ready = &v->battle_cooldown_milli; /* ready: &v의 전투 재사용대기 천분단위(battle_cooldown_milli) 저장 */
    } else
        return CORE_ERR_INVALID_ARG;
    int tx = d->x_milli, ty = d->y_milli; /* tx: 초기값으로 d->x_milli, ty = d->y_milli 이용 */
    if (target_kind == CORE_BATTLE_WYVERN) {
        int index = target_id - 0x40000001;
        if (index < 0 || index >= CORE_MAX_WYVERNS || !s->wyverns[index].alive) /* index < 0 || index >= CORE_MAX_WYVERNS || !s->wyverns[index].alive 조건에 따라 분기함 */
            return CORE_ERR_NOT_FOUND;
        tx = s->wyverns[index].x_milli;
        ty = s->wyverns[index].y_milli; /* ty: s->wyverns[index].y_milli 저장 */
    } else if (target_kind != CORE_BATTLE_DRAGON)
        return CORE_ERR_INVALID_ARG;
    if (*ready > 0 || damage <= 0 || distance(x, y, tx, ty) > range * 1000.0) /* *ready > 0 || damage <= 0 || distance(x, y, tx, ty) > range * 1000.0 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    CoreBattleShotView *shot = NULL;
    for (int i = 0; i < CORE_BATTLE_SHOTS; i++) /* int i = 0부터 i < CORE_BATTLE_SHOTS 동안 반복함 */
        if (!s->shots[i].id) { shot = &s->shots[i]; break; }
    if (!shot)
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    if (building && core_expansion_fire(w, building->id) != CORE_OK)
        return CORE_ERR_REJECTED;
    *ready = interval * 1000; /* ready: interval * 1000 저장 */
    int duration = source_kind == CORE_BATTLE_RESIDENT ? 2400 : 1000 + (int)(distance(x, y, tx, ty) / 4);
    *shot = (CoreBattleShotView){s->next_shot_id++, source_kind, source_id, target_kind, target_id, damage,
                                x, y, tx, ty, duration, duration}; /* *shot의 초기값·계산식을 이어 구성함 */
    events_push_raid(&w->events, CORE_EVT_BATTLE_SHOT, shot->id, source_kind, source_id, target_kind);
    return CORE_OK; /* 성공 코드를 반환함 */
}
static void advance(World *w, int elapsed) { /* 진행 관련 처리를 수행함 */
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    CoreDragonRaidView *d = &s->dragon;
    while (elapsed > 0 && d->state == CORE_DRAGON_ACTIVE) {
        Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
        if (!keep || keep->hp <= 0 || w->outcome == CORE_OUTCOME_LOST) { finish(w, 0); break; }
        choose_action(w);
        int step = elapsed > 1000 ? 1000 : elapsed; /* 단계(step): 초기값으로 elapsed > 1000 ? 1000 : elapsed 이용 */
        if (d->windup_remaining_milli > 0 && d->windup_remaining_milli < step)
            step = d->windup_remaining_milli;
        for (int i = 0; i < CORE_BATTLE_SHOTS; i++) /* int i = 0부터 i < CORE_BATTLE_SHOTS 동안 반복함 */
            if (s->shots[i].id && s->shots[i].remaining_milli < step)
                step = s->shots[i].remaining_milli;
        if (step < 1) step = 1; /* step < 1 조건에 따라 분기함 */
        elapsed -= step;
        d->elapsed_milli = d->elapsed_milli > INT32_MAX - step ? INT32_MAX : d->elapsed_milli + step;
        for (int i = 0; i < w->building_count; i++) /* int i = 0부터 i < w->building_count 동안 반복함 */
            w->buildings[i]->battle_cooldown_milli = remaining(w->buildings[i]->battle_cooldown_milli, step);
        for (int i = 0; i < w->villager_count; i++)
            w->villagers[i]->battle_cooldown_milli = remaining(w->villagers[i]->battle_cooldown_milli, step); /* w->villagers[i]->battle_cooldown_milli: remaining 반환값 저장 */
        battle_dragon_motion(w, step);
        if (d->arrived) {
            for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
                s->dragon_cooldowns[i] = remaining(s->dragon_cooldowns[i], step);
            d->roar_remaining_milli = remaining(d->roar_remaining_milli, step);
            if (d->action_stage) { /* d->action_stage 조건에 따라 분기함 */
                d->windup_remaining_milli = remaining(d->windup_remaining_milli, step);
                if (!d->windup_remaining_milli) {
                    if (d->action_stage == 1) impact(w); /* d->action_stage == 1 조건에 따라 분기함 */
                    else d->action_stage = 0; /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        if (w->outcome == CORE_OUTCOME_LOST) { finish(w, 0); break; }
        for (int i = 0; i < CORE_BATTLE_SHOTS && d->state == CORE_DRAGON_ACTIVE; i++) {
            CoreBattleShotView *shot = &s->shots[i]; /* 전투 발사체(shot): 초기값으로 &s->shots[i] 이용 */
            if (!shot->id) continue;
            shot->remaining_milli = remaining(shot->remaining_milli, step);
            if (!shot->remaining_milli) { /* shot의 남은량 천분단위(remaining_milli) 값이 비어 있는지 확인함 */
                CoreBattleShotView hit = *shot;
                memset(shot, 0, sizeof(*shot));
                if (hit.target_kind == CORE_BATTLE_DRAGON) { /* hit.target_kind == CORE_BATTLE_DRAGON 조건에 따라 분기함 */
                    Villager *striker=hit.source_kind==CORE_BATTLE_RESIDENT?entity_find_villager(w,hit.source_id):NULL;
                    if (hit.source_kind != CORE_BATTLE_RESIDENT ||
                        (core_battle_dragon_targetable(w, hit.source_kind, hit.source_id) == 1 && striker && /* if의 조건식에 (core_battle_dragon_targetable(w, hit.source_kind, hit.source_id) == 1 && … 항목을 결합함 */
                         distance(striker->current_x_milli,striker->current_y_milli,d->x_milli,d->y_milli)<=1000)) {
                        if (hit.source_kind == CORE_BATTLE_BUILDING) battle_dragon_record_damage(w, hit.source_id, hit.damage);
                        battle_damage_dragon(w, hit.damage); /* 드래곤 피해와 페이즈·토벌 상태를 갱신함 */
                    }
                }
                else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                    int valid = 1, index = hit.target_id - 0x40000001;
                    if (hit.source_kind == CORE_BATTLE_RESIDENT) {
                        Villager *v = entity_find_villager(w, hit.source_id); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
                        valid = v && !v->inside_building && v->health > 0 && index >= 0 &&
                                index < CORE_MAX_WYVERNS &&
                                distance(v->current_x_milli, v->current_y_milli, /* 거리 처리에 distance 함수를 이용함 */
                                         s->wyverns[index].x_milli, s->wyverns[index].y_milli) <= 1000;
                    }
                    if (valid) battle_damage_wyvern(w, hit.target_id, hit.damage); /* valid 조건에 따라 분기함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        if (d->state == CORE_DRAGON_ACTIVE) {
            battle_wyverns_spawn(w);
            battle_wyverns_step(w, step); /* wyverns 단계 처리에 battle_wyverns_step 함수를 이용함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
/* 화면 속도와 호출 분할에 관계없이 같은 1게임분 경계에서 관측·이동·명중을 계산합니다. */
static void consume(World *w, int elapsed) { /* consume 함수의 처리 범위를 정의함 */
    w->battle.saved.simulation_pending_milli += elapsed;
    while (w->battle.saved.simulation_pending_milli >= 1000) { /* w->battle.saved.simulation_pending_milli >= 1000인 동안 반복함 */
        w->battle.saved.simulation_pending_milli -= 1000;
        advance(w, 1000); /* 진행 처리에 advance 함수를 이용함 */
    }
}
CORE_API int32_t core_battle_advance(CoreWorld *w, int32_t elapsed) { /* 진행 관련 처리를 수행함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (elapsed < 0 || elapsed > 2000) /* elapsed < 0 || elapsed > 2000 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if (w->outcome == CORE_OUTCOME_LOST)
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    if (w->battle.saved.advance_credit_milli > 12000 - elapsed)
        return CORE_ERR_INVALID_ARG;
    w->battle.saved.advance_credit_milli += elapsed; /* w->battle.saved.advance_credit_milli: 경과량(elapsed) 더함 */
    consume(w, elapsed);
    return CORE_OK; /* 성공 코드를 반환함 */
}
void battle_tick(CoreWorld *w) { /* battle_tick: 고룡·와이번·전투 효과의 실제 시간을 진행함 */
    BattleSaved *s = &w->battle.saved; /* 저장 전투 상태(s): 초기값으로 &w->battle.saved 이용 */
    CoreDragonRaidView *d = &s->dragon;
    int unadvanced = 10000 - s->advance_credit_milli;
    s->advance_credit_milli = 0; /* s의 진행 credit 천분단위(advance_credit_milli): 0 저장 */
    if (unadvanced > 0)
        consume(w, unadvanced);
    battle_dragon_observe(w); /* 드래곤 observe 처리에 battle_dragon_observe 함수를 이용함 */
    if (w->clock.tick >= 222 * 144 && !d->preparation_notified) {
        d->preparation_notified = 1;
        battle_notify(w, CORE_BATTLE_NOTICE_PREPARATION, 0); /* battle_notify 함수를 호출함 */
    }
    static const int warnings[6] = {192 * 144 + 36, 204 * 144 + 36, 216 * 144 + 36,
                                     225 * 144 + 36, 228 * 144, 228 * 144 + 60}; /* static const int warnings[6]의 초기값·계산식을 이어 구성함 */
    for (int i = 0; i < 6 && d->state < CORE_DRAGON_ACTIVE; i++)
        if (w->clock.tick >= warnings[i] && !(d->warning_mask & (1 << i))) {
            d->warning_mask |= 1 << i; /* d의 warning 마스크(warning_mask): 1 << i 비트 표식을 합침 */
            d->state = CORE_DRAGON_ANNOUNCED;
            if (i == 4) {
                threat_abort_raid(w); /* 위협 abort 습격 처리에 threat_abort_raid 함수를 이용함 */
                w->threat.threat_count = 0;

            }
            events_push_raid(&w->events, CORE_EVT_DRAGON_WARNING, i + 1, DRAGON_SPAWN_TICK - w->clock.tick, /* 사건목록 push 습격 처리에 events_push_raid 함수를 이용함 */
                             0, 0);
            battle_notify(w, CORE_BATTLE_NOTICE_WARNING, i + 1); /* battle_notify 함수를 호출함 */
        }
    if (w->clock.tick >= DRAGON_SPAWN_TICK && d->state < CORE_DRAGON_ACTIVE &&
        w->outcome != CORE_OUTCOME_LOST) /* if의 조건식에 w->outcome != CORE_OUTCOME_LOST) 항목을 결합함 */
        spawn(w, -1);
}
