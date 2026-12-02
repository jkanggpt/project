/* expansion_animals.c — 실제 야생 개체와 먹이·번식·수용량을 갖는 가축 */
#include "expansion.h"
#include "placement.h"
#include "population.h" /* population.h의 선언을 이용함 */
#include <string.h>

static const int MATURE[7] = {24, 12, 16, 8, 14, 18, 10}, PERIOD[7] = {24, 12, 16, 8, 16, 20, 12},
                 BABIES[7] = {1, 2, 1, 2, 1, 1, 2}; /* BABIES[7]: 배열·구조체 초기 항목을 지정함 */
static const int LIFE[7] = {72, 30, 48, 28, 45, 55, 32};
static const int KINDS[7] = {7, 9, 8, 10, 32, 33, 34}, FEED[7] = {600, 450, 350, 150, 300, 420, 210};
static const int OUTPUT[7] = {1000, 0, 450, 350, 500, 200, 250}, MEAT[7] = {30, 18, 12, 2, 14, 18, 7}; /* OUTPUT[7]: 배열·구조체 초기 항목을 지정함 */
static const int LEATHER[7] = {6, 3, 3, 0, 3, 5, 1}, PRICE[7] = {35, 14, 18, 5, 20, 27, 9};
static const int ALLOWED[2][7] = {{0, 1, 1, 1, 0, 0, 1}, {1, 0, 1, 0, 1, 1, 1}};
CORE_API int32_t core_expansion_livestock_capacity(int32_t type) { /* 가축 용량 관련 처리를 수행함 */
    return type==CORE_BLD_RANCH?6:type==CORE_BLD_PASTURE?16:type==CORE_BLD_BREEDING_CENTER?14:0;
}
static int allowed(int type,int k) {return type==CORE_BLD_BREEDING_CENTER?1:type==CORE_BLD_RANCH?ALLOWED[0][k]:type==CORE_BLD_PASTURE?ALLOWED[1][k]:0;} /* allowed: type==CORE_BLD_BREEDING_CENTER?1:type==CORE_BLD_RANCH?ALLOWED[0][k]:type=… 반환 */
int expansion_livestock_slot(int kind) { /* 가축 슬롯 관련 처리를 수행함 */
    for (int i = 0; i < CORE_EXP_LIVESTOCK; i++)
        if (KINDS[i] == kind) /* KINDS[i] == kind 조건에 따라 분기함 */
            return i;
    return -1; /* -1 반환 */
}
static int livestock(int kind) { return expansion_livestock_slot(kind); } /* livestock: expansion_livestock_slot 반환값 반환 */
/* 실제 소비와 자원 경고가 같은 연령·초지·겨울 계산을 사용합니다. */
int expansion_animal_feed(const World *w, const CoreAnimalView *a, const Building *b) { /* 동물 사료 관련 처리를 수행함 */
    int k = livestock(a->kind);
    const ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    if (k < 0 || !e || !b || b->state != CORE_BSTATE_ACTIVE)
        return 0;
    int feed = FEED[k] / (a->age < MATURE[k] ? 2 : 1), grass = 0; /* 사료(feed): 초기값으로 FEED[k] / (a->age < MATURE[k] ? 2 : 1), grass = 0 이용 */
    if (b->type == CORE_BLD_PASTURE && (k == 0 || k == 2 || k >= 4) && exp_season(w) != 3) {
        for (int y = b->y - 3; y < b->y + b->h + 3; y++)
            for (int x = b->x - 3; x < b->x + b->w + 3; x++) /* int x = b->x - 3부터 x < b->x + b->w + 3 동안 반복함 */
                if (grid_in_bounds(&w->grid, x, y) && expansion_center_distance(b, x, y) <= 3 &&
                    e->tiles[grid_index(&w->grid, x, y)].biome == CORE_BIOME_GRASS)
                    grass++; /* grass를 1 증가시킴 */
        if (grass >= 12)
            feed = k == 6 ? (feed * 850 + 999) / 1000 : (feed + 1) / 2; /* 사료(feed): k == 6 ? (feed * 850 + 999) / 1000 : (feed + 1) / 2 저장 */
    }
    return b->type==CORE_BLD_BREEDING_CENTER?(feed*1200+999)/1000:feed; /* b->type==CORE_BLD_BREEDING_CENTER?(feed*1200+999)/1000:feed 반환 */
}
CORE_API int32_t core_expansion_livestock_info(int32_t kind, int32_t type, CoreLivestockInfo *out) { /* 가축 정보 관련 처리를 수행함 */
    if (!out) /* 출력값(out) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    int k = livestock(kind);
    if (k < 0 || !core_expansion_livestock_capacity(type)) /* k < 0 || !core_expansion_livestock_capacity(type) 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    *out = (CoreLivestockInfo){kind,
                               k, /* *out의 초기값·계산식을 이어 구성함 */
                               MATURE[k],
                               LIFE[k],
                               FEED[k], /* *out의 초기값·계산식을 이어 구성함 */
                               k == 5 ? CORE_RES_LEATHER : CORE_RES_FOOD,
                               OUTPUT[k],
                               PERIOD[k], /* *out의 초기값·계산식을 이어 구성함 */
                               BABIES[k],
                               MEAT[k],
                               LEATHER[k], /* *out의 초기값·계산식을 이어 구성함 */
                               PRICE[k],
                               allowed(type,k)};
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_hit_animal(CoreWorld *w, int32_t id, int32_t damage, int32_t source_kind, /* 동물 처리를 타격함 */
                                           int32_t source_id) { /* core_expansion_hit_animal 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || source_kind < 1 || source_kind > 2 || damage < 1 || damage > 10000) /* !w->expansion || source_kind < 1 || source_kind > 2 || damage < 1 || damage > 10000 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    if (source_kind == 1 ? !entity_find_building(w, source_id) : !entity_find_villager(w, source_id))
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    for (int i = 0; i < w->expansion->animal_count; i++) {
        CoreAnimalView *a = &w->expansion->animals[i];
        if (a->id != id || !a->alive) /* a->id != id || !a->alive 조건에 따라 분기함 */
            continue;
        if (a->owner)
            return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
        if (damage > 0) {
            a->attacker_kind = source_kind;
            a->attacker_id = source_id; /* a의 attacker 식별자(attacker_id): 원본 식별자(source_id) 저장 */
            a->retaliation_until = w->clock.tick + 144;
            a->retaliate_id = source_kind == 2 ? source_id : 0;
            a->threat_until_tick = w->clock.tick + 144; /* a의 위협 until 틱(threat_until_tick): w->clock.tick + 144 저장 */
        }
        int result = core_expansion_damage_animal(w, id, damage);
        if (result == CORE_OK && !a->alive && source_kind == 2) { /* result == CORE_OK && !a->alive && source_kind == 2 조건에 따라 분기함 */
            const Villager *hunter = entity_find_villager(w, source_id);
            if (hunter && hunter->workplace &&
                (hunter->workplace->type == CORE_BLD_HUNTER_CAMP || /* if의 조건식에 (hunter->workplace->type == CORE_BLD_HUNTER_CAMP || 항목을 결합함 */
                 hunter->workplace->type == CORE_BLD_HUNTING_LODGE) &&
                core_expansion_outfit(w, hunter->id) > 0) {
                achievement_note(w, ACH_TOTAL_HUNTS); /* 업적 note 처리에 achievement_note 함수를 이용함 */
                achievement_refresh(w); /* 업적 처리를 갱신함 (achievement_refresh) */
            }
        }
        return result; /* 결과(result) 반환 */
    }
    return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
}
static CoreAnimalView *new_animal(World *w, int kind, int owner, int age) { /* 동물 처리를 생성함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    CoreAnimalView *a = NULL;
    int i;
    for (i = 0; i < e->animal_count; i++) /* i = 0부터 i < e->animal_count 동안 반복함 */
        if (!e->animals[i].alive) {
            a = &e->animals[i];
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    if (!a) {
        if (e->animal_count >= CORE_EXP_MAX_ANIMALS) /* e->animal_count >= CORE_EXP_MAX_ANIMALS 조건에 따라 분기함 */
            return NULL;
        a = &e->animals[e->animal_count++]; /* 동물(a): &e->animals[e->animal_count++] 저장 */
    }
    memset(a, 0, sizeof(*a));
    a->id = e->next_animal_id++; /* a의 식별자(id): e->next_animal_id++ 저장 */
    a->kind = kind;
    a->owner = owner;
    a->age = age; /* a의 age: age 저장 */
    a->alive = 1;
    a->hp = EXP_ANIMALS[kind].hp;
    a->breed_day = exp_day(w) + (livestock(kind) >= 0 ? PERIOD[livestock(kind)] : 24); /* a의 breed 일(breed_day): 현재 일자 저장 */
    return a;
}
static int occupancy(const ExpansionState *e, int owner) { /* occupancy 함수의 처리 범위를 정의함 */
    int i, count = 0;
    for (i = 0; i < e->animal_count; i++)
        if (e->animals[i].alive && e->animals[i].owner == owner) /* e->animals[i].alive && e->animals[i].owner == owner 조건에 따라 분기함 */
            count++;
    return count; /* 개수(count) 반환 */
}
static int daily_output(const CoreAnimalView *a,const Building *b,int k,int labor,int fed) { /* 출력 처리를 하루 처리를 수행함 */
    if(a->age<MATURE[k])return 0; /* a->age<MATURE[k] 조건에 따라 분기함 */
    int age=exp_clamp((a->age-MATURE[k])*1000/(LIFE[k]-MATURE[k]),0,1000);
    int64_t out=(int64_t)OUTPUT[k]*(1000+age*3/4)*labor*fed/1000000000LL;
    if(b->type==CORE_BLD_BREEDING_CENTER)out=out*2100/1000; /* b->type==CORE_BLD_BREEDING_CENTER 조건에 따라 분기함 */
    return out>INT32_MAX?INT32_MAX:(int)out;
}
static int animal_bank(World *w,CoreAnimalView *a,int resource,int amount,int category) { /* 동물 자원창고 관련 처리를 수행함 */
    Building *b=entity_find_building(w,a->owner);
    int actual=expansion_bank_add_from_building(w,b,resource,amount,category);
    if(!a->production.day_serial)expansion_record_roll(&a->production,exp_day(w)); /* !a->production.day_serial 조건에 따라 분기함 */
    int day=w->expansion->production_day_override?w->expansion->production_day_override:exp_day(w);
    expansion_record_add(&a->production,day,resource,actual);a->production_owner=a->owner;return actual; /* 기록 처리를 추가함 (expansion_record_add) */
}
CORE_API int32_t core_expansion_livestock_prediction(const CoreWorld *w,int32_t id,int32_t *res,int32_t *out,int32_t *feed) { /* 가축 prediction 관련 처리를 수행함 */
    if(!w || !res || !out || !feed)return CORE_ERR_NULL_ARG; /* !w || !res || !out || !feed이면 CORE_ERR_NULL_ARG 오류를 반환함 */
    for(int i=0;i<w->expansion->animal_count;i++) {
        const CoreAnimalView *a=&w->expansion->animals[i];if(a->id!=id || !a->alive)continue;
        const Building *b=entity_find_building(w,a->owner);int k=livestock(a->kind); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
        if(!b || k<0)return CORE_ERR_REJECTED;
        *res=k==5?CORE_RES_LEATHER:CORE_RES_FOOD;*feed=expansion_animal_feed(w,a,b);
        int fed=a->starve_days?0:1000;*out=daily_output(a,b,k,expansion_labor_milli(w,b),fed);return CORE_OK; /* fed: 초기값으로 a->starve_days?0:1000;*out=daily_output(a,b,k,expansion_labor_milli(w,b),… 이용 */
    }
    return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
}
static void slaughter(World *w, CoreAnimalView *a) { /* slaughter 함수의 처리 범위를 정의함 */
    int k = livestock(a->kind); /* k: 초기값으로 livestock 반환값 이용 */
    if (k < 0)
        return;
    a->alive = 0; /* a의 생존여부(alive): 0 저장 */
    (void)animal_bank(
        w, a, CORE_RES_FOOD,
        MEAT[k] * 1000 * (1000 + exp_clamp((a->age - MATURE[k]) * 1000 / (LIFE[k] - MATURE[k]), 0, 1000)) / /* animal_bank 호출의 후속 인자를 지정함: MEAT[k] * 1000 * (1000 + exp_clamp((a->age - MATURE[k]) * 1000 / (LIF… */
            1000,
        CORE_LEDGER_PRODUCTION);
    (void)animal_bank(w, a, CORE_RES_LEATHER, LEATHER[k] * 1000, CORE_LEDGER_PRODUCTION); /* 동물 자원창고 처리에 animal_bank 함수를 이용함 */
}
void expansion_animal_daily(World *w) { /* 동물 처리를 하루 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int initial = e->animal_count;
    uint16_t fed[CORE_EXP_MAX_ANIMALS] = {0};
    for (int j = 0; j < w->building_count; j++) /* int j = 0부터 j < w->building_count 동안 반복함 */
        w->buildings[j]->feed_milli = 0;
    /* 사료는 전날 잔고로 지불하고, 그 다음 나이를 증가시킵니다. */
    for (int i = 0; i < initial; i++) {
        CoreAnimalView *a = &e->animals[i];
        if (!a->alive) /* a의 생존여부(alive) 값이 비어 있는지 확인함 */
            continue;
        if (!a->owner) {
            a->age++; /* a의 age를 1 증가시킴 */
            continue;
        }
        Building *b = entity_find_building(w, a->owner); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
        int k = livestock(a->kind);
        if (!b || b->state != CORE_BSTATE_ACTIVE || k < 0) {
            a->alive = 0; /* a의 생존여부(alive): 0 저장 */
            continue;
        }
        int feed = expansion_animal_feed(w, a, b); /* 사료(feed): 초기값으로 동물의 일일 사료 요구량 이용 */
        int paid = exp_clamp(expansion_bank_have(w, CORE_RES_FOOD), 0, feed);
        (void)animal_bank(w, a, CORE_RES_FOOD, -paid, CORE_LEDGER_CONSUMPTION);
        b->feed_milli += paid; /* b의 사료 천분단위(feed_milli): paid 더함 */
        fed[i] = (uint16_t)(paid * 1000 / feed);
        a->age++;
        if (paid < feed) { /* paid < feed 조건에 따라 분기함 */
            if (++a->starve_days >= 2)
                a->hp -= 5;
            if (a->hp <= 0) { /* a->hp <= 0 조건에 따라 분기함 */
                a->hp = 0;
                a->alive = 0; /* a의 생존여부(alive): 0 저장 */
            }
        } else
            a->starve_days = 0; /* a의 starve 일수(starve_days): 0 저장 */
    }
    for (int i = 0; i < initial; i++) {
        CoreAnimalView *a = &e->animals[i]; /* 동물(a): 초기값으로 &e->animals[i] 이용 */
        if (!a->alive || !a->owner)
            continue;
        Building *b = entity_find_building(w, a->owner); /* 건물(b): 초기값으로 식별자로 찾은 건물 이용 */
        int k = livestock(a->kind), factor = expansion_labor_milli(w, b);
        if (k < 0)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (a->age >= MATURE[k]) {
            int out=daily_output(a,b,k,factor,fed[i]);
            (void)animal_bank(w,a,k==5?CORE_RES_LEATHER:CORE_RES_FOOD,out,CORE_LEDGER_PRODUCTION); /* 동물 자원창고 처리에 animal_bank 함수를 이용함 */
        }
        if (a->age >= LIFE[k])
            slaughter(w, a); /* slaughter 함수를 호출함 */
    }
    for (int j = 0; j < w->building_count; j++) {
        Building *b = w->buildings[j]; /* 건물(b): 초기값으로 w->buildings[j] 이용 */
        if (b->state != CORE_BSTATE_ACTIVE || !core_expansion_livestock_capacity(b->type))
            continue;
        int factor = expansion_labor_milli(w, b), cap = core_expansion_livestock_capacity(b->type); /* factor: 초기값으로 expansion_labor_milli 반환값 이용 */
        for (int k = 0; k < CORE_EXP_LIVESTOCK; k++) {
            if (!allowed(b->type,k))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int adults = 0, full = 1;
            for (int i = 0; i < initial; i++)
                if (e->animals[i].alive && e->animals[i].owner == b->id && e->animals[i].kind == KINDS[k]) { /* e->animals[i].alive && e->animals[i].owner == b->id && e->animals[i].kind == KINDS[k] 조건에 따라 분기함 */
                    adults += e->animals[i].age >= MATURE[k];
                    full &= fed[i] == 1000; /* 전체(full): fed[i] == 1000 공통 비트를 남김 */
                }
            if (adults < 2 || !full || !factor)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            b->breeding_progress[k] =
                exp_clamp(b->breeding_progress[k] + exp_clamp(expansion_sqrt_milli(factor), 0, 2500) * (b->type==CORE_BLD_BREEDING_CENTER?1900:1000) / 1000, 0,
                          PERIOD[k] * 1000); /* exp_clamp 호출의 후속 인자를 지정함: PERIOD[k] * 1000) */
            if (b->breeding_progress[k] < PERIOD[k] * 1000 || cap - occupancy(e, b->id) < BABIES[k])
                continue;
            int free = CORE_EXP_MAX_ANIMALS - e->animal_count; /* 여유량(free): 초기값으로 CORE_EXP_MAX_ANIMALS - e->animal_count 이용 */
            for (int i = 0; i < e->animal_count; i++)
                free += !e->animals[i].alive;
            if (free < BABIES[k]) /* free < BABIES[k] 조건에 따라 분기함 */
                continue;
            for (int n = 0; n < BABIES[k]; n++) {
                CoreAnimalView *baby = new_animal(w, KINDS[k], b->id, 0); /* 동물(baby): 초기값으로 new_animal 반환값 이용 */
                baby->x_milli = (b->x + b->w / 2) * 1000 + 500;
                baby->y_milli = (b->y + b->h / 2) * 1000 + 500; /* baby의 세로좌표천분값(y_milli): (b->y + b->h / 2) * 1000 + 500 저장 */
            }
            b->breeding_progress[k] -= PERIOD[k] * 1000; /* b->breeding_progress[k]: PERIOD[k] * 1000 뺌 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
CORE_API int32_t core_expansion_damage_animal(CoreWorld *w, int32_t animal_id, int32_t damage) { /* 동물 처리를 피해를 적용함 */
    int i;
    if (!w) /* 월드(w) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || damage < 1 || damage > 10000)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    for (i = 0; i < w->expansion->animal_count; i++) {
        CoreAnimalView *a = &w->expansion->animals[i];
        if (a->id != animal_id || !a->alive) /* a->id != animal_id || !a->alive 조건에 따라 분기함 */
            continue;
        a->hp = exp_clamp(a->hp - damage, 0, EXP_ANIMALS[a->kind].hp);
        if (!a->hp) { /* a의 체력(hp) 값이 비어 있는지 확인함 */
            a->alive = 0;
            a->attack_remaining_milli = 0;
            if (!a->owner) { /* a의 owner 값이 비어 있는지 확인함 */
                int amounts[CORE_RES_COUNT] = {0};
                amounts[CORE_RES_FOOD] = EXP_ANIMALS[a->kind].food;
                amounts[CORE_RES_LEATHER] = EXP_ANIMALS[a->kind].leather; /* amounts[CORE_RES_LEATHER]: EXP_ANIMALS[a->kind].leather 저장 */
                amounts[CORE_RES_MANA] = EXP_ANIMALS[a->kind].mana_drop;
                battle_loot(w, CORE_LOOT_WILD, a->id, 0, a->x_milli, a->y_milli, amounts,
                             CORE_LEDGER_PRODUCTION, 0); /* CORE_LEDGER_PRODUCTION, 0) 열거 항목을 정의함 */
                if (expansion_is_phantom(a->kind)) {
                    static const int lo[6] = {35, 24, 35, 45, 50, 30}, hi[6] = {55, 40, 55, 65, 70, 50};
                    int *timers = /* static const int lo[6]의 초기값·계산식을 이어 구성함 */
                        a->phantom_slot ? w->expansion->phantom_second_day : w->expansion->phantom_next_day;
                    timers[a->kind - 24] =
                        exp_day(w) + rng_range(&w->rng, lo[a->kind - 24], hi[a->kind - 24]); /* 현재 틱에서 1부터 시작하는 일자를 계산함 */
                }
            }
            expansion_ecology_recount(w); /* 생태 recount 처리에 expansion_ecology_recount 함수를 이용함 */
        }
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
}
static void animal_impact(World *w, CoreAnimalView *a) { /* 동물 impact 관련 처리를 수행함 */
    a->attack_remaining_milli = 0; /* a의 공격력 남은량 천분단위(attack_remaining_milli): 0 저장 */
    if (a->target_id < 0) {
        Building *b = entity_find_building(w, -a->target_id);
        if (!a->alive || !b || b->state != CORE_BSTATE_ACTIVE || a->attacker_kind != 1 || /* !a->alive || !b || b->state != CORE_BSTATE_ACTIVE || a->attacker_kind != 1 || 조건으로 완공·가동 상태를 구분함 */
            a->attacker_id != b->id || a->retaliation_until < w->clock.tick)
            return;
        int x = a->x_milli / 1000, y = a->y_milli / 1000; /* 가로좌표(x): 초기값으로 a->x_milli / 1000, y = a->y_milli / 1000 이용 */
        int distance = (x < b->x           ? b->x - x
                        : x >= b->x + b->w ? x - b->x - b->w + 1
                                           : 0) + /* int distance의 초기값·계산식을 이어 구성함 */
                       (y < b->y           ? b->y - y
                        : y >= b->y + b->h ? y - b->y - b->h + 1
                                           : 0); /* int distance의 초기값·계산식을 이어 구성함 */
        if (distance <= EXP_ANIMALS[a->kind].attack_range) {
            b->damage_kind = 2;
            b->damage_source = a->id; /* b의 피해량 원본(damage_source): a의 식별자(id) 저장 */
            b->damage_tick = w->clock.tick;
            placement_damage(w, b, EXP_ANIMALS[a->kind].attack); /* 배치 처리를 피해를 적용함 (placement_damage) */
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    Villager *v = entity_find_villager(w, a->target_id);
    if (!a->alive || !v || v->inside_building || v->incoming || v->state == CORE_VS_LEAVING || /* !a->alive || !v || v->inside_building || v->incoming || v->state == CORE_VS_L… 조건으로 합류 대기·이탈 여부를 구분함 */
        exp_dist(a->x_milli / 1000, a->y_milli / 1000, v->current_x_milli / 1000, v->current_y_milli / 1000) >
            EXP_ANIMALS[a->kind].attack_range)
        return; /* 현재 함수 처리를 끝냄 */
    a->threat_until_tick = w->clock.tick + 144;
    int damage = EXP_ANIMALS[a->kind].attack;
    damage = expansion_defend_damage(v, damage); /* 피해량(damage): expansion_defend_damage 반환값 저장 */
    v->damage_kind = 2;
    v->damage_source = a->id;
    v->health -= damage; /* v의 건강도(health): 피해량(damage) 뺌 */
    expansion_hurt(w, v, damage, 0);
    v->needs.safety = exp_clamp(v->needs.safety - 10, 0, 100);
    if (v->health <= 0) /* v->health <= 0 조건에 따라 분기함 */
        population_kill(w, v, CORE_DEATH_WILDLIFE);
}
CORE_API int32_t core_expansion_advance_animal_attacks(CoreWorld *w, int32_t elapsed_milli) { /* 진행 동물 attacks 관련 처리를 수행함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || elapsed_milli < 0 || elapsed_milli > 10000) /* !w->expansion || elapsed_milli < 0 || elapsed_milli > 10000 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    for (int i = 0; i < w->expansion->animal_count; i++) {
        CoreAnimalView *a = &w->expansion->animals[i]; /* 동물(a): 초기값으로 &w->expansion->animals[i] 이용 */
        if (a->attack_remaining_milli <= 0)
            continue;
        a->attack_remaining_milli -= elapsed_milli; /* a의 공격력 남은량 천분단위(attack_remaining_milli): 경과량 천분단위(elapsed_milli) 뺌 */
        if (a->attack_remaining_milli <= 0)
            animal_impact(w, a); /* 동물 impact 처리에 animal_impact 함수를 이용함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
void expansion_animals_tick(World *w) { /* 동물목록 처리를 틱 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    for (int i = 0; i < e->animal_count; i++) {
        CoreAnimalView *a = &e->animals[i];
        const CoreAnimalInfo *info = &EXP_ANIMALS[a->kind]; /* 동물종 정보(info): 초기값으로 &EXP_ANIMALS[a->kind] 이용 */
        int x = a->x_milli / 1000, y = a->y_milli / 1000, nearest = -1, distance = 13;
        int active = 0, aggressive;
        /* 새 반격 두 종은10분 격자의 나머지를 이월해28분의 장기 평균을 지킵니다. */
        int precise_counter = a->kind == 30 || a->kind == 37;
        if (!a->alive || a->owner)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int land = grid_index(&w->grid, x, y);
        if (!e->tiles[land].water_id)
            a->last_land_biome = e->tiles[land].biome; /* a의 마지막값 땅 바이옴(last_land_biome): e->tiles[land].biome 저장 */
        if (a->retaliation_until < w->clock.tick) {
            a->attacker_kind = 0;
            a->attacker_id = 0; /* a의 attacker 식별자(attacker_id): 0 저장 */
            a->retaliate_id = 0;
        }
        aggressive = info->behavior == 2 || a->retaliate_id; /* aggressive: info->behavior == 2 || a->retaliate_id 저장 */
        a->attack_cooldown_milli =
            exp_clamp(a->attack_cooldown_milli - (a->attack_cooldown_milli > 0 ? 10000 : 0),
                      precise_counter ? -9999 : 0, 60000); /* exp_clamp 호출의 후속 인자를 지정함: precise_counter ? -9999 : 0, 60000) */
        /* 순수 코어 호출자는 세부 시간을 보고하지 않으므로 다음 틱에서 미처리 타격을 마칩니다. */
        if (a->attack_remaining_milli > 0 && a->attack_tick < w->clock.tick)
            animal_impact(w, a);
        if (a->attacker_kind == 1 && info->attack) { /* a->attacker_kind == 1 && info->attack 조건에 따라 분기함 */
            Building *b = entity_find_building(w, a->attacker_id);
            if (!b || b->state != CORE_BSTATE_ACTIVE) {
                a->attacker_kind = 0; /* a의 attacker 종류(attacker_kind): 0 저장 */
                a->attacker_id = 0;
                if (a->attack_cooldown_milli < 0)
                    a->attack_cooldown_milli = 0; /* a의 공격력 재사용대기 천분단위(attack_cooldown_milli): 0 저장 */
                continue;
            }
            int building_distance = (x < b->x           ? b->x - x /* 건물 거리(building_distance): 초기값으로 (x < b->x ? b->x - x 이용 */
                                     : x >= b->x + b->w ? x - b->x - b->w + 1
                                                        : 0) +
                                    (y < b->y           ? b->y - y /* int building_distance의 초기값·계산식을 이어 구성함 */
                                     : y >= b->y + b->h ? y - b->y - b->h + 1
                                                        : 0);
            if (building_distance <= info->attack_range && a->attack_cooldown_milli <= 0 && /* building_distance <= info->attack_range && a->attack_cooldown_milli <= 0 && 조건에 따라 분기함 */
                !a->attack_remaining_milli) {
                a->target_id = -b->id;
                a->attack_tick = w->clock.tick; /* a의 공격력 틱(attack_tick): w->clock.tick 저장 */
                a->attack_remaining_milli = 2400;
                a->attack_cooldown_milli =
                    info->attack_minutes * 1000 + (precise_counter ? a->attack_cooldown_milli : 0); /* a->attack_cooldown_milli의 초기값·계산식을 이어 구성함 */
            } else if (building_distance > info->attack_range) {
                int xx = x + (b->door_x > x ? 1 : b->door_x < x ? -1 : 0), yy = y;
                if (xx == x) /* xx == x 조건에 따라 분기함 */
                    yy += b->door_y > y ? 1 : b->door_y < y ? -1 : 0;
                if (grid_in_bounds(&w->grid, xx, yy) && !w->grid.block[grid_index(&w->grid, xx, yy)] &&
                    w->grid.cost[grid_index(&w->grid, xx, yy)]) { /* if의 조건식에 w->grid.cost[grid_index(&w->grid, xx, yy)]) { 항목을 결합함 */
                    a->x_milli = xx * 1000 + 500;
                    a->y_milli = yy * 1000 + 500; /* a의 세로좌표천분값(y_milli): yy * 1000 + 500 저장 */
                }
            }
            if (a->attack_cooldown_milli < 0) /* a->attack_cooldown_milli < 0 조건에 따라 분기함 */
                a->attack_cooldown_milli = 0;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        for (int j = 0; j < w->villager_count; j++) {
            Villager *v = w->villagers[j]; /* 주민(v): 초기값으로 w->villagers[j] 이용 */
            int d = exp_dist(x, y, v->current_x_milli / 1000, v->current_y_milli / 1000);
            active |= d <= 12;
            if (v->inside_building || v->incoming || v->state == CORE_VS_LEAVING) /* v->inside_building || v->incoming || v->state == CORE_VS_LEAVING 조건으로 합류 대기·이탈 여부를 구분함 */
                continue;
            if (a->retaliate_id && v->id != a->retaliate_id)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            if (d < distance) {
                distance = d;
                nearest = j; /* 최근접대상(nearest): j 저장 */
            }
        }
        if (precise_counter && a->retaliate_id && nearest >= 0 && distance <= info->attack_range && /* precise_counter && a->retaliate_id && nearest >= 0 && distance <= info->attack_range && 조건에 따라 분기함 */
            a->attack_cooldown_milli <= 0 && !a->attack_remaining_milli) {
            a->attack_cooldown_milli += info->attack_minutes * 1000;
            a->attack_tick = w->clock.tick; /* a의 공격력 틱(attack_tick): w->clock.tick 저장 */
            a->target_id = w->villagers[nearest]->id;
            a->attack_remaining_milli = 2400; /* a의 공격력 남은량 천분단위(attack_remaining_milli): 2400 저장 */
        }
        /* 사정거리 밖에서 놓친 공격을 모아 두었다가 연사하지 않습니다. */
        if (a->attack_cooldown_milli < 0)
            a->attack_cooldown_milli = 0;
        if (!active && w->clock.tick % 144) /* !active && w->clock.tick % 144 조건에 따라 분기함 */
            continue;
        int p = grid_index(&w->grid, x, y), water = e->tiles[p].water_id && !w->grid.road[p];
        int cost = w->grid.cost[p] == CORE_COST_GATE ? 67 : w->grid.cost[p]; /* 비용(cost): 초기값으로 w->grid.cost[p] == CORE_COST_GATE ? 67 : w->grid.cost[p] 이용 */
        int speed = info->speed_milli;
        if (water)
            speed = speed * info->swim_milli / 1000; /* 속도(speed): speed * info->swim_milli / 1000 저장 */
        else
            speed = speed * 100 / (cost && cost < 253 ? cost : 100);
        a->move_acc += speed; /* a의 move_acc: 속도(speed) 더함 */
        if (a->move_acc < 3000)
            continue;
        a->move_acc -= 3000; /* a의 move_acc: 3000 뺌 */
        int dx = rng_range(&w->rng, -1, 1), dy = rng_range(&w->rng, -1, 1);
        if (nearest >= 0 && distance <= (aggressive ? 6 : 3)) {
            Villager *v = w->villagers[nearest]; /* 주민(v): 초기값으로 w->villagers[nearest] 이용 */
            int vx = v->current_x_milli / 1000, vy = v->current_y_milli / 1000, sign = aggressive ? 1 : -1;
            dx = (vx > x ? 1 : vx < x ? -1 : 0) * sign;
            dy = (vy > y ? 1 : vy < y ? -1 : 0) * sign; /* 세로차이(dy): (vy > y ? 1 : vy < y ? -1 : 0) * sign 저장 */
        }
        /* 동물도 네 방향 인접 칸만 이동해 모서리 벽을 통과하지 않습니다. */
        if (dx && dy) {
            if ((a->id + w->clock.tick) & 1)
                dx = 0; /* 가로차이(dx): 0 저장 */
            else
                dy = 0; /* 세로차이(dy): 0 저장 */
        }
        int xx = x + dx, yy = y + dy;
        if (grid_in_bounds(&w->grid, xx, yy)) { /* 대상 칸이 지도 경계 안에 있는지 분기함 */
            int n = grid_index(&w->grid, xx, yy), region = e->region_map[n];
            CoreHabitatView *r = &e->regions[region];
            int swimming = w->grid.terrain[n] == CORE_TERRAIN_WATER && !w->grid.road[n]; /* swimming: 초기값으로 w->grid.terrain[n] == CORE_TERRAIN_WATER && !w->grid.road[n] 이용 */
            int capacity = region == a->region ||
                           (r->count < r->count_cap && r->biomass + info->biomass <= r->capacity &&
                            (info->behavior != 2 || expansion_is_phantom(a->kind) || /* CoreHabitatView *r의 초기값·계산식을 이어 구성함 */
                             r->aggressive < exp_clamp((r->count_cap + 3) / 4, 2, 100)));
            if (!w->grid.block[n] && (w->grid.cost[n] || (swimming && info->swim_milli)) && capacity &&
                !(info->behavior == 2 && exp_day(w) <= 10 && exp_dist(xx, yy, w->keep_x, w->keep_y) < 12)) { /* if의 조건식에 !(info->behavior == 2 && exp_day(w) <= 10 && exp_dist(xx, yy, w->keep_x, w… 항목을 결합함 */
                if (region != a->region) {
                    CoreHabitatView *old = &e->regions[a->region];
                    old->count--; /* old->count--를 1 감소시킴 */
                    old->biomass -= info->biomass;
                    old->aggressive -= !expansion_is_phantom(a->kind) && info->behavior == 2;
                    r->count++; /* r의 개수(count)를 1 증가시킴 */
                    r->biomass += info->biomass;
                    r->aggressive += !expansion_is_phantom(a->kind) && info->behavior == 2;
                    a->region = region; /* a의 생태지역(region): 생태지역(region) 저장 */
                }
                x = xx;
                y = yy; /* 세로좌표(y): 비교세로좌표(yy) 저장 */
            }
        }
        a->x_milli = x * 1000 + 500; /* a의 가로좌표천분값(x_milli): x * 1000 + 500 저장 */
        a->y_milli = y * 1000 + 500;
        if (!precise_counter && aggressive && nearest >= 0 && info->attack &&
            (exp_day(w) > 10 || exp_dist(x, y, w->keep_x, w->keep_y) >= 12)) { /* if의 조건식에 (exp_day(w) > 10 || exp_dist(x, y, w->keep_x, w->keep_y) >= 12)) { 항목을 결합함 */
            Villager *v = w->villagers[nearest];
            int d = exp_dist(x, y, v->current_x_milli / 1000, v->current_y_milli / 1000);
            if (d <= 3 && !expansion_hunter_threat(w, v, a->id) && /* d <= 3 && !expansion_hunter_threat(w, v, a->id) && 조건에 따라 분기함 */
                (!v->workplace || !expansion_military(v->workplace->type)))
                v->hold_ticks = 12;
            if (d <= info->attack_range && !a->attack_cooldown_milli && !a->attack_remaining_milli) { /* d <= info->attack_range && !a->attack_cooldown_milli && !a->attack_remaining_milli 조건에 따라 분기함 */
                a->attack_cooldown_milli = info->attack_minutes * 1000;
                a->attack_tick = w->clock.tick;
                a->target_id = v->id; /* a의 목표식별자(target_id): v의 식별자(id) 저장 */
                a->attack_remaining_milli = 2400; /* a의 공격력 남은량 천분단위(attack_remaining_milli): 2400 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
CORE_API int32_t core_expansion_copy_animals(const CoreWorld *w, CoreAnimalView *out, int32_t capacity, /* 동물목록 처리를 복사함 */
                                             int32_t *count) { /* core_expansion_copy_animals 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int i, n = 0;
    if (!w || !count)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG;
    for (i = 0; i < w->expansion->animal_count; i++) /* i = 0부터 i < w->expansion->animal_count 동안 반복함 */
        if (w->expansion->animals[i].alive)
            n++;
    *count = n; /* 개수(count): n 저장 */
    if (capacity < n)
        return CORE_ERR_BUFFER_TOO_SMALL;
    if (n && !out) /* n && !out 조건에 따라 분기함 */
        return CORE_ERR_NULL_ARG;
    n = 0;
    for (i = 0; i < w->expansion->animal_count; i++) /* i = 0부터 i < w->expansion->animal_count 동안 반복함 */
        if (w->expansion->animals[i].alive)
            out[n++] = w->expansion->animals[i];
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_buy_animal(CoreWorld *w, int32_t id, int32_t kind) { /* buy 동물 관련 처리를 수행함 */
    Building *b; /* 건물(b) 저장 공간을 선언함 */
    CoreAnimalView *a;
    int k = livestock(kind);
    if (!w) /* 월드(w) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || k < 0)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    b = entity_find_building(w, id);
    if (!b)
        return CORE_ERR_NOT_FOUND; /* CORE_ERR_NOT_FOUND 오류를 호출자에게 반환함 */
    if (!core_expansion_livestock_capacity(b->type) || b->state != CORE_BSTATE_ACTIVE ||
        occupancy(w->expansion, id) >= core_expansion_livestock_capacity(b->type) ||
        !allowed(b->type,k) || expansion_bank_have(w, CORE_RES_GOLD) < PRICE[k] * 1000) /* occupancy 호출의 후속 인자를 지정함: !allowed(b->type,k) || expansion_bank_have(w, CORE_RES_GOLD) < PRICE[… */
        return CORE_ERR_REJECTED;
    a = new_animal(w, kind, id, 0);
    if (!a) /* 동물(a) 중 누락된 인자가 있는지 확인함 */
        return CORE_ERR_REJECTED;
    (void)expansion_bank_add(w, CORE_RES_GOLD, -PRICE[k] * 1000, CORE_LEDGER_TRADE);
    a->x_milli = (b->x + b->w / 2) * 1000 + 500; /* a의 가로좌표천분값(x_milli): (b->x + b->w / 2) * 1000 + 500 저장 */
    a->y_milli = (b->y + b->h / 2) * 1000 + 500;
    return CORE_OK; /* 성공 코드를 반환함 */
}
