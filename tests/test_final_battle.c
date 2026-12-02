/* 최종 결전의 시간·영주관·왕성 선행 조건 회귀 검사. */
#include "fixtures/town.h"
#include <math.h>

static void battle_minutes(World *w, int minutes) {
    for (int i = 0; i < minutes * 1000; i += 2000) {
        int elapsed = minutes * 1000 - i > 2000 ? 2000 : minutes * 1000 - i;
        CHECK_EQ(core_battle_advance(w, elapsed), CORE_OK);
        if (w->battle.saved.advance_credit_milli >= 10000) {
            w->clock.tick++;
            battle_tick(w);
        }
    }
}

void test_final_time_and_keep(void) {
    CoreConfigView config;
    CHECK_EQ(core_get_config(&config), CORE_OK);
    CHECK_EQ(config.real_ms_per_day, 120000);
    CHECK_EQ(config.minutes_per_real_second, 12);
    CHECK_EQ((int64_t)config.real_tick_ms_numerator * config.ticks_per_day,
             (int64_t)120000 * config.real_tick_ms_denominator);
    World *w = fx_town_world(1300);
    CHECK(w);
    Building *keep = world_keep(w);
    CHECK_EQ(keep->hp, 1000);
    const int hp[6] = {1000, 1600, 2400, 3400, 4600, 6000}, ranges[6] = {6, 7, 8, 9, 10, 12};
    for (int rank = 0; rank < 6; rank++) {
        w->rank = rank;
        CoreKeepStatsView stats;
        CoreBuildingView views[4];
        int count = 0;
        CoreBuildingDefView def;
        uint64_t before = world_state_hash(w);
        CHECK_EQ(core_get_effective_keep_stats(w, &stats, sizeof(stats)), CORE_OK);
        CHECK_EQ(core_copy_buildings(w, views, 4, &count), CORE_OK);
        CHECK_EQ(core_get_building_def(w, CORE_BLD_KEEP, &def), CORE_OK);
        CHECK_EQ(stats.max_hp, hp[rank]);
        CHECK_EQ(stats.range, ranges[rank]);
        CHECK_EQ(stats.cooldown_minutes, 25);
        CHECK_EQ(stats.can_hit_air, 1);
        CHECK(count > 0);
        CHECK_EQ(views[0].id, keep->id);
        CHECK_EQ(views[0].max_hp, hp[rank]);
        CHECK_EQ(def.max_hp, hp[rank]);
        CHECK_EQ(def.attack_range, ranges[rank]);
        CHECK_EQ(world_state_hash(w), before);
    }
    CoreKeepStatsView guard = {123};
    CHECK_EQ(core_get_effective_keep_stats(w, &guard, 4), CORE_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ(guard.struct_size, 123);
    w->rank = 0;
    keep->hp = 600;
    w->expansion->promotion_state = w->expansion->promotion_remaining = 1;
    w->expansion->promotion_target = 1;
    expansion_promotion_tick(w);
    CHECK_EQ(w->rank, 1);
    CHECK_EQ(keep->hp, 1200);
    CHECK_EQ(world_building_def(w, CORE_BLD_KEEP)->max_hp, 1600);
    core_destroy(w);
}

void test_final_dragon_calendar(void) {
    World *w = fx_town_world(1301);
    CHECK(w);
    static const int ticks[6] = {192 * 144 + 36, 204 * 144 + 36, 216 * 144 + 36,
                                 225 * 144 + 36, 228 * 144, 228 * 144 + 60};
    for (int i = 0; i < 6; i++) {
        w->clock.tick = ticks[i] - 1;
        CHECK_EQ(core_tick(w, 1), CORE_OK);
        CHECK_EQ(w->battle.saved.dragon.warning_mask, (1 << (i + 1)) - 1);
        CHECK_EQ(fx_town_events(w, CORE_EVT_DRAGON_WARNING), 1);
        battle_tick(w);
        CHECK_EQ(fx_town_events(w, CORE_EVT_DRAGON_WARNING), 0);
    }
    CHECK(battle_suppresses_raids(w));
    CHECK(battle_suppresses_events(w));
    for (int difficulty = 0; difficulty < 3; difficulty++)
        for (int rank = 0; rank < 5; rank++) {
            battle_init(w);
            w->difficulty = difficulty;
            w->battle.saved.dragon.difficulty = difficulty;
            w->rank = rank;
            world_keep(w)->hp = world_keep_max_hp(rank);
            w->clock.tick = 228 * 144 + 72;
            battle_tick(w);
            CoreDragonRaidView v;
            CHECK_EQ(core_get_dragon_raid(w, &v, sizeof(v)), CORE_OK);
            CHECK_EQ(v.state, CORE_DRAGON_ACTIVE);
            CHECK_EQ(v.hp, ((int[]){5000, 7200, 10000}[difficulty]));
            CHECK_EQ(v.wyvern_limit, ((int[]){1, 2, 4}[difficulty]));
            CHECK_EQ(v.countdown_ticks, 0);
            int edge = v.spawn_direction == 0 ? v.y_milli == 500
                       : v.spawn_direction == 1 ? v.x_milli == w->grid.width * 1000 - 500
                       : v.spawn_direction == 2 ? v.y_milli == w->grid.height * 1000 - 500
                                                : v.x_milli == 500;
            CHECK(edge);
            int direction = v.spawn_direction;
            battle_tick(w);
            CHECK_EQ(w->battle.saved.dragon.spawn_direction, direction);
            CHECK_EQ(fx_town_events(w, CORE_EVT_DRAGON_SPAWNED), 1);
        }
    int directions[4] = {0};
    for (int i = 0; i < 10000; i++) {
        battle_init(w);
        battle_tick(w);
        directions[w->battle.saved.dragon.spawn_direction]++;
    }
    for (int i = 0; i < 4; i++)
        CHECK(directions[i] >= 2300 && directions[i] <= 2700);
    core_destroy(w);
}

void test_final_dragon_phases_rewards(void) {
    World *w = fx_town_world(1302);
    CHECK(w);
    w->rank = 4;
    world_keep(w)->hp = 4600;
    w->clock.tick = 228 * 144 + 72;
    battle_tick(w);
    CoreDragonRaidView *d = &w->battle.saved.dragon;
    CHECK_EQ(d->hp, 7200);
    /* 지형과 벽은 공중의 직선 경로를 바꾸지 않습니다. */
    for (int i = 0; i < w->grid.width * w->grid.height; i++)
        if (exp_dist(i % w->grid.width, i / w->grid.width, w->keep_x, w->keep_y) > 10)
            w->grid.cost[i] = 0;
    battle_minutes(w, 1800);
    CHECK(d->arrived);
    Building *keep=world_keep(w);
    double dx = d->x_milli - (keep->x * 1000 + keep->w*500), dy = d->y_milli - (keep->y * 1000 + keep->h*500);
    CHECK(d->landings_total > 0 || fabs(sqrt(dx * dx + dy * dy) - 6250) <= 100);
    placement_rebuild_layers(w);
    battle_damage_dragon(w, 2159);
    CHECK_EQ(d->phase, 1);
    battle_damage_dragon(w, 1);
    CHECK_EQ(d->phase, 2);
    CHECK_EQ(d->hp, 5040);
    CHECK_EQ(d->wyvern_pending, 2);
    battle_minutes(w, 2);
    CHECK_EQ(d->wyvern_total, 2);
    CHECK_EQ(d->wyvern_alive, 2);
    battle_damage_dragon(w, 2520);
    CHECK_EQ(d->phase, 3);
    CHECK_EQ(d->phase_mask, 3);
    CHECK_EQ(d->wyvern_pending, 2);
    battle_minutes(w, 2);
    CHECK_EQ(d->wyvern_total, 2);
    for (int i = 0; i < 4; i++) {
        int gold = w->bank.amount[CORE_RES_GOLD];
        battle_damage_wyvern(w, 0x40000001 + i, 1000);
        CHECK_EQ(w->bank.amount[CORE_RES_GOLD], gold + 4);
        battle_damage_wyvern(w, 0x40000001 + i, 1000);
        CHECK_EQ(w->bank.amount[CORE_RES_GOLD], gold + 4);
        battle_minutes(w, 2);
        CHECK(d->wyvern_alive <= 2);
        CHECK(d->wyvern_total <= 4);
    }
    CHECK_EQ(w->battle.saved.wyvern_kills, 4);
    int gold = w->bank.amount[CORE_RES_GOLD], mana = w->bank.amount[CORE_RES_MANA];
    battle_damage_dragon(w, 2520);
    CHECK_EQ(d->state, CORE_DRAGON_DEFEATED);
    CHECK_EQ(d->heart_owned, 1);
    CHECK_EQ(d->medal_owned, 1);
    CHECK_EQ(w->bank.amount[CORE_RES_GOLD], gold + 500);
    CHECK_EQ(w->bank.amount[CORE_RES_MANA], mana + 200);
    CHECK_EQ(eco_bank_limit(&w->bank, CORE_RES_MANA), 400);
    CHECK_EQ(w->outcome, CORE_OUTCOME_NONE);
    CHECK_EQ(battle_validate(w), 0);
    uint64_t before = world_state_hash(w);
    battle_damage_dragon(w, 10000);
    CHECK_EQ(world_state_hash(w), before);
    core_destroy(w);
}

void test_final_battle_save_and_loot(void) {
    World *w = fx_town_world(1303);
    CHECK(w);
    w->rank = 4;
    world_keep(w)->hp = 4600;
    w->clock.tick = 228 * 144 + 72;
    battle_tick(w);
    battle_damage_dragon(w, 1100);
    battle_minutes(w, 2);
    int amounts[CORE_RES_COUNT] = {0};
    amounts[CORE_RES_MANA] = 7000;
    w->bank.amount[CORE_RES_MANA] = eco_bank_limit(&w->bank, CORE_RES_MANA);
    battle_loot(w, CORE_LOOT_WILD, 13, 0, 12345, 23456, amounts, CORE_LEDGER_PRODUCTION, 0);
    CHECK_EQ(w->battle.saved.storage[CORE_RES_MANA], 7000);
    CoreLootStorageView storage;CHECK_EQ(core_get_loot_storage(w,&storage,sizeof(storage)),CORE_OK);
    CHECK_EQ(storage.nominal[CORE_RES_MANA],999);CHECK_EQ(storage.overflow[CORE_RES_MANA],6001);
    CHECK_EQ(core_save(w, "battle_roundtrip.sav"), CORE_OK);
    World *copy = NULL;
    int line = 0;
    CHECK_EQ(core_load("battle_roundtrip.sav", NULL, &copy, &line), CORE_OK);
    CHECK(copy);
    CHECK_EQ(world_state_hash(w), world_state_hash(copy));
    CHECK_EQ(fx_town_events(copy, CORE_EVT_LOOT_GRANTED), 0);
    for (int i = 0; i < 30; i++) {
        battle_minutes(w, 2);
        battle_minutes(copy, 2);
        CHECK_EQ(world_state_hash(w), world_state_hash(copy));
    }
    w->bank.amount[CORE_RES_MANA] = 0;
    CHECK_EQ(core_claim_loot_storage(w), CORE_OK);
    CHECK_EQ(w->bank.amount[CORE_RES_MANA], 200);
    CHECK_EQ(w->battle.saved.storage[CORE_RES_MANA], 6800);
    CHECK_EQ(core_claim_loot_storage(w), CORE_IGNORED);
    core_destroy(copy);
    core_destroy(w);
    remove("battle_roundtrip.sav");
    remove("battle_roundtrip.sav.bak");
}

void test_final_raid_results(void) {
    World *w = fx_town_world(1304);
    CHECK(w);
    CHECK_EQ(threat_debug_raid(w, 1, 0, 8), CORE_OK);
    int raid_id = w->threat.raid.id;
    /* 시작 명단8명 중 보너스 엘리트1명. 정의의 공격/체력은 수정하지 않습니다. */
    for (int i = 0; i < 8; i++)
        w->threat.raid.enemies[i].type = i == 0 ? 2 : 0;
    battle_raid_started(w);
    for (int i = 0; i < 8; i++)
        CHECK_EQ(core_report_enemy_killed_at(w, raid_id, i + 1, 80500 + i * 100, 84500), CORE_OK);
    CoreRaidResultView report;
    CHECK_EQ(core_get_raid_result(w, raid_id, &report, sizeof(report)), CORE_OK);
    CHECK_EQ(report.initial_count, 8);
    CHECK_EQ(report.elite_count, 1);
    CHECK_EQ(report.killed, 8);
    CHECK_EQ(report.escaped, 0);
    CHECK_EQ(report.full_clear, 1);
    CHECK_EQ(report.bonus[CORE_RES_GOLD], 42);
    CHECK_EQ(report.bonus[CORE_RES_MANA], 1);
    CHECK_EQ(w->battle.saved.raids_survived, 1);
    CHECK_EQ(w->battle.saved.raids_full_clear, 1);
    uint64_t before = world_state_hash(w);
    CHECK_EQ(core_report_enemy_killed_at(w, raid_id, 8, 80500, 84500), CORE_IGNORED);
    CHECK_EQ(world_state_hash(w), before);
    CHECK_EQ(core_acknowledge_raid_result(w, raid_id), CORE_OK);
    CHECK_EQ(core_get_raid_result(w, raid_id, &report, sizeof(report)), CORE_OK);
    CHECK(report.acknowledged);
    CHECK_EQ(threat_debug_raid(w, 1, 0, 3), CORE_OK);
    raid_id = w->threat.raid.id;
    CHECK_EQ(core_report_enemy_killed(w, raid_id, 1), CORE_OK);
    CHECK_EQ(core_report_enemy_escaped(w, raid_id, 2), CORE_OK);
    CHECK_EQ(core_report_enemy_escaped(w, raid_id, 3), CORE_OK);
    CHECK_EQ(core_get_raid_result(w, raid_id, &report, sizeof(report)), CORE_OK);
    CHECK(!report.full_clear);
    CHECK_EQ(report.bonus[CORE_RES_GOLD], 0);
    CHECK_EQ(report.escaped, 2);
    CHECK_EQ(w->battle.saved.raids_survived, 2);
    core_destroy(w);
}

void test_final_battle_notices(void) {
    World *w=fx_town_world(1310);CHECK(w);
    w->rank=4;world_keep(w)->hp=4600;w->clock.tick=228*144+72;battle_tick(w);
    CoreBattleNoticeView notice;
    CHECK_EQ(core_get_battle_notice(w,&notice,sizeof(notice)),CORE_OK);CHECK_EQ(notice.kind,CORE_BATTLE_NOTICE_SPAWN);
    CHECK_EQ(core_acknowledge_battle_notice(w,notice.sequence),CORE_OK);
    int pending_warnings=0;
    while(core_get_battle_notice(w,&notice,sizeof(notice))==CORE_OK) {
        pending_warnings++; CHECK_EQ(core_acknowledge_battle_notice(w,notice.sequence),CORE_OK);
    }
    CHECK_EQ(pending_warnings,7); /* 우선순위 높은 출현 확인이 앞선 경고를 버리지 않습니다. */
    battle_damage_dragon(w,4800);
    CHECK_EQ(w->battle.saved.dragon.phase_mask,3);
    CHECK_EQ(core_get_battle_notice(w,&notice,sizeof(notice)),CORE_OK);CHECK_EQ(notice.kind,CORE_BATTLE_NOTICE_PHASE);CHECK_EQ(notice.value,2);
    CHECK_EQ(core_acknowledge_battle_notice(w,notice.sequence),CORE_OK);
    CHECK_EQ(core_get_battle_notice(w,&notice,sizeof(notice)),CORE_OK);CHECK_EQ(notice.value,3);
    CHECK_EQ(core_acknowledge_battle_notice(w,notice.sequence),CORE_OK);
    battle_damage_dragon(w,10000);
    CHECK_EQ(core_get_battle_notice(w,&notice,sizeof(notice)),CORE_OK);CHECK_EQ(notice.kind,CORE_BATTLE_NOTICE_DEFEATED);
    CHECK_EQ(core_acknowledge_battle_notice(w,notice.sequence),CORE_OK);
    CHECK_EQ(core_get_battle_notice(w,&notice,sizeof(notice)),CORE_ERR_NOT_FOUND);
    CHECK_EQ(core_save(w,"battle_notices.sav"),CORE_OK);
    for(int cycle=0;cycle<100;cycle++) {
        World *copy=NULL;int line=0;CHECK_EQ(core_load("battle_notices.sav",NULL,&copy,&line),CORE_OK);CHECK(copy);
        CHECK_EQ(world_state_hash(copy),world_state_hash(w));
        CHECK_EQ(core_get_battle_notice(copy,&notice,sizeof(notice)),CORE_ERR_NOT_FOUND);
        CHECK_EQ(core_save(copy,"battle_notices.sav"),CORE_OK);core_destroy(copy);
    }
    core_destroy(w);remove("battle_notices.sav");remove("battle_notices.sav.bak");
}
void test_final_air_validation(void) {
    World *w=fx_town_world(1311);CHECK(w);w->rank=4;world_keep(w)->hp=4600;
    w->clock.tick=228*144+72;battle_tick(w);
    CoreDragonRaidView *d=&w->battle.saved.dragon;int count=0;
    for(int type=0;type<CORE_BLD_COUNT;type++) if(core_building_can_hit_air(type)) {
        Building *b=fx_town_building(w,type,count);CHECK(b);
        d->x_milli=(b->x+b->w)*1000+500;d->y_milli=b->y*1000+500;
        CHECK_EQ(core_battle_attack(w,CORE_BATTLE_BUILDING,b->id,CORE_BATTLE_DRAGON,CORE_DRAGON_ENTITY_ID),CORE_ERR_REJECTED);
        fx_town_worker(w,b,w->villagers[0]);
        CHECK_EQ(core_battle_attack(w,CORE_BATTLE_BUILDING,b->id,CORE_BATTLE_DRAGON,CORE_DRAGON_ENTITY_ID),CORE_OK);
        CHECK_EQ(core_battle_attack(w,CORE_BATTLE_BUILDING,b->id,CORE_BATTLE_DRAGON,CORE_DRAGON_ENTITY_ID),CORE_ERR_REJECTED);
        count++;
    }
    CHECK_EQ(count,6);CHECK(!core_building_can_hit_air(CORE_BLD_KEEP));CHECK(!core_building_can_hit_air(CORE_BLD_MAGE_TOWER));
    d->x_milli=w->keep_x*1000+500;d->y_milli=w->keep_y*1000+500;
    CHECK_EQ(core_battle_attack(w,CORE_BATTLE_BUILDING,world_keep(w)->id,CORE_BATTLE_DRAGON,CORE_DRAGON_ENTITY_ID),CORE_OK);
    CHECK_EQ(core_battle_attack(w,CORE_BATTLE_RESIDENT,w->villagers[0]->id,CORE_BATTLE_DRAGON,CORE_DRAGON_ENTITY_ID),CORE_ERR_REJECTED);
    int written=0;CoreBattleShotView shots[128];CHECK_EQ(core_copy_battle_shots(w,shots,128,&written),CORE_OK);CHECK_EQ(written,7);
    core_destroy(w);
}
void test_final_skill_timing(void) {
    for(int difficulty=0;difficulty<3;difficulty++) {
        World *w=fx_town_world(1312);CHECK(w);w->difficulty=difficulty;battle_init(w);
        w->rank=4;world_keep(w)->hp=4600;w->clock.tick=228*144+72;battle_tick(w);
        CoreDragonRaidView *d=&w->battle.saved.dragon;d->arrived=1;d->air_state=CORE_DRAGON_FLY_SLOW;d->next_landing_milli=90000;d->x_milli=w->keep_x*1000+4000;d->y_milli=w->keep_y*1000+500;
        for(int i=0;i<4;i++)w->battle.saved.dragon_cooldowns[i]=200000;
        w->battle.saved.dragon_cooldowns[CORE_DRAGON_SHOCK]=0;
        battle_minutes(w,7);CHECK_EQ(world_keep(w)->hp,4600);
        CHECK_EQ(d->action,CORE_DRAGON_SHOCK);CHECK_EQ(d->windup_remaining_milli,1000);
        CHECK_EQ(core_battle_advance(w,1000),CORE_OK);CHECK_EQ(world_keep(w)->hp,4600-((int[]){68,80,100}[difficulty]));
        CHECK_EQ(d->impact_serial,1);CHECK_EQ(d->action_stage,3);
        core_destroy(w);
    }
}

void test_final_battle_checkpoints(void) {
    World *w=fx_town_world(1313);CHECK(w);w->rank=4;world_keep(w)->hp=4600;
    w->clock.tick=228*144+72;battle_tick(w);
    CoreDragonRaidView *d=&w->battle.saved.dragon;
    for(int state=0;state<4;state++) {
        if(state==1){d->action=CORE_DRAGON_BREATH;d->action_stage=1;d->windup_remaining_milli=37000;}
        if(state==2)battle_damage_dragon(w,d->hp-1);
        if(state==3)battle_damage_dragon(w,1);
        for(int cycle=0;cycle<100;cycle++) {
            CHECK_EQ(core_save(w,"battle_checkpoint.sav"),CORE_OK);
            World *copy=NULL;int line=0;CHECK_EQ(core_load("battle_checkpoint.sav",NULL,&copy,&line),CORE_OK);CHECK(copy);
            CHECK_EQ(world_state_hash(w),world_state_hash(copy));CHECK_EQ(core_validate(copy),0);
            core_destroy(copy);
        }
    }
    core_destroy(w);remove("battle_checkpoint.sav");remove("battle_checkpoint.sav.bak");
}
