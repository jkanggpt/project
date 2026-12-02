#ifndef CASTLE_TEST_FIXTURE_CONTENT_H
#define CASTLE_TEST_FIXTURE_CONTENT_H
/* content.h — 현재 통합 테스트의 공통 준비 조건 */
#include "animal_expected.h"
#include "barter_expected.h"
#include "expansion.h" /* expansion.h의 선언을 이용함 */
#include "population.h"
#include "test_util.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static inline World *fx_content_content_world(int seed) { /* content content 월드 관련 처리를 수행함 */
    CoreNewGameParams p = {0};
    World *w = NULL;
    strcpy(p.castle_name, u8"1.2.4 검사"); /* 널 문자를 포함해 문자열을 복사함 */
    p.ruleset = 1;
    p.seed = seed;
    if (core_create(&p, NULL, &w) != CORE_OK) /* core_create(&p, NULL, &w) != CORE_OK 조건에 따라 분기함 */
        return NULL;
    while (w->villager_count < 8)
        if (!population_create(w, w->keep_x, w->keep_y + 5)) { /* !population_create(w, w->keep_x, w->keep_y + 5) 조건에 따라 분기함 */
            core_destroy(w);
            return NULL; /* 널 포인터 반환 */
        }
    return w; /* 월드(w) 반환 */
}

static inline Building *fx_content_content_facility(World *w, int type, int x, int y) { /* fx_content_content_facility 함수의 처리 범위를 정의함 */
    Building *b = entity_add_building(w, type); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
    if (!b)
        return NULL;
    const ExpansionBuildingSpec *s = expansion_spec(type); /* 건물 명세(s): 초기값으로 건물 종류의 기본 명세 이용 */
    b->x = x;
    b->y = y;
    b->w = s->w; /* b의 월드(w): s의 월드(w) 저장 */
    b->h = s->h;
    b->hp = s->hp;
    b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    b->door_x = x + s->w / 2;
    b->door_y = y + s->h;
    b->auto_assign = 0; /* b의 auto 배치(auto_assign): 0 저장 */
    b->operating = 1;
    return b; /* 건물(b) 반환 */
}

static inline void fx_content_current_roundtrip(World *w) { /* content 현재 roundtrip 관련 처리를 수행함 */
    char file[128], backup[132]; /* file[128]·backup[132] 저장 공간을 선언함 */
    snprintf(file, sizeof(file), "%s.sav", test_current_name());
    snprintf(backup, sizeof(backup), "%s.bak", file);
    World *copy = NULL; /* 월드(copy): 초기값으로 널 포인터 이용 */
    int32_t line = 0;
    uint64_t a = 0, b = 0;
    CHECK_EQ(core_state_hash(w, &a), CORE_OK); /* core_state_hash(w, &a)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_save(w, file), CORE_OK);
    CHECK_EQ(core_load(file, NULL, &copy, &line), CORE_OK);
    CHECK(copy); /* copy 조건이 참인지 검사함 */
    CHECK_EQ(core_state_hash(copy, &b), CORE_OK);
    CHECK_EQ(a, b);
    CHECK_EQ(core_validate(copy), 0); /* core_validate(copy)의 기대값 0 일치 여부를 검사함 */
    core_destroy(copy);
    remove(file);
    remove(backup); /* 지정 경로의 파일을 제거함 */
}

