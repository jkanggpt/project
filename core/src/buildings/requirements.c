/* expansion_content_rank.c — 승급 명령과 UI가 같은 조건 행을 판정합니다. */
#include "expansion.h"
#include <string.h>

static const int POP[6] = {0, 8, 18, 40, 70, 100}, MOOD[6] = {0, 40, 48, 56, 64, 72}; /* POP[6]: 배열·구조체 초기 항목을 지정함 */
static const int ROADS[6] = {0, 10, 35, 90, 170, 280}, AREA[6] = {0, 0, 25, 120, 300, 600};
static const int PROTECTED[6] = {0, 0, 15, 35, 55, 75}, GOLD[6] = {0, 20, 70, 240, 520, 950};
static const int MANA[6] = {0, 0, 0, 0, 20, 110}, RESEARCH[6] = {0, 0, 0, 0, 2, 6}; /* MANA[6]: 배열·구조체 초기 항목을 지정함 */
static void add_row(CoreRankRequirementView *rows, int *count, const char *label, int have, int need, /* 행 처리를 추가함 */
                    int resource) {
    CoreRankRequirementView *r = &rows[(*count)++]; /* r: 초기값으로 &rows[(*count)++] 이용 */
    *r = (CoreRankRequirementView){0};
    r->kind = resource >= 0 ? 1 : 0;
    r->resource = resource; /* r의 자원(resource): 자원(resource) 저장 */
    r->current = have;
    r->required = need;
    r->satisfied = have >= need; /* r의 satisfied: have >= need 저장 */
    snprintf(r->label, sizeof(r->label), "%s", label);
}
static void add_group(const World *w, CoreRankRequirementView *rows, int *count, int a, int b, int c) { /* 묶음 처리를 추가함 */
    CoreRankRequirementView *r = &rows[(*count)++];
    *r = (CoreRankRequirementView){0};
    r->kind = 2; /* r의 종류(kind): 2 저장 */
    r->resource = -1;
    r->required = 1;
    int choices[3] = {a, b, c}; /* choices[3]: 배열·구조체 초기 항목을 지정함 */
    for (int k = 0; k < 3; k++)
        if (choices[k] >= 0 && expansion_spec(choices[k])->rank <= w->rank) {
            int type = choices[k]; /* 종류(type): 초기값으로 choices[k] 이용 */
            r->types[r->type_count++] = type;
            size_t used = strlen(r->label);
            snprintf(r->label + used, sizeof(r->label) - used, "%s%s", used ? u8" / " : "", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                     core_expansion_building_name(type));
            for (int i = 0; i < w->building_count; i++) {
                const Building *building = w->buildings[i]; /* 건물(building): 초기값으로 w->buildings[i] 이용 */
                if (building->type == type && building->state == CORE_BSTATE_ACTIVE && building->hp > 0) {
                    r->satisfied = 1;
                    if (!r->building_id || building->id < r->building_id) /* !r->building_id || building->id < r->building_id 조건에 따라 분기함 */
                        r->building_id = building->id; /* r의 건물 식별자(building_id): building의 식별자(id) 저장 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    r->current = r->satisfied;
}
static int requirements(const World *w, CoreRankRequirementView *rows) { /* requirements 함수의 처리 범위를 정의함 */
    int t = w->rank + 1, n = 0, permanent = 0, happiness = 0;
    if (t > 5)
        return 0; /* 0 반환 */
    for (int i = 0; i < w->villager_count; i++) {
        const Villager *v = w->villagers[i];
        if (!v->contract_end_tick && !v->incoming && v->state != CORE_VS_LEAVING) { /* !v->contract_end_tick && !v->incoming && v->state != CORE_VS_LEAVING 조건으로 합류 대기·이탈 여부를 구분함 */
            permanent++;
            happiness += v->happiness; /* 행복도(happiness): v의 행복도(happiness) 더함 */
        }
    }
    add_row(rows, &n, u8"영구 주민", permanent, POP[t], -1); /* 행 처리를 추가함 (add_row) */
    add_row(rows, &n, u8"평균 행복", permanent ? happiness / permanent : 0, MOOD[t], -1);
    add_row(rows, &n, u8"연결 도로", w->expansion->effective_roads, ROADS[t], -1);
    add_row(rows, &n, u8"보호구역 면적", w->expansion->protected_area, AREA[t], -1); /* 행 처리를 추가함 (add_row) */
    add_row(rows, &n, u8"보호 주민 %", permanent ? w->expansion->protected_population * 100 / permanent : 0,
            PROTECTED[t], -1);
    if (t == 1) /* t == 1 조건에 따라 분기함 */
        add_row(rows, &n, u8"식량 8일분", w->bank.amount[CORE_RES_FOOD], permanent * 8, CORE_RES_FOOD);
    add_row(rows, &n, u8"금화", w->bank.amount[CORE_RES_GOLD], GOLD[t], CORE_RES_GOLD);
    if (MANA[t]) /* MANA[t] 조건에 따라 분기함 */
        add_row(rows, &n, u8"마정석", w->bank.amount[CORE_RES_MANA], MANA[t], CORE_RES_MANA);
    if (t == 5) {
        add_row(rows, &n, u8"금괴", w->bank.amount[CORE_RES_GOLD_BAR], 10, CORE_RES_GOLD_BAR); /* 행 처리를 추가함 (add_row) */
        add_row(rows, &n, u8"용의 심장", w->battle.saved.dragon.heart_owned, 1, -1);
    }
    if (RESEARCH[t]) /* RESEARCH[t] 조건에 따라 분기함 */
        add_row(rows, &n, u8"완료 연구", w->research.done_count, RESEARCH[t], -1);
    switch (t) {
    case 1: /* 1인 경우를 처리함 */
        add_group(w, rows, &n, CORE_BLD_WELL, -1, -1);
        break;
    case 2: /* 2인 경우를 처리함 */
        add_group(w, rows, &n, CORE_BLD_GRANARY, -1, -1);
        add_group(w, rows, &n, CORE_BLD_CROPLAND, -1, -1);
        add_group(w, rows, &n, CORE_BLD_WATCHTOWER, -1, -1); /* 묶음 처리를 추가함 (add_group) */
        break;
    case 3:
        add_group(w, rows, &n, CORE_BLD_MARKET, -1, -1); /* 묶음 처리를 추가함 (add_group) */
        add_group(w, rows, &n, CORE_BLD_MINE, -1, -1);
        add_group(w, rows, &n, CORE_BLD_RANCH, CORE_BLD_CLINIC, -1);
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 4:
        add_group(w, rows, &n, CORE_BLD_LIBRARY, CORE_BLD_MAGIC_WORKSHOP, -1);
        add_group(w, rows, &n, CORE_BLD_CROSSBOW_TOWER, CORE_BLD_GREENHOUSE, CORE_BLD_LOGISTICS); /* 묶음 처리를 추가함 (add_group) */
        break;
    case 5:
        add_group(w, rows, &n, CORE_BLD_GARRISON, -1, -1); /* 묶음 처리를 추가함 (add_group) */
        add_group(w, rows, &n, CORE_BLD_CANNON_TOWER, CORE_BLD_MAGE_TOWER, -1);
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    return n; /* n 반환 */
}
CORE_API int32_t core_expansion_rank_requirements(const CoreWorld *w, CoreRankRequirementView *out, /* 등급 requirements 관련 처리를 수행함 */
                                                  int32_t capacity) { /* core_expansion_rank_requirements 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w || (!out && capacity))
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || capacity < 0) /* !w->expansion || capacity < 0 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    CoreRankRequirementView rows[24];
    int count = requirements(w, rows); /* 개수(count): 초기값으로 requirements 반환값 이용 */
    if (capacity < count)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (count) /* count 조건에 따라 분기함 */
        memcpy(out, rows, (size_t)count * sizeof(*out));
    return count; /* 개수(count) 반환 */
}
CORE_API int32_t core_expansion_rank(const CoreWorld *w, CoreExpansionRankView *out) { /* 등급 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·출력값(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    *out = (CoreExpansionRankView){0};
    int t = w->rank + 1;
    out->target = t; /* out의 목표(target): t 저장 */
    snprintf(out->name, sizeof(out->name), "%s", core_expansion_rank_name(t < 6 ? t : 5));
    if (t >= 6) {
        out->reason = CORE_DENY_MAX_RANK; /* out의 사유(reason): 코어 deny 최댓값 등급(CORE_DENY_MAX_RANK) 저장 */
        return CORE_OK;
    }
    out->population = POP[t]; /* out의 개체수(population): POP[t] 저장 */
    out->mood = MOOD[t];
    out->roads = ROADS[t];
    out->area = AREA[t]; /* out의 area: AREA[t] 저장 */
    out->protected_pct = PROTECTED[t];
    out->gold = GOLD[t];
    out->mana = MANA[t]; /* out의 마정석(mana): MANA[t] 저장 */
    out->research = RESEARCH[t];
    out->gold_bars = t == 5 ? 10 : 0;
    CoreRankRequirementView rows[24]; /* rows[24] 저장 공간을 선언함 */
    int n = requirements(w, rows);
    out->ready = 1;
    for (int i = 0; i < n; i++) /* int i = 0부터 i < n 동안 반복함 */
        if (!rows[i].satisfied) {
            out->ready = 0;
            if (!out->reason) /* out의 사유(reason) 값이 비어 있는지 확인함 */
                out->reason = rows[i].resource == CORE_RES_GOLD   ? CORE_DENY_NO_GOLD
                              : rows[i].resource == CORE_RES_MANA ? CORE_DENY_NO_MANA
                                                                  : CORE_DENY_REQUIREMENTS; /* if의 조건식에 : CORE_DENY_REQUIREMENTS 항목을 결합함 */
        }
    if (w->expansion->promotion_state) {
        out->ready = 0; /* out의 ready: 0 저장 */
        out->reason = CORE_DENY_REQUIREMENTS;
    }
    if (core_expansion_build_locked(w)) { /* core_expansion_build_locked(w) 조건에 따라 분기함 */
        out->ready = 0;
        out->reason = CORE_DENY_RAID; /* out의 사유(reason): 코어 deny 습격(CORE_DENY_RAID) 저장 */
    }
    for (int i = 1; i < CORE_BLD_COUNT; i++)
        if (expansion_spec(i)->rank == t) /* expansion_spec(i)->rank == t 조건에 따라 분기함 */
            out->unlocks[i / 64] |= UINT64_C(1) << (i % 64);
    snprintf(out->requirements, sizeof(out->requirements), "%s",
             t == 1   ? u8"우물 · 식량8일분" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
             : t == 2 ? u8"저장고 · 경작지 · 망루"
             : t == 3 ? u8"시장 · 광산 · 축사/의원"
             : t == 4 ? u8"도서관/마법 공방 · 쇠뇌탑/온실/물류창고" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                      : u8"군영 · 포탑/마탑 · 용의 심장");
    return CORE_OK; /* 성공 코드를 반환함 */
}

void expansion_rank_definitions(Defs *defs) { /* 등급 정의목록 관련 처리를 수행함 */
    static const char *const keys[6] = {"colony", "village", "town", "city", "fortress", "royal_castle"}; /* static const char *const keys[6]: 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < 6; i++) {
        RankDef *r = &defs->ranks[i];
        memset(r, 0, sizeof(*r)); /* r 메모리를 0으로 채움 */
        strcpy(r->key, keys[i]);
        r->population = POP[i];
        r->mood = MOOD[i]; /* r의 기분(mood): MOOD[i] 저장 */
        r->research = RESEARCH[i];
        r->tribute_gold = GOLD[i];
        r->tribute_mana = MANA[i]; /* r의 tribute 마정석(tribute_mana): MANA[i] 저장 */
    }
}
