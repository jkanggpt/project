/* expansion_progress.c — 연구 24종, 여섯 등급, 고정 시장과 12일 계약 */
#include "expansion.h"
#include "mem.h"
#include "population.h" /* population.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static const char *const RESEARCH_KEYS[24] = { /* static const char *const RESEARCH_KEYS[24]: 배열·구조체 초기 항목을 지정함 */
    "rotation",      "tools",         "water_survey", "logistics",     "seeds",       "smelting",
    "storage",       "royal_trade",   "scouting",     "longbows",      "gatecraft",   "armor",
    "gunpowder",     "fortification", "tactics",      "royal_defense", "mana_survey", "abundance", /* 연구 keys(RESEARCH_KEYS)의 순서에 맞춰 "gunpowder", "fortification", "tactics", "royal_defense", "mana_survey", "abundance" 초기 데이터를 배치함 */
    "healing_light", "embers",        "mana_control", "ward",          "alchemy",     "grand_magic"};
static const int GOLD[24] = {70,  90,  100, 130, 180, 190, 250, 320, 70,  90,  100, 150,
                             190, 200, 260, 340, 100, 140, 160, 180, 220, 260, 300, 400}; /* static const int GOLD[24]의 초기값·계산식을 이어 구성함 */
static const int MANA[24] = {0,  0,  5,  10, 15, 18, 25, 30, 0,  0,  5,  10,
                             15, 20, 25, 30, 10, 15, 20, 25, 30, 35, 45, 60};
static const int POINTS[24] = {80,  100, 120, 150, 190, 210, 260, 300, 80,  100, 120, 160, /* POINTS[24]: 배열·구조체 초기 항목을 지정함 */
                               200, 220, 260, 310, 120, 150, 170, 190, 240, 280, 320, 400};
