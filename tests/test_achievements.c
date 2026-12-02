/* 보상 원자성·중복 수령·영구 상태와 생성 표를 별도로 검산합니다. */
#include "fixtures/town.h"
#include "achievements.h"
#include "../tools/species_weights_expected.h" /* ../tools/species_weights_expected.h의 선언을 이용함 */

void test_achievement_catalog_and_rewards(void) { /* test_achievement_catalog_and_rewards의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(813);
    CHECK(w); /* w 조건이 참인지 검사함 */
    CoreAchievementView list[CORE_ACHIEVEMENT_COUNT];
    int count = 0, reason = 0, gold = 0, mana = 0, grades[6] = {0};
    CHECK_EQ(core_achievement_list(w, list, CORE_ACHIEVEMENT_COUNT, &count), CORE_OK); /* core_achievement_list(w, list, CORE_ACHIEVEMENT_COUNT,…의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(count, 100);
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++) {
        CHECK_EQ(list[i].id, i + 1); /* list[i].id의 기대값 i + 1 일치 여부를 검사함 */
        CHECK(list[i].name[0] && list[i].guide[0]);
        grades[list[i].unlock_rank]++;
        gold += list[i].reward_gold; /* 금화(gold): list[i].reward_gold 더함 */
        mana += list[i].reward_mana;
        if (i < 5) {
            CHECK_EQ(list[i].reward_gold, 0); /* list[i].reward_gold의 기대값 0 일치 여부를 검사함 */
            CHECK_EQ(list[i].reward_mana, 0); /* list[i].reward_mana의 기대값 0 일치 여부를 검사함 */
        }
    }
    CHECK_EQ(gold, 5104); /* 금화(gold)의 기대값 5104 일치 여부를 검사함 */
    CHECK_EQ(mana, 36);
    const int expected[6] = {13, 16, 17, 18, 19, 17};
    for (int i = 0; i < 6; i++) /* int i = 0부터 i < 6 동안 반복함 */
        CHECK_EQ(grades[i], expected[i]);
    CHECK_EQ(core_achievement_claim(w, 65, &reason), CORE_ERR_REJECTED);
    CHECK_EQ(reason, CORE_DENY_ACHIEVEMENT_LOCKED); /* 사유(reason)의 기대값 코어 deny 업적 locked(CORE_DENY_ACHIEVEMENT_LOCKED) 일치 여부를 검사함 */
    w->rank = 5;
    w->achievements.unlocked_rank = 5;
    w->clock.tick = 228 * 144 + 72; /* w->clock.tick: 228 * 144 + 72 저장 */
    battle_tick(w);
    battle_damage_dragon(w, 5000);
    w->battle.saved.victory_recorded = 1; /* w->battle.saved.victory_recorded: 1 저장 */
    w->stats.victory_day = exp_day(w);
    for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++)
        achievement_mark_completed(w, i); /* 업적 방문표식 completed 처리에 achievement_mark_completed 함수를 이용함 */
    w->bank.amount[CORE_RES_GOLD] = eco_bank_limit(&w->bank, CORE_RES_GOLD);
    uint64_t before = world_state_hash(w);
    CHECK_EQ(core_achievement_claim(w, 26, &reason), CORE_ERR_REJECTED); /* core_achievement_claim(w, 26, &reason)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(reason, CORE_DENY_STORAGE_FULL);
    CHECK_EQ(world_state_hash(w), before);
    w->bank.amount[CORE_RES_GOLD] = 0; /* w->bank.amount[CORE_RES_GOLD]: 0 저장 */
    w->bank.amount[CORE_RES_MANA] = eco_bank_limit(&w->bank, CORE_RES_MANA);
    before = world_state_hash(w);
    CHECK_EQ(core_achievement_claim(w, 26, &reason), CORE_ERR_REJECTED); /* core_achievement_claim(w, 26, &reason)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(reason, CORE_DENY_STORAGE_FULL);
    CHECK_EQ(world_state_hash(w), before);
    w->bank.capacity = 100000; /* w->bank.capacity: 100000 저장 */
    w->bank.amount[CORE_RES_GOLD] = w->bank.amount[CORE_RES_MANA] = 0;
    w->outcome = CORE_OUTCOME_WON; /* 승리 뒤에도 업적 수령을 이어갈 수 있습니다. */
    for (int i = 1; i <= CORE_ACHIEVEMENT_COUNT; i++) {
        CHECK_EQ(core_achievement_claim(w, i, &reason), CORE_OK);
        uint64_t hash = world_state_hash(w); /* 해시(hash): 초기값으로 월드 의미 상태 해시 이용 */
        CHECK_EQ(core_achievement_claim(w, i, &reason), CORE_IGNORED);
        CHECK_EQ(reason, CORE_DENY_ACHIEVEMENT_CLAIMED);
        CHECK_EQ(world_state_hash(w), hash); /* world_state_hash(w)의 기대값 해시(hash) 일치 여부를 검사함 */
    }
    CHECK_EQ(w->bank.amount[CORE_RES_GOLD], 5104);
    CHECK_EQ(w->bank.amount[CORE_RES_MANA], 36); /* w->bank.amount[CORE_RES_MANA]의 기대값 36 일치 여부를 검사함 */
    CHECK_EQ(achievement_validate(w), 0);
    CHECK_EQ(core_save(w, "all_achievements.sav"), CORE_OK);
    World *loaded = NULL; /* 월드(loaded): 초기값으로 널 포인터 이용 */
    int line = 0;
    CHECK_EQ(core_load("all_achievements.sav", NULL, &loaded, &line), CORE_OK);
    CHECK(loaded); /* loaded 조건이 참인지 검사함 */
    CHECK_EQ(world_state_hash(loaded), world_state_hash(w));
    for (int i = 1; i <= CORE_ACHIEVEMENT_COUNT; i++)
        CHECK_EQ(core_achievement_claim(loaded, i, &reason), CORE_IGNORED); /* core_achievement_claim(loaded, i, &reason)의 기대값 코어 ignored(CORE_IGNORED) 일치 여부를 검사함 */
    core_destroy(loaded);
    remove("all_achievements.sav");
    remove("all_achievements.sav.bak"); /* 지정 경로의 파일을 제거함 */
    core_destroy(w);
}
void test_achievement_progress_and_save(void) { /* test_achievement_progress_and_save의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(814);
    CHECK(w);
    w->rank = 3; /* w의 등급(rank): 3 저장 */
    achievement_refresh(w);
    CHECK(!w->achievements.completed[21]);
    for (int i = 0; i < 5; i++) /* int i = 0부터 i < 5 동안 반복함 */
        achievement_note(w, ACH_TOTAL_HUNTS);
    achievement_refresh(w);
    CHECK(w->achievements.completed[21]); /* w->achievements.completed[21] 조건이 참인지 검사함 */
    w->achievements.totals[ACH_TOTAL_HUNTS] = 0;
    achievement_refresh(w);
    CHECK(w->achievements.completed[21]); /* w->achievements.completed[21] 조건이 참인지 검사함 */
    int previous = w->achievements.totals[ACH_TOTAL_BUILDINGS];
    achievement_note_building(w, CORE_BLD_ROAD);
    achievement_note_building(w, CORE_BLD_WALL); /* 업적 note 건물 처리에 achievement_note_building 함수를 이용함 */
    achievement_note_building(w, CORE_BLD_PALISADE_GATE);
    CHECK_EQ(w->achievements.totals[ACH_TOTAL_BUILDINGS], previous);
    achievement_note_building(w, CORE_BLD_GARDEN); /* 업적 note 건물 처리에 achievement_note_building 함수를 이용함 */
    CHECK_EQ(w->achievements.totals[ACH_TOTAL_BUILDINGS], previous + 1);
    int reason = 0;
    CHECK_EQ(core_achievement_claim(w, 22, &reason), CORE_OK); /* core_achievement_claim(w, 22, &reason)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_save(w, "achievement_roundtrip.ini"), CORE_OK);
    CoreWorld *copy = NULL;
    int line = 0; /* 줄(line): 초기값으로 0 이용 */
    CHECK_EQ(core_load("achievement_roundtrip.ini", NULL, &copy, &line), CORE_OK);
    CHECK(copy);
    CHECK_EQ(world_state_hash(copy), world_state_hash(w)); /* world_state_hash(copy)의 기대값 월드 의미 상태 해시 일치 여부를 검사함 */
    CHECK_EQ(core_achievement_claim(copy, 22, &reason), CORE_IGNORED);
    CHECK_EQ(achievement_validate(copy), 0);
    core_destroy(copy); /* 월드와 소유 메모리를 해제함 */
    core_destroy(w);
    remove("achievement_roundtrip.ini");
    remove("achievement_roundtrip.ini.bak"); /* 지정 경로의 파일을 제거함 */
}
void test_wildlife_generation_table(void) { /* test_wildlife_generation_table의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(815); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    CHECK(w);
    int general = 0, fantasy = 0, livestock = 0;
    for (int kind = 0; kind < CORE_EXP_ANIMALS; kind++) { /* int kind = 0부터 kind < CORE_EXP_ANIMALS 동안 반복함 */
        int cls = core_expansion_animal_class(kind);
        general += cls == 0;
        fantasy += cls == 1; /* fantasy: cls == 1 더함 */
        livestock += cls == 2;
        if (cls == 0)
            CHECK_EQ(EXP_ANIMALS[kind].mana_drop, 0); /* EXP_ANIMALS[kind].mana_drop의 기대값 0 일치 여부를 검사함 */
    }
    CHECK_EQ(general, 26);
    CHECK_EQ(fantasy, 6); /* fantasy의 기대값 6 일치 여부를 검사함 */
    CHECK_EQ(livestock, 7);
    for (int row = 0; row < 11; row++) {
        int sum = 0, biome = row == 10 ? CORE_BIOME_LAKE : row; /* 합계(sum): 초기값으로 0, biome = row == 10 ? CORE_BIOME_LAKE : row 이용 */
        for (int kind = 0; kind < 39; kind++) {
            int weight = core_expansion_animal_weight(kind, biome, row != 10);
            CHECK_EQ(weight, EXPECTED_WEIGHTS[row][kind]); /* 가중치(weight)의 기대값 EXPECTED_WEIGHTS[row][kind] 일치 여부를 검사함 */
            sum += weight;
        }
        CHECK_EQ(sum, 100); /* 합계(sum)의 기대값 100 일치 여부를 검사함 */
        int p = grid_index(&w->grid, 20, 20);
        w->expansion->tiles[p].biome = biome;
        w->expansion->tiles[p].water_id = biome == CORE_BIOME_LAKE ? 1 : 0; /* w->expansion->tiles[p].water_id: biome == CORE_BIOME_LAKE ? 1 : 0 저장 */
        w->expansion->water_cold[0] = row != 10;
        for (int sample = 0; sample < 100000; sample++) {
            int kind = expansion_wild_kind(w, 20, 20); /* 종류(kind): 초기값으로 expansion_wild_kind 반환값 이용 */
            CHECK(kind >= 0 && kind < 39);
            CHECK(EXPECTED_WEIGHTS[row][kind] > 0); /* EXPECTED_WEIGHTS[row][kind] > 0 조건이 참인지 검사함 */
        }
    }
    CHECK_EQ(EXP_ANIMALS[30].attack_minutes, 28); /* EXP_ANIMALS[30].attack_minutes의 기대값 28 일치 여부를 검사함 */
    CHECK_EQ(EXP_ANIMALS[37].attack_minutes, 28);
    CHECK_EQ(EXP_ANIMALS[22].attack, 0);
    CHECK_EQ(EXP_ANIMALS[22].behavior, 0); /* EXP_ANIMALS[22].behavior의 기대값 0 일치 여부를 검사함 */
    core_destroy(w);
}
void test_wildlife_counterattack_timing(void) { /* test_wildlife_counterattack_timing의 회귀 검증 절차를 정의함 */
    World *w = fx_town_world(816);
    CHECK(w);
    Building *b = world_keep(w); /* 건물(b): 초기값으로 영주관 참조 이용 */
    b->hp = 100000;
    w->expansion->animal_count = 1;
    CoreAnimalView *a = &w->expansion->animals[0]; /* 동물(a): 초기값으로 &w->expansion->animals[0] 이용 */
    for (int kind = 30; kind <= 37; kind += 7) {
        *a = (CoreAnimalView){0};
        a->id = 1; /* a의 식별자(id): 1 저장 */
        a->kind = kind;
        a->alive = 1;
        a->hp = EXP_ANIMALS[kind].hp; /* a의 체력(hp): EXP_ANIMALS[kind].hp 저장 */
        a->x_milli = b->door_x * 1000 + 500;
        a->y_milli = b->door_y * 1000 + 500;
        a->attacker_kind = 1; /* a의 attacker 종류(attacker_kind): 1 저장 */
        a->attacker_id = b->id;
        a->retaliation_until = 10000;
        int hits = 0, first = 0, last = 0, old = -1; /* hits: 초기값으로 0, first = 0, last = 0, old = -1 이용 */
        for (int tick = 1; tick <= 1000; tick++) {
            w->clock.tick = tick;
            expansion_animals_tick(w); /* 동물목록 처리를 틱 처리를 수행함 (expansion_animals_tick) */
            if (a->attack_tick != old && a->attack_tick > 0) {
                old = a->attack_tick;
                if (!hits) /* hits 중 0 또는 널인 값이 있는지 확인함 */
                    first = tick;
                last = tick;
                hits++; /* hits를 1 증가시킴 */
            }
        }
        CHECK(hits > 300); /* hits > 300 조건이 참인지 검사함 */
        int elapsed = (last - first) * 10;
        CHECK(elapsed >= (hits - 1) * 28 - 10 && elapsed <= (hits - 1) * 28 + 10);
        a->attacker_kind = a->attacker_id = a->retaliate_id = 0; /* a의 attacker 종류(attacker_kind): a->attacker_id = a->retaliate_id = 0 저장 */
        a->retaliation_until = 0;
        int prior = a->attack_tick;
        w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
        expansion_animals_tick(w);
        CHECK_EQ(a->attack_tick, prior); /* a의 공격력 틱(attack_tick)의 기대값 prior 일치 여부를 검사함 */
    }
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
