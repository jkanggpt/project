/* ecology — 현행 기능별 회귀 사례 */
#include "fixtures/settlement.h"

void test_settlement_ecology_water_and_roads(void) { /* test_settlement_ecology_water_and_roads의 회귀 검증 절차를 정의함 */
    World *w = fx_settlement_make_world(); /* 월드(w): 초기값으로 fx_settlement_make_world 반환값 이용 */
    if (!w)
        return;
    int wild = 0, attack = 0, swim = 0, livestock = 0; /* wild: 초기값으로 0, attack = 0, swim = 0, livestock = 0 이용 */
    for (int k = 0; k < 24; k++) {
        CoreAnimalInfo info;
        core_expansion_animal_info(k, &info); /* 동물종의 이름·생태·전투 기본값을 조회함 */
        attack += info.attack > 0;
        swim += info.swim_milli > 0;
        livestock += info.livestock; /* 가축(livestock): info의 가축(livestock) 더함 */
    }
    CHECK_EQ(attack, 11); /* 타조는 이제 비공격 일반종입니다. */
    CHECK_EQ(swim, 5);
    CHECK_EQ(livestock, 4);
    CHECK(!EXP_ANIMALS[14].swim_milli); /* !EXP_ANIMALS[14].swim_milli 조건이 참인지 검사함 */
    CHECK(!EXP_ANIMALS[15].swim_milli);
    CHECK_EQ(EXP_ANIMALS[17].behavior, 1);
    for (int i = 0; i < w->expansion->animal_count; i++) { /* int i = 0부터 i < w->expansion->animal_count 동안 반복함 */
        CoreAnimalView *a = &w->expansion->animals[i];
        CHECK(!EXP_ANIMALS[a->kind].livestock);
        wild += a->alive; /* wild: a의 생존여부(alive) 더함 */
    }
    /* 일반26종의 새 생물량·가중치를 적용한 시드42 골든입니다. */
    CHECK_EQ(wild, 212);
    CHECK_EQ(w->expansion->region_count, 30);
    for (int i = 0; i < 30; i++) { /* int i = 0부터 i < 30 동안 반복함 */
        CHECK(w->expansion->regions[i].count <= w->expansion->regions[i].count_cap);
        CHECK(w->expansion->regions[i].biomass <= w->expansion->regions[i].capacity);
        CHECK(w->expansion->regions[i].aggressive <= (w->expansion->regions[i].count_cap + 3) / 4); /* w->expansion->regions[i].aggressive <= (w->expansion->regions[i].count_cap + 3) / 4 조건이 참인지 검사함 */
    }
    int p = grid_index(&w->grid, 20, 20);
    w->grid.terrain[p] = CORE_TERRAIN_GRASS; /* w->grid.terrain[p]: 코어 지형 grass(CORE_TERRAIN_GRASS) 저장 */
    w->grid.block[p] = 0;
    w->grid.cost[p] = 10;
    w->expansion->tiles[p].biome = CORE_BIOME_SWAMP; /* w->expansion->tiles[p].biome: 코어 바이옴 swamp(CORE_BIOME_SWAMP) 저장 */
    expansion_terrain_costs(w);
    CHECK_EQ(w->grid.cost[p], 135);
    w->grid.road[p] = 1; /* w->grid.road[p]: 1 저장 */
    expansion_terrain_costs(w);
    CHECK_EQ(w->grid.cost[p], 67);
    w->grid.road[p] = 2; /* w->grid.road[p]: 2 저장 */
    expansion_terrain_costs(w);
    CHECK_EQ(w->grid.cost[p], 50);
    w->grid.terrain[p] = CORE_TERRAIN_WATER; /* w->grid.terrain[p]: 코어 지형 물(CORE_TERRAIN_WATER) 저장 */
    w->grid.road[p] = 3;
    expansion_terrain_costs(w);
    CHECK_EQ(w->grid.cost[p], 80); /* w->grid.cost[p]의 기대값 80 일치 여부를 검사함 */
    core_destroy(w);
}