CORE_API const char *core_expansion_research_name(int32_t i) { /* 연구 이름 관련 처리를 수행함 */
    static const char *const names[24] = { /* static const char *const names[24]: 배열·구조체 초기 항목을 지정함 */
        u8"윤작",      u8"작업 도구",   u8"수로 측량", u8"물류 배치",   u8"우수 종자", u8"정밀 제련",
        u8"창고 정리", u8"왕립 교역",   u8"정찰 훈련", u8"장궁 제작",   u8"성문 기술", u8"중장갑 훈련",
        u8"화약 공성", u8"성벽 보강",   u8"전술 교본", u8"왕립 방어망", u8"마력 탐지", u8"풍요의 룬", /* 이름목록(names)의 순서에 맞춰 u8"화약 공성", u8"성벽 보강", u8"전술 교본", u8"왕립 방어망", u8"마력 탐지", u8"풍요의 룬" 초기 데이터를 배치함 */
        u8"치유의 빛", u8"따뜻한 불씨", u8"마력 제어", u8"방어 결계",   u8"연금술",    u8"대마법"};
    return i >= 0 && i < 24 ? names[i] : u8"알 수 없음"; /* i >= 0 && i < 24 ? names[i] : u8"알 수 없음" 반환 */
}
CORE_API const char *core_expansion_goal_name(int32_t i) { /* goal 이름 관련 처리를 수행함 */
    static const char *const goals[5] = {u8"텃밭으로 식량 마련", u8"막사로 주거 확보", u8"일꾼 직접 배치", /* static const char *const goals[5]: 배열·구조체 초기 항목을 지정함 */
                                         u8"연결 도로 10칸", u8"영구 주민 8명으로 촌락 승급"};
    return i >= 0 && i < 5 ? goals[i] : ""; /* i >= 0 && i < 5 ? goals[i] : "" 반환 */
}
CORE_API const char *core_expansion_research_effect(int32_t i) { /* 연구 효과 관련 처리를 수행함 */
    static const char *const effects[24] = {u8"가을 수확 +12%", /* static const char *const effects[24]: 배열·구조체 초기 항목을 지정함 */
                                            u8"임업·광업 효율 +10%",
                                            u8"관개농장 가뭄 근로 적립65→75%",
                                            u8"장거리 물류 가용률 +15%p", /* 효과목록(effects)의 순서에 맞춰 u8"장거리 물류 가용률 +15%p" 초기 데이터를 배치함 */
                                            u8"경작지·농장 수확 +15%",
                                            u8"철괴 생산 4→5/일",
                                            u8"자원 저장 한도 +20%", /* 효과목록(effects)의 순서에 맞춰 u8"자원 저장 한도 +20%" 초기 데이터를 배치함 */
                                            u8"시장 판매가 +10%",
                                            u8"근무 중 모든 방어탑 시야 +2칸",
                                            u8"망루·감시탑 기본 공격 115% 적용 (정수 버림)", /* 효과목록(effects)의 순서에 맞춰 u8"망루·감시탑 기본 공격 115% 적용 (정수 버림)" 초기 데이터를 배치함 */
                                            u8"모든 성문 체력 +20%",
                                            u8"경비병 받는 피해 -10%",
                                            u8"포탑 광역 반경 1칸 유지 (추가 증가 없음)", /* 효과목록(effects)의 순서에 맞춰 u8"포탑 광역 반경 1칸 유지 (추가 증가 없음)" 초기 데이터를 배치함 */
                                            u8"성벽 체력 +25%",
                                            u8"출동 군사 피해: 주민별 능률 기준 (추가 보너스 없음)",
                                            u8"자동 출동 지연 -20%", /* 효과목록(effects)의 순서에 맞춰 u8"자동 출동 지연 -20%" 초기 데이터를 배치함 */
                                            u8"마정석 광상 탐지 +3칸",
                                            u8"완료 이후 작기 농업 근로 적립+8%",
                                            u8"치료 처리량 +25%", /* 효과목록(effects)의 순서에 맞춰 u8"치료 처리량 +25%" 초기 데이터를 배치함 */
                                            u8"겨울 난방 연료 -20%",
                                            u8"마탑 연구점수 +20%",
                                            u8"마정석으로 보호구역 피해 -15%", /* 효과목록(effects)의 순서에 맞춰 u8"마정석으로 보호구역 피해 -15%" 초기 데이터를 배치함 */
                                            u8"마법 자원 소모 -10%",
                                            u8"대마탑 연구점수 +20%"};
    return i >= 0 && i < 24 ? effects[i] : ""; /* i >= 0 && i < 24 ? effects[i] : "" 반환 */
}
int expansion_initialize_research(Defs *defs) { /* 연구 처리를 초기화함 */
    ResearchDef *list = (ResearchDef *)mem_calloc(24, sizeof(*list)); /* 목록(list): 초기값으로 추적 가능한 0 초기화 메모리 이용 */
    int i;
    if (!list)
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    for (i = 0; i < 24; i++) {
        ResearchDef *r = &list[i];
        strcpy(r->key, RESEARCH_KEYS[i]); /* 널 문자를 포함해 문자열을 복사함 */
        r->branch = i / 8;
        r->requires = i % 8 ? i - 1 : -1;
        r->required_rank = i >= 16 ? (i >= 21 ? 5 : 4) : i % 8 < 3 ? 3 : i % 8 < 6 ? 4 : 5; /* r의 required 등급(required_rank): i >= 16 ? (i >= 21 ? 5 : 4) : i % 8 < 3 ? 3 : i % 8 < 6 ? 4 : 5 저장 */
        r->cost_gold = GOLD[i];
        r->cost_mana = MANA[i];
        r->points = POINTS[i]; /* r의 점목록(points): POINTS[i] 저장 */
        r->effect = 0;
        r->value = 0; /* r의 값(value): 0 저장 */
    }
    mem_free(defs->research);
    defs->research = list; /* defs의 연구(research): 목록(list) 저장 */
    defs->research_count = defs->research_capacity = 24;
    defs->expanded = 1;
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_defs_expand(CoreDefs *handle) { /* 정의묶음 expand 관련 처리를 수행함 */
    Defs next; /* 정의 묶음(next) 저장 공간을 선언함 */
    int rc;
    if (!handle)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (handle->defs.expanded)
        return CORE_OK;
    rc = defs_copy(&next, &handle->defs); /* rc: defs_copy 반환값 저장 */
    if (rc != CORE_OK)
        return rc;
    expansion_fill_definitions(&next); /* fill 정의목록 처리에 expansion_fill_definitions 함수를 이용함 */
    rc = expansion_initialize_research(&next);
    if (rc != CORE_OK) {
        defs_free(&next); /* 정의묶음 처리를 해제함 (defs_free) */
        return rc;
    }
    defs_free(&handle->defs); /* 정의묶음 처리를 해제함 (defs_free) */
    handle->defs = next;
    return CORE_OK; /* 성공 코드를 반환함 */
}
int expansion_setup_research(World *w) { /* setup 연구 관련 처리를 수행함 */
    return w->defs.expanded ? CORE_OK : expansion_initialize_research(&w->defs); /* w->defs.expanded ? CORE_OK : expansion_initialize_research(&w->defs) 반환 */
}
int expansion_has_research(const World *w, int i) { /* expansion_has_research: 해당 연구의 완료 비트를 확인함 */
    return i >= 0 && i < 24 && (w->research.done & (1u << i)) != 0; /* i >= 0 && i < 24 && (w->research.done & (1u << i)) != 0 반환 */
}
void expansion_apply_research(World *w) { /* 연구 처리를 적용함 */
    int i; /* i 저장 공간을 선언함 */
    memcpy(w->defs.buildings, w->base_buildings, sizeof(w->base_buildings));
    world_refresh_keep_definitions(w);
    for (i = 0; i < CORE_BLD_COUNT; i++) { /* i = 0부터 i < CORE_BLD_COUNT 동안 반복함 */
        BuildingDef *d = &w->defs.buildings[i];
        const ExpansionBuildingSpec *s = expansion_spec(i);
        if ((i == CORE_BLD_WATCHTOWER || i == CORE_BLD_TOWER) && expansion_has_research(w, 9)) /* (i == CORE_BLD_WATCHTOWER || i == CORE_BLD_TOWER) && expansion_has_research(w, 9) 조건에 따라 분기함 */
            d->attack = d->attack * 115 / 100;
        if (i == CORE_BLD_BARRACKS && expansion_has_research(w, 14))
            d->attack = d->attack * 115 / 100; /* d의 공격력(attack): d->attack * 115 / 100 저장 */
        if ((s->flags & CORE_EXP_GATE) && expansion_has_research(w, 10))
            d->max_hp = d->max_hp * 120 / 100;
        if ((s->flags & CORE_EXP_WALL) && expansion_has_research(w, 13)) /* (s->flags & CORE_EXP_WALL) && expansion_has_research(w, 13) 조건에 따라 분기함 */
            d->max_hp = d->max_hp * 125 / 100;
    }
    w->expansion->dirty = 1; /* w->expansion->dirty: 1 저장 */
    expansion_capacity(w);
}
int expansion_start_research(World *w, int index, int *reason) { /* 연구 처리를 시작함 */
    ResearchDef *r;
    int has = 0, i;
    *reason = CORE_DENY_RESEARCH_LOCKED; /* 사유(reason): 코어 deny 연구 locked(CORE_DENY_RESEARCH_LOCKED) 저장 */
    if (index < 0 || index >= 24)
        return CORE_ERR_NOT_FOUND;
    r = &w->defs.research[index]; /* r: &w->defs.research[index] 저장 */
    if (w->research.active >= 0) {
        *reason = CORE_DENY_RESEARCH_BUSY;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (expansion_has_research(w, index)) {
        *reason = CORE_DENY_RESEARCH_DONE; /* 사유(reason): 코어 deny 연구 완료여부(CORE_DENY_RESEARCH_DONE) 저장 */
        return CORE_ERR_REJECTED;
    }
    for (i = 0; i < w->building_count; i++) { /* i = 0부터 i < w->building_count 동안 반복함 */
        Building *b = w->buildings[i];
        if (b->state == CORE_BSTATE_ACTIVE && b->worker_count &&
            (index < 16 ? (b->type == CORE_BLD_LIBRARY || b->type == CORE_BLD_MAGIC_WORKSHOP || /* if의 조건식에 (index < 16 ? (b->type == CORE_BLD_LIBRARY || b->type == CORE_BLD_MAGIC_WO… 항목을 결합함 */
                           b->type == CORE_BLD_MAGE_TOWER || b->type == CORE_BLD_GRAND_MAGE_TOWER)
                        : (b->type == CORE_BLD_MAGE_TOWER || b->type == CORE_BLD_GRAND_MAGE_TOWER)))
            has = 1; /* has: 1 저장 */
    }
    if (!has || w->rank < r->required_rank || (r->requires >= 0 && !expansion_has_research(w, r->requires)))
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    if (w->bank.amount[CORE_RES_GOLD] < r->cost_gold) {
        *reason = CORE_DENY_NO_GOLD;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    if (w->bank.amount[CORE_RES_MANA] < r->cost_mana) {
        *reason = CORE_DENY_NO_MANA; /* 사유(reason): 코어 deny no 마정석(CORE_DENY_NO_MANA) 저장 */
        return CORE_ERR_REJECTED;
    }
    (void)expansion_bank_add(w, CORE_RES_GOLD, -r->cost_gold * 1000, CORE_LEDGER_RESEARCH); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    (void)expansion_bank_add(w, CORE_RES_MANA, -r->cost_mana * 1000, CORE_LEDGER_RESEARCH);
    w->research.active = index;
    w->research.progress_milli = 0; /* w->research.progress_milli: 0 저장 */
    *reason = 0;
    events_push_progress(&w->events, CORE_EVT_RESEARCH_STARTED, index, 0, 0, NULL);
    return CORE_OK; /* 성공 코드를 반환함 */
}
int expansion_rank_up(World *w, int *reason) { /* 등급 up 관련 처리를 수행함 */
    CoreExpansionRankView v; /* v 저장 공간을 선언함 */
    int rc = core_expansion_rank(w, &v);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    if (core_expansion_build_locked(w)) {
        *reason = CORE_DENY_RAID;
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    }
    *reason = v.reason;
    if (!v.ready) /* v의 ready 값이 비어 있는지 확인함 */
        return CORE_ERR_REJECTED;
    (void)expansion_bank_add(w, CORE_RES_GOLD, -v.gold * 1000, CORE_LEDGER_TRIBUTE);
    (void)expansion_bank_add(w, CORE_RES_MANA, -v.mana * 1000, CORE_LEDGER_TRIBUTE); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    (void)expansion_bank_add(w, CORE_RES_GOLD_BAR, -v.gold_bars * 1000, CORE_LEDGER_TRIBUTE);
    w->expansion->promotion_state = 1;
    w->expansion->promotion_target = w->rank + 1; /* w->expansion->promotion_target: w->rank + 1 저장 */
    w->expansion->promotion_remaining = 144;
    return CORE_OK; /* 성공 코드를 반환함 */
}
void expansion_promotion_tick(World *w) { /* 승급 처리를 틱 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    Building *keep = world_keep(w);
    if (!e->promotion_state)
        return; /* 현재 함수 처리를 끝냄 */
    if (!keep || keep->state == CORE_BSTATE_RUINED) {
        e->promotion_state = e->promotion_remaining = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (--e->promotion_remaining > 0)
        return; /* 현재 함수 처리를 끝냄 */
    int damage = world_keep_max_hp(w->rank) - keep->hp;
    if (damage < 0)
        damage = 0; /* 피해량(damage): 0 저장 */
    w->rank = e->promotion_target;
    keep->hp = exp_clamp(world_keep_max_hp(w->rank) - damage, 1, world_keep_max_hp(w->rank));
    e->promotion_state = 0; /* e의 승급 상태(promotion_state): 0 저장 */
    events_push_progress(&w->events, CORE_EVT_RANK_UP, w->rank, 0, 0, NULL);
    if (w->rank == 5) {
        w->outcome = CORE_OUTCOME_WON; /* w의 outcome: 코어 outcome won(CORE_OUTCOME_WON) 저장 */
        w->stats.victory_day = exp_day(w);
        w->battle.saved.victory_recorded = 1;
        events_push_progress(&w->events, CORE_EVT_VICTORY, exp_day(w), 0, 0, NULL); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
    }
}
int expansion_market_level(const World *w) { /* 거래소 level 관련 처리를 수행함 */
    int i, level = 0;
    for (i = 0; i < w->building_count; i++) {
        Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        if (b->state != CORE_BSTATE_ACTIVE || !b->worker_count)
            continue;
        if (b->type == CORE_BLD_TRADING_POST) /* b->type == CORE_BLD_TRADING_POST 조건에 따라 분기함 */
            level = 3;
        else if (b->type == CORE_BLD_MARKET && level < 2)
            level = 2; /* level: 2 저장 */
        else if (b->type == CORE_BLD_STALL && !level)
            level = 1; /* level: 1 저장 */
    }
    return level; /* level 반환 */
}
CORE_API int32_t core_expansion_market_stock(const CoreWorld *w, int32_t resource) { /* 거래소 재고 관련 처리를 수행함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || resource < 1 || resource >= 15)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    return w->expansion->trade_stock[resource];
}
void expansion_candidate_price(const World *w, CoreCandidateView *c) { /* 이주후보 가격 관련 처리를 수행함 */
    Villager v = {0};
    int type = -1, j, eff, quality;
    v.stats.strength = c->stats[0]; /* v.stats.strength: c->stats[0] 저장 */
    v.stats.agility = c->stats[1];
    v.stats.vitality = c->stats[2];
    v.stats.dexterity = c->stats[3]; /* v.stats.dexterity: c->stats[3] 저장 */
    v.stats.intellect = c->stats[4];
    v.health = 100;
    v.happiness = 50; /* v의 행복도(happiness): 50 저장 */
    v.traits[0] = v.traits[1] = -1;
    memcpy(v.skill_minutes, c->skills, sizeof(c->skills));
    for (j = 1; j < CORE_BLD_COUNT; j++) /* j = 1부터 j < CORE_BLD_COUNT 동안 반복함 */
        if (expansion_spec(j)->field == c->field && expansion_spec(j)->workers &&
            (type < 0 || w->defs.buildings[j].wage < w->defs.buildings[type].wage))
            type = j; /* 종류(type): j 저장 */
    eff = type < 0 ? 100 : expansion_work_percent(w, &v, type);
    quality = exp_clamp(1000 + 3 * (eff - 100) +
                            (c->skills[c->field] >= 64800   ? 600 /* quality의 초기값·계산식을 이어 구성함 */
                             : c->skills[c->field] >= 25920 ? 400
                             : c->skills[c->field] >= 6912  ? 200
                                                            : 0), /* quality의 초기값·계산식을 이어 구성함 */
                        800, 2600);
    c->fee = (18 * (type < 0 ? 1 : w->defs.buildings[type].wage) * quality + 999) / 1000 + 5; /* c의 fee: (18 * (type < 0 ? 1 : w->defs.buildings[type].wage) * quality + 999) / 10… 저장 */
}
void expansion_candidates(World *w) { /* 이주후보목록 관련 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int period = (exp_day(w) - 1) / 3, level = expansion_market_level(w), count = 15, i;
    if (exp_day(w) >= e->market_next_restock_day) {
        int efficiency = e->market_staff_efficiency > 0 && e->market_staff_day >= exp_day(w) - 1 /* 능률(efficiency): 초기값으로 e->market_staff_efficiency > 0 && e->market_staff_day >= exp_day(w) - 1 이용 */
                             ? e->market_staff_efficiency
                             : 100;
        int base = 0, mult = 0, quantity = 0; /* 기준값(base): 초기값으로 0, mult = 0, quantity = 0 이용 */
        core_expansion_restock(level ? level : 1, efficiency, &base, &mult, &quantity);
        for (i = 1; i < 15; i++)
            e->trade_stock[i] = quantity; /* e->trade_stock[i]: quantity 저장 */
        e->market_next_restock_day = exp_day(w) + (efficiency >= 300 ? 2 : efficiency >= 200 ? 3 : 4);
    }
    if (e->candidate_day == period && e->candidate_count == count) /* e->candidate_day == period && e->candidate_count == count 조건에 따라 분기함 */
        return;
    e->candidate_day = period;
    e->candidate_count = count; /* e의 이주후보 개수(candidate_count): 개수(count) 저장 */
    for (i = 0; i < count; i++) {
        CoreCandidateView *c = &e->candidates[i];
        Villager temporary; /* 주민(temporary) 저장 공간을 선언함 */
        int j;
        memset(&temporary, 0, sizeof(temporary));
        temporary.loc_x = w->keep_x; /* temporary의 loc 가로좌표(loc_x): w의 영주관 가로좌표(keep_x) 저장 */
        temporary.loc_y = w->keep_y;
        temporary.health = 100;
        temporary.mood = 60; /* temporary의 기분(mood): 60 저장 */
        temporary.traits[0] = temporary.traits[1] = -1;
        expansion_initialize_villager(w, &temporary);
        memset(c, 0, sizeof(*c)); /* 이주 후보(c) 메모리를 0으로 채움 */
        c->person_id = temporary.personal_id;
        c->age = rng_range(&w->rng, 18, 50);
        c->field = rng_range(&w->rng, 0, 11); /* c의 직종(field): 양끝을 포함한 범위 난수 저장 */
        for (j = 0; j < 5; j++)
            c->stats[j] = c->initial[j] = temporary.initial_stats[j];
        c->skills[c->field] = rng_range(&w->rng, 0, 64800); /* c->skills[c->field]: 양끝을 포함한 범위 난수 저장 */
        c->traits[0] = c->traits[1] = -1;
        expansion_choose_identity(w, &temporary);
        strcpy(c->name, temporary.name); /* 널 문자를 포함해 문자열을 복사함 */
        c->sex = temporary.sex;
        c->appearance = temporary.appearance;
        expansion_candidate_price(w, c); /* 이주후보 가격 처리에 expansion_candidate_price 함수를 이용함 */
    }
    /* 떠난 계약 주민은 같은 개인 기록으로 다시 고용할 수 있습니다. */
    for (i = 0; i < e->archive_count && i < count; i++) {
        int j;
        e->candidates[i] = e->archive[e->archive_count - 1 - i]; /* e->candidates[i]: e->archive[e->archive_count - 1 - i] 저장 */
        expansion_candidate_price(w, &e->candidates[i]);
        for (j = 0; j < w->villager_count; j++)
            if (w->villagers[j]->personal_id == e->candidates[i].person_id) /* w->villagers[j]->personal_id == e->candidates[i].person_id 조건에 따라 분기함 */
                e->candidates[i].hired = 1; /* e->candidates[i].hired: 1 저장 */
    }
}
CORE_API int32_t core_expansion_copy_candidates(const CoreWorld *w, CoreCandidateView *out, int32_t capacity, /* 이주후보목록 처리를 복사함 */
                                                int32_t *count) {
    if (!w || !count)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    *count = (int[]){0, 3, 8, 15}[expansion_market_level(w)]; /* 개수(count): (int[]){0, 3, 8, 15}[expansion_market_level(w)] 저장 */
    if (*count > w->expansion->candidate_count)
        *count = w->expansion->candidate_count;
    if (capacity < *count) /* capacity < *count 조건에 따라 분기함 */
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (*count && !out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (*count)
        memcpy(out, w->expansion->candidates, (size_t)*count * sizeof(*out));
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_hire(CoreWorld *w, int32_t person_id, int32_t *villager_id) { /* core_expansion_hire 함수의 처리 범위를 정의함 */
    ExpansionState *e; /* 확장 상태(e) 저장 공간을 선언함 */
    CoreCandidateView *c = NULL;
    Villager *v;
    int i, count = 0, level, x = 0, y = 0, free_housing = 0; /* int i, count: 0, level, x = 0, y = 0, free_housing = 0 저장 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion) /* w의 확장규칙(expansion) 값이 비어 있는지 확인함 */
        return CORE_ERR_INVALID_ARG;
    e = w->expansion;
    level = expansion_market_level(w); /* level: expansion_market_level 반환값 저장 */
    for (i = 0; i < w->villager_count; i++)
        if (w->villagers[i]->personal_id == person_id)
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        else if (w->villagers[i]->contract_end_tick)
            count++;
    if (!level || count >= (int[]){0, 1, 3, 8}[level]) /* !level || count >= (int[]){0, 1, 3, 8}[level] 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    for (i = 0; i < (int[]){0, 3, 8, 15}[level]; i++)
        if (e->candidates[i].person_id == person_id) /* e->candidates[i].person_id == person_id 조건에 따라 분기함 */
            c = &e->candidates[i];
    if (!c)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    if (c->hired || w->bank.amount[CORE_RES_GOLD] < c->fee)
        return CORE_ERR_REJECTED;
    free_housing = expansion_available_housing(w); /* 해제 housing(free_housing): expansion_available_housing 반환값 저장 */
    if (free_housing < 1 || expansion_bank_have(w, CORE_RES_FOOD) < 1000 ||
        !expansion_edge(w, w->keep_x, 0, &x, &y))
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    v = population_create(w, x, y);
    if (!v)
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    (void)expansion_bank_add(w, CORE_RES_GOLD, -c->fee * 1000, CORE_LEDGER_WAGES);
    v->personal_id = c->person_id;
    v->stats.strength = c->stats[0]; /* v->stats.strength: c->stats[0] 저장 */
    v->stats.agility = c->stats[1];
    v->stats.vitality = c->stats[2];
    v->stats.dexterity = c->stats[3]; /* v->stats.dexterity: c->stats[3] 저장 */
    v->stats.intellect = c->stats[4];
    memcpy(v->initial_stats, c->initial, sizeof(c->initial));
    memcpy(v->stat_xp, c->xp, sizeof(c->xp)); /* c의 경험치(xp) 내용을 v의 능력치 경험치(stat_xp)로 복사함 */
    memcpy(v->skill_minutes, c->skills, sizeof(c->skills));
    memcpy(v->traits, c->traits, sizeof(c->traits));
    strcpy(v->name, c->name); /* 널 문자를 포함해 문자열을 복사함 */
    v->sex = c->sex;
    v->appearance = c->appearance;
    v->age = c->age; /* v의 age: c의 age 저장 */
    v->contract_end_tick = w->clock.tick + 12 * 144;
    v->incoming = 1;
    v->at_target = 0; /* v의 at 목표(at_target): 0 저장 */
    v->intent_flags = CORE_INTENT_SPAWN_EDGE;
    c->hired = 1;
    if (villager_id) /* villager_id 조건에 따라 분기함 */
        *villager_id = v->id;
    expansion_assign(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_set_tax(CoreWorld *w, int32_t tax) { /* 세금 처리를 설정함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || tax < 1 || tax > 4)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (w->expansion->tax == tax)
        return CORE_OK;
    if (w->expansion->tax_day == exp_day(w)) /* w->expansion->tax_day == exp_day(w) 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    w->expansion->tax = tax;
    w->expansion->tax_day = exp_day(w); /* w->expansion->tax_day: 현재 일자 저장 */
    return CORE_OK;
}
CORE_API int32_t core_expansion_set_smelter(CoreWorld *w, int32_t id, int32_t mode) { /* smelter 처리를 설정함 */
    Building *b;
    if (!w)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion || mode < 0 || mode > 1)
        return CORE_ERR_INVALID_ARG;
    b = entity_find_building(w, id); /* 건물(b): 식별자로 찾은 건물 저장 */
    if (!b)
        return CORE_ERR_NOT_FOUND;
    if (b->type != CORE_BLD_SMELTER || b->mode_day == exp_day(w)) /* b->type != CORE_BLD_SMELTER || b->mode_day == exp_day(w) 조건에 따라 분기함 */
        return CORE_ERR_REJECTED;
    b->mode = mode;
    b->mode_day = exp_day(w); /* b의 모드 일(mode_day): 현재 일자 저장 */
    return CORE_OK;
}
void expansion_read_summary(const World *w, CoreSummaryView *out) { /* 요약 처리를 읽음 */
    int i, level = expansion_market_level(w);
    CoreExpansionRankView rank;
    out->ruleset = 1; /* out의 ruleset: 1 저장 */
    for (i = 0; i < w->villager_count; i++)
        if (!w->villagers[i]->contract_end_tick)
            out->average_happiness += w->villagers[i]->happiness; /* out의 average 행복도(average_happiness): w->villagers[i]->happiness 더함 */
    if (expansion_permanent(w))
        out->average_happiness /= expansion_permanent(w);
    out->promotion_state = w->expansion->promotion_state; /* out의 승급 상태(promotion_state): w->expansion->promotion_state 저장 */
    out->promotion_target = w->expansion->promotion_target;
    out->promotion_remaining = w->expansion->promotion_remaining;
    out->warehouse_hub_visits = w->expansion->hub_visits; /* out의 창고 hub visits(warehouse_hub_visits): w->expansion->hub_visits 저장 */
    out->manor_hub_visits = w->expansion->manor_visits;
    out->saved_travel_ticks = w->expansion->saved_travel_ticks;
    out->habitat_regions = w->expansion->region_count; /* out의 서식지 생태지역목록(habitat_regions): w->expansion->region_count 저장 */
    for (i = 0; i < w->expansion->region_count; i++) {
        out->wild_count += w->expansion->regions[i].count;
        out->wild_biomass += w->expansion->regions[i].biomass; /* out의 wild_biomass: w->expansion->regions[i].biomass 더함 */
        out->habitat_overcapacity += w->expansion->regions[i].biomass > w->expansion->regions[i].capacity;
    }
    out->day = exp_day(w); /* out의 일자(day): 현재 일자 저장 */
    out->minute_of_day = exp_minute(w);
    out->season = exp_season(w);
    out->day_of_season = (exp_day(w) - 1) % 12 + 1; /* out의 일 of 계절(day_of_season): (exp_day(w) - 1) % 12 + 1 저장 */
    out->year = exp_year(w);
    out->is_night = exp_minute(w) < 360 || exp_minute(w) >= 1260;
    for (i = 0; i < w->villager_count; i++) /* i = 0부터 i < w->villager_count 동안 반복함 */
        if (w->villagers[i]->contract_end_tick)
            out->contractors++;
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            out->permanent_population++;
    out->tax = w->expansion->tax;
    out->valid_roads = w->expansion->effective_roads; /* out의 유효성 도로(valid_roads): w->expansion->effective_roads 저장 */
    out->protected_area = w->expansion->protected_area;
    out->protected_population = w->expansion->protected_population;
    out->water_served = w->expansion->water_served; /* out의 물 served(water_served): w->expansion->water_served 저장 */
    out->market_limit = expansion_trade_limit(w);
    out->market_used = w->expansion->trade_used;
    out->market_open = level > 0; /* out의 거래소 열기(market_open): level > 0 저장 */
    out->candidate_count = (int[]){0, 3, 8, 15}[level];
    for (i = 0; i < w->expansion->animal_count; i++)
        out->animal_count += w->expansion->animals[i].alive; /* out의 동물수(animal_count): w->expansion->animals[i].alive 더함 */
    out->threat_ticks_left = out->threat_type = out->threat_strength = 0;
    out->raid_id = w->expansion->alarm ? w->threat.raid.id : 0;
    out->winter_food_need = w->villager_count * 12; /* out의 winter 식량 필요량(winter_food_need): w->villager_count * 12 저장 */
    for (i = 0; i < 15; i++)
        out->resource_capacity[i] = eco_bank_limit(&w->bank, i);
    (void)core_expansion_rank(w, &rank); /* 등급 처리에 core_expansion_rank 함수를 이용함 */
    out->rank_ready = rank.ready;
}
void expansion_read_building(const World *w, const Building *b, CoreBuildingView *out) { /* 건물 처리를 읽음 */
    const ExpansionBuildingSpec *s = expansion_spec(b->type);
    (void)w;
    out->rotation = b->rotation; /* out의 회전방향(rotation): b의 회전방향(rotation) 저장 */
    out->kind_flags = s->flags;
    out->job_field = s->field;
    out->completed_day = b->completed_day; /* out의 completed 일(completed_day): b의 completed 일(completed_day) 저장 */
    out->mode = b->mode;
    out->upkeep = s->upkeep;
    out->operating = b->operating; /* out의 가동여부(operating): b의 가동여부(operating) 저장 */
    out->blocked_reason = b->blocked_reason;
    out->crop_labor_milli = b->crop_labor_milli;
    out->pending_harvest_milli = b->pending_harvest_milli; /* out의 대기항목 수확 천분단위(pending_harvest_milli): b의 대기항목 수확 천분단위(pending_harvest_milli) 저장 */
    out->labor_milli = expansion_labor_milli(w, b);
    out->service_credit_milli = b->service_credit_milli;
    memcpy(out->breeding_progress, b->breeding_progress, sizeof(out->breeding_progress)); /* b의 breeding 진행(breeding_progress) 내용을 out의 breeding 진행(breeding_progress)로 복사함 */
    out->feed_milli = b->feed_milli;
    out->actual_work_milli = b->actual_work_milli;
    out->type_serial = b->type_serial; /* out의 종류 일련번호(type_serial): b의 종류 일련번호(type_serial) 저장 */
    out->combat_guard_id = b->combat_guard_id;
}
void expansion_read_villager(const World *w, const Villager *v, CoreVillagerView *out) { /* 주민 처리를 읽음 */
    out->agility = v->stats.agility;
    memcpy(out->initial_stats, v->initial_stats, sizeof(out->initial_stats));
    memcpy(out->stat_xp, v->stat_xp, sizeof(out->stat_xp)); /* v의 능력치 경험치(stat_xp) 내용을 out의 능력치 경험치(stat_xp)로 복사함 */
    memcpy(out->skill_minutes, v->skill_minutes, sizeof(out->skill_minutes));
    out->contract_end_tick = v->contract_end_tick;
    out->personal_id = v->personal_id; /* out의 personal 식별자(personal_id): v의 personal 식별자(personal_id) 저장 */
    out->water = v->water;
    out->hygiene = v->hygiene;
    out->inside_building = v->inside_building; /* out의 실내건물(inside_building): v의 실내건물(inside_building) 저장 */
    out->mood_target = expansion_mood(w, v);
    out->happiness = v->happiness;
    out->long_hunger = v->long_needs[0] / 1000; /* out의 long 배고픔(long_hunger): v->long_needs[0] / 1000 저장 */
    out->long_rest = v->long_needs[1] / 1000;
    out->long_safety = v->long_needs[2] / 1000;
    out->mood_cause = v->mood_cause; /* out의 기분 cause(mood_cause): v의 기분 cause(mood_cause) 저장 */
    out->incoming = v->incoming;
    out->current_x_milli = v->current_x_milli;
    out->current_y_milli = v->current_y_milli; /* out의 현재 세로좌표 천분단위(current_y_milli): v의 현재 세로좌표 천분단위(current_y_milli) 저장 */
    out->mission = v->mission;
    out->mission_target = v->mission_target;
    out->shift_kind = v->shift_kind; /* out의 shift 종류(shift_kind): v의 shift 종류(shift_kind) 저장 */
    out->duty_minutes = v->duty_minutes;
    out->mood_event_tick = v->mood_event_tick;
    out->mood_event_amount = v->mood_event_amount; /* out의 기분 사건 수량(mood_event_amount): v의 기분 사건 수량(mood_event_amount) 저장 */
    out->mood_event_source = v->mood_event_source;
    out->mood_source_kind = v->mood_source_kind;
    out->mood_source_type = v->mood_source_type; /* out의 기분 원본 종류(mood_source_type): v의 기분 원본 종류(mood_source_type) 저장 */
    out->leisure_elapsed = v->leisure_elapsed;
    out->leisure_duration = v->leisure_duration;
    if (v->workplace && expansion_military(v->workplace->type)) /* v->workplace && expansion_military(v->workplace->type) 조건에 따라 분기함 */
        out->combat_max_hp = out->combat_max_hp * (v->workplace->type == CORE_BLD_GARRISON ? 150 : 125) / 100;
}
