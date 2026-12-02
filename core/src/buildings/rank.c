/* rank.c — 현재 승급 조건의 공개 뷰와 패배 처리 */
#include "rank.h"
#include "expansion.h"
#include "threat.h" /* threat.h의 선언을 이용함 */
#include <string.h>

int32_t rank_defense(const World *world) { /* 등급 방어 관련 처리를 수행함 */
    int32_t total = 0; /* 합계(total): 초기값으로 0 이용 */
    int32_t i;
    for (i = 0; i < world->building_count; i++) {
        const Building *building = world->buildings[i]; /* 건물(building): 초기값으로 world->buildings[i] 이용 */
        if (building->state == CORE_BSTATE_ACTIVE) {
            total += world_building_def(world, building->type)->defense; /* 합계(total): world_building_def(world, building->type)->defense 더함 */
        }
    }
    for (i = 0; i < world->villager_count; i++) { /* i = 0부터 i < world->villager_count 동안 반복함 */
        total += threat_is_guard(world, world->villagers[i]);
    }
    return total; /* 합계(total) 반환 */
}
void rank_lose(World *world, int32_t reason) { /* 등급 lose 관련 처리를 수행함 */
    if (world->outcome == CORE_OUTCOME_LOST) { /* world->outcome == CORE_OUTCOME_LOST 조건에 따라 분기함 */
        return;
    }
    world->outcome = CORE_OUTCOME_LOST; /* world의 outcome: 코어 outcome lost(CORE_OUTCOME_LOST) 저장 */
    world->lose_reason = reason;
    threat_abort_raid(world);
    events_push_progress(&world->events, CORE_EVT_DEFEAT, reason, clock_day(&world->clock), 0, NULL); /* 사건목록 push 진행 처리에 events_push_progress 함수를 이용함 */
}
int32_t rank_storage_bonus(const World *world) { /* 등급 저장고 bonus 관련 처리를 수행함 */
    (void)world; /* 사용하지 않는 world 인자를 명시함 */
    return 0;
}
int rank_is_ready(const World *world) { /* 등급 is ready 관련 처리를 수행함 */
    CoreExpansionRankView v;
    return core_expansion_rank(world, &v) == CORE_OK && v.ready; /* core_expansion_rank(world, &v) == CORE_OK && v.ready 반환 */
}
void rank_fill_view(const World *world, CoreRankView *out) { /* 등급 fill 조회정보 관련 처리를 수행함 */
    CoreExpansionRankView v; /* v 저장 공간을 선언함 */
    memset(out, 0, sizeof(*out));
    if (core_expansion_rank(world, &v) != CORE_OK)
        return; /* 현재 함수 처리를 끝냄 */
    int total = 0, count = 0;
    for (int i = 0; i < world->villager_count; i++) {
        const Villager *p = world->villagers[i]; /* 주민(p): 초기값으로 world->villagers[i] 이용 */
        if (!p->incoming && !p->contract_end_tick && p->state != CORE_VS_LEAVING) {
            total += p->happiness;
            count++; /* 개수(count)를 1 증가시킴 */
        }
    }
    out->rank = world->rank; /* out의 등급(rank): world의 등급(rank) 저장 */
    out->next_rank = world->rank < 5 ? v.target : -1;
    out->ready = v.ready;
    out->have_population = count; /* out의 have 개체수(have_population): 개수(count) 저장 */
    out->have_mood = count ? total / count : 0;
    out->have_defense = rank_defense(world);
    out->have_research = world->research.done_count; /* out의 have 연구(have_research): world->research.done_count 저장 */
    out->need_population = v.population;
    out->need_mood = v.mood;
    out->need_research = v.research; /* out의 필요량 연구(need_research): v의 연구(research) 저장 */
    out->tribute_gold = v.gold;
    out->tribute_mana = v.mana;
    memcpy(out->unlocks, v.unlocks, sizeof(out->unlocks)); /* v의 unlocks 내용을 out의 unlocks로 복사함 */
    for (int i = 0; i < world->defs.research_count; i++)
        out->research_unlocks += world->defs.research[i].required_rank == v.target; /* out의 연구 unlocks(research_unlocks): world->defs.research[i].required_rank == v.target 더함 */
}
