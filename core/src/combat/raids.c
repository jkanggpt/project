/* expansion_raids.c — 고정 능력치 28종·계절 편성·고유 보상과 동적 소환 */
#include "expansion.h"
#include "castle_test_tools.h"
#include "mem.h" /* mem.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
static const EnemyDef RAIDERS[28] = {
    {"outlaw", 45, 5, 20, 1350, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"plunderer", 50, 5, 30, 1100, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"plunderer", 50, 5, 30, 1100, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"captain", 110, 10, 20, 1150, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"bandit_chief", 235, 17, 30, 1120, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"goblin", 38, 5, 20, 1300, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"goblin", 38, 5, 20, 1300, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"hobgoblin", 90, 8, 20, 1000, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"goblin_shaman", 70, 8, 30, 900, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"orc", 170, 15, 30, 850, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"orc", 170, 15, 30, 850, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"ogre", 300, 23, 40, 650, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"skeleton", 65, 7, 20, 950, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"skeleton_archer", 48, 6, 30, 900, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"skeleton_archer", 48, 6, 30, 900, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"ghoul", 95, 7, 20, 1400, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"wraith", 120, 10, 30, 1150, 2, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"necromancer", 150, 12, 30, 750, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"necromancer", 150, 12, 30, 750, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"leshy", 70, 6, 30, 950, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"lizardman", 90, 9, 20, 1150, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"druid", 105, 9, 30, 920, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"druid", 105, 9, 30, 920, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"drake", 185, 17, 30, 1100, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"treant", 390, 27, 40, 520, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"northern_raider", 75, 9, 20, 1120, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"northern_raider", 75, 9, 20, 1120, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"ice_shield", 145, 8, 30, 750, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"frost_shaman", 100, 10, 30, 850, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"yeti", 300, 24, 40, 800, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"yeti", 300, 24, 40, 800, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"believer", 55, 6, 20, 1080, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"martyr", 65, 4, 20, 1220, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"flame_priest", 85, 10, 30, 900, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"flame_priest", 85, 10, 30, 900, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
    {"paladin", 190, 16, 30, 900, 1, CORE_BEHAVIOR_MONSTER, -1, 0, 0},
    {"inquisitor", 245, 18, 30, 950, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0}, /* RAIDERS의 순서에 맞춰 {"inquisitor", 245, 18, 30, 950, 4, CORE_BEHAVIOR_MONSTER, -1, 0, 0} 초기 데이터를 배치함 */
};
static const CoreRaiderInfo RAIDER_INFO[28] = {
    {0, 5, 1, 950, 1450, 0, u8"무법자"},          {0, 6, 1, 1000, 1500, 0, u8"약탈자"}, /* raider 정보(RAIDER_INFO)의 순서에 맞춰 {0, 5, 1, 950, 1450, 0, u8"무법자"}, {0, 6, 1, 1000, 1500, 0, u8"약탈자"} 초기 데이터를 배치함 */
    {0, 13, 48, 1150, 1650, 0, u8"행동대장"},     {0, 27, 108, 1300, 1850, 1, u8"도적 두목"},
    {1, 4, 1, 850, 1100, 0, u8"고블린"},          {1, 9, 32, 1100, 1550, 0, u8"홉고블린"},
    {1, 13, 44, 950, 1450, 0, u8"고블린 주술사"}, {1, 17, 60, 1650, 2000, 0, u8"오크"}, /* raider 정보(RAIDER_INFO)의 순서에 맞춰 {1, 13, 44, 950, 1450, 0, u8"고블린 주술사"}, {1, 17, 60, 1650, 2000, 0, u8"오크"} 초기 데이터를 배치함 */
    {1, 28, 108, 2500, 2700, 2, u8"오우거"},      {2, 6, 1, 950, 1550, 0, u8"해골 병사"},
    {2, 7, 1, 950, 1550, 0, u8"해골 궁수"},       {2, 11, 34, 1200, 1450, 0, u8"구울"},
    {2, 17, 72, 1050, 1900, 3, u8"망령"},         {2, 27, 105, 1150, 1750, 4, u8"네크로맨서"}, /* raider 정보(RAIDER_INFO)의 순서에 맞춰 {2, 17, 72, 1050, 1900, 3, u8"망령"}, {2, 27, 105, 1150, 1750, 4, u8"네크로맨서"} 초기 데이터를 배치함 */
    {3, 6, 1, 1250, 1200, 0, u8"레쉬"},           {3, 9, 1, 1250, 1550, 0, u8"리자드맨"},
    {3, 17, 48, 1100, 1650, 5, u8"드루이드"},     {3, 20, 70, 2350, 1650, 6, u8"드레이크"},
    {3, 32, 120, 2600, 3000, 2, u8"트렌트"},      {4, 7, 1, 1100, 1600, 0, u8"약탈전사"}, /* raider 정보(RAIDER_INFO)의 순서에 맞춰 {3, 32, 120, 2600, 3000, 2, u8"트렌트"}, {4, 7, 1, 1100, 1600, 0, u8"약탈전사"} 초기 데이터를 배치함 */
    {4, 13, 32, 1250, 1650, 0, u8"얼음방패병"},   {4, 18, 56, 1100, 1700, 7, u8"냉기 주술사"},
    {4, 30, 105, 2350, 2550, 8, u8"예티"},        {5, 5, 1, 1000, 1500, 0, u8"신자"},
    {5, 8, 1, 1000, 1550, 9, u8"순교자"},         {5, 17, 50, 1150, 1650, 0, u8"불꽃 사제"}, /* raider 정보(RAIDER_INFO)의 순서에 맞춰 {5, 8, 1, 1000, 1550, 9, u8"순교자"}, {5, 17, 50, 1150, 1650, 0, u8"불꽃 사제"} 초기 데이터를 배치함 */
    {5, 22, 76, 1350, 1850, 0, u8"성기사"},       {5, 34, 120, 1300, 1900, 10, u8"이단 심문관"},
};
void expansion_raider_definitions(Defs *defs) { memcpy(defs->enemies, RAIDERS, sizeof(RAIDERS)); } /* raider 정의목록 관련 처리를 수행함 */
CORE_API int32_t core_expansion_raider_info(int32_t type, CoreRaiderInfo *out) { /* raider 정보 관련 처리를 수행함 */
    if (!out)
        return CORE_ERR_NULL_ARG; /* CORE_ERR_NULL_ARG 오류를 호출자에게 반환함 */
    if (type < 0 || type >= 28)
        return CORE_ERR_INVALID_ARG;
    *out = RAIDER_INFO[type]; /* 출력값(out): RAIDER_INFO[type] 저장 */
    return CORE_OK;
}
static int reserve(Raid *r, int needed) { /* reserve 함수의 처리 범위를 정의함 */
    if (needed <= r->enemy_capacity)
        return 1;
    int cap = r->enemy_capacity ? r->enemy_capacity : 32; /* cap: 초기값으로 r->enemy_capacity ? r->enemy_capacity : 32 이용 */
    while (cap < needed) {
        if (cap > INT32_MAX / 2 / (int)sizeof(Enemy))
            return 0; /* 0 반환 */
        cap *= 2;
    }
    Enemy *p = mem_realloc(r->enemies, (size_t)cap * sizeof(*p)); /* 적(p): 초기값으로 mem_realloc 반환값 이용 */
    if (!p)
        return 0;
    r->enemies = p; /* r의 적목록(enemies): 적(p) 저장 */
    r->enemy_capacity = cap;
    return 1; /* 1 반환 */
}
/* 창작 도구도 현재 편성표를 사용합니다. 옛 성능 fixture의 3분류와 섞지 않습니다. */
int expansion_debug_raid(World *w, int faction, int direction, int count) { /* 디버그 습격 관련 처리를 수행함 */
    Raid *r = &w->threat.raid;
    if (faction < 0 || faction >= 6 || direction < 0 || direction >= CORE_DIR_COUNT || /* faction < 0 || faction >= 6 || direction < 0 || direction >= CORE_DIR_COUNT || 조건에 따라 분기함 */
        count < 1 || count > 64 || r->id || !w->expansion)
        return CORE_ERR_INVALID_ARG;
    int choices[28], n = 0; /* int choices[28], n: 0 저장 */
    for (int i = 0; i < 28; i++)
        if (RAIDER_INFO[i].faction == faction && RAIDER_INFO[i].unlock <= exp_day(w))
            choices[n++] = i; /* choices[n++]: i 저장 */
    if (!n)
        return CORE_ERR_NOT_FOUND;
    if (!reserve(r, count)) /* !reserve(r, count) 조건에 따라 분기함 */
        return CORE_ERR_OUT_OF_MEMORY;
    r->enemy_count = count;
    memset(r->initial_types, 0, sizeof(r->initial_types)); /* r의 initial_types 메모리를 0으로 채움 */
    for (int i = 0; i < count; i++) {
        int type = choices[rng_range(&w->rng, 0, n - 1)];
        r->enemies[i] = (Enemy){i + 1, type, CORE_ENEMY_ALIVE, 0, 0, {0}}; /* r->enemies[i]: (Enemy){i + 1, type, CORE_ENEMY_ALIVE, 0, 0, {0}} 저장 */
        r->initial_types[type]++;
    }
    int x = direction == CORE_DIR_EAST ? w->grid.width - 1 /* 가로좌표(x): 초기값으로 direction == CORE_DIR_EAST ? w->grid.width - 1 이용 */
            : direction == CORE_DIR_WEST ? 0 : w->grid.width / 2;
    int y = direction == CORE_DIR_SOUTH ? w->grid.height - 1 /* 세로좌표(y): 초기값으로 direction == CORE_DIR_SOUTH ? w->grid.height - 1 이용 */
            : direction == CORE_DIR_NORTH ? 0 : w->grid.height / 2;
    vil_edge_tile(w, x, y, &r->spawn_x, &r->spawn_y);
    r->id = w->threat.next_raid_id++; /* r의 식별자(id): w->threat.next_raid_id++ 저장 */
    r->type = faction + 1;
    r->direction = direction;
    r->started_tick = w->clock.tick; /* r의 started 틱(started_tick): w->clock.tick 저장 */
    r->killed = r->escaped = r->stolen = r->fallen = 0;
    r->phase = CORE_RAID_APPROACH;
    r->first_discovered = r->assault_end_tick = 0; /* r의 첫값 discovered(first_discovered): r->assault_end_tick = 0 저장 */
    r->initial_count = count;
    battle_raid_started(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_summon(CoreWorld *w, int32_t parent_id, int32_t *id) { /* core_expansion_summon 함수의 처리 범위를 정의함 */
    if (!w || !id) /* 월드(w)·식별자(id) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || !w->threat.raid.id)
        return CORE_ERR_REJECTED; /* CORE_ERR_REJECTED 오류를 호출자에게 반환함 */
    Raid *r = &w->threat.raid;
    if (parent_id < 1 || parent_id > r->enemy_count || r->enemies[parent_id - 1].state != CORE_ENEMY_ALIVE ||
        r->enemies[parent_id - 1].type != 13) /* if의 조건식에 r->enemies[parent_id - 1].type != 13) 항목을 결합함 */
        return CORE_ERR_REJECTED;
    if (!reserve(r, r->enemy_count + 1)) {
        w->expansion->deferred_summons++; /* w->expansion->deferred_summons를 1 증가시킴 */
        return CORE_ERR_OUT_OF_MEMORY;
    }
    *id = ++r->enemy_count; /* 식별자(id): ++r->enemy_count 저장 */
    r->enemies[*id - 1] = (Enemy){*id, 9, CORE_ENEMY_ALIVE, parent_id, 0, {0}};
    w->expansion->summons_total++;
    w->battle.saved.current.summoned[9]++; /* w->battle.saved.current.summoned[9]를 1 증가시킴 */
    return CORE_OK;
}
CORE_API int32_t core_expansion_slow(CoreWorld *w, int32_t id) { /* core_expansion_slow 함수의 처리 범위를 정의함 */
    if (!w)
        return CORE_ERR_NULL_ARG;
    Villager *v = entity_find_villager(w, id); /* 주민(v): 초기값으로 식별자로 찾은 주민 이용 */
    if (!v)
        return CORE_ERR_NOT_FOUND;
    if (!rng_chance_permille(&w->rng, 250)) /* !rng_chance_permille(&w->rng, 250) 조건에 따라 분기함 */
        return CORE_IGNORED;
    v->slow_until_tick = w->clock.tick + 3;
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int elite(int type) { /* elite 함수의 처리 범위를 정의함 */
    return type == 3 || type == 8 || type == 13 || type == 18 || type == 22 || type == 27; /* type == 3 || type == 8 || type == 13 || type == 18 || type == 22 || type … 반환 */
}
void expansion_raid_discover(World *w) { /* 습격 discover 관련 처리를 수행함 */
    Raid *r = &w->threat.raid; /* r: 초기값으로 &w->threat.raid 이용 */
    if (!r->id || r->first_discovered || r->phase == CORE_RAID_RETREAT)
        return;
    r->first_discovered = 1; /* r의 첫값 discovered(first_discovered): 1 저장 */
    r->phase = CORE_RAID_ASSAULT;
    r->started_tick = w->clock.tick;
    r->assault_end_tick = w->clock.tick + 288; /* r의 assault 종료 틱(assault_end_tick): w->clock.tick + 288 저장 */
    if (w->battle.saved.current.raid_id == r->id)
        w->battle.saved.current.started_tick = w->clock.tick;
    w->expansion->alarm = 1; /* w->expansion->alarm: 1 저장 */
    events_push_raid(&w->events, CORE_EVT_RAID_STARTED, r->id, r->type, r->initial_count, r->direction);
    for (int i = 0; i < w->villager_count; i++)
        expansion_mood_event(w, w->villagers[i], 15, -3, r->id, 1000000000, 0); /* 주민에게 기간이 있는 기분 변화를 적용함 */
}
CORE_API int32_t core_expansion_engaged(CoreWorld *w, int32_t id) { /* core_expansion_engaged 함수의 처리 범위를 정의함 */
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    Raid *r = &w->threat.raid;
    if (!w->expansion || !r->id || id < 1 || id > r->enemy_count || /* !w->expansion || !r->id || id < 1 || id > r->enemy_count || 조건에 따라 분기함 */
        r->enemies[id - 1].state != CORE_ENEMY_ALIVE)
        return CORE_ERR_REJECTED;
    if (r->phase == CORE_RAID_RETREAT) /* r->phase == CORE_RAID_RETREAT 조건에 따라 분기함 */
        return CORE_IGNORED;
    expansion_raid_discover(w);
    return CORE_OK; /* 성공 코드를 반환함 */
}
void expansion_raids_tick(World *w) { /* expansion_raids_tick: 습격 진입·교전·퇴각 상태를 진행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    Raid *r = &w->threat.raid;
    if (r->id) {
        if (!r->initial_count) /* r의 initial 개수(initial_count) 값이 비어 있는지 확인함 */
            r->initial_count = r->enemy_count;
        /* 이전 v10의 미발견 습격도 접근 단계로 정규화합니다. */
        if (!r->first_discovered && r->phase != CORE_RAID_RETREAT) {
            r->phase = CORE_RAID_APPROACH;
            r->assault_end_tick = 0; /* r의 assault 종료 틱(assault_end_tick): 0 저장 */
        }
        if (r->first_discovered && r->phase != CORE_RAID_RETREAT) {
            r->phase = CORE_RAID_ASSAULT; /* r의 단계(phase): 코어 습격 assault(CORE_RAID_ASSAULT) 저장 */
            if (!r->assault_end_tick || r->assault_end_tick > r->started_tick + 288)
                r->assault_end_tick = r->started_tick + 288;
            if (w->clock.tick >= r->assault_end_tick) /* w->clock.tick >= r->assault_end_tick 조건에 따라 분기함 */
                r->phase = CORE_RAID_RETREAT;
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    if ((w->test_flags & CORE_TEST_NO_RAIDS) || battle_suppresses_raids(w))
        return; /* 현재 함수 처리를 끝냄 */
    if (!e->next_raid_tick) {
        int first = (int[]){28, 18, 14}[w->difficulty];
        e->next_raid_tick = (first - 1) * 144 + rng_range(&w->rng, 0, 3) * 144 + rng_range(&w->rng, 36, 138); /* e의 다음값 습격 틱(next_raid_tick): (first - 1) * 144 + rng_range(&w->rng, 0, 3) * 144 + rng_range(&w->rng, 3… 저장 */
    }
    if (w->clock.tick < e->next_raid_tick)
        return; /* 현재 함수 처리를 끝냄 */
    if (guide_holds_raids(w)) {
        /* 튜토리얼 방어 단계 전에는 습격을 하루씩 미룹니다 (난수를 쓰지 않아 일반 게임과 결과가 같음) */
        e->next_raid_tick = w->clock.tick + 144;
        return; /* 현재 함수 처리를 끝냄 */
    }
    int day = exp_day(w), n = day > 18 ? day - 18 : 0;
    int budget = exp_clamp( /* 예산(budget): 초기값으로 exp_clamp( 이용 */
        (int)(((240000LL + 2500LL * n + 18LL * n * n) * (int[]){80, 100, 125}[w->difficulty] + 500000) /
              1000000),
        22, 150); /* int budget의 초기값·계산식을 이어 구성함 */
    int weights[6] = {100, 100, 100, 100, 100, 100}, season = exp_season(w);
    if (season == 0) {
        weights[3] = 110; /* weights[3]: 110 저장 */
        weights[1] = 105;
    }
    if (season == 1) { /* season == 1 조건에 따라 분기함 */
        weights[0] = 110;
        weights[5] = 105; /* weights[5]: 105 저장 */
    }
    if (season == 2) {
        weights[2] = 110; /* weights[2]: 110 저장 */
        weights[3] = 105;
    }
    if (season == 3) { /* season == 3 조건에 따라 분기함 */
        weights[4] = 115;
        weights[2] = 105; /* weights[2]: 105 저장 */
    }
    int sum = 0;
    for (int i = 0; i < 6; i++) /* int i = 0부터 i < 6 동안 반복함 */
        sum += weights[i];
    int roll = rng_range(&w->rng, 1, sum), faction = 0;
    while (faction < 5 && (roll -= weights[faction]) > 0) /* faction < 5 && (roll -= weights[faction]) > 0인 동안 반복함 */
        faction++;
    if (!reserve(r, 24)) {
        e->error = CORE_ERR_OUT_OF_MEMORY; /* e의 오류(error): 코어 err 출력값 of 메모리(CORE_ERR_OUT_OF_MEMORY) 저장 */
        return;
    }
    r->enemy_count = 0; /* r의 적 개수(enemy_count): 0 저장 */
    int used_elite = 0, ranged = 0, limit = w->threat.raids_done < 2 ? rng_range(&w->rng, 3, 5) : 24;
    for (int i = 0; i < limit; i++) {
        int choices[28], count = 0, minimum = 1000; /* int choices[28], count: 0, minimum = 1000 저장 */
        for (int t = 0; t < 28; t++)
            if (RAIDER_INFO[t].faction == faction && RAIDER_INFO[t].unlock == 1 &&
                RAIDER_INFO[t].cost < minimum) /* if의 조건식에 RAIDER_INFO[t].cost < minimum) 항목을 결합함 */
                minimum = RAIDER_INFO[t].cost;
        for (int t = 0; t < 28; t++)
            if (RAIDER_INFO[t].faction == faction && RAIDER_INFO[t].unlock <= day && /* RAIDER_INFO[t].faction == faction && RAIDER_INFO[t].unlock <= day && 조건에 따라 분기함 */
                RAIDER_INFO[t].cost <= budget && !(used_elite && elite(t)) &&
                !(w->threat.raids_done < 2 && RAIDER_INFO[t].unlock != 1) &&
                !(w->threat.raids_done < 2 && i < 2 && RAIDER_INFO[t].cost > budget - minimum * (2 - i)) && /* if의 조건식에 !(w->threat.raids_done < 2 && i < 2 && RAIDER_INFO[t].cost > budget - mini… 항목을 결합함 */
                !(w->threat.raids_done >= 2 && RAIDERS[t].range > 1 && ranged * 5 >= ((i + 1) * 2)))
                choices[count++] = t;
        if (!count) /* 개수(count) 중 0 또는 널인 값이 있는지 확인함 */
            break;
        int t = choices[rng_range(&w->rng, 0, count - 1)];
        r->enemies[r->enemy_count++] = (Enemy){i + 1, t, CORE_ENEMY_ALIVE, 0, 0, {0}}; /* r->enemies[r->enemy_count++]: (Enemy){i + 1, t, CORE_ENEMY_ALIVE, 0, 0, {0}} 저장 */
        budget -= RAIDER_INFO[t].cost;
        used_elite |= elite(t);
        ranged += RAIDERS[t].range > 1; /* ranged: RAIDERS[t].range > 1 더함 */
    }
    if (!r->enemy_count)
        return; /* 현재 함수 처리를 끝냄 */
    int x = 0, y = 0;
    if (!expansion_edge(w, rng_range(&w->rng, 0, w->grid.width - 1),
                        rng_range(&w->rng, 0, w->grid.height - 1), &x, &y)) /* 나머지 편향을 제거한 양끝 포함 범위 난수를 구함 */
        return;
    /* 선택한 외곽 방향을 따라 영지에 도달 가능한 25~40칸 지점을 우선합니다. */
    int ex = x - w->keep_x, ey = y - w->keep_y, length = abs(ex) + abs(ey), best = INT32_MAX, bx = x, by = y;
    int tx = w->keep_x + (length ? ex * 32 / length : 32), ty = w->keep_y + (length ? ey * 32 / length : 0);
    Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
    for (int p = 0; p < e->cells; p++) {
        int xx = p % w->grid.width, yy = p / w->grid.width, d = expansion_center_distance(keep, xx, yy);
        if (d < 25 || e->protected_cells[p] || w->grid.occupant[p] || !w->grid.cost[p] || /* d < 25 || e->protected_cells[p] || w->grid.occupant[p] || !w->grid.cost[p] || 조건에 따라 분기함 */
            !w->grid.scratch_mark[p])
            continue;
        int score = exp_dist(xx, yy, tx, ty) + (d > 40 ? 1000 + d : 0) + (e->visible[p] ? 50 : 0); /* 점수(score): 초기값으로 맨해튼 거리 이용 */
        if (score < best) {
            best = score;
            bx = xx; /* bx: 비교가로좌표(xx) 저장 */
            by = yy; /* by: 비교세로좌표(yy) 저장 */
        }
    }
    /* 실제 지도 가장자리 진입점을 유지합니다. 가까운 지점으로 순간 생성하지 않습니다. */
    (void)bx;
    (void)by;
    r->id = w->threat.next_raid_id++; /* r의 식별자(id): w->threat.next_raid_id++ 저장 */
    r->type = 1 + faction;
    r->direction = rng_range(&w->rng, 0, 3);
    r->spawn_x = x; /* r의 spawn 가로좌표(spawn_x): 가로좌표(x) 저장 */
    r->spawn_y = y;
    r->started_tick = w->clock.tick;
    r->killed = r->escaped = r->stolen = r->fallen = 0; /* r의 killed: r->escaped = r->stolen = r->fallen = 0 저장 */
    r->phase = CORE_RAID_APPROACH;
    r->assault_end_tick = 0;
    r->initial_count = r->enemy_count; /* r의 initial 개수(initial_count): r의 적 개수(enemy_count) 저장 */
    r->first_discovered = 0;
    memset(r->initial_types, 0, sizeof(r->initial_types));
    for (int i = 0; i < r->enemy_count; i++) /* int i = 0부터 i < r->enemy_count 동안 반복함 */
        r->initial_types[r->enemies[i].type]++;
    battle_raid_started(w);
    int interval = rng_range(&w->rng, (int[]){15, 12, 10}[w->difficulty], (int[]){22, 18, 15}[w->difficulty]); /* interval: 초기값으로 양끝을 포함한 범위 난수 이용 */
    e->next_raid_tick = (day + interval - 1) * 144 + rng_range(&w->rng, 36, 138);
}
typedef struct RaiderDrop { int resource, minimum, maximum, percent; } RaiderDrop; /* RaiderDrop 구조체의 멤버 구성을 정의함 */
static const RaiderDrop DROPS[28][3] = {
    {{CORE_RES_GOLD, 3, 5, 100}},
    {{CORE_RES_GOLD, 4, 7, 100}, {CORE_RES_LEATHER, 1, 1, 35}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 4, 7, 100}, {CORE_RES_LEATHER, 1, 1, 35}} 초기 데이터를 배치함 */
    {{CORE_RES_GOLD, 9, 14, 100}, {CORE_RES_IRON, 1, 1, 35}},
    {{CORE_RES_GOLD, 20, 29, 100}, {CORE_RES_IRON, 2, 2, 50}},
    {{CORE_RES_GOLD, 2, 4, 100}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 2, 4, 100}} 초기 데이터를 배치함 */
    {{CORE_RES_GOLD, 3, 6, 100}, {CORE_RES_IRON_ORE, 1, 1, 45}},
    {{CORE_RES_HERBS, 2, 3, 100}, {CORE_RES_MANA, 1, 1, 25}},
    {{CORE_RES_GOLD, 5, 9, 100}, {CORE_RES_IRON_ORE, 2, 2, 50}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 5, 9, 100}, {CORE_RES_IRON_ORE, 2, 2, 50}} 초기 데이터를 배치함 */
    {{CORE_RES_FOOD, 7, 11, 100}, {CORE_RES_LEATHER, 4, 4, 100}, {CORE_RES_GOLD, 4, 6, 100}},
    {{CORE_RES_IRON_ORE, 1, 1, 50}},
    {{CORE_RES_LOGS, 1, 1, 45}, {CORE_RES_IRON_ORE, 1, 1, 45}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_LOGS, 1, 1, 45}, {CORE_RES_IRON_ORE, 1, 1, 45}} 초기 데이터를 배치함 */
    {{CORE_RES_HERBS, 1, 2, 60}},
    {{CORE_RES_MANA, 1, 1, 35}},
    {{CORE_RES_GOLD, 6, 10, 100}, {CORE_RES_MANA, 1, 1, 50}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 6, 10, 100}, {CORE_RES_MANA, 1, 1, 50}} 초기 데이터를 배치함 */
    {{CORE_RES_LOGS, 3, 5, 100}, {CORE_RES_HERBS, 1, 1, 40}},
    {{CORE_RES_LEATHER, 3, 3, 100}, {CORE_RES_FOOD, 2, 2, 100}},
    {{CORE_RES_HERBS, 3, 3, 100}, {CORE_RES_MANA, 1, 1, 45}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_HERBS, 3, 3, 100}, {CORE_RES_MANA, 1, 1, 45}} 초기 데이터를 배치함 */
    {{CORE_RES_FOOD, 7, 7, 100}, {CORE_RES_LEATHER, 5, 5, 100}, {CORE_RES_MANA, 1, 1, 20}},
    {{CORE_RES_LOGS, 15, 22, 100}, {CORE_RES_HERBS, 3, 3, 100}, {CORE_RES_MANA, 1, 1, 40}},
    {{CORE_RES_GOLD, 3, 7, 100}, {CORE_RES_LEATHER, 1, 1, 100}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 3, 7, 100}, {CORE_RES_LEATHER, 1, 1, 100}} 초기 데이터를 배치함 */
    {{CORE_RES_GOLD, 5, 7, 100}, {CORE_RES_IRON, 1, 1, 35}},
    {{CORE_RES_HERBS, 3, 3, 100}, {CORE_RES_MANA, 1, 1, 45}},
    {{CORE_RES_FOOD, 10, 10, 100}, {CORE_RES_LEATHER, 7, 7, 100}, {CORE_RES_MANA, 1, 1, 25}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_FOOD, 10, 10, 100}, {CORE_RES_LEATHER, 7, 7, 100}, {CORE_RES_MANA, 1, 1, … 초기 데이터를 배치함 */
    {{CORE_RES_GOLD, 2, 4, 100}},
    {{CORE_RES_GOLD, 3, 5, 100}, {CORE_RES_COAL, 1, 1, 35}},
    {{CORE_RES_GOLD, 6, 9, 100}, {CORE_RES_MANA, 1, 1, 45}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 6, 9, 100}, {CORE_RES_MANA, 1, 1, 45}} 초기 데이터를 배치함 */
    {{CORE_RES_GOLD, 12, 18, 100}, {CORE_RES_IRON, 2, 2, 100}},
    {{CORE_RES_GOLD, 16, 25, 100}, {CORE_RES_MANA, 1, 1, 65}}, /* 가중치목록(weights)의 순서에 맞춰 {{CORE_RES_GOLD, 16, 25, 100}, {CORE_RES_MANA, 1, 1, 65}} 초기 데이터를 배치함 */
};
void expansion_raider_drops(World *w, int type, int enemy_id) { /* expansion_raider_drops 함수의 처리 범위를 정의함 */
    if (type < 0 || type >= 28) /* type < 0 || type >= 28 조건에 따라 분기함 */
        return;
    int amounts[CORE_RES_COUNT] = {0};
    for (int i = 0; i < 3; i++) { /* int i = 0부터 i < 3 동안 반복함 */
        const RaiderDrop *d = &DROPS[type][i];
        if (d->percent && rng_range(&w->rng, 1, 100) <= d->percent)
            amounts[d->resource] += rng_range(&w->rng, d->minimum, d->maximum); /* amounts[d->resource]: 양끝을 포함한 범위 난수 더함 */
    }
    const Raid *r = &w->threat.raid;
    const Enemy *e = enemy_id > 0 && enemy_id <= r->enemy_count ? &r->enemies[enemy_id - 1] : NULL; /* 적(e): 초기값으로 enemy_id > 0 && enemy_id <= r->enemy_count ? &r->enemies[enemy_id - 1] : … 이용 */
    int x = e && (e->runtime.x_milli || e->runtime.y_milli) ? e->runtime.x_milli : r->spawn_x * 1000 + 500;
    int y = e && (e->runtime.x_milli || e->runtime.y_milli) ? e->runtime.y_milli : r->spawn_y * 1000 + 500;
    battle_loot(w, CORE_LOOT_RAIDER, enemy_id, r->id, x, y, amounts, CORE_LEDGER_RAID, 0); /* 전리품 처리에 battle_loot 함수를 이용함 */
}