static inline void fx_content_recipe124(int id) { /* fx_content_recipe124 함수의 처리 범위를 정의함 */
    World *w = fx_content_content_world(id); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    CoreBarterRecipe r;
    CHECK_EQ(core_expansion_barter_recipe(id, &r), CORE_OK); /* core_expansion_barter_recipe(id, &r)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    const int *v = EXPECTED_RECIPES[id - 1];
    CHECK_EQ(r.rank, v[0]);
    CHECK_EQ(r.pay_resource, v[1]); /* r의 pay 자원(pay_resource)의 기대값 v[1] 일치 여부를 검사함 */
    CHECK_EQ(r.pay_count, v[2]);
    CHECK_EQ(r.get_resource, v[3]);
    CHECK_EQ(r.get_count, v[4]); /* r의 조회 개수(get_count)의 기대값 v[4] 일치 여부를 검사함 */
    CHECK_EQ(r.max_uses, v[5]);
    CHECK_EQ(r.weight, v[6]);
    CHECK(abs(r.benefit_bp - v[7]) <= 1); /* abs(r.benefit_bp - v[7]) <= 1 조건이 참인지 검사함 */
    CHECK(r.benefit_bp > 0);
    CoreWanderingMerchantView *m = &w->expansion->wandering;
    m->state = CORE_MERCHANT_TRADING; /* m의 상태(state): 코어 상인 trading(CORE_MERCHANT_TRADING) 저장 */
    m->rank = r.rank;
    m->visit_id = id;
    m->expires_tick = 432; /* m의 expires 틱(expires_tick): 432 저장 */
    m->offer_count = (int[]){0, 3, 4, 5, 5, 6}[r.rank];
    m->recipe_ids[0] = id;
    m->remaining[0] = r.max_uses; /* m->remaining[0]: r의 최댓값 uses(max_uses) 저장 */
    int target_mana = (int[]){0, 1, 1, 2, 2, 3}[r.rank], mana = r.get_resource == CORE_RES_MANA,
        next_mana = 1, next_general = 14;
    for (int slot = 1; slot < m->offer_count; slot++) { /* int slot = 1부터 slot < m->offer_count 동안 반복함 */
        int chosen = 0;
        CoreBarterRecipe extra;
        do { /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
            chosen = mana < target_mana ? next_mana++ : next_general++;
        } while (chosen == id);
        core_expansion_barter_recipe(chosen, &extra); /* 물물교환 recipe 처리에 core_expansion_barter_recipe 함수를 이용함 */
        m->recipe_ids[slot] = chosen;
        m->remaining[slot] = extra.max_uses;
        mana += extra.get_resource == CORE_RES_MANA; /* 마정석(mana): extra.get_resource == CORE_RES_MANA 더함 */
    }
    w->rank = r.rank;
    w->bank.amount[r.pay_resource] = r.pay_count - 1; /* w->bank.amount[r.pay_resource]: r.pay_count - 1 저장 */
    w->expansion->fractional[r.pay_resource] = 999;
    w->bank.amount[r.get_resource] = 0;
    w->expansion->fractional[r.get_resource] = 0; /* w->expansion->fractional[r.get_resource]: 0 저장 */
    int32_t reason = 0;
    uint64_t a = 0, b = 0;
    core_state_hash(w, &a); /* 현재 월드의 의미 상태 해시를 계산함 */
    CHECK_EQ(core_expansion_merchant_trade(w, id, id, 1, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_NO_GOODS);
    core_state_hash(w, &b); /* 현재 월드의 의미 상태 해시를 계산함 */
    CHECK_EQ(a, b);
    w->bank.amount[r.pay_resource] = r.pay_count;
    w->expansion->fractional[r.pay_resource] = 0; /* w->expansion->fractional[r.pay_resource]: 0 저장 */
    int before = expansion_bank_have(w, r.pay_resource);
    CHECK_EQ(core_expansion_merchant_trade(w, id, id, 1, &reason), CORE_OK);
    CHECK_EQ(expansion_bank_have(w, r.pay_resource), before - r.pay_count * 1000); /* expansion_bank_have(w, r.pay_resource)의 기대값 before - r.pay_count * 1000 일치 여부를 검사함 */
    CHECK_EQ(expansion_bank_have(w, r.get_resource), r.get_count * 1000);
    CHECK_EQ(m->remaining[0], r.max_uses - 1);
    core_state_hash(w, &a); /* 현재 월드의 의미 상태 해시를 계산함 */
    CHECK_EQ(core_expansion_merchant_trade(w, id, id, 1, &reason), CORE_IGNORED);
    core_state_hash(w, &b);
    CHECK_EQ(a, b); /* a의 기대값 건물(b) 일치 여부를 검사함 */
    fx_content_current_roundtrip(w);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

static inline void fx_content_animal124(int kind) { /* fx_content_animal124 함수의 처리 범위를 정의함 */
    CoreAnimalInfo a; /* 동물종 정보(a) 저장 공간을 선언함 */
    CHECK_EQ(core_expansion_animal_info(kind, &a), CORE_OK);
    int actual[14] = {a.hp,          a.attack,         a.food,         a.leather,     a.biomass,
                      a.speed_milli, a.swim_milli,     a.behavior,     a.width_milli, a.height_milli, /* int actual[14]의 초기값·계산식을 이어 구성함 */
                      a.livestock,   a.attack_minutes, a.attack_range, a.mana_drop};
    for (int i = 0; i < 14; i++)
        CHECK_EQ(actual[i], EXPECTED_ANIMALS[kind][i]); /* actual[i]의 기대값 EXPECTED_ANIMALS[kind][i] 일치 여부를 검사함 */
    CHECK(a.name[0]);
    int expected = a.livestock ? 2 : kind >= 24 && kind <= 29 ? 1 : 0;
    CHECK_EQ(core_expansion_animal_class(kind), expected); /* core_expansion_animal_class(kind)의 기대값 기대값(expected) 일치 여부를 검사함 */
    if (a.livestock) {
        CoreLivestockInfo ranch, pasture;
        CHECK_EQ(core_expansion_livestock_info(kind, CORE_BLD_RANCH, &ranch), CORE_OK); /* core_expansion_livestock_info(kind, CORE_BLD_RANCH, &r…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(core_expansion_livestock_info(kind, CORE_BLD_PASTURE, &pasture), CORE_OK);
        CHECK(ranch.allowed || pasture.allowed);
        CHECK(ranch.price > 0); /* ranch.price > 0 조건이 참인지 검사함 */
        CHECK(ranch.mature_days < ranch.life_days);
    }
    World *w = fx_content_content_world(42); /* 월드(w): 초기값으로 fx_content_content_world 반환값 이용 */
    CHECK(w);
    int p = grid_index(&w->grid, 10, 10);
    w->expansion->tiles[p].water_id = 1; /* w->expansion->tiles[p].water_id: 1 저장 */
    w->grid.terrain[p] = CORE_TERRAIN_WATER;
    w->expansion->water_cold[0] = 0;
    CHECK_EQ(expansion_animal_habitat(w, kind, 10, 10), /* expansion_animal_habitat(w, kind, 10, 10 조건이 참인지 검사함 */
             !a.livestock && a.swim_milli > 0 && kind != 6 && kind != 21);
    w->expansion->water_cold[0] = 1;
    CHECK_EQ(expansion_animal_habitat(w, kind, 10, 10), /* expansion_animal_habitat(w, kind, 10, 10 조건이 참인지 검사함 */
             !a.livestock && a.swim_milli > 0 && kind != 13 && kind != 18 && kind != 31 && kind != 36);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
#endif
